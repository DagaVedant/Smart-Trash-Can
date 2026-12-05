from __future__ import annotations

import argparse
import sys
from pathlib import Path

import numpy as np
import torch
import torch.nn.functional as F

from esp_ppq.api import QuantizationSettingFactory, espdl_quantize_torch
from esp_ppq.executor import TorchExecutor
from prune import GraphModule, load_ops, resize
from smartbin.graphnet import same_pads


def fuse(ops):
    first, ops = ops[0], [dict(op) for op in ops[1:]]
    assert first["op"] == "rescale" and first["offset"] == -1.0
    for op in ops:
        op["in"] = ["input" if name == first["out"] else name for name in op["in"]]
    result, i = [], 0
    while i < len(ops):
        group = ops[i : i + 3]
        if (
            [op["op"] for op in group] == ["rescale", "act", "rescale"]
            and group[0]["offset"] == 3.0
            and group[1]["fn"] == "relu6"
        ):
            result.append({"op": "act", "fn": "hard_sigmoid", "in": group[0]["in"], "out": group[2]["out"]})
            i += 3
        else:
            result.append(ops[i])
            i += 1
    return result


class ExportModule(GraphModule):
    def forward(self, x):
        env = {"input": x}
        for index, spec in enumerate(self.specs):
            kind = spec["op"]
            args = [env[name] for name in spec["in"]]
            a = args[0]
            if index in self.slot:
                w, b = self.weights[self.slot[index]], self.biases[self.slot[index]]
            if kind in ("conv", "dw"):
                k, s = w.shape[-1], spec["stride"]
                pad = 0
                if spec["pad"] == "same" and k > 1:
                    ph, pw = same_pads(int(a.shape[2]), k, s), same_pads(int(a.shape[3]), k, s)
                    if ph[0] == ph[1] and pw[0] == pw[1]:
                        pad = (ph[0], pw[0])
                    else:
                        a = F.pad(a, (pw[0], pw[1], ph[0], ph[1]))
                out = F.conv2d(a, w, b, stride=s, padding=pad, groups=w.shape[0] if kind == "dw" else 1)
            elif kind == "act":
                out = {"relu": F.relu, "relu6": F.relu6, "hard_sigmoid": F.hardsigmoid, "hard_silu": F.hardswish}[
                    spec["fn"]
                ](a)
            elif kind == "pad":
                (t, bt), (l, r) = spec["pads"]
                out = F.pad(a, (l, r, t, bt))
            elif kind == "add":
                out = a + args[1]
            elif kind == "mul":
                out = a * args[1]
            elif kind == "gap":
                out = F.adaptive_avg_pool2d(a, 1)
                if not spec["keepdims"]:
                    out = torch.flatten(out, 1)
            elif kind == "dense":
                out = F.linear(a, w.t(), b)
            elif kind == "softmax":
                out = a
            else:
                raise ValueError(f"unsupported op {kind}")
            env[spec["out"]] = out
        return out


def normalise(x, size):
    return resize(x.permute(0, 3, 1, 2).float(), size) / 127.5 - 1.0


@torch.no_grad()
def accuracy(run, x, y, size, batch, device):
    hits = 0
    for i in range(0, len(x), batch):
        logits = run(normalise(x[i : i + batch].to(device), size))
        hits += (logits.argmax(1).cpu() == y[i : i + batch]).sum().item()
    return hits / len(x)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--model", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--cache", type=Path, default=Path("ml/cache"))
    parser.add_argument("--calib", type=int, default=1024)
    parser.add_argument("--batch", type=int, default=32)
    parser.add_argument("--steps", type=int, default=1000, help="threshold training steps")
    parser.add_argument("--lr", type=float, default=1e-4)
    parser.add_argument("--splits", nargs="+", default=["val", "test_id", "ext_test"])
    parser.add_argument("--device", default="cuda")
    args = parser.parse_args()

    torch.manual_seed(0)
    ops, network = load_ops(args.model)
    size = network.input_size
    ops = fuse(ops)
    model = ExportModule(ops).eval().to(args.device)

    load = lambda name: torch.from_numpy(np.array(np.load(args.cache / name, mmap_mode="r")))
    train = np.load(args.cache / "train_x.npy", mmap_mode="r")
    picks = np.sort(np.random.default_rng(0).choice(len(train), args.calib, replace=False))
    calib = normalise(torch.from_numpy(train[picks]), size)
    loader = torch.utils.data.DataLoader(calib, batch_size=args.batch)

    setting = QuantizationSettingFactory.espdl_setting()
    setting.tqt_optimization = True
    setting.tqt_optimization_setting.steps = args.steps
    setting.tqt_optimization_setting.lr = args.lr
    setting.tqt_optimization_setting.collecting_device = args.device
    setting.equalization = True
    setting.equalization_setting.iterations = 4
    setting.equalization_setting.value_threshold = 0.4
    setting.equalization_setting.opt_level = 2
    graph = espdl_quantize_torch(
        model=model,
        espdl_export_file=str(args.out),
        calib_dataloader=loader,
        calib_steps=len(loader),
        input_shape=[1, 3, size, size],
        target="esp32s3",
        num_of_bits=8,
        collate_fn=lambda batch: batch.to(args.device),
        setting=setting,
        device=args.device,
        error_report=False,
        export_config=False,
    )
    executor = TorchExecutor(graph=graph, device=args.device)

    for split in args.splits:
        x, y = load(f"{split}_x.npy"), torch.from_numpy(np.load(args.cache / f"{split}_y.npy"))
        full = accuracy(model, x, y, size, args.batch, args.device)
        small = accuracy(lambda b: executor(b)[0], x, y, size, args.batch, args.device)
        print(f"RESULT {args.model.stem} {split}: float {full:.4f} int8 {small:.4f}", flush=True)
    print(f"RESULT {args.out.name}: {args.out.stat().st_size / 1e6:.2f} MB")


if __name__ == "__main__":
    main()

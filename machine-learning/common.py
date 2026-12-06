from __future__ import annotations

import json
import math
from pathlib import Path

import numpy as np
import torch
import torch.nn.functional as F
from torch import nn

CLASSES = [
    "rigid_plastic", "soft_plastic_foam", "cardboard_paper", "metal",
    "glass", "ewaste_hazard", "no_object",
]
INPUT_SIZE = 128
MEAN = [0.485, 0.456, 0.406]
STD = [0.229, 0.224, 0.225]

BLOCKS = [(32, 2), (64, 1), (96, 2), (96, 1), (160, 2), (160, 1), (256, 1)]
STEM = 24

DEVICE = "cuda"


def _round(channels: float) -> int:
    return max(8, int(round(channels / 8)) * 8)


def _conv_bn(cin, cout, k, stride, groups=1):
    return nn.Sequential(
        nn.Conv2d(cin, cout, k, stride, k // 2, groups=groups, bias=False),
        nn.BatchNorm2d(cout),
        nn.ReLU(inplace=True),
    )


class Student(nn.Module):
    def __init__(self, width: float = 1.5, num_classes: int = len(CLASSES), dropout: float = 0.2):
        super().__init__()
        stem = _round(STEM * width)
        layers = [_conv_bn(3, stem, 3, 2)]
        cin = stem
        for cout, stride in BLOCKS:
            cout = _round(cout * width)
            layers.append(_conv_bn(cin, cin, 3, stride, groups=cin))
            layers.append(_conv_bn(cin, cout, 1, 1))
            cin = cout
        self.features = nn.Sequential(*layers)
        self.dropout = nn.Dropout(dropout)
        self.fc = nn.Linear(cin, num_classes)

    def forward(self, x):
        x = self.features(x).mean(dim=(2, 3))
        return self.fc(self.dropout(x))


def _fold(conv: nn.Conv2d, bn: nn.BatchNorm2d):
    scale = bn.weight.detach() / torch.sqrt(bn.running_var + bn.eps)
    weight = conv.weight.detach() * scale.view(-1, 1, 1, 1)
    bias = bn.bias.detach() - bn.running_mean * scale
    return weight.cpu().numpy(), bias.cpu().numpy()


def export_npz(model: Student, path, version: str) -> None:
    model = model.eval().cpu()
    layers, arrays = [], {}
    for conv, bn, _ in model.features:
        weight, bias = _fold(conv, bn)
        index = len(layers)
        depthwise = conv.groups > 1
        arrays[f"w{index}"] = np.ascontiguousarray(
            weight[:, 0].transpose(1, 2, 0) if depthwise else weight.transpose(2, 3, 1, 0)
        )
        arrays[f"b{index}"] = bias
        layers.append({"type": "dw" if depthwise else "conv", "stride": conv.stride[0], "relu": True})

    index = len(layers)
    arrays[f"w{index}"] = model.fc.weight.detach().numpy().T.copy()
    arrays[f"b{index}"] = model.fc.bias.detach().numpy()
    layers.append({"type": "fc", "relu": False})

    meta = {
        "classes": CLASSES, "input_size": INPUT_SIZE, "mean": MEAN, "std": STD,
        "layers": layers, "version": version,
    }
    np.savez_compressed(
        path, meta=np.array(json.dumps(meta)),
        **{k: v.astype(np.float32) for k, v in arrays.items()},
    )


def augment(x: torch.Tensor) -> torch.Tensor:
    b = x.shape[0]
    x = x.permute(0, 3, 1, 2).float()
    uniform = lambda lo, hi, *shape: torch.empty(b, *shape, device=x.device).uniform_(lo, hi)
    rand = lambda *shape: torch.rand(b, *shape, device=x.device)

    zoom = uniform(0.67, 1.0)
    aspect = uniform(0.87, 1.15)
    sx, sy = zoom * aspect.sqrt(), zoom / aspect.sqrt()
    angle = uniform(-25, 25) * math.pi / 180
    angle = angle * (rand() < 0.5)
    flip = torch.where(rand() < 0.5, -1.0, 1.0)
    tx = (rand() * 2 - 1) * (1 - sx).clamp(min=0)
    ty = (rand() * 2 - 1) * (1 - sy).clamp(min=0)

    cos, sin = torch.cos(angle), torch.sin(angle)
    theta = torch.stack(
        [
            torch.stack([sx * cos * flip, -sy * sin, tx], dim=1),
            torch.stack([sx * sin * flip, sy * cos, ty], dim=1),
        ],
        dim=1,
    )
    grid = F.affine_grid(theta, list(x.shape), align_corners=False)
    x = F.grid_sample(x, grid, mode="bilinear", padding_mode="reflection", align_corners=False)

    brightness = uniform(0.5, 1.3, 1, 1, 1)
    contrast = uniform(0.6, 1.4, 1, 1, 1)
    saturation = uniform(0.5, 1.4, 1, 1, 1)
    x = x * brightness
    mean = x.mean(dim=(1, 2, 3), keepdim=True)
    x = (x - mean) * contrast + mean
    gray = 0.299 * x[:, 0:1] + 0.587 * x[:, 1:2] + 0.114 * x[:, 2:3]
    x = (x - gray) * saturation + gray
    x = torch.where(rand(1, 1, 1) < 0.05, gray.expand_as(x), x)
    noisy = rand(1, 1, 1) < 0.2
    x = x + torch.randn_like(x) * 8 * noisy
    return x.clamp(0, 255)


def load_cache(cache: Path, limit: int):
    load = lambda name: torch.from_numpy(np.load(cache / name, mmap_mode="r")[:])
    labels = lambda name: torch.from_numpy(np.load(cache / name))
    xtr, ytr = load("train_x.npy"), labels("train_y.npy")
    if limit:
        xtr, ytr = xtr[:limit], ytr[:limit]
    splits = {name: (load(f"{name}_x.npy"), labels(f"{name}_y.npy")) for name in ("val", "test_id", "ext_test")}
    return xtr.pin_memory(), ytr.to(DEVICE), splits


def kd_loss(logits, soft, labels, temperature, alpha):
    distill = F.kl_div(
        F.log_softmax(logits / temperature, dim=1), soft, reduction="batchmean"
    ) * temperature**2
    hard = F.cross_entropy(logits, labels, label_smoothing=0.05)
    return alpha * distill + (1 - alpha) * hard


def pack(meta: dict, ops: list[dict], size: int) -> dict:
    arrays = {}
    specs = []
    for index, op in enumerate(ops):
        specs.append({k: v for k, v in op.items() if k not in ("w", "b")})
        if "w" in op:
            arrays[f"w{index}"] = op["w"].astype(np.float16)
            arrays[f"b{index}"] = op["b"].astype(np.float32)
    arrays["meta"] = np.array(json.dumps(dict(meta, format="graph", input_size=size, ops=specs)))
    return arrays


def save(out: Path, meta: dict, ops: list[dict], size: int) -> None:
    out.parent.mkdir(parents=True, exist_ok=True)
    np.savez_compressed(out, **pack(meta, ops, size))

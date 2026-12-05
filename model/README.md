# Model (ESP32-S3, int8)

`smartbin.espdl` is the 60% pruned, 160 px network from
`machine-learning/models/smartbin-fast.npz`, quantized to int8 for ESP-DL.
It has only been run in the esp-ppq simulator on a PC, never on a chip.

## Results

Accuracy, before and after int8:

| Network | MACs | `.espdl` size | val | test_id | ext_test |
| --- | --- | --- | --- | --- | --- |
| 60% pruned (shipped) | 69M | 1.69 MB | 84.9 -> 80.4 | 81.3 -> 77.2 | 62.6 -> 59.7 |
| 70% pruned | 62M | 1.46 MB | 81.1 -> 76.9 | 77.7 -> 73.2 | 59.3 -> 56.0 |
| 80% pruned | 55M | not exported | 77.7 | 73.4 | 55.8 |

The 80% row is float only, measured by `machine-learning/prune.py`.

The goal of under 1.5 MB with 83% val or better was not met. The more accurate
network is shipped because both fit in 4 MB of flash.

## int8 settings on the shipped network (val)

| Setting | val |
| --- | --- |
| esp-ppq defaults | 16.2 |
| equalization | 17.2 |
| trained thresholds, 500 steps, lr 1e-5 | 67.9 |
| trained thresholds, 1000 steps, lr 1e-4 | 79.9 |
| trained thresholds, 1000 steps, lr 1e-4, equalization | 80.4 |

## Speed

About 1 s per photo is an estimate from a published 14 to 16 ns per MAC on an
ESP32-S3 at 240 MHz (arXiv 2611.19931). Not measured.

## Reproduce

From the repo root, in an environment with `machine-learning/requirements.txt` and the dataset
cache from `machine-learning/cache.py`:

    python machine-learning/quantize.py --model machine-learning/models/smartbin-fast.npz --out model/smartbin.espdl

The harder pruned networks:

    python machine-learning/prune.py --ratio 0.7 --size 160 --epochs 25 --lr 4e-4 --out machine-learning/cache/prune-0.7.npz

`machine-learning/quantize.py` also writes an `.onnx` file next to its output, which git ignores.
The input is RGB scaled to -1..1, and the output is the 7 class logits (no softmax).

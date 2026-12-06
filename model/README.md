# Model (ESP32-S3, int8)

`smartbin.espdl` is the 60% pruned, 160 px network from
`machine-learning/models/smartbin-fast.npz`, quantized to int8 for ESP-DL.

## Results

Accuracy, before and after int8:

| Network | MACs | `.espdl` size | val | test_id | ext_test |
| --- | --- | --- | --- | --- | --- |
| 60% pruned (shipped) | 69M | 1.69 MB | 84.9 -> 80.4 | 81.3 -> 77.2 | 62.6 -> 59.7 |
| 70% pruned | 62M | 1.46 MB | 81.1 -> 76.9 | 77.7 -> 73.2 | 59.3 -> 56.0 |
| 80% pruned | 55M | not exported | 77.7 | 73.4 | 55.8 |

## int8 settings on the shipped network (val)

| Setting | val |
| --- | --- |
| esp-ppq defaults | 16.2 |
| equalization | 17.2 |
| trained thresholds, 500 steps, lr 1e-5 | 67.9 |
| trained thresholds, 1000 steps, lr 1e-4 | 79.9 |
| trained thresholds, 1000 steps, lr 1e-4, equalization | 80.4 |

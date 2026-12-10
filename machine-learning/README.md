# Model (ESP32-S3, int8)

`models/smartbin.espdl` is the 60% pruned, 160 px network from
`models/smartbin-fast.npz`, quantized to int8 for ESP-DL.

## Results

Accuracy, before and after int8:

| Network | MACs | `.espdl` size | val | test_id | ext_test |
| --- | --- | --- | --- | --- | --- |
| 60% pruned (shipped) | 69M | 1.69 MB | 84.9 -> 80.4 | 81.3 -> 77.2 | 62.6 -> 59.7 |
| 70% pruned | 62M | 1.46 MB | 81.1 -> 76.9 | 77.7 -> 73.2 | 59.3 -> 56.0 |

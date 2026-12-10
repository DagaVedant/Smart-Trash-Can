# SmartBin

A lid that sorts what you throw away. Drop an item on the pan, a camera and a small neural network on an ESP32-S3 decide whether it is recyclable, and the pan tilts it into the recycling or trash side of the bin.

<p align="center"><img src="images/hero.png" alt="Render of the SmartBin lid with its camera arm on a bin" width="560"></p>

Everything in more detail, with all the renders, is in [MECHANISM.md](MECHANISM.md).

## Why

Recycling gets contaminated when trash ends up in the recycling bin, and recyclables get thrown away when people are not sure where they go. SmartBin makes that call at the moment the item is thrown away, so nobody has to remember the rules.

## Where it came from

I first built SmartBin on a Raspberry Pi Zero W. It worked, but the Pi, its add-on board and the rest of the parts made it too expensive to put on more than one bin. What I learned from building it went into this design: one small custom board around an ESP32-S3, a battery, and a model small enough to run on the chip itself. Photos of that build are in [`pi-zero-archive/`](pi-zero-archive/).

Demo of the Pi Zero W build (not the ESP32-S3 design): https://www.youtube.com/shorts/8E3T3RMJy3o

## How it works

The load cell notices an item, the camera takes one photo, and the network sorts it into one of 7 classes. Metal, glass, rigid plastic and paper go to recycling; everything else, and anything it is unsure about, goes to trash.

<table>
<tr>
<td align="center"><img src="images/tilt-recycle.png" alt="Pan tilted toward the recycling side" width="420"><br>Tilted to recycle</td>
<td align="center"><img src="images/tilt-trash.png" alt="Pan tilted toward the trash side" width="420"><br>Tilted to trash</td>
</tr>
</table>

## The screen arm

For bins that keep their own lid: an arm that clamps onto the rim of almost any bin. Hold an item under the camera and the 2.0 in screen shows RECYCLE or TRASH.

<p align="center"><img src="images/screen-arm.png" alt="Screen arm clamped to the rim of a bin, screen showing RECYCLE" width="420"></p>

## What is in the repo

| Folder | What |
|---|---|
| [`cad/`](cad/) | Lid, pan and mechanism (STEP) and the screen arm (Blender) |
| [`pcb/`](pcb/) | 39 x 32 mm ESP32-S3 board (KiCad) |
| [`firmware/`](firmware/) | ESP-IDF C++ firmware and a PC test for the sorting logic |
| [`machine-learning/`](machine-learning/) | Training, pruning and int8 export scripts, and the model |
| [`images/`](images/) | Renders |

## Limitations

- Only the earlier Pi Zero W version has been built. That version is outdated because of its cost.
- This ESP32-S3 version is designed (board, lid, mechanism, firmware and model) but has not been built or tested yet.
- The screen arm is a 3D model only. The board has no display connector yet, and the firmware does not drive the screen yet.

## Next steps

- Build and test the ESP32-S3 version.
- Train a better model.

## Credits

- [TrashNet](https://github.com/garythung/trashnet) and [TACO](http://tacodataset.org/) datasets, used for training.
- [MobileNetV3](https://arxiv.org/abs/1905.02244), via Keras.
- [ESP-DL](https://github.com/espressif/esp-dl) and [esp-ppq](https://github.com/espressif/esp-ppq) from Espressif, for running and quantizing the model.
- [ESP-IDF](https://github.com/espressif/esp-idf) and [esp32-camera](https://github.com/espressif/esp32-camera).

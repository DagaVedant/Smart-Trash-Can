# SmartBin

A lid that sorts what you throw away. Drop an item on the pan, a camera and a small neural network on an ESP32-S3 decide whether it is recyclable, and the pan tilts it into the recycling or trash side of the bin.

<p align="center"><img src="images/hero.png" alt="Render of the SmartBin lid with its camera arm on a bin" width="560"></p>

## Why

Recycling gets contaminated when trash ends up in the recycling bin, and recyclables get thrown away when people are not sure where they go. SmartBin makes that call at the moment the item is thrown away, so nobody has to remember the rules.

## Where it came from

I first built SmartBin on a Raspberry Pi Zero W. It worked, but the Pi, its add-on board and the rest of the parts made it too expensive to put on more than one bin. What I learned from building it went into this design: one small custom board around an ESP32-S3, a battery, and a model small enough to run on the chip itself.

<table>
<tr>
<td align="center"><img src="pi-zero-archive/build-pan.png" alt="Pan of the earlier Pi Zero W build, holding an item" width="420"><br>Earlier Pi Zero W build: pan</td>
<td align="center"><img src="pi-zero-archive/build-electronics.png" alt="Pi Zero W, add-on board, camera and servo of the earlier build" width="420"><br>Earlier Pi Zero W build: electronics</td>
</tr>
</table>

Demo of the Pi Zero W build (not the ESP32-S3 design): https://www.youtube.com/shorts/8E3T3RMJy3o

## How it works

```
chip sleeps, checking the load cell every half second
   -> weight rises above 8 g and settles
   -> camera powers up and takes one photo
   -> int8 network on the ESP32-S3 returns 7 scores
   -> the weight nudges the result
   -> class maps to recycle or trash; low confidence goes to trash
   -> "no_object" means a false trigger, so the pan stays level
   -> servo tilts, item slides, pan returns level, scale re-zeroes
   -> if the pan is still loaded it retries twice, then rests toward trash and blinks
```

| Class | Bin |
|---|---|
| rigid_plastic, metal, glass, cardboard_paper | Recycle |
| soft_plastic_foam, ewaste_hazard, no_object | Trash |

## The lid

It is designed for the Rubbermaid Slim Jim 23 gal (FG354060). The lid, camera, electronics and mechanism lift off together; a divider stays in the bin with one bag on each side.

<table>
<tr>
<td align="center"><img src="images/front.png" alt="Front view of the bin" width="270"><br>Front</td>
<td align="center"><img src="images/side.png" alt="Side view showing the camera arm" width="270"><br>Side</td>
<td align="center"><img src="images/back.png" alt="Back view" width="270"><br>Back</td>
</tr>
</table>

<table>
<tr>
<td align="center"><img src="images/tilt-recycle.png" alt="Pan tilted 45 degrees toward the recycling side" width="420"><br>Tilted to recycle</td>
<td align="center"><img src="images/tilt-trash.png" alt="Pan tilted 45 degrees toward the trash side" width="420"><br>Tilted to trash</td>
</tr>
</table>

The front half of the bin and lid is cut away in these. More detail is in [MECHANISM.md](MECHANISM.md). CAD files are in [`cad/`](cad/).

## The screen arm

A second way to use SmartBin, for bins that keep their own lid. The arm clamps onto the rim of almost any bin with a thumbscrew, so there is nothing to drill. You hold the item under the camera, and the 2.0 in screen (320 x 240, ST7789) tells you RECYCLE or TRASH. The head holds the same ESP32-S3 board.

<table>
<tr>
<td align="center"><img src="images/screen-arm.png" alt="Screen arm clamped to the rim of a bin, screen showing RECYCLE" width="420"><br>Clamped to a bin rim</td>
<td align="center"><img src="images/screen-arm-head.png" alt="Close-up of the screen arm head" width="420"><br>The head</td>
</tr>
</table>

The Blender model is [`cad/screen-arm.blend`](cad/screen-arm.blend).

## The board

39 x 32 mm, 2 layers, surface-mount parts on both sides, 87 parts. The KiCad project, schematic and board are in [`pcb/`](pcb/).

<p align="center"><img src="images/board-angle.png" alt="Angled render of the top of the board" width="720"></p>

| Block | Parts |
|---|---|
| Processor | ESP32-S3-MINI-1-N4R2, 4 MB flash, 2 MB PSRAM, native USB |
| Camera | OV2640 on a 24-pin FPC connector, 2.8 V and 1.3 V regulators that switch off between photos |
| USB | USB-C with ESD protection |
| Battery | 1S LiPo with its own protection, BQ24074 charger with power path, series FET against a reversed pack |
| Rails | TLV62569 3.3 V buck, TPS61023 5 V boost that only runs while the servo moves |
| Scale | HX711 with a PNP pass transistor |
| Light | Two white LEDs (Wurth 158301260A), switched by an AO3400A and on only during a photo |
| Connectors | Load cell (JST SH 4-pin), battery (JST SH 2-pin), servo (3-pin header) |

The renders are from KiCad. The ESP32 module, charger and LEDs have no usable 3D model, so the renders show stand-ins for them.

## The model

`machine-learning/models/smartbin.espdl` is a small depthwise-separable network distilled from a MobileNetV3-Large teacher, then 60 percent pruned, run at 160 px and quantized to int8 for ESP-DL (69M multiply-adds). The training, pruning and export scripts are in [`machine-learning/`](machine-learning/), and details are in [machine-learning/README.md](machine-learning/README.md).

## Firmware

ESP-IDF 5.5, C++, ESP-DL 3.3.16, in [`firmware/`](firmware/).

- `components/sortlogic` holds the decision logic, jam handling, calibration math and image resizing, with no ESP-IDF dependencies.
- `test` runs that logic on a PC and checks the class-to-bin mapping.
- `main` holds the drivers for the load cell, servo, camera, model, USB console and sleep.

It saves no photos and has no web API.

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

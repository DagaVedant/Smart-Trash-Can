# SmartBin

A lid that sorts what you throw away. Drop an item on the pan, a camera and a small neural network on an ESP32-S3 decide whether it is recyclable, and the pan tilts it into the recycling or trash side of the bin.

<p align="center"><img src="images/hero.png" alt="Render of the SmartBin lid with its camera arm on a bin" width="560"></p>

Everything in more detail, with all the renders, is in [MECHANISM.md](MECHANISM.md).

## The problem

Most of what could be recycled never is. The US recycled and composted about 32 percent of its municipal solid waste in 2018 ([EPA](https://www.epa.gov/facts-and-figures-about-materials-waste-and-recycling/national-overview-facts-and-figures-materials)), and only about 21 percent of recyclables from US homes are actually captured ([The Recycling Partnership, 2024](https://resource-recycling.com/recycling/2024/01/16/report-estimates-21-residential-recycling-rate/)).

Part of the reason is the moment of throwing something away. People are not sure which bin an item goes in, so recyclables go in the trash, and trash goes in recycling and contaminates it. About 17 percent by weight of what goes into curbside recycling bins is contamination ([The Recycling Partnership, 2020](https://www.recyclingtoday.com/news/recycling-partnership-releases-2020-state-of-curbside-recycling-report)).

## Who it is for

Anyone who throws things away without wanting to learn the local rules: households, classrooms, offices, break rooms and cafeterias. It is also for the people who run those spaces and want cleaner recycling without having to stand next to the bin.

## My approach

Make the decision for the person, right at the bin, and keep the device cheap enough to put on more than one bin.

1. A load cell under the pan notices when something is dropped on it.
2. The camera takes one photo, and a small int8 network running on the ESP32-S3 itself sorts the item into one of 7 classes. No internet connection or server is needed, and no photos are saved.
3. Metal, glass, rigid plastic and paper go to recycling. Everything else, and anything the network is unsure about, goes to trash, so a wrong guess does not contaminate the recycling.
4. A servo tilts the pan, the item slides into the right side, and the pan returns level.

<table>
<tr>
<td align="center"><img src="images/tilt-recycle.png" alt="Pan tilted toward the recycling side" width="420"><br>Tilted to recycle</td>
<td align="center"><img src="images/tilt-trash.png" alt="Pan tilted toward the trash side" width="420"><br>Tilted to trash</td>
</tr>
</table>

## What I made

### The first build, on a Raspberry Pi Zero W

I first built SmartBin on a Raspberry Pi Zero W. It worked, but the Pi, its add-on board and the rest of the parts made it too expensive to put on more than one bin. What I learned from it went into the design below.

<table>
<tr>
<td align="center"><img src="pi-zero-archive/build-pan.png" alt="Pan of the Pi Zero W build, holding an item" width="420"><br>Pan</td>
<td align="center"><img src="pi-zero-archive/build-electronics.png" alt="Pi Zero W, add-on board, camera and servo" width="420"><br>Electronics</td>
</tr>
</table>

Demo of the Pi Zero W build (not the ESP32-S3 design): https://www.youtube.com/shorts/8E3T3RMJy3o

### The SmartBin lid (designed)

A full lid for the Rubbermaid Slim Jim 23 gal. The camera sits on an arm above the pan, and a divider in the bin keeps one bag on each side. The whole lid lifts off to empty the bin.

<p align="center"><img src="images/cutaway.png" alt="Cutaway showing the pan, mechanism and divider inside the bin" width="560"></p>

### The screen arm (designed)

For bins that keep their own lid: an arm that clamps onto the rim of almost any bin with a thumbscrew. Hold an item under the camera and the 2.0 in screen shows RECYCLE or TRASH.

<p align="center"><img src="images/screen-arm.png" alt="Screen arm clamped to the rim of a bin, screen showing RECYCLE" width="420"></p>

### The board (designed)

One 39 x 32 mm board runs both: ESP32-S3, camera connector, battery charger, load cell amplifier and servo power.

<p align="center"><img src="images/board-angle.png" alt="Angled render of the SmartBin board" width="640"></p>

| Folder | What |
|---|---|
| [`cad/`](cad/) | Lid, pan and mechanism (STEP) and the screen arm (Blender) |
| [`pcb/`](pcb/) | The board (KiCad) |
| [`firmware/`](firmware/) | ESP-IDF C++ firmware and a PC test for the sorting logic |
| [`machine-learning/`](machine-learning/) | Training, pruning and int8 export scripts, and the model |
| [`images/`](images/) | Renders |

## Expected environmental benefit

- **Cleaner recycling.** Unsure items go to trash instead of contaminating the recycling, so less of a load gets rejected at the sorting facility.
- **More recycling captured.** Cans, bottles, glass and paper that people would have thrown in the trash end up in recycling instead.
- **Low cost and low power.** One small board instead of a Pi and add-ons makes it cheaper to put on many bins. It sleeps between items, runs on a battery and only powers the camera and servo when something is dropped.
- **No cloud.** The model runs on the chip, so there are no servers to run and no photos to store.

These are expected benefits. They have not been measured, because the ESP32-S3 version has not been built yet.

## Tools I used

- **Hardware design:** KiCad (board), STEP CAD (lid and mechanism), Blender (screen arm and renders).
- **Firmware:** ESP-IDF, C++, ESP-DL, esp32-camera, CMake for the PC test, GitHub Actions for CI.
- **Machine learning:** Python, PyTorch, Keras, esp-ppq for int8 quantization, the TrashNet and TACO datasets.
- **First build:** Raspberry Pi Zero W, Pi camera, servo.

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

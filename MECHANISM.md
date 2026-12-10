# SmartBin in detail

The short version is in the [main README](README.md).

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

The lid is designed for the Rubbermaid Slim Jim 23 gal (FG354060). CAD files are in [`cad/`](cad/).

<table>
<tr>
<td align="center"><img src="images/front.png" alt="Front view of the bin" width="270"><br>Front</td>
<td align="center"><img src="images/side.png" alt="Side view showing the camera arm" width="270"><br>Side</td>
<td align="center"><img src="images/back.png" alt="Back view" width="270"><br>Back</td>
</tr>
</table>

<p align="center"><img src="images/cutaway.png" alt="Cutaway showing the pan, extrusion and divider" width="560"></p>

<table>
<tr>
<td align="center"><img src="images/tilt-recycle.png" alt="Pan tilted 45 degrees toward the recycling side" width="420"><br>Tilted to recycle</td>
<td align="center"><img src="images/tilt-trash.png" alt="Pan tilted 45 degrees toward the trash side" width="420"><br>Tilted to trash</td>
</tr>
<tr>
<td align="center"><img src="images/exploded.png" alt="Exploded view of the lid, board, battery, pan and load cell" width="420"><br>Exploded</td>
<td align="center"><img src="images/underside.png" alt="The lid seen from below" width="420"><br>From below</td>
</tr>
</table>

The front half of the bin and lid is cut away in the cutaway and tilt views.

The camera is at the end of the arm, about 300 mm above the rim, looking straight down. The board and battery hang inside the same head, and the board's two white LEDs face the pan. Wires from the pan mechanism run up inside the arm. The USB slot is in the back of the head.

### Emptying it

Lift the lid straight off. The camera, electronics and mechanism all come with it, and nothing hangs more than 77 mm below the rim. The divider is separate and stays in the bin, standing on two feet, with one bag on each side of it.

## The mechanism on its own

The lid, bin and electronics are hidden in these. The pan sits on the servo and a bearing, the one-piece cradle holds both, the load cell sits under the cradle, and the 2020 extrusion under the load cell is what screws to the lid.

<p align="center"><img src="images/mechanism.png" alt="The pan, servo, cradle, load cell and extrusion on their own" width="720"></p>

<table>
<tr>
<td align="center"><img src="images/mech-side.png" alt="Side view of the level pan on the cradle, load cell and extrusion" width="420"><br>Level, from the side</td>
<td align="center"><img src="images/mech-back.png" alt="The level pan seen from the servo side" width="420"><br>Level, from the servo side</td>
</tr>
<tr>
<td align="center"><img src="images/mech-recycle.png" alt="The pan tilted 45 degrees toward recycle, no lid" width="420"><br>Tilted to recycle</td>
<td align="center"><img src="images/mech-trash.png" alt="The pan tilted 45 degrees toward trash, no lid" width="420"><br>Tilted to trash</td>
</tr>
<tr>
<td align="center"><img src="images/mech-servo.png" alt="The cradle with the servo and horn, pan removed" width="420"><br>Pan removed: servo and horn</td>
<td align="center"><img src="images/mech-exploded.png" alt="Exploded view of pan, servo, bearing, cradle, load cell and extrusion" width="420"><br>Exploded</td>
</tr>
</table>

## The screen arm

For bins that keep their own lid. A C-clamp hooks over the rim, and a thumbscrew with a rubber pad presses it against the outside of the wall, so it fits almost any bin with nothing to drill. A 20 x 20 mm post rises 200 mm, and the arm reaches 120 mm out over the opening. The head (76 x 30 x 56 mm) hangs on a hinge at the end of the arm, tilted 25 degrees toward the person. It holds the 2.0 in 320 x 240 ST7789 screen on the front, the camera on the underside, the same ESP32-S3 board inside and a USB-C opening on the side. The Blender model is [`cad/screen-arm.blend`](cad/screen-arm.blend).

<p align="center"><img src="images/screen-arm-head.png" alt="Close-up of the screen arm head" width="560"></p>

## The board

39 x 32 mm, 2 layers, surface-mount parts on both sides, 87 parts. The KiCad project, schematic and board are in [`pcb/`](pcb/).

<p align="center"><img src="images/board-angle.png" alt="Angled render of the top of the board" width="720"></p>

<table>
<tr>
<td align="center"><img src="images/board-top.png" alt="Top of the board" width="420"><br>Top</td>
<td align="center"><img src="images/board-bottom.png" alt="Bottom of the board" width="420"><br>Bottom</td>
</tr>
</table>

<p align="center"><img src="images/board-underside.png" alt="Angled render of the underside of the board" width="640"></p>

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

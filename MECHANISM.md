# Lid and mechanism, in detail

the short version is in the [main readme](README.md). this page has the parts, the assumptions and the open questions. it is designed, not built. every picture is a render of the cad files, with simplified stand-ins for the bin, board, battery and bought parts.

## the mechanism on its own

the lid, bin and electronics are hidden in these. the pan sits on the servo and a bearing, the one piece cradle holds both, the load cell sits under the cradle, and the 2020 extrusion under the load cell is what screws to the lid.

<p align="center"><img src="images/mechanism.png" alt="the pan, servo, cradle, load cell and extrusion on their own" width="720"></p>

<table>
<tr>
<td align="center"><img src="images/mech-side.png" alt="side view of the level pan on the cradle, load cell and extrusion" width="420"><br>level, from the side</td>
<td align="center"><img src="images/mech-back.png" alt="the level pan seen from the servo side" width="420"><br>level, from the servo side</td>
</tr>
<tr>
<td align="center"><img src="images/mech-recycle.png" alt="the pan tilted 45 degrees toward recycle, no lid" width="420"><br>tilted to recycle</td>
<td align="center"><img src="images/mech-trash.png" alt="the pan tilted 45 degrees toward trash, no lid" width="420"><br>tilted to trash</td>
</tr>
<tr>
<td align="center"><img src="images/mech-servo.png" alt="the cradle with the servo and horn, pan removed" width="420"><br>pan removed: servo and horn</td>
<td align="center"><img src="images/mech-exploded.png" alt="exploded view of pan, servo, bearing, cradle, load cell and extrusion" width="420"><br>exploded</td>
</tr>
</table>

the washers, screws and wires are left out of the exploded view. the servo, bearing, load cell and extrusion are simplified shapes, not the real parts.

the pan is a flat plate with a tab at each side for the servo and the bearing. it sits as high as the design allows, with its floor 30 mm below the top of the lid and 4 mm above the rim. a one piece cradle holds the servo and bearing, the load cell sits under the cradle, and a 2020 aluminium extrusion under the load cell screws between two walls that are part of the lid.

## the lid

<table>
<tr>
<td align="center"><img src="images/exploded.png" alt="exploded view of the lid, board, battery, pan and load cell" width="420"><br>exploded</td>
<td align="center"><img src="images/underside.png" alt="the lid seen from below" width="420"><br>from below</td>
</tr>
</table>

the camera is at the end of the arm, about 300 mm above the rim, looking straight down. the board and battery hang inside the same head, and the board's two white leds face the pan. wires from the pan mechanism run up inside the arm. the usb slot is in the back of the head.

### emptying it

lift the lid straight off. the camera, electronics and mechanism all come with it, and nothing hangs more than 77 mm below the rim. the divider is separate and stays in the bin, standing on two feet, with one bag on each side of it.

### keeping the two sides apart

- the walls of the opening reach down to 8 mm above the level pan, so something that rolls or bounces stays on it until it is sorted. when the pan tilts, the low end drops away from the wall and the item slides out underneath. by calculation that gap is about 80 mm, measured square to the tilted floor.
- the divider runs from just under the extrusion to 3 mm above the floor of the stand-in bin, so items cannot cross underneath. trim it to fit the real bin.

if the pan tilts the wrong way on first power up, send `invert` and then `save` on the serial console.

## parts

all cad files are step, in `CAD/`. `lid-assembly.step` is one coloured assembly. the bin in it is a stand-in built from the assumed values, not rubbermaid's shape.

| part | file or size | qty |
|---|---|---|
| lid with arm and camera head, 568 x 288 x 396 mm | `lid.step` | 1 |
| pan, 216 x 178 x 14 mm | `pan.step` | 1 |
| cradle | `cradle.step` | 1 |
| divider foot, 120 x 30 x 15 mm, slot for the divider | `divider-foot.step` | 2 |
| divider, cut from 3 mm sheet, 250 x 675 mm | `divider-sheet.step` | 1 |
| crossbar | 2020 aluminium extrusion, 222 mm | 1 |
| load cell spacers | washers, 3 mm stacks under the cell (m5) and 6 mm stacks over it (m4) | 4 stacks |
| bought parts | mg90s servo, 608zz bearing, 5 kg bar load cell (80 x 12.7 x 12.7 mm), ov2640 module, 1s lipo, screws and t-slot nuts | |

the pan, cradle and feet each fit a 220 x 220 mm bed.

## assumed, not measured

rubbermaid's spec sheet gives the slim jim 23 gal (fg354060) as 22.00 x 11.00 x 30.00 in (559 x 279 x 762 mm) with a 17.59 x 8.54 in base. it does not give the rim profile or the inner opening.

| dimension | value used |
|---|---|
| rim outside | 558.8 x 279.4 mm, taken from the container size on the spec sheet |
| rim corner radius | 40 mm |
| rim wall | 12 mm |
| inner walls | straight taper from the rim to the base |
| load cell holes | m4 at the cradle end, m5 at the extrusion end, 5 and 20 mm in from each end |
| camera | ov2640 module with a lens of about 66 degrees diagonal, in an 8.6 mm square pocket |
| battery | 50 x 34 x 6.5 mm pouch |

the bin values drive the lid and divider, so measure a real bin before printing or cutting anything. by calculation the camera needs about 63 degrees diagonal to see the whole pan floor (4:3 sensor, of which the firmware uses the centre square), which leaves little margin with a 66 degree lens.

## not solved

- nothing stops an overfilled side from spilling over the divider. there is no fill sensor, and the top of the divider is 80 mm below the rim, so empty the bin before either side gets that high.
- by calculation, items more than about 80 mm thick can catch on the end of the opening and not slide out.
- something thinner than the 8 mm gap under the walls, and moving, could get off the level pan.
- the lid is 568 x 288 x 396 mm. it does not fit a desktop printer, so it needs a large format printer or a print service. there is no split version.
- the pan is open to fingers, and when it tilts its high end rises about 44 mm above the lid.
- the leds are about 300 mm from the pan and are likely too weak to matter in a dim room.
- the arm puts the top of the whole thing about 1.08 m off the floor.

## checked in the model

- no two solids in the assembly, including the stand-in bin, overlap with the pan level.
- the pan and servo horn hit nothing at 15, 30, 45 and 50 degrees either way.
- the lid and everything attached to it lifts straight up without hitting the bin or the divider.
- on a grid of points over the pan floor, none is hidden from the lens position by the lid.

## not checked

- whether items slide off at 45 degrees, pass under the walls and fall into the right side. nothing has been tried with real items.
- whether the mg90s has the torque for heavy items, and whether heavy items dropped on the pan harm the servo or load cell.
- how bags fit around the divider and the walls under the lid, and whether the divider stays upright while a bag is pulled out.
- how bright and even the light on the pan is, and whether room light or glare upsets the camera.
- fit on a real bin, printing, strength, and how much the arm shakes.
- assembly order and tool access, screw lengths and screw heads.
- the servo and load cell wires need extending to reach the head, about half a metre by estimate. longer load cell wires and drag from wires on the cradle could disturb the reading.
- whether a usb plug reaches the board.
- the head is open underneath, the battery has no mount, and nothing is sealed against dirt or spills.

# Desk case

A two-part, screwless case that stands the T5 4.7" board on a desk with the
screen tilted back 65°. The back is a slim plate with a foot (an L seen from
the side), so the case is only as thick as the front part except at the base. It is written in OpenSCAD (`case.scad`); the STLs here
are exported from it with the default settings.

![Renders: front, USB end, exploded, print layout](renders.png)

![The L back: board-side battery pocket, rounded end strips](back_L.png)

| File | What |
| --- | --- |
| `body.stl` | Front frame and walls. Print face-down. |
| `wedge.stl` | The back: plate plus foot with the battery slot. Already standing on its base for printing. |
| `fit_test.stl` | Both ends of the body and the USB end of the back, to check the fit before printing the rest. |
| `case.scad` | Source. Every dimension is a parameter at the top. |

## Printing

- No supports needed for either part. PETG is a good choice for the latch
  arms; PLA works.
- Print the back standing on its base, as exported. The plate leans 25° past
  vertical, which prints without support; the posts inside have sloped
  undersides for the same reason. The battery pocket's roof bridges about 47 mm along the case; its front is open.
- About 15 % infill is plenty.
- Print `fit_test.stl` first. Lay the board screen-down across the two body
  pieces. The USB end should drop between the two corner posts with no side
  play and sit on the corner ledges, with the glass clear of the frame. Plug in a USB-C cable,
  check that the panel's ribbon fold is not pinched, and click the wedge piece
  on and off.

## How the board is held

The e-paper panel is stuck to the board with foam tape and its position varies
by a millimetre or so, so the case holds the board and never touches the glass:

- **The glass floats** 0.7 mm behind the front frame. Nothing comes within
  0.4 mm of anywhere it can be (`m_glass_far`, `m_glass_bot`, `m_glass_usb`).
- **USB end (right, seen from the front):** the board is bare for about 5 mm
  at both corners. A block at each corner grips it there: a ledge in front, a
  clamp post on the wedge behind (with a 0.2 mm crush bump), and a post on the
  top or bottom edge (`y_fit`). Together they set the depth and the
  up/down position in the window. They stay clear of the clear glass tab and
  ribbon in the middle of that end.
- **Far end (left):** the board is bare for 1.5 mm there. A lip from the end
  wall reaches 0.8 mm over it in front, and rest posts on the wedge touch it
  behind. Even with the board pushed fully toward that end, the lip stays
  0.45 mm short of the glass; `case.scad` refuses a lip that would reach it.
  Beside the far latch arm the lip stops short so the arm can still flex.
- **Left/right:** ribs at both short ends touch only the PCB's end faces.
- **Up/down along the length:** the USB-end posts, guides at the buttons and
  guides at the far end all grip the board's top and bottom edges with the same
  fit (`y_fit`), so it sits straight in the window. On the top edge these are
  stops on the wedge behind the board, clear of any glass overhang. The rest
  are loose guides 0.5 mm away.
- Two more posts stop 0.3 mm short of the board's middle; they only catch it if
  the screen is pressed.

![Sections through the USB-end corner blocks, the far end and the top edge](sections.png)

## Assembly

1. Lay the board screen-down in the body, USB end between the corner posts
   and on the corner ledges. The side-button tabs line up with RST, BOOT and
   IO21.
2. Press the wedge on until both ends click. Its clamp posts pin the USB end
   onto the ledges.

To open it, push a paperclip into the pinhole at one end of the wedge, pull
that end back a little, then do the same at the other end.

## Features

- USB-C opening runs the full wall depth at plug-overmould size, so bulky
  cables still seat.
- Flexure tabs for the three side buttons, with engraved labels. The buttons
  sit flush with the board edge; each pusher stops 0.2 mm short of it, and the
  tab is thinned to 1 mm at the hinge so a press bends it only about 2 %.
  Tight guides on both sides of the board at the buttons take the push.
- Plain top wall: the microSD and Grove openings are off (`sd_open`, `grove_open`).
- Window shows the whole active area except about 2 mm (`bezel_usb`, `bezel_top`) at the
  USB end and the top edge, which the bezel covers.
- No opening for the 2×20 header (not fitted). Set `header_slot = true` if you solder one.
- Battery pocket in the foot for a 40 × 31 × 10.3 mm LiPo, open on the board
  side. Drop the battery in before clipping the halves together; the wire runs
  straight to the battery socket. A low ridge at the front edge stops it sliding
  out. Pocket drawn 46.6 × 33.6 × 11.9 mm: about 3 mm per end (for the wires),
  1 mm front/back and 0.5 mm in thickness once printed.
- Recesses for 8 mm stick-on rubber feet.
- Hidden latches: two arms inside the body click into the wedge. From the
  outside only the release pinholes show.

## Adjusting

The board outline and part positions come from LilyGo's
`shell/EPD47-S3.dxf`, and the panel sizes from the ED047TC1 datasheet. Both
are in [LilyGo-EPD47](https://github.com/Xinyuan-LilyGO/LilyGo-EPD47). The
values that depend on the actual board were measured with calipers and sit in
the `MEASURE THESE` block of `case.scad`:

| Parameter | Value | Measured |
| --- | --- | --- |
| `m_stack` | 4.0 | front of glass to PCB back |
| `m_back` | 9.55 | front of glass to top of the battery socket |
| `m_usb_z` | 6.12 | front of glass to centre of the USB-C shell |
| `m_btn_z` | 5.9 | front of glass to centre of the side buttons |
| `m_aa_start` | 9.76 | USB-end PCB edge to the start of the active area |
| `m_glass_far` | 1.5–2 | far-end PCB edge to the glass (measured 1.5) |
| `m_glass_usb` | 5–6 | USB-end PCB edge to the glass, at the corners (from a photo) |
| `m_glass_bot` | 1–2 | bottom PCB edge to the glass (estimated range) |
| `pcb_t` | 1.2 | PCB thickness |

Other useful settings:

| Parameter | Default | Effect |
| --- | --- | --- |
| `tilt` | 65 | screen angle from the desk; 55–75 still prints without supports |
| `heel` | 15 | extra base depth behind the top edge, for stability |
| `cl`, `fit` | 0.25, 0.2 | board and wedge-plate clearance; raise if prints come out tight |
| `bezel_usb`, `bezel_top` | 2, 2 | extra bezel over the screen at the USB end and top edge; 0 shows the full active area |
| `xy_comp` | 0.3 | how much fatter your printer makes posts and ribs, per side; raise if the board won't drop in, lower if it rattles up/down |
| `ypost_top` | 4.2 | how far the USB-end corner blocks run along the board |
| `glass_gap` | 0.7 | air gap between the glass and the front frame |
| `clamp_crush` | 0.2 | crush bump on the USB-end clamps; lower if the wedge is hard to close |
| `far_lip` | 0.8 | how far the far-end lip reaches over the PCB |
| `latch_nub` | 0.8 | catch depth; lower for an easier click |
| `btn_gap` | 0.2 | gap between each button pusher and its button; lower if presses feel vague |
| `latch_play` | 0.05 | how far the halves can move apart once latched; lower is tighter |
| `back_style` | "L" | `"L"` slim back with foot, or `"wedge"` for the original solid triangle |
| `batt` | [40, 31, 10.28] | battery size (length, depth, thickness) for the pocket |
| `batt_cl` | [3, 1, 0.5] | printed clearance per side: ends, depth, thickness |
| `feet` | true | rubber-foot recesses |

Export a part with, for example:

```
openscad -D 'part="body"' -o body.stl case.scad
```

`part` can be `body`, `wedge`, `fit_test`, `print` (both parts laid out),
`assembly` or `exploded`.

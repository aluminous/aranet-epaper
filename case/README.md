# Desk case

A two-part, screwless case that stands the T5 4.7" board on a desk with the
screen tilted back 65°. It is written in OpenSCAD (`case.scad`); the STLs here
are exported from it with the default settings.

![Renders: front, USB end, exploded, print layout](renders.png)

| File | What |
| --- | --- |
| `body.stl` | Front frame and walls. Print face-down. |
| `wedge.stl` | Wedge-shaped back. Already laid on its back face for printing. |
| `fit_test.stl` | The USB end of both parts, to check the fit in ~30 min before printing the rest. |
| `case.scad` | Source. Every dimension is a parameter at the top. |

## Printing

- No supports needed for either part. PETG is a good choice for the latch
  arms; PLA works.
- The wedge is solid: let the slicer fill it (about 15 % infill is plenty).
- Print `fit_test.stl` first. Rest the board screen-down in the body piece,
  plug in a USB-C cable, check that the panel's ribbon fold is not pinched,
  and click the wedge piece on and off.

## Assembly

1. Lay the board screen-down in the body. Ribs centre it; the side-button tabs
   line up with RST, BOOT and IO21.
2. Press the wedge on until both ends click. Posts on the wedge hold the board
   against the front frame.

To open it, push a paperclip into the pinhole at one end of the wedge, pull
that end back a little, then do the same at the other end.

## Features

- USB-C opening runs the full wall depth at plug-overmould size, so bulky
  cables still seat.
- Flexure tabs for the three side buttons, with engraved labels.
- Openings for the microSD slot and both Grove sockets on the top edge.
- Slot behind the 2×20 header, deep enough for a soldered female header.
- Pocket in the wedge for a flat LiPo (72 × 36 × 10 mm, e.g. a 103450 cell),
  next to the battery socket.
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

Other useful settings:

| Parameter | Default | Effect |
| --- | --- | --- |
| `tilt` | 65 | screen angle from the desk; 55–75 still prints without supports |
| `heel` | 15 | extra base depth behind the top edge, for stability |
| `cl`, `fit` | 0.25, 0.2 | board and wedge-plate clearance; raise if prints come out tight |
| `latch_nub` | 0.7 | catch depth; lower for an easier click |
| `batt_pocket` | [72, 36, 10] | LiPo pocket; `[0,0,0]` removes it |
| `feet` | true | rubber-foot recesses |

Export a part with, for example:

```
openscad -D 'part="body"' -o body.stl case.scad
```

`part` can be `body`, `wedge`, `fit_test`, `print` (both parts laid out),
`assembly` or `exploded`.

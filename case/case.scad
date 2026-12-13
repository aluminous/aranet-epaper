// =====================================================================
//  Screwless snap-fit case for the LilyGO T5 4.7" E-Paper (ESP32-S3, V2.3)
//  Two printed parts: BODY (front bezel + walls) and LID (back cover).
//  Two hidden latch arms stand on the inside of the bezel at the short ends,
//  run up inside the end walls and poke ~4 mm past the body's back rim into
//  slots inside the wedge, where a catch clicks into a pocket. Tapered posts on
//  the wedge clamp the PCB so the panel sits against the bezel. Both parts print
//  without supports; the arms are plain vertical walls in the face-down body.
//  To open: push a paperclip into the 2 mm pinhole at each end of the wedge
//  (pressing the catch in) and pull that end of the wedge back a little.
//
//  Board data comes from LilyGO's own files (github Xinyuan-LilyGO/LilyGo-EPD47):
//    shell/EPD47-S3.dxf          -> PCB outline 63.07 x 118.07, part positions
//    datasheet/ED047TC1.pdf p.5  -> panel 62.5 x 113.9 x 0.87, active area
//                                   58.32 x 103.68, 2.1 mm from the plain end,
//                                   8.1 mm from the FPC end, centred in width
//  Before printing, measure the five values in "MEASURE THESE" below with
//  calipers and/or print part="fit_test" (the USB end of both parts, ~20 min).
//
//  Axes (looking at the BACK of the board, like LilyGO's product photo):
//    X = length, x=0 at the USB-C end;  Y = width, +Y = button / SD / Grove edge;
//    Z = depth, z=0 is the front face (print the body face-down).
// =====================================================================

part = "exploded";   // [body, wedge, assembly, exploded, print, fit_test]

/* =================== MEASURE THESE (calipers, board out of any case) ===================
   All heights are measured from the FRONT OF THE GLASS (lay the board screen-down on a
   table and measure height above the table).                                          */
m_stack     = 4.0;   // (1) glass -> PCB back surface                         [measured]
m_back      = 9.55;  // (2) glass -> top of the tallest part on the back      [measured]
                     //     (battery socket; a soldered header pokes into the wedge slot)
m_usb_z     = 7.75 - 3.26/2;  // (3) glass -> centre of the USB-C shell [measured: back 7.75, shell 3.26]
m_btn_z     = 5.9;   // (4) glass -> centre of the side buttons' plungers     [measured]
m_aa_start  = 9.76;  // (5) USB-end PCB edge -> start of the grey active area [measured]
back_clear  = 0.5;   // air gap between the tallest part and the wedge
/* ======================================================================================= */

/* ---------------- Board ---------------- */
pcb_l   = 118.07;
pcb_w   = 63.07;
pcb_t   = 1.6;               // only splits m_stack; the total is what matters
front_h = m_stack - pcb_t;   // panel (0.87) + adhesive tape
back_h  = m_back - m_stack + back_clear;
batt_t  = 0;       // extra room behind the board for a flat LiPo (e.g. 5)

/* ---------------- Panel / window ---------------- */
panel_l  = 113.9;
panel_w  = 62.5;
aa_l = 103.68;  aa_w = 58.32;
aa_x0 = m_aa_start;        // active area start
// The panel's ribbon (FPC) end faces the USB end: datasheet puts the active area 8.12 mm
// in from that edge, so the panel starts ~1.6 mm in and the ribbon folds round the PCB
// edge there, sticking out ~1.6 mm (measured) into the end gap.
panel_x0 = aa_x0 - 8.12;
win_margin = 0.8;          // window bigger than active area on every side

/* ---------------- Edge features (from DXF) ---------------- */
// USB-C on the x=0 end, back side of the PCB
usb_y = 31.535 - 23.74;    // = 7.8 mm from centre-line toward +Y
// The receptacle mouth sits ~3.4 mm inside the outer surface, so the opening goes the
// full wall depth at plug-overmould size: USB-C spec max overmould is 12.35 x 6.5 mm.
// That leaves +/-0.3 mm of misalignment even for the fattest legal plug, and ~2 mm for
// typical slim cables; the metal shell itself (8.4 x 2.6) has ~2.3 mm all round.
usb_w = 13.0;  usb_h = 7.2;  usb_r = 2.6;
usb_chamfer = 0.6;         // outside edge break
usb_zoff = m_usb_z - m_stack;   // receptacle centre behind PCB back surface

// side buttons on the +Y edge, back side: [x centre, label]
buttons = [ [30.84, "RST"], [40.15, "BOOT"], [48.50, "KEY"] ];
btn_zoff  = m_btn_z - m_stack;  // actuator centre behind PCB back surface
btn_inset = 0.6;           // plunger tip stops this far inside the PCB edge

// microSD slot on the +Y edge
sd_x = [54.0, 68.0];  sd_h = 2.6;
// Grove (PH2.0 4-pin) sockets on the +Y edge
grove = [ [70.3, 91.0] ];   // both sockets share one opening
// 2x20 header (behind the board along the -Y edge): open slot in the lid
header_slot = true;
hdr_x = [41.3, 92.8];  hdr_y = [31.535 - 61.9, 31.535 - 57.1];

// ribbon fold at the USB end: Y range it occupies in the end gap
fpc_y = [-14.3, 14.3];   // measured: centred, 28.6 mm; nothing else sits in the end gap here

/* ---------------- Case ---------------- */
wall   = 2.0;
face_t = 1.4;    // bezel thickness
lid_t  = 2.0;
cl     = 0.25;   // board clearance per side
pocket = 2.2;    // free gap beside the board (button plungers / ribs live here)
r_out  = 3.0;
fit    = 0.2;    // lid clearance per side

/* ---------------- End latches (body -> wedge) ---------------- */
latch_ys   = [-23, -8];  // arm centre (Y) at [USB end, far end]; USB end sits below the ribbon fold
latch_w    = 14;    // arm width
latch_t    = 1.5;   // arm thickness
latch_gap0 = 0.4;   // gap between arm and end wall (must not fuse when printed)
latch_stub = 4.0;   // how far the arm pokes past the body's back rim
latch_nub  = 0.7;   // catch depth (= how far the paperclip pushes it)
latch_nubw = 10;    // catch width
pin_d      = 2.0;   // release pinhole
// board-centring ribs: long sides [x, side], short ends [y, end]
ribs_side = [ [21,1], [96,1], [113,1], [5,-1], [38,-1], [82,-1], [113,-1] ];
ribs_end  = [ [19,0], [28,0], [-29.5,1], [29.5,1] ];   // USB-end ribs clear of the ribbon (Y +-15.3)
// clamp posts on the wedge (spots on the PCB back that are clear of parts in the DXF)
posts = [ [2.5, 29], [2.5, -29], [115.5, 29], [115.5, -29], [96, 29], [34, -29.5] ];

/* ---------------- Wedge stand (replaces the flat lid) ---------------- */
tilt   = 65;     // screen angle from the desk, degrees (55..75 prints well)
heel   = 15;     // extra base depth behind the top edge, for stability
feet   = true;   // recesses for 8 mm stick-on rubber feet
batt_pocket = [72, 36, 10];   // LiPo pocket (x, y, depth) behind the lid; [0,0,0] = none
batt_pos    = [28, -20];      // pocket corner (x, y); sits over the battery socket
hdr_recess  = 7;              // room for header pins poking through the lid

$fn = 40;
assert(latch_ys[0] + latch_w/2 < fpc_y[0] - 1, "USB-end latch overlaps the ribbon fold");
eps = 0.01;

/* ---------------- Derived ---------------- */
z_pcb   = face_t + front_h;
z_pcbb  = z_pcb + pcb_t;
z_lidin = z_pcbb + back_h + batt_t;
z_top   = z_lidin + lid_t;
cav_x0  = -cl - pocket;
cav_l   = pcb_l + 2*(cl + pocket);
cav_w   = pcb_w + 2*(cl + pocket);
out_l   = cav_l + 2*wall;
out_w   = cav_w + 2*wall;
nub_z   = face_t + 1.3 + nub_h/2;

module rbox(l, w, h, r) {
  hull() for (i=[r, l-r], j=[r, w-r]) translate([i, j, 0]) cylinder(r=r, h=h);
}

/* ============================ BODY ============================ */
module body() {
  difference() {
    translate([cav_x0 - wall, -out_w/2, 0]) rbox(out_l, out_w, z_top, r_out);
    translate([cav_x0, -cav_w/2, face_t]) cube([cav_l, cav_w, z_top]);

    // display window, chamfered toward the viewer
    wl = aa_l + 2*win_margin;  ww = aa_w + 2*win_margin;
    translate([aa_x0 + aa_l/2, 0, 0]) hull() {
      translate([0,0,face_t/2]) cube([wl, ww, face_t + 2*eps], center=true);
      translate([0,0,-eps]) cube([wl + 2*face_t, ww + 2*face_t, eps], center=true);
    }

    // USB-C
    uz = z_pcbb + usb_zoff;
    translate([cav_x0 - wall - eps, usb_y, uz]) rotate([0,90,0]) {
      linear_extrude(wall + 2*eps) offset(r=usb_r) offset(delta=-usb_r) square([usb_h, usb_w], center=true);
      hull() {
        linear_extrude(eps) offset(r=usb_r + usb_chamfer) offset(delta=-usb_r) square([usb_h, usb_w], center=true);
        translate([0,0,usb_chamfer]) linear_extrude(eps) offset(r=usb_r) offset(delta=-usb_r) square([usb_h, usb_w], center=true);
      }
    }

    // +Y edge openings: microSD (with thumb notch) and Grove sockets
    edge_cut(sd_x, z_pcbb - 0.3, sd_h + 0.3);
    translate([(sd_x[0]+sd_x[1])/2, cav_w/2 + wall, z_pcbb + sd_h/2])
      rotate([90,0,0]) cylinder(d=9, h=1.2, center=true);
    for (g = grove) edge_cut(g, z_pcbb - 0.3, z_top);

    // button flexure slots
    for (b = buttons) btn_slot(b[0]);


    // lead-in chamfer for the lid
    translate([cav_x0, -cav_w/2, z_top - 0.5]) hull() {
      cube([cav_l, cav_w, 0.5 + eps]);
      translate([-0.5,-0.5,0.5]) cube([cav_l+1, cav_w+1, eps]);
    }
    // button labels engraved on the outside wall
    for (b = buttons)
      translate([b[0], cav_w/2 + wall - 0.4, z_top - 1.6]) rotate([90,0,180])
        linear_extrude(1) text(b[1], size=1.6, halign="center", font="Liberation Sans:style=Bold");
  }
  // centring ribs (front zone + PCB edge only, never behind the board)
  rh = z_pcbb - face_t;
  for (r = ribs_side) translate([r[0] - 1, r[1] > 0 ? pcb_w/2 + cl : -cav_w/2, face_t])
    cube([2, pocket, rh]);
  for (r = ribs_end) translate([r[1] == 0 ? cav_x0 : pcb_l + cl, r[0] - 1, face_t])
    cube([pocket, 2, rh]);
  for (b = buttons) btn_tab(b[0]);
  for (e = [0, 1]) latch_arm(e);
}

// latch arm on end e (0 = USB end, 1 = far end). It stands on the bezel in the
// gap between end wall and PCB, so it bends over its full ~12 mm length
// (about 0.7 % strain at full catch depth) while only the last 4 mm is exposed.
function end_x(e) = e == 0 ? cav_x0 - wall : cav_x0 + cav_l + wall;   // outer face
module at_end(e) translate([end_x(e), 0, 0]) mirror([e, 0, 0]) children(); // +x = inward
la0 = wall + latch_gap0;                 // arm outer face, from the case's outer face
lzc = z_top + 1.0;                       // catch face height
module xz_prism(y0, w, pts) translate([0, y0, 0]) rotate([90,0,0]) mirror([0,0,1]) linear_extrude(w) polygon(pts);
module latch_arm(e) at_end(e) {
  translate([la0, latch_ys[e] - latch_w/2, face_t - eps]) cube([latch_t, latch_w, z_top + latch_stub - face_t + eps]);
  // catch on the outer face: flat 0.7 mm ledge toward the body, ramp toward the tip
  xz_prism(latch_ys[e] - latch_nubw/2, latch_nubw,
    [[la0 + eps, lzc], [la0 - latch_nub, lzc], [la0 - latch_nub, lzc + 0.8], [la0 + eps, lzc + 2.8]]);
}

/* ============================ WEDGE ============================
   A plate that drops into the back of the body is the front face of a
   triangular prism. Cross-section (Y,z): P0 = bottom edge on the desk,
   P1 = top edge, B = back corner on the desk.                        */
W_  = out_w;
P0  = [-W_/2, z_top];
P1  = [ W_/2, z_top];
D   = [cos(tilt), sin(tilt)];                  // desk direction from P0
B   = P0 + (W_*cos(tilt) + heel) * D;
back_ang = atan2(B[1]-P1[1], B[0]-P1[0]);     // direction of the back face
module wedge_solid() {
  intersection() {
    translate([cav_x0 - wall, 0, 0]) rotate([90,0,90])
      linear_extrude(out_l) polygon([P0, P1, B]);
    // same rounded corners as the body outline
    translate([cav_x0 - wall, -out_w/2, z_top - eps]) rbox(out_l, out_w, 200, r_out);
  }
}
module wedge() {
  lw = cav_w - 2*fit;  ll = cav_l - 2*fit;
  difference() {
    union() {
      translate([cav_x0 + fit, -lw/2, z_lidin]) rbox(ll, lw, lid_t + eps, 0.8);
      wedge_solid();
    }
    if (header_slot)
      translate([hdr_x[0], hdr_y[0], z_lidin - 2]) cube([hdr_x[1]-hdr_x[0], hdr_y[1]-hdr_y[0], lid_t + 2 + hdr_recess]);
    if (batt_pocket[2] > 0)
      translate([batt_pos[0], batt_pos[1], z_lidin - 1])
        rbox(batt_pocket[0], batt_pocket[1], lid_t + 1 + batt_pocket[2], 2);
    for (e = [0, 1]) latch_recess(e);
    if (feet) for (x = [cav_x0 + 10, cav_x0 + cav_l - 10], f = [0.2, 0.8])
      translate([x, 0, 0]) translate([0, P0[0] + f*(B[0]-P0[0]), P0[1] + f*(B[1]-P0[1])])
        rotate([-(90 - tilt), 0, 0]) translate([0,0,-0.5]) rotate([-90,0,0]) cylinder(d=8.6, h=2, center=true);
  }
  // tapered clamp posts: 6 mm square at the root, 3 mm at the tip
  for (p = posts) translate([p[0], p[1], z_pcbb + 0.05])
    hull() {
      translate([-1.5, -1.5, 0]) cube([3, 3, eps]);
      translate([-3, -3, z_lidin - z_pcbb - 0.05]) cube([6, 6, eps]);
    }
}
module latch_recess(e) at_end(e) {
  // slot the arm slides into (room behind it to flex inward)
  translate([la0 - 0.25, latch_ys[e] - latch_w/2 - 0.3, z_lidin - 1])
    cube([latch_t + 0.25 + 0.9, latch_w + 0.6, z_top + latch_stub + 0.4 - z_lidin + 1]);
  // pocket the catch clicks into
  translate([la0 - latch_nub - 0.15, latch_ys[e] - latch_nubw/2 - 0.3, lzc - 0.1])
    cube([latch_nub + 0.15 + eps, latch_nubw + 0.6, 3.0]);
  // release pinhole through the end face, with a small countersink
  translate([0, latch_ys[e], lzc + 1.2]) rotate([0, 90, 0]) {
    translate([0,0,-1]) cylinder(d=pin_d, h=la0 + 1);
    translate([0,0,-1]) cylinder(d1=pin_d + 2.6, d2=pin_d, h=1.0 + 0.6);
  }
}
// print orientation: back face flat on the bed
module wedge_print()
  rotate([-back_ang, 0, 0]) translate([0, -P1[0], -P1[1]]) wedge();
// display orientation: base on the desk
module on_desk(z_lift = 0)
  rotate([0, 180, 0]) rotate([-tilt, 0, 0]) translate([0, -P0[0], -P0[1]]) children();

/* ======================== Board mock-up ======================== */
function Y(dx) = 31.535 - dx;          // DXF x -> case Y
module part_dxf(x0, x1, y0, y1, h, c) // DXF bbox (x across, y along, negative) -> back side box
  color(c) translate([-y1, Y(x1), z_pcbb]) cube([y1 - y0, x1 - x0, h]);
module board_mock() {
  color("#1a1a1a") difference() {
    translate([0, -pcb_w/2, z_pcb]) cube([pcb_l, pcb_w, pcb_t]);
    translate([8.31, -pcb_w/2 - 1, z_pcb - 1]) cube([20.04, 8.24, 4]);   // antenna notch
  }
  color("WhiteSmoke") translate([panel_x0, -panel_w/2, face_t]) cube([panel_l, panel_w, front_h - 0.2]);
  color("#cfd3c8") translate([aa_x0, -aa_w/2, face_t - 0.02]) cube([aa_l, aa_w, 0.05]);
  color("#c08a2c") translate([-1.6, fpc_y[0], face_t]) cube([1.6, fpc_y[1] - fpc_y[0], z_pcbb - face_t + 0.4]); // FPC fold
  part_dxf(35.59, 61.41, -28.03, -8.34, 3.1, "silver");        // ESP32-S3 module
  part_dxf(18.92, 28.56, -6.39,  1.05, 3.2, "gainsboro");      // USB-C
  part_dxf(22.72, 31.97, -38.75, -30.50, 6.0, "white");        // battery PH2.0
  part_dxf(0.57, 15.75, -68.39, -53.53, 1.9, "silver");        // microSD
  part_dxf(0.96, 6.22, -90.50, -81.52, 6.0, "white");          // Grove
  part_dxf(0.94, 6.20, -79.74, -70.76, 6.0, "white");          // Grove
  part_dxf(57.33, 61.67, -92.05, -41.99, 2.5, "#222");         // 2x20 header
  part_dxf(7.90, 18.74, -110.92, -98.39, 1.5, "#333");         // panel FPC connector
  for (b = [[1.12,3.58,-42.52,-37.77],[0.91,3.36,-33.21,-28.46],[1.12,3.57,-50.88,-46.13]])
    part_dxf(b[0], b[1], b[2], b[3], 3.4, "#888");             // side buttons
}

/* ============================ Output ============================ */
if (part == "body")     body();
if (part == "wedge")    wedge_print();
if (part == "assembly") on_desk() { color("#5b6b7a") body(); color("#f39c12") wedge(); board_mock(); }
if (part == "exploded") on_desk() {
  color("#5b6b7a") translate([0,0,-40]) body();
  translate([0,0,-22]) board_mock();
  color("#f39c12") wedge();
}
// fit test: the USB end of both parts (USB opening, end ribs, latch + pinhole,
// panel lip). Rest the real board in it, screen-down, to check the port lines up.
fit_x = 16;
if (part == "fit_test") {
  intersection() { body(); translate([-20, -60, -1]) cube([20 + fit_x, 120, 100]); }
  translate([0, out_w + 8, 0]) intersection() {
    wedge_print(); translate([-20, -60, -1]) cube([20 + fit_x, 200, 100]);
  }
}
if (part == "print") {
  body();
  translate([0, out_w + 8, 0]) wedge_print();
}

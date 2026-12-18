// =====================================================================
//  Screwless snap-fit case for the LilyGO T5 4.7" E-Paper (ESP32-S3, V2.3)
//  Two printed parts: BODY (front bezel + walls) and LID (back cover).
//  Two hidden latch arms stand on the inside of the bezel at the short ends,
//  run up inside the end walls and poke ~4 mm past the body's back rim into
//  slots inside the wedge, where a catch clicks into a pocket. The glass never
//  touches the case: it floats 0.7 mm behind the front frame. At the USB end the PCB
//  is bare for ~5 mm at both corners; corner blocks there grip it front, back and on
//  its top/bottom edges, setting depth and up/down position. The far end just rests
//  sits on a narrow lip from the end wall, with rest posts behind. Both parts print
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
// (6) where the glass sits on the board, seen from the front (USB end on the right).
//     It is stuck on with foam tape, so give a range: the case keeps clear of all of it.
m_glass_far = [1.5, 2.0]; // far-end PCB edge -> glass edge, min..max       [measured 1.5]
m_glass_bot = [1, 2];  // bottom PCB edge (header side) -> glass edge, min..max [estimated]
m_glass_usb = [5, 6];  // USB-end PCB edge -> glass, at the two CORNERS    [photo, 5.3-5.7]
glass_tab_y = 20.5;    // half-width of the clear glass tab (+ ribbon) in the middle of
                       // the USB end, which comes to ~3.4 mm from the edge  [photo]
back_clear  = 0.5;   // air gap between the tallest part and the wedge
glass_gap   = 0.7;   // air gap between the glass and the front frame: the glass never carries load
glass_clear = 0.4;   // minimum distance from any case part to anywhere the glass can be
/* ======================================================================================= */

/* ---------------- Board ---------------- */
pcb_l   = 118.07;
pcb_w   = 63.07;             // DXF; measured 63.04
pcb_t   = 1.2;               // [measured] only splits m_stack; the total is what matters
front_h = m_stack - pcb_t;   // panel (0.87) + adhesive tape
back_h  = m_back - m_stack + back_clear;
batt_t  = 0;       // extra room behind the board for a flat LiPo (e.g. 5)

/* ---------------- Panel / window ---------------- */
panel_l  = 113.9;
panel_w  = 62.5;
aa_l = 103.68;  aa_w = 58.32;
aa_x0 = m_aa_start;        // active area start
// The panel's ribbon (FPC) end faces the USB end and folds round the PCB edge there,
// sticking out ~1.6 mm (measured) into the end gap.
// Where the glass can be (keep-out box, PCB coordinates), from measurement (6):
glass_x0 = pcb_l - m_glass_far[1] - panel_l;          // lowest  X it can start at
glass_x1 = pcb_l - m_glass_far[0];                    // highest X it can end at
glass_y0 = -pcb_w/2 + m_glass_bot[0];                 // lowest  Y (bottom edge)
glass_y1 = -pcb_w/2 + m_glass_bot[1] + panel_w;       // highest Y (may overhang the top)
panel_x0 = pcb_l - (m_glass_far[0] + m_glass_far[1])/2 - panel_l;     // nominal, for renders
panel_y0 = -pcb_w/2 + (m_glass_bot[0] + m_glass_bot[1])/2;            // nominal, for renders
aa_cy    = panel_y0 + panel_w/2;  // screen sits off-centre toward the top edge
win_margin   = 0.8;               // window bigger than the active area (along X)
win_margin_y = 0.8 + (m_glass_bot[1] - m_glass_bot[0])/2;  // plus the position spread
// extra bezel, covering the screen edge, on the USB end and the top (+Y) edge
bezel_usb = 2.0;
bezel_top = 2.0;
win_x = [aa_x0 - win_margin + bezel_usb, aa_x0 + aa_l + win_margin];   // window edges
win_y = [aa_cy - aa_w/2 - win_margin_y, aa_cy + aa_w/2 + win_margin_y - bezel_top];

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
btn_gap   = 0.2;           // plunger tip stops this far OUTSIDE the PCB edge: the
                           // buttons are flush with the edge [measured]
tab_t     = 1.0;           // flexure tab thickness at the hinge (wall is 2.0)
// TIGHT Y GUIDES (y_fit) on both long sides: at the buttons, so a press clicks the
// button instead of pushing the board away, and at the far (left) end, so that end
// cannot drift up/down. Bottom side: ribs on the body. Top side: stops on the wedge,
// behind the PCB (the glass may overhang that edge); at the buttons they sit between
// the plungers. The USB-end corner posts are the third pair.
tight_bot = [36, 46, 113];
tight_top = [35.5, 44.3, 106];

// microSD slot on the +Y edge
sd_open = false;            // opening in the wall for the card (off: card stays inside)
sd_x = [54.0, 68.0];  sd_h = 2.6;
// Grove (PH2.0 4-pin) sockets on the +Y edge
grove_open = false;         // opening in the wall for both sockets
grove = [ [70.3, 91.0] ];   // both sockets share one opening
// 2x20 header (behind the board along the -Y edge): open slot in the lid
header_slot = false;   // no header fitted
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
latch_nub  = 0.8;   // catch depth (= how far the paperclip pushes it)
latch_play = 0.05;  // how far the halves can move apart once latched (smaller = tighter)
latch_nubw = 10;    // catch width
pin_d      = 2.0;   // release pinhole
// UP/DOWN (Y) LOCATION: two corner posts at the USB end, beside the PCB's top and
// bottom edges, where there is no glass at all (glass starts at X >= glass_x0). They run
// from the front frame to the PCB back, grip the PCB edges with y_fit clearance, and
// reach into the end gap (square board corners). [x1] = how far along the board.
ypost_top = 4.2;    // must end short of the glass at the corner (asserted)
ypost_bot = 5.0;    // the glass never reaches the bottom edge, so this one can be longer
// CORNER LEDGES in front of the PCB at the USB end: [x0, x1, y0, y1]. They and the Y
// posts form one block per corner; clamp posts on the wedge press the PCB onto them.
ledges = [ [0, ypost_top, glass_tab_y + 1,  pcb_w/2],
           [0, ypost_top, -pcb_w/2, -glass_tab_y - 1] ];
// LIP in front of the PCB along the far end, sticking out from the end wall: how far
// it reaches over the PCB (0 = none). It must stay glass_clear short of the glass even
// with the board pushed cl toward that end (asserted). Beside the far latch arm it stops
// short of the arm so the arm stays free to flex.
far_lip = 0.8;
far_lip_arm_gap = 0.4;   // gap between the lip and the latch arm
xy_comp   = 0.3;    // printed posts/ribs come out this much fatter per side than drawn
                    // (fit test: the USB-end slot looked ~0.5 mm too small). Tune it.
y_fit     = 0.1 + xy_comp;   // drawn clearance per side at every tight Y fit
guide_cl  = 0.5;    // everything else along the long sides is a loose guide only
// loose guides on the bottom (-Y) side [x, side]. None on the top side: the glass may
// overhang that edge; stops on the wedge (top_stops) sit behind the PCB there instead.
ribs_side = [ [82,-1] ];   // loose (tight_bot covers X ~36-46 and the far end)
ribs_end  = [ [19,0], [28,0], [-29.5,1], [29.5,1] ];   // USB-end ribs clear of the ribbon (Y +-15.3)
// CLAMP posts on the wedge: the two at the USB end press the bare PCB onto the corner
// ledges (with a crush bump); the far-end ones are rests that just touch the PCB back.
// [tip x0, x1, y0, y1, root x0, x1, y0, y1]
clamps = [ [0.2, 4.0,  22,  30,   0.6, 5.0,  21.5,  30.5],
           [0.2, 4.0, -30, -22,   0.6, 5.0, -30.5, -21.5],
           [116.8, 118.6,  23,  27,   116.3, 118.6,  22.5,  27.5],
           [116.8, 118.6,   6,  10,   116.3, 118.6,   5.5,  10.5],
           [116.8, 118.6, -27, -23,   116.3, 118.6, -27.5, -22.5] ];
clamp_crush = 0.2;   // crush bump on the USB-end clamps: snug fit despite print tolerance
// BACKSTOPS: posts that stop short of the PCB, only catching it if the screen is pressed
backstops = [ [96, 29], [59, -18] ];   // (the lower one sits above the header, clear of the battery opening)
backstop_gap = 0.3;
// TOP STOPS on the wedge: tabs beside the PCB's top edge, behind the glass, so the board
// cannot slide toward the top edge. [x centre]
top_stops = [10];   // loose (tight_top covers the rest)

/* ---------------- Wedge stand (replaces the flat lid) ---------------- */
tilt   = 65;     // screen angle from the desk, degrees (55..75 prints well)
heel   = 15;     // extra base depth behind the top edge, for stability
feet   = true;   // recesses for 8 mm stick-on rubber feet
back_style = "L";   // "L": slim back plate + foot with a battery slot (prints on its base)
                    // "wedge": the original solid triangle (prints on its back)
// ---- L back ----
batt       = [40, 31, 10.28];  // LiPo: length (along the case), depth (along the desk), thickness
batt_cl    = [3, 1, 0.5];      // clearance per side, as printed (xy_comp is added): ends (wires), depth, thickness
batt_ridge = 0.7;              // retaining ridge height at the pocket front (drawn)
batt_u0    = 12.5;             // slot front, measured along the desk from the front foot edge
foot_floor = 1.6;              // slot floor thickness
foot_roof  = 1.8;              // slot roof thickness
foot_wall  = 2.5;              // slot back wall
rail_w     = 7;                // end rails: width along the case (each holds a latch slot)
rail_t     = 6;                // how far they stand behind the body
rail_top   = 2;                // Y where the rails' rounded tops start
batt_x0    = 6;                // battery position along the case (clear of the USB-end clamps)
// ---- wedge back ----
batt_pocket = [72, 36, 10];   // LiPo pocket (x, y, depth) behind the lid; [0,0,0] = none
batt_pos    = [28, -20];      // pocket corner (x, y); sits over the battery socket
hdr_recess  = 7;              // room for header pins poking through the lid

$fn = 40;
assert(latch_ys[0] + latch_w/2 < fpc_y[0] - 1, "USB-end latch overlaps the ribbon fold");
// the top Y post must end before the glass can start (it may overhang the top edge)
assert(ypost_top < m_glass_usb[0] - glass_clear, "USB-end corner block reaches the glass");
for (l = ledges) assert(l[1] < m_glass_usb[0] - glass_clear && min(abs(l[2]), abs(l[3])) > glass_tab_y,
                        str("ledge ", l, " is too close to the glass"));
assert(far_lip == 0 || far_lip + cl < m_glass_far[0] - glass_clear,
       "far_lip would reach the glass: measure m_glass_far first");
assert(-pcb_w/2 < glass_y0 - glass_clear, "glass reaches the bottom edge");
eps = 0.01;

/* ---------------- Derived ---------------- */
z_glass = face_t + glass_gap;          // front of the glass
z_pcb   = z_glass + front_h;
z_pcbb  = z_pcb + pcb_t;
z_lidin = z_pcbb + back_h + batt_t;
z_top   = z_lidin + lid_t;
cav_x0  = -cl - pocket;
cav_l   = pcb_l + 2*(cl + pocket);
cav_w   = pcb_w + 2*(cl + pocket);
out_l   = cav_l + 2*wall;
out_w   = cav_w + 2*wall;

module rbox(l, w, h, r) {
  hull() for (i=[r, l-r], j=[r, w-r]) translate([i, j, 0]) cylinder(r=r, h=h);
}

/* ============================ BODY ============================ */
module body() {
  difference() {
    translate([cav_x0 - wall, -out_w/2, 0]) rbox(out_l, out_w, z_top, r_out);
    translate([cav_x0, -cav_w/2, face_t]) cube([cav_l, cav_w, z_top]);

    // display window, chamfered toward the viewer
    wl = win_x[1] - win_x[0];  ww = win_y[1] - win_y[0];
    translate([(win_x[0] + win_x[1])/2, (win_y[0] + win_y[1])/2, 0]) hull() {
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
    if (sd_open) {
      edge_cut(sd_x, z_pcbb - 0.3, sd_h + 0.3);
      translate([(sd_x[0]+sd_x[1])/2, cav_w/2 + wall, z_pcbb + sd_h/2])
        rotate([90,0,0]) cylinder(d=9, h=1.2, center=true);
    }
    if (grove_open) for (g = grove) edge_cut(g, z_pcbb - 0.3, z_top);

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
  for (r = ribs_side) translate([r[0] - 1, -cav_w/2, face_t])
    cube([2, pocket + cl - guide_cl, rh]);
  for (x = tight_bot) translate([x - 1, -cav_w/2, face_t])
    cube([2, pocket + cl - y_fit, rh]);
  // corner ledges in front of the PCB (USB end) and the optional far-end lip
  for (l = ledges) translate([l[0], l[2], face_t - eps]) cube([l[1]-l[0], l[3]-l[2], z_pcb - face_t + eps]);
  if (far_lip > 0) {
    arm_in = cav_x0 + cav_l - latch_gap0 - latch_t;          // inner face of the far arm
    ay = [latch_ys[1] - latch_w/2 - 1, latch_ys[1] + latch_w/2 + 1];
    // strip on the bezel under the PCB end, stopping short of the arm
    translate([pcb_l - far_lip, -cav_w/2, face_t - eps])
      cube([arm_in - far_lip_arm_gap - (pcb_l - far_lip), cav_w, z_pcb - face_t + eps]);
    // tied into the end wall everywhere except beside the arm
    for (yy = [[-cav_w/2, ay[0]], [ay[1], cav_w/2]])
      translate([pcb_l - far_lip, yy[0], face_t - eps]) cube([cav_x0 + cav_l - (pcb_l - far_lip) + eps, yy[1] - yy[0], z_pcb - face_t + eps]);
  }
  // Y posts at the USB-end corners (the only tight fit across the width)
  for (s = [1, -1]) {
    x1 = s > 0 ? ypost_top : ypost_bot;
    translate([cav_x0, s > 0 ? pcb_w/2 + y_fit : -cav_w/2, face_t - eps])
      cube([x1 - cav_x0, pocket + cl - y_fit, rh + eps]);
  }
  for (r = ribs_end) translate([r[1] == 0 ? cav_x0 : pcb_l + cl, r[0] - 1, face_t])
    cube([pocket, 2, rh]);
  for (b = buttons) btn_tab(b[0]);
  for (e = [0, 1]) latch_arm(e);
}

// +Y edge opening (microSD, Grove)
module edge_cut(xr, z0, h)
  translate([xr[0], cav_w/2 - eps, z0]) cube([xr[1] - xr[0], wall + 2*eps, h]);

// button flexures: a U-slot in the +Y wall frees a tab hinged toward the front face;
// a plunger on its inside reaches across the pocket to the button
tab_w = 4.5;
module btn_slot(x) {
  zc = z_pcbb + btn_zoff;
  z0 = face_t + 0.2;               // hinge end (toward the front face)
  z1 = zc + 2.0;                   // free end
  translate([x, cav_w/2 + wall/2, 0]) difference() {
    translate([-tab_w/2 - 0.5, -wall/2 - eps, z0]) cube([tab_w + 1, wall + 2*eps, z1 - z0 + 0.5]);
    translate([-tab_w/2, -wall/2 - 1, z0 - eps]) cube([tab_w, wall + 2, z1 - z0 + eps]);
  }
  // thin the tab from the inside between the hinge and the plunger, so it bends gently
  translate([x - tab_w/2, cav_w/2 - eps, z0]) cube([tab_w, wall - tab_t + eps, zc - 0.9 - z0]);
}
module btn_tab(x) {
  zc = z_pcbb + btn_zoff;
  y_in = pcb_w/2 + btn_gap;
  translate([x - 1.2, y_in, zc - 0.9]) cube([2.4, cav_w/2 - y_in + 0.01, 1.8]);
  translate([x, cav_w/2 + wall - 0.05, zc]) scale([1, 0.45, 1]) sphere(d=2.4);  // grip dot (off the face plane)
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
// ---- L back geometry, in (Y, z) of the cross-section. Desk coordinates: u along the
// desk from P0 (front foot edge, the body's back-bottom edge), h up from the desk.
Nv = [sin(tilt), -cos(tilt)];
function dk(u, h) = P0 + u*D + h*Nv;
batt_g = batt_cl + [1,1,1]*xy_comp;        // drawn clearance per side [x, depth, thickness]
batt_h = batt[2] + 2*batt_g[2];            // pocket height
batt_d = batt[1] + 2*batt_g[1];            // pocket depth (along the desk)
batt_l = batt[0] + 2*batt_g[0];            // pocket length (along the case)
foot_h = foot_floor + batt_h + foot_roof;
foot_l = batt_u0 + batt_d + foot_wall;
x_out0 = cav_x0 - wall;  x_out1 = cav_x0 + cav_l + wall;     // outer end faces
module above_desk_2d() polygon([dk(-80, 0), dk(200, 0), dk(200, 200), dk(-80, 200)]);
module foot_2d() hull() {
  translate(P0) square(0.01);
  translate(dk(foot_l - 1, 1)) circle(r = 1);
  translate(dk(foot_l - 4, foot_h - 4)) circle(r = 4);
  translate(P0 + [foot_h / sin(tilt), 0]) square(0.01);
}
module rail_2d()   // foot + raised end rail, with a fillet where they meet
  offset(r = -3) offset(delta = 3) union() {
    foot_2d();
    intersection() {
      union() {   // full-round top (radius = rail thickness)
        polygon([[P0[0] - 20, z_top], [rail_top, z_top], [rail_top, z_top + rail_t], [P0[0] - 20, z_top + rail_t]]);
        intersection() { translate([rail_top, z_top]) circle(r = rail_t, $fn = 64);
                         translate([rail_top, z_top]) square(rail_t); }
      }
      above_desk_2d();
    }
  }
module x_extrude(x0, x1) translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(x1 - x0) children();
module back_L_solid() intersection() {
  union() {
    x_extrude(x_out0, x_out1) intersection() { foot_2d(); above_desk_2d(); }
    for (r = [[x_out0, x_out0 + rail_w], [x_out1 - rail_w, x_out1]]) x_extrude(r[0], r[1]) rail_2d();
  }
  translate([x_out0, -out_w/2, z_top - eps]) rbox(out_l, out_w, 200, r_out);
}
module batt_slot() {   // pocket in the foot, loaded from the board side before the halves clip together
  x1 = batt_x0 + batt_l;
  difference() {
    // the pocket plus the way in: swept forward along the desk, out through the plate
    x_extrude(batt_x0, x1) polygon([dk(-12, foot_floor), dk(batt_u0 + batt_d, foot_floor),
                                    dk(batt_u0 + batt_d, foot_floor + batt_h), dk(-12, foot_floor + batt_h)]);
    // soft ridge on the floor at the pocket front: the battery clicks past it and stays put
    x_extrude(batt_x0 - 1, x1 + 1) polygon([dk(batt_u0 - 1.5, 0), dk(batt_u0, 0),
                                            dk(batt_u0, foot_floor + batt_ridge), dk(batt_u0 - 1.5, foot_floor + batt_ridge)]);
  }
}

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
      if (back_style == "L") back_L_solid(); else wedge_solid();
    }
    if (header_slot)
      translate([hdr_x[0], hdr_y[0], z_lidin - 2]) cube([hdr_x[1]-hdr_x[0], hdr_y[1]-hdr_y[0], lid_t + 2 + hdr_recess]);
    if (back_style == "L") batt_slot();
    else if (batt_pocket[2] > 0)
      translate([batt_pos[0], batt_pos[1], z_lidin - 1])
        rbox(batt_pocket[0], batt_pocket[1], lid_t + 1 + batt_pocket[2], 2);
    for (e = [0, 1]) latch_recess(e);
    if (feet && back_style == "L") for (x = [cav_x0 + 10, cav_x0 + cav_l - 10], u = [6, foot_l - 6])
      translate([x, dk(u, 0)[0], dk(u, 0)[1]]) rotate([180 + tilt, 0, 0]) cylinder(d=8.6, h=1.0, center=true);
    if (feet && back_style != "L") for (x = [cav_x0 + 10, cav_x0 + cav_l - 10], f = [0.2, 0.8])
      translate([x, 0, 0]) translate([0, P0[0] + f*(B[0]-P0[0]), P0[1] + f*(B[1]-P0[1])])
        rotate([-(90 - tilt), 0, 0]) translate([0,0,-0.5]) rotate([-90,0,0]) cylinder(d=8.6, h=2, center=true);
  }
  // clamp / rest posts, tapered toward the tip. Printed on its base, the -Y side of
  // every post faces down, so the root reaches further toward -Y (sloped underside).
  ylim = -lw/2 + 0.5;
  lean = back_style == "L" ? 4 : 0;
  for (c = clamps) {
    hull() {
      translate([c[0], c[2], z_pcbb]) cube([c[1]-c[0], c[3]-c[2], eps]);
      ry0 = max(ylim, min(c[6], c[2] - lean));
      translate([c[4], ry0, z_lidin - eps]) cube([c[5]-c[4], c[7]-ry0, 2*eps]);
    }
    if (clamp_crush > 0 && c[0] < pcb_l/2)
      translate([(c[0]+c[1])/2 - 0.5, c[2] + 0.5, z_pcbb - clamp_crush]) cube([1, c[3]-c[2]-1, clamp_crush + eps]);
  }
  // backstops: stop short of the PCB
  for (p = backstops) hull() {
    translate([p[0] - 1.5, p[1] - 1.5, z_pcbb + backstop_gap]) cube([3, 3, eps]);
    ry0 = max(ylim, p[1] - 3 - lean);
    translate([p[0] - 3, ry0, z_lidin - eps]) cube([6, p[1] + 3 - ry0, 2*eps]);
  }
  // top stops: beside the PCB top edge, from just behind the PCB front back to the plate
  // (L: the part behind the PCB leans 3 mm over the board so its underside prints)
  for (t = concat([for (x = top_stops) [x, guide_cl]], [for (x = tight_top) [x, y_fit]])) {
    yt = pcb_w/2 + t[1];  yo = cav_w/2 - fit - 0.1;
    if (back_style == "L") {
      // 3 mm wide: the ones between the buttons must clear the button housings
      translate([t[0] - 1.5, yt, z_pcb + 0.2]) cube([3, 1.6, z_pcbb + 0.4 - (z_pcb + 0.2)]);
      hull() {
        translate([t[0] - 1.5, yt, z_pcbb + 0.4 - eps]) cube([3, 1.6, eps]);
        translate([t[0] - 1.5, yt - 3, z_lidin - eps]) cube([3, yo - (yt - 3), 2*eps]);
      }
    } else hull() {
      translate([t[0] - 2, yt, z_pcb + 0.2]) cube([4, 1.6, eps]);
      translate([t[0] - 3, yt, z_lidin - eps]) cube([6, yo - yt, 2*eps]);
    }
  }
}
module latch_recess(e) at_end(e) {
  // slot the arm slides into (room behind it to flex inward)
  translate([la0 - 0.25, latch_ys[e] - latch_w/2 - 0.3, z_lidin - 1])
    cube([latch_t + 0.25 + 0.9, latch_w + 0.6, z_top + latch_stub + 0.4 - z_lidin + 1]);
  // pocket the catch clicks into
  translate([la0 - latch_nub - 0.15, latch_ys[e] - latch_nubw/2 - 0.3, lzc - latch_play])
    cube([latch_nub + 0.15 + eps, latch_nubw + 0.6, 3.0 - 0.1 + latch_play]);
  // release pinhole through the end face, with a small countersink
  translate([0, latch_ys[e], lzc + 1.2]) rotate([0, 90, 0]) {
    translate([0,0,-1]) cylinder(d=pin_d, h=la0 + 1);
    translate([0,0,-1]) cylinder(d1=pin_d + 2.6, d2=pin_d, h=1.0 + 0.6);
  }
}
// print orientation: back face flat on the bed
module place_print(align = true)   // L: standing on its base;  wedge: lying on its back face
  if (back_style == "L") translate([align ? x_out0 + x_out1 : 0, 0, 0]) on_desk() children();
  else rotate([-back_ang, 0, 0]) translate([0, -P1[0], -P1[1]]) children();
module wedge_print() place_print() wedge();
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
  color("WhiteSmoke") translate([panel_x0, panel_y0, z_glass]) cube([panel_l, panel_w, 0.87]);
  color("#cfd3c8") translate([aa_x0, aa_cy - aa_w/2, z_glass - 0.02]) cube([aa_l, aa_w, 0.05]);
  color("#c08a2c") translate([-1.6, fpc_y[0], z_glass]) cube([1.6, fpc_y[1] - fpc_y[0], z_pcbb - z_glass + 0.4]); // FPC fold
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
// fit test: both ends of the body (USB opening, ribbon gap, Y posts, latch arms) and the
// USB end of the wedge (latch + pinhole, clamp posts). Lay the real board screen-down
// across the two body pieces: the USB end should drop between the corner posts with no
// side play and sit on the corner ledges, with the glass clear of the frame.
fit_x = 16;
if (part == "fit_test") {
  intersection() { body(); translate([-20, -60, -1]) cube([20 + fit_x, 120, 100]); }
  translate([fit_x + 12 - (pcb_l - fit_x), 0, 0])
    intersection() { body(); translate([pcb_l - fit_x, -60, -1]) cube([40, 120, 100]); }
  translate([0, out_w + 8, 0]) intersection() {
    place_print(false) intersection() { wedge(); translate([-20, -60, -1]) cube([20 + fit_x, 200, 300]); }
  }
}
if (part == "print") {
  body();
  translate([0, out_w + 8, 0]) wedge_print();
}

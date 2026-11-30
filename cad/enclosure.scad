// Sydney bus sign enclosure.
//
// An adaptation of Adafruit's "MatrixPortal S3 Animated Message Board"
// enclosure (four 16x32 6 mm panels) for two 64x32 4 mm panels. The
// architecture is theirs, reverse-engineered from the published 3MF files:
//
//   strip         Top/bottom extrusion, one per panel. A front lip retains
//                 the acrylic and a dovetail groove runs along the inside.
//   bracket       Screws to the panels' M3 holes. A wall between the panel
//                 edge and the strip carries a dovetail tongue, so the strips
//                 slide on lengthwise. The joint bracket bridges two panels.
//   side          End cap. Screws to the end panel holes, plugs the strips'
//                 grooves, and wraps the acrylic's end overhang.
//   portal_plate  A 3 mm spacer that carries the Matrix Portal S3 almost flush
//                 on the panel back, so the board's underside socket sinks
//                 into one of the panel frame's hollows. It is clamped under
//                 two raised brackets, the board panel's mid bracket and the
//                 joint bracket, so plugging and pressing cannot twist it.
//                 Its screw holes are oversize: line the board up with the
//                 strip's openings, then tighten the brackets.
//   bracket_hanger  A top mid bracket with an arm reaching back to a French
//                 cleat hook. Carries the sign's weight into the panel's own
//                 M3 hole.
//   wall_cleat_*  Fixes to the wall, by adhesive strips or by screws. The
//                 sign lowers onto two of these and the 45 degree faces pull
//                 its rear edges against the wall. Both kinds take the same
//                 hanger.
//
// Assembly note: the button nubs on the cutout strip stand proud of its inner
// face, so no bracket can slide past them. Slide each bracket into that
// strip's groove from the end on its own side of the nubs, then offer the
// strip up to the panel edge and screw the brackets down.
//
// Changes from the original: sized for these panels; brackets added at each
// panel's center holes because the panels are longer; the board sits on the
// bottom edge instead of the top; UP/DOWN get flexure button tabs and RESET a
// pinhole, where the original has plain holes.
//
// Like the original, the acrylic is NOT clamped: it sits between the lip and
// the panel face with `acr_slack` of play.
//
// X is to the right when the sign is seen from BEHIND. Y is up. Z = 0 is the
// front face and Z grows towards the back. Units are mm.

/* [What to show] */
part = "assembly"; // [assembly, strip, strip_test, strip_test_cutout, strip_cutout, bracket_joint, bracket_joint_raised, bracket_mid, bracket_mid_raised, bracket_hanger, wall_cleat_strip, wall_cleat_screw, side, portal_plate]

/* [Section view, assembly only] */
// Cut the assembly open with a plane across this axis
section_axis = "none"; // [none, x, y, z]
// Position of the cut along that axis
section_pos = 0; // [-270:0.5:270]
// Keep the side beyond the cut instead of the side before it
section_flip = false;
// Sweep the cut with View > Animate instead of the slider
section_animate = false;

/* [Measure these: panels] */
panel_w = 256;      // width of ONE panel; two panels are assumed
panel_h = 128;
panel_d = 13.5;     // LED face to the top of the M3 bosses
hole_dx = 120;      // M3 holes left/right of panel center (plus one at center)
hole_dy = 55.5;     // M3 holes above/below panel center

/* [Measure these: Matrix Portal S3] */
board_panel = 0;    // which panel carries the board: 0 = left seen from behind
// Board's left edge relative to that panel's center hole. Slide this to put the board's socket over a hollow.
board_dx    = 16;   // [-112:0.5:68]
edge_clear  = 1.5;  // board's button edge to the strip's inner face
act_h       = 1.75; // button face center above the PCB; the face spans 1.0 to 2.5
btn_out     = 0.8;  // how far the button tips stick out past the board edge
usb_h       = 1.6;  // USB-C center above the PCB

/* [Acrylic] */
acr_t      = 3;
acr_margin = 4;     // acrylic overhang past the panels at each end; also sets the lip height
// Acrylic overhang past the panels, top and bottom. Less than the lip covers,
// so the lips overlap the panel face by the difference.
acr_margin_y = 3.5;
acr_slack  = 0.2;   // play between lip, acrylic and panel face
fit        = 0.3;   // clearance around the acrylic's edges

/* [Strip profile, from the original] */
strip_t  = 3;       // plate thickness
strip_d  = 46;      // front to back; the ribbon plug stands about 22 mm above the board's underside
lip_t    = 2;       // lip thickness, front to back
lip_past = 0;       // lip reach over the panel edge; the first LED starts about 1 mm in
groove_d = 1.5;
groove_open = 15.5; // groove width at the surface; 45 degree flanks
groove_off  = -2;   // groove center relative to the panel back

/* [Brackets] */
bracket_w  = 30;
plate_t    = 4;
wall_t     = 3.8;
wall_clear = 0.15;  // wall to strip
wall_half  = 10;    // wall extends this far each side of the groove center
tongue_clear = 0.2;
m3_clear   = 3.4;
side_t     = 3;
side_stub  = 12;    // how far the side's tongues reach into the grooves

/* [Portal plate and button tabs] */
portal_t  = 3;      // spacer under the board
plate_adj = 1.5;    // the spacer can shift this far each way under its brackets before they are tightened
csk_d     = 6.4;    // countersink for the M3 screws into the board's nuts
tab_w     = 7;
tab_l     = 12;     // flexure length
tab_t     = 1.2;    // flexure thickness
tab_slot  = 0.6;
usb_cut   = [13, 7.5];
reset_d   = 1.5;

/* [Wall mount] */
// Which wall cleat the assembly shows
cleat_style  = "strip"; // [strip, screw]
hook_t       = 9;    // cleat engagement; lift the sign this much plus a little to unhook
cleat_t      = 12;   // how far the wall cleat's front face stands off the wall
cleat_w      = 60;   // screw cleat width; the hanger is bracket_w wide, so the rest is sideways adjustment
strip_cleat_w = 100; // adhesive cleat width
strip_pad_h  = 24;   // adhesive cleat: height of the flat face the strip sticks to
strip_gap    = 3.5;  // thickness of the adhesive strip once pressed together
wall_screw_d = 4.5;  // clearance for the wall screws
wall_head_d  = 9;    // countersink for their heads
wall_slot    = 1.5;  // wall screw holes are slotted up and down by this, for levelling

/* [Hidden] */
$fn = 48;
eps = 0.01;

// Matrix Portal S3, from Adafruit's fab print. u is the distance from the
// button edge, v the distance along it starting at the RESET end.
board_len = 63.5;
board_wid = 44.45;
pcb_t     = 1.6;
nut_u     = [7.65, 48.29];
nut_v     = [8.9, 28.71];
reset_v   = 6.35;
btn_v     = [16.13, 25.91];   // UP, DOWN
usb_v     = 36.2;

// Major parts on the board, from Adafruit's STEP model, as
// [u0, u1, w0, w1, z0, z1, color]. u is from the button edge, w is from the
// USB end of that edge, z is from the board's underside (negative = towards
// the panel). The socket depth and ribbon height are measured, not from the
// STEP.
board_parts = [
    [-btn_out, 3.3, 14.9, 22.2, 1.6,  4.1, "red"],        // DOWN button
    [-btn_out, 3.3, 24.7, 32.0, 1.6,  4.1, "red"],        // UP button
    [-btn_out, 3.3, 34.5, 41.7, 1.6,  4.1, "red"],        // RESET button
    [ 0.0,  7.9,  3.8, 12.7, 1.6,  4.8, "silver"],     // USB-C
    [ 8.4, 14.4,  0.6,  5.5, 1.6,  4.5, "white"],      // STEMMA QT
    [ 7.8, 15.3, 17.2, 23.7, 1.6,  7.2, "dimgray"],    // capacitor
    [21.1, 39.1, 18.5, 44.0, 1.6,  5.0, "silver"],     // ESP32-S3 module
    [44.0, 53.9,  0.2,  8.8, 1.6,  6.4, "white"],      // JST PH
    [52.4, 61.9,  8.3, 36.2, 1.6, 12.2, "black"],      // HUB75 header
    [52.4, 61.9,  8.3, 36.2, 12.2, 22,  "gray"],       // ribbon plug and fold
    [54.5, 59.8,  9.5, 34.9, -8.4, 0,   "black"],      // underside socket
    [57.0, 62.5,  1.7,  7.2, 0,    4.6, "gold"],       // power screw post
    [57.0, 62.5, 37.4, 42.9, 0,    4.6, "gold"],       // power screw post
];
// The underside socket hangs about 8.4 mm below the board and starts this
// far from the button edge; the portal plate stops short of it.
socket_u  = 52.5;

total_w = 2 * panel_w;
acr_w   = total_w + 2 * acr_margin;
acr_h   = panel_h + 2 * acr_margin_y;
in_h    = acr_h + 2 * fit;            // between the strips' inner faces
outer_h = in_h + 2 * strip_t;
lip_h   = acr_margin + fit + lip_past;
zf      = lip_t + acr_t + acr_slack;  // panel face
zb      = zf + panel_d;               // panel back
gc      = zb + groove_off;            // groove center
ext     = acr_margin + fit;           // side's wrap around the acrylic end
hole_inset = panel_w / 2 - hole_dx;

y_w1 = in_h / 2 - wall_clear;         // bracket wall, outer face
y_w0 = y_w1 - wall_t;                 // bracket wall, inner face
// Bracket plates stay within 20 mm of the panel edge: two diagonally
// opposite corners have alignment pins about 22 mm in.
y_p0 = hole_dy - 7.5;                 // bracket plate, inboard edge

// Wall mount. The wall is the plane the strips' rear edges sit on.
y_arm0      = hole_dy + 4.5;          // hanger arm's underside; clears the panel screw's head
z_hook      = strip_d - 0.5;          // hanger's rear face, just shy of the wall
y_cleat_top = y_arm0 - 0.5;
y_cleat_bot = y_cleat_top - hook_t - 14;

// Board position, on the bottom edge with the button edge facing down
xc_board = (board_panel - 0.5) * panel_w;
xb0      = xc_board + board_dx;
y_be     = -in_h / 2 + edge_clear;
board_gap = portal_t;                 // panel back to the board's underside
z_pcb    = zb + board_gap + pcb_t;    // component face
z_act    = z_pcb + act_h;
z_free   = z_act - 3;                 // free end of a button tab
z_hinge  = z_free + tab_l;

echo(str("Order acrylic: ", acr_w, " x ", acr_h, " x ", acr_t, " mm"));
echo(str("Outer size: ", total_w + 2 * (ext + side_t), " x ", outer_h, " x ", strip_d, " mm"));
echo(str("Strip length: ", panel_w, " mm"));
echo(str("Wall cleats: centres ", panel_w, " mm apart, top edge ",
         outer_h / 2 - y_cleat_top, " mm below the sign's top edge"));
echo(str("Adhesive cleat pad: ", strip_cleat_w, " x ", strip_pad_h, " mm"));

// The board sits lower than the bracket plates, so it must not share any X
// range with a bracket or a side's tab on the bottom edge.
function board_clash(a0, a1) = xb0 < a1 + 1 && xb0 + board_wid > a0 - 1;
x_joint_side = board_panel == 0 ? 1 : -1;   // which way the panel joint is
x_joint = xc_board + x_joint_side * panel_w / 2;
x_end   = xc_board - x_joint_side * panel_w / 2;
x_tab   = xc_board - x_joint_side * (panel_w / 2 - hole_inset - 7.5);
board_blocked =
    board_clash(xc_board - bracket_w / 2, xc_board + bracket_w / 2)
    || board_clash(x_joint - bracket_w / 2, x_joint + bracket_w / 2)
    || board_clash(min(x_end, x_tab), max(x_end, x_tab));
if (board_blocked)
    echo("WARNING: board_dx puts the board over a bracket or side tab. Move it.");

// Maps a 2D shape drawn as (z, y), extruded along its own Z, into the sign's
// axes with the extrusion running along X.
module along_x(len) {
    multmatrix([[0, 0, 1, 0], [0, 1, 0, 0], [1, 0, 0, 0], [0, 0, 0, 1]])
        linear_extrude(len, convexity = 10) children();
}

// Strip cross-section as (z, distance in from the outer face).
module strip_profile() {
    g0 = gc - groove_open / 2;
    g1 = gc + groove_open / 2;
    polygon([
        [0, 0], [strip_d, 0], [strip_d, strip_t],
        [g1, strip_t], [g1 + groove_d, strip_t - groove_d],
        [g0 - groove_d, strip_t - groove_d], [g0, strip_t],
        [lip_t, strip_t], [lip_t, strip_t + lip_h],
        [lip_t - 0.5, strip_t + lip_h], [0, strip_t + lip_h - 1.5],
    ]);
}

// Bottom strip for panel i (0 or 1).
module strip_plain(i) {
    translate([(i - 1) * panel_w, -outer_h / 2, 0])
        along_x(panel_w) strip_profile();
}

// One flexure button tab in the bottom strip at x: the plate is thinned from
// the inside and a U-shaped slot leaves a tab hinged at its rear end.
module tab_cut(x) {
    yo = -outer_h / 2;
    w  = tab_w + 2 * tab_slot;
    translate([x - w / 2, yo + tab_t, z_free - tab_slot])
        cube([w, strip_t, z_hinge - z_free + tab_slot]);
    difference() {
        translate([x - w / 2, yo - 1, z_free - tab_slot])
            cube([w, strip_t + 2, z_hinge - z_free + tab_slot]);
        translate([x - tab_w / 2, yo - 2, z_free])
            cube([tab_w, strip_t + 4, z_hinge - z_free + 1]);
    }
}

module strip_cutout(i) {
    yo = -outer_h / 2;
    difference() {
        strip_plain(i);
        for (v = btn_v) tab_cut(xb0 + v);
        translate([xb0 + reset_v, yo - 1, z_act])
            rotate([-90, 0, 0]) cylinder(d = reset_d, h = strip_t + 2);
        translate([xb0 + usb_v - usb_cut[0] / 2, yo - 1, z_pcb + usb_h - usb_cut[1] / 2])
            cube([usb_cut[0], strip_t + 2, usb_cut[1]]);
    }
    // nubs that reach from each tab to its button
    for (v = btn_v)
        translate([xb0 + v - 1.5, yo + tab_t - eps, z_act - 1])
            cube([3, strip_t - tab_t + edge_clear - btn_out - 0.2, 2]);
}

// Wall and dovetail tongue for the top edge, from x0 to x1.
module wall_and_tongue(x0, x1) {
    hw0 = groove_open / 2 - tongue_clear - wall_clear;
    y_t = in_h / 2 + groove_d - 0.25;
    hw1 = groove_open / 2 - tongue_clear + groove_d - 0.25;
    translate([x0, y_w0, gc - wall_half]) cube([x1 - x0, wall_t, 2 * wall_half]);
    translate([x0, 0, 0]) along_x(x1 - x0)
        polygon([[gc - hw0, y_w1 - eps], [gc + hw0, y_w1 - eps],
                 [gc + hw1, y_t], [gc - hw1, y_t]]);
}

// Bracket for the top edge, centered on x = 0, with a panel screw at each
// offset in hole_xs. `lift` raises the plate off the panel back to make room
// for something clamped underneath; the wall and tongue do not move.
module bracket(hole_xs, lift = 0) {
    difference() {
        union() {
            translate([-bracket_w / 2, y_p0, zb + lift])
                cube([bracket_w, y_w1 - y_p0, plate_t]);
            wall_and_tongue(-bracket_w / 2, bracket_w / 2);
        }
        for (x = hole_xs)
            translate([x, hole_dy, zb + lift - 1]) cylinder(d = m3_clear, h = plate_t + 2);
    }
}

module bracket_joint() { bracket([-hole_inset, hole_inset]); }
module bracket_joint_raised() { bracket([-hole_inset, hole_inset], lift = portal_t); }
module bracket_mid()   { bracket([0]); }
module bracket_mid_raised() { bracket([0], lift = portal_t); }

// Hanger for the top edge, centered on x = 0: a mid bracket plus an arm along
// the top that ends in a downward 45 degree hook at the wall.
module bracket_hanger() {
    difference() {
        union() {
            bracket([0]);
            translate([-bracket_w / 2, y_arm0, zb + plate_t - eps])
                cube([bracket_w, y_w1 - y_arm0, z_hook - zb - plate_t + eps]);
            translate([-bracket_w / 2, 0, 0]) along_x(bracket_w)
                polygon([[z_hook - hook_t, y_arm0 + eps], [z_hook, y_arm0 + eps],
                         [z_hook, y_arm0 - hook_t + 0.8],
                         [z_hook - 0.8, y_arm0 - hook_t + 0.8]]);
        }
        // screwdriver access to the panel screw, through the hook. It opens
        // out to the hook's tip at 45 degrees so it prints without support.
        translate([0, hole_dy, zb + plate_t]) {
            cylinder(d = 7.5, h = strip_d);
            linear_extrude(strip_d)
                polygon([[-3.75, 0], [3.75, 0],
                         [3.75 + hook_t, -hook_t], [-3.75 - hook_t, -hook_t]]);
        }
    }
}

// Wall cleats for the hanger at x = 0, shown seated. The sloped face meets
// the hook when the strips' rear edges touch the wall.

// Screwed to the wall, with its back face on the wall.
module wall_cleat_screw() {
    y_s = y_cleat_bot + 7;
    difference() {
        translate([-cleat_w / 2, 0, 0]) along_x(cleat_w)
            polygon([[strip_d, y_cleat_bot], [strip_d - cleat_t, y_cleat_bot],
                     [strip_d - cleat_t, y_cleat_top], [strip_d - hook_t, y_cleat_top],
                     [strip_d, y_cleat_top - hook_t]]);
        for (sx = [-1, 1]) hull() for (dy = [-wall_slot, wall_slot])
            translate([sx * (cleat_w / 2 - 10), y_s + dy, strip_d - cleat_t - eps]) {
                cylinder(d = wall_screw_d, h = cleat_t + 1);
                cylinder(d1 = wall_head_d, d2 = wall_screw_d, h = (wall_head_d - wall_screw_d) / 2);
            }
    }
}

// Stuck to the wall. Its back face sits strip_gap off the wall, which cuts
// the sloped face short, and it is wider and has a flat pad for the strip.
module wall_cleat_strip() {
    z_back = strip_d - strip_gap;
    y_pad1 = y_cleat_top - hook_t + strip_gap;    // where the slope meets the back face
    translate([-strip_cleat_w / 2, 0, 0]) along_x(strip_cleat_w)
        polygon([[z_back, y_pad1 - strip_pad_h], [strip_d - cleat_t, y_pad1 - strip_pad_h],
                 [strip_d - cleat_t, y_cleat_top], [strip_d - hook_t, y_cleat_top],
                 [z_back, y_pad1]]);
}

module wall_cleat() {
    if (cleat_style == "screw") wall_cleat_screw(); else wall_cleat_strip();
}

// Side for the +X end.
module side() {
    x_e = total_w / 2;
    difference() {
        union() {
            difference() {
                translate([x_e, -outer_h / 2, 0])
                    cube([ext + side_t, outer_h, strip_d]);
                translate([x_e - eps, -in_h / 2, lip_t])
                    cube([ext + eps, in_h, strip_d]);
            }
            // lip over the panel's end edge, between the strips' lips
            translate([x_e - lip_past, -(in_h / 2 - lip_h), 0])
                cube([lip_past + eps, in_h - 2 * lip_h, lip_t]);
            for (sy = [0, 1]) mirror([0, sy, 0]) {
                translate([x_e - hole_inset - 7.5, y_p0, zb])
                    cube([hole_inset + 7.5 + ext + eps, y_w1 - y_p0, plate_t]);
                wall_and_tongue(x_e - side_stub, x_e + ext + eps);
            }
        }
        for (sy = [-1, 1])
            translate([x_e - hole_inset, sy * hole_dy, zb - 1])
                cylinder(d = m3_clear, h = plate_t + 2);
    }
}

// Spacer plate that carries the board, lying flat on the panel back. A bar
// along the bottom edge runs under the board panel's raised mid bracket and
// the raised joint bracket, which clamp it. The panel screws pass through
// oversize holes, so the plate can shift by plate_adj before the brackets are
// tightened. The board fixes with countersunk M3 screws from underneath into
// its own nuts.
module portal_plate() {
    xa = [for (v = nut_v) xb0 + v];
    ya = [for (u = nut_u) y_be + u];
    y_lo  = -y_w0 + plate_adj + 0.2;      // clear of the bracket walls when shifted
    y_hi  = -panel_h / 2 + 19;            // short of the panels' alignment pins
    pad_x0 = xb0 + 3;
    pad_x1 = xb0 + board_wid - 3;
    bar_x0 = min(xc_board, x_joint, pad_x0 + bracket_w / 2) - bracket_w / 2;
    bar_x1 = max(xc_board, x_joint, pad_x1 - bracket_w / 2) + bracket_w / 2;
    difference() {
        translate([0, 0, zb]) linear_extrude(portal_t) {
            translate([bar_x0, y_lo]) square([bar_x1 - bar_x0, y_hi - y_lo]);
            translate([pad_x0, y_lo]) square([pad_x1 - pad_x0, y_be + socket_u - y_lo]);
        }
        for (x = [xc_board, x_joint - hole_inset, x_joint + hole_inset])
            translate([x, -hole_dy, zb - 1])
                cylinder(d = m3_clear + 2 * plate_adj, h = portal_t + 2);
        for (x = xa, y = ya) translate([x, y, zb - eps]) {
            cylinder(d = m3_clear, h = portal_t + 1);
            cylinder(d1 = csk_d, d2 = m3_clear, h = (csk_d - m3_clear) / 2);
        }
    }
}

module ghost_solids() {
    color("lightblue") translate([-acr_w / 2, -acr_h / 2, lip_t]) cube([acr_w, acr_h, acr_t]);
    color("silver") translate([-total_w / 2, -panel_h / 2, zf]) cube([total_w, panel_h, panel_d]);
    board_blockout();
}

// The board and its major parts as blocks, in position.
module board_blockout() {
    translate([xb0, y_be, zb + board_gap]) {
        color("green") cube([board_wid, board_len, pcb_t]);
        for (b = board_parts)
            color(b[6]) translate([board_wid - b[3], b[0], b[4]])
                cube([b[3] - b[2], b[1] - b[0], b[5] - b[4]]);
    }
}

// The acrylic, panels and board. Transparent normally; solid in a section
// view, because transparent background objects are not cut.
module ghosts(solid = false) {
    if (solid) ghost_solids(); else %ghost_solids();
}

module assembly() {
    for (i = [0, 1]) {
        color("dimgray") if (i == board_panel) strip_cutout(i); else strip_plain(i);
        color("gray") mirror([0, 1, 0]) strip_plain(i);
    }
    color("orange") for (sy = [0, 1]) mirror([0, sy, 0]) {
        if (sy == 1) bracket_joint_raised(); else bracket_joint();
        for (i = [0, 1]) translate([(i - 0.5) * panel_w, 0, 0])
            if (sy == 0) bracket_hanger();
            else if (i == board_panel) bracket_mid_raised();
            else bracket_mid();
    }
    color("saddlebrown") for (i = [0, 1])
        translate([(i - 0.5) * panel_w, 0, 0]) wall_cleat();
    color("tomato") { side(); rotate([0, 0, 180]) side(); }
    color("steelblue") portal_plate();
    ghosts(solid = section_axis != "none");
}

// The assembly cut open at section_pos along section_axis.
module sectioned() {
    big = 2000;
    // sweep range per axis, for the animation
    lo = section_axis == "x" ? -total_w / 2 - 10 : section_axis == "y" ? -outer_h / 2 : 0;
    hi = section_axis == "x" ? total_w / 2 + 10 : section_axis == "y" ? outer_h / 2 : strip_d;
    pos = section_animate ? lo + $t * (hi - lo) : section_pos;
    dir = section_axis == "x" ? [1, 0, 0] : section_axis == "y" ? [0, 1, 0] : [0, 0, 1];
    sgn = section_flip ? 1 : -1;
    if (section_axis == "none") assembly();
    else intersection() {
        assembly();
        translate(dir * (pos + sgn * big / 2)) cube(big, center = true);
    }
}

// Parts are exported in their printing orientation.
if (part == "assembly") sectioned();
else if (part == "strip")                         // print 3, outer face down
    rotate([90, 0, 0]) translate([0, outer_h / 2, 0]) strip_plain(1);
else if (part == "strip_test")                    // 30 mm offcut for checking fits
    rotate([90, 0, 0]) translate([0, outer_h / 2, 0])
        intersection() {
            strip_plain(1);
            translate([0, -outer_h, -1]) cube([30, outer_h, strip_d + 2]);
        }
else if (part == "strip_test_cutout")             // offcut spanning the board and its bracket
    rotate([90, 0, 0]) translate([0, outer_h / 2, 0])
        intersection() {
            strip_cutout(board_panel);
            translate([min(xc_board - bracket_w / 2, xb0) - 3, -outer_h, -1])
                cube([max(xc_board + bracket_w / 2, xb0 + board_wid)
                      - min(xc_board - bracket_w / 2, xb0) + 6, outer_h, strip_d + 2]);
        }
else if (part == "strip_cutout")                // print 1, outer face down
    rotate([90, 0, 0]) translate([0, outer_h / 2, 0]) strip_cutout(board_panel);
else if (part == "bracket_joint")                 // print 1, standing on one end
    rotate([0, -90, 0]) translate([bracket_w / 2, 0, 0]) bracket_joint();
else if (part == "bracket_joint_raised")          // print 1, standing on one end
    rotate([0, -90, 0]) translate([bracket_w / 2, 0, 0]) bracket_joint_raised();
else if (part == "bracket_mid")                   // print 1, standing on one end
    rotate([0, -90, 0]) translate([bracket_w / 2, 0, 0]) bracket_mid();
else if (part == "bracket_mid_raised")            // print 1, standing on one end
    rotate([0, -90, 0]) translate([bracket_w / 2, 0, 0]) bracket_mid_raised();
else if (part == "bracket_hanger")                // print 2, standing on one end
    rotate([0, -90, 0]) translate([bracket_w / 2, 0, 0]) bracket_hanger();
else if (part == "wall_cleat_strip")              // print 2, wall face down
    rotate([180, 0, 0]) translate([0, 0, -(strip_d - strip_gap)]) wall_cleat_strip();
else if (part == "wall_cleat_screw")              // print 2, wall face down
    rotate([180, 0, 0]) translate([0, 0, -strip_d]) wall_cleat_screw();
else if (part == "side")                          // print 2, end plate down
    rotate([0, 90, 0]) translate([-(total_w / 2 + ext + side_t), 0, 0]) side();
else if (part == "portal_plate")                  // print 1, flat
    translate([0, 0, -zb]) portal_plate();

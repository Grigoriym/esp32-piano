// Screen holder, step 2: the Waveshare 2" in landscape on the piano's top, tilted by hand.
// Three printed parts (docs/screen-holder.html):
//   bar    = test print 1 (plate_test.scad) again, the bar 6 thick instead of 4 and two M3 insert holes in its top;
//   cradle = a base on the bar with two short towers, screwed down into the bar's inserts;
//   frame  = a plate behind the screen's board, screwed to the board's 4 brass standoffs, with a knuckle under each
//            end; an M3 screw through each tower into the knuckle's insert is the pivot: loosen, tilt, tighten.
// The pivots sit below the screen's ends so the screen's cable (it leaves the plug towards the board's right end, C1)
// can bend back past the plate's right edge without meeting anything.
// Coordinates (bar, cradle, assembly): x along the piano's top edge, y towards the back, z up; z 0 = the posts' tips.
// Frame coordinates (part "frame" alone): x along the board's long side, y up the board, z 0 = the plate's face that
// touches the standoff tips, z+ away from the screen.
//
// Measured (docs/screen-holder.html, the user's caliper, 2026-12-14..16):
//   posts 69 apart (P2), 5.90 thick (P3), 20.75 long (P8); the red plate's screws 2.86 (P6), 9.5 long (P7);
//   board 58.18 x 35.41 (S1, S2); standoffs 53 x 30 apart (S10, S11), 6 from the board's back (S3), M2 (S13),
//   their tip holes 2.52 deep (S14); plug 5.3 from the board's back (S4); board + glass 4.15 (S9).
// Parts on hand: M2 x 6 socket head (set 4-16, 2026-12-16); M3 x 4 x 5 brass inserts (4.96 wide, 3.96 long) and
//   M3 x 8 countersunk (used on the boom box); M3 socket head from the 760-piece kit.
// My choices (no measurement behind them):
//   frame plate 3.8 thick, so an M2 x 6 reaches 2.2 into a standoff's 2.52 hole; M2 holes 2.4; plate 59 x 36.5
//   (board + ~0.4 a side) with a 45 x 22.5 window (lighter; room behind the plug);
//   insert holes 4.0 (as on the boom box base, where they held), 5.5 deep;
//   pivot axis 3.25 below the plate's lower edge and 4 behind its face; towers 4 thick, 0.3 from the knuckles;
//   axis 16 above the cradle's base: the farthest point that swings down (the glass's lower front edge) is 14.7
//   from the axis, so the screen turns all the way round without touching.
$fn = 64;
part = "all"; // bar | cradle | frame | plate (all three on one bed) | all (assembled, for a look); openscad -D 'part="frame"'

// bar (from plate_test.scad, bar 6 thick)
post_d = 5.90; post_l = 20.75; post_gap = 69;
hole_d = 2.4; hole_l = 12;
bar = [post_gap + 20, 16, 6];

// inserts and screws
ins_d = 4.0; ins_l = 5.5;
m3_d = 3.4; m3_cs_d = 5.9; // countersink top width (the M3 x 8 head is 4.81 across)
m2_d = 2.4; m2_head_d = 4.4; // M2 socket head is 3.8 across (ISO 4762)
base_screw_x = 15;

// frame
board = [58.18, 35.41];
so = [53, 30];
plate = [59, 36.5, 3.8];
win = [45, 22.5];
knuckle_w = 6; // along x, holds the insert
axis_y = -plate[1] / 2 - 3.25; // pivot axis in frame coordinates
axis_z = 4;
knuckle_r = 4;

// cradle
base = [bar[0], bar[1], 3];
tower_t = 4; tower_gap = 0.3; tower_d = 12;
axis_h = 16; // above the base's top
tower_x0 = plate[0] / 2 + tower_gap; // inner face

glass_r = norm([board[1] / 2 + axis_y, 6 + 4.15 + axis_z]); // the lower front edge's distance from the axis
assert(axis_h > glass_r + 1, "the screen would hit the base when tilted");
assert(plate[2] + 2.52 > 6 && 6 - plate[2] < 2.52, "M2 x 6 must reach into the standoff but not bottom out");
assert(-so[1] / 2 - m2_head_d / 2 > axis_y + ins_d / 2 + 1.5, "head pocket runs into the insert hole");
assert(knuckle_w >= ins_l, "insert hole deeper than the knuckle");
assert(tower_t + 3.96 <= 8 + 0.01, "M3 x 8 through the tower must reach the insert");
assert(base[2] + ins_l >= 8, "M3 x 8 countersunk must not bottom out in the bar");
assert(tower_x0 + tower_t < bar[0] / 2, "towers past the bar's ends");

module bar_part() difference() {
    union() {
        for (s = [-1, 1]) translate([s * post_gap / 2, 0, 0]) cylinder(d = post_d, h = post_l + 0.01);
        translate([-bar[0] / 2, -bar[1] / 2, post_l]) cube(bar);
    }
    for (s = [-1, 1]) translate([s * post_gap / 2, 0, -0.01]) cylinder(d = hole_d, h = hole_l);
    for (s = [-1, 1]) translate([s * base_screw_x, 0, post_l + bar[2] - ins_l]) cylinder(d = ins_d, h = ins_l + 0.01);
}

module cradle_part() difference() { // z 0 = the base's underside
    union() {
        translate([-base[0] / 2, -base[1] / 2, 0]) cube(base);
        for (s = [-1, 1]) {
            x0 = s > 0 ? tower_x0 : -tower_x0 - tower_t;
            translate([x0, 0, 0]) hull() {
                translate([0, -tower_d / 2, 0]) cube([tower_t, tower_d, base[2]]);
                translate([0, 0, base[2] + axis_h]) rotate([0, 90, 0]) cylinder(r = tower_d / 2, h = tower_t);
            }
        }
    }
    for (s = [-1, 1]) {
        translate([s * base_screw_x, 0, -0.01]) cylinder(d = m3_d, h = base[2] + 0.02);
        translate([s * base_screw_x, 0, base[2] - (m3_cs_d - m3_d) / 2]) cylinder(d1 = m3_d, d2 = m3_cs_d, h = (m3_cs_d - m3_d) / 2 + 0.01);
        translate([0, 0, base[2] + axis_h]) rotate([0, 90, 0]) cylinder(d = m3_d, h = bar[0], center = true);
    }
}

module frame_part() difference() {
    union() {
        translate([-plate[0] / 2, -plate[1] / 2, 0]) cube(plate);
        for (s = [-1, 1]) {
            x0 = s > 0 ? plate[0] / 2 - knuckle_w : -plate[0] / 2;
            translate([x0, 0, 0]) hull() {
                translate([0, -plate[1] / 2, 0]) cube([knuckle_w, 6, plate[2]]);
                translate([0, axis_y, axis_z]) rotate([0, 90, 0]) cylinder(r = knuckle_r, h = knuckle_w);
            }
        }
    }
    translate([-win[0] / 2, -win[1] / 2, -0.01]) cube([win[0], win[1], plate[2] + 0.02]);
    for (sx = [-1, 1], sy = [-1, 1]) translate([sx * so[0] / 2, sy * so[1] / 2, -0.01]) cylinder(d = m2_d, h = plate[2] + 0.02);
    // the lower two holes sit under the knuckles: a pocket through each knuckle for the screw's head and the key
    for (sx = [-1, 1]) translate([sx * so[0] / 2, -so[1] / 2, plate[2]]) cylinder(d = m2_head_d, h = 20);
    for (s = [-1, 1]) translate([s * (plate[0] / 2 - ins_l / 2 + 0.005), axis_y, axis_z]) rotate([0, 90, 0])
        cylinder(d = ins_d, h = ins_l + 0.01, center = true);
}

module screen() { // the board, glass and standoffs, for the assembled view only
    color("#2a5fc0") translate([-board[0] / 2, -board[1] / 2, -6 - 1.6]) cube([board[0], board[1], 1.6]);
    color("#111") translate([-20.4, -15.3, -6 - 4.15]) cube([40.8, 30.6, 4.15 - 1.6]);
    color("#c9a24a") for (sx = [-1, 1], sy = [-1, 1]) translate([sx * so[0] / 2, sy * so[1] / 2, -6]) cylinder(d = 3.4, h = 6, $fn = 6);
}

tilt = 15; // assembled view: degrees the screen leans back
if (part == "bar") translate([0, 0, post_l + bar[2]]) rotate([180, 0, 0]) bar_part(); // bar on the bed, posts up
else if (part == "cradle") cradle_part(); // base on the bed
else if (part == "frame") frame_part(); // the face that meets the standoffs on the bed
else if (part == "plate") { // the three as above, side by side, 8 apart
    translate([0, 0, post_l + bar[2]]) rotate([180, 0, 0]) bar_part();
    translate([0, bar[1] + 8, 0]) cradle_part();
    translate([0, -bar[1] / 2 - 8 - plate[1] / 2, 0]) frame_part();
}
else if (part == "all") {
    color("#e8833a") bar_part();
    color("#f0a86a") translate([0, 0, post_l + bar[2]]) cradle_part();
    // frame upright: its y (up the board) -> z, its z (backwards) -> y; then onto the pivot axis
    translate([0, 0, post_l + bar[2] + base[2] + axis_h]) rotate([-tilt, 0, 0]) rotate([90, 0, 0]) mirror([0, 0, 1])
        translate([0, -axis_y, -axis_z]) { color("#9aa3a8") frame_part(); screen(); }
}

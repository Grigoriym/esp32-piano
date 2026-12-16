// Assembly pictures for docs/screen-holder.html: one per step, the step's parts pulled apart, screws where they go.
// openscad -D step=N -o docs/teardown/screen/holder-step-N.png enclosure/screen/holder_steps.scad (tools: see the page)
include <holder.scad>
part = "none";
step = 1;

DONE = "#b9bec2"; NEW = "#e8833a"; SCREW = "#303030"; INSERT = "#d4a017"; LINE = "#d0204a";
z_bar = post_l + bar[2]; // bar's top
z_axis = z_bar + base[2] + axis_h;

// a screw with its tip at the origin, body along +z
module screw(d, l, head_d, head_h, cs = false) color(SCREW) {
    cylinder(d = d, h = l);
    if (cs) translate([0, 0, l]) cylinder(d1 = d, d2 = head_d, h = (head_d - d) / 2);
    else translate([0, 0, l]) cylinder(d = head_d, h = head_h);
}
module insert() color(INSERT) difference() { cylinder(d = 4.96, h = 3.96); translate([0, 0, -1]) cylinder(d = 2.5, h = 6); }
module guide(l) color(LINE) cylinder(d = 0.6, h = l); // along +z

module piano() color("#7a8288") translate([-70, -30, -3]) cube([140, 60, 3]);
module frame_at(lift = 0) // frame (+ children in frame coordinates) upright on the pivot axis, raised by lift
    translate([0, 0, z_axis + lift]) rotate([90, 0, 0]) mirror([0, 0, 1]) translate([0, -axis_y, -axis_z]) children();

if (step == 1) { // bar onto the piano, the red plate's screws from below
    piano();
    color(NEW) translate([0, 0, 18]) bar_part();
    for (s = [-1, 1]) translate([s * post_gap / 2, 0, 0]) {
        translate([0, 0, -22]) rotate([180, 0, 0]) mirror([0, 0, 1]) translate([0, 0, -9.5]) screw(2.86, 9.5, 5, 2);
        translate([0, 0, -12]) guide(30);
    }
}
if (step == 2) { // inserts into the bar's top
    color(DONE) bar_part();
    for (s = [-1, 1]) translate([s * base_screw_x, 0, z_bar]) { translate([0, 0, 14]) insert(); guide(14); }
}
if (step == 3) { // stand onto the bar, 2 countersunk screws
    color(DONE) bar_part();
    color(NEW) translate([0, 0, z_bar + 22]) cradle_part();
    for (s = [-1, 1]) translate([s * base_screw_x, 0, z_bar]) {
        guide(60);
        translate([0, 0, z_bar * 0 + 52]) screw(3, 8, 5.6, 0, true);
    }
}
if (step == 4) { // inserts into the frame's knuckles, outer ends
    frame_at() color(NEW) frame_part();
    for (s = [-1, 1]) translate([s * (plate[0] / 2 + 12), 0, z_axis]) rotate([0, s * -90, 0]) { insert(); translate([0, 0, -12]) guide(12); }
}
if (step == 5) { // screen onto the frame, 4 M2 x 6 from the back
    frame_at() {
        color(DONE) frame_part();
        translate([0, 0, -22]) screen();
        for (sx = [-1, 1], sy = [-1, 1]) translate([sx * so[0] / 2, sy * so[1] / 2, 0]) {
            translate([0, 0, 22]) screw(2, 6, 3.8, 2);
            translate([0, 0, -22]) guide(44);
        }
    }
}
if (step == 6) { // frame between the towers, 2 M3 x 8 through the towers
    color(DONE) bar_part();
    color(DONE) translate([0, 0, z_bar]) cradle_part();
    frame_at(0) { color(NEW) frame_part(); screen(); }
    for (s = [-1, 1]) translate([s * (tower_x0 + tower_t + 14), 0, z_axis]) rotate([0, s * 90, 0]) {
        screw(3, 8, 5.5, 3);
        translate([0, 0, -14]) guide(14);
    }
}

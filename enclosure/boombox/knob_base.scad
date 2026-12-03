// Boom box: base frame for the swappable knob plate, in the grille's opening.
// DRAFT, nothing printed yet. Seen from the front; x right, y down, origin = the
// 108 x 116 panel's top left corner. z 0 = the aluminium's face.
$fn = 64;
W = 108; H = 116;       // the grille (user, ruler, 2026-11-30); paper panel fits with a small gap
gap = 0.3;              // ASSUMED play around the plug
deep = 3;               // aluminium to black floor (user)
rim_t = 2;
rim = [4, 4, 4, 4];     // left, top, right, bottom, past the panel; covers the bent edges.
                        // Room on the aluminium (user, 2026-12-03): left 9.54, top 5.80 (to the dial's
                        // chrome frame), right 9.0 (to the curve), bottom not measured (photo: wider than left)
hole = [10, 12, 101, 106]; // x0 y0 x1 y1 of the opening, and of the cut in the floor
plate_screws = [[5.5, 5.5], [W - 5.5, 5.5], [5.5, H - 5.5], [W - 5.5, H - 5.5]];
floor_screws = [[5, 38], [5, 78], [104.5, 38], [104.5, 78], [38, 111], [70, 111]];
pots = [[20, 26], [44, 26], [68, 26], [92, 26], [26, 60], [56, 60], [86, 60], [26, 92], [56, 92], [86, 92]];
pot_r = 8.4;            // body 16.8 (Homebox, listing)

for (p = pots) assert(p[0] - pot_r >= hole[0] && p[0] + pot_r <= hole[2]
    && p[1] - pot_r >= hole[1] && p[1] + pot_r <= hole[3], "a pot body hits the base");

module rr(x0, y0, x1, y1, r) translate([x0 + r, y0 + r]) offset(r) square([x1 - x0 - 2 * r, y1 - y0 - 2 * r]);

// printed rim face down: mirrored so the front is on the bed
module base() difference() {
    union() {
        translate([0, 0, -rim_t]) linear_extrude(rim_t) rr(-rim[0], -rim[1], W + rim[2], H + rim[3], 5);
        linear_extrude(deep) rr(gap, gap, W - gap, H - gap, 4);
    }
    translate([0, 0, -10]) linear_extrude(20) rr(hole[0], hole[1], hole[2], hole[3], 3);
    for (p = plate_screws) translate([p[0], p[1], -5]) cylinder(d = 2.5, h = 10);       // M3 self-tapping
    for (p = floor_screws) translate([p[0], p[1], -5]) {
        cylinder(d = 4.0, h = 10);                                    // M3 x 10 flat head (Homebox): 5 through the base, 5 into the floor
        translate([0, 0, 5 - rim_t - .01]) cylinder(d1 = 6.2, d2 = 3.2, h = 1.5);       // countersunk head
    }
}
base(); // z grows into the boom box, so the rim's face is on the bed as drawn

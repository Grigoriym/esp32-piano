// Boom box: base frame for the swappable knob plate, in the grille's opening.
// DRAFT, nothing printed yet. Seen from the front; x right, y down, origin = the
// opening's top left corner (taken as the grille's 108 x 116 face). z 0 = the aluminium's face.
//
// Held like the original grille (user, 2026-12-03): its back layer stuck out 2.40 on the left and
// 7.58 at the bottom, under the aluminium. Here: tabs on the left and bottom. The plug is SLIDE
// smaller than the opening on the right and top: drop it in at the top right, slide it down-left
// so the tabs go under the aluminium, then screw the right side down.
$fn = 64;
W = 108; H = 116;       // the grille's face (user, ruler, 2026-11-30); a paper panel that size fits with a small gap
deep = 3;               // aluminium face to black floor (user)
slide = 2.5;            // the plug's play on the right and at the top, for sliding the tabs in
tab = [2.0, 2.0];       // left, bottom: how far the tabs reach under the aluminium (grille: 2.40, 7.58)
tab_t = 2.0;            // tabs lie on the floor; aluminium 0.57 thick (user, caliper, 2026-12-03), so under it
                        // there is 3 - 0.57 = 2.43: the tab takes 2.0, leaving 0.43 play for the sliding
rim_t = 2;
// past the plug's edge; room on the aluminium (user, 2026-12-03): left 9.54, top 5.80 (to the dial's
// chrome frame), right 9.0 (to the curve), bottom 13.64. Top and right
// stay within that room in both the drop-in and the slid position (5.5 past the opening while dropping in).
rim = [4, 5.5, 5.5, 4]; // left, top, right, bottom
P = [0, slide, W - slide, H];          // the plug: x0 y0 x1 y1, slid home
hole = [10, slide + 12, W - slide - 10, H - 10]; // the plug's opening for the pots, and the cut in the floor
plate_screws = [[P[0] + 5.5, P[1] + 5.5], [P[2] - 5.5, P[1] + 5.5], [P[0] + 5.5, P[3] - 5.5], [P[2] - 5.5, P[3] - 5.5]];
floor_screws = [for (y = [30, 60, 90]) [(hole[2] + P[2]) / 2, y]]; // right side only: left and bottom hold by the tabs
pots = [[21, 28], [43, 28], [65, 28], [87, 28], [32, 60], [54, 60], [76, 60], [32, 92], [54, 92], [76, 92]];
head = 5.37;            // M3 x 10 flat head, across the head (user, caliper, 2026-12-03); cone: the usual 90 degrees
pot_r = 8.4;            // body 16.8 (Homebox, listing)

for (p = pots) assert(p[0] - pot_r >= hole[0] && p[0] + pot_r <= hole[2]
    && p[1] - pot_r >= hole[1] && p[1] + pot_r <= hole[3], "a pot body hits the base");
assert(tab[0] < slide && tab[1] < slide, "the tabs can't go in");
assert(rim[1] - slide >= 2 && rim[1] <= 5.8 && rim[2] <= 9.0, "the rim misses or hits the dial frame / curve");

module rr(x0, y0, x1, y1, r) translate([x0 + r, y0 + r]) offset(r) square([x1 - x0 - 2 * r, y1 - y0 - 2 * r]);

module base() difference() {
    union() {
        translate([0, 0, -rim_t]) linear_extrude(rim_t) rr(P[0] - rim[0], P[1] - rim[1], P[2] + rim[2], P[3] + rim[3], 5);
        linear_extrude(deep) rr(P[0], P[1], P[2], P[3], 4);
        // tabs: lie on the black floor, under the aluminium
        translate([0, 0, deep - tab_t]) linear_extrude(tab_t) {
            translate([P[0] - tab[0], P[1] + 12]) square([tab[0] + 1, P[3] - P[1] - 24]);      // left
            translate([P[0] + 12, P[3] - 1]) square([P[2] - P[0] - 24, tab[1] + 1]);            // bottom
        }
    }
    translate([0, 0, -10]) linear_extrude(20) rr(hole[0], hole[1], hole[2], hole[3], 3);
    for (p = plate_screws) translate([p[0], p[1], -5]) cylinder(d = 4.0, h = 10);       // brass insert M3 x 4 x 5 (4.96 wide), heat-set from the front (drilled 2.5 -> 4.0, 2026-12-06)
    for (p = floor_screws) translate([p[0], p[1], -5]) {
        cylinder(d = 4.0, h = 10);                     // M3 x 10 flat head (Homebox): 5 through the base, 5 into the floor
        translate([0, 0, 5 - rim_t - .01]) cylinder(d1 = head + 0.4, d2 = 3.2, h = (head + 0.4 - 3.2) / 2); // countersink, 90 degrees
    }
}
base(); // z grows into the boom box: printed rim face down on the bed, as drawn

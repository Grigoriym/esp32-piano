// Boom box: the knob plate. Screwed onto the front of knob_base.scad (4 corner holes), holds 10 WH148 pots.
// Same coordinates as the base: seen from the front, x right, y down, origin = the opening's top left corner,
// z 0 = the aluminium's face, z grows into the boom box. The base's front face is at z = -2 (its rim).
//
// Every number and where it comes from (2026-12-04):
//   measured by the user:  thread 6.78 across (K11), 6.09 long from the raised step (K3); nut 2.22 (K4),
//                          washer 0.39 (K5); tab 6.90 from the shaft (K6), tip 1.39 above the step (K7),
//                          1.12 wide (K8); pot body 17 (K2), body top to pin tips 24.89 (K9), board 15.19 (K10);
//                          knob cap 14.94 (K1); circle 85, 8.5 from the left, 15 from the top (C1-C4).
//   the user's estimate:   board underside 3.5 behind the step (K12, can't be measured).
//   from knob_base.scad:   the base's outline, its hole, its 4 corner holes.
//   my choices (no measurement behind them, change freely):
//     plate 3.0 thick (thread left for washer + nut: 6.09 - 3.0 = 3.09 >= 2.61);
//     hole 7.2 for the 6.78 thread (0.42 play: printed holes come out small);
//     tab pocket 3.5 round at 7.8 from the shaft (first print: 3.0 at K6's 6.90, the tab sat at its outer edge),
//       2.0 deep from the back (tab 1.12 wide, thickness not measured), so nothing shows on the front;
//     screw holes 3.4 for M3 x 6 socket machine screws into brass inserts in the base (2026-12-06; 4.0 was for the
//     3.64 mm self-tappers, dropped; the printed plate has 3.4); layout spacing from the search in the notes.
$fn = 64;
t = 3.0;                     // plate thickness
z0 = -2 - t;                 // front face; the back face lies on the base's rim at z = -2
outline = [-4, -3, 111, 120];          // the base's rim outline (knob_base.scad: P - rim), corners r 5
screws = [[5.5, 8], [100, 8], [5.5, 110.5], [100, 110.5]]; // the base's plate_screws
thread_hole = 7.2;
tab_off = 7.8; tab_hole = 3.5; tab_depth = 2.0; // first print (6.90, 3.0): the tab sat at the pocket's outer edge
                  // (user), so ~0.9 further out than K6; moved there, 0.5 wider for play
P = 21; Q = 25.25; Y0 = 32.25; X = 51; // 3-4-3 rows, centred on the circle (51, 57.5)
pots = [for (i = [0:2]) let(n = [3, 4, 3][i]) for (j = [0:n - 1]) [X + (j - (n - 1) / 2) * P, Y0 + i * Q]];

// checks against the measurements
for (p = pots) {
    assert(norm(p - [51, 57.5]) + 8.5 <= 42.5 - 1, "a pot's can misses the circle");
    assert(p[0] - 8.5 >= 11 && p[0] + 8.5 <= 94.5 && p[1] - 8.5 >= 15.5 && p[1] + 16.39 <= 105, "a pot's board/pins hit the base");
}
assert(6.09 - t >= 2.22 + 0.39, "no thread left for washer + nut");
assert(tab_depth >= 1.39 + 0.5 && tab_depth <= t - 0.8, "tab pocket depth");

module rr(x0, y0, x1, y1, r) translate([x0 + r, y0 + r]) offset(r) square([x1 - x0 - 2 * r, y1 - y0 - 2 * r]);

difference() {
    translate([0, 0, z0]) linear_extrude(t) rr(outline[0], outline[1], outline[2], outline[3], 5);
    for (p = pots) {
        translate([p[0], p[1], z0 - 1]) cylinder(d = thread_hole, h = t + 2);
        translate([p[0] - tab_off, p[1], -2 - tab_depth]) cylinder(d = tab_hole, h = tab_depth + 1); // from the back
    }
    for (s = screws) translate([s[0], s[1], z0 - 1]) cylinder(d = 3.4, h = t + 2); // M3 machine screw through, into the base's insert
    // "TOP" on the back, near the top edge, so it goes on the right way round (pins down)
    translate([51, 4, -2 - 0.6]) linear_extrude(1) rotate(180) text("TOP", size = 5, halign = "center", valign = "center");
}

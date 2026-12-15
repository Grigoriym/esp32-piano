// Screen holder, step 1: the bar on two posts that takes the red "chicco" plate's place on the piano's top edge,
// screwed from below with the red plate's two screws. Printed alone first to check the fit and the screw holes;
// the screen stand goes on top of this bar afterwards (docs/screen-holder.html).
// Coordinates: x along the piano's top edge, y towards the back, z up; z 0 = the posts' tips (on the piano).
//
// Every number and where it comes from (2026-12-14, the user's caliper):
//   posts 69 apart, centre to centre (P2); 5.90 thick (P3); 20.75 long, plate to tip (P8);
//   screws 2.86 across the thread (P6), 9.5 long (P7), come up from below into the posts' tips.
//   my choices (no measurement behind them):
//     screw hole 2.4 (about 85% of the 2.86 thread; printed and screwed on 2026-12-15: both bite and hold, the user),
//       12 deep (the 9.5 screw, part of it in the piano's own boss);
//     bar 89 x 16 x 4 (posts + 10 each side; narrower than the red plate's 22.6, P5).
$fn = 64;
print = false; // true: bar down on the bed, posts up (openscad -D print=true)
post_d = 5.90; post_l = 20.75; post_gap = 69;
hole_d = 2.4; hole_l = 12;
bar = [post_gap + 20, 16, 4];

assert(bar[1] <= 22.6, "bar wider than the red plate");
assert(hole_l >= 9.5 - 0 && hole_l < post_l + bar[2] - 1, "screw hole depth");

module part() difference() {
    union() {
        for (s = [-1, 1]) translate([s * post_gap / 2, 0, 0]) cylinder(d = post_d, h = post_l + 0.01);
        translate([-bar[0] / 2, -bar[1] / 2, post_l]) cube(bar);
    }
    for (s = [-1, 1]) translate([s * post_gap / 2, 0, -0.01]) cylinder(d = hole_d, h = hole_l);
}

if (print) translate([0, 0, post_l + bar[2]]) rotate([180, 0, 0]) part(); else part();

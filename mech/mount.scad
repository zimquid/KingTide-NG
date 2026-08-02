// Hot-shoe light meter -- iteration 1 mount.
//
// Deliberately adjustable. The QL17 geometry has not been measured yet, and
// the optical solver says aim only needs to hold about +/-2 deg, so a
// clamped arc joint is the right trade for a first article: dial the tilt in
// against the real body, note the angle, then print a fixed version later if
// the joint ever proves to be a problem.
//
// PRINT: PETG. Foot flat on the bed so its rails are in-plane perimeters
// rather than layers stacked along the shear plane.
//
// PARTS
//   base    baseplate + hot shoe foot
//   cradle  tilting holder for the camera module alone
//   shell   electronics box (XIAO, battery, OLED on top, TSL2591 forward)
//   lid     shell cover
//   baffle  snoot for the TSL2591
//
// Set `part` below, or render from the command line:
//   openscad -D 'part="base"' -o base.stl mount.scad

part = "all";  // [all, base, cradle, shell, lid, baffle]

/* [Hot shoe -- MEASURE YOUR BODY] */
// ISO 518 nominal. Vintage shoes vary; these are the numbers to tune first.
foot_w        = 18.6;   // across the tongue, between the shoe rails
foot_l        = 20.0;   // insertion depth
foot_t        = 1.6;    // tongue thickness
foot_clear    = 0.25;   // per-side clearance; raise if it binds, lower if loose
foot_lead_in  = 1.0;    // chamfer on the leading edge

/* [Geometry from tools/ring_optics.py -- PLACEHOLDER] */
// Re-run the solver with real measurements and update these.
cam_tilt_nominal = 67.8;  // degrees below horizontal
cam_forward      = 8.0;   // ahead of the shoe datum
cam_rise         = 12.0;  // above the shoe datum

/* [Adjustment ranges] */
tilt_min      = 45;     // arc slot travel
tilt_max      = 85;
pivot_r       = 14.0;   // arc radius; sets clamp leverage
slide_travel  = 10.0;   // fore/aft slot in the baseplate

/* [Electronics] */
// The Sense's camera is on a detachable 24-pin FPC, not a rigid B2B
// connector, so only the camera module rides in the tilting cradle. The XIAO
// stack stays in the shell and its USB-C port stays fixed and accessible.
// Mated height excludes the camera now that it lives in the cradle -- the
// 13 mm figure often quoted for the Sense is the stack *with* the camera on.
xiao_w = 21.0; xiao_l = 17.5; xiao_h = 7.0;    // MEASURE -- estimated
cam_w  = 21.0; cam_l  = 12.0; cam_h  = 6.0;    // MEASURE -- estimated
cam_lens_d = 8.0;
fpc_w  = 13.0; fpc_t = 1.2;                    // 24-pin ribbon, plus slack
oled_w = 27.0; oled_l = 27.0; oled_h = 4.0;
oled_win_w = 22.0; oled_win_l = 12.0;          // active area only
tsl_w  = 19.0; tsl_l  = 13.0;
batt_w = 25.0; batt_l = 20.0; batt_h = 5.0;    // 502025 LiPo

/* [Shell] */
// base_d is set by the OLED: a 27 mm module needs its fixings inboard of the
// lid edge, which 36 mm did not allow.
base_w = 46.0; base_d = 38.0; base_t = 3.0;
shell_h = 16.0;
wall = 2.0;
fit = 0.3;      // print clearance on mating features

/* [Fasteners] */
m2_free = 2.4;  // clearance hole
m2_insert = 3.2;  // heat-set insert pilot -- verify against your inserts
m3_free = 3.4;

$fn = 48;
eps = 0.01;

// ---------------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------------

module rrect(w, d, h, r = 2) {
    hull() for (x = [-1, 1], y = [-1, 1])
        translate([x * (w / 2 - r), y * (d / 2 - r), 0])
            cylinder(r = r, h = h);
}

// Slot swept along an arc, for the tilt clamp.
module arc_slot(r, d, a0, a1, h, step = 2) {
    for (a = [a0 : step : a1 - step])
        hull() {
            rotate([0, 0, a])        translate([r, 0, 0]) cylinder(d = d, h = h, $fn = 24);
            rotate([0, 0, a + step]) translate([r, 0, 0]) cylinder(d = d, h = h, $fn = 24);
        }
}

// Straight slot, for the fore/aft adjustment.
module slot(len, d, h) {
    hull() {
        translate([-len / 2, 0, 0]) cylinder(d = d, h = h, $fn = 24);
        translate([ len / 2, 0, 0]) cylinder(d = d, h = h, $fn = 24);
    }
}

// ---------------------------------------------------------------------------
// base -- shoe foot + plate
// ---------------------------------------------------------------------------

module shoe_foot() {
    w = foot_w - 2 * foot_clear;
    difference() {
        union() {
            // Tongue that slides into the shoe channel.
            translate([0, 0, -foot_t])
                linear_extrude(foot_t)
                    offset(r = 0.6) offset(r = -0.6)
                        square([w, foot_l], center = true);
            // Lead-in chamfer so it starts square instead of catching.
            translate([0, -foot_l / 2, -foot_t])
                rotate([0, 90, 0])
                    linear_extrude(w, center = true)
                        polygon([[0, 0], [foot_t, 0], [foot_t, foot_lead_in]]);
        }
        // Weight relief; also gives the tongue a little give if it is tight.
        translate([0, 2, -foot_t - eps])
            rrect(w - 7, foot_l - 9, foot_t + 2 * eps, 1.5);
    }
}

module base() {
    difference() {
        union() {
            rrect(base_w, base_d, base_t, 3);
            translate([0, -base_d / 2 + foot_l / 2 + 3, 0]) shoe_foot();
        }
        // Fore/aft adjustment slots for the cradle arm.
        for (x = [-1, 1])
            translate([x * (base_w / 2 - 7), base_d / 2 - 8, -eps])
                rotate([0, 0, 90])
                    slot(slide_travel, m2_free, base_t + 2 * eps);
        // Shell mounting inserts.
        for (x = [-1, 1], y = [-1, 1])
            translate([x * (base_w / 2 - 5), y * (base_d / 2 - 6), base_t - 4])
                cylinder(d = m2_insert, h = 5);
        // Side clamp screw bearing on the shoe rail. Tighten until the
        // meter stops rocking -- this, not the tongue fit, takes the load.
        translate([-base_w / 2 - eps, -base_d / 2 + 8, -foot_t / 2])
            rotate([0, 90, 0]) cylinder(d = m3_free, h = 8);
    }
}

// ---------------------------------------------------------------------------
// cradle -- tilting XIAO Sense holder
// ---------------------------------------------------------------------------

// Holds the camera module alone. The FPC runs back to the XIAO in the shell,
// so the cradle is about a third the volume of one sized for the whole stack
// -- which matters, because it sits at the front where bulk shows most.
module cradle() {
    iw = cam_w + 2 * fit;
    il = cam_l + 2 * fit;

    difference() {
        union() {
            difference() {
                rrect(iw + 2 * wall, il + 2 * wall, cam_h + 2 * wall, 2);
                // Pocket for the module, entered from the back.
                translate([0, 0, wall]) rrect(iw, il, cam_h + wall + eps, 1.5);
                // Lens aperture.
                translate([0, -(il / 2 + wall) - eps, wall + cam_h / 2])
                    rotate([-90, 0, 0])
                        cylinder(d = cam_lens_d, h = wall + 2 * eps);
                // FPC exit. Sized generously: the ribbon is stiff enough to
                // push a light cradle off aim if it is pinched.
                translate([0, il / 2 + wall - eps, wall + cam_h / 2])
                    cube([fpc_w + 2, wall + 2 * eps, fpc_t + 1.5], center = true);
            }
            // Pivot bosses either side.
            for (x = [-1, 1])
                translate([x * (iw / 2 + wall), 0, wall + cam_h / 2])
                    rotate([0, x * 90, 0]) cylinder(d = 9, h = 3);
        }
        // Pivot bore through both bosses.
        translate([-(iw / 2 + wall + 4), 0, wall + cam_h / 2])
            rotate([0, 90, 0]) cylinder(d = m2_free, h = iw + 2 * wall + 8);
        // Strain-relief tie slots behind the FPC exit.
        for (x = [-1, 1])
            translate([x * (fpc_w / 2 + 3), il / 2 + wall / 2, -eps])
                cylinder(d = 2.2, h = cam_h + 2 * wall + 2 * eps, $fn = 16);
    }
}

// The upright that clamps to the cradle, carrying the arc slot. Printed as a
// pair; the M2 screw through the arc sets the tilt.
module tilt_bracket() {
    difference() {
        union() {
            translate([0, 0, 0]) cylinder(d = 14, h = 3);
            hull() {
                cylinder(d = 14, h = 3);
                translate([0, -pivot_r - 8, 0]) cube([12, 4, 3], center = true);
            }
            // Arc web -- material for the slot to run through.
            intersection() {
                cylinder(r = pivot_r + 5, h = 3);
                rotate([0, 0, tilt_min - 8])
                    linear_extrude(3)
                        polygon([[0, 0],
                                 [ (pivot_r + 8) * cos(0), (pivot_r + 8) * sin(0)],
                                 [ (pivot_r + 8) * cos(tilt_max - tilt_min + 16),
                                   (pivot_r + 8) * sin(tilt_max - tilt_min + 16)]]);
            }
        }
        // Pivot bore.
        translate([0, 0, -eps]) cylinder(d = m2_free, h = 3 + 2 * eps);
        // Arc slot: the tilt adjustment.
        translate([0, 0, -eps]) arc_slot(pivot_r, m2_free, tilt_min, tilt_max, 3 + 2 * eps);
        // Foot fixing to the baseplate.
        translate([0, -pivot_r - 8, -eps]) cylinder(d = m2_free, h = 3 + 2 * eps);
    }
}

// ---------------------------------------------------------------------------
// shell -- OLED on top, TSL2591 forward
// ---------------------------------------------------------------------------

module shell() {
    difference() {
        rrect(base_w, base_d - 8, shell_h, 3);
        // Cavity.
        translate([0, 0, wall]) rrect(base_w - 2 * wall, base_d - 8 - 2 * wall, shell_h, 2.5);
        // TSL2591 window, facing forward. The baffle screws over this.
        translate([0, -(base_d - 8) / 2 - eps, shell_h / 2])
            rotate([-90, 0, 0]) cylinder(d = 9, h = wall + 2 * eps);
        // Baffle fixings.
        for (x = [-1, 1])
            translate([x * 8, -(base_d - 8) / 2 + wall, shell_h / 2])
                rotate([-90, 0, 0]) cylinder(d = m2_insert, h = 4);
        // FPC pass-through to the cradle. A slot, not a hole -- the ribbon is
        // flat and must not be creased on its way out.
        translate([0, -(base_d - 8) / 2 - eps, shell_h - 5])
            cube([fpc_w + 2, wall + 2 * eps, fpc_t + 2], center = true);
        // USB-C access. Fixed now that the XIAO no longer tilts, so the board
        // can be flashed without touching the mount.
        translate([base_w / 2 - wall - eps, 0, shell_h / 2 - 1.6])
            cube([wall + 2 * eps, 10, 3.5], center = false);
        // Buttons on the rear face, where a thumb lands.
        for (x = [-1, 1])
            translate([x * 9, (base_d - 8) / 2 - wall - eps, shell_h / 2])
                rotate([-90, 0, 0]) cylinder(d = 6.4, h = wall + 2 * eps);
        // Baseplate fixings.
        for (x = [-1, 1], y = [-1, 1])
            translate([x * (base_w / 2 - 5), y * ((base_d - 8) / 2 - 5), -eps])
                cylinder(d = m2_free, h = 6);
    }
}

module lid() {
    difference() {
        union() {
            rrect(base_w, base_d - 8, wall, 3);
            // Lip that locates in the shell cavity.
            translate([0, 0, wall - eps])
                rrect(base_w - 2 * wall - 2 * fit, base_d - 8 - 2 * wall - 2 * fit, 2, 2.5);
        }
        // OLED window, top-facing. Looking down at the shoe is the natural
        // viewing angle, and it keeps the shell short enough that a 27 mm
        // module does not drive the overall height.
        translate([0, 0, -eps]) rrect(oled_win_w, oled_win_l, wall + 2 + 2 * eps, 1);
        // OLED module fixings, on the usual 23 mm square pattern.
        for (x = [-1, 1], y = [-1, 1])
            translate([x * 11.5, y * 11.5, -eps]) cylinder(d = m2_free, h = 4);
        for (x = [-1, 1], y = [-1, 1])
            translate([x * (base_w / 2 - 5), y * ((base_d - 8) / 2 - 5), -eps])
                cylinder(d = m2_free, h = 4);
    }
}

// ---------------------------------------------------------------------------
// baffle -- sets the TSL2591's acceptance angle
// ---------------------------------------------------------------------------

// A bare TSL2591 sees close to a hemisphere. The QL17's fixed 40 mm lens
// covers about 57 deg diagonally, so restricting the sensor to roughly that
// makes the meter read what the film will actually see. Length follows from
// the aperture and the half-angle.
baffle_accept = 57;
baffle_ap     = 6.0;
baffle_len    = (baffle_ap / 2) / tan(baffle_accept / 2);

module baffle() {
    difference() {
        rrect(24, 12, baffle_len + wall, 2);
        // Tapered bore -- a cone, not a cylinder, so the walls do not clip
        // the field before the aperture does.
        translate([0, 0, wall])
            cylinder(d1 = baffle_ap,
                     d2 = baffle_ap + 2 * baffle_len * tan(baffle_accept / 2),
                     h  = baffle_len + eps);
        for (x = [-1, 1])
            translate([x * 8, 0, -eps]) cylinder(d = m2_free, h = wall + 2 * eps);
    }
}

// ---------------------------------------------------------------------------
// layout
// ---------------------------------------------------------------------------

if (part == "base")        base();
else if (part == "cradle") { cradle(); translate([25, 0, 0]) tilt_bracket(); }
else if (part == "shell")  shell();
else if (part == "lid")    lid();
else if (part == "baffle") baffle();
else {
    // Exploded view, for checking the parts relate sensibly.
    base();
    translate([0, 0, base_t + 2]) shell();
    translate([0, 0, base_t + shell_h + 4]) lid();
    translate([0, -base_d / 2 - cam_forward / 2, base_t + cam_rise])
        rotate([cam_tilt_nominal - 90, 0, 0]) cradle();
    translate([0, -base_d / 2 - 12, base_t + shell_h / 2]) rotate([-90, 0, 0]) baffle();
}

echo(str("baffle length for ", baffle_accept, " deg acceptance: ", baffle_len, " mm"));
echo(str("tilt adjustment range: ", tilt_min, " to ", tilt_max, " deg (nominal ",
         cam_tilt_nominal, ")"));

// The shell now houses the XIAO stack and the battery, since only the camera
// moved into the cradle. Check it actually fits rather than finding out after
// a four-hour print.
shell_iw = base_w - 2 * wall;
shell_id = base_d - 8 - 2 * wall;
shell_ih = shell_h - wall;
echo(str("shell interior: ", shell_iw, " x ", shell_id, " x ", shell_ih, " mm"));
// Side by side needs 49 mm of width and there is 42, so the XIAO sits on top
// of the battery. That only fits because the camera moved to the cradle and
// took 6 mm out of the stack height.
assert(shell_iw >= max(xiao_w, batt_w) + 2 && shell_id >= max(xiao_l, batt_l) + 2,
       "shell footprint too small for the XIAO stacked on the battery");
assert(shell_ih >= xiao_h + batt_h + 1,
       "shell too shallow to stack the XIAO on the battery");
// The OLED's fixings must land inboard of the lid edge.
assert(base_d - 8 >= 2 * (11.5 + m2_free / 2 + 1.5),
       "lid too shallow for the OLED fixing pattern -- increase base_d");

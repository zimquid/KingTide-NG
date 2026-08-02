#!/usr/bin/env python3
"""
Ring-camera optical solver for the hot-shoe meter.

Given the physical offset between the hot shoe and the lens barrel rings,
computes the camera tilt, working distance, required M12 lens focal length,
depth of field, and resulting pixel density on the engraved markings.

The body geometry below is a PLACEHOLDER estimated from photographs of a
Canonet QL17 GIII. Measure your own body and replace it before cutting any
plastic -- every downstream number depends on these six figures.

Usage:
    python3 tools/ring_optics.py                 # solve for the default body
    python3 tools/ring_optics.py --sweep-tilt    # tabulate tilt sensitivity
"""

from __future__ import annotations

import argparse
import math
from dataclasses import dataclass


# --------------------------------------------------------------------------
# Sensor
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class Sensor:
    """Image sensor active-area geometry."""

    name: str
    width_mm: float
    height_mm: float
    px_x: int
    px_y: int

    @property
    def pixel_pitch_mm(self) -> float:
        return self.width_mm / self.px_x

    @property
    def circle_of_confusion_mm(self) -> float:
        """Two-pixel CoC. Stricter than the usual d/1730 rule, which is
        appropriate here: we are reading 2 mm digits, not making prints."""
        return 2.0 * self.pixel_pitch_mm


OV5640 = Sensor("OV5640 (1/4\")", 3.63, 2.72, 2592, 1944)


# --------------------------------------------------------------------------
# Body geometry
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class BodyGeometry:
    """Offsets from the hot-shoe reference point to the lens barrel.

    Reference point is the CENTRE of the shoe opening, at the top surface of
    the shoe rails -- pick one datum and measure everything from it.

    +x is forward (towards the subject), +z is down (towards the lens axis).
    """

    name: str
    # Shoe datum -> topmost surface of the barrel, straight down.
    drop_to_barrel_top_mm: float
    # Shoe datum -> aperture ring index mark, horizontally forward.
    forward_to_aperture_index_mm: float
    # Shoe datum -> shutter ring index mark, horizontally forward.
    forward_to_shutter_index_mm: float
    # Outside diameter of the barrel at the rings.
    barrel_diameter_mm: float
    # Height of the engraved digits.
    digit_height_mm: float
    # How far the readable arc extends either side of top-centre.
    readable_arc_deg: float = 25.0

    @property
    def ring_span_mm(self) -> float:
        """Forward distance the camera must cover to see both index marks."""
        return abs(self.forward_to_shutter_index_mm
                   - self.forward_to_aperture_index_mm)

    @property
    def midpoint_forward_mm(self) -> float:
        return 0.5 * (self.forward_to_aperture_index_mm
                      + self.forward_to_shutter_index_mm)


# PLACEHOLDER -- see module docstring. Measure before use.
CANONET_QL17_GIII = BodyGeometry(
    name="Canon Canonet QL17 GIII (ESTIMATED -- MEASURE BEFORE USE)",
    drop_to_barrel_top_mm=42.0,
    forward_to_aperture_index_mm=34.0,
    forward_to_shutter_index_mm=26.0,
    barrel_diameter_mm=51.0,
    digit_height_mm=2.0,
)


# --------------------------------------------------------------------------
# Camera placement
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class CameraPlacement:
    """Where the ring camera's entrance pupil sits, relative to the shoe datum."""

    forward_mm: float = 8.0   # ahead of the shoe datum
    rise_mm: float = 12.0     # above the shoe datum


@dataclass
class Solution:
    working_distance_mm: float
    tilt_deg: float
    coverage_width_mm: float
    focal_length_mm: float
    magnification: float
    px_per_mm: float
    digit_height_px: float
    dof_total_mm: float
    barrel_sag_mm: float
    f_number: float


def solve(body: BodyGeometry,
          placement: CameraPlacement = CameraPlacement(),
          sensor: Sensor = OV5640,
          f_number: float = 2.8,
          coverage_margin: float = 1.6) -> Solution:
    """Solve the ring-camera optical chain for one body.

    coverage_margin oversizes the field of view relative to the bare ring
    span, leaving room for mount tolerance and the startup fiducial search.
    """
    # Vector from the entrance pupil to the midpoint between the two indices,
    # which sits on the top surface of the barrel.
    dx = body.midpoint_forward_mm - placement.forward_mm
    dz = body.drop_to_barrel_top_mm + placement.rise_mm

    working_distance = math.hypot(dx, dz)
    # Tilt measured down from horizontal.
    tilt = math.degrees(math.atan2(dz, dx))

    # The camera views the ring span obliquely, so the span is foreshortened
    # by the cosine of the angle between the optical axis and the barrel's
    # long axis. The optical axis is `tilt` below horizontal; the barrel axis
    # is horizontal; the span we must resolve is therefore span * sin(tilt).
    projected_span = body.ring_span_mm * math.sin(math.radians(tilt))
    coverage = max(projected_span, 1e-6) * coverage_margin

    # Thin lens at finite conjugate: m = sensor / object, d = f * (1 + 1/m)
    magnification = sensor.width_mm / coverage
    focal_length = working_distance * magnification / (1.0 + magnification)

    px_per_mm = sensor.px_x / coverage
    # Digit height is also foreshortened -- digits run around the barrel
    # circumference, so they are compressed by the same oblique factor.
    digit_px = body.digit_height_mm * px_per_mm * math.sin(math.radians(tilt))

    # Depth of field at finite conjugate.
    coc = sensor.circle_of_confusion_mm
    dof_total = (2.0 * f_number * coc * (1.0 + magnification)
                 / (magnification ** 2))

    # Depth variation across the readable arc: how far the barrel surface
    # recedes from the tangent plane at top-centre.
    radius = body.barrel_diameter_mm / 2.0
    sag = radius * (1.0 - math.cos(math.radians(body.readable_arc_deg)))

    return Solution(
        working_distance_mm=working_distance,
        tilt_deg=tilt,
        coverage_width_mm=coverage,
        focal_length_mm=focal_length,
        magnification=magnification,
        px_per_mm=px_per_mm,
        digit_height_px=digit_px,
        dof_total_mm=dof_total,
        barrel_sag_mm=sag,
        f_number=f_number,
    )


# --------------------------------------------------------------------------
# Reporting
# --------------------------------------------------------------------------

# Stock M12 focal lengths worth buying; anything else is a special order.
M12_STOCK_MM = [1.8, 2.1, 2.5, 2.8, 3.6, 4.0, 4.2, 6.0, 8.0, 12.0, 16.0, 25.0]

# Below this the classifier starts guessing; above it, templates are stable.
MIN_DIGIT_PX = 20.0


def nearest_stock_lens(f: float) -> float:
    return min(M12_STOCK_MM, key=lambda c: abs(c - f))


def report(body: BodyGeometry, sol: Solution, sensor: Sensor = OV5640) -> None:
    print(f"Body:   {body.name}")
    print(f"Sensor: {sensor.name}  "
          f"{sensor.px_x}x{sensor.px_y}, {sensor.pixel_pitch_mm * 1000:.2f} um pitch")
    print()
    print("  Geometry")
    print(f"    working distance      {sol.working_distance_mm:7.1f} mm")
    print(f"    camera tilt           {sol.tilt_deg:7.1f} deg below horizontal")
    print(f"    coverage width        {sol.coverage_width_mm:7.1f} mm")
    print()
    print("  Optics")
    stock = nearest_stock_lens(sol.focal_length_mm)
    print(f"    ideal focal length    {sol.focal_length_mm:7.2f} mm")
    print(f"    nearest stock M12     {stock:7.2f} mm")
    print(f"    magnification         {sol.magnification:7.3f}x")
    print(f"    depth of field @ f/{sol.f_number:<4.1f}{sol.dof_total_mm:7.2f} mm")
    print(f"    barrel sag over arc   {sol.barrel_sag_mm:7.2f} mm")
    print()
    print("  Recognition budget")
    print(f"    resolution            {sol.px_per_mm:7.1f} px/mm")
    print(f"    digit height          {sol.digit_height_px:7.1f} px")
    print()

    ok = True
    if sol.digit_height_px < MIN_DIGIT_PX:
        ok = False
        print(f"  ! Digits under {MIN_DIGIT_PX:.0f} px. Tighten coverage_margin, or move "
              f"the camera closer to the barrel.")
    if sol.dof_total_mm < sol.barrel_sag_mm:
        ok = False
        print(f"  ! Depth of field ({sol.dof_total_mm:.2f} mm) is shallower than the "
              f"barrel sag ({sol.barrel_sag_mm:.2f} mm).")
        print(f"    The arc edges will blur. Stop down, or read only the index window "
              f"and narrow readable_arc_deg.")
    if abs(stock - sol.focal_length_mm) / sol.focal_length_mm > 0.15:
        ok = False
        print(f"  ! Nearest stock M12 lens is >15% off the ideal. Re-site the camera "
              f"so a catalogue lens lands on target.")
    if ok:
        print("  All checks pass.")


def optimise_coverage(body: BodyGeometry,
                      placement: CameraPlacement = CameraPlacement(),
                      sensor: Sensor = OV5640,
                      f_number: float = 2.8,
                      dof_safety: float = 2.0,
                      target_digit_px: float = 60.0) -> None:
    """Find the field of view that satisfies depth of field and legibility.

    Widening coverage trades resolution for depth of field, and at these
    magnifications there is far more resolution available than the classifier
    needs. This searches for the widest view that still keeps digits legible,
    which maximises both depth of field and tolerance to mount error.
    """
    base = solve(body, placement, sensor, f_number)
    sag = base.barrel_sag_mm
    need_dof = sag * dof_safety

    lo, hi, step = 2.0, 120.0, 0.25
    feasible: list[tuple[float, Solution]] = []
    c = lo
    while c <= hi:
        m = sensor.width_mm / c
        coc = sensor.circle_of_confusion_mm
        dof = 2.0 * f_number * coc * (1.0 + m) / (m ** 2)
        px_per_mm = sensor.px_x / c
        digit_px = (body.digit_height_mm * px_per_mm
                    * math.sin(math.radians(base.tilt_deg)))
        if dof >= need_dof and digit_px >= MIN_DIGIT_PX:
            f = base.working_distance_mm * m / (1.0 + m)
            feasible.append((c, Solution(
                working_distance_mm=base.working_distance_mm,
                tilt_deg=base.tilt_deg,
                coverage_width_mm=c,
                focal_length_mm=f,
                magnification=m,
                px_per_mm=px_per_mm,
                digit_height_px=digit_px,
                dof_total_mm=dof,
                barrel_sag_mm=sag,
                f_number=f_number,
            )))
        c += step

    print(f"Body:   {body.name}")
    print(f"Constraints: DoF >= {dof_safety:.1f}x barrel sag ({need_dof:.2f} mm), "
          f"digits >= {MIN_DIGIT_PX:.0f} px\n")

    if not feasible:
        print("  No feasible coverage. Stop the lens down further, or reduce")
        print("  readable_arc_deg so the barrel sag requirement relaxes.")
        return

    lo_c, _ = feasible[0]
    hi_c, _ = feasible[-1]
    print(f"  Feasible coverage window: {lo_c:.1f} - {hi_c:.1f} mm\n")

    # Prefer the widest view that still clears the digit target comfortably.
    pick = next((s for c_, s in reversed(feasible)
                 if s.digit_height_px >= target_digit_px), feasible[-1][1])

    print(f"  {'cover':>7} {'focal':>7} {'stock':>7} {'DoF':>7} {'digit':>7}")
    print(f"  {'mm':>7} {'mm':>7} {'mm':>7} {'mm':>7} {'px':>7}")
    for c_, s in feasible[::max(1, len(feasible) // 10)]:
        mark = " <--" if abs(c_ - pick.coverage_width_mm) < 1e-9 else ""
        print(f"  {c_:7.1f} {s.focal_length_mm:7.2f} "
              f"{nearest_stock_lens(s.focal_length_mm):7.1f} "
              f"{s.dof_total_mm:7.2f} {s.digit_height_px:7.0f}{mark}")

    print()
    print("  Recommended:")
    report(body, pick, sensor)


def sweep_tilt(body: BodyGeometry,
               sensor: Sensor = OV5640,
               coverage_mm: float = 80.0) -> None:
    """How much does mount droop cost you? Answers the rigidity spec.

    Reported against the wide-field design, where the question is not whether
    the index stays sharp but whether it stays inside the search window the
    startup fiducial pass scans.
    """
    px_per_mm = sensor.px_x / coverage_mm
    base = solve(body, CameraPlacement(rise_mm=12.0), sensor)

    print(f"Sensitivity to mount error, at {coverage_mm:.0f} mm coverage "
          f"({px_per_mm:.1f} px/mm):\n")
    print(f"  {'rise':>6} {'tilt':>8} {'dtilt':>8} {'shift':>8} {'shift':>8}")
    print(f"  {'mm':>6} {'deg':>8} {'deg':>8} {'mm':>8} {'px':>8}")

    worst_px = 0.0
    for rise in [6.0, 9.0, 12.0, 15.0, 18.0]:
        s = solve(body, CameraPlacement(rise_mm=rise), sensor)
        d_tilt = s.tilt_deg - base.tilt_deg
        # Where the index mark lands on the sensor, relative to nominal.
        shift_mm = base.working_distance_mm * math.tan(math.radians(abs(d_tilt)))
        shift_px = shift_mm * px_per_mm
        worst_px = max(worst_px, shift_px)
        print(f"  {rise:6.1f} {s.tilt_deg:8.2f} {d_tilt:+8.2f} "
              f"{shift_mm:8.2f} {shift_px:8.0f}")

    frac = worst_px / sensor.px_x
    print()
    print(f"  Worst-case ROI drift over +/-6 mm of mount error: "
          f"{worst_px:.0f} px ({frac * 100:.1f}% of frame width).")
    print()
    if frac < 0.10:
        print("  The startup fiducial pass absorbs this comfortably. Rigidity")
        print("  is a nice-to-have here, not a hard constraint -- the wide")
        print("  field of view is doing the work.")
    else:
        print("  Drift exceeds 10% of frame. Widen the fiducial search window,")
        print("  or stiffen the mount.")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--sweep-tilt", action="store_true",
                    help="tabulate how mount error maps to aim error")
    ap.add_argument("--optimise", action="store_true",
                    help="search for the field of view that satisfies DoF and legibility")
    ap.add_argument("--f-number", type=float, default=2.8,
                    help="lens aperture (default: 2.8)")
    args = ap.parse_args()

    body = CANONET_QL17_GIII
    if args.sweep_tilt:
        sweep_tilt(body)
    elif args.optimise:
        optimise_coverage(body, f_number=args.f_number)
    else:
        report(body, solve(body, f_number=args.f_number))


if __name__ == "__main__":
    main()

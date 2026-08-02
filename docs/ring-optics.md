# Ring camera: go wide, not macro

## The result

The obvious design for reading engraved ring markings — a tight macro crop on
the index mark — is wrong. The solver (`tools/ring_optics.py`) says the
opposite: use a **wide-angle lens covering ~80 mm** and crop in software.

| | Tight crop (12 mm lens) | Wide field (2.5 mm lens) |
|---|---|---|
| Magnification | 0.306x | 0.045x |
| Depth of field @ f/2.8 | **0.22 mm** | **7.96 mm** |
| Barrel sag over readable arc | 2.39 mm | 2.39 mm |
| Digit height | 405 px | 60 px |
| ROI drift, ±6 mm mount error | — | 81 px (3.1% of frame) |
| Lens availability | 12 mm macro, special order | 2.5 mm M12, commodity |

The tight design fails outright: depth of field is 0.22 mm against 2.39 mm of
barrel curvature, so everything but the exact centre of the arc is blurred.

## Why it inverts

Depth of field at finite conjugate goes as `1/m²`. Dropping magnification from
0.31x to 0.045x buys ~36x more depth. The resolution you give up was never
needed — 405 px digits against a classifier that wants 20 is 20x of waste.

Trading that surplus resolution for depth of field solves three problems with
one decision:

1. **Depth of field** clears the barrel curvature with 3x margin.
2. **No macro lens.** A 2.5 mm M12 board lens focuses fine at 58 mm, so the
   short-working-distance problem disappears — no adjustable-focus module, no
   close-up dioptre, no autofocus variant.
3. **Rigidity stops being critical.** ±6 mm of mount error moves the index by
   81 px out of 2592 — about 3% of frame. The startup fiducial pass absorbs
   that without effort, so the mount needs to be *sturdy*, not *precise*.

Point 3 is the one that matters for the printed parts. The earlier assumption
that aim had to hold ±0.5° drove a heavy, over-ribbed, high-infill bracket.
At this field of view the requirement is roughly ±2°, which ordinary PETG in a
sane geometry hits without trying.

## Geometry (placeholder — needs real measurements)

Solved against estimated Canonet QL17 GIII figures:

- Working distance: **58.3 mm**
- Camera tilt: **67.8° below horizontal**

The tilt is much steeper than a first guess suggests — the barrel rings sit
only ~30 mm forward of the shoe but ~42 mm below it, so the ring camera looks
nearly straight down with a slight forward lean. Mount geometry should be
built around that from the start.

## Measurements still needed

Every number above depends on six figures taken from the actual body. Measure
from one datum — the centre of the shoe opening, at the top surface of the
rails:

1. Datum → topmost barrel surface, straight down (`drop_to_barrel_top_mm`)
2. Datum → aperture ring index mark, horizontally (`forward_to_aperture_index_mm`)
3. Datum → shutter ring index mark, horizontally (`forward_to_shutter_index_mm`)
4. Barrel outside diameter at the rings (`barrel_diameter_mm`)
5. Engraved digit height (`digit_height_mm`)
6. Whether both index marks sit at top-centre, or are offset around the barrel

Replace `CANONET_QL17_GIII` in `tools/ring_optics.py` and re-run
`--optimise`. If the recommended focal length lands more than 15% from a stock
M12 value, the tool says so and the camera should be re-sited rather than the
lens special-ordered.

## Open question: illumination

Wide field changes the lighting problem. A raking LED sized to graze a 12 mm
window will not evenly light 80 mm. Either accept uneven illumination and
normalise per-ROI in software (likely fine — the classifier sees a small crop
and can be trained on the local contrast it actually gets), or aim the raking
light specifically at the index region and let the rest of the frame fall off.
The fiducial search needs enough light across the frame to find the index in
the first place, so full darkness at the edges is not acceptable.

Resolve this against a real photo of the barrel from the shoe position.

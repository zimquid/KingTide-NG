# Build 1 — parts list

Personal build, Canonet QL17 GIII. Optimised for small size and minimum
soldering, not for manufacturability. PETG, so iterate freely.

## What changed, and why

Size and solder-count constraints kill the two-camera design:

- A muxed DVP bus is 13 signals per camera plus two TSSOP-16 bus switches.
  That is a custom PCB and ~40 fine-pitch joints.
- A second MCU instead of the mux adds a whole board and its power draw.
- One camera cannot cover both paths. Focused to include the barrel at 58 mm,
  a 2.5 mm f/2.8 lens has a depth of field of 58–67 mm. Infinity is not
  reachable from there, at any focus setting.

So the scene camera goes, and the **TSL2591 becomes the meter** rather than a
reference for one. The remaining camera reads the rings only.

### What this trades away

Lost: spot metering, matrix metering, zone-system display, live scene preview,
highlight-clipping warnings.

Kept: automatic metering, closed-loop "turn two clicks left" guidance,
automatic ring reading, shot logging. The core feature is intact.

This is defensible on a QL17 specifically — fixed 40 mm lens, so there is no
focal-length/FoV mismatch to correct for, and the camera's own meter was a
single centre-weighted CdS cell. A baffle over the TSL2591 sized to roughly
40 mm acceptance angle reproduces the original metering pattern.

**Upgrade path if spot metering is missed:** add a VEML7700 with a narrow
printed snoot. Its I2C address (0x10) does not collide with the TSL2591
(0x29), so it hangs on the same two wires — no extra pins, no extra soldering
beyond the module itself. Crude two-zone metering for about $3.

Two consequences worth noting:

- **The OV5640 is no longer required.** It was recommended for its clean
  exposure registers, which only mattered for scene metering. Ring reading
  does not care, so the stock OV2640 on the XIAO Sense is fine.
- **No M12 lens mount.** M12 boards are 32–38 mm square and would blow the
  size budget alone. A stock ~70° module lens gives 65 mm coverage at 58 mm
  working distance, inside the solver's 61.8–120 mm feasible window.

## Size budget

Envelope: **46 W × 38 D × 21 H mm**. For scale, a Canonet body is ~120 mm
wide, so this reads as a small block rather than a flash unit.

Depth is set by the OLED — a 27 mm module needs its fixings inboard of the lid
edge. Height is set by the XIAO stacked on the battery, which only fits
because the camera moved out to the cradle on its FPC and took ~6 mm out of
the stack.

| Item | Footprint |
|---|---|
| XIAO ESP32S3 + Sense boards, mated, camera detached | 21 × 17.5 × ~7 mm |
| Camera module (in the cradle, on FPC) | ~21 × 12 × 6 mm |
| 0.96" OLED module | 27 × 27 × 4 mm |
| TSL2591 breakout | ~19 × 13 × 3 mm |
| LiPo 502025 (~250 mAh) | 25 × 20 × 5 mm |
| PETG walls | 2 mm |

250 mAh is ample. Idle draw is the TSL2591 plus a sleeping S3 (~5 mA), and
guidance mode runs ~10 s per shot at ~150 mA — about 0.4 mAh per frame. The
cell limits you to tens of hours of standby, not to a shot count.

## Parts

Prices are rough 2026 AliExpress figures and move around; treat them as
ballpark. Search terms matter more than any specific listing.

| # | Part | Search term | Qty | ~$ | Notes |
|---|---|---|---|---|---|
| 1 | MCU + camera | `Seeed XIAO ESP32S3 **Sense**` | 1 | 15 | **Must be the Sense variant** — see the warning below. USB-C charging built in, so no TP4056. Buy from the official Seeed store; clones vary. |
| 2 | Light sensor | `TSL2591 light sensor module` / `GY-2591` | 1 | 4 | I2C 0x29. 600M:1 dynamic range. Get one with headers pre-soldered. |
| 3 | Display | `0.96 inch OLED I2C SSD1306 128x64 4pin` | 1 | 2 | 4 wires. Buy 2–3, they're cheap and easy to kill. |
| 4 | Battery | `LiPo 502025 250mAh` (or `502030`, `401220`) | 1 | 3 | Must have protection circuit. Check the JST polarity against the XIAO pads — it is not standardised. |
| 5 | Buttons | `6x6x5 tactile switch through hole` | 1 pack | 1 | Two needed. Through-hole, easy joints. |
| 6 | Wire | `30AWG silicone wire` | 1 set | 3 | Silicone insulation strips easily and stays flexible. Far nicer than Dupont for a tight enclosure. |
| 7 | Jumpers | `female-female Dupont 10cm` | 1 pack | 2 | For breadboarding before committing. |
| 8 | Inserts | `M2 heat set insert brass` | 1 pack | 3 | 6 needed (4 baseplate, 2 baffle). Melt into PETG with a soldering iron — far better than screwing into plastic when you'll open it repeatedly. |
| 9 | Screws | `M2 screw assortment` | 1 pack | 3 | ~10 needed at 5–10 mm. |
| 9b | Long screws | `M2 x 20mm` (or 25 mm) | 4 | 1 | **Easy to miss.** The lid, shell and baseplate are clamped by one screw through all three — that stack is ~22 mm, longer than most assortments carry. |
| 9c | Nuts | `M2 nut` | 1 pack | 1 | ~6 needed for the adjustment slots, tilt pivot and arc clamp, where there's no material for an insert. |
| 9d | Shoe clamp | `M3 x 10mm` + `M3 heat set insert` | 1 | 1 | The side screw that bears on the shoe rail. This, not the tongue fit, takes the load. |
| 10 | Spare camera | `XIAO ESP32S3 Sense camera module OV2640` | 1 | 5 | See the focus risk below. Cheap insurance. |
| 11 | FPC extension | `XIAO ESP32S3 Sense camera extension cable 24pin FPC` | 1 | 3 | Lets the camera sit in the tilting cradle with the XIAO in the shell. ~5 cm is plenty; longer degrades the pixel clock for no benefit. |

**~$47 all in**, less if you have wire, screws and inserts already.

### Buy the Sense variant, not the plain board

Listings usually have a dropdown, and the two are easy to confuse:

| Variant | ~$ | Camera? |
|---|---|---|
| XIAO ESP32S3 | 8 | **No** — no camera, no mic, no SD, and no camera connector |
| **XIAO ESP32S3 Sense** | 15 | Yes — MCU board + Sense expansion board + camera, all in the box |
| Sense expansion board only | 8 | For people who already own the MCU board |

The camera, microphone and microSD live entirely on the Sense expansion
board. The plain board cannot be upgraded without buying that expansion
separately, so the $7 saving is a false economy here.

Newer units ship an **OV3660** rather than the OV2640 many listings still
show. It makes no difference for ring reading — don't be surprised if the
silkscreen disagrees with the listing.

### Deliberately not buying

- **M12 lens + holder** — board is 32–38 mm square, blows the size budget, and
  the stock lens already lands in the feasible window.
- **TP4056 charger** — the XIAO has one on board.
- **Bus switches / second MCU** — no second camera.
- **IR LED and driver** — dropped for build 1. Falls back to shutter/aperture
  priority with manual entry when the rings can't be read.
- **Rotary encoder** — three more pins and more volume. With the rings read
  automatically, the only inputs left are ISO and a mode toggle. Two buttons
  covers it.

## Solder joints

Everything is on one I2C bus, which is what keeps this low.

| Connection | Joints |
|---|---|
| XIAO pads: SDA, SCL, 3V3, GND, 2× button | 6 |
| Battery to XIAO BAT pads | 2 |
| Buttons to ground rail | 2 |
| **Total** | **~10** |

Zero if the OLED and TSL2591 ship with headers on and you use Dupont jumpers
for those. The XIAO's BAT pads on the underside are the fiddliest — small, but
only two of them.

Wire the whole thing on the bench with jumpers and confirm it works before
anything goes in a printed shell.

## The one real risk: refocusing the lens

The ring camera must focus at ~58 mm. Stock modules focus at a metre plus.

The fix is to **rotate the lens barrel out by about a quarter turn** — 0.11 mm
of extension for a 2.5 mm lens, 0.14 mm for a 2.8 mm. Most tiny modules have a
threaded barrel held with a dab of glue; break the glue and turn it.

**Verify this on arrival before designing the shell around it.** If the XIAO
camera's lens turns out to be potted solid, options are:

1. Try the spare module (item 10) — batches differ.
2. A cheap clip-on phone macro lens as a supplementary element. A +17 D lens
   in front of an infinity-focused lens puts focus at ~58 mm; +20 D gives
   ~50 mm, close enough to trim with the mount.
3. Move the camera further back in the housing to increase working distance —
   but the solver's feasible window caps how far that helps before the ring
   span underfills the frame.

## Bring-up order

1. XIAO + OLED + TSL2591 on jumpers. Get a lux reading on screen.
2. Calibrate lux → EV against a known meter. Store the constant in NVS.
3. Closed-loop guidance with **manually entered** aperture and shutter. At
   this point it is already a working meter and worth using.
4. Refocus the camera, tape it in roughly the right place, capture barrel
   frames, check the digits are legible.
5. Only then design the printed shell around geometry you have measured.

Step 3 is the useful checkpoint — it delivers the core feature before any of
the ring-reading risk is taken on.

# Firmware — build 1

Metering and closed-loop guidance with **manually entered** aperture and
shutter. This is bring-up steps 1–3 from `docs/bom.md`: a complete, usable
meter before any ring-reading risk is taken on. When the ring camera lands it
replaces the manual entry and nothing else here changes.

## Build

```sh
pio run -e xiao_esp32s3 -t upload
pio device monitor
```

Host-side tests for the photographic math need no hardware:

```sh
cd test && make check
```

## Controls

| Input | Action |
|---|---|
| A short | next field (ISO → aperture → shutter → priority) |
| A long | calibration screen |
| B short | increment selected field |
| B long | decrement, then auto-repeats |

## Layout

| File | Role |
|---|---|
| `src/exposure.*` | Photographic math. Pure, no Arduino deps, host-testable. |
| `src/body_profile.*` | QL17 ring detents; snapping and click counting. |
| `src/meter.*` | TSL2591 with non-blocking auto-ranging. |
| `src/ui.*` | SSD1306 rendering. |
| `src/settings.*` | NVS persistence. |
| `src/buttons.*` | Debounce, long-press, auto-repeat. |
| `test/` | Host tests — 29 checks against known photographic values. |

## Things worth knowing

**Auto-ranging is not optional.** The TSL2591's ~19 stops only exist if gain
and integration time are driven across the full ladder. Fixed at one setting
it saturates outdoors and reads noise indoors. `meter.cpp` walks a 12-rung
gain × integration ladder with hysteresis between the step-up and step-down
thresholds so it cannot chatter.

**Metering is non-blocking.** An integration period is 100–600 ms and
re-ranging may need several. Blocking the loop for that long would freeze the
needle exactly while the user is turning a ring and watching it, which is the
one moment the display has to stay live. `meter::poll()` returns true only
when a reading completes.

**Ring detents are compared in stops, not raw numbers.** For apertures a stop
is `2·log2(N)`, for shutter times it is `log2(t)`. Using raw f-numbers would
skew the nearest-detent search at the fast end of the QL17's ring, where
f/1.7 → f/2 is only 0.47 stops rather than a full one.

**Engraved f-numbers are rounded, and it costs ~0.08 stops.** The stop below
f/16 is really f/11.314, not the "11" on the ring. The tests pin this
explicitly so it is not mistaken for a bug later.

**NVS writes are coalesced.** Holding a button would otherwise write on every
auto-repeat and burn through the flash erase budget.

## Calibration

The default lux→EV constant is derived, not measured:

```
EV100 = log2(E) + log2(8/π) = log2(E) + 1.348
```

for a cosine-response sensor seeing a uniform luminance over a hemisphere.
Fitting the baffle narrows the acceptance angle and collects less light, so
**the constant must be re-solved once the baffle is on**. Hold A, point at an
evenly lit surface, dial in the EV a trusted meter reports, press A to store.

Expect ±1/3 stop across normal illuminants afterwards. The silicon response is
not a photopic V(λ) curve, so tungsten and other IR-rich sources will drift
further than daylight.

## Not yet implemented

- Ring camera and everything downstream of it (fiducial alignment, ROI
  classification, teach mode)
- Reciprocity failure compensation
- Shot logging
- Sleep states — currently runs flat out, so battery life is hours not days

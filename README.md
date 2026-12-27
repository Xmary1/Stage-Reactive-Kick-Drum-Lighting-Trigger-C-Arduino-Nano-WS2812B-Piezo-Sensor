# Stage-Reactive Kick Drum LED Trigger

A low-latency, non-blocking embedded lighting controller built with an **Arduino Nano**, a **36-LED WS2812/WS2812B strip**, and a **piezoelectric trigger sensor**. Designed and field-tested for live stage use inside an acoustic kick drum, firing clean flash effects synchronized to each hit while filtering out acoustic crosstalk from surrounding drums and stage gear.
---

## Key Features

* **Non-blocking timing (`millis()`):** Zero `delay()` calls in the main loop, keeping sensor polling continuous during fade-outs so fast double-kick passages aren't dropped.
* **Peak detection (`2 ms` window):** Samples the rising waveform after threshold crossing to capture true strike intensity instead of triggering on the initial slope.
* **Anti-double-trigger cooldown (`55 ms`):** Ignores secondary drumhead resonance while supporting up to ~18 hits/sec (16th notes at ~270 BPM).
* **True-zero standby:** Uses brightness scaling followed by `FastLED.clear()` and `FastLED.setBrightness(0)` so LEDs turn completely off between hits (avoiding the dim residual glow caused by 8-bit `fadeToBlackBy()` rounding).
* **Software power limiting:** Caps current draw at `400 mA` (`5 V`) via `FastLED.setMaxPowerInVoltsAndMilliamps()`, allowing safe single-rail operation directly from the Arduino Nano `5V` pin / USB port without a bulky external PSU.

---

## Hardware (BOM)

| Component | Qty | Notes |
| :--- | :---: | :--- |
| Arduino Nano (ATmega328P) | 1 | Powered via USB |
| WS2812 / WS2812B LED strip | 1 | 36 LEDs, 5 V |
| Piezo sensor + analog adapter module | 1 | `S`, `+`, `-` pinout (includes protection circuitry) |
| 330 Ω – 470 Ω resistor *(recommended)* | 1 | In series on the `DIN` data line |
| Thick foam tape / dampening pad | 1 | Mechanical isolation for stage mounting |

---

## Wiring

| Arduino Nano | Connected To | Pin |
| :---: | :--- | :---: |
| `5V` | WS2812 Strip & Piezo Module | `+5V` / `+` |
| `GND` | WS2812 Strip & Piezo Module | `GND` / `-` |
| `D6` | WS2812 Strip *(via 330 Ω–470 Ω resistor, if used)* | `DIN` |
| `A0` | Piezo Analog Module | `S` |

> **Tip:** Make sure you wire `D6` to the `DIN` (input) end of the LED strip—check the directional arrows printed on the PCB. Because the Nano has two `GND` pins, each module can use its own `GND` pin; splice or share the single `5V` pin. For live gigs, secure Dupont headers with hot glue or tape to withstand kick-drum vibrations.

---

## Power Budget

At full white brightness, 36 WS2812 LEDs can draw up to `36 × 60 mA ≈ 2.16 A`. Running a single pure color (e.g., `CRGB::Red`) caps worst-case demand at `~720 mA`, and short percussive flashes reduce average draw further.

This project enforces a hard software ceiling:

```cpp
FastLED.setMaxPowerInVoltsAndMilliamps(5, 400);
```

This keeps USB/Nano rail power safely under `400 mA` while still delivering bright stage output inside the shell. If you later move to an external `5 V / 1 A` supply wired directly to the strip (sharing a common `GND` with the Nano), you can raise the limit to `800 mA`.

---

## Setup & Upload

1. Install **Arduino IDE**.
2. Open **Sketch → Include Library → Manage Libraries...** (`Ctrl + Shift + I`), search for **FastLED** *(Daniel Garcia)*, and install it.
3. Connect the Arduino Nano via USB.
4. Select **Board:** `Arduino Nano` (if upload fails on a clone board, set **Processor:** `ATmega328P (Old Bootloader)`).
5. Open the `.ino` sketch, adjust the calibration constants below for your drum and venue, and click **Upload**.

---

## Calibration & Configuration

All tuning constants live at the top of the sketch:

| Constant | Default | Valid Range | Purpose |
| :--- | :---: | :---: | :--- |
| `THRESHOLD` | `400` | `1 – 1022` | Minimum analog reading (`0–1023`) to register a hit. Raise to reject crosstalk. |
| `MAX_HIT_VAL` | `800` | `THRESHOLD + 1 – 1023` | Reading mapped to 100% brightness (`255`). |
| `PEAK_WINDOW_MS` | `2` | `1 – 5 ms` | Sampling window to capture true peak amplitude after threshold crossing. |
| `COOLDOWN_MS` | `55` | `35 – 120 ms` | Lockout period preventing double-triggers from head sustain. |
| `FADE_INTERVAL` | `10` | `5 – 20 ms` | Frame interval for fade updates (`10 ms` ≈ 100 FPS). |
| `FADE_SPEED` | `22` | `1 – 255` | Brightness subtracted per frame. Total fade time ≈ `(255 / FADE_SPEED) × FADE_INTERVAL` (~`115–120 ms` at defaults). |

### Recommended Presets

* **Home / quiet practice (dynamic sensitivity):**
  `THRESHOLD = 100`, `MAX_HIT_VAL = 600`, `COOLDOWN_MS = 55`, `FADE_SPEED = 22`
* **Live stage / loud band (crosstalk rejection + full brightness on every valid hit):**
  `THRESHOLD = 750` *(or `800`)*, `MAX_HIT_VAL = 751` *(or `801`)*
  *Setting `MAX_HIT_VAL` to `THRESHOLD + 1` forces every hit passing the gate straight to maximum brightness (`255`), preventing the LEDs from looking dim when you raise `THRESHOLD` for noisy stages.*
* **Fast double-kick strobe effect:**
  `COOLDOWN_MS = 40`, `FADE_SPEED = 50`

---

## Engineering Notes from Live Testing

* **Live acoustic crosstalk (12" rack tom & 16" floor tom):** On stage, shell-mounted rack toms and floor-coupled low frequencies pushed ambient piezo spikes past `500`. Raising `THRESHOLD` to `750–800` alongside `MAX_HIT_VAL = THRESHOLD + 1` eliminated false triggers without sacrificing flash brightness.
* **Sensor placement & mechanical decoupling:** Avoid placing the piezo directly under the beater impact point. Mounting it on the **batter head near the rim** (3–4 cm from the hoop) isolates it from rack-tom vibrations transmitted through the wooden shell, and adding a thin foam/double-sided tape layer damps low-frequency stage bleed.
* **Why `fadeToBlackBy()` was replaced:** Using FastLED's `fadeToBlackBy()` left a faint persistent red glow because 8-bit integer truncation prevented channel values of `1–2` from decaying to `0`. Switching to explicit `currentBrightness` tracking with a forced `FastLED.clear()` cut-off fixed standby completely.
* **Analog headroom:** While the ATmega328P ADC reads `0–1023` (`0–5 V`), analog piezo adapter modules typically clamp signals slightly below `5 V` (~`850–950`). Avoid setting `THRESHOLD` above `850` unless verified via Serial Monitor.

---

## Possible Next Steps

* Physical toggle switch or rotary potentiometer for on-stage `THRESHOLD` and color presets without reflashing.
* Custom PCB / soldered protoboard enclosure with strain relief for touring durability.
* Optional Serial Monitor calibration sketch for measuring stage noise floors during soundcheck.

---

## License

MIT License — feel free to adapt this for your own kit.

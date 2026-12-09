# Adaptive Duration Irrigation System — Technical & Presentation Guide

> **Presentation Summary:**
> *"Sistem menyesuaikan durasi penyiraman dengan memperbarui estimasi respons kelembapan tanah berdasarkan hasil penyiraman sebelumnya."*

---

## 1. What Makes This System Adaptive?

A standard automatic watering system only compares soil moisture against a fixed threshold (for example, turning the pump ON below 45% and OFF above 60%, or running a fixed timer). That approach does not know how big the pot is, how dry the soil is, or how fast the pump wets the media—so it tends to overwater small pots and underwater large/dry pots.

This system is **adaptive** because it measures **how much soil moisture rises for every second the pump runs**, updates its internal response estimate (`K_hat`) after each watering cycle, and uses that updated estimate to calculate the **next watering duration** (`T_next`).

- **Method:** Adaptive Pulse-and-Soak Duration Control with Online Gain Estimation (Exponential Moving Average + Under-Relaxed Proportional Sizing)
- **Source Code:**
  - Controller math & state logic: `firmware/irigasi_web_ui/adaptive_controller.h`
  - ESP32 firmware integration: `firmware/irigasi_web_ui/irigasi_web_ui.ino`
  - Web dashboard UI: `firmware/irigasi_web_ui/web_page.h`
  - Automated unit & simulation tests: `firmware/irigasi_web_ui/tests/test_adaptive_controller.cpp`
  - Flowchart (draw.io): `docs/diagrams/adaptive_irrigation_flowchart.drawio`

---

## 2. How It Works (5-Step Adaptive Loop)

Every time soil moisture falls below the start threshold (`M < M_on`) and is more than 1% below the target (`M_target - M > 1%`), the ESP32 starts an adaptive watering episode:

1. **Read moisture before watering (`M_before`)**
   The ESP32 records the current soil moisture reading from GPIO35.
2. **Water for a calculated duration (`T`) at constant pump power**
   The MOSFET pump (GPIO14) runs at a fixed PWM duty (default 100%) for `T` seconds, then turns OFF. Keeping PWM constant ensures duration is directly comparable across cycles.
   - On the very first cycle before any response has been learned (`kValid == false`), the system uses a safe conservative probe pulse: `T = 3.0 s`.
   - Once `K_hat` has been learned, `T` is calculated directly from the remaining moisture deficit and `K_hat`.
3. **Wait for water to soak in (`PERESAPAN`), then read again (`M_after`)**
   The pump stays OFF for `soakSec` (default 15 s) so water penetrates the soil around the sensor. Afterward, the ESP32 takes a fresh 12-sample averaged ADC reading (`M_after`).
4. **Calculate observed soil response (`g`)**
   The ESP32 computes how many percentage points moisture increased per second of pumping.
5. **Update the response estimate (`K_hat`) and calculate the next duration (`T_next`)**
   - If target is reached (`M_after >= M_target - 1%`), the episode ends and the learned `K_hat` is saved to ESP32 NVS Flash so it persists across reboots.
   - Otherwise, the updated `K_hat` is used to compute a bounded `T_next` (between 2 s and 10 s) for the next cycle.

---

## 3. Formulas (Plain-Text Reference)

### Step A — Moisture Gain in This Cycle
```text
deltaM = M_after - M_before
```

### Step B — Observed Response Rate (`g`, in percentage points per second)
Only calculated when the reading is valid (`flowOk`, unclamped moisture `2% < M < 98%`, pulse `T >= 0.5 s`, and `deltaM >= 1.0%`):
```text
g = clamp(deltaM / T, 0.05, 5.00)    [pp/s]
```

### Step C — Update Response Estimate (`K_hat`) via EMA
- First valid observation (`kValid == false`):
  ```text
  K_hat = g
  ```
- Subsequent observations (`lambda = 0.50`):
  ```text
  K_hat_new = (0.50 * K_hat_old) + (0.50 * g)
  ```

### Step D — Calculate Next Pulse Duration (`T_next`)
With under-relaxation factor `beta = 0.85` (aims for 85% of the remaining deficit to avoid overshooting):
```text
err    = M_target - M_after
T_next = clamp((0.85 * err) / K_hat, 2.0, 10.0)    [seconds]
```

### Why Duration Adapts Automatically
- **Soil wets slowly (small `K_hat`)** -> dividing by a smaller `K_hat` produces a **longer** pulse `T_next` for the same deficit.
- **Soil wets quickly (large `K_hat`)** -> dividing by a larger `K_hat` produces a **shorter** pulse `T_next` to prevent overwatering.
- **Always bounded:** Every single pulse is clamped to `2.0–10.0 s`, every episode is capped at `6` cycles and `45 s` total pump time.

---

## 4. Worked Test Examples

All numbers below are verified directly by `firmware/irigasi_web_ui/tests/test_adaptive_controller.cpp`.

### Example 1 — Response Drops on Cycle 2 -> Duration Automatically Lengthens

**Setup:** Target moisture `M_target = 60%`.

**Cycle 1:**
- Moisture before pulse: `M_before = 40.0%`
- Pump runs for: `T_1 = 2.0 s`
- Moisture after soak: `M_after = 44.0%` (`deltaM = +4.0%`)
- Observed response:
  ```text
  g_1 = (44.0 - 40.0) / 2.0 = 2.00 pp/s
  ```
- First learned estimate: `K_hat = 2.00 pp/s`
- Remaining deficit: `60.0 - 44.0 = 16.0%`
- Calculated next duration:
  ```text
  T_next = clamp((0.85 * 16.0) / 2.00, 2.0, 10.0) = 6.80 s
  ```

**Cycle 2 (slower media response):**
- Suppose a `2.0 s` pulse now only raises moisture from `44.0%` to `46.0%` (`deltaM = +2.0%`).
- Observed response:
  ```text
  g_2 = (46.0 - 44.0) / 2.0 = 1.00 pp/s
  ```
- Updated EMA estimate:
  ```text
  K_hat = (0.50 * 2.00) + (0.50 * 1.00) = 1.50 pp/s
  ```
- Now, for the **exact same 16% moisture deficit**:
  ```text
  T_next = clamp((0.85 * 16.0) / 1.50, 2.0, 10.0) = 9.07 s
  ```
- **Result:** Because the observed soil response dropped from `2.00` to `1.00 pp/s`, the controller lowered `K_hat` to `1.50 pp/s` and automatically increased the watering duration from `6.80 s` to `9.07 s` (while still capping any huge deficit at `10.0 s`).

---

### Example 2 — Same Firmware Tested on 3 Different Pots (Cold Start)

All three pots run the **exact same firmware** starting from `35.0%` moisture with `M_target = 60.0%` (stop band `>= 59.0%`) and no prior `K_hat` stored.

#### Case 2A: Fast / Small Pot (True Gain = `2.50 pp/s`)

| Cycle | Pulse `T` | Moisture Change | Observed `g` | Updated `K_hat` | Next `T` | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| 1 | `3.00 s` | `35.0% -> 42.5%` (`+7.5%`) | `2.50 pp/s` | `2.50 pp/s` | `5.95 s` | Continue |
| 2 | `5.95 s` | `42.5% -> 57.4%` (`+14.9%`) | `2.50 pp/s` | `2.50 pp/s` | `2.00 s` | Continue |
| 3 | `2.00 s` | `57.4% -> 62.4%` (`+5.0%`) | `2.50 pp/s` | `2.50 pp/s` | `0.00 s` | **Target Reached (10.95 s total)** |

#### Case 2B: Medium Pot (True Gain = `1.20 pp/s`)

| Cycle | Pulse `T` | Moisture Change | Observed `g` | Updated `K_hat` | Next `T` | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| 1 | `3.00 s` | `35.0% -> 38.6%` (`+3.6%`) | `1.20 pp/s` | `1.20 pp/s` | `10.00 s` | Continue |
| 2 | `10.00 s` | `38.6% -> 50.6%` (`+12.0%`) | `1.20 pp/s` | `1.20 pp/s` | `6.66 s` | Continue |
| 3 | `6.66 s` | `50.6% -> 58.6%` (`+8.0%`) | `1.20 pp/s` | `1.20 pp/s` | `2.00 s` | Continue |
| 4 | `2.00 s` | `58.6% -> 61.0%` (`+2.4%`) | `1.20 pp/s` | `1.20 pp/s` | `0.00 s` | **Target Reached (21.66 s total)** |

#### Case 2C: Slow / Large Dry Pot (True Gain = `0.55 pp/s`)

| Cycle | Pulse `T` | Moisture Change | Observed `g` | Updated `K_hat` | Next `T` | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| 1 | `3.00 s` | `35.0% -> 36.7%` (`+1.7%`) | `0.55 pp/s` | `0.55 pp/s` | `10.00 s` | Continue |
| 2 | `10.00 s` | `36.7% -> 42.2%` (`+5.5%`) | `0.55 pp/s` | `0.55 pp/s` | `10.00 s` | Continue |
| 3 | `10.00 s` | `42.2% -> 47.7%` (`+5.5%`) | `0.55 pp/s` | `0.55 pp/s` | `10.00 s` | Continue |
| 4 | `10.00 s` | `47.7% -> 53.2%` (`+5.5%`) | `0.55 pp/s` | `0.55 pp/s` | `10.00 s` | Continue |
| 5 | `10.00 s` | `53.2% -> 58.7%` (`+5.5%`) | `0.55 pp/s` | `0.55 pp/s` | `2.09 s` | Continue |
| 6 | `2.00 s`* | `58.7% -> 59.8%` (`+1.1%`) | `0.55 pp/s` | `0.55 pp/s` | `0.00 s` | **Target Reached (45.00 s total)** |

*\*Cycle 6 was automatically clamped from `2.09 s` to `2.00 s` to respect the 45 s cumulative session cap, soaked, reached `59.8% >= 59.0%`, and finished cleanly.*

---

### Example 3 — Safety & Fault Handling Cases

| Scenario | What Happens in the Controller | Outcome |
| :--- | :--- | :--- |
| **Disconnected sensor / empty water tank** | `deltaM < 1.0%` on 3 consecutive cycles (`35.0% -> 35.2% -> 35.3% -> 35.4%`). Controller does **not** divide by noise; `K_hat` is preserved (`1.50 pp/s`), pulse steps up `1.5x` (`3.0s -> 4.5s -> 6.75s`), then stops on cycle 3. | `GANGGUAN: Soil tdk naik!` (Pump OFF, alarm ON) |
| **Target reached with small `deltaM`** | On cycle 3, moisture moves `58.5% -> 59.2%` (`deltaM = +0.7% < 1.0%`), which is already inside target band (`>= 59.0%`). Target check runs **before** the no-response fault check. | **Success** (returns to `PEMANTAUAN`, no false alarm) |
| **Sensor saturated at 0% (bone dry)** | `M_before = 0.0% -> M_after = 18.0%`. Because `0.0%` is clamped at the sensor floor, `K_hat` update is skipped for that cycle, while the no-response counter clears. | Continues cleanly; learns `K_hat` on the next unclamped cycle |
| **No-Flow detected (YF-S201 enabled)** | Water flow pulses stop on GPIO27 (`flowOk = false`). Pump shuts off immediately and `K_hat` is frozen so dry-run cycles never corrupt the learned estimate. | `GANGGUAN: Tidak ada aliran` |
| **Episode cap exceeded before target** | Reaches `6` cycles or `45 s` cumulative pump time while still below `M_target - 1%`. | `GANGGUAN: Batas waktu max` |

---

## 5. System Configuration & Hardware Map

### Controller Constants

| Constant | Default Value | Description |
| :--- | :---: | :--- |
| `ADAPT_T_INIT_S` | `3.0 s` | Initial probe duration before `K_hat` is learned |
| `ADAPT_T_MIN_S` / `ADAPT_T_MAX_S` | `2.0 s` / `10.0 s` | Minimum and maximum single-pulse duration |
| `ADAPT_BETA_RELAX` | `0.85` | Under-relaxation factor to prevent overshoot |
| `ADAPT_EMA_LAMBDA` | `0.50` | EMA update weight for new observations |
| `ADAPT_STOP_EPS_PCT` | `1.0%` | Stop tolerance (`M >= M_target - 1.0%`) |
| `ADAPT_DELTA_M_MIN_PCT` | `1.0%` | Minimum moisture rise required to update `K_hat` |
| `ADAPT_K_MIN_PPS` / `ADAPT_K_MAX_PPS` | `0.05` / `5.00 pp/s` | Safe floor/ceiling on `K_hat` |
| `ADAPT_MAX_CYCLES` | `6` | Maximum pulses per watering episode |
| `BATAS_PROTEKSI_SIRAM_MS` | `45,000 ms` (45 s) | Always-ON cumulative pump safety cap |
| `ADAPT_NO_RESP_LIMIT` | `3` | Consecutive low-response cycles before fault |

### ESP32 Pin Assignment

| Component | GPIO | Notes |
| :--- | :---: | :--- |
| Capacitive Soil Sensor | `GPIO35` | ADC1_CH7 (Wi-Fi safe, input-only, 12x oversample + EMA) |
| YF-S201 Water Flow Sensor | `GPIO27` | Interrupt input via level shifter (450 pulses/L, 2 ms glitch filter) |
| 16x2 I2C LCD | `GPIO21` / `GPIO22` | SDA / SCL (auto-scan I2C address) |
| MOSFET Pump PWM | `GPIO14` | 1 kHz 8-bit LEDC PWM (constant `fixedDuty` during adaptive pulses) |
| Active 5V Buzzer | `GPIO32` | Via NPN transistor (1k base resistor) |

---

## 6. Limitations & Verification Notes

- **Physical factors:** Observed soil response `g` is sensitive to sensor probe placement, soil compaction, dripper distance, and percolation delay (`soakSec`).
- **Simulation vs. Field Proof:** The math, edge-case guards, and closed-loop convergence are verified via automated C++ tests and ESP32 compilation; real-world effectiveness of the adaptive tuning should still be validated through physical pot/bench experiments, and formal theoretical citations should be checked against primary academic sources.

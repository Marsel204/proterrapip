#pragma once
#include <math.h>
#include <stdint.h>

// ============================================================================
// Adaptive Pulse-and-Soak Duration Controller
//
// Core loop:
//   1. Read soil moisture before watering (M_before)
//   2. Run pump at fixed PWM duty for T_k seconds, then stop
//   3. Wait for water percolation (T_soak), then read settled moisture (M_after)
//   4. Compute observed soil response:
//        g_k = clamp((M_after - M_before) / T_k, K_MIN, K_MAX)   [pp/s]
//   5. Update soil response estimate via EMA and compute next duration:
//        K_hat  = (1 - LAMBDA) * K_hat + LAMBDA * g_k            (init: g_1)
//        T_next = clamp(BETA * (M_target - M_after) / K_hat, T_MIN, T_MAX)
// ============================================================================

constexpr float    ADAPT_BETA_RELAX        = 0.85f; // Under-relaxation to prevent overshoot
constexpr float    ADAPT_EMA_LAMBDA        = 0.50f; // EMA forgetting factor for K_hat
constexpr float    ADAPT_STOP_EPS_PCT      = 1.0f;  // Stop when M >= maxPct - eps
constexpr float    ADAPT_DELTA_M_MIN_PCT   = 1.0f;  // Ignore deltaM below sensor noise
constexpr float    ADAPT_K_MIN_PPS         = 0.05f; // Floor on K_hat (prevents div-by-zero)
constexpr float    ADAPT_K_MAX_PPS         = 5.00f; // Ceiling on K_hat
constexpr float    ADAPT_T_INIT_S          = 3.0f;  // Conservative initial probe pulse (s)
constexpr float    ADAPT_T_MIN_S           = 2.0f;  // Min pulse duration (s)
constexpr float    ADAPT_T_MAX_S           = 10.0f; // Max pulse duration per cycle (s)
constexpr float    ADAPT_MIN_VALID_PULSE_S = 0.5f;  // Min pulse length to estimate gain
constexpr uint8_t  ADAPT_MAX_CYCLES        = 6;     // Always-ON max pulses per episode
constexpr uint8_t  ADAPT_NO_RESP_LIMIT     = 3;     // Fault after 3 cycles with deltaM < min

constexpr uint32_t BATAS_PROTEKSI_SIRAM_MS = 45000; // Always-ON cumulative pump limit

struct AdaptiveControllerState {
  bool     kValid                = false;
  float    kHatPps               = 1.00f;
  float    lastObsGainPps        = 0.0f;
  uint8_t  siklusKe              = 0;
  uint8_t  gagalResponBerturut   = 0;
  float    mSebelumPulsa         = 0.0f;
  float    lastDeltaM            = 0.0f;
  float    lastPulseSec          = ADAPT_T_INIT_S;
  float    nextPulseSec          = ADAPT_T_INIT_S;
  uint32_t akumulasiWaktuSiramMs = 0;
};

enum AdaptiveEvalOutcome : uint8_t {
  ADAPT_CONTINUE = 0,
  ADAPT_TARGET_REACHED,
  ADAPT_FAULT_NO_RESPONSE,
  ADAPT_FAULT_SESSION_CAP
};

struct AdaptiveEvalResult {
  AdaptiveEvalOutcome outcome     = ADAPT_CONTINUE;
  bool                gainUpdated = false;
  bool                noResponse  = false;
  float               gObsPps     = 0.0f;
  float               deltaM      = 0.0f;
  float               nextPulseS  = ADAPT_T_INIT_S;
};

inline float adaptClampf(float v, float lo, float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

inline float adaptiveComputeNextDurationS(const AdaptiveControllerState& st,
                                          float currentM,
                                          float targetM) {
  float err = targetM - currentM;
  if (err <= ADAPT_STOP_EPS_PCT) return 0.0f;
  if (!st.kValid) return ADAPT_T_INIT_S;
  float kSafe = adaptClampf(st.kHatPps, ADAPT_K_MIN_PPS, ADAPT_K_MAX_PPS);
  float tRaw  = (ADAPT_BETA_RELAX * err) / kSafe;
  return adaptClampf(tRaw, ADAPT_T_MIN_S, ADAPT_T_MAX_S);
}

inline uint32_t adaptiveClampPulseToBudgetMs(float durSec, uint32_t accumulatedMs) {
  float durClamped = adaptClampf(durSec, ADAPT_T_MIN_S, ADAPT_T_MAX_S);
  uint32_t sisaBudgetMs = (accumulatedMs < BATAS_PROTEKSI_SIRAM_MS)
                        ? (BATAS_PROTEKSI_SIRAM_MS - accumulatedMs) : 0;
  uint32_t durMs = (uint32_t)lroundf(durClamped * 1000.0f);
  if (durMs > sisaBudgetMs) durMs = sisaBudgetMs;
  return durMs;
}

inline AdaptiveEvalResult adaptiveEvaluateCycle(AdaptiveControllerState& st,
                                                float mAfter,
                                                float targetM,
                                                bool flowOk) {
  AdaptiveEvalResult res;
  float deltaM  = mAfter - st.mSebelumPulsa;
  st.lastDeltaM = deltaM;
  res.deltaM    = deltaM;

  bool tidakClamp = (st.mSebelumPulsa > 2.0f && st.mSebelumPulsa < 98.0f &&
                     mAfter > 2.0f && mAfter < 98.0f);
  bool pulseValid = (st.lastPulseSec >= ADAPT_MIN_VALID_PULSE_S);

  // 1) Update K_hat via EMA only on valid, non-clamped, flow-verified responses
  if (flowOk && tidakClamp && pulseValid && deltaM >= ADAPT_DELTA_M_MIN_PCT) {
    float gObs = adaptClampf(deltaM / st.lastPulseSec, ADAPT_K_MIN_PPS, ADAPT_K_MAX_PPS);
    if (!st.kValid) {
      st.kHatPps = gObs;
      st.kValid  = true;
    } else {
      st.kHatPps = (1.0f - ADAPT_EMA_LAMBDA) * st.kHatPps + ADAPT_EMA_LAMBDA * gObs;
    }
    st.kHatPps             = adaptClampf(st.kHatPps, ADAPT_K_MIN_PPS, ADAPT_K_MAX_PPS);
    st.lastObsGainPps      = gObs;
    st.gagalResponBerturut = 0;
    res.gainUpdated        = true;
    res.gObsPps            = gObs;
  } else if (deltaM >= ADAPT_DELTA_M_MIN_PCT) {
    // Measurable moisture rise (e.g. from saturated floor); skip K_hat update but clear no-resp streak
    st.gagalResponBerturut = 0;
  }

  // 2) Check target reached BEFORE faulting on low deltaM
  float err = targetM - mAfter;
  if (err <= ADAPT_STOP_EPS_PCT) {
    st.akumulasiWaktuSiramMs = 0;
    st.gagalResponBerturut   = 0;
    st.nextPulseSec          = adaptiveComputeNextDurationS(st, mAfter, targetM);
    res.nextPulseS           = st.nextPulseSec;
    res.outcome              = ADAPT_TARGET_REACHED;
    return res;
  }

  // 3) Guard against dry run / disconnected sensor when pulse was long enough and deltaM < min
  if (pulseValid && deltaM < ADAPT_DELTA_M_MIN_PCT) {
    st.gagalResponBerturut++;
    res.noResponse = true;
    if (st.gagalResponBerturut >= ADAPT_NO_RESP_LIMIT) {
      res.outcome = ADAPT_FAULT_NO_RESPONSE;
      return res;
    }
  }

  // 4) Check always-ON session caps before pulsing again
  if (st.siklusKe >= ADAPT_MAX_CYCLES || st.akumulasiWaktuSiramMs >= BATAS_PROTEKSI_SIRAM_MS) {
    res.outcome = ADAPT_FAULT_SESSION_CAP;
    return res;
  }

  // 5) Compute next adaptive duration (step up probe if moisture did not respond yet)
  if (res.noResponse) {
    st.nextPulseSec = adaptClampf(st.lastPulseSec * 1.5f, ADAPT_T_MIN_S, ADAPT_T_MAX_S);
  } else {
    st.nextPulseSec = adaptiveComputeNextDurationS(st, mAfter, targetM);
  }
  res.nextPulseS = st.nextPulseSec;
  res.outcome    = ADAPT_CONTINUE;
  return res;
}

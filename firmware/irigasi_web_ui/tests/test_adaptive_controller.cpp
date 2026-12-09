#include "../adaptive_controller.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

static int g_failures = 0;

static void check(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    g_failures++;
  }
}

static void checkNear(float actual, float expected, float tol, const char* msg) {
  if (std::fabs(actual - expected) > tol) {
    std::fprintf(stderr, "FAIL: %s (actual=%.4f expected=%.4f tol=%.4f)\n",
                 msg, actual, expected, tol);
    g_failures++;
  }
}

// 1. Worked example from specification:
//    T=2s, M: 40% -> 44% => g = (44-40)/2 = 2.0 pp/s.
//    Next cycle with smaller response lowers K_hat => longer duration for same deficit,
//    while still clamped within [ADAPT_T_MIN_S, ADAPT_T_MAX_S].
static void testPromptExampleAndSlowerResponse() {
  AdaptiveControllerState st;
  st.siklusKe = 1;
  st.mSebelumPulsa = 40.0f;
  st.lastPulseSec = 2.0f;
  st.akumulasiWaktuSiramMs = 2000;

  AdaptiveEvalResult r1 = adaptiveEvaluateCycle(st, 44.0f, 60.0f, true);
  check(r1.outcome == ADAPT_CONTINUE, "example cycle 1 continues");
  check(r1.gainUpdated, "example cycle 1 updates gain");
  checkNear(r1.gObsPps, 2.0f, 1e-4f, "example g = (44-40)/2 = 2.0 pp/s");
  check(st.kValid, "kValid becomes true after first valid observation");
  checkNear(st.kHatPps, 2.0f, 1e-4f, "first K_hat initialized to g_1 = 2.0");
  checkNear(st.lastObsGainPps, 2.0f, 1e-4f, "lastObsGainPps recorded");

  // Duration for 16% deficit at K_hat = 2.0: 0.85 * 16 / 2.0 = 6.8s
  float durAtK2 = adaptiveComputeNextDurationS(st, 44.0f, 60.0f);
  checkNear(durAtK2, 6.8f, 1e-3f, "T_next for 16% deficit at K=2.0 is 6.8s");
  checkNear(r1.nextPulseS, 6.8f, 1e-3f, "eval nextPulseS matches 6.8s");

  // Next cycle has smaller observed response: 44% -> 46% in 2.0s => g_2 = 1.0 pp/s
  st.siklusKe = 2;
  st.mSebelumPulsa = 44.0f;
  st.lastPulseSec = 2.0f;
  st.akumulasiWaktuSiramMs = 4000;

  AdaptiveEvalResult r2 = adaptiveEvaluateCycle(st, 46.0f, 60.0f, true);
  check(r2.gainUpdated, "cycle 2 updates gain");
  checkNear(r2.gObsPps, 1.0f, 1e-4f, "cycle 2 g = 1.0 pp/s");
  // EMA: 0.5 * 2.0 + 0.5 * 1.0 = 1.5 pp/s
  checkNear(st.kHatPps, 1.5f, 1e-4f, "EMA K_hat updates to 1.5 pp/s");

  // Duration for the SAME 16% deficit must now be longer: 0.85 * 16 / 1.5 = 9.0667s
  float durAtK15 = adaptiveComputeNextDurationS(st, 44.0f, 60.0f);
  check(durAtK15 > durAtK2, "smaller response produces longer duration for same deficit");
  checkNear(durAtK15, 9.0667f, 1e-2f, "T_next for 16% deficit at K=1.5 is 9.07s");

  // Very large deficit must stay bounded by ADAPT_T_MAX_S (10s)
  float durClampedMax = adaptiveComputeNextDurationS(st, 10.0f, 60.0f);
  checkNear(durClampedMax, ADAPT_T_MAX_S, 1e-4f, "duration clamped to ADAPT_T_MAX_S");

  // Small deficit above stop eps must stay bounded by ADAPT_T_MIN_S (2s)
  float durClampedMin = adaptiveComputeNextDurationS(st, 58.0f, 60.0f);
  checkNear(durClampedMin, ADAPT_T_MIN_S, 1e-4f, "duration clamped to ADAPT_T_MIN_S");

  // Within stop epsilon returns 0s (no pulse needed)
  float durWithinEps = adaptiveComputeNextDurationS(st, 59.5f, 60.0f);
  checkNear(durWithinEps, 0.0f, 1e-4f, "duration is 0s within ADAPT_STOP_EPS_PCT");
}

// 2. Closed-loop plant simulation across fast, medium, and slow soil media
static void testClosedLoopConvergence() {
  const float mediaGains[3] = { 2.5f, 1.2f, 0.55f };
  for (float trueGain : mediaGains) {
    AdaptiveControllerState st;
    float m = 35.0f;
    const float target = 60.0f;
    AdaptiveEvalOutcome outcome = ADAPT_CONTINUE;

    while (outcome == ADAPT_CONTINUE) {
      float durS = adaptiveComputeNextDurationS(st, m, target);
      uint32_t durMs = adaptiveClampPulseToBudgetMs(durS, st.akumulasiWaktuSiramMs);
      check(durMs >= 500, "closed-loop pulse within budget");
      st.siklusKe++;
      st.mSebelumPulsa = m;
      st.lastPulseSec = (float)durMs / 1000.0f;
      st.akumulasiWaktuSiramMs += durMs;

      m += trueGain * st.lastPulseSec;
      AdaptiveEvalResult r = adaptiveEvaluateCycle(st, m, target, true);
      outcome = r.outcome;
    }

    check(outcome == ADAPT_TARGET_REACHED, "closed-loop reaches target without fault");
    check(m >= target - ADAPT_STOP_EPS_PCT, "final moisture reached target band");
    check(m <= target + 4.0f, "under-relaxation avoids heavy overshoot");
    checkNear(st.kHatPps, trueGain, 0.15f, "learned K_hat tracks true plant gain");
  }
}

// 3. Target reached with deltaM < ADAPT_DELTA_M_MIN_PCT must succeed, not false-fault
static void testTargetReachedDoesNotFalseFault() {
  AdaptiveControllerState st;
  st.kValid = true;
  st.kHatPps = 1.0f;
  st.gagalResponBerturut = 2; // Already had 2 low-response cycles
  st.siklusKe = 3;
  st.mSebelumPulsa = 58.5f;
  st.lastPulseSec = 2.0f;
  st.akumulasiWaktuSiramMs = 6000;

  // Moisture rises +0.7% (< 1.0% threshold) to 59.2%, which is >= target - 1.0% (59.0%)
  AdaptiveEvalResult r = adaptiveEvaluateCycle(st, 59.2f, 60.0f, true);
  check(r.outcome == ADAPT_TARGET_REACHED, "target reached takes precedence over no-resp fault");
  check(st.gagalResponBerturut == 0, "no-resp counter reset on target reached");
}

// 4. Dry-run / disconnected sensor faults after 3 no-response cycles and preserves K_hat
static void testNoResponseFaultAndStepUp() {
  AdaptiveControllerState st;
  st.kValid = true;
  st.kHatPps = 1.5f;

  // Cycle 1: 3s pulse, no rise -> step up 1.5x to 4.5s
  st.siklusKe = 1;
  st.mSebelumPulsa = 35.0f;
  st.lastPulseSec = 3.0f;
  st.akumulasiWaktuSiramMs = 3000;
  AdaptiveEvalResult r1 = adaptiveEvaluateCycle(st, 35.2f, 60.0f, true);
  check(r1.outcome == ADAPT_CONTINUE && r1.noResponse, "cycle 1 no-resp continues");
  checkNear(r1.nextPulseS, 4.5f, 1e-4f, "no-resp steps up duration by 1.5x");
  checkNear(st.kHatPps, 1.5f, 1e-4f, "K_hat preserved on no-resp");

  // Cycle 2: 4.5s pulse, no rise -> step up to 6.75s
  st.siklusKe = 2;
  st.lastPulseSec = 4.5f;
  st.akumulasiWaktuSiramMs = 7500;
  AdaptiveEvalResult r2 = adaptiveEvaluateCycle(st, 35.3f, 60.0f, true);
  check(r2.outcome == ADAPT_CONTINUE && r2.noResponse, "cycle 2 no-resp continues");
  checkNear(r2.nextPulseS, 6.75f, 1e-4f, "cycle 2 steps up to 6.75s");

  // Cycle 3: 6.75s pulse, still no rise -> fault
  st.siklusKe = 3;
  st.lastPulseSec = 6.75f;
  st.akumulasiWaktuSiramMs = 14250;
  AdaptiveEvalResult r3 = adaptiveEvaluateCycle(st, 35.4f, 60.0f, true);
  check(r3.outcome == ADAPT_FAULT_NO_RESPONSE, "3rd consecutive no-resp triggers fault");
  checkNear(st.kHatPps, 1.5f, 1e-4f, "K_hat remains uncorrupted after fault");
}

// 5. Clamped floor (0%), no-flow freeze, and cumulative 45s budget clamp
static void testGuardsAndBudgetClamp() {
  AdaptiveControllerState st;
  st.kValid = true;
  st.kHatPps = 1.8f;
  st.gagalResponBerturut = 1;
  st.siklusKe = 1;
  st.mSebelumPulsa = 0.0f; // Saturated dry floor
  st.lastPulseSec = 3.0f;
  st.akumulasiWaktuSiramMs = 3000;

  // Rises from 0% to 18%: measurable rise clears streak, but skips K_hat update
  AdaptiveEvalResult r1 = adaptiveEvaluateCycle(st, 18.0f, 60.0f, true);
  check(!r1.gainUpdated, "saturated floor skips K_hat update");
  checkNear(st.kHatPps, 1.8f, 1e-4f, "K_hat unchanged on saturated floor");
  check(st.gagalResponBerturut == 0, "measurable rise clears no-resp streak");

  // No-flow skips K_hat update even when unclamped
  st.siklusKe = 2;
  st.mSebelumPulsa = 20.0f;
  st.lastPulseSec = 3.0f;
  st.akumulasiWaktuSiramMs = 6000;
  AdaptiveEvalResult r2 = adaptiveEvaluateCycle(st, 26.0f, 60.0f, false);
  check(!r2.gainUpdated, "flowOk=false freezes K_hat");
  checkNear(st.kHatPps, 1.8f, 1e-4f, "K_hat preserved when flowOk=false");

  // Cumulative 45s budget clamping
  check(adaptiveClampPulseToBudgetMs(10.0f, 41000) == 4000, "pulse clamped to remaining 4s budget");
  check(adaptiveClampPulseToBudgetMs(10.0f, 45000) == 0, "zero budget yields 0ms");

  // Final budget-clamped pulse that STILL misses target faults with session cap
  st.siklusKe = 5;
  st.mSebelumPulsa = 30.0f;
  st.lastPulseSec = 4.0f;
  st.akumulasiWaktuSiramMs = 45000;
  AdaptiveEvalResult rCap = adaptiveEvaluateCycle(st, 36.0f, 60.0f, true);
  check(rCap.outcome == ADAPT_FAULT_SESSION_CAP, "hitting 45s cap before target triggers fault");
}

int main() {
  testPromptExampleAndSlowerResponse();
  testClosedLoopConvergence();
  testTargetReachedDoesNotFalseFault();
  testNoResponseFaultAndStepUp();
  testGuardsAndBudgetClamp();

  if (g_failures > 0) {
    std::fprintf(stderr, "\nFAILED: %d check(s) failed.\n", g_failures);
    return 1;
  }
  std::printf("PASS: all adaptive controller unit and closed-loop simulation tests passed.\n");
  return 0;
}

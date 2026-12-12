#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <LiquidCrystal_I2C.h>
#include <esp_timer.h>
#include <math.h>
#include <string.h>
#if __has_include("wifi_secrets.h")
  #include "wifi_secrets.h"
#else
  constexpr char WIFI_SSID[]     = "";
  constexpr char WIFI_PASSWORD[] = "";
#endif
#include "web_page.h"
#include "adaptive_controller.h"

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define ESP32_CORE_V3 1
#else
  #define ESP32_CORE_V3 0
#endif

// ============================================================================
// 1. PIN MAP (Soil=GPIO35, Flow=GPIO27, LCD=GPIO21/22, Pump=14, Buzzer=32)
// ============================================================================
constexpr uint8_t PIN_SOIL       = 35;  // ADC1_CH7 (Wi-Fi safe, input-only)
constexpr uint8_t PIN_FLOW       = 27;  // YF-S201 (via level shifter to 3.3V)
constexpr uint8_t PIN_LCD_SDA    = 21;  // LCD 16x2 I2C SDA
constexpr uint8_t PIN_LCD_SCL    = 22;  // LCD 16x2 I2C SCL
constexpr uint8_t PIN_POMPA_PWM  = 14;  // MOSFET TRIG/PWM
constexpr uint8_t PIN_BUZZER     = 32;  // NPN Base (1k) -> 5V Buzzer

// ============================================================================
// 2. CONFIGURATION, CALIBRATION & ADAPTIVE CONTROLLER CONSTANTS
// ============================================================================
constexpr uint8_t  LCD_I2C_ADDR            = 0x27;
constexpr uint8_t  LCD_KOLOM               = 16;
constexpr uint8_t  LCD_BARIS               = 2;

constexpr bool     POMPA_AKTIF_HIGH        = true;
constexpr bool     BUZZER_AKTIF_HIGH       = true;

constexpr uint32_t PWM_FREQ_HZ             = 1000;
constexpr uint8_t  PWM_RES_BITS            = 8;
constexpr uint8_t  PWM_CHANNEL_V2          = 0;
constexpr uint32_t PWM_MAX_RAW             = (1UL << PWM_RES_BITS) - 1UL;

// Calibrated 2-point linear endpoints for GPIO35 (Dry Dirt 0% -> Wet 100%)
constexpr float    SOIL_ADC_KERING         = 2444.57f;
constexpr float    SOIL_ADC_BASAH          = 1049.60f;
constexpr uint8_t  SOIL_OVERSAMPLE         = 12;
constexpr float    SOIL_EMA_ALPHA          = 0.25f;
constexpr uint32_t INTERVAL_BACA_SOIL_MS   = 400;

// YF-S201 Water Flow Sensor
constexpr float    FLOW_PULSA_PER_LITER    = 450.0f;
constexpr int64_t  FLOW_GLITCH_MIN_US      = 2000;  // Reject >500 Hz EMI bursts
constexpr uint32_t INTERVAL_FLOW_MS        = 1000;

// Optional YF-S201 no-flow timing (always-ON 45s cap & adaptive constants in adaptive_controller.h)
constexpr uint32_t TOLERANSI_ALIRAN_AWAL_MS  = 4000;
constexpr uint32_t BATAS_ALIRAN_TERHENTI_MS  = 3000;

constexpr uint32_t INTERVAL_SERIAL_MS      = 1500;

constexpr char     AP_SSID[]               = "Irigasi-ESP32";
constexpr char     AP_PASSWORD[]           = "irigasi123";
constexpr char     MDNS_HOSTNAME[]         = "irigasi";
constexpr uint32_t WIFI_STA_TIMEOUT_MS     = 10000;
constexpr uint32_t LCD_NET_BANNER_MS       = 4000;

struct SoilConfig {
  char     nama[24];
  float    minPct;      // M_on: start adaptive episode below this
  float    maxPct;      // M_target: stop episode at maxPct - eps
  bool     enabled;
  uint16_t soakSec;     // T_soak: percolation wait between pulses (s)
  float    fixedDuty;   // Constant PWM duty (%) during adaptive pulses
};

enum StateSistem : uint8_t {
  STANDBY = 0,
  PEMANTAUAN,
  PENYIRAMAN,
  PERESAPAN,
  GANGGUAN
};

enum JenisGangguan : uint8_t {
  GANGGUAN_TIDAK_ADA = 0,
  GANGGUAN_TIDAK_ADA_ALIRAN,
  GANGGUAN_BATAS_WAKTU,
  GANGGUAN_SENSOR_NO_RESP
};

// ============================================================================
// 3. OBJECTS & STATE
// ============================================================================
LiquidCrystal_I2C* lcdPtr = nullptr;
WebServer server(80);
DNSServer dnsServer;
Preferences cfgPrefs;
bool dnsAktif = false;

SoilConfig cfgSoil = { "Selada", 45.0f, 60.0f, true, 15, 100.0f };

bool buzzerSaatSiram   = true;
bool proteksiFlowAktif = false;

StateSistem   stateSaatIni   = STANDBY;
JenisGangguan gangguanAktif  = GANGGUAN_TIDAK_ADA;
bool          manualOverride = false;

// Soil telemetry
bool     soilSudahInit         = false;
float    soilAdcFilter         = 0.0f;
float    soilPct               = 0.0f;
uint32_t waktuBacaSoilTerakhir = 0;

// Adaptive estimator & episode state
AdaptiveControllerState adaptState;
bool     sesiAktif             = false;
uint32_t durasiPulsaAktifMs    = (uint32_t)(ADAPT_T_INIT_S * 1000.0f);

// Pump & cycle timers
bool     pompaSedangNyala      = false;
float    dutyPompaAktifPct     = 0.0f;
uint32_t waktuMulaiSiklusMs    = 0;
uint32_t waktuMulaiPeresapanMs = 0;

// YF-S201 flow state
portMUX_TYPE      flowMux               = portMUX_INITIALIZER_UNLOCKED;
volatile uint32_t isrPulsaDebit         = 0;
volatile uint32_t isrPulsaMonitorAliran = 0;
volatile uint64_t isrTotalPulsaVolume   = 0;
volatile int64_t  isrLastPulseUs        = 0;

float    debitLpm                = 0.0f;
float    volumeTotalLiter        = 0.0f;
uint64_t totalPulsaTampil        = 0;
uint32_t waktuHitungFlowTerakhir = 0;
uint32_t waktuPulsaTerakhirMs    = 0;
bool     aliranSudahTerdeteksi   = false;

// Buzzer
bool     buzzerSedangBunyi    = false;
bool     buzzerManualBeep     = false;
bool     buzzerManualHold     = false;
uint32_t buzzerBeepMulaiMs    = 0;
uint8_t  alarmLangkah         = 0;
uint32_t alarmWaktuLangkahMs  = 0;

// LCD & Serial
bool     lcdTerdeteksi        = false;
uint8_t  lcdAddrAktif         = 0;
bool     lcdTestAktif         = false;
uint32_t lcdTestMulaiMs       = 0;
bool     lcdNetBannerAktif    = false;
uint32_t lcdNetBannerMulaiMs  = 0;
uint32_t waktuCetakSerialMs   = 0;
char     cacheBaris0[LCD_KOLOM + 1] = "";
char     cacheBaris1[LCD_KOLOM + 1] = "";

// Soil humidity simulator (volatile RAM only — always boots OFF for real GPIO35)
bool     simSoilAktif         = false;
float    simSoilPct           = 40.0f;
bool     simAutoPlant         = true;
float    simTrueGainPps       = 2.00f;
bool     simVirtualPump       = true;
uint32_t waktuUpdateSimMs     = 0;

// ============================================================================
// 4. FLOW ISR (YF-S201 on GPIO27)
// ============================================================================
void IRAM_ATTR isrFlowPulse() {
  int64_t nowUs = esp_timer_get_time();
  portENTER_CRITICAL_ISR(&flowMux);
  if ((nowUs - isrLastPulseUs) >= FLOW_GLITCH_MIN_US) {
    isrLastPulseUs = nowUs;
    isrPulsaDebit++;
    isrPulsaMonitorAliran++;
    isrTotalPulsaVolume++;
  }
  portEXIT_CRITICAL_ISR(&flowMux);
}

// ============================================================================
// 5. NVS PERSISTENCE (Plant Config + Learned K_hat)
// ============================================================================
void loadPlantConfig() {
  cfgPrefs.begin("plant_cfg", true);
  String n = cfgPrefs.getString("s2_n", "Selada");
  n.toCharArray(cfgSoil.nama, sizeof(cfgSoil.nama));
  cfgSoil.minPct    = constrain(cfgPrefs.getFloat("s2_min", 45.0f), 0.0f, 100.0f);
  cfgSoil.maxPct    = constrain(cfgPrefs.getFloat("s2_max", 60.0f), cfgSoil.minPct, 100.0f);
  cfgSoil.enabled   = cfgPrefs.getBool("s2_en", true);
  cfgSoil.soakSec   = constrain((int)cfgPrefs.getUShort("soak_s", 15), 3, 300);
  cfgSoil.fixedDuty = constrain(cfgPrefs.getFloat("fix_duty", 100.0f), 45.0f, 100.0f);

  buzzerSaatSiram   = cfgPrefs.getBool("bz_pump", true);
  proteksiFlowAktif = cfgPrefs.getBool("fl_prot", false);

  adaptState.kValid  = cfgPrefs.getBool("k_valid", false);
  adaptState.kHatPps = constrain(cfgPrefs.getFloat("k_hat", 1.00f), ADAPT_K_MIN_PPS, ADAPT_K_MAX_PPS);
  cfgPrefs.end();
}

void savePlantConfig() {
  cfgSoil.minPct    = constrain(cfgSoil.minPct, 0.0f, 100.0f);
  cfgSoil.maxPct    = constrain(cfgSoil.maxPct, cfgSoil.minPct, 100.0f);
  cfgSoil.soakSec   = constrain((int)cfgSoil.soakSec, 3, 300);
  cfgSoil.fixedDuty = constrain(cfgSoil.fixedDuty, 45.0f, 100.0f);

  cfgPrefs.begin("plant_cfg", false);
  cfgPrefs.putString("s2_n", cfgSoil.nama);
  cfgPrefs.putFloat("s2_min", cfgSoil.minPct);
  cfgPrefs.putFloat("s2_max", cfgSoil.maxPct);
  cfgPrefs.putBool("s2_en", cfgSoil.enabled);
  cfgPrefs.putUShort("soak_s", cfgSoil.soakSec);
  cfgPrefs.putFloat("fix_duty", cfgSoil.fixedDuty);
  cfgPrefs.putBool("bz_pump", buzzerSaatSiram);
  cfgPrefs.putBool("fl_prot", proteksiFlowAktif);
  cfgPrefs.end();
}

void saveLearnedGainNvs() {
  cfgPrefs.begin("plant_cfg", false);
  cfgPrefs.putBool("k_valid", adaptState.kValid);
  cfgPrefs.putFloat("k_hat", constrain(adaptState.kHatPps, ADAPT_K_MIN_PPS, ADAPT_K_MAX_PPS));
  cfgPrefs.end();
  Serial.printf("[NVS] Saved learned K_hat = %.3f pp/s (valid=%d)\n", adaptState.kHatPps, adaptState.kValid);
}

void resetLearnedGain() {
  adaptState.kValid         = false;
  adaptState.kHatPps        = 1.00f;
  adaptState.lastObsGainPps = 0.0f;
  adaptState.lastDeltaM     = 0.0f;
  adaptState.lastPulseSec   = ADAPT_T_INIT_S;
  adaptState.nextPulseSec   = adaptiveComputeNextDurationS(adaptState, soilPct, cfgSoil.maxPct);
  saveLearnedGainNvs();
}

// ============================================================================
// 6. HELPERS & ACTUATORS
// ============================================================================
const char* namaState(StateSistem st) {
  switch (st) {
    case STANDBY:    return "STANDBY";
    case PEMANTAUAN: return "PEMANTAUAN";
    case PENYIRAMAN: return "PENYIRAMAN";
    case PERESAPAN:  return "PERESAPAN";
    case GANGGUAN:   return "GANGGUAN";
    default:         return "UNKNOWN";
  }
}

const char* teksGangguanLcd(JenisGangguan g) {
  switch (g) {
    case GANGGUAN_TIDAK_ADA_ALIRAN: return "Tidak ada aliran";
    case GANGGUAN_BATAS_WAKTU:      return "Batas waktu max";
    case GANGGUAN_SENSOR_NO_RESP:   return "Soil tdk naik!";
    default:                        return "Tidak ada";
  }
}

void inisialisasiPwmPompa() {
#if ESP32_CORE_V3
  ledcAttach(PIN_POMPA_PWM, PWM_FREQ_HZ, PWM_RES_BITS);
#else
  ledcSetup(PWM_CHANNEL_V2, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcAttachPin(PIN_POMPA_PWM, PWM_CHANNEL_V2);
#endif
}

void tulisPwmPompa(float dutyPct) {
  float duty = constrain(dutyPct, 0.0f, 100.0f);
  uint32_t raw = (uint32_t)lroundf((duty / 100.0f) * (float)PWM_MAX_RAW);
  if (!POMPA_AKTIF_HIGH) raw = PWM_MAX_RAW - raw;
#if ESP32_CORE_V3
  ledcWrite(PIN_POMPA_PWM, raw);
#else
  ledcWrite(PWM_CHANNEL_V2, raw);
#endif
}

void setPompaOff() {
  pompaSedangNyala  = false;
  dutyPompaAktifPct = 0.0f;
  tulisPwmPompa(0.0f);
}

void setPompaDutyPct(float dutyPct) {
  dutyPompaAktifPct = constrain(dutyPct, 0.0f, 100.0f);
  pompaSedangNyala  = (dutyPompaAktifPct > 0.0f);
  tulisPwmPompa((simSoilAktif && simVirtualPump) ? 0.0f : dutyPompaAktifPct);
}

void setBuzzer(bool nyala) {
  buzzerSedangBunyi = nyala;
  bool level = BUZZER_AKTIF_HIGH ? nyala : !nyala;
  digitalWrite(PIN_BUZZER, level ? HIGH : LOW);
}

void ubahState(StateSistem stBaru, const char* alasan) {
  if (stateSaatIni != stBaru) {
    Serial.printf("[STATE] %s -> %s (%s)\n", namaState(stateSaatIni), namaState(stBaru), alasan);
  }
  stateSaatIni = stBaru;
}

void picuGangguan(JenisGangguan jenis, const char* detail) {
  manualOverride   = false;
  sesiAktif        = false;
  buzzerManualBeep = false;
  buzzerManualHold = false;
  setPompaOff();
  gangguanAktif = jenis;
  alarmLangkah = 0;
  alarmWaktuLangkahMs = millis();
  setBuzzer(true);
  Serial.printf("[GANGGUAN] %s | %s\n", teksGangguanLcd(jenis), detail);
  ubahState(GANGGUAN, teksGangguanLcd(jenis));
}

void masukStandby(const char* alasan) {
  manualOverride                   = false;
  sesiAktif                        = false;
  adaptState.siklusKe              = 0;
  adaptState.gagalResponBerturut   = 0;
  buzzerManualBeep                 = false;
  buzzerManualHold                 = false;
  setPompaOff();
  setBuzzer(false);
  gangguanAktif                    = GANGGUAN_TIDAK_ADA;
  adaptState.akumulasiWaktuSiramMs = 0;
  aliranSudahTerdeteksi            = false;
  ubahState(STANDBY, alasan);
}

void resetFlowCounters() {
  portENTER_CRITICAL(&flowMux);
  isrPulsaDebit = 0;
  isrPulsaMonitorAliran = 0;
  isrTotalPulsaVolume = 0;
  portEXIT_CRITICAL(&flowMux);
  debitLpm = 0.0f;
  volumeTotalLiter = 0.0f;
  totalPulsaTampil = 0;
}

// ============================================================================
// 7. ADAPTIVE DURATION ENGINE (FIXED DUTY PULSE-AND-SOAK)
// ============================================================================
float hitungDurasiBerikutnyaS(float currentM) {
  return adaptiveComputeNextDurationS(adaptState, currentM, cfgSoil.maxPct);
}

void mulaiPulsaAdaptif(uint32_t now, float durSec, const char* alasan) {
  uint32_t durMs = adaptiveClampPulseToBudgetMs(durSec, adaptState.akumulasiWaktuSiramMs);
  if (durMs < 500) {
    picuGangguan(GANGGUAN_BATAS_WAKTU, "Batas akumulasi waktu sesi tercapai");
    return;
  }

  portENTER_CRITICAL(&flowMux);
  isrPulsaMonitorAliran = 0;
  portEXIT_CRITICAL(&flowMux);

  adaptState.siklusKe++;
  adaptState.mSebelumPulsa = soilPct;
  adaptState.lastPulseSec  = (float)durMs / 1000.0f;
  durasiPulsaAktifMs       = durMs;
  waktuMulaiSiklusMs       = now;
  waktuPulsaTerakhirMs     = now;
  aliranSudahTerdeteksi    = false;

  // Constant PWM duty so pulse duration is directly comparable across cycles
  setPompaDutyPct(cfgSoil.fixedDuty);
  if (buzzerSaatSiram) setBuzzer(true);

  Serial.printf("[ADAPT] Siklus %u/%u: T=%.2fs @ PWM=%.0f%% | M_before=%.1f%% | K_hat=%.3f pp/s\n",
                adaptState.siklusKe, ADAPT_MAX_CYCLES, adaptState.lastPulseSec, cfgSoil.fixedDuty,
                adaptState.mSebelumPulsa, adaptState.kHatPps);
  ubahState(PENYIRAMAN, alasan);
}

void perbaruiSimulasiTanah(uint32_t now);

void selesaiPulsaMasukPeresapan(uint32_t now, const char* alasan) {
  perbaruiSimulasiTanah(now);
  uint32_t durAktualMs = now - waktuMulaiSiklusMs;
  adaptState.akumulasiWaktuSiramMs += durAktualMs;
  adaptState.lastPulseSec = (float)durAktualMs / 1000.0f;

  setPompaOff();
  if (!buzzerManualHold && !buzzerManualBeep) setBuzzer(false);
  waktuMulaiPeresapanMs = now;
  Serial.printf("[ADAPT] Pulsa selesai (%.2fs, total=%.1fs). Menunggu peresapan %us...\n",
                adaptState.lastPulseSec, adaptState.akumulasiWaktuSiramMs / 1000.0f, cfgSoil.soakSec);
  ubahState(PERESAPAN, alasan);
}

void evaluasiSetelahPeresapan(uint32_t now) {
  float mSesudah = soilPct;
  bool flowOk    = (!proteksiFlowAktif) || aliranSudahTerdeteksi || (simSoilAktif && simVirtualPump);
  AdaptiveEvalResult res = adaptiveEvaluateCycle(adaptState, mSesudah, cfgSoil.maxPct, flowOk);

  if (res.gainUpdated) {
    Serial.printf("[ADAPT] Eval: M %.1f%%->%.1f%% (dM=+%.1f%%, T=%.2fs) -> g=%.3f, K_hat=%.3f pp/s\n",
                  adaptState.mSebelumPulsa, mSesudah, res.deltaM, adaptState.lastPulseSec,
                  res.gObsPps, adaptState.kHatPps);
  } else if (res.noResponse) {
    Serial.printf("[ADAPT] Eval: dM=%.1f%% (< %.1f%%), K_hat dipertahankan=%.3f (gagal %u/%u)\n",
                  res.deltaM, ADAPT_DELTA_M_MIN_PCT, adaptState.kHatPps,
                  adaptState.gagalResponBerturut, ADAPT_NO_RESP_LIMIT);
  } else {
    Serial.printf("[ADAPT] Eval: K_hat dilewati (clamped/no-flow/short), dM=%.1f%%, K_hat=%.3f\n",
                  res.deltaM, adaptState.kHatPps);
  }

  switch (res.outcome) {
    case ADAPT_TARGET_REACHED:
      sesiAktif = false;
      if (adaptState.kValid) saveLearnedGainNvs(); // Persist learned K_hat once per completed episode
      Serial.printf("[ADAPT] Target %.1f%% tercapai (M=%.1f%%) dalam %u siklus.\n",
                    cfgSoil.maxPct, mSesudah, adaptState.siklusKe);
      ubahState(PEMANTAUAN, "Target kelembapan tercapai");
      return;

    case ADAPT_FAULT_NO_RESPONSE:
      picuGangguan(GANGGUAN_SENSOR_NO_RESP, "Kelembapan tidak naik setelah 3 siklus berturut-turut");
      return;

    case ADAPT_FAULT_SESSION_CAP:
      picuGangguan(GANGGUAN_BATAS_WAKTU, "Batas siklus/waktu sesi tercapai sebelum target");
      return;

    case ADAPT_CONTINUE:
      mulaiPulsaAdaptif(now, res.nextPulseS, "Lanjut siklus adaptif");
      return;
  }
}

// ============================================================================
// 8. SENSORS, CONTROL, BUZZER, LCD 16x2 I2C
// ============================================================================
float bacaAdcOversample(uint8_t pin) {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < SOIL_OVERSAMPLE; ++i) sum += analogRead(pin);
  return (float)sum / (float)SOIL_OVERSAMPLE;
}

float konversiKelembapan(float adc, float kering, float basah) {
  float selisih = basah - kering;
  if (fabsf(selisih) < 1.0f) return 0.0f;
  return constrain(100.0f * (adc - kering) / selisih, 0.0f, 100.0f);
}

void perbaruiSimulasiTanah(uint32_t now) {
  if (!simSoilAktif) {
    waktuUpdateSimMs = now;
    return;
  }
  uint32_t dtMs = now - waktuUpdateSimMs;
  waktuUpdateSimMs = now;
  if (simAutoPlant && pompaSedangNyala && dutyPompaAktifPct > 0.0f && dtMs > 0) {
    float dtSec = (float)dtMs / 1000.0f;
    float dutyScale = (cfgSoil.fixedDuty > 1.0f) ? (dutyPompaAktifPct / cfgSoil.fixedDuty) : 1.0f;
    simSoilPct = constrain(simSoilPct + simTrueGainPps * dutyScale * dtSec, 0.0f, 100.0f);
  }
  soilPct       = simSoilPct;
  soilAdcFilter = SOIL_ADC_KERING + (simSoilPct / 100.0f) * (SOIL_ADC_BASAH - SOIL_ADC_KERING);
  soilSudahInit = true;
}

void bacaKelembapanTanah(uint32_t now, bool paksa) {
  if (simSoilAktif) {
    perbaruiSimulasiTanah(now);
    return;
  }
  if (!paksa && (now - waktuBacaSoilTerakhir < INTERVAL_BACA_SOIL_MS)) return;
  waktuBacaSoilTerakhir = now;

  float raw = bacaAdcOversample(PIN_SOIL);
  if (!soilSudahInit || paksa) {
    soilAdcFilter = raw;
    soilSudahInit = true;
  } else {
    soilAdcFilter = SOIL_EMA_ALPHA * raw + (1.0f - SOIL_EMA_ALPHA) * soilAdcFilter;
  }
  soilPct = konversiKelembapan(soilAdcFilter, SOIL_ADC_KERING, SOIL_ADC_BASAH);
}

void perbaruiFlow(uint32_t now) {
  uint32_t pulsaMonitor = 0;
  uint64_t totalSnap = 0;
  portENTER_CRITICAL(&flowMux);
  pulsaMonitor = isrPulsaMonitorAliran;
  isrPulsaMonitorAliran = 0;
  totalSnap = isrTotalPulsaVolume;
  portEXIT_CRITICAL(&flowMux);

  totalPulsaTampil = totalSnap;
  if (pulsaMonitor > 0) {
    waktuPulsaTerakhirMs = now;
    if (stateSaatIni == PENYIRAMAN && pompaSedangNyala) aliranSudahTerdeteksi = true;
  }
  if (FLOW_PULSA_PER_LITER > 0.01f) {
    volumeTotalLiter = (float)((double)totalSnap / (double)FLOW_PULSA_PER_LITER);
  }

  uint32_t selangMs = now - waktuHitungFlowTerakhir;
  if (selangMs >= INTERVAL_FLOW_MS) {
    uint32_t pulsaDebit = 0;
    portENTER_CRITICAL(&flowMux);
    pulsaDebit = isrPulsaDebit;
    isrPulsaDebit = 0;
    portEXIT_CRITICAL(&flowMux);
    waktuHitungFlowTerakhir = now;
    debitLpm = (FLOW_PULSA_PER_LITER > 0.01f)
             ? ((float)pulsaDebit * 60000.0f) / (FLOW_PULSA_PER_LITER * (float)selangMs)
             : 0.0f;
  }
}

void jalankanKendaliIrigasi(uint32_t now) {
  if (manualOverride) return;

  switch (stateSaatIni) {
    case STANDBY:
      if (pompaSedangNyala) setPompaOff();
      break;

    case PEMANTAUAN:
      if (pompaSedangNyala) setPompaOff();
      if (cfgSoil.enabled && soilPct < cfgSoil.minPct &&
          (cfgSoil.maxPct - soilPct) > ADAPT_STOP_EPS_PCT) {
        sesiAktif                        = true;
        adaptState.siklusKe              = 0;
        adaptState.gagalResponBerturut   = 0;
        adaptState.akumulasiWaktuSiramMs = 0;
        adaptState.nextPulseSec          = hitungDurasiBerikutnyaS(soilPct);
        mulaiPulsaAdaptif(now, adaptState.nextPulseSec, "Kelembapan < M_on (mulai sesi adaptif)");
      }
      break;

    case PENYIRAMAN: {
      uint32_t durSiklus = now - waktuMulaiSiklusMs;
      uint32_t totalMs   = adaptState.akumulasiWaktuSiramMs + durSiklus;

      // 1) Hard watchdog backstop beyond cumulative session budget
      if (totalMs >= (BATAS_PROTEKSI_SIRAM_MS + 1000UL)) {
        picuGangguan(GANGGUAN_BATAS_WAKTU, "Akumulasi penyiraman melampaui 45 detik");
        break;
      }

      // 2) Optional YF-S201 no-flow guard (bypassed in virtual-pump dry simulation)
      if (proteksiFlowAktif && !(simSoilAktif && simVirtualPump)) {
        if (!aliranSudahTerdeteksi && durSiklus >= TOLERANSI_ALIRAN_AWAL_MS) {
          picuGangguan(GANGGUAN_TIDAK_ADA_ALIRAN, "Tidak ada pulsa aliran saat start");
          break;
        }
        if (aliranSudahTerdeteksi && (now - waktuPulsaTerakhirMs >= BATAS_ALIRAN_TERHENTI_MS)) {
          picuGangguan(GANGGUAN_TIDAK_ADA_ALIRAN, "Aliran berhenti di tengah pulsa");
          break;
        }
      }

      // 3) Early stop if target already reached during pulse
      if (soilPct >= (cfgSoil.maxPct - ADAPT_STOP_EPS_PCT)) {
        selesaiPulsaMasukPeresapan(now, "Target tercapai saat pulsa berjalan");
        break;
      }

      // 4) Timed adaptive pulse finished -> soak & re-evaluate (checked before 45s cap
      //    so a final budget-clamped pulse still soaks and can succeed if target was reached)
      if (durSiklus >= durasiPulsaAktifMs) {
        selesaiPulsaMasukPeresapan(now, "Durasi pulsa adaptif selesai");
        break;
      }

      if (buzzerSaatSiram && !buzzerSedangBunyi) setBuzzer(true);
      if (!buzzerSaatSiram && !buzzerManualHold && !buzzerManualBeep && buzzerSedangBunyi) setBuzzer(false);
      break;
    }

    case PERESAPAN:
      if (pompaSedangNyala) setPompaOff();
      if ((now - waktuMulaiPeresapanMs) >= ((uint32_t)cfgSoil.soakSec * 1000UL)) {
        bacaKelembapanTanah(now, true); // Fresh settled average after soak
        evaluasiSetelahPeresapan(now);
      }
      break;

    case GANGGUAN:
      if (pompaSedangNyala) setPompaOff();
      break;
  }
}

void perbaruiBuzzer(uint32_t now) {
  if (stateSaatIni == GANGGUAN) {
    static const uint16_t DUR[6] = { 200, 200, 200, 200, 200, 1000 };
    static const bool     ST[6]  = { true, false, true, false, true, false };
    if ((now - alarmWaktuLangkahMs) >= DUR[alarmLangkah]) {
      alarmWaktuLangkahMs = now;
      alarmLangkah = (alarmLangkah + 1) % 6;
      setBuzzer(ST[alarmLangkah]);
    }
    return;
  }
  if (buzzerManualBeep && (now - buzzerBeepMulaiMs >= 500)) {
    buzzerManualBeep = false;
    bool keepOn = buzzerManualHold || (!manualOverride && stateSaatIni == PENYIRAMAN && buzzerSaatSiram);
    setBuzzer(keepOn);
  }
}

void tulisBarisLcd(uint8_t baris, const char* teks) {
  if (!lcdTerdeteksi || !lcdPtr) return;
  char buf[LCD_KOLOM + 1];
  uint8_t n = 0;
  while (teks[n] != '\0' && n < LCD_KOLOM) { buf[n] = teks[n]; n++; }
  while (n < LCD_KOLOM) buf[n++] = ' ';
  buf[LCD_KOLOM] = '\0';
  char* cache = (baris == 0) ? cacheBaris0 : cacheBaris1;
  if (strcmp(cache, buf) != 0) {
    lcdPtr->setCursor(0, baris);
    lcdPtr->print(buf);
    strcpy(cache, buf);
  }
}

void perbaruiLCD(uint32_t now) {
  if (lcdTestAktif && (now - lcdTestMulaiMs >= 2000UL)) {
    lcdTestAktif = false;
  }
  if (lcdNetBannerAktif && (now - lcdNetBannerMulaiMs >= LCD_NET_BANNER_MS)) {
    lcdNetBannerAktif = false;
  }
  if (!lcdTerdeteksi || !lcdPtr) return;
  char b0[LCD_KOLOM + 1], b1[LCD_KOLOM + 1];
  if (lcdTestAktif) {
    snprintf(b0, sizeof(b0), "LCD TEST OK 16x2");
    snprintf(b1, sizeof(b1), "0123456789ABCDEF");
  } else if (lcdNetBannerAktif) {
    String ipStr = WiFi.isConnected() ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
    snprintf(b0, sizeof(b0), "%s", WiFi.isConnected() ? "WiFi Web UI IP:" : "AP Irigasi-ESP32");
    snprintf(b1, sizeof(b1), "%s", ipStr.c_str());
  } else if (stateSaatIni == GANGGUAN) {
    snprintf(b0, sizeof(b0), "ALARM! Reset Web");
    snprintf(b1, sizeof(b1), "%s", teksGangguanLcd(gangguanAktif));
  } else {
    snprintf(b0, sizeof(b0), "%-11.11s %3.0f%%", cfgSoil.nama, soilPct);
    if (stateSaatIni == PENYIRAMAN) {
      float rem = max(0.0f, (float)(durasiPulsaAktifMs - min(durasiPulsaAktifMs, now - waktuMulaiSiklusMs)) / 1000.0f);
      snprintf(b1, sizeof(b1), "S%u %4.1fs K:%4.2f", adaptState.siklusKe, rem, adaptState.kHatPps);
    } else if (stateSaatIni == PERESAPAN) {
      uint32_t soakMs = (uint32_t)cfgSoil.soakSec * 1000UL;
      uint32_t remS = (soakMs > (now - waktuMulaiPeresapanMs)) ? (soakMs - (now - waktuMulaiPeresapanMs) + 999) / 1000 : 0;
      snprintf(b1, sizeof(b1), "RSP %3lus K:%4.2f", (unsigned long)remS, adaptState.kHatPps);
    } else {
      snprintf(b1, sizeof(b1), "F:%3.1fL/m V:%4.2f", debitLpm, volumeTotalLiter);
    }
  }
  tulisBarisLcd(0, b0);
  tulisBarisLcd(1, b1);
}

void initLcdAutoScan() {
  Wire.begin(PIN_LCD_SDA, PIN_LCD_SCL);
  Wire.setClock(100000);
  Wire.setTimeOut(25);

  Serial.println("[I2C] Scanning SDA=GPIO21, SCL=GPIO22...");
  uint8_t foundAddr = 0;
  int count = 0;
  for (uint8_t addr = 1; addr < 127; ++addr) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("[I2C] Found device at 0x%02X\n", addr);
      ++count;
      if (foundAddr == 0 || addr == LCD_I2C_ADDR || addr == 0x3F) {
        if ((addr >= 0x20 && addr <= 0x27) || (addr >= 0x38 && addr <= 0x3F) || foundAddr == 0) {
          foundAddr = addr;
        }
      }
    }
  }
  if (count == 0) {
    lcdTerdeteksi = false;
    lcdAddrAktif = 0;
    Serial.println("[LCD] No I2C device found on GPIO21/22.");
    return;
  }

  lcdAddrAktif = foundAddr;
  if (lcdPtr) { delete lcdPtr; lcdPtr = nullptr; }
  lcdPtr = new LiquidCrystal_I2C(lcdAddrAktif, LCD_KOLOM, LCD_BARIS);
  lcdPtr->init();
  lcdPtr->backlight();
  lcdPtr->clear();
  cacheBaris0[0] = '\0';
  cacheBaris1[0] = '\0';
  lcdTerdeteksi = true;
  Serial.printf("[LCD] Initialized 16x2 I2C at 0x%02X.\n", lcdAddrAktif);
}

// ============================================================================
// 9. WEB SERVER REST API
// ============================================================================
String jsonEscape(const char* s) {
  String out;
  while (*s) {
    if (*s == '"' || *s == '\\') out += '\\';
    out += *s++;
  }
  return out;
}

inline float safeJsonFloat(float v, float fallback = 0.0f) {
  return isfinite(v) ? v : fallback;
}

String buildStatusJson() {
  uint32_t now = millis();
  float remS = 0.0f;
  if (!manualOverride && stateSaatIni == PENYIRAMAN) {
    uint32_t el = now - waktuMulaiSiklusMs;
    remS = (el < durasiPulsaAktifMs) ? (float)(durasiPulsaAktifMs - el) / 1000.0f : 0.0f;
  } else if (!manualOverride && stateSaatIni == PERESAPAN) {
    uint32_t soakMs = (uint32_t)cfgSoil.soakSec * 1000UL;
    uint32_t el = now - waktuMulaiPeresapanMs;
    remS = (el < soakMs) ? (float)(soakMs - el) / 1000.0f : 0.0f;
  }

  float nextPulseDisplayS = (stateSaatIni == STANDBY || stateSaatIni == PEMANTAUAN)
                          ? hitungDurasiBerikutnyaS(soilPct)
                          : adaptState.nextPulseSec;

  char addrHex[8];
  snprintf(addrHex, sizeof(addrHex), "0x%02X", lcdAddrAktif);

  String out = "{";
  out += "\"state\":\"" + String(namaState(stateSaatIni)) + "\",";
  out += "\"fault\":\"" + String(teksGangguanLcd(gangguanAktif)) + "\",";
  out += "\"manual\":" + String(manualOverride ? "true" : "false") + ",";
  out += "\"soilName\":\"" + jsonEscape(cfgSoil.nama) + "\",";
  out += "\"soilMin\":" + String(safeJsonFloat(cfgSoil.minPct, 45.0f), 0) + ",\"soilMax\":" + String(safeJsonFloat(cfgSoil.maxPct, 60.0f), 0) + ",";
  out += "\"soilEn\":" + String(cfgSoil.enabled ? "true" : "false") + ",";
  out += "\"soakSec\":" + String(cfgSoil.soakSec) + ",\"fixedDuty\":" + String(safeJsonFloat(cfgSoil.fixedDuty, 100.0f), 0) + ",";
  out += "\"soilPct\":" + String(safeJsonFloat(soilPct), 1) + ",\"soilRaw\":" + String(safeJsonFloat(soilAdcFilter), 0) + ",";
  out += "\"kValid\":" + String(adaptState.kValid ? "true" : "false") + ",\"kHat\":" + String(safeJsonFloat(adaptState.kHatPps, 1.0f), 3) + ",";
  out += "\"lastG\":" + String(safeJsonFloat(adaptState.lastObsGainPps), 3) + ",";
  out += "\"cycle\":" + String(adaptState.siklusKe) + ",\"maxCycles\":" + String(ADAPT_MAX_CYCLES) + ",";
  out += "\"lastPulseS\":" + String(safeJsonFloat(adaptState.lastPulseSec, ADAPT_T_INIT_S), 1) + ",\"nextPulseS\":" + String(safeJsonFloat(nextPulseDisplayS, ADAPT_T_INIT_S), 1) + ",";
  out += "\"lastDeltaM\":" + String(safeJsonFloat(adaptState.lastDeltaM), 1) + ",\"remS\":" + String(safeJsonFloat(remS), 1) + ",";
  out += "\"sessionS\":" + String((float)adaptState.akumulasiWaktuSiramMs / 1000.0f, 1) + ",";
  out += "\"bzOnPump\":" + String(buzzerSaatSiram ? "true" : "false") + ",";
  out += "\"flowProt\":" + String(proteksiFlowAktif ? "true" : "false") + ",";
  out += "\"pumpOn\":" + String(pompaSedangNyala ? "true" : "false") + ",\"dutyPct\":" + String(safeJsonFloat(dutyPompaAktifPct), 1) + ",";
  out += "\"buzzerOn\":" + String(buzzerSedangBunyi ? "true" : "false") + ",";
  out += "\"flowLpm\":" + String(safeJsonFloat(debitLpm), 2) + ",\"volL\":" + String(safeJsonFloat(volumeTotalLiter), 3) + ",\"pulses\":" + String((unsigned long)totalPulsaTampil) + ",";
  out += "\"lcdOk\":" + String(lcdTerdeteksi ? "true" : "false") + ",\"lcdAddr\":\"" + String(addrHex) + "\",\"lcdTest\":" + String(lcdTestAktif ? "true" : "false") + ",";
  out += "\"simEn\":" + String(simSoilAktif ? "true" : "false") + ",\"simPct\":" + String(safeJsonFloat(simSoilPct, 40.0f), 1) + ",";
  out += "\"simAuto\":" + String(simAutoPlant ? "true" : "false") + ",\"simGain\":" + String(safeJsonFloat(simTrueGainPps, 2.0f), 2) + ",";
  out += "\"simVPump\":" + String(simVirtualPump ? "true" : "false") + ",";
  out += "\"ip\":\"" + (WiFi.isConnected() ? WiFi.localIP().toString() : WiFi.softAPIP().toString()) + "\",";
  out += "\"rssi\":" + String(WiFi.isConnected() ? WiFi.RSSI() : 0) + ",";
  out += "\"uptimeS\":" + String((unsigned long)(now / 1000UL));
  out += "}";
  return out;
}

void sendOkWithStatus() {
  server.send(200, "application/json", "{\"ok\":true,\"status\":" + buildStatusJson() + "}");
}

void sendDashboardPage() {
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8",
                reinterpret_cast<const char*>(INDEX_HTML_GZ),
                INDEX_HTML_GZ_LEN);
}

void setupWebRoutes() {
  server.on("/", HTTP_GET, sendDashboardPage);

  server.on("/favicon.ico", HTTP_GET, []() {
    server.send(204);
  });

  server.on("/api/status", HTTP_GET, []() {
    server.send(200, "application/json", buildStatusJson());
  });

  server.on("/api/config", HTTP_POST, []() {
    if (server.hasArg("name")) {
      String n = server.arg("name"); n.trim();
      if (n.length() > 0) n.toCharArray(cfgSoil.nama, sizeof(cfgSoil.nama));
    }
    if (server.hasArg("min"))  cfgSoil.minPct    = server.arg("min").toFloat();
    if (server.hasArg("max"))  cfgSoil.maxPct    = server.arg("max").toFloat();
    if (server.hasArg("en"))   cfgSoil.enabled   = (server.arg("en") == "1");
    if (server.hasArg("soak")) cfgSoil.soakSec   = (uint16_t)server.arg("soak").toInt();
    if (server.hasArg("duty")) cfgSoil.fixedDuty = server.arg("duty").toFloat();

    savePlantConfig();
    if (!cfgSoil.enabled && (stateSaatIni == PENYIRAMAN || stateSaatIni == PERESAPAN)) {
      sesiAktif = false;
      setPompaOff();
      if (!buzzerManualHold && !buzzerManualBeep) setBuzzer(false);
      ubahState(PEMANTAUAN, "Sensor dinonaktifkan via Web UI");
    }
    adaptState.nextPulseSec = hitungDurasiBerikutnyaS(soilPct);
    Serial.printf("[CFG] Soil(D35)=%s (%.0f-%.0f%% soak=%us duty=%.0f%%)\n",
                  cfgSoil.nama, cfgSoil.minPct, cfgSoil.maxPct, cfgSoil.soakSec, cfgSoil.fixedDuty);
    sendOkWithStatus();
  });

  server.on("/api/options", HTTP_POST, []() {
    if (server.hasArg("bzOnPump")) buzzerSaatSiram = (server.arg("bzOnPump") == "1");
    if (server.hasArg("flowProt")) proteksiFlowAktif = (server.arg("flowProt") == "1");
    savePlantConfig();
    sendOkWithStatus();
  });

  server.on("/api/pump", HTTP_POST, []() {
    if (stateSaatIni == GANGGUAN) { sendOkWithStatus(); return; }
    float duty = server.hasArg("duty") ? server.arg("duty").toFloat() : 0.0f;
    manualOverride = true;
    sesiAktif = false;
    if (duty <= 0.0f) setPompaOff();
    else setPompaDutyPct(duty);
    sendOkWithStatus();
  });

  server.on("/api/buzzer", HTTP_POST, []() {
    String mode = server.hasArg("mode") ? server.arg("mode") : "off";
    if (mode == "beep") {
      buzzerManualBeep = true;
      buzzerBeepMulaiMs = millis();
      setBuzzer(true);
    } else if (mode == "on") {
      buzzerManualBeep = false;
      buzzerManualHold = true;
      setBuzzer(true);
    } else {
      buzzerManualBeep = false;
      buzzerManualHold = false;
      setBuzzer(false);
    }
    sendOkWithStatus();
  });

  server.on("/api/sim", HTTP_POST, []() {
    uint32_t now = millis();
    bool wasSimActive = simSoilAktif;
    bool wasVirtPump  = simSoilAktif && simVirtualPump;

    if (server.hasArg("en"))        simSoilAktif   = (server.arg("en") == "1");
    if (server.hasArg("pct"))       simSoilPct     = constrain(server.arg("pct").toFloat(), 0.0f, 100.0f);
    if (server.hasArg("autoPlant")) simAutoPlant   = (server.arg("autoPlant") == "1");
    if (server.hasArg("gain"))      simTrueGainPps = constrain(server.arg("gain").toFloat(), 0.0f, 4.0f);
    if (server.hasArg("vPump"))     simVirtualPump = (server.arg("vPump") == "1");

    waktuUpdateSimMs = now;
    if (simSoilAktif) {
      perbaruiSimulasiTanah(now);
      if (simVirtualPump) tulisPwmPompa(0.0f);
      else if (pompaSedangNyala) tulisPwmPompa(dutyPompaAktifPct);
      adaptState.nextPulseSec = hitungDurasiBerikutnyaS(soilPct);
      Serial.printf("[SIM] ON | M=%.1f%% auto=%d gain=%.2f pp/s vPump=%d\n",
                    simSoilPct, simAutoPlant, simTrueGainPps, simVirtualPump);
    } else if (wasSimActive) {
      if (wasVirtPump && pompaSedangNyala) {
        masukStandby("Simulasi dimatikan (aman)");
      }
      bacaKelembapanTanah(now, true);
      adaptState.nextPulseSec = hitungDurasiBerikutnyaS(soilPct);
      Serial.println("[SIM] OFF -> kembali ke sensor asli GPIO35");
    }
    sendOkWithStatus();
  });

  server.on("/api/action", HTTP_POST, []() {
    String cmd = server.hasArg("cmd") ? server.arg("cmd") : "";
    if (cmd == "stop" || cmd == "standby") {
      masukStandby("STOP/Standby via Web UI");
    } else if (cmd == "start_auto") {
      if (stateSaatIni != GANGGUAN) {
        manualOverride                   = false;
        buzzerManualHold                 = false;
        sesiAktif                        = false;
        adaptState.siklusKe              = 0;
        adaptState.gagalResponBerturut   = 0;
        adaptState.akumulasiWaktuSiramMs = 0;
        setPompaOff();
        bacaKelembapanTanah(millis(), true);
        adaptState.nextPulseSec = hitungDurasiBerikutnyaS(soilPct);
        ubahState(PEMANTAUAN, "Mulai Auto Adaptif via Web UI");
      }
    } else if (cmd == "enter_manual") {
      if (stateSaatIni != GANGGUAN) {
        manualOverride = true;
        sesiAktif = false;
        setPompaOff();
        if (!buzzerManualHold && !buzzerManualBeep) setBuzzer(false);
      }
    } else if (cmd == "read_soil") {
      bacaKelembapanTanah(millis(), true);
      adaptState.nextPulseSec = hitungDurasiBerikutnyaS(soilPct);
    } else if (cmd == "test_lcd") {
      lcdTestAktif = true;
      lcdTestMulaiMs = millis();
      perbaruiLCD(lcdTestMulaiMs);
    } else if (cmd == "reset_alarm") {
      if (stateSaatIni == GANGGUAN) masukStandby("Reset alarm via Web UI");
    } else if (cmd == "reset_vol") {
      resetFlowCounters();
    } else if (cmd == "reset_k") {
      resetLearnedGain();
    } else if (cmd == "rescan_lcd") {
      initLcdAutoScan();
      perbaruiLCD(millis());
    }
    sendOkWithStatus();
  });

  server.onNotFound([]() {
    String uri = server.uri();
    if (uri.startsWith("/api/")) {
      server.send(404, "application/json", "{\"ok\":false,\"error\":\"not_found\"}");
      return;
    }
    if (dnsAktif) {
      server.sendHeader("Location", "http://192.168.4.1/", true);
      server.send(302, "text/plain", "");
      return;
    }
    server.send(404, "text/plain", "Not found");
  });

  server.begin();
}

void setupWiFi() {
  WiFi.persistent(false);
  WiFi.setSleep(false);

  const bool hasStaCreds = (strlen(WIFI_SSID) > 0) &&
                           (strcmp(WIFI_SSID, "YOUR_WIFI_SSID") != 0);

  bool staConnected = false;
  if (hasStaCreds) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.printf("[WIFI] Connecting to %s", WIFI_SSID);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - t0 < WIFI_STA_TIMEOUT_MS)) {
      delay(250);
      Serial.print(".");
    }
    Serial.println();
    staConnected = (WiFi.status() == WL_CONNECTED);
  } else {
    Serial.println("[WIFI] No STA SSID configured -> starting AP-only mode.");
  }

  IPAddress apIP(192, 168, 4, 1);
  IPAddress apMask(255, 255, 255, 0);

  if (staConnected) {
    int ch = WiFi.channel();
    if (ch < 1 || ch > 13) ch = 1;
    Serial.printf("[WIFI] CONNECTED! STA Web UI: http://%s/ (ch %d, RSSI %d dBm)\n",
                  WiFi.localIP().toString().c_str(), ch, WiFi.RSSI());

    // Start SoftAP on the exact same radio channel as the router to avoid channel conflict
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAPConfig(apIP, apIP, apMask);
    bool apOk = WiFi.softAP(AP_SSID, AP_PASSWORD, ch);
    delay(100);
    WiFi.setSleep(false);
    dnsAktif = false;
    Serial.printf("[AP  ] %s: %s (pass: %s, ch %d) -> http://%s/\n",
                  apOk ? "Hotspot READY" : "Hotspot FAILED",
                  AP_SSID, AP_PASSWORD, ch, WiFi.softAPIP().toString().c_str());
  } else {
    // Explicitly stop STA scanning so it cannot steal the single radio from SoftAP
    if (hasStaCreds) {
      Serial.println("[WIFI] STA connection timed out -> switching to AP-only mode.");
    }
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false, false);
    delay(100);
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(apIP, apIP, apMask);
    bool apOk = WiFi.softAP(AP_SSID, AP_PASSWORD, 1);
    delay(100);
    WiFi.setSleep(false);
    Serial.printf("[AP  ] %s: %s (pass: %s) -> http://%s/\n",
                  apOk ? "Hotspot READY" : "Hotspot FAILED",
                  AP_SSID, AP_PASSWORD, WiFi.softAPIP().toString().c_str());

    if (apOk) {
      dnsAktif = dnsServer.start(53, "*", apIP);
      Serial.printf("[DNS ] Captive portal DNS %s\n", dnsAktif ? "started" : "failed");
    }
  }

  if (MDNS.begin(MDNS_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[MDNS] Dashboard URL: http://%s.local/\n", MDNS_HOSTNAME);
  }
}

// ============================================================================
// 10. SETUP & LOOP
// ============================================================================
void setup() {
  digitalWrite(PIN_POMPA_PWM, POMPA_AKTIF_HIGH ? LOW : HIGH);
  pinMode(PIN_POMPA_PWM, OUTPUT);
  inisialisasiPwmPompa();
  setPompaOff();

  digitalWrite(PIN_BUZZER, BUZZER_AKTIF_HIGH ? LOW : HIGH);
  pinMode(PIN_BUZZER, OUTPUT);
  setBuzzer(false);

  Serial.begin(115200);
  Serial.println("\n=== IRIGASI ADAPTIF DURASI (K_hat EMA + NVS + FLOW + LCD) ===");

  loadPlantConfig();
  Serial.printf("[CFG] Soil(D35)=%s (M_on=%.0f%% -> M_tgt=%.0f%%) | Soak=%us | Duty=%.0f%% | K_hat=%.3f (NVS=%d)\n",
                cfgSoil.nama, cfgSoil.minPct, cfgSoil.maxPct, cfgSoil.soakSec, cfgSoil.fixedDuty,
                adaptState.kHatPps, adaptState.kValid);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_SOIL, ADC_11db);

  pinMode(PIN_FLOW, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_FLOW), isrFlowPulse, FALLING);

  initLcdAutoScan();

  setupWiFi();
  setupWebRoutes();

  resetFlowCounters();
  uint32_t now = millis();
  bacaKelembapanTanah(now, true);
  adaptState.nextPulseSec = hitungDurasiBerikutnyaS(soilPct);
  waktuHitungFlowTerakhir = now;
  waktuCetakSerialMs      = now;
  lcdNetBannerAktif       = true;
  lcdNetBannerMulaiMs     = now;
  perbaruiLCD(now);
}

void loop() {
  uint32_t now = millis();

  if (dnsAktif) dnsServer.processNextRequest();
  server.handleClient();
  perbaruiFlow(now);
  perbaruiSimulasiTanah(now);
  bacaKelembapanTanah(now, false);
  jalankanKendaliIrigasi(now);
  perbaruiBuzzer(now);
  perbaruiLCD(now);

  if (now - waktuCetakSerialMs >= INTERVAL_SERIAL_MS) {
    waktuCetakSerialMs = now;
    Serial.printf("[DATA] %s | Soil(%s)=%.1f%%(raw %.0f) | K=%.3f g=%.2f pp/s Cyc=%u/%u T=%.1fs | Flow=%.2f L/m Vol=%.3f L | Pump=%s(%.0f%%) LCD=%s\n",
                  manualOverride ? "MANUAL" : namaState(stateSaatIni),
                  cfgSoil.nama, soilPct, soilAdcFilter,
                  adaptState.kHatPps, adaptState.lastObsGainPps, adaptState.siklusKe, ADAPT_MAX_CYCLES,
                  adaptState.lastPulseSec,
                  debitLpm, volumeTotalLiter,
                  pompaSedangNyala ? "ON" : "OFF", dutyPompaAktifPct,
                  lcdTerdeteksi ? "OK" : "OFF");
  }
}

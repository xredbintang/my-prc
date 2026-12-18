#include "Ps4Input.h"

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #include <esp_mac.h>
#else
  #include <esp_system.h>
#endif

static bool prevCross    = false;
static bool prevTriangle = false;
static bool prevR1       = false;
static bool prevL1       = false;
static bool prevSquare   = false;
static bool prevCircle   = false;

static unsigned long lastTelemetryMs = 0;

static void updateControllerLed() {
  if (!PS4.isConnected()) return;
  if (isTiltedDown()) {
    PS4.setLed(0, 220, 255); // Cyan: Capit Hadap Bawah (Mode Obstacle)
  } else if (isGripperClosed()) {
    PS4.setLed(0, 255, 80);  // Hijau: Capit Sedang Menjepit
  } else {
    PS4.setLed(30, 100, 255); // Biru: Mode Normal Siap
  }
  PS4.sendToController();
}

static void onPs4Connect() {
  Serial.println("Stik PS4 Terhubung!");
  updateControllerLed();
}

static void onPs4Disconnect() {
  Serial.println("Stik PS4 Terputus! Semua motor dihentikan.");
  stopAllMotors();
}

// Konversi nilai analog (-128 s/d 127) menjadi persentase kecepatan (-1.0 s/d +1.0)
static float stickToRatio(int rawValue) {
  if (abs(rawValue) < ANALOG_DEADZONE) return 0.0f;
  int mag = constrain(abs(rawValue), ANALOG_DEADZONE, 127);
  float ratio = (float)(mag - ANALOG_DEADZONE) / (float)(127 - ANALOG_DEADZONE);
  return (rawValue > 0) ? ratio : -ratio;
}

void initPs4Controller() {
  PS4.attachOnConnect(onPs4Connect);
  PS4.attachOnDisconnect(onPs4Disconnect);
  PS4.begin(PS4_MAC_ADDRESS);

  uint8_t btmac[6];
  esp_read_mac(btmac, ESP_MAC_BT);
  Serial.println("Menunggu koneksi Stik PS4...");
  Serial.printf("Bluetooth MAC ESP32 asli: %02X:%02X:%02X:%02X:%02X:%02X\n",
                btmac[0], btmac[1], btmac[2], btmac[3], btmac[4], btmac[5]);
}

void handlePs4Controls() {
  if (!PS4.isConnected()) {
    stopAllMotors();
    return;
  }

  // 1. PILIH SKALA KECEPATAN RPM (L2 = Presisi, R2 = Turbo, Normal = Default)
  float targetMaxRpm = DRIVE_NORMAL_RPM;
  if (PS4.L2Value() > 90) {
    targetMaxRpm = DRIVE_PRECISION_RPM;
  } else if (PS4.R2Value() > 90) {
    targetMaxRpm = DRIVE_TURBO_RPM;
  }

  // 2. KONTROL RODA MECANUM (ANALOG KIRI & KANAN -> RPM)
  // Catatan: Di PS4, dorong analog ke ATAS biasanya bernilai positif (+127)
  float forwardRpm = stickToRatio(PS4.LStickY()) * targetMaxRpm;
  float strafeRpm  = stickToRatio(PS4.LStickX()) * targetMaxRpm;
  float rotateRpm  = stickToRatio(PS4.RStickX()) * targetMaxRpm * ROTATE_SCALE;

  driveMecanumRpm(forwardRpm, strafeRpm, rotateRpm);

  // 3. TOMBOL SEKALI TEKAN (EDGE DETECTION) — SAMA SEPERTI SIMULASI HTML
  bool curCross    = PS4.Cross();
  bool curTriangle = PS4.Triangle();
  bool curR1       = PS4.R1();
  bool curL1       = PS4.L1();
  bool curSquare   = PS4.Square();
  bool curCircle   = PS4.Circle();

  bool ledNeedUpdate = false;

  // ✕ (Cross): Sekali tekan untuk Jepit / Buka capit
  if (curCross && !prevCross) {
    toggleGripper();
    ledNeedUpdate = true;
  }

  // △ (Triangle): Sekali tekan untuk Capit Hadap Bawah (Obstacle) / Hadap Depan
  if (curTriangle && !prevTriangle) {
    toggleTilt();
    ledNeedUpdate = true;
  }

  // R1 / L1: Sekali tekan Lifter Naik / Turun 1 Tingkat (T1 <-> T2 <-> T3)
  if (curR1 && !prevR1) {
    lifterStepUp();
  }
  if (curL1 && !prevL1) {
    lifterStepDown();
  }

  // □ (Square): Stop Darurat & Buka Capit (persiapan Retry)
  if (curSquare && !prevSquare) {
    stopAllMotors();
    openGripper();
    tiltForward();
    ledNeedUpdate = true;
    Serial.println("[RETRY/STOP] Motor berhenti, capit dibuka.");
  }

  // ○ (Circle): Reset status level lifter ke T1
  if (curCircle && !prevCircle) {
    resetLifterLevel();
  }

  // D-Pad Atas / Bawah: Manual Trim Lifter jika perlu penyesuaian halus
  if (PS4.Up()) {
    lifterManualMove(LIFTER_TRIM_RPM);
  } else if (PS4.Down()) {
    lifterManualMove(-LIFTER_TRIM_RPM);
  } else {
    // Jika sedang tidak auto-step, pastikan tidak ada arus nyangkut
    updateLifter();
  }

  if (ledNeedUpdate) {
    updateControllerLed();
  }

  prevCross    = curCross;
  prevTriangle = curTriangle;
  prevR1       = curR1;
  prevL1       = curL1;
  prevSquare   = curSquare;
  prevCircle   = curCircle;

  // 4. TELEMETRI SERIAL SETIAP 350 MS (Cek RPM Mecanum & Status Lifter/Capit)
  if (millis() - lastTelemetryMs > 350) {
    lastTelemetryMs = millis();
    float fl, bl, fr, br;
    getWheelRpm(fl, bl, fr, br);
    Serial.printf("RPM[FL:%.0f BL:%.0f FR:%.0f BR:%.0f] | Lifter:T%d | Capit:%s | Arah:%s\n",
                  fl, bl, fr, br,
                  getLifterLevel(),
                  isGripperClosed() ? "JEPIT" : "BUKA",
                  isTiltedDown() ? "BAWAH(Obs)" : "DEPAN");
  }
}
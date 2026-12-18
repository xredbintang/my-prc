#pragma once
#include <Arduino.h>

// ==========================================
// 1. ALAMAT MAC BLUETOOTH STIK PS4 (Harus Unicast: byte pertama genap)
// ==========================================
const char* const PS4_MAC_ADDRESS = "aa:aa:aa:aa:aa:aa";

// ==========================================
// 2. KONFIGURASI PIN 5 MOTOR DC (JGA370 620 RPM)
// ==========================================
// Roda Mecanum Kiri (Left)
const int motorFrontLeftA  = 27;
const int motorFrontLeftB  = 13;
const int motorBackLeftA   = 32;
const int motorBackLeftB   = 33;

// Roda Mecanum Kanan (Right)
const int motorFrontRightA = 26;
const int motorFrontRightB = 25;
const int motorBackRightA  = 23;
const int motorBackRightB  = 17;

// Motor ke-5: Lifter Transporter
const int motorLifterA     = 18;
const int motorLifterB     = 19;

// Balik arah putaran motor jika terbalik saat dirakit (ubah false -> true)
const bool invertFrontLeft  = false;
const bool invertBackLeft   = false;
const bool invertFrontRight = false;
const bool invertBackRight  = false;
const bool invertLifter     = false;

// ==========================================
// 3. KONFIGURASI 2 SERVO MG996R 180 DERAJAT
// ==========================================
// Servo 1: Capit Penjepit (Buka / Jepit)
const int servoGripperPin        = 16;
const int SERVO_OPEN_ANGLE       = 120; // Sudut capit terbuka (0 - 180)
const int SERVO_CLOSE_ANGLE      = 30;  // Sudut capit menjepit (0 - 180)
const int SERVO_START_ANGLE      = 120; // Posisi awal saat nyala

// Servo 2: Engsel Arah Capit (Hadap Depan <-> Hadap Bawah untuk Obstacle)
const int servoTiltPin             = 4;   // Pin sinyal servo ke-2 (MG996R)
const int SERVO_TILT_FORWARD_ANGLE = 90;  // Hadap depan horizontal (Variant/Priority Cargo)
const int SERVO_TILT_DOWN_ANGLE    = 165; // Hadap bawah ~75 derajat (khusus Obstacle)

// Kecepatan gerak halus servo (mencegah lonjakan arus MG996R yang bikin ESP32 reset)
const int SERVO_STEP_ANGLE       = 5;   // Derajat per langkah
const int SERVO_STEP_INTERVAL_MS = 10;  // Jeda antar langkah (ms)

// ==========================================
// 4. KONFIGURASI RPM JGA370 (620 RPM) & KINEMATIKA MECANUM
// ==========================================
const float MOTOR_MAX_RPM       = 620.0f; // Spesifikasi motor JGA370 Anda
const float DRIVE_NORMAL_RPM    = 480.0f; // Kecepatan harian stabil (~77% max)
const float DRIVE_PRECISION_RPM = 260.0f; // Saat tahan L2 (presisi +-30 derajat di rak)
const float DRIVE_TURBO_RPM     = 620.0f; // Saat tahan R2 (kecepatan penuh)
const float ROTATE_SCALE        = 0.85f;  // Rasio kecepatan putar agar tidak terlalu liar

const int PWM_FREQUENCY  = 5000;  // Frekuensi PWM 5 kHz
const int PWM_RESOLUTION = 8;     // Resolusi 8-bit (0 - 255)
const int MAX_DRIVE_PWM  = 255;
const int MIN_DRIVE_PWM  = 48;    // PWM minimal agar JGA370 620 RPM langsung berputar

// ==========================================
// 5. KONFIGURASI LIFTER 3 TINGKAT (T1, T2, T3) SESUAI RAK 300 MM
// ==========================================
const float LIFTER_TARGET_RPM    = 450.0f; // Kecepatan putar motor lifter (max 620 RPM)
const float LIFTER_TRIM_RPM      = 280.0f; // Kecepatan manual trim saat tahan D-Pad Atas/Bawah
const unsigned long LIFTER_STEP_UP_MS   = 240; // Durasi naik 1 tingkat (~12 cm untuk puli 30mm)
const unsigned long LIFTER_STEP_DOWN_MS = 190; // Durasi turun 1 tingkat (lebih singkat krn gravitasi)
const int LIFTER_HOLD_PWM        = 0;   // Isi 20-35 jika puli merosot turun saat bawa beban

const int ANALOG_DEADZONE = 18;   // Abaikan drift analog kecil (0 - 127)
#include "MotorControl.h"

struct MotorUnit {
  int pinA;
  int pinB;
  int pwmChannelA;
  int pwmChannelB;
  bool invert;
};

// Channel PWM dimulai dari 4 agar tidak bentrok dengan Timer 0 & 1 milik 2 Servo (ch 0..3)
static MotorUnit motorFrontLeft  = { motorFrontLeftA,  motorFrontLeftB,  4,  5,  invertFrontLeft  };
static MotorUnit motorBackLeft   = { motorBackLeftA,   motorBackLeftB,   6,  7,  invertBackLeft   };
static MotorUnit motorFrontRight = { motorFrontRightA, motorFrontRightB, 8,  9,  invertFrontRight };
static MotorUnit motorBackRight  = { motorBackRightA,  motorBackRightB,  10, 11, invertBackRight  };
static MotorUnit motorLifter     = { motorLifterA,     motorLifterB,     12, 13, invertLifter     };

static float currentRpmFL = 0, currentRpmBL = 0, currentRpmFR = 0, currentRpmBR = 0;

// State Machine Lifter 3 Tingkat (1 = Bawah/A, 2 = Tengah/B, 3 = Atas/C)
static int lifterLevel = 1;
static bool lifterStepping = false;
static float lifterActiveRpm = 0.0f;
static unsigned long lifterStepStartMs = 0;
static unsigned long lifterStepDurationMs = 0;

static void setupPwmPin(int pin, int channel) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcAttach(pin, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcWrite(pin, 0);
#else
  ledcSetup(channel, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcAttachPin(pin, channel);
  ledcWrite(channel, 0);
#endif
}

static void writePwmPin(int pin, int channel, int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcWrite(pin, duty);
#else
  ledcWrite(channel, duty);
#endif
}

static void initSingleMotor(const MotorUnit& motor) {
  setupPwmPin(motor.pinA, motor.pwmChannelA);
  setupPwmPin(motor.pinB, motor.pwmChannelB);
}

static void setSingleMotorPwm(const MotorUnit& motor, int pwm) {
  if (motor.invert) pwm = -pwm;
  pwm = constrain(pwm, -MAX_DRIVE_PWM, MAX_DRIVE_PWM);

  if (pwm > 0) {
    writePwmPin(motor.pinA, motor.pwmChannelA, pwm);
    writePwmPin(motor.pinB, motor.pwmChannelB, 0);
  } else if (pwm < 0) {
    writePwmPin(motor.pinA, motor.pwmChannelA, 0);
    writePwmPin(motor.pinB, motor.pwmChannelB, abs(pwm));
  } else {
    writePwmPin(motor.pinA, motor.pwmChannelA, 0);
    writePwmPin(motor.pinB, motor.pwmChannelB, 0);
  }
}

// Konversi target RPM (-620 s/d +620) ke PWM (-255 s/d +255) dengan kompensasi MIN_DRIVE_PWM
static int rpmToPwm(float rpm) {
  if (fabs(rpm) < 5.0f) return 0;
  float ratio = constrain(fabs(rpm) / MOTOR_MAX_RPM, 0.0f, 1.0f);
  int pwm = MIN_DRIVE_PWM + (int)(ratio * (MAX_DRIVE_PWM - MIN_DRIVE_PWM));
  return (rpm > 0) ? pwm : -pwm;
}

void initMotors() {
  initSingleMotor(motorFrontLeft);
  initSingleMotor(motorBackLeft);
  initSingleMotor(motorFrontRight);
  initSingleMotor(motorBackRight);
  initSingleMotor(motorLifter);
  stopAllMotors();
}

void driveMecanumRpm(float forwardRpm, float strafeRpm, float rotateRpm) {
  // Kinematika Mecanum X-config (dilihat dari atas)
  float rpmFL = forwardRpm + strafeRpm + rotateRpm;
  float rpmBL = forwardRpm - strafeRpm + rotateRpm;
  float rpmFR = forwardRpm - strafeRpm - rotateRpm;
  float rpmBR = forwardRpm + strafeRpm - rotateRpm;

  // Normalisasi proporsional jika melebihi batas 620 RPM JGA370
  float maxRpm = max(max(fabs(rpmFL), fabs(rpmBL)), max(fabs(rpmFR), fabs(rpmBR)));
  if (maxRpm > MOTOR_MAX_RPM) {
    float scale = MOTOR_MAX_RPM / maxRpm;
    rpmFL *= scale;
    rpmBL *= scale;
    rpmFR *= scale;
    rpmBR *= scale;
  }

  currentRpmFL = rpmFL;
  currentRpmBL = rpmBL;
  currentRpmFR = rpmFR;
  currentRpmBR = rpmBR;

  setSingleMotorPwm(motorFrontLeft,  rpmToPwm(rpmFL));
  setSingleMotorPwm(motorBackLeft,   rpmToPwm(rpmBL));
  setSingleMotorPwm(motorFrontRight, rpmToPwm(rpmFR));
  setSingleMotorPwm(motorBackRight,  rpmToPwm(rpmBR));
}

void getWheelRpm(float& fl, float& bl, float& fr, float& br) {
  fl = currentRpmFL;
  bl = currentRpmBL;
  fr = currentRpmFR;
  br = currentRpmBR;
}

void lifterStepUp() {
  if (lifterLevel >= 3) return; // Sudah di Tingkat 3 (Atas)
  lifterLevel++;
  lifterStepping = true;
  lifterActiveRpm = LIFTER_TARGET_RPM;
  lifterStepStartMs = millis();
  lifterStepDurationMs = LIFTER_STEP_UP_MS;
  Serial.printf("[LIFTER] Naik ke Tingkat %d (Target %.0f RPM, %lu ms)\n",
                lifterLevel, lifterActiveRpm, lifterStepDurationMs);
}

void lifterStepDown() {
  if (lifterLevel <= 1) return; // Sudah di Tingkat 1 (Bawah)
  lifterLevel--;
  lifterStepping = true;
  lifterActiveRpm = -LIFTER_TARGET_RPM;
  lifterStepStartMs = millis();
  lifterStepDurationMs = LIFTER_STEP_DOWN_MS;
  Serial.printf("[LIFTER] Turun ke Tingkat %d (Target %.0f RPM, %lu ms)\n",
                lifterLevel, lifterActiveRpm, lifterStepDurationMs);
}

void lifterManualMove(float rpm) {
  lifterStepping = false; // Manual trim membatalkan auto-step
  if (fabs(rpm) < 5.0f) {
    setSingleMotorPwm(motorLifter, (lifterLevel > 1) ? LIFTER_HOLD_PWM : 0);
  } else {
    setSingleMotorPwm(motorLifter, rpmToPwm(rpm));
  }
}

void resetLifterLevel() {
  lifterStepping = false;
  lifterLevel = 1;
  setSingleMotorPwm(motorLifter, 0);
  Serial.println("[LIFTER] Level di-reset ke Tingkat 1 (Bawah).");
}

void updateLifter() {
  if (lifterStepping) {
    if (millis() - lifterStepStartMs < lifterStepDurationMs) {
      setSingleMotorPwm(motorLifter, rpmToPwm(lifterActiveRpm));
    } else {
      lifterStepping = false;
      setSingleMotorPwm(motorLifter, (lifterLevel > 1) ? LIFTER_HOLD_PWM : 0);
    }
  }
}

int getLifterLevel() {
  return lifterLevel;
}

void stopAllMotors() {
  currentRpmFL = currentRpmBL = currentRpmFR = currentRpmBR = 0;
  lifterStepping = false;
  setSingleMotorPwm(motorFrontLeft,  0);
  setSingleMotorPwm(motorBackLeft,   0);
  setSingleMotorPwm(motorFrontRight, 0);
  setSingleMotorPwm(motorBackRight,  0);
  setSingleMotorPwm(motorLifter,     0);
}
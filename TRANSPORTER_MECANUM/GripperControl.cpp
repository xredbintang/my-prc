#include "GripperControl.h"

static Servo gripperServo;
static Servo tiltServo;

static int currentGripAngle  = SERVO_START_ANGLE;
static int targetGripAngle   = SERVO_START_ANGLE;
static bool gripClosed       = false;

static int currentTiltAngle  = SERVO_TILT_FORWARD_ANGLE;
static int targetTiltAngle   = SERVO_TILT_FORWARD_ANGLE;
static bool tiltedDown       = false;

static unsigned long lastServoUpdateMs = 0;

static int stepAngleToward(int current, int target) {
  if (current < target) return min(current + SERVO_STEP_ANGLE, target);
  if (current > target) return max(current - SERVO_STEP_ANGLE, target);
  return current;
}

void initGripper() {
  // Alokasikan Timer 0 & 1 khusus untuk 2 Servo (Channel 0..3)
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);

  gripperServo.setPeriodHertz(50);
  gripperServo.attach(servoGripperPin, 500, 2400);
  gripperServo.write(currentGripAngle);

  tiltServo.setPeriodHertz(50);
  tiltServo.attach(servoTiltPin, 500, 2400);
  tiltServo.write(currentTiltAngle);
}

void updateGripper() {
  unsigned long now = millis();
  if (now - lastServoUpdateMs < (unsigned long)SERVO_STEP_INTERVAL_MS) {
    return;
  }
  lastServoUpdateMs = now;

  if (currentGripAngle != targetGripAngle) {
    currentGripAngle = stepAngleToward(currentGripAngle, targetGripAngle);
    gripperServo.write(currentGripAngle);
  }
  if (currentTiltAngle != targetTiltAngle) {
    currentTiltAngle = stepAngleToward(currentTiltAngle, targetTiltAngle);
    tiltServo.write(currentTiltAngle);
  }
}

void openGripper() {
  gripClosed = false;
  targetGripAngle = SERVO_OPEN_ANGLE;
  Serial.println("[CAPIT] BUKA");
}

void closeGripper() {
  gripClosed = true;
  targetGripAngle = SERVO_CLOSE_ANGLE;
  Serial.println("[CAPIT] MENJEPIT");
}

void toggleGripper() {
  if (gripClosed) openGripper();
  else closeGripper();
}

bool isGripperClosed() {
  return gripClosed;
}

void tiltForward() {
  tiltedDown = false;
  targetTiltAngle = SERVO_TILT_FORWARD_ANGLE;
  Serial.println("[ENGSEL] HADAP DEPAN (Mode Rak / Variant / Priority)");
}

void tiltDown() {
  tiltedDown = true;
  targetTiltAngle = SERVO_TILT_DOWN_ANGLE;
  Serial.println("[ENGSEL] HADAP BAWAH (Mode Obstacle)");
}

void toggleTilt() {
  if (tiltedDown) tiltForward();
  else tiltDown();
}

bool isTiltedDown() {
  return tiltedDown;
}
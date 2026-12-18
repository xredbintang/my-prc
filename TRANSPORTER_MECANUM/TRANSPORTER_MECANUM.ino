#include "Config.h"
#include "MotorControl.h"
#include "GripperControl.h"
#include "Ps4Input.h"

void setup() {
  Serial.begin(115200);

  initGripper();
  initMotors();
  initPs4Controller();

  Serial.println("Robot Transporter Mecanum PRC XVIII (PS4 + 2 Servo MG996R) Siap!");
}

void loop() {
  handlePs4Controls();
  updateLifter();
  updateGripper();
}
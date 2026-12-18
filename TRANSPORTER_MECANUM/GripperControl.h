#pragma once
#include <Arduino.h>
#include <ESP32Servo.h>
#include "Config.h"

void initGripper();
void updateGripper();

// Servo 1: Capit Buka / Jepit (Tombol ✕)
void openGripper();
void closeGripper();
void toggleGripper();
bool isGripperClosed();

// Servo 2: Engsel Arah Capit Hadap Depan / Hadap Bawah (Tombol △)
void tiltForward();
void tiltDown();
void toggleTilt();
bool isTiltedDown();
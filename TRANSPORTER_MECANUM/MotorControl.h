#pragma once
#include <Arduino.h>
#include "Config.h"

void initMotors();

// Kontrol Mecanum berbasis target RPM (-620 s/d +620 RPM)
void driveMecanumRpm(float forwardRpm, float strafeRpm, float rotateRpm);

// Ambil nilai RPM terakhir tiap roda untuk monitoring Serial
void getWheelRpm(float& fl, float& bl, float& fr, float& br);

// Kontrol Lifter 3 Tingkat (R1 = Naik 1 tingkat, L1 = Turun 1 tingkat)
void lifterStepUp();
void lifterStepDown();
void lifterManualMove(float rpm);
void resetLifterLevel();
void updateLifter();
int  getLifterLevel();

void stopAllMotors();
#pragma once
#include <Arduino.h>
#include <PS4Controller.h>
#include "Config.h"
#include "MotorControl.h"
#include "GripperControl.h"

void initPs4Controller();
void handlePs4Controls();
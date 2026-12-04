// The MPU-6050 accelerometer and gyro.
#pragma once
#include "motion.h"

// False when no sensor answers; the wand then runs without motion.
bool imuBegin();
bool imuRead(ImuSample& out);

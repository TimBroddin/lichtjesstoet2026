// The MPU-6050 accelerometer and gyro.
#pragma once
#include "motion.h"

// False when no sensor answers; the wand then runs without motion.
// The two data wires may be soldered either way round.
bool imuBegin();
// True when the sensor was found with its two data wires the other way round.
bool imuWiresSwapped();
bool imuRead(ImuSample& out);

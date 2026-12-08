// The MPU-6050 accelerometer and gyro.
#pragma once
#include "motion.h"

// False when no sensor answers; the wand then runs without motion.
bool imuBegin();
// True on a board that is listed in imu.cpp as having the sensor's two data
// wires soldered the other way round.
bool imuWiresSwapped();
bool imuRead(ImuSample& out);

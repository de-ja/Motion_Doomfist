#pragma once

#include <Arduino.h>

#include "Icm42688.h"

struct GyroProcessorConfig {
  uint32_t warmupMs = 2000;
  size_t calibrationSamples = 1000;
  uint32_t calibrationTimeoutMs = 10000;
  float maxGyroStdDevDps = 0.75f;
  float maxAccelStdDevG = 0.03f;
  float minAccelMagnitudeG = 0.75f;
  float maxAccelMagnitudeG = 1.25f;
  float filterCutoffHz = 50.0f;
  float expectedSamplePeriodSeconds = 1.0f / 200.0f;
};

struct Vec3 {
  float x;
  float y;
  float z;
};

class GyroProcessor {
 public:
  explicit GyroProcessor(GyroProcessorConfig config = {});

  void calibrate(Icm42688& imu, Print& log);
  void process(ImuSample& sample);
  const Vec3& biasDps() const;

 private:
  bool collectCalibration(Icm42688& imu, Print& log, Vec3& measuredBias);
  static float accelerationMagnitudeG(const ImuSample& sample);

  GyroProcessorConfig config_;
  Vec3 biasDps_ = {0.0f, 0.0f, 0.0f};
  Vec3 filteredDps_ = {0.0f, 0.0f, 0.0f};
  bool filterInitialized_ = false;
  uint32_t previousTimestampUs_ = 0;
};

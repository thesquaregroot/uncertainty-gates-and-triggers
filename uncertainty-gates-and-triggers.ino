// Copyright (c) 2026 Andrew Groot
//
// Adapted from https://github.com/oamodular/uncertainty/blob/main/software/c%2B%2B/uncertainty_vu/uncertainty_vu.ino
// Original license: https://github.com/oamodular/uncertainty/blob/main/LICENSE.md
// License for this code: https://creativecommons.org/licenses/by-sa/4.0/

#include <Arduino.h>
#include <vector>
#include <math.h>
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "hardware/adc.h"

using namespace std;

// number of output gates
#define NUM_GATES 8
#define MICROSECONDS_IN_SECOND 1000000.0
#define TARGET_SAMPLE_RATE 48000
#define TIMER_INTERVAL ((int)(MICROSECONDS_IN_SECOND / TARGET_SAMPLE_RATE))
#define SAMPLE_RATE (MICROSECONDS_IN_SECOND / TIMER_INTERVAL)
#define TRIGGER_WIDTH_US 10000
#define MICROSECONDS_PER_SAMPLE TIMER_INTERVAL

// ADC input pin
int inputPin = 26;
// hold pins for gates
int gatePins[] = {27,28,29,0,3,4,2,1};

double debugVal = -50;

static double to_double(uint32_t value) {
  double center = 1 << 11;
  return (value - center) / center;
}

constexpr int MAX_SAMPLES_PER_TRIGGER = TRIGGER_WIDTH_US / MICROSECONDS_PER_SAMPLE;

// trigger generator
// adapted to take a variable number of samples
class Trigger {
public:
  int phase;
  int width;

  Trigger() {
    this->width = 0;
    this->phase = 1;
  }
  void Reset(const int triggerWidthInSamples) {
    width = triggerWidthInSamples;
    phase = -1;
  }
  bool Done() {
    return phase > width;
  }
  bool Process() {
    if (phase <= width) phase++;
    return phase < width ? 1 : 0;
  }
};

#define UP_CUTOFF 0.1
#define DOWN_CUTOFF 0.05

long lastUpTime = -1;
long lastDownTime = -1;
long lastPulseOnDuration = -1;
long lastPulseOffDuration = -1;

bool gateState = false;
Trigger gateUpTrigger;
Trigger gateDownTrigger;
bool cogateState = false;
Trigger cogateUpTrigger;
Trigger cogateDownTrigger;

static int _getTriggerWidth(const int expectedPulseDuration) {
  if (expectedPulseDuration < 0) {
    return MAX_SAMPLES_PER_TRIGGER;
  }
  const float targetLength = expectedPulseDuration / 5.0f;
  const int durationSamples = (int) (targetLength / MICROSECONDS_PER_SAMPLE);
  return max(1, min(MICROSECONDS_PER_SAMPLE, durationSamples));
}

static bool audioHandler(struct repeating_timer *t) {
  const uint32_t time = micros();
  const double sample = to_double(adc_read());

  const int onWidth = _getTriggerWidth(lastPulseOnDuration);
  const int offWidth = _getTriggerWidth(lastPulseOffDuration);

  if (!gateState && sample > UP_CUTOFF) {
    gateState = true;
    gateUpTrigger.Reset(onWidth);

    lastUpTime = time;
    if (lastDownTime > -1) {
      lastPulseOffDuration = time - lastDownTime;
    }
    
    if (cogateState) {
      // unexpected up, make sure cogate goes down
      cogateState = false;
      cogateDownTrigger.Reset(offWidth);
    }
  }
  else if (gateState && sample < DOWN_CUTOFF) {
    gateState = false;
    gateDownTrigger.Reset(offWidth);

    lastDownTime = time;
    if (lastUpTime > -1) {
      lastPulseOnDuration = time - lastUpTime;
    }

    if (!cogateState) {
      // unexpected down, make sure cogate goes up
      cogateState = true;
      cogateUpTrigger.Reset(onWidth);
    }
  }
  else if (gateState && !cogateState && lastPulseOnDuration > -1) {
    if (time - lastUpTime >= lastPulseOnDuration / 2) {
      // reached expected halfway point of on part of the cycle
      cogateState = true;
      cogateUpTrigger.Reset(onWidth);
    }
  }
  else if (!gateState && cogateState && lastPulseOffDuration > -1) {
    if (time - lastDownTime >= lastPulseOffDuration / 2) {
      // reached expected halfway point of down part of the cycle
      cogateState = false;
      cogateDownTrigger.Reset(offWidth);
    }
  }

  gpio_put(gatePins[0], gateState);
  gpio_put(gatePins[1], !gateState);
  gpio_put(gatePins[2], gateUpTrigger.Process());
  gpio_put(gatePins[3], gateDownTrigger.Process());
  gpio_put(gatePins[4], cogateState);
  gpio_put(gatePins[5], !cogateState);
  gpio_put(gatePins[6], cogateUpTrigger.Process());
  gpio_put(gatePins[7], cogateDownTrigger.Process());

  return true;
}

struct repeating_timer _timer_;

void setup() {
  // initialize ADC
  adc_init();
  adc_gpio_init(inputPin);
  adc_select_input(0);
  gpio_set_pulls(inputPin, false, false);

  // initialize gate out pins
  for (int i=0; i<NUM_GATES; i++) {
    int pin = gatePins[i];
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_OUT);
  }

  // audio callback
  add_repeating_timer_us(-TIMER_INTERVAL, audioHandler, NULL, &_timer_);

  // init serial debugging
  Serial.begin(9600);
}

void loop() {
  Serial.println(debugVal, 6);
  delay(1);
}

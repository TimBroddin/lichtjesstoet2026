#include "knob.h"

int Knob::turn(int counts) {
  rest_ += counts;
  const int clicks = rest_ / perClick_;
  rest_ -= clicks * perClick_;
  return clicks;
}

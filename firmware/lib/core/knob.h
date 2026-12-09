// Turns the counts a rotary knob reports into whole clicks. Some knobs give
// two or four counts for each click you feel; the rest is kept for next time.
#pragma once

class Knob {
 public:
  explicit Knob(int countsPerClick) : perClick_(countsPerClick < 1 ? 1 : countsPerClick) {}
  // Clicks since the last call: positive one way, negative the other.
  int turn(int counts);

 private:
  int perClick_;
  int rest_ = 0;
};

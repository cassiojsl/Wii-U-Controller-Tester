#pragma once

// Full-screen color test for the GamePad screen: shows dead pixels and color faults.
struct ScreenRgb { unsigned char r, g, b; };

constexpr int kScreenSteps = 7;  // white, red, green, blue, gray, black, rainbow

ScreenRgb screenColor(int step, double t);  // t = seconds since the step began (for the rainbow)
bool screenStepIsRainbow(int step);

class ScreenTest {
public:
    void start() { step_ = 0; }
    void next() { if (active()) ++step_; }
    void stop() { step_ = -1; }
    bool active() const { return step_ >= 0 && step_ < kScreenSteps; }
    int step() const { return step_; }
private:
    int step_ = -1;
};

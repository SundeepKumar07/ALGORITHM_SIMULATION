// ============================================================
//  AnimationController.h
//  Manages playback of recorded SortSteps.
//  Call update(dt) every frame; it fires nextStep() on timer.
// ============================================================
#pragma once
#include "SortStep.h"
#include <vector>

class AnimationController {
public:
    void   load(const std::vector<SortStep>& steps);
    void   update(float dt);   // call every frame with GetFrameTime()

    void   play();
    void   pause();
    void   togglePlay();
    void   nextStep();
    void   prevStep();
    void   restart();

    void   setSpeed(float s);  // 0.25 – 4.0

    const SortStep& current() const;
    bool   isPlaying()   const { return playing_; }
    bool   isDone()      const;
    int    currentIndex()const { return idx_; }
    int    totalSteps()  const { return (int)steps_.size(); }
    float  speed()       const { return speed_; }

private:
    std::vector<SortStep> steps_;
    int   idx_     = 0;
    bool  playing_ = false;
    float speed_   = 1.0f;   // steps per second multiplier
    float timer_   = 0.f;
    float baseInterval_ = 0.6f; // seconds between steps at speed 1x
};
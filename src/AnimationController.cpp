#include "AnimationController.h"
#include <algorithm>

void AnimationController::load(const std::vector<SortStep>& steps) {
    steps_ = steps;
    idx_ = 0;
    playing_ = false;
    timer_ = 0.0f;
}

void AnimationController::update(float dt) {
    if (!playing_ || steps_.empty()) return;
    if (isDone()) {
        playing_ = false;
        return;
    }

    timer_ += dt;
    float interval = baseInterval_ / speed_;
    if (timer_ >= interval) {
        timer_ = 0.0f;
        nextStep();
    }
}

void AnimationController::play() {
    playing_ = true;
    timer_ = 0.0f;
}

void AnimationController::pause() { playing_ = false; }

void AnimationController::togglePlay() { playing_ ? pause() : play(); }

void AnimationController::nextStep() {
    if (!steps_.empty() && idx_ < (int)steps_.size() - 1) ++idx_;
    else playing_ = false;
}

void AnimationController::prevStep() {
    if (idx_ > 0) --idx_;
    playing_ = false;
}

void AnimationController::restart() {
    idx_ = 0;
    playing_ = false;
    timer_ = 0.0f;
}

void AnimationController::setSpeed(float s) {
    speed_ = std::max(0.25f, std::min(s, 8.0f));
}

const SortStep& AnimationController::current() const {
    static SortStep empty;
    if (steps_.empty()) return empty;
    return steps_[idx_];
}

bool AnimationController::isDone() const {
    return !steps_.empty() && idx_ >= (int)steps_.size() - 1;
}

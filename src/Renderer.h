// ============================================================
//  Renderer.h
//  Draws bars, legend, stats panel, progress bar, message.
//  Everything visual except the control buttons (those are UI).
// ============================================================
#pragma once
#include "SortStep.h"
#include "raylib.h"
#include <string>

class Renderer {
public:
    // Called once — store layout constants
    void init(int screenW, int screenH);

    // Draw the full visualiser frame (bars + info panel)
    void draw(const SortStep& step,
              const std::string& algoName,
              int currentIdx, int totalSteps,
              float elapsedSeconds = -1.f);  // -1 = not yet finished
    void drawToast(const std::string& text, float alpha01);

    // Expose layout for UI class
    int  barAreaTop()    const { return barTop_; }
    int  barAreaBottom() const { return barBottom_; }
    int  panelTop()      const { return panelTop_; }

private:
    int W_ = 0, H_ = 0;
    int barTop_ = 0, barBottom_ = 0, panelTop_ = 0;

    Color stateColor(BarState s) const;

    void drawBars    (const SortStep& step);
    void drawLegend  ();
    void drawPanel   (const SortStep& step,
                      const std::string& algoName,
                      int curIdx, int total);
    void drawProgress(int curIdx, int total);
    void drawCompletionModal(const SortStep& step, int curIdx, int total,
                             float elapsedSeconds);
};
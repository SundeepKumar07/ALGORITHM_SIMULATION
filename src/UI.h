// ============================================================
//  UI.h
//  All interactive controls: Play/Pause, Prev, Next, Restart,
//  Speed slider, Algorithm selector, Array size, Shuffle.
//  + Custom array text-input row (second control strip row).
// ============================================================
#pragma once
#include "raylib.h"
#include <string>
#include <functional>
#include <vector>

// ── Simple button ────────────────────────────────────────────
struct Button {
    Rectangle rect;
    std::string label;
    Color bgColor;
    Color hoverColor;
    Color textColor;
    bool  enabled = true;

    bool draw() const;          // returns true if clicked this frame
};

// ── Lightweight text-input box ───────────────────────────────
struct TextInputBox {
    Rectangle rect;
    std::string text;           // current typed content
    std::string placeholder;
    bool  focused  = false;
    float cursorBlink = 0.f;    // blink timer

    // Call every frame; returns true when Enter is pressed
    bool update(float dt);
    void draw() const;
    void clear() { text.clear(); cursorBlink = 0.f; }
};

// ── Events fired by UI ───────────────────────────────────────
enum class UIEvent {
    NONE,
    PLAY_PAUSE,
    NEXT,
    PREV,
    RESTART,
    ALGO_CHANGED,
    SIZE_CHANGED,
    SHUFFLE,
    SPEED_CHANGED,
    CUSTOM_ARRAY        // user submitted a custom array
};

enum class AlgoChoice { BITONIC = 0, MERGE = 1, QUICK = 2 };

class UI {
public:
    void init(int screenW, int screenH);
    UIEvent handleInput();           // call every frame; returns event
    void draw(bool isPlaying, bool isDone, float speed);

    AlgoChoice algoChoice = AlgoChoice::BITONIC;
    int        arraySize  = 32;      // 8 / 16 / 32 / 64
    float      speedValue = 1.0f;

    // Populated when CUSTOM_ARRAY event fires
    std::vector<int> customArray;
    // Error message shown under the input (empty = no error)
    std::string      inputError;

    std::string algoName() const;

private:
    int W_ = 0, H_ = 0;
    int controlY_ = 0;   // top of control strip
    int controlH_ = 170; // taller: two rows

    Button btnPlay_, btnPrev_, btnNext_, btnRestart_;
    std::vector<Button> btnAlgos_;
    std::vector<Button> btnSizes_;
    Rectangle transportGroup_{};
    Rectangle algoGroup_{};
    Rectangle sizeGroup_{};
    Rectangle speedGroup_{};

    // Speed slider
    Rectangle sliderTrack_{};
    float     sliderPct_ = 0.25f;   // maps to 0.25x–8x
    bool      dragging_  = false;

    // Custom array input (second row)
    TextInputBox inputBox_;
    Button       btnSortCustom_;
    Rectangle    customGroup_{};

    void layoutButtons();
    void drawGroup(const Rectangle& r, const char* title);
    void drawSpeedSlider(float speed);
    UIEvent checkSlider();
    UIEvent checkCustomInput();

    // Parse comma/space-separated integers; returns false on error
    bool parseCustomArray(const std::string& s, std::vector<int>& out,
                          std::string& err);
};

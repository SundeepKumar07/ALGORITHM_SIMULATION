// ============================================================
//  main.cpp
//  Bitonic Sort Visualizer — AOA Semester Project
//  Raylib window + game loop + wires all classes together.
//
//  CONTROLS:
//    Space / Play button  → play / pause
//    Right arrow / Next   → step forward
//    Left arrow  / Prev   → step back
//    R / Restart          → go to beginning
//    Algorithm buttons    → switch algorithm (re-records steps)
//    Size buttons         → change array size  (re-records steps)
//    Speed slider         → adjust playback speed
// ============================================================

#include "raylib.h"
#include "SortStep.h"
#include "SortRecorder.h"
#include "AnimationController.h"
#include "Renderer.h"
#include "UI.h"
#include "Theme.h"

#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <string>

struct ToastState {
    std::string text;
    float timer = 0.0f;
    float duration = 0.0f;
};

static void pushToast(ToastState& toast, const std::string& text, float seconds = 1.8f) {
    toast.text = text;
    toast.timer = seconds;
    toast.duration = seconds;
}

enum class AppScreen {
    MAIN_MENU,
    VISUALIZER
};

// Returns the button rect for a given menu index — single source of truth
static Rectangle menuButtonRect(int screenW, int i) {
    return { (float)(screenW / 2 - 180), (float)(280 + i * 74), 360.f, 52.f };
}

static void drawMenuButton(const Rectangle& rect, const char* label, bool selected) {
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, rect);
    bool active = selected || hovered;

    Color bg    = active ? Theme::AccentBlueHv : Theme::AccentBlue;
    Color border= active ? Theme::AccentGold   : Fade(Theme::AccentBlue, 0.4f);
    DrawRectangleRounded(rect, 0.18f, 8, bg);
    DrawRectangleRoundedLines(rect, 0.18f, 8, border);

    int fs = 26;
    int tw = MeasureText(label, fs);
    DrawTextClean(label,
                  (int)(rect.x + (rect.width - tw) / 2),
                  (int)(rect.y + (rect.height - fs) / 2),
                  fs, WHITE);
}

static void drawMainMenu(int screenW, int screenH, int selectedIdx) {
    ClearBackground(Theme::BgLight);

    // Decorative top stripe
    DrawRectangle(0, 0, screenW, 6, Theme::AccentBlue);

    const char* title  = "BITONIC SORT VISUALIZER";
    const char* sub    = "AOA Semester Project";
    const char* help   = "Use Up / Down + Enter, or click";
    const char* footer = "Inside visualizer: [Esc] back to menu";

    int tw = MeasureText(title, 52);
    int sw = MeasureText(sub,   22);
    int hw = MeasureText(help,  18);
    int fw = MeasureText(footer,15);

    DrawTextClean(title,  (screenW - tw) / 2, 100, 52, Theme::TextPrimary);
    DrawTextClean(sub,    (screenW - sw) / 2, 166, 22, Theme::TextSecond);
    DrawTextClean(help,   (screenW - hw) / 2, 220, 18, Theme::TextMuted);

    // Thin divider
    DrawLine(screenW/2 - 160, 258, screenW/2 + 160, 258, Theme::Border);

    const char* labels[3] = {"Start Visualizer", "New Random Array", "Exit"};
    for (int i = 0; i < 3; ++i) {
        drawMenuButton(menuButtonRect(screenW, i), labels[i], i == selectedIdx);
    }

    DrawTextClean(footer, (screenW - fw) / 2, screenH - 38, 15, Theme::TextMuted);
}

// ── Generate a random shuffled array ─────────────────────────
static std::vector<int> makeArray(int n) {
    std::vector<int> arr(n);
    for (int i = 0; i < n; ++i) arr[i] = i + 1;
    // Fisher-Yates shuffle
    for (int i = n - 1; i > 0; --i) {
        int j = rand() % (i + 1);
        std::swap(arr[i], arr[j]);
    }
    return arr;
}

// ── Record steps for the chosen algorithm ────────────────────
static void recordSteps(SortRecorder& recorder,
                         AlgoChoice algo,
                         const std::vector<int>& arr) {
    switch (algo) {
        case AlgoChoice::BITONIC: recorder.recordBitonic(arr); break;
        case AlgoChoice::MERGE:   recorder.recordMerge(arr);   break;
        case AlgoChoice::QUICK:   recorder.recordQuick(arr);   break;
    }
}

// ── Main ─────────────────────────────────────────────────────
int main() {
    srand((unsigned)time(nullptr));

    const int monitor = 0;
    int SCREEN_W = std::max(1200, (int)(GetMonitorWidth(monitor) * 0.88f));
    int SCREEN_H = std::max(720, (int)(GetMonitorHeight(monitor) * 0.85f));

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_W, SCREEN_H,
               "Sorting Visualizer — Bitonic | Merge | Quick  (AOA Project)");
    SetWindowMinSize(1200, 720);
    MaximizeWindow();
    SCREEN_W = GetScreenWidth();
    SCREEN_H = GetScreenHeight();
    SetTargetFPS(60);

    // ── Initialise subsystems ─────────────────────────────────
    UI                  ui;
    Renderer            renderer;
    AnimationController anim;
    SortRecorder        recorder;

    ui.init(SCREEN_W, SCREEN_H);
    renderer.init(SCREEN_W, SCREEN_H - 170); // leave room for controls (two rows)

    // ── Initial data ─────────────────────────────────────────
    std::vector<int> currentArray = makeArray(ui.arraySize);
    ToastState toast;
    AppScreen screen = AppScreen::MAIN_MENU;
    int menuSelected = 0;
    float screenFade = 0.0f;
    recordSteps(recorder, ui.algoChoice, currentArray);
    anim.load(recorder.steps);
    pushToast(toast, "Visualizer ready");

    // ── Sort timer (wall-clock, pause-aware) ──────────────────
    float sortElapsed  = 0.0f;   // accumulated seconds while playing
    bool  sortFinished = false;  // latched when animation reaches last step

    // ── Game loop ─────────────────────────────────────────────
    while (!WindowShouldClose()) {

        float dt = GetFrameTime();
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
        if (toast.timer > 0.0f) toast.timer = std::max(0.0f, toast.timer - dt);
        if (screenFade > 0.0f)  screenFade  = std::max(0.0f, screenFade - dt * 1.2f);

        // Tick sort timer only while animation is actively playing
        if (screen == AppScreen::VISUALIZER && anim.isPlaying() && !sortFinished) {
            sortElapsed += dt;
        }
        // Latch when done
        if (screen == AppScreen::VISUALIZER && anim.isDone() && !sortFinished) {
            sortFinished = true;
        }

        if (screen == AppScreen::MAIN_MENU) {
            if (IsKeyPressed(KEY_DOWN)) menuSelected = (menuSelected + 1) % 3;
            if (IsKeyPressed(KEY_UP)) menuSelected = (menuSelected + 2) % 3;

            bool clicked[3] = {false, false, false};
            for (int i = 0; i < 3; ++i) {
                Rectangle btn = menuButtonRect(SCREEN_W, i);
                clicked[i] = CheckCollisionPointRec(GetMousePosition(), btn) &&
                             IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
                if (clicked[i]) menuSelected = i;
            }

            bool activate = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) ||
                            clicked[0] || clicked[1] || clicked[2];
            if (activate) {
                if (menuSelected == 0) {
                    screen = AppScreen::VISUALIZER;
                    screenFade = 0.42f;
                    pushToast(toast, "Visualizer started");
                } else if (menuSelected == 1) {
                    currentArray = makeArray(ui.arraySize);
                    recordSteps(recorder, ui.algoChoice, currentArray);
                    anim.load(recorder.steps);
                    screen = AppScreen::VISUALIZER;
                    screenFade = 0.42f;
                    pushToast(toast, "New random array generated");
                } else if (menuSelected == 2) {
                    break;
                }
            }
        } else {
            anim.update(dt);
            UIEvent evt = ui.handleInput();

            switch (evt) {
                case UIEvent::PLAY_PAUSE:
                    anim.togglePlay();
                    pushToast(toast, anim.isPlaying() ? "Playback started" : "Playback paused");
                    break;

                case UIEvent::NEXT:
                    anim.pause();
                    anim.nextStep();
                    pushToast(toast, "Moved to next step", 1.2f);
                    break;

                case UIEvent::PREV:
                    anim.prevStep();
                    pushToast(toast, "Moved to previous step", 1.2f);
                    break;

                case UIEvent::RESTART:
                    anim.restart();
                    sortElapsed  = 0.0f;
                    sortFinished = false;
                    pushToast(toast, "Restarted animation");
                    break;

                case UIEvent::ALGO_CHANGED:
                    recordSteps(recorder, ui.algoChoice, currentArray);
                    anim.load(recorder.steps);
                    sortElapsed  = 0.0f;
                    sortFinished = false;
                    pushToast(toast, "Algorithm changed: " + ui.algoName());
                    break;

                case UIEvent::SIZE_CHANGED:
                    currentArray = makeArray(ui.arraySize);
                    recordSteps(recorder, ui.algoChoice, currentArray);
                    anim.load(recorder.steps);
                    sortElapsed  = 0.0f;
                    sortFinished = false;
                    pushToast(toast, "Array size changed to " + std::to_string(ui.arraySize));
                    break;

                case UIEvent::SHUFFLE:
                    currentArray = makeArray(ui.arraySize);
                    recordSteps(recorder, ui.algoChoice, currentArray);
                    anim.load(recorder.steps);
                    sortElapsed  = 0.0f;
                    sortFinished = false;
                    pushToast(toast, "Array shuffled");
                    break;

                case UIEvent::SPEED_CHANGED:
                    anim.setSpeed(ui.speedValue);
                    pushToast(toast, "Speed set to " + std::to_string((int)(ui.speedValue * 100)) + "%", 1.0f);
                    break;

                case UIEvent::CUSTOM_ARRAY:
                    currentArray = ui.customArray;
                    recordSteps(recorder, ui.algoChoice, currentArray);
                    anim.load(recorder.steps);
                    sortElapsed  = 0.0f;
                    sortFinished = false;
                    pushToast(toast, "Custom array loaded — " +
                              std::to_string((int)currentArray.size()) + " elements");
                    break;

                default: break;
            }

            if (IsKeyPressed(KEY_ESCAPE)) {
                anim.pause();
                sortElapsed  = 0.0f;
                sortFinished = false;
                screen = AppScreen::MAIN_MENU;
                screenFade = 0.42f;
                pushToast(toast, "Returned to main menu");
            }
        }

        if (IsWindowResized()) {
            SCREEN_W = GetScreenWidth();
            SCREEN_H = GetScreenHeight();
            ui.init(SCREEN_W, SCREEN_H);
            renderer.init(SCREEN_W, SCREEN_H - 170);
        }

        BeginDrawing();
        if (screen == AppScreen::MAIN_MENU) {
            drawMainMenu(SCREEN_W, SCREEN_H, menuSelected);
        } else {
            renderer.draw(anim.current(),
                          ui.algoName(),
                          anim.currentIndex(),
                          anim.totalSteps(),
                          sortFinished ? sortElapsed : -1.f);

            ui.draw(anim.isPlaying(), anim.isDone(), anim.speed());

            DrawTextClean("[Space] Play/Pause   [← →] Step   [R] Restart   [Esc] Menu",
                               SCREEN_W - 490, 18, 14, Theme::TextMuted);
        }

        if (toast.timer > 0.0f && toast.duration > 0.0f) {
            float alpha = toast.timer / toast.duration;
            renderer.drawToast(toast.text, alpha);
        }
        if (screenFade > 0.0f) {
            DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, screenFade));
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
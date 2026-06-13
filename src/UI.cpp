// ============================================================
//  UI.cpp
// ============================================================
#include "UI.h"
#include "raylib.h"
#include "Theme.h"
#include <cmath>
#include <string>
#include <sstream>
#include <algorithm>

// ════════════════════════════════════════════════════════════
//  TextInputBox
// ════════════════════════════════════════════════════════════

bool TextInputBox::update(float dt) {
    // Focus on click
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        focused = CheckCollisionPointRec(GetMousePosition(), rect);
    }

    if (!focused) return false;

    cursorBlink += dt;
    if (cursorBlink > 1.2f) cursorBlink = 0.f;

    // Character input
    int ch;
    while ((ch = GetCharPressed()) != 0) {
        // Allow digits, comma, space, minus, dot
        if ((ch >= '0' && ch <= '9') || ch == ',' || ch == ' ' ||
            ch == '-' || ch == '.') {
            if (text.size() < 200)
                text += (char)ch;
        }
    }

    // Backspace
    if (IsKeyPressed(KEY_BACKSPACE) && !text.empty())
        text.pop_back();

    // Ctrl+A → select all (clear for simplicity)
    if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_A))
        text.clear();

    // Enter submits
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
        return true;

    return false;
}

void TextInputBox::draw() const {
    // Background — white when focused, light-alt otherwise
    Color bg = focused ? Theme::Surface : Theme::SurfaceAlt;
    DrawRectangleRounded(rect, 0.12f, 6, bg);
    DrawRectangleRoundedLines(rect, 0.12f, 6,
        focused ? Theme::BorderFocus : Theme::Border);

    int fs   = 15;
    int padX = 12;
    int textY = (int)(rect.y + (rect.height - fs) / 2);

    if (text.empty() && !focused) {
        DrawTextClean(placeholder.c_str(), (int)rect.x + padX, textY, fs,
                      Theme::TextMuted);
    } else {
        std::string display = text;
        int maxW = (int)rect.width - padX * 2 - 10;
        while (display.size() > 1 &&
               MeasureText(display.c_str(), fs) > maxW)
            display = display.substr(1);

        DrawTextClean(display.c_str(), (int)rect.x + padX, textY, fs,
                      Theme::TextPrimary);

        // Blinking cursor
        if (focused && (int)(cursorBlink * 2) % 2 == 0) {
            int cx = (int)rect.x + padX + MeasureText(display.c_str(), fs) + 2;
            DrawLine(cx, textY, cx, textY + fs, Theme::AccentBlue);
        }
    }
}

// ════════════════════════════════════════════════════════════
//  Button
// ════════════════════════════════════════════════════════════

bool Button::draw() const {
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, rect) && enabled;
    bool clicked = hovered && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);

    Color bg = hovered ? hoverColor : bgColor;
    if (!enabled) bg = Fade(bgColor, 0.45f);

    DrawRectangleRounded(rect, 0.25f, 8, bg);
    // Subtle border
    DrawRectangleRoundedLines(rect, 0.25f, 8,
        hovered ? Fade(textColor, 0.5f) : Fade({0,0,0,255}, 0.10f));

    int fs = 15;
    int tw = MeasureText(label.c_str(), fs);
    Color tc = enabled ? textColor : Fade(textColor, 0.45f);
    DrawTextClean(label.c_str(),
                  (int)(rect.x + (rect.width  - tw) / 2),
                  (int)(rect.y + (rect.height - fs) / 2),
                  fs, tc);
    return clicked;
}

// ════════════════════════════════════════════════════════════
//  Layout
// ════════════════════════════════════════════════════════════

void UI::init(int w, int h) {
    W_ = w; H_ = h;
    controlY_ = h - controlH_;
    speedValue = 1.0f;
    sliderPct_ = (std::log2(1.0f) - std::log2(0.25f))
               / (std::log2(8.0f) - std::log2(0.25f));
    layoutButtons();
}

static Button makeBtn(float x, float y, float w, float h,
                       const std::string& lbl,
                       Color bg, Color hover,
                       Color tc = RAYWHITE) {
    Button b;
    b.rect       = { x, y, w, h };
    b.label      = lbl;
    b.bgColor    = bg;
    b.hoverColor = hover;
    b.textColor  = tc;
    return b;
}

void UI::layoutButtons() {
    const float topPad = 24.0f;
    float y    = (float)controlY_ + topPad;
    float bh   = 38.0f;
    float groupY = (float)controlY_ + 8.0f;
    float groupH = 58.0f;   // first row group height

    // ── Transport ─────────────────────────────────────────────
    float tx = 16.0f;
    btnPrev_    = makeBtn(tx,       y, 72, bh, "|< Prev",
                          {220,222,232,255},{200,205,220,255}, Theme::TextPrimary);
    btnPlay_    = makeBtn(tx + 80,  y, 92, bh, "Play",
                          Theme::AccentGreen, Theme::AccentGreenHv, WHITE);
    btnNext_    = makeBtn(tx + 180, y, 72, bh, "Next >|",
                          {220,222,232,255},{200,205,220,255}, Theme::TextPrimary);
    btnRestart_ = makeBtn(tx + 260, y, 88, bh, "Restart",
                          Theme::AccentRed, Theme::AccentRedHv, WHITE);
    transportGroup_ = {tx - 8, groupY, 360, groupH};

    // ── Algorithm selector ────────────────────────────────────
    static const char* algos[] = { "Bitonic", "Merge", "Quick" };
    static const Color algoBg[]    = {{230,235,255,255},{230,235,255,255},{230,235,255,255}};
    static const Color algoHover[] = {{200,210,255,255},{200,210,255,255},{200,210,255,255}};
    btnAlgos_.clear();
    float ax = 390.0f;
    for (int i = 0; i < 3; ++i) {
        btnAlgos_.push_back(makeBtn(ax, y, 96, bh, algos[i],
                                    algoBg[i], algoHover[i], Theme::AccentBlue));
        ax += 102;
    }
    algoGroup_ = {380, groupY, 320, groupH};

    // ── Size selector ─────────────────────────────────────────
    static const char* sizes[] = { "8", "16", "32", "64" };
    Color szBg    = {220,222,232,255};
    Color szHover = {200,205,220,255};
    btnSizes_.clear();
    float sx = 718.0f;
    for (int i = 0; i < 4; ++i) {
        btnSizes_.push_back(makeBtn(sx, y, 48, bh, sizes[i], szBg, szHover,
                                    Theme::TextPrimary));
        sx += 54;
    }
    sizeGroup_ = {708, groupY, 230, groupH};

    // ── Speed slider track ────────────────────────────────────
    sliderTrack_ = { (float)(W_ - 238), y + 9, 160, 20 };
    speedGroup_ = { (float)(W_ - 254), groupY, 246, groupH };

    // ── Custom array row (second row) ─────────────────────────
    float row2Y    = (float)controlY_ + 76.0f;   // below first row
    float row2GroupY = (float)controlY_ + 68.0f;
    float row2GroupH = (float)controlH_ - 72.0f;

    // Text input: stretches from left to near the button
    float inputX = 16.0f;
    float inputW = (float)W_ - 16.0f - 160.0f - 16.0f - 16.0f; // leave room for button
    inputBox_.rect        = { inputX, row2Y, inputW, 36.0f };
    inputBox_.placeholder = "Enter custom array: e.g.  5, 3, 8, 1, 9, 2   (up to 64 values, then press Enter or click Sort)";
    inputBox_.focused     = false;

    // "Sort Custom" button
    float btnX = inputX + inputW + 16.0f;
    btnSortCustom_ = makeBtn(btnX, row2Y, 144.0f, 36.0f, "Sort Custom",
                             Theme::AccentGreen, Theme::AccentGreenHv, WHITE);

    customGroup_ = { inputX - 8, row2GroupY,
                     (float)W_ - inputX + 8 - 8, row2GroupH };
}

std::string UI::algoName() const {
    switch (algoChoice) {
        case AlgoChoice::BITONIC: return "Bitonic Sort";
        case AlgoChoice::MERGE:   return "Merge Sort";
        case AlgoChoice::QUICK:   return "Quick Sort";
    }
    return "Unknown";
}

// ════════════════════════════════════════════════════════════
//  Parse helper
// ════════════════════════════════════════════════════════════

bool UI::parseCustomArray(const std::string& s,
                           std::vector<int>& out,
                           std::string& err) {
    out.clear();
    if (s.empty()) { err = "Input is empty."; return false; }

    // Replace commas with spaces, then tokenise
    std::string clean = s;
    for (char& c : clean) if (c == ',') c = ' ';

    std::istringstream ss(clean);
    std::string token;
    while (ss >> token) {
        // Validate token is an integer
        bool neg = (token[0] == '-');
        std::string digits = neg ? token.substr(1) : token;
        if (digits.empty() ||
            !std::all_of(digits.begin(), digits.end(), ::isdigit)) {
            err = "\"" + token + "\" is not a valid integer.";
            return false;
        }
        try {
            int v = std::stoi(token);
            out.push_back(v);
        } catch (...) {
            err = "Value \"" + token + "\" is out of range.";
            return false;
        }
    }

    if (out.empty()) { err = "No numbers found."; return false; }
    if (out.size() < 2) { err = "Need at least 2 values."; return false; }
    if (out.size() > 64) { err = "Max 64 values allowed."; return false; }

    err.clear();
    return true;
}

// ════════════════════════════════════════════════════════════
//  Input handling
// ════════════════════════════════════════════════════════════

UIEvent UI::handleInput() {
    // Transport
    if (btnPlay_.draw())    return UIEvent::PLAY_PAUSE;
    if (btnPrev_.draw())    return UIEvent::PREV;
    if (btnNext_.draw())    return UIEvent::NEXT;
    if (btnRestart_.draw()) return UIEvent::RESTART;

    // Algorithm
    for (int i = 0; i < (int)btnAlgos_.size(); ++i) {
        if (btnAlgos_[i].draw()) {
            algoChoice = (AlgoChoice)i;
            return UIEvent::ALGO_CHANGED;
        }
    }

    // Size
    static const int sizeMap[] = { 8, 16, 32, 64 };
    for (int i = 0; i < (int)btnSizes_.size(); ++i) {
        if (btnSizes_[i].draw()) {
            arraySize = sizeMap[i];
            return UIEvent::SIZE_CHANGED;
        }
    }

    // Speed slider
    UIEvent sliderEvt = checkSlider();
    if (sliderEvt != UIEvent::NONE) return sliderEvt;

    // Custom array row
    return checkCustomInput();
}

UIEvent UI::checkCustomInput() {
    float dt = GetFrameTime();
    bool enterPressed = inputBox_.update(dt);

    // "Sort Custom" button click OR Enter inside the box
    bool submit = btnSortCustom_.draw() || enterPressed;

    if (submit) {
        std::string err;
        std::vector<int> parsed;
        if (parseCustomArray(inputBox_.text, parsed, err)) {
            customArray = parsed;
            inputError.clear();
            // Update arraySize to reflect actual count
            arraySize = (int)parsed.size();
            return UIEvent::CUSTOM_ARRAY;
        } else {
            inputError = err;
        }
    }

    return UIEvent::NONE;
}

UIEvent UI::checkSlider() {
    Vector2 mouse = GetMousePosition();
    bool overSlider = CheckCollisionPointRec(mouse, sliderTrack_);

    if ((overSlider && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) || dragging_) {
        dragging_ = IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        float pct = (mouse.x - sliderTrack_.x) / sliderTrack_.width;
        pct = std::max(0.f, std::min(1.f, pct));
        sliderPct_ = pct;
        float logMin = std::log2(0.25f);
        float logMax = std::log2(8.0f);
        speedValue = std::pow(2.f, logMin + pct * (logMax - logMin));
        return UIEvent::SPEED_CHANGED;
    }

    // Keyboard shortcuts (only when text box is NOT focused)
    if (!inputBox_.focused) {
        if (IsKeyPressed(KEY_SPACE))  return UIEvent::PLAY_PAUSE;
        if (IsKeyPressed(KEY_RIGHT))  return UIEvent::NEXT;
        if (IsKeyPressed(KEY_LEFT))   return UIEvent::PREV;
        if (IsKeyPressed(KEY_R))      return UIEvent::RESTART;
    }

    return UIEvent::NONE;
}

// ════════════════════════════════════════════════════════════
//  Drawing
// ════════════════════════════════════════════════════════════

void UI::drawGroup(const Rectangle& r, const char* title) {
    DrawRectangleRounded(r, 0.14f, 8, Theme::Surface);
    DrawRectangleRoundedLines(r, 0.14f, 8, Theme::Border);
    DrawTextClean(title, (int)r.x + 10, (int)r.y + 6, 12,
                  Theme::TextMuted);
}

void UI::draw(bool isPlaying, bool isDone, float speed) {
    // Control strip background
    DrawRectangle(0, controlY_, W_, H_ - controlY_, Theme::ControlBg);
    DrawLine(0, controlY_, W_, controlY_, Theme::Border);

    drawGroup(transportGroup_, "TRANSPORT");
    drawGroup(algoGroup_, "ALGORITHM");
    drawGroup(sizeGroup_, "SIZE");
    drawGroup(speedGroup_, "SPEED");

    // Update play button label/color
    btnPlay_.label      = isPlaying ? "Pause" : (isDone ? "Done" : "Play");
    btnPlay_.bgColor    = isPlaying ? Theme::AccentRed    : Theme::AccentGreen;
    btnPlay_.hoverColor = isPlaying ? Theme::AccentRedHv  : Theme::AccentGreenHv;
    btnPlay_.textColor  = WHITE;
    btnPlay_.enabled    = !isDone || isPlaying;

    // Highlight selected algo button — filled blue
    for (int i = 0; i < (int)btnAlgos_.size(); ++i) {
        if ((int)algoChoice == i) {
            Button b = btnAlgos_[i];
            b.bgColor    = Theme::AccentBlue;
            b.hoverColor = Theme::AccentBlueHv;
            b.textColor  = WHITE;
            b.draw();
        } else {
            btnAlgos_[i].draw();
        }
    }

    // Highlight selected size button — filled blue
    static const int sizeMap[] = { 8, 16, 32, 64 };
    for (int i = 0; i < (int)btnSizes_.size(); ++i) {
        if (sizeMap[i] == arraySize) {
            Button b = btnSizes_[i];
            b.bgColor    = Theme::AccentBlue;
            b.hoverColor = Theme::AccentBlueHv;
            b.textColor  = WHITE;
            b.draw();
        } else {
            btnSizes_[i].draw();
        }
    }

    drawSpeedSlider(speed);

    // ── Custom array row ──────────────────────────────────────
    DrawLine(0, controlY_ + 66, W_, controlY_ + 66, Theme::Border);

    DrawTextClean("CUSTOM ARRAY INPUT",
                  (int)inputBox_.rect.x,
                  controlY_ + 69, 12, Theme::TextMuted);

    inputBox_.draw();
    btnSortCustom_.draw();

    // Error message
    if (!inputError.empty()) {
        DrawTextClean(("⚠  " + inputError).c_str(),
                      (int)inputBox_.rect.x,
                      (int)(inputBox_.rect.y + inputBox_.rect.height + 4),
                      13, Theme::AccentRed);
    } else if (inputBox_.focused) {
        DrawTextClean("Tip: separate values with commas or spaces. Max 64 values.",
                      (int)inputBox_.rect.x,
                      (int)(inputBox_.rect.y + inputBox_.rect.height + 4),
                      13, Theme::TextMuted);
    }
}

void UI::drawSpeedSlider(float speed) {
    // Track background
    DrawRectangleRounded(sliderTrack_, 0.5f, 4, Theme::SurfaceAlt);
    DrawRectangleRoundedLines(sliderTrack_, 0.5f, 4, Theme::Border);

    // Fill
    if (sliderPct_ > 0.f) {
        DrawRectangleRounded(
            {sliderTrack_.x, sliderTrack_.y,
             sliderTrack_.width * sliderPct_, sliderTrack_.height},
            0.5f, 4, Theme::AccentBlue);
    }

    // Thumb
    int tx = (int)(sliderTrack_.x + sliderTrack_.width * sliderPct_);
    int ty = (int)(sliderTrack_.y + sliderTrack_.height / 2);
    DrawCircle(tx, ty, 10, WHITE);
    DrawCircle(tx, ty,  7, Theme::AccentBlue);
    DrawCircleLines(tx, ty, 10, Theme::Border);

    // Value label
    char buf[16];
    snprintf(buf, sizeof(buf), "%.2fx", speed);
    DrawTextClean(buf,
                  (int)(sliderTrack_.x + sliderTrack_.width + 10),
                  (int)(sliderTrack_.y + 1), 15, Theme::TextPrimary);
}

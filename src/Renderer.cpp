// ============================================================
//  Renderer.cpp  —  Light-theme visualiser
// ============================================================
#include "Renderer.h"
#include "raylib.h"
#include "Theme.h"
#include <string>
#include <algorithm>
#include <sstream>

// ── Layout constants ──────────────────────────────────────────
static const int TOP_BAR_H  = 58;   // header bar
static const int LEGEND_H   = 44;   // legend strip below header
static const int PANEL_H    = 130;  // bottom info panel
static const int PROG_H     = 12;   // progress bar
static const int PAD        = 20;   // general padding

void Renderer::init(int w, int h) {
    W_ = w; H_ = h;
    barTop_    = TOP_BAR_H + LEGEND_H + 6;
    panelTop_  = H_ - PANEL_H - PROG_H - 6;
    barBottom_ = panelTop_ - 6;
}

// ── Bar colours — vivid, readable on white ────────────────────
Color Renderer::stateColor(BarState s) const {
    switch (s) {
        case BarState::NORMAL:      return {  80, 130, 220, 255}; // blue
        case BarState::COMPARING:   return { 240, 180,   0, 255}; // amber
        case BarState::SWAPPED:     return { 220,  55,  55, 255}; // red
        case BarState::SORTED:      return {  34, 170,  90, 255}; // green
        case BarState::PIVOT:       return { 240, 110,  20, 255}; // orange
        case BarState::MERGE_LEFT:  return {  20, 180, 200, 255}; // teal
        case BarState::MERGE_RIGHT: return { 160,  70, 210, 255}; // violet
        default:                    return {180, 185, 200, 255};
    }
}

// Lighter tint for bar gradient top
static Color tintTop(Color c) {
    return { (unsigned char)std::min(255, c.r + 55),
             (unsigned char)std::min(255, c.g + 55),
             (unsigned char)std::min(255, c.b + 55),
             255 };
}

// ── Bars ──────────────────────────────────────────────────────
void Renderer::drawBars(const SortStep& step) {
    if (step.array.empty()) return;

    int n     = (int)step.array.size();
    int areaW = W_ - PAD * 2;
    int areaH = barBottom_ - barTop_;

    int maxVal = *std::max_element(step.array.begin(), step.array.end());
    if (maxVal == 0) maxVal = 1;

    float barW = (float)areaW / n;

    for (int i = 0; i < n; ++i) {
        if (step.array[i] == 0) continue;   // skip bitonic padding

        float ratio = (float)step.array[i] / maxVal;
        int   barH  = std::max(4, (int)(ratio * (areaH - 6)));
        int   x     = PAD + (int)(i * barW);
        int   y     = barBottom_ - barH;
        int   w     = std::max(2, (int)barW - 2);

        Color col  = stateColor(step.states[i]);
        Color top  = tintTop(col);

        // Drop shadow
        DrawRectangle(x + 2, y + 3, w, barH, Fade({100,110,140,255}, 0.18f));

        // Bar body — simple two-tone vertical gradient via two rects
        int half = barH / 2;
        DrawRectangle(x, y,        w, half,        top);
        DrawRectangle(x, y + half, w, barH - half, col);

        // Rounded top cap (3 px)
        DrawRectangle(x, y, w, 3, Fade(WHITE, 0.45f));

        // Thin border
        DrawRectangleLines(x, y, w, barH, Fade({0,0,0,255}, 0.08f));

        // Value label
        if (barW >= 20 && step.array[i] > 0) {
            std::string val = std::to_string(step.array[i]);
            int fs = (barW >= 32) ? 16 : (barW >= 22) ? 13 : 11;
            int tw = MeasureText(val.c_str(), fs);
            int tx = x + (w - tw) / 2;
            // Label above bar if there's room, else inside
            if (barH > fs + 8) {
                DrawTextClean(val.c_str(), tx, y + 4, fs,
                              Fade(WHITE, 0.92f));
            } else {
                DrawTextClean(val.c_str(), tx, y - fs - 3, fs,
                              Theme::TextPrimary);
            }
        }
    }
}

// ── Legend strip ──────────────────────────────────────────────
void Renderer::drawLegend() {
    struct Entry { BarState s; const char* label; };
    static const Entry entries[] = {
        { BarState::NORMAL,      "Unsorted"  },
        { BarState::COMPARING,   "Comparing" },
        { BarState::SWAPPED,     "Swapped"   },
        { BarState::SORTED,      "Sorted"    },
        { BarState::PIVOT,       "Pivot"     },
        { BarState::MERGE_LEFT,  "Left"      },
        { BarState::MERGE_RIGHT, "Right"     },
    };

    // Legend background strip
    DrawRectangle(0, TOP_BAR_H, W_, LEGEND_H, Theme::SurfaceAlt);
    DrawLine(0, TOP_BAR_H,          W_, TOP_BAR_H,          Theme::Border);
    DrawLine(0, TOP_BAR_H + LEGEND_H, W_, TOP_BAR_H + LEGEND_H, Theme::Border);

    int fs  = 14;
    int dot = 13;
    int y   = TOP_BAR_H + (LEGEND_H - fs) / 2;
    int x   = PAD;

    for (auto& e : entries) {
        Color c = stateColor(e.s);

        // Pill badge
        int lw = MeasureText(e.label, fs);
        int pw = lw + dot + 10 + 8;   // dot + gap + text + padding
        Rectangle pill = {(float)x, (float)(y - 3), (float)pw, (float)(fs + 6)};
        DrawRectangleRounded(pill, 0.5f, 8, Fade(c, 0.15f));
        DrawRectangleRoundedLines(pill, 0.5f, 8, Fade(c, 0.55f));

        // Colour dot
        DrawCircle(x + 6 + dot/2, y + fs/2, dot/2.0f, c);

        // Label
        DrawTextClean(e.label, x + 6 + dot + 6, y, fs, Theme::TextPrimary);

        x += pw + 10;
    }
}

// ── Progress bar ──────────────────────────────────────────────
void Renderer::drawProgress(int curIdx, int total) {
    int y = panelTop_ - PROG_H - 4;

    // Track
    DrawRectangleRounded({0, (float)y, (float)W_, (float)PROG_H},
                         0.5f, 4, Theme::SurfaceAlt);
    DrawRectangleRoundedLines({0, (float)y, (float)W_, (float)PROG_H},
                              0.5f, 4, Theme::Border);

    if (total > 1) {
        float pct = (float)curIdx / (total - 1);
        int   fw  = std::max(PROG_H, (int)(W_ * pct));
        DrawRectangleRounded({0, (float)y, (float)fw, (float)PROG_H},
                             0.5f, 4, Theme::AccentBlue);
    }
}

// ── Bottom info panel ─────────────────────────────────────────
void Renderer::drawPanel(const SortStep& step,
                          const std::string& algoName,
                          int curIdx, int total) {
    // Panel card
    DrawRectangle(0, panelTop_, W_, PANEL_H + PROG_H + 6, Theme::Surface);
    DrawLine(0, panelTop_, W_, panelTop_, Theme::Border);

    int y = panelTop_ + 12;

    // Status message
    std::string msg = step.message;
    if ((int)msg.size() > 100) msg = msg.substr(0, 100) + "...";
    DrawTextClean(msg.c_str(), PAD, y, 17, Theme::TextPrimary);
    y += 28;

    // ── Stat tiles ────────────────────────────────────────────
    struct StatTile {
        std::string key;
        std::string val;
        Color       accent;
    };
    StatTile tiles[5] = {
        {"Algorithm", algoName,                                          Theme::AccentBlue  },
        {"Step",      std::to_string(curIdx+1)+" / "+std::to_string(total), {100,110,140,255}},
        {"Phase",     std::to_string(step.phase)+" / "+std::to_string(step.totalPhases), Theme::AccentOrange},
        {"Compares",  std::to_string(step.comparisons),                  Theme::AccentGold  },
        {"Swaps",     std::to_string(step.swaps),                        Theme::AccentRed   },
    };

    int gap   = 12;
    int tileH = 46;
    int tileW = (W_ - PAD * 2 - gap * 4) / 5;
    int tx    = PAD;

    for (const auto& t : tiles) {
        Rectangle r = {(float)tx, (float)y, (float)tileW, (float)tileH};

        // Card
        DrawRectangleRounded(r, 0.18f, 8, Theme::SurfaceAlt);
        DrawRectangleRoundedLines(r, 0.18f, 8, Theme::Border);

        // Left accent stripe
        DrawRectangleRounded({r.x, r.y, 4, r.height}, 0.5f, 4, t.accent);

        // Key label (small, muted)
        DrawTextClean(t.key.c_str(), tx + 12, (int)r.y + 6, 12, Theme::TextMuted);
        // Value (larger, bold-ish)
        DrawTextClean(t.val.c_str(), tx + 12, (int)r.y + 22, 16, Theme::TextPrimary);

        tx += tileW + gap;
    }

    // Bitonic parallel note
    if (algoName == "Bitonic Sort") {
        int ny = y + tileH + 8;
        DrawTextClean(
            "Bitonic: all compare-swap pairs in one phase are INDEPENDENT — parallel on real hardware.",
            PAD, ny, 14, Theme::TextSecond);
    }
}

// ── Completion toast (bottom-right corner, no overlay) ────────
void Renderer::drawCompletionModal(const SortStep& step, int curIdx, int total,
                                   float elapsedSeconds) {
    if (total <= 0 || curIdx != total - 1) return;

    // Card dimensions — taller now to fit time row
    int mw = 310, mh = 138;
    int mx = W_ - mw - 16;
    int my = panelTop_ - mh - 12;
    Rectangle panel = {(float)mx, (float)my, (float)mw, (float)mh};

    // Drop shadow
    DrawRectangleRounded({panel.x + 3, panel.y + 3, panel.width, panel.height},
                         0.14f, 8, Fade({160, 165, 185, 255}, 0.28f));

    // Card body
    DrawRectangleRounded(panel, 0.14f, 8, Theme::Surface);
    DrawRectangleRoundedLines(panel, 0.14f, 8, Theme::AccentGreen);

    // Green top stripe
    DrawRectangleRounded({panel.x, panel.y, panel.width, 5}, 0.5f, 4, Theme::AccentGreen);

    // Title
    const char* title = "Sorting Complete!";
    int tw = MeasureText(title, 18);
    DrawTextClean(title, mx + (mw - tw) / 2, my + 12, 18, Theme::AccentGreen);

    // Divider
    DrawLine(mx + 12, my + 36, mx + mw - 12, my + 36, Theme::Border);

    // ── Stats ─────────────────────────────────────────────────
    int row = my + 44;
    int col1 = mx + 16;
    int col2 = mx + mw / 2 + 4;

    // Comparisons
    DrawTextClean("Comparisons", col1, row, 12, Theme::TextMuted);
    DrawTextClean(std::to_string(step.comparisons).c_str(),
                  col1, row + 15, 17, Theme::TextPrimary);

    // Swaps
    DrawTextClean("Swaps", col2, row, 12, Theme::TextMuted);
    DrawTextClean(std::to_string(step.swaps).c_str(),
                  col2, row + 15, 17, Theme::TextPrimary);

    // Time row
    int row2 = row + 42;
    DrawLine(mx + 12, row2 - 4, mx + mw - 12, row2 - 4, Theme::Border);

    DrawTextClean("Time", col1, row2, 12, Theme::TextMuted);
    // Format: show ms if under 1 s, else show seconds with 3 dp
    std::string timeStr;
    if (elapsedSeconds < 0.f) {
        timeStr = "—";
    } else if (elapsedSeconds < 1.0f) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.1f ms", elapsedSeconds * 1000.f);
        timeStr = buf;
    } else {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.3f s", elapsedSeconds);
        timeStr = buf;
    }
    DrawTextClean(timeStr.c_str(), col1, row2 + 15, 17, Theme::AccentBlue);

    // Hint
    DrawTextClean("[R] restart  [Esc] menu",
                  mx + 16, my + mh - 18, 12, Theme::TextMuted);
}

// ── Header bar ────────────────────────────────────────────────
static void drawHeader(int w, const std::string& algoName) {
    // White card
    DrawRectangle(0, 0, w, TOP_BAR_H, Theme::Surface);
    DrawLine(0, TOP_BAR_H, w, TOP_BAR_H, Theme::Border);

    // Left accent stripe
    DrawRectangle(0, 0, 5, TOP_BAR_H, Theme::AccentBlue);

    // Title
    std::string title = "Sorting Visualizer";
    DrawTextClean(title.c_str(), 18, (TOP_BAR_H - 26) / 2, 26, Theme::TextPrimary);

    // Algorithm badge
    const char* algo = algoName.c_str();
    int aw = MeasureText(algo, 18);
    int bx = 18 + MeasureText(title.c_str(), 26) + 20;
    int by = (TOP_BAR_H - 28) / 2;
    Rectangle badge = {(float)bx - 8, (float)by, (float)(aw + 20), 28};
    DrawRectangleRounded(badge, 0.4f, 8, Fade(Theme::AccentBlue, 0.12f));
    DrawRectangleRoundedLines(badge, 0.4f, 8, Fade(Theme::AccentBlue, 0.5f));
    DrawTextClean(algo, bx + 2, by + 5, 18, Theme::AccentBlue);
}

// ── Public: draw full frame ───────────────────────────────────
void Renderer::draw(const SortStep& step,
                    const std::string& algoName,
                    int currentIdx, int totalSteps,
                    float elapsedSeconds) {
    ClearBackground(Theme::BgLight);

    drawHeader(W_, algoName);
    drawLegend();

    // Bar area card
    DrawRectangle(PAD, barTop_, W_ - PAD*2, barBottom_ - barTop_, Theme::Surface);
    DrawRectangleLines(PAD, barTop_, W_ - PAD*2, barBottom_ - barTop_, Theme::Border);

    // Subtle horizontal grid lines
    int areaH = barBottom_ - barTop_;
    for (int g = 1; g <= 4; ++g) {
        int gy = barTop_ + areaH * g / 4;
        DrawLine(PAD, gy, W_ - PAD, gy, Fade(Theme::Border, 0.6f));
    }

    drawBars(step);
    drawProgress(currentIdx, totalSteps);
    drawPanel(step, algoName, currentIdx, totalSteps);
    drawCompletionModal(step, currentIdx, totalSteps, elapsedSeconds);
}

// ── Toast ─────────────────────────────────────────────────────
void Renderer::drawToast(const std::string& text, float alpha01) {
    if (text.empty() || alpha01 <= 0.f) return;
    float a = std::max(0.f, std::min(1.f, alpha01));

    int fs   = 18;
    int padX = 22, padY = 11;
    int tw   = MeasureText(text.c_str(), fs);
    int w    = tw + padX * 2;
    int h    = fs  + padY * 2;
    int x    = (W_ - w) / 2;
    int y    = TOP_BAR_H + LEGEND_H + 10;

    // Shadow
    DrawRectangleRounded({(float)(x+3), (float)(y+3), (float)w, (float)h},
                         0.35f, 8, Fade({100,110,140,255}, 0.22f * a));
    // Body
    DrawRectangleRounded({(float)x, (float)y, (float)w, (float)h},
                         0.35f, 8, Fade(Theme::AccentBlue, 0.93f * a));
    DrawRectangleRoundedLines({(float)x, (float)y, (float)w, (float)h},
                              0.35f, 8, Fade(WHITE, 0.4f * a));
    DrawTextClean(text.c_str(), x + padX, y + padY, fs, Fade(WHITE, a));
}

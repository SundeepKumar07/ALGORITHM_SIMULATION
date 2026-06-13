#pragma once
#include "raylib.h"

namespace Theme {
// ── Background & surfaces ─────────────────────────────────────
static constexpr Color BgLight      = {245, 246, 250, 255};  // main background (off-white)
static constexpr Color Surface      = {255, 255, 255, 255};  // card / panel white
static constexpr Color SurfaceAlt   = {237, 239, 247, 255};  // slightly tinted surface
static constexpr Color ControlBg    = {228, 230, 240, 255};  // control strip background

// ── Text ──────────────────────────────────────────────────────
static constexpr Color TextPrimary  = { 22,  26,  48, 255};  // near-black
static constexpr Color TextSecond   = { 80,  90, 120, 255};  // muted label
static constexpr Color TextMuted    = {140, 150, 175, 255};  // placeholder / hint

// ── Accents ───────────────────────────────────────────────────
static constexpr Color AccentBlue   = { 67, 120, 230, 255};  // primary action
static constexpr Color AccentBlueHv = { 45,  95, 200, 255};
static constexpr Color AccentGreen  = { 34, 170,  90, 255};
static constexpr Color AccentGreenHv= { 22, 140,  70, 255};
static constexpr Color AccentRed    = {220,  55,  55, 255};
static constexpr Color AccentRedHv  = {190,  35,  35, 255};
static constexpr Color AccentOrange = {240, 130,  20, 255};
static constexpr Color AccentGold   = {210, 160,   0, 255};  // highlight / selected

// ── Borders ───────────────────────────────────────────────────
static constexpr Color Border       = {200, 205, 220, 255};
static constexpr Color BorderFocus  = { 67, 120, 230, 255};

// ── Legacy aliases (keep UI.cpp compiling) ────────────────────
static constexpr Color BgDark       = BgLight;      // redirected
static constexpr Color PanelDark    = Surface;
static constexpr Color HeaderDark   = ControlBg;
static constexpr Color BorderSoft   = Border;
static constexpr Color AccentRedHover    = AccentRedHv;
static constexpr Color AccentGreenHover  = AccentGreenHv;
}  // namespace Theme

// ── Text helpers ──────────────────────────────────────────────
// Light-theme shadow is a very faint cool-gray, not black
inline void DrawTextWithShadow(const char* text, int x, int y, int fontSize,
                               Color fg,
                               Color shadow = {180, 185, 200, 255}) {
    DrawText(text, x + 1, y + 1, fontSize, Fade(shadow, 0.55f));
    DrawText(text, x,     y,     fontSize, fg);
}

// No-shadow variant for clean light surfaces
inline void DrawTextClean(const char* text, int x, int y, int fontSize, Color fg) {
    DrawText(text, x, y, fontSize, fg);
}

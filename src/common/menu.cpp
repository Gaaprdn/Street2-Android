// the settings: their rows (app::rows, which the game's options menu shows, src/game/options_menu.cpp) and the panel on F10
#include <fstream>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_internal.h>  // ClearActiveID, the drag scroll's

#include "app/app.h"
#include "audio/output.h"
#include "common/aspect.h"
#include "common/frame_beat.h"
#include "common/keys.h"
#include "common/menu.h"
#include "common/version.h"
#include "common/mouse_keyboard.h"
#include "common/music.h"
#include "common/options.h"
#include "common/pad_binds.h"
#include "common/translations.h"
#include "core/diag.h"
#include "core/log.h"

namespace ui {
ImFont* PlainFont();  // native/ui.cpp: ImGui's own font, null before the game's font is applied
ImFont* BoldFont();   // native/ui.cpp: the settings panel's face
ImFont* PerfFont(int which);  // native/ui.cpp: the FPS overlay's faces (0 Inter Bold, 1 Inter ExtraBold, 2 Inter Medium, 3 Poppins Medium, 4 Comic Relief Bold)
}  // namespace ui

// native/touch.cpp: the touch controls' layout
namespace touch {
uint32_t ControlsOpacity();
void StepOpacity(int step);
uint32_t ControlsSize();
void StepSize(int step);
std::string AdjustName();
void StepAdjust(int step);
uint32_t AdjustSize();
void StepAdjustSize(int step);
uint32_t AdjustPosition(bool y);
void StepAdjustPosition(bool y, int step);
uint32_t AdjustOpacity();
void StepAdjustOpacity(int step);
bool AdjustShown();
void StepAdjustShown();
bool ControlThemeShown();
const char* ControlThemeName();
void StepControlTheme(int step);
bool ControlThemeCustom();
const char* StickModeName();
void StepStickMode(int step);
const char* MatchLookName();
void StepMatchLook(int step);
const char* SceneButtonsName();
void StepSceneButtons(int step);
void EditLayout();
bool DrawArtImage(ImDrawList* dl, const char* name, ImVec2 a, ImVec2 b);
bool DrawArtPart(ImDrawList* dl, const char* name, ImVec2 a, ImVec2 b, ImVec2 f0, ImVec2 f1, ImU32 tint);
}  // namespace touch

// native/update.cpp: the activity asks GitHub for a newer release and says what it found
namespace host {
void CheckForUpdates();
void PickThemeAttack();  // 0.2.7: THEME CUSTOM, a .jpg/.png each from the gallery
void PickThemeDefend();
void PickThemeDpad();  // 0.2.7
void DownloadThemeExample();
void ReportBug();  // devbug40: logs + settings + device into a zip, shared by the player
// native/stats.cpp: the performance overlay's numbers, percent and degrees, -1 where the device does not tell
void SamplePerf();
float CpuLoad();
float GpuLoad();
float CpuTemp();
float GpuTemp();
float BatteryTemp();
const char* DeviceName();  // the phone's name, "Google Pixel 7"
}  // namespace host

namespace app {

Settings DefaultSettings();  // native/main.cpp: a phone's first run, unlimited frame rate and vsync off

namespace {

std::atomic<bool> g_open{false};

// 0.6.48 (the player's picture): a street-court board; dark rows, red arrows, yellow tabs, a paper strip for headings
constexpr ImVec4 kPanelBg{0, 0, 0, 0};  // the picture is the pane
constexpr ImVec4 kBorder{0, 0, 0, 0};
constexpr ImVec4 kText{1.0f, 1.0f, 1.0f, 0.96f};
constexpr ImVec4 kHighlight{1.0f, 1.0f, 1.0f, 0.08f};
constexpr ImVec4 kHeading{1.0f, 1.0f, 1.0f, 0.96f};
constexpr ImVec4 kDim{0.87f, 0.80f, 0.64f, 0.95f};
constexpr ImVec4 kTab{0.80f, 0.64f, 0.22f, 1.0f};
constexpr ImVec4 kTabHovered{0.90f, 0.74f, 0.30f, 1.0f};
constexpr ImVec4 kButton{0.33f, 0.33f, 0.31f, 0.95f};
constexpr ImVec4 kButtonHovered{0.45f, 0.45f, 0.42f, 1.0f};
constexpr ImVec4 kLine{0, 0, 0, 0};
constexpr ImVec4 kRed{0.89f, 0.23f, 0.29f, 1.0f};  // the open tab, the arrows, Defaults
constexpr ImVec4 kRedHot{0.95f, 0.32f, 0.38f, 1.0f};
constexpr ImVec4 kScrollGrab{0.55f, 0.55f, 0.60f, 0.85f};
constexpr ImVec4 kScrollTrack{0.5f, 0.5f, 0.55f, 0.15f};
constexpr std::pair<ImGuiCol, ImVec4> kPanelColors[] = {
    {ImGuiCol_WindowBg, kPanelBg}, {ImGuiCol_Border, kBorder}, {ImGuiCol_Text, kText},
    {ImGuiCol_Header, kHighlight}, {ImGuiCol_HeaderHovered, kHighlight}, {ImGuiCol_HeaderActive, kHighlight},
    {ImGuiCol_Button, kButton}, {ImGuiCol_ButtonHovered, kButtonHovered}, {ImGuiCol_ButtonActive, kButtonHovered},
    {ImGuiCol_FrameBg, kTab}, {ImGuiCol_FrameBgHovered, kTabHovered}, {ImGuiCol_FrameBgActive, kHighlight},
    {ImGuiCol_ScrollbarBg, kScrollTrack}, {ImGuiCol_ScrollbarGrab, kScrollGrab}, {ImGuiCol_ScrollbarGrabHovered, kRedHot},
    {ImGuiCol_ScrollbarGrabActive, kHeading}, {ImGuiCol_Separator, kLine}, {ImGuiCol_NavHighlight, {1.0f, 1.0f, 1.0f, 0.45f}},
};

// the button colours of the red glass pills, pushed and popped in threes
void PushRed() {
    ImGui::PushStyleColor(ImGuiCol_Button, kRed);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kRedHot);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, kRedHot);
}
void PopRed() { ImGui::PopStyleColor(3); }

// 0.2.9 (the player's order): LOW, MEDIUM, HIGH, ULTRA, MAX, ORIGINAL, CUSTOM; the numbers saved are the levels' own
constexpr uint32_t kQualities[] = {game::kQualityLow, game::kQualityMedium, game::kQualityHigh, game::kQualityUltra,
                                   game::kQualityMax, game::kQualityFull, game::kQualityCustom};
const char* const kQualityNames[] = {"LOW", "MEDIUM", "HIGH", "ULTRA", "MAX", "ORIGINAL", "CUSTOM"};
// the CUSTOM rows: textures' sharpest sizes left out, and the anisotropic filtering (game::Options::gfx_aniso)
constexpr uint32_t kTexDetails[] = {0, 1, 2};
const char* const kTexDetailNames[] = {"HIGH", "MEDIUM", "LOW"};
constexpr uint32_t kAnisoModes[] = {0, 1, 2, 3, 4};
const char* const kAnisoNames[] = {"OFF", "4X MAX", "AS GAME", "8X", "16X"};
constexpr uint32_t kColorStyles[] = {0, 4, 5, 6};  // the numbers 1 to 3 (smooth, film, colorful) were dropped in 0.1.16
constexpr uint32_t kFpsOverlays[] = {0, 1, 2};
const char* const kFpsOverlayNames[] = {"STREET", "SIMPLE", "OFF"};  // 0.2.11: the metal plate, the dark bar, nothing (both after the player's pictures)
const char* const kColorStyleNames[] = {"ORIGINAL", "REALISTIC", "MODERN", "VIVID"};
constexpr uint32_t kAudioOutputs[] = {audio::kOutputAuto, audio::kOutputMono, audio::kOutputStereo,
                                      audio::kOutputSurround};
const char* const kAudioOutputNames[] = {"AUTOMATIC", "MONO", "2.0 STEREO", "5.1 SURROUND"};
const char* const kLanguageNames[] = {"ENGLISH", "FRENCH", "GERMAN", "ITALIAN", "SPANISH",
                                      "INDONESIAN"};  // as game::kLanguages
#ifdef __ANDROID__
constexpr uint32_t kFpsCaps[] = {30, 60};  // 30: untuk mengukur kecepatan game (ROADMAP_FPS tahap 0); 45/90/120 belum
#else
constexpr uint32_t kFpsCaps[] = {30, 45, 60, 90, 120};
#endif

int StepIndex(int index, int step, int count) {
    if (count <= 0) return 0;
    index = (index + step) % count;
    return index < 0 ? index + count : index;
}

int NearestIndex(const uint32_t* values, int count, uint32_t value) {
    int best = 0;
    uint32_t best_d = UINT32_MAX;
    for (int i = 0; i < count; i++) {
        uint32_t d = values[i] > value ? values[i] - value : value - values[i];
        if (d < best_d) {
            best_d = d;
            best = i;
        }
    }
    return best;
}

// index nearest value, stepped first
template <size_t N>
int StepTable(const uint32_t (&values)[N], uint32_t& value, int step) {
    int i = NearestIndex(values, int(N), value);
    if (step) {
        i = StepIndex(i, step, int(N));
        value = values[i];
    }
    return i;
}

// value clamped to lo to hi, stepped by inc through the values StepIndex wraps over
int StepRange(int value, int lo, int hi, int inc, int step) {
    int count = (hi - lo) / inc + 1;
    return lo + inc * StepIndex((std::clamp(value, lo, hi) - lo) / inc, step, count);
}

// 0.1.6: the player's mockup (tools/panel_art.py): its size, and every place and text size below in its pixels
constexpr float kArtW = 1344.0f, kArtH = 756.0f;
constexpr float kRowText = 33.6f, kTabText = 31.8f, kButtonText = 33.5f, kCreditText = 40.4f;
constexpr float kRowH = 36.0f, kRowGap = 7.67f, kRowLeft = 104.0f, kRowRight = 1225.0f, kArrowW = 38.0f, kArrowsLeft = 858.0f;
// 2026-12-18 (the player's screenshot): the dark glass theme drawn in code: grey panel, white tab pill with a red open tab,
// hairlines between rows, red Defaults. No picture sheet any more (set_bg, set_parts are unused).
constexpr ImU32 kGlassFill = IM_COL32(38, 38, 42, 244), kGlassEdge = IM_COL32(74, 74, 80, 255), kHair = IM_COL32(70, 70, 76, 255),
                kRedU = IM_COL32(226, 58, 74, 255), kLabelGrey = IM_COL32(150, 152, 162, 255),
                kHeadRed = IM_COL32(214, 94, 100, 255);
float g_art_s = 1;
ImVec2 g_art_o{0, 0};
ImVec2 At(float x, float y) { return ImVec2(g_art_o.x + x * g_art_s, g_art_o.y + y * g_art_s); }

// set_parts.png's sprites, as tools/panel_art.py prints them
struct Part { float x, y, w, h; };
constexpr Part kTabOn{2, 2, 157, 42}, kTabOff{163, 2, 241, 40}, kLeft{408, 2, 40, 39}, kRight{452, 2, 40, 39},
    kBar{2, 48, 260, 37}, kAccept{266, 48, 175, 45}, kDefaults{2, 97, 177, 73}, kChip{183, 97, 117, 44};
constexpr float kSheet = 512.0f;

void DrawPart(const Part& p, ImVec2 a, ImVec2 b, ImU32 tint = IM_COL32_WHITE) {
    touch::DrawArtPart(ImGui::GetWindowDrawList(), "set_parts", a, b, ImVec2(p.x / kSheet, p.y / kSheet),
                       ImVec2((p.x + p.w) / kSheet, (p.y + p.h) / kSheet), tint);
}

// a plate of any width: its two ends as they are, the middle stretched
void DrawPlate(const Part& p, ImVec2 a, ImVec2 b, ImU32 tint = IM_COL32_WHITE) {
    const float cap = 14, end = std::min(cap * g_art_s, (b.x - a.x) * 0.5f);
    DrawPart({p.x, p.y, cap, p.h}, a, ImVec2(a.x + end, b.y), tint);
    DrawPart({p.x + cap, p.y, p.w - cap * 2, p.h}, ImVec2(a.x + end, a.y), ImVec2(b.x - end, b.y), tint);
    DrawPart({p.x + p.w - cap, p.y, cap, p.h}, ImVec2(b.x - end, a.y), b, tint);
}

float TextWidth(const char* text, float size) {
    return ImGui::GetFont()->CalcTextSizeA(size * g_art_s, FLT_MAX, 0.0f, text).x;
}

// words centred on the line y (the mockup's), from x or centred on it
void ArtText(float x, float y, float size, ImU32 color, const char* text, bool centred) {
    ImVec2 at = At(x, y - size * 0.49f);  // 0.49: the capitals' middle in this face
    if (centred) at.x -= TextWidth(text, size) * 0.5f;
    ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), size * g_art_s, at, color, text);
}

// the last item dims while a finger is on it
ImU32 PressTint() { return ImGui::IsItemActive() ? IM_COL32(170, 170, 170, 255) : IM_COL32_WHITE; }

// a heading is grey words with no plate, as the mockup's PERFORMANCE
void Section(const char* title) {
    const float h = ImGui::GetFrameHeight();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetStyle().ItemInnerSpacing.x);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddText(ImVec2(p.x, p.y + h * 0.5f - ImGui::GetFontSize() * 0.49f),
                                        kHeadRed, Ui(title).c_str());
    ImGui::Dummy(ImVec2(0, h));
}

// a row's place and size: the label left, the value block (an arrow each side of the value) right
struct RowBox {
    float em;
    float row_w;
    float row_h;
    float value_w;
    float block_w;
    float row_x;
    float row_y;
};

RowBox MeasureRow() {
    RowBox box;
    box.em = ImGui::GetFontSize();
    box.row_w = (kRowRight - kRowLeft) * g_art_s;
    box.row_h = ImGui::GetFrameHeight();
    box.block_w = (kRowRight - kArrowsLeft) * g_art_s;
    box.value_w = box.block_w - kArrowW * g_art_s * 2;
    box.row_x = ImGui::GetCursorPosX();
    box.row_y = ImGui::GetCursorPosY();
    // a hairline under the row
    ImVec2 at = ImGui::GetCursorScreenPos();
    const float ly = at.y + box.row_h + kRowGap * 0.5f * g_art_s;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(at.x, ly), ImVec2(at.x + box.row_w, ly), kHair, std::max(1.0f, g_art_s));
    return box;
}

void RowLabel(const RowBox& box, const char* label) {
    ImGui::SetCursorPos(ImVec2(box.row_x + ImGui::GetStyle().ItemInnerSpacing.x, box.row_y));
    ImGui::AlignTextToFramePadding();
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(kLabelGrey));
    ImGui::TextUnformatted(Ui(label).c_str());
    ImGui::PopStyleColor();
}

// the cursor back to the row's start, then past the whole row
void EndRow(const RowBox& box) {
    ImGui::SetCursorPos(ImVec2(box.row_x, box.row_y));
    ImGui::Dummy(ImVec2(box.row_w, box.row_h));
}

void FillItem() {
    ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                                              ImGui::GetColorU32(ImGuiCol_Header), ImGui::GetFontSize() * 0.6f);
}

// an arrow of the sheet's at x, true on a press
bool ArtArrow(const char* id, const Part& art, float x, const RowBox& box) {
    ImGui::SetCursorPos(ImVec2(x, box.row_y));
    const bool pressed = ImGui::InvisibleButton(id, ImVec2(kArrowW * g_art_s, box.row_h));
    const ImVec2 a = ImGui::GetItemRectMin(), s(g_art_s, g_art_s);
    (void)s;
    const ImVec2 b = ImGui::GetItemRectMax();
    const bool left = art.x == kLeft.x;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 fill = ImGui::IsItemActive() ? IM_COL32(88, 88, 96, 255) : IM_COL32(60, 60, 66, 255);
    const float m = 3 * g_art_s;
    dl->AddRectFilled(ImVec2(a.x + m, a.y + m), ImVec2(b.x - m, b.y - m), fill, 9 * g_art_s);
    const float cx = (a.x + b.x) * 0.5f, cy = (a.y + b.y) * 0.5f, t = 6 * g_art_s;
    if (left) dl->AddTriangleFilled(ImVec2(cx - t * 0.7f, cy), ImVec2(cx + t * 0.6f, cy - t), ImVec2(cx + t * 0.6f, cy + t), IM_COL32_WHITE);
    else dl->AddTriangleFilled(ImVec2(cx + t * 0.7f, cy), ImVec2(cx - t * 0.6f, cy - t), ImVec2(cx - t * 0.6f, cy + t), IM_COL32_WHITE);
    return pressed;
}

// label left, arrows and value right, the row is the only nav stop
int OptionRow(const char* label, const char* value) {
    RowBox box = MeasureRow();
    ImGui::PushID(label);
    int step = 0;
    ImGui::Selectable("##row", false, ImGuiSelectableFlags_AllowOverlap, ImVec2(box.row_w, box.row_h));
    const bool focused = ImGui::IsItemFocused();
    if (focused) {
        FillItem();
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadLeft)) step = -1;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadRight)) step = 1;
    }
    RowLabel(box, label);
    ImGui::PushItemFlag(ImGuiItemFlags_NoNav | ImGuiItemFlags_ButtonRepeat, true);  // held arrows keep stepping
    float block_x = box.row_x + box.row_w - box.block_w;
    if (ArtArrow("##dec", kLeft, block_x, box)) step = -1;
    float value_x = block_x + kArrowW * g_art_s;
    float pad = (box.value_w - ImGui::CalcTextSize(value).x) * 0.5f;
    // the value in a dark capsule between the arrows
    ImGui::SetCursorPos(ImVec2(value_x, box.row_y));
    ImVec2 cap = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (focused) {  // 0.6.48
        const ImU32 gold = kRedU;
        const float t = 3 * g_art_s, n = 10 * g_art_s, x0 = cap.x + 2 * g_art_s, x1 = cap.x + box.value_w - 2 * g_art_s;
        const float y0 = cap.y, y1 = cap.y + box.row_h;
        dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + t, y1), gold);
        dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + n, y0 + t), gold);
        dl->AddRectFilled(ImVec2(x0, y1 - t), ImVec2(x0 + n, y1), gold);
        dl->AddRectFilled(ImVec2(x1 - t, y0), ImVec2(x1, y1), gold);
        dl->AddRectFilled(ImVec2(x1 - n, y0), ImVec2(x1, y0 + t), gold);
        dl->AddRectFilled(ImVec2(x1 - n, y1 - t), ImVec2(x1, y1), gold);
    }
    ImGui::SetCursorPos(ImVec2(value_x + std::max(pad, 0.0f), box.row_y));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(value);
    if (ArtArrow("##inc", kRight, value_x + box.value_w, box)) step = 1;
    ImGui::PopItemFlag();
    ImGui::PopID();
    EndRow(box);
    return step;
}

const char* OnOff(bool on) { return on ? "ON" : "OFF"; }

void Flip(bool& on, int step) {
    if (step) on = !on;
}

// applies and saves
void Changed() {
    audio::SetOutputMode(game::Opt().audio_output);
    diag::SetPerf(game::PerfLogOn());  // 0.2.6: PERFORMANCE LOG (developer mode), the perf:/perf2: lines
    Save();
}

enum RowId { kRenderResolution, kMaxFps, kVsync, kFpsOverlay, kAudioOutput, kLanguage,
             kTouchOpacity, kTouchSize, kTouchEdit, kCheckUpdates, kReportBug, kAspectRatio,
             kStickMode, kMatchLook, kSceneButtons, kControlTheme, kThemeUploadAttack, kThemeUploadDefend, kThemeUploadDpad, kThemeExample,
             kCheatNos, kCheatSpeedbreaker, kCheatCash, kCheatNoPolice, kUnlockVenues, kUnlockPlayers, kUnlockKits, kUnlockTricks, kJoinTelegram, kCheatSkillBills, kCheatOpen, kCheatNote, kUnlockRts, kFreeShop,
             kHudLog, kGpuLog, kPerfLog, kHudSkip, kCheatDragShift, kCheatNoTraffic,
             kGraphicsQuality, kColorStyle,
             kGfxBloom, kGfxShadows, kGfxReflections, kGfxWaterDrops, kGfxTexDetail, kGfxAniso, kGfxFxaa, kGfxEffectDetail, kGfxTexColor,
             kButtonSel, kButtonSize, kButtonX, kButtonY, kButtonOpacity, kButtonShown };

using rows::Kind;
using rows::Row;

// the recomp's settings in pages of their own, grouped within; the game's options menu shows the headings too
constexpr Row kGraphicsRows[] = {
    {Kind::Heading, -1, "DISPLAY"},
    {Kind::Value, kGraphicsQuality, "GRAPHICS QUALITY"},
    {Kind::Value, kRenderResolution, "RESOLUTION"},
    {Kind::Value, kAspectRatio, "INTERFACE WIDTH"},
    {Kind::Value, kColorStyle, "COLOR STYLE"},
    {Kind::Heading, -1, "PERFORMANCE"},
#ifndef __ANDROID__  // Android always presents FIFO (WantFifo), the switch would do nothing there
    {Kind::Value, kVsync, "VERTICAL SYNC"},
#endif
    {Kind::Value, kMaxFps, "GAME FPS"},
    // FIFA STREET: the panel shows the CPU's and GPU's load and temperatures (and the battery's) under the frame rate;
    // SIMPLE: the same numbers in one line at top centre, coloured by how hard the phone works; OFF: none
    {Kind::Value, kFpsOverlay, "FPS OVERLAY"},
};

// 0.2.9: the same page with the CUSTOM rows under GRAPHICS QUALITY, shown while GRAPHICS QUALITY is CUSTOM
constexpr Row kGraphicsCustomRows[] = {
    {Kind::Heading, -1, "DISPLAY"},
    {Kind::Value, kGraphicsQuality, "GRAPHICS QUALITY"},
    // 0.2.9: with GRAPHICS QUALITY = CUSTOM, each effect on its own, right under it
    {Kind::Value, kGfxBloom, "BLOOM"},
    {Kind::Value, kGfxShadows, "SHADOWS"},
    {Kind::Value, kGfxReflections, "REFLECTIONS"},
    {Kind::Value, kGfxWaterDrops, "WATER DROPS"},
    {Kind::Value, kGfxEffectDetail, "EFFECT DETAIL"},
    {Kind::Value, kGfxTexDetail, "TEXTURE DETAIL"},
    {Kind::Value, kGfxTexColor, "TEXTURE COLOR"},
    {Kind::Value, kGfxAniso, "ANISOTROPIC FILTER"},
    {Kind::Value, kGfxFxaa, "ANTI-ALIASING"},
    {Kind::Value, kRenderResolution, "RESOLUTION"},
    {Kind::Value, kAspectRatio, "INTERFACE WIDTH"},
    {Kind::Value, kColorStyle, "COLOR STYLE"},
    {Kind::Heading, -1, "PERFORMANCE"},
#ifndef __ANDROID__  // Android always presents FIFO (WantFifo), the switch would do nothing there
    {Kind::Value, kVsync, "VERTICAL SYNC"},
#endif
    {Kind::Value, kMaxFps, "GAME FPS"},
    // FIFA STREET: the panel shows the CPU's and GPU's load and temperatures (and the battery's) under the frame rate;
    // SIMPLE: the same numbers in one line at top centre, coloured by how hard the phone works; OFF: none
    {Kind::Value, kFpsOverlay, "FPS OVERLAY"},
};

constexpr Row kTouchRows[] = {
    {Kind::Heading, -1, "TOUCH"},
    // .devbug39 (permintaan pengguna): MATCH LAYOUT, MENU BUTTONS tidak ditampilkan (nilainya tetap AUTO);
    // STICK MODE berganti nama ANALOG MODE
    {Kind::Value, kStickMode, "ANALOG MODE"},
    {Kind::Value, kTouchOpacity, "CONTROLS OPACITY"},
    {Kind::Value, kTouchSize, "CONTROLS SIZE"},
    {Kind::Link, kTouchEdit, "EDIT CONTROLS POSITION"},
    // one control at a time: pick it, then its size, place, opacity and whether it shows (it appears over the panel)
    {Kind::Heading, -1, "BUTTON"},
    {Kind::Value, kButtonSel, "SELECT BUTTON"},
    {Kind::Value, kButtonSize, "BUTTON SIZE"},
    {Kind::Value, kButtonX, "BUTTON POSITION X"},
    {Kind::Value, kButtonY, "BUTTON POSITION Y"},
    {Kind::Value, kButtonOpacity, "BUTTON OPACITY"},
    {Kind::Value, kButtonShown, "BUTTON SHOWN"},
};

// 0.2.7: the same page with THEME under CONTROL TYPE, shown while CONTROL TYPE is MODERN
constexpr Row kTouchModernRows[] = {
    {Kind::Heading, -1, "TOUCH"},
    {Kind::Value, kControlTheme, "THEME"},
    {Kind::Value, kStickMode, "ANALOG MODE"},
    {Kind::Value, kTouchOpacity, "CONTROLS OPACITY"},
    {Kind::Value, kTouchSize, "CONTROLS SIZE"},
    {Kind::Link, kTouchEdit, "EDIT CONTROLS POSITION"},
    {Kind::Heading, -1, "BUTTON"},
    {Kind::Value, kButtonSel, "SELECT BUTTON"},
    {Kind::Value, kButtonSize, "BUTTON SIZE"},
    {Kind::Value, kButtonX, "BUTTON POSITION X"},
    {Kind::Value, kButtonY, "BUTTON POSITION Y"},
    {Kind::Value, kButtonOpacity, "BUTTON OPACITY"},
    {Kind::Value, kButtonShown, "BUTTON SHOWN"},
};

// 0.2.7: and with THEME = CUSTOM, the row that picks the picture
constexpr Row kTouchCustomRows[] = {
    {Kind::Heading, -1, "TOUCH"},
    {Kind::Value, kControlTheme, "THEME"},
    {Kind::Link, kThemeExample, "DOWNLOAD EXAMPLE IMAGES"},
    {Kind::Link, kThemeUploadAttack, "UPLOAD ATTACK IMAGE"},
    {Kind::Link, kThemeUploadDefend, "UPLOAD DEFENSE IMAGE"},
    {Kind::Link, kThemeUploadDpad, "UPLOAD D-PAD IMAGE"},
    {Kind::Value, kStickMode, "ANALOG MODE"},
    {Kind::Value, kTouchOpacity, "CONTROLS OPACITY"},
    {Kind::Value, kTouchSize, "CONTROLS SIZE"},
    {Kind::Link, kTouchEdit, "EDIT CONTROLS POSITION"},
    {Kind::Heading, -1, "BUTTON"},
    {Kind::Value, kButtonSel, "SELECT BUTTON"},
    {Kind::Value, kButtonSize, "BUTTON SIZE"},
    {Kind::Value, kButtonX, "BUTTON POSITION X"},
    {Kind::Value, kButtonY, "BUTTON POSITION Y"},
    {Kind::Value, kButtonOpacity, "BUTTON OPACITY"},
    {Kind::Value, kButtonShown, "BUTTON SHOWN"},
};

// LANGUAGE is the settings panel's: the game takes its own from the console's language
constexpr Row kGeneralRows[] = {
    {Kind::Value, kLanguage, "LANGUAGE"},
    {Kind::Value, kAudioOutput, "AUDIO OUTPUT"},
    // 0.2.1: HUD LOG and GPU LOG rows are gone from the official build (the logs stay off, see hudlog.cpp/gpulog.cpp).
    // devbug40 (the player's request): update check and bug report in the settings (the report is put together automatically)
    {Kind::Link, kCheckUpdates, "CHECK UPDATE"},
    {Kind::Link, kReportBug, "REPORT BUG"},
};

// 0.2.6: the same page with the developer rows, shown once developer mode is on (10 taps on \"N Yoga P\" in CREDITS)
constexpr Row kGeneralDevRows[] = {
    {Kind::Value, kLanguage, "LANGUAGE"},
    {Kind::Value, kAudioOutput, "AUDIO OUTPUT"},
    {Kind::Link, kCheckUpdates, "CHECK UPDATE"},
    {Kind::Link, kReportBug, "REPORT BUG"},
    {Kind::Heading, -1, "DEVELOPER"},
    {Kind::Value, kGpuLog, "GPU LOG"},
    {Kind::Value, kPerfLog, "PERFORMANCE LOG"},
    {Kind::Value, kHudSkip, "SKIP HUD DRAWS"},
};

// the panel's alone: the game's options menu (src/game/options_menu.cpp) shows no section of it
constexpr Row kCheatRows[] = {
    {Kind::Heading, -1, "CHEATS"},
    {Kind::Link, kCheatOpen, "BUKA CHEAT"},
    {Kind::Heading, kCheatNote, "Kode Hanya Tersedia Di Telegram (Gabung)"},
    {Kind::Value, kUnlockRts, "UNLOCK RULE THE STREET"},
    {Kind::Value, kUnlockVenues, "UNLOCK VENUES"},
    {Kind::Value, kUnlockPlayers, "UNLOCK PLAYERS"},
    {Kind::Value, kUnlockKits, "UNLOCK KITS"},
    {Kind::Value, kUnlockTricks, "UNLOCK TRICKS"},
    {Kind::Value, kCheatSkillBills, "99999 SKILL BILLS (SP)"},  // Rule the Street
    {Kind::Value, kFreeShop, "BELANJA SEPUASNYA (SP 1.000.000)"},
};

// the credits' names, an info row's id; as they are, untranslated
const char* const kCreditNames[] = {"N Yoga P", "TGP482", "SDL, glslang, toml++, Dear ImGui", "xemu, Cxbx-Reloaded",
                                    // the contributors
                                    "Rangga Casper",
                                    APP_VERSION_FULL,
                                    "Claude", "GitHub", "Gemini", "PrdnID", "PrdnXBE"};

// a page of its own: who made the port and who contributed; no links
constexpr Row kCreditRows[] = {
    {Kind::Heading, -1, "CREDITS"},
    {Kind::Info, 9, "PORT TEAM"},
    {Kind::Info, 0, "PORTED"},
    {Kind::Info, 1, "RECOMPILER AND RUNTIME"},
    {Kind::Info, 2, "LIBRARIES"},
    {Kind::Info, 3, "XBOX REFERENCES"},
    {Kind::Info, 5, "VERSION"},
    {Kind::Heading, -1, "ENGINE"},
    {Kind::Info, 10, "DIBUAT DENGAN"},
    {Kind::Heading, -1, "CONTRIBUTORS"},
    {Kind::Info, 6, "CODING ASSISTANT"},
    {Kind::Info, 7, "BUILD & RELEASE"},
    {Kind::Info, 8, "GRAPHIC DESIGN"},
};

const std::vector<Row>& InputRows() {
    static const std::vector<Row> list = [] {
        std::vector<Row> out = {{Kind::Heading, -1, "KEYBOARD"}};
        size_t count = 0;
        const input::Action* actions = input::Actions(&count);
        for (size_t i = 0; i < count; i++) out.push_back({Kind::Bind, int(i), actions[i].label});
        return out;
    }();
    return list;
}

const std::vector<Row>& PadRows() {
    static const std::vector<Row> list = [] {
        std::vector<Row> out = {{Kind::Heading, -1, "GAMEPAD"}};
        size_t count = 0;
        const input::Action* actions = input::PadActions(&count);
        for (size_t i = 0; i < count; i++) out.push_back({Kind::PadBind, int(i), actions[i].label});
        return out;
    }();
    return list;
}

// the setting an ON / OFF row flips, nullptr for any other row
bool* ToggleFlag(Settings& s, int id) {
    game::Options& o = game::Opt();
    switch (id) {
        case kVsync: return &s.vsync;
        case kGfxBloom: return &o.gfx_bloom;
        case kGfxShadows: return &o.gfx_shadows;
        case kGfxReflections: return &o.gfx_reflections;
        case kGfxWaterDrops: return &o.gfx_waterdrops;
        case kGfxFxaa: return &o.gfx_fxaa;
        case kCheatNos: return &o.cheat_nos;
        case kCheatSpeedbreaker: return &o.cheat_speedbreaker;
        case kCheatCash: return &o.cheat_cash;
        case kCheatNoPolice: return &o.cheat_no_police;
        case kCheatDragShift: return &o.cheat_drag_shift;
        case kCheatNoTraffic: return &o.cheat_no_traffic;
        case kHudLog: return &o.hud_log;
        case kGpuLog: return &o.gpu_log;
        case kPerfLog: return &o.perf_log;
        case kHudSkip: return &o.hud_skip;
        default: return nullptr;
    }
}

// the RESOLUTION levels as the menu steps them: by their lines (ORIGINAL before 480p, the same lines). NATIVE takes the
// place of a level with the screen's own lines (a 1080p screen has no separate 1080p)
struct ResEntry {
    uint32_t id, lines;
};
int ResEntries(uint32_t native_lines, ResEntry (&out)[game::kResCount]) {
    int n = 0;
    for (uint32_t id = 0; id < game::kResCount; id++) {
        uint32_t lines = game::LevelLines(id, native_lines);
        bool plain = id != game::kResNative && id != game::kResOriginal && id != game::kRes480;
        if (plain && lines == native_lines) continue;
        out[n++] = {id, lines};
    }
    std::stable_sort(out, out + n, [](const ResEntry& x, const ResEntry& y) { return x.lines < y.lines; });
    return n;
}

// the display rows that are no ON / OFF, stepped first; false for another row
bool StepDisplayRow(int id, int step, Settings& s, char (&text)[64]) {
    game::Options& o = game::Opt();
    switch (id) {
        case kRenderResolution: {
            const uint32_t nat = std::max(Output().height, 1u);
            ResEntry list[game::kResCount];
            const int n = ResEntries(nat, list);
            int i = 0;
            for (int j = 0; j < n; j++)
                if (list[j].id == game::ResLevelNow()) i = j;
            if (list[i].id != game::ResLevelNow()) {  // a level the list left out (the screen changed): the nearest lines
                uint32_t want = game::TargetLines(nat);
                for (int j = 0; j < n; j++)
                    if (std::abs(int(list[j].lines) - int(want)) < std::abs(int(list[i].lines) - int(want))) i = j;
            }
            if (step) i = StepIndex(i, step, n);
            o.res_level = list[i].id;
            const uint32_t target = list[i].lines;
            char name[32];
            if (list[i].id == game::kResNative) std::snprintf(name, sizeof(name), "NATIVE (%up)", target);
            else if (list[i].id == game::kResOriginal) std::snprintf(name, sizeof(name), "ORIGINAL (480p)");
            else std::snprintf(name, sizeof(name), "%up", target);
            // 0.7.1: just the level, no "(FROM ...)" or other trailer
            std::snprintf(text, sizeof(text), "%s", name);
            // the settings file's own percent (the PC build's renderer reads it), kept at the target
            if (step) s.render_percent = std::clamp((target * 100 + nat / 2) / nat, 20u, 400u);
            return true;
        }
        case kAspectRatio: {
            // 1:1 to the whole screen, an unknown saved value the whole screen's
            constexpr int count = int(std::size(game::kAspects));
            int i = count - 1;
            for (int j = 0; j < count; j++)
                if (game::kAspects[j].code == o.aspect_ratio) i = j;
            if (step) {
                i = StepIndex(i, step, count);
                o.aspect_ratio = game::kAspects[i].code;
            }
            std::snprintf(text, sizeof(text), "%s", game::kAspects[i].name);
            return true;
        }
        case kMaxFps: {
            // a value from an older settings file (refresh rate, unlimited, 75, ...) goes back to the default 60
            if (std::find(std::begin(kFpsCaps), std::end(kFpsCaps), s.fps_cap) == std::end(kFpsCaps)) s.fps_cap = 60;
            uint32_t cap = kFpsCaps[StepTable(kFpsCaps, s.fps_cap, step)];
            std::snprintf(text, sizeof(text), cap == 60 ? "%u (DEFAULT)" : "%u", cap);
#ifdef __ANDROID__
            if (cap == 30) std::snprintf(text, sizeof(text), "30 (UJI)");
#endif
            return true;
        }
        default:
            return false;
    }
}

// the graphics rows that are no ON / OFF, stepped first; false for another row
bool StepGraphicsRow(int id, int step, Settings& s, char (&text)[64]) {
    game::Options& o = game::Opt();
    switch (id) {
        case kGraphicsQuality: {
            // 0.2.9: into CUSTOM from a level, the CUSTOM rows take that level's values first
            uint32_t next = o.graphics_quality;
            const int i = StepTable(kQualities, next, step);
            if (step && next == game::kQualityCustom && o.graphics_quality < game::kQualityCustom) game::SeedCustom(o.graphics_quality);
            o.graphics_quality = next;
            std::snprintf(text, sizeof(text), "%s", kQualityNames[i]);
            return true;
        }
        case kGfxTexDetail:
            std::snprintf(text, sizeof(text), "%s", kTexDetailNames[StepTable(kTexDetails, o.gfx_tex_detail, step)]);
            return true;
        case kGfxAniso:
            std::snprintf(text, sizeof(text), "%s", kAnisoNames[StepTable(kAnisoModes, o.gfx_aniso, step)]);
            return true;
        case kGfxEffectDetail:  // the shadow maps and reflections at the frame's scale (FULL) or two RESOLUTION steps lower
            Flip(o.gfx_secondary_full, step);
            std::snprintf(text, sizeof(text), "%s", o.gfx_secondary_full ? "FULL" : "LOWER");
            return true;
        case kGfxTexColor:  // DXT1 textures kept at 32 bit (FULL) or packed to 16 bit on a GPU without DXT
            Flip(o.gfx_tex_full, step);
            std::snprintf(text, sizeof(text), "%s", o.gfx_tex_full ? "32 BIT" : "16 BIT");
            return true;
        case kColorStyle:
            if (o.color_style != 4 && o.color_style != 5 && o.color_style != 6) o.color_style = 0;  // a dropped style saved earlier
            std::snprintf(text, sizeof(text), "%s", kColorStyleNames[StepTable(kColorStyles, o.color_style, step)]);
            return true;
        case kFpsOverlay:
            std::snprintf(text, sizeof(text), "%s", kFpsOverlayNames[StepTable(kFpsOverlays, o.fps_overlay, step)]);
            return true;
        default:
            return false;
    }
}

// the general and touch rows that are no ON / OFF, stepped first
void StepInputRow(int id, int step, char (&text)[64]) {
    game::Options& o = game::Opt();
    switch (id) {
        case kAudioOutput:
            std::snprintf(text, sizeof(text), "%s", kAudioOutputNames[StepTable(kAudioOutputs, o.audio_output, step)]);
            break;
        case kControlTheme:
            // MODERN's button theme: LIQUID ORANGE, WHITE LINE or CUSTOM (the player's own, from the gallery: not yet)
            if (step) touch::StepControlTheme(step);
            std::snprintf(text, sizeof(text), "%s", touch::ControlThemeName());
            break;
        case kStickMode:
            // floating sticks come where the thumb lands, fixed ones stay where they are drawn
            if (step) touch::StepStickMode(step);
            std::snprintf(text, sizeof(text), "%s", touch::StickModeName());
            break;
        case kMatchLook:
            // the liquid layout of a match's controls: AUTO follows the match, ON and OFF force it
            if (step) touch::StepMatchLook(step);
            std::snprintf(text, sizeof(text), "%s", touch::MatchLookName());
            break;
        case kSceneButtons:
            // the front end's controls: AUTO fits the scene (video, title, menu, submenu), ALL always shows them
            if (step) touch::StepSceneButtons(step);
            std::snprintf(text, sizeof(text), "%s", touch::SceneButtonsName());
            break;
        case kTouchOpacity:
            if (step) touch::StepOpacity(step);
            std::snprintf(text, sizeof(text), "%u%%", touch::ControlsOpacity());
            break;
        case kTouchSize:
            if (step) touch::StepSize(step);
            std::snprintf(text, sizeof(text), "%u%%", touch::ControlsSize());
            break;
        case kButtonSel:
            if (step) touch::StepAdjust(step);
            std::snprintf(text, sizeof(text), "%s", touch::AdjustName().c_str());
            break;
        case kButtonSize:
            if (step) touch::StepAdjustSize(step);
            std::snprintf(text, sizeof(text), "%u%%", touch::AdjustSize());
            break;
        case kButtonX:
        case kButtonY:
            if (step) touch::StepAdjustPosition(id == kButtonY, step);
            std::snprintf(text, sizeof(text), "%u%%", touch::AdjustPosition(id == kButtonY));
            break;
        case kButtonOpacity:
            if (step) touch::StepAdjustOpacity(step);
            std::snprintf(text, sizeof(text), "%u%%", touch::AdjustOpacity());
            break;
        case kButtonShown:
            if (step) touch::StepAdjustShown();
            std::snprintf(text, sizeof(text), "%s", OnOff(touch::AdjustShown()));
            break;
        case kThemeUploadAttack:
        case kThemeUploadDefend:
        case kThemeUploadDpad:
            if (step) {
                if (id == kThemeUploadAttack) host::PickThemeAttack();
                else if (id == kThemeUploadDefend) host::PickThemeDefend();
                else host::PickThemeDpad();
            }
            std::snprintf(text, sizeof(text), "PICK");
            break;
        case kThemeExample:
            if (step) host::DownloadThemeExample();
            std::snprintf(text, sizeof(text), "SAVE");
            break;
        case kCheckUpdates:
            // any step asks; the answer comes in a dialog over the game
            if (step) host::CheckForUpdates();
            std::snprintf(text, sizeof(text), "CHECK");
            break;
        case kLanguage: {
            int count = int(std::size(game::kLanguages));
            int i = 0;
            while (i < count - 1 && o.language != game::kLanguages[i]) i++;
            // past the languages this disc has no strings for; English and Indonesian are always there
            if (step) {
                do i = StepIndex(i, step, count);
                while (!game::LanguageAvailable(game::kLanguages[i]));
                o.language = game::kLanguages[i];
            }
            const char* format = o.language == game::BootLanguage() ? "%s" : "%s (RESTART)";
            std::snprintf(text, sizeof(text), format, kLanguageNames[i]);
            break;
        }
    }
}

// 0.2.17 (permintaan pengguna): UNLOCK ALL dinyalakan lewat password; mematikannya bebas
constexpr char kUnlockPassword[] = "290698";
constexpr size_t kPasswordLen = sizeof(kUnlockPassword) - 1;
std::atomic<bool> g_pw_ask{false};  // keypad diminta / sedang tampil
std::string g_pw_input;
bool g_pw_wrong = false;

void AskPassword() {
    g_pw_input.clear();
    g_pw_wrong = false;
    g_pw_ask = true;
}

int g_pw_row = -1;          // saklar yang menunggu password

// baris BUKA CHEAT: minta kode sekali, sesudahnya tidak melakukan apa-apa
void OpenCheats() {
    if (game::Opt().cheat_code_ok) return;
    g_pw_row = -1;
    AskPassword();
}

bool* UnlockFlag(int id) {
    game::Options& o = game::Opt();
    switch (id) {
        case kUnlockVenues: return &o.cheat_unlock_venues;
        case kUnlockPlayers: return &o.cheat_unlock_players;
        case kUnlockKits: return &o.cheat_unlock_kits;
        case kUnlockTricks: return &o.cheat_unlock_tricks;
        case kCheatSkillBills: return &o.cheat_skill_bills;
        case kUnlockRts: return &o.cheat_unlock_rts;
        case kFreeShop: return &o.cheat_free_shop;
        default: return nullptr;
    }
}

// steps the value first when step is not zero
std::string RowText(int id, int step, Settings& s = Get()) {
    char text[64] = "";
    if (bool* unlock = UnlockFlag(id)) {
        if (step && (*unlock || game::Opt().cheat_code_ok)) *unlock = !*unlock;
        else if (step) {
            g_pw_row = id;
            AskPassword();
        }
        std::snprintf(text, sizeof(text), "%s", OnOff(*unlock));
    } else if (bool* on = ToggleFlag(s, id)) {
        Flip(*on, step);
        std::snprintf(text, sizeof(text), "%s", OnOff(*on));
    } else if (!StepDisplayRow(id, step, s, text) && !StepGraphicsRow(id, step, s, text)) {
        StepInputRow(id, step, text);
    }
    if (step && &s == &Get()) Changed();
    return text;
}

constexpr const char* kUnbound = "UNBOUND";

std::string KeyText(std::string keys) {
    if (keys.empty()) return kUnbound;
    for (char& c : keys) c = c == ',' ? '/' : char(std::toupper(uint8_t(c)));
    return keys;
}

// as options_menu.cpp's captions
const char* const kPages[] = {"GRAPHICS", "TOUCH CONTROLS", "GENERAL", "KEYBOARD", "GAMEPAD", "CREDITS", "CHEATS", "MORE GAMES"};
constexpr int kSettingsPage = 0;
constexpr int kTouchPage = 1;
constexpr int kGeneralPage = 2;
constexpr int kKeyboardPage = 3;
constexpr int kControllerPage = 4;
constexpr int kCreditsPage = 5;
constexpr int kCheatsPage = 6;
constexpr int kMorePage = 7;

void RestoreDefaults(int page) {
    if (page == kCreditsPage || page == kMorePage) return;  // nothing to reset
    game::Options& o = game::Opt();
    if (page == kCheatsPage) {
        game::Options none;
        o.cheat_nos = none.cheat_nos;
        o.cheat_speedbreaker = none.cheat_speedbreaker;
        o.cheat_cash = none.cheat_cash;
        o.cheat_no_police = none.cheat_no_police;
        o.cheat_unlock_venues = none.cheat_unlock_venues;
        o.cheat_unlock_players = none.cheat_unlock_players;
        o.cheat_unlock_kits = none.cheat_unlock_kits;
        o.cheat_unlock_tricks = none.cheat_unlock_tricks;
        o.cheat_skill_bills = none.cheat_skill_bills;
        o.cheat_unlock_rts = none.cheat_unlock_rts;
        o.cheat_free_shop = none.cheat_free_shop;
        o.cheat_drag_shift = none.cheat_drag_shift;
        o.cheat_no_traffic = none.cheat_no_traffic;
        Changed();
        return;
    }
    if (page == kKeyboardPage) {
        input::ResetBindings();
        return;
    }
    if (page == kControllerPage) {
        input::ResetPadBindings();
        return;
    }
    game::Options keep = o;
    Get() = DefaultSettings();
    o = game::Options{};
    o.keys = keep.keys;
    o.pad = keep.pad;
    // 0.2.6: Defaults does not close developer mode or turn its logs off: a log being read would stop mid-test
    o.dev_mode = keep.dev_mode;
    o.gpu_log = keep.gpu_log;
    o.perf_log = keep.perf_log;
    o.hud_skip = keep.hud_skip;
    o.cheat_unlock_venues = keep.cheat_unlock_venues;
    o.cheat_unlock_players = keep.cheat_unlock_players;
    o.cheat_unlock_kits = keep.cheat_unlock_kits;
    o.cheat_unlock_tricks = keep.cheat_unlock_tricks;
    o.cheat_skill_bills = keep.cheat_skill_bills;
    o.cheat_unlock_rts = keep.cheat_unlock_rts;
    o.cheat_free_shop = keep.cheat_free_shop;
    o.cheat_code_ok = keep.cheat_code_ok;
    Changed();
}

// the row being rebound, -1 when idle; its keys must be released before the next press binds
std::atomic<int> g_capture{-1};
int g_capture_slot = 0;  // its box: 0 the key, 1 the alternate
int g_hovered_box = -1;  // the box under the mouse or focused with a key in it, this frame
bool g_capture_armed = false;
int g_capture_done = 0;  // frame of the last bind, the key that bound must not start another
// the controller row being rebound, -1 when idle: as the keys', its inputs let go before the next press binds; Escape
// or kPadCaptureMs with no press cancels, for a player with the controller alone
std::atomic<int> g_pad_capture{-1};
bool g_pad_capture_armed = false;
std::chrono::steady_clock::time_point g_pad_capture_since;
constexpr std::chrono::seconds kPadCaptureTimeout{5};
// the panel (the touch gear, F10) shows every settings page: this game has no options menu of its own to hold them
int g_page = kSettingsPage;
// the action's key and its alternate as their boxes show them, the alternate blank when there is none
std::vector<std::string> KeyBoxes(size_t action) {
    std::string keys = input::Binding(action);
    size_t comma = keys.find(',');
    std::string second;
    if (comma != std::string::npos) second = keys.substr(comma + 1);
    second = second.substr(0, second.find(','));
    if (!second.empty()) second = KeyText(second);
    return {KeyText(keys.substr(0, comma)), second};
}

constexpr float kKeyBoxEms = 10.0f;  // a key box's width when the row has two

// label left, a box per key right (the key and its alternate side by side), ending where the other rows' values do;
// Enter or click starts a box's capture, right click or Delete sets `cleared`; returns the box, -1 for none
int BindRow(const char* label, const std::vector<std::string>& keys, int capturing, int& cleared,
            const char* prompt = "PRESS A KEY") {
    const ImGuiStyle& style = ImGui::GetStyle();
    RowBox row = MeasureRow();
    float value_end = row.row_x + row.row_w - row.block_w + kArrowW * g_art_s + row.value_w;
    int n = int(keys.size());
    int pressed = -1;
    float box_w = n > 1 ? row.em * kKeyBoxEms : row.value_w;
    ImGui::PushID(label);
    RowLabel(row, label);
    for (int i = 0; i < n; i++) {
        float x = value_end - float(n - i) * box_w - float(n - 1 - i) * style.ItemSpacing.x;
        ImGui::SetCursorPos(ImVec2(x, row.row_y));
        ImGui::PushID(i);
        if (ImGui::InvisibleButton("##key", ImVec2(box_w, row.row_h))) pressed = i;
        bool deleted = ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Delete, false);
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right) || deleted) cleared = i;
        bool pointed = ImGui::IsItemHovered() || ImGui::IsItemFocused();
        if (pointed && !keys[i].empty() && keys[i] != kUnbound) g_hovered_box = i;
        bool lit = capturing == i || ImGui::IsItemFocused() || ImGui::IsItemHovered();
        ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                                                  ImGui::GetColorU32(lit ? ImGuiCol_Header : ImGuiCol_FrameBg));
        // key names as they are
        std::string value = keys[i];
        if (capturing == i) value = Ui(prompt);
        else if (value == kUnbound) value = Ui(kUnbound);
        float pad = (box_w - ImGui::CalcTextSize(value.c_str()).x) * 0.5f;
        ImGui::SetCursorPos(ImVec2(x + std::max(pad, 0.0f), row.row_y));
        ImGui::AlignTextToFramePadding();
        if (capturing == i) ImGui::PushStyleColor(ImGuiCol_Text, kHeading);
        ImGui::TextUnformatted(value.c_str());
        if (capturing == i) ImGui::PopStyleColor();
        ImGui::PopID();
    }
    ImGui::PopID();
    EndRow(row);
    return pressed;
}

// Escape cancels, any other bindable key or mouse button binds
void PollCapture() {
    if (g_capture < 0) return;
    int vk = input::PressedKey();
    if (!g_capture_armed) {
        g_capture_armed = !vk;
        return;
    }
    if (!vk) return;
    if (vk != VK_ESCAPE) input::Bind(size_t(g_capture.load()), vk, g_capture_slot);
    g_capture = -1;
    g_capture_done = ImGui::GetFrameCount();
}

// any input of a controller binds once those held when it began are let go
void PollPadCapture() {
    if (g_pad_capture < 0) return;
    std::string input = input::PressedPadInput();
    bool cancel = ImGui::IsKeyPressed(ImGuiKey_Escape, false) ||
                  std::chrono::steady_clock::now() - g_pad_capture_since > kPadCaptureTimeout;
    if (!cancel && !g_pad_capture_armed) {
        g_pad_capture_armed = input.empty();
        return;
    }
    if (!cancel && input.empty()) return;
    if (!cancel) input::PadBind(size_t(g_pad_capture.load()), input);
    g_pad_capture = -1;
    g_capture_done = ImGui::GetFrameCount();
}

// not under a bind or on the button that just bound
bool CaptureFree() { return g_capture < 0 && g_pad_capture < 0 && ImGui::GetFrameCount() > g_capture_done + 1; }

void ValueRow(const Row& r) {
    int step = OptionRow(r.label, Ui(RowText(r.id, 0)).c_str());
    if (step) RowText(r.id, step);
}

// a small button at the row's right end, with no label or plate across the row: it opens the touch layout's editor
constexpr char kTelegramUrl[] = "https://t.me/PrdnID";

void TelegramNote() {
    constexpr const char* kBefore = "Kode Hanya Tersedia Di Telegram (";
    constexpr const char* kLink = "Gabung";
    const float h = ImGui::GetFrameHeight();
    const float x = ImGui::GetCursorPosX() + ImGui::GetStyle().ItemInnerSpacing.x, y = ImGui::GetCursorPosY();
    ImGui::SetCursorPos(ImVec2(x, y));
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float ty = p.y + h * 0.5f - ImGui::GetFontSize() * 0.49f;
    const float before = ImGui::CalcTextSize(kBefore).x, link = ImGui::CalcTextSize(kLink).x;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddText(ImVec2(p.x, ty), kHeadRed, kBefore);
    constexpr ImU32 kLinkBlue = IM_COL32(90, 170, 255, 255);
    dl->AddText(ImVec2(p.x + before, ty), kLinkBlue, kLink);
    dl->AddLine(ImVec2(p.x + before, ty + ImGui::GetFontSize()), ImVec2(p.x + before + link, ty + ImGui::GetFontSize()), kLinkBlue, 2.0f);
    dl->AddText(ImVec2(p.x + before + link, ty), kHeadRed, ")");
    ImGui::SetCursorPos(ImVec2(x + before, y));
    if (ImGui::InvisibleButton("##telegram", ImVec2(link, h))) SDL_OpenURL(kTelegramUrl);
    ImGui::SetCursorPos(ImVec2(x, y));
    ImGui::Dummy(ImVec2(before + link, h));
}

// MORE GAMES: daftar dari more_games.json di GitHub (ditulis MoreGames.java sebagai "judul<TAB>tautan").
// Belum ada daftar (offline / pertama kali): pakai daftar bawaan.
using GameList = std::vector<std::pair<std::string, std::string>>;

const GameList& Games() {
    static GameList games;
    static std::chrono::steady_clock::time_point read_at{};
    const auto now = std::chrono::steady_clock::now();
    if (!games.empty() && now - read_at <= std::chrono::seconds(3)) return games;
    read_at = now;
    games.clear();
#ifdef __ANDROID__
    const char* dir = SDL_GetAndroidInternalStoragePath();
    std::ifstream in(std::string(dir ? dir : "") + "/more_games.tsv");
    for (std::string line; std::getline(in, line);) {
        const size_t tab = line.find('\t');
        if (tab != std::string::npos) games.emplace_back(line.substr(0, tab), line.substr(tab + 1));
    }
#endif
    if (games.empty())
        games = {{"Fifa Street", "https://github.com/PrdnID/Street1-Android"},
                 {"NBA Street V3", "https://github.com/PrdnID/NSV3-Android"}};
    return games;
}

// tombol pil berikon; github = garis tepi dengan ikon kode, selain itu biru dengan ikon pesawat kertas
bool PillButton(const char* id, const char* label, bool github, float x, float y, float w, float h) {
    ImGui::SetCursorPos(ImVec2(x, y));
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool pressed = ImGui::InvisibleButton(id, ImVec2(w, h));
    const bool down = ImGui::IsItemActive();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 min(p.x, p.y + h * 0.08f), max(p.x + w, p.y + h * 0.92f);
    const float round = (max.y - min.y) * 0.5f, line = std::max(1.5f, 2 * g_art_s);
    if (github) {
        if (down) dl->AddRectFilled(min, max, IM_COL32(255, 255, 255, 40), round);
        dl->AddRect(min, max, IM_COL32(150, 150, 158, 255), round, 0, line);
    } else {
        dl->AddRectFilled(min, max, down ? IM_COL32(22, 122, 180, 255) : IM_COL32(34, 158, 217, 255), round);
    }
    const float size = ImGui::GetFontSize() * 0.82f, icon = size * 0.9f, gap = size * 0.3f;
    const ImVec2 text = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, label);
    const float left = p.x + (w - icon - gap - text.x) * 0.5f, cy = p.y + h * 0.5f, k = icon * 0.5f;
    const float cx = left + k;
    if (github) {
        dl->AddLine(ImVec2(cx - k * 0.4f, cy - k * 0.7f), ImVec2(cx - k, cy), IM_COL32_WHITE, line);
        dl->AddLine(ImVec2(cx - k, cy), ImVec2(cx - k * 0.4f, cy + k * 0.7f), IM_COL32_WHITE, line);
        dl->AddLine(ImVec2(cx + k * 0.4f, cy - k * 0.7f), ImVec2(cx + k, cy), IM_COL32_WHITE, line);
        dl->AddLine(ImVec2(cx + k, cy), ImVec2(cx + k * 0.4f, cy + k * 0.7f), IM_COL32_WHITE, line);
    } else {
        dl->AddTriangleFilled(ImVec2(cx - k, cy - k * 0.1f), ImVec2(cx + k, cy - k * 0.8f), ImVec2(cx - k * 0.1f, cy + k * 0.2f), IM_COL32_WHITE);
        dl->AddTriangleFilled(ImVec2(cx - k * 0.1f, cy + k * 0.2f), ImVec2(cx + k, cy - k * 0.8f), ImVec2(cx + k * 0.5f, cy + k * 0.8f), IM_COL32_WHITE);
    }
    dl->AddText(ImGui::GetFont(), size, ImVec2(left + icon + gap, cy - size * 0.49f), IM_COL32_WHITE, label);
    return pressed;
}

void DrawMoreGames() {
    const GameList& games = Games();
    for (size_t i = 0; i < games.size(); i++) {
        std::string title = games[i].first;
        for (char& c : title) c = char(std::toupper(uint8_t(c)));
        const RowBox box = MeasureRow();
        RowLabel(box, title.c_str());
        const float w = 152 * g_art_s, gap = 12 * g_art_s;
        const float x = box.row_x + box.row_w - w * 2 - gap - 2 * g_art_s;
        ImGui::PushID(int(i));
        if (PillButton("##github", "GITHUB", true, x, box.row_y, w, box.row_h)) SDL_OpenURL(games[i].second.c_str());
        if (PillButton("##telegram", "TELEGRAM", false, x + w + gap, box.row_y, w, box.row_h)) SDL_OpenURL(kTelegramUrl);
        ImGui::PopID();
        EndRow(box);
    }
}

void LinkRow(const Row& r) {
    // 0.2.6: check update and report bug are rows like the others (dark bar, label left, button right)
    const bool labelled = r.id == kCheckUpdates || r.id == kReportBug || r.id == kCheatOpen;
    float row_w = ImGui::GetContentRegionAvail().x, row_h = ImGui::GetFrameHeight();
    float x = ImGui::GetCursorPosX(), y = ImGui::GetCursorPosY();
    if (labelled) {
        const RowBox box = MeasureRow();
        RowLabel(box, r.label);
        row_w = box.row_w;
        row_h = box.row_h;
        x = box.row_x;
        y = box.row_y;
    }
    const std::string text = r.id == kCheatOpen ? std::string(game::Opt().cheat_code_ok ? "Terbuka" : "Masukkan Kode")
                             : Ui(r.id == kCheckUpdates ? "Check now" : r.id == kReportBug ? "Send" : "Edit Layout", false);
    const float w = ImGui::CalcTextSize(text.c_str()).x + ImGui::GetFontSize() * 1.6f;
    ImGui::PushID(r.label);
    ImGui::SetCursorPos(ImVec2(x + std::max(row_w - w, 0.0f), y));
    PushRed();
    const bool open = ImGui::Button(text.c_str(), ImVec2(w, row_h));
    PopRed();
    ImGui::PopID();
    ImGui::SetCursorPos(ImVec2(x, y));
    ImGui::Dummy(ImVec2(row_w, row_h));
    if (open && r.id == kCheatOpen) OpenCheats();
    if (open && r.id == kTouchEdit) touch::EditLayout();
    if (open && r.id == kThemeUploadAttack) host::PickThemeAttack();
    if (open && r.id == kThemeUploadDefend) host::PickThemeDefend();
    if (open && r.id == kThemeUploadDpad) host::PickThemeDpad();
    if (open && r.id == kThemeExample) host::DownloadThemeExample();
    if (open && r.id == kCheckUpdates) host::CheckForUpdates();
    if (open && r.id == kReportBug) host::ReportBug();
}

// 0.2.6 (the player's request): developer mode. 10 taps in a row on the PORTED name, "N Yoga P", in CREDITS switch it on (10
// more switch it off); GENERAL then shows the DEVELOPER rows, GPU LOG and PERFORMANCE LOG. Taps more than 2 s apart start over.
constexpr int kDevTaps = 10;
constexpr int kDevCreditId = 0;  // kCreditNames[0] = "N Yoga P"
int g_dev_taps = 0;
std::chrono::steady_clock::time_point g_dev_tap_at{}, g_dev_msg_at{};
bool g_dev_msg_on = false;

void DevTap() {
    const auto now = std::chrono::steady_clock::now();
    if (now - g_dev_tap_at > std::chrono::seconds(2)) g_dev_taps = 0;
    g_dev_tap_at = now;
    if (++g_dev_taps < kDevTaps) return;
    g_dev_taps = 0;
    game::Options& o = game::Opt();
    o.dev_mode = !o.dev_mode;
    if (!o.dev_mode) {  // closing the mode turns its logs off
        o.gpu_log = false;
        o.perf_log = false;
        o.hud_skip = false;
    }
    g_dev_msg_on = o.dev_mode;
    g_dev_msg_at = now;
    Changed();
}

// what the credit shows: its name, the taps left once there are a few, then DEVELOPER ON / OFF for a moment
std::string CreditText(int id) {
    std::string name = kCreditNames[id];
    if (id != kDevCreditId) return name;
    const auto now = std::chrono::steady_clock::now();
    if (g_dev_msg_at.time_since_epoch().count() && now - g_dev_msg_at < std::chrono::seconds(3))
        return g_dev_msg_on ? "DEVELOPER ON" : "DEVELOPER OFF";
    if (g_dev_taps >= 3 && now - g_dev_tap_at <= std::chrono::seconds(2))
        return name + "  (" + std::to_string(kDevTaps - g_dev_taps) + ")";
    return name;
}

// the role left, the name right-aligned at the row's end
void InfoRow(const Row& r) {
    RowBox box = MeasureRow();
    RowLabel(box, r.label);
    if (r.id >= 0 && r.id < int(std::size(kCreditNames))) {
        const std::string name = CreditText(r.id);
        float x = box.row_x + box.row_w - ImGui::CalcTextSize(name.c_str()).x - ImGui::GetStyle().ItemInnerSpacing.x;
        ImGui::SetCursorPos(ImVec2(x, box.row_y));
        ImGui::AlignTextToFramePadding();
        ImGui::PushStyleColor(ImGuiCol_Text, kHeading);
        ImGui::TextUnformatted(name.c_str());
        ImGui::PopStyleColor();
        if (r.id == kDevCreditId) {
            // an invisible button over the whole row takes the taps
            ImGui::SetCursorPos(ImVec2(box.row_x, box.row_y));
            ImGui::PushID("devtap");
            if (ImGui::InvisibleButton("##devtap", ImVec2(box.row_w, box.row_h))) DevTap();
            ImGui::PopID();
        }
    }
    EndRow(box);
}

void KeyRow(const Row& r) {
    int cleared = -1;
    int box = BindRow(r.label, KeyBoxes(size_t(r.id)), g_capture == r.id ? g_capture_slot : -1, cleared);
    // a Delete that answered a capture is no clear
    if (cleared >= 0 && CaptureFree()) input::Bind(size_t(r.id), 0, cleared);
    if (box < 0 || !CaptureFree()) return;
    g_capture_slot = box;
    g_capture = r.id;
    g_capture_armed = false;
}

// the bound input, else the mapping's; a clear goes back to the mapping
void PadRow(const Row& r) {
    size_t count = 0;
    const input::Action& action = input::PadActions(&count)[r.id];
    std::string bound = input::PadBinding(size_t(r.id));
    int cleared = -1;
    int box = BindRow(r.label, {bound.empty() ? action.defaults : bound}, g_pad_capture == r.id ? 0 : -1, cleared,
                      "PRESS A BUTTON");
    if (cleared >= 0 && CaptureFree()) input::PadBind(size_t(r.id), "");
    if (box < 0 || !CaptureFree()) return;
    g_pad_capture = r.id;
    g_pad_capture_armed = false;
    g_pad_capture_since = std::chrono::steady_clock::now();
}

void DrawRows(int page) {
    if (page == kMorePage) {
        DrawMoreGames();
        return;
    }
    size_t count = 0;
    const Row* list = rows::Page(page, &count);
    for (size_t i = 0; i < count; i++) {
        const Row& r = list[i];
        if (r.kind == Kind::Heading) {
            if (r.id == kCheatNote) TelegramNote();
            else if (i) Section(r.label);  // 0.6.48: the first heading is the tab's own, left out as in the picture
        }
        else if (r.kind == Kind::Value) ValueRow(r);
        else if (r.kind == Kind::Link) LinkRow(r);
        else if (r.kind == Kind::Info) InfoRow(r);
        else if (r.kind == Kind::PadBind) PadRow(r);
        else KeyRow(r);
    }
}

void Defaults() {
    g_capture = -1;
    g_pad_capture = -1;
    RestoreDefaults(g_page);
}

bool g_music_tab = false;

const char* TabName(int page) { return page == kTouchPage ? "CONTROLS" : kPages[page]; }

// the panel's pages, one plate each in a line, the open one red
void DrawTitle() {
    constexpr int kShown = kMorePage + 1;  // GRAPHICS to MORE GAMES
    float x = 117;
    {  // the white pill behind all the tabs
        float total = 0;
        for (int i = 0; i < kShown; i++)
            if (i != kKeyboardPage) total += TextWidth(Ui(TabName(i)).c_str(), kTabText) / g_art_s + 33 + 13.5f;
        total -= 13.5f;
        ImGui::GetWindowDrawList()->AddRectFilled(At(x - 10, 74), At(x + total + 10, 128), IM_COL32(250, 250, 252, 255), 27 * g_art_s);
    }
    auto tab = [&](const char* label, bool open) {
        const std::string text = Ui(label);
        const float w = TextWidth(text.c_str(), kTabText) / g_art_s + 33;
        ImGui::SetCursorScreenPos(At(x, 83));
        const bool pressed = ImGui::InvisibleButton(label, ImVec2(w * g_art_s, 36 * g_art_s));
        if (open) ImGui::GetWindowDrawList()->AddRectFilled(At(x - 4, 79), At(x + w + 4, 123), IM_COL32(226, 58, 74, 255), 22 * g_art_s);
        ArtText(x + w * 0.5f, 101, kTabText, open ? IM_COL32_WHITE : IM_COL32(24, 24, 28, 255), text.c_str(), true);
        x += w + 13.5f;
        return pressed;
    };
    for (int i = 0; i < kShown; i++) {
        if (i == kKeyboardPage) continue;  // 0.6.26: never asked for; no tab. .devbug39: the GAMEPAD tab is back (the player's request: map the gamepad)
        if (tab(TabName(i), !g_music_tab && g_page == i)) {
            g_music_tab = false;
            g_page = i;
            g_capture = -1;
            g_pad_capture = -1;
        }
    }
    // 0.6.27: no MY MUSIC tab (never asked for); g_music_tab stays false, DrawMusic is kept but never shown
}

// My Music: what plays and how, then every song in the folder, with a tap to play it, where it may play and its place in the list
void DrawMusic(float em) {
    using namespace music;
    if (!HasSongs()) {
        ImGui::TextWrapped("No songs. Put sound files in PrdnID/Street2/music and open the game again.");
        return;
    }
    float button = em * 7;
    bool mine = Source() == kMyMusic;
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Plays");
    ImGui::SameLine(em * 5);
    if (ImGui::Button(mine ? "My Music" : "EA Trax", ImVec2(button, 0))) SetSource(mine ? kEaTrax : kMyMusic);
    ImGui::SameLine();
    if (ImGui::Button(Shuffle() ? "Random" : "Sequential", ImVec2(button, 0))) SetShuffle(!Shuffle());
    ImGui::SameLine();
    if (ImGui::Button("Next", ImVec2(button, 0))) Next();
    ImGui::Separator();
    static const char* const kModeNames[] = {"Off", "Menus", "Racing", "All"};
    std::vector<Entry> list = List();
    int current = Current();
    float row_end = ImGui::GetContentRegionAvail().x;
    float mode_w = em * 5, arrow_w = em * 2.2f, spacing = ImGui::GetStyle().ItemSpacing.x;
    float side = mode_w + arrow_w * 2 + spacing * 3;
    for (size_t i = 0; i < list.size(); i++) {
        ImGui::PushID(int(i));
        const Song& song = list[i].song;
        std::string name = std::to_string(i + 1) + "  " + song.title;
        if (!song.artist.empty()) name += " - " + song.artist;
        if (mine && int(i) == current) ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 214, 90, 255));
        if (ImGui::Selectable(name.c_str(), false, ImGuiSelectableFlags_None, ImVec2(row_end - side, ImGui::GetFrameHeight()))) PlayNow(i);
        if (mine && int(i) == current) ImGui::PopStyleColor();
        ImGui::SameLine(row_end - side + spacing);
        if (ImGui::Button(kModeNames[list[i].mode & 3], ImVec2(mode_w, 0))) SetMode(i, uint8_t((list[i].mode + 1) & 3));
        ImGui::SameLine();
        if (ImGui::Button("^", ImVec2(arrow_w, 0))) Move(i, -1);
        ImGui::SameLine();
        if (ImGui::Button("v", ImVec2(arrow_w, 0))) Move(i, 1);
        ImGui::PopID();
    }
}

// the hint line, then the credit on the left and Accept and Defaults on the right
void DrawFooter() {
    const char* hint = "";
    if (g_capture >= 0) hint = "Press a key or mouse button to bind, Escape cancels";
    else if (g_pad_capture >= 0) hint = "Press a button on the controller to bind, wait 5 seconds to cancel";
    ArtText(114, 536, 26, ImGui::GetColorU32(kDim), Ui(hint, false).c_str(), false);
    // judul port beserta nomor versinya (menggantikan "Port by PrdnID" dan chip versi)
    ArtText(114, 579, kCreditText, IM_COL32(244, 244, 246, 255), "Fifa Street 2 PRDN Team (" APP_VERSION_FULL ")", false);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGui::SetCursorScreenPos(At(860, 557));
    if (ImGui::InvisibleButton("##accept", ImVec2(171 * g_art_s, 41 * g_art_s))) ToggleMenu();
    const bool accept_down = ImGui::IsItemActive();
    dl->AddRect(At(858, 555), At(1033, 600), accept_down ? IM_COL32(170, 170, 178, 255) : IM_COL32(120, 120, 128, 255), 22 * g_art_s, 0, std::max(1.5f, 2 * g_art_s));
    ArtText(945.5f, 578, kButtonText, IM_COL32_WHITE, Ui("ACCEPT").c_str(), true);
    if (g_music_tab) return;
    ImGui::SetCursorScreenPos(At(1050, 557));
    if (ImGui::InvisibleButton("##defaults", ImVec2(174 * g_art_s, 41 * g_art_s))) Defaults();
    dl->AddRectFilled(At(1049, 555), At(1226, 600), ImGui::IsItemActive() ? IM_COL32(190, 40, 58, 255) : kRedU, 22 * g_art_s);
    ArtText(1137, 578, kButtonText, IM_COL32_WHITE, Ui("DEFAULTS").c_str(), true);
}

// The rows a finger drags up or down scroll with it, as a phone's lists do: the row it came down on is let go, so the
// drag presses nothing. A drag of the scrollbar itself stays the scrollbar's.
void DragScroll() {
    static bool dragging = false;
    const ImGuiIO& io = ImGui::GetIO();
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        dragging = false;
        return;
    }
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (!dragging) {
        bool touch = io.MouseSource == ImGuiMouseSource_TouchScreen;
        bool inside = window->Rect().Contains(io.MouseClickedPos[ImGuiMouseButton_Left]);
        bool scrollbar = ImGui::GetActiveID() == ImGui::GetWindowScrollbarID(window, ImGuiAxis_Y);
        float moved = std::fabs(ImGui::GetMouseDragDelta(ImGuiMouseButton_Left, 0.0f).y);
        dragging = touch && inside && !scrollbar && moved > ImGui::GetFontSize() * 0.6f;
        if (!dragging) return;
    }
    ImGui::SetScrollY(ImGui::GetScrollY() - io.MouseDelta.y);
    ImGui::ClearActiveID();
}

void PasswordKey(char key) {
    g_pw_wrong = false;
    if (g_pw_input.size() < kPasswordLen) g_pw_input += key;
    if (g_pw_input.size() < kPasswordLen) return;
    if (g_pw_input == kUnlockPassword) {
        game::Opt().cheat_code_ok = true;
        if (bool* unlock = UnlockFlag(g_pw_row)) *unlock = true;
        g_pw_ask = false;
        Changed();
    } else {
        g_pw_wrong = true;
    }
    g_pw_input.clear();
}

// keypad angka di atas panel; u = satu piksel gambar panel
void DrawPassword(float u) {
    constexpr const char* kId = "##password";
    if (g_pw_ask && !ImGui::IsPopupOpen(kId)) ImGui::OpenPopup(kId);
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20 * u, 20 * u));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, IM_COL32(20, 20, 24, 245));
    constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::BeginPopupModal(kId, nullptr, kFlags)) {
        const ImVec2 key(110 * u, 62 * u);
        const float wide = 3 * key.x + 2 * ImGui::GetStyle().ItemSpacing.x;
        const std::string title = Ui(g_pw_wrong ? "WRONG PASSWORD" : "ENTER PASSWORD");
        ImGui::TextUnformatted(title.c_str());
        std::string dots;
        for (size_t i = 0; i < kPasswordLen; i++) dots += i < g_pw_input.size() ? "* " : "- ";
        ImGui::TextUnformatted(dots.c_str());
        // 0.2.8 (permintaan pengguna): kode hanya dibagikan di Telegram
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + wide);
        ImGui::TextUnformatted("Kode Hanya Tersedia Di Telegram");
        ImGui::PopTextWrapPos();
        if (ImGui::Button("GABUNG", ImVec2(wide, key.y))) SDL_OpenURL(kTelegramUrl);
        for (int i = 0; i < 12; i++) {
            // 1..9, lalu hapus, 0, batal
            const char digit = i < 9 ? char('1' + i) : i == 10 ? '0' : 0;
            const std::string label = digit ? std::string(1, digit) : i == 9 ? std::string("<") : std::string("X");
            if (i % 3) ImGui::SameLine();
            if (ImGui::Button(label.c_str(), key)) {
                if (digit) PasswordKey(digit);
                else if (i == 9) { if (!g_pw_input.empty()) g_pw_input.pop_back(); }
                else g_pw_ask = false;
            }
        }
        for (int d = 0; d <= 9; d++) {  // keyboard fisik
            if (ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_0 + d), false) || ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_Keypad0 + d), false))
                PasswordKey(char('0' + d));
        }
        ImGui::Dummy(ImVec2(wide, 0));
        if (!g_pw_ask) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}

void DrawPanel() {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    // 0.1.6: the settings panel in its picture's face (the fps counter and the rest keep the game's)
    ImFont* face = ui::BoldFont() ? ui::BoldFont() : ui::PlainFont();
    if (face) ImGui::PushFont(face);
    const float base = ImGui::GetFontSize();
    // the whole picture on screen, centred, its splats just inside the edges
    g_art_s = std::min(vp->Size.x / kArtW, vp->Size.y / kArtH) * 0.98f;
    g_art_o = ImVec2(vp->Pos.x + (vp->Size.x - kArtW * g_art_s) * 0.5f, vp->Pos.y + (vp->Size.y - kArtH * g_art_s) * 0.5f);
    const float u = g_art_s, em = kRowText * u;  // one picture pixel; the rows' text size
    // the whole screen: taps beside the board don't reach the game
    ImGui::SetNextWindowPos(vp->Pos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(vp->Size, ImGuiCond_Always);
    for (const auto& [col, color] : kPanelColors) ImGui::PushStyleColor(col, color);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7 * u);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 8 * u);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, 2.0f * em);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 6 * u);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(5 * u, (kRowH - kRowText) * 0.5f * u));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(7 * u, kRowGap * u));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(10 * u, 4 * u));
    constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar;
    if (ImGui::Begin("##settings", nullptr, kFlags)) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        // set_bg.png is the board alone on a transparent ground, so the game stays visible around it
        dl->AddRectFilled(At(80, 55), At(1260, 640), kGlassFill, 30 * u);
        dl->AddRect(At(80, 55), At(1260, 640), kGlassEdge, 30 * u, 0, std::max(1.5f, 2 * u));
        ImGui::SetWindowFontScale(em / base);
        DrawTitle();
        ImGui::SetCursorScreenPos(At(kRowLeft, 140));  // 2026-12-18: lowered from 127, the first row touched the tab pill (ends at 128)
        ImGui::BeginChild("##rows", ImVec2(1132 * u, (kRowH * 9 + kRowGap * 8) * u), ImGuiChildFlags_NavFlattened);
        g_hovered_box = -1;
        if (g_music_tab) DrawMusic(em);
        else DrawRows(g_page);
        DragScroll();
        ImGui::EndChild();
        DrawFooter();
        DrawPassword(u);
    }
    ImGui::End();
    ImGui::PopStyleVar(10);
    ImGui::PopStyleColor(int(std::size(kPanelColors)));
    if (face) ImGui::PopFont();
}

// the window's display's refresh rate, 0 when unreadable
uint32_t RefreshRate() {
    SDL_Window* w = static_cast<SDL_Window*>(Window());
    const SDL_DisplayMode* m = SDL_GetCurrentDisplayMode(w ? SDL_GetDisplayForWindow(w) : SDL_GetPrimaryDisplay());
    return m && m->refresh_rate > 1 ? uint32_t(std::lround(m->refresh_rate)) : 0;
}

// as app::Pace, at this cap
void PaceAt(uint32_t cap) {
    using clock = std::chrono::steady_clock;
    static clock::time_point next = clock::now();
    auto now = clock::now();
    if (!cap) {
        next = now;
        return;
    }
    auto period = std::chrono::nanoseconds(1000000000ull / cap);
    next += period;
    if (next < now - period) next = now;
    auto wake = next - std::chrono::microseconds(500);
    if (clock::now() < wake) std::this_thread::sleep_until(wake);
    while (clock::now() < next) std::this_thread::yield();
    game::BeatPublish(period);
}

}  // namespace

void PaceFrame() {
    if (Get().fps_cap != kFpsCapRefresh) {
        Pace();
        return;
    }
    // a few under, so a variable refresh display stays in its range and vsync never waits a whole refresh
    constexpr uint32_t kRefreshMargin = 3;
    uint32_t rate = RefreshRate();
    PaceAt(rate > kRefreshMargin ? rate - kRefreshMargin : 0);
}

const rows::Row* rows::Page(int page, size_t* count) {
    if (page == kKeyboardPage) {
        *count = InputRows().size();
        return InputRows().data();
    }
    if (page == kControllerPage) {
        *count = PadRows().size();
        return PadRows().data();
    }
    if (page == kTouchPage) {
        if (touch::ControlThemeShown() && touch::ControlThemeCustom()) {
            *count = std::size(kTouchCustomRows);
            return kTouchCustomRows;
        }
        if (touch::ControlThemeShown()) {
            *count = std::size(kTouchModernRows);
            return kTouchModernRows;
        }
        *count = std::size(kTouchRows);
        return kTouchRows;
    }
    if (page == kGeneralPage) {
        if (game::Opt().dev_mode) {
            *count = std::size(kGeneralDevRows);
            return kGeneralDevRows;
        }
        *count = std::size(kGeneralRows);
        return kGeneralRows;
    }
    if (page == kCreditsPage) {
        *count = std::size(kCreditRows);
        return kCreditRows;
    }
    if (page == kCheatsPage) {
        *count = std::size(kCheatRows);
        return kCheatRows;
    }
    if (page == kMorePage) {  // digambar sendiri (DrawMoreGames)
        *count = 0;
        return nullptr;
    }
    if (page == kSettingsPage && game::Opt().graphics_quality >= game::kQualityCustom) {
        *count = std::size(kGraphicsCustomRows);
        return kGraphicsCustomRows;
    }
    *count = std::size(kGraphicsRows);
    return kGraphicsRows;
}

int rows::PageCount() { return int(std::size(kPages)); }

const char* rows::PageName(int page) { return page >= 0 && page < rows::PageCount() ? kPages[page] : ""; }

std::string rows::Label(const Row& r) { return Ui(r.label); }

std::string rows::Value(const Row& r, int step) {
    switch (r.kind) {
        case Kind::Heading:
            return "";
        case Kind::Value:
            return Ui(RowText(r.id, step));
        case Kind::Link:
            return Ui("OPEN");
        case Kind::Info:
            return r.id >= 0 && r.id < int(std::size(kCreditNames)) ? CreditText(r.id) : "";
        case Kind::Bind: {
            if (g_capture == r.id) return Ui("PRESS A KEY");
            std::vector<std::string> keys = KeyBoxes(size_t(r.id));
            std::string text = keys[0] == kUnbound ? Ui(kUnbound) : keys[0];
            if (!keys[1].empty()) text += " / " + keys[1];
            return text;
        }
        case Kind::PadBind: {
            if (g_pad_capture == r.id) return Ui("PRESS A BUTTON");
            size_t count = 0;
            std::string bound = input::PadBinding(size_t(r.id));
            return bound.empty() ? input::PadActions(&count)[r.id].defaults : bound;
        }
    }
    return "";
}

void rows::Activate(const Row& r) {
    if (r.kind == Kind::Info && r.id == kDevCreditId) {
        DevTap();  // 0.2.6: ten taps on "N Yoga P"
    } else if (r.kind == Kind::Link) {
        if (r.id == kTouchEdit) touch::EditLayout();
        else if (r.id == kThemeUploadAttack) host::PickThemeAttack();
        else if (r.id == kThemeUploadDefend) host::PickThemeDefend();
        else if (r.id == kThemeUploadDpad) host::PickThemeDpad();
        else if (r.id == kThemeExample) host::DownloadThemeExample();
        else if (r.id == kCheckUpdates) host::CheckForUpdates();
        else if (r.id == kReportBug) host::ReportBug();
        else if (r.id == kCheatOpen) OpenCheats();
    } else if (r.kind == Kind::Bind && g_capture < 0 && g_pad_capture < 0) {
        g_capture_slot = 0;
        g_capture_armed = false;
        g_pad_capture_since = std::chrono::steady_clock::now();
        g_capture = r.id;
    } else if (r.kind == Kind::PadBind && g_capture < 0 && g_pad_capture < 0) {
        g_pad_capture_armed = false;
        g_pad_capture_since = std::chrono::steady_clock::now();
        g_pad_capture = r.id;
    }
}

// as PollCapture and PollPadCapture without the panel: the key or button that started the wait comes up first, Escape
// or kPadCaptureTimeout gives up
bool rows::PollBinding() {
    using Clock = std::chrono::steady_clock;
    static std::string candidate;
    static Clock::time_point first_press{};

    if ((g_capture >= 0 || g_pad_capture >= 0) &&
        (input::PressedKey() == VK_ESCAPE ||
         Clock::now() - g_pad_capture_since > kPadCaptureTimeout)) {
        candidate.clear();
        rows::CancelBinding();
        return true;
    }

    if (g_capture >= 0) {
        const int key = input::PressedKey();
        if (!g_capture_armed) {
            g_capture_armed =
                !key && input::PressedPadInput().empty();
            return false;
        }
        if (!key) return false;
        input::Bind(size_t(g_capture.load()), key, g_capture_slot);
        g_capture = -1;
        return true;
    }

    if (g_pad_capture >= 0) {
        const std::string source = input::PressedPadInput();

        if (!g_pad_capture_armed) {
            candidate.clear();
            g_pad_capture_armed = source.empty();
            return false;
        }

        if (candidate.empty()) {
            if (source.empty()) return false;
            candidate = source;
            first_press = Clock::now();
        }

        // Logical trigger wins over the first raw sample.
        // Otherwise retain the first input rather than chasing noise.
        const bool trigger =
            source == "trigger left" || source == "trigger right";
        const bool already_trigger =
            candidate == "trigger left" || candidate == "trigger right";

        if (trigger && !already_trigger)
            candidate = source;

        if (Clock::now() - first_press <
            std::chrono::milliseconds(100))
            return false;

        input::PadBind(size_t(g_pad_capture.load()), candidate);
        candidate.clear();
        g_pad_capture = -1;
        return true;
    }

    candidate.clear();
    return false;
}

void rows::CancelBinding() {
    g_capture = -1;
    g_pad_capture = -1;
}

void rows::Defaults(int page) {
    g_capture = -1;
    g_pad_capture = -1;
    RestoreDefaults(page);
}

bool MenuOpen() { return g_open.load(std::memory_order_relaxed); }

bool Capturing() { return g_capture >= 0 || g_pad_capture >= 0; }

void ToggleMenu() {
    bool open = !MenuOpen();
    g_open.store(open, std::memory_order_relaxed);
    g_capture = -1;
    g_pad_capture = -1;
    g_pw_ask = false;
    if (open) input::ReleaseCursor();
}

// 0.2.11 (the player's request): the FPS overlay in two looks, SIMPLE and STREET, after the player's two reference pictures
// (tools/ref/perf_simple.jpg and perf_street.jpg, 1344x756; the art comes from tools/perf_panel_art.py). Every place below is in
// those pictures' pixels and one factor (PerfSpace::k) brings them to the screen. Both sit top centre, touching the screen's top.
namespace {

struct PerfSpace {
    ImVec2 o;
    float k;
    ImVec2 P(float x, float y) const { return ImVec2(o.x + x * k, o.y + y * k); }
};

// the next letter of a UTF-8 text (the degree sign is two bytes); returns the bytes taken
int PerfLetter(const char* p, char (&letter)[5]) {
    const unsigned char c = static_cast<unsigned char>(*p);
    const int want = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
    int got = 0;
    while (got < want && p[got]) {
        letter[got] = p[got];
        got++;
    }
    letter[got] = 0;
    return got;
}

// a text's width at this size; track is the space added after each letter (none after the last)
float PerfWidth(ImFont* font, float size, const char* text, float track) {
    float w = 0;
    for (const char* p = text; *p;) {
        char letter[5];
        p += PerfLetter(p, letter);
        w += font->CalcTextSizeA(size, FLT_MAX, 0, letter).x + track;
    }
    return text[0] ? w - track : 0.0f;
}

// a text with its left edge and its BASELINE at `at`, letter by letter so that track can tighten it
void PerfText(ImDrawList* dl, ImFont* font, float size, ImVec2 at, ImU32 colour, const char* text, float track) {
    const float top = at.y - font->Ascent * size / font->FontSize;
    float x = at.x;
    for (const char* p = text; *p;) {
        char letter[5];
        p += PerfLetter(p, letter);
        dl->AddText(font, size, ImVec2(x, top), colour, letter);
        x += font->CalcTextSizeA(size, FLT_MAX, 0, letter).x + track;
    }
}

// the same with a soft glow of its own colour round it (the pictures' numbers glow)
void PerfGlowText(ImDrawList* dl, ImFont* font, float size, ImVec2 at, ImU32 colour, const char* text, float track, float radius) {
    const ImU32 rgb = colour & 0x00FFFFFFu;
    for (int ring = 0; ring < 2; ring++) {
        const float r = radius * (ring + 1) * 0.5f;
        const ImU32 glow = rgb | (ring == 0 ? 34u : 12u) << 24;
        for (int i = 0; i < 8; i++) {
            const float a = float(i) * 0.7853982f;
            PerfText(dl, font, size, ImVec2(at.x + std::cos(a) * r, at.y + std::sin(a) * r), glow, text, track);
        }
    }
    PerfText(dl, font, size, at, colour, text, track);
}

// the resolution as a name; a screen wider than 16:9 gets the "+" the phone makers add (2400x1080 is "FHD+")
const char* PerfResolution(char (&text)[16]) {
    const app::Mode out = Output();
    const uint32_t lines = game::TargetLines(std::max(out.height, 1u));
    const bool wide = uint64_t(out.width) * 100 > uint64_t(out.height) * 185;
    switch (lines) {
        case 2160: return "4K";
        case 1440: return wide ? "QHD+" : "QHD";
        case 1080: return wide ? "FHD+" : "FHD";
        case 720: return wide ? "HD+" : "HD";
        default: std::snprintf(text, sizeof(text), "%up", lines); return text;
    }
}

// the five columns' texts, in the pictures' order: FPS, RES, SUHU, GPU, CPU
struct PerfTexts {
    char fps[8], res[16], temp[12], gpu[8], cpu[8];
    const char* Column(int i) const { return i == 0 ? fps : i == 1 ? res : i == 2 ? temp : i == 3 ? gpu : cpu; }
};
PerfTexts MakePerfTexts(double fps, float cpu, float gpu, float bat) {
    PerfTexts t;
    std::snprintf(t.fps, sizeof(t.fps), "%d", int(std::clamp(fps + 0.5, 0.0, 999.0)));
    char scratch[16];
    std::snprintf(t.res, sizeof(t.res), "%s", PerfResolution(scratch));
    if (bat < 0) std::snprintf(t.temp, sizeof(t.temp), "--\xC2\xB0" "C"); else std::snprintf(t.temp, sizeof(t.temp), "%.0f\xC2\xB0" "C", bat);
    if (gpu < 0) std::snprintf(t.gpu, sizeof(t.gpu), "--"); else std::snprintf(t.gpu, sizeof(t.gpu), "%.0f%%", gpu);
    if (cpu < 0) std::snprintf(t.cpu, sizeof(t.cpu), "--"); else std::snprintf(t.cpu, sizeof(t.cpu), "%.0f%%", cpu);
    return t;
}

// both pictures' columns, by their middles
constexpr float kPerfMid[5] = {373.0f, 571.0f, 778.0f, 983.0f, 1191.0f};

// SIMPLE: a dark rounded bar with the PRDN TEAM box, grey labels over coloured numbers, thin dividers
void DrawSimpleOverlay(double fps, float cpu, float gpu, float bat) {
    ImFont* value = ui::PerfFont(0);
    ImFont* label = ui::PerfFont(0);
    if (!value || !label) return;  // before the atlas is built
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float k = screen.y * 0.065f / 186.0f;  // the bar is 6.5% of the screen's height: above and between the score boards
    const PerfSpace S{ImVec2(screen.x * 0.5f - 671.5f * k, -285.0f * k), k};  // the bar's top edge on the screen's top
    const PerfTexts texts = MakePerfTexts(fps, cpu, gpu, bat);

    dl->AddRectFilled(S.P(27, 285), S.P(1316, 471), IM_COL32(37, 39, 45, 235), 46.0f * k);
    dl->AddRect(S.P(27, 285), S.P(1316, 471), IM_COL32(94, 97, 105, 255), 46.0f * k, 0, std::max(1.0f, 4.0f * k));
    for (const float x : {470.0f, 672.0f, 882.0f, 1085.0f}) dl->AddRectFilled(S.P(x - 1.5f, 331), S.P(x + 1.5f, 425), IM_COL32(92, 95, 103, 255));
    touch::DrawArtImage(dl, "perf_sm_badge", S.P(44, 304), S.P(275, 453));

    constexpr const char* kLabel[5] = {"FPS", "RES", "TEMP", "GPU", "CPU"};
    constexpr ImU32 kColour[5] = {IM_COL32(110, 214, 220, 255), IM_COL32(214, 176, 252, 255), IM_COL32(255, 135, 100, 255),
                                  IM_COL32(146, 194, 253, 255), IM_COL32(255, 214, 90, 255)};
    for (int i = 0; i < 5; i++) {
        const char* v = texts.Column(i);
        PerfText(dl, label, 34.0f * k, S.P(kPerfMid[i] - PerfWidth(label, 34.0f, kLabel[i], 0.0f) * 0.5f, 356.0f),
                 IM_COL32(172, 174, 180, 255), kLabel[i], 0.0f);
        PerfText(dl, value, 72.0f * k, S.P(kPerfMid[i] - PerfWidth(value, 72.0f, v, -1.0f) * 0.5f, 423.0f), kColour[i], v, -1.0f * k);
    }
}

// STREET: the graffiti metal plate (picture: PRDN TEAM, labels, dividers) with the glowing numbers on it
void DrawStreetOverlay(double fps, float cpu, float gpu, float bat) {
    ImFont* value = ui::PerfFont(1);
    if (!value) return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float k = screen.y * 0.065f / 184.0f;  // the same size as SIMPLE
    const PerfSpace S{ImVec2(screen.x * 0.5f - 671.0f * k, -286.0f * k), k};
    const PerfTexts texts = MakePerfTexts(fps, cpu, gpu, bat);

    if (!touch::DrawArtImage(dl, "perf_st_plate", S.P(27, 286), S.P(1315, 470))) return;
    constexpr ImU32 kColour[5] = {IM_COL32(56, 232, 244, 255), IM_COL32(252, 66, 178, 255), IM_COL32(255, 84, 34, 255),
                                  IM_COL32(54, 166, 250, 255), IM_COL32(255, 200, 48, 255)};
    for (int i = 0; i < 5; i++) {
        const char* v = texts.Column(i);
        PerfGlowText(dl, value, 74.0f * k, S.P(kPerfMid[i] - PerfWidth(value, 74.0f, v, -2.0f) * 0.5f, 424.0f), kColour[i], v,
                     -2.0f * k, 5.0f * k);
    }
}

}  // namespace

// the overlay, in a match only: STREET the metal plate, SIMPLE the dark bar, OFF none
void DrawFpsCounter(double fps) {
    const game::Options& o = game::Opt();
    if (o.fps_overlay >= 2 || MenuOpen() || !game::InMatch() || game::MatchPaused()) return;  // 2: OFF
    host::SamplePerf();
    const float cpu = host::CpuLoad(), gpu = host::GpuLoad(), bat = host::BatteryTemp();
    if (o.fps_overlay == 1) DrawSimpleOverlay(fps, cpu, gpu, bat);
    else DrawStreetOverlay(fps, cpu, gpu, bat);
}

void DrawUi(double fps) {
    DrawFpsCounter(fps);
    game::DrawCinematicHud();
    game::DrawReplayHud();
    ImGuiIO& io = ImGui::GetIO();
    if (MenuOpen()) io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;
    else io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    io.KeyRepeatRate = 0.1f;  // held arrows step ten times a second, ImGui's twenty is too fast for settings
    // scale the font with the output height: a phone's dense screen reads 13 px text at 540 rows to the height, the
    // game's font (native/ui.cpp, taller) brought to that size
    float base = io.Fonts->Fonts.empty() ? 13.0f : io.Fonts->Fonts[0]->FontSize;
    io.FontGlobalScale = std::max(1.0f, io.DisplaySize.y / 540.0f) * 13.0f / base;
    if (MenuOpen()) {
        PollCapture();
        PollPadCapture();
        DrawPanel();
    }
}

}  // namespace app

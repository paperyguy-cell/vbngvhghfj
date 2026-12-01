#include "UI/Menu.hpp"
#include "UI/Theme.hpp"
#include "Core/Module.hpp"
#include "Core/State.hpp"
#include <imgui-cocos.hpp>
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>

#ifdef GEODE_IS_WINDOWS
#include <Windows.h>
#endif

using namespace geode::prelude;

namespace mh {

namespace {
using ExtraList = std::array<std::vector<ExtraDraw>, static_cast<size_t>(Win::COUNT)>;
ExtraList& extras() {
    static ExtraList s;
    return s;
}
} // namespace

void addWindowExtra(Win w, ExtraDraw draw) {
    extras()[static_cast<size_t>(w)].push_back(std::move(draw));
}

namespace ui {
namespace {

constexpr float kRowH = 24.f;

float  g_anim = 0.f;                 // 0 = hidden, 1 = fully open (0.12s fade)
char   g_filter[64] = "";
Option* g_bindingOpt = nullptr;      // Key option waiting for a keypress
bool   g_bindingMenu = false;        // menu key waiting for a keypress
bool   g_wasOpen = false;

struct WinDef { Win w; const char* title; float width; };
constexpr WinDef kWins[] = {
    {Win::Bypass,  "Bypass",            210.f},
    {Win::Player,  "Player",            210.f},
    {Win::Visuals, "Visuals",           210.f},
    {Win::Labels,  "Labels & HUD",      210.f},
    {Win::Creator, "Creator",           210.f},
    {Win::Replay,  "Replay & Recorder", 230.f},
};

// ---- helpers ------------------------------------------------------------------------------------

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}

ImVec4 accentV(float a = 1.f) { return {accent[0], accent[1], accent[2], a}; }
ImU32  u32(ImVec4 v) { return ImGui::ColorConvertFloat4ToU32(v); }
ImVec4 withA(ImVec4 v, float a) { v.w *= a; return v; }

std::string keyName(float v) {
    int k = (int)v;
    return k == 0 ? "None" : ImGui::GetKeyName((ImGuiKey)k);
}

std::string valueText(Option const& o) {
    char buf[64];
    switch (o.kind) {
        case Option::Kind::Float: std::snprintf(buf, sizeof buf, o.fmt.c_str(), o.value); return buf;
        case Option::Kind::Int:   std::snprintf(buf, sizeof buf, o.fmt.c_str(), (int)o.value); return buf;
        case Option::Kind::Choice: {
            size_t i = std::min<size_t>((size_t)o.value, o.choices.empty() ? 0 : o.choices.size() - 1);
            return o.choices.empty() ? "" : o.choices[i];
        }
        default: return "";
    }
}

// Small gear drawn with the draw list so it needs no icon font.
void drawGear(ImDrawList* dl, ImVec2 c, ImU32 col) {
    dl->AddCircle(c, 3.5f, col, 12, 1.5f);
    for (int i = 0; i < 8; i++) {
        float a = i * 3.14159265f / 4.f;
        float cx = std::cos(a), cy = std::sin(a);
        dl->AddLine({c.x + cx * 4.5f, c.y + cy * 4.5f}, {c.x + cx * 6.5f, c.y + cy * 6.5f}, col, 2.f);
    }
}

// ---- one option widget --------------------------------------------------------------------------

bool drawOption(Option& o) {
    using K = Option::Kind;
    bool changed = false;
    float w = ImGui::GetContentRegionAvail().x - 8.f;
    ImGui::PushID(o.key.c_str());
    ImGui::SetNextItemWidth(w);

    switch (o.kind) {
        case K::Float: {
            std::string f = o.label + ": " + o.fmt;
            changed = ImGui::SliderFloat("##v", &o.value, o.min, o.max, f.c_str(),
                                         o.log ? ImGuiSliderFlags_Logarithmic : ImGuiSliderFlags_None);
            break;
        }
        case K::Int: {
            std::string f = o.label + ": " + o.fmt;
            int v = (int)o.value;
            changed = ImGui::SliderInt("##v", &v, (int)o.min, (int)o.max, f.c_str());
            if (changed) o.value = (float)v;
            break;
        }
        case K::Bool: {
            bool b = o.value > 0.5f;
            changed = ImGui::Checkbox(o.label.c_str(), &b);
            if (changed) o.value = b ? 1.f : 0.f;
            break;
        }
        case K::Choice: {
            std::string preview = o.label + ": " + valueText(o);
            if (ImGui::BeginCombo("##c", preview.c_str())) {
                for (size_t i = 0; i < o.choices.size(); i++) {
                    bool sel = (size_t)o.value == i;
                    if (ImGui::Selectable(o.choices[i].c_str(), sel)) {
                        o.value = (float)i;
                        changed = true;
                    }
                }
                ImGui::EndCombo();
            }
            break;
        }
        case K::Key: {
            bool binding = g_bindingOpt == &o;
            std::string t = o.label + ": " + (binding ? "press a key..." : keyName(o.value));
            if (ImGui::Button(t.c_str(), {w, 0.f})) g_bindingOpt = &o;
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) { // right click clears the binding
                o.value = 0.f;
                changed = true;
            }
            break;
        }
    }
    ImGui::PopID();
    return changed;
}

// ---- expandable options panel (animated height) -------------------------------------------------

void drawOptions(Module& m) {
    if (m.opts.empty()) return;
    float dt = ImGui::GetIO().DeltaTime;
    m.anim += ((m.expanded ? 1.f : 0.f) - m.anim) * (1.f - std::exp(-dt * 18.f));
    if (!m.expanded && m.anim < 0.01f) {
        m.anim = 0.f;
        return;
    }

    float full = m.opts.size() * 26.f + 6.f;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.09f, 0.09f, 0.11f, 1.f));
    ImGui::BeginChild("##opts", {0.f, full * m.anim}, false,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::SetCursorPosY(3.f);
    ImGui::Indent(8.f);
    bool changed = false;
    for (auto& o : m.opts) changed |= drawOption(o);
    ImGui::Unindent(8.f);
    ImGui::EndChild();
    ImGui::PopStyleColor();

    if (changed) Registry::get().markDirty();
}

// ---- one module row -----------------------------------------------------------------------------

void drawRow(Module& m, bool filtering, bool match) {
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGui::PushID(m.id.c_str());

    ImVec2 p = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x;
    ImVec2 pMax{p.x + w, p.y + kRowH};

    ImGui::InvisibleButton("##row", {w, kRowH});
    bool hovered = ImGui::IsItemHovered();
    bool hasOpts = !m.opts.empty();
    bool onGear = hasOpts && io.MousePos.x > p.x + w - 30.f;

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
        if (onGear) {
            m.expanded = !m.expanded;
        } else {
            m.enabled = !m.enabled;
            Registry::get().markDirty();
        }
    }
    if (hasOpts && ImGui::IsItemClicked(ImGuiMouseButton_Right)) m.expanded = !m.expanded;

    float dim = (filtering && !match) ? 0.35f : 1.f;

    // Row background: OFF = #1C1C21, ON = accent @ 0.25 with a 3px accent bar on the left edge.
    ImVec4 bg = hovered ? ImVec4(0.15f, 0.15f, 0.18f, 1.f) : ImVec4(0.110f, 0.110f, 0.129f, 1.f);
    dl->AddRectFilled(p, pMax, u32(withA(bg, dim)));
    if (m.enabled) {
        dl->AddRectFilled(p, pMax, u32(accentV(0.25f * dim)));
        dl->AddRectFilled(p, {p.x + 3.f, pMax.y}, u32(accentV(dim)));
    }

    ImU32 textCol = m.enabled ? u32({1.f, 1.f, 1.f, dim}) : u32({0.627f, 0.627f, 0.671f, dim});
    dl->AddText({p.x + 10.f, p.y + (kRowH - ImGui::GetFontSize()) * 0.5f}, textCol, m.name.c_str());

    if (hasOpts) {
        ImU32 gearCol = u32({0.627f, 0.627f, 0.671f, (m.expanded || onGear ? 1.f : 0.7f) * dim});
        drawGear(dl, {pMax.x - 14.f, p.y + kRowH * 0.5f}, gearCol);

        // Right-aligned value box for the first value-like option, e.g. [ 240 ].
        for (auto& o : m.opts) {
            if (o.kind == Option::Kind::Bool || o.kind == Option::Kind::Key) continue;
            std::string t = "[ " + valueText(o) + " ]";
            ImVec2 ts = ImGui::CalcTextSize(t.c_str());
            dl->AddText({pMax.x - 30.f - ts.x, p.y + (kRowH - ts.y) * 0.5f},
                        u32({0.627f, 0.627f, 0.671f, 0.8f * dim}), t.c_str());
            break;
        }
    }

    if (filtering && match) dl->AddRect(p, pMax, u32(accentV(1.f)), 0.f, 0, 1.5f);
    if (hovered && !m.tip.empty()) ImGui::SetTooltip("%s", m.tip.c_str());

    ImGui::PopID();
    drawOptions(m);
}

// ---- feature windows ----------------------------------------------------------------------------

void drawWindow(WinDef const& def, float x, std::string const& filter) {
    ImGui::SetNextWindowPos({x, 28.f}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints({def.width, 0.f}, {def.width, FLT_MAX});
    ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
    if (!ImGui::Begin(def.title, nullptr, flags)) {
        ImGui::End(); // collapsed
        return;
    }

    bool filtering = !filter.empty();
    for (auto& m : Registry::get().all()) {
        if (m->win != def.w) continue;
        bool match = filtering && lower(m->name).find(filter) != std::string::npos;
        drawRow(*m, filtering, match);
    }

    auto& ex = extras()[static_cast<size_t>(def.w)];
    if (!ex.empty()) {
        ImGui::Dummy({0.f, 4.f});
        ImGui::Indent(8.f);
        for (auto& f : ex) f();
        ImGui::Unindent(8.f);
        ImGui::Dummy({0.f, 4.f});
    }
    ImGui::End();
}

// ---- Window 7: Settings & Search (bottom bar) ---------------------------------------------------

void drawSettingsBar(ImGuiIO& io) {
    const float h = 44.f;
    ImGui::SetNextWindowPos({0.f, io.DisplaySize.y - h});
    ImGui::SetNextWindowSize({io.DisplaySize.x, h});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {10.f, 10.f});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {10.f, 0.f});
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoCollapse;
    if (ImGui::Begin("##mh-settings", nullptr, flags)) {
        ImGui::SetNextItemWidth(220.f);
        ImGui::InputTextWithHint("##search", "Search hacks...", g_filter, sizeof g_filter);

        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("Accent");
        ImGui::SameLine();
        if (ImGui::ColorEdit3("##accent", accent, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel)) {
            Registry::get().markDirty();
        }

        ImGui::SameLine();
        std::string keyLabel = g_bindingMenu ? "Menu key: press a key..." : "Menu key: " + keyName((float)menuKey);
        if (ImGui::Button(keyLabel.c_str())) g_bindingMenu = true;

        ImGui::SameLine();
        if (ImGui::Button("Save config")) Registry::get().save();
        ImGui::SameLine();
        if (ImGui::Button("Load config")) {
            Registry::get().load();
            if (!layoutIni.empty()) ImGui::LoadIniSettingsFromMemory(layoutIni.c_str(), layoutIni.size());
        }
        ImGui::SameLine();
        if (ImGui::Button("Close")) menuOpen = false; // needed on mobile where there is no keyboard
    }
    ImGui::End();
    ImGui::PopStyleVar(2);
}

// ---- input polling ------------------------------------------------------------------------------

bool pressed(Module& m, char const* key, bool repeat = false) {
    auto* o = m.find(key);
    return o && (int)o->value != 0 && ImGui::IsKeyPressed((ImGuiKey)(int)o->value, repeat);
}

// Returns true when a binding is being captured (so nothing else should react to keys).
bool captureBinding() {
    if (!g_bindingOpt && !g_bindingMenu) return false;
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        g_bindingOpt = nullptr;
        g_bindingMenu = false;
        return true;
    }
    for (int k = ImGuiKey_Tab; k <= ImGuiKey_KeypadEqual; k++) { // keyboard keys only
        if (!ImGui::IsKeyPressed((ImGuiKey)k, false)) continue;
        if (g_bindingMenu) menuKey = k; else g_bindingOpt->value = (float)k;
        g_bindingOpt = nullptr;
        g_bindingMenu = false;
        Registry::get().markDirty();
        break;
    }
    return true;
}

// Menu toggle: ImGui key events (menu key / F1), plus on Windows a direct Tab/F1 check that does not
// depend on ImGui receiving key events. Debounced so both paths firing for one press toggles once.
bool menuTogglePressed() {
    bool p = ImGui::IsKeyPressed((ImGuiKey)menuKey, false) || ImGui::IsKeyPressed(ImGuiKey_F1, false);
#ifdef GEODE_IS_WINDOWS
    static bool prevTab = false, prevF1 = false;
    bool active = GetActiveWindow() != nullptr; // only while the game window has focus
    bool tab = active && (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
    bool f1 = active && (GetAsyncKeyState(VK_F1) & 0x8000) != 0;
    p = p || (tab && !prevTab) || (f1 && !prevF1);
    prevTab = tab;
    prevF1 = f1;
#endif
    static double last = -1.0;
    double now = ImGui::GetTime();
    if (p && now - last > 0.25) {
        last = now;
        return true;
    }
    return false;
}

void pollInput(ImGuiIO& io) {
    hk = {}; // edges from last frame that nobody consumed are dropped

    if (captureBinding()) return;
    if (io.WantTextInput) return;

    if (menuTogglePressed()) menuOpen = !menuOpen;
    if (menuOpen) return;

    // Modules with a "toggle" key (e.g. Hide All Labels) flip from anywhere.
    for (auto& m : Registry::get().all()) {
        if (pressed(*m, "toggle")) {
            m->enabled = !m->enabled;
            Registry::get().markDirty();
        }
    }

    if (!PlayLayer::get()) return;
    if (MH("suicide").enabled && pressed(MH("suicide"), "key")) hk.suicide = true;
    if (MH("frame_stepper").enabled &&
        (pressed(MH("frame_stepper"), "step") || pressed(MH("frame_stepper"), "hold", true))) hk.step = true;
    if (MH("startpos_switcher").enabled) {
        if (pressed(MH("startpos_switcher"), "prev")) hk.spPrev = true;
        if (pressed(MH("startpos_switcher"), "next")) hk.spNext = true;
    }
}

// Small button that opens the menu with the mouse/touch. Always shown on mobile (no keyboard);
// on desktop it shows outside levels, so the menu is reachable even if hotkeys misbehave.
void drawOpenButton() {
#ifndef GEODE_IS_MOBILE
    if (PlayLayer::get()) return;
#endif
    ImGui::SetNextWindowPos({8.f, 8.f});
    ImGui::SetNextWindowBgAlpha(0.45f);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                             ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
    if (ImGui::Begin("##mh-fab", nullptr, flags)) {
        if (ImGui::Button("MH", {36.f, 36.f})) menuOpen = true;
    }
    ImGui::End();
}

// ---- per-frame entry ----------------------------------------------------------------------------

void frame() {
    static bool logged = false;
    if (!logged) {
        logged = true;
        log::info("[MH] ImGui draw callback is running");
    }
    ImGuiIO& io = ImGui::GetIO();
    pollInput(io);

    // 0.12s fade in / out.
    float target = menuOpen ? 1.f : 0.f;
    float step = io.DeltaTime / 0.12f;
    g_anim = g_anim < target ? std::min(g_anim + step, target) : std::max(g_anim - step, target);

    if (g_wasOpen && !menuOpen) Registry::get().save();
    g_wasOpen = menuOpen;
    Registry::get().flushIfDirty();

    if (io.WantSaveIniSettings) { // window positions / collapse state
        layoutIni = ImGui::SaveIniSettingsToMemory();
        io.WantSaveIniSettings = false;
        Registry::get().markDirty();
    }

    ImGui::GetStyle().Alpha = 1.f;
    if (g_anim <= 0.001f && !menuOpen) {
        drawOpenButton();
        return;
    }

    ImGui::GetStyle().Alpha = std::max(g_anim, 0.01f);
    refreshAccent();

    // Dimmed backdrop (0.45 black tint). A true blur needs a render-to-texture pass, which
    // ImGui's draw lists can't do on their own.
    ImGui::GetBackgroundDrawList()->AddRectFilled({0.f, 0.f}, io.DisplaySize,
                                                  IM_COL32(0, 0, 0, (int)(0.45f * 255.f * g_anim)));

    std::string filter = lower(g_filter);
    float x = 12.f;
    for (auto const& def : kWins) {
        drawWindow(def, x, filter);
        x += def.width + 8.f;
    }
    drawSettingsBar(io);
}

} // namespace

void init() {
    ImGuiCocos::get()
        .setup([] {
            // Runs again whenever ImGui is re-created (fullscreen toggle), so style/layout are re-applied.
            ImGui::GetIO().IniFilename = nullptr; // layout lives in config.json instead
            if (!layoutIni.empty()) ImGui::LoadIniSettingsFromMemory(layoutIni.c_str(), layoutIni.size());
            applyTheme();
        })
        .draw([] { frame(); });

    // The overlay stays visible (default) so hotkeys are polled even while the menu is closed;
    // with no windows drawn it neither renders anything nor captures input.
}

} // namespace ui
} // namespace mh

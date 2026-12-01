#pragma once
#include "Core/Module.hpp"
#include <functional>
#include <imgui.h>
#include <string>

namespace mh {

// ---- UI state ---------------------------------------------------------------------------------
inline float accent[3] = {0.231f, 0.510f, 0.965f}; // #3B82F6, user-customisable
inline bool  menuOpen = false;
inline int   menuKey = ImGuiKey_Tab;               // F1 always works as an alias
inline std::string layoutIni;                      // ImGui window layout, persisted in config.json

// Top-left corner space reserved for the cheat indicator; HUD labels (Step 3) start below it.
inline constexpr float kIndicatorReserve = 22.f;

// ---- Run state --------------------------------------------------------------------------------
// Later steps append their own fields here (noclip counters, replay state, ...).
struct RunState {
    bool tripped = false; // a gameplay-altering cheat was active during the current attempt
};
inline RunState run;

// ---- Hotkey edges -----------------------------------------------------------------------------
// Polled once per ImGui frame (menu closed, in a level, not typing). Gameplay hooks consume them
// with take(); stale edges are cleared at the start of the next poll.
struct HotkeyEdges {
    bool suicide = false, step = false, spPrev = false, spNext = false;
};
inline HotkeyEdges hk;
inline bool take(bool& flag) { bool v = flag; flag = false; return v; }

// ---- Safe Mode / cheat classification (SafeMode.cpp) --------------------------------------------
Cheat activeLevel();      // worst class among currently enabled modules
Cheat displayLevel();     // what the indicator shows (latched Red once tripped this attempt)
void  tickCheats();       // call every PlayLayer frame
void  markCheated();      // one-shot cheats (Instant Complete, ...) call this
bool  blockSaves();       // Force Safe Mode, or Auto Safe Mode with a tripped attempt

// ---- UI extension point -----------------------------------------------------------------------
// Feature files append widgets inside a window (e.g. Replay Save/Load buttons, timeline).
using ExtraDraw = std::function<void()>;
void addWindowExtra(Win w, ExtraDraw draw);

} // namespace mh

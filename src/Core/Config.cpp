#include "Core/Module.hpp"
#include "Core/State.hpp"
#include <chrono>

using namespace geode::prelude;

namespace mh {

static double nowSeconds() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// NOTE: Geode v6 moved its filesystem layer to asp::fs. If the two path lines below stop compiling
// against your SDK, adapt them here - nothing else in the mod touches the filesystem.
static auto configPath() { return Mod::get()->getConfigDir() / "config.json"; }

void Registry::save() {
    matjson::Value root;
    for (auto& m : m_mods) {
        auto& e = root["modules"][m->id];
        e["enabled"] = m->enabled;
        for (auto& o : m->opts) e["opts"][o.key] = static_cast<double>(o.value);
    }
    root["ui"]["accent_r"] = static_cast<double>(accent[0]);
    root["ui"]["accent_g"] = static_cast<double>(accent[1]);
    root["ui"]["accent_b"] = static_cast<double>(accent[2]);
    root["ui"]["menu_key"] = static_cast<double>(menuKey);
    root["ui"]["layout"] = layoutIni;

    auto r = utils::file::writeStringSafe(configPath(), root.dump());
    if (r.isErr()) log::warn("[MH] failed to write config: {}", r.unwrapErr());
    m_dirty = false;
    m_lastSave = nowSeconds();
}

void Registry::flushIfDirty() {
    if (m_dirty && nowSeconds() - m_lastSave > 1.0) save();
}

void Registry::load() {
    auto text = utils::file::readString(configPath());
    if (text.isErr()) return; // first launch: defaults stay
    auto parsed = matjson::parse(text.unwrap());
    if (parsed.isErr()) {
        log::warn("[MH] config.json is corrupt, using defaults");
        return;
    }
    auto root = std::move(parsed).unwrap();

    if (root.contains("modules")) {
        auto mods = root["modules"];
        for (auto& m : m_mods) {
            if (!mods.contains(m->id)) continue;
            auto e = mods[m->id];
            m->enabled = e["enabled"].asBool().unwrapOr(m->enabled);
            if (!e.contains("opts")) continue;
            auto os = e["opts"];
            for (auto& o : m->opts) {
                if (os.contains(o.key)) o.value = static_cast<float>(os[o.key].asDouble().unwrapOr(o.value));
            }
        }
    }
    if (root.contains("ui")) {
        auto ui = root["ui"];
        accent[0] = static_cast<float>(ui["accent_r"].asDouble().unwrapOr(accent[0]));
        accent[1] = static_cast<float>(ui["accent_g"].asDouble().unwrapOr(accent[1]));
        accent[2] = static_cast<float>(ui["accent_b"].asDouble().unwrapOr(accent[2]));
        menuKey = static_cast<int>(ui["menu_key"].asDouble().unwrapOr(menuKey));
        layoutIni = ui["layout"].asString().unwrapOr(layoutIni);
    }
}

} // namespace mh

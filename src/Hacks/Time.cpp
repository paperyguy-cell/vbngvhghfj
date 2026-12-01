// FPS Bypass, Speedhack, Speedhack Audio Pitch.
#include "Core/Module.hpp"
#include "Core/State.hpp"
#include <Geode/modify/CCScheduler.hpp>
#include <cmath>

using namespace geode::prelude;
using namespace mh;

namespace {

void applyFps() {
    static int last = 0; // 0 = we have not changed anything yet, so leave GD's own setting alone
    int want = MH("fps_bypass").enabled ? MH("fps_bypass").optI("fps") : 0;
    if (want == last) return;
    last = want;
    if (want > 0) {
        CCApplication::sharedApplication()->toggleVerticalSync(false);
        CCDirector::sharedDirector()->setAnimationInterval(1.0 / want);
    } else {
        CCDirector::sharedDirector()->setAnimationInterval(1.0 / 60.0); // back to a sane default
    }
}

void applyPitch(float pitch) {
    static float last = 1.f;
    if (std::fabs(pitch - last) < 1e-4f) return;
    last = pitch;
    auto* engine = FMODAudioEngine::sharedEngine();
    if (!engine || !engine->m_system) return;
    FMOD::ChannelGroup* group = nullptr;
    if (engine->m_system->getMasterChannelGroup(&group) == FMOD_OK && group) group->setPitch(pitch);
}

} // namespace

class $modify(MHScheduler, CCScheduler) {
    void update(float dt) {
        applyFps();
        bool sh = MH("speedhack").enabled;
        float speed = sh ? MH("speedhack").opt("speed") : 1.f;
        applyPitch(sh && MH("speed_pitch").enabled ? speed : 1.f);
        CCScheduler::update(dt * speed);
    }
};

// Noclip (+accuracy, death limit, tint), No Spikes / No Solids, Suicide, Auto Kill, Instant Complete,
// Instant Restart, Practice Music, hitbox overlay.
#include "Core/Module.hpp"
#include "Core/State.hpp"
#include "Hacks/Hacks.hpp"
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace mh;

class $modify(MHPlayerHacks, PlayLayer) {
    void killPlayer() {
        run.forceKill = true; // bypasses the noclip filter below
        this->destroyPlayer(m_player1, nullptr);
        run.forceKill = false;
    }

    void afterDeath() {
        if (MH("instant_restart").enabled && m_player1 && m_player1->m_isDead) {
            this->stopAllActions(); // cancel the scheduled delayed reset so it can't fire twice
            this->delayedResetLevel();
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (run.forceKill || (obj && obj == m_anticheatSpike)) {
            PlayLayer::destroyPlayer(player, obj);
            afterDeath();
            return;
        }

        bool noclip = MH("noclip").enabled;
        bool skip = noclip
            || (obj && MH("no_spikes").enabled && obj->m_objectType == GameObjectType::Hazard)
            || (obj && MH("no_solids").enabled && obj->m_objectType == GameObjectType::Solid);

        if (skip) {
            markCheated();
            bool limitKill = false;
            if (noclip) {
                run.frameHit = true;
                run.flash = 1.f;
                limitKill = MH("noclip_limit").enabled && run.frames > 60 &&
                            run.accuracy() < MH("noclip_limit").opt("min");
            }
            if (!limitKill) return;
        }

        PlayLayer::destroyPlayer(player, obj);
        afterDeath();
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        if (!m_isPracticeMode) {
            run.frames = 0;
            run.hitFrames = 0;
            run.noclipDeaths = 0;
            run.frameHit = run.prevHit = false;
            run.flash = 0.f;
        }
    }

    void startMusic() {
        bool practice = m_isPracticeMode;
        if (MH("practice_music").enabled) m_isPracticeMode = false; // the level song, not the practice loop
        PlayLayer::startMusic();
        m_isPracticeMode = practice;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        // Noclip accuracy is counted per rendered frame (hit frames / frames).
        run.frames++;
        if (run.frameHit) {
            run.hitFrames++;
            if (!run.prevHit) run.noclipDeaths++;
        }
        run.prevHit = run.frameHit;
        run.frameHit = false;

        if (MH("instant_complete").enabled) {
            MH("instant_complete").enabled = false; // one-shot
            if (!m_hasCompletedLevel) {
                markCheated();
                this->levelComplete();
            }
        }
        if (take(hk.suicide) && m_player1 && !m_player1->m_isDead) killPlayer();
        if (MH("auto_kill").enabled && m_player1 && !m_player1->m_isDead &&
            this->getCurrentPercent() >= MH("auto_kill").opt("pct")) {
            killPlayer();
        }

        updateNoclipTint(this, dt);
        drawHitboxes(this);
    }
};

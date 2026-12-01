// Jump Hack, No Death Effect, No Respawn Flash.
#include "Core/Module.hpp"
#include "Core/State.hpp"
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;
using namespace mh;

class $modify(MHPlayerObject, PlayerObject) {
    bool pushButton(PlayerButton button) {
        if (MH("jump_hack").enabled && PlayLayer::get()) {
            markCheated();
            m_isOnGround = true; // the game thinks we are grounded, so the input jumps
        }
        return PlayerObject::pushButton(button);
    }

    void playDeathEffect() {
        if (MH("no_death_effect").enabled) {
            this->setVisible(false);
            return;
        }
        PlayerObject::playDeathEffect();
    }

    void playSpawnEffect() {
        if (MH("no_respawn_flash").enabled) return;
        PlayerObject::playSpawnEffect();
    }
};

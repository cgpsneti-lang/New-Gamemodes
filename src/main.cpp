#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include "../include/main.hpp"
#include "../include/impl.hpp"

using namespace geode::prelude;

namespace {
enum class Mode { Normal, Sonicbot, Rocopter, Slimecube };
}

class $modify(NewGamemodesPlayer, PlayerObject) {
    struct Fields {
        Mode mode = Mode::Normal;
        bool held = false;
        bool slamArmed = false;
    };

    void resetObject() {
        m_fields->mode = Mode::Normal;
        m_fields->held = false;
        m_fields->slamArmed = false;
        PlayerObject::resetObject();
    }

    bool pushButton(PlayerButton button) {
        bool ground = m_isOnGround;
        bool result = PlayerObject::pushButton(button);
        if (button != PlayerButton::Jump || m_isDead || m_fields->mode == Mode::Normal) return result;
        if (m_fields->held) return result;
        m_fields->held = true;
        double up = m_isUpsideDown ? -1.0 : 1.0;
        if (m_fields->mode == Mode::Sonicbot && ground) {
            m_yVelocity = up * std::max(18.0, std::abs(m_yVelocity) * 1.8);
        } else if (m_fields->mode == Mode::Rocopter) {
            m_yVelocity = up * 8.0;
        } else if (m_fields->mode == Mode::Slimecube && !ground) {
            m_yVelocity = up * 11.0;
            m_fields->slamArmed = true;
        }
        return result;
    }

    bool releaseButton(PlayerButton button) {
        bool result = PlayerObject::releaseButton(button);
        if (button == PlayerButton::Jump) {
            if (m_fields->mode == Mode::Slimecube && m_fields->slamArmed && !m_isOnGround && !m_isDead)
                m_yVelocity = (m_isUpsideDown ? 1.0 : -1.0) * 14.0;
            m_fields->held = false;
            m_fields->slamArmed = false;
        }
        return result;
    }

    void updateJump(float dt) {
        PlayerObject::updateJump(dt);
        if (m_isDead) return;
        if (m_fields->mode == Mode::Rocopter && m_fields->held) {
            const double up = m_isUpsideDown ? -1.0 : 1.0;
            m_yVelocity = up * std::clamp(up * m_yVelocity + 36.0 * dt, -12.0, 11.0);
        }
        if (m_isOnGround) m_fields->slamArmed = false;
    }

public:
    void setCustomMode(Mode mode) {
        m_fields->mode = mode;
        m_fields->held = false;
        m_fields->slamArmed = false;
    }
};

namespace {
constexpr int SonicbotPortal = 187401;
constexpr int RocopterPortal = 187402;
constexpr int SlimecubePortal = 187403;

void setMode(GJBaseGameLayer* game, Mode mode) {
    if (!game) return;
    if (game->m_player1)
        static_cast<NewGamemodesPlayer*>(game->m_player1)->setCustomMode(mode);
    if (game->m_player2)
        static_cast<NewGamemodesPlayer*>(game->m_player2)->setCustomMode(mode);
}

void registerCustomPortals() {
    // These are real custom trigger objects (ref object 1613), not repainted
    // solid/hazard objects. Each uses an existing portal-front sprite frame.
    auto sonic = GameObjectsFactory::createTriggerConfig(
        SonicbotPortal, "portal_01_front_001.png",
        [](EffectGameObject*, GJBaseGameLayer* game, int, gd::vector<int> const*) {
            setMode(game, Mode::Sonicbot);
        }
    );
    sonic->m_createTabBar = 5; // Geometry Dash portal tab
    sonic->m_tabBarInsertIndex = 16;
    GameObjectsFactory::registerGameObject(sonic);

    auto roco = GameObjectsFactory::createTriggerConfig(
        RocopterPortal, "portal_02_front_001.png",
        [](EffectGameObject*, GJBaseGameLayer* game, int, gd::vector<int> const*) {
            setMode(game, Mode::Rocopter);
        }
    );
    roco->m_createTabBar = 5;
    roco->m_tabBarInsertIndex = 17;
    GameObjectsFactory::registerGameObject(roco);

    auto slime = GameObjectsFactory::createTriggerConfig(
        SlimecubePortal, "portal_03_front_001.png",
        [](EffectGameObject*, GJBaseGameLayer* game, int, gd::vector<int> const*) {
            setMode(game, Mode::Slimecube);
        }
    );
    slime->m_createTabBar = 5;
    slime->m_tabBarInsertIndex = 18;
    GameObjectsFactory::registerGameObject(slime);
}
}

$execute {
    registerCustomPortals();
}

$on_mod(Loaded) {
    log::info("New Gamemodes: registered three custom trigger portals.");
}

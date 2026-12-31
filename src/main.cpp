#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>
#include <cmath>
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
        bool slimeAirJumpUsed = false;
        bool slimeWasGrounded = true;
    };

    void resetObject() {
        m_fields->mode = Mode::Normal;
        m_fields->held = false;
        m_fields->slimeAirJumpUsed = false;
        m_fields->slimeWasGrounded = true;
        PlayerObject::resetObject();
    }

    bool pushButton(PlayerButton button) {
        const bool wasGrounded = m_isOnGround;
        bool result = PlayerObject::pushButton(button);
        if (button != PlayerButton::Jump || m_isDead || m_fields->mode == Mode::Normal) return result;

        m_fields->held = true;
        const double up = m_isUpsideDown ? -1.0 : 1.0;
        if (m_fields->mode == Mode::Sonicbot && wasGrounded) {
            // A much stronger launch than the normal cube jump.
            m_yVelocity = up * 27.0;
        } else if (m_fields->mode == Mode::Rocopter) {
            // Start the rotor lift immediately; holding jump keeps it airborne.
            m_yVelocity = up * 9.0;
        } else if (m_fields->mode == Mode::Slimecube) {
            // Tap triggers GD's spider-style snap action rather than a high jump.
            spiderTestJump(true);
        }
        return result;
    }

    bool releaseButton(PlayerButton button) {
        bool result = PlayerObject::releaseButton(button);
        if (button == PlayerButton::Jump) m_fields->held = false;
        return result;
    }

    void updateJump(float dt) {
        PlayerObject::updateJump(dt);
        if (m_isDead) return;

        if (m_fields->mode == Mode::Rocopter && m_fields->held) {
            const double up = m_isUpsideDown ? -1.0 : 1.0;
            // Gentle sustained lift with a capped upward speed.
            const double upwardSpeed = up * m_yVelocity;
            m_yVelocity = up * std::clamp(upwardSpeed + 52.0 * dt, -5.0, 13.0);
        }
        if (m_fields->mode == Mode::Slimecube) {
            // Low automatic bounce on each newly detected landing.
            if (m_isOnGround && !m_fields->slimeWasGrounded) {
                const double up = m_isUpsideDown ? -1.0 : 1.0;
                m_yVelocity = up * 7.5;
            }
            m_fields->slimeWasGrounded = m_isOnGround;
        }
    }

public:
    void setCustomMode(Mode mode) {
        m_fields->mode = mode;
        m_fields->held = false;
        m_fields->slimeAirJumpUsed = false;
        m_fields->slimeWasGrounded = true;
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

GameObjectsFactory::GameObjectConfig* colourPortal(
    GameObjectsFactory::GameObjectConfig* config,
    cocos2d::ccColor3B colour,
    int buttonBackground,
    int insertIndex
) {
    config->m_createTabBar = 12; // Factory trigger/portal tab
    config->m_tabBarInsertIndex = insertIndex;
    config->m_createBtnBg = buttonBackground;
    config->m_customSetup = [colour](GameObject* object) {
        object->setColor(colour);
        if (object->m_colorSprite) object->m_colorSprite->setColor(colour);
    };
    return config;
}

void registerCustomPortals() {
    // Each portal has its own tint and editor button background so it is
    // immediately distinguishable from the vanilla portals and from each other.
    auto sonic = colourPortal(
        GameObjectsFactory::createTriggerConfig(
            SonicbotPortal, "edit_eEventLinkBtn_001.png",
            [](EffectGameObject*, GJBaseGameLayer* game, int, gd::vector<int> const*) {
                setMode(game, Mode::Sonicbot);
            }
        ),
        cocos2d::ccColor3B(255, 65, 45), 0, 16
    );
    GameObjectsFactory::registerGameObject(sonic);

    auto roco = colourPortal(
        GameObjectsFactory::createTriggerConfig(
            RocopterPortal, "edit_eEventLinkBtn_001.png",
            [](EffectGameObject*, GJBaseGameLayer* game, int, gd::vector<int> const*) {
                setMode(game, Mode::Rocopter);
            }
        ),
        cocos2d::ccColor3B(45, 220, 255), 1, 17
    );
    GameObjectsFactory::registerGameObject(roco);

    auto slime = colourPortal(
        GameObjectsFactory::createTriggerConfig(
            SlimecubePortal, "edit_eEventLinkBtn_001.png",
            [](EffectGameObject*, GJBaseGameLayer* game, int, gd::vector<int> const*) {
                setMode(game, Mode::Slimecube);
            }
        ),
        cocos2d::ccColor3B(100, 255, 90), 2, 18
    );
    GameObjectsFactory::registerGameObject(slime);
}
}

$execute {
    registerCustomPortals();
}

$on_mod(Loaded) {
    log::info("New Gamemodes 0.2.4: corrected editor tab and automatic Slimecube bounce.");
}

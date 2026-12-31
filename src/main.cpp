#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/cocos/CCDrawNode.h>
#include <algorithm>
#include "../include/main.hpp"
#include "../include/impl.hpp"

using namespace geode::prelude;

namespace {
enum class Mode { Normal, Sonicbot, Rocopter };
constexpr int SonicbotPortal = 187401;
constexpr int RocopterPortal = 187402;

void setMode(GJBaseGameLayer* game, Mode mode);
}

class $modify(NewGamemodesPlayer, PlayerObject) {
    struct Fields {
        Mode mode = Mode::Normal;
        bool held = false;
        cocos2d::CCDrawNode* visual = nullptr;
        cocos2d::CCDrawNode* rotor = nullptr;
    };

    void clearModeVisual() {
        if (m_fields->visual) {
            m_fields->visual->removeFromParent();
            m_fields->visual = nullptr;
            m_fields->rotor = nullptr;
        }
    }

    void resetObject() {
        clearModeVisual();
        m_fields->mode = Mode::Normal;
        m_fields->held = false;
        PlayerObject::resetObject();
    }

    void setCustomMode(Mode mode) {
        clearModeVisual();
        m_fields->mode = mode;
        m_fields->held = false;

        if (mode == Mode::Normal) return;

        auto visual = cocos2d::CCDrawNode::create();
        if (!visual) return;
        m_fields->visual = visual;
        this->addChild(visual, 1000);

        if (mode == Mode::Sonicbot) {
            const cocos2d::ccColor4F metal = {1.0f, 0.22f, 0.08f, 1.0f};
            const cocos2d::ccColor4F light = {1.0f, 0.72f, 0.16f, 1.0f};
            visual->drawSegment({-13.f, -5.f}, {-20.f, -13.f}, 3.5f, metal);
            visual->drawSegment({13.f, -5.f}, {20.f, -13.f}, 3.5f, metal);
            visual->drawSegment({-11.f, 10.f}, {-6.f, 16.f}, 2.5f, light);
            visual->drawSegment({11.f, 10.f}, {6.f, 16.f}, 2.5f, light);
            visual->drawSegment({-8.f, 0.f}, {8.f, 0.f}, 2.f, light);
            visual->drawCircle({0.f, 0.f}, 17.f, 0.f, 32, false, 2.0f, metal);
        } else if (mode == Mode::Rocopter) {
            const cocos2d::ccColor4F cyan = {0.10f, 0.88f, 1.0f, 1.0f};
            const cocos2d::ccColor4F white = {0.78f, 1.0f, 1.0f, 1.0f};
            visual->drawCircle({0.f, 0.f}, 16.f, 0.f, 40, false, 2.5f, cyan);
            visual->drawSegment({0.f, 15.f}, {0.f, 25.f}, 2.5f, white);
            auto rotor = cocos2d::CCDrawNode::create();
            if (rotor) {
                rotor->drawSegment({-23.f, 27.f}, {23.f, 27.f}, 3.5f, cyan);
                rotor->drawSegment({-5.f, 27.f}, {5.f, 27.f}, 5.f, white);
                visual->addChild(rotor);
                m_fields->rotor = rotor;
            }
            visual->drawSegment({-9.f, -13.f}, {-15.f, -20.f}, 2.f, white);
            visual->drawSegment({9.f, -13.f}, {15.f, -20.f}, 2.f, white);
        }
    }

    bool pushButton(PlayerButton button) {
        const bool wasGrounded = m_isOnGround;
        bool result = PlayerObject::pushButton(button);
        if (button != PlayerButton::Jump || m_isDead) return result;

        m_fields->held = true;
        const double up = m_isUpsideDown ? -1.0 : 1.0;
        if (m_fields->mode == Mode::Sonicbot && wasGrounded) {
            m_yVelocity = up * 27.0;
        } else if (m_fields->mode == Mode::Rocopter) {
            // Rocopter taps reverse gravity; holding jump engages rotor lift.
            flipGravity(!m_isUpsideDown, true);
            m_yVelocity = (m_isUpsideDown ? -1.0 : 1.0) * 7.0;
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
            const double upwardSpeed = up * m_yVelocity;
            m_yVelocity = up * std::clamp(upwardSpeed + 48.0 * dt, -4.0, 12.0);
        }
        if (m_fields->rotor) {
            m_fields->rotor->setRotation(m_fields->rotor->getRotation() + dt * 900.0f);
        }
    }
};

namespace {
void setMode(GJBaseGameLayer* game, Mode mode) {
    if (!game) return;
    if (game->m_player1)
        static_cast<NewGamemodesPlayer*>(game->m_player1)->setCustomMode(mode);
    if (game->m_player2)
        static_cast<NewGamemodesPlayer*>(game->m_player2)->setCustomMode(mode);
}
}

class $modify(NewGamemodesBaseLayer, GJBaseGameLayer) {
    void playerWillSwitchMode(PlayerObject* player, GameObject* portal) {
        GJBaseGameLayer::playerWillSwitchMode(player, portal);
        if (!player || !portal) return;
        auto custom = static_cast<NewGamemodesPlayer*>(player);
        if (portal->m_objectID == SonicbotPortal) custom->setCustomMode(Mode::Sonicbot);
        else if (portal->m_objectID == RocopterPortal) custom->setCustomMode(Mode::Rocopter);
    }
};

namespace {
GameObjectsFactory::GameObjectConfig* makePortal(
    int customID, int basePortalID, cocos2d::ccColor3B colour
) {
    auto config = GameObjectsFactory::createObjectConfig(customID, "", nullptr, basePortalID);
    config->m_createTabBar = 5;
    config->m_tabBarInsertIndex = -1;
    config->m_createBtnBg = 1;
    config->m_customSetup = [colour](GameObject* object) {
        object->setColor(colour);
        if (object->m_colorSprite) object->m_colorSprite->setColor(colour);
    };
    return config;
}

void registerCustomPortals() {
    // Inherit from real portal objects so GD retains its native portal collision
    // and mode-switch path. These are not trigger objects.
    GameObjectsFactory::registerGameObject(
        makePortal(SonicbotPortal, 745, cocos2d::ccColor3B(255, 78, 35))
    );
    GameObjectsFactory::registerGameObject(
        makePortal(RocopterPortal, 47, cocos2d::ccColor3B(35, 220, 255))
    );
}
}

$execute {
    registerCustomPortals();
}

$on_mod(Loaded) {
    log::info("New Gamemodes 0.2.5: Slimecube removed; native robot/ball portal bases registered.");
}

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <user95401.game-objects-factory/include/main.hpp>

using namespace geode::prelude;

enum class CustomMode { None, Sonicbot, Rocopter, Slimecube };

class $modify(NewGamemodesPlayer, PlayerObject) {
    struct Fields {
        CustomMode mode = CustomMode::None;
    };

    void pushButton(PlayerButton button) {
        PlayerObject::pushButton(button);
        if (button != PlayerButton::Jump) return;
        auto mode = m_fields->mode;
        double direction = m_isUpsideDown ? -1.0 : 1.0;
        if (mode == CustomMode::Sonicbot && m_isOnGround) {
            m_yVelocityUnrounded *= 2.0;
        } else if (mode == CustomMode::Rocopter) {
            m_yVelocityUnrounded = direction * 10.0;
        } else if (mode == CustomMode::Slimecube && !m_isOnGround) {
            m_yVelocityUnrounded = direction * 11.0;
        }
    }

    void releaseButton(PlayerButton button) {
        PlayerObject::releaseButton(button);
        if (button == PlayerButton::Jump && m_fields->mode == CustomMode::Slimecube && !m_isOnGround) {
            m_yVelocityUnrounded = (m_isUpsideDown ? 1.0 : -1.0) * 14.0;
        }
    }
};

static void addModeTrigger(int id, CustomMode mode, const char* name) {
    auto config = GameObjectsFactory::createTriggerConfig(
        id, "edit_eEventLinkBtn_001.png",
        [mode](EffectGameObject*, GJBaseGameLayer* layer, int, gd::vector<int> const*) {
            if (!layer) return;
            if (auto p = layer->m_player1) static_cast<NewGamemodesPlayer*>(p)->m_fields->mode = mode;
            if (auto p = layer->m_player2) static_cast<NewGamemodesPlayer*>(p)->m_fields->mode = mode;
        }
    );
    config->customSetup([name](GameObject* object) {
        if (object->getChildByID("mode-label")) return;
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.28f);
        label->setPosition({0, 20});
        label->setID("mode-label");
        object->addChild(label);
    });
    config->registerMe();
}

$execute {
    addModeTrigger(87401, CustomMode::Sonicbot, "SONICBOT");
    addModeTrigger(87402, CustomMode::Rocopter, "ROCOPTER");
    addModeTrigger(87403, CustomMode::Slimecube, "SLIMECUBE");
    addModeTrigger(87404, CustomMode::None, "NORMAL");
}

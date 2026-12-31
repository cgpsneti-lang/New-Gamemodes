#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/EffectGameObject.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

using namespace geode::prelude;

namespace {
enum class Mode { Normal, Sonicbot, Rocopter, Slimecube };
struct Definition { int id; int portalID; Mode mode; const char* label; ccColor3B color; };
constexpr int baseTrigger = 1613; // Non-lethal trigger object used as the custom portal carrier.
constexpr std::array<Definition, 3> definitions {{
    {87401, baseTrigger, Mode::Sonicbot, "SONIC", {80, 180, 255}},
    {87402, baseTrigger, Mode::Rocopter, "ROCO", {255, 170, 65}},
    {87403, baseTrigger, Mode::Slimecube, "SLIME", {100, 255, 120}}
}};
const Definition* definition(int id) {
    for (auto const& item : definitions) if (item.id == id) return &item;
    return nullptr;
}
void decorate(GameObject* obj, const Definition& def) {
    if (!obj) return;
    obj->setColor(def.color);
}
void registerKeys() {
    auto toolbox = ObjectToolbox::sharedState();
    if (!toolbox) return;
    for (auto const& def : definitions) {
        auto frame = toolbox->intKeyToFrame(def.portalID);
        if (frame && *frame) toolbox->m_allKeys[def.id] = frame;
    }
}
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
    void setCustomMode(Mode mode) {
        m_fields->mode = mode;
        m_fields->held = false;
        m_fields->slamArmed = false;
    }
};

class $modify(NewGamemodesObject, GameObject) {
    static GameObject* createWithKey(int key) {
        auto def = definition(key);
        if (!def) return GameObject::createWithKey(key);
        auto obj = GameObject::createWithKey(def->portalID);
        if (obj) {
            obj->m_objectID = key;
            decorate(obj, *def);
        }
        return obj;
    }
    static GameObject* objectFromVector(gd::vector<gd::string>& values,
        gd::vector<void*>& present, GJBaseGameLayer* layer, bool lowDetail) {
        // The decoder indexes properties by their numeric key; key 1 is object ID.
        if (values.size() > 1) {
            for (auto const& def : definitions) {
                if (values[1] != std::to_string(def.id)) continue;
                auto original = values[1];
                values[1] = std::to_string(def.portalID);
                auto obj = GameObject::objectFromVector(values, present, layer, lowDetail);
                values[1] = original;
                if (obj) {
                    obj->m_objectID = def.id;
                    decorate(obj, def);
                }
                return obj;
            }
        }
        return GameObject::objectFromVector(values, present, layer, lowDetail);
    }
};

class $modify(NewGamemodesEffect, EffectGameObject) {
    void triggerObject(GJBaseGameLayer* layer, int uniqueID, gd::vector<int> const* remapKeys) {
        auto def = definition(m_objectID);
        if (!def) {
            EffectGameObject::triggerObject(layer, uniqueID, remapKeys);
            return;
        }
        if (!layer) return;
        if (auto p = layer->m_player1) static_cast<NewGamemodesPlayer*>(p)->setCustomMode(def->mode);
        if (auto p = layer->m_player2) static_cast<NewGamemodesPlayer*>(p)->setCustomMode(def->mode);
    }
    gd::string getSaveString(GJBaseGameLayer* layer) {
        // Preserve custom IDs while using the base trigger serialization.
        auto def = definition(m_objectID);
        if (!def) return EffectGameObject::getSaveString(layer);
        m_objectID = def->portalID;
        std::string saved = EffectGameObject::getSaveString(layer);
        m_objectID = def->id;
        auto baseKey = std::string("1,") + std::to_string(def->portalID) + ",";
        auto key = saved.find(baseKey);
        if (key == 0) saved.replace(2, std::to_string(def->portalID).size(), std::to_string(def->id));
        return saved;
    }
};

class $modify(NewGamemodesEditor, EditorUI) {
    void setupCreateMenu() {
        registerKeys();
        EditorUI::setupCreateMenu();
        if (!m_createButtonBars || m_createButtonBars->count() <= 12) return;
        auto bar = static_cast<EditButtonBar*>(m_createButtonBars->objectAtIndex(12));
        if (!bar || !bar->m_buttonArray) return;
        for (auto const& def : definitions) {
            auto btn = getCreateBtn(def.id, 4);
            if (!btn) continue;
            auto label = CCLabelBMFont::create(def.label, "bigFont.fnt");
            if (label) {
                label->setScale(0.32f);
                label->setColor(def.color);
                auto size = btn->getContentSize();
                label->setPosition({size.width * 0.5f, size.height * 0.2f});
                btn->addChild(label, 10);
            }
            bar->m_buttonArray->addObject(btn);
        }
        auto gm = GameManager::sharedState();
        bar->reloadItems(gm->getIntGameVariable("0049"), gm->getIntGameVariable("0050"));
    }
};

$on_mod(Loaded) {
    log::info("New Gamemodes: independent experimental mode triggers loaded");
}

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <string_view>

using namespace geode::prelude;

class $modify(SPPlayLayer, PlayLayer) {
    struct Fields {
        float startPercent = 0.f;
        bool pending = true;
        bool hit = false;
        int frames = 0;
        int hitFrames = 0;
    };

    static void onModify(auto& self) {
        // Detectar el toque antes de que el noclip lo bloquee
        (void) self.setHookPriorityPre("PlayLayer::destroyPlayer", Priority::VeryEarly);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->pending = true;
        m_fields->hit = false;
        m_fields->frames = 0;
        m_fields->hitFrames = 0;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // El juego usa un pincho falso al empezar; no cuenta
        if (object != m_anticheatSpike) m_fields->hit = true;
        PlayLayer::destroyPlayer(player, object);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (m_fields->pending && !m_isPracticeMode) {
            m_fields->startPercent = this->getCurrentPercent();
            m_fields->pending = false;
        }
        if (!m_hasCompletedLevel) {
            m_fields->frames++;
            if (m_fields->hit) m_fields->hitFrames++;
        }
        m_fields->hit = false;
    }
};

static CCLabelBMFont* findLabel(CCNode* node, std::string_view prefix) {
    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
        if (auto label = typeinfo_cast<CCLabelBMFont*>(child)) {
            if (std::string_view(label->getString()).starts_with(prefix)) return label;
        }
        if (auto found = findLabel(child, prefix)) return found;
    }
    return nullptr;
}

class $modify(SPEndLevelLayer, EndLevelLayer) {
    static void onModify(auto& self) {
        (void) self.setHookPriorityPost("EndLevelLayer::customSetup", Priority::Late);
    }

    void customSetup() {
        EndLevelLayer::customSetup();

        auto play = static_cast<SPPlayLayer*>(PlayLayer::get());
        if (!play) return;

        auto time = findLabel(this, "Time");
        if (!time) return;

        float y = time->getPositionY();
        auto addLine = [&](std::string const& text) {
            y -= time->getScaledContentSize().height;
            auto label = CCLabelBMFont::create(text.c_str(), time->getFntFile());
            label->setScale(time->getScale());
            label->setPosition({ time->getPositionX(), y });
            time->getParent()->addChild(label, time->getZOrder());
        };

        int percent = static_cast<int>(play->m_fields->startPercent);
        if (!play->m_isPracticeMode && percent > 0) {
            addLine(fmt::format("StartPos: {}%", percent));
        }

        int frames = play->m_fields->frames;
        int hits = play->m_fields->hitFrames;
        if (frames > 0 && hits > 0) {
            float accuracy = 100.f * (frames - hits) / frames;
            addLine(fmt::format("Noclip: {:.2f}%", accuracy));
        }
    }
};

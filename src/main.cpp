#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <string_view>

using namespace geode::prelude;

class $modify(SPPlayLayer, PlayLayer) {
    struct Fields {
        float startPercent = 0.f;
        bool pending = true;
    };

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->pending = true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        // Leer el % en el primer fotograma, ya colocado en el StartPos
        if (m_fields->pending && !m_isPracticeMode) {
            m_fields->startPercent = this->getCurrentPercent();
            m_fields->pending = false;
            log::info("Inicio en {}%", m_fields->startPercent);
        }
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
        if (!play || play->m_isPracticeMode) return;

        int percent = static_cast<int>(play->m_fields->startPercent);
        log::info("Pantalla final, inicio {}%", percent);
        if (percent <= 0) return;

        auto time = findLabel(this, "Time");
        if (!time) return;

        auto text = fmt::format("StartPos: {}%", percent);
        auto label = CCLabelBMFont::create(text.c_str(), time->getFntFile());
        label->setScale(time->getScale());
        label->setPosition({
            time->getPositionX(),
            time->getPositionY() - time->getScaledContentSize().height
        });
        label->setID("startpos-label"_spr);
        time->getParent()->addChild(label, time->getZOrder());
    }
};

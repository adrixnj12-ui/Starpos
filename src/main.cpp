#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <string_view>

using namespace geode::prelude;

class $modify(SPPlayLayer, PlayLayer) {
    struct Fields {
        float startPercent = 0.f;
    };

    void resetLevel() {
        PlayLayer::resetLevel();
        // En práctica se reaparece en checkpoints, así que no se guarda
        if (!m_isPracticeMode) {
            m_fields->startPercent = this->getCurrentPercent();
        }
    }
};

class $modify(SPEndLevelLayer, EndLevelLayer) {
    static void onModify(auto& self) {
        // Ejecutarse después de otros mods que cambian esta pantalla
        (void) self.setHookPriorityPost("EndLevelLayer::customSetup", Priority::Late);
    }

    void customSetup() {
        EndLevelLayer::customSetup();

        auto play = static_cast<SPPlayLayer*>(PlayLayer::get());
        if (!play || !play->m_isTestMode || play->m_isPracticeMode) return;

        int percent = static_cast<int>(play->m_fields->startPercent);
        if (percent <= 0) return;

        CCLabelBMFont* attempts = nullptr;
        CCLabelBMFont* jumps = nullptr;
        CCLabelBMFont* time = nullptr;

        for (auto child : CCArrayExt<CCNode*>(m_mainLayer->getChildren())) {
            auto label = typeinfo_cast<CCLabelBMFont*>(child);
            if (!label) continue;
            std::string_view text = label->getString();
            if (text.starts_with("Attempts")) attempts = label;
            else if (text.starts_with("Jumps")) jumps = label;
            else if (text.starts_with("Time")) time = label;
        }
        if (!attempts || !jumps || !time) return;

        float gap = (attempts->getPositionY() - time->getPositionY()) / 2.f;

        // Subir un poco las líneas originales para hacer sitio
        for (auto label : { attempts, jumps, time }) {
            label->setPositionY(label->getPositionY() + gap / 2.f);
        }

        auto text = fmt::format("StartPos: {}%", percent);
        auto startLabel = CCLabelBMFont::create(text.c_str(), time->getFntFile());
        startLabel->setScale(time->getScale());
        startLabel->setPosition({ time->getPositionX(), time->getPositionY() - gap });
        startLabel->setID("startpos-label"_spr);
        m_mainLayer->addChild(startLabel, time->getZOrder());
    }
};

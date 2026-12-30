#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

namespace {
    // Creates an independent editable copy. The source level is never edited.
    GJGameLevel* createSilentCopy(GJGameLevel* source) {
        if (!source || source->m_levelString.empty()) return nullptr;

        auto manager = GameLevelManager::sharedState();
        if (!manager) return nullptr;

        auto copy = manager->createNewLevel();
        if (!copy) return nullptr;

        // Copy the complete level payload and metadata into the new local level.
        copy->copyLevelInfo(source);
        copy->m_levelName = fmt::format("[Silent] {}", source->m_levelName);
        copy->m_levelDesc = "Independent copy created by Silent Level Generator.";
        copy->m_levelString = source->m_levelString;
        copy->m_isEditable = true;
        copy->m_levelType = GJLevelType::Editor;
        return copy;
    }
}

class $modify(SilentLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (!m_playBtnMenu) return true;

        auto sprite = ButtonSprite::create(
            "SILENT GENERATOR",
            "goldFont.fnt",
            "GJ_button_01.png",
            0.65f
        );
        if (!sprite) return true;

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(SilentLevelInfoLayer::onSilentGenerator)
        );
        if (!button) return true;

        button->setID("silent-level-generator-button");
        button->setPosition({0.f, -62.f});
        m_playBtnMenu->addChild(button);
        m_playBtnMenu->updateLayout();
        return true;
    }

    void onSilentGenerator(CCObject*) {
        if (!m_level || m_level->m_levelString.empty()) {
            FLAlertLayer::create(
                "Silent Level Generator",
                "The level data is not available on this device. Download the level first, then try again.",
                "OK"
            )->show();
            return;
        }

        auto copy = createSilentCopy(m_level);
        if (!copy) {
            FLAlertLayer::create(
                "Silent Level Generator",
                "Could not create a separate editable copy. Your original level has not been changed.",
                "OK"
            )->show();
            return;
        }

        auto scene = EditLevelLayer::scene(copy);
        if (!scene) {
            FLAlertLayer::create(
                "Silent Level Generator",
                "The copy was created, but the editor could not be opened. Check your saved levels in the editor.",
                "OK"
            )->show();
            return;
        }

        auto director = CCDirector::sharedDirector();
        if (director) {
            director->replaceScene(CCTransitionFade::create(0.35f, scene));
        }
    }
};

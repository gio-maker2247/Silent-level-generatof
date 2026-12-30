#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

namespace {
    // Make a genuinely separate local level. createNewLevel registers a new
    // editable level; copyLevelInfo copies the source metadata and level data.
    GJGameLevel* makeSilentCopy(GJGameLevel* source) {
        if (!source || source->m_levelString.empty()) return nullptr;

        auto manager = GameLevelManager::sharedState();
        if (!manager) return nullptr;

        auto copy = manager->createNewLevel();
        if (!copy) return nullptr;

        copy->copyLevelInfo(source);
        copy->m_levelName = fmt::format("[Silent] {}", source->m_levelName);
        copy->m_levelString = source->m_levelString;
        copy->m_levelDesc = "Separate working copy generated from the selected source level.";
        copy->m_isEditable = true;
        copy->m_levelType = GJLevelType::Editor;

        return copy;
    }
}

class $modify(SilentLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (m_playBtnMenu) {
            auto sprite = ButtonSprite::create(
                "SILENT GENERATOR",
                "goldFont.fnt",
                "GJ_button_01.png",
                0.65f
            );

            if (sprite) {
                auto button = CCMenuItemSpriteExtra::create(
                    sprite, this,
                    menu_selector(SilentLevelInfoLayer::onSilentGenerator)
                );
                if (button) {
                    button->setID("silent-level-generator-button");
                    button->setPosition({0.f, -62.f});
                    m_playBtnMenu->addChild(button);
                    m_playBtnMenu->updateLayout();
                }
            }
        }
        return true;
    }

    void onSilentGenerator(CCObject*) {
        if (!m_level || m_level->m_levelString.empty()) {
            FLAlertLayer::create(
                "Silent Level Generator",
                "This level has no locally available level data. Download it first, then try again.",
                "OK"
            )->show();
            return;
        }

        auto copy = makeSilentCopy(m_level);
        if (!copy) {
            FLAlertLayer::create(
                "Silent Level Generator",
                "Geometry Dash could not create a separate local copy.",
                "OK"
            )->show();
            return;
        }

        auto scene = EditLevelLayer::scene(copy);
        if (!scene) {
            FLAlertLayer::create(
                "Silent Level Generator",
                "The copy was created, but Geometry Dash could not open it in the editor.",
                "OK"
            )->show();
            return;
        }

        auto transition = CCTransitionFade::create(0.35f, scene);
        CCDirector::sharedDirector()->replaceScene(transition);
    }
};

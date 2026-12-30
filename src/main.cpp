#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

class $modify(SilentLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        // Attach to Geometry Dash's existing play-button menu. This keeps the
        // entry point inside the level information screen's known visible UI.
        if (m_playBtnMenu) {
            auto sprite = ButtonSprite::create(
                "SILENT GENERATOR",
                "goldFont.fnt",
                "GJ_button_01.png",
                0.65f
            );

            if (sprite) {
                auto button = CCMenuItemSpriteExtra::create(
                    sprite,
                    this,
                    menu_selector(SilentLevelInfoLayer::onSilentGenerator)
                );

                if (button) {
                    button->setID("silent-level-generator-button");
                    // The play button remains untouched; place this directly
                    // beneath it in the same menu coordinate space.
                    button->setPosition({0.f, -62.f});
                    m_playBtnMenu->addChild(button);
                    m_playBtnMenu->updateLayout();
                }
            }
        }

        return true;
    }

    void onSilentGenerator(CCObject*) {
        if (!m_level) {
            FLAlertLayer::create(
                "Silent Level Generator",
                "No selected level was found.",
                "OK"
            )->show();
            return;
        }

        auto name = m_level->m_levelName;
        auto creator = m_level->m_creatorName;
        auto levelID = m_level->m_levelID.value();

        auto details = fmt::format(
            "Source level: <cy>{}</c>\nCreator: <cy>{}</c>\nLevel ID: <cy>{}</c>\n\n"
            "The selected source is detected correctly. The conversion engine "
            "(gameplay remix, decoration refinement and playability verification) "
            "is not implemented yet, so this build will not create or alter a level.",
            name, creator, levelID
        );

        FLAlertLayer::create(
            "Silent Level Generator",
            details,
            "OK"
        )->show();
    }
};

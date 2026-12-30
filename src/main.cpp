#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

// The entry point belongs on the selected level's information screen,
// before the player enters the editor. Do not add it to the main menu.
class $modify(SilentLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        // A separate menu keeps the button independent of RobTop's play/edit
        // controls and avoids modifying the main menu.
        auto menu = CCMenu::create();
        if (!menu) return true;

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("SILENT GENERATOR", "goldFont.fnt", "GJ_button_01.png", 0.65f),
            this,
            menu_selector(SilentLevelInfoLayer::onSilentGenerator)
        );
        if (!button) return true;

        button->setID("silent-level-generator-button");
        menu->addChild(button);
        menu->setID("silent-level-generator-menu");

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({winSize.width / 2.f, 42.f});
        this->addChild(menu, 100);
        return true;
    }

    void onSilentGenerator(CCObject*) {
        FLAlertLayer::create(
            "Silent Level Generator",
            "Selected level detected.\n\n"
            "The generator interface is being built for this level screen. "
            "Automatic gameplay conversion and decoration are not implemented yet; "
            "this build does not claim to generate a finished Silent level.",
            "OK"
        )->show();
    }
};

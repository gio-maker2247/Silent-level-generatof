#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

// Visible entry point on the selected level's information screen.
class $modify(SilentLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        auto menu = CCMenu::create();
        if (!menu) return true;

        auto sprite = ButtonSprite::create(
            "SILENT GENERATOR",
            "goldFont.fnt",
            "GJ_button_01.png",
            0.8f
        );
        if (!sprite) return true;

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(SilentLevelInfoLayer::onSilentGenerator)
        );
        if (!button) return true;

        button->setID("silent-level-generator-button");
        menu->addChild(button);
        menu->setID("silent-level-generator-menu");

        // Place it in the upper-right safe visible area, away from the
        // bottom navigation controls where the previous build could be hidden.
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({winSize.width - 112.f, winSize.height - 48.f});
        this->addChild(menu, 9999);
        menu->setVisible(true);
        button->setVisible(true);
        return true;
    }

    void onSilentGenerator(CCObject*) {
        FLAlertLayer::create(
            "Silent Level Generator",
            "Selected level detected.\n\n"
            "This is the visible entry button build. The automatic Silent "
            "gameplay and decoration engine is not implemented yet.",
            "OK"
        )->show();
    }
};

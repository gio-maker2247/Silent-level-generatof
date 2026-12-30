#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// Bootstrap milestone: visible in-game entry point.
// Level conversion is not faked or claimed in this prototype.
class $modify(SLGMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("SILENT", "goldFont.fnt", "GJ_button_01.png", 0.8f),
            this,
            menu_selector(SLGMenuLayer::onSilentGenerator)
        );
        if (button) {
            button->setID("silent-level-generator-button");
            if (auto menu = this->getChildByID("bottom-menu")) {
                menu->addChild(button);
                menu->updateLayout();
            } else {
                button->setPosition({35.f, 35.f});
                this->addChild(button);
            }
        }
        return true;
    }

    void onSilentGenerator(CCObject*) {
        FLAlertLayer::create(
            "Silent Level Generator",
            "Prototype 0.1.0\n\n"
            "Planned: select an existing level, analyse it, create a harder copy, "
            "refine its decoration, and verify it.\n\n"
            "The conversion engine is not implemented in this prototype.",
            "OK"
        )->show();
    }
};

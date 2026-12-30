#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <charconv>
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>

using namespace geode::prelude;

namespace {
    struct Spike {
        double x = 0.0;
        double y = 0.0;
    };

    bool parseNumber(std::string const& value, double& out) {
        try {
            size_t used = 0;
            out = std::stod(value, &used);
            return used == value.size() && std::isfinite(out);
        } catch (...) {
            return false;
        }
    }

    // GD level data is a semicolon-separated list of comma-separated key/value pairs.
    // Object ID 8 is the standard full spike. A second spike is placed directly
    // after each existing standard spike to create a measurable, deterministic
    // gameplay increase while leaving every original object and decoration intact.
    std::string makeHarderLayout(std::string const& source, size_t& added) {
        added = 0;
        std::string result;
        result.reserve(source.size() + source.size() / 8);

        size_t begin = 0;
        while (begin < source.size()) {
            size_t end = source.find(';', begin);
            if (end == std::string::npos) end = source.size();
            std::string object = source.substr(begin, end - begin);
            result += object;

            if (!object.empty()) {
                std::unordered_map<int, std::string> fields;
                size_t p = 0;
                while (p < object.size()) {
                    size_t comma1 = object.find(',', p);
                    if (comma1 == std::string::npos) break;
                    size_t comma2 = object.find(',', comma1 + 1);
                    if (comma2 == std::string::npos) break;
                    int key = 0;
                    try { key = std::stoi(object.substr(p, comma1 - p)); }
                    catch (...) { break; }
                    fields[key] = object.substr(comma1 + 1, comma2 - comma1 - 1);
                    p = comma2 + 1;
                }

                auto idIt = fields.find(1);
                auto xIt = fields.find(2);
                auto yIt = fields.find(3);
                double x = 0.0, y = 0.0;
                if (idIt != fields.end() && idIt->second == "8" &&
                    xIt != fields.end() && yIt != fields.end() &&
                    parseNumber(xIt->second, x) && parseNumber(yIt->second, y)) {
                    // Preserve the original spike and append a standard spike 30 units later.
                    result += ";1,8,2," + fmt::format("{:.3f}", x + 30.0) +
                              ",3," + fmt::format("{:.3f}", y) + ",";
                    ++added;
                }
            }

            if (end < source.size()) result += ';';
            begin = end + 1;
        }
        return result;
    }

    GJGameLevel* createSilentCopy(GJGameLevel* source, size_t& added) {
        if (!source || source->m_levelString.empty()) return nullptr;
        auto manager = GameLevelManager::sharedState();
        if (!manager) return nullptr;

        auto copy = manager->createNewLevel();
        if (!copy) return nullptr;

        copy->copyLevelInfo(source);
        copy->m_levelName = fmt::format("[Silent] {}", source->m_levelName);
        copy->m_levelDesc = "Silent remix: original objects preserved; standard spikes doubled.";
        copy->m_levelString = makeHarderLayout(source->m_levelString, added);
        copy->m_isEditable = true;
        copy->m_levelType = GJLevelType::Editor;
        return copy;
    }
}

class $modify(SilentLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        if (!m_playBtnMenu) return true;

        auto sprite = ButtonSprite::create("SILENT GENERATOR", "goldFont.fnt",
                                           "GJ_button_01.png", 0.65f);
        if (!sprite) return true;
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(SilentLevelInfoLayer::onSilentGenerator)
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
            FLAlertLayer::create("Silent Level Generator",
                "Level data is unavailable. Download the level first.", "OK")->show();
            return;
        }

        size_t added = 0;
        auto copy = createSilentCopy(m_level, added);
        if (!copy) {
            FLAlertLayer::create("Silent Level Generator",
                "Could not create the remix. The original level was not changed.", "OK")->show();
            return;
        }
        if (added == 0) {
            FLAlertLayer::create("Silent Level Generator",
                "No standard spikes (object ID 8) were found. No gameplay changes were made; "
                "the separate copy is still available in the editor.", "OK")->show();
        }

        auto scene = EditLevelLayer::scene(copy);
        if (!scene) {
            FLAlertLayer::create("Silent Level Generator",
                fmt::format("Created [Silent] copy with {} added spikes, but could not open the editor. "
                            "Find the copy in your saved levels.", added), "OK")->show();
            return;
        }
        CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.35f, scene));
    }
};

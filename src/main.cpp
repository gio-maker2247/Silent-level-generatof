#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    struct Object {
        std::string raw;
        int id = 0;
        double x = 0.0;
        double y = 0.0;
        bool valid = false;
    };

    bool number(std::string const& s, double& out) {
        try {
            size_t used = 0;
            out = std::stod(s, &used);
            return used == s.size() && std::isfinite(out);
        } catch (...) { return false; }
    }

    Object parseObject(std::string raw) {
        Object o;
        o.raw = std::move(raw);
        bool hasID = false, hasX = false, hasY = false;
        size_t p = 0;
        while (p < o.raw.size()) {
            auto kEnd = o.raw.find(',', p);
            if (kEnd == std::string::npos) break;
            auto vEnd = o.raw.find(',', kEnd + 1);
            if (vEnd == std::string::npos) break;
            int key = 0;
            try { key = std::stoi(o.raw.substr(p, kEnd - p)); }
            catch (...) { break; }
            auto value = o.raw.substr(kEnd + 1, vEnd - kEnd - 1);
            if (key == 1) { try { o.id = std::stoi(value); hasID = true; } catch (...) {} }
            if (key == 2) hasX = number(value, o.x);
            if (key == 3) hasY = number(value, o.y);
            p = vEnd + 1;
        }
        o.valid = hasID && hasX && hasY;
        return o;
    }

    // Keep every original object byte-for-byte. Clone the complete spike object,
    // changing only its X coordinate so rotation, scale and other properties survive.
    std::string cloneAtX(Object const& source, double x) {
        std::string out;
        out.reserve(source.raw.size() + 16);
        size_t p = 0;
        while (p < source.raw.size()) {
            auto kEnd = source.raw.find(',', p);
            if (kEnd == std::string::npos) { out += source.raw.substr(p); break; }
            auto vEnd = source.raw.find(',', kEnd + 1);
            if (vEnd == std::string::npos) { out += source.raw.substr(p); break; }
            int key = 0;
            try { key = std::stoi(source.raw.substr(p, kEnd - p)); }
            catch (...) { out += source.raw.substr(p); break; }
            out += source.raw.substr(p, kEnd - p + 1);
            if (key == 2) out += fmt::format("{:.3f}", x);
            else out += source.raw.substr(kEnd + 1, vEnd - kEnd - 1);
            out += ',';
            p = vEnd + 1;
        }
        return out;
    }


    std::string scaleObject(Object const& source, double factor) {
        std::string out;
        out.reserve(source.raw.size() + 16);
        bool changed = false;
        size_t p = 0;
        while (p < source.raw.size()) {
            auto kEnd = source.raw.find(',', p);
            if (kEnd == std::string::npos) { out += source.raw.substr(p); break; }
            auto vEnd = source.raw.find(',', kEnd + 1);
            if (vEnd == std::string::npos) { out += source.raw.substr(p); break; }
            int key = 0;
            try { key = std::stoi(source.raw.substr(p, kEnd - p)); }
            catch (...) { out += source.raw.substr(p); break; }
            out += source.raw.substr(p, kEnd - p + 1);
            auto value = source.raw.substr(kEnd + 1, vEnd - kEnd - 1);
            if (key == 32) {
                double oldScale = 1.0;
                if (number(value, oldScale)) {
                    out += fmt::format("{:.3f}", std::clamp(oldScale * factor, 0.1, 3.0));
                    changed = true;
                } else out += value;
            } else out += value;
            out += ',';
            p = vEnd + 1;
        }
        if (!changed) out += "32," + fmt::format("{:.3f}", factor) + ",";
        return out;
    }

    struct Analysis {
        size_t spikes = 0;
        size_t saws = 0;
        size_t additions = 0;
        size_t enlarged = 0;
        std::string levelName;
        std::string profile;
    };

    // Analyze the complete object list before changing anything. New spikes
    // are only placed in clear gaps, never blindly beside every existing spike.
    std::string buffGameplay(std::string const& source, size_t& added, size_t& scaled) {
        added = 0;
        scaled = 0;
        std::vector<Object> objects;
        size_t begin = 0;
        while (begin < source.size()) {
            auto end = source.find(';', begin);
            if (end == std::string::npos) end = source.size();
            if (end > begin) objects.push_back(parseObject(source.substr(begin, end - begin)));
            begin = end + 1;
        }

        size_t spikeCount = 0;
        for (auto const& o : objects) {
            if (!o.valid) continue;
            if (o.id == 8) ++spikeCount;
        }

        // Limit extra spikes on dense levels (e.g. Bloodbath). At most one
        // new obstacle per eight original spikes, and only if its location is
        // clear of every existing object around the same height.
        size_t additionLimit = std::max<size_t>(1, spikeCount / 8);
        std::vector<std::string> additions;
        size_t considered = 0;
        for (auto const& o : objects) {
            if (!o.valid) continue;
            if (o.id == 8) {
                ++considered;
                if (added >= additionLimit) continue;
                double candidateX = o.x + 30.0;
                bool clear = true;
                for (auto const& other : objects) {
                    if (!other.valid || &other == &o) continue;
                    if (std::abs(other.x - candidateX) < 27.0 &&
                        std::abs(other.y - o.y) < 42.0) {
                        clear = false;
                        break;
                    }
                }
                // Do not create a spike immediately before a nearby spike;
                // keep spacing readable and avoid stacking hazards.
                if (clear) {
                    additions.push_back(cloneAtX(o, candidateX));
                    ++added;
                }
            }
        }

        std::string result;
        result.reserve(source.size() + additions.size() * 64);
        for (auto const& object : objects) {
            if (!result.empty()) result += ';';
            if (object.valid && object.id == 8) {
                result += scaleObject(object, 1.12);
                ++scaled;
            } else if (object.valid && (object.id == 88 || object.id == 89)) {
                result += scaleObject(object, 1.08);
                ++scaled;
            } else {
                result += object.raw;
            }
        }
        for (auto const& extra : additions) {
            if (!result.empty()) result += ';';
            result += extra;
        }
        return result;
    }

    Analysis analyzeLevel(GJGameLevel* level) {
        Analysis a;
        if (!level) return a;
        a.levelName = level->m_levelName;
        auto decoded = ZipUtils::decompressString(level->m_levelString, false, 11);
        size_t added = 0, scaled = 0;
        if (!decoded.empty()) {
            std::vector<Object> objects;
            size_t begin = 0;
            while (begin < decoded.size()) {
                auto end = decoded.find(';', begin);
                if (end == std::string::npos) end = decoded.size();
                if (end > begin) {
                    auto o = parseObject(decoded.substr(begin, end - begin));
                    if (o.valid) {
                        if (o.id == 8) ++a.spikes;
                        if (o.id == 88 || o.id == 89) ++a.saws;
                    }
                }
                begin = end + 1;
            }
            auto planned = buffGameplay(decoded, added, scaled);
            a.additions = added;
            a.enlarged = scaled;
        }
        auto lower = a.levelName;
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (lower.find("bloodbath") != std::string::npos) {
            a.profile = "Dense Demon profile: conservative additions to avoid overcrowding.";
        } else if (a.spikes + a.saws > 700) {
            a.profile = "Very dense level profile: only clear gaps will receive new hazards.";
        } else {
            a.profile = "Balanced profile: new hazards are placed only in verified open gaps.";
        }
        return a;
    }

    GJGameLevel* createSilentCopy(GJGameLevel* source, size_t& added, size_t& scaled) {
        if (!source || source->m_levelString.empty()) return nullptr;
        auto manager = GameLevelManager::sharedState();
        if (!manager) return nullptr;
        auto copy = manager->createNewLevel();
        if (!copy) return nullptr;

        copy->copyLevelInfo(source);
        copy->m_levelName = fmt::format("[Silent] {}", source->m_levelName);
        // GJGameLevel stores editor data compressed. Decode it before parsing;
        // editing the compressed Base64 string directly silently changes nothing.
        auto decoded = ZipUtils::decompressString(source->m_levelString, false, 11);
        if (decoded.empty()) return nullptr;

        auto modified = buffGameplay(decoded, added, scaled);
        if (added == 0 && scaled == 0) return nullptr;

        auto encoded = ZipUtils::compressString(modified, false, 11, 11);
        if (encoded.empty()) return nullptr;

        copy->m_levelDesc = fmt::format(
            "Silent remix: {} new spike obstacles and {} enlarged hazards. Original preserved.",
            added, scaled
        );
        copy->m_levelString = encoded;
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
        if (m_level->m_levelName.starts_with("[Silent] ")) {
            FLAlertLayer::create("Silent Level Generator",
                "This is already a Silent copy. Select the original level to create another remix.",
                "OK")->show();
            return;
        }

        auto analysis = analyzeLevel(m_level);
        if (analysis.spikes == 0 && analysis.saws == 0) {
            FLAlertLayer::create("Silent Level Generator",
                "No supported spike or saw hazards were found. The original level was not changed.",
                "OK")->show();
            return;
        }

        auto report = fmt::format(
            "I recognized the level: {}.\n\n"
            "Analysis complete.\n"
            "Original spikes: {}\n"
            "Original saws: {}\n"
            "Planned extra spikes: {}\n"
            "Hazards to enlarge slightly: {}\n\n"
            "{}\n\n"
            "Rate estimate: depends on the final gameplay and a human playtest.\n"
            "Verification: a player such as Zoink would need to verify it manually; "
            "this mod does not claim an official verification.\n\n"
            "Create a separate copy to test? Your original level will stay untouched.",
            analysis.levelName, analysis.spikes, analysis.saws,
            analysis.additions, analysis.enlarged, analysis.profile
        );
        FLAlertLayer::create(this, "SILENT ANALYSIS", report, "Cancel", "Copy Level")->show();
    }

    void FLAlert_Clicked(FLAlertLayer*, bool btn2) {
        if (!btn2 || !m_level || m_level->m_levelString.empty()) return;
        size_t added = 0, scaled = 0;
        auto copy = createSilentCopy(m_level, added, scaled);
        if (!copy) {
            FLAlertLayer::create("Silent Level Generator",
                "The remix could not be created. The original level was not changed.",
                "OK")->show();
            return;
        }
        log::info("Silent remix created: {} new spikes, {} enlarged hazards", added, scaled);
        auto scene = EditLevelLayer::scene(copy);
        if (!scene) {
            FLAlertLayer::create("Silent Level Generator",
                fmt::format("The [Silent] copy was saved with {} extra spikes and {} enlarged hazards. "
                            "Open it from your saved levels.", added, scaled), "OK")->show();
            return;
        }
        CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.35f, scene));
    }
};

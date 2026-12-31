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

        // Extreme human-limit buff: create dense forward spike chains.
        // Each candidate is checked against original objects and already
        // reserved additions so we never blindly duplicate/stack hazards.
        struct Reserved { double x; double y; };
        std::vector<Reserved> reserved;
        std::vector<std::string> additions;
        auto isClear = [&](double x, double y) {
            for (auto const& other : objects) {
                if (!other.valid) continue;
                if (std::abs(other.x - x) < 25.0 &&
                    std::abs(other.y - y) < 38.0) return false;
            }
            for (auto const& spot : reserved) {
                if (std::abs(spot.x - x) < 25.0 &&
                    std::abs(spot.y - y) < 38.0) return false;
            }
            return true;
        };
        for (auto const& o : objects) {
            if (!o.valid || o.id != 8) continue;
            // Two extra spikes per original spike where space permits.
            // This doubles/triples dense sections without placing objects
            // inside existing geometry or on top of another generated spike.
            for (double offset : {30.0, 60.0}) {
                double candidateX = o.x + offset;
                if (isClear(candidateX, o.y)) {
                    additions.push_back(cloneAtX(o, candidateX));
                    reserved.push_back({candidateX, o.y});
                    ++added;
                }
            }
        }

        std::string result;
        result.reserve(source.size() + additions.size() * 64);
        for (auto const& object : objects) {
            if (!result.empty()) result += ';';
            if (object.valid && object.id == 8) {
                result += scaleObject(object, 1.35);
                ++scaled;
            } else if (object.valid && (object.id == 88 || object.id == 89)) {
                result += scaleObject(object, 1.22);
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
            a.profile = "ELIOPOLIS-INSPIRED EXTREME BUFF: dense spike chains and stronger hazards, with collision-space checks.";
        } else if (a.spikes + a.saws > 700) {
            a.profile = "EXTREME DENSE PROFILE: aggressive multi-spike additions in every verified gap.";
        } else {
            a.profile = "EXTREME PROFILE: two extra spike positions per original spike where verified clear.";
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
                                           "GJ_button_01.png", 0.55f);
        if (!sprite) return true;
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(SilentLevelInfoLayer::onSilentGenerator)
        );
        if (!button) return true;
        button->setID("silent-level-generator-button");
        button->setPosition({0.f, -58.f});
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
            "LEVEL: {}\\n\\n"
            "Analysis complete\\n"
            "Spikes: {}  |  Saws: {}\\n"
            "Extra spikes planned: {}\\n"
            "Hazards enlarged: {}\\n\\n"
            "{}\\n\\n"
            "No difficulty cap. Clear-space checks prevent blind stacking.\\n"
            "Zoink-style verification and any rate require a human player.\\n\\n"
            "Copy this level? The original will stay untouched.",
            analysis.levelName, analysis.spikes, analysis.saws,
            analysis.additions, analysis.enlarged, analysis.profile
        );
        FLAlertLayer::create(this, "SILENT ANALYSIS", report, "Leave", "Copy")->show();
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
        FLAlertLayer::create(
            "GOOD LUCK!",
            fmt::format("Your copy [Silent] {} has been saved.\\n"
                        "{} extra spikes and {} enlarged hazards.\\n"
                        "The original level is untouched. Go test your limits!",
                        m_level->m_levelName, added, scaled),
            "OK"
        )->show();
    }
};

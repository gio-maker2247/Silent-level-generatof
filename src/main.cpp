#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <algorithm>
#include <cmath>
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

    struct SpikeGroup {
        double y = 0.0;
        std::vector<size_t> indices;
    };

    std::string buffGameplay(std::string const& source, size_t& added, size_t& scaled) {
        added = 0;
        std::vector<Object> objects;
        size_t begin = 0;
        while (begin < source.size()) {
            auto end = source.find(';', begin);
            if (end == std::string::npos) end = source.size();
            if (end > begin) objects.push_back(parseObject(source.substr(begin, end - begin)));
            begin = end + 1;
        }

        std::vector<size_t> spikes;
        std::vector<size_t> saws;
        for (size_t i = 0; i < objects.size(); ++i) {
            if (!objects[i].valid) continue;
            if (objects[i].id == 8) spikes.push_back(i);
            if (objects[i].id == 88 || objects[i].id == 89) saws.push_back(i);
        }

        std::sort(spikes.begin(), spikes.end(), [&](size_t a, size_t b) {
            if (std::abs(objects[a].y - objects[b].y) > 1.0)
                return objects[a].y < objects[b].y;
            return objects[a].x < objects[b].x;
        });

        std::vector<bool> used(objects.size(), false);
        std::vector<std::string> additions;
        scaled = 0;
        for (auto index : spikes) {
            if (used[index]) continue;
            std::vector<size_t> group{index};
            used[index] = true;
            bool grew = true;
            while (grew) {
                grew = false;
                for (auto candidate : spikes) {
                    if (used[candidate]) continue;
                    for (auto member : group) {
                        if (std::abs(objects[candidate].y - objects[member].y) <= 1.0 &&
                            std::abs(objects[candidate].x - objects[member].x) <= 31.0) {
                            group.push_back(candidate);
                            used[candidate] = true;
                            grew = true;
                            break;
                        }
                    }
                }
            }

            std::sort(group.begin(), group.end(), [&](size_t a, size_t b) {
                return objects[a].x < objects[b].x;
            });
            // Aggressive remix: extend every short spike run to at least four spikes.
            // Longer runs receive two additional spikes, creating a visibly denser challenge.
            if (group.size() == 1) {
                additions.push_back(cloneAtX(objects[group[0]], objects[group[0]].x + 30.0));
                additions.push_back(cloneAtX(objects[group[0]], objects[group[0]].x + 60.0));
                additions.push_back(cloneAtX(objects[group[0]], objects[group[0]].x + 90.0));
                added += 3;
            } else if (group.size() == 2) {
                additions.push_back(cloneAtX(objects[group.back()], objects[group.back()].x + 30.0));
                additions.push_back(cloneAtX(objects[group.back()], objects[group.back()].x + 60.0));
                added += 2;
            } else if (group.size() == 3) {
                additions.push_back(cloneAtX(objects[group.back()], objects[group.back()].x + 30.0));
                additions.push_back(cloneAtX(objects[group.back()], objects[group.back()].x + 60.0));
                added += 2;
            } else {
                additions.push_back(cloneAtX(objects[group.back()], objects[group.back()].x + 30.0));
                additions.push_back(cloneAtX(objects[group.back()], objects[group.back()].x + 60.0));
                added += 2;
            }
        }

        // Add a second saw after each existing saw, preserving its rotation and properties.
        // Keep a generous horizontal offset so it is a separate obstacle rather than a duplicate.
        size_t sawsAdded = 0;
        for (auto index : saws) {
            additions.push_back(cloneAtX(objects[index], objects[index].x + 96.0));
            ++sawsAdded;
        }

        std::string result;
        result.reserve(source.size() + additions.size() * 48);
        for (auto const& object : objects) {
            if (!result.empty()) result += ';';
            if (object.valid && (object.id == 8 || object.id == 88 || object.id == 89)) {
                result += scaleObject(object, object.id == 8 ? 1.18 : 1.15);
                ++scaled;
            } else result += object.raw;
        }
        for (auto const& extra : additions) {
            if (!result.empty()) result += ';';
            result += extra;
        }
        return result;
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

        size_t added = 0, scaled = 0;
        auto copy = createSilentCopy(m_level, added, scaled);
        if (!copy) {
            FLAlertLayer::create("Silent Level Generator",
                "The level data could not be decoded or contains no supported spike/saw hazards. "
                "No empty copy was created and the original was not changed.", "OK")->show();
            return;
        }
        log::info("Silent remix created: {} new spikes, {} enlarged hazards", added, scaled);
        auto scene = EditLevelLayer::scene(copy);
        if (!scene) {
            FLAlertLayer::create("Silent Level Generator",
                fmt::format("Created [Silent] copy: {} added spikes, {} hazards enlarged. "
                            "Could not open the editor; find the copy in your saved levels.", added, scaled), "OK")->show();
            return;
        }
        CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.35f, scene));
    }
};

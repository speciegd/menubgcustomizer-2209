#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <algorithm>
#include <filesystem>
#include <string>

using namespace geode::prelude;

// ---------------------------------------------------------------------------------------------
// File-setting helpers. Geode 6 doesn't allow getSettingValue<std::filesystem::path>, so we read
// the FileSettingV3 directly and turn its path into a UTF-8 string (important on Windows if the
// path contains non-ASCII characters such as Polish letters).
// ---------------------------------------------------------------------------------------------
template <class P>
static std::string pathToString(P const& p) {
    if constexpr (requires { p.u8string(); }) {
        auto u = p.u8string();
        return std::string(reinterpret_cast<char const*>(u.data()), u.size());
    } else if constexpr (requires { p.string(); }) {
        return p.string();
    } else if constexpr (requires { p.toString(); }) {
        return p.toString();
    } else {
        return std::string(p);
    }
}

static std::string getFileSetting(char const* key) {
    auto setting = Mod::get()->getSetting(key);
    if (auto file = cast::typeinfo_pointer_cast<FileSettingV3>(setting)) {
        return pathToString(file->getValue());
    }
    return {};
}

static bool fileExists(std::string const& utf8Path) {
    if (utf8Path.empty()) return false;
    std::u8string u8(reinterpret_cast<char8_t const*>(utf8Path.data()), utf8Path.size());
    std::error_code ec;
    return std::filesystem::is_regular_file(std::filesystem::path(u8), ec);
}

// ---------------------------------------------------------------------------------------------
// Adds the user's image to a layer. It is placed at the same depth as the layer's own background
// (found through its Node ID) but added after it, so it draws on top. With opacity < 255 the
// original background shows through.
// ---------------------------------------------------------------------------------------------
static void applyBackground(CCNode* layer, char const* bgNodeID) {
    if (!layer) return;

    auto path = getFileSetting("background-file");
    if (!fileExists(path)) return;

    auto spr = CCSprite::create(path.c_str());
    if (!spr) {
        log::warn("Could not load background image: {}", path);
        return;
    }

    auto win = CCDirector::get()->getWinSize();
    spr->setID("user-background"_spr);
    spr->setPosition({win.width / 2.f, win.height / 2.f});

    // scale to cover the whole screen
    float scale = std::max(win.width / spr->getContentWidth(), win.height / spr->getContentHeight());
    spr->setScale(scale);

    auto opacity = Mod::get()->getSettingValue<int64_t>("opacity");
    spr->setOpacity(static_cast<GLubyte>(std::clamp<int64_t>(opacity, 0, 255)));

    int z = -10;
    if (auto bg = layer->getChildByID(bgNodeID)) z = bg->getZOrder();
    layer->addChild(spr, z);
}

class $modify(MBGMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        applyBackground(this, "main-menu-bg");
        if (Mod::get()->getSettingValue<bool>("removeGDLogo")) {
            this->removeChildByID("main-title");
        }
        return true;
    }
};

class $modify(MBGCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        if (Mod::get()->getSettingValue<bool>("creatorLayer")) applyBackground(this, "background");
        return true;
    }
};

class $modify(MBGLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        if (Mod::get()->getSettingValue<bool>("levelInfoLayer")) applyBackground(this, "background");
        return true;
    }
};

class $modify(MBGEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (!EditLevelLayer::init(level)) return false;
        if (Mod::get()->getSettingValue<bool>("editLevelLayer")) applyBackground(this, "background");
        return true;
    }
};

class $modify(MBGLevelBrowserLayer, LevelBrowserLayer) {
    bool init(GJSearchObject* search) {
        if (!LevelBrowserLayer::init(search)) return false;
        if (Mod::get()->getSettingValue<bool>("levelBrowserLayer")) applyBackground(this, "background");
        return true;
    }
};

class $modify(MBGLevelSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type)) return false;
        if (Mod::get()->getSettingValue<bool>("levelSearchLayer")) applyBackground(this, "background");
        return true;
    }
};

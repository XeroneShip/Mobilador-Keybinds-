#include <Geode/Geode.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/modify/CCEGLView.hpp>
#include <unordered_map>
#include <algorithm>

using namespace geode::prelude;

static std::string norm(std::string s) {
    std::string o;
    for (char c : s) if (!isspace((unsigned char)c) && c != '_' && c != '-') o += (char)toupper((unsigned char)c);
    return o;
}

static std::optional<enumKeyCodes> parseKey(std::string const& raw) {
    static std::unordered_map<std::string, enumKeyCodes> table = [] {
        std::unordered_map<std::string, enumKeyCodes> t;
        for (char c = 'A'; c <= 'Z'; ++c) t[std::string(1, c)] = (enumKeyCodes)(KEY_A + (c - 'A'));
        enumKeyCodes digits[] = {KEY_Zero, KEY_One, KEY_Two, KEY_Three, KEY_Four, KEY_Five, KEY_Six, KEY_Seven, KEY_Eight, KEY_Nine};
        for (int i = 0; i < 10; ++i) t[std::to_string(i)] = digits[i];
        for (int i = 1; i <= 12; ++i) t["F" + std::to_string(i)] = (enumKeyCodes)(KEY_F1 + (i - 1));
        t["SPACE"] = KEY_Space;   t["UP"] = KEY_Up;       t["DOWN"] = KEY_Down;
        t["LEFT"] = KEY_Left;     t["RIGHT"] = KEY_Right; t["TAB"] = KEY_Tab;
        t["ENTER"] = KEY_Enter;   t["ESC"] = KEY_Escape;  t["ESCAPE"] = KEY_Escape;
        t["BACKSPACE"] = KEY_Backspace; t["DELETE"] = KEY_Delete;
        t["SHIFT"] = KEY_Shift;   t["LSHIFT"] = KEY_LeftShift;  t["RSHIFT"] = KEY_RightShift;
        t["CTRL"] = KEY_Control;  t["LCTRL"] = KEY_LeftControl; t["RCTRL"] = KEY_RightContol;
        t["ALT"] = KEY_Alt;
        return t;
    }();
    auto it = table.find(norm(raw));
    if (it == table.end()) return std::nullopt;
    return it->second;
}

static std::optional<enumKeyCodes> settingKey(char const* id) {
    return parseKey(Mod::get()->getSettingValue<std::string>(id));
}

static std::unordered_map<enumKeyCodes, enumKeyCodes> loadRemaps() {
    std::unordered_map<enumKeyCodes, enumKeyCodes> out;
    std::string s = Mod::get()->getSettingValue<std::string>("remaps");
    size_t start = 0;
    while (start <= s.size()) {
        size_t end = s.find(',', start);
        if (end == std::string::npos) end = s.size();
        std::string pair = s.substr(start, end - start);
        size_t gt = pair.find('>');
        if (gt != std::string::npos) {
            auto from = parseKey(pair.substr(0, gt));
            auto to = parseKey(pair.substr(gt + 1));
            if (from && to) out[*from] = *to;
        }
        start = end + 1;
    }
    return out;
}

static GJBaseGameLayer* activeGame() {
    if (auto pl = PlayLayer::get()) {
        if (!pl->m_isPaused) return pl;
        return nullptr;
    }
    if (auto ed = LevelEditorLayer::get()) {
        if (ed->m_playbackMode == PlaybackMode::Playing) return ed;
    }
    return nullptr;
}

class $modify(MKDispatcher, cocos2d::CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double timestamp) {
        if (auto game = activeGame()) {
            auto j1 = settingKey("jump-p1");
            auto j2 = settingKey("jump-p2");
            if (j1 && key == *j1) {
                if (!repeat) game->handleButton(down, 1, true);
                return true;
            }
            if (j2 && key == *j2) {
                if (!repeat) game->handleButton(down, 1, false);
                return true;
            }
            if ((j1 || j2) && Mod::get()->getSettingValue<bool>("block-default-jump")) {
                if (key == KEY_Space || key == KEY_Up || key == KEY_W) return true;
            }
        }
        auto remaps = loadRemaps();
        auto it = remaps.find(key);
        if (it != remaps.end()) {
            return CCKeyboardDispatcher::dispatchKeyboardMSG(it->second, down, repeat, timestamp);
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, timestamp);
    }
};

#ifdef GEODE_IS_WINDOWS
class $modify(MKView, cocos2d::CCEGLView) {
    void onGLFWMouseCallBack(GLFWwindow* window, int button, int action, int mods) {
        auto name = norm(Mod::get()->getSettingValue<std::string>("mouse-jump"));
        int wanted = -1;
        if (name == "RIGHT") wanted = 1;
        else if (name == "MIDDLE") wanted = 2;
        else if (name == "X1") wanted = 3;
        else if (name == "X2") wanted = 4;
        if (wanted >= 0 && button == wanted) {
            if (auto game = activeGame()) {
                game->handleButton(action == 1, 1, true);
                return;
            }
        }
        CCEGLView::onGLFWMouseCallBack(window, button, action, mods);
    }
};
#endif

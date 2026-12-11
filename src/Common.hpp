#pragma once

#include <Geode/Geode.hpp>
#include <asp/fs/std.hpp>
#include <ctime>

namespace xmas {
    inline bool setting(char const* key) {
        return geode::Mod::get()->getSettingValue<bool>(key);
    }

    // Respeta el ajuste "Solo en diciembre".
    inline bool isActive() {
        if (!setting("only-december")) return true;
        std::time_t now = std::time(nullptr);
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        return local.tm_mon == 11;
    }

    inline cocos2d::ccColor4F rgba(float r, float g, float b, float a = 1.f) {
        return { r, g, b, a };
    }

    constexpr char const* MORE_ICONS_ID = "hiimjustin000.more_icons";
}

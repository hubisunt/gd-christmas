#include "Common.hpp"
#include "Decor.hpp"
#include "IconImport.hpp"

#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GJGarageLayer.hpp>

#include <filesystem>

using namespace geode::prelude;

// Revisa la escena actual varias veces por segundo y añade la decoración que falte.
// Así cubre todas las pantallas sin depender de la firma de cada init().
class XmasTicker : public CCObject {
public:
    void tick(float) {
        xmas::tickScene();
    }
};

// Antes de la pantalla de carga, para que More Icons encuentre el pack al escanear su carpeta.
$on_mod(Loaded) {
    xmas::installBundledIcons();
}

$on_game(Loaded) {
    static auto ticker = new XmasTicker();
    CCScheduler::get()->scheduleSelector(schedule_selector(XmasTicker::tick), ticker, 0.2f, false);
}

class $modify(XmasGameManager, GameManager) {
    std::string getMenuMusicFile() {
        if (xmas::setting("music-enabled") && xmas::isActive()) {
            auto file = Mod::get()->getSettingValue<asp::fs::Path>("music-file");
            if (!file.string().empty() && file.exists()) return file.string();

            // Sin archivo elegido: la música navideña que viene con el mod.
            auto bundled = Mod::get()->getResourcesDir().toStdPath().unwrapOr(std::filesystem::path{}) / "menu-music.ogg";
            std::error_code ec;
            if (std::filesystem::file_size(bundled, ec) > 1024 && !ec) return bundled.string();
        }
        return GameManager::getMenuMusicFile();
    }
};

class $modify(XmasGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;

        auto menu = this->getChildByID("shards-menu");
        if (!menu) return true;

        CCNode* sprite = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        if (sprite) sprite->setScale(0.62f);
        else sprite = ButtonSprite::create("Add", "goldFont.fnt", "GJ_button_01.png", 0.6f);

        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(XmasGarageLayer::onAddPng));
        button->setID("add-png-button"_spr);
        menu->addChild(button);
        menu->updateLayout();
        return true;
    }

    void onAddPng(CCObject*) {
        xmas::pickAndImportIcon(m_iconType);
    }
};

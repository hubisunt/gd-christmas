#include "Decor.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

using namespace geode::prelude;

namespace xmas {

namespace {
    std::mt19937& rng() {
        static std::mt19937 gen{ std::random_device{}() };
        return gen;
    }

    float rand01() {
        return std::uniform_real_distribution<float>(0.f, 1.f)(rng());
    }

    constexpr float PI = 3.14159265f;

    const std::array<ccColor4F, 4> BULB_COLORS = {
        ccColor4F{ 1.00f, 0.22f, 0.22f, 1.f },  // rojo
        ccColor4F{ 0.20f, 0.85f, 0.35f, 1.f },  // verde
        ccColor4F{ 1.00f, 0.82f, 0.15f, 1.f },  // dorado
        ccColor4F{ 0.25f, 0.55f, 1.00f, 1.f },  // azul
    };

    const ccColor4F OUTLINE = { 0.05f, 0.05f, 0.07f, 1.f };
    const ccColor4F SNOW = { 0.96f, 0.98f, 1.f, 1.f };
    const ccColor4F SNOW_SHADE = { 0.58f, 0.74f, 0.92f, 1.f };

    int snowCount() {
        auto amount = Mod::get()->getSettingValue<std::string>("snow-amount");
        if (amount == "Baja") return 35;
        if (amount == "Alta") return 120;
        return 70;
    }
}

// ---------------------------------------------------------------- SnowFall

SnowFall* SnowFall::create(CCSize const& size, int count) {
    auto ret = new SnowFall();
    if (ret->init(size, count)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool SnowFall::init(CCSize const& size, int count) {
    if (!CCNode::init()) return false;
    m_size = size;
    m_draw = CCDrawNode::create();
    this->addChild(m_draw);
    m_flakes.resize(count);
    for (auto& flake : m_flakes) this->respawn(flake, true);
    this->scheduleUpdate();
    return true;
}

void SnowFall::respawn(Flake& flake, bool anywhere) {
    flake.radius = 0.8f + rand01() * 1.7f;
    flake.speed = 18.f + flake.radius * 14.f + rand01() * 10.f;
    flake.phase = rand01() * PI * 2.f;
    flake.sway = 6.f + rand01() * 14.f;
    flake.pos.x = rand01() * m_size.width;
    flake.pos.y = anywhere ? rand01() * m_size.height : m_size.height + 4.f + rand01() * 20.f;
}

void SnowFall::update(float dt) {
    m_time += dt;
    m_draw->clear();
    for (auto& flake : m_flakes) {
        flake.pos.y -= flake.speed * dt;
        flake.pos.x += std::sin(m_time * 1.3f + flake.phase) * flake.sway * dt;
        if (flake.pos.y < -4.f) this->respawn(flake, false);
        if (flake.pos.x < -4.f) flake.pos.x += m_size.width + 8.f;
        if (flake.pos.x > m_size.width + 4.f) flake.pos.x -= m_size.width + 8.f;
        m_draw->drawDot(flake.pos, flake.radius, { 1.f, 1.f, 1.f, 0.85f });
    }
}

// ---------------------------------------------------------------- Garland

Garland* Garland::create(float width, float topY) {
    auto ret = new Garland();
    if (ret->init(width, topY)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool Garland::init(float width, float topY) {
    if (!CCNode::init()) return false;

    m_wire = CCDrawNode::create();
    m_bulbs = CCDrawNode::create();
    this->addChild(m_wire);
    this->addChild(m_bulbs);

    // Festones a lo largo del borde superior.
    int scallops = std::max(3, static_cast<int>(width / 110.f));
    float scallopWidth = width / scallops;
    float sag = 11.f;
    float top = topY - 2.f;
    auto wireColor = rgba(0.10f, 0.30f, 0.14f);

    for (int s = 0; s < scallops; s++) {
        float x0 = s * scallopWidth;
        CCPoint prev = { x0, top };
        constexpr int SAMPLES = 14;
        for (int i = 1; i <= SAMPLES; i++) {
            float t = static_cast<float>(i) / SAMPLES;
            CCPoint cur = { x0 + t * scallopWidth, top - sag * std::sin(PI * t) };
            m_wire->drawSegment(prev, cur, 1.8f, OUTLINE);
            m_wire->drawSegment(prev, cur, 1.0f, wireColor);
            prev = cur;
        }
        for (float t : { 0.25f, 0.5f, 0.75f }) {
            m_bulbPos.push_back({ x0 + t * scallopWidth, top - sag * std::sin(PI * t) - 5.f });
        }
    }

    this->drawBulbs();
    auto interval = static_cast<float>(Mod::get()->getSettingValue<double>("garland-speed"));
    this->schedule(schedule_selector(Garland::blink), std::max(0.1f, interval));
    return true;
}

void Garland::blink(float) {
    m_phase++;
    this->drawBulbs();
}

void Garland::drawBulbs() {
    m_bulbs->clear();
    for (size_t i = 0; i < m_bulbPos.size(); i++) {
        auto const& pos = m_bulbPos[i];
        auto color = BULB_COLORS[i % BULB_COLORS.size()];
        bool lit = (i + m_phase) % 2 == 0;
        if (!lit) {
            color.r *= 0.45f;
            color.g *= 0.45f;
            color.b *= 0.45f;
        }
        if (lit) m_bulbs->drawDot(pos, 7.5f, { color.r, color.g, color.b, 0.22f });
        // casquillo
        m_bulbs->drawSegment({ pos.x, pos.y + 2.5f }, { pos.x, pos.y + 5.f }, 2.3f, OUTLINE);
        m_bulbs->drawSegment({ pos.x, pos.y + 2.5f }, { pos.x, pos.y + 5.f }, 1.4f, rgba(0.55f, 0.55f, 0.6f));
        // bombilla
        m_bulbs->drawDot(pos, 4.2f, OUTLINE);
        m_bulbs->drawDot(pos, 3.2f, color);
        if (lit) m_bulbs->drawDot({ pos.x - 1.f, pos.y + 1.f }, 1.0f, { 1.f, 1.f, 1.f, 0.8f });
    }
}

// ---------------------------------------------------------------- piezas sueltas

namespace {
    CCDrawNode* createSnowPiles(float width) {
        auto draw = CCDrawNode::create();
        std::vector<std::pair<CCPoint, float>> mounds;
        float x = -6.f;
        while (x < width + 12.f) {
            float r = 8.f + rand01() * 7.f;
            mounds.push_back({ { x, -2.f + rand01() * 3.f }, r });
            x += r * 1.15f;
        }
        for (auto const& [pos, r] : mounds) draw->drawDot(pos, r + 1.6f, SNOW_SHADE);
        for (auto const& [pos, r] : mounds) draw->drawDot(pos, r, SNOW);
        return draw;
    }

    CCNode* createHat() {
        auto hat = CCDrawNode::create();
        // cono rojo
        CCPoint cone[] = { { -11.f, 2.f }, { 11.f, 2.f }, { 6.f, 19.f } };
        hat->drawPolygon(cone, 3, rgba(0.86f, 0.12f, 0.16f), 1.3f, OUTLINE);
        // borde de pelo blanco
        for (float x = -11.f; x <= 11.f; x += 3.7f) hat->drawDot({ x, 1.5f }, 3.6f, OUTLINE);
        for (float x = -11.f; x <= 11.f; x += 3.7f) hat->drawDot({ x, 1.5f }, 2.6f, SNOW);
        // pompón
        hat->drawDot({ 6.f, 19.f }, 3.9f, OUTLINE);
        hat->drawDot({ 6.f, 19.f }, 2.9f, SNOW);
        return hat;
    }

    // Coloca un nodo justo encima del fondo de la capa y por debajo del resto (botones, textos...).
    void insertAboveBackground(CCNode* layer, CCNode* node, bool colorLayer) {
        layer->sortAllChildren();
        CCNode* bottom = nullptr;
        if (auto children = layer->getChildren()) {
            for (auto child : CCArrayExt<CCNode*>(children)) {
                if (child->getZOrder() < 0 && colorLayer) continue;
                bottom = child;
                break;
            }
        }

        if (colorLayer || !bottom) {
            // Popups: primero entre los hijos de z 0, encima del oscurecido.
            int z = bottom ? std::min(0, bottom->getZOrder()) : 0;
            layer->addChild(node, z);
            node->setOrderOfArrival(0);
            return;
        }

        layer->addChild(node, bottom->getZOrder());
        node->setOrderOfArrival(bottom->getOrderOfArrival());
    }

    void removeDecor(CCNode* layer) {
        for (auto id : { "decor"_spr, "snowfall"_spr }) {
            if (auto node = layer->getChildByID(id)) node->removeFromParent();
        }
    }
}

void decorateLayer(CCNode* layer, bool fullScreen, bool withSnow) {
    if (!layer) return;

    if (!isActive()) {
        removeDecor(layer);
        return;
    }

    auto size = CCDirector::get()->getWinSize();
    bool colorLayer = typeinfo_cast<CCLayerColor*>(layer) != nullptr;

    if (!layer->getChildByID("decor"_spr)) {
        auto decor = CCNode::create();
        decor->setID("decor"_spr);
        decor->setContentSize(size);

        if (fullScreen && setting("tint")) {
            auto tint = CCLayerColor::create({ 150, 200, 255, 26 }, size.width, size.height);
            decor->addChild(tint);
        }
        if (setting("snow-piles")) decor->addChild(createSnowPiles(size.width));
        if (setting("garland")) {
            if (auto garland = Garland::create(size.width, size.height)) decor->addChild(garland);
        }

        // Si la capa está desplazada (p. ej. popups), compensa para usar coordenadas de pantalla.
        decor->setPosition(layer->convertToNodeSpace({ 0.f, 0.f }));
        insertAboveBackground(layer, decor, colorLayer);
    }

    if (withSnow && setting("snow") && !layer->getChildByID("snowfall"_spr)) {
        if (auto snow = SnowFall::create(size, snowCount())) {
            snow->setID("snowfall"_spr);
            snow->setPosition(layer->convertToNodeSpace({ 0.f, 0.f }));
            layer->addChild(snow, 1000);
        }
    }
}

void ensureHat(CCNode* iconSprite) {
    if (!iconSprite) return;
    auto existing = iconSprite->getChildByID("hat"_spr);

    if (!setting("hats") || !isActive()) {
        if (existing) existing->removeFromParent();
        return;
    }

    auto size = iconSprite->getContentSize();
    if (!existing) {
        existing = createHat();
        existing->setID("hat"_spr);
        iconSprite->addChild(existing, 100);
    }
    float scale = std::clamp(size.width / 30.f, 0.6f, 1.6f);
    existing->setScale(scale);
    existing->setRotation(-12.f);
    existing->setPosition({ size.width * 0.5f, size.height - 3.f * scale });
}

// ---------------------------------------------------------------- recorrido de la escena

namespace {
    // Capas de menú a pantalla completa.
    bool isMenuScreen(CCNode* node) {
        return typeinfo_cast<LevelSelectLayer*>(node)
            || typeinfo_cast<CreatorLayer*>(node)
            || typeinfo_cast<LevelSearchLayer*>(node)
            || typeinfo_cast<LevelBrowserLayer*>(node)
            || typeinfo_cast<LevelInfoLayer*>(node)
            || typeinfo_cast<EditLevelLayer*>(node)
            || typeinfo_cast<GJGarageLayer*>(node)
            || typeinfo_cast<LeaderboardsLayer*>(node)
            || typeinfo_cast<GauntletSelectLayer*>(node)
            || typeinfo_cast<SecretRewardsLayer*>(node)
            || typeinfo_cast<LevelAreaLayer*>(node)
            || typeinfo_cast<LevelAreaInnerLayer*>(node)
            || typeinfo_cast<LevelListLayer*>(node)
            || typeinfo_cast<GJShopLayer*>(node)
            || typeinfo_cast<SecretLayer*>(node)
            || typeinfo_cast<SecretLayer2*>(node)
            || typeinfo_cast<SecretLayer3*>(node)
            || typeinfo_cast<SecretLayer4*>(node)
            || typeinfo_cast<SecretLayer5*>(node)
            || typeinfo_cast<SecretLayer6*>(node);
    }

    bool isPauseScreen(CCNode* node) {
        return typeinfo_cast<PauseLayer*>(node)
            || typeinfo_cast<EditorPauseLayer*>(node)
            || typeinfo_cast<EndLevelLayer*>(node);
    }
}

void tickScene() {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene || typeinfo_cast<CCTransitionScene*>(scene)) return;
    auto children = scene->getChildren();
    if (!children) return;

    for (auto child : CCArrayExt<CCNode*>(children)) {
        if (auto menu = typeinfo_cast<MenuLayer*>(child)) {
            // El menú principal ya tiene su propia nieve.
            decorateLayer(menu, true, false);
            if (auto game = menu->getChildByType<MenuGameLayer>(0)) {
                if (game->m_playerObject) ensureHat(game->m_playerObject->m_iconSprite);
            }
        }
        else if (isMenuScreen(child)) {
            decorateLayer(child, true, true);
            if (auto garage = typeinfo_cast<GJGarageLayer*>(child)) {
                if (garage->m_playerObject) ensureHat(garage->m_playerObject->m_firstLayer);
            }
        }
        else if (isPauseScreen(child)) {
            if (setting("pause-menus")) decorateLayer(child, false, true);
            else removeDecor(child);
        }
    }
}

}

#pragma once

#include "Common.hpp"

namespace xmas {
    // Nieve que cae, dibujada con CCDrawNode (no bloquea toques).
    class SnowFall : public cocos2d::CCNode {
    public:
        static SnowFall* create(cocos2d::CCSize const& size, int count);
        void update(float dt) override;

    private:
        struct Flake {
            cocos2d::CCPoint pos;
            float speed;
            float radius;
            float phase;
            float sway;
        };

        bool init(cocos2d::CCSize const& size, int count);
        void respawn(Flake& flake, bool anywhere);

        std::vector<Flake> m_flakes;
        cocos2d::CCDrawNode* m_draw = nullptr;
        cocos2d::CCSize m_size;
        float m_time = 0.f;
    };

    // Guirnalda con bombillas que parpadean en el borde superior.
    class Garland : public cocos2d::CCNode {
    public:
        static Garland* create(float width, float topY);
        void blink(float dt);

    private:
        bool init(float width, float topY);
        void drawBulbs();

        cocos2d::CCDrawNode* m_wire = nullptr;
        cocos2d::CCDrawNode* m_bulbs = nullptr;
        std::vector<cocos2d::CCPoint> m_bulbPos;
        int m_phase = 0;
    };

    // Decora una capa de menú si todavía no lo está. Devuelve true si se ha decorado.
    void decorateLayer(cocos2d::CCNode* layer, bool fullScreen, bool withSnow);

    // Gorro de Papá Noel para un sprite de icono.
    void ensureHat(cocos2d::CCNode* iconSprite);

    // Recorre la escena actual y aplica la decoración que falte.
    void tickScene();
}

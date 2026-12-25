#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// Idea: si haces un click corto en el aire (cubo, ball, spider), el juego lo
// pierde. Aqui se retrasa el "soltar" hasta aterrizar o agotar la ventana.

namespace {
    struct Buffer {
        float held = 0.f;     // tiempo desde que se pulso
        float left = 0.f;     // tiempo restante antes de soltar
        bool pending = false; // hay un "soltar" retenido
    };
    Buffer g_buf[2];

    // En PlayerObject::update, dt va en 1/60 s: un tick de 240 Hz = 0.25
    float window() {
        return Mod::get()->getSettingValue<int64_t>("ticks") * 0.25f;
    }

    bool eligible(PlayerObject* p) {
        return p && !p->m_isOnGround && !p->m_isShip && !p->m_isBird
            && !p->m_isDart && !p->m_isRobot && !p->m_isSwing;
    }
}

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        auto pl = PlayLayer::get();
        bool active = pl && static_cast<GJBaseGameLayer*>(pl) == this
            && button == 1 && Mod::get()->getSettingValue<bool>("enabled");
        if (!active) return GJBaseGameLayer::handleButton(down, button, isPlayer1);

        auto& b = g_buf[isPlayer1 ? 0 : 1];
        if (down) {
            // nuevo click con un "soltar" retenido: soltar primero
            if (b.pending) GJBaseGameLayer::handleButton(false, button, isPlayer1);
            b = {};
        } else {
            auto p = isPlayer1 ? m_player1 : m_player2;
            float left = window() - b.held;
            if (eligible(p) && left > 0.f) {
                b.pending = true;
                b.left = left;
                return;
            }
            b.pending = false;
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(PlayerObject) {
    void update(float dt) {
        bool wasOnGround = m_isOnGround;
        PlayerObject::update(dt);

        auto pl = PlayLayer::get();
        if (!pl) return;
        int i = this == pl->m_player1 ? 0 : this == pl->m_player2 ? 1 : -1;
        if (i < 0) return;

        auto& b = g_buf[i];
        b.held += dt;
        if (!b.pending) return;
        b.left -= dt;
        // si ya estaba en el suelo, este update ya consumio el salto
        if (wasOnGround || b.left <= 0.f) {
            b.pending = false;
            b.held = window(); // para que el "soltar" no se vuelva a retener
            pl->handleButton(false, 1, i == 0);
        }
    }
};

class $modify(PlayLayer) {
    void resetLevel() {
        for (int i = 0; i < 2; i++) {
            if (g_buf[i].pending) {
                g_buf[i].pending = false;
                g_buf[i].held = window();
                this->handleButton(false, 1, i == 0);
            }
            g_buf[i] = {};
        }
        PlayLayer::resetLevel();
    }
};

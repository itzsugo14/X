#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
    struct Buffer {
        float held = 0.f;
        float left = 0.f;
        bool pending = false;
    };
    Buffer g_buf[2];

    char const* key(PlayerObject* p) {
        if (p->m_isShip) return "ticks-ship";
        if (p->m_isBird) return "ticks-ufo";
        if (p->m_isDart) return "ticks-wave";
        if (p->m_isSwing) return "ticks-swing";
        if (p->m_isBall) return "ticks-ball";
        if (p->m_isRobot) return "ticks-robot";
        if (p->m_isSpider) return "ticks-spider";
        return "ticks-cube";
    }

    // un tick de 240 Hz = 0.25 en unidades de dt
    float window(PlayerObject* p) {
        return Mod::get()->getSettingValue<int64_t>(key(p)) * 0.25f;
    }

    // modos en los que aterrizar consume el click
    bool groundMode(PlayerObject* p) {
        return !p->m_isShip && !p->m_isBird && !p->m_isDart && !p->m_isSwing;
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
            if (b.pending) GJBaseGameLayer::handleButton(false, button, isPlayer1);
            b = {};
        } else {
            auto p = isPlayer1 ? m_player1 : m_player2;
            if (p && !(groundMode(p) && p->m_isOnGround)) {
                float left = window(p) - b.held;
                if (left > 0.f) {
                    b.pending = true;
                    b.left = left;
                    return;
                }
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
        if ((groundMode(this) && wasOnGround) || b.left <= 0.f) {
            b.pending = false;
            b.held = 999.f;
            pl->handleButton(false, 1, i == 0);
        }
    }
};

class $modify(PlayLayer) {
    void resetLevel() {
        for (int i = 0; i < 2; i++) {
            if (g_buf[i].pending) {
                g_buf[i].pending = false;
                g_buf[i].held = 999.f;
                this->handleButton(false, 1, i == 0);
            }
            g_buf[i] = {};
        }
        PlayLayer::resetLevel();
    }
};

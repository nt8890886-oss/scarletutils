// Prevent Death V2 + Flip Input On Death V2 (file rieng, khong sua code cua Scarlet)
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;

struct Frame {
    Ref<CheckpointObject> cp;
    bool held[2];              // nut dang dung tai frame do
};
static std::vector<Frame> g_frames;
static bool g_input[2] = {false, false};   // nut dang dung trong game
static bool g_user[2] = {false, false};    // nut ngon tay that
static bool g_userChanged = false;
static bool g_pending = false;
static bool g_rewinding = false;
static bool g_tried = false;               // da thu nut nguoc o cho nay chua
static int g_alive = 100;                  // so buoc song sot tu lan lui
static int g_dead = 0;

static bool flipOn() { return Mod::get()->getSettingValue<bool>("flip-on-death-v2"); }
static bool active() {
    auto pl = PlayLayer::get();
    return pl && pl->m_isPracticeMode &&
        (flipOn() || Mod::get()->getSettingValue<bool>("prevent-death-v2"));
}
static bool supported(PlayerObject* p) { return p && (p->m_isDart || p->m_isBird); }

class $modify(V2BaseLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (button == 1) {
            int i = isPlayer1 ? 0 : 1;
            g_input[i] = down;
            if (!g_rewinding) { g_user[i] = down; g_userChanged = true; }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        if (!active() || g_pending || g_rewinding) return;
        auto pl = PlayLayer::get();
        if (!supported(pl->m_player1)) return;
        if (g_alive < 100) ++g_alive;
        if (auto cp = pl->createCheckpoint()) {
            g_frames.push_back({cp, {g_input[0], g_input[1]}});
            if (g_frames.size() > 4) g_frames.erase(g_frames.begin());
        }
    }
};

// dung nhan vat ngay khi vua chan cai chet
class $modify(V2Player, PlayerObject) {
    void update(float dt) {
        auto pl = PlayLayer::get();
        if (g_pending && pl && (this == pl->m_player1 || this == pl->m_player2)) return;
        PlayerObject::update(dt);
    }
};

class $modify(V2PlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (active() && object != m_anticheatSpike && supported(player) && !g_frames.empty()) {
            if (!g_pending) g_dead = player == m_player2 ? 1 : 0;
            g_pending = true;
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!g_pending) return;
        g_pending = false;
        if (g_frames.empty()) return;

        // song duoc hon 1 buoc thi day la cho chet moi
        if (g_alive > 1) g_tried = false;
        g_alive = 0;

        // luon lui dung 1 frame
        Frame frame = g_frames.back();
        bool p[2] = {frame.held[0], frame.held[1]};
        if (flipOn() && !g_tried) {
            // thu nut nguoc mot lan
            p[g_dead] = !p[g_dead];
            g_tried = true;
            g_userChanged = false;
        } else if (g_userChanged) {
            // ca hai deu chet: dung yen cho ban doi nut
            p[0] = g_user[0];
            p[1] = g_user[1];
        }

        g_rewinding = true;
        Ref<CheckpointObject> cp = frame.cp;
        this->storeCheckpoint(cp);
        this->resetLevel();
        this->removeCheckpoint(false);
        this->handleButton(p[0], 1, true);
        if (m_gameState.m_isDualMode) this->handleButton(p[1], 1, false);
        g_rewinding = false;
    }

    void resetLevel() {
        if (!g_rewinding) {
            g_frames.clear();
            g_pending = g_tried = g_userChanged = false;
            g_input[0] = g_input[1] = g_user[0] = g_user[1] = false;
            g_alive = 100;
        }
        PlayLayer::resetLevel();
    }

    void onQuit() {
        g_frames.clear();
        g_pending = false;
        PlayLayer::onQuit();
    }
};

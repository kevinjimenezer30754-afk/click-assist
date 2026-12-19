#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <vector>
#include "ui.hpp"
using namespace geode::prelude;

static bool g_simulating = false;
static bool g_diedInSim  = false;

struct PendingInput {
    int  delay;
    bool down;
    int  button;
    bool p1;
};

// ---------- SAFE MODE + deteccion de muerte en simulacion ----------
class $modify(AssistPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        m_isTestMode = true;   // no guarda progreso
        return true;
    }

    void levelComplete() {
        m_isTestMode = true;   // no guarda completado
        PlayLayer::levelComplete();
    }

    void destroyPlayer(PlayerObject* p, GameObject* obj) {
        if (g_simulating) {
            g_diedInSim = true;
            return;
        }
        PlayLayer::destroyPlayer(p, obj);
    }
};

// ---------- BOTON EN EL MENU DE PAUSA ----------
class $modify(AssistPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto spr = ButtonSprite::create("Assist");
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AssistPause::onAssist));
        auto menu = CCMenu::create();
        menu->addChild(btn);
        menu->setPosition({70.f, 35.f});
        this->addChild(menu);
    }
    void onAssist(CCObject*) { AssistPopup::create()->show(); }
};

// ---------- LOGICA PRINCIPAL ----------
class $modify(AssistLayer, GJBaseGameLayer) {
    struct Fields {
        std::vector<PendingInput> queue;
    };

    bool modeEnabled(bool isP1) {
        auto p = isP1 ? m_player1 : m_player2;
        if (!p) return false;
        auto m = Mod::get();
        if (p->m_isShip)   return m->getSettingValue<bool>("m-ship");
        if (p->m_isBird)   return m->getSettingValue<bool>("m-ufo");
        if (p->m_isBall)   return m->getSettingValue<bool>("m-ball");
        if (p->m_isDart)   return m->getSettingValue<bool>("m-wave");
        if (p->m_isRobot)  return m->getSettingValue<bool>("m-robot");
        if (p->m_isSpider) return m->getSettingValue<bool>("m-spider");
        if (p->m_isSwing)  return m->getSettingValue<bool>("m-swing");
        return m->getSettingValue<bool>("m-cube");
    }

    // Simula `horizon` pasos aplicando el input con retraso `d`.
    bool survives(PendingInput cand, int horizon) {
        auto pl = PlayLayer::get();
        if (!pl) return true;
        auto f = m_fields.self();

        auto backupQueue = f->queue;
        auto cp = pl->createCheckpoint();

        g_simulating = true;
        g_diedInSim = false;

        if (cand.delay == 0) {
            GJBaseGameLayer::handleButton(cand.down, cand.button, cand.p1);
        } else {
            f->queue.push_back(cand);
        }

        for (int i = 0; i < horizon && !g_diedInSim; i++) {
            GJBaseGameLayer::update(1.f / 240.f);
        }

        g_simulating = false;
        pl->loadFromCheckpoint(cp);
        f->queue = backupQueue;
        return !g_diedInSim;
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        auto m = Mod::get();
        if (g_simulating || !m->getSettingValue<bool>("enabled") || !modeEnabled(isPlayer1)) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }

        auto f = m_fields.self();
        int window  = (int)m->getSettingValue<int64_t>("window");
        int horizon = (int)m->getSettingValue<int64_t>("horizon");

        // Para no desordenar press/release: no antes del ultimo pendiente
        int minDelay = 0;
        for (auto& q : f->queue) minDelay = std::max(minDelay, q.delay);

        for (int d = minDelay; d <= minDelay + window; d++) {
            PendingInput cand{d, down, button, isPlayer1};
            if (!survives(cand, horizon)) continue;

            if (d == 0) GJBaseGameLayer::handleButton(down, button, isPlayer1);
            else        f->queue.push_back(cand);
            return;
        }
        // Nada te salva: input original
        if (minDelay == 0) GJBaseGameLayer::handleButton(down, button, isPlayer1);
        else               f->queue.push_back({minDelay, down, button, isPlayer1});
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        auto f = m_fields.self();
        if (!isHalfTick) {
            for (auto it = f->queue.begin(); it != f->queue.end();) {
                if (--(it->delay) <= 0) {
                    auto in = *it;
                    it = f->queue.erase(it);
                    GJBaseGameLayer::handleButton(in.down, in.button, in.p1);
                } else {
                    ++it;
                }
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

#pragma once
#include <Geode/Geode.hpp>
using namespace geode::prelude;

class AssistPopup : public Popup<> {
protected:
    Slider* m_windowSlider = nullptr;
    Slider* m_horizonSlider = nullptr;
    CCLabelBMFont* m_windowLabel = nullptr;
    CCLabelBMFont* m_horizonLabel = nullptr;

    void addToggle(CCMenu* menu, char const* key, char const* label, CCPoint pos, float scale = 0.6f) {
        auto t = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(AssistPopup::onToggle), scale
        );
        t->setID(key);
        t->toggle(Mod::get()->getSettingValue<bool>(key));
        t->setPosition(pos);
        menu->addChild(t);

        auto l = CCLabelBMFont::create(label, "bigFont.fnt");
        l->setScale(0.42f);
        l->setAnchorPoint({0.f, 0.5f});
        l->setPosition(pos + CCPoint{16.f, 0.f});
        m_mainLayer->addChild(l);
    }

    bool setup() override {
        this->setTitle("Click Assist");
        auto size = m_mainLayer->getContentSize();
        float top = size.height - 45.f;

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->setContentSize(size);
        m_mainLayer->addChild(menu);

        // Interruptor principal
        addToggle(menu, "enabled", "ACTIVAR", {size.width / 2 - 30.f, top}, 0.8f);

        // Modos de juego en 2 columnas
        auto sep = CCLabelBMFont::create("Modos de juego", "goldFont.fnt");
        sep->setScale(0.5f);
        sep->setPosition({size.width / 2, top - 30.f});
        m_mainLayer->addChild(sep);

        struct M { char const* key; char const* name; };
        M modes[] = {
            {"m-cube", "Cubo"},   {"m-ship", "Nave"},
            {"m-ball", "Bola"},   {"m-ufo", "UFO"},
            {"m-wave", "Wave"},   {"m-robot", "Robot"},
            {"m-spider", "Spider"}, {"m-swing", "Swing"},
        };
        for (int i = 0; i < 8; i++) {
            float x = (i % 2 == 0) ? size.width * 0.25f : size.width * 0.58f;
            float y = top - 55.f - (i / 2) * 26.f;
            addToggle(menu, modes[i].key, modes[i].name, {x, y});
        }

        // Slider: ventana
        int w = (int)Mod::get()->getSettingValue<int64_t>("window");
        m_windowSlider = Slider::create(this, menu_selector(AssistPopup::onWindow), 0.8f);
        m_windowSlider->setPosition({size.width / 2, 62.f});
        m_windowSlider->setValue((w - 1) / 29.f);
        m_mainLayer->addChild(m_windowSlider);
        m_windowLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_windowLabel->setScale(0.4f);
        m_windowLabel->setPosition({size.width / 2, 80.f});
        m_mainLayer->addChild(m_windowLabel);

        // Slider: horizonte
        int h = (int)Mod::get()->getSettingValue<int64_t>("horizon");
        m_horizonSlider = Slider::create(this, menu_selector(AssistPopup::onHorizon), 0.8f);
        m_horizonSlider->setPosition({size.width / 2, 25.f});
        m_horizonSlider->setValue((h - 20) / 180.f);
        m_mainLayer->addChild(m_horizonSlider);
        m_horizonLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_horizonLabel->setScale(0.4f);
        m_horizonLabel->setPosition({size.width / 2, 43.f});
        m_mainLayer->addChild(m_horizonLabel);

        refreshLabels();
        return true;
    }

    void refreshLabels() {
        int w = (int)Mod::get()->getSettingValue<int64_t>("window");
        int h = (int)Mod::get()->getSettingValue<int64_t>("horizon");
        m_windowLabel->setString(fmt::format("Ventana: {} pasos", w).c_str());
        m_horizonLabel->setString(fmt::format("Horizonte: {} pasos", h).c_str());
    }

    void onToggle(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        // en el callback, isToggled() devuelve el estado anterior
        Mod::get()->setSettingValue<bool>(t->getID(), !t->isToggled());
    }

    void onWindow(CCObject* sender) {
        float v = static_cast<SliderThumb*>(sender)->getValue();
        Mod::get()->setSettingValue<int64_t>("window", 1 + (int)(v * 29.f + 0.5f));
        refreshLabels();
    }

    void onHorizon(CCObject* sender) {
        float v = static_cast<SliderThumb*>(sender)->getValue();
        Mod::get()->setSettingValue<int64_t>("horizon", 20 + (int)(v * 180.f + 0.5f));
        refreshLabels();
    }

public:
    static AssistPopup* create() {
        auto ret = new AssistPopup();
        if (ret->initAnchored(300.f, 290.f, "GJ_square05.png")) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

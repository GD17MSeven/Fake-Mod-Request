#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/RateLevelLayer.hpp>

using namespace geode::prelude;

// Abre a janela oficial de Rate/Send dos Moderadores
class $modify(FakeModLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        auto modSpr = CCSprite::createWithSpriteFrameName("modBadge_01_001.png");
        if (!modSpr) {
            modSpr = CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
        }
        auto btnSpr = CircleButtonSprite::create(modSpr, CircleBaseColor::Green, CircleBaseSize::Medium);

        auto sendBtn = CCMenuItemSpriteExtra::create(
            btnSpr,
            this,
            menu_selector(FakeModLevelInfoLayer::onFakeModSend)
        );
        sendBtn->setID("fake-mod-send-btn"_spr);

        if (auto leftMenu = this->getChildByID("left-side-menu")) {
            leftMenu->addChild(sendBtn);
            leftMenu->updateLayout();
        }

        return true;
    }

    void onFakeModSend(CCObject*) {
        int id = m_level ? m_level->m_levelID.value() : 0;
        RateLevelLayer::create(id)->show();
    }
};

// Intercepta o botao Submit da janela oficial para simular o envio sem dar erro de servidor
class $modify(FakeRateLevelLayer, RateLevelLayer) {
    void onRate(CCObject* sender) {
        this->onClose(nullptr);
        FLAlertLayer::create(
            "Level Sent",
            "The level has been sent to RobTop for rating!",
            "OK"
        )->show();
    }
};

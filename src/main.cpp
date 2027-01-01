#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/RateLevelLayer.hpp>

using namespace geode::prelude;

class $modify(FakeModLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        // Usa a textura oficial do botao de Rate/Mod do proprio Geometry Dash
        auto btnSpr = CCSprite::createWithSpriteFrameName("GJ_rateBtn_001.png");
        if (!btnSpr) {
            btnSpr = CircleButtonSprite::createWithSpriteFrameName(
                "GJ_starsIcon_001.png", 1.f, CircleBaseColor::Cyan, CircleBaseSize::Medium
            );
        }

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

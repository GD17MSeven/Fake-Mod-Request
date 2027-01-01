#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

class FakeSendPopup : public geode::Popup {
protected:
    std::string m_levelName;
    int m_stars = 10;
    int m_feature = 1; // 0 = Rate, 1 = Feature, 2 = Epic, 3 = Legendary, 4 = Mythic
    CCLabelBMFont* m_starsLabel = nullptr;
    CCLabelBMFont* m_featureLabel = nullptr;

    std::string getFeatureText() {
        switch (m_feature) {
            case 0: return "Star Rate Only";
            case 1: return "Featured";
            case 2: return "Epic";
            case 3: return "Legendary";
            case 4: return "Mythic";
            default: return "Featured";
        }
    }

    void updateLabels() {
        if (m_starsLabel) {
            m_starsLabel->setString(fmt::format("{} Stars", m_stars).c_str());
        }
        if (m_featureLabel) {
            m_featureLabel->setString(getFeatureText().c_str());
        }
    }

    bool init(std::string levelName) {
        if (!Popup::init(320.f, 220.f)) return false;

        m_levelName = levelName;
        this->setTitle("Moderator Level Send");

        auto winSize = m_mainLayer->getContentSize();

        auto infoText = CCLabelBMFont::create(
            fmt::format("Level: {}", m_levelName).c_str(),
            "goldFont.fnt"
        );
        infoText->setScale(0.55f);
        infoText->limitLabelWidth(270.f, 0.55f, 0.2f);
        infoText->setPosition({winSize.width / 2, winSize.height - 52.f});
        m_mainLayer->addChild(infoText);

        // Seletor de Estrelas
        m_starsLabel = CCLabelBMFont::create("10 Stars", "bigFont.fnt");
        m_starsLabel->setScale(0.55f);
        m_starsLabel->setPosition({winSize.width / 2, winSize.height - 92.f});
        m_mainLayer->addChild(m_starsLabel);

        auto starLeftSpr = CCSprite::createWithSpriteFrameName("edit_leftBtn_001.png");
        auto starLeftBtn = CCMenuItemSpriteExtra::create(
            starLeftSpr, this, menu_selector(FakeSendPopup::onStarPrev)
        );
        starLeftBtn->setPosition({winSize.width / 2 - 95.f, winSize.height - 92.f});

        auto starRightSpr = CCSprite::createWithSpriteFrameName("edit_rightBtn_001.png");
        auto starRightBtn = CCMenuItemSpriteExtra::create(
            starRightSpr, this, menu_selector(FakeSendPopup::onStarNext)
        );
        starRightBtn->setPosition({winSize.width / 2 + 95.f, winSize.height - 92.f});

        // Seletor de Feature / Epic / Legendary / Mythic
        m_featureLabel = CCLabelBMFont::create("Featured", "bigFont.fnt");
        m_featureLabel->setScale(0.55f);
        m_featureLabel->setPosition({winSize.width / 2, winSize.height - 132.f});
        m_mainLayer->addChild(m_featureLabel);

        auto featLeftSpr = CCSprite::createWithSpriteFrameName("edit_leftBtn_001.png");
        auto featLeftBtn = CCMenuItemSpriteExtra::create(
            featLeftSpr, this, menu_selector(FakeSendPopup::onFeatPrev)
        );
        featLeftBtn->setPosition({winSize.width / 2 - 95.f, winSize.height - 132.f});

        auto featRightSpr = CCSprite::createWithSpriteFrameName("edit_rightBtn_001.png");
        auto featRightBtn = CCMenuItemSpriteExtra::create(
            featRightSpr, this, menu_selector(FakeSendPopup::onFeatNext)
        );
        featRightBtn->setPosition({winSize.width / 2 + 95.f, winSize.height - 132.f});

        // Botao Send
        auto sendSpr = ButtonSprite::create("Send Level", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto sendBtn = CCMenuItemSpriteExtra::create(
            sendSpr, this, menu_selector(FakeSendPopup::onConfirmSend)
        );
        sendBtn->setPosition({winSize.width / 2, 34.f});

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->addChild(starLeftBtn);
        menu->addChild(starRightBtn);
        menu->addChild(featLeftBtn);
        menu->addChild(featRightBtn);
        menu->addChild(sendBtn);
        m_mainLayer->addChild(menu);

        return true;
    }

    void onStarPrev(CCObject*) {
        m_stars = (m_stars <= 1) ? 10 : m_stars - 1;
        updateLabels();
    }

    void onStarNext(CCObject*) {
        m_stars = (m_stars >= 10) ? 1 : m_stars + 1;
        updateLabels();
    }

    void onFeatPrev(CCObject*) {
        m_feature = (m_feature <= 0) ? 4 : m_feature - 1;
        updateLabels();
    }

    void onFeatNext(CCObject*) {
        m_feature = (m_feature >= 4) ? 0 : m_feature + 1;
        updateLabels();
    }

    void onConfirmSend(CCObject*) {
        std::string level = m_levelName;
        int stars = m_stars;
        std::string feat = getFeatureText();
        this->onClose(nullptr);

        FLAlertLayer::create(
            "Level Sent!",
            fmt::format(
                "Successfully sent <cy>{}</c> to RobTop!\n<cg>Rating:</c> {} Stars ({})",
                level, stars, feat
            ),
            "OK"
        )->show();
    }

public:
    static FakeSendPopup* create(std::string levelName) {
        auto ret = new FakeSendPopup();
        if (ret && ret->init(levelName)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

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
        std::string name = m_level ? m_level->m_levelName : "Unknown Level";
        FakeSendPopup::create(name)->show();
    }
};

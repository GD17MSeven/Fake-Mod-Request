#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

struct FakeRateData {
    bool active = false;
    int stars = 0, tier = 0, demonDiff = 3;
    int origStars = 0, origDiff = 0, origDemon = 0, origDemonDiff = 0, origFeat = 0, origEpic = 0;
    bool origAuto = false;
};

static FakeRateData g_rate;
static LevelInfoLayer* g_layer = nullptr;

class $modify(FakeModLayer, LevelInfoLayer) {
    struct Fields { CCMenuItemSpriteExtra* undoBtn = nullptr; };

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        g_layer = this;
        g_rate = FakeRateData{};
        if (m_level) {
            g_rate.origStars = m_level->m_stars.value();
            g_rate.origDiff = static_cast<int>(m_level->m_difficulty);
            g_rate.origAuto = m_level->m_autoLevel;
            g_rate.origDemon = m_level->m_demon.value();
            g_rate.origDemonDiff = m_level->m_demonDifficulty;
            g_rate.origFeat = m_level->m_featured;
            g_rate.origEpic = m_level->m_isEpic;
        }

                auto starSpr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_starsIcon_001.png", 1.15f, CircleBaseColor::Cyan, CircleBaseSize::Medium
        );
        auto sendBtn = CCMenuItemSpriteExtra::create(
            starSpr,
            this, menu_selector(FakeModLayer::onOpenPopup)
        );
        sendBtn->setID("fake-mod-btn"_spr);

        auto undoSpr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_undoBtn_001.png", 1.f, CircleBaseColor::Pink, CircleBaseSize::Medium
        );
        auto undoBtn = CCMenuItemSpriteExtra::create(undoSpr, this, menu_selector(FakeModLayer::onUndo));
        undoBtn->setID("fake-undo-btn"_spr);
        undoBtn->setVisible(false);
        m_fields->undoBtn = undoBtn;

        if (auto menu = this->getChildByID("left-side-menu")) {
            menu->addChild(sendBtn);
            menu->addChild(undoBtn);
            menu->updateLayout();
        }
        return true;
    }

    void onExit() {
        if (g_layer == this) g_layer = nullptr;
        LevelInfoLayer::onExit();
    }

    void onOpenPopup(CCObject*);

    void startTimer(int stars, int tier, int demonDiff) {
        g_rate.active = true;
        g_rate.stars = stars;
        g_rate.tier = tier;
        g_rate.demonDiff = demonDiff;
        if (m_fields->undoBtn) {
            m_fields->undoBtn->setVisible(true);
            if (auto m = this->getChildByID("left-side-menu")) m->updateLayout();
        }
        this->unschedule(schedule_selector(FakeModLayer::applyRate));
        this->scheduleOnce(schedule_selector(FakeModLayer::applyRate), 10.0f);
        FLAlertLayer::create("MOD: SUGGEST STARS", "Rating submitted!\nUpdating in <cg>10 seconds</c>.", "OK")->show();
    }

    void applyRate(float) {
        if (!g_rate.active || !m_level) return;
        int s = g_rate.stars, t = g_rate.tier;
        m_level->m_autoLevel = (s <= 1);
        m_level->m_demon = (s >= 10) ? 1 : 0;
        m_level->m_demonDifficulty = (s >= 10) ? g_rate.demonDiff : 0;

        if (s <= 1) m_level->m_difficulty = GJDifficulty::Auto;
        else if (s == 2) m_level->m_difficulty = GJDifficulty::Easy;
        else if (s == 3) m_level->m_difficulty = GJDifficulty::Normal;
        else if (s <= 5) m_level->m_difficulty = GJDifficulty::Hard;
        else if (s <= 7) m_level->m_difficulty = GJDifficulty::Harder;
        else if (s <= 9) m_level->m_difficulty = GJDifficulty::Insane;
        else m_level->m_difficulty = GJDifficulty::Demon;

        m_level->m_stars = s;
        m_level->m_featured = (t >= 1) ? 1 : 0;
        m_level->m_isEpic = (t >= 2) ? (t - 1) : 0;

        this->updateLabelValues();
        if (m_difficultySprite) {
            m_difficultySprite->updateDifficultyFrame(
                m_level->getAverageDifficulty(),
                s >= 10 ? GJDifficultyName::Long : GJDifficultyName::Short
            );
            m_difficultySprite->updateFeatureState(static_cast<GJFeatureState>(t));
        }
        FMODAudioEngine::sharedEngine()->playEffect("chest07.ogg");
        Notification::create("Level Rated!", NotificationIcon::Success)->show();
    }

    void onUndo(CCObject*) {
        this->unschedule(schedule_selector(FakeModLayer::applyRate));
        if (m_level) {
            m_level->m_stars = g_rate.origStars;
            m_level->m_difficulty = static_cast<GJDifficulty>(g_rate.origDiff);
            m_level->m_autoLevel = g_rate.origAuto;
            m_level->m_demon = g_rate.origDemon;
            m_level->m_demonDifficulty = g_rate.origDemonDiff;
            m_level->m_featured = g_rate.origFeat;
            m_level->m_isEpic = g_rate.origEpic;
            this->updateLabelValues();
            if (m_difficultySprite) {
                m_difficultySprite->updateDifficultyFrame(
                    m_level->getAverageDifficulty(),
                    g_rate.origDemon > 0 ? GJDifficultyName::Long : GJDifficultyName::Short
                );
                int origT = g_rate.origEpic > 0 ? (g_rate.origEpic + 1) : (g_rate.origFeat > 0 ? 1 : 0);
                m_difficultySprite->updateFeatureState(static_cast<GJFeatureState>(origT));
            }
        }
        g_rate.active = false;
        if (m_fields->undoBtn) {
            m_fields->undoBtn->setVisible(false);
            if (auto m = this->getChildByID("left-side-menu")) m->updateLayout();
        }
        Notification::create("Fake Rate Undone!", NotificationIcon::Info)->show();
    }
};

class ModSuggestPopup : public geode::Popup {
protected:
    int m_stars = 0, m_tier = 1, m_demonDiff = 3;
    GJDifficultySprite* m_face = nullptr;
    CCLabelBMFont* m_diffLbl = nullptr;
    CCLabelBMFont* m_tierLbl = nullptr;
    CCMenuItemSpriteExtra* m_submit = nullptr;
    CCMenuItemSpriteExtra* m_demonBtn = nullptr;
    std::vector<ButtonSprite*> m_btns;

    void refresh() {
        const char* tiers[] = {"Star Rate", "Featured", "Epic", "Legendary", "Mythic"};
        const char* diffs[] = {"NA", "Auto", "Easy", "Normal", "Hard", "Hard", "Harder", "Harder", "Insane", "Insane"};
        const char* demons[] = {"", "", "", "Hard Demon", "Easy Demon", "Medium Demon", "Insane Demon", "Extreme Demon"};
        int faceIds[] = {0, -1, 1, 2, 3, 3, 4, 4, 5, 5, m_demonDiff + 3};

        for (int i = 0; i < 10; i++)
            m_btns[i]->updateBGImage(m_stars == i + 1 ? "GJ_button_01.png" : "GJ_button_04.png");

        m_face->updateDifficultyFrame(faceIds[m_stars], GJDifficultyName::Short);
        m_face->updateFeatureState(static_cast<GJFeatureState>(m_tier));
        m_diffLbl->setString(m_stars == 10 ? demons[m_demonDiff] : diffs[m_stars]);
        m_tierLbl->setString(tiers[m_tier]);
        m_demonBtn->setVisible(m_stars == 10);
        m_submit->setEnabled(m_stars > 0);
        m_submit->setOpacity(m_stars > 0 ? 255 : 150);
    }

    bool init() {
        if (!Popup::init(380.f, 235.f, "GJ_square01.png")) return false;
        this->setTitle("MOD: SUGGEST STARS");
        auto sz = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        for (int i = 1; i <= 10; i++) {
            auto spr = ButtonSprite::create(std::to_string(i).c_str(), 26, true, "bigFont.fnt", "GJ_button_04.png", 30.f, 0.6f);
            m_btns.push_back(spr);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ModSuggestPopup::onStar));
            btn->setTag(i);
            btn->setPosition({55.f + ((i - 1) % 5) * 52.f, sz.height - 68.f - ((i - 1) / 5) * 48.f});
            menu->addChild(btn);
        }

        m_face = GJDifficultySprite::create(0, GJDifficultyName::Short);
        m_face->setPosition({sz.width - 55.f, sz.height - 88.f});
        m_mainLayer->addChild(m_face);

        m_diffLbl = CCLabelBMFont::create("NA", "bigFont.fnt");
        m_diffLbl->setScale(0.38f);
        m_diffLbl->setPosition({sz.width - 55.f, sz.height - 122.f});
        m_mainLayer->addChild(m_diffLbl);

        auto addArrow = [&](const char* spr, float x, SEL_MenuHandler fn) {
            auto b = CCMenuItemSpriteExtra::create(CCSprite::createWithSpriteFrameName(spr), this, fn);
            b->setScale(0.8f);
            b->setPosition({x, 74.f});
            menu->addChild(b);
        };
        addArrow("edit_leftBtn_001.png", sz.width / 2 - 85.f, menu_selector(ModSuggestPopup::onPrevTier));
        addArrow("edit_rightBtn_001.png", sz.width / 2 + 85.f, menu_selector(ModSuggestPopup::onNextTier));

        m_tierLbl = CCLabelBMFont::create("Featured", "goldFont.fnt");
        m_tierLbl->setScale(0.65f);
        m_tierLbl->setPosition({sz.width / 2, 74.f});
        m_mainLayer->addChild(m_tierLbl);

        m_demonBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Demon", "goldFont.fnt", "GJ_button_05.png", 0.55f),
            this, menu_selector(ModSuggestPopup::onDemon)
        );
        m_demonBtn->setPosition({sz.width - 55.f, 74.f});
        menu->addChild(m_demonBtn);

        auto cancel = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Cancel", "goldFont.fnt", "GJ_button_06.png", 0.85f),
            this, menu_selector(ModSuggestPopup::onClose)
        );
        cancel->setPosition({sz.width / 2 - 68.f, 32.f});
        menu->addChild(cancel);

        m_submit = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Submit", "goldFont.fnt", "GJ_button_01.png", 0.85f),
            this, menu_selector(ModSuggestPopup::onSubmit)
        );
        m_submit->setPosition({sz.width / 2 + 68.f, 32.f});
        menu->addChild(m_submit);

        refresh();
        return true;
    }

    void onStar(CCObject* s) { m_stars = s->getTag(); refresh(); }
    void onPrevTier(CCObject*) { m_tier = (m_tier <= 0) ? 4 : m_tier - 1; refresh(); }
    void onNextTier(CCObject*) { m_tier = (m_tier >= 4) ? 0 : m_tier + 1; refresh(); }
void onDemon(CCObject*) { m_demonDiff = (m_demonDiff >= 7) ? 3 : m_demonDiff + 1; refresh(); }
void onSubmit(CCObject*) {
if (m_stars <= 0) return;
int s = m_stars, t = m_tier, d = m_demonDiff;
this->onClose(nullptr);
if (g_layer) static_cast<FakeModLayer*>(g_layer)->startTimer(s, t, d);
}
public:
static ModSuggestPopup* create() {
auto r = new ModSuggestPopup();
if (r && r->init()) { r->autorelease(); return r; }
delete r;
return nullptr;
}
};
void FakeModLayer::onOpenPopup(CCObject*) { ModSuggestPopup::create()->show(); }

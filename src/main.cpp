#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/RateLevelLayer.hpp>

using namespace geode::prelude;

struct FakeRateData {
    bool active = false;
    bool applied = false;
    int targetStars = 0;

    // Guarda os dados originais para o botao Desfazer
    int origStars = 0;
    int origDifficulty = 0;
    bool origAuto = false;
    int origDemon = 0;
    int origDemonDifficulty = 0;
};

static FakeRateData g_fakeRate;
static LevelInfoLayer* g_currentLayer = nullptr;

class $modify(FakeModLevelInfoLayer, LevelInfoLayer) {
    struct Fields {
        CCMenuItemSpriteExtra* undoBtn = nullptr;
    };

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        g_currentLayer = this;
        g_fakeRate = FakeRateData{};

        // Salva os valores originais do nivel ao abrir
        if (m_level) {
            g_fakeRate.origStars = m_level->m_stars.value();
            g_fakeRate.origDifficulty = static_cast<int>(m_level->m_difficulty);
            g_fakeRate.origAuto = m_level->m_autoLevel;
            g_fakeRate.origDemon = m_level->m_demon.value();
            g_fakeRate.origDemonDifficulty = m_level->m_demonDifficulty;
        }

        // Botao oficial azul com estrela amarela (GJ_rateBtn_001.png)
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

        // Botao de Desfazer (aparece apos aplicar ou enquanto aguarda os 10s)
        auto undoIcon = CCSprite::createWithSpriteFrameName("GJ_undoBtn_001.png");
        if (!undoIcon) {
            undoIcon = CCSprite::createWithSpriteFrameName("GJ_deleteIcon_001.png");
        }
        auto undoSpr = CircleButtonSprite::create(undoIcon, CircleBaseColor::Pink, CircleBaseSize::Medium);
        auto undoBtn = CCMenuItemSpriteExtra::create(
            undoSpr,
            this,
            menu_selector(FakeModLevelInfoLayer::onUndoFakeRate)
        );
        undoBtn->setID("fake-mod-undo-btn"_spr);
        undoBtn->setVisible(false);
        m_fields->undoBtn = undoBtn;

        if (auto leftMenu = this->getChildByID("left-side-menu")) {
            leftMenu->addChild(sendBtn);
            leftMenu->addChild(undoBtn);
            leftMenu->updateLayout();
        }

        return true;
    }

    void onExit() {
        if (g_currentLayer == this) {
            g_currentLayer = nullptr;
        }
        LevelInfoLayer::onExit();
    }

    void onFakeModSend(CCObject*) {
        int id = m_level ? m_level->m_levelID.value() : 0;
        RateLevelLayer::create(id)->show();
    }

    void startFakeRateTimer(int stars) {
        g_fakeRate.active = true;
        g_fakeRate.applied = false;
        g_fakeRate.targetStars = stars;

        if (m_fields->undoBtn) {
            m_fields->undoBtn->setVisible(true);
            if (auto leftMenu = this->getChildByID("left-side-menu")) {
                leftMenu->updateLayout();
            }
        }

        this->unschedule(schedule_selector(FakeModLevelInfoLayer::applyFakeRate));
        this->scheduleOnce(schedule_selector(FakeModLevelInfoLayer::applyFakeRate), 10.0f);
    }

    void applyFakeRate(float) {
        if (!g_fakeRate.active || !m_level) return;

        int stars = g_fakeRate.targetStars;
        g_fakeRate.applied = true;

        // Reseta flags antes de aplicar a dificuldade correspondente as estrelas
        m_level->m_autoLevel = false;
        m_level->m_demon = 0;
        m_level->m_demonDifficulty = 0;

        if (stars <= 1) {
            m_level->m_autoLevel = true;
            m_level->m_difficulty = GJDifficulty::Auto;
        } else if (stars == 2) {
            m_level->m_difficulty = GJDifficulty::Easy;
        } else if (stars == 3) {
            m_level->m_difficulty = GJDifficulty::Normal;
        } else if (stars == 4 || stars == 5) {
            m_level->m_difficulty = GJDifficulty::Hard;
        } else if (stars == 6 || stars == 7) {
            m_level->m_difficulty = GJDifficulty::Harder;
        } else if (stars == 8 || stars == 9) {
            m_level->m_difficulty = GJDifficulty::Insane;
        } else {
            m_level->m_demon = 1;
            m_level->m_difficulty = GJDifficulty::Demon;
            m_level->m_demonDifficulty = 3; // Hard Demon padrao
        }

        m_level->m_stars = stars;

        // Atualiza a carinha e o numero de estrelas na tela do nivel
        this->updateLabelValues();
        if (m_difficultySprite) {
            m_difficultySprite->updateDifficultyFrame(
                m_level->getAverageDifficulty(),
                m_level->m_demon.value() > 0 ? GJDifficultyName::Long : GJDifficultyName::Short
            );
        }

        GameSoundManager::sharedManager()->playEffect("chest07.ogg");
        Notification::create("Level Rated!", NotificationIcon::Success)->show();
    }

    void onUndoFakeRate(CCObject*) {
        this->unschedule(schedule_selector(FakeModLevelInfoLayer::applyFakeRate));

        if (m_level) {
            m_level->m_stars = g_fakeRate.origStars;
            m_level->m_difficulty = static_cast<GJDifficulty>(g_fakeRate.origDifficulty);
            m_level->m_autoLevel = g_fakeRate.origAuto;
            m_level->m_demon = g_fakeRate.origDemon;
            m_level->m_demonDifficulty = g_fakeRate.origDemonDifficulty;

            this->updateLabelValues();
            if (m_difficultySprite) {
                m_difficultySprite->updateDifficultyFrame(
                    m_level->getAverageDifficulty(),
                    m_level->m_demon.value() > 0 ? GJDifficultyName::Long : GJDifficultyName::Short
                );
            }
        }

        g_fakeRate.active = false;
        g_fakeRate.applied = false;

        if (m_fields->undoBtn) {
            m_fields->undoBtn->setVisible(false);
            if (auto leftMenu = this->getChildByID("left-side-menu")) {
                leftMenu->updateLayout();
            }
        }

        Notification::create("Fake Rate Undone!", NotificationIcon::Info)->show();
    }
};

class $modify(FakeRateLevelLayer, RateLevelLayer) {
    void onRate(CCObject* sender) {
        int chosenStars = m_levelRate > 0 ? m_levelRate : 5;
        this->onClose(nullptr);

        if (g_currentLayer) {
            static_cast<FakeModLevelInfoLayer*>(g_currentLayer)->startFakeRateTimer(chosenStars);
        }

        FLAlertLayer::create(
            "Level Sent",
            fmt::format(
                "The level has been sent to RobTop for <cy>{} Stars</c>!\nIt will update in <cg>10 seconds</c>.",
                chosenStars
            ),
            "OK"
        )->show();
    }
};

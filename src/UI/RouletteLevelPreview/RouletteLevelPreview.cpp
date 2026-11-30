#include "RouletteLevelPreview.hpp"

using namespace geode::prelude;

namespace TailyUI {
    RouletteLevelPreview* RouletteLevelPreview::create(char const* key, float width, float height) {
        auto ret = new RouletteLevelPreview(key, width, height);
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool RouletteLevelPreview::init() {
        if (!LevelCell::init()) return false;

        setAnchorPoint({ 0.5f, 0.5f });

        auto origBG = getChildByType<cocos2d::CCLayerColor>(0);
        if (!origBG) return false;

        setContentSize(origBG->getContentSize());
        origBG->setVisible(false);

        m_bg = NineSlice::create("GJ_square01.png");
        m_bg->setContentSize(origBG->getContentSize() + ccp(4.0f, 4.0f));
        m_bg->setZOrder(-1);
        addChildAtPosition(m_bg, Anchor::Center, {});

        m_loadingSpinner = LoadingSpinner::create(40.0f);
        addChildAtPosition(m_loadingSpinner, Anchor::Center, {});

        m_mainLayer->setPosition({ 0.0f, 0.0f });

        return true;
    }

    void RouletteLevelPreview::loadFromID(int levelID) {
        auto glm = GameLevelManager::get();
        glm->m_levelManagerDelegate = this;
        auto searchObject = GJSearchObject::create(
            SearchType::Search, numToString(levelID)
        );

        std::string key = searchObject->getKey();
        auto storedLevels = glm->getStoredOnlineLevels(
            key.substr(std::max<ptrdiff_t>(0, key.size() - 256)).data()
        );
        
        if (storedLevels) {
            loadLevelsFinished(storedLevels, "", 0);
        }
        else {
            glm->getOnlineLevels(searchObject);
        }
    }

    void RouletteLevelPreview::loadLevelsFinished(CCArray* levels, char const*, int) {
        auto level = typeinfo_cast<GJGameLevel*>(levels->objectAtIndex(0));
        if (!level) {
            log::error("Failed to parse level.");
            loadLevelsFailed("", 0);
            return;
        }

        loadFromLevel(level);

        auto playSprite = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
        playSprite->setScale(0.7f);
        m_button->setSprite(playSprite);

        m_loadingSpinner->setVisible(false);
    }

    void RouletteLevelPreview::loadLevelsFailed(const char*, int) {
        log::error("Failed to load level.");
        m_loadingSpinner->setVisible(false);
    }

    void RouletteLevelPreview::onExit() {
        auto glm = GameLevelManager::get();
        glm->m_levelManagerDelegate = nullptr;

        LevelCell::onExit();
    }
}
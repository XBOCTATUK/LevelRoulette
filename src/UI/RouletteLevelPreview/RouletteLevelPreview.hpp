#pragma once

namespace TailyUI {
    class RouletteLevelPreview : public LevelCell, public LevelManagerDelegate {
    public:
        RouletteLevelPreview(char const* key, float width, float height) : LevelCell(key, width, height) {}

        static RouletteLevelPreview* create(char const* key, float width, float height);
        void loadFromID(int levelID);

    protected:
        geode::NineSlice* m_bg = nullptr;
        geode::LoadingSpinner* m_loadingSpinner = nullptr;

        bool init() override;

        void loadLevelsFinished(cocos2d::CCArray* levels, char const*, int) override;
        void loadLevelsFailed(char const*, int) override;
        void draw() override {}
        void onExit() override;
    };
}
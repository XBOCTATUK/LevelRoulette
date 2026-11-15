#pragma once

#include "../../Models/LevelData.hpp"

namespace TailyUI {
	class FortuneWheel : public cocos2d::CCNode {
	public:
		static FortuneWheel* create(const std::vector<LevelData>& levels);
		void setLevels(const std::vector<LevelData>& levels);
		void spin();

		void setSpinCallback(geode::Function<void(const LevelData&)> callback);
		void setEndSpinCallback(geode::Function<void(const LevelData&)> callback);

	protected:
		geode::Function<void(const LevelData& level)> m_spinCallback;
		geode::Function<void(const LevelData& level)> m_endSpinCallback;

		std::vector<LevelData> m_levels;
		int m_currentSegment = 0;

		bool m_isSpinning = false;
		float m_spinStartSpeed = 4000.0f;
		float m_spinCurrentSpeed = 0.0f;
		float m_spinFriction = 1.0f;
		float m_spinStopSpeed = 1.0f;
		float m_tickCooldown = 0.0f;

		cocos2d::CCDrawNode* m_drawNode = nullptr;
		cocos2d::CCNode* m_labelsNode = nullptr;
		cocos2d::CCSprite* m_arrowSpr = nullptr;

		bool init(const std::vector<LevelData>& levels);
		void spinUpdate(float dt);
	};
}
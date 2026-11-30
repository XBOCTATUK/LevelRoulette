#pragma once

#include "../../Models/RouletteLevel.hpp"

namespace TailyUI {
	class FortuneWheel : public cocos2d::CCNode {
	public:
		static FortuneWheel* create(const std::vector<RouletteLevel>& levels);
		void setLevels(const std::vector<RouletteLevel>& levels);
		void spin();
		bool isSpinning();

		void setSpinCallback(geode::Function<void(const RouletteLevel&)> callback);
		void setEndSpinCallback(geode::Function<void(const RouletteLevel&)> callback);

	protected:
		geode::Function<void(const RouletteLevel& level)> m_spinCallback;
		geode::Function<void(const RouletteLevel& level)> m_endSpinCallback;

		std::vector<RouletteLevel> m_levels;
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

		bool init(const std::vector<RouletteLevel>& levels);
		void spinUpdate(float dt);
	};
}
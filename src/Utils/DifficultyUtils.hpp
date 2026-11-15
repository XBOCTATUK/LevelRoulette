#pragma once

#include "../Models/Difficulty.hpp"

static inline const std::unordered_map<Difficulty, cocos2d::ccColor3B> g_difficultyColors = {
	{ Difficulty::NA, { 210, 210, 210 } },
	{ Difficulty::Auto, { 255, 244, 114 } },
	{ Difficulty::Easy, { 0, 212, 255 } },
	{ Difficulty::Normal, { 0, 255, 65 } },
	{ Difficulty::Hard, { 255, 243, 0 } },
	{ Difficulty::Harder, { 255, 90, 0 } },
	{ Difficulty::Insane, { 255, 120, 216 } },
	{ Difficulty::EasyDemon, { 148, 71, 249 } },
	{ Difficulty::MediumDemon, { 216, 56, 205 } },
	{ Difficulty::HardDemon, { 255, 57, 80 } },
	{ Difficulty::InsaneDemon, { 244, 34, 28 } },
	{ Difficulty::ExtremeDemon, { 184, 0, 0 } }
};

static inline const std::unordered_map<Difficulty, const char*> g_difficultyIcons {
	{ Difficulty::NA, "diffIcon_00_btn_001.png" },
	{ Difficulty::Auto, "diffIcon_auto_btn_001.png" },
	{ Difficulty::Easy, "diffIcon_01_btn_001.png" },
	{ Difficulty::Normal, "diffIcon_02_btn_001.png" },
	{ Difficulty::Hard, "diffIcon_03_btn_001.png" },
	{ Difficulty::Harder, "diffIcon_04_btn_001.png" },
	{ Difficulty::Insane, "diffIcon_05_btn_001.png" },
	{ Difficulty::EasyDemon, "diffIcon_07_btn_001.png" },
	{ Difficulty::MediumDemon, "diffIcon_08_btn_001.png" },
	{ Difficulty::HardDemon, "diffIcon_06_btn_001.png" },
	{ Difficulty::InsaneDemon, "diffIcon_09_btn_001.png" },
	{ Difficulty::ExtremeDemon, "diffIcon_10_btn_001.png" }
};

inline const std::unordered_map<Difficulty, const char*> g_difficultyLabeledIcons {
	{ Difficulty::NA, "difficulty_00_btn_001.png" },
	{ Difficulty::Auto, "difficulty_auto_btn_001.png" },
	{ Difficulty::Easy, "difficulty_01_btn_001.png" },
	{ Difficulty::Normal, "difficulty_02_btn_001.png" },
	{ Difficulty::Hard, "difficulty_03_btn_001.png" },
	{ Difficulty::Harder, "difficulty_04_btn_001.png" },
	{ Difficulty::Insane, "difficulty_05_btn_001.png" },
	{ Difficulty::EasyDemon, "difficulty_07_btn2_001.png" },
	{ Difficulty::MediumDemon, "difficulty_08_btn2_001.png" },
	{ Difficulty::HardDemon, "difficulty_06_btn2_001.png" },
	{ Difficulty::InsaneDemon, "difficulty_09_btn2_001.png" },
	{ Difficulty::ExtremeDemon, "difficulty_10_btn2_001.png" }
};

namespace Utils {
	inline Difficulty difficultyFromLevel(GJGameLevel* level) {
		if (level->m_autoLevel) return Difficulty::Auto;

		if (level->m_demon.value() == 1) {
			switch (level->m_demonDifficulty) {
				case 3: return Difficulty::EasyDemon;
				case 4: return Difficulty::MediumDemon;
				case 5: return Difficulty::InsaneDemon;
				case 6: return Difficulty::ExtremeDemon;
				default: return Difficulty::HardDemon;
			}
		}

		if (level->m_ratings < 5) return Difficulty::NA;

		int difficulty = static_cast<int>(std::roundf(
			static_cast<float>(level->m_ratingsSum) / level->m_ratings)
		);

		return static_cast<Difficulty>(difficulty);
	}

	inline cocos2d::ccColor3B getDifficultyColor(Difficulty difficulty) {
		return g_difficultyColors.at(difficulty);
	}

	inline const char* getDifficultyIcon(Difficulty difficulty, bool withLabel) {
		return withLabel 
		? g_difficultyLabeledIcons.at(difficulty)
		: g_difficultyIcons.at(difficulty);
	}
}
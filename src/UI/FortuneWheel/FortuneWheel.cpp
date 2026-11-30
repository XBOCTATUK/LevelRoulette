#include "FortuneWheel.hpp"
#include "../../Utils/DifficultyUtils.hpp"
#include "../../Events/SpinEvent.hpp"
#include "../../Events/EndSpinEvent.hpp"
#include <numbers>

using namespace geode::prelude;

namespace TailyUI {
	FortuneWheel* FortuneWheel::create(const std::vector<RouletteLevel>& levels) {
		auto ret = new FortuneWheel();
		if (ret->init(levels)) {
			ret->autorelease();
			return ret;
		}
		CC_SAFE_DELETE(ret);
		return nullptr;
	}

	bool FortuneWheel::init(const std::vector<RouletteLevel>& levels) {
		if (!CCNode::init()) return false;

		setContentSize({ 240.0f, 240.0f });
		setAnchorPoint({ 0.5f, 0.5f });

		m_drawNode = CCDrawNode::create();
		m_drawNode->setAnchorPoint({ 0.5f, 0.5f });
		m_drawNode->setID("wheel-base");
		addChildAtPosition(
			m_drawNode, Anchor::Center, {}
		);

		m_labelsNode = CCNode::create();
		m_labelsNode->setContentSize(getContentSize() - 16.0f);
		m_labelsNode->setAnchorPoint({ 0.5f, 0.5f });
		m_labelsNode->setID("level-labels");
		addChildAtPosition(
			m_labelsNode, Anchor::Center, {}
		);

		m_arrowSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
		m_arrowSpr->setScaleX(0.8f);
		m_arrowSpr->setScaleY(0.6f);
		m_arrowSpr->setID("wheel-arrow");
		addChildAtPosition(
			m_arrowSpr, Anchor::Right, {}
		);

		setLevels(levels);
		scheduleUpdate();

		return true;
	}

	void FortuneWheel::setLevels(const std::vector<RouletteLevel>& levels) {
		m_levels = levels;
		m_drawNode->clear();
		m_drawNode->setRotation(0.0f);
		m_labelsNode->removeAllChildren();
		m_labelsNode->setRotation(0.0f);
		m_currentSegment = 0;

		float rimWidth = 5.0f;
		float radius = getContentWidth() / 2.0f;
		CCPoint center{};
		CCPoint labelsCenter{ m_labelsNode->getContentSize() / 2.0f };

		m_drawNode->drawCircle(
			center, getContentWidth() / 2.0f,
			{ 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f,
			{ 0.0f, 0.0f, 0.0f, 0.0f }, 256
		);

		if (levels.empty()) {
			m_drawNode->drawCircle(
				center, getContentWidth() / 2.0f - rimWidth,
				{ 0.5f, 0.5f, 0.5f, 1.0f }, 0.3f,
				{ 0.0f, 0.0f, 0.0f, 1.0f }, 256
			);
		}
		else if (levels.size() == 1) {
			auto color = ccc4FFromccc3B(
				Utils::getDifficultyColor(levels[0].difficulty)
			);

			m_drawNode->drawCircle(
				center, radius - rimWidth,
				color, 0.3f,
				{ 0.0f, 0.0f, 0.0f, 1.0f }, 256
			);

			auto levelLabel = Label::create(
				levels[0].levelName, "bigFont.fnt"
			);
			levelLabel->setAnchorPoint({ 1.0f, 0.425f });
			levelLabel->setLimitLabelWidth(radius - rimWidth - 40.0f, 0.5f, 0.2f);
			m_labelsNode->addChildAtPosition(
				levelLabel, Anchor::Right, {}
			);
		}
		else {
			int steps = std::max<int>(1, 256 / levels.size());
			float segmentAngle = 2.0f * std::numbers::pi_v<float> / levels.size();

			for (size_t i = 0; i < levels.size(); i++) {
				float startRad = segmentAngle * i;
				float endRad = startRad + segmentAngle;

				std::vector<CCPoint> verts{};
				verts.push_back(
					center + ccp(std::cos(startRad), std::sin(startRad)) * 2.0f
				);

				for (int j = 0; j <= steps; j++) {
					float rad = segmentAngle * (i + static_cast<float>(j) / steps);
					verts.push_back(
						center + ccp(std::cos(rad), std::sin(rad)) * (radius - rimWidth)
					);
				}

				verts.push_back(
					center + ccp(std::cos(endRad), std::sin(endRad)) * 2.0f
				);

				auto color = ccc4FFromccc3B(
					Utils::getDifficultyColor(levels[i].difficulty)
				);

				m_drawNode->drawPolygon(
					verts.data(),
					static_cast<unsigned int>(verts.size()),
					color, 0.3f, { 0.0f, 0.0f, 0.0f, 1.0f }
				);

				if (levels.size() > 48) continue;

				float rad = segmentAngle * i + segmentAngle / 2.0f;

				auto levelLabel = Label::create(
					levels[i].levelName, "bigFont.fnt"
				);
				levelLabel->setAnchorPoint({ 1.0f, 0.425f });
				levelLabel->setLimitLabelWidth(radius - rimWidth - 40.0f, 0.5f, 0.2f);
				levelLabel->setRotation(
					-rad * 180.0f / std::numbers::pi_v<float>
				);
				levelLabel->setPosition(
					labelsCenter + (
						ccp(std::cos(rad), std::sin(rad)) * (m_labelsNode->getContentWidth() / 2.0f)
					)
				);
				m_labelsNode->addChild(levelLabel);
			}
		}

		m_drawNode->drawCircle(
			center, 4.0f,
			{ 0.0f, 0.0f, 0.0f, 1.0f },
			0.0f, { 1.0f, 1.0f, 1.0f, 1.0f }, 32
		);	
	}

	void FortuneWheel::spin() {
		if (m_isSpinning || m_levels.empty()) return;

		m_isSpinning = true;
		m_tickCooldown = 0.0f;

		m_spinCurrentSpeed = utils::random::generate(
			m_spinStartSpeed - 180.0f * m_spinFriction,
			m_spinStartSpeed + 180.0f * m_spinFriction
		);

		schedule(schedule_selector(FortuneWheel::spinUpdate));
	}

	bool FortuneWheel::isSpinning() {
		return m_isSpinning;
	}

	void FortuneWheel::spinUpdate(float dt) {
		float nextSpeed = m_spinCurrentSpeed * std::exp(-m_spinFriction * dt);
		float rotationDelta = (m_spinCurrentSpeed - nextSpeed) / m_spinFriction;

		float rotation = m_drawNode->getRotation() + rotationDelta;

		m_drawNode->setRotation(rotation);
		m_labelsNode->setRotation(rotation);

		m_spinCurrentSpeed = nextSpeed;

		int currentSegment = std::min(
			static_cast<int>(std::fmod(rotation, 360.0f) / 360.0f * m_levels.size()),
			static_cast<int>(m_levels.size()) - 1
		);

		m_tickCooldown = std::max(0.0f, m_tickCooldown - dt);

		if (currentSegment != m_currentSegment) {
			m_currentSegment = currentSegment;

			if (m_tickCooldown <= 0.0f) {
				FMODAudioEngine::get()->playEffect("chestClick.ogg");
				m_tickCooldown = 0.05f;
			}

			SpinEvent().send(m_levels[currentSegment]);
		}

		if (m_spinCurrentSpeed <= m_spinStopSpeed) {
			unschedule(schedule_selector(FortuneWheel::spinUpdate));

			m_spinCurrentSpeed = 0.0f;
			m_isSpinning = false;

			FMODAudioEngine::get()->playEffect("crystal01.ogg");

			EndSpinEvent().send(m_levels[currentSegment]);
		}
	}

	void FortuneWheel::setSpinCallback(Function<void(const RouletteLevel&)> callback) {
		m_spinCallback = std::move(callback);
	}

	void FortuneWheel::setEndSpinCallback(Function<void(const RouletteLevel&)> callback) {
		m_endSpinCallback = std::move(callback);
	}
}
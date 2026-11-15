#pragma once

#include "../Models/LevelData.hpp"

class EndSpinEvent : public geode::Event<EndSpinEvent, bool(const LevelData&)> {
public:
    using Event::Event;
};
#pragma once

#include "../Models/LevelData.hpp"

class SpinEvent : public geode::Event<SpinEvent, bool(const LevelData&)> {
public:
    using Event::Event;
};
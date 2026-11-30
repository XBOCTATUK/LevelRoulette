#pragma once

#include "../Models/RouletteLevel.hpp"

class SpinEvent : public geode::Event<SpinEvent, bool(const RouletteLevel&)> {
public:
    using Event::Event;
};
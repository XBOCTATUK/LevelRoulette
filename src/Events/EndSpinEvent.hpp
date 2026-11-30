#pragma once

#include "../Models/RouletteLevel.hpp"

class EndSpinEvent : public geode::Event<EndSpinEvent, bool(const RouletteLevel&)> {
public:
    using Event::Event;
};
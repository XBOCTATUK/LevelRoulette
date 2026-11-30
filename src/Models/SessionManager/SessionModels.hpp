#pragma once

#include <Geode/Geode.hpp>

enum class ProgressMode {
    AchievedPercent, RequiredPercent
};

enum class SessionState {
    ReadyToSpin, PlayingLevel, Completed
};

struct RouletteStep {
    int levelID = 0;
    int requiredPercent = 0;
    int bestPercent = 0;
};

struct RouletteSession {
    int listID = 0;
    SessionState state = SessionState::ReadyToSpin;

    int nextRequiredPercent = 1;
    std::vector<RouletteStep> steps;
};

template <>
struct matjson::Serialize<SessionState> {
    static geode::Result<SessionState> fromJson(const matjson::Value& value) {
        std::string state;
        GEODE_UNWRAP_INTO(state, value.asString());

        if (state == "ReadyToSpin") return geode::Ok(SessionState::ReadyToSpin);
        if (state == "PlayingLevel") return geode::Ok(SessionState::PlayingLevel);
        if (state == "Completed") return geode::Ok(SessionState::Completed);

        return geode::Err("Invalid session state");
    }

    static matjson::Value toJson(SessionState state) {
        switch (state) {
            case SessionState::ReadyToSpin: return "ReadyToSpin";
            case SessionState::PlayingLevel: return "PlayingLevel";
            case SessionState::Completed: return "Completed";
        }

        return nullptr;
    }
};

template <>
struct matjson::Serialize<RouletteStep> {
    static geode::Result<RouletteStep> fromJson(const matjson::Value& value) {
        RouletteStep step{};

        GEODE_UNWRAP_INTO(step.levelID, value["levelID"].asInt());
        GEODE_UNWRAP_INTO(step.requiredPercent, value["requiredPercent"].asInt());
        GEODE_UNWRAP_INTO(step.bestPercent, value["bestPercent"].asInt());

        if (step.levelID <= 0 || step.requiredPercent < 1 || step.requiredPercent > 100 ||
            step.bestPercent < 0 || step.bestPercent > 100) {
            return geode::Err("Invalid roulette step");
        }

        return geode::Ok(step);
    }

    static matjson::Value toJson(const RouletteStep& step) {
        return makeObject({
            { "levelID", step.levelID },
            { "requiredPercent", step.requiredPercent },
            { "bestPercent", step.bestPercent }
        });
    }
};

template <>
struct matjson::Serialize<RouletteSession> {
    static geode::Result<RouletteSession> fromJson(const matjson::Value& value) {
        RouletteSession session{};

        GEODE_UNWRAP_INTO(session.listID, value["listID"].asInt());
        GEODE_UNWRAP_INTO(session.state, value["state"].as<SessionState>());
        GEODE_UNWRAP_INTO(session.steps, value["steps"].as<std::vector<RouletteStep>>());
        GEODE_UNWRAP_INTO(session.nextRequiredPercent, value["nextRequiredPercent"].asInt());

        if (session.listID <= 0 || session.nextRequiredPercent < 1 || session.nextRequiredPercent > 100) {
            return geode::Err("Invalid session values");
        }
        if (session.state != SessionState::ReadyToSpin && session.steps.empty()) {
            return geode::Err("Session has no current step");
        }
        for (size_t i = 0; i < session.steps.size(); ++i) {
            const auto& step = session.steps[i];
            const bool current = session.state == SessionState::PlayingLevel && i + 1 == session.steps.size();
            if (current ? (step.bestPercent >= step.requiredPercent ||
                           step.requiredPercent != session.nextRequiredPercent)
                        : step.bestPercent < step.requiredPercent) {
                return geode::Err("Step progress does not match session state");
            }
        }
        if (session.state == SessionState::Completed && session.steps.back().bestPercent != 100) {
            return geode::Err("Completed session has not reached 100 percent");
        }

        return geode::Ok(session);
    }

    static matjson::Value toJson(const RouletteSession& session) {
        return matjson::makeObject({
            { "listID", session.listID },
            { "state", session.state },
            { "steps", session.steps },
            { "nextRequiredPercent", session.nextRequiredPercent }
        });
    }
};
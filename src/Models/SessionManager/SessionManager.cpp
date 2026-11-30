#include "SessionManager.hpp"
#include "../../Utils/ReadWriteUtils.hpp"
#include "../ListManager/ListManager.hpp"

using namespace geode::prelude;

SessionManager* SessionManager::get() {
    static SessionManager instance;
    return &instance;
}

RouletteSession* SessionManager::getSession(int listID) {
    if (!load()) return nullptr;

    auto it = m_sessions.find(listID);
    if (it == m_sessions.end()) return nullptr;

    return &it->second;
}

RouletteSession* SessionManager::getActiveSession() {
    if (!load()) return nullptr;
    return getSession(m_activeListID);
}

void SessionManager::activateSession(int listID) {
    if (!load() || listID < 0 || m_activeListID == listID) return;

    if (listID != 0) {
        auto list = ListManager::get()->getList(listID);
        if (!list) return;

        m_sessions.try_emplace(
            listID, RouletteSession{ .listID = listID }
        );
    }

    m_activeListID = listID;

    save();
}

void SessionManager::resetSession(int listID) {
    if (!load()) return;

    auto it = m_sessions.find(listID);
    if (it == m_sessions.end()) return;

    it->second = RouletteSession{ .listID = listID };

    save();
}

void SessionManager::removeSession(int listID) {
    if (!load() || m_sessions.erase(listID) == 0) return;
    if (m_activeListID == listID) m_activeListID = 0;

    save();
}

void SessionManager::selectLevel(int levelID) {
    if (!load() || levelID <= 0) return;

    auto it = m_sessions.find(m_activeListID);
    if (it == m_sessions.end()) return;

    auto& session = it->second;
    if (session.state != SessionState::ReadyToSpin) return;

    auto list = ListManager::get()->getList(session.listID);
    if (!list) return;

    session.steps.push_back({
        levelID, session.nextRequiredPercent, 0
    });
    session.state = SessionState::PlayingLevel;
    
    save();
}

void SessionManager::recordProgress(int levelID, int percent, ProgressMode mode) {
    if (!load() || percent < 0 || percent > 100) return;

    auto session = getSession(m_activeListID);
    if (!session || session->state != SessionState::PlayingLevel || session->steps.empty()) return;

    auto& step = session->steps.back();
    if (step.levelID != levelID || percent <= step.bestPercent) return;
    step.bestPercent = percent;

    if (step.bestPercent >= step.requiredPercent) {
        if (step.bestPercent == 100 && (step.requiredPercent == 100 || mode == ProgressMode::AchievedPercent)) {
            session->state = SessionState::Completed;
            session->nextRequiredPercent = 100;
        }
        else {
            session->nextRequiredPercent = (
                mode == ProgressMode::AchievedPercent
                ? step.bestPercent
                : step.requiredPercent
            ) + 1;
            session->state = SessionState::ReadyToSpin;
        }

        save();
    }
}

bool SessionManager::load() {
    if (m_isLoaded) return !m_isBroken;
    m_isLoaded = true;

    auto dataResult = Utils::getData("sessions.json");
	if (dataResult.isErr()) {
		markBroken(dataResult.unwrapErr());
		return false;
	}

    auto data = dataResult.unwrap();
	if (!data.isObject()) {
		markBroken("the root value is not a JSON object");
		return false;
	}
	if (data.size() == 0) return true;

    auto versionResult = data["fileVersion"].asInt();
    if (versionResult.isErr() || versionResult.unwrap() != 2) {
        markBroken("unsupported sessions file version");
        return false;
    }

    auto sessionsResult = data["sessions"].as<std::vector<RouletteSession>>();
    if (sessionsResult.isErr()) {
        markBroken(sessionsResult.unwrapErr());
		return false;
    }

    m_sessions.clear();
    for (const auto& session : sessionsResult.unwrap()) {
        m_sessions[session.listID] = session;
    }

    m_activeListID = data["activeListID"].asInt().unwrapOr(0);
    if (!m_sessions.contains(m_activeListID)) m_activeListID = 0;

    return true;
}

bool SessionManager::save() {
    if (m_isBroken) {
		log::error("Sessions weren't saved because the sessions file failed to load");
		return false;
	}

    std::vector<RouletteSession> sessions{};
    sessions.reserve(m_sessions.size());

    for (const auto& [listID, session] : m_sessions) {
        sessions.push_back(session);
        auto& savedSession = sessions.back();
        if (savedSession.state == SessionState::PlayingLevel && !savedSession.steps.empty()) {
            savedSession.steps.back().bestPercent = 0;
        }
    }
    std::ranges::sort(sessions, {}, &RouletteSession::listID);

    auto data = matjson::makeObject({
        { "fileVersion", 2 },
		{ "activeListID", m_activeListID },
		{ "sessions", sessions }
    });

    return Utils::saveData(data, "sessions.json");
}

void SessionManager::markBroken(const std::string& reason) {
	log::error("Failed to load sessions: {}", reason);
	m_isBroken = true;

	FLAlertLayer::create(
		"Error",
		"Couldn't load your sessions. Your save file hasn't been changed.",
		"OK"
	)->show();
}
#pragma once

#include "SessionModels.hpp"

class SessionManager {
public:
    static SessionManager* get();

    SessionManager(const SessionManager&) = delete;
    SessionManager& operator=(const SessionManager&) = delete;

    RouletteSession* getSession(int listID);

    RouletteSession* getActiveSession();
    void activateSession(int listID);

    void resetSession(int listID);
    void removeSession(int listID);

    void selectLevel(int levelID);
    void recordProgress(int levelID, int percent, ProgressMode mode = ProgressMode::RequiredPercent);
    void recordProgress(int listID, int levelID, int percent, ProgressMode mode = ProgressMode::RequiredPercent);

private:
    SessionManager() = default;

    bool load();
    bool save();
    void markBroken(const std::string& reason);

    std::unordered_map<int, RouletteSession> m_sessions;
    int m_activeListID = 0;
    
    bool m_isLoaded = false;
    bool m_isBroken = false;
};
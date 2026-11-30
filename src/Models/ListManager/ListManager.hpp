#pragma once

#include "../RouletteList.hpp"

class ListManager {
public:
	static ListManager* get();

	ListManager(const ListManager&) = delete;
    ListManager& operator=(const ListManager&) = delete;

	const std::map<int, RouletteList>& getLists();
	RouletteList* getList(int listID);

	RouletteList* getCurrentList();
	void setCurrentList(int listID);
	bool isCurrentList(int listID);

	int createList(const std::string& listName);
	void renameList(int listID, const std::string& newListName);
	void removeList(int listID);
	void removeLists(std::unordered_set<int> listIDs);

	void addLevelToList(int listID, GJGameLevel* level);
	void addLevelToList(int listID, const RouletteLevel& level);
	void addLevelsToList(int listID, const std::vector<GJGameLevel*>& levels);
	void addLevelsToList(int listID, const std::vector<RouletteLevel>& levels);

	void removeLevelFromList(int listID, int levelID);
	void removeLevelsFromList(int listID, std::unordered_set<int> levelIDs);

	void importLists();
	void exportLists(const std::unordered_set<int>& listIDs);

private:
	ListManager() = default;

	bool load();
	bool save();
	bool saveBackup(const std::string& backupName);
	void migrateData(const matjson::Value& data);
	void markBroken(const std::string& reason);
	void notifyLevelsChanged(int listID);

	std::map<int, RouletteList> m_lists;
	int m_currentListID = 0;
	int m_lastID = 0;
	
	bool m_isLoaded = false;
	bool m_isBroken = false;
};
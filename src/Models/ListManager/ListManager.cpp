#include "ListManager.hpp"
#include <Geode/utils/file.hpp>
#include <asp/fs/fs.hpp>
#include "../../Utils/DifficultyUtils.hpp"
#include "../../Utils/ReadWriteUtils.hpp"
#include "../../Events/CurrentListEvent.hpp"
#include "../../Events/UpdateCurrentListEvent.hpp"
#include "../../Events/UpdateListScrollEvent.hpp"
#include "../../Events/UpdateLevelScrollEvent.hpp"
#include "../../Events/UpdateListCellEvent.hpp"

using namespace geode::prelude;

ListManager* ListManager::get() {
	static ListManager instance;
	return &instance;
}

const std::map<int, RouletteList>& ListManager::getLists() {
	load();
	return m_lists;
}

RouletteList* ListManager::getList(int listID) {
	if (!load()) return nullptr;

	auto it = m_lists.find(listID);
	if (it == m_lists.end()) return nullptr;

	return &it->second;
}

RouletteList* ListManager::getCurrentList() {
	if (!load()) return nullptr;
	return getList(m_currentListID);
}

void ListManager::setCurrentList(int listID) {
	if (!load() || listID < 0 || m_currentListID == listID) return;
	m_currentListID = listID;
	
	CurrentListEvent().send(listID);
	save();
}

bool ListManager::isCurrentList(int listID) {
	return m_currentListID == listID;
}

int ListManager::createList(const std::string& listName) {
	if (!load()) return 0;

	int listID = ++m_lastID;
	m_lists.emplace(
		listID, RouletteList{ listID, listName, {} }
	);

	UpdateListScrollEvent().send();
	save();

	return listID;
}

void ListManager::renameList(int listID, const std::string& newListName) {
	if (auto list = getList(listID)) {
		list->name = newListName;

		UpdateListCellEvent(listID).send();
		if (isCurrentList(listID)) {
			UpdateCurrentListEvent().send();
		}
		save();
	}
}

void ListManager::removeList(int listID) {
	removeLists({ listID });
}

void ListManager::removeLists(std::unordered_set<int> listIDs) {
	if (listIDs.empty()) return;
	load();

	auto prevListCount = m_lists.size();
	for (int listID : listIDs) {
		if (m_lists.erase(listID) == 0) continue;

		if (m_currentListID == listID) {
			m_currentListID = 0;
			CurrentListEvent().send(0);
		}
	}

	if (m_lists.size() == prevListCount) return;
	
	UpdateListScrollEvent().send();
	save();
}

void ListManager::addLevelToList(int listID, GJGameLevel* level) {
	addLevelsToList(listID, { level });
}

void ListManager::addLevelToList(int listID, const RouletteLevel& level) {
	addLevelsToList(listID, { level });
}

void ListManager::addLevelsToList(int listID, const std::vector<GJGameLevel*>& levels) {
	if (levels.empty()) return;

	auto list = getList(listID);
	if (!list) {
		log::error("List with ID {} not found", listID);
		return;
	}

	auto prevLevelCount = list->levels.size();
	for (const auto& level : levels) {
		if (!level || std::ranges::contains(list->levels, level->m_levelID.value(), &RouletteLevel::levelID)) continue;
		
		RouletteLevel rouletteLevel{
			level->m_levelID.value(), level->m_levelName,
			level->m_creatorName, Utils::difficultyFromLevel(level)
		};
		list->levels.push_back(rouletteLevel);
	}

	if (list->levels.size() == prevLevelCount) return;

	notifyLevelsChanged(listID);
	save();
}

void ListManager::addLevelsToList(int listID, const std::vector<RouletteLevel>& levels) {
	if (levels.empty()) return;

	auto list = getList(listID);
	if (!list) {
		log::error("List with ID {} not found", listID);
		return;
	}

	auto prevLevelCount = list->levels.size();
	for (const auto& level : levels) {
		if (std::ranges::contains(list->levels, level.levelID, &RouletteLevel::levelID)) continue;
		list->levels.push_back(level);
	}

	if (list->levels.size() == prevLevelCount) return;

	notifyLevelsChanged(listID);
	save();
}

void ListManager::removeLevelFromList(int listID, int levelID) {
	removeLevelsFromList(listID, { levelID });
}

void ListManager::removeLevelsFromList(int listID, std::unordered_set<int> levelIDs) {
	if (levelIDs.empty()) return;

	auto list = getList(listID);
	if (!list) {
		log::error("List with ID {} not found", listID);
		return;
	}

	auto removedCount = std::erase_if(
		list->levels, [levelIDs](const auto& level) {
			return levelIDs.contains(level.levelID);
		}
	);

	if (removedCount == 0) return;

	notifyLevelsChanged(listID);
	save();
}

void ListManager::importLists() {
	async::spawn(
		file::pick(file::PickMode::OpenFile, file::FilePickOptions {
			.filters = { file::FilePickOptions::Filter {
				.description = "JSON files",
				.files = { "*.json" },
			}}
		}),
		[this](Result<std::optional<asp::fs::Path>> pickResult) {
			if (pickResult.isErr()) {
				log::error("Failed to open the file picker: {}", pickResult.unwrapErr());

				FLAlertLayer::create(
					"Error",
					"Couldn't open the file picker. Please try again.",
					"OK"
				)->show();

				return;
			}

			if (!pickResult.unwrap().has_value()) return;

			auto dataResult = file::readJson(pickResult.unwrap().value());
			if (dataResult.isErr()) {
				log::error("Failed to read the import file: {}", dataResult.unwrapErr());

				FLAlertLayer::create(
					"Error",
					"Couldn't read the selected file. Make sure it's a valid JSON file.",
					"OK"
				)->show();

				return;
			}

			auto data = dataResult.unwrap();
			if (!data.contains("lists")) {
				log::error("Import file has no \"lists\" field");

				FLAlertLayer::create(
					"Error",
					"This file doesn't contain any Level Roulette lists.",
					"OK"
				)->show();

				return;
			}

			auto listsResult = data["lists"].as<std::vector<RouletteList>>();
			if (listsResult.isErr()) {
				log::error("Import file contains invalid list data: {}", listsResult.unwrapErr());

				FLAlertLayer::create(
					"Error",
					"This file contains invalid list data and can't be imported.",
					"OK"
				)->show();

				return;
			}

			auto lists = listsResult.unwrap();
			if (lists.empty()) {
				FLAlertLayer::create(
					"Nothing to Import",
					"This file doesn't contain any lists.",
					"OK"
				)->show();

				return;
			}

			load();
			if (m_isBroken) {
				FLAlertLayer::create(
					"Error",
					"Your lists failed to load, so importing is disabled to prevent data loss.",
					"OK"
				)->show();

				return;
			}

			for (auto& list : lists) {
				int listID = ++m_lastID;
				list.id = listID;

				m_lists[listID] = list;
			}

			UpdateListScrollEvent().send();
			
			if (save()) {
				Notification::create(
					fmt::format("Imported {} list{}", lists.size(), lists.size() == 1 ? "" : "s"),
					NotificationIcon::Success
				)->show();
			}
		}
	);
}

void ListManager::exportLists(const std::unordered_set<int>& listIDs) {
	load();

	std::vector<RouletteList> listsToExport{};
	listsToExport.reserve(listIDs.size());

	for (int listID : listIDs) {
		if (auto list = getList(listID)) {
			listsToExport.push_back(*list);
		}
	}

	if (listsToExport.empty()) {
		FLAlertLayer::create(
			"Nothing to Export",
			"There are no lists to export.",
			"OK"
		)->show();

		return;
	}

	std::string fileName = listsToExport.front().name;
	for (char& c : fileName) {
		if (std::string_view("<>:\"/\\|?*").find(c) != std::string_view::npos) {
			c = '_';
		}
	}

	auto defaultPath = listsToExport.size() == 1
	? fileName + ".json"
	: "level-roulette-lists.json";

	async::spawn(
		file::pick(file::PickMode::SaveFile, file::FilePickOptions {
			.defaultPath = defaultPath,
			.filters = { file::FilePickOptions::Filter {
				.description = "JSON files",
				.files = { "*.json" },
			}}
		}),
		[listsToExport = std::move(listsToExport)](Result<std::optional<asp::fs::Path>> pickResult) {
			if (pickResult.isErr()) {
				log::error("Failed to open the file picker: {}", pickResult.unwrapErr());

				FLAlertLayer::create(
					"Error",
					"Couldn't open the file picker. Please try again.",
					"OK"
				)->show();

				return;
			}

			if (!pickResult.unwrap().has_value()) return;

			auto path = pickResult.unwrap().value();
			if (path.extension() != "json") path += ".json";

			auto exportData = matjson::makeObject({
				{ "fileVersion", 2 },
				{ "lists", listsToExport }
			});

			auto writeResult = file::writeToJson(path, exportData);
			if (writeResult.isErr()) {
				log::error("Failed to export to {}: {}", path, writeResult.unwrapErr());

				FLAlertLayer::create(
					"Error",
					"Couldn't export your lists. Please try again.",
					"OK"
				)->show();

				return;
			}

			Notification::create(
				fmt::format("Exported {} list{}", listsToExport.size(), listsToExport.size() == 1 ? "" : "s"),
				NotificationIcon::Success
			)->show();
		}
	);
}

bool ListManager::load() {
	if (m_isLoaded) return !m_isBroken;
	m_isLoaded = true;

	auto dataResult = Utils::getData("lists.json");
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
	if (versionResult.isErr()) {
		auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
		auto timestamp = fmt::format("{:%Y-%m-%d_%H-%M-%S}", now);

		if (!saveBackup(fmt::format("lists-backup-{}.json", timestamp))) {
			markBroken("couldn't create a backup before migrating to the new format");
			return false;
		}

		migrateData(data);

		if (!save()) return false;
		return true;
	}

	auto listsResult = data["lists"].as<std::vector<RouletteList>>();
	if (listsResult.isErr()) {
		markBroken(listsResult.unwrapErr());
		return false;
	}
	
	m_lists.clear();
	for (const auto& list : listsResult.unwrap()) {
		m_lists[list.id] = list;
		m_lastID = list.id > m_lastID ? list.id : m_lastID;
	}

	m_currentListID = data["currentListID"].asInt().unwrapOr(0);
	if (!m_lists.contains(m_currentListID)) m_currentListID = 0;

	return true;
}

bool ListManager::save() {
	if (m_isBroken) {
		log::error("Lists weren't saved because the lists file failed to load");
		return false;
	}

	std::vector<RouletteList> lists{};
	lists.reserve(m_lists.size());

	for (const auto& [listID, list] : m_lists) {
		lists.push_back(list);
	}

	auto data = matjson::makeObject({
		{ "fileVersion", 2 },
		{ "currentListID", m_currentListID },
		{ "lists", lists }
	});

	return Utils::saveData(data, "lists.json");
}

bool ListManager::saveBackup(const std::string& backupName) {
    auto listsPath = Mod::get()->getPersistentDir() / "lists.json";
    auto backupPath = Mod::get()->getPersistentDir() / backupName;

    auto result = asp::fs::copy(listsPath, backupPath);
    if (result.isErr()) {
        log::error("Failed to create backup: {}", result.unwrapErr().message());
    }

    return result.isOk();
}

void ListManager::migrateData(const matjson::Value& data) {
	m_lists.clear();

	for (const auto& [listKey, listJson] : data) {
		if (!listJson.isObject()) continue;

		std::vector<RouletteLevel> levels{};
		for (const auto& [k, levelData] : listJson) {
			if (!levelData.isObject()) continue;

			auto levelIDResult = levelData["levelID"].asInt();
			auto levelNameResult = levelData["name"].asString();
			auto creatorNameResult = levelData["creator"].asString();
			auto difficultyResult = levelData["diff"].asString();
			if (levelIDResult.isErr() || levelNameResult.isErr() || creatorNameResult.isErr() || difficultyResult.isErr()) continue;

			RouletteLevel level{
				static_cast<int>(levelIDResult.unwrap()),
				levelNameResult.unwrap(),
				creatorNameResult.unwrap(),
				stringToDifficulty(difficultyResult.unwrap())
			};

			levels.push_back(level);
		}

		RouletteList list{ ++m_lastID, listKey, levels };
		m_lists[list.id] = list;
	}
}

void ListManager::markBroken(const std::string& reason) {
	log::error("Failed to load lists: {}", reason);
	m_isBroken = true;

	FLAlertLayer::create(
		"Error",
		"Couldn't load your lists. Your save file hasn't been changed.",
		"OK"
	)->show();
}

void ListManager::notifyLevelsChanged(int listID) {
	UpdateListCellEvent(listID).send();
	UpdateLevelScrollEvent().send();
	if (isCurrentList(listID)) {
		UpdateCurrentListEvent().send();
	}
}
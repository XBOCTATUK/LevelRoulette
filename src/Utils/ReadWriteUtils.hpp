#pragma once

namespace Utils {
    inline geode::Result<matjson::Value> getData(const std::string& fileName) {
        auto listsPath = geode::Mod::get()->getPersistentDir() / fileName;

        if (!listsPath.exists()) {
            return geode::Ok(matjson::Value::object());
        }

        auto dataResult = geode::utils::file::readJson(listsPath);
        if (dataResult.isErr()) return geode::Err(dataResult.unwrapErr());

        return geode::Ok(dataResult.unwrap());
    }

    inline bool saveData(const matjson::Value& data, const std::string& fileName) {
        auto filePath = geode::Mod::get()->getPersistentDir() / fileName;

        auto writeResult = geode::utils::file::writeToJson(filePath, data);
        if (writeResult.isErr()) {
            geode::log::error("Failed to save {}: {}", fileName, writeResult.unwrapErr());
            FLAlertLayer::create(
                "Error",
                fmt::format("Couldn't save {}. Recent changes may be lost after restarting the game.", fileName),
                "OK"
            )->show();

            return false;
        }

        return true;
    }
}
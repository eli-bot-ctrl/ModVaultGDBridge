#include <Geode/Geode.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/AchievementManager.hpp>
#include <fstream>
#include <filesystem>
#include <set>
#include <string>
#include <cstdlib>

using namespace geode::prelude;

static void recordAchievementForModVault(const std::string& achId) {
    if (achId.empty()) return;
    try {
        const char* appData = std::getenv("APPDATA");
        if (!appData) return;

        std::filesystem::path dir = std::filesystem::path(appData) / "Goldberg SteamEmu Saves" / "322170";
        std::filesystem::create_directories(dir);
        std::filesystem::path file = dir / "achievements.json";

        std::set<std::string> earned;
        if (std::filesystem::exists(file)) {
            std::ifstream in(file);
            std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            size_t pos = 0;
            while ((pos = content.find('"', pos)) != std::string::npos) {
                size_t end = content.find('"', pos + 1);
                if (end == std::string::npos) break;
                std::string token = content.substr(pos + 1, end - pos - 1);
                if (token.rfind("geometry.", 0) == 0) {
                    earned.insert(token);
                }
                pos = end + 1;
            }
        }

        earned.insert(achId);

        std::ofstream out(file, std::ios::trunc);
        out << "{\n";
        bool first = true;
        for (const auto& id : earned) {
            if (!first) out << ",\n";
            first = false;
            out << "  \"" << id << "\": { \"earned\": true }";
        }
        out << "\n}\n";
    } catch (...) {}
}

class $modify(ModVaultGMHook, GameManager) {
    void reportAchievementWithID(char const* ach, int percent, bool dontNotify) {
        GameManager::reportAchievementWithID(ach, percent, dontNotify);
        if (ach != nullptr && percent >= 100) {
            recordAchievementForModVault(std::string(ach));
        }
    }
};

class $modify(ModVaultAchievementHook, AchievementManager) {
    void notifyAchievementWithID(char const* ach) {
        AchievementManager::notifyAchievementWithID(ach);
        if (ach != nullptr) {
            recordAchievementForModVault(std::string(ach));
        }
    }
};

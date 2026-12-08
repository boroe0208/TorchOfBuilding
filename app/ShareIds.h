#pragma once

#include <nlohmann/json.hpp>

#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace tob {
struct GameData;
}

// The game's ids of what a build holds, for a shared build's "reported" (TLI Companion's request, 2026-12-06): only
// ids a name or text gives exactly. A name or text with no id, or with more than one (most gear, Hero Memory and Prism
// lines: their id depends on slot and tier), is null or left out, never guessed. docs/share-code-format.md lists the
// fields. The tables are tlidb's (item_ids.json, skills.json, hero_traits.json, fates.json) and the public id table's
// (hero_ids_owner.json, pactspirit_ids_owner.json).
namespace shareids {

class IdIndex {
public:
    // Reads the tables in data/json; a missing file leaves its ids out.
    IdIndex(const tob::GameData& data, const std::filesystem::path& jsonDir);
    // The same from tables already read: item_ids.json (with "heroes" from hero_ids_owner.json), the Pactspirit
    // servant ids (pactspirit_ids_owner.json "servants") and fates.json.
    IdIndex(const tob::GameData& data, const nlohmann::json& itemIds, const nlohmann::json& servants, const nlohmann::json& fates);

    // One loadout's ids (a build as tob::loadoutBuild gives it).
    nlohmann::json loadoutIds(const nlohmann::json& build) const;

    // When set, each item's entry also gets "sections": where each of its lines comes from (the app's Crafter:
    // craftLineSections), null for an item it cannot place.
    std::function<nlohmann::json(const nlohmann::json& item)> itemSections;

private:
    void index(const nlohmann::json& itemIds, const nlohmann::json& servants, const nlohmann::json& fates);
    nlohmann::json skillIds(const nlohmann::json& build) const;
    nlohmann::json traitIds(const nlohmann::json& build) const;
    nlohmann::json pactIds(const nlohmann::json& build) const;
    nlohmann::json talentIds(const nlohmann::json& build) const;
    nlohmann::json slateIds(const nlohmann::json& build) const;
    nlohmann::json itemIdsOf(const nlohmann::json& build) const;
    nlohmann::json boardTalent(const std::vector<std::string>& boards, const std::string& text) const;

    const tob::GameData& data_;
    std::map<std::string, long long> heroByTree_, servantByName_, legendaryByName_, legendaryBase_, baseByName_,
        boardId_;
    // (board slug, cell, Prophecy of Revelation's version)
    std::map<std::pair<std::string, std::pair<std::pair<int, int>, bool>>, long long> talentByCell_;
    std::map<std::pair<std::string, std::string>, long long> coreByName_;              // (board slug, core name)
    std::map<std::pair<std::string, std::string>, std::vector<long long>> talentByText_;   // (board name, text)
    std::map<std::string, std::vector<long long>> fateByText_, netherKingByText_, coreAnywhere_;
    std::map<std::string, std::vector<std::pair<long long, std::string>>> legendaryLines_;   // name -> (line id, text)
    std::map<std::string, std::vector<std::string>> boardsOfGod_;   // a god's name -> its board and professions' names
};

} // namespace shareids

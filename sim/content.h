#pragma once

// Game content as plain data, loaded from assets/data/content.json. New items, resource nodes, recipes, buildings,
// quests, upgrades and order types are added in that file; the simulation and the game layer read only these structs.
// No engine headers: the simulation runs and is tested without rendering.

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace hv {

// Item id -> amount. Ordered, so saves and UI lists are stable.
using Bag = std::map<std::string, int>;

struct ItemDef {
    std::string id, name;
    int price = 0;          // gold per unit at the market; 0 = cannot be sold
    bool currency = false;  // held in the wallet (no bag space), e.g. gold and gems
};

struct NodeDef {
    std::string id, item;
    int yield = 1;            // units per strike
    int charges = 1;          // strikes before the node is spent
    float strike = 0.5f;      // seconds per strike at tool speed 1
    float regrow = 10.f;      // seconds from spent to full
    float goldenChance = 0.f; // chance a regrown node is golden
};

struct RecipeDef {
    std::string id;
    Bag in, out;
    float seconds = 1.f;
    int inputCap = 20;   // units of input the station holds
    int outputCap = 10;  // finished units it holds before it stalls
};

enum class FunctionType { None, Market, Unlock, Processor, Workshop, Worker, Orders, Nodes, Milestone, Boost, Fishing };

struct WorkerDef {
    std::string item;
    int amount = 1;
    float interval = 10.f;
    int capacity = 10;
};

// A building the player uses for a timed boost (the Wishing Well): faster walking for a while, then a cooldown.
struct BoostDef {
    float seconds = 60.f;   // how long the boost lasts
    float speed = 1.8f;     // walk speed multiplier while it lasts
    float cooldown = 90.f;  // seconds from the end of one boost until the next can start
};

// A fishing spot: a cast starts the catch mini-game (sim/fishing.h); a win puts `amount` of `item` in the bag.
struct FishingDef {
    std::string item;
    int amount = 1;
    float difficulty = 1.f;  // fish speed and how often it darts
};

struct BuildingDef {
    std::string id, name, desc;
    Bag cost;
    std::vector<std::string> needs;  // buildings that must be built before this site appears
    FunctionType function = FunctionType::None;
    std::string recipe;  // Processor
    WorkerDef worker;    // Worker
    BoostDef boost;      // Boost
    FishingDef fishing;  // Fishing
};

enum class QuestType { Gather, Build, Sell, Craft, Upgrade, Order, Have, Chest, Use };  // Use: key = building

struct QuestDef {
    std::string id, text;
    QuestType type = QuestType::Gather;
    std::string key;     // item or building id, depending on type
    int count = 1;
    Bag reward;
    std::string target;  // guidance hint for the game layer: "node:<kind>", "site:<id>", "golden", "chest"
};

struct UpgradeDef {
    std::string id, name, stat, needs;
    float base = 0.f;
    std::vector<float> values;  // value after level 1..N
    std::vector<Bag> costs;     // cost of level 1..N (same length as values)
};

struct OrderPoolEntry {
    std::string item, needs;
    int min = 1, max = 1;
};

struct OrdersDef {
    int slots = 2;
    float rewardFactor = 1.5f;
    int rewardBonus = 0;
    float gemChance = 0.f;
    float cooldown = 20.f;
    std::vector<OrderPoolEntry> pool;
};

struct ChestDef {
    int goldMin = 10, goldMax = 20;
    float gemChance = 0.f;
    float respawn = 60.f;
};

// Player level: every action pays XP, and the level rises at fixed totals. A level-up pays gold (per level reached)
// so the meter always has a reward ahead. Dreamdale levels every 2-5 min early, 10+ min later (docs/pacing-study.md).
struct LevelsDef {
    std::vector<int> xp;  // total XP that reaches level 2, 3, ...; empty = no levels
    int harvest = 1;      // per unit gathered
    int craft = 1;        // per unit collected from a station
    int build = 20;       // per building finished
    int quest = 10;       // per goal completed
    int upgrade = 10;     // per upgrade bought
    int order = 15;       // per order filled
    int chest = 10;       // per chest opened
    int fish = 5;         // per fish caught (on top of nothing: a catch takes skill, not walking)
    int use = 5;          // per boost used
    int goldPerLevel = 10;  // a level-up to level N pays N * goldPerLevel
};

struct Content {
    int startBag = 20;
    Bag startWallet;
    std::map<std::string, ItemDef> items;
    std::map<std::string, NodeDef> nodes;
    int goldenYieldMultiplier = 3;
    int goldenGems = 1;
    std::map<std::string, RecipeDef> recipes;
    std::vector<BuildingDef> buildings;  // file order = intended build order
    std::vector<QuestDef> quests;        // the main chain, in order
    std::vector<UpgradeDef> upgrades;
    OrdersDef orders;
    ChestDef chests;
    double offlineMaxSeconds = 8 * 3600.0;
    LevelsDef levels;

    const ItemDef* item(std::string_view id) const;
    const NodeDef* node(std::string_view id) const;
    const RecipeDef* recipe(std::string_view id) const;
    const BuildingDef* building(std::string_view id) const;
    const UpgradeDef* upgrade(std::string_view id) const;
};

// Parses and validates (every referenced item, building, recipe and upgrade exists, costs are positive, upgrade
// tables match). nullopt with `error` set on the first problem.
std::optional<Content> parseContent(std::string_view json, std::string* error = nullptr);

}  // namespace hv

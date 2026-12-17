#pragma once

// The deterministic economy: every unit that moves between the world, the bag, the wallet and the buildings goes
// through this class, one transaction at a time (design guide p.22). The game layer asks it to act and shows what
// it reports; it never edits GameState itself. No engine headers, so it runs headless in tests and for offline
// catch-up.

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "content.h"

namespace hv {

struct ProcessorState {
    Bag input;            // loaded, not yet in a batch
    bool running = false; // a batch is in the machine (its inputs are already consumed)
    float progress = 0.f; // seconds into the running batch
    int output = 0;       // finished batches waiting for pickup (each is recipe.out)
};

struct WorkerState {
    int stock = 0;     // units waiting at the building
    float timer = 0.f; // seconds toward the next delivery; holds at full stock
};

struct Order {
    std::string item;
    int count = 0;
    int gold = 0;
    int gems = 0;
};

struct GameState {
    Bag wallet;  // currency items
    Bag bag;     // carried goods
    std::set<std::string> built;
    std::map<std::string, Bag> paid;  // partial payments into unbuilt sites
    std::map<std::string, ProcessorState> processors;
    std::map<std::string, WorkerState> workers;
    int quest = 0;          // index into Content::quests; == size when the chain is done
    int questProgress = 0;  // for counted quest types
    std::map<std::string, int> upgrades;  // id -> level
    std::vector<Order> orders;            // empty item = slot waiting for a new order
    float orderCooldown = 0.f;
    uint64_t rng = 0x9E3779B97F4A7C15ull;
    int ordersFilled = 0;
    int chestsOpened = 0;
    int goldEarned = 0;
    int xp = 0;  // total player XP; the level follows from Content::levels
    float boostLeft = 0.f;      // seconds of Wishing Well speed left
    float boostCooldown = 0.f;  // seconds until the well can be used again
    float boostSpeed = 1.f;     // multiplier of the running boost
    int fishCaught = 0;
};

// Things the game layer may want to celebrate; drained with Economy::takeEvents().
struct EconomyEvent {
    enum class Kind { QuestDone, QuestStarted, Built, Gem, OrderFilled, Upgraded, ChainDone, LevelUp } kind;
    std::string id;    // quest, building, upgrade or item id
    std::string text;  // ready-to-show line
};

struct HarvestResult {
    std::string item;
    int amount = 0;  // what went into the bag (may be less than the yield when the bag fills)
    int gems = 0;
};

struct ChestResult {
    int gold = 0;
    int gems = 0;
};

class Economy {
public:
    Economy(const Content& content, GameState& state);

    // A fresh game: the start wallet, empty bag, first quest, empty order slots.
    static GameState newGame(const Content& content);

    const Content& content() const { return m_content; }
    const GameState& state() const { return m_state; }

    // ---- inventory ----
    int count(const std::string& item) const;  // wallet for currencies, bag for goods
    int bagUsed() const;
    int bagCapacity() const;
    int bagFree() const { return bagCapacity() - bagUsed(); }
    float stat(const std::string& name) const;  // base or upgraded value of an upgrade stat; 1 when unknown

    // ---- gathering ----
    // One strike on a node. `golden` multiplies the yield; `spent` (the strike emptied the node) adds the golden gems.
    HarvestResult harvest(const std::string& nodeKind, bool golden, bool spent);
    bool rollGolden(const std::string& nodeKind);  // decides whether a regrown node comes back golden

    // ---- market ----
    int sell(const std::string& item, int amount);  // returns gold earned; sells what the bag holds, up to amount

    // ---- build sites ----
    bool siteAvailable(const std::string& building) const;  // not built and every requirement built
    bool isBuilt(const std::string& building) const { return m_state.built.count(building) > 0; }
    Bag remaining(const std::string& building) const;       // cost still to pay
    // Moves one step of something the site still needs from the player (one unit of goods, or about a fifteenth
    // of a large cost, so every site fills in a similar time); returns the units moved. Completes the building when
    // the last unit lands.
    int payStep(const std::string& building);

    // ---- processors ----
    bool loadOne(const std::string& building);     // one input unit from the bag into the station
    bool collectOne(const std::string& building);  // one finished unit into the bag
    const ProcessorState* processor(const std::string& building) const;

    // ---- workers ----
    bool collectWorkerOne(const std::string& building);
    const WorkerState* worker(const std::string& building) const;

    // ---- upgrades ----
    int upgradeLevel(const std::string& id) const;
    bool upgradeVisible(const std::string& id) const;            // requirement built
    std::optional<Bag> upgradeCost(const std::string& id) const;  // nullopt at max level
    bool canAfford(const Bag& cost) const;
    bool buyUpgrade(const std::string& id);

    // ---- orders ----
    bool ordersOpen() const;
    bool deliverOrder(size_t slot);  // all or nothing: the bag must hold the full count

    // ---- treasure ----
    ChestResult openChest();

    // ---- boost (Wishing Well) ----
    bool boostReady(const std::string& building) const;  // built, a Boost building, cooldown over
    bool useBoost(const std::string& building);           // starts the boost; false when not ready
    float speedMultiplier() const { return m_state.boostLeft > 0.f ? m_state.boostSpeed : 1.f; }

    // ---- fishing ----
    // A won catch at `building` (a Fishing building): its fish go in the bag (as far as it has room). Returns the
    // units added; 0 when the bag is full.
    int catchFish(const std::string& building);

    // ---- player level ----
    int level() const;          // 1 + the number of XP totals reached
    int levelXpStart() const;   // total XP where the current level began
    int levelXpNext() const;    // total XP for the next level; levelXpStart() at the top level

    // ---- quests ----
    const QuestDef* currentQuest() const;
    int questProgress() const;  // live count for Have and Build, stored count for the rest

    // ---- time ----
    // Runs processors, workers and the order board for dt seconds. Safe with a large dt (offline catch-up):
    // each station stops at the first of elapsed time, missing input and full output.
    void advance(double dt);

    std::vector<EconomyEvent> takeEvents();

private:
    uint64_t nextRandom();
    float random01();
    int randomInt(int lo, int hi);  // inclusive

    void addToBag(const std::string& item, int amount);
    void addReward(const Bag& reward);
    void addXp(int amount);  // raises the level (with its gold and event) as totals are crossed
    void completeBuilding(const BuildingDef& b);
    void questEvent(QuestType type, const std::string& key, int amount);
    void checkQuest();  // completes the current quest (and any that are already satisfied) and starts the next
    void refillOrders();
    void advanceProcessor(const RecipeDef& r, ProcessorState& p, double dt);

    const Content& m_content;
    GameState& m_state;
    std::vector<EconomyEvent> m_events;
};

}  // namespace hv

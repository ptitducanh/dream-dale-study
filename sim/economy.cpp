#include "economy.h"

#include <algorithm>
#include <cmath>

namespace hv {

namespace {

int bagTotal(const Bag& b) {
    int n = 0;
    for (const auto& [id, v] : b) n += v;
    return n;
}

void take(Bag& b, const std::string& item, int n) {
    auto it = b.find(item);
    if (it == b.end()) return;
    it->second -= n;
    if (it->second <= 0) b.erase(it);
}

}  // namespace

Economy::Economy(const Content& content, GameState& state) : m_content(content), m_state(state) {
    if (static_cast<int>(m_state.orders.size()) != m_content.orders.slots) {
        m_state.orders.resize(static_cast<size_t>(std::max(0, m_content.orders.slots)));
    }
}

GameState Economy::newGame(const Content& content) {
    GameState s;
    s.wallet = content.startWallet;
    s.orders.resize(static_cast<size_t>(std::max(0, content.orders.slots)));
    return s;
}

// ---------------------------------------------------------------- random (splitmix64, state saved with the game)

uint64_t Economy::nextRandom() {
    uint64_t z = (m_state.rng += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

float Economy::random01() { return static_cast<float>(nextRandom() >> 40) / static_cast<float>(1ull << 24); }

int Economy::randomInt(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + static_cast<int>(nextRandom() % static_cast<uint64_t>(hi - lo + 1));
}

// ---------------------------------------------------------------- inventory

int Economy::count(const std::string& item) const {
    const ItemDef* def = m_content.item(item);
    const Bag& b = def && def->currency ? m_state.wallet : m_state.bag;
    const auto it = b.find(item);
    return it == b.end() ? 0 : it->second;
}

int Economy::bagUsed() const { return bagTotal(m_state.bag); }

int Economy::bagCapacity() const { return static_cast<int>(stat("bagCapacity")); }

float Economy::stat(const std::string& name) const {
    for (const UpgradeDef& u : m_content.upgrades) {
        if (u.stat != name) continue;
        const int level = upgradeLevel(u.id);
        return level <= 0 ? u.base : u.values[static_cast<size_t>(std::min<int>(level, static_cast<int>(u.values.size())) - 1)];
    }
    return name == "bagCapacity" ? static_cast<float>(m_content.startBag) : 1.f;
}

void Economy::addToBag(const std::string& item, int amount) {
    if (amount <= 0) return;
    const ItemDef* def = m_content.item(item);
    (def && def->currency ? m_state.wallet : m_state.bag)[item] += amount;
}

void Economy::addReward(const Bag& reward) {
    // Rewards ignore bag space: a quest prize is never lost to a full bag.
    for (const auto& [id, n] : reward) {
        addToBag(id, n);
        if (id == "gems") m_events.push_back({EconomyEvent::Kind::Gem, id, "+" + std::to_string(n) + " gem"});
    }
}

bool Economy::canAfford(const Bag& cost) const {
    for (const auto& [id, n] : cost) {
        if (count(id) < n) return false;
    }
    return true;
}

// ---------------------------------------------------------------- gathering

HarvestResult Economy::harvest(const std::string& nodeKind, bool golden, bool spent) {
    HarvestResult r;
    const NodeDef* node = m_content.node(nodeKind);
    if (!node) return r;
    r.item = node->item;
    const int yield = node->yield * (golden ? m_content.goldenYieldMultiplier : 1);
    r.amount = std::min(yield, std::max(0, bagFree()));
    addToBag(r.item, r.amount);
    if (golden && spent && m_content.goldenGems > 0) {
        r.gems = m_content.goldenGems;
        m_state.wallet["gems"] += r.gems;
        m_events.push_back({EconomyEvent::Kind::Gem, "gems", "+" + std::to_string(r.gems) + " gem from a golden node!"});
    }
    questEvent(QuestType::Gather, r.item, r.amount);
    addXp(r.amount * m_content.levels.harvest);
    checkQuest();
    return r;
}

// ---------------------------------------------------------------- boost and fishing

bool Economy::boostReady(const std::string& building) const {
    const BuildingDef* b = m_content.building(building);
    return b && b->function == FunctionType::Boost && isBuilt(building) && m_state.boostLeft <= 0.f &&
           m_state.boostCooldown <= 0.f;
}

bool Economy::useBoost(const std::string& building) {
    if (!boostReady(building)) return false;
    const BoostDef& d = m_content.building(building)->boost;
    m_state.boostLeft = d.seconds;
    m_state.boostSpeed = d.speed;
    m_state.boostCooldown = d.seconds + d.cooldown;  // counts down through the boost and then the cooldown
    questEvent(QuestType::Use, building, 1);
    addXp(m_content.levels.use);
    checkQuest();
    return true;
}

int Economy::catchFish(const std::string& building) {
    const BuildingDef* b = m_content.building(building);
    if (!b || b->function != FunctionType::Fishing || !isBuilt(building)) return 0;
    const int n = std::min(b->fishing.amount, std::max(0, bagFree()));
    if (n <= 0) return 0;
    addToBag(b->fishing.item, n);
    m_state.fishCaught += n;
    questEvent(QuestType::Gather, b->fishing.item, n);
    addXp(m_content.levels.fish);
    checkQuest();
    return n;
}

bool Economy::rollGolden(const std::string& nodeKind) {
    const NodeDef* node = m_content.node(nodeKind);
    return node && node->goldenChance > 0.f && random01() < node->goldenChance;
}

// ---------------------------------------------------------------- market

int Economy::sell(const std::string& item, int amount) {
    const ItemDef* def = m_content.item(item);
    if (!def || def->currency || def->price <= 0) return 0;
    const int n = std::min(amount, count(item));
    if (n <= 0) return 0;
    take(m_state.bag, item, n);
    const int gold = n * def->price;
    m_state.wallet["gold"] += gold;
    m_state.goldEarned += gold;
    questEvent(QuestType::Sell, "", gold);
    return gold;
}

// ---------------------------------------------------------------- build sites

bool Economy::siteAvailable(const std::string& building) const {
    const BuildingDef* b = m_content.building(building);
    if (!b || isBuilt(building)) return false;
    return std::all_of(b->needs.begin(), b->needs.end(), [&](const std::string& r) { return isBuilt(r); });
}

Bag Economy::remaining(const std::string& building) const {
    Bag left;
    const BuildingDef* b = m_content.building(building);
    if (!b || isBuilt(building)) return left;
    const auto paidIt = m_state.paid.find(building);
    for (const auto& [id, n] : b->cost) {
        int paid = 0;
        if (paidIt != m_state.paid.end()) {
            if (auto p = paidIt->second.find(id); p != paidIt->second.end()) paid = p->second;
        }
        if (n - paid > 0) left[id] = n - paid;
    }
    return left;
}

int Economy::payStep(const std::string& building) {
    if (!siteAvailable(building)) return 0;
    const BuildingDef& b = *m_content.building(building);
    for (const auto& [id, left] : remaining(building)) {
        const int have = count(id);
        if (have <= 0) continue;
        const int step = std::max(1, b.cost.at(id) / 15);
        const int n = std::min({step, left, have});
        const ItemDef* def = m_content.item(id);
        take(def && def->currency ? m_state.wallet : m_state.bag, id, n);
        m_state.paid[building][id] += n;
        if (remaining(building).empty()) completeBuilding(b);
        return n;
    }
    return 0;
}

void Economy::completeBuilding(const BuildingDef& b) {
    m_state.built.insert(b.id);
    m_state.paid.erase(b.id);
    if (b.function == FunctionType::Processor) m_state.processors[b.id] = ProcessorState{};
    if (b.function == FunctionType::Worker) m_state.workers[b.id] = WorkerState{};
    m_events.push_back({EconomyEvent::Kind::Built, b.id, b.name + " built!"});
    if (b.function == FunctionType::Orders) refillOrders();
    questEvent(QuestType::Build, b.id, 1);
    addXp(m_content.levels.build);
    checkQuest();
}

// ---------------------------------------------------------------- processors

const ProcessorState* Economy::processor(const std::string& building) const {
    const auto it = m_state.processors.find(building);
    return it == m_state.processors.end() ? nullptr : &it->second;
}

bool Economy::loadOne(const std::string& building) {
    const BuildingDef* b = m_content.building(building);
    auto it = m_state.processors.find(building);
    if (!b || it == m_state.processors.end()) return false;
    const RecipeDef* r = m_content.recipe(b->recipe);
    ProcessorState& p = it->second;
    if (bagTotal(p.input) >= r->inputCap) return false;
    // Feed the input that is furthest from its next batch, so mixed recipes fill evenly.
    const std::string* best = nullptr;
    float bestRatio = 0.f;
    for (const auto& [id, need] : r->in) {
        if (count(id) <= 0) continue;
        const auto have = p.input.find(id);
        const float ratio = static_cast<float>(have == p.input.end() ? 0 : have->second) / static_cast<float>(need);
        if (!best || ratio < bestRatio) {
            best = &id;
            bestRatio = ratio;
        }
    }
    if (!best) return false;
    take(m_state.bag, *best, 1);
    p.input[*best] += 1;
    advanceProcessor(*r, p, 0.0);  // start a batch right away when this unit completed one
    return true;
}

bool Economy::collectOne(const std::string& building) {
    const BuildingDef* b = m_content.building(building);
    auto it = m_state.processors.find(building);
    if (!b || it == m_state.processors.end() || it->second.output <= 0) return false;
    const RecipeDef* r = m_content.recipe(b->recipe);
    if (bagFree() < bagTotal(r->out)) return false;
    it->second.output -= 1;
    for (const auto& [id, n] : r->out) {
        addToBag(id, n);
        questEvent(QuestType::Craft, id, n);
        addXp(n * m_content.levels.craft);
    }
    advanceProcessor(*r, it->second, 0.0);  // a stalled station restarts once there is room
    checkQuest();
    return true;
}

void Economy::advanceProcessor(const RecipeDef& r, ProcessorState& p, double dt) {
    // Bounded: each pass either finishes a batch (at most outputCap of them) or returns.
    for (;;) {
        if (!p.running) {
            if (p.output >= r.outputCap) return;
            const bool ready = std::all_of(r.in.begin(), r.in.end(), [&](const auto& kv) {
                const auto have = p.input.find(kv.first);
                return have != p.input.end() && have->second >= kv.second;
            });
            if (!ready) return;
            for (const auto& [id, n] : r.in) take(p.input, id, n);
            p.running = true;
            p.progress = 0.f;
        }
        const double left = static_cast<double>(r.seconds) - static_cast<double>(p.progress);
        if (dt < left) {
            p.progress += static_cast<float>(dt);
            return;
        }
        dt -= left;
        p.running = false;
        p.progress = 0.f;
        p.output += 1;
    }
}

// ---------------------------------------------------------------- workers

const WorkerState* Economy::worker(const std::string& building) const {
    const auto it = m_state.workers.find(building);
    return it == m_state.workers.end() ? nullptr : &it->second;
}

bool Economy::collectWorkerOne(const std::string& building) {
    const BuildingDef* b = m_content.building(building);
    auto it = m_state.workers.find(building);
    if (!b || it == m_state.workers.end() || it->second.stock <= 0 || bagFree() <= 0) return false;
    it->second.stock -= 1;
    addToBag(b->worker.item, 1);
    checkQuest();
    return true;
}

// ---------------------------------------------------------------- upgrades

int Economy::upgradeLevel(const std::string& id) const {
    const auto it = m_state.upgrades.find(id);
    return it == m_state.upgrades.end() ? 0 : it->second;
}

bool Economy::upgradeVisible(const std::string& id) const {
    const UpgradeDef* u = m_content.upgrade(id);
    return u && (u->needs.empty() || isBuilt(u->needs));
}

std::optional<Bag> Economy::upgradeCost(const std::string& id) const {
    const UpgradeDef* u = m_content.upgrade(id);
    const int level = upgradeLevel(id);
    if (!u || level >= static_cast<int>(u->costs.size())) return std::nullopt;
    return u->costs[static_cast<size_t>(level)];
}

bool Economy::buyUpgrade(const std::string& id) {
    const auto cost = upgradeCost(id);
    if (!cost || !upgradeVisible(id) || !canAfford(*cost)) return false;
    for (const auto& [item, n] : *cost) {
        const ItemDef* def = m_content.item(item);
        take(def && def->currency ? m_state.wallet : m_state.bag, item, n);
    }
    const int level = ++m_state.upgrades[id];
    m_events.push_back({EconomyEvent::Kind::Upgraded, id, m_content.upgrade(id)->name + " level " + std::to_string(level)});
    questEvent(QuestType::Upgrade, id, 1);
    addXp(m_content.levels.upgrade);
    checkQuest();
    return true;
}

// ---------------------------------------------------------------- orders

bool Economy::ordersOpen() const {
    return std::any_of(m_content.buildings.begin(), m_content.buildings.end(),
                       [&](const BuildingDef& b) { return b.function == FunctionType::Orders && isBuilt(b.id); });
}

void Economy::refillOrders() {
    if (!ordersOpen()) return;
    std::vector<const OrderPoolEntry*> eligible;
    for (const OrderPoolEntry& e : m_content.orders.pool) {
        if (e.needs.empty() || isBuilt(e.needs)) eligible.push_back(&e);
    }
    if (eligible.empty()) return;
    for (Order& o : m_state.orders) {
        if (!o.item.empty()) continue;
        // A few tries for an item no other slot asks for, so two slots rarely want the same thing.
        const OrderPoolEntry* pick = nullptr;
        for (int tries = 0; tries < 4; ++tries) {
            pick = eligible[static_cast<size_t>(randomInt(0, static_cast<int>(eligible.size()) - 1))];
            const bool taken = std::any_of(m_state.orders.begin(), m_state.orders.end(),
                                           [&](const Order& other) { return other.item == pick->item; });
            if (!taken) break;
        }
        const int n = randomInt(pick->min, pick->max);
        const int price = m_content.item(pick->item)->price;
        o.item = pick->item;
        o.count = n;
        o.gold = static_cast<int>(std::lround(static_cast<float>(price * n) * m_content.orders.rewardFactor)) +
                 m_content.orders.rewardBonus;
        o.gems = random01() < m_content.orders.gemChance ? 1 : 0;
    }
}

bool Economy::deliverOrder(size_t slot) {
    if (slot >= m_state.orders.size()) return false;
    Order& o = m_state.orders[slot];
    if (o.item.empty() || count(o.item) < o.count) return false;
    take(m_state.bag, o.item, o.count);
    m_state.wallet["gold"] += o.gold;
    m_state.goldEarned += o.gold;
    if (o.gems > 0) m_state.wallet["gems"] += o.gems;
    m_events.push_back({EconomyEvent::Kind::OrderFilled, o.item,
                        "Order filled: +" + std::to_string(o.gold) + " gold" + (o.gems > 0 ? " +1 gem" : "")});
    o = Order{};
    m_state.ordersFilled += 1;
    if (m_state.orderCooldown <= 0.f) m_state.orderCooldown = m_content.orders.cooldown;
    questEvent(QuestType::Order, "", 1);
    addXp(m_content.levels.order);
    checkQuest();
    return true;
}

// ---------------------------------------------------------------- treasure

ChestResult Economy::openChest() {
    ChestResult r;
    r.gold = randomInt(m_content.chests.goldMin, m_content.chests.goldMax);
    r.gems = random01() < m_content.chests.gemChance ? 1 : 0;
    m_state.wallet["gold"] += r.gold;
    if (r.gems > 0) m_state.wallet["gems"] += r.gems;
    m_state.chestsOpened += 1;
    questEvent(QuestType::Chest, "", 1);
    addXp(m_content.levels.chest);
    checkQuest();
    return r;
}

// ---------------------------------------------------------------- player level

int Economy::level() const {
    const auto& t = m_content.levels.xp;
    return 1 + static_cast<int>(std::upper_bound(t.begin(), t.end(), m_state.xp) - t.begin());
}

int Economy::levelXpStart() const {
    const int lv = level();
    return lv >= 2 ? m_content.levels.xp[static_cast<size_t>(lv - 2)] : 0;
}

int Economy::levelXpNext() const {
    const auto& t = m_content.levels.xp;
    const size_t i = static_cast<size_t>(level() - 1);
    return i < t.size() ? t[i] : levelXpStart();
}

void Economy::addXp(int amount) {
    if (amount <= 0 || m_content.levels.xp.empty()) return;
    const int before = level();
    m_state.xp += amount;
    for (int lv = before + 1; lv <= level(); ++lv) {
        const int gold = lv * m_content.levels.goldPerLevel;
        m_state.wallet["gold"] += gold;
        m_events.push_back({EconomyEvent::Kind::LevelUp, std::to_string(lv),
                            "Level " + std::to_string(lv) + "!  +" + std::to_string(gold) + " gold"});
    }
}

// ---------------------------------------------------------------- quests

const QuestDef* Economy::currentQuest() const {
    const size_t i = static_cast<size_t>(std::max(0, m_state.quest));
    return i < m_content.quests.size() ? &m_content.quests[i] : nullptr;
}

int Economy::questProgress() const {
    const QuestDef* q = currentQuest();
    if (!q) return 0;
    if (q->type == QuestType::Have) return std::min(count(q->key), q->count);
    if (q->type == QuestType::Build) return isBuilt(q->key) ? 1 : 0;
    return std::min(m_state.questProgress, q->count);
}

void Economy::questEvent(QuestType type, const std::string& key, int amount) {
    const QuestDef* q = currentQuest();
    if (q && q->type == type && (q->key.empty() || q->key == key) && amount > 0) m_state.questProgress += amount;
}

void Economy::checkQuest() {
    // Bounded by the quest count: each pass advances the chain or stops.
    while (const QuestDef* q = currentQuest()) {
        if (questProgress() < q->count) return;
        m_events.push_back({EconomyEvent::Kind::QuestDone, q->id, "Quest complete: " + q->text});
        m_state.quest += 1;
        m_state.questProgress = 0;
        addReward(q->reward);
        addXp(m_content.levels.quest);
        if (const QuestDef* next = currentQuest()) {
            m_events.push_back({EconomyEvent::Kind::QuestStarted, next->id, next->text});
        } else {
            m_events.push_back({EconomyEvent::Kind::ChainDone, "", "The village is restored! Keep filling orders."});
        }
    }
}

// ---------------------------------------------------------------- time

void Economy::advance(double dt) {
    if (!(dt > 0.0)) return;  // also rejects NaN; a clock that ran backwards produces nothing
    m_state.boostLeft = static_cast<float>(std::max(0.0, m_state.boostLeft - dt));
    m_state.boostCooldown = static_cast<float>(std::max(0.0, m_state.boostCooldown - dt));
    for (auto& [id, p] : m_state.processors) {
        const BuildingDef* b = m_content.building(id);
        if (const RecipeDef* r = b ? m_content.recipe(b->recipe) : nullptr) advanceProcessor(*r, p, dt);
    }
    const double speed = static_cast<double>(stat("workerSpeed"));
    for (auto& [id, w] : m_state.workers) {
        const BuildingDef* b = m_content.building(id);
        if (!b) continue;
        const WorkerDef& d = b->worker;
        if (w.stock >= d.capacity) {
            w.timer = d.interval;  // full: the next delivery waits at the door until something is taken
            continue;
        }
        double t = static_cast<double>(w.timer) + dt * speed;
        while (t >= static_cast<double>(d.interval) && w.stock < d.capacity) {
            w.stock = std::min(d.capacity, w.stock + d.amount);
            t -= static_cast<double>(d.interval);
        }
        w.timer = static_cast<float>(std::min(t, static_cast<double>(d.interval)));
    }
    if (ordersOpen()) {
        const bool anyEmpty =
            std::any_of(m_state.orders.begin(), m_state.orders.end(), [](const Order& o) { return o.item.empty(); });
        if (anyEmpty) {
            m_state.orderCooldown -= static_cast<float>(dt);
            if (m_state.orderCooldown <= 0.f) {
                refillOrders();
                m_state.orderCooldown = 0.f;
            }
        }
    }
    checkQuest();
}

std::vector<EconomyEvent> Economy::takeEvents() {
    std::vector<EconomyEvent> out;
    out.swap(m_events);
    return out;
}

}  // namespace hv

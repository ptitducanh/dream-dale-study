#include "save.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <set>

#include <nlohmann/json.hpp>

namespace hv {

namespace {

using json = nlohmann::json;

// The member, or an empty object; a reference (j.value() returns a copy, and iterating a temporary's items() dangles).
const json& objAt(const json& j, const char* key) {
    static const json kEmpty = json::object();
    const auto it = j.find(key);
    return it != j.end() && it->is_object() ? *it : kEmpty;
}

json bagJson(const Bag& b) {
    json j = json::object();
    for (const auto& [k, v] : b) j[k] = v;
    return j;
}

// False on a non-object, a non-integer, a negative amount or an unknown item.
bool readBag(const json& j, const Content& c, Bag& out) {
    if (!j.is_object()) return false;
    for (const auto& [k, v] : j.items()) {
        if (!v.is_number_integer() || v.get<int>() < 0 || !c.item(k)) return false;
        if (v.get<int>() > 0) out[k] = v.get<int>();
    }
    return true;
}

// Goals added by save version 2 (the staged valley); a version 1 quest index counts the chain without them.
const char* const kQuestsAddedInV2[] = {"q_north", "q_west", "q_fields", "q_bag", "q_tools", "q_hall_base", "q_well", "q_drink", "q_pier", "q_fish"};

int questFromV1(const Content& c, int oldIndex) {
    int seen = 0;
    for (size_t i = 0; i < c.quests.size(); ++i) {
        const bool added = std::any_of(std::begin(kQuestsAddedInV2), std::end(kQuestsAddedInV2),
                                       [&](const char* id) { return c.quests[i].id == id; });
        if (added) continue;
        if (seen == oldIndex) return static_cast<int>(i);
        ++seen;
    }
    return seen == oldIndex ? static_cast<int>(c.quests.size()) : -1;  // past the last goal: chain done
}

}  // namespace

std::string serializeSave(const SaveFile& save) {
    const GameState& s = save.state;
    json j;
    j["format"] = "hearthvale-save";
    j["version"] = save.version;
    j["savedAt"] = save.savedAt;
    j["player"] = {save.playerX, save.playerZ};
    j["wallet"] = bagJson(s.wallet);
    j["bag"] = bagJson(s.bag);
    j["built"] = s.built;
    json paid = json::object();
    for (const auto& [id, b] : s.paid) paid[id] = bagJson(b);
    j["paid"] = paid;
    json procs = json::object();
    for (const auto& [id, p] : s.processors) {
        procs[id] = {{"input", bagJson(p.input)}, {"running", p.running}, {"progress", p.progress}, {"output", p.output}};
    }
    j["processors"] = procs;
    json workers = json::object();
    for (const auto& [id, w] : s.workers) workers[id] = {{"stock", w.stock}, {"timer", w.timer}};
    j["workers"] = workers;
    j["quest"] = s.quest;
    j["questId"] = save.questId;  // the goal by id: survives goals being added or reordered
    j["xp"] = s.xp;
    j["questProgress"] = s.questProgress;
    j["upgrades"] = s.upgrades;
    json orders = json::array();
    for (const Order& o : s.orders) orders.push_back({{"item", o.item}, {"count", o.count}, {"gold", o.gold}, {"gems", o.gems}});
    j["orders"] = orders;
    j["orderCooldown"] = s.orderCooldown;
    j["rng"] = std::to_string(s.rng);  // as text: JSON readers may round 64-bit integers
    j["stats"] = {{"ordersFilled", s.ordersFilled}, {"chestsOpened", s.chestsOpened}, {"goldEarned", s.goldEarned},
                  {"fishCaught", s.fishCaught}};
    j["boost"] = {{"left", s.boostLeft}, {"cooldown", s.boostCooldown}, {"speed", s.boostSpeed}};
    return j.dump(1);
}

namespace {

std::optional<SaveFile> parseSaveBody(const json& j, const Content& c, std::string* why) {
    auto fail = [&](const char* reason) -> std::optional<SaveFile> {
        if (why) *why = reason;
        return std::nullopt;
    };
    if (j.value("format", "") != "hearthvale-save") return fail("not a save");
    SaveFile out;
    const int version = j.value("version", 0);
    if (version != 1 && version != 2) return fail("unsupported version");
    GameState& s = out.state;
    s = Economy::newGame(c);
    s.wallet.clear();
    const json& player = j.value("player", json::array());
    if (!player.is_array() || player.size() != 2 || !player[0].is_number() || !player[1].is_number()) return fail("bad player");
    out.playerX = player[0].get<float>();
    out.playerZ = player[1].get<float>();
    if (!std::isfinite(out.playerX) || !std::isfinite(out.playerZ)) return fail("bad player");
    out.savedAt = j.value("savedAt", 0.0);
    if (!readBag(j.value("wallet", json::object()), c, s.wallet) || !readBag(j.value("bag", json::object()), c, s.bag)) {
        return fail("bad inventory");
    }
    for (const auto& b : j.value("built", json::array())) {
        if (!b.is_string() || !c.building(b.get<std::string>())) return fail("unknown building");
        s.built.insert(b.get<std::string>());
    }
    for (const auto& [id, b] : objAt(j, "paid").items()) {
        if (!c.building(id) || !readBag(b, c, s.paid[id])) return fail("bad site payment");
    }
    for (const auto& [id, p] : objAt(j, "processors").items()) {
        const BuildingDef* b = c.building(id);
        if (!b || b->function != FunctionType::Processor || !p.is_object()) return fail("bad processor");
        ProcessorState ps;
        if (!readBag(p.value("input", json::object()), c, ps.input)) return fail("bad processor");
        ps.running = p.value("running", false);
        ps.progress = std::max(0.f, p.value("progress", 0.f));
        ps.output = std::max(0, p.value("output", 0));
        s.processors[id] = ps;
    }
    for (const auto& [id, w] : objAt(j, "workers").items()) {
        const BuildingDef* b = c.building(id);
        if (!b || b->function != FunctionType::Worker || !w.is_object()) return fail("bad worker");
        s.workers[id] = WorkerState{std::clamp(w.value("stock", 0), 0, b->worker.capacity), std::max(0.f, w.value("timer", 0.f))};
    }
    s.quest = j.value("quest", 0);
    if (version == 1) s.quest = questFromV1(c, s.quest);
    // A known goal id wins over the index (goals may have been added since the save was written).
    const std::string questId = j.value("questId", std::string());
    for (size_t i = 0; i < c.quests.size(); ++i) {
        if (!questId.empty() && c.quests[i].id == questId) s.quest = static_cast<int>(i);
    }
    if (questId == "done") s.quest = static_cast<int>(c.quests.size());
    if (s.quest < 0 || s.quest > static_cast<int>(c.quests.size())) return fail("bad quest");
    s.questProgress = std::max(0, j.value("questProgress", 0));
    for (const auto& [id, lv] : objAt(j, "upgrades").items()) {
        const UpgradeDef* u = c.upgrade(id);
        if (!u || !lv.is_number_integer()) return fail("bad upgrade");
        s.upgrades[id] = std::clamp(lv.get<int>(), 0, static_cast<int>(u->values.size()));
    }
    const json& orders = j.value("orders", json::array());
    for (size_t i = 0; i < s.orders.size() && i < orders.size(); ++i) {
        const json& o = orders[i];
        Order ord{o.value("item", ""), o.value("count", 0), o.value("gold", 0), o.value("gems", 0)};
        if (!ord.item.empty() && (!c.item(ord.item) || ord.count <= 0 || ord.gold < 0 || ord.gems < 0)) return fail("bad order");
        s.orders[i] = ord;
    }
    s.orderCooldown = j.value("orderCooldown", 0.f);
    s.rng = std::stoull(j.value("rng", std::string("1")));
    const json& stats = j.value("stats", json::object());
    s.ordersFilled = stats.value("ordersFilled", 0);
    s.chestsOpened = stats.value("chestsOpened", 0);
    s.fishCaught = stats.value("fishCaught", 0);
    const json& boost = j.value("boost", json::object());
    s.boostLeft = std::max(0.f, boost.value("left", 0.f));
    s.boostCooldown = std::max(0.f, boost.value("cooldown", 0.f));
    s.boostSpeed = std::max(1.f, boost.value("speed", 1.f));
    s.goldEarned = stats.value("goldEarned", 0);
    s.xp = std::max(0, j.value("xp", 0));
    // A version 1 save past a new plot's goal had no such plot: open it, or the next site would never appear.
    if (version == 1 || !questId.empty()) {  // every build goal before the current one is done
        for (int i = 0; i < s.quest && i < static_cast<int>(c.quests.size()); ++i) {
            const QuestDef& q = c.quests[static_cast<size_t>(i)];
            if (q.type == QuestType::Build && c.building(q.key)) s.built.insert(q.key);
        }
    }
    // Whatever a built building requires is built too (an older chain may have required less).
    for (bool grew = true; grew;) {
        grew = false;
        for (const std::string& id : std::set<std::string>(s.built)) {
            for (const std::string& need : c.building(id)->needs) grew = s.built.insert(need).second || grew;
        }
    }
    // A building saved as built gets its station even when an older save had none.
    for (const std::string& id : s.built) {
        const BuildingDef* b = c.building(id);
        if (b->function == FunctionType::Processor) s.processors.try_emplace(id);
        if (b->function == FunctionType::Worker) s.workers.try_emplace(id);
    }
    return out;
}

}  // namespace

std::optional<SaveFile> parseSave(std::string_view text, const Content& c, std::string* why) {
    const json j = json::parse(text, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        if (why) *why = "not JSON";
        return std::nullopt;
    }
    // A wrong-typed value throws inside nlohmann; a save loads once at start-up, never per frame.
    try {
        return parseSaveBody(j, c, why);
    } catch (const std::exception&) {
        if (why) *why = "wrong value type";
        return std::nullopt;
    }
}

double offlineSeconds(double savedAt, double now, double maxSeconds) {
    if (!(savedAt > 0.0) || !(now > savedAt)) return 0.0;
    return std::min(now - savedAt, maxSeconds);
}

}  // namespace hv

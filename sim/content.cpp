#include "content.h"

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

template <class Map>
auto findIn(const Map& m, std::string_view id) -> const typename Map::mapped_type* {
    const auto it = m.find(std::string(id));
    return it == m.end() ? nullptr : &it->second;
}

Bag readBag(const json& j) {
    Bag b;
    if (j.is_object()) {
        for (const auto& [k, v] : j.items()) {
            b[k] = v.get<int>();
        }
    }
    return b;
}

std::vector<std::string> readStrings(const json& j) {
    std::vector<std::string> out;
    if (j.is_array()) {
        for (const auto& v : j) out.push_back(v.get<std::string>());
    }
    return out;
}

FunctionType functionType(const std::string& s) {
    if (s == "market") return FunctionType::Market;
    if (s == "unlock") return FunctionType::Unlock;
    if (s == "processor") return FunctionType::Processor;
    if (s == "workshop") return FunctionType::Workshop;
    if (s == "worker") return FunctionType::Worker;
    if (s == "orders") return FunctionType::Orders;
    if (s == "nodes") return FunctionType::Nodes;
    if (s == "milestone") return FunctionType::Milestone;
    if (s == "boost") return FunctionType::Boost;
    if (s == "fishing") return FunctionType::Fishing;
    return FunctionType::None;
}

std::optional<QuestType> questType(const std::string& s) {
    if (s == "gather") return QuestType::Gather;
    if (s == "build") return QuestType::Build;
    if (s == "sell") return QuestType::Sell;
    if (s == "craft") return QuestType::Craft;
    if (s == "upgrade") return QuestType::Upgrade;
    if (s == "order") return QuestType::Order;
    if (s == "have") return QuestType::Have;
    if (s == "chest") return QuestType::Chest;
    if (s == "use") return QuestType::Use;
    return std::nullopt;
}

// Every reference in the content must resolve; returns the first problem or empty.
std::string validate(const Content& c) {
    auto itemOk = [&](const std::string& id) { return c.item(id) != nullptr; };
    auto bagOk = [&](const Bag& b, const std::string& where) -> std::string {
        for (const auto& [id, n] : b) {
            if (!itemOk(id)) return where + ": unknown item '" + id + "'";
            if (n <= 0) return where + ": non-positive amount for '" + id + "'";
        }
        return {};
    };
    for (const auto& [id, n] : c.nodes) {
        if (!itemOk(n.item)) return "node " + id + ": unknown item '" + n.item + "'";
        if (n.charges < 1 || n.yield < 1 || n.strike <= 0.f || n.regrow < 0.f) return "node " + id + ": bad numbers";
    }
    for (const auto& [id, r] : c.recipes) {
        if (r.in.empty() || r.out.empty() || r.seconds <= 0.f) return "recipe " + id + ": needs inputs, outputs and time";
        if (auto e = bagOk(r.in, "recipe " + id); !e.empty()) return e;
        if (auto e = bagOk(r.out, "recipe " + id); !e.empty()) return e;
    }
    for (const auto& b : c.buildings) {
        if (b.cost.empty()) return "building " + b.id + ": empty cost";
        if (auto e = bagOk(b.cost, "building " + b.id); !e.empty()) return e;
        for (const auto& r : b.needs) {
            if (!c.building(r)) return "building " + b.id + ": unknown requirement '" + r + "'";
        }
        if (b.function == FunctionType::Processor && !c.recipe(b.recipe)) return "building " + b.id + ": unknown recipe";
        if (b.function == FunctionType::Worker &&
            (!itemOk(b.worker.item) || b.worker.amount < 1 || b.worker.interval <= 0.f || b.worker.capacity < 1)) {
            return "building " + b.id + ": bad worker";
        }
        if (b.function == FunctionType::None) return "building " + b.id + ": unknown function";
        if (b.function == FunctionType::Boost && (b.boost.seconds <= 0.f || b.boost.speed < 1.f || b.boost.cooldown < 0.f)) {
            return "building " + b.id + ": bad boost";
        }
        if (b.function == FunctionType::Fishing && (!itemOk(b.fishing.item) || b.fishing.amount < 1 || b.fishing.difficulty <= 0.f)) {
            return "building " + b.id + ": bad fishing";
        }
    }
    for (const auto& q : c.quests) {
        if (q.count < 1) return "quest " + q.id + ": count must be positive";
        if ((q.type == QuestType::Build || q.type == QuestType::Use) && !c.building(q.key)) return "quest " + q.id + ": unknown building";
        if ((q.type == QuestType::Gather || q.type == QuestType::Craft || q.type == QuestType::Have) && !itemOk(q.key)) {
            return "quest " + q.id + ": unknown item";
        }
        if (auto e = bagOk(q.reward, "quest " + q.id); !e.empty()) return e;
    }
    for (const auto& u : c.upgrades) {
        if (u.values.empty() || u.values.size() != u.costs.size()) return "upgrade " + u.id + ": values and costs differ";
        for (const auto& cost : u.costs) {
            if (auto e = bagOk(cost, "upgrade " + u.id); !e.empty()) return e;
        }
        if (!u.needs.empty() && !c.building(u.needs)) return "upgrade " + u.id + ": unknown requirement";
    }
    for (const auto& p : c.orders.pool) {
        if (!itemOk(p.item) || p.min < 1 || p.max < p.min) return "order pool: bad entry for '" + p.item + "'";
        if (!p.needs.empty() && !c.building(p.needs)) return "order pool: unknown requirement '" + p.needs + "'";
    }
    if (c.startBag < 1) return "start: bag must be positive";
    for (size_t i = 0; i < c.levels.xp.size(); ++i) {
        if (c.levels.xp[i] <= (i ? c.levels.xp[i - 1] : 0)) return "levels: xp totals must rise";
    }
    for (const auto& q : c.quests) {
        if (q.type == QuestType::Upgrade && !q.key.empty() && !c.upgrade(q.key)) return "quest " + q.id + ": unknown upgrade";
    }
    return {};
}

}  // namespace

const ItemDef* Content::item(std::string_view id) const { return findIn(items, id); }
const NodeDef* Content::node(std::string_view id) const { return findIn(nodes, id); }
const RecipeDef* Content::recipe(std::string_view id) const { return findIn(recipes, id); }

const BuildingDef* Content::building(std::string_view id) const {
    for (const auto& b : buildings) {
        if (b.id == id) return &b;
    }
    return nullptr;
}

const UpgradeDef* Content::upgrade(std::string_view id) const {
    for (const auto& u : upgrades) {
        if (u.id == id) return &u;
    }
    return nullptr;
}

std::optional<Content> parseContent(std::string_view text, std::string* error) {
    auto fail = [&](const std::string& why) -> std::optional<Content> {
        if (error) *error = why;
        return std::nullopt;
    };
    const json j = json::parse(text, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return fail("content: not a JSON object");
    Content c;
    try {
        const json& start = j.value("start", json::object());
        c.startBag = start.value("bag", 20);
        c.startWallet = readBag(start.value("wallet", json::object()));
        for (const auto& [id, v] : j.at("items").items()) {
            c.items[id] = ItemDef{id, v.value("name", id), v.value("price", 0), v.value("currency", false)};
        }
        for (const auto& [id, v] : j.at("nodes").items()) {
            c.nodes[id] = NodeDef{id, v.at("item").get<std::string>(), v.value("yield", 1), v.value("charges", 1),
                                  v.value("strike", 0.5f), v.value("regrow", 10.f), v.value("goldenChance", 0.f)};
        }
        const json& golden = j.value("golden", json::object());
        c.goldenYieldMultiplier = golden.value("yieldMultiplier", 3);
        c.goldenGems = golden.value("gems", 1);
        for (const auto& [id, v] : objAt(j, "recipes").items()) {
            c.recipes[id] = RecipeDef{id, readBag(v.value("in", json::object())), readBag(v.value("out", json::object())),
                                      v.value("seconds", 1.f), v.value("inputCap", 20), v.value("outputCap", 10)};
        }
        for (const auto& v : j.at("buildings")) {
            BuildingDef b;
            b.id = v.at("id").get<std::string>();
            b.name = v.value("name", b.id);
            b.desc = v.value("desc", "");
            b.cost = readBag(v.value("cost", json::object()));
            b.needs = readStrings(v.value("requires", json::array()));
            const json& fn = v.value("function", json::object());
            b.function = functionType(fn.value("type", ""));
            b.recipe = fn.value("recipe", "");
            b.worker = WorkerDef{fn.value("item", ""), fn.value("amount", 1), fn.value("interval", 10.f), fn.value("capacity", 10)};
            b.boost = BoostDef{fn.value("seconds", 60.f), fn.value("speed", 1.8f), fn.value("cooldown", 90.f)};
            b.fishing = FishingDef{fn.value("item", ""), fn.value("amount", 1), fn.value("difficulty", 1.f)};
            c.buildings.push_back(std::move(b));
        }
        for (const auto& v : j.value("quests", json::array())) {
            QuestDef q;
            q.id = v.at("id").get<std::string>();
            const auto type = questType(v.at("type").get<std::string>());
            if (!type) return fail("quest " + q.id + ": unknown type");
            q.type = *type;
            q.key = v.value("key", "");
            q.count = v.value("count", 1);
            q.text = v.value("text", q.id);
            q.target = v.value("target", "");
            q.reward = readBag(v.value("reward", json::object()));
            c.quests.push_back(std::move(q));
        }
        for (const auto& v : j.value("upgrades", json::array())) {
            UpgradeDef u;
            u.id = v.at("id").get<std::string>();
            u.name = v.value("name", u.id);
            u.stat = v.value("stat", "");
            u.needs = v.value("requires", "");
            u.base = v.value("base", 0.f);
            u.values = v.value("values", std::vector<float>{});
            for (const auto& cost : v.value("costs", json::array())) u.costs.push_back(readBag(cost));
            c.upgrades.push_back(std::move(u));
        }
        const json& orders = j.value("orders", json::object());
        c.orders.slots = orders.value("slots", 2);
        c.orders.rewardFactor = orders.value("rewardFactor", 1.5f);
        c.orders.rewardBonus = orders.value("rewardBonus", 0);
        c.orders.gemChance = orders.value("gemChance", 0.f);
        c.orders.cooldown = orders.value("cooldown", 20.f);
        for (const auto& v : orders.value("pool", json::array())) {
            c.orders.pool.push_back(
                OrderPoolEntry{v.at("item").get<std::string>(), v.value("requires", ""), v.value("min", 1), v.value("max", 1)});
        }
        const json& chests = j.value("chests", json::object());
        c.chests = ChestDef{chests.value("goldMin", 10), chests.value("goldMax", 20), chests.value("gemChance", 0.f),
                            chests.value("respawn", 60.f)};
        c.offlineMaxSeconds = j.value("offline", json::object()).value("maxSeconds", 8 * 3600.0);
        const json& lv = j.value("levels", json::object());
        c.levels.xp = lv.value("xp", std::vector<int>{});
        const json& gain = lv.value("gain", json::object());
        c.levels.harvest = gain.value("harvest", c.levels.harvest);
        c.levels.craft = gain.value("craft", c.levels.craft);
        c.levels.build = gain.value("build", c.levels.build);
        c.levels.quest = gain.value("quest", c.levels.quest);
        c.levels.upgrade = gain.value("upgrade", c.levels.upgrade);
        c.levels.order = gain.value("order", c.levels.order);
        c.levels.chest = gain.value("chest", c.levels.chest);
        c.levels.fish = gain.value("fish", c.levels.fish);
        c.levels.use = gain.value("use", c.levels.use);
        c.levels.goldPerLevel = lv.value("goldPerLevel", c.levels.goldPerLevel);
    } catch (const json::exception& e) {
        // Content loads once at start-up, never per frame: exceptions stay out of the frame loop.
        return fail(std::string("content: ") + e.what());
    }
    if (std::string why = validate(c); !why.empty()) return fail(why);
    return c;
}

}  // namespace hv

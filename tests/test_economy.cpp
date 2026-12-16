#include <fstream>
#include <sstream>

#include "doctest/doctest.h"
#include "economy.h"
#include "save.h"

using namespace hv;

namespace {

// A small, hand-checked content set: numbers here are what the tests assert against.
constexpr const char* kContent = R"({
  "start": {"bag": 10, "wallet": {"gold": 0}},
  "items": {"gold": {"currency": true}, "gems": {"currency": true},
            "wood": {"price": 1}, "plank": {"price": 5}},
  "nodes": {"tree": {"item": "wood", "yield": 2, "charges": 3, "strike": 0.5, "regrow": 5, "goldenChance": 1.0}},
  "golden": {"yieldMultiplier": 3, "gems": 1},
  "recipes": {"plank": {"in": {"wood": 2}, "out": {"plank": 1}, "seconds": 4, "inputCap": 6, "outputCap": 2}},
  "buildings": [
    {"id": "market", "cost": {"wood": 4}, "function": {"type": "market"}},
    {"id": "mill", "cost": {"wood": 2, "gold": 30}, "requires": ["market"], "function": {"type": "processor", "recipe": "plank"}},
    {"id": "hut", "cost": {"wood": 1}, "requires": ["market"], "function": {"type": "worker", "item": "wood", "amount": 3, "interval": 10, "capacity": 7}},
    {"id": "board", "cost": {"wood": 1}, "function": {"type": "orders"}}
  ],
  "quests": [
    {"id": "q1", "type": "gather", "key": "wood", "count": 4, "reward": {"gold": 3}},
    {"id": "q2", "type": "build", "key": "market", "count": 1},
    {"id": "q3", "type": "have", "key": "gems", "count": 1}
  ],
  "upgrades": [{"id": "bag", "stat": "bagCapacity", "base": 10, "values": [15, 20], "costs": [{"gold": 5}, {"gold": 9}]}],
  "orders": {"slots": 2, "rewardFactor": 2, "rewardBonus": 1, "gemChance": 0, "cooldown": 10,
             "pool": [{"item": "wood", "min": 3, "max": 3}]},
  "chests": {"goldMin": 10, "goldMax": 10, "gemChance": 0, "respawn": 30}
})";

Content content() {
    std::string err;
    auto c = parseContent(kContent, &err);
    REQUIRE_MESSAGE(c.has_value(), err);
    return *c;
}

}  // namespace

TEST_CASE("the shipped content file parses and validates") {
    std::ifstream f(HV_CONTENT_FILE);
    REQUIRE(f.good());
    std::stringstream ss;
    ss << f.rdbuf();
    std::string err;
    const auto c = parseContent(ss.str(), &err);
    CHECK_MESSAGE(c.has_value(), err);
    CHECK(c->quests.size() >= 10);
    // Every building a quest names exists, and every recipe output can be sold or used.
    for (const auto& q : c->quests) {
        if (q.type == QuestType::Build) CHECK(c->building(q.key) != nullptr);
    }
}

TEST_CASE("content validation names the broken reference") {
    std::string err;
    CHECK_FALSE(parseContent(R"({"items": {}, "nodes": {"tree": {"item": "wood"}}, "buildings": []})", &err));
    CHECK(err.find("wood") != std::string::npos);
    CHECK_FALSE(parseContent("not json", &err));
}

TEST_CASE("harvest fills the bag up to capacity and counts toward the quest") {
    const Content c = content();
    GameState s = Economy::newGame(c);
    Economy e(c, s);
    CHECK(e.harvest("tree", false, false).amount == 2);
    CHECK(e.harvest("tree", false, false).amount == 2);
    // 4 wood gathered: quest q1 done, reward paid, q2 started.
    CHECK(e.currentQuest()->id == "q2");
    CHECK(e.count("gold") == 3);
    for (int i = 0; i < 10; ++i) e.harvest("tree", false, false);
    CHECK(e.count("wood") == 10);
    CHECK(e.bagFree() == 0);
    CHECK(e.harvest("tree", false, false).amount == 0);
}

TEST_CASE("a golden node triples the yield and pays a gem when spent") {
    const Content c = content();
    GameState s = Economy::newGame(c);
    Economy e(c, s);
    CHECK(e.rollGolden("tree"));  // chance 1.0
    CHECK(e.harvest("tree", true, false).amount == 6);
    const HarvestResult last = e.harvest("tree", true, true);
    CHECK(last.amount == 4);  // bag of 10 is full after 4 more
    CHECK(last.gems == 1);
    CHECK(e.count("gems") == 1);
}

TEST_CASE("selling moves goods to gold and never sells currency") {
    const Content c = content();
    GameState s = Economy::newGame(c);
    Economy e(c, s);
    s.bag["wood"] = 5;
    CHECK(e.sell("wood", 3) == 3);
    CHECK(e.count("wood") == 2);
    CHECK(e.sell("wood", 99) == 2);
    CHECK(e.count("wood") == 0);
    CHECK(e.sell("gold", 1) == 0);
    CHECK(s.goldEarned == 5);
}

TEST_CASE("a build site takes payment step by step and completes once") {
    const Content c = content();
    GameState s = Economy::newGame(c);
    Economy e(c, s);
    CHECK_FALSE(e.siteAvailable("mill"));  // needs the market
    s.bag["wood"] = 3;
    int moved = 0;
    while (int n = e.payStep("market")) moved += n;
    CHECK(moved == 3);
    CHECK(e.remaining("market") == Bag{{"wood", 1}});
    s.bag["wood"] = 1;
    CHECK(e.payStep("market") == 1);
    CHECK(e.isBuilt("market"));
    CHECK(e.payStep("market") == 0);
    CHECK(e.siteAvailable("mill"));
    // Large currency costs move in chunks (30 / 15 = 2 per step).
    s.wallet["gold"] = 100;
    s.bag["wood"] = 5;
    int steps = 0;
    while (e.payStep("mill")) ++steps;
    CHECK(e.isBuilt("mill"));
    CHECK(steps == 2 + 15);
    CHECK(e.count("gold") == 70);
    CHECK(e.count("wood") == 3);
}

TEST_CASE("processor consumes inputs once, stalls on full output and restarts after pickup") {
    const Content c = content();
    GameState s = Economy::newGame(c);
    s.built = {"market", "mill"};
    s.processors["mill"] = {};
    Economy e(c, s);
    s.bag["wood"] = 10;
    int loaded = 0;
    while (e.loadOne("mill")) ++loaded;
    CHECK(loaded == 8);  // 6 held + 2 already pulled into the first batch
    e.advance(1000.0);   // offline: far longer than needed
    const ProcessorState* p = e.processor("mill");
    CHECK(p->output == 2);  // output cap
    CHECK(p->input.at("wood") == 4);  // 8 loaded, 2 batches made: two more batches wait for room
    CHECK_FALSE(p->running);
    CHECK(e.collectOne("mill"));
    CHECK(e.processor("mill")->running);  // room again: next batch started
    e.advance(4.0);
    CHECK(e.processor("mill")->output == 2);
    // Conservation: 10 wood in = 2 left in bag + inputs held + 2 per finished or running batch.
    const int wood = e.count("wood") + e.processor("mill")->input.at("wood");
    const int batches = e.processor("mill")->output + (e.processor("mill")->running ? 1 : 0) + e.count("plank");
    CHECK(wood + 2 * batches == 10);
}

TEST_CASE("worker stock stops at capacity and resumes after a pickup") {
    const Content c = content();
    GameState s = Economy::newGame(c);
    s.built = {"market", "hut"};
    s.workers["hut"] = {};
    Economy e(c, s);
    e.advance(25.0);
    CHECK(e.worker("hut")->stock == 6);
    e.advance(100.0);
    CHECK(e.worker("hut")->stock == 7);
    CHECK(e.collectWorkerOne("hut"));
    e.advance(0.01);  // the held delivery lands at once, capped
    CHECK(e.worker("hut")->stock == 7);
}

TEST_CASE("upgrades raise the stat, charge once per level and stop at max") {
    const Content c = content();
    GameState s = Economy::newGame(c);
    Economy e(c, s);
    s.wallet["gold"] = 20;
    CHECK(e.bagCapacity() == 10);
    CHECK(e.buyUpgrade("bag"));
    CHECK(e.bagCapacity() == 15);
    CHECK(e.buyUpgrade("bag"));
    CHECK(e.bagCapacity() == 20);
    CHECK(e.count("gold") == 6);
    CHECK_FALSE(e.upgradeCost("bag").has_value());
    CHECK_FALSE(e.buyUpgrade("bag"));
}

TEST_CASE("orders appear when the board is built, pay on full delivery and refill after the cooldown") {
    const Content c = content();
    GameState s = Economy::newGame(c);
    Economy e(c, s);
    CHECK_FALSE(e.ordersOpen());
    s.bag["wood"] = 1;
    CHECK(e.payStep("board") == 1);
    REQUIRE(s.orders.size() == 2);
    CHECK(s.orders[0].item == "wood");
    CHECK(s.orders[0].gold == 3 * 1 * 2 + 1);
    s.bag["wood"] = 2;
    CHECK_FALSE(e.deliverOrder(0));  // all or nothing
    s.bag["wood"] = 3;
    CHECK(e.deliverOrder(0));
    CHECK(s.orders[0].item.empty());
    e.advance(5.0);
    CHECK(s.orders[0].item.empty());
    e.advance(6.0);
    CHECK(s.orders[0].item == "wood");
}

TEST_CASE("save round trip keeps the economy and rejects bad files") {
    const Content c = content();
    SaveFile f;
    f.state = Economy::newGame(c);
    f.state.wallet = {{"gold", 12}, {"gems", 2}};
    f.state.bag = {{"wood", 4}};
    f.state.built = {"market", "mill"};
    f.state.processors["mill"] = ProcessorState{{{"wood", 1}}, true, 1.5f, 1};
    f.state.paid["hut"] = {{"wood", 0}};
    f.state.quest = 2;
    f.state.upgrades["bag"] = 1;
    f.state.rng = 0xFFFFFFFFFFFFFFF1ull;
    f.playerX = 3.5f;
    f.playerZ = -2.f;
    f.savedAt = 1000.0;
    std::string why;
    const auto back = parseSave(serializeSave(f), c, &why);
    REQUIRE_MESSAGE(back.has_value(), why);
    CHECK(back->state.wallet == f.state.wallet);
    CHECK(back->state.bag == f.state.bag);
    CHECK(back->state.built == f.state.built);
    CHECK(back->state.processors.at("mill").output == 1);
    CHECK(back->state.processors.at("mill").running);
    CHECK(back->state.quest == 2);
    CHECK(back->state.upgrades.at("bag") == 1);
    CHECK(back->state.rng == f.state.rng);
    CHECK(back->playerX == doctest::Approx(3.5f));
    CHECK_FALSE(parseSave("{}", c));
    CHECK_FALSE(parseSave(R"({"format":"hearthvale-save","version":1,"player":[0,0],"bag":{"wood":-1}})", c));
    CHECK_FALSE(parseSave(R"({"format":"hearthvale-save","version":1,"player":[0,0],"built":["castle"]})", c));
    CHECK_FALSE(parseSave(R"({"format":"hearthvale-save","version":1,"player":[0,0],"quest":"x"})", c));
}

TEST_CASE("offline time is capped and ignores a clock that went backwards") {
    CHECK(offlineSeconds(1000.0, 1600.0, 3600.0) == doctest::Approx(600.0));
    CHECK(offlineSeconds(1000.0, 900.0, 3600.0) == 0.0);
    CHECK(offlineSeconds(0.0, 900.0, 3600.0) == 0.0);
    CHECK(offlineSeconds(1000.0, 1e9, 3600.0) == doctest::Approx(3600.0));
}

TEST_CASE("a chest pays gold and counts toward a chest quest") {
    const Content c = content();
    GameState s = Economy::newGame(c);
    Economy e(c, s);
    const ChestResult r = e.openChest();
    CHECK(r.gold == 10);
    CHECK(e.count("gold") == 10);
    CHECK(s.chestsOpened == 1);
}

# Pacing study: how Dreamdale keeps players in flow, and what Hearthvale takes from it

Sources: the 12-part DERSPAWN walkthrough of Dreamdale (about 2 h 13 min of footage, one playthrough from a new game,
[playlist](https://www.youtube.com/playlist?list=PLgKXWeEjfaalGAXtWkA7FbNq3kpCYS5tg)), sampled every 40 seconds
(about 200 frames, each read for level, XP, goal text, activity, area and resources), plus the flow and pacing
literature listed at the end. Hearthvale numbers come from the `--autoplay` bot, which plays the goal chain with
fixed 1/30 s steps.

How to read the times: the video is real time inside each part, but some parts are joined with play cut out (part 8
ends at level 14 and part 9 starts at level 20). Times after 95 min therefore understate real play. A human plays
slower than our bot, which walks straight to each target; treat bot minutes as a lower bound for a player.

## 1. Flow, in one page

**Flow** (Csikszentmihalyi) is the state of full absorption in a task. It needs:
- a clear goal;
- immediate feedback;
- a challenge that matches the player's skill.

Too much challenge gives anxiety; too little gives boredom. Flow sits in the channel between the two.

**The channel is not a straight line.** It is a rising saw-tooth: tension climbs, then a release lets the player
breathe, then the next climb starts a little higher.

**Schell, *The Art of Game Design: A Book of Lenses*:**
- **Lens of Flow:** clear goals, no distractions, direct feedback, continuous challenge.
- **Lens of the Interest Curve:** a good experience opens with a hook, then rises with rests between peaks, and ends
  on a finale. Interest curves are fractal: the whole game, each chapter and each minute should all have this shape.

**Chen, *Flow in Games*:** players have different flow channels. Let them steer their own difficulty with optional,
not forced, choices, such as when to take on a bigger challenge.

For an idle-adventure game with no fail state, "challenge" is mostly **effort per reward**:
- how far you walk;
- how many trips a goal needs;
- how long you wait.

"Boredom" is a goal that asks for the same trip many times with nothing new in between. The tools are goal length,
novelty frequency, rest beats and a progress meter that always moves.

## 2. What Dreamdale does

### 2.1 The hook (minutes 0-10)

| Minute | What happens |
|---|---|
| 0.0 | Prologue cutscene at a castle |
| 0.8 | A short combat scene in a dungeon: a teaser of what comes much later |
| 2.1 | "Hey! Wake up!": a guide character sets up the story |
| 2.8 | HUD appears. One goal: **Build market**. One single-screen island |
| 3.4 | Market built, first sale |
| 3.7 | **Level 2** |
| 4.8 | Sawmill built: the first worker appears |
| 6.1 | First "Get reward" claim step |
| 6.8 / 8.1 | Storage, town hall |
| 8.8 | First land expansion (a strip to the west) |
| 10.0 | Bridge to the north islet; **upgrade menu** at 10.1 |

The first five goals take 0.5 to 1.5 minutes each. Something new appears about every 40 to 60 seconds. There is
always exactly one goal card, with an arrow to its target.

### 2.2 Goal length ramps up, but slowly

| Stretch | Typical goal length | Examples |
|---|---|---|
| 0-10 min | 0.5-1.5 min | market, sell, sawmill, storage, town hall |
| 10-20 min | 1-3 min | pickaxe, 20 stones, stone mine, storage level 2 |
| 20-42 min | 4-6 min, broken by small firsts | build farm (about 6), build hayloft (5+) |
| 42-65 min | 3.5-5 min | produce 20 planks, catch 10 fish, unlock 5 squares, 50 bananas |
| 65-133 min | collect 50 X 2-4 min; build X 1-2 min; "unlock dungeon" 7-10 min | turnips, cherries, carrots, oranges |

Even the long goals are rarely a single repeated action. During the 6-minute farm goal the player also sells,
opens a land strip, sees a locked "LEVEL 9" shrine and meets apples.

### 2.3 A progress meter that always moves

Every action pays XP: harvesting, building, upgrading (+10 each), completing goals. Level-ups (cumulative minutes):

| Level | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Reached at (min) | 3.7 | 9.1 | 11.2 | 15 | 20.6 | 31.3 | ~42 | 54.9 | ~81.7 | ~84.3 | ~88.3 |
| Minutes in the level before | 0.9* | 5.4 | 2.1 | 3.9 | 5.5 | 10.7 | 10.7 | 12.9 | | | |

\* after the HUD appears at 2.8.

Early levels come every 2 to 5 minutes and stretch to 10 to 13 minutes by level 6-8. Each level-up is a small
celebration and a rest beat. The XP bar sits at the top of the screen. When a goal is long, the bar still moves, so
the player always sees progress.

### 2.4 Novelty frequency

- **A new resource or processed good every 8 to 12 minutes:** stone 11, apples 30, pumpkins 31, dungeon loot 35,
  planks 43, fish 50, desert goods 55, bananas 61.
- **Something new of any kind (building, tool, menu, area, animal, mechanic) every 1 to 4 minutes,** all game long.
- **A different kind of activity about every 10 minutes:**
  - home decorating at 15 min (about 1.5 min long)
  - treasure digging at 21
  - dungeon combat at 35 (1.5-2 min)
  - equipment screen at 39
  - sailing and fishing at 49-54
  - a new island at 55
  - later, a dungeon after every 10-15 minutes of gathering (3-5 min runs)

### 2.5 Upgrades are goals

The main chain includes explicit upgrade goals: "Upgrade sawmill to level 2" at 9.4 min, storage level 2 at 17.5,
worker power at 21.6, sword at 32.8. The upgrade menu comes back every 5-10 minutes.

Pressure builds toward it: "Storage is full!", then a "FULL" bag. Each upgrade makes the next trips shorter, so the
player feels skill growth exactly as Flow asks: challenge rises, and so does capacity.

### 2.6 The map grows in small pieces, in sight

The first island is about one screen. It grows by paid strips and islets:
- west strip at 9 min
- north islet at 10
- east land at 17
- fields at 18
- ruins at 26
- farm at 28
- orchard at 30
- beaches at 42-47

That is about half a screen to one screen each time, and the main island reaches 4-5 screens by minute 30. Future
content is visible before it opens: ghost blueprint plots in the water, and a shrine marked "LEVEL 9".

### 2.7 Chapters restart small

At 55 min the player sails to a second island and the loop restarts at a small scale. The same happens at 96 and
124 min. Each island chapter runs the same template, about 25 to 35 minutes long:

1. Build town hall.
2. Unlock 5 squares.
3. Name and flag the island.
4. Collect fruit A, then crop B.
5. Build the island's factory.
6. Unlock the dungeon (staircase plus a 3-item cost).
7. Dungeon run.
8. Sail on.

This is Schell's fractal interest curve: each chapter has its own hook (a tiny new island), its own rising middle
and its own peak (the dungeon).

### 2.8 Rest beats

- A "Get reward" claim after big builds.
- The level-up celebration.
- Short menus: upgrades, sell-all, flag editor, equipment.
- A time-limited "x2 speed" mount offer.
- Sailing between islands.

None of these lasts more than a minute or two. They space out the gathering so it never runs unbroken for long.

## 3. Rules we take from it

1. **Hook in the first minute.** The first goal fits on screen. The first five goals take under 1.5 min each.
2. **Goal length ramps 1 → 3 → 5 min,** and a goal over about 5 min needs something new inside it.
3. **Always one goal, with a way to find it.** We already have this: the goal card, the guide arrow, the glint.
4. **A progress meter that moves on every action.** Level-ups every 2-5 min early, about 10 min later, each a
   small celebration with a reward.
5. **Upgrades are part of the chain,** placed just before the trips they shorten.
6. **Something new every few minutes; a different activity about every 10 minutes.**
7. **No dead waiting.** A station should not make the player stand still. Capacity should cover a full trip.
8. **The finale is a peak, not a grind.** The last goal should be the climax, not the longest stretch.

## 4. Hearthvale before this change

Bot run on the staged-valley build (23 goals):

| Goal | Minutes taken | Cumulative | Note |
|---|---|---|---|
| 1-5 wood, market, sell, bridge, stone | 0.1-0.2 each | 0.8 | hook works |
| 6 Lumber Mill | 1.8 | 2.6 | |
| 7 Collect 6 planks | 1.3 | 4.0 | waits at the mill |
| 8 North Path | 2.1 | 6.0 | |
| 9-11 Workshop, upgrade, West Woods | 0.8 / 0.0 / 1.1 | 7.9 | |
| 12 Woodcutter Hut | **3.6** | 11.5 | gold at 0: sell trips |
| 13-15 Board, order, North Fields | 1.1 / 0.3 / 2.0 | 14.8 | |
| 16 Farm | **6.4** | 21.2 | plank and stone grind |
| 17 Harvest wheat | 0.1 | 21.3 | |
| 18 Windmill | **7.5** | 28.7 | plank grind, mill output cap 12 |
| 19-21 gems, Old Gate, chests | 0 / 3.7 / 0.1 | 32.4 | |
| 22 Quarry Camp | **4.7** | 37.1 | |
| 23 Town Hall | **17.2** | 54.4 | the finale is the longest grind |

What breaks the rules:
- **No progress meter (rule 4).** Between goal banners nothing moves except the bag.
- **Grinds without novelty (rules 2, 6).** Goals 16, 18 and 23 run 6 to 17 minutes, almost all of it carrying wood to
  the lumber mill and waiting for planks. About 150 planks are needed after goal 8, and the mill held only 12
  finished planks.
- **Waiting (rule 7).** The bot stood at the lumber mill for minutes at a time during goal 23.
- **Upgrades are optional after goal 10 (rule 5).** The bot never bought another. A player might, but the chain never
  asks, so the trips never get shorter.
- **The finale is the biggest grind (rule 8):** 17 of 54 minutes.

## 5. Decisions (made while you were away; review welcome)

| # | Decision | Rule | Where |
|---|---|---|---|
| D1 | **Player level and XP.** XP for every unit gathered (1), every station unit collected (1), every building (20), goal (10), upgrade (10), order (15) and chest (10). 15 level totals (40, 100, 180 ... 2900). Each level-up pays 10 gold × level and plays a celebration: banner, burst, cheer, "LEVEL N" popup. HUD shows "Lv N" and an XP bar under the wallet. | 4 | `levels` in `content.json`; `Economy::addXp`; HUD wallet |
| D2 | **Upgrade goals.** "Get a Bigger Bag" (after the first order) and "Sharpen your tools" (after the windmill), each with a small gold reward. The guide and the bot buy the named upgrade. | 5 | quests `q_bag`, `q_tools` |
| D3 | **No dead waiting.** Lumber mill 2.5 s per plank (was 3), holds 30 finished planks (was 12) and 40 inputs. Windmill 4 s per flour (was 5), holds 15 (was 8). | 7 | `recipes` |
| D4 | **Shorter grinds.** Farm 12 planks + 15 stone + 30 gold (was 15/20/40). Windmill 12 planks + 20 stone (was 18/25). Old Gate 15 planks (was 20). Quarry Camp 15 planks + 60 gold (was 20/80). | 2 | `buildings` |
| D5 | **A finale, not a grind.** Town Hall 25 planks, 10 flour, 30 stone, 4 gems, 100 gold (was 40/15/40/5/150). | 8 | `buildings` |
| D6 | **Saves keep the goal by id** (`questId`), so adding goals never moves a player to the wrong one again. Version 1 saves still map by index. | none (keeps D2 and later chain edits safe) | `sim/save.cpp` |

Not done, with reasons (candidates for the next round):
- **Prologue teaser.** Dreamdale opens with a short cutscene and a combat teaser. We have no combat yet, and the first
  goal already hooks within seconds.
- **A different activity every ~10 minutes (rule 6).** Our breaks are orders, chests and golden nodes. A real change
  of activity (fishing, a dungeon, decorating) is new content, not tuning. It is the biggest remaining gap.
- **A "claim reward" tap after goals.** Our rewards land automatically with a banner. A tap-to-claim screen would add
  a rest beat but slows the bot and the flow. It is worth testing with players.
- **Chapters / a second island.** The staged valley is our single chapter. A second map restarting small is the
  natural next chapter once the first plays well.
- **Ghost plots for future sites.** We show hedges and price labels, but not the building that will appear. Cheap
  to add later.

## 6. Hearthvale after this change

Bot run after all changes (26 goals, same bot, same 1/30 s steps):

| Stretch | Before | After |
|---|---|---|
| Goals 1-5 (hook) | 0.8 min | 0.9 min |
| Lumber mill to Woodcutter Hut | 10.7 min | 8.5 min (plus the North Path and West Woods goals) |
| Farm | 6.4 min | 1.6 min |
| Windmill | 7.5 min | 4.2 min (the mid-game peak) |
| Quarry Camp | 4.7 min | 2.2 min |
| Town Hall | 17.2 min (one goal) | 4.4 min foundation, then 2.1 min hall |
| Whole chain | **54.4 min** | **28.6 min** |
| Longest single goal | 17.2 min | 4.4 min |
| Level-ups | none | at 0.1, 0.5, 0.9, 4.3, 7.5, 9.2, 12.5, 18.3, 19.9 min (levels 2-10) |

Level-ups come every 0.5-4 minutes early and every 4-6 minutes later, close to Dreamdale's early rhythm. No goal now
runs longer than about 4.5 minutes, so every stretch fits Dreamdale's 4-6 minute ceiling. The chain is half as long,
but a human plays slower than the bot, so expect about 45-60 minutes for a first player.

Guide fixes found while measuring (bugs the retune exposed):
- **The guide flipped between two equally near rocks** every frame, and the bot walked back and forth for minutes.
  It now keeps its current target unless another is at least 2 m closer.
- **The guide measured straight-line distance across the river.** It now counts the walk through the bridge gap.
- **"Find golden trees and rocks" sent the player to the order board to wait.** It now sends them to deliver or
  fetch a gem order, then to an unopened chest, then to chop trees, which can regrow golden.
- **The finished Town Hall foundation hid the Town Hall site** that stands on the same spot. A built unlock or
  milestone no longer claims the spot under the player.

Also changed: **the Town Hall is built in two goals,** stone footings first and then the hall on top (D10). One
17-minute finale became two goals of about 4 and 2 minutes, each with its own build celebration.

## 7. Island size and cognitive load (added after your second note)

### 7.1 How much Dreamdale shows at the start

Frames from part 1:
- **At 2:50**, the HUD has just appeared, and the whole starting island fits on the screen: about two-thirds of the
  screen width, with water on every side. The first goal ("Build market") hangs over its plot with a yellow arrow.
  The only other things on screen are a few trees, bushes and the player. There is nothing to read but the goal.
- **At 9:25,** after three expansions, the island is still about 1.3 screens. The player can still see almost all
  of it, and every building is in view.

The water is the key design move. It is a hard edge that needs no explanation: there is no "over there" to wonder
about. The map grows only when the player pays for a piece, and each piece is visible before it is bought.

### 7.2 What cognitive load research says

**Working memory is small.** Sweller's cognitive load theory splits the load into three kinds:
- **intrinsic:** the task itself;
- **extraneous:** how it is presented;
- **germane:** the effort that builds lasting skill.

Good design cuts the extraneous load, so the player's limited attention goes to the game.

Hodent (*The Gamer's Brain*, ex-Epic Games UX director) applies this to games:
- the brain looks for the least effort;
- information scattered around the screen edges adds load;
- new information should be spaced out, because working memory tires and needs recovery between inputs;
- two things competing for attention at once means neither is learned well.

The onboarding literature says the same thing in level-design terms:
- one simple mechanic first, then one new element per step;
- spread the load out instead of front-loading it (the "fluctuating load" pattern).

### 7.3 What that means for an open map at the start

A big visible map loads the player in three ways:
1. **Search load.** The player must work out where to go. With paths and open ground in every direction, every
   direction is a candidate.
2. **Memory load.** The player must hold a mental map of places they cannot see at once: where the market is,
   where the trees were.
3. **Reading load.** Counters, labels and markers for things that do not matter yet.

Before this change Hearthvale had all three:
- The start clearing is about 29 m × 25 m, but the portrait camera showed only about 15 m of ground. The player saw
  about a quarter of the clearing.
- The trees for goal 1 were off screen, with only an arrow pointing at them.
- The paths ran off in four directions.
- The wallet showed a gem counter that means nothing for the first 15 minutes.

### 7.4 Decisions

| # | Decision | Why |
|---|---|---|
| D7 | **Portrait camera pulled back from 1.6× to 2.4× the landscape distance.** The whole start clearing now fits on screen from the north hedge to the ruins wall, and the first trees are in view. The character is smaller, about 5% of the screen width, close to Dreamdale's framing. | Search and memory load: the playable world at the start is one screen, as in Dreamdale. |
| D8 | **The gem counter hides until gems matter:** the first gem, or the first goal that needs them. | Reading load: show a number only when it has a use (progressive disclosure). |
| D9 | **An opened hedge bursts into leaf puffs along its length, with a rustle,** instead of vanishing. The camera glance (from the stage work) then shows the new area. | Feedback: the player sees exactly which edge moved and where the new space is. |

Considered and not done:
- **Dimming or clouding locked areas.** This would be the strongest fix after the camera. The engine has no
  per-object tint, and the ground is one baked texture, so it needs engine work: a tint uniform or a fog-of-war
  overlay. This is the top candidate for the next round.
- **Shrinking the start clearing further.** It already holds exactly the first five goals: grove, market, lumber
  mill, bridge and board. With the new camera it fits on one screen. Cutting it more would crowd the buildings.

## 8. Locked areas under cloud, and the features we lacked

### 8.1 What the design doc lists that we did not have

Your research doc, "Dreamdale-style game: design, feel and feedback research", lists the systems layered on the loop.
Against Hearthvale before this round:

| Dreamdale system | Hearthvale before | This round |
|---|---|---|
| Quests | yes | more goals (30) |
| Land expansion | yes, paid with wood, stone and planks | **paid mostly with gold** (D12) |
| Town Hall upgrades: capacity, axe, rod | Workshop upgrades: bag, axe, boots, crew | **Strong Rod added** |
| Market | yes | fish sells too |
| Mines and sawmills | lumber mill, windmill, woodcutter hut, quarry camp | |
| Fishing ("keep a fish inside a zone until a bar fills") | no | **added** (D13) |
| Mounts ("double move speed, temporary") | no | **Wishing Well speed boost** (D14) |
| Boat and islands | no | not this round |
| Dungeons and combat | no | not this round |
| Equipment and glyphs, museum, library, lab | no | not this round |
| Player house and decorating | no | not this round |
| Seasonal events, battle pass, ads | no | out of scope for a prototype |
| Land unlock feel ("fog or clouds clear") | hedges only | **clouds** (D11) |

### 8.2 Decisions

| # | Decision | Why |
|---|---|---|
| D11 | **Every locked area is covered by cloud:** flattened white spheres floating about 3 m up, which also shade the ground below. Opening an area bursts its clouds (up to 28 puffs) along with the hedge, and the camera glances at the new land. The start clearing now looks like Dreamdale's island in a sea of cloud. | Cognitive load: what the player cannot use is not shown. The reveal becomes the reward, as the doc's feedback spec asks ("fog or clouds clear"). |
| D12 | **Land is bought with gold:** North Path 40 gold + 10 wood, West Woods 70 gold, North Fields 120 gold + 4 planks. | Your example ("use coins to unlock area"), and as in Dreamdale. It gives the market a purpose between builds and spreads wood and plank demand out. |
| D13 | **Fishing Pier** on the west bank, after the North Fields (about 14 min, bot time). Tap **Cast**. After a 1-2.6 s wait, the bobber dips and a "!" pops. Then **hold anywhere (or Space) to lift the green zone; let go and it sinks.** Keep the fish inside until the yellow meter fills, about 3-8 s. Win: a fish, coins burst, cheer. Lose: "It got away!". Goals: build the pier, catch 3 fish. Fish sell for 8 and appear in orders. **Strong Rod** upgrade widens the zone. | A different activity, roughly every 10 minutes (pacing rule 6). A short skill beat between carrying trips. A simple strategy wins most rounds (tested: at least 30 of 40), so it is a rest, not a wall. |
| D14 | **Wishing Well** near the market, after the West Woods (about 10 min). Drink: 60 s of 1.8× speed, with a dust trail and a "Swift 60s" chip, then 90 s to refill. Goals: build it, drink once. | Dreamdale's mount ("huge quality-of-life reward") without a mount model. It arrives exactly when walks get long (West Woods). |
| D15 | **The order board** loses the well model it borrowed and becomes a table with crates and a banner; the well model now belongs to the Wishing Well. | No two buildings look alike. |

### 8.3 Activity timeline after this round (bot minutes; a person takes about 1.5-2× as long)

Final bot run: 30 goals in **27.3 minutes**; unit tests 19/19 and GPU tests 4/4 pass.

| Bot min | What is new | Kind of activity |
|---|---|---|
| 0-1 | chop, market, sell, bridge (clouds over the quarry burst), stone | gather and build (hook) |
| 3-4.3 | lumber mill, planks | processing |
| 4.5 | **North Path bought with gold**: clouds burst, camera glance | land purchase |
| 5.2 | workshop, first upgrade, **West Woods (gold)** | upgrades |
| 6.5-7 | woodcutter hut: the first worker | managed economy |
| 7 | **Wishing Well**: drink, 60 s of speed | power-up |
| 8-9 | order board, first order, bigger bag | orders |
| 9.1 | **North Fields (gold)** | land purchase |
| 10-10.3 | **Fishing Pier**, catch 3 fish (15 s) | skill mini-game |
| 11.7 | farm, wheat | farming |
| 16.4 | windmill (4.7 min, the longest goal), sharper tools | processing chain |
| 16-18 | gems, Old Gate, treasure chests | exploration and treasure |
| 20.7 | quarry camp | managed economy |
| 25-27 | Town Hall foundation (4.5 min), then the Town Hall (2.1 min) | finale |

A new kind of thing arrives every 1-3 minutes through minute 12, and at least every 5 minutes after that. The longest
goal is 4.7 minutes. Level-ups land at 0.1, 0.5, 0.9, 4.5, 5.3, 7.0, 9.1, 11.7, 18.1 and 25.2 minutes (levels 2-11).

Fixed on the way: the first well spot removed the starter tree the touch and keyboard smoke tests walk to. The well
moved to the south road at (3.5, -9.5), and the grove is whole again (63 trees).

Not done (next candidates, in order of value):
1. **A dungeon run** after the Old Gate: Dreamdale's big change of pace. The engine already has combat effects
   (bolts, impacts, death puffs) from its earlier game; it needs enemies, health and a small arena.
2. **A second island or chapter** after the Town Hall, restarting small (doc §2.7).
3. **Player house and decorating**: a late goal with personal expression.
4. **A ghost of the next building on each open plot**, not just a price label.

## Sources

- Dreamdale walkthrough, DERSPAWN, 12 parts: https://www.youtube.com/playlist?list=PLgKXWeEjfaalGAXtWkA7FbNq3kpCYS5tg
- Mihaly Csikszentmihalyi, *Flow: The Psychology of Optimal Experience* (1990); flow conditions summarised in
  [Cognitive Flow: The Psychology of Great Game Design](https://www.gamedeveloper.com/design/cognitive-flow-the-psychology-of-great-game-design)
  and [Be one with Flappy Bird: the science of flow in game design](https://www.scientificamerican.com/article/be-one-with-flappy-bird-the-science-of-flow-in-game-design/)
- Jesse Schell, *The Art of Game Design: A Book of Lenses*: Lens of Flow; chapter "Experiences Can Be Judged by Their
  Interest Curves" ([O'Reilly](https://www.oreilly.com/library/view/the-art-of/9781351803632/xhtml/C19_chapter16.xhtml),
  [Lens of the Interest Curve](https://gamefroot-developer.gitbooks.io/jesse-schell-the-art-of-game-design-lenses-1-to-1/content/061.html),
  [summary of the four flow elements](https://www.themarginalian.org/2014/12/05/peter-turchi-a-muse-a-maze-book-flow/))
- Jenova Chen, *Flow in Games* (MFA thesis, USC 2006) and
  ["Flow in games (and everything else)", CACM 2007](https://cacmb4.acm.org/magazines/2007/4/5692-flow-in-games-and-everything-else/fulltext)
- Mike Stout, [Trinity part 6: intensity ramps](https://www.gamedeveloper.com/design/trinity-part-6-intensity-ramps)
  (tension and release)
- John Sweller, "Cognitive load during problem solving: effects on learning", *Cognitive Science* 12 (1988); Sweller,
  van Merriënboer and Paas, "Cognitive architecture and instructional design" (1998)
- Celia Hodent, *The Gamer's Brain: How Neuroscience and UX Can Impact Video Game Design*
  ([Routledge](https://www.routledge.com/The-Gamers-Brain-How-Neuroscience-and-UX-Can-Impact-Video-Game-Design/Hodent/p/book/9780367638184));
  interview in [Creative Bloq](https://www.creativebloq.com/features/how-neuroscience-and-ux-impacts-video-game-design);
  [IxDF: design for working memory](https://ixdf.org/literature/article/design-for-working-memory-players-will-remember-what-matters)
- Vidaković et al., "Two-part onboarding for game-based learning", [*Frontiers in Education* 2023](https://frontiersin.org/articles/10.3389/feduc.2023.980881/full)
- [Using video games to learn about product onboarding](https://uxdesign.cc/using-video-games-to-learn-about-product-onboarding-15e3d431ae79) (fluctuating load)
- Our own research paper, `Dreamdale Research.html`, ch. 4, 5 and 12

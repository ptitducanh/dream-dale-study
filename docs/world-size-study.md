# World size study: why players get lost, and how to open the map gradually

## 1. What Dreamdale and its genre do

Dreamdale belongs to the **arcade idle** genre (Farm Land, Craft Island, Harvest It, My Perfect Hotel, Idle Lumber):
one-finger joystick, a slightly tilted top-down camera, gather → sell → build. Their maps share one rule: **the
walkable area starts small and the player pays to make it bigger.**

| Game | How the map grows |
|---|---|
| Dreamdale | One island, opened step by step. The player *pays gathered goods at a marked plot* to extend the land (Naavik: players "physically expand the traversable area they walk on"). Signposts in the world show what can be opened next. Later islands come by ship and map purchase, each a small local rebuild. |
| Farm Land | Open world split into **zone tiles**. Each zone costs more than the last but earns more (Homa). |
| Craft Island | Open world of zones, island discovery and extension (Homa). |
| Harvest It | Level based: a small territory, reset when you move to the next level. |
| My Perfect Hotel | Starts with one small building; floors are added as you progress. |

Common pattern from these games and our own research paper (ch. 4, 12, 13):

1. **The first space fits on about one or two screens.** The first goal, its resource and its sink are all on screen.
   Homa: gameplay "should be well understood within a few seconds".
2. **Locked land is visible but blocked, with a price tag on it.** The player sees where the map will grow (the
   "signpost"), so the edge is a promise, not a wall.
3. **Each unlock adds one new thing** (one resource, one building type, one constraint), then links its output back
   to the hub (research ch. 13: "introducing one new constraint, then connecting its outputs to older regions").
4. **Grow by small steps.** Each new area is about as big as the one before or a little bigger, and costs more.
5. **The early walk is short.** Dreamdale sends the player across the island a few times on purpose to teach the
   layout, but only after the island is small enough to learn.
6. **The hub stays the centre.** New areas are spokes; the market/stations remain a short walk back.

## 2. What Hearthvale does now

Numbers from `tools/gen_world.py`, the camera and the player speed (4.5 m/s):

| | Value |
|---|---|
| Walkable area | 74 × 74 m (`BORDER = 37`) |
| Open at the start (west of the river, north of the ruins wall) | about 52 × 53 m ≈ 2,750 m² |
| Phone view (portrait, camera pulled back 1.6×) | about 13–19 m wide × 29 m deep |
| Open area in phone screens | about 7–8 screens |
| Trees at start | 6 in the starter grove + 70 spread over the whole west forest (x −35…−13) |
| Only hard gates | the river (bridge, quest 4) and the ruins wall (gate, quest 17) |

So on the first minute the player stands in a plaza that fills about one eighth of the area they are free to walk.
North (farm, windmill and castle sites, z up to 37) and the whole west forest are open but empty of goals. Nothing
on the ground says "this is the edge for now", so leaving the starter grove means walking into space with no
target. The guide arrow helps, but the research paper (ch. 5) asks for the next goal to stay *in view*, and here
it often isn't.

## 3. Proposal: an expanding valley

Keep the 74 m valley, but open it in rings tied to the quest chain. Close each locked area with something visible
and in the art style (bramble hedge, fallen logs, fence with a sign), which becomes a **paid plot** — a new
`unlock` building type that costs goods and removes its blockers, as the gate and bridge already do.

As built (`HEDGES`, `REGIONS` and `SITES` in `tools/gen_world.py`):

| Stage | Area open | Opens with (goal) | Size | What it adds |
|---|---|---|---|---|
| 0. Clearing | plaza, 9 trees, market, board, lumber mill | start | ≈ 29 × 25 m (about 2 phone screens) | wood, market, selling |
| 1. Quarry | east bank near the bridge | River Bridge (goal 4) | ≈ 18 × 38 m | stone (24 rocks) |
| 2. North Path | workshop and hut grounds | North Path plot, 25 wood + 10 stone (goal 8) | ≈ 29 × 11 m | upgrades |
| 3. West Woods | deep forest | West Woods plot, 6 planks + 20 gold (goal 11) | ≈ 23 × 36 m | 33 trees, the woodcutter |
| 4. North Fields | farm, windmill, Town Hall hill, north quarry | North Fields plot, 10 planks + 15 stone (goal 15) | rest of the north | wheat, flour |
| 5. Ruins | south of the wall, south quarry | Old Gate (goal 20) | ≈ 52 × 21 m | chests, old stone |

Old saves (version 1) still load: their goal moves onto the longer chain and plots before it count as opened.

Rules to keep while tuning:

- **Stage 0 fits in about 1½ phone screens**: market within 6–10 m of the starter grove (2 s walk). It is already
  about 7 m; the problem is only what lies around it.
- **The current goal's target is on screen or one short walk off it.** Every new site sits near the edge of what is
  open, right behind its blocker, so the player sees it before they can reach it.
- **Each new stage ≤ 1.5× the previous one**, and the far edge of any stage ≤ 25 m (≈ 6 s) from the market.
- **The next locked plot shows its price** (floating cost bubble like a building site), so it reads as a goal, not
  a wall.
- **Fewer, closer trees early.** Move about 20 of the 70 forest trees into stage 1 near the mill; the rest open later.
- **Camera pull-back on unlock**: a short pan to the newly opened area, then back to the player, as a reward and
  a map lesson.

## 4. How to check it

Play the first 10 minutes on a phone (or `--window=1080x1920 --dp=2.625`) and record: time to first sale, how
often the player walks more than 5 s without the goal target on screen, and how far they get from the plaza. The
autoplay bot gives a baseline for walking distance per quest before and after.

## Sources

- Naavik, *Evolution of hybridcasual* (Dreamdale section): https://naavik.co/deep-dives/evolution-of-hybridcasual-deepdive/
- Homa Games, *Arcade Idle: a new hybridcasual genre*: https://www.homagames.com/blog/arcade-idle-a-new-hybridcasual-genre-enters-the-game
- Mind Studios, *How to make an arcade idle game*: https://mindstudiosgames.com/post/how-to-make-arcade-idle-game/
- Level Winner, Dreamdale guide (unlock cheapest areas first; quests send you across the island to learn it): https://www.levelwinner.com/?p=69322
- Supersonic on drop-off when players don't understand the objective: https://supersonic.com/?p=81673
- `Dreamdale Research.html`, chapters 4, 5, 12, 13 (this repo)

Not found in public sources: Dreamdale's exact island size in metres or its fog rules. The size targets above come
from our camera and walk speed, not from measured Dreamdale numbers.

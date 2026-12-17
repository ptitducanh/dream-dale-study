"""Hearthvale world generator: one layout -> terrain mesh + colour map, water strip, the scene file and the
building visuals the game spawns when a site is built.

Run from the repo root:  py -3 -I -X utf8 tools/gen_world.py   (BM_ENGINE_DIR overrides ../bm-engine)
Writes (all derived, never edit by hand):
  assets/models/terrain/terrain.gltf|.bin|.png   visual ground (hills fence the play area)
  assets/models/terrain/water.gltf|.bin          blended river surface
  assets/scenes/world.json                        everything static: nature, ruins, walls, colliders, site anchors
  assets/data/visuals.json                        per building: zone radius, scaffold and built parts (scene objects,
                                                  positions relative to the site anchor)

Engine space: metres, +Y up, +Z away from the camera (screen up), +X right. The game walks on a flat box at y = 0;
the terrain mesh is visual only (play area flat, hills outside the border walls).
"""

import json
import math
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gltfio  # noqa: E402
import forest_tex  # noqa: E402
import pngio  # noqa: E402
from noisegen import Rand, fbm, fbm01, smoothstep  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")
ENGINE_DIR = os.environ.get("BM_ENGINE_DIR") or os.path.join(ROOT, "..", "bm-engine")
ENGINE_KAYKIT = os.path.join(ENGINE_DIR, "assets", "models", "kaykit")
SEED = 20261216

# ------------------------------------------------------------------ layout ----
EXTENT = 110.0          # terrain width and depth (centred)
GRID = 110              # quads per side (1 m)
BORDER = 37.0           # walkable half size; walls sit here, hills rise beyond
RIVER_X0, RIVER_X1 = 15.0, 19.0
RIVER_DEPTH = 0.8
BRIDGE_Z = 2.0
WALL_Z = -16.0          # ruins wall (south of the village, west of the river)

# The valley opens in stages: the player starts in a small clearing (river to the east, ruins wall to the south,
# hedges west and north) and pays at a plot in a hedge to open the next area, the way the bridge and gate work.
WEST_X = -14.0          # west hedge: clearing | west woods          (opens with west_woods)
NORTH_Z = 9.0           # north hedge: clearing | north path         (opens with north_path)
FIELDS_Z = 20.0         # fields hedge, full width                   (opens with fields)
EAST_N_Z = 16.0         # quarry bank, north hedge                   (opens with fields)
EAST_S_Z = -22.0        # quarry bank, south hedge                   (opens with gate)
HEDGES = {              # hedge id -> line (x0, z0, x1, z1)
    "north": (WEST_X + 0.6, NORTH_Z, RIVER_X0 - 0.6, NORTH_Z),
    "west": (WEST_X, WALL_Z + 0.6, WEST_X, FIELDS_Z - 0.6),
    "fields": (-BORDER, FIELDS_Z, RIVER_X0 - 0.6, FIELDS_Z),
    "east_n": (RIVER_X1 + 0.6, EAST_N_Z, BORDER, EAST_N_Z),
    "east_s": (RIVER_X1 + 0.6, EAST_S_Z, BORDER, EAST_S_Z),
}
# Locked areas: until its building is built, the game keeps the guide off the nodes and chests inside the rect.
REGIONS = [
    ("bridge", (RIVER_X1, EAST_S_Z, BORDER, EAST_N_Z)),
    ("north_path", (WEST_X, NORTH_Z, RIVER_X0, FIELDS_Z)),
    ("west_woods", (-BORDER, WALL_Z, WEST_X, FIELDS_Z)),
    ("fields", (-BORDER, FIELDS_Z, RIVER_X0, BORDER)),
    ("fields", (RIVER_X1, EAST_N_Z, BORDER, BORDER)),
    ("gate", (-BORDER, -BORDER, RIVER_X0, WALL_Z)),
    ("gate", (RIVER_X1, -BORDER, BORDER, EAST_S_Z)),
]

SITES = {               # building id -> anchor (x, z)
    "market": (-6.0, 4.0),
    "bridge": (13.2, BRIDGE_Z),
    "lumbermill": (7.0, 6.5),
    "workshop": (0.0, 11.0),
    "hut": (-11.5, 12.5),
    "board": (4.5, -3.5),
    "well": (3.5, -9.5),                    # Wishing Well: speed boost, on the south road
    "pier": (12.6, -4.5),                   # Fishing Pier: on the west bank, reaching into the river
    "farm": (-9.0, 23.0),
    "mill": (7.0, 22.0),
    "gate": (0.0, WALL_Z + 2.2),
    "mine": (26.0, -6.0),
    "castle": (0.0, 30.0),
    "hall_base": (0.0, 30.0),               # the Town Hall's first stage, same spot
    "north_path": (0.0, NORTH_Z - 2.0),     # plots: just inside the hedge they open
    "west_woods": (WEST_X + 2.0, 7.0),
    "fields": (0.0, FIELDS_Z - 2.0),
}
PLAYER_START = (0.0, -2.0)

# Dirt paths (polylines) from the plaza to every site.
PATHS = [
    [(0, 0), (-6, 3)], [(0, 0), (7, 5)], [(0, 0), (0, 10)], [(0, 0), (4.5, -3)],
    [(0, 0), (8, 1.5), (13, BRIDGE_Z), (21, BRIDGE_Z), (26, -5)],
    [(0, 10), (-11, 12)], [(0, 10), (0, 20), (-8, 22)], [(0, 20), (7, 21)], [(0, 20), (0, 29)],
    [(0, 0), (0, WALL_Z - 4)], [(-6, 3), (WEST_X + 2, 7), (WEST_X - 6, 8)],
    [(0, -9), (3.5, -9.5)], [(4.5, -3), (12, -4.5)],
]


def kay(path):
    return "models/kaykit/" + path


def forest(model, name=""):
    """BotW-recoloured forest pack (tools/forest_tex.py); about 60% of named props use the deeper green atlas, so
    crowns read darker than the sunlit grass."""
    dark = name and zlib.crc32(name.encode()) % 10 < 6
    return "models/kaykit_botw/%s/%s.gltf" % ("forest_dark" if dark else "forest", model)


def load_bounds():
    with open(os.path.join(ENGINE_KAYKIT, "bounds.json"), encoding="utf-8") as f:
        b = json.load(f)
    b["mine.glb"] = glb_bounds(os.path.join(ASSETS, "models", "kaykit", "mine.glb"))
    return b


def glb_bounds(path):
    """Union of POSITION accessor min/max in a .glb (node transforms ignored: KayKit props have none that matter)."""
    with open(path, "rb") as f:
        data = f.read()
    n = struct.unpack("<I", data[12:16])[0]
    doc = json.loads(data[20:20 + n])
    lo, hi = [1e9] * 3, [-1e9] * 3
    for mesh in doc["meshes"]:
        for prim in mesh["primitives"]:
            acc = doc["accessors"][prim["attributes"]["POSITION"]]
            lo = [min(a, b) for a, b in zip(lo, acc["min"])]
            hi = [max(a, b) for a, b in zip(hi, acc["max"])]
    return {"min": lo, "max": hi}


BOUNDS = None


def box_collider(model_key, shrink=0.85, layer=None):
    """Box Collider params (model units; the owner's scale multiplies them) from the model's bounds."""
    b = BOUNDS[model_key]
    lo, hi = b["min"], b["max"]
    size = [max(0.1, (hi[i] - lo[i]) * shrink) for i in range(3)]
    size[1] = hi[1] - max(lo[1], 0.0)
    off = [(hi[0] + lo[0]) / 2, max(lo[1], 0.0) + size[1] / 2, (hi[2] + lo[2]) / 2]
    c = {"shape": "box", "size": [round(v, 3) for v in size], "offset": [round(v, 3) for v in off]}
    if layer is not None:
        c["layer"] = layer
    return c


def obj(name, pos, model=None, scale=1.0, yaw=0.0, collider=None, shadows=True, **components):
    o = {"name": name, "position": [round(pos[0], 3), round(pos[1], 3), round(pos[2], 3)]}
    if yaw:
        o["rotation"] = [0, round(yaw, 1), 0]
    if scale != 1.0:
        s = scale if isinstance(scale, list) else [scale] * 3
        o["scale"] = [round(v, 3) for v in s]
    comps = {}
    if model:
        mr = {"model": model}
        if not shadows:
            mr["castShadows"] = False
        comps["MeshRenderer"] = mr
    if collider:
        comps["Collider"] = collider
    comps.update(components)
    o["components"] = comps
    return o


# ------------------------------------------------------------------ terrain ----
def river_depth(x):
    if x <= RIVER_X0 - 0.6 or x >= RIVER_X1 + 0.6:
        return 0.0
    edge = min(x - (RIVER_X0 - 0.6), (RIVER_X1 + 0.6) - x)
    return RIVER_DEPTH * smoothstep(0.0, 1.4, edge)


def border_dist(x, z):
    return max(abs(x), abs(z))


def height(x, z):
    d = border_dist(x, z)
    h = 0.0
    if d > BORDER - 1.0:
        t = d - (BORDER - 1.0)
        h = t * 0.9 + fbm(x * 0.06, z * 0.06, 4, SEED) * min(t, 6.0) * 0.6
        h = max(h, 0.0) + max(0.0, t - 8.0) * 0.6
    h -= river_depth(x) * (1.0 - smoothstep(BORDER - 3, BORDER + 2, abs(z)))
    return h


def dist_segment(px, pz, a, b):
    ax, az = a
    bx, bz = b
    dx, dz = bx - ax, bz - az
    L = dx * dx + dz * dz
    t = 0.0 if L == 0 else max(0.0, min(1.0, ((px - ax) * dx + (pz - az) * dz) / L))
    cx, cz = ax + t * dx, az + t * dz
    return math.hypot(px - cx, pz - cz)


def hedge_dist(x, z):
    return min(dist_segment(x, z, (x0, z0), (x1, z1)) for x0, z0, x1, z1 in HEDGES.values())


def path_dist(x, z):
    best = 1e9
    for line in PATHS:
        for a, b in zip(line, line[1:]):
            best = min(best, dist_segment(x, z, a, b))
    return best


# BotW stylized look: the legend-of-zelda-study final_forest values (notes/look-spec.md), unchanged except fogStart
# 25 (light haze only past ~25 m for the close top-down camera). Needs bm-engine main at or after the botw-look merge
# (soft tonemap, bloom); the earlier ACES-based look on main wanted exposure 0.5 / contrast 1.2 instead.
LOOK = {
    "mode": "stylized", "sunWrap": 0.25, "toonThreshold": 0.05, "toonSoftness": 0.2, "sunForm": 0.5,
    "shadowTint": [0.5, 0.62, 0.8], "skyAmbient": [0.5, 0.6, 0.72], "groundAmbient": [0.28, 0.32, 0.18],
    "rimColor": [1.0, 1.0, 0.9], "rimPower": 4.0, "rimStrength": 0.25, "foliageTranslucency": 0.25,
    "fogColor": [0.45, 0.68, 0.8], "fogSunColor": [1.0, 0.92, 0.72], "fogDesaturate": 0.15,
    "fogDensity": 0.004, "fogStart": 25, "fogHeightFalloff": 0.03, "fogBaseHeight": 0, "fogMax": 0.6,
    "skyZenith": [0.2, 0.5, 0.85], "skyHorizon": [0.78, 0.9, 0.92], "skyDistance": 1500, "cloudAmount": 0.45,
    "bloomStrength": 0.25, "bloomThreshold": 0.7, "bloomRadius": 1.5,
    "exposure": 0.7, "saturation": 1.15, "contrast": 1.0, "lift": [0, 0, 0], "gain": [1.0, 1.0, 1.0],
}


def mix(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


# BotW palette (legend-of-zelda-study notes/research.md): sunlit yellow-lime grass, mid-green shade patches,
# ochre dirt, warm grey-olive rock, teal water. sRGB.
GRASS = (0.525, 0.722, 0.227)    # #86B83A
GRASS_DARK = (0.424, 0.620, 0.173)  # #6C9E2C
GRASS_DAPPLE = (0.31, 0.50, 0.14)  # #4F7F24
GRASS_LIGHT = (0.659, 0.800, 0.290)  # #A8CC4A
DIRT = (0.71, 0.60, 0.38)        # #B59A62
SAND = (0.84, 0.77, 0.55)
WATER_BED = (0.24, 0.50, 0.50)
ROCK = (0.52, 0.50, 0.41)        # #857F68
RUIN = (0.58, 0.56, 0.43)


def colour(x, z):
    n = fbm01(x * 0.08, z * 0.08, 4, SEED + 7)
    c = mix(GRASS_DARK, GRASS, smoothstep(0.3, 0.7, n))
    c = mix(c, GRASS_LIGHT, 0.6 * smoothstep(0.62, 0.8, fbm01(x * 0.12, z * 0.12, 3, SEED + 17)))
    c = mix(c, GRASS_DAPPLE, 0.55 * smoothstep(0.6, 0.75, fbm01(x * 0.35, z * 0.35, 3, SEED + 13)))
    d = border_dist(x, z)
    if d > BORDER:
        c = mix(c, ROCK, smoothstep(BORDER + 4, BORDER + 16, d) * (0.2 + 0.5 * fbm01(x * 0.2, z * 0.2, 3, SEED + 3)))
    if x < RIVER_X0 and z < WALL_Z and d < BORDER:
        c = mix(c, RUIN, 0.45 * fbm01(x * 0.3, z * 0.3, 3, SEED + 11))
    p = path_dist(x, z)
    c = mix(DIRT, c, smoothstep(0.6, 1.3, p + 0.4 * fbm(x * 0.5, z * 0.5, 2, SEED + 5)))
    plaza = math.hypot(x, z)
    c = mix(DIRT, c, smoothstep(3.0, 4.2, plaza))
    rd = river_depth(x) * (1.0 - smoothstep(BORDER - 3, BORDER + 2, abs(z)))
    if x > RIVER_X0 - 1.6 and x < RIVER_X1 + 1.6 and abs(z) < BORDER - 1:
        c = mix(c, SAND, 1.0 - smoothstep(0.5, 1.6, min(abs(x - RIVER_X0), abs(x - RIVER_X1))))
    if rd > 0.05:
        c = mix(c, WATER_BED, smoothstep(0.05, 0.4, rd))
    return c


def build_terrain(out_dir):
    n = GRID + 1
    half = EXTENT / 2
    step = EXTENT / GRID
    hs = [[height(-half + i * step, -half + j * step) for i in range(n)] for j in range(n)]
    pos, nrm, uv, idx = [], [], [], []
    for j in range(n):
        for i in range(n):
            x, z = -half + i * step, -half + j * step
            h = hs[j][i]
            hl = hs[j][max(i - 1, 0)]
            hr = hs[j][min(i + 1, n - 1)]
            hd = hs[max(j - 1, 0)][i]
            hu = hs[min(j + 1, n - 1)][i]
            nx, ny, nz = (hl - hr) / (2 * step), 1.0, (hd - hu) / (2 * step)
            ln = math.sqrt(nx * nx + ny * ny + nz * nz)
            # glTF is mirrored on X by the renderer: write x (and the normal's x) negated.
            pos += [-x, h, z]
            nrm += [-nx / ln, ny / ln, nz / ln]
            uv += [(x + half) / EXTENT, 1.0 - (z + half) / EXTENT]
    for j in range(GRID):
        for i in range(GRID):
            a = j * n + i
            b, c, d = a + 1, a + n, a + n + 1
            # Winding for the mirrored mesh (the renderer flips winding with the mirror).
            idx += [a, b, c, b, d, c]
    tex = 512
    rows = []
    for py in range(tex):
        z = half - (py + 0.5) / tex * EXTENT
        row = bytearray()
        for px in range(tex):
            x = -half + (px + 0.5) / tex * EXTENT
            r, g, b = colour(x, z)
            row += bytes((int(max(0, min(1, r)) * 255), int(max(0, min(1, g)) * 255), int(max(0, min(1, b)) * 255)))
        rows.append(row)
    pngio.write_png(os.path.join(out_dir, "terrain.png"), tex, tex, rows)
    gltfio.write_mesh_gltf(os.path.join(out_dir, "terrain.gltf"), "terrain", pos, nrm, uv, idx, "terrain.png")


def build_water(out_dir):
    """A blended strip over the river bed: flat colour, no texture."""
    x0, x1, z0, z1, y = RIVER_X0 - 0.4, RIVER_X1 + 0.4, -BORDER - 4, BORDER + 4, -0.25
    pos = [-x0, y, z0, -x1, y, z0, -x0, y, z1, -x1, y, z1]
    nrm = [0, 1, 0] * 4
    uv = [0, 0, 1, 0, 0, 1, 1, 1]
    idx = [0, 1, 2, 1, 3, 2]
    path = os.path.join(out_dir, "water.gltf")
    gltfio.write_mesh_gltf(path, "water", pos, nrm, uv, idx, "terrain.png")
    with open(path, encoding="utf-8") as f:
        doc = json.load(f)
    doc["materials"][0] = {"name": "water", "alphaMode": "BLEND",
                           "pbrMetallicRoughness": {"baseColorFactor": [0.16, 0.62, 0.66, 0.7],
                                                    "metallicFactor": 0.0, "roughnessFactor": 0.15}}
    for k in ("textures", "images", "samplers"):
        doc.pop(k, None)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(doc, f, indent=1)


# ------------------------------------------------------------------ scene ----
TREES = ["Tree_1_A", "Tree_1_B", "Tree_2_A", "Tree_2_B", "Tree_3_A", "Tree_4_A", "Tree_4_B"]


def tree(name, x, z, rnd, node=True):
    m = rnd.choice(TREES)
    s = rnd.uniform(0.55, 0.7)
    comps = {}
    if node:
        comps["ResourceNode"] = {"kind": "tree"}
    return obj(name, (x, 0, z), forest(m, name), s, rnd.uniform(0, 360),
               {"shape": "capsule", "radius": round(0.35 / s, 3), "height": round(3.0 / s, 3),
                "offset": [0, round(1.5 / s, 3), 0]} if node else None, **comps)


def rock(name, x, z, rnd, kind="rock", model="Rock_1_E", scale=(1.3, 1.6)):
    s = rnd.uniform(*scale)
    key = "forest/%s.gltf" % model
    return obj(name, (x, 0, z), forest(model), s, rnd.uniform(0, 360), box_collider(key, 0.75), ResourceNode={"kind": kind})


def scatter(rnd, count, x0, x1, z0, z1, min_gap, taken, avoid=None):
    pts = []
    tries = 0
    while len(pts) < count and tries < count * 60:
        tries += 1
        x, z = rnd.uniform(x0, x1), rnd.uniform(z0, z1)
        if avoid and avoid(x, z):
            continue
        if any((x - a) ** 2 + (z - b) ** 2 < max(g, min_gap) ** 2 for a, b, g in taken):
            continue
        pts.append((x, z))
        taken.append((x, z, min_gap))
    return pts


def near_site(x, z, r=7.0):
    return any(math.hypot(x - sx, z - sz) < r for sx, sz in SITES.values()) or math.hypot(x, z) < 6 \
        or path_dist(x, z) < 1.4


HEDGE_BUSHES = [("Bush_1_A", 2.4, 3.0), ("Bush_2_A", 2.2, 2.8), ("Bush_3_A", 2.2, 2.8), ("Bush_4_A", 2.2, 2.8)]
HEDGE_STEP = 1.25  # metres between bushes: close enough to read as a wall


def hedge_names(hid, line):
    x0, z0, x1, z1 = line
    count = max(2, int(math.hypot(x1 - x0, z1 - z0) / HEDGE_STEP) + 1)
    return ["hedge_%s_wall" % hid] + ["hedge_%s_%d" % (hid, k) for k in range(count)]


CLOUD_STEP = 5.0      # metres between cloud puffs over a locked area
CLOUD_Y = 2.6         # puff base height: above trees' trunks, under the camera


def cloud_puffs(bid):
    """Flattened white spheres covering every locked rect of one building, as (name, pos, scale).

    Locked land is hidden under cloud until it is bought (less to read at the start; the reveal is the reward).
    Uses its own seeded generator so adding clouds never moves the trees and rocks placed by the main one.
    """
    import random
    r = random.Random("clouds-" + bid)
    out = []
    k = 0
    for b, (x0, z0, x1, z1) in REGIONS:
        if b != bid:
            continue
        # Clouds spill a little past the hedge so the edge reads as cloud, not as a cut.
        x0, z0, x1, z1 = x0 - 1.0, z0 - 1.0, x1 + 1.0, z1 + 1.0
        nx = max(1, round((x1 - x0) / CLOUD_STEP))
        nz = max(1, round((z1 - z0) / CLOUD_STEP))
        for i in range(nx):
            for j in range(nz):
                x = x0 + (i + 0.5) * (x1 - x0) / nx + r.uniform(-1.0, 1.0)
                z = z0 + (j + 0.5) * (z1 - z0) / nz + r.uniform(-1.0, 1.0)
                w = r.uniform(6.8, 8.2)
                out.append(("cloud_%s_%d" % (bid, k), (x, CLOUD_Y + r.uniform(-0.3, 0.5), z), [w, r.uniform(2.2, 3.0), w * r.uniform(0.85, 1.1)]))
                k += 1
                if r.random() < 0.55:  # a smaller puff on top breaks up the flat layer
                    v = r.uniform(3.5, 4.8)
                    out.append(("cloud_%s_%d" % (bid, k), (x + r.uniform(-1.5, 1.5), CLOUD_Y + 1.2, z + r.uniform(-1.5, 1.5)), [v, r.uniform(2.0, 2.6), v]))
                    k += 1
    return out


CLOUD_AREAS = ["bridge", "north_path", "west_woods", "fields", "gate"]


def add_clouds(objs):
    for bid in CLOUD_AREAS:
        for name, pos, scale in cloud_puffs(bid):
            objs.append(obj(name, pos, "models/shapes/sphere_white.gltf", scale))


def add_hedge(objs, taken, hid, line, rnd):
    """A row of bushes with one box collider along it. Names come from hedge_names (the opening plot removes them)."""
    x0, z0, x1, z1 = line
    length = math.hypot(x1 - x0, z1 - z0)
    names = hedge_names(hid, line)
    horizontal = abs(z1 - z0) < abs(x1 - x0)
    size = [length + 1.0, 3.0, 1.3] if horizontal else [1.3, 3.0, length + 1.0]
    objs.append(obj(names[0], ((x0 + x1) / 2, 0, (z0 + z1) / 2), collider={"shape": "box", "size": size, "offset": [0, 1.5, 0]}))
    bushes = names[1:]
    for k, name in enumerate(bushes):
        t = k / (len(bushes) - 1)
        x = x0 + (x1 - x0) * t + rnd.uniform(-0.25, 0.25)
        z = z0 + (z1 - z0) * t + rnd.uniform(-0.25, 0.25)
        m, lo, hi = rnd.choice(HEDGE_BUSHES)
        objs.append(obj(name, (x, 0, z), forest(m, name), rnd.uniform(lo, hi), rnd.uniform(0, 360), shadows=False))
        taken.append((x, z, 1.8))


def build_scene():
    rnd = Rand(SEED)
    objs = []
    taken = []
    objs.append({"name": "camera", "components": {
        "Camera": {"fov": 50, "near": 0.1, "far": 260},
        "FollowCamera": {"target": "player", "pitch": 58, "yaw": 0, "distance": 15, "sharpness": 6}}})
    objs.append(obj("terrain", (0, 0, 0), "models/terrain/terrain.gltf", shadows=False))
    objs.append(obj("water", (0, 0, 0), "models/terrain/water.gltf", shadows=False))
    objs.append(obj("ground", (0, 0, 0), collider={"shape": "box", "size": [2 * BORDER + 6, 1, 2 * BORDER + 6], "offset": [0, -0.5, 0]}))
    # Invisible border walls (the hills are only visual).
    for name, x, z, sx, sz in [("wall_n", 0, BORDER + 0.5, 2 * BORDER + 2, 1), ("wall_s", 0, -BORDER - 0.5, 2 * BORDER + 2, 1),
                               ("wall_e", BORDER + 0.5, 0, 1, 2 * BORDER + 2), ("wall_w", -BORDER - 0.5, 0, 1, 2 * BORDER + 2)]:
        objs.append(obj(name, (x, 0, z), collider={"shape": "box", "size": [sx, 6, sz], "offset": [0, 3, 0]}))
    # River: blocked everywhere but the bridge gap; the gap has its own blocker until the bridge is built.
    rw = RIVER_X1 - RIVER_X0
    rx = (RIVER_X0 + RIVER_X1) / 2
    lo_len = (BRIDGE_Z - 1.8) - (-BORDER)
    hi_len = BORDER - (BRIDGE_Z + 1.8)
    objs.append(obj("river_s", (rx, 0, -BORDER + lo_len / 2), collider={"shape": "box", "size": [rw, 4, lo_len], "offset": [0, 2, 0]}))
    objs.append(obj("river_n", (rx, 0, BORDER - hi_len / 2), collider={"shape": "box", "size": [rw, 4, hi_len], "offset": [0, 2, 0]}))
    objs.append(obj("block_bridge", (rx, 0, BRIDGE_Z), collider={"shape": "box", "size": [rw, 4, 3.6], "offset": [0, 2, 0]}))
    objs.append(obj("block_bridge_post_a", (RIVER_X0 - 0.4, 0, BRIDGE_Z - 1.4), kay("dungeon/trunk_medium_A.gltf"), 1.0, 20))
    objs.append(obj("block_bridge_post_b", (RIVER_X1 + 0.5, 0, BRIDGE_Z + 1.2), kay("dungeon/trunk_medium_A.gltf"), 1.0, 70))
    # Ruins wall with the old gate (blocked until rebuilt). Segments are 6 m (wall_straight at 3x).
    x = -BORDER
    i = 0
    while x < RIVER_X0 - 1:
        cx = x + 3
        if abs(cx) < 3.5:
            objs.append(obj("ruin_gate", (0, 0, WALL_Z), kay("medieval/wall_gate.glb"), 3.0))
        else:
            objs.append(obj("ruin_wall_%d" % i, (cx, 0, WALL_Z), kay("medieval/wall_straight.glb"), 3.0,
                            collider={"shape": "box", "size": [2.0, 1.15, 0.5], "offset": [0, 0.575, 0]}))
        x += 6
        i += 1
    objs.append(obj("block_gate", (0, 0, WALL_Z), collider={"shape": "box", "size": [6.2, 4, 1.4], "offset": [0, 2, 0]}))
    for k, (dx, m, s) in enumerate([(-1.2, "box_large", 0.9), (0.6, "crates_stacked", 0.8), (1.8, "barrel_small", 0.9)]):
        objs.append(obj("block_gate_pile_%d" % k, (dx, 0, WALL_Z + 0.9), kay("dungeon/%s.gltf" % m), s, 15 * k))
    for k in range(3):
        taken.append((0 + (k - 1) * 2, WALL_Z, 3))
    # Reserve the sites, the plaza and the paths.
    for sx, sz in SITES.values():
        taken.append((sx, sz, 5.5))

    def blocked(x, z):
        return near_site(x, z) or (RIVER_X0 - 2.5 < x < RIVER_X1 + 2.5) or abs(z - WALL_Z) < 2.5 or hedge_dist(x, z) < 2.2

    # Hedges close the areas that are not open yet; each is removed by the plot that opens it.
    for hid, line in HEDGES.items():
        add_hedge(objs, taken, hid, line, rnd)
    add_clouds(objs)
    # Trees by stage: a starter grove next to the plaza and a few more in the clearing, a handful on the north path,
    # the west woods, and the far forest beyond the fields hedge.
    def close(x, z):  # the clearing is small: let its trees stand closer to the sites than elsewhere
        return near_site(x, z, 4.5) or abs(z - WALL_Z) < 2.5 or hedge_dist(x, z) < 2.2

    n = 0
    for (x, z) in scatter(rnd, 6, -11.0, -5.0, -7.0, 1.0, 3.0, taken, blocked):
        objs.append(tree("tree_%d" % n, x, z, rnd)); n += 1
    for (x, z) in scatter(rnd, 8, WEST_X + 2, -3.0, WALL_Z + 3, -1.0, 2.8, taken, close):
        objs.append(tree("tree_%d" % n, x, z, rnd)); n += 1
    for count, x0, x1, z0, z1, gap in [
                                       (4, WEST_X + 2, RIVER_X0 - 3, NORTH_Z + 2, FIELDS_Z - 2, 3.4),
                                       (46, -BORDER + 2, WEST_X - 2, WALL_Z + 3, FIELDS_Z - 2, 3.4),
                                       (20, -BORDER + 2, -15.0, FIELDS_Z + 2, BORDER - 2, 3.4)]:
        for (x, z) in scatter(rnd, count, x0, x1, z0, z1, gap, taken, blocked):
            objs.append(tree("tree_%d" % n, x, z, rnd)); n += 1
    # Quarry (east of the river): most rocks near the bridge, the rest beyond the bank hedges.
    r = 0
    for count, z0, z1 in [(24, EAST_S_Z + 2.5, EAST_N_Z - 2.5), (6, EAST_N_Z + 2.5, BORDER - 3), (4, -BORDER + 3, EAST_S_Z - 2.5)]:
        for (x, z) in scatter(rnd, count, RIVER_X1 + 4, BORDER - 2, z0, z1, 3.0, taken, blocked):
            model = rnd.choice(["Rock_1_E", "Rock_2_D", "Rock_1_E"])
            objs.append(rock("rock_%d" % r, x, z, rnd, "rock", model, (1.2, 1.5) if model == "Rock_1_E" else (0.75, 0.9)))
            r += 1
    # Ruins (south of the wall): old stone nodes, columns, treasure chests, torches.
    for (x, z) in scatter(rnd, 12, -BORDER + 3, RIVER_X0 - 4, -BORDER + 3, WALL_Z - 4, 3.6, taken):
        objs.append(rock("oldstone_%d" % r, x, z, rnd, "oldstone", "Rock_3_E", (1.3, 1.6))); r += 1
    for k, (x, z) in enumerate([(-8, -24), (5, -27), (-20, -30), (9, -21)]):
        objs.append(obj("chest_%d" % k, (x, 0, z), kay("dungeon/chest_anim.gltf"), 0.8, rnd.uniform(-30, 30),
                        {"shape": "box", "size": [1.6, 1.3, 1.4], "offset": [0, 0.65, 0]},
                        Chest={},
                        Animator={"initial": "closed",
                                  "states": [{"name": "closed", "clip": "Closed"}, {"name": "open", "clip": "Open", "loop": False}],
                                  "transitions": [{"from": "closed", "to": "open", "op": "trigger", "param": "open"},
                                                  {"from": "open", "to": "closed", "op": "trigger", "param": "close", "fade": 0.3}]}))
        taken.append((x, z, 3))
    for (x, z) in scatter(rnd, 14, -BORDER + 2, RIVER_X0 - 3, -BORDER + 2, WALL_Z - 3, 3.0, taken):
        m = rnd.choice(["column", "column", "rubble_large", "trunk_large_A"])
        s = 2.0 if m == "column" else (0.35 if m == "rubble_large" else 1.0)
        key = "dungeon/%s.gltf" % m
        objs.append(obj("ruin_%d" % r, (x, 0, z), kay(key), s, rnd.uniform(0, 360), box_collider(key, 0.8))); r += 1
    for k, (x, z) in enumerate([(-3.5, WALL_Z - 1.2), (3.5, WALL_Z - 1.2)]):
        objs.append(obj("gate_torch_%d" % k, (x, 1.2, z), kay("dungeon/torch_lit.gltf"), 1.0,
                        PointLight={"color": [1, 0.6, 0.3], "intensity": 6, "range": 5}))
    # Decoration: bushes and grass (no colliders), rocks in the hills, trees on the hills.
    for k, (x, z) in enumerate(scatter(rnd, 90, -BORDER + 1, BORDER - 1, -BORDER + 1, BORDER - 1, 1.6, taken, blocked)):
        if rnd.random() < 0.4:
            m = rnd.choice(["Bush_1_A", "Bush_2_A", "Bush_3_A", "Bush_4_A"])
            s = rnd.uniform(1.0, 1.6) * (2 if m == "Bush_1_A" else 1)
        else:
            m = rnd.choice(["Grass_1_A", "Grass_2_A"])
            s = rnd.uniform(1.3, 2.0)
        objs.append(obj("deco_%d" % k, (x, 0, z), forest(m, "deco_%d" % k), s, rnd.uniform(0, 360), shadows=False))
    hill = []
    for k in range(140):
        a = rnd.uniform(0, 2 * math.pi)
        d = rnd.uniform(BORDER + 2.5, EXTENT / 2 - 3)
        x, z = math.cos(a) * d, math.sin(a) * d
        x = max(-EXTENT / 2 + 3, min(EXTENT / 2 - 3, x * 1.3))
        z = max(-EXTENT / 2 + 3, min(EXTENT / 2 - 3, z * 1.3))
        if border_dist(x, z) < BORDER + 2 or (RIVER_X0 - 2 < x < RIVER_X1 + 2):
            continue
        hill.append((x, z))
    for k, (x, z) in enumerate(hill):
        if k % 4 == 0:
            o = obj("hill_rock_%d" % k, (x, height(x, z) - 0.2, z), forest("Rock_2_D"), rnd.uniform(1.0, 1.8), rnd.uniform(0, 360))
        else:
            o = tree("hill_tree_%d" % k, x, z, rnd, node=False)
            o["position"][1] = round(height(x, z) - 0.2, 3)
            o["scale"] = [round(rnd.uniform(0.9, 1.3), 3)] * 3
        objs.append(o)
    # Site anchors: the game reads these names; the building parts come from visuals.json.
    for bid, (x, z) in SITES.items():
        objs.append({"name": "site_" + bid, "position": [x, 0, z], "components": {}})
    objs.append({"name": "guide_marker", "position": [0, 0, 0], "components": {}})
    # The fishing bobber: parked under the ground until a cast places it on the water.
    objs.append(obj("fish_bobber", (0, -50, 0), "models/shapes/sphere_red.gltf", 0.32, shadows=False))
    # The player: a KayKit Barbarian with a one-handed axe on the right hand slot.
    objs.append({"name": "player", "position": [PLAYER_START[0], 0, PLAYER_START[1]], "scale": [0.65, 0.65, 0.65],
                 "components": {
                     "MeshRenderer": {"model": kay("chars/Barbarian.glb")},
                     "Animator": PLAYER_ANIMATOR,
                     "CharacterController": {"radius": 0.3, "height": 1.6, "avoidance": "obstacle"},
                     "PlayerController": {"speed": 4.5}}})
    objs.append({"name": "player_axe", "parent": "player", "components": {
        "MeshRenderer": {"model": kay("tools/axe_1handed.gltf")}, "BoneAttachment": {"target": "player", "bone": "handslot.r"}}})
    scene = {"objects": objs,
             "light": {"direction": [-0.5, -0.8, 0.4], "color": [1.0, 0.94, 0.82], "intensity": 3.0,
                       # Strong sky light keeps shade bright and cool (BotW never goes black).
                       "environment": {"map": "env/kloofendal_48d_partly_cloudy_puresky_1k.hdr", "intensity": 0.75},
                       "shadow": {"enabled": True, "size": 2048, "extent": 22},
                       "look": LOOK}}
    return scene


ANIM_SOURCES = [kay("anim/Rig_Medium_General.glb"), kay("anim/Rig_Medium_MovementBasic.glb"), kay("anim/Rig_Medium_CombatMelee.glb")]

PLAYER_ANIMATOR = {
    "sources": ANIM_SOURCES, "initial": "idle",
    "states": [{"name": "idle", "clip": "Idle_A"}, {"name": "run", "clip": "Running_A"},
               {"name": "chop", "clip": "Melee_1H_Attack_Chop", "loop": False, "speed": 1.6},
               {"name": "cheer", "clip": "Interact", "loop": False}],
    "transitions": [{"from": "*", "to": "chop", "param": "chop", "op": "trigger", "fade": 0.08},
                    {"from": "*", "to": "cheer", "param": "cheer", "op": "trigger", "fade": 0.1},
                    {"from": "idle", "to": "run", "param": "speed", "op": ">", "value": 0.1},
                    {"from": "run", "to": "idle", "param": "speed", "op": "<", "value": 0.1},
                    {"from": "chop", "to": "run", "param": "speed", "op": ">", "value": 0.5, "fade": 0.1},
                    {"from": "chop", "to": "idle", "op": "end", "fade": 0.15},
                    {"from": "cheer", "to": "idle", "op": "end", "fade": 0.2}]}

WORKER_ANIMATOR = {
    "sources": ANIM_SOURCES, "initial": "idle",
    "states": [{"name": "idle", "clip": "Idle_B"}, {"name": "walk", "clip": "Walking_A"},
               {"name": "work", "clip": "Melee_1H_Attack_Chop", "loop": True}],
    "transitions": [{"from": "*", "to": "work", "param": "work", "op": ">", "value": 0.5, "fade": 0.1},
                    {"from": "work", "to": "idle", "param": "work", "op": "<", "value": 0.5, "fade": 0.1},
                    {"from": "idle", "to": "walk", "param": "speed", "op": ">", "value": 0.1},
                    {"from": "walk", "to": "idle", "param": "speed", "op": "<", "value": 0.1}]}


# ------------------------------------------------------------------ building visuals ----
def part(name, dx, dz, model_key, scale, yaw=0.0, collide=True, shrink=0.85, model_path=None, dy=0.0, **components):
    path = model_path or kay(model_key)
    return obj(name, (dx, dy, dz), path, scale, yaw, box_collider(model_key, shrink) if collide else None, **components)


def worker_npc(dx, dz, wx, wz, model):
    return {"name": "worker", "position": [dx, 0, dz], "scale": [0.6, 0.6, 0.6], "components": {
        "MeshRenderer": {"model": kay(model)}, "Animator": WORKER_ANIMATOR, "WorkerNpc": {"work": [wx, 0, wz]}}}


def build_visuals():
    scaffold = [
        part("pile", -1.0, 0.4, "dungeon/box_large.gltf", 0.7, 20, collide=False),
        part("crates", 1.1, -0.3, "dungeon/crates_stacked.gltf", 0.6, -10, collide=False),
        part("logs", 0.1, 1.3, "dungeon/trunk_medium_A.gltf", 1.0, 80, collide=False),
        part("flag", 0.0, -1.4, "dungeon/banner_blue.gltf", 0.6, 0, collide=False, dy=-0.3),
    ]
    B = {}
    B["market"] = {"radius": 4.6, "parts": [part("stall", 0, 0, "medieval/market.glb", 4.0, 180),
                                              part("barrel", 2.8, -1.8, "dungeon/barrel_small.gltf", 0.7, collide=False),
                                              part("coins", -2.6, -2.2, "dungeon/coin_stack_small.gltf", 1.2, collide=False)]}
    B["bridge"] = {"radius": 3.2, "parts": [part("deck", 3.8, 0, "medieval/bridge.glb", 3.4, 0, collide=False, dy=-0.85)],
                   "removes": ["block_bridge", "block_bridge_post_a", "block_bridge_post_b"]}
    B["lumbermill"] = {"radius": 4.8, "parts": [part("mill", 0, 0.4, "medieval/lumbermill.glb", 4.0, 200)]}
    B["workshop"] = {"radius": 4.4, "parts": [part("hall", 0, 0.6, "medieval/barracks.glb", 3.6, 180),
                                                part("anvil", 2.8, -1.6, "dungeon/keg.gltf", 0.5, collide=False)]}
    B["hut"] = {"radius": 4.2, "parts": [part("house", 0, 0.6, "medieval/house.glb", 3.6, 150),
                                           part("woodpile", 2.6, -1.4, "dungeon/trunk_large_A.gltf", 1.0, 30, collide=False),
                                           worker_npc(-2.6, -1.0, -6.5, 0.0, "chars/Rogue_Hooded.glb")]}
    B["board"] = {"radius": 3.4, "parts": [part("table", 0, 0.6, "dungeon/table_small.gltf", 1.6, 0, collide=False),
                                             part("crates", 1.8, 1.2, "dungeon/crates_stacked.gltf", 1.0, 20, collide=False),
                                             part("banner", 0, -0.4, "dungeon/banner_red.gltf", 0.7, 0, collide=False, dy=-0.4)]}
    B["well"] = {"radius": 3.0, "parts": [part("well", 0, 0.6, "medieval/well.glb", 2.6, 0),
                                          part("candle_a", -1.6, -0.6, "dungeon/candle_lit.gltf", 1.2, collide=False),
                                          part("candle_b", 1.6, -0.6, "dungeon/candle_lit.gltf", 1.2, collide=False),
                                          part("potion", 1.3, 1.6, "dungeon/bottle_blue.gltf", 1.2, collide=False)]}
    # The pier: a plank deck on posts from the bank out over the river (+x); the bobber lands past its end.
    shapes = "models/shapes/"
    pier = [part("deck", 2.3, 0, "", [3.8, 0.22, 1.7], collide=False, model_path=shapes + "cube_brown.gltf", dy=0.05)]
    pier += [part("post_%d" % k, dx, dz, "", [0.22, 1.1, 0.22], collide=False, model_path=shapes + "cylinder_brown.gltf", dy=-0.8)
             for k, (dx, dz) in enumerate([(1.0, -0.8), (1.0, 0.8), (3.9, -0.8), (3.9, 0.8)])]
    pier += [part("barrel", -0.6, 1.4, "dungeon/barrel_small.gltf", 0.7, collide=False),
             part("crate", -0.9, -1.3, "dungeon/box_small.gltf", 0.8, 25, collide=False)]
    B["pier"] = {"radius": 2.6, "parts": pier}
    plots = []
    for k, (dx, dz) in enumerate([(-3.2, -2.4), (0, -2.4), (3.2, -2.4), (-3.2, 0.4), (0, 0.4), (3.2, 0.4), (-1.6, 3.2), (1.6, 3.2)]):
        p = part("plot_%d" % k, dx, dz, "medieval/farm_plot.glb", 2.0, 0, collide=False)
        p["components"]["ResourceNode"] = {"kind": "wheat", "depletedScale": [1, 0.25, 1]}
        p["components"]["MeshRenderer"]["castShadows"] = False
        plots.append(p)
    B["farm"] = {"radius": 2.0, "parts": plots}
    B["mill"] = {"radius": 4.6, "parts": [part("windmill", 0, 0.5, "medieval/mill.glb", 3.8, 190)]}
    B["gate"] = {"radius": 3.6, "parts": [part("banner_l", -3.4, -1.9, "dungeon/banner_blue.gltf", 0.7, 0, collide=False),
                                            part("banner_r", 3.4, -1.9, "dungeon/banner_blue.gltf", 0.7, 0, collide=False)],
                 "removes": ["block_gate", "block_gate_pile_0", "block_gate_pile_1", "block_gate_pile_2"]
                 + hedge_names("east_s", HEDGES["east_s"])}
    B["mine"] = {"radius": 4.4, "parts": [part("camp", 0, 0.8, "mine.glb", 3.4, 170, model_path="models/kaykit/mine.glb"),
                                            worker_npc(-2.4, -1.4, 3.5, -4.0, "chars/Knight.glb")]}
    # The Town Hall is built in two goals: stone footings first, then the hall replaces them.
    base = [part("pillar_%d" % k, dx, dz, "dungeon/column.gltf", 1.4, 0, collide=False)
            for k, (dx, dz) in enumerate([(-4.0, -1.0), (4.0, -1.0), (-4.0, 3.0), (4.0, 3.0)])]
    base += [part("blocks", -1.5, 1.0, "dungeon/box_large.gltf", 0.9, 10, collide=False),
             part("rubble", 1.8, 2.0, "dungeon/rubble_large.gltf", 0.35, 40, collide=False)]
    B["hall_base"] = {"radius": 5.2, "parts": base}
    B["castle"] = {"removes": ["b_hall_base_built_" + p["name"] for p in base], "radius": 5.2, "parts": [part("hall", 0, 1.0, "medieval/castle.glb", 3.6, 180),
                                              part("tower_l", -6.0, 1.0, "medieval/watchtower.glb", 3.0, 180),
                                              part("tower_r", 6.0, 1.0, "medieval/watchtower.glb", 3.0, 180)]}
    # Plots in the hedges: a scaffold while open for payment, a cut-log pile once the hedge is cleared.
    def plot(*hedges):
        removes = []
        for h in hedges:
            removes += hedge_names(h, HEDGES[h])
        return {"radius": 2.6, "parts": [part("logs", 2.2, 0.6, "dungeon/trunk_medium_A.gltf", 1.0, 80, collide=False),
                                         part("logs2", 2.6, -0.4, "dungeon/trunk_medium_A.gltf", 0.9, 95, collide=False)],
                "removes": removes}
    B["north_path"] = plot("north")
    B["west_woods"] = plot("west")
    B["fields"] = plot("fields", "east_n")
    # Where the camera glances when a building opens a new area (world x, z).
    for bid, look in {"bridge": (27.0, -2.0), "north_path": (0.0, 14.0), "west_woods": (-24.0, 3.0),
                      "fields": (-3.0, 27.0), "gate": (-4.0, -24.0)}.items():
        B[bid]["look"] = list(look)
    for bid in CLOUD_AREAS:
        B[bid].setdefault("removes", [])
        B[bid]["removes"] += [name for name, _, _ in cloud_puffs(bid)]
    regions = [{"building": b, "rect": list(r)} for b, r in REGIONS]
    # Walls with one gap, for the --autoplay bot's routing: [x0, z0, x1, z1] and the gap point.
    rx = (RIVER_X0 + RIVER_X1) / 2
    barriers = [{"line": [rx, -BORDER, rx, BORDER], "gap": [rx, BRIDGE_Z]},
                {"line": [-BORDER, WALL_Z, RIVER_X0, WALL_Z], "gap": [0.0, WALL_Z]}]
    return {"scaffold": scaffold, "buildings": B, "barriers": barriers, "regions": regions}


def crlf(path):
    """Writes the file with CRLF line ends, as committed, so a run on macOS or Linux leaves no line-end-only diff."""
    with open(path, "rb") as f:
        data = f.read()
    with open(path, "wb") as f:
        f.write(data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))


def main():
    global BOUNDS
    BOUNDS = load_bounds()
    terrain_dir = os.path.join(ASSETS, "models", "terrain")
    os.makedirs(terrain_dir, exist_ok=True)
    os.makedirs(os.path.join(ASSETS, "scenes"), exist_ok=True)
    engine_assets = os.path.join(ENGINE_KAYKIT, "..", "..")
    for sub, bands in (("forest", forest_tex.BANDS), ("forest_dark", forest_tex.BANDS_DARK)):
        forest_tex.build(engine_assets, os.path.join(ASSETS, "models", "kaykit_botw", sub), bands)
    build_terrain(terrain_dir)
    build_water(terrain_dir)
    scene = build_scene()
    with open(os.path.join(ASSETS, "scenes", "world.json"), "w", encoding="utf-8") as f:
        json.dump(scene, f, indent=1)
    with open(os.path.join(ASSETS, "data", "visuals.json"), "w", encoding="utf-8") as f:
        json.dump(build_visuals(), f, indent=1)
    for rel in ("scenes/world.json", "data/visuals.json", "models/terrain/terrain.gltf", "models/terrain/water.gltf"):
        crlf(os.path.join(ASSETS, rel))
    names = [o["name"] for o in scene["objects"]]
    assert len(names) == len(set(names)), "duplicate object names"
    print("world: %d objects, %d trees, %d rock nodes" % (
        len(names), sum(1 for o in scene["objects"] if o["components"].get("ResourceNode", {}).get("kind") == "tree"),
        sum(1 for o in scene["objects"] if o["components"].get("ResourceNode", {}).get("kind") in ("rock", "oldstone"))))


if __name__ == "__main__":
    main()

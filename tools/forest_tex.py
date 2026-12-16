"""Recoloured copy of the KayKit forest pack for the BotW look study.

The whole pack shares one 1024x1024 atlas (assets/models/kaykit/forest/forest_texture.png):
columns 0..127 hold a column of three vertical gradient bands (green foliage/grass, orange-red
bark, blue-grey rock); everything else is unused grey. We keep the layout (so every UV in the
.gltf files still resolves) and repaint those three bands with BotW colours. The engine's
originals are only ever read.
"""

import os
import shutil

import pngio

# ---------------------------------------------------------------- tunables ----
# Each band is a vertical gradient, top -> bottom, as sRGB hex stops.
GREEN_STOPS = ("#BCD650", "#8AB638", "#4B7F2C")  # yellow-lime -> mid green, no blue-green
GREEN_STOPS_DARK = ("#93B83E", "#5E9230", "#2F5E24")  # deeper green for the second atlas
BARK_STOPS = ("#A8A07C", "#6E664C", "#4A4634")   # mossy grey-olive trunks, not orange
ROCK_STOPS = ("#8E8A76", "#6C6A5A", "#4C4E43")   # darker warm grey-olive rock

BAND_COLUMNS = 128                                # x extent of the painted column
BANDS = ((0, 256, GREEN_STOPS), (256, 512, BARK_STOPS), (512, 768, ROCK_STOPS))
BANDS_DARK = ((0, 256, GREEN_STOPS_DARK), (256, 512, BARK_STOPS), (512, 768, ROCK_STOPS))

COPY_SUFFIXES = (".gltf", ".bin")
EXTRA_COPIES = ("License.txt",)


def hex_rgb(text):
    text = text.lstrip("#")
    return (int(text[0:2], 16), int(text[2:4], 16), int(text[4:6], 16))


def gradient(stops, t):
    """Interpolate a list of sRGB hex stops at t in [0, 1]."""
    cols = [hex_rgb(s) for s in stops]
    t = 0.0 if t < 0.0 else (1.0 if t > 1.0 else t)
    segments = len(cols) - 1
    if segments <= 0:
        return cols[0]
    pos = t * segments
    i = min(int(pos), segments - 1)
    f = pos - i
    a, b = cols[i], cols[i + 1]
    return (a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f, a[2] + (b[2] - a[2]) * f)


def recolour_texture(src_png, dst_png, bands=BANDS):
    width, height, channels, rows = pngio.read_png(src_png)
    out = [bytearray(r) for r in rows]
    painted = 0
    for y0, y1, stops in bands:
        span = max(1, y1 - y0 - 1)
        for y in range(y0, min(y1, height)):
            r, g, b = gradient(stops, (y - y0) / span)
            ri, gi, bi = int(round(r)), int(round(g)), int(round(b))
            row = out[y]
            for x in range(min(BAND_COLUMNS, width)):
                o = x * channels
                row[o] = ri
                row[o + 1] = gi
                row[o + 2] = bi
            painted += 1
    size = pngio.write_png(dst_png, width, height, out, channels=channels)
    return {"width": width, "height": height, "channels": channels,
            "rows_painted": painted, "bytes": size}


def build(engine_assets, out_dir, bands=BANDS):
    """Copy the pack next to a recoloured atlas. Returns a stats dict."""
    src_dir = os.path.join(engine_assets, "models", "kaykit", "forest")
    if not os.path.isdir(src_dir):
        raise SystemExit("missing engine forest pack: %s" % src_dir)
    os.makedirs(out_dir, exist_ok=True)
    copied = []
    for name in sorted(os.listdir(src_dir)):
        if name.endswith(COPY_SUFFIXES) or name in EXTRA_COPIES:
            shutil.copyfile(os.path.join(src_dir, name), os.path.join(out_dir, name))
            copied.append(name)
    tex = recolour_texture(os.path.join(src_dir, "forest_texture.png"),
                           os.path.join(out_dir, "forest_texture.png"), bands)
    tex["copied_files"] = len(copied)
    tex["copied_bytes"] = sum(os.path.getsize(os.path.join(out_dir, n)) for n in copied)
    return tex

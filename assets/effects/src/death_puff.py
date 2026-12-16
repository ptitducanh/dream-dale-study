# Dust cloud and a faint rising wisp. effects.json scale 1.0: dust about 1.6 m wide, wisp rises about 1.5 m.
T = "Texture/"
NODES = [
 dict(name="Dust", gen=9, every=0, life=(35, 55), pos=((-0.3, 0.3), (0.0, 0.2), (-0.3, 0.3)),
      vel=((-0.02, 0.02), (0.004, 0.014), (-0.02, 0.02)), tex=T+"smoke.png", blend=1, scale=((0.5, 0.8), (1.4, 2.0)),
      color=((140, 120, 95, 190), (110, 100, 90, 0)), fadeout=30, spin=(-1, 1)),
 dict(name="Flash", gen=1, life=8, tex=T+"glow.png", scale=(1.0, 0.3), color=((255, 255, 255, 140), (200, 190, 255, 0)), fadeout=6),
 dict(name="Wisp", gen=7, every=3, life=(55, 85), pos=((-0.25, 0.25), (0.0, 0.3), (-0.25, 0.25)),
      vel=((-0.004, 0.004), (0.012, 0.022), (-0.004, 0.004)), tex=T+"glow.png", scale=((0.35, 0.5), 0.1),
      color=((235, 225, 255, 150), (190, 170, 255, 0)), fadeout=40, fadein=8),
]
END = 120
LOOP = False
CARRIER = False

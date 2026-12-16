# Purple-cyan ground rings, rising motes and a flash. sizes at scale 1.0 (effects.json scale 1.6): rings about 3 m across, flash about 2.5 m.
T = "Texture/"
NODES = [
 dict(name="Ring", gen=1, life=45, tex=T+"ring.png", scale=(0.4, 3.0), rot=(90, 0, 0), billboard=2,
      color=((190, 90, 255, 255), (60, 220, 255, 0)), fadeout=25),
 dict(name="Ring2", gen=1, delay=10, life=45, tex=T+"ring.png", scale=(0.3, 2.2), rot=(90, 0, 0), billboard=2,
      color=((90, 230, 255, 230), (160, 90, 255, 0)), fadeout=25),
 dict(name="Motes", gen=36, every=1, life=(40, 65), pos=((-0.7, 0.7), (-0.05, 0.1), (-0.7, 0.7)),
      vel=((-0.002, 0.002), (0.012, 0.03), (-0.002, 0.002)), tex=T+"glow.png", scale=((0.15, 0.3), 0.04),
      color=((120, 230, 255, 255), (190, 90, 255, 255)), fadeout=25),
 dict(name="Flash", gen=1, delay=28, life=18, tex=T+"glow.png", scale=(0.6, 2.8), color=((235, 250, 255, 255), (170, 100, 255, 0)), fadeout=14),
 dict(name="Stars", gen=10, delay=30, every=0, life=(25, 40), vel=((-0.025, 0.025), (0.0, 0.04), (-0.025, 0.025)),
      tex=T+"star.png", scale=((0.25, 0.45), 0.05), color=((230, 250, 255, 255), (170, 100, 255, 255)), fadeout=18, spin=(-4, 4)),
]
END = 110
LOOP = False
CARRIER = False

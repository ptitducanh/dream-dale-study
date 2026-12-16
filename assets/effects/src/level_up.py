# Gold ring and rising sparks around the player. sizes at scale 1.0 (effects.json scale 1.5): ring about 3.5 m across, sparks rise about 2.5 m.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=14, tex=T+"glow.png", scale=(2.0, 0.5), color=((255, 245, 190, 255), (255, 190, 50, 255)), fadeout=9),
 dict(name="Ring", gen=1, life=36, tex=T+"ring.png", scale=(0.4, 3.6), rot=(90, 0, 0), billboard=2,
      color=((255, 230, 130, 255), (255, 180, 30, 0)), fadeout=22),
 dict(name="Ring2", gen=1, delay=10, life=36, tex=T+"ring.png", scale=(0.4, 2.6), rot=(90, 0, 0), billboard=2,
      color=((255, 245, 190, 220), (255, 200, 60, 0)), fadeout=22),
 dict(name="Rise", gen=60, every=1, life=(45, 75), pos=((-0.6, 0.6), (-0.05, 0.1), (-0.6, 0.6)),
      vel=((-0.002, 0.002), (0.02, 0.045), (-0.002, 0.002)), tex=T+"star.png", scale=((0.25, 0.5), 0.05),
      color=((255, 250, 200, 255), (255, 190, 40, 255)), fadeout=25, fadein=5, spin=(-4, 4)),
 dict(name="Dust", gen=40, every=1, delay=2, life=(40, 65), pos=((-0.55, 0.55), (-0.05, 0.1), (-0.55, 0.55)),
      vel=((-0.002, 0.002), (0.015, 0.035), (-0.002, 0.002)), tex=T+"glow.png", scale=((0.1, 0.2), 0.02),
      color=((255, 230, 120, 255), (255, 160, 30, 255)), fadeout=20),
]
END = 140
LOOP = False
CARRIER = False

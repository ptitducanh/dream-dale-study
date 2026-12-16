# Blue rising aura for the mana potion. sizes at scale 1.0 (effects.json scale 2.2): aura about 1.0 m wide, motes rise about 1.5 m over 1.5 s.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=10, tex=T+"glow.png", scale=(1.2, 0.3), color=((210, 235, 255, 220), (50, 130, 255, 0)), fadeout=7),
 dict(name="Ring", gen=1, life=26, tex=T+"ring.png", scale=(0.3, 1.8), rot=(90, 0, 0), billboard=2,
      color=((50, 130, 255, 230), (50, 130, 255, 0)), fadeout=16),
 dict(name="Motes", gen=44, every=1, life=(40, 60), pos=((-0.45, 0.45), (-0.05, 0.1), (-0.45, 0.45)),
      vel=((-0.002, 0.002), (0.014, 0.028), (-0.002, 0.002)), tex=T+"star.png", scale=((0.2, 0.4), 0.04),
      color=((210, 235, 255, 255), (50, 130, 255, 255)), fadeout=22, fadein=6, spin=(-3, 3)),
 dict(name="Glow", gen=1, life=45, tex=T+"glow.png", scale=(1.4, 0.5), color=((50, 130, 255, 90), (50, 130, 255, 0)), fadeout=30),
]
END = 120
LOOP = False
CARRIER = False

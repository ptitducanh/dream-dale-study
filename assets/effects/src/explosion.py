# Inferno impact sized for the 2 m splash. effects.json scale 1.0: shock ring 4 m across, fireball about 3 m.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=8, tex=T+"glow.png", scale=(4.0, 0.8), color=((255, 235, 180, 230), (255, 120, 20, 200)), fadeout=5),
 dict(name="Fireball", gen=14, every=0, life=(28, 48), pos=((-0.3, 0.3), (0.0, 0.3), (-0.3, 0.3)),
      vel=((-0.07, 0.07), (0.0, 0.07), (-0.07, 0.07)), acc=((-0.0008, 0.0008), (-0.001, 0.0), (-0.0008, 0.0008)),
      tex=T+"smoke.png", scale=((1.0, 1.6), 2.2), color=((255, 140, 30, 190), (110, 15, 0, 0)), fadeout=20, spin=(-2, 2)),
 dict(name="Ring", gen=1, life=18, tex=T+"ring.png", scale=(0.6, 4.2), color=((255, 190, 100, 200), (255, 80, 10, 0)), fadeout=12),
 dict(name="Sparks", gen=22, every=0, life=(16, 30), vel=((-0.13, 0.13), (0.0, 0.16), (-0.13, 0.13)),
      gravity=(0, -0.006, 0), tex=T+"spark.png", scale=((0.25, 0.5), 0.05),
      color=((255, 240, 170, 255), (255, 80, 0, 255)), fadeout=8),
 dict(name="Smoke", gen=10, every=0, delay=6, life=(60, 90), pos=((-0.5, 0.5), (0.0, 0.3), (-0.5, 0.5)),
      vel=((-0.02, 0.02), (0.01, 0.03), (-0.02, 0.02)), tex=T+"smoke.png", blend=1, scale=(1.2, 3.0),
      color=((60, 40, 35, 180), (30, 28, 28, 0)), fadeout=40, spin=(-1, 1)),
]
END = 110
LOOP = False
CARRIER = False

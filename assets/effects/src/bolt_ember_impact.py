# Red-orange burst with long-lived embers, one shot. effects.json scale 1.4: flash about 3 m, embers reach about 1.4 m.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=11, tex=T+"glow.png", scale=(2.2, 0.4), color=((255, 220, 150, 255), (255, 70, 10, 255)), fadeout=7),
 dict(name="Puff", gen=8, every=0, life=(16, 28), pos=((-0.12, 0.12),)*3, vel=((-0.035, 0.035), (0.0, 0.05), (-0.035, 0.035)),
      tex=T+"flame.png", scale=((0.6, 1.0), 0.2), color=((255, 140, 30, 255), (150, 10, 0, 255)), fadeout=10),
 dict(name="Sparks", gen=16, every=0, life=(12, 22), vel=((-0.1, 0.1), (-0.04, 0.12), (-0.1, 0.1)),
      gravity=(0, -0.004, 0), tex=T+"spark.png", scale=((0.25, 0.45), 0.04),
      color=((255, 220, 130, 255), (255, 60, 0, 255)), fadeout=6),
 dict(name="Embers", gen=14, every=0, life=(30, 55), vel=((-0.05, 0.05), (0.0, 0.07), (-0.05, 0.05)),
      gravity=(0, -0.0012, 0), tex=T+"glow.png", scale=((0.1, 0.2), 0.02),
      color=((255, 180, 60, 255), (255, 40, 0, 255)), fadeout=18),
]
END = 70
LOOP = False
CARRIER = False

# Orange burst at the hit point, one shot. effects.json scale 1.1: flash about 2 m, sparks reach about 0.9 m.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=10, tex=T+"glow.png", scale=(1.8, 0.4), color=((255, 235, 170, 255), (255, 110, 20, 255)), fadeout=7),
 dict(name="Puff", gen=8, every=0, life=(16, 28), pos=((-0.1, 0.1),)*3, vel=((-0.03, 0.03), (0.0, 0.04), (-0.03, 0.03)),
      tex=T+"flame.png", scale=((0.5, 0.8), 0.15), color=((255, 180, 50, 255), (200, 25, 0, 255)), fadeout=8),
 dict(name="Sparks", gen=14, every=0, life=(10, 20), vel=((-0.1, 0.1), (-0.05, 0.12), (-0.1, 0.1)),
      gravity=(0, -0.004, 0), tex=T+"spark.png", scale=((0.25, 0.45), 0.04),
      color=((255, 240, 170, 255), (255, 90, 10, 255)), fadeout=6),
]
END = 40
LOOP = False
CARRIER = False

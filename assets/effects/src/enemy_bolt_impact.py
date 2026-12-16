# Purple burst, one shot. effects.json scale 1.1: flash about 2 m, sparks reach about 0.9 m.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=10, tex=T+"glow.png", scale=(1.8, 0.4), color=((240, 200, 255, 255), (140, 40, 255, 255)), fadeout=7),
 dict(name="Puff", gen=8, every=0, life=(16, 28), pos=((-0.1, 0.1),)*3, vel=((-0.03, 0.03), (0.0, 0.04), (-0.03, 0.03)),
      tex=T+"flame.png", scale=((0.5, 0.8), 0.15), color=((200, 100, 255, 255), (60, 0, 130, 255)), fadeout=8),
 dict(name="Sparks", gen=14, every=0, life=(10, 20), vel=((-0.1, 0.1), (-0.05, 0.12), (-0.1, 0.1)),
      gravity=(0, -0.004, 0), tex=T+"spark.png", scale=((0.25, 0.45), 0.04),
      color=((240, 200, 255, 255), (130, 30, 255, 255)), fadeout=6),
]
END = 40
LOOP = False
CARRIER = False

# Gold burst with sparkles. sizes at scale 1.0 (effects.json scale 1.8): flash about 2 m, sparks fly up to about 1.5 m high.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=12, tex=T+"glow.png", scale=(2.4, 0.5), color=((255, 235, 150, 255), (255, 170, 30, 255)), fadeout=8),
 dict(name="Ring", gen=1, life=20, tex=T+"ring.png", scale=(0.3, 2.0), rot=(90, 0, 0), billboard=2,
      color=((255, 220, 120, 230), (255, 170, 30, 0)), fadeout=12),
 dict(name="Sparks", gen=20, every=0, life=(22, 40), vel=((-0.04, 0.04), (0.03, 0.1), (-0.04, 0.04)),
      gravity=(0, -0.004, 0), tex=T+"spark.png", scale=((0.25, 0.45), 0.04),
      color=((255, 245, 170, 255), (255, 160, 20, 255)), fadeout=12),
 dict(name="Stars", gen=10, every=0, life=(30, 50), vel=((-0.03, 0.03), (0.01, 0.045), (-0.03, 0.03)),
      gravity=(0, -0.0005, 0), tex=T+"star.png", scale=((0.3, 0.5), 0.05),
      color=((255, 250, 200, 255), (255, 200, 60, 255)), fadeout=20, spin=(-4, 4)),
 dict(name="Motes", gen=16, every=0, life=(40, 70), pos=((-0.3, 0.3), (0.0, 0.2), (-0.3, 0.3)),
      vel=((-0.01, 0.01), (0.01, 0.03), (-0.01, 0.01)), tex=T+"glow.png", scale=((0.1, 0.2), 0.02),
      color=((255, 225, 110, 255), (255, 160, 30, 255)), fadeout=25),
]
END = 100
LOOP = False
CARRIER = False

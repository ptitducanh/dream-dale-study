# Larger red-orange fireball with drifting embers. effects.json scale 0.7: core about 0.65 m, halo about 1.7 m.
T = "Texture/"
NODES = [
 dict(name="Halo", gen=1, life=100000, tex=T+"glow.png", scale=2.4, color=(255, 50, 0, 170)),
 dict(name="Core", gen=1, life=100000, tex=T+"glow.png", scale=0.95, color=(255, 170, 90, 255)),
 dict(name="HotSpot", gen=1, life=100000, tex=T+"glow.png", scale=0.45, color=(255, 235, 200, 255)),
 dict(name="Flames", gen="inf", every=1, life=(18, 32), detach=True, pos=((-0.1, 0.1),)*3,
      vel=((-0.012, 0.012), (0.015, 0.045), (-0.012, 0.012)), tex=T+"flame.png", scale=((0.9, 1.4), 0.2),
      color=((255, 140, 30, 255), (170, 10, 0, 255)), fadeout=10),
 dict(name="FlamesB", gen="inf", every=1, delay=1, life=(14, 26), detach=True, pos=((-0.15, 0.15),)*3,
      vel=((-0.02, 0.02), (0.01, 0.035), (-0.02, 0.02)), tex=T+"flame.png", scale=((0.7, 1.1), 0.15),
      color=((255, 90, 10, 255), (120, 5, 0, 255)), fadeout=8),
 dict(name="Embers", gen="inf", every=1, life=(40, 70), detach=True, pos=((-0.25, 0.25),)*3,
      vel=((-0.025, 0.025), (0.0, 0.04), (-0.025, 0.025)), gravity=(0, 0.0003, 0), tex=T+"glow.png",
      scale=((0.14, 0.3), 0.02), color=((255, 190, 60, 255), (255, 40, 0, 255)), fadeout=20),
 dict(name="Embers2", gen="inf", every=2, life=(30, 60), detach=True, pos=((-0.2, 0.2),)*3,
      vel=((-0.03, 0.03), (-0.01, 0.03), (-0.03, 0.03)), tex=T+"spark.png",
      scale=((0.2, 0.35), 0.03), color=((255, 220, 120, 255), (255, 60, 0, 255)), fadeout=20),
]
END = 120
LOOP = True
CARRIER = True

# Big dark-red fireball with a smoke wake. effects.json scale 0.9: core about 0.85 m, halo about 2 m.
T = "Texture/"
NODES = [
 dict(name="Halo", gen=1, life=100000, tex=T+"glow.png", scale=2.4, color=(230, 30, 0, 170)),
 dict(name="Core", gen=1, life=100000, tex=T+"glow.png", scale=0.95, color=(255, 160, 60, 255)),
 dict(name="HotSpot", gen=1, life=100000, tex=T+"glow.png", scale=0.5, color=(255, 240, 190, 255)),
 dict(name="Flames", gen="inf", every=1, life=(18, 32), detach=True, pos=((-0.12, 0.12),)*3,
      vel=((-0.012, 0.012), (0.015, 0.045), (-0.012, 0.012)), tex=T+"flame.png", scale=((1.0, 1.6), 0.25),
      color=((255, 150, 30, 255), (150, 10, 0, 255)), fadeout=10),
 dict(name="FlamesB", gen="inf", every=1, delay=1, life=(14, 26), detach=True, pos=((-0.18, 0.18),)*3,
      vel=((-0.02, 0.02), (0.01, 0.035), (-0.02, 0.02)), tex=T+"flame.png", scale=((0.8, 1.3), 0.15),
      color=((255, 80, 10, 255), (100, 5, 0, 255)), fadeout=8),
 dict(name="Smoke", gen="inf", every=2, life=(35, 55), detach=True, pos=((-0.15, 0.15),)*3,
      vel=((-0.008, 0.008), (0.008, 0.02), (-0.008, 0.008)), tex=T+"smoke.png", blend=1, scale=(0.8, 2.0),
      color=((70, 35, 25, 160), (30, 25, 25, 0)), fadeout=25, spin=(-1, 1)),
 dict(name="Embers", gen="inf", every=1, life=(30, 55), detach=True, pos=((-0.2, 0.2),)*3,
      vel=((-0.025, 0.025), (0.0, 0.035), (-0.025, 0.025)), tex=T+"glow.png",
      scale=((0.15, 0.3), 0.03), color=((255, 190, 60, 255), (255, 50, 0, 255)), fadeout=18),
]
END = 120
LOOP = True
CARRIER = True

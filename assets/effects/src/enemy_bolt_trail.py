# Purple enemy bolt. effects.json scale 0.45: core about 0.45 m, halo about 1.1 m.
T = "Texture/"
NODES = [
 dict(name="Halo", gen=1, life=100000, tex=T+"glow.png", scale=2.4, color=(150, 30, 255, 170)),
 dict(name="Core", gen=1, life=100000, tex=T+"glow.png", scale=0.95, color=(225, 150, 255, 255)),
 dict(name="HotSpot", gen=1, life=100000, tex=T+"glow.png", scale=0.45, color=(255, 240, 255, 255)),
 dict(name="Flames", gen="inf", every=1, life=(18, 32), detach=True, pos=((-0.1, 0.1),)*3,
      vel=((-0.012, 0.012), (0.015, 0.045), (-0.012, 0.012)), tex=T+"flame.png", scale=((0.9, 1.4), 0.2),
      color=((210, 110, 255, 255), (70, 0, 140, 255)), fadeout=10),
 dict(name="Wisps", gen="inf", every=1, delay=1, life=(14, 26), detach=True, pos=((-0.15, 0.15),)*3,
      vel=((-0.02, 0.02), (0.01, 0.035), (-0.02, 0.02)), tex=T+"flame.png", scale=((0.7, 1.1), 0.15),
      color=((170, 60, 255, 255), (50, 0, 110, 255)), fadeout=8),
 dict(name="Embers", gen="inf", every=1, life=(25, 50), detach=True, pos=((-0.12, 0.12),)*3,
      vel=((-0.02, 0.02), (0.0, 0.03), (-0.02, 0.02)), tex=T+"glow.png", scale=((0.15, 0.3), 0.03),
      color=((230, 160, 255, 255), (130, 30, 255, 255)), fadeout=15),
]
END = 120
LOOP = True
CARRIER = True

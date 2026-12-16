# Thin fast cyan-white streak with crackle. sizes at scale 1.0 (effects.json scale 1.4): core about 0.3 m, crackle reaches about 0.6 m.
T = "Texture/"
NODES = [
 dict(name="Halo", gen=1, life=100000, tex=T+"glow.png", scale=0.9, color=(60, 170, 255, 150)),
 dict(name="Core", gen=1, life=100000, tex=T+"glow.png", scale=0.32, color=(200, 245, 255, 255)),
 dict(name="HotSpot", gen=1, life=100000, tex=T+"glow.png", scale=0.16, color=(255, 255, 255, 255)),
 dict(name="Crackle", gen="inf", every=1, life=(5, 9), detach=True, pos=((-0.1, 0.1),)*3, spin=(-6, 6),
      tex=T+"streak.png", scale=((0.5, 0.9), 0.15), color=((230, 250, 255, 255), (60, 170, 255, 255)), fadeout=4),
 dict(name="Sparks", gen="inf", every=1, delay=1, life=(10, 18), detach=True, pos=((-0.08, 0.08),)*3,
      vel=((-0.025, 0.025),)*3, tex=T+"spark.png", scale=((0.12, 0.22), 0.02),
      color=((220, 250, 255, 255), (40, 140, 255, 255)), fadeout=8),
 dict(name="Wake", gen="inf", every=1, life=(12, 20), detach=True, pos=((-0.04, 0.04),)*3,
      tex=T+"glow.png", scale=(0.3, 0.05), color=((140, 220, 255, 200), (30, 100, 255, 0)), fadeout=8),
]
END = 120
LOOP = True
CARRIER = True

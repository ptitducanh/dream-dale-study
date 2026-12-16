# Looping fire and smoke. sizes at scale 1.0 (effects.json scale 1.5): flames about 1 m tall, smoke column about 2.5 m, glow about 2.5 m wide.
T = "Texture/"
NODES = [
 dict(name="Glow", gen=1, life=100000, tex=T+"glow.png", scale=2.4, color=(255, 110, 20, 50)),
 dict(name="Flames", gen="inf", every=1, life=(25, 42), pos=((-0.15, 0.15), (0.05, 0.2), (-0.15, 0.15)),
      vel=((-0.003, 0.003), (0.014, 0.028), (-0.003, 0.003)), tex=T+"flame.png", scale=((0.9, 1.3), 0.25),
      color=((255, 130, 25, 105), (170, 20, 0, 0)), fadeout=14),
 dict(name="FlamesB", gen="inf", every=2, delay=1, life=(20, 32), pos=((-0.1, 0.1), (0.05, 0.2), (-0.1, 0.1)),
      vel=((-0.002, 0.002), (0.012, 0.024), (-0.002, 0.002)), tex=T+"flame.png", scale=((0.6, 0.9), 0.15),
      color=((255, 170, 50, 100), (255, 80, 10, 0)), fadeout=10),
 dict(name="Embers", gen="inf", every=4, life=(40, 70), pos=((-0.15, 0.15), (0.2, 0.4), (-0.15, 0.15)),
      vel=((-0.006, 0.006), (0.008, 0.02), (-0.006, 0.006)), tex=T+"glow.png", scale=((0.06, 0.12), 0.02),
      color=((255, 200, 70, 255), (255, 60, 0, 255)), fadeout=25),
 dict(name="Smoke", gen="inf", every=5, life=(90, 130), pos=((-0.12, 0.12), (0.6, 0.8), (-0.12, 0.12)),
      vel=((-0.002, 0.004), (0.008, 0.016), (-0.002, 0.004)), tex=T+"smoke.png", blend=1, scale=(0.5, 1.8),
      color=((80, 75, 75, 60), (60, 60, 65, 0)), fadeout=60, fadein=15, spin=(-1, 1)),
]
END = 200
LOOP = True
CARRIER = False

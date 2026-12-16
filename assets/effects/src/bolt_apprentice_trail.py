# Orange fireball that follows a projectile. Spec units x effects.json scale 0.5: core about 0.5 m, halo about 1.2 m.
T = "Texture/"
NODES = [
 dict(name="Halo", gen=1, life=100000, tex=T+"glow.png", scale=2.4, color=(255, 90, 10, 170)),
 dict(name="Core", gen=1, life=100000, tex=T+"glow.png", scale=0.95, color=(255, 225, 140, 255)),
 dict(name="HotSpot", gen=1, life=100000, tex=T+"glow.png", scale=0.45, color=(255, 255, 255, 255)),
 dict(name="Flames", gen="inf", every=1, life=(18, 32), detach=True, pos=((-0.1, 0.1),)*3,
      vel=((-0.012, 0.012), (0.015, 0.045), (-0.012, 0.012)), tex=T+"flame.png", scale=((0.9, 1.4), 0.2),
      color=((255, 190, 50, 255), (210, 25, 0, 255)), fadeout=10),
 dict(name="FlamesB", gen="inf", every=1, delay=1, life=(14, 26), detach=True, pos=((-0.15, 0.15),)*3,
      vel=((-0.02, 0.02), (0.01, 0.035), (-0.02, 0.02)), tex=T+"flame.png", scale=((0.7, 1.1), 0.15),
      color=((255, 130, 20, 255), (160, 10, 0, 255)), fadeout=8),
 dict(name="Embers", gen="inf", every=1, life=(25, 50), detach=True, pos=((-0.12, 0.12),)*3,
      vel=((-0.02, 0.02), (0.0, 0.03), (-0.02, 0.02)), tex=T+"glow.png", scale=((0.15, 0.3), 0.03),
      color=((255, 200, 70, 255), (255, 60, 0, 255)), fadeout=15),
]
END = 120
LOOP = True
CARRIER = True

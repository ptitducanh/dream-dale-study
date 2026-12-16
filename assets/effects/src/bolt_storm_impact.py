# Electric spark burst, one shot. sizes at scale 1.0 (effects.json scale 1.5): flash about 2 m, sparks reach about 0.9 m.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=9, tex=T+"glow.png", scale=(1.6, 0.3), color=((240, 255, 255, 255), (60, 160, 255, 255)), fadeout=4),
 dict(name="Arcs", gen=7, every=0, life=(5, 10), pos=((-0.05, 0.05),)*3, spin=(-4, 4),
      tex=T+"streak.png", scale=((0.8, 1.4), 0.4), color=((240, 255, 255, 255), (60, 160, 255, 255)), fadeout=4),
 dict(name="Sparks", gen=16, every=0, life=(8, 18), vel=((-0.1, 0.1), (-0.06, 0.1), (-0.1, 0.1)),
      gravity=(0, -0.003, 0), tex=T+"spark.png", scale=((0.18, 0.35), 0.03),
      color=((230, 255, 255, 255), (40, 130, 255, 255)), fadeout=6),
 dict(name="Ring", gen=1, life=12, tex=T+"ring.png", scale=(0.2, 1.6), color=((150, 220, 255, 220), (40, 120, 255, 0)), fadeout=6),
]
END = 40
LOOP = False
CARRIER = False

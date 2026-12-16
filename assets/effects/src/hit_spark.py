# Melee and generic hit. effects.json scale 1.0: flash about 1.1 m, sparks reach about 0.7 m, gone in 0.4 s.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=8, tex=T+"glow.png", scale=(1.5, 0.3), color=((255, 245, 200, 255), (255, 120, 20, 255)), fadeout=5),
 dict(name="Sparks", gen=14, every=0, life=(10, 18), vel=((-0.06, 0.06), (-0.04, 0.08), (-0.06, 0.06)),
      gravity=(0, -0.004, 0), tex=T+"spark.png", scale=((0.3, 0.5), 0.04),
      color=((255, 250, 190, 255), (255, 110, 10, 255)), fadeout=6),
 dict(name="Glints", gen=8, every=0, life=(18, 28), vel=((-0.03, 0.03), (0.0, 0.05), (-0.03, 0.03)),
      gravity=(0, -0.002, 0), tex=T+"glow.png", scale=((0.1, 0.18), 0.01),
      color=((255, 210, 90, 255), (255, 70, 0, 255)), fadeout=10),
]
END = 40
LOOP = False
CARRIER = False

# Gold sparkle on pickup. effects.json scale 1.0: about 0.9 m across, 0.5 s.
T = "Texture/"
NODES = [
 dict(name="Flash", gen=1, life=10, tex=T+"glow.png", scale=(0.9, 0.2), color=((255, 235, 150, 255), (255, 170, 30, 255)), fadeout=6),
 dict(name="Stars", gen=9, every=0, life=(22, 36), vel=((-0.02, 0.02), (0.004, 0.03), (-0.02, 0.02)),
      gravity=(0, -0.0004, 0), tex=T+"star.png", scale=((0.3, 0.5), 0.05),
      color=((255, 245, 180, 255), (255, 190, 40, 255)), fadeout=14, spin=(-4, 4)),
 dict(name="Motes", gen=10, every=0, life=(20, 34), vel=((-0.03, 0.03), (0.0, 0.035), (-0.03, 0.03)),
      tex=T+"glow.png", scale=((0.1, 0.18), 0.02), color=((255, 220, 100, 255), (255, 150, 20, 255)), fadeout=12),
]
END = 50
LOOP = False
CARRIER = False

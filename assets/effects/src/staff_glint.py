# Looping gold glint on a staff pickup. sizes at scale 1.0 (effects.json scale 2.0): glints about 0.3 m within 0.4 m of the origin.
T = "Texture/"
NODES = [
 dict(name="Aura", gen=1, life=100000, tex=T+"glow.png", scale=0.9, color=(255, 200, 70, 50)),
 dict(name="Glint", gen="inf", every=12, life=(30, 44), pos=((-0.3, 0.3), (-0.45, 0.45), (-0.3, 0.3)),
      tex=T+"star.png", scale=((0.15, 0.25), (0.4, 0.55)), color=((255, 250, 200, 255), (255, 210, 80, 255)),
      fadein=12, fadeout=18, spin=(-1, 1)),
 dict(name="Motes", gen="inf", every=8, life=(40, 60), pos=((-0.25, 0.25), (-0.3, 0.0), (-0.25, 0.25)),
      vel=((-0.002, 0.002), (0.004, 0.012), (-0.002, 0.002)), tex=T+"glow.png", scale=((0.08, 0.14), 0.02),
      color=((255, 225, 120, 255), (255, 170, 40, 255)), fadein=10, fadeout=25),
]
END = 120
LOOP = True
CARRIER = False

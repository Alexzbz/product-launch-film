"""Calibration shot only. Replace the geometry, timing, palette and mix for each film."""
from geometry import *
import sound as mix

SECONDS = 4
BG, SHELL, KNOB, ACCENT = 0xf7f6f2, 0x20232a, 0xabb3bb, 0xff6030
CONTACT = 2.42

def render(t):
    # A dial descends into its seat, turns and clicks at three detents.
    lift = 1-ease((t-.65)/(CONTACT-.65))
    clicks = sum(ease((t-CONTACT-.15-j*.29)/.21) for j in range(3))
    turn = clicks*pi/6
    rise = soft(t/2.55)
    init(116+128*rise-22*soft((t-2.65)/1.35), 1.17-.64*rise,
         -.52+.76*soft(t/4), 960, 806-186*rise, BG)
    pose(0,0,0,0)
    box(0,0,148,104,-7,7,0x111319,15,2)
    box(0,0,149,105,-1,9,SHELL,15,2)
    disc(0,0,39,8,1,0x101116)
    rim(0,0,38,38,9,1.4,2,KNOB)
    for j in range(25):
        a=(j-12)*pi/16
        pose(0,0,0,a)
        box(0,-43,.82,5 if j%4==0 else 2.6,8,.14,ACCENT if j==0 else KNOB,.38,.06)
    height=9+39*lift
    pose(0,0,height,turn)
    disc(0,0,34,0,14,KNOB,1.4,.62)
    for j in range(108):
        pose(0,0,height,turn+j*pi/54)
        box(0,-33.91,.73,.63,1.7,10.6,0x787e87,.29,.18)
    pose(0,0,height,turn)
    disc(0,0,32.2,14,.65,SHELL,.31)
    rim(0,0,30.8,30.8,14.65,.12,.23,KNOB,.04)
    box(0,-24,2.5,10,14.66,.44,ACCENT,1.2,.2)
    return snap(t,-.68+1.36*soft(t/3.9))

def soundtrack(path):
    mix.start(SECONDS)
    for k,m in enumerate([50,57,62,65,69]):
        mix.string(.02*k,m,3.85,.038,-.6+.3*k)
    mix.sw(1.10,1.39,.18)
    mix.impact(CONTACT,38,.83)
    for j in range(3):
        t=CONTACT+.34+.29*j
        mix.clack(t,470+j*130,.21)
        mix.note(t,[69,72,77][j],.62,.135,.24*(-1)**j,3)
    mix.save(path)

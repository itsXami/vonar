# Where everything on the front plate is, in points of the 1240 x 800 window; Source/ui/Skin.h holds the same places.
# disp: displays x y w h. knobs: x y diameter, colour of the cap. keys: x y w h, has a lamp. faders: x y (top of the slot) h.
# loose: knobs that the plugin draws itself, because their number changes.
W,H=1240,800
COL=dict(teal=(.03,.33,.29),orange=(.72,.20,.035),green=(.16,.40,.09),violet=(.24,.17,.55),yellow=(.74,.47,.05))   # linear light
LOOK=dict(body=((.0022,.0023,.0027),.5,0),spec=.2,kb=(.052,.053,.056),key=(.026,.027,.030),lamp=(255,92,30))
HEAD=[(730,24,40,42,0),(778,24,40,42,0)]+[(838+j*93,24,85,42,j<3) for j in range(4)]
ROW=[(108+180*j,676,96,'yellow') for j in range(4)]+[(1112,676,96,None)]
NAME,OUT=(250,22,470,46),(760,630,250,110)
V={}
osc=[92,282]; four=[(1112,302+34*j,92,28,1) for j in range(4)]
V['synth']=dict(LOOK,loose=[],
 disp=[NAME]+[(36,y+22,236,132) for y in osc]+[(640,114,236,132),(640,304,236,132)]+[(x,496,110,72) for x in (36,290)]+[(1112,490,92,86),OUT],
 knobs=[(328,y+72,76,'teal') for y in osc]+[(408+j*62,y+(38,118)[r],38,None) for y in osc for r in (0,1) for j in range((4,3)[r])]
  +[(938,164,76,'orange')]+[(1022+j*74,130,38,None) for j in range(3)]+[(1022+j*74,210,38,None) for j in range(2)]
  +[(x+k,516,38,'violet') for x in (36,290) for k in (146,208)]+[(566+j*57,516,38,None) for j in range(10)]+ROW,
 keys=HEAD+[(566,y+104,62,28,1) for y in osc]+four, faders=[(918+46*j,296,104) for j in range(4)])
V['mod']=dict(LOOK,loose=[],
 disp=[NAME]+[(36,y+22,236,132) for y in osc]+[(36,496,236,86),(640,114,564,468),OUT],
 knobs=[(x,y+76,76,'violet') for y in osc for x in (334,444)]+ROW,
 keys=HEAD+[(506,y+k,104,30,1) for y in osc for k in (38,78)], faders=[(326+62*j,478,86) for j in range(4)])
V['fx']=dict(LOOK,disp=[NAME,(36,92,1168,276),OUT],knobs=ROW,loose=[(620,496,62,None)],
 keys=HEAD+[(38+117*j,386,111,40,1) for j in range(10)],faders=[])

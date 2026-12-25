import numpy as np, math
from PIL import Image,ImageDraw,ImageFont
import os; V=os.path.abspath(os.path.join(os.path.dirname(__file__),'../../..')); SC=1.5; SS=2; K=SC*SS
C=dict(text=(232,236,232),dim=(140,148,146),faint=(92,100,99),track=(44,50,50),sheet=(22,24,25),edge=(52,57,58),button=(38,42,43),raised=(50,55,56),well=(13,15,16),osc=(74,214,190),filter=(255,150,70),env=(140,214,96),mod=(170,150,255),macro=(246,196,72),soft=(150,150,144))
class M:
    def __init__(s,page): s.base=Image.open(f'{V}/docs/ui-{page}.png').convert('RGB'); s.new()
    def new(s): s.im=Image.new('RGBA',(s.base.width*SS,s.base.height*SS),(0,0,0,0)); s.d=ImageDraw.Draw(s.im)
    def flat(s): a=s.im.resize(s.base.size,Image.LANCZOS); s.base.paste(a,(0,0),a); s.new()
    def clear(s,x,y,w,h):   # wipe the inside of a display, keeping its own shading
        a=np.asarray(s.base).astype(float); X0,Y0,X1,Y1=[round(v*SC) for v in (x,y,x+w,y+h)]
        c=[a[yy-2:yy+2,xx-2:xx+2].mean((0,1)) for yy in(Y0,Y1) for xx in(X0,X1)]
        u=np.linspace(0,1,X1-X0)[None,:,None]; v=np.linspace(0,1,Y1-Y0)[:,None,None]
        b=a.copy(); b[Y0:Y1,X0:X1]=(c[0]*(1-u)+c[1]*u)*(1-v)+(c[2]*(1-u)+c[3]*u)*v+np.random.default_rng(1).normal(0,.5,(Y1-Y0,X1-X0,1)); s.base=Image.fromarray(b.clip(0,255).round().astype('uint8'))
    def f(s,z,b): return ImageFont.truetype(f"{V}/resources/fonts/Barlow-{'SemiBold' if b else 'Medium'}.ttf",round(z*K))
    def w(s,q,z=14,b=0): return s.d.textlength(q,font=s.f(z,b))/K
    def t(s,x,y,q,c='text',z=14,b=0,a='ls'): s.d.text((x*K,y*K),q,font=s.f(z,b),fill=C.get(c,c) if isinstance(c,str) else c,anchor=a)
    def line(s,p,c,w=1.5): s.d.line([(x*K,y*K) for x,y in p],fill=C.get(c) if isinstance(c,str) else c,width=max(1,round(w*K)),joint='curve')
    def rect(s,x,y,w,h,c,r=0,o=None): s.d.rounded_rectangle((x*K,y*K,(x+w)*K-1,(y+h)*K-1),r*K,fill=C[c] if isinstance(c,str) else c,outline=C.get(o),width=round(K) if o else 0)
    def dot(s,x,y,r,c,o=None,w=2): s.d.ellipse(((x-r)*K,(y-r)*K,(x+r)*K,(y+r)*K),fill=C[c] if isinstance(c,str) else c,outline=C.get(o),width=round(w*K) if o else 0)
    def poly(s,p,c):
        l=Image.new('RGBA',s.im.size,(0,0,0,0)); ImageDraw.Draw(l).polygon([(x*K,y*K) for x,y in p],fill=c); s.im.alpha_composite(l); s.d=ImageDraw.Draw(s.im)
    def chev(s,x,y,c='dim'): s.line([(x,y-2),(x+4,y+2),(x+8,y-2)],c,1.5)
    def grip(s,x,y,c='mod'): s.dot(x,y,7.5,(*C[c],50)); s.dot(x,y,4.2,c)
    def star(s,x,y,on,r=6):
        p=[(x+math.sin(i*math.pi/5)*(r if i%2==0 else r*.45),y-math.cos(i*math.pi/5)*(r if i%2==0 else r*.45)) for i in range(11)]
        if on: s.poly(p,(*C['macro'],255))
        else: s.line(p,'faint',1.2)
    def button(s,x,y,w,h,q,on=0,off=0): s.rect(x,y,w,h,'text' if on else 'button',3); s.t(x+w/2,y+h/2,q,(20,22,22) if on else 'faint' if off else 'text',14,1,'mm')
    def dice(s,x,y,c='dim'): s.d.rounded_rectangle(((x-7)*K,(y-7)*K,(x+7)*K,(y+7)*K),2.6*K,outline=C[c],width=round(1.5*K)); [s.dot(x+a,y+b,1.3,c) for a,b in((-3,-3),(3,-3),(0,0),(-3,3),(3,3))]
# --- shapes
def curve(pts,x):   # points (x,y,bend): straight or bent pieces, as in the editor
    for (a,ya,b1),(b,yb,_) in zip(pts,pts[1:]):
        if a<=x<=b and b>a: u=(x-a)/(b-a); u=u if abs(b1)<.01 else (math.exp(b1*u)-1)/(math.exp(b1)-1); return ya+(yb-ya)*u
    return pts[-1][1]
GATE=[(0,1,-3),(.125,.12,0),(.125,.85,-3),(.25,.05,0),(.25,1,-3),(.5,.0,0),(.5,.7,-2),(.625,.2,0),(.625,.95,3),(.75,.35,0),(.75,.35,-2.5),(1,0,0)]
def wave(k,q,n=220):
    x=np.arange(n)/(n-1)
    if k==0: y=np.sin(2*np.pi*x+2.2*q*np.sin(4*np.pi*x))+.35*np.sin(6*np.pi*x)*q
    else: y=np.sin(2*np.pi*x)
    return x,y/np.abs(y).max()
def flatwave(m,x,y,w,h,k,q,c,txt,name):
    X,Y=wave(k,q); mid=y+h/2; m.line([(x,mid),(x+w,mid)],'track',1)
    P=[(x+w*a,mid-b*h*.46) for a,b in zip(X,Y)]; m.poly(P+[(x+w,mid),(x,mid)],(*C[c],34)); m.line(P,c,2.2)
def shape(m,x,y,w,h,pts,c='mod',wd=2,fill=34,n=600):
    P=[(x+w*i/n,y+h*(1-curve(pts,i/n))) for i in range(n+1)]; m.poly(P+[(x+w,y+h),(x,y+h)],(*C[c],fill)); m.line(P,c,wd)
def header(m,name='Velvet Rope Bass',fav=True):
    m.clear(258,28,454,34); m.flat(); m.star(275,46,fav,7); m.t(292,52,name,'text',20,1); m.t(594,51,'Bass   dark','dim',14.5,0,'rs'); m.chev(604,46)
    m.dice(645,46); m.t(658,51,'Vary','text',14.5); m.line([(626,32),(626,60)],'track',1); 
def osc(m):
    for i,y in enumerate((114,304)):
        m.clear(42,y+6,224,120); m.flat()
        flatwave(m,48,y+34,212,76,i,.3,['osc','dim'][i],'',0); m.t(48,y+21,['FM Bass','Basic Shapes'][i],'text',14); m.chev([108,144][i],y+17); m.t(260,y+21,['10 / 32','1 / 32'][i],'dim',12,0,'rs')
def lfos(m,sel=GATE):
    for i,x in enumerate((36,290)):
        m.clear(x+5,501,100,62); m.flat()
        if i==0: shape(m,x+10,520,90,40,sel,wd=1.8)
        else: m.line([(x+10+90*j/100,540-19*math.sin(4*math.pi*j/100)) for j in range(101)],'mod',1.8)
        m.t(x+10,514,['Drawn','Sine'][i],'dim',13); m.chev([90,332][i],510); m.grip(x+98,479)
def ring(m,cx,cy,r,v,a,c='mod'):   # what moves this knob, as an arc round it
    A=lambda q:-225+270*q; b=(cx-r)*K,(cy-r)*K,(cx+r)*K,(cy+r)*K; m.d.arc(b,A(max(0,min(v,v+a))),A(min(1,max(v,v+a))),fill=C[c],width=round(3.2*K))
def save(m,f): m.flat(); m.base.save(f)

# 1 the Synth page: flat waves, a drawn LFO, and a connection on its way to the Cutoff knob
m=M('snapshot'); header(m); osc(m); lfos(m)
ring(m,938,164,45,.55,.32); 
P=[(134+ (905-134)*u, 479+(196-479)*u-70*math.sin(math.pi*u)) for u in np.linspace(0,1,80)]; m.line(P,(*C['mod'],210),2.2); m.dot(905,196,6,'mod'); 
m.rect(752,206,124,28,'sheet',4,'edge'); m.t(763,225,'LFO 1 to Cutoff','text',14); save(m,'1-synth.png')

# 2 the LFO opened large
m=M('snapshot'); header(m); osc(m); lfos(m); m.flat()
m.rect(36,76,1168,516,'sheet',4,'edge'); y=92
m.button(52,y,72,30,'LFO 1',1); m.button(130,y,72,30,'LFO 2')
m.button(884,y,58,30,'Undo'); m.button(948,y,58,30,'Redo',off=1); m.button(1012,y,58,30,'Clear'); m.button(1112,y,76,30,'Close')
gx,gy,gw,gh=52,136,1136,300; m.rect(gx,gy,gw,gh,'well',3)
for i in range(1,16): m.line([(gx+10+(gw-20)*i/16,gy),(gx+10+(gw-20)*i/16,gy+gh)],(52,60,60,255) if i%4==0 else (30,34,35,255),1)
for i in range(1,4): m.line([(gx,gy+14+(gh-28)*i/4),(gx+gw,gy+14+(gh-28)*i/4)],(30,34,35,255),1)
ix,iy,iw,ih=gx+10,gy+14,gw-20,gh-28
shape(m,ix,iy,iw,ih,GATE,wd=2.6,fill=40,n=2400)
for a,b,_ in GATE: m.dot(ix+iw*a,iy+ih*(1-b),5.5,'well','mod',2.2)
for (a,_,q),(b,_,_) in zip(GATE,GATE[1:]):
    if b-a>.01: u=(a+b)/2; m.dot(ix+iw*u,iy+ih*(1-curve(GATE,u)),3,'mod')
m.dot(ix+iw*.25,iy+ih*(1-1),8,'text'); m.line([(ix+iw*.41,gy),(ix+iw*.41,gy+gh)],(232,236,232,150),1.4)
m.t(52,460,'Click to add a point, drag to move it, double-click to remove it. The small dots bend the line.','dim',14)
m.t(52,489,'Shapes','dim',14)
SH=[('Fall',[(0,1,0),(1,0,0)]),('Pump',[(0,0,-3),(.6,1,0),(1,1,0)]),('Gate',[(0,1,0),(.5,1,0),(.5,0,0),(1,0,0)]),('Triplet',[(0,1,-2),(.333,0,0),(.333,1,-2),(.666,0,0),(.666,1,-2),(1,0,0)]),('Stairs',[(0,.25,0),(.25,.25,0),(.25,.5,0),(.5,.5,0),(.5,.75,0),(.75,.75,0),(.75,1,0),(1,1,0)]),('Swell',[(0,0,2),(.5,1,-2),(1,0,0)])]
for i,(n,p) in enumerate(SH): x=52+i*96; m.rect(x,500,88,72,'button',3); shape(m,x+10,509,68,34,p,wd=1.6,fill=24,n=200); m.t(x+44,564,n,'text',13,0,'ms')
for i,(n,v) in enumerate((('Grid','1/16'),('Rate','1 bar'),('Depth','100 %'))): x=660+i*104; m.t(x,489,n,'dim',14); m.rect(x,500,94,32,'well',3); m.t(x+11,521,v,'text',14); m.chev(x+76,516)
for i,(n,on) in enumerate((('Sync',1),('Retrigger',1),('Play once',0))): m.button(980+[0,62,150][i],500,[56,82,58+0][i] if i<2 else 58,32,n if i<2 else 'Once',on)
save(m,'2-lfo.png')

# 3 the list with favourites
from json import load
m=M('snapshot'); header(m); osc(m); lfos(m); m.flat(); m.rect(36,76,1168,516,'sheet',4,'edge')
m.rect(52,90,180,30,'well',3); m.t(62,110,'Search','dim',14)
x=248
for i,q in enumerate(('All moods','Soft','Medium','Sad','Dark','Aggressive')): w=m.w(q,14,1)+26; m.button(x,90,w,30,q,i==0); x+=w+6
m.t(x+14,110,'All tags','text',14); m.chev(x+68,105); m.button(1112,90,76,30,'Close')
CAT=[('Favourites',8),('All sounds',328),('Bass',52),('Lead',35),('Guitar',33),('Pluck',30),('Keys',54),('Bell',17),('Pad',19),('Strings',14),('Brass',11),('Woodwind',8),('Arp',13),('Drums',32),('FX',10),('My presets',0)]
for i,(n,c) in enumerate(CAT):
    y=134+i*25.5
    if i==0: m.rect(52,y,180,24,'raised',3); m.star(66,y+12,1,5.5)
    m.t(80 if i==0 else 62,y+17,n,'faint' if c==0 else 'text',14,i==0); m.t(222,y+17,str(c),'dim',13,0,'rs')
F=[('Velvet Rope Bass','Bass'),('Trap 808 Punch','Bass'),('Sliding 808','Bass'),('Future House Bass','Bass'),('Festival Sync Lead','Lead'),('Acid Scream Lead','Lead'),('Night Drive Arp','Arp'),('Emo Saw Lead','Lead')]
for i,(n,c) in enumerate(F):
    x=248+(i%4)*234; y=134+(i//4)*28
    if i==0: m.rect(x,y,228,26,'text',3)
    m.star(x+14,y+13,1,5.5); m.t(x+28,y+18,n,(20,22,22) if i==0 else 'text',14,i==0); m.t(x+218,y+18,c,'faint' if i==0 else 'dim',12.5,0,'rs')
m.t(248,573,'Click a star to add or remove a sound. Your favourites stay after an update.','dim',14); save(m,'3-favourites.png')

# 4 eight versions of one sound
m=M('snapshot'); header(m); osc(m); lfos(m); m.flat(); m.rect(36,76,1168,516,'sheet',4,'edge')
m.t(54,113,'Versions of Velvet Rope Bass','text',18,1); m.button(936,92,92,30,'New eight'); m.button(1034,92,72,30,'Undo'); m.button(1112,92,76,30,'Close')
r=np.random.default_rng(8)
for i in range(9):
    x=52+(i%3)*381; y=136+(i//3)*124; on=i==4; m.rect(x,y,374,116,'raised' if on else 'button',4,'text' if on else None)
    m.t(x+14,y+25,'Original' if i==0 else f'Version {i}','text',15,1); m.star(x+356,y+20,on,6)
    n=360; T=np.arange(n)/n; a=r.uniform(.2,1.6) if i else .8; b=r.uniform(.0,.5) if i else .2; h=r.integers(2,6) if i else 3
    Y=np.sin(2*np.pi*4*T+a*np.sin(2*np.pi*4*T*2))+b*np.sin(2*np.pi*4*T*h+i); Y=Y/np.abs(Y).max()*np.exp(-T*r.uniform(.3,2)); m.line([(x+14+346*u,y+70-32*v) for u,v in zip(T,Y)],'osc' if on or i==0 else 'dim',1.7)
m.t(52,530,'How different','dim',14); m.rect(152,523,200,4,'track',2); m.rect(152,523,80,4,'text',2); m.rect(229,516,6,18,'text',2); m.t(364,530,'40 %','text',14)
m.t(52,568,'Click a version and play the keyboard to hear it. Save keeps it in My presets.','dim',14); save(m,'4-versions.png')

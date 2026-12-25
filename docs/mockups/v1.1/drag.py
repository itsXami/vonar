import re
src=open('mock.py').read(); src=src[:src.index('# 1 the Synth page')].replace('SC=1.5; SS=2','SC=3; SS=1.5')
exec(src)
class B(M):
    def __init__(s): s.base=Image.open('big.png').convert('RGB'); s.new()
    def new(s): s.im=Image.new('RGBA',(round(s.base.width*SS),round(s.base.height*SS)),(0,0,0,0)); s.d=ImageDraw.Draw(s.im)
def head(m): m.clear(258,28,454,34); m.flat(); m.star(275,46,1,7); m.t(292,52,'Velvet Rope Bass','text',20,1); m.t(684,51,'Bass   dark','dim',14.5,0,'rs'); m.chev(694,46)
T=[(328,164,43),(328,354,43),(938,164,43)]+[(408+62*i,r+38,23.5) for r in(92,282) for i in range(3)]+[(1022,130,23.5),(1096,130,23.5),(1096,210,23.5)]+[(566+57*i,516,23.5) for i in(0,2,3)]
def arc(m,x,y,r,a0,a1,c,w):
    A=lambda q:-225+270*q; m.d.arc(((x-r)*K,(y-r)*K,(x+r)*K,(y+r)*K),A(a0),A(a1),fill=c,width=round(w*K))
def dial(m,x,y,r,v):   # the small amount control
    m.dot(x,y,r+2.2,(12,13,14,255)); m.dot(x,y,r,(38,34,56,255)); arc(m,x,y,r,0,1,(74,66,110,255),r*.3); arc(m,x,y,r,min(.5,.5+v/2),max(.5,.5+v/2),(*C['mod'],255),r*.3)
def pill(m,x,y,q): w=m.w(q,14)+22; m.rect(x,y,w,28,'sheet',4,'edge'); m.t(x+11,y+19,q,'text',14)
def base():
    m=B(); head(m); osc(m); lfos(m); return m
# while dragging: every knob that can be moved is ringed, the one under the mouse is lit; no line
m=base()
for x,y,r in T:
    hot=(x,y)==(938,164); arc(m,x,y,r+(3 if hot else 1),0,1,(*C['mod'],255 if hot else 120),3.4 if hot else 1.6)
m.dot(955,185,15,(*C['mod'],60)); m.dot(955,185,8.5,(*C['mod'],255)); pill(m,972,184,'LFO 1 to Cutoff'); m.flat(); a=m.base
# after: arc, small control, and the place where the value is right now
m=base(); v=.55; arc(m,938,164,46,v,v+.32,(*C['mod'],255),3.4)
q=math.radians(-225+270*(v+.2)); m.dot(938+46*math.cos(q),164+46*math.sin(q),4.2,'text'); dial(m,985,206,8,.32); m.flat(); b=m.base.copy()
m=base(); v=.55; arc(m,938,164,46,v,v+.45,(*C['mod'],255),3.4)
q=math.radians(-225+270*(v+.12)); m.dot(938+46*math.cos(q),164+46*math.sin(q),4.2,'text'); dial(m,985,206,8,.6); pill(m,1000,196,'+60 %'); m.flat(); c=m.base
b.resize((1860,1200),Image.LANCZOS).save('drag-after-full.png')
W=1860; full=a.crop((0,78*3,1240*3,596*3)).resize((W,round(518*1.5)),Image.LANCZOS)
box=(868*3,96*3,1064*3,252*3); cw=(W-40)//3; ch=round(cw*156/196)
o=Image.new('RGB',(W,full.height+60+60+ch+20),(16,17,18)); d=ImageDraw.Draw(o); f=ImageFont.truetype(f'{V}/resources/fonts/Barlow-SemiBold.ttf',26)
d.text((20,16),'1. Ciągniesz kropkę LFO: wszystkie pasujące gałki dostają obwódkę, bez kreski',font=f,fill=C['text']); o.paste(full,(0,60)); y=60+full.height
for i,(im,t) in enumerate(((a,'2. Najeżdżasz na gałkę'),(b,'3. Puszczasz: łuk i małe kółko'),(c,'4. Kółkiem ustawiasz siłę'))):
    x=i*(cw+20); d.text((x+(20 if i==0 else 0),y+14),t,font=f,fill=C['text']); o.paste(im.crop(box).resize((cw,ch),Image.LANCZOS),(x,y+60))
o.save('5-drag.png'); print(o.size)

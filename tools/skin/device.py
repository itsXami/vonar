# Renders the front plate of Vonar as pictures for the plugin, with Blender as a Python module (pip install bpy):
#   device.py <scale> <samples> <out.png> <page> <mode> [x y w h]
# page: synth, mod or fx. mode: plate (everything that never moves, lamps off), lit (lamps on), parts (with the moving
# caps of the faders and the knobs of the effects). See make.py for how the plugin's files are made of them.
import bpy,bmesh,math,sys,os
from mathutils import Vector
SC=float(sys.argv[1]); SPP=int(sys.argv[2]); OUT=sys.argv[3]; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); HERE=os.path.dirname(os.path.abspath(__file__))
from layout import V,W,H,COL; D=V[sys.argv[4]]; MODE=sys.argv[5]; U=.01
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
pos=lambda x,y:((x-W/2)*U,(H/2-y)*U)
def rr(cx,cy,w,h,r,n=10):
    r=max(.0005,min(r,w/2,h/2)); o=[]
    for (sx,sy,a) in((1,1,0),(-1,1,90),(-1,-1,180),(1,-1,270)):
        for i in range(n+1):
            t=math.radians(a+90*i/n); o.append((cx+sx*(w/2-r)+r*math.cos(t),cy+sy*(h/2-r)+r*math.sin(t)))
    return o
def obj(name,bm,mat,smooth=True,ang=40):
    me=bpy.data.meshes.new(name); bm.normal_update(); bm.to_mesh(me); bm.free(); ob=bpy.data.objects.new(name,me); sc.collection.objects.link(ob); me.materials.append(mat)
    if smooth:
        for f in me.polygons: f.use_smooth=True
        me.set_sharp_from_angle(angle=math.radians(ang))
    return ob
def loops(bm,rings,cap=True):
    L=[[bm.verts.new(p) for p in r] for r in rings]
    for a,b in zip(L,L[1:]):
        n=len(a)
        for i in range(n): bm.faces.new((a[i],a[(i+1)%n],b[(i+1)%n],b[i]))
    if cap: bm.faces.new(L[-1])
    return L
def block(x,y,w,h,r,z0,z1,bev,mat,crown=0,name='b'):
    cx,cy=pos(x+w/2,y+h/2); w,h,r,bev=w*U,h*U,r*U,bev*U; R=[]
    prof=[(0,z0)]+[(bev*(1-math.cos(math.radians(a))),z1-bev+bev*math.sin(math.radians(a))) for a in range(0,91,10)]
    for i,z in prof: R.append([(a,b,z) for a,b in rr(cx,cy,w-2*i,h-2*i,max(r-i,.004))])
    m=min(w,h)/2
    for k in range(1,9 if crown else 1):
        i=bev+(m-bev)*k/8.5; R.append([(a,b,z1+crown*(1-(1-(k/8.5))**2)) for a,b in rr(cx,cy,w-2*i,h-2*i,max(r-i,.004))])
    bm=bmesh.new(); loops(bm,R); return obj(name,bm,mat,ang=60)
def lathe(x,y,prof,mat,n=160,teeth=0,depth=0,rot=0,name='k'):
    cx,cy=pos(x,y); R=[]
    for r,z,kn in prof:
        R.append([(cx+(r-(depth*(.5+.5*math.cos(teeth*2*math.pi*i/n)) if kn else 0))*math.cos(2*math.pi*i/n),cy+(r-(depth*(.5+.5*math.cos(teeth*2*math.pi*i/n)) if kn else 0))*math.sin(2*math.pi*i/n),z) for i in range(n)])
    bm=bmesh.new(); loops(bm,R); return obj(name,bm,mat,ang=35)
# ---------------------------------------------------------------- materials
def blank():   # nothing is printed: the plugin draws all texts itself, sharp at every size
    im=bpy.data.images.get('blank') or bpy.data.images.new('blank',4,4,alpha=True); im.generated_color=(0,0,0,0); return im
def mat(name,col,rough,metal=0,bump=None,printed=False,sss=0,coat=0):
    m=bpy.data.materials.new(name); m.use_nodes=True; t=m.node_tree; b=t.nodes['Principled BSDF']; N=t.nodes.new; L=t.links.new
    b.inputs['Base Color'].default_value=(*col,1); b.inputs['Roughness'].default_value=rough; b.inputs['Metallic'].default_value=metal
    if sss: b.inputs['Subsurface Weight'].default_value=sss; b.inputs['Subsurface Radius'].default_value=(.12,.08,.05); b.inputs['Subsurface Scale'].default_value=.6
    if coat: b.inputs['Coat Weight'].default_value=coat
    g=N('ShaderNodeNewGeometry')
    if printed:
        mp=N('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(1/(W*U),1/(H*U),0); mp.inputs['Location'].default_value=(.5,.5,0); L(g.outputs['Position'],mp.inputs['Vector'])
        im=N('ShaderNodeTexImage'); im.image=blank(); im.extension='CLIP'; L(mp.outputs[0],im.inputs[0])
        mx=N('ShaderNodeMix'); mx.data_type='RGBA'; mx.inputs[6].default_value=(*col,1); L(im.outputs['Color'],mx.inputs[7]); L(im.outputs['Alpha'],mx.inputs[0]); L(mx.outputs[2],b.inputs['Base Color'])
    if bump:
        sc1,st,dist=bump; no=N('ShaderNodeTexNoise'); no.inputs['Scale'].default_value=sc1; no.inputs['Detail'].default_value=3; L(g.outputs['Position'],no.inputs['Vector'])
        bu=N('ShaderNodeBump'); bu.inputs['Strength'].default_value=st; bu.inputs['Distance'].default_value=dist; L(no.outputs[0],bu.inputs['Height']); L(bu.outputs[0],b.inputs['Normal'])
        # wear: the gloss is never the same everywhere
        n2=N('ShaderNodeTexNoise'); n2.inputs['Scale'].default_value=.9; n2.inputs['Detail'].default_value=5; L(g.outputs['Position'],n2.inputs['Vector'])
        mr=N('ShaderNodeMapRange'); mr.inputs[3].default_value=rough-.07; mr.inputs[4].default_value=rough+.09; L(n2.outputs[0],mr.inputs[0]); L(mr.outputs[0],b.inputs['Roughness'])
    return m
def glow(name,col,s):
    m=bpy.data.materials.new(name); m.use_nodes=True; t=m.node_tree; t.nodes.clear(); e=t.nodes.new('ShaderNodeEmission'); o=t.nodes.new('ShaderNodeOutputMaterial'); e.inputs[0].default_value=(*col,1); e.inputs[1].default_value=s; t.links.new(e.outputs[0],o.inputs[0]); return m
lin=lambda c:tuple((v/255)**2.2 for v in c)
BODY=mat('body',*D['body'],(34,.28,.012),True)
BODY.node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value=D['spec']
KEYM=mat('key',D['key'],.45,0,(80,.06,.004),True,.1); BLK=mat('black',(.008,.008,.009),.6); LIT=glow('lit',lin(D['lamp']),1.6)
KB=mat('kb',D['kb'],.36,0,(90,.05,.003)); CAP={n:mat('c'+n,c,.38,0,(90,.04,.003)) for n,c in COL.items()}
INKW=mat('iw',(.85,.84,.80),.45)
holes=[]
def hole(x,y,w,h,r): holes.append((x,y,w,h,r))
for x,y,w,h in D['disp']: hole(x,y,w,h,6)
for x,y,w,h,lamp in D['keys']: hole(x-2,y-2,w+4,h+4,5)
for x,y,h in D['faders']: hole(x-3.5,y,7,h,2)
bm=bmesh.new(); edges=[]
def ring(p,z): 
    v=[bm.verts.new((a,b,z)) for a,b in p]; e=[bm.edges.new((v[i],v[(i+1)%len(v)])) for i in range(len(v))]; edges.extend(e); return v
b0=.05
out=ring(rr(0,0,W*U-2*b0,H*U-2*b0,.01,1),0)
rings=[]
for x,y,w,h,r in holes:
    cx,cy=pos(x+w/2,y+h/2); c=.010;   # neighbouring openings must not touch
    rings.append((cx,cy,w*U,h*U,r*U,ring(rr(cx,cy,w*U+2*c,h*U+2*c,r*U+c),0)))
from mathutils.geometry import delaunay_2d_cdt as cdt   # exact triangulation, however many openings the plate has
vs=list(bm.verts); ix={v:k for k,v in enumerate(vs)}; co=[Vector((v.co.x,v.co.y)) for v in vs]; ed=[(ix[e.verts[0]],ix[e.verts[1]]) for e in edges]
nv,ne,nf,ov,oe,of=cdt(co,ed,[],1,1e-6); back=[vs[o[0]] for o in ov]
def inside(p):   # of an opening; its corners are round
    for cx,cy,w,h,r,_ in rings:
        dx,dy=abs(p.x-cx)-w/2-c+r+c,abs(p.y-cy)-h/2-c+r+c
        if math.hypot(max(dx,0),max(dy,0))+min(max(dx,dy),0)<r+c-1e-4: return True
    return False
for f in nf:
    mid=(nv[f[0]]+nv[f[1]]+nv[f[2]])/3
    if not inside(mid) and len({back[k] for k in f})==3: bm.faces.new([back[k] for k in f])
area=lambda v:abs(sum(a.co.x*b.co.y-b.co.x*a.co.y for a,b in zip(v,v[1:]+v[:1])))/2
want=area(out)-sum(area(q[5]) for q in rings); have=sum(f.calc_area() for f in bm.faces); print('PLATE',round(want,3),round(have,3))
if abs(want-have)>.0005: sys.exit('plate has gaps')
for cx,cy,w,h,r,top in rings:
    prev=top
    for i,z in((.005,-.003),(.0015,-.009),(0,-.022),(0,-.34)):
        cur=[bm.verts.new((a,b,z)) for a,b in rr(cx,cy,w+2*i,h+2*i,r+i)]
        for k in range(len(cur)): bm.faces.new((prev[k],prev[(k+1)%len(cur)],cur[(k+1)%len(cur)],cur[k]))
        prev=cur
low=[bm.verts.new((a,b,-.05)) for a,b in rr(0,0,W*U,H*U,.01,1)]
for k in range(len(low)): bm.faces.new((low[k],low[(k+1)%len(low)],out[(k+1)%len(low)],out[k]))
bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
flat=[f for f in bm.faces if all(abs(v.co.z)<1e-6 for v in f.verts)]
bmesh.ops.delete(bm,geom=[f for f in flat if f.calc_area()<2e-6],context='FACES_ONLY')   # slivers between openings in one line would show as hairlines
for f in bm.faces:
    if all(abs(v.co.z)<1e-6 for v in f.verts) and f.normal.z<0: f.normal_flip()
B=obj('body',bm,BODY,ang=25)
for f in B.data.polygons: f.use_smooth=f.use_smooth and f.normal.z<.999
block(-40,-40,W+80,H+80,1,-.5,-.33,1,BLK,name='floor')
for x,y,w,h,lamp in D['keys']:
    block(x,y,w,h,4,-.3,.09,2.4,KEYM)
    if lamp: block(x+w-(18 if w<100 else 24),y+h/2-2.5,10 if w<100 else 13,5,1.5,.02,.093,.5,LIT if MODE=='lit' else BLK)
def knob(x,y,d,h,KNB,TOP=None):   # moulded cap: skirt, grip ribs, slightly raised flat top; the plugin draws the pointer
    r=d/2*U; te=int(d*.62); n=te*12; c=.03 if d<100 else .05; dep=.022 if d<100 else .03
    lathe(x,y,[(r*1.13,0,0),(r*1.13,.05,0),(r*1.10,.075,0),(r*1.02,.085,0)],KNB)
    P=[(r*1.0,.08,1),(r*.95,h-c,1),(r*.95-.012,h-c*.4,1),(r*.95-c-.01,h,0)]; R=r*.95-c-.01
    for k in range(1,14): P.append((R*(1-k/14),h+.02*(1-(1-k/14)**2),0))
    lathe(x,y,P,KNB,n,te,dep)
    if TOP: lathe(x,y,[(R*.86,h-.01,0),(R*.86,h+.018,0),(R*.84,h+.026,0)]+[(R*.84*(1-k/10),h+.026+.012*(1-(1-k/10)**2),0) for k in range(1,10)],TOP,96); h+=.022
for x,y,d,c in D['knobs']+(D['loose'] if MODE=='parts' else []): knob(x,y,d,.30 if d<50 else .42 if d<90 else .55,KB,CAP.get(c))
if MODE=='parts':
    for x,y,h in D['faders']: fy=y+h/2; block(x-14,fy-9,28,18,3,.02,.24,3,CAP['green']); block(x-14,fy-1.1,28,2.2,.5,.2,.2415,.2,INKW)
# ---------------------------------------------------------------- display: picture behind glass
m=bpy.data.materials.new('disp'); m.use_nodes=True; t=m.node_tree; b=t.nodes['Principled BSDF']; b.inputs['Base Color'].default_value=(.004,.005,.005,1); b.inputs['Roughness'].default_value=.3; b.inputs['Specular IOR Level'].default_value=.25
g=t.nodes.new('ShaderNodeNewGeometry'); mp=t.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(1/(W*U),1/(H*U),0); mp.inputs['Location'].default_value=(.5,.5,0); im=t.nodes.new('ShaderNodeTexImage'); im.image=bpy.data.images.new('dark',4,4); im.extension='CLIP'
t.links.new(g.outputs['Position'],mp.inputs[0]); t.links.new(mp.outputs[0],im.inputs[0]); t.links.new(im.outputs[0],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=1
im.image.generated_color=(.0024,.0030,.0033,1)
for DX,DY,DW,DH in D['disp']: block(DX+.5,DY+.5,DW-1,DH-1,6,-.3,-.045,.6,m)
# ---------------------------------------------------------------- light: one window up on the left, a weak reflection of the room
def area(loc,size,power,col,aim=(0,0,0)):
    l=bpy.data.lights.new('a','AREA'); l.shape='RECTANGLE'; l.size,l.size_y=size; l.energy=power; l.color=col; o=bpy.data.objects.new('a',l); sc.collection.objects.link(o); o.location=loc; o.rotation_euler=(Vector(aim)-Vector(loc)).to_track_quat('-Z','Y').to_euler(); return o
area((-6.5,8.5,8),(7,3.2),1650,(1,.965,.91)); area((9,-5,7),(3,6),110,(.75,.86,1))
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; t=w.node_tree; bg=t.nodes['Background']; tc=t.nodes.new('ShaderNodeTexCoord'); sx=t.nodes.new('ShaderNodeSeparateXYZ'); cr=t.nodes.new('ShaderNodeValToRGB'); t.links.new(tc.outputs['Generated'],sx.inputs[0]); mr=t.nodes.new('ShaderNodeMapRange'); mr.inputs[1].default_value=-.5; mr.inputs[2].default_value=.6; t.links.new(sx.outputs[1],mr.inputs[0]); t.links.new(mr.outputs[0],cr.inputs[0]); cr.color_ramp.elements[0].color=(.05,.055,.06,1); cr.color_ramp.elements[1].color=(.62,.6,.57,1); t.links.new(cr.outputs[0],bg.inputs[0]); bg.inputs[1].default_value=.55
c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=W*U; o=bpy.data.objects.new('c',c); o.location=(0,0,20); sc.collection.objects.link(o); sc.camera=o
r=sc.render; r.engine='CYCLES'; r.resolution_x=int(W*SC); r.resolution_y=int(H*SC); r.filepath=OUT; r.image_settings.file_format='PNG'; r.threads_mode='FIXED'; r.threads=4
sc.cycles.samples=SPP; sc.cycles.use_denoising=True; sc.cycles.max_bounces=6; sc.view_settings.view_transform='Standard'; sc.view_settings.look='None'
if len(sys.argv)>6:   # only a part: x y w h
    x,y,w,h=map(float,sys.argv[6:10]); r.use_border=r.use_crop_to_border=True; r.border_min_x,r.border_max_x,r.border_min_y,r.border_max_y=x/W,(x+w)/W,1-(y+h)/H,1-y/H
bpy.ops.render.render(write_still=True)

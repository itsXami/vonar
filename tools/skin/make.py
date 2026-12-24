# Makes the pictures in resources/skin: make.py <python with bpy> <folder for the renders>
# Three plates as JPEG, and the parts that the plugin moves or lights as PNG: a part is the difference between two renders,
# its shadow is kept as transparent black, so it can be drawn anywhere on the plate.
import os,subprocess,sys
import numpy as np
from PIL import Image,ImageFilter
PY,TMP=sys.argv[1:3]; HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'../../resources/skin'); SC=2
def render(page,mode,spp,crop=()):
    f=os.path.join(TMP,f'{page}-{mode}{"-"+str(crop[0]) if crop else ""}.png')
    if not os.path.exists(f): subprocess.run([PY,os.path.join(HERE,'device.py'),str(SC),str(spp),f,page,mode,*map(str,crop)],check=True,stdout=subprocess.DEVNULL)
    return Image.open(f).convert('RGB')
def solid(size,shape):   # the outline of a part, smooth at its edge
    from PIL import ImageDraw
    m=Image.new('L',(size[0]*4,size[1]*4)); shape(ImageDraw.Draw(m),4*SC); return np.asarray(m.resize(size,Image.LANCZOS),float)/255
def part(name,page,crop,shape):
    a,b=(np.asarray(render(page,m,160,crop),float) for m in ('plate','parts')); m=solid((a.shape[1],a.shape[0]),shape)
    lum=lambda p:np.asarray(Image.fromarray(p.mean(2).astype('uint8')).filter(ImageFilter.GaussianBlur(3)),float)+1
    sh=np.clip(1-lum(b)/lum(a),0,1)
    h,w=sh.shape; y,x=np.mgrid[0:h,0:w]; edge=np.clip(np.minimum.reduce([x,y,w-1-x,h-1-y])/24,0,1); sh*=edge   # fades out at the border
    al=m+(1-m)*sh; rgb=b*(m/np.maximum(al,1e-3))[...,None]
    Image.fromarray(np.dstack([np.clip(rgb,0,255),al*255]).round().astype('uint8'),'RGBA').save(f'{OUT}/{name}.png',optimize=True)
def lamp(name,page,crop):
    a,b=(np.asarray(render(page,m,160,crop),float) for m in ('plate','lit')); d=np.abs(b-a).max(2); al=np.clip((d-3)/22,0,1)
    Image.fromarray(np.dstack([b,al*255]).round().astype('uint8'),'RGBA').save(f'{OUT}/{name}.png',optimize=True)
part('fader','mod',(290,486,72,72),lambda d,k:d.rounded_rectangle((22*k,26*k,50*k,44*k),3*k,fill=255))
part('knob','fx',(561,437,164,164),lambda d,k:d.ellipse(((59-35)*k,(59-35)*k,(59+35)*k,(59+35)*k),fill=255))
lamp('lamp','fx',(113,394,34,24)); lamp('lamp_small','synth',(1176,304,28,24))
for p in ('synth','mod','fx'): render(p,'plate',40).save(f'{OUT}/plate_{p}.jpg',quality=88,subsampling=0,optimize=True)

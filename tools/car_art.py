"""Draw the car of the main page into src/car_art.h. Needs rsvg-convert, Pillow and numpy; only after changing the drawing.

  python tools/car_art.py

Two sizes (screens 1280 and 800 wide). Every point is an index into 256 colours with their opacity, and there are four
sets of colours, in the order of the XD_CAR_* of src/uiwire.h. It is the car of Live Monitor, on its side.
"""
import io
from pathlib import Path
import subprocess
import numpy as np
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
X,Y,W,H=126,0,208,372 # the part of the drawing that is kept, before it is turned
BLUE,GREEN,AMBER,DIM,GREY='#5fc8f5','#35d98a','#ffc04d','#2a5470','#3f6f8c'
KINDS=(('unknown',DIM,DIM,GREY),('all wheels',GREEN,GREEN,BLUE),('rear wheels',DIM,GREEN,BLUE),('changing',AMBER,GREEN,BLUE))

def car(front,rear,body):
    glow='filter="url(#g)"'
    def wheel(x,y,c):
        on=c==GREEN
        return f'<rect x="{x}" y="{y}" width="18" height="54" rx="6" fill="{c if on else "#152c3d"}" stroke="{c}" stroke-width="2" {glow if on else ""}/>'
    wheels=''.join(wheel(x,60,front)+wheel(x,262,rear) for x in (141,301))
    dash='' if front==rear else 'stroke-dasharray="7 7"'
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {H} {W}" width="%d" height="%d">
<defs><filter id="g" x="-80%%" y="-80%%" width="260%%" height="260%%"><feGaussianBlur stdDeviation="4" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter></defs>
<g transform="rotate(-90) translate({-X-W} {-Y})">{wheels}
<path d="M230 8 C268 8 292 18 300 44 C305 62 306 92 305 122 L306 246 C307 284 305 318 298 340 C290 360 262 367 230 367 C198 367 170 360 162 340 C155 318 153 284 154 246 L155 122 C154 92 155 62 160 44 C168 18 192 8 230 8 Z" fill="#0e2233" stroke="{body}" stroke-width="2.5"/>
<path d="M176 126 C206 112 254 112 284 126 L274 166 C246 158 214 158 186 166 Z M190 268 C214 274 246 274 270 268 L280 312 C250 322 210 322 180 312 Z" fill="#071119" stroke="#234860" stroke-width="2"/>
<path d="M186 172 L190 262 M274 172 L270 262 M170 132 L180 172 L183 262 L174 304 M290 132 L280 172 L277 262 L286 304" fill="none" stroke="#234860" stroke-width="2"/>
<path d="M156 128 L140 136 L143 146 L155 144 Z M304 128 L320 136 L317 146 L305 144 Z" fill="#0e2233" stroke="{body}" stroke-width="2"/>
<path d="M170 36 L190 22 M290 36 L270 22" stroke="#eafaff" stroke-width="4" stroke-linecap="round"/>
<path d="M168 346 L192 357 M292 346 L268 357" stroke="#ff2a2a" stroke-width="4" stroke-linecap="round"/>
<g fill="none" stroke-linecap="round" stroke-width="6">
<path d="M164 87 L296 87 M218 87 L218 176" stroke="{front}" {dash} {glow if front==GREEN else ''}/>
<path d="M164 289 L296 289 M230 198 L230 289" stroke="{rear}" {glow if rear==GREEN else ''}/></g>
<circle cx="218" cy="87" r="9" fill="#0e2233" stroke="{front}" stroke-width="4"/><circle cx="230" cy="289" r="11" fill="#0e2233" stroke="{rear}" stroke-width="4"/>
<rect x="206" y="172" width="48" height="32" rx="7" fill="#0e2233" stroke="{rear}" stroke-width="4"/></g></svg>'''

def draw(w,h,kind):
    png=subprocess.run(['rsvg-convert'],input=(car(*kind[1:])%(w,h)).encode(),stdout=subprocess.PIPE,check=True).stdout
    return Image.open(io.BytesIO(png)).convert('RGBA')

def quantize(pairs): # one entry for each point: its colour in every set
    """256 colours for all the sets together: the plain areas exactly, the soft edges as near as possible."""
    points=np.array(pairs,dtype=np.float32).reshape(len(pairs),-1,4)
    points[points[:,:,3]<6]=0
    seen=points.copy();seen[:,:,:3]*=points[:,:,3:]/255 # what can be seen: a faint colour counts less
    flat=seen.reshape(len(pairs),-1)
    unique,first,index,count=np.unique(flat,axis=0,return_index=True,return_inverse=True,return_counts=True)
    index=index.reshape(-1)
    order=np.argsort(-count,kind='stable')
    centre=[unique[order[0]]];near=((unique-centre[0])**2).sum(1)
    while len(centre)<256: # always the one that is furthest off, for as many points as possible
        k=int(np.argmax(near*np.sqrt(count)))
        if near[k]<=0:break
        centre.append(unique[k]);near=np.minimum(near,((unique-unique[k])**2).sum(1))
    centre=np.array(centre)
    for _ in range(12):
        which=np.array([int(np.argmin(((centre-u)**2).sum(1))) for u in unique])
        for c in range(len(centre)):
            m=which==c
            if m.any():
                heavy=np.argmax(np.where(m,count,0))
                centre[c]=unique[heavy] if count[heavy]*2>count[m].sum() else np.average(unique[m],axis=0,weights=count[m])
    which=np.array([int(np.argmin(((centre-u)**2).sum(1))) for u in unique])
    palette=[]
    for c in centre:
        sets=[]
        for r,g,b,a in c.reshape(-1,4):
            sets.append((0,0,0,0) if a<4 else tuple(min(255,round(float(v)*255/float(a))) for v in (r,g,b))+(255 if a>250 else round(float(a)),))
        palette.append(tuple(sets))
    return palette,[int(v) for v in which[index]]

def rle(data):
    out=[];i=0
    while i<len(data):
        n=1
        while i+n<len(data) and n<255 and data[i+n]==data[i]:n+=1
        out+=[n,data[i]];i+=n
    return out

def lines(values,per):
    return ',\n '.join(','.join(str(v) for v in values[i:i+per]) for i in range(0,len(values),per))

def main():
    text='/* The car of the main page, drawn by tools/car_art.py. Runs of (how many, colour); colours are 0xAARRGGBB. */\n'
    for name,w in (('LARGE',500),('SMALL',334)):
        h=round(w*W/H)
        palette,index=quantize(list(zip(*[[tuple(p) for p in np.asarray(draw(w,h,k)).reshape(-1,4)] for k in KINDS])))
        runs=rle(index);low=name.lower()
        text+=f'#define CAR_{name}_W {w}\n#define CAR_{name}_H {h}\n#define CAR_{name}_COLORS {len(palette)}\n'
        text+=f'static const uint32_t car_{low}_color[{len(KINDS)}][{len(palette)}]={{ /* {", ".join(k[0] for k in KINDS)} */\n '
        text+=',\n '.join('{'+lines(['0x%08x'%(p[i][3]<<24|p[i][0]<<16|p[i][1]<<8|p[i][2]) for p in palette],10)+'}' for i in range(len(KINDS)))+'};\n'
        text+=f'static const unsigned char car_{low}[]={{\n {lines(runs,32)}}};\n'
        print(low,w,h,len(palette),'colours',len(runs),'bytes')
    (ROOT/'src/car_art.h').write_text(text,newline='\n')

if __name__=='__main__':main()

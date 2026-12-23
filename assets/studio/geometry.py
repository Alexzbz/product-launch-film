import ctypes as ct, math, json, os, functools,time
from math import pi,cos,sin,sqrt
from PIL import Image, ImageDraw,ImageFont,ImageFilter
F,I,A=ct.c_float,ct.c_int,ct.c_void_p
lib=ct.CDLL(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'engine.so'))
lib.init.argtypes=[I,I,F,F,F,F,F,I]
lib.pose.argtypes=[F]*4
lib.obj.argtypes=[A,I,F,F,I,F,F,A,I,F]
lib.lathe.argtypes=[A,I,F,F,I,F,F]
lib.finish.argtypes=[A]+[F]*6
cache=functools.lru_cache(4096)
W=int(os.getenv('WIDTH',1280));H=W*9//16;U=W/1920
K=0x222633;P=0xf5f3ea;metal=0x9da9b5;green=0x226d51;fire=0xff5221
def sat(x):return max(0,min(1,x))
def ease(x):x=sat(x);return x*x*x*(x*(x*6-15)+10)
def lerp(x,y,a):return x+(y-x)*a
def soft(x):return .5-.5*cos(sat(x)*pi)
def color(a,b,t):
 return sum(round(lerp(a>>i&255,b>>i&255,t))<<i for i in (0,8,16))
def init(span=460,tilt=.45,rot=-.18,x=960,y=540,bg=P):
 global camera
 camera=span,tilt,rot,x,y;lib.init(W,H,W/span,tilt,rot,x*U,y*U,bg)
def project(x,y,z=0):
 span,t,a,X,Y=camera;s=1920/span
 return X+(x*cos(a)-y*sin(a))*s,Y+((x*sin(a)+y*cos(a))*cos(t)-z*sin(t))*s
def snap(t=0,li=0,wire=0,grid=0,fade=1,scatter=0):
 buf=ct.create_string_buffer(W*H*3);lib.finish(buf,t,li,wire,grid,fade,scatter);return Image.frombytes('RGB',(W,H),buf.raw)
pose=lib.pose
@cache
def arr(p):return (F*(len(p)*2))(*(j for a in p for j in a))
def ext(p,z,h,c,r=.45,s=.08,hole=(),floor=-1):
 if h<.001:return
 lib.obj(arr(tuple(p)),len(p),z,z+h,c,min(r,h*.46),s,arr(tuple(hole)) if hole else None,len(hole),floor)
@cache
def rr(x,y,w,h,r=2,n=14):
 r=min(r,w/2,h/2);return tuple((x+i*(w/2-r)+cos(a*pi/2+j*pi/(2*n))*r,y+k*(h/2-r)+sin(a*pi/2+j*pi/(2*n))*r) for a,(i,k) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]) for j in range(n+1))
def box(x,y,w,h,z,b,c,r=2,be=.55,s=.09):ext(rr(x,y,w,h,r),z,b,c,min(be,r*.75),s)
@cache
def oval(x,y,rx,ry,a=0,n=148):
 return tuple((x+rx*cos(t)*cos(a)-ry*sin(t)*sin(a),y+rx*cos(t)*sin(a)+ry*sin(t)*cos(a)) for t in (i*pi*2/n for i in range(n)))
def disc(x,y,r,z,h,c,b=.55,s=.12):ext(oval(x,y,r,r),z,h,c,b,s)
def rod(points,y,z,c,s=.2,k=1):lib.lathe(arr(tuple(points)),len(points),y,z,c,s,k)
@cache
def contour(p,n=8):
 out=[]
 for i in range(len(p)):
  a,b,c,d=(p[(k+i)%len(p)] for k in [-1,0,1,2])
  for j in range(n):
   t=j/n
   out.append(tuple(b[l]+.5*t*(c[l]-a[l]+t*(2*a[l]-5*b[l]+4*c[l]-d[l]+t*(-a[l]+3*b[l]-3*c[l]+d[l])))for l in [0,1]))
 return tuple(out)
def rim(x,y,rx,ry,z,h,w,c,b=.14):
 ext(oval(x,y,rx,ry),z,h,c,b,.45,oval(x,y,rx-w,ry-w))
def screw(x,y,z,r):
 disc(x,y,r,z,.22*r,0x323740,.1*r)
 disc(x,y,.93*r,z+.22*r,.25*r,0xa6abb0,.125*r)
 rim(x,y,.845*r,.845*r,z+.47*r,.018*r,.035*r,0x53565b)
 disc(x,y,.74*r,z+.473*r,.055*r,0xc6c8ca,.021*r)
 for i in range(4):
  R=(.68-.073*i)*r
  rim(x,y,R,R,z+.528*r,.004*r,.012*r,0x9d9e9f)
 def star(s):
  return tuple((x+cos(k*pi/72)*r*s*(.82+.18*cos(k*pi/12)),y+sin(k*pi/72)*r*s*(.82+.18*cos(k*pi/12)))for k in range(144))
 ext(star(.405),z+.534*r,.021*r,0x686970,.021*r)
 ext(star(.335),z+.555*r,.006*r,0x22252d,.003*r)

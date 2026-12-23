"""Local 16:9 render. Width must be a multiple of 64 to align the raster buffers."""
import argparse, os, subprocess as sp, sys, tempfile
from pathlib import Path
ap=argparse.ArgumentParser()
ap.add_argument('output',type=Path)
ap.add_argument('--width',type=int,default=960)
ap.add_argument('--fps',type=int,default=25)
ap.add_argument('--scale',type=int,default=1)
ap.add_argument('--still',type=float)
args=ap.parse_args()
dst=args.output.resolve()
if dst.exists(): ap.error('Use a new output filename')
if args.width<320 or args.width%64 or not 1<=args.fps<=120 or args.scale not in (1,2): ap.error('Check width, fps or scale')
if dst.suffix.lower()!=('.mp4' if args.still is None else '.png'): ap.error('Expected MP4 or --still PNG')
base=Path(__file__).resolve().parent
os.environ['WIDTH']=str(args.width*args.scale)
lib=base/'engine.so'
src=base/'engine.cpp'
if not lib.exists() or lib.stat().st_mtime<src.stat().st_mtime:
    sp.run([os.getenv('CXX','c++'),'-std=c++17','-O3','-fPIC','-dynamiclib' if sys.platform=='darwin' else '-shared',str(src),'-o',str(lib)],check=True)
import scene
from PIL import Image
size=(args.width,args.width*9//16)
n=round(scene.SECONDS*args.fps)
if n<=0: ap.error('Invalid film length')
def frame(i):
    a=scene.render(i/args.fps)
    if a.size!=tuple(x*args.scale for x in size) or a.mode!='RGB': raise ValueError('Expected full-size RGB image')
    return a if args.scale==1 else a.resize(size,Image.Resampling.LANCZOS)
dst.parent.mkdir(exist_ok=True,parents=True)
if args.still is not None:
    if not 0<=args.still<scene.SECONDS: ap.error('Time is outside the film')
    frame(min(n-1,round(args.still*args.fps))).save(dst)
    sys.exit()
with tempfile.TemporaryDirectory(dir=dst.parent) as tmp:
    wav=Path(tmp)/'mix.wav'
    movie=Path(tmp)/'film.mp4'
    scene.soundtrack(wav)
    cmd=[os.getenv('FFMPEG','ffmpeg'),'-nostdin','-v','error','-f','rawvideo','-pixel_format','rgb24','-s','%dx%d'%size,'-r',str(args.fps),'-i','pipe:0','-i',str(wav),'-map','0:v','-map','1:a','-vf','scale=out_color_matrix=bt709,format=yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-c:v','libx264','-preset','fast','-crf','15','-c:a','aac','-b:a','256k','-movflags','+faststart',str(movie)]
    with sp.Popen(cmd,stdin=sp.PIPE) as p:
        for i in range(n): p.stdin.write(frame(i).tobytes())
        p.stdin.close()
        if p.wait(): raise RuntimeError('Encoding failed')
    movie.rename(dst)

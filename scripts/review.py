"""Decode a delivery master, measure timing/audio, and extract real proof frames."""
from pathlib import Path
import argparse, json, math, os, re, subprocess as sp
from PIL import Image,ImageDraw
from fractions import Fraction
from io import BytesIO
ap=argparse.ArgumentParser()
ap.add_argument('video',type=Path)
ap.add_argument('out',type=Path,help='new review directory')
ap.add_argument('--seconds',type=float,help='expected duration in seconds')
ap.add_argument('--fps',type=float,help='expected constant frame rate')
ap.add_argument('--size',help='expected raster, e.g. 1920x1080')
ap.add_argument('--cuts',nargs='*',default=[],type=float,help='seconds, inspect both sides of each cut')
ap.add_argument('--silent',action='store_true',help='allow missing audio')
args=ap.parse_args()
movie=args.video.resolve()
if not movie.is_file(): ap.error('No such video')
if args.out.exists(): ap.error('Use a new directory')
exe=os.getenv('FFMPEG','ffmpeg')
def run(*flags):
    proc=sp.run([exe,'-nostdin','-hide_banner','-xerror',*flags],capture_output=True)
    log=proc.stderr.decode(errors='replace')
    if proc.returncode: raise SystemExit(log[-2000:])
    return proc.stdout,log
# Run to EOF with both streams mapped. No ffprobe required.
_,log=run('-nostats','-i',str(movie),'-map','0:v:0','-map','0:a:0?',
          '-vf','blackdetect=d=0.22:pix_th=0.05,freezedetect=n=-48dB:d=1.7',
          '-af','volumedetect','-fps_mode','passthrough','-f','null','-')
src=log.split('Stream mapping:')[0]
video=next(l for l in src.splitlines() if 'Video: ' in l)
size=re.search(r'\b(\d{2,6})x(\d{2,6})\b',video)
fps=float(Fraction(re.search(r'([0-9./]+) fps',video)[1]))
frames=int(re.findall(r'frame=\s*(\d+)',log)[-1])
duration=frames/fps
has_audio='Audio: ' in src
volume=re.findall(r'max_volume: ([-\d.inf]+) dB',log)
peak=float(volume[-1]) if volume else None
observations=[s.split('] ')[-1] for s in log.splitlines() if any(t in s for t in ['black_start:','freeze_start:','freeze_duration:','mean_volume:','max_volume:'])]
errors=[]
if not args.silent and (not has_audio or peak is None or peak<-80): errors.append('Missing or inaudible audio')
if args.seconds and abs(frames-round(fps*args.seconds))>1: errors.append('Unexpected frame count')
if args.fps and abs(fps-args.fps)>.011: errors.append('Unexpected fps')
if args.size and size[0]!=args.size: errors.append('Unexpected raster')
if peak is not None and peak>=-.1: observations.append('Peak near full scale; check mix')
if any(not 0<=x<duration for x in args.cuts): ap.error('Cut outside video')
args.out.mkdir(parents=True)
report=dict(size=size[0],fps=fps,frames=frames,video_seconds_cfr=duration,audio=has_audio,details=observations,errors=errors)
raw=json.dumps(report,indent=2,ensure_ascii=False)
print(raw)
(args.out/'report.json').write_text(raw,encoding='utf8')
w,h=(336,190) if int(size[1])>=int(size[2]) else (180,320)
def sheet(indices,cols,name):
    result=Image.new('RGB',(cols*w,math.ceil(len(indices)/cols)*(h+21)),(21,22,24))
    draw=ImageDraw.Draw(result)
    for i,n in enumerate(indices):
        # Seek on the decoded CFR time base. Offset by less than half a frame
        # to handle rounded timestamps at 24/30 fps and fractional rates.
        data,_=run('-v','error','-ss','%.8f'%max(0,(n-.25)/fps),'-i',str(movie),
                   '-map','0:v:0','-frames:v','1','-vf',f'scale={w}:{h}:force_original_aspect_ratio=decrease',
                   '-c:v','png','-f','image2pipe','-')
        shot=Image.open(BytesIO(data))
        x,y=i%cols*w,i//cols*(h+21)
        result.paste(shot,(x+(w-shot.width)//2,y+(h-shot.height)//2))
        draw.text((x+5,y+h+2),f'{n/fps:06.3f}s   #{n}',fill='white')
    result.save(args.out/name,quality=94)
count=min(32,frames,max(8,math.ceil(duration)))
sheet([round(i*(frames-1)/max(1,count-1)) for i in range(count)],4,'overview.jpg')
if args.cuts:
    ds=max(2,round(.1*fps))
    sheet([min(frames-1,max(0,round(s*fps)+offset)) for s in args.cuts for offset in (-ds,-1,0,1,ds)],5,'cuts.jpg')
if errors: raise SystemExit(1)

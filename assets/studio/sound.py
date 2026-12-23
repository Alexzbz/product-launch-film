import wave,numpy as np
r=48000
tau=2*np.pi
def start(seconds):
 global R,audio
 R=np.random.default_rng(72)
 audio=np.zeros((round(r*seconds),2),np.float32)
def save(path):
 n=min(len(audio)//4,int(r*.36))
 audio[-n:]*=np.linspace(1,0,n)[:,None]
 with wave.open(str(path),'wb') as w:
  w.setparams((2,2,r,0,'NONE',''))
  w.writeframes((np.tanh(audio*1.55)*28300).astype('<i2').tobytes())
def X(d):return np.arange(int(d*r))/r
def play(t,v,p=0,dry=False):
 i=round(r*t);n=min(len(v),len(audio)-i)
 if n<=0:return
 audio[i:i+n]+=v[:n,None]*[np.sqrt(1-p),np.sqrt(1+p)]
 if dry:return
 for j,a in [(.033,.094),(.084,.066),(.179,.046),(.249,.026)]:play(t+j,v*a,-.65*p,True)
def noise(x,n):
 a=np.cumsum(R.normal(size=len(x)+n));return (a[n:]-a[:-n])/np.sqrt(n)
def note(t,m,d,v,p=0,typ=0):
 x=X(d);f=440*2**((m-69)/12);a=tau*f*x
 if typ==0:q=(np.sin(a+1.8*np.exp(-22*x)*np.sin(a*2.01))+.32*np.sin(a*2.001)+.1*np.sin(4.016*a)*np.exp(-9*x))*np.minimum(310*x,1)*np.exp(-5*x/d)
 if typ==1:q=np.tanh(1.5*np.sin(a-1.8*np.exp(-100*x))+.33*np.sin(a*2)+.13*np.sin(a*3))*np.minimum(155*x,1)*np.exp(-2.5*x/d)
 if typ==2:q=(np.sin(a)+.35*np.sin(a*1.003)+.2*np.sin(2*a)+.08*np.sin(3.007*a))*np.minimum(3.6*x,1)*np.exp(-2.5*x/d)
 if typ==3:q=(np.sin(a)+.37*np.sin(2.73*a)*np.exp(-18*x)+.23*np.sin(4.1*a)*np.exp(-36*x))*np.minimum(600*x,1)*np.exp(-7*x/d)
 play(t,v*q*np.minimum((d-x)*14,1),p)
def clack(t,f,v,p=0):
 x=X(.18);q=noise(x,3)*.38+np.sin(tau*f*x)+.46*np.sin(tau*f*1.66*x)+.34*np.sin(tau*2.71*f*x)
 play(t,v*q*np.exp(-71*x)*np.minimum(2000*x,1),p)
 x=X(.21);play(t,.7*v*np.sin(tau*max(70,f*.32)*x)*np.exp(-36*x),p)
def air(t,d,v,p=0):
 x=X(d);q=(noise(x,60)*.6+noise(x,14)*.19+noise(x,160)*.6);play(t,q*v*np.sin(np.pi*x/d)**3,p)
def bassdrum(t,v):
 x=X(.43);play(t,v*np.sin(tau*(49*x+2.23*(1-np.exp(-41*x))))*np.exp(-12*x),0,True)
def hat(t,v,p):
 x=X(.075);play(t,v*np.diff(R.normal(size=len(x)+1))*np.exp(-80*x),p,True)
def snap(t,v):
 x=X(.17);play(t,v*(.63*noise(x,5)+.25*noise(x,1)+.63*np.sin(tau*188*x))*np.exp(-25*x),.06)
 for j in [0,.01,.019]:clack(t+j,930+j*1200,v*.29,-.25)
# Tight industrial percussion with an open, consonant four-note answer.
def impact(t,m=38,volume=1):
 x=X(1.62);y=2*np.pi*440*2**((m-69)/12)*x;v=np.sin(y-2.85*np.exp(-x*57))+.42*np.sin(y*2.006)+.16*np.sin(y*3.017)
 play(t,volume*.31*np.tanh(2*v)*np.exp(-3.5*x)*np.minimum(x*250,1));bassdrum(t,volume*.48)
 play(t,volume*.092*noise(x,330)*np.exp(-6*x))
def sw(t,d,p=0,v=.115):
 x=X(d);z=x/d;q=.6*noise(x,143)+.3*noise(x,40)+.12*noise(x,5)
 w=.43*np.sin(tau*(191*x-84*x*x/d))+.18*np.sin(tau*(381*x-180*x*x/d))
 play(t,(q+w)*v*(np.sin(np.pi*z)**3),p)
def digital(t,d=.14):
 x=X(d)
 z=np.repeat(R.uniform(-.12,.12,len(x)//12+1),12)[:len(x)]
 mask=np.repeat(R.random(len(x)//301+1)>.55,301)[:len(x)]
 play(t,z*np.exp(-7*x)*mask,.23)
 for j in range(3):clack(t+j*.015,590*1.47**j,.067,-.32)
def string(t,m,d,v,p):
 x=X(d);a=tau*440*2**((m-69)/12)*x
 w=(np.sin(1.004*a+.12*np.sin(33*x))+np.sin(.997*a)+np.sin(2.001*a)*.33+np.sin(2.999*a)*.1)
 play(t,v*w*np.minimum(1,x*4)*np.minimum(1,(d-x)*1.7)*np.exp(-.63*x/d),p)
def arp(t,m,v=.13):
 note(t,m,.71,v,-.21,0);note(t+.1875,m,.55,v*.31,.49,0);note(t+.375,m,.32,v*.15,-.6,0)

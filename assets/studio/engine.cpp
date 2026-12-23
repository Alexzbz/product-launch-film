#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdio>
using namespace std;
using F=float;
struct V{F x,y,z;V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}V operator*(F t)const{return{x*t,y*t,z*t};}F dot(V b)const{return x*b.x+y*b.y+z*b.z;}V unit()const{return *this*(1.f/sqrtf(dot(*this)+1e-15f));}};
V col(int c){return V{F(c>>16&255),F(c>>8&255),F(c&255)};}
struct Pt{F x,y;};
struct P{V p,c;P lerp(P b,F f){return {p+(b.p-p)*f,c+(b.c-c)*f};}};
int W,H,N;F sc,ct,st,rot,tx,ty,cs,sn,oz,baseX,baseY,sa,ca;V bg;vector<F> zbuf,shadow,amb;vector<V> rgb,norms;
F sat(F a){return max(0.f,min(1.f,a));}
extern "C" void init(int w,int h,F s,F tilt,F angle,F x,F y,int b){
 W=w;H=h;N=W*H;sc=s;ct=cosf(tilt);st=sinf(tilt);rot=angle;tx=x;ty=y;bg=col(b);
 zbuf.assign(N,-100000);rgb.resize(N);norms.resize(N);amb.resize(N);shadow.assign(N,0);
}
extern "C" void pose(F x,F y,F z,F a){cs=cosf(a+rot);sn=sinf(a+rot);baseX=x*cosf(rot)-y*sinf(rot);baseY=x*sinf(rot)+y*cosf(rot);oz=z;}
bool front=false;
extern "C" void flip(int mode){front=mode;}
V world(V p){if(front)p={p.x,p.z,-p.y};return {baseX+p.x*cs-p.y*sn,baseY+p.y*cs+p.x*sn,p.z+oz};}
V project(V p){return {tx+sc*p.x,ty+sc*(p.y*ct-p.z*st),p.y*st+p.z*ct};}
V lightproj(V p){return {tx+sc*(p.x+.52f*p.z),ty+sc*ct*(p.y+.64f*p.z),p.z};}
V mat;
V lit(V c,V n,F spec,V worldp){mat=c;return n;}
vector<vector<P>> rows;
void poly(const vector<P>&pts,bool sh=false,int split=0){
 int n=pts.size();if(n<3)return;
 if(rows.size()<H) rows.resize(H);
 int ymin=H,ymax=-1;
 for(int i=0;i<n;i++){
  P a=pts[i],b=pts[i==n-1?split:(split&&i==split-1?0:i+1)];
  if(a.p.y>b.p.y)swap(a,b);
  int lo=max(0,(int)ceilf(a.p.y)),hi=min(H,(int)ceilf(b.p.y));
  if(lo>=hi)continue;ymin=min(ymin,lo);ymax=max(ymax,hi);
  F inv=1/(b.p.y-a.p.y);
  for(int y=lo;y<hi;y++)rows[y].push_back(a.lerp(b,(y-a.p.y)*inv));
 }
 for(int y=ymin;y<ymax;y++){
  auto &r=rows[y];if(r.size()>2)sort(r.begin(),r.end(),[](P a,P b){return a.p.x<b.p.x;});
  for(int j=1;j<(int)r.size();j+=2){
   P a=r[j-1],b=r[j];if(a.p.x>b.p.x)swap(a,b);
   int lo=max(0,(int)ceilf(a.p.x)),hi=min(W,(int)ceilf(b.p.x));if(lo>=hi)continue;
   F inv=1/(b.p.x-a.p.x);F dz=(b.p.z-a.p.z)*inv;V dc=(b.c-a.c)*inv;
   int off=y*W+lo;
   if(sh){for(int x=lo;x<hi;x++,off++)shadow[off]=max(shadow[off],a.p.z+dz*(x-a.p.x));}
   else for(int x=lo;x<hi;x++,off++){F z=a.p.z+dz*(x-a.p.x);if(z>=zbuf[off]-1e-5f){zbuf[off]=z;norms[off]=a.c+dc*(x-a.p.x);rgb[off]=mat;}}
  }
  r.clear();
 }
}
using Ring=vector<V>;
void face(const Ring&r,V co,F spec,const Ring&hole={},bool cast=true){
 vector<P> a,b;for(const auto*set:{&r,&hole})for(auto p:*set){
  V c=lit(co,front?V{-sn,cs,0}:V{0,0,1},spec,p);a.push_back({project(p),c});b.push_back({lightproj(p),{}});
 }int s=hole.empty()?0:r.size();poly(a,false,s);if(cast)poly(b,true,s);
}
void band(const Ring&a,const Ring&b,const Ring&na,const Ring&nb,V c,F spec){
 int n=a.size();vector<P> x(n),y(n);for(int i=0;i<n;i++){x[i]={project(a[i]),lit(c,na[i],spec,a[i])};y[i]={project(b[i]),lit(c,nb[i],spec,b[i])};}
 for(int i=0;i<n;i++){int j=(i+1)%n;poly({x[i],x[j],y[j],y[i]});if(abs(b[i].z-a[i].z)>1.5)poly({{lightproj(a[i]),{}},{lightproj(a[j]),{}},{lightproj(b[j]),{}},{lightproj(b[i]),{}}},true);}
}
Ring shell(Pt*pts,int n,F z0,F z1,V color,F rad,F spec,bool inside){
 bool fa=front;front=false;Ring v,normal;
 F ar=0;for(int i=0;i<n;i++){auto a=pts[i],b=pts[(i+1)%n];ar+=a.x*b.y-b.x*a.y;}
 F sign=(ar<0?-1:1)*(inside?-1:1);
 for(int i=0;i<n;i++)v.push_back(world({pts[i].x,pts[i].y,z0}));
 for(int i=0;i<n;i++){V a=(v[i]-v[(i+n-1)%n]).unit(),b=(v[(i+1)%n]-v[i]).unit();V d=(a+b).unit();normal.push_back(V{d.y,-d.x,0}*sign);}
 front=fa;
 auto convert=[&](Ring in,bool isNormal){for(auto &p:in){
 F x=(p.x-(isNormal?0:baseX))*cs+(p.y-(isNormal?0:baseY))*sn;
 F y=(p.y-(isNormal?0:baseY))*cs-(p.x-(isNormal?0:baseX))*sn;
 F z=p.z-(isNormal?0:oz);
 p=V{x*cs-z*sn,x*sn+z*cs,-y}+(isNormal?V{}:V{baseX,baseY,oz});
 }return in;};
 rad=min(rad,(z1-z0)*.48f);Ring prev=v,ns=normal;
 for(int i=0;i<n;i++)prev[i]=prev[i]-normal[i]*rad;
 auto step=[&](F z,F dx,F t){
  Ring cur,nn;
  for(int i=0;i<n;i++){cur.push_back(v[i]+V{0,0,z-z0}-normal[i]*dx);nn.push_back(normal[i]*cosf(t)+V{0,0,sinf(t)});}
  if(fa)band(convert(prev,false),convert(cur,false),convert(ns,true),convert(nn,true),color,spec);else band(prev,cur,ns,nn,color,spec);prev=cur;ns=nn;
 };
 if(inside)prev=v;step(z0+rad,0,0);step(z1-rad,0,0);
 for(int j=1;j<=12;j++){F t=j*.130899694f;step(z1-rad+rad*sinf(t),rad*(1-cosf(t)),t);}
 return fa?convert(prev,false):prev;
}
extern "C" void obj(Pt*pts,int n,F z0,F z1,int c,F rad,F spec,Pt*hole,int m,F floor){
 V color=col(c);Ring a=shell(pts,n,z0,z1,color,rad,spec,false),b;
 if(m){
  if(floor>=0){Ring v;for(int i=0;i<m;i++)v.push_back(world({hole[i].x,hole[i].y,floor}));face(v,color*.75f,spec*.6f);}
  b=shell(hole,m,max(z0,floor),z1,color*.94f,min(.83f,rad),spec,true);
 }
 face(a,color,spec,b);
}
extern "C" void lathe(Pt *xz,int n,F y,F z,int c,F spec,F squash){
 Ring prev,ns;
 for(int i=0;i<n;i++){
  Ring r,nn;auto a=xz[max(0,i-1)],b=xz[min(n-1,i+1)];F nx=a.y-b.y,ny=b.x-a.x;
  for(int j=0;j<96;j++){F t=j*.065449847f;F q=cosf(t),k=sinf(t);r.push_back(world({xz[i].x,y+q*xz[i].y,z+k*xz[i].y*squash}));nn.push_back(V{cs*nx-sn*q*ny,sn*nx+cs*q*ny,k*ny/squash}.unit());}
  if(i){band(prev,r,ns,nn,col(c),spec);for(int j=0;j<96;j++){int l=(j+1)%96;poly({{lightproj(prev[j]),{}},{lightproj(prev[l]),{}},{lightproj(r[l]),{}},{lightproj(r[j]),{}}},true);}}
  prev=r;ns=nn;
 }
}
F bell(F a){return 1/(1+a*a);}
F fold(F a){return a-floorf(a);}
F noise(int a,int b){
 unsigned v=unsigned(a)*0x51a39b1bu+unsigned(b)*0xa4193u;v^=v>>16;v*=0x7feb352d;v^=v>>15;return (v&65535)/65535.f-.5f;
}
unsigned char tobyte(F a){return (unsigned char)clamp(a,0.f,255.f);}
F softclip(F a){if(a<228)return a;return 255-729/(a-201);}
F shoulder(F a){if(a<172)return a;return 172+83*(1-83/(a-89));}
extern "C" void finish(unsigned char*out,F tim,F li,F wire,F grid,F fade,F scatter){
 F dx[20],dy[20];for(int i=0;i<20;i++){F a=i*2.39996f;F r=(.37f+.57f*i);dx[i]=r*cosf(a);dy[i]=r*sinf(a);}
 F du=W/1920.f;bool white=min(bg.x,min(bg.y,bg.z))>219;
 F cosr=cosf(rot),sinr=sinf(rot);V v{0,st,ct};
 vector<float> tmp(N);
 int rad=max(2,int(W*.0062f));
 for(int y=0,o=0;y<H;y++)for(int x=0;x<W;x++,o++){
  int a=x-int(.004f*W),b=y-int(.012f*W);
  amb[o]=(a>=0&&b>=0&&zbuf[b*W+a]>-99990)?1.f:0.f;
 }
 for(int n=0;n<3;n++){
  for(int y=0;y<H;y++){F z=0;for(int x=-rad;x<W+rad;x++){z+=amb[y*W+clamp(x,0,W-1)];if(x>rad)z-=amb[y*W+max(0,x-2*rad-1)];if(x>=rad)tmp[y*W+x-rad]=z/(2*rad+1);}}
  vector<F> sum(W,0);
  for(int y=-rad;y<H+rad;y++)for(int x=0;x<W;x++){
   sum[x]+=tmp[clamp(y,0,H-1)*W+x];if(y>rad)sum[x]-=tmp[max(0,y-2*rad-1)*W+x];
   if(y>=rad)amb[(y-rad)*W+x]=sum[x]/(2*rad+1);
  }
 }
 F phase=.54f*sinf(tim*1.33f),sweep=li;
 int sd=int(tim*60);
 for(int y=0,o=0;y<H;y++)for(int x=0;x<W;x++,o++){
  F u=(x-tx)/sc,q=(y-ty)/sc,dep=zbuf[o];bool ground=dep<-99000;
  F a=(x-W*.5f)/W,b=(y-H*.5f)/H; F r2=a*a+b*b*.46f;
  F g=noise(x+sd*73,y),m=noise(x,y);
  F grad=1-sat(r2*1.7f);
  if(ground){
    F n=.9f*grad+.18f*bell((a+.2f)*5)*bell((b+.24f)*8);
    F tone=white?220+26*n:3+5*n;
    F gr=0;
    if(grid>0){
     F X=(x/du+tim*3.4f)/106.f,Y=(y/du+tim*1.7f)/106.f;
     F xx=abs(X-roundf(X)),yy=abs(Y-roundf(Y));
     gr=grid*(sat(1.2f-min(xx,yy)*150)*6+sat(1-max(xx,yy)*18)*19+sat(.89f-min(abs(fold(X*5)-.5f),abs(fold(Y*5)-.5f))*44)*2);
     gr*=.77f+.29f*m;
    }
    F f=tone+(white?-gr:gr)+g*2.3f+m*1.6f;
    F base=244+10*n-gr+g*1.7f+m*1.6f-34*amb[o];
    if(white){rgb[o]=bg*(base/255.f);continue;}
    F kk=.73f+.27f*grad+.11f*bell(4*a+2*b+phase*4)-.25f*amb[o];
    rgb[o]=bg*kk+V{gr+g*4,gr+g*4,gr+g*4};continue;

  }
  F h=ct*dep-st*q;
  F ww=ct*q+st*dep;
  F U=u*cosr+ww*sinr,VV=ww*cosr-u*sinr;
  V n=norms[o].unit();V c=rgb[o];
  F ao=0,edge=0,contact=0;
  for(int j=0;j<16;j++){
   int X=x+int(dx[j]*min(12.f,sc)*.62f),Y=y+int(dy[j]*min(12.f,sc)*.62f);
   if(unsigned(X)>=W||unsigned(Y)>=H)continue;
   F dz=zbuf[Y*W+X]-dep;F rx=(X-x)/sc,ry=(Y-y)/sc;
   F diff=n.x*rx+n.y*(ry*ct+dz*st)+n.z*(dz*ct-ry*st);
   ao+=sat((diff-.06f)/(.15f+.22f*j))*sat(1.34f-dz*.05f);
   if(j<4)contact+=sat(diff*2)*sat(1.45f-dz*.11f);
  }
  F shade=max(.24f,1-.05f*ao-.041f*contact);
  // Sample a finite-area key light from above the object.
  F lpx=x+.52f*sc*h,lpy=y+sc*h*(st+.64f*ct);
  F occ=0;
  if(lpx>0&&lpy>0&&lpx<W-1&&lpy<H-1){
   for(int l=0;l<16;l++){
    F delta=sc*.43f;int sx=int(lpx+dx[l]*delta),sy=int(lpy+dy[l]*delta*ct);
    if(sx<0||sx>=W||sy<0||sy>=H)continue;
    F dh=shadow[sy*W+sx]-h;
    occ+=sat((dh-.48f)*.74f)*sat(1.5f-(.35f+.28f*l)/max(.25f,dh*.52f));
   }
  }
  shade*=1-.022f*occ;
  int e=max(1,int(du*1.1f));
  if(x>=e&&x<W-e&&y>=e&&y<H-e)for(int j:{-e,e,-e*W,e*W}){
   F dz=dep-zbuf[o+j];edge=max(edge,max(sat((dz-.4f)*.7f),sat((.975f-n.dot(norms[o+j]))*3.4f)));
  }
  F ndv=sat(n.dot(v));V ref=n*(2*ndv)-v;
  F graze=1-ndv;F fres=graze*graze*graze;
  F grain=m*.025f+g*.018f;
  F metal=sat((c.x-60)*.008f);
  F steel=sat((c.x-125)*.011f);
  F blue=sat((c.z-c.x-20)*.014f);
  F wx=ref.x+.22f*ref.y+.68f*a+.11f*b+.24f*phase;
  F wy=ref.y-.28f*ref.x+.36f*b+.12f*a;
  F strip=bell((wx+.55f)*25.f)*1.4f+bell((wy+.83f)*39.f)*1.7f+bell((wx-.7f)*11.f)*.93f+bell((wy-.45f)*12.f)*.37f;
  F boxlight=bell((wx+.44f)*4)*bell((wy+.4f)*1.9f);
  F sweepx=(a-.31f*b-sweep+.07f*n.x);
  F moving=bell(sweepx*13.f)*.72f+bell((sweepx+.05f)*4.f)*.55f;
  F sdark=.15f+.68f*sat(n.z*.77f-n.x*.69f-n.y*.69f)+.1f*n.x;
  F pol=bell((wx+.11f)*4)*.48f+bell((wx-.15f)*6)*.08f;
  F layer=sat(1-abs(fold(h*4.5f)-.5f)*3)*(1-abs(n.z));
  F brush=noise(int(U*.52f),int(VV*31))*steel*.055f;
  F fx=strip*(.32f+.7f*fres+.45f*metal)+boxlight*.42f+moving*(.33f+metal*.68f)+pol*steel;
  F br=(sdark*(.26f+.46f*grad+.3f*boxlight)+grain+brush-.063f*layer)*(.96f-.5f*steel);
  F elev=95*fx+fres*(63+44*metal)+edge*(12+34*moving);
  F lum=shade*(br*c.x+elev);
  V val=V{lum*.97f,shade*(br*c.y+elev),shade*(br*c.z+elev*1.045f)+blue*15*sdark};
  F film=1+g*.009f+m*.009f;
  F gloss=strip*.25f+boxlight*.33f+moving*.24f;
  F edgeSpec=40*edge*(.22f+gloss)+graze*graze*(15+48*gloss);
  F light=.65f+.268f*n.z-.14f*n.y-.105f*n.x+.039f*wx+.037f*grad+.033f*phase;
  F hot=19*boxlight+28*moving+49*strip;
  F rough=1-.027f*layer;
  bool timber=((int(c.x)==220 && int(c.y)==185)||(int(c.x)==243&&int(c.y)==214)||(int(c.x)==230&&int(c.y)==201));
  if(timber){
   F along=abs(n.x)>.85f?VV:U;
   F across=n.z>.6f?VV:h;
   if(n.z>.6f && abs(U)>136){along=VV;across=U;}
   F w=across+.87f*sinf(.036f*along+.036f*across)+.12f*sinf(.1f*along+.28f*across);
   F w1=.47f*sinf(w*1.21f)+.33f*sinf(w*2.7f+.18f*along)+.29f*sinf(w*5.4f+.17f*along);
   F rings=powf(sat(.53f+.46f*sinf(6.8f*w+1.8f*w1)),6.f);
   rough*=.956f+.04f*w1-.073f*rings+.032f*noise(int(along*.28f),int(w*9.f));
   c=c-V{4,8,11}*rings;
   hot*=.29f;
  }
  F f0=(1-.4f*metal)*.79f;
  bool steel2=(abs(c.x-c.z)<22 && c.x>105 && c.x<210);
  if(steel2&&!timber){
   light*=.56f+.49f*bell((wx+.27f)*4.1f)+brush;
   hot+=108*moving+72*pol;
  }
  if(c.x<50&&c.y>90&&c.z<100){
   hot*=.71f;rough*=.91f;edgeSpec+=18*graze;
  }
  bool pearl=abs(c.x-230)<1&&abs(c.y-227)<1;
  bool trim=abs(c.x-192)<1&&abs(c.y-168)<1;
  bool felt=abs(c.x-166)<1&&abs(c.y-163)<1;
  if(pearl){shade=.83f+.17f*shade;
    F reflection=bell((a+.17f-.2f*b-.15f*phase)*6);
    light=.81f+.145f*n.z-.08f*n.x-.057f*n.y+.134f*reflection+.035f*phase;
    hot=8*strip+9*boxlight;
    rough=1+.014f*m;
    edgeSpec*=.45f;
  }
  if(trim){
    light=.49f+.42f*bell((a-.17f*b+.13f+phase*.3f)*11)+.22f*bell((a-.3f*b-.19f)*21);
    rough=1+.072f*noise(int(U*.27f),int(h*18));
    hot=58*strip+62*moving;
  }
  if(felt){rough=.93f+.105f*m;hot=1;}
  V diffuse=c*(light*rough);
  F specular=(hot*f0+edgeSpec+6*fres);
  val=(diffuse+V{specular,specular,specular*1.09f})*(.16f+.84f*shade);
  val=val+V{2.4f,2.3f,6.2f}*(1-n.z);
  
  val=val*(film*(.986f+.03f*grad));
  val={softclip(val.x),softclip(val.y),softclip(val.z)};
  if(wire>0){
   F dots=sat(1.2f-abs(fold(U*.8f)-.5f)*6)*sat(1.2f-abs(fold(VV*.8f)-.5f)*6);
   F stripes=sat(1-abs(fold(VV*1.25f)-.5f)*7);
   F r=7+200*edge+val.y*.27f+120*dots+stripes*29+55*fres;
   val=val*(1-wire)+V{r*.78f,r*.9f,r*1.19f}*wire;
  }
  if(scatter>0){
   F k=sat((m+.5f-scatter*.82f)*24);
   val=val*k+bg*(1-k);
  }
  rgb[o]=val*fade;
 }
 for(int i=0;i<N;i++){V v=rgb[i];out[i*3]=tobyte(v.x);out[i*3+1]=tobyte(v.y);out[i*3+2]=tobyte(v.z);}
}

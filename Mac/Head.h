#pragma once
// A performer's working face, shared by the reaction window and the full figure. The scans are one closed skin with
// eyes and lips painted on, so each is cut open along its own eyelids and lip line when it loads. Behind the cuts sit
// separate eyeballs, lids that roll over them, a mouth, two rows of teeth and a tongue.
#include "../Unreal/Source/Claims/Face.h"
namespace Head {
static float smooth(float a,float b,float x){float t=std::clamp((x-a)/(b-a),0.f,1.f);return t*t*(3-2*t);}
static float band(float d){float a=std::max(0.f,1-d*d);return a*a;}
// Lip line of each scan in millimetres about its Features::mouth: height, slope and curve across the mouth.
struct Lips {float rise,tilt,curve;};
static Lips lips[4]={};
// Half the height of the opening between the lids at `ex` millimetres from its middle.
static float aperture(const Features &a,float ex){float rim=1-ex*ex*.063f*.063f;return rim>0?a.height*std::pow(rim,.72f):0;}
static float eyeSide(const Features &a,float x){return x*1000-a.x<0?-1.f:1.f;}
// Positive inside the eyelids, metres in, millimetres out.
static float inEye(const Features &a,float x,float y){
    float fx=x*1000-a.x,ex=fx-(fx<0?-1:1)*a.spacing,ey=(y-1.6f)*1000-a.eye;
    return aperture(a,ex)-std::abs(ey)-std::max(0.f,std::abs(ex)-15.8f);
}
static float lipLine(const Features &a,const Lips &l,float x){
    float t=std::clamp((x*1000-a.x)/a.width,-1.3f,1.3f);
    return 1.6f+.001f*(a.mouth+l.rise+l.tilt*t+l.curve*t*t);
}
// How far shut the lids are. Negative is wide open.
static float closure(const Claims::Face &f){
    return std::clamp(float(std::max({f.blink,std::min(1.,f.squint*1.3),f.pain*.55,f.tense*.32})-.38*f.shock*(1-f.squint)),-.4f,1.f);
}
constexpr float jawDrop=.019f,jawBack=.006f;

// Expression deltas in bind space, calibrated to the scanned head: eye line at
// y 1.636, brow ridge 1.662, nose tip 1.59, mouth line 1.553, chin 1.51.
// painted: the scan's own eyes are showing, so the skin itself has to close over them.
static F3 perform(F3 p,const Claims::Face &f,float front,const Features &a,const Lips &l,bool painted){
    float dy=a.eye*.001f-.033f,dz=front-.03f;
    const float line=lipLine(a,l,p.x)-dy,mouth=1.6f+a.mouth*.001f-dy;
    p.y-=dy;p.z-=dz;
    if(p.y<1.47f||p.y>1.71f||p.z<.03f)return F3{p.x,p.y+dy,p.z+dz};
    float cx=p.x-.001f*a.x,ax=std::abs(cx);
    float mask=std::clamp((p.z-.03f)/.04f,0.f,1.f);
    float lid=(p.y>1.633f?1-smooth(1.642f,1.649f,p.y):smooth(1.619f,1.626f,p.y))
             *(1-smooth(.55f,1.f,std::abs(ax-a.spacing*.001f)/.026f))*mask;
    float brow=band((p.y-1.662f)/.02f)*band((ax-.032f)/.04f)*mask;
    float inner=band((p.y-1.656f)/.016f)*band((ax-.012f)/.016f)*mask;
    float cheek=band((p.y-1.607f)/.022f)*band((ax-.045f)/.028f)*mask;
    float lip=band((p.y-mouth)/.022f)*band(ax/.034f)*mask;
    float corner=band((p.y-mouth)/.014f)*band((ax-.027f)/.014f)*mask;
    // The lower lip leaves the upper one along the cut and stays joined at the corners;
    // below it everything rides the jaw, whose hinge sits behind the cheek.
    float across=std::max(0.f,1-cx*cx*1e6f/(a.width*a.width)),parted=std::pow(across,.62f);
    float jaw=p.y<line?simd_mix(parted,1.f,smooth(0,.013f,line-p.y))*band(p.x/.075f)*smooth(0,.05f,p.z):0;
    float upper=p.y>=line?parted*(1-smooth(0,.012f,p.y-line))*mask:0;
    float tense=f.tense,shock=f.shock,squint=f.squint,pain=f.pain,open=f.jaw,close=closure(f);
    // Brows lift in shock, knit and drop when bracing or hurting.
    p.y+=brow*(.013f*shock-.0035f*tense-.004f*pain-.002f*squint)-inner*.0045f*(tense+pain);
    p.x-=std::copysign(inner*.003f*(tense+pain),p.x);
    // Real lids roll over the eyeball by themselves. The skin round them only widens in shock.
    if(painted){p.y-=(p.y-1.633f)*lid*std::min(close,.99f);p.z-=lid*.002f*std::max(0.f,close);}
    else p.y-=(p.y-1.633f)*lid*std::min(close,0.f);
    // Cheeks bunch up under a squint or a wince.
    float bunch=std::max(squint*.8f,pain);
    p.y+=cheek*.005f*bunch;p.z+=cheek*.0025f*bunch;
    p.y+=brow*.0045f*float(f.lookBack)*(p.x>0?1:-1);
    float raised=(p.x*f.side>0?1.f:-.28f)*float(f.smirk);
    p.y+=corner*(.003f*float(f.lookBack)*(p.x>0?-1:1)+.009f*raised);
    p.y+=cheek*.006f*raised+brow*.004f*float(f.catchBreath);
    p.z+=cheek*(.004f*raised+.002f*float(f.catchBreath));
    p.y+=upper*.0044f*open;p.z+=upper*.0012f*open;
    p.y-=jaw*jawDrop*open;p.z-=jaw*jawBack*open;
    p.x+=p.x*lip*(.30f*tense+.22f*pain-.12f*shock);
    // A dazed jaw hangs and pushes the lips forward.
    p.z+=lip*.0035f*pain;
    p.y+=corner*.003f*(tense-.8f*pain);p.z-=corner*.004f*(tense+pain);
    return F3{p.x,p.y+dy,p.z+dz};
}
// As in the original: first the eye on the left of the picture goes, a dark red all round it, then the other cheek flushes.
static F3 tint(F3 p,const FaceMap &map,float hurt){
    float y=p.y-map.eye,z=p.z-map.front;
    float front=std::clamp(z/.038f,0.f,1.f);
    auto patch=[&](float x,float dy,float w,float h){
        float a=(p.x-x)/w,b=(y-dy)/h,k=std::max(0.f,1-a*a-b*b);return k*k;
    };
    float eye=std::min(1.f,patch(-.036f,-.003f,.034f,.026f)*1.25f+.6f*patch(-.031f,-.016f,.024f,.014f));
    float cheek=patch(.047f,-.030f,.030f,.026f)+.4f*patch(.058f,-.046f,.016f,.022f);
    eye*=front*std::min(1.f,hurt*1.7f);cheek*=front*smooth(.22f,.72f,hurt);
    F3 dark={1-.46f*eye,1-.84f*eye,1-.74f*eye},red={1-.16f*cheek,1-.62f*cheek,1-.52f*cheek};return dark*red;
}
// The original's nose starts to run after a second bad hit. 0 dry, 1 down to the chin.
static float bleeding(float hurt){return smooth(.55f,.92f,hurt);}

// ---- Cutting a scan open.
struct Skin {std::vector<float> v;std::vector<uint32_t> t,lids;};   // 13 floats a vertex; the painted eyes apart
static uint32_t between(Skin &s,uint32_t a,uint32_t b,float k){
    const size_t n=s.v.size()/13;s.v.resize(s.v.size()+13);
    float *o=&s.v[13*n];const float *p=&s.v[13*a],*q=&s.v[13*b];
    for(int i=0;i<8;i++)o[i]=p[i]+(q[i]-p[i])*k;
    memcpy(o+8,(k<.5f?p:q)+8,20);   // bone numbers and weights cannot be averaged
    return uint32_t(n);
}
// Split the triangles that cross a curve. side() is positive on one side; each side gets its own copy of the edge.
template<class Side,class Near,class Keep> static void split(Skin &s,Near near,Side side,Keep keep){
    std::vector<uint32_t> out;out.reserve(s.t.size()+4096);
    std::map<std::pair<uint32_t,uint32_t>,std::pair<uint32_t,uint32_t>> made;
    auto at=[&](uint32_t i){return F3{s.v[13*i],s.v[13*i+1],s.v[13*i+2]};};
    auto cross=[&](uint32_t a,uint32_t b){
        auto key=std::minmax(a,b);auto found=made.find(key);
        if(found==made.end()){
            F3 p=at(key.first),q=at(key.second);bool plus=side(p)>0;float lo=0,hi=1;
            for(int k=0;k<18;k++){float m=(lo+hi)/2;((side(simd_mix(p,q,m))>0)==plus?lo:hi)=m;}
            // Far enough apart that single precision still knows which side each copy is on.
            float apart=2e-6f/std::max(4e-6f,std::abs(side(q)-side(p)));lo=std::max(0.f,lo-apart);hi=std::min(1.f,hi+apart);
            uint32_t first=between(s,key.first,key.second,lo),second=between(s,key.first,key.second,hi);
            found=made.emplace(key,plus?std::make_pair(first,second):std::make_pair(second,first)).first;
        }
        return found->second;   // {positive copy, negative copy}
    };
    for(size_t k=0;k<s.t.size();k+=3){
        uint32_t c[3]={s.t[k],s.t[k+1],s.t[k+2]};
        F3 p[3]={at(c[0]),at(c[1]),at(c[2])};
        if(!near(p[0])||!near(p[1])||!near(p[2])){out.insert(out.end(),c,c+3);continue;}
        bool in[3];int count=0;for(int i=0;i<3;i++)count+=in[i]=side(p[i])>0;
        if(count==0||count==3){keep(out,c,3,count==3);continue;}
        // Turn the odd corner to the front.
        int odd=0;while(in[odd]!=(count==1))odd++;
        uint32_t a=c[odd],b=c[(odd+1)%3],d=c[(odd+2)%3];auto ab=cross(a,b),ad=cross(a,d);
        bool lone=in[odd];
        uint32_t tip[3]={a,lone?ab.first:ab.second,lone?ad.first:ad.second};
        uint32_t x=lone?ab.second:ab.first,y=lone?ad.second:ad.first,quad[6]={x,b,d,x,d,y};
        keep(out,tip,3,lone);keep(out,quad,6,!lone);
    }
    s.t.swap(out);
}
// Quarter the triangles round the eyes and mouth, so the cuts come out as curves.
static void refine(Skin &s,const std::function<bool(F3)> &near){
    std::vector<uint32_t> out;out.reserve(s.t.size()+16384);std::map<std::pair<uint32_t,uint32_t>,uint32_t> made;
    auto mid=[&](uint32_t a,uint32_t b){auto key=std::minmax(a,b);auto f=made.find(key);if(f!=made.end())return f->second;uint32_t i=between(s,a,b,.5f);made[key]=i;return i;};
    for(size_t k=0;k<s.t.size();k+=3){
        uint32_t a=s.t[k],b=s.t[k+1],c=s.t[k+2];
        auto at=[&](uint32_t i){return F3{s.v[13*i],s.v[13*i+1],s.v[13*i+2]};};
        if(!near(at(a))||!near(at(b))||!near(at(c))){out.insert(out.end(),{a,b,c});continue;}
        uint32_t x=mid(a,b),y=mid(b,c),z=mid(c,a);
        out.insert(out.end(),{a,x,z,x,b,y,z,y,c,x,y,z});
    }
    s.t.swap(out);
}

// ---- What sits behind the cuts, per scan, built once in bind space.
constexpr float ball=.0152f;             // eyeball radius: these heads have wide eyes
constexpr int lidU=22,lidV=8;
static float lidX(int i){return (2.f*i/lidU-1)*16.f;}   // millimetres from the middle of the eye
struct Anatomy {
    bool made=false;
    std::vector<F3> near[3];             // triangles of the front of the face, for looking things up
    std::vector<simd_float2> uv[3];
    F3 eye[2];                           // eyeball centres, left of the picture first
    float bite=0,nose=0;                 // front of the teeth; where the nostril opens
    SCNGeometry *eyes=nil,*inner=nil,*jaw=nil,*hollow=nil,*tongue=nil;
    F3 root={};                          // of the tongue, which swings from there
    struct Rim {F3 on[2];simd_float2 uv;};std::vector<Rim> rim;   // both edges of the cut lips, and the lip to colour them from
    // The scan's own surface over each eye, sampled every millimetre. Eyeball and lids both keep just under it.
    static constexpr int W=37,H=33;float dome[2][W*H];
    struct Lid {std::vector<F3> on;std::vector<simd_float2> uv;} lid[2];   // upper, lower: the skin they are coloured from
    float skin(int s,float ex,float ey)const{
        float u=std::clamp(ex+W/2,0.f,W-1.001f),v=std::clamp(ey+H/2,0.f,H-1.001f);int i=int(u),j=int(v);u-=i;v-=j;const float *d=&dome[s][j*W+i];
        return (1-v)*((1-u)*d[0]+u*d[1])+v*((1-u)*d[W]+u*d[W+1]);
    }
    // Front of a ball sitting in the socket, never deeper than `deep` or nearer than `shallow` under the skin.
    float ballAt(int s,float ex,float ey,float r,float shallow,float deep)const{
        float d2=(ex*ex+ey*ey)*1e-6f,z=eye[s].z+(d2<r*r?std::sqrt(r*r-d2):0),top=skin(s,ex,ey);
        float k=std::clamp((z-(top-deep))/.0014f,-1.f,1.f);z=std::max(z,top-deep)+.0014f*.25f*(1-std::abs(k))*(1-std::abs(k));
        return std::min(z,top-shallow);
    }
};
static Anatomy anatomies[4];
struct Hit {bool on=false;float z=-1;simd_float2 uv={};};
static Hit look(const Anatomy &a,float x,float y){
    Hit best;simd_float2 q={x,y};
    for(size_t k=0;k<a.near[0].size();k++){
        F3 p=a.near[0][k],b=a.near[1][k],c=a.near[2][k];
        float area=(b.x-p.x)*(c.y-p.y)-(b.y-p.y)*(c.x-p.x);if(std::abs(area)<1e-12f)continue;
        float w1=((q.x-p.x)*(c.y-p.y)-(q.y-p.y)*(c.x-p.x))/area,w2=((b.x-p.x)*(q.y-p.y)-(b.y-p.y)*(q.x-p.x))/area,w0=1-w1-w2;
        if(w0<-1e-4f||w1<-1e-4f||w2<-1e-4f)continue;
        float z=w0*p.z+w1*b.z+w2*c.z;
        if(z>best.z)best={true,z,w0*a.uv[0][k]+w1*a.uv[1][k]+w2*a.uv[2][k]};
    }
    return best;
}
struct Mesh {
    std::vector<F3> p,n,c;std::vector<simd_float2> uv;std::vector<uint32_t> t;
    void add(F3 at,F3 normal,F3 colour,simd_float2 st={}){p.push_back(at);n.push_back(normal);c.push_back(colour);uv.push_back(st);}
    void grid(uint32_t base,int across,int down,bool flip=false){
        for(int j=0;j<down;j++)for(int i=0;i<across;i++){uint32_t k=base+j*(across+1)+i,w=across+1;if(flip)t.insert(t.end(),{k,k+w+1,k+1,k,k+w,k+w+1});else t.insert(t.end(),{k,k+1,k+w+1,k,k+w+1,k+w});}
    }
    SCNGeometry *build()const{
        auto put=[&](const std::vector<F3> &v,NSString *kind){return [SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:v.data() length:v.size()*sizeof(F3)] semantic:kind vectorCount:v.size() floatComponents:YES componentsPerVector:3 bytesPerComponent:4 dataOffset:0 dataStride:sizeof(F3)];};
        auto st=[SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:uv.data() length:uv.size()*8] semantic:SCNGeometrySourceSemanticTexcoord vectorCount:uv.size() floatComponents:YES componentsPerVector:2 bytesPerComponent:4 dataOffset:0 dataStride:8];
        auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:t.data() length:t.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:t.size()/3 bytesPerIndex:4];
        return [SCNGeometry geometryWithSources:@[put(p,SCNGeometrySourceSemanticVertex),put(n,SCNGeometrySourceSemanticNormal),put(c,SCNGeometrySourceSemanticColor),st] elements:@[el]];
    }
};
static void egg(Mesh &m,F3 at,F3 r,F3 colour,F3 deep,bool inside){
    constexpr int U=20,V=12;uint32_t base=uint32_t(m.p.size());
    for(int j=0;j<=V;j++)for(int i=0;i<=U;i++){
        float a=float(i)/U*2*float(M_PI),b=float(j)/V*float(M_PI);
        F3 d={std::sin(b)*std::cos(a),std::sin(b)*std::sin(a),std::cos(b)};
        m.add(at+d*r,simd_normalize(d/r)*(inside?-1.f:1.f),simd_mix(deep,colour,F3{1,1,1}*std::clamp(d.z*.5f+.5f,0.f,1.f)));
    }
    m.grid(base,U,V,!inside);
}
// A row of teeth: one strip bent round the arch, pinched between neighbours and rounded at the biting edge.
static void teeth(Mesh &m,float x0,float edge,float apex,bool top){
    constexpr int each=8,count=12,U=each*count,V=9;uint32_t base=uint32_t(m.p.size());
    constexpr float widths[]={8.4f,6.6f,7.2f,6.2f,6.f,7.f};float total=0;for(float w:widths)total+=w;
    const float scale=top?1:.86f,tall=top?.0098f:.0082f,sign=top?1:-1;
    std::vector<F3> grid((U+1)*(V+1));std::vector<F3> tone((U+1)*(V+1));
    for(int i=0;i<=U;i++){
        // Walk out from the middle tooth by tooth.
        float along=std::abs(i-U/2)/float(each);int k=std::min(count/2-1,int(along));float part=along-k,s=0;
        for(int j=0;j<k;j++)s+=widths[j];s=(s+part*widths[k])*.001f*scale*(i<U/2?-1:1);
        // Arc length round a parabola, near enough for a jaw.
        float x=s*(1-.16f*std::min(1.f,std::abs(s)/.04f)),z=apex-x*x*20.f-std::abs(s)*std::abs(s)*std::abs(s)*120;
        float gap=std::pow(std::abs(part*2-1),6.f),canine=k==2?1:0;
        for(int j=0;j<=V;j++){
            float v=float(j)/V;   // 0 biting edge, 1 gum
            float round=(1-v)*(1-v)*(1-v),length=(k<2?1.f:k==2?1.06f:.88f);
            float y=edge+sign*(tall*v+gap*.0016f*round+(1-length)*.004f*round);
            float push=-.0011f*gap-.0016f*round*round+.0005f*std::sin(v*float(M_PI))+canine*.0006f*(1-gap);
            F3 out=simd_normalize(F3{x*40.f,0,1});
            grid[j*(U+1)+i]=F3{x0,0,0}+F3{x,y,z}+out*push;
            float gum=smooth(.68f+.16f*gap*-1.f,.80f-.16f*gap,v),deep=1-.62f*smooth(.006f,.030f,std::abs(x));
            F3 enamel=F3{.60f,.545f,.44f}*(1-.45f*gap)*(1-.25f*v),flesh={.42f,.13f,.13f};
            tone[j*(U+1)+i]=simd_mix(enamel,flesh,F3{1,1,1}*gum)*deep*(top?1.f:.82f);
        }
    }
    for(int j=0;j<=V;j++)for(int i=0;i<=U;i++){
        auto g=[&](int a,int b){return grid[std::clamp(b,0,V)*(U+1)+std::clamp(a,0,U)];};
        F3 n=simd_cross(g(i+1,j)-g(i-1,j),g(i,j+1)-g(i,j-1));n=simd_normalize(n+F3{0,0,1e-9f});if(n.z<0)n=-n;
        m.add(g(i,j),n,tone[j*(U+1)+i]);
    }
    m.grid(base,U,V,!top);
}
// A tongue, root at the origin and tip forward: a flattened tube with a groove down the middle.
static SCNGeometry *tongue(){
    constexpr int U=24,V=14;constexpr float length=.030f;Mesh m;
    auto at=[&](int i,float v){
        float a=float(i)/U*2*float(M_PI),x=std::cos(a),y=std::sin(a);v=std::clamp(v,0.f,.999f);
        float round=std::sqrt(1-std::pow(v,5.f)),w=.0142f*round,h=.0058f*(1-.45f*v)*round;
        float top=y>0?h*y-.0015f*std::exp(-x*x*22)*(1-.5f*v)*y:h*.7f*y;
        return F3{x*w,top-.0022f*v*v,v*length};
    };
    for(int j=0;j<=V;j++)for(int i=0;i<=U;i++){
        float v=float(j)/V;v=1-(1-v)*(1-v);
        F3 n=simd_cross(at((i+1)%U,v)-at((i+U-1)%U,v),at(i,v-.03f)-at(i,v+.03f));n=simd_normalize(n+F3{0,1e-9f,0});
        F3 out=at(i,v)-F3{0,-.0022f*v*v,v*length};if(simd_dot(n,out)<0)n=-n;
        float x=std::cos(float(i)/U*2*float(M_PI)),shade=(.38f+.62f*smooth(.1f,.75f,v))*(1-.28f*std::exp(-x*x*22));
        m.add(at(i,v),n,F3{.60f,.185f,.145f}*shade);
    }
    m.grid(0,U,V,true);return m.build();
}
static Anatomy& anatomy(int style,const std::vector<float> &v,const std::vector<uint32_t> &t,const std::vector<uint32_t> &painted,float front){
    Anatomy &a=anatomies[style];if(a.made)return a;
    a.made=true;const Features &f=features[style];
    for(auto *list:{&t,&painted})for(size_t k=0;k<list->size();k+=3){
        const float *p[3];bool on=true;for(int i=0;i<3;i++){p[i]=&v[13*(*list)[k+i]];on&=p[i][1]>1.49f&&p[i][1]<1.70f&&std::abs(p[i][0])<.085f&&p[i][2]>front+.02f;}
        if(on)for(int i=0;i<3;i++){a.near[i].push_back(F3{p[i][0],p[i][1],p[i][2]});a.uv[i].push_back(simd_float2{p[i][6],p[i][7]});}
    }
    const float eyeY=1.6f+.001f*f.eye;
    Mesh eyes,inner,jaw,hollow;
    for(int s=0;s<2;s++){
        const float cx=.001f*(f.x+(s?1:-1)*f.spacing);
        float *d=a.dome[s];const int W=Anatomy::W,H=Anatomy::H;
        for(int j=0;j<H;j++)for(int i=0;i<W;i++){auto h=look(a,cx+.001f*(i-W/2)+1e-5f,eyeY+.001f*(j-H/2)+1e-5f);d[j*W+i]=h.on?h.z:-1;}
        // A lookup can fall into the cut itself: take the neighbours' height. Then ease out the lashes modelled into the scan.
        for(int k=0;k<W*H;k++)if(d[k]<-.5f){float sum=0;int n=0;for(int o:{-1,1,-W,W})if(k+o>=0&&k+o<W*H&&d[k+o]>-.5f){sum+=d[k+o];n++;}d[k]=n?sum/n:front+.06f;}
        std::vector<float> soft(d,d+W*H);
        for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){float m=0;for(int y=-1;y<2;y++)for(int x=-1;x<2;x++)m+=d[(j+y)*W+i+x];soft[j*W+i]=std::min(m/9,d[j*W+i]);}
        std::copy(soft.begin(),soft.end(),d);
        a.eye[s]={cx,eyeY,a.skin(s,0,0)-ball-.0010f};
        constexpr int U=34,V=20;uint32_t base=uint32_t(eyes.p.size());
        for(int j=0;j<=V;j++)for(int i=0;i<=U;i++){
            float ex=i-U*.5f,ey=(j-V*.5f)*.8f,z=a.ballAt(s,ex,ey,ball,.0010f,.0024f)-.0006f*std::max(0.f,std::abs(ey)-aperture(f,ex)-1.2f);
            F3 n=simd_normalize(F3{ex*.001f,ey*.001f,std::sqrt(std::max(1e-6f,ball*ball-(ex*ex+ey*ey)*1e-6f))});
            // Planar millimetres from the pupil's rest, which toes in a little.
            eyes.add({cx+ex*.001f,eyeY+ey*.001f,z},n,{1,1,1},{.5f+(ex+(s?.65f:-.65f))/64,.5f+ey/64});
        }
        eyes.grid(base,U,V);
    }
    // Lids are printed with the scan's own skin from just outside the lashes.
    for(int which=0;which<2;which++){
        auto &lid=a.lid[which];const float sign=which?-1:1;
        lid.on.resize(2*(lidU+1)*(lidV+1));lid.uv.resize(lid.on.size());
        for(int s=0;s<2;s++)for(int j=0;j<=lidV;j++){
            // Out from the middle, so an atlas seam near a corner cannot smear the rest.
            for(int way:{1,-1}){
                simd_float2 last={};
                for(int i=lidU/2;i>=0&&i<=lidU;i+=way){
                    const int k=(s*(lidV+1)+j)*(lidU+1)+i;
                    float ex=lidX(i)*.9f,ey=sign*(aperture(f,ex)+1.4f+5.f*j/lidV);
                    F3 on={a.eye[s].x+.001f*ex+1e-5f,eyeY+.001f*ey,0};auto h=look(a,on.x,on.y);on.z=h.z;
                    simd_float2 uv=h.uv;
                    if(i==lidU/2){if(j&&(!h.on||simd_distance(uv,lid.uv[k-lidU-1])>.02f))uv=lid.uv[k-lidU-1];}
                    else if(!h.on||simd_distance(uv,last)>.012f)uv=last;
                    last=uv;lid.on[k]=on;lid.uv[k]=uv;
                }
            }
        }
    }
    const float x0=.001f*f.x,line=lipLine(f,lips[style],x0);
    a.bite=std::max(look(a,x0,line+.001f).z,look(a,x0,line-.001f).z)-.0085f;
    // The nostril is where the skin above the lip turns out under the nose.
    a.nose=line+.016f;
    for(float y=line+.007f;y<line+.034f;y+=.001f){float here=look(a,x0-.0075f,y).z,next=look(a,x0-.0075f,y+.001f).z;if(next-here>.0011f){a.nose=y+.001f;break;}}
    const size_t mouth=hollow.p.size();
    egg(hollow,F3{x0,line-.006f,a.bite-.017f},F3{.0275f,.029f,.0262f},F3{.34f,.055f,.05f},F3{.075f,.012f,.012f},true);
    teeth(inner,x0,line-.0004f,a.bite,true);
    teeth(jaw,x0,line-.0005f,a.bite-.0028f,false);
    a.root=F3{x0,line-.0020f,a.bite-.036f};a.tongue=tongue();
    for(int i=0;i<=28;i++){
        float x=x0+.001f*f.width*(i/14.f-1)*.985f,y=lipLine(f,lips[style],x);Anatomy::Rim r;
        for(int k=0;k<2;k++){auto h=look(a,x+1e-5f,y+(k?-.0005f:.0005f));r.on[k]={x,y+(k?-2e-5f:2e-5f),h.on?h.z:a.bite+.0085f};}
        auto red=look(a,x0+(x-x0)*.8f,lipLine(f,lips[style],x0+(x-x0)*.8f)-.0032f);r.uv=red.uv;a.rim.push_back(r);
    }
    // Out from the middle, so an atlas seam cannot smear a stripe across the lip.
    for(int way:{1,-1})for(int i=14+way;i>=0&&i<=28;i+=way)if(simd_distance(a.rim[i].uv,a.rim[i-way].uv)>.012f)a.rim[i].uv=a.rim[i-way].uv;
    // Seen from the side the hollow must not bulge out past the lips.
    for(size_t i=mouth;i<hollow.p.size();i++){auto &p=hollow.p[i];float in=p.x-x0;auto h=look(a,x0+std::clamp(in*1.1f,-.0295f,.0295f),line+.0015f);if(h.on)p.z=std::min(p.z,h.z-.0045f);}
    a.hollow=hollow.build();a.eyes=eyes.build();a.inner=inner.build();a.jaw=jaw.build();
    return a;
}

// ---- One face on stage.
// Skinned people carry this category and nothing else, so a ray through the set can leave them out: their meshes are new
// every frame, and the first ray into a new mesh of 300,000 triangles takes a tenth of a second.
struct Lamp {__weak SCNNode *node;};
// Something to land on or to hide behind, rather than dust or the soft shadow under a body. Those fade with their parents.
static bool solid(SCNNode *n){double left=1;for(;n;n=n.parentNode)left*=n.opacity;return left>.5;}
struct Parts {
    // Blood that has let go of the face. Kept in the world, because it does not turn with the head.
    struct Drop {double born;F3 at,v;double lands=9;F3 spot={},up={};__weak SCNNode *on=nil;};
    bool floor=false;                     // there is a set around this face for a drop to land on
    std::vector<SCNNode*> stains;
    // Blood on a head that is not upright creeps over the skin towards whatever is lowest. Bind-space x and y; it dries where it stops.
    struct Run {std::vector<simd_float2> at;simd_float2 heading,first;};
    std::vector<Run> runs;F3 pull={};float stuck=0;double seeped=-1;float settled=0;
    std::vector<Drop> drops;SCNNode *beads[7]={};double bled=-1,nextDrop=0;F3 tip={},tipWas={};std::vector<F3> tips;
    std::vector<Lamp> lamps;float sunDark=-1;std::vector<std::pair<SCNNode*,SCNMaterial*>> cavity;
    SCNNode *root=nil,*eyes,*lids,*inner,*jaw,*hollow,*blood,*tongue,*lips;
    SCNMaterial *wet,*skin=nil,*gore;const FaceMap *marks=nullptr;
    int style=-1;float hurt=-1,shown=-9;
    void raise(SCNNode *parent){
        root=[SCNNode node];root.name=@"features";[parent addChildNode:root];
        auto add=[&]{auto n=[SCNNode node];n.castsShadow=NO;n.categoryBitMask=figureBit;[root addChildNode:n];return n;};
        eyes=add();lids=add();inner=add();jaw=add();hollow=add();blood=add();tongue=add();lips=add();
        wet=[SCNMaterial material];wet.lightingModelName=SCNLightingModelPhysicallyBased;
        wet.diffuse.contents=[NSImage imageWithSize:NSMakeSize(4,4) flipped:NO drawingHandler:^BOOL(NSRect r){[NSColor.whiteColor setFill];NSRectFill(r);return YES;}];
        wet.roughness.contents=@.34;wet.metalness.contents=@0;
        wet.shaderModifiers=@{SCNShaderModifierEntryPointSurface:[NSString stringWithUTF8String:R"metal(
#pragma arguments
float4 gaze;
float4 lashes;   // not `lid`: SceneKit has a variable of that name once a scene has many lamps, and the eyes come out magenta
#pragma body
// Millimetres on the front of the eyeball.
float2 e=(_surface.diffuseTexcoord-.5)*64.;
float2 iris=e-float2(gaze.x*6.5,gaze.y*4.+.35);
float radius=length(iris);
float3 iris0=mix(float3(.098,.046,.019),float3(.07,.115,.135),gaze.w);
float fibre=.5+.5*sin(atan2(iris.y,iris.x)*34.+sin(radius*3.)*1.3);
float3 ring=iris0*(.78+.5*fibre*smoothstep(1.9,3.4,radius))*(1.-.62*smoothstep(4.2,5.7,radius));
ring=mix(float3(.006,.004,.004),ring,smoothstep(1.95,2.45,radius));
float3 white=float3(.43,.395,.35)*(1.-.5*smoothstep(5.5,13.,abs(e.x)))*mix(float3(1.),float3(1.,.72,.66),smoothstep(8.,14.,abs(e.x)));
float3 tone=mix(ring,white,smoothstep(5.2,6.1,radius));
// The upper lid and its lashes shade the ball just under them; both corners are deep.
tone*=1.-.72*smoothstep(-4.6,-.3,e.y-lashes.x);
tone*=1.-.40*smoothstep(-2.2,.2,lashes.y-e.y);
_surface.diffuse=float4(tone,1.);
// One soft lamp near the lens, so the catchlight travels with the view and not with the iris.
float3 lamp=normalize(normalize(_surface.view)+float3(-.42,.50,.10));
float glint=smoothstep(.9925,.9975,dot(normalize(_surface.normal),lamp));
_surface.emission.rgb+=float3(.62*glint*lashes.z)*(1.-smoothstep(-1.2,.2,e.y-lashes.x));
)metal"]};
        gore=[SCNMaterial material];gore.lightingModelName=SCNLightingModelPhysicallyBased;
        gore.diffuse.contents=rgb(0xc2121a);gore.roughness.contents=@.3;gore.metalness.contents=@0;gore.doubleSided=YES;
        blood.geometry=nil;
        // A round drop catches far more light than the film on the skin.
        SCNMaterial *bead=[gore copy];bead.diffuse.contents=rgb(0x8c0a10);bead.roughness.contents=@.42;
        for(auto &b:beads){b=add();auto s=[SCNSphere sphereWithRadius:.0021];s.segmentCount=12;s.firstMaterial=bead;b.geometry=s;b.hidden=YES;}
    }
    void dress(int who,const Anatomy &a,SCNMaterial *cover,float bruise,const FaceMap &map){
        bruise=std::round(bruise*24)/24;
        if(style!=who){
            auto coat=[](SCNGeometry *source,float rough,SCNCullMode cull){
                SCNGeometry *g=[source copy];auto m=[SCNMaterial material];m.lightingModelName=SCNLightingModelPhysicallyBased;
                m.diffuse.contents=NSColor.whiteColor;m.roughness.contents=@(rough);m.metalness.contents=@0;m.cullMode=cull;g.materials=@[m];return g;
            };
            eyes.geometry=[a.eyes copy];eyes.geometry.materials=@[wet];
            inner.geometry=coat(a.inner,.38f,SCNCullModeBack);jaw.geometry=coat(a.jaw,.38f,SCNCullModeBack);tongue.geometry=coat(a.tongue,.3f,SCNCullModeBack);
            hollow.geometry=[a.hollow copy];auto dull=[SCNMaterial material];dull.lightingModelName=SCNLightingModelLambert;dull.diffuse.contents=NSColor.whiteColor;hollow.geometry.materials=@[dull];
            // Daylight gets into a mouth through the lips only: follow it back from each point to the opening.
            cavity.clear();for(SCNNode *n in @[inner,jaw,tongue,hollow]){
                n.geometry.firstMaterial.shaderModifiers=@{SCNShaderModifierEntryPointFragment:@"#pragma arguments\nfloat4 opening;\nfloat4 daylight;\nfloat4 lamplight;\n#pragma body\n"
                    "float3 inside=(scn_node.inverseModelViewTransform*float4(_surface.position,1.)).xyz;"
                    "float behind=max(opening.z-inside.z,0.);float admitted=0.;"
                    "if(daylight.z>.02){float2 through=inside.xy+daylight.xy*(behind/daylight.z)-opening.xy;admitted=1.-smoothstep(.65,1.45,length(through/float2(opening.w,daylight.w)));}"
                    "float second=0.;if(lamplight.z>.02){float2 through=inside.xy+lamplight.xy*(behind/lamplight.z)-opening.xy;second=1.-smoothstep(.65,1.45,length(through/float2(opening.w,daylight.w)));}"
                    "admitted=mix(admitted,second,lamplight.w);"
                    "float open=daylight.w/(daylight.w+behind*.55);"
                    "_output.color.rgb*=mix(.74,1.16,admitted)*mix(.84,1.,open);"};
                cavity.push_back({n,n.geometry.firstMaterial});}
        }
        if(style!=who||bruise!=hurt||skin!=cover)shown=-9;
        marks=&map;
        style=who;hurt=bruise;skin=cover;
    }
    // Everything here is in the scan's own head space; the caller carries `root` along with the skull.
    void act(const Claims::Face &f,const Anatomy &a,float front,float hurt,float dark){
        const Features &e=features[style];float shut=closure(f);
        // Edge heights in millimetres, from just behind the skin to meeting a little below the middle.
        float up=e.height*1.14f,low=e.height*1.12f,wide=std::min(shut,0.f)*-e.height*.5f,c=std::max(shut,0.f);c=1-(1-c)*(1-c);
        float top=up+wide-c*(up+1.3f),under=-low-wide*.6f+c*(low-1.7f);
        blinkTo(a,e,top,under,shut);
        jaw.simdPosition=F3{0,-jawDrop*float(f.jaw),-jawBack*float(f.jaw)};
        // The tongue rides the jaw, lifts from its root and swings after the head.
        const float room=smooth(.12f,.55f,float(f.jaw));
        tongue.simdPosition=a.root+jaw.simdPosition*.8f;
        tongue.simdOrientation=simd_mul(simd_quaternion(float(f.tongueSide)*.30f*room,F3{0,1,0}),simd_quaternion(-(.08f+.44f*float(f.tongue))*room,F3{1,0,0}));
        curl(f,a,front);
        auto put=[&](NSString *key,float x,float y,float z,float w){[wet setValue:[NSValue valueWithSCNVector4:SCNVector4Make(x,y,z,w)] forKey:key];};
        put(@"gaze",float(f.gazeX),float(f.gazeY),0,e.blue);put(@"lashes",top,under,1-.72f*dark,0);
        drip(f,a,front,floor?std::min(settled,bleeding(hurt)):bleeding(hurt));
        admit(f,a,front,dark);fall(f,bleeding(hurt));
    }
    // How brightly a lamp falls on a point, and from where. Shadows are not looked into.
    static float falls(SCNNode *n,F3 at,F3 &way){
        SCNLight *l=n.light;if(!l||!(l.categoryBitMask&figureBit))return 0;
        for(SCNNode *up=n;up;up=up.parentNode)if(up.hidden)return 0;
        const F3 back=simd_normalize(n.simdWorldTransform.columns[2].xyz);
        if(l.type==SCNLightTypeDirectional){way=back;return float(l.intensity);}
        F3 to=n.simdWorldPosition-at;const float far=simd_length(to);if(far<1e-3f)return 0;way=to/far;
        float bright=float(l.intensity);const float from=float(l.attenuationStartDistance),end=float(l.attenuationEndDistance);
        if(end>0)bright*=std::pow(std::clamp((end-far)/std::max(1e-3f,end-from),0.f,1.f),float(l.attenuationFalloffExponent));
        if(l.type==SCNLightTypeSpot){
            const float off=std::acos(std::clamp(simd_dot(way,back),-1.f,1.f))*360/float(M_PI);   // cone angles are full widths
            bright*=1-smooth(float(l.spotInnerAngle),std::max(float(l.spotInnerAngle)+.1f,float(l.spotOuterAngle)),off);
        }
        return bright;
    }
    // Where the opening is and which way the two strongest lamps of the set lie, in each part's own space.
    void admit(const Claims::Face &f,const Anatomy &a,float front,float dark){
        if(lamps.empty()||sunDark!=dark){
            sunDark=dark;lamps.clear();SCNNode *top=root;while(top.parentNode)top=top.parentNode;
            [top enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){if(n.light&&(n.light.type==SCNLightTypeDirectional||n.light.type==SCNLightTypeSpot||n.light.type==SCNLightTypeOmni))this->lamps.push_back({n});}];
        }
        const Features &e=features[style];const size_t mid=a.rim.size()/2;
        const F3 above=perform(a.rim[mid].on[0],f,front,e,Head::lips[style],false),below=perform(a.rim[mid].on[1],f,front,e,Head::lips[style],false),at=(above+below)*.5f;
        const float half=std::max(.0015f,(above.y-below.y)*.5f);
        const F3 here=simd_mul(root.simdWorldTransform,simd_make_float4(at,1)).xyz;F3 way={0,1,0},other={0,1,0};float most=0,next=0;
        for(auto &l:lamps){
            SCNNode *n=l.node;F3 from;const float b=n?falls(n,here,from):0;
            if(b>most){next=most;other=way;most=b;way=from;}else if(b>next){next=b;other=from;}
        }
        const float share=next/std::max(1e-3f,most+next);
        for(auto &[n,m]:cavity){
            const auto back=simd_inverse(n.simdWorldTransform),local=simd_inverse(n.simdTransform);
            F3 d=simd_normalize(simd_mul(back,simd_make_float4(way,0)).xyz),p=simd_mul(local,simd_make_float4(at,1)).xyz;
            [m setValue:[NSValue valueWithSCNVector4:SCNVector4Make(p.x,p.y,p.z,.001f*e.width*.9f)] forKey:@"opening"];
            [m setValue:[NSValue valueWithSCNVector4:SCNVector4Make(d.x,d.y,d.z,half)] forKey:@"daylight"];
            d=simd_normalize(simd_mul(back,simd_make_float4(other,0)).xyz);
            [m setValue:[NSValue valueWithSCNVector4:SCNVector4Make(d.x,d.y,d.z,share)] forKey:@"lamplight"];
        }
    }
    // Depth of the scan's own surface, looked up once per scan and quarter millimetre.
    static float skinAt(int style,const Anatomy &a,float x,float y){
        static std::map<std::pair<int,int>,float> depth;
        auto key=std::make_pair(style*100000+int(std::lround(x*4000))+50000,int(std::lround(y*4000)));
        auto known=depth.find(key);if(known==depth.end())known=depth.emplace(key,look(a,(key.first%100000-50000)/4000.f,key.second/4000.f).z).first;
        return known->second;
    }
    static simd_float2 nostril(const Features &e,const Anatomy &a){return {.001f*e.x-.0066f,a.nose+.0004f};}
    static constexpr float longest=.092f,every=.0015f;
    // Called on every beat of the take, close or not. down: which way is down in the head's own space.
    void seep(int who,const Anatomy &a,double now,F3 down,float amount){
        const double step=now-seeped;
        if(seeped<0||step<-1e-6||step>.5){runs.clear();stuck=0;pull=down;settled=amount;seeped=now;return;}
        if(step<1e-6)return;
        // It is thick: a head that is still spinning does not write with it.
        seeped=now;pull+=(down-pull)*(1-std::exp(-float(step)/.22f));
        const bool upright=pull.y<-.25f;
        if(upright||amount<settled)settled=amount;
        if(upright||amount<.12f||simd_length(pull)<.75f||simd_distance(down,pull)>.45f)return;
        const Features &e=features[who];const F3 low=simd_normalize(pull);constexpr float d=.004f;
        auto slope=[&](simd_float2 p){                                // along the skin, or nothing past the edge of the face
            const float x0=skinAt(who,a,p.x-d,p.y),x1=skinAt(who,a,p.x+d,p.y),y0=skinAt(who,a,p.x,p.y-d),y1=skinAt(who,a,p.x,p.y+d);
            if(std::min({x0,x1,y0,y1})<0)return simd_float2{};
            const F3 n=simd_normalize(F3{-(x1-x0)/(2*d),-(y1-y0)/(2*d),1}),along=low-n*simd_dot(low,n);simd_float2 way={along.x,along.y};
            // It gathers in the crease of a nostril until it spills over.
            const float slow=.3f-simd_length(way);if(slow>0)way+=simd_float2{low.x,low.y}*slow;return way;
        };
        const simd_float2 from=nostril(e,a);
        if(runs.empty()||stuck>.35f){                                 // a fresh run, unless there is one that way already
            const simd_float2 way=slope(from);if(simd_length(way)<.2f)return;
            for(auto &r:runs)if(simd_dot(simd_normalize(r.first),simd_normalize(way))>.4f){if(&r!=&runs.back())std::swap(r,runs.back());stuck=0;break;}
            if(runs.empty()||stuck>0){if(runs.size()>=2)return;runs.push_back({{from,from},way,way});stuck=0;}
        }
        Run &r=runs.back();auto &trail=r.at;
        // The last point is the wet end; the ones before it have dried.
        const float left=float(step)*.055f*(.45f+.55f*amount)*std::max(0.f,1-every*trail.size()/longest);
        const simd_float2 way=slope(trail.back()),was=simd_normalize(r.heading);
        if(simd_length(way)<.15f||simd_dot(simd_normalize(way),was)<.35f){stuck+=float(step);return;}
        for(float turn:{0.f,.4f,-.4f,.8f,-.8f,1.2f,-1.2f}){           // round the eye, not across it
            const simd_float2 mean=simd_normalize(was+(simd_normalize(way)-was)*(1-std::exp(-left/.006f)));
            const simd_float2 to=trail.back()+left*simd_length(way)*simd_float2{mean.x*std::cos(turn)-mean.y*std::sin(turn),mean.x*std::sin(turn)+mean.y*std::cos(turn)};
            if(inEye(e,to.x,to.y)>=-2.5f||std::abs(to.x)>=.064f||to.y>=1.694f||to.y<=1.53f)continue;
            if(simd_dot(mean,simd_normalize(r.first))<.55f)break;    // it has dried by the time the head is that far round
            r.heading=mean;stuck=0;trail.back()=to;if(simd_distance(to,trail[trail.size()-2])>every)trail.push_back(to);return;
        }
        stuck+=float(step);
    }
    void wipe(){for(SCNNode *n:stains)[n removeFromParentNode];stains.clear();drops.clear();}
    // Follow a drop down to the set, once, when it lets go.
    void aim(Drop &d){
        SCNNode *top=root;while(top.parentNode)top=top.parentNode;constexpr float slice=.13f;
        auto at=[&](float t){return d.at+d.v*t-F3{0,4.905f*t*t,0};};
        for(int k=0;k<8;k++){              // about a second: one flung off a head in the air goes up first
            const F3 a=at(k*slice),b=at((k+1)*slice);
            NSArray<SCNHitTestResult*> *hits=[top hitTestWithSegmentFromPoint:SCNVector3Make(a.x,a.y,a.z) toPoint:SCNVector3Make(b.x,b.y,b.z)
                options:@{SCNHitTestBackFaceCullingKey:@NO,SCNHitTestOptionSearchMode:@(SCNHitTestSearchModeAll),SCNHitTestOptionCategoryBitMask:@(setBits)}];
            // The shadow under the body lies a few centimetres up. It used to catch whatever fell there, and carry it along.
            SCNHitTestResult *hit=nil;float near=0;
            for(SCNHitTestResult *h in hits){auto w=h.worldCoordinates;const float way=simd_distance(a,F3{float(w.x),float(w.y),float(w.z)});if((!hit||way<near)&&solid(h.node)){hit=h;near=way;}}
            if(!hit)continue;
            auto p=hit.worldCoordinates,n=hit.worldNormal;d.spot={float(p.x),float(p.y),float(p.z)};d.up=simd_normalize(F3{float(n.x),float(n.y),float(n.z)}+F3{0,1e-6f,0});
            if(simd_dot(d.up,b-a)>0)d.up=-d.up;
            d.lands=(k+simd_distance(a,d.spot)/std::max(1e-5f,simd_distance(a,b)))*slice;
            d.on=hit.node;return;
        }
    }
    // A splash with an uneven edge, longer the way the drop was going. A second one on the same spot makes it bigger.
    void stain(const Drop &d){
        SCNNode *on=d.on;if(!on)return;
        for(SCNNode *n:stains)if(simd_distance(n.simdWorldPosition,d.spot)<.013f){if(n.simdScale.x<2.2f*[[n valueForKey:@"first"] floatValue])n.simdScale=n.simdScale*1.18f;return;}
        if(stains.size()>=16){[stains.front() removeFromParentNode];stains.erase(stains.begin());}
        static SCNGeometry *shapes[4];const int pick=int(uint32_t(std::lround(d.born*120))*2654435761u>>30);
        if(!shapes[pick]){
            Mesh m;constexpr int U=72;m.add({0,0,0},{0,1,0},{1,1,1});
            for(int i=0;i<=U;i++){float a=float(i%U)/U*2*float(M_PI),r=1+.06f*std::sin(a*2+pick*1.7f)+.035f*std::sin(a*5+pick*2.9f)+.22f*std::pow(std::max(0.f,std::sin(a*(3+pick%2)+pick)),14.f);m.add({std::cos(a)*r,0,std::sin(a)*r},{0,1,0},{1,1,1});if(i)m.t.insert(m.t.end(),{0,uint32_t(i+1),uint32_t(i)});}
            auto g=m.build();auto ink=[SCNMaterial material];ink.lightingModelName=SCNLightingModelLambert;   // flat on the floor a gloss only mirrors the sky
            ink.diffuse.contents=rgb(0x5e060b);ink.doubleSided=YES;g.materials=@[ink];shapes[pick]=g;
        }
        const F3 v=d.v-F3{0,9.81f*float(d.lands),0},along=v-d.up*simd_dot(v,d.up);const float slant=std::min(1.f,simd_length(along)/3),size=.0042f+.0006f*std::min(4.f,simd_length(v));
        F3 z=simd_length(along)>.05f?simd_normalize(along):simd_normalize(simd_cross(d.up,std::abs(d.up.x)<.9f?F3{1,0,0}:F3{0,0,1})),x=simd_cross(d.up,z);
        auto n=[SCNNode node];n.name=@"stain";n.geometry=shapes[pick];n.castsShadow=NO;n.categoryBitMask=figureBit;[on addChildNode:n];
        const float wide=size,tall=size*(1+.9f*slant);const F3 at=d.spot+d.up*.0022f;
        n.simdWorldTransform=simd_matrix(simd_make_float4(x*wide,0),simd_make_float4(d.up*wide,0),simd_make_float4(z*tall,0),simd_make_float4(at,1));
        [n setValue:@(n.simdScale.x) forKey:@"first"];stains.push_back(n);
    }
    // A bead gathers at whichever end of the run hangs lowest, lets go, and a knock shakes one loose early.
    void fall(const Claims::Face &f,float amount){
        const double now=f.clock,step=now-bled;const auto world=root.simdWorldTransform;
        if(step<-1e-6)wipe();            // from the top: a clean floor
        if(bled<0||step<-1e-6||step>.5){drops.clear();nextDrop=now+.5;tipWas={};}
        bled=now;for(auto b:beads)b.hidden=YES;
        const bool runs=amount>.3f&&!tips.empty();
        F3 lowest={};if(runs)for(size_t i=0;i<tips.size();i++){F3 p=simd_mul(world,simd_make_float4(tips[i],1)).xyz;if(!i||p.y<lowest.y)lowest=p;}
        for(size_t i=0;i<drops.size();)if(now-drops[i].born>std::min(1.04,drops[i].lands)){if(drops[i].lands<9)stain(drops[i]);drops.erase(drops.begin()+i);}else i++;
        if(runs){
            if(f.joltAge<.05&&nextDrop-now>.06&&(drops.empty()||now-drops.back().born>.25))nextDrop=now;
            if(now>=nextDrop&&step>1e-6){
                F3 v=simd_length_squared(tipWas)>0&&step<.1?(lowest-tipWas)/float(step):F3{};if(simd_length(v)>3)v=simd_normalize(v)*3;
                if(drops.size()<6){Drop d;d.born=now;d.at=lowest;d.v=v;if(floor)aim(d);drops.push_back(d);}
                nextDrop=now+1.7-1.0*amount;
            }
        }else nextDrop=std::max(nextDrop,now+.4);
        tipWas=runs?lowest:F3{};
        const auto back=simd_inverse(world);size_t k=0;
        auto show=[&](F3 at,F3 way,float size,float tall){
            auto b=beads[k++];b.hidden=NO;b.simdPosition=simd_mul(back,simd_make_float4(at,1)).xyz;
            F3 d=simd_mul(back,simd_make_float4(way,0)).xyz;d=simd_length(d)>1e-5f?simd_normalize(d):F3{0,1,0};
            b.simdOrientation=d.y<-.9999f?simd_quaternion(float(M_PI),F3{1,0,0}):simd_quaternion(F3{0,1,0},d);b.simdScale=F3{size,size*tall,size};
        };
        if(runs){const float grown=smooth(.45f,0,float(nextDrop-now));if(grown>.05f)show(lowest-F3{0,.0012f*grown,0},F3{0,1,0},grown,1+.35f*grown);}
        for(auto &d:drops){const float t=float(now-d.born);F3 v=d.v-F3{0,9.81f*t,0};show(d.at+d.v*t-F3{0,4.905f*t*t,0},v,.92f,1+std::min(1.1f,.28f*simd_length(v)));}
    }
    // Lips turn in over the teeth instead of ending at the cut.
    void curl(const Claims::Face &f,const Anatomy &a,float front){
        lips.hidden=f.jaw<.015;if(lips.hidden)return;
        constexpr int K=7;Mesh m;const Features &e=features[style];const int U=int(a.rim.size())-1;
        for(int which=0;which<2;which++){
            uint32_t base=uint32_t(m.p.size());
            for(int j=0;j<=K;j++)for(int i=0;i<=U;i++){
                auto &r=a.rim[i];F3 edge[2];for(int k=0;k<2;k++)edge[k]=perform(r.on[k],f,front,e,Head::lips[style],false);
                float side=2.f*i/U-1,full=std::sqrt(std::max(0.f,1-side*side)),apart=std::max(0.f,edge[0].y-edge[1].y);
                float tall=std::min(which?.0044f:.0026f,apart*(which?.34f:.2f))*full,deep=.0010f+.0046f*full,b=float(j)/K*2.5f,sign=which?1:-1;
                F3 n={side*.25f,sign*std::sin(b),std::cos(b)};
                m.add(edge[which]+F3{0,sign*tall*std::sin(b),-deep*(1-std::cos(b))},simd_normalize(n),F3{1,.90f,.88f}*((which?1.f:.86f)*(1-.6f*smooth(.25f,1.f,float(j)/K))),r.uv);
            }
            m.grid(base,U,K,!which);
        }
        auto g=m.build();g.materials=@[skin];lips.geometry=g;
    }
    // Slide both lids over the eyeball: the lash edge travels, the other end stays tucked behind the skin.
    void blinkTo(const Anatomy &a,const Features &e,float top,float under,float shut){
        if(std::abs(shut-shown)<.002f)return;
        shown=shut;Mesh m;
        for(int which=0;which<2;which++){
            const auto &l=a.lid[which];const float sign=which?-1:1,r=ball+(which?.0004f:.0008f);
            for(int s=0;s<2;s++){
                uint32_t base=uint32_t(m.p.size());
                auto at=[&](int i,float j){
                    float ex=lidX(i),arc=std::sqrt(std::max(0.f,1-ex*ex/324)),edge=(which?under:top)*arc;
                    float back=sign*(aperture(e,ex)+1.8f);edge=sign*std::min(sign*edge,sign*back-.2f);
                    float ey=edge+(back-edge)*j/lidV;
                    return F3{a.eye[s].x+ex*.001f,a.eye[s].y+ey*.001f,a.ballAt(s,ex,ey,r,which?.0006f:.0003f,which?.0012f:.0008f)};
                };
                for(int j=0;j<=lidV;j++)for(int i=0;i<=lidU;i++){
                    const int k=(s*(lidV+1)+j)*(lidU+1)+i;F3 p=at(i,j);
                    F3 n=simd_cross(at(std::min(i+1,lidU),j)-at(std::max(i-1,0),j),at(i,j+.5f)-at(i,j-.5f))*sign;n=simd_normalize(n+F3{0,0,1e-9f});
                    // The edge is a rounded lip with lashes on it, not a paper cut.
                    if(!j){p.z-=.0005f;n=simd_normalize(n+F3{0,-sign*.7f,0});}
                    float dark=j==0?(which?.66f:.30f):j==1?(which?.92f:.80f):1;
                    m.add(p,n,(hurt>0?tint(l.on[k],*marks,hurt):F3{1,1,1})*dark,l.uv[k]);
                }
                m.grid(base,lidU,lidV,which);
            }
        }
        auto g=m.build();g.materials=@[skin];lids.geometry=g;
    }
    void drip(const Claims::Face &f,const Anatomy &a,float front,float amount){
        tips.clear();blood.hidden=amount<=.01f&&runs.empty();if(blood.hidden)return;
        const Features &e=features[style];const auto &l=Head::lips[style];
        // Out of the nostril on the left of the picture and slantwise to the lip, where it spreads along the seam; the
        // worst of it gets over the lower lip and down the chin. The mouth opens between the two halves.
        const float x0=.001f*e.x-.0066f,xl=x0-.0036f,line=lipLine(e,l,xl),top=a.nose+.0004f;
        Mesh m;
        auto run=[&](float above,float reach,float pointed,auto path,auto width,int N=18){
            if(reach<=.02f)return;constexpr int S=4;uint32_t base=uint32_t(m.p.size());
            for(int j=0;j<=N;j++){
                float t=float(j)/N*reach;simd_float2 c=path(t),d=simd_normalize(path(t+.01f)-path(t-.01f)),across={-d.y,d.x};
                float left=(1-float(j)/N)*pointed,w=width(t)*std::sqrt(std::max(0.f,1-(1-std::min(1.f,left))*(1-std::min(1.f,left))));
                for(int s=0;s<=S;s++){
                    float o=2.f*s/S-1;F3 p={c.x+across.x*o*w,c.y+across.y*o*w,0};
                    // Each half stays on its own lip, or a film of it would span the open mouth.
                    p.y=above*std::max(above*p.y,above*lipLine(e,l,p.x)+.0003f);
                    p.z=skinAt(style,a,p.x,p.y);
                    F3 q=perform(p,f,front,e,l,false);q.z+=.0002f+.0007f*(1-o*o);
                    m.add(q,simd_normalize(F3{across.x*o*.8f,across.y*o*.8f,1}),{1,1,1});
                    if(pointed<10&&s==S/2&&(j==N||!j))tips.push_back(q);
                }
            }
            m.grid(base,S,N);
        };
        auto late=[&](float from,float to){return std::clamp((amount-from)/(to-from),0.f,1.f);};
        auto swell=[](float t){return std::pow(std::max(0.f,std::sin(std::clamp(t,0.f,1.f)*float(M_PI))),.55f);};
        run(1,late(0,.35f),5,[&](float t){return simd_float2{x0+(xl-x0)*t*t+.0004f*std::sin(t*7),top+(line+.0008f-top)*t};},
            [](float t){float s=std::min(1.f,t*6);return s*(.0010f+.0002f*std::sin(t*9)+.0024f*std::pow(t,4.f));});
        const float wide=late(.25f,.8f);
        if(wide>0){
            run(1,1,99,[&](float t){float x=xl+(.42f-t)*.0125f*wide;return simd_float2{x,lipLine(e,l,x)+.0010f*wide};},[&](float t){return (.0002f+.0010f*wide)*swell(t);});
            run(-1,1,99,[&](float t){float x=xl+(.30f-t)*.0110f*wide;return simd_float2{x,lipLine(e,l,x)-(.0010f+.0010f*t)*wide-.0004f};},[&](float t){return (.0002f+.0020f*wide)*swell(t);});
        }
        run(-1,late(.6f,1),4,[&](float t){return simd_float2{xl-.0036f-.0012f*t+.0005f*std::sin(t*6),line-.0020f-.0190f*t};},[](float t){return .0007f+.0014f*std::exp(-t*7)+.0004f*t*t;});
        for(auto &r:runs)if(const auto &trail=r.at;trail.size()>3){
            const size_t n=trail.size();
            const float along=float(n-1),fat=std::min(1.f,along/12);
            run(1,1,6,[&](float t){float u=std::clamp(t,0.f,1.f)*along;size_t i=std::min(n-2,size_t(u));return trail[i]+(trail[i+1]-trail[i])*(u-i)+simd_float2{t<0?-1e-5f:t>1?1e-5f:0,0};},
                [&](float t){return (.0010f+.00025f*std::sin(t*along*.7f))*(1-.25f*t)+.0008f*fat*std::exp(-(1-t)*along*.5f);},int(std::min(64.f,8+along)));
        }
        auto g=m.build();g.materials=@[gore];blood.geometry=g;
    }
};
}

// Grab3D Elderly Woman's head, cut into six neighbours when they are first seen: the original's cropped white hair, a mouth
// that opens, lids that close and features of their own. Everything is in the bind space of the shared skeleton.
static NSImage *surface(NSString *);
namespace Elder {
using Sculpt::ramp;using Sculpt::bump;
enum Cut {Crop,Perm,Bun,Scarf};
// nose, jaw, cheek, brow, corner and lid lean one way or the other; volume is the hair's size over the skull.
struct Look {Cut cut;float volume,nose,jaw,cheek,brow,corner,lid;int hair,skin,cloth;};
static const Look& look(int who,bool scarf){
    static const Look all[]={
        {Crop,1.f,   .1f, .0f, .0f, .0f,-.15f,.16f,0xf6f0e8,0xffffff,0},          // 2 and the golf course: the original's
        {Bun, 1.f,  -.5f, .5f, .7f, .3f, .15f,.10f,0xffffff,0xffeee4,0},          // 16 keeps the model's bun and glasses
        {Perm,1.07f, .9f,-.4f,-.6f,-.5f,-.75f,.30f,0xfff4dc,0xf6e2d2,0},          // 21
        {Crop,1.045f,-.2f,.9f, .4f,-.3f,-.45f,.24f,0xdfe3ea,0xf2dccb,0},          // 25
        {Scarf,.97f, .7f,-.6f,-.3f,-.2f,-.40f,.22f,0xffffff,0xfff0e6,0xb5566a},   // 4
        {Scarf,.97f,-.3f, .6f, .6f, .4f, .05f,.12f,0xffffff,0xf4dfd0,0x2f8f93}};  // 18
    return all[scarf?(who==4?4:5):who==16?1:who==21?2:who==25?3:0];
}
// What she is feeling, each 0 to 1. Jaw is how far the mouth is open.
struct Mood {float shock=0,pain=0,anger=0,blink=0,jaw=0;};
constexpr F3 skull={0,1.64f,-.03f};
static float lip(float x){float t=std::min(std::abs(x)/.029f,1.07f);return 1.5658f+.0055f*t*t*t;}
constexpr float mouthHalf=.0275f;
// Moves one point of the face. below: it belongs to the lower lip or the jaw, which matters on the line between the lips.
static F3 perform(F3 p,const Mood &m,const Look &l,bool below){
    if(p.z<0||p.y<1.49f||p.y>1.70f)return p;
    const float ax=std::abs(p.x),side=p.x<0?-1.f:1.f,mask=ramp(.022f,.05f,p.z);F3 q=p;
    // Lids: the skin above the eye rolls down over it. The painted eye folds away behind the lower lid.
    const float shut=std::clamp(std::max(m.blink,std::max(m.pain*.8f,l.lid+.28f*m.anger))-.5f*m.shock,-.35f,1.f);
    float eye=mask*(1-ramp(.6f,1.15f,std::abs(ax-.0295f)/.0165f));
    if(eye>0&&p.y>1.6185f&&p.y<1.639f){
        float at=p.y-1.6185f,to=at<.0098f?at*(1-.93f*std::max(0.f,shut))-std::min(0.f,shut)*at*.35f:0;
        if(at>=.0098f){float edge=.0098f*(1-.93f*std::max(0.f,shut)-std::min(0.f,shut)*.35f);to=edge+(at-.0098f)*(.0205f-edge)/.0107f;}
        q.y+=(to-at)*eye;
    }
    // Brows, and the frown between them.
    float brow=mask*bump((p.y-1.645f)/.019f)*bump((ax-.030f)/.034f),inner=mask*bump((p.y-1.642f)/.017f)*bump((ax-.012f)/.017f);
    q.y+=brow*(.0095f*m.shock-.0035f*m.anger-.002f*m.pain)+inner*(-.0050f*m.anger+.0042f*m.pain+.001f*m.shock);
    q.x-=side*inner*.0028f*(m.anger+.6f*m.pain);
    float cheek=mask*bump((p.y-1.602f)/.022f)*bump((ax-.040f)/.026f);
    q.y+=cheek*(.0050f*m.pain+.002f*m.anger);q.z+=cheek*.0025f*m.pain;
    // The model smiles. Whatever has happened to her takes that away.
    float corner=mask*bump((p.y-1.569f)/.019f)*bump((ax-.027f)/.017f);
    q.y-=corner*(.0075f*m.anger+.0065f*m.pain+.0070f*m.shock);q.z-=corner*.0015f*m.anger;
    float lips=mask*bump((p.y-1.565f)/.018f)*bump(ax/.036f);
    q.x+=p.x*lips*(.13f*m.pain+.10f*m.anger-.17f*m.shock);
    const float across=std::pow(std::max(0.f,1-ax*ax/(mouthHalf*mouthHalf)),.55f),line=lip(p.x);
    if(below){
        float w=simd_mix(across,1.f,ramp(0,.016f,line-p.y))*bump(p.x/.092f)*ramp(-.005f,.045f,p.z)*ramp(1.49f,1.515f,p.y);
        q.y-=.0175f*m.jaw*w;q.z-=.0055f*m.jaw*w;
    }else if(p.y<line+.014f)q.y+=across*(1-ramp(0,.014f,p.y-line))*mask*(.0030f*m.jaw+.0022f*m.anger*m.jaw);
    return q;
}
// A person's own features, once, before anything moves.
static F3 featured(F3 p,const Look &l){
    if(p.y<1.49f||p.y>1.70f)return p;
    const float ax=std::abs(p.x),front=ramp(-.01f,.04f,p.z);F3 q=p;
    float nose=bump((p.y-1.590f)/.024f)*bump(p.x/.024f)*ramp(.066f,.082f,p.z);
    q.z+=nose*.0065f*l.nose;q.y-=nose*.0035f*l.nose;q.x*=1+.16f*nose*std::abs(l.nose);
    float jaw=bump((p.y-1.545f)/.045f)*ramp(-.03f,.02f,p.z)*ramp(1.50f,1.515f,p.y);
    q.x*=1+.085f*l.jaw*jaw;q.z+=.004f*l.jaw*bump((p.y-1.532f)/.022f)*bump(p.x/.03f)*front;
    float cheek=bump((p.y-1.588f)/.034f)*bump((ax-.046f)/.032f)*front;
    q.z+=cheek*.0055f*l.cheek;q.x+=std::copysign(cheek*.0035f*l.cheek,p.x);
    // Jowls: what sixty years do to anybody's cheeks.
    float jowl=bump((p.y-1.548f)/.022f)*bump((ax-.036f)/.018f)*front;q.y-=jowl*.0042f;q.x+=std::copysign(jowl*.0026f,p.x);
    q.y+=front*.0035f*l.brow*bump((p.y-1.645f)/.018f)*bump((ax-.034f)/.028f);
    q.y+=front*.0060f*l.corner*bump((p.y-1.569f)/.018f)*bump((ax-.027f)/.017f);
    return q;
}
struct Point {F3 p,n;float u,v;float hair=0;bool below=false;};
struct Source {std::vector<Point> v;std::vector<uint32_t> seam;std::vector<uint32_t> t;std::vector<uint32_t> weld;uint32_t places=0;NSImage *paint=nil,*bunned=nil;};
static std::vector<uint32_t> welded(const std::vector<Point> &v,uint32_t &places){
    std::vector<uint32_t> of(v.size());std::unordered_map<uint64_t,uint32_t> seen;seen.reserve(v.size());
    for(size_t i=0;i<v.size();i++){
        auto q=[&](float x){return uint64_t(int64_t(std::lround(x*50000))+1000000)&0xfffff;};
        // The two lips share a place but not a normal.
        of[i]=seen.emplace(q(v[i].p.x)|q(v[i].p.y)<<20|q(v[i].p.z)<<40|uint64_t(v[i].below)<<61,uint32_t(seen.size())).first->second;
    }
    places=uint32_t(seen.size());return of;
}
static const Source& source(){
    static Source s;if(s.paint)return s;
    NSData *file=[NSData dataWithContentsOfURL:[NSBundle.mainBundle URLForResource:@"Elder" withExtension:@"mesh"]];if(file.length<8)abort();
    uint32_t head[2];memcpy(head,file.bytes,8);auto f=(const float*)((const char*)file.bytes+8);auto idx=(const uint32_t*)(f+8*head[0]);
    if(file.length!=8+size_t(head[0])*32+size_t(head[1])*4)abort();
    for(uint32_t i=0;i<head[0];i++,f+=8)s.v.push_back({{f[0],f[1],f[2]},{f[3],f[4],f[5]},f[6],f[7]});
    NSBitmapImageRep *out=rgba([NSData dataWithContentsOfURL:[NSBundle.mainBundle URLForResource:@"Elder" withExtension:@"jpg"]]);
    const int W=int(out.pixelsWide),H=int(out.pixelsHigh);uint8_t *px=out.bitmapData;
    // Hair is grey. The glasses, the pins and the stick in the bun are not, but nothing else up there is either.
    for(auto &q:s.v){
        const uint8_t *c=px+4*(size_t(std::clamp(int(q.v*H),0,H-1))*W+std::clamp(int(q.u*W),0,W-1));
        int hi=std::max({c[0],c[1],c[2]}),lo=std::min({c[0],c[1],c[2]});bool grey=hi>70&&hi-lo<hi*.23f&&c[0]>=c[2];const float lum=(.3f*c[0]+.59f*c[1]+.11f*c[2])/255;
        const bool face=q.p.z>.02f&&std::abs(q.p.x)<.058f&&q.p.y<1.672f,up=q.p.y>1.698f||(q.p.z<-.062f&&q.p.y>1.578f);
        q.hair=up||(grey&&!face&&q.p.y>1.545f)||(q.p.y>1.664f&&(lum<.47f||c[2]>c[0]));
    }
    // Part the lips along the line painted between them.
    std::unordered_map<uint64_t,uint32_t> mid;std::vector<uint32_t> cut;
    auto gap=[&](uint32_t i){return s.v[i].p.y-lip(s.v[i].p.x);};
    auto split=[&](uint32_t a,uint32_t b){
        uint64_t key=uint64_t(std::min(a,b))<<32|std::max(a,b);auto was=mid.find(key);if(was!=mid.end())return was->second;
        float g=gap(a),h=gap(b),k=g/(g-h);Point m=s.v[a],&n=s.v[b];m.p+=(n.p-m.p)*k;m.n=simd_normalize(m.n+(n.n-m.n)*k);m.u+=(n.u-m.u)*k;m.v+=(n.v-m.v)*k;
        s.v.push_back(m);return mid[key]=uint32_t(s.v.size()-1);
    };
    std::vector<uint8_t> low;
    auto keep=[&](uint32_t a,uint32_t b,uint32_t c,bool under){cut.insert(cut.end(),{a,b,c});low.push_back(under);};
    for(uint32_t i=0;i<head[1];i+=3){
        uint32_t t[3]={idx[i],idx[i+1],idx[i+2]};F3 c=(s.v[t[0]].p+s.v[t[1]].p+s.v[t[2]].p)/3;
        bool near=c.z>.045f&&std::abs(c.x)<mouthHalf+.004f&&std::abs(c.y-1.567f)<.02f;int up=0;for(auto k:t)up+=gap(k)>0;
        if(!near||up==0||up==3){keep(t[0],t[1],t[2],c.y<lip(c.x));continue;}
        int one=0;for(int k=0;k<3;k++)if((gap(t[k])>0)==(up==1))one=k;
        uint32_t a=t[one],b=t[(one+1)%3],d=t[(one+2)%3],ab=split(a,b),ad=split(a,d);
        keep(a,ab,ad,up==2);keep(ab,b,d,up==1);keep(ab,d,ad,up==1);
    }
    // Whoever is on the line belongs to both lips.
    std::unordered_map<uint32_t,uint32_t> twin;const size_t whole=s.v.size();std::vector<uint8_t> upper(whole,0);
    for(size_t t=0;t<low.size();t++)if(!low[t])for(int k=0;k<3;k++)upper[cut[3*t+k]]=1;
    for(size_t t=0;t<low.size();t++)if(low[t])for(int k=0;k<3;k++){
        auto &i=cut[3*t+k];const F3 at=s.v[i].p;
        // Beyond the corners the skin stays whole.
        if(!upper[i]||std::abs(at.x)>mouthHalf||at.z<.045f){s.v[i].below=!upper[i]||at.y<lip(at.x);continue;}
        auto made=twin.emplace(i,uint32_t(s.v.size()));if(made.second){Point q=s.v[i];q.below=true;s.v.push_back(q);}i=made.first->second;
    }
    for(auto &k:twin)s.seam.push_back(k.first);
    std::sort(s.seam.begin(),s.seam.end(),[](uint32_t a,uint32_t b){return s.v[a].p.x<s.v[b].p.x;});
    s.t=cut;s.weld=welded(s.v,s.places);
    // Spread the hair's edge over its neighbours so the hairline does not step.
    {
        std::vector<float> w(s.places,0),n(s.places,0);for(size_t i=0;i<s.v.size();i++){w[s.weld[i]]+=s.v[i].hair;n[s.weld[i]]++;}
        for(size_t i=0;i<w.size();i++)w[i]=w[i]>.5f*n[i];
        for(int pass=0;pass<3;pass++){auto sum=w;std::vector<float> many(s.places,1);
            for(size_t i=0;i<s.t.size();i++){uint32_t a=s.weld[s.t[i]],b=s.weld[s.t[i%3==2?i-2:i+1]];sum[a]+=w[b];sum[b]+=w[a];many[a]++;many[b]++;}
            for(size_t i=0;i<w.size();i++)w[i]=sum[i]/many[i];}
        for(size_t i=0;i<s.v.size();i++)s.v[i].hair=w[s.weld[i]];
    }
    // The crop of the throat was filled in with one flat brown. Give it her own skin.
    bands(H,[&](int top,int end){for(int y=top;y<end;y++)for(int x=0;x<W;x++){uint8_t *c=px+4*(size_t(y)*W+x);
        if(std::abs(c[0]-177)<16&&std::abs(c[1]-125)<16&&std::abs(c[2]-100)<16){c[0]=229;c[1]=163;c[2]=134;}}});
    auto over=[&](NSBitmapImageRep *to,bool white){
        uint8_t *q=to.bitmapData;
        bands(H,[&](int top,int end){for(size_t t=0;t<s.t.size();t+=3){
            const Point &a=s.v[s.t[t]],&b=s.v[s.t[t+1]],&c=s.v[s.t[t+2]];const float hair=(a.hair+b.hair+c.hair)/3;const bool skin=hair<.01f&&a.p.z>.015f&&a.p.y>1.50f;
            if(!skin&&(!white||hair<.01f))continue;
            float ax=a.u*W,ay=a.v*H,bx=b.u*W,by=b.v*H,cx=c.u*W,cy=c.v*H,area=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax);if(std::abs(area)<1e-6f)continue;
            int x0=std::max(0,int(std::min({ax,bx,cx}))-1),x1=std::min(W-1,int(std::max({ax,bx,cx}))+1),y0=std::max(top,int(std::min({ay,by,cy}))-1),y1=std::min(end-1,int(std::max({ay,by,cy}))+1);
            for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                float sx=x+.5f,sy=y+.5f,w0=((bx-sx)*(cy-sy)-(by-sy)*(cx-sx))/area,w1=((cx-sx)*(ay-sy)-(cy-sy)*(ax-sx))/area,w2=1-w0-w1;
                if(skin&&std::min({w0,w1,w2})<0)continue;if(std::min({w0,w1,w2})<-.6f)continue;
                const uint8_t *old=px+4*(size_t(y)*W+x);uint8_t *o=q+4*(size_t(y)*W+x);float col[3]={old[0]/255.f,old[1]/255.f,old[2]/255.f};
                F3 p=a.p*w0+b.p*w1+c.p*w2;
                if(!skin){
                    float h=std::clamp(a.hair*w0+b.hair*w1+c.hair*w2,0.f,1.f),lum=.3f*col[0]+.59f*col[1]+.11f*col[2],top=std::max({col[0],col[1],col[2]}),span=top-std::min({col[0],col[1],col[2]});
                    // Glasses, pins and the stick: paint strands over them.
                    if(span>.20f*top||col[2]>col[0]||lum>.86f||lum<.30f)lum=.66f+.05f*std::sin(p.x*2600+p.z*900)+.035f*std::sin(p.x*5300-p.y*1700);
                    float tone=std::clamp(.22f+1.02f*lum,0.f,1.f);F3 to=F3{1.f,.985f,.955f}*tone;h=ramp(.04f,.45f,h);
                    for(int k=0;k<3;k++)col[k]+=(to[k]-col[k])*h;
                }else{
                    // Years: less rouge, lines across the forehead, at the eyes, from the nose to the mouth and under it.
                    const float m=std::abs(p.x);float rouge=std::max(0.f,col[0]-col[1]-.27f)*(p.y>1.574f&&m>.022f?.65f:0);col[1]+=rouge*.75f;col[2]+=rouge*.6f;
                    auto line=[](float d,float w){return bump(d/w);};float age=0;
                    for(int k=0;k<3;k++)age+=.55f*line(p.y-(1.6560f+.0062f*k+.0016f*std::sin(m*120+k)),.0013f)*bump(m/.040f);
                    for(int k=-1;k<2;k++)age+=.6f*line(p.y-(1.6225f+k*(.0022f+(m-.044f)*.35f)),.0011f)*ramp(.0425f,.046f,m)*(1-ramp(.052f,.058f,m));
                    float fold=std::clamp((1.590f-p.y)/.030f,0.f,1.f);age+=.95f*line(m-(.0175f+.0165f*fold),.0021f)*ramp(0,.15f,fold)*(1-ramp(.85f,1.f,fold));
                    float drop=std::clamp((1.561f-p.y)/.022f,0.f,1.f);age+=.75f*line(m-(.0295f+.002f*drop),.0017f)*ramp(0,.2f,drop)*(1-ramp(.7f,1.f,drop));
                    age+=.55f*line(p.y-(1.6125f+(m-.029f)*(m-.029f)*18),.0016f)*bump((m-.029f)/.015f);
                    age+=.5f*line(m-.0052f,.0013f)*bump((p.y-1.643f)/.009f);
                    age=std::min(age,1.f);col[0]*=1-.17f*age;col[1]*=1-.27f*age;col[2]*=1-.27f*age;
                }
                for(int k=0;k<3;k++)o[k]=uint8_t(std::clamp(col[k]*255+.5f,0.f,255.f));
            }
        }});
    };
    auto plain=(NSBitmapImageRep*)[out copy],white=(NSBitmapImageRep*)[out copy];over(plain,false);over(white,true);
    s.bunned=picture(plain);s.paint=picture(white);return s;
}
struct Bust {
    SCNNode *root=nil,*front=nil,*mouth=nil;const Look *look=nullptr;
    std::vector<Point> rest;std::vector<uint32_t> tri,weld;std::vector<F3> flat;SCNGeometryElement *faces=nil;
    std::vector<Point> bowl;std::vector<F3> tint;SCNGeometryElement *bowlFaces=nil;
    Mood shown;bool drawn=false;Mood felt;double at=-1;
};
static SCNGeometry *solid(const std::vector<Point> &v,SCNGeometryElement *faces,SCNMaterial *m,const std::vector<F3> *tint=nullptr){
    NSMutableData *data=[NSMutableData dataWithLength:v.size()*44];auto f=(float*)data.mutableBytes;
    for(size_t i=0;i<v.size();i++,f+=11){auto &q=v[i];f[0]=q.p.x;f[1]=q.p.y;f[2]=q.p.z;f[3]=q.n.x;f[4]=q.n.y;f[5]=q.n.z;f[6]=q.u;f[7]=q.v;if(tint)for(int k=0;k<3;k++)f[8+k]=(*tint)[i][k];}
    auto src=[&](NSString *kind,int at,int n){return [SCNGeometrySource geometrySourceWithData:data semantic:kind vectorCount:v.size() floatComponents:YES componentsPerVector:n bytesPerComponent:4 dataOffset:at*4 dataStride:44];};
    auto all=[NSMutableArray arrayWithObjects:src(SCNGeometrySourceSemanticVertex,0,3),src(SCNGeometrySourceSemanticNormal,3,3),src(SCNGeometrySourceSemanticTexcoord,6,2),nil];
    if(tint)[all addObject:src(SCNGeometrySourceSemanticColor,8,3)];
    auto g=[SCNGeometry geometryWithSources:all elements:@[faces]];g.firstMaterial=m;return g;
}
static SCNGeometryElement *element(const std::vector<uint32_t> &t){
    return [SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:t.data() length:t.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:t.size()/3 bytesPerIndex:4];
}
static std::vector<F3> slopes(const std::vector<Point> &v,const std::vector<uint32_t> &t,const std::vector<uint32_t> &weld,uint32_t places){
    std::vector<F3> sum(places,F3{});
    for(size_t i=0;i<t.size();i+=3){F3 a=v[t[i]].p,n=simd_cross(v[t[i+1]].p-a,v[t[i+2]].p-a);for(int k=0;k<3;k++)sum[weld[t[i+k]]]+=n;}
    return sum;
}
static SCNMaterial *stuff(id contents,int tint,double rough){
    auto m=[SCNMaterial material];m.lightingModelName=SCNLightingModelPhysicallyBased;m.diffuse.contents=contents;m.diffuse.mipFilter=SCNFilterModeLinear;
    m.multiply.contents=rgb(tint);m.roughness.contents=@(rough);return m;
}
// A square of dotted cotton folded over the crown, crossed at the throat and tied.
static void scarf(SCNNode *root,int colour){
    static NSMutableDictionary *cottons=[NSMutableDictionary dictionary];NSImage *cotton=cottons[@(colour)];
    if(!cotton)cotton=cottons[@(colour)]=drawn(256,256,^{
        wash(0,0,256,256,colour);[rgb(0xf6ead0) setFill];
        for(int y=0;y<8;y++)for(int x=0;x<8;x++)[[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x*32+(y%2?18:2),y*32+10,11,11)] fill];
    });
    auto m=stuff(cotton,0xffffff,.88);m.doubleSided=YES;m.diffuse.wrapS=m.diffuse.wrapT=SCNWrapModeRepeat;
    constexpr int around=64,rows=22;std::vector<Point> v;std::vector<uint32_t> t;
    auto shell=[](float a,float r)->F3{   // a: round the face from the crown; r: 0 at the hem by the face, 1 at the back of the head
        const float up=std::cos(a),out=std::sin(a),low=ramp(.05f,-1.f,up);
        // The hem runs over the brow, down past the ears and in under the chin.
        F3 hem={out*(.0835f-.018f*low*low),1.632f+(up>0?up*.079f:up*.122f),.052f-.040f*ramp(.25f,1.f,std::abs(out))*(1-low*.55f)-.012f*low};
        const float th0=std::atan2(std::hypot(hem.x/.094f,(hem.y-1.632f)/(up>0?.126f:.120f)),std::max(.02f,(hem.z+.032f)/.112f)),th=th0+(float(M_PI)-th0)*r;
        F3 at={std::sin(th)*out*.0945f,1.632f+std::sin(th)*up*(up>0?.127f:.120f),-.032f+std::cos(th)*(th<M_PI_2?.112f:.112f)};
        at+=(hem-at)*(1-ramp(0,.22f,r));
        // Pulled tight at the throat, so the folds run there from the crown.
        float pull=ramp(.2f,-.9f,up);at.x*=1+.030f*std::sin(9*a)*pull*r*(1-r)*4;at.y+=.0035f*std::sin(13*a+2*r)*pull*(1-r);
        at.z-=.004f*std::sin(7*a+r*5)*(1-pull)*r*(1-r)*4;
        return at;
    };
    for(int r=0;r<=rows;r++)for(int k=0;k<=around;k++){float a=k*2*float(M_PI)/around,s=std::pow(r/float(rows),1.25f);v.push_back({shell(a,s),{},k*7.f/around,s*3.4f});}
    // The hem is a rolled edge.
    const uint32_t roll=uint32_t(v.size());
    for(int c=0;c<=6;c++)for(int k=0;k<=around;k++){float a=k*2*float(M_PI)/around,b=c*float(M_PI)/3;F3 at=shell(a,0),in=simd_normalize(at-F3{0,1.62f,at.z});v.push_back({at+in*(.0042f*std::cos(b)+.0005f)+F3{0,0,.0042f*std::sin(b)+.001f},{},k*7.f/around,c*.02f});}
    auto grid=[&](uint32_t from,int n){for(int r=0;r<n;r++)for(int k=0;k<around;k++){uint32_t a=from+r*(around+1)+k,b=a+1,c=a+around+1,d=c+1;t.insert(t.end(),{a,c,b,b,c,d});}};
    grid(0,rows);grid(roll,6);
    // The two ends cross round the throat, inside the collar.
    const uint32_t cape=uint32_t(v.size());constexpr int fall=8;
    for(int r=0;r<=fall;r++)for(int k=0;k<=around;k++){
        float a=k*2*float(M_PI)/around,s=r/float(fall),wide=.056f+.006f*s+.002f*std::sin(8*a);
        v.push_back({{std::sin(a)*wide*1.02f,1.560f-.095f*s,-.034f+std::cos(a)*(wide*.95f)-.010f*s},{},k*6.f/around,s*1.5f});
    }
    grid(cape,fall);
    uint32_t places=0;auto of=welded(v,places);auto n=slopes(v,t,of,places);
    for(size_t i=0;i<v.size();i++){F3 q=n[of[i]];v[i].n=simd_length(q)>1e-12f?simd_normalize(q):F3{0,1,0};F3 out=v[i].p-F3{0,1.60f,-.03f};if(simd_dot(v[i].n,out)<0)v[i].n=-v[i].n;}
    auto cloth=[SCNNode nodeWithGeometry:solid(v,element(t),m)];[root addChildNode:cloth];
    auto knot=[&](F3 at,F3 size,float turn){auto g=[SCNSphere sphereWithRadius:1];g.segmentCount=16;g.firstMaterial=m;auto q=[SCNNode nodeWithGeometry:g];q.simdPosition=at;q.simdScale=size;q.simdOrientation=simd_quaternion(turn,F3{0,0,1});[root addChildNode:q];};
    knot(F3{0,1.497f,.044f},F3{.0125f,.0105f,.0110f},0);for(float s:{-1.f,1.f}){knot(F3{s*.020f,1.482f,.047f},F3{.0085f,.026f,.0045f},s*.62f);}
}
static Bust* build(SCNNode *body,int who,bool scarfed){
    auto &s=source();auto *b=new Bust;b->look=&look(who,scarfed);auto &l=*b->look;const bool bun=l.cut==Bun;
    b->root=[SCNNode node];b->root.name=@"Elder";[body addChildNode:b->root];
    std::vector<Point> v=s.v;const float size=l.volume;
    for(auto &q:v){
        const F3 was=q.p;
        if(!bun&&q.hair>0){
            // Down to a crop: everything outside the new outline comes in to it, keeping a little of the strands' own relief.
            F3 d=was-skull,r={(l.cut==Scarf?.079f:.0835f)*size,d.y>0?.111f*size:.118f,d.z>0?.107f:.100f*size};float k=simd_length(d/r);
            float edge=1;
            if(l.cut==Perm)edge+=ramp(.2f,.9f,q.hair)*(.028f*std::sin(d.x*230+1.3f*std::sin(d.y*190))*std::sin(d.y*215+d.z*90)*std::sin(d.z*225+.8f*std::sin(d.x*170))+.012f);
            const float low=edge-.012f;
            if(k>edge||(k<low&&d.y>.03f&&q.hair>.6f)){float to=k>edge?edge+std::min(.03f,(k-edge)*(l.cut==Crop?.06f:.03f)):low;q.p=skull+d*(1+(to/k-1)*q.hair);}
        }
        q.p=featured(q.p,l);
        // The throat narrows into the collar instead of showing its cut edge over the wool.
        if(q.p.y<1.50f&&q.hair<.1f){float in=1-.24f*(1-ramp(1.445f,1.495f,q.p.y));q.p.x*=in;q.p.z=-.045f+(q.p.z+.045f)*in;}
    }
    auto sum=slopes(v,s.t,s.weld,s.places);
    for(size_t i=0;i<v.size();i++){
        F3 n=sum[s.weld[i]];n=simd_length(n)>1e-12f?simd_normalize(n):v[i].n;
        // Folds of the bun lie on top of one another now. The outline knows which way is out better than they do.
        if(!bun&&v[i].hair>0){F3 d=v[i].p-skull,out=simd_normalize(d/F3{.0835f*.0835f,.111f*.111f,.105f*.105f});if(simd_dot(n,out)<0)n=out;n=simd_normalize(simd_mix(n,out,.55f*v[i].hair));}
        if(v[i].hair<.1f&&v[i].p.y<1.545f&&v[i].p.z<.045f){F3 out=simd_normalize(F3{v[i].p.x,0,v[i].p.z+.045f});if(simd_dot(n,out)>.2f)n=simd_normalize(simd_mix(n,out,.7f*(1-ramp(1.50f,1.545f,v[i].p.y))));}
        v[i].n=n;
    }
    std::vector<uint32_t> hair,still;std::vector<uint32_t> to(v.size(),UINT32_MAX);
    for(size_t i=0;i<s.t.size();i+=3){
        const uint32_t *t=&s.t[i];float h=0;bool moves=false;for(int k=0;k<3;k++){auto &q=v[t[k]];h+=q.hair/3;moves|=q.p.z>0&&q.p.y>1.49f&&q.p.y<1.70f&&std::abs(q.p.x)<.095f;}
        if(h>.5f)hair.insert(hair.end(),t,t+3);
        else if(!moves)still.insert(still.end(),t,t+3);
        else for(int k=0;k<3;k++){auto &j=to[t[k]];if(j==UINT32_MAX){j=uint32_t(b->rest.size());b->rest.push_back(v[t[k]]);}b->tri.push_back(j);}
    }
    NSImage *paint=bun?s.bunned:s.paint;auto skin=stuff(paint,l.skin,.70),locks=stuff(paint,l.hair,.86);
    auto part=[&](const std::vector<uint32_t> &t,SCNMaterial *m){
        std::vector<Point> own;std::vector<uint32_t> at(v.size(),UINT32_MAX),e;for(auto i:t){if(at[i]==UINT32_MAX){at[i]=uint32_t(own.size());own.push_back(v[i]);}e.push_back(at[i]);}
        auto n=[SCNNode nodeWithGeometry:solid(own,element(e),m)];[b->root addChildNode:n];return n;};
    part(hair,locks);part(still,skin);
    uint32_t places=0;b->weld=welded(b->rest,places);b->flat=slopes(b->rest,b->tri,b->weld,places);b->faces=element(b->tri);
    b->front=[SCNNode node];[b->root addChildNode:b->front];b->front.geometry=solid(b->rest,b->faces,skin);
    // Behind the lips: a dark pocket and two rows of teeth.
    std::vector<uint32_t> t;constexpr int round=32;
    auto edge=[&](float at)->F3{   // the cut itself, from one corner (-1) to the other
        const float from=s.v[s.seam.front()].p.x,to=s.v[s.seam.back()].p.x,x=from+(to-from)*(at+1)/2;size_t k=1;while(k+1<s.seam.size()&&s.v[s.seam[k]].p.x<x)k++;
        const uint32_t a=s.seam[k-1],b=s.seam[k];const float w=std::clamp((x-s.v[a].p.x)/std::max(1e-6f,s.v[b].p.x-s.v[a].p.x),0.f,1.f);return simd_mix(v[a].p,v[b].p,w);};
    const F3 middle=edge(0);
    for(int r=0;r<5;r++)for(int k=0;k<round;k++){
        const float a=(k+.5f)*2*float(M_PI)/round,open=std::sqrt(std::abs(std::sin(a)));const bool under=std::sin(a)<0;
        constexpr float wide[]={1.f,.97f,.95f,.8f,.2f},back[]={0,.0025f,.008f,.020f,.029f},rise[]={0,.0012f,.005f,.006f,.001f};
        F3 at=edge(std::cos(a));at.x=middle.x+(at.x-middle.x)*wide[r];at.y+=(under?-1:1)*rise[r]*open;at.z-=back[r];
        b->bowl.push_back({at,{0,0,1},0,0,0,under});
        b->tint.push_back(r==0?F3{.52f,.20f,.18f}:under?F3{.36f,.075f,.07f}*(r<4?1.f:.4f):F3{.17f,.03f,.03f}*(r<3?1.f:.45f));
        if(r){uint32_t i=(r-1)*round+k,j=(r-1)*round+(k+1)%round;t.insert(t.end(),{i,j,i+round,j,j+round,i+round});}
    }
    for(int row=0;row<2;row++){
        const uint32_t from=uint32_t(b->bowl.size());constexpr int many=20;
        for(int k=0;k<=many;k++)for(int e=0;e<2;e++){
            float x=(k/float(many)*2-1)*.0145f,z=middle.z-.0088f-32*x*x,gum=row?-.0098f:.0040f,tip=row?-.0062f:-.0026f;
            b->bowl.push_back({{x,1.5662f+(e?tip:gum),z},simd_normalize(F3{x*14,0,1}),0,0,0,row==1});b->tint.push_back(F3{.52f,.46f,.35f}*((k%3==0?.86f:1.f)*(row?.86f:1.f)));
            if(k&&e){uint32_t i=from+2*(k-1);t.insert(t.end(),{i,i+1,i+2,i+1,i+3,i+2});}
        }
    }
    b->bowlFaces=element(t);b->mouth=[SCNNode node];b->mouth.castsShadow=NO;[b->root addChildNode:b->mouth];
    if(l.cut==Scarf)scarf(b->root,l.cloth);
    [b->root enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){n.categoryBitMask=Head::figureBit;}];
    return b;
}
static void express(Bust &b,const Mood &m){
    auto far=[](const Mood &a,const Mood &c){return std::max({std::abs(a.shock-c.shock),std::abs(a.pain-c.pain),std::abs(a.anger-c.anger),std::abs(a.blink-c.blink),std::abs(a.jaw-c.jaw)});};
    if(b.drawn&&far(m,b.shown)<.015f)return;
    b.drawn=true;b.shown=m;static std::vector<Point> v;v=b.rest;for(auto &q:v)q.p=perform(q.p,m,*b.look,q.below);
    auto sum=slopes(v,b.tri,b.weld,uint32_t(b.flat.size()));
    // The rim keeps the normals of the skin it joins: only what the face itself did is added.
    for(size_t i=0;i<v.size();i++){F3 was=b.flat[b.weld[i]],n=v[i].n*simd_length(was)+(sum[b.weld[i]]-was);if(simd_length(n)>1e-12f)v[i].n=simd_normalize(n);}
    b.front.geometry=solid(v,b.faces,b.front.geometry.firstMaterial);
    b.mouth.hidden=m.jaw<.04f;if(b.mouth.hidden)return;
    static SCNMaterial *wet=nil;if(!wet){wet=stuff(NSColor.whiteColor,0xffffff,.55);wet.doubleSided=YES;}
    v=b.bowl;for(auto &q:v){F3 d=q.p;q.p=perform(F3{d.x,d.y,std::max(d.z,.06f)},m,*b.look,q.below);q.p.z+=d.z-std::max(d.z,.06f);}
    b.mouth.geometry=solid(v,b.bowlFaces,wet,&b.tint);
}

// Where her feelings come from. They follow the simulation clock, so a replay shows the same face.
static void portrait(SCNNode *body,int who,bool scarfed,const People::Walker &w,double grudge,double clock,bool near){
    static std::map<const void*,Bust*> busts;auto &b=busts[(__bridge const void*)body];if(!b||b->root.parentNode!=body){delete b;b=build(body,who,scarfed);}
    const auto turn=rig[17].simdOrientation;b->root.simdOrientation=turn;b->root.simdPosition=rig[17].simdPosition+simd_act(turn,F3{0,0,-.009f});
    if(!near&&b->drawn)return;
    Mood to;const float t=float(clock)+who*1.37f;
    // Every three or four seconds, a tenth of a second down and a little longer up.
    float beat=std::fmod(t,3.1f+.13f*(who%7));
    if(w.state==People::Walker::Dodge)to.shock=float(std::clamp(w.alarm*1.25,0.,1.)),to.jaw=.62f*to.shock;
    else if(w.state==People::Walker::Down){to.pain=w.still>.35?.62f:1.f;to.jaw=w.still>.35?.12f:.55f;}
    else if(w.state==People::Walker::Rise){to.pain=float(.62*(1-.45*w.progress));to.jaw=.10f+.12f*std::max(0.f,std::sin(t*4.6f));}
    if(grudge>0){float on=float(Game::ease(std::min(grudge,2.4-grudge)/.25));to.pain*=1-on;to.anger=on;to.jaw=on*(.30f+.45f*std::abs(std::sin(t*9.5f)*std::sin(t*3.7f+.6f)));}
    const double passed=clock-b->at;b->at=clock;const bool jump=!b->drawn||passed<0||passed>.25;auto &m=b->felt;
    auto ease=[&](float &x,float goal,float rate){x=jump?goal:x+(goal-x)*(1-std::exp(-float(passed)*rate));};
    ease(m.shock,to.shock,16);ease(m.pain,to.pain,to.pain>m.pain?24:5);ease(m.anger,to.anger,10);ease(m.jaw,to.jaw,22);
    m.blink=beat<.08f?beat/.08f:beat<.22f?1-(beat-.08f)/.14f:0;
    express(*b,m);
}
}

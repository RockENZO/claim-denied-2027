// The woman with the cane, as the 2007 street has her: white set hair, a thin yellow jumper down to the wrists, a dark brown
// skirt to the knee, brown stockings, black shoes. There is no scan of a woman in the bundle, so she is sculpted in bind space
// from the shared one. The topology, texture layout and joints stay the same, so she walks, falls and gets up like the others.
namespace Lady {
enum Zone {Hair,Knit,Cuff,Hose,Shoe,Skin,Zones};
struct Figure {NSData *mesh[2]={};NSImage *paint=nil;};   // mesh: hair set, hair flat under a headscarf
static float ramp(float a,float b,float x){float t=std::clamp((x-a)/(b-a),0.f,1.f);return t*t*(3-2*t);}
static float bump(float d){float w=std::max(0.f,1-d*d);return w*w;}
// Closest point on a bone, as a share of its length, and the offset from it.
static F3 off(F3 p,F3 a,F3 b,float &t){F3 d=b-a;t=simd_dot(p-a,d)/simd_dot(d,d);return p-a-d*std::clamp(t,0.f,1.f);}
static float along(std::initializer_list<std::pair<float,float>> curve,float t){
    auto a=curve.begin();if(t<=a->first)return a->second;
    for(auto b=a+1;b!=curve.end();a=b++)if(t<=b->first)return a->second+(b->second-a->second)*ramp(a->first,b->first,t);
    return a->second;
}
static const Figure& figure(){
    static Figure made;if(made.paint)return made;
    const size_t count=sourceData.length/52,tris=runnerFaces.length/12;
    auto src=(const float*)sourceData.bytes;auto idx=(const uint32_t*)runnerFaces.bytes;
    NSBitmapImageRep *out=[rgba(runnerDiffuse) copy];const int W=int(out.pixelsWide),H=int(out.pixelsHigh);uint8_t *px=out.bitmapData;
    const std::vector<uint8_t> scan(px,px+4*size_t(W)*H);
    // Texture seams split vertices that share a place. Whatever is worked out from colour is averaged over each place,
    // then over its neighbours, or the seams would open.
    std::unordered_map<uint64_t,uint32_t> places;std::vector<uint32_t> of(count);places.reserve(count);
    for(size_t i=0;i<count;i++){
        auto v=src+13*i;auto q=[&](int k){return uint64_t(int64_t(std::lround(v[k]*50000))+1000000)&0x1fffff;};
        of[i]=places.emplace(q(0)|q(1)<<21|q(2)<<42,uint32_t(places.size())).first->second;
    }
    const size_t n=places.size();
    struct Mask {float hair=0,denim=0;};std::vector<Mask> soft(n);std::vector<float> share(n,0);std::vector<F3> way0(n,F3{});
    for(size_t i=0;i<count;i++){
        auto v=src+13*i;const uint8_t *q=px+4*(size_t(std::clamp(int(v[7]*H),0,H-1))*W+std::clamp(int(v[6]*W),0,W-1));
        float r=q[0]/255.f,g=q[1]/255.f,b=q[2]/255.f,lum=.3f*r+.59f*g+.11f*b,x=std::abs(v[0]),y=v[1],z=v[2];
        bool scalp=y>1.5f&&lum<.36f&&r>=b&&(y>1.615f||z<-.03f)&&!(z>.055f&&y<1.69f);
        // A fuller front than the scan's receding one.
        scalp|=y>1.728f-.55f*std::max(0.f,x-.040f)&&y>1.66f&&(z<.055f||y>1.70f);
        auto &m=soft[of[i]];m.hair+=scalp;m.denim+=b>r+.012f&&y<.24f;share[of[i]]++;way0[of[i]]+=F3{v[3],v[4],v[5]};
    }
    for(size_t i=0;i<n;i++){soft[i].hair/=share[i];soft[i].denim/=share[i];}
    for(int pass=0;pass<16;pass++){
        std::vector<Mask> sum=soft;std::vector<float> w(n,1);
        for(size_t t=0;t<tris;t++)for(int k=0;k<3;k++){uint32_t a=of[idx[3*t+k]],b=of[idx[3*t+(k+1)%3]];
            sum[a].hair+=soft[b].hair;sum[a].denim+=soft[b].denim;w[a]++;sum[b].hair+=soft[a].hair;sum[b].denim+=soft[a].denim;w[b]++;}
        for(size_t i=0;i<n;i++)soft[i]={sum[i].hair/w[i],sum[i].denim/w[i]};
    }
    std::vector<std::array<float,Zones>> zone(count);std::vector<simd_float4> sleek(count,simd_float4{});
    for(int flat=0;flat<2;flat++){
        NSMutableData *data=[sourceData mutableCopy];auto v=(float*)data.mutableBytes;
        for(size_t i=0;i<count;i++,v+=13){
            F3 p={v[0],v[1],v[2]},normal=way0[of[i]];normal=simd_length(normal)>1e-3f?simd_normalize(normal):F3{v[3],v[4],v[5]};auto ids=(const unsigned char*)(v+8);
            float leg[2]={},arm[2]={},hand=0,skull=0,foot=0;
            for(int j=0;j<4;j++){int b=ids[j];float w=v[9+j];for(int s=0;s<2;s++){
                if(b==1+4*s||b==2+4*s)leg[s]+=w;if(b==3+4*s||b==4+4*s)foot+=w;if(b==13+8*s||b==14+8*s)arm[s]+=w;if(b==15+8*s)hand+=w;}
                if(b>=17&&b<=19)skull+=w;}
            std::array<float,Zones> z={};const float hair=soft[of[i]].hair,denim=soft[of[i]].denim,y=p.y,wide=std::abs(p.x),side=p.x<0?-1:1;
            F3 to=p;
            // Trunk: a small rib cage with a bust, a waist, a soft belly and the start of a stoop. The jumper is tucked in.
            const float trunk=std::clamp(1-(arm[0]+arm[1]+hand)*1.15f,0.f,1.f)*ramp(.84f,.94f,y)*(1-ramp(1.40f,1.47f,y));
            if(trunk>0){
                float narrow=.90f-.055f*bump((y-1.09f)/.17f)-.22f*(1-ramp(1.0f,1.085f,y)),deep=.93f-.03f*bump((y-1.10f)/.15f)-.24f*(1-ramp(1.0f,1.085f,y));
                F3 q={p.x*narrow,p.y,(p.z+.055f)*deep-.055f};
                // Broad creases stay, the small ones go: the wool is thin and lies close.
                if(p.z>-.03f){
                    q.z+=.034f*bump((wide-.068f)/.085f)*bump((y-1.225f)/.105f)+.012f*bump((y-1.03f)/.11f)*bump(p.x/.17f);
                }else q.z-=.016f*bump((y-1.335f)/.13f)*bump(p.x/.17f);
                to=simd_mix(p,q,trunk);
            }
            // Under the skirt she can be as slight as it takes: nobody sees it, and the cloth hangs clear in every pose.
            if(const float seat=std::clamp(1-(arm[0]+arm[1]+hand)*1.15f,0.f,1.f)*ramp(.76f,.84f,y)*(1-ramp(1.0f,1.06f,y));seat>0){to.z+=(-.045f-to.z)*.26f*seat;to.x*=1-.16f*seat;}
            if(y>.93f&&y<1.05f&&trunk>.5f){
                // The jumper's hem stays with the waistband, whatever the legs do.
                to.y=1.045f-(1.05f-y)*.18f;auto own=(unsigned char*)(v+8);for(int j=0;j<4;j++)if(own[j]==1||own[j]==5)own[j]=0;
            }
            to.y-=.013f*bump((wide-.15f)/.09f)*bump((y-1.42f)/.10f);        // rounder shoulders
            // Sleeves and legs: thin limbs, with a little of the scan's own shape left on them.
            for(int s=0;s<2;s++){
                if(arm[s]+hand>.02f&&(s?p.x<0:p.x>0)){
                    float t=0,u=0;F3 a=off(p,restPos[13+8*s],restPos[14+8*s],t),b=off(p,restPos[14+8*s],restPos[15+8*s],u);
                    const bool fore=simd_length_squared(b)<simd_length_squared(a);F3 d=fore?b:a;float at=fore?1+u:t,r=std::max(1e-4f,simd_length(d));
                    float want=along({{0,.055f},{.45f,.043f},{1,.038f},{1.3f,.0365f},{1.80f,.0285f},{1.86f,.031f},{1.94f,.031f},{1.98f,.026f}},at);
                    if(simd_dot(normal,d)<-.3f*r)want-=.006f;
                    float by=std::clamp(arm[s]*1.2f,0.f,1.f)*ramp(.02f,.42f,at)*(1-ramp(1.95f,2.f,at));
                    to=simd_mix(to,p+d*((want+(r-.045f)*.18f)/r-1),by);
                }
                if(leg[s]+foot*denim>.02f&&(s?p.x<0:p.x>0)){
                    float t=0,u=0;F3 a=off(p,restPos[1+4*s],restPos[2+4*s],t),b=off(p,restPos[2+4*s],restPos[3+4*s],u);
                    const bool shin=y<restPos[2+4*s].y;F3 d=shin?b:a;const float at0=1+u;if(shin)d.y*=.2f*(1-ramp(1.05f,1.25f,at0));float at=shin?1+u:t,r=std::max(1e-4f,simd_length(d));
                    float want=along({{0,.066f},{.5f,.060f},{.88f,.052f},{1,.053f},{1.10f,.0485f},{1.32f,.053f},{1.55f,.046f},{1.85f,.0345f},{2.1f,.035f}},at);
                    float by=std::clamp((leg[s]+foot)*1.2f,0.f,1.f)*ramp(.05f,.5f,at)*(at<1.8f?1.f:ramp(.12f,.35f,denim));const float hose=shin?ramp(1.05f,1.25f,at)*by:0;
                    if(at>1.4f&&d.z<0&&shin)want+=.004f;                      // the calf stands behind the bone
                    if(simd_dot(normal,d)<-.3f*r)want-=.007f;                 // the inside of the scan's trouser leg
                    to=simd_mix(to,p+d*((want+(r-.075f)*.045f*(1-hose))/r-1),by);
                    if(hose>0){
                        // Stockings are smooth: round shading, and none of the trouser hem's own swing at the ankle.
                        F3 out=simd_normalize(d);sleek[i]=simd_make_float4(out,hose);
                        auto own=(unsigned char*)(v+8);if(hose>.99f){float heel=1-ramp(.085f,.15f,y);own[0]=2+4*s;own[1]=3+4*s;own[2]=own[3]=own[1];v[9]=1-heel;v[10]=heel;v[11]=v[12]=0;}
                    }
                }
            }
            if(y<.17f&&denim<.5f&&foot>.3f){const F3 a=restPos[p.x>0?3:7];float by=1-ramp(.2f,.5f,denim);to.x-=(p.x-a.x)*.13f*by;to.z-=(p.z-a.z)*.09f*by;}   // smaller shoes
            // Neck and face: slighter all over, smooth where the beard was.
            if(y>1.40f&&wide<.13f){
                float neck=ramp(1.41f,1.45f,y)*(1-ramp(1.49f,1.535f,y))*(1-.8f*ramp(.25f,.9f,skull)*ramp(.0f,.05f,p.z));
                to.x*=1-.15f*neck;to.z+=(-.078f-to.z)*.13f*neck;
                float face=skull*ramp(-.02f,.04f,p.z);
                to.x*=1-face*(.145f*bump((y-1.525f)/.068f)+.035f*bump((y-1.59f)/.05f));
                to.y+=face*.007f*bump((y-1.503f)/.04f);to.z-=face*(.009f*bump((y-1.52f)/.036f)+.010f*bump((y-1.665f)/.028f)*bump(p.x/.07f));
                float nose=face*bump(p.x/.030f)*bump((y-1.595f)/.036f)*ramp(.075f,.10f,p.z);
                to.z-=.012f*nose;to.x*=1-.22f*nose;
                to+=normal*(-.0045f*face*bump((y-1.535f)/.045f)*ramp(.02f,.05f,wide+.4f*std::max(0.f,1.54f-y)));
            }
            if(hair>0&&y>1.5f){
                // Set and sprayed: an even cap of loose curls, close at the nape, over the tops of the ears.
                float curl=std::sin(150*p.x+3*std::sin(70*p.y))*std::sin(140*p.y+2.5f*std::sin(80*p.z))+.6f*std::sin(155*p.z+2.7f*std::sin(65*p.x));
                float thick=(flat?.002f:.0135f)*ramp(1.53f,1.63f,y)+.003f,loose=flat?0:.0026f*curl;
                F3 way=simd_normalize(simd_mix(normal,simd_normalize(p-F3{0,1.665f,-.035f}),.65f));
                to+=way*(ramp(.30f,1.f,hair)*(thick+loose));
            }
            // Ears lie back under the curls.
            to.x-=side*.010f*bump((y-1.625f)/.05f)*bump((p.z+.02f)/.045f)*ramp(.082f,.094f,wide)*(1-hair);
            v[0]=to.x;v[1]=to.y;v[2]=to.z;
            if(flat)continue;
            float t=0,u=0;(void)off(p,restPos[p.x>0?14:22],restPos[p.x>0?15:23],u);(void)t;
            const float limb=arm[0]+arm[1]+hand;
            z[Hair]=ramp(.25f,.7f,hair)*(y>1.5f);
            z[Knit]=limb>.35f?1-ramp(.945f,.955f,u):y>.93f&&y<1.6f&&skull<.3f?1:0;
            z[Cuff]=limb>.35f?ramp(.80f,.81f,u)*(1-ramp(.945f,.955f,u)):0;
            z[Hose]=y<1.0f&&limb<.3f&&(y>.17f||denim>.5f);z[Shoe]=y<.17f&&denim<=.5f;
            z[Skin]=skull>.2f;zone[i]=z;
        }
        // The scan's tight shirt creases at the armpits and across the ribs. Wool does not: smooth them out, a step in and
        // nearly the same step back out each time, so she keeps her shape. The hem, the cuffs and the neck stay put.
        {
            v=(float*)data.mutableBytes;std::vector<F3> spot(n);std::vector<float> loose(n,1);
            for(size_t i=0;i<count;i++){
                const F3 p={src[13*i],src[13*i+1],src[13*i+2]};auto ids=(const unsigned char*)(src+13*i+8);float limb=0,skull=0;for(int j=0;j<4;j++){int b=ids[j];float w=src[13*i+9+j];if(b==13||b==14||b==21||b==22)limb+=w;if(b==15||b==23)skull+=w;if(b>=17&&b<=19)skull+=w;}
                float u=0;(void)off(p,restPos[p.x>0?14:22],restPos[p.x>0?15:23],u);
                spot[of[i]]={v[13*i],v[13*i+1],v[13*i+2]};
                loose[of[i]]=std::min(loose[of[i]],std::clamp(1-2*skull,0.f,1.f)*(limb>.5f?1-ramp(.45f,.7f,u):ramp(1.06f,1.10f,p.y)*(1-ramp(1.41f,1.45f,p.y))));
            }
            std::vector<F3> sum(n);std::vector<float> w(n);
            for(int pass=0;pass<24;pass++){
                std::fill(sum.begin(),sum.end(),F3{});std::fill(w.begin(),w.end(),0);
                for(size_t t=0;t<tris;t++)for(int k=0;k<3;k++){uint32_t a=of[idx[3*t+k]],b=of[idx[3*t+(k+1)%3]];if(loose[a]>0||loose[b]>0){sum[a]+=spot[b];w[a]++;sum[b]+=spot[a];w[b]++;}}
                for(size_t i=0;i<n;i++)if(loose[i]>0&&w[i]>0)spot[i]+=(sum[i]/w[i]-spot[i])*((pass%2?-.52f:.5f)*loose[i]);
            }
            for(size_t i=0;i<count;i++)if(loose[of[i]]>0)for(int k=0;k<3;k++)v[13*i+k]=spot[of[i]][k];
        }
        // Fresh normals for the new shape, shared across the seams.
        v=(float*)data.mutableBytes;std::vector<F3> sum(n,F3{});auto at=[&](uint32_t i){return F3{v[13*i],v[13*i+1],v[13*i+2]};};
        for(size_t t=0;t<tris;t++){F3 a=at(idx[3*t]),c=simd_cross(at(idx[3*t+1])-a,at(idx[3*t+2])-a);for(int k=0;k<3;k++)sum[of[idx[3*t+k]]]+=c;}
        for(size_t i=0;i<count;i++){F3 m=sum[of[i]];float l=simd_length(m);if(l<1e-12f)continue;m/=l;if(simd_dot(m,F3{v[13*i+3],v[13*i+4],v[13*i+5]})<0)continue;for(int k=0;k<3;k++)v[13*i+3+k]=m[k];}
        for(size_t i=0;i<count;i++)if(sleek[i].w>0){F3 m=simd_normalize(simd_mix(F3{v[13*i+3],v[13*i+4],v[13*i+5]},sleek[i].xyz,sleek[i].w));for(int k=0;k<3;k++)v[13*i+3+k]=m[k];}
        made.mesh[flat]=data;
    }
    // Repaint the scan's texture through the same layout. Zones are interpolated, so their borders are not saw-toothed.
    std::vector<uint8_t> done(size_t(W)*H,0);
    auto paint=[&](uint8_t *q,const std::array<float,Zones> &z,F3 p){
        float c[3]={q[0]/255.f,q[1]/255.f,q[2]/255.f},lum=.3f*c[0]+.59f*c[1]+.11f*c[2];
        auto lay=[&](float w,F3 to){for(int k=0;k<3;k++)c[k]+=(std::clamp(to[k],0.f,1.f)-c[k])*std::clamp(w,0.f,1.f);};
        const float edge=.12f;auto in=[&](float w){return ramp(.5f-edge,.5f+edge,w);};
        if(z[Skin]>0){
            float beard=ramp(.52f,.36f,lum)*(1-ramp(1.598f,1.612f,p.y)),grey=.96f+.06f*std::sin(90*p.x+60*p.y)*std::sin(75*p.z);
            lay(in(z[Skin])*beard,F3{.76f,.575f,.49f}*grey*(.93f+.2f*lum));
            lay(in(z[Skin])*.22f,F3{.80f,.665f,.60f}*(.55f+.75f*lum));                                       // paler, older
            // One even skin from the ears to the chin: the scan's stubble has no clean edge to work from.
            float jaw=(1-ramp(1.585f,1.606f,p.y))*ramp(1.455f,1.49f,p.y)*std::max(1-ramp(.045f,.07f,p.z),ramp(1.562f,1.545f,p.y))*(p.z>-.03f);
            lay(in(z[Skin])*jaw*.85f,F3{.70f,.545f,.475f}*grey);
            if(p.y>1.60f&&(std::abs(p.x)>.066f||p.y>1.69f))lay(in(z[Skin])*ramp(.40f,.30f,lum),F3{.66f,.655f,.64f});                  // stray dark hair at the temples
            float brow=bump((p.y-1.658f)/.020f)*ramp(.40f,.22f,lum)*(p.z>.03f);lay(in(z[Skin])*brow*(.66f+.32f*ramp(1.652f,1.661f,p.y)),F3{.70f,.60f,.54f});
            float lips=bump(p.x/.030f)*bump((p.y-1.5605f)/.0085f)*(p.z>.05f);lay(in(z[Skin])*lips*.75f,F3{.66f,.27f,.28f}*(.75f+.6f*lum));
        }
        float rib=.985f+.03f*std::sin(p.y*1250+p.x*300);
        lay(in(z[Hose]),F3{.335f,.205f,.155f}*(1.f+.07f*lum));lay(in(z[Shoe]),F3{.060f,.054f,.052f}*(.7f+1.1f*lum));
        float fold=std::clamp((lum-.36f)*.3f,-.035f,.03f);   // the sleeve below the scan's own hem has none, so the rest may not stand out
        lay(in(z[Knit]),F3{.95f,.835f,.565f}*((.95f+(z[Skin]>.5f?0:z[Cuff]>.5f?0:fold))*rib*(1-.09f*in(z[Cuff]))));
        float strand=.5f+.5f*std::sin(520*p.x+5*std::sin(150*p.y)+3*std::sin(210*p.z));
        lay(in(z[Hair]),F3{.86f,.855f,.835f}*(lum<.32f?.60f+1.3f*lum:.80f+.09f*strand));
        for(int k=0;k<3;k++)q[k]=uint8_t(std::clamp(c[k]*255+.5f,0.f,255.f));
    };
    bands(H,[&](int top,int end){for(size_t t=0;t<tris;t++){
        const uint32_t *f=idx+3*t;const float *a=src+13*f[0],*b=src+13*f[1],*c=src+13*f[2];
        float ax=a[6]*W,ay=a[7]*H,bx=b[6]*W,by=b[7]*H,cx=c[6]*W,cy=c[7]*H,area=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax);if(std::abs(area)<1e-9f)continue;
        // Two texels over the edge, so filtering at a seam finds the new colour.
        float grow=std::min(1.5f,2.2f*(std::hypot(bx-ax,by-ay)+std::hypot(cx-bx,cy-by)+std::hypot(ax-cx,ay-cy))/3/std::abs(area));
        int x0=std::max(0,int(std::min({ax,bx,cx}))-2),x1=std::min(W-1,int(std::max({ax,bx,cx}))+3),y0=std::max(top,int(std::min({ay,by,cy}))-2),y1=std::min(end-1,int(std::max({ay,by,cy}))+3);
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
            float sx=x+.5f,sy=y+.5f,w0=((bx-sx)*(cy-sy)-(by-sy)*(cx-sx))/area,w1=((cx-sx)*(ay-sy)-(cy-sy)*(ax-sx))/area,w2=1-w0-w1;
            float low=std::min({w0,w1,w2});auto &mark=done[size_t(y)*W+x];
            if(low<-grow||mark==2||(mark==1&&low<-.001f))continue;
            std::array<float,Zones> z;for(int k=0;k<Zones;k++)z[k]=std::clamp(w0*zone[f[0]][k]+w1*zone[f[1]][k]+w2*zone[f[2]][k],0.f,1.f);
            const size_t at=4*(size_t(y)*W+x);std::copy_n(&scan[at],3,px+at);
            paint(px+at,z,w0*F3{a[0],a[1],a[2]}+w1*F3{b[0],b[1],b[2]}+w2*F3{c[0],c[1],c[2]});mark=low>=-.001f?2:1;
        }
    }});
    // Carry the colours a little further into the gutters for the smaller mip levels.
    for(int pass=0;pass<4;pass++){
        std::vector<size_t> edge;for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){size_t i=size_t(y)*W+x;if(!done[i]&&(done[i-1]|done[i+1]|done[i-W]|done[i+W]))edge.push_back(i);}
        std::vector<uint8_t> tone(edge.size()*3);
        for(size_t e=0;e<edge.size();e++){int sum[3]={},n=0;for(long d:{-1l,1l,-long(W),long(W)})if(done[edge[e]+d]){n++;for(int k=0;k<3;k++)sum[k]+=px[4*(edge[e]+d)+k];}for(int k=0;k<3;k++)tone[3*e+k]=uint8_t(sum[k]/n);}
        for(size_t e=0;e<edge.size();e++){done[edge[e]]=1;std::copy_n(&tone[3*e],3,px+4*edge[e]);}
    }
    made.paint=picture(out);return made;
}
}

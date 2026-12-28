// Grab3D Elderly Woman head on the shared stunt skeleton. Keep the glove,
// skirt anchors and boot weights in the same bind space as the street cast.
static SCNGeometry *geometry(NSString *);
static NSImage *surface(NSString *);
namespace Lady {
// The neck is part of the head mesh. Place its bottom ring inside the
// jumper and scale around the jaw, not around the feet.
static void portrait(SCNNode *body,int who,bool scarf){
    SCNNode *head=[body childNodeWithName:@"Elder" recursively:NO];
    if(!head){
        SCNGeometry *geo=[geometry(@"Elder") copy];
        auto mat=[SCNMaterial material];mat.lightingModelName=SCNLightingModelPhysicallyBased;
        static NSImage *albedo=surface(@"Elder");
        mat.diffuse.contents=albedo;mat.diffuse.mipFilter=SCNFilterModeLinear;
        mat.roughness.contents=@.79;
        geo.firstMaterial=mat;
        head=[SCNNode nodeWithGeometry:geo];head.name=@"Elder";[body addChildNode:head];
    }
    F3 scale={scarf?.89f:who==16?.96f:who==21?1.04f:1.f,scarf?.93f:who==25?.97f:1.f,scarf?.86f:1.f};
    auto turn=rig[17].simdOrientation;
    head.simdScale=scale;head.simdOrientation=turn;
    head.simdPosition=rig[17].simdPosition+simd_act(turn,F3{0,1.5f*(1-scale.y)+(scarf?.012f:0.f),scarf?.014f:-.009f});
}
enum Zone {Knit,Cuff,Hose,Shoe,Skin,Zones};
struct Figure {NSData *mesh=nil;NSImage *paint=nil;};
using Sculpt::ramp;using Sculpt::bump;using Sculpt::off;using Sculpt::along;
static const Figure& figure(){
    static Figure made;if(made.paint)return made;
    const size_t count=sourceData.length/52,tris=runnerFaces.length/12;
    auto src=(const float*)sourceData.bytes;auto idx=(const uint32_t*)runnerFaces.bytes;
    NSBitmapImageRep *out=[rgba(runnerDiffuse) copy];const int W=int(out.pixelsWide),H=int(out.pixelsHigh);uint8_t *px=out.bitmapData;
    // Whatever is worked out from colour is averaged over each place, then over its neighbours, or the texture seams would open.
    const auto welded=Sculpt::weld();auto &of=welded.of;const size_t n=welded.n;
    std::vector<float> soft(n),share(n);std::vector<F3> way0(n,F3{});
    for(size_t i=0;i<count;i++){
        auto v=src+13*i;const uint8_t *q=px+4*(size_t(std::clamp(int(v[7]*H),0,H-1))*W+std::clamp(int(v[6]*W),0,W-1));
        soft[of[i]]+=q[2]>q[0]+3&&v[1]<.24f;share[of[i]]++;way0[of[i]]+=F3{v[3],v[4],v[5]};
    }
    for(size_t i=0;i<n;i++)soft[i]/=share[i];
    for(int pass=0;pass<16;pass++){
        std::vector<float> sum=soft,w(n,1);
        for(size_t t=0;t<tris;t++)for(int k=0;k<3;k++){uint32_t a=of[idx[3*t+k]],b=of[idx[3*t+(k+1)%3]];
            sum[a]+=soft[b];sum[b]+=soft[a];w[a]++;w[b]++;}
        for(size_t i=0;i<n;i++)soft[i]=sum[i]/w[i];
    }
    std::vector<std::array<float,Zones>> zone(count);std::vector<simd_float4> sleek(count,simd_float4{});
    {
        NSMutableData *data=[sourceData mutableCopy];auto v=(float*)data.mutableBytes;
        for(size_t i=0;i<count;i++,v+=13){
            F3 p={v[0],v[1],v[2]},normal=way0[of[i]];normal=simd_length(normal)>1e-3f?simd_normalize(normal):F3{v[3],v[4],v[5]};auto ids=(const unsigned char*)(v+8);
            float leg[2]={},arm[2]={},hand=0,skull=0,foot=0;
            for(int j=0;j<4;j++){int b=ids[j];float w=v[9+j];for(int s=0;s<2;s++){
                if(b==1+4*s||b==2+4*s)leg[s]+=w;if(b==3+4*s||b==4+4*s)foot+=w;if(b==13+8*s||b==14+8*s)arm[s]+=w;if(b==15+8*s)hand+=w;}
                if(b>=17&&b<=19)skull+=w;}
            std::array<float,Zones> z={};const float denim=soft[of[i]],y=p.y,wide=std::abs(p.x);
            F3 to=p;
            // Trunk: a small rib cage with a bust, a waist, a soft belly and the start of a stoop. The jumper is tucked in.
            const float trunk=std::clamp(1-(arm[0]+arm[1]+hand)*1.15f,0.f,1.f)*ramp(.84f,.94f,y)*(1-ramp(1.40f,1.47f,y));
            if(trunk>0){
                // Cardigan cross sections at .93, .99, 1.05, 1.11, 1.17 and 1.23 m
                // (scripts/elder.py). Retain the existing ribbing and armholes.
                float h=y-.17f;
                float front=along({{.93f,.096f},{.99f,.118f},{1.05f,.124f},{1.11f,.093f},{1.17f,.058f},{1.23f,.030f}},h);
                float back=along({{.93f,-.150f},{.99f,-.143f},{1.05f,-.147f},{1.11f,-.152f},{1.17f,-.150f},{1.23f,-.121f}},h);
                float width=along({{.93f,.166f},{.99f,.153f},{1.05f,.178f},{1.11f,.185f},{1.17f,.197f},{1.23f,.124f}},h);
                float span=along({{1.1f,.120f},{1.20f,.114f},{1.27f,.106f},{1.34f,.093f},{1.40f,.062f}},y);
                F3 q={p.x*std::clamp(width/.18f,.77f,1.f),p.y,back+(p.z+.155f)*(front-back)/(span+.155f)};
                q.z+=.008f*bump((wide-.068f)/.072f)*bump((y-1.225f)/.105f);
                // Keep the fitted waistband under the skirt on the old seam.
                // The cardigan flares over trousers and would poke through it.
                float tuck=1-ramp(1.f,1.085f,y);
                F3 waist={p.x*(.90f-.055f*bump((y-1.09f)/.17f)-.22f*tuck),y,
                    (p.z+.055f)*(.93f-.03f*bump((y-1.10f)/.15f)-.24f*tuck)-.055f};
                if(p.z>-.03f)waist.z+=.012f*bump((y-1.03f)/.11f)*bump(p.x/.17f);
                to=simd_mix(p,simd_mix(waist,q,ramp(.98f,1.11f,y)),trunk);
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
            // Taper the shared collar into the new neck. Its old skull stays
            // inside the replacement, preserving the vertex and joint indices.
            if(y>1.45f&&wide<.135f){
                float inset=ramp(1.45f,1.51f,y)*(1-ramp(.105f,.135f,wide));
                to=simd_mix(to,F3{p.x*.30f,1.55f+(y-1.54f)*.40f,-.046f+p.z*.24f},inset);
            }
            v[0]=to.x;v[1]=to.y;v[2]=to.z;
            float t=0,u=0;(void)off(p,restPos[p.x>0?14:22],restPos[p.x>0?15:23],u);(void)t;
            const float limb=arm[0]+arm[1]+hand;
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
            Sculpt::smooth(spot,loose,welded,24);
            for(size_t i=0;i<count;i++)if(loose[of[i]]>0)for(int k=0;k<3;k++)v[13*i+k]=spot[of[i]][k];
        }
        Sculpt::normals(data,welded);v=(float*)data.mutableBytes;
        for(size_t i=0;i<count;i++)if(sleek[i].w>0){F3 m=simd_normalize(simd_mix(F3{v[13*i+3],v[13*i+4],v[13*i+5]},sleek[i].xyz,sleek[i].w));for(int k=0;k<3;k++)v[13*i+3+k]=m[k];}
        made.mesh=data;
    }
    auto paint=[&](uint8_t *q,const std::array<float,Zones> &z,F3 p){
        float c[3]={q[0]/255.f,q[1]/255.f,q[2]/255.f},lum=.3f*c[0]+.59f*c[1]+.11f*c[2];
        auto lay=[&](float w,F3 to){for(int k=0;k<3;k++)c[k]+=(std::clamp(to[k],0.f,1.f)-c[k])*std::clamp(w,0.f,1.f);};
        const float edge=.12f;auto in=[&](float w){return ramp(.5f-edge,.5f+edge,w);};
        lay(in(z[Skin]),F3{.78f,.60f,.52f}*(.76f+.4f*lum));
        float rib=.985f+.03f*std::sin(p.y*1250+p.x*300);
        lay(in(z[Hose]),F3{.335f,.205f,.155f}*(1.f+.07f*lum));lay(in(z[Shoe]),F3{.060f,.054f,.052f}*(.7f+1.1f*lum));
        float fold=std::clamp((lum-.36f)*.3f,-.035f,.03f);   // the sleeve below the scan's own hem has none, so the rest may not stand out
        lay(in(z[Knit]),F3{.95f,.835f,.565f}*((.95f+(z[Skin]>.5f?0:z[Cuff]>.5f?0:fold))*rib*(1-.09f*in(z[Cuff]))));
        for(int k=0;k<3;k++)q[k]=uint8_t(std::clamp(c[k]*255+.5f,0.f,255.f));
    };
    Sculpt::overpaint(out,zone,paint);
    made.paint=picture(out);return made;
}
}

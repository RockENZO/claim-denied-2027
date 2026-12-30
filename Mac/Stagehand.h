// The man who puts the boot in at the top of the slope and stands by the stop bar on the roof. The original has him in a black
// zip jacket, open over a white tee, with grey rings on the cuffs, drab trousers, black canvas shoes with white toe caps and a
// black beanie. It never shows his face: heavy, clean-shaven and ginger is ours, so that he is nobody's twin.
namespace Stagehand {
using Sculpt::ramp;using Sculpt::bump;using Sculpt::off;using Sculpt::along;
enum Zone {Skull,Sleeve,Fore,Foot,Trouser,Neck,Zones};   // Fore: how far down the forearm, 0 at the elbow, 1 at .8 of a hand past the wrist. Neck: .5 on the neckline, more on the cloth
struct Figure {NSData *mesh=nil;NSImage *paint=nil;};
static constexpr float span=1.4f,reach=.05f;
// Metres from the neckline of the scan's own shirt, negative on the skin. There the shirt turns in and meets the neck in one
// clean ring, so the ring is the border, not the colour of the scan, which is dark with baked shade on both sides of it.
static float collar(F3 p){
    static constexpr float rim[]={.0600f,.0650f,.0660f,.0665f,.0725f,.0775f,.0825f,.0890f,.0915f,.0865f,.0785f,.0725f,.0730f},
        high[]={1.4413f,1.4433f,1.4463f,1.4505f,1.4590f,1.4681f,1.4797f,1.4922f,1.5007f,1.5053f,1.5055f,1.5062f,1.5053f};   // every 15 degrees from the throat round to the nape
    const float z=p.z+.03f,at=std::abs(std::atan2(p.x,z))*12/float(M_PI);const int k=std::min(11,int(at));const float f=at-k;
    const float out=std::hypot(p.x,z)-(rim[k]+(rim[k+1]-rim[k])*f+.0015f),up=p.y-(high[k]+(high[k+1]-high[k])*f),far=std::hypot(out,up);
    return out>0&&up<.014f?far:-far;
}
// dressed: in his jacket. Otherwise the scan's own clothes, for whoever dyes them himself.
static const Figure& figure(bool dressed){
    static Figure all[2];auto &made=all[dressed];if(made.paint)return made;
    const size_t count=sourceData.length/52;auto src=(const float*)sourceData.bytes;const auto welded=Sculpt::weld();auto &of=welded.of;
    static const float black[3]={.052f,.054f,.060f},cotton[3]={.38f,.38f,.38f};
    NSBitmapImageRep *out=rgba(dyed(dressed?black:cotton,dressed?2:1).TIFFRepresentation);
    const int W=int(out.pixelsWide),H=int(out.pixelsHigh);const uint8_t *own=rgba(runnerDiffuse).bitmapData;
    std::vector<float> blue(welded.n,0),share(welded.n,0);
    for(size_t i=0;i<count;i++){auto v=src+13*i;const uint8_t *q=own+4*(size_t(std::clamp(int(v[7]*H),0,H-1))*W+std::clamp(int(v[6]*W),0,W-1));blue[of[i]]+=q[2]>q[0]+3&&v[1]<.24f;share[of[i]]++;}
    for(size_t i=0;i<welded.n;i++)blue[i]/=share[i];
    std::vector<std::array<float,Zones>> zone(count);std::vector<F3> spot(welded.n);std::vector<float> loose(welded.n,1),beard(welded.n,1);
    NSMutableData *data=[sourceData mutableCopy];auto v=(float*)data.mutableBytes;
    for(size_t i=0;i<count;i++,v+=13){
        const F3 p={v[0],v[1],v[2]},n={v[3],v[4],v[5]};auto ids=(const unsigned char*)(v+8);const float y=p.y,wide=std::abs(p.x);F3 to=p;
        float skull=0,arm=0,hand=0,foot=0;
        for(int j=0;j<4;j++){int b=ids[j];float w=v[9+j];if(b>=17&&b<=19)skull+=w;if(b==13||b==14||b==21||b==22)arm+=w;if(b==15||b==23)hand+=w;if(b==3||b==4||b==7||b==8)foot+=w;}
        const int e=p.x>0?14:22;float t=0,u=0;F3 a=off(p,restPos[e-1],restPos[e],t),b=off(p,restPos[e],restPos[e+1],u);const bool fore=simd_length_squared(b)<simd_length_squared(a);
        if(dressed){
            to=build(v,.55f);                                    // a few more lunches than the performer
            if(arm+hand>.02f){
                // Sleeves down to the wrist: they hang off the arm, and the cuff grips it.
                F3 d=fore?b:a;const float at=fore?1+u:t,r=std::max(1e-4f,simd_length(d));
                float want=along({{0,.070f},{.45f,.061f},{1,.054f},{1.3f,.053f},{1.66f,.0475f},{1.76f,.0425f}},at)+.0022f*std::sin(38*at+9*std::atan2(d.x,d.z))*(at<1.7f);
                want+=(r+.0042f-want)*ramp(1.42f,1.66f,at);   // the cuff follows the wrist, which is flat and off the bone, a few millimetres clear of it
                if(simd_dot(n,d)<-.3f*r)want-=.006f;             // the inside of the scan's short sleeve
                const float by=std::clamp((arm+hand)*1.2f,0.f,1.f)*ramp(.10f,.45f,at)*(1-ramp(1.940f,1.952f,at));
                to=simd_mix(to,p,ramp(1.5f,1.8f,at));            // the lunches stop short of the wrist: they used to swell it past the cuff
                to=simd_mix(to,p+d*((want+(r-.045f)*.15f*(1-ramp(1.42f,1.66f,at)))/r-1),by);
            }
        }
        if(skull>.05f&&y>1.42f){
            // A broad head: wide jaw, full cheeks, a double chin, a short thick nose and a low brow. The eyes stay where the blink expects them.
            const float front=ramp(-.05f,.05f,p.z),clear=1-bump((y-1.640f)/.022f)*ramp(.05f,.08f,p.z)*(wide<.062f);
            const float side=p.x<0?-1:1,cut=ramp(.012f,.05f,wide);
            to.x+=side*skull*cut*clear*(.0150f*bump((y-1.525f)/.058f)+.0125f*bump((y-1.580f)/.050f)+.0040f*bump((y-1.66f)/.07f));
            to.z+=skull*front*clear*(.0070f*bump((wide-.045f)/.036f)*bump((y-1.580f)/.040f)+.0060f*bump(p.x/.055f)*bump((y-1.492f)/.030f));
            to.y+=skull*front*(-.0060f*bump(p.x/.060f)*bump((y-1.500f)/.034f));
            const float nose=skull*bump(p.x/.034f)*bump((y-1.597f)/.034f)*ramp(.075f,.10f,p.z);
            to.x*=1+.30f*nose;to.z-=.0045f*nose*bump((y-1.585f)/.022f);to.y+=.0045f*nose;
            to.z+=skull*.0045f*bump(p.x/.055f)*bump((y-1.668f)/.014f)*ramp(.05f,.08f,p.z);
            to-=n*(.0040f*skull*front*bump((y-1.535f)/.045f));   // no beard
        }
        const float neck=ramp(1.415f,1.45f,y)*(1-ramp(1.50f,1.54f,y))*(1-ramp(.085f,.125f,wide))*(1-ramp(.6f,1.f,skull)*ramp(0.f,.05f,p.z));
        to.x*=1+.10f*neck;to.z+=(to.z+.03f)*.08f*neck;
        const float seam=y>1.36f&&y<1.56f&&arm+hand<.6f?collar(p):y<1.4f?reach:-reach;
        if(dressed&&seam>0&&skull<.6f)to+=n*(.0030f*ramp(.014f,.020f,seam)*ramp(1.36f,1.42f,y));   // the jacket lies on top of the tee's ribbed collar
        spot[of[i]]=to;
        const float limb=arm+hand;
        // The hem of the short sleeve, the scan's shirt creases and the gap under it have to go; collar, waist and wrists stay.
        // So do the scan's beard and the hair on its nape, which are modelled as lumps.
        // The lips are cut finer than the skin round them: pull on that border and it comes apart.
        const float mouth=(1-ramp(.034f,.048f,wide))*(1-ramp(.017f,.029f,std::abs(y-1.562f)))*(p.z>.03f),ear=bump((wide-.095f)/.022f)*bump((y-1.625f)/.055f)*bump((p.z+.015f)/.05f)*3;
        beard[of[i]]=std::min(beard[of[i]],skull>.3f?ramp(1.462f,1.480f,y)*(1-ramp(1.592f,1.612f,y))*std::clamp(1-mouth,0.f,1.f)*std::clamp(1-ear,0.f,1.f)*(1-ramp(.085f,.10f,p.z)*bump(p.x/.03f)):0.f);
        loose[of[i]]=std::min(loose[of[i]],!dressed||skull>.02f||y<1.02f&&limb<.3f?0.f:limb>.5f?1-ramp(1.55f,1.75f,fore?1+u:t):ramp(1.02f,1.07f,y)*(1-ramp(1.40f,1.44f,y)));
        zone[i]={ramp(.2f,.5f,skull),limb,std::clamp(fore?u/span:0.f,0.f,1.f),y<.115f&&limb<.3f?1-blue[of[i]]:0.f,y<.95f&&limb<.4f?1.f:0.f,std::clamp(.5f+.5f*seam/reach,0.f,1.f)};
    }
    if(dressed)Sculpt::smooth(spot,loose,welded,16);
    Sculpt::smooth(spot,beard,welded,36,.5f);
    v=(float*)data.mutableBytes;for(size_t i=0;i<count;i++)for(int k=0;k<3;k++)v[13*i+k]=spot[of[i]][k];
    Sculpt::normals(data,welded);made.mesh=data;
    Sculpt::overpaint(out,zone,[&](uint8_t *q,const std::array<float,Zones> &z,F3 p){
        float c[3]={q[0]/255.f,q[1]/255.f,q[2]/255.f},lum=.3f*c[0]+.59f*c[1]+.11f*c[2];const float wide=std::abs(p.x);
        auto lay=[&](float w,F3 to){for(int k=0;k<3;k++)c[k]+=(std::clamp(to[k],0.f,1.f)-c[k])*std::clamp(w,0.f,1.f);};
        if(z[Skull]>.5f&&p.y>(p.z>0?1.468f:1.535f)&&p.y<1.612f){
            const float lips=bump(p.x/.034f)*bump((p.y-1.5605f)/.011f)*(p.z>.05f);
            lay(ramp(.52f,.36f,lum)*(1-ramp(1.598f,1.612f,p.y))*(1-lips),F3{.74f,.55f,.46f}*(.90f+.30f*lum));lum=.3f*c[0]+.59f*c[1]+.11f*c[2];
        }
        if(z[Skull]>.3f&&p.z>0){
            // Weather in the cheeks and the nose.
            const float flush=bump((wide-.045f)/.032f)*bump((p.y-1.588f)/.034f)+.8f*bump(p.x/.022f)*bump((p.y-1.594f)/.022f);
            lay(.34f*flush,F3{.80f,.42f,.34f}*(.55f+.75f*lum));
            const float jaw=(1-ramp(1.580f,1.604f,p.y))*ramp(1.47f,1.49f,p.y)*(1-bump(p.x/.036f)*bump((p.y-1.5605f)/.014f));
            lay(.72f*jaw,F3{.735f,.545f,.455f}*(.985f+.03f*std::sin(900*p.x)*std::sin(870*p.y)));   // shaved this morning, more or less
        }
        if(z[Skull]>.5f&&p.y>(p.z>0?1.600f:1.535f)&&!(p.y>1.617f&&p.y<1.645f&&p.z>0&&wide<.066f))
            lay(ramp(.40f,.24f,lum),F3{.50f,.25f,.11f}*(.45f+2.1f*lum));
        if(dressed){
            const float seam=(2*z[Neck]-1)*reach,cloth=ramp(-.0006f,.0006f,seam),fold=.75f+3.2f*lum;
            const F3 jacket=F3{.056f,.058f,.064f};
            if(z[Sleeve]>.5f){
                const float at=z[Fore]*span,on=1-ramp(.962f,.968f,at);
                const float ring=at>.76f&&at<.94f?.5f+.5f*std::sin((at-.76f)*2*float(M_PI)/.060f-1.57f):0;
                lay(on,at>.10f?jacket*1.15f:jacket*std::min(1.5f,fold));lay(on*ramp(.45f,.60f,ring),F3{.40f,.41f,.42f});
            }else if(z[Trouser]<.5f&&p.y>.94f&&p.y<1.53f){
                const F3 tee=F3{.84f,.84f,.82f}*std::clamp(.72f+4.5f*lum,.7f,1.05f);const float neck=ramp(1.40f,1.42f,p.y);
                lay(cloth,jacket*std::min(1.5f,fold));
                // Unzipped: the tee shows in a strip that opens towards the neck, between two rows of teeth.
                const float half=.024f+.026f*ramp(1.30f,1.45f,p.y),line=p.x-.004f;
                if(p.z>.0f){lay(cloth*(1-ramp(half-.002f,half,std::abs(line))),tee);
                    lay(cloth*bump((std::abs(line)-half-.003f)/.0028f)*(.55f+.45f*(std::sin(p.y*1500)>0)),F3{.55f,.56f,.58f});}
                // The tee's own collar: a ribbed band of one width all the way round, stitched down along its lower edge.
                const float rib=.93f+.07f*std::sin(std::atan2(p.x,p.z+.03f)*190);
                lay(neck*cloth*(1-ramp(.0150f,.0162f,seam)),F3{.84f,.84f,.82f}*rib*(.70f+.30f*ramp(0.f,.005f,seam)));
                lay(neck*cloth*.45f*bump((seam-.0152f)/.0013f),F3{.36f,.36f,.37f});
                // Skin right up to the cloth: the scan has the old shirt's shade and colour baked in there.
                if(z[Skull]<.9f)lay((1-cloth)*ramp(-.012f,-.004f,seam),F3{.70f,.50f,.41f}*(1-.30f*ramp(-.004f,0.f,seam)));
            }
            if(z[Foot]>.5f){
                // Black canvas, white rubber: sole, toe cap, laces.
                const float x=wide-.165f,top=ramp(.045f,.06f,p.y);
                lay(1,F3{.060f,.060f,.064f}*(.85f+.6f*lum));
                lay(1-ramp(.027f,.030f,p.y),F3{.80f,.79f,.75f}*(.9f+.2f*lum));lay(bump((p.y-.020f)/.0035f),F3{.10f,.10f,.11f});
                lay(ramp(.122f,.126f,p.z),F3{.80f,.79f,.75f});
                lay(top*(p.z>.015f&&p.z<.112f)*(1-ramp(.021f,.024f,std::abs(x)))*ramp(.3f,.6f,std::sin(p.z*2*float(M_PI)/.017f)),F3{.84f,.83f,.80f});
            }
        }
        for(int k=0;k<3;k++)q[k]=uint8_t(std::clamp(c[k]*255+.5f,0.f,255.f));
    });
    made.paint=picture(out);return made;
}
}

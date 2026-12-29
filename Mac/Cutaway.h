#pragma once
// Replays cut to the performer's face for a moment after a bad hit. The original keeps its cameras behind the body and
// shows the face only in the corner window; here the figure in the shot can carry the same performance.
namespace Cutaway {
constexpr double hold=.85,least=.5,apart=3.2,late=1.1;   // seconds of the take, which a replay runs at half speed
constexpr float reaches[]={1.05f,.8f,1.3f},nearest=.55f; // metres to the lens
constexpr float seen=.42f,lost=.12f;                     // how squarely the face must look at it
static double began=-9,last=-9,clock=-1,tried=-9;  // on the take's clock
static F3 offset={};static float wanted=1;static Lead *star=nullptr;static bool on=false;static int shots=0,dodged=0;
static bool low=false;static int lows=0;      // lying on the ground beside a face that is pressed into it
static double hazeWas=0;                    // how deep a gap ambient occlusion bridges
static double nearWas=0,wideWas=0,until=-1,seenAt=-1;
// Where the performer was while the take was being shot. The replay shows the same poses, so a shot can be tried first.
struct Beat {double t;const void *who;F3 head,front,side,at[24];double ache;};
// One roll per throw or round: each starts its clock again, and the replay may show any of them.
static std::vector<std::vector<Beat>> rolls;
static Beat beat(Lead &l,SCNNode *who){
    Beat b{l.clock,(__bridge const void*)who,l.headIn(who),l.facing(who),
        simd_normalize(simd_mul(who.simdWorldTransform,simd_make_float4(simd_act(l.turns[17],F3{1,0,0}),0)).xyz),{},l.face.ache};
    for(int i=0;i<24;i++)b.at[i]=simd_mul(who.simdWorldTransform,simd_make_float4(l.joints[i],1)).xyz;
    return b;
}
static void end(SCNNode *lens){
    if(on){lens.camera.zNear=nearWas;lens.camera.fieldOfView=wideWas;lens.camera.screenSpaceAmbientOcclusionDepthThreshold=hazeWas;}
    on=low=false;if(star)star->filmed=false;star=nullptr;
}
static void place(SCNNode *lens,F3 head){
    lens.simdPosition=head+offset;lens.camera.zNear=.08;lens.camera.fieldOfView=33;
    // The golf course bridges a metre for the sake of its hills. This close, that smokes up whatever is behind a head.
    lens.camera.screenSpaceAmbientOcclusionDepthThreshold=std::min(hazeWas,.2);
    F3 z=simd_normalize(offset),x=simd_normalize(simd_cross(F3{0,1,0},z));
    lens.simdOrientation=simd_quaternion(simd_matrix(x,simd_cross(z,x),z));
}
// Shortest distance between two segments.
static float gap(F3 a,F3 b,F3 c,F3 d){
    F3 u=b-a,v=d-c,w=a-c;float A=simd_dot(u,u),B=simd_dot(u,v),C=std::max(simd_dot(v,v),1e-6f),D=simd_dot(u,w),E=simd_dot(v,w),q=A*C-B*B;
    float s=q>1e-6f?std::clamp((B*E-C*D)/q,0.f,1.f):0,t=std::clamp((B*s+E)/C,0.f,1.f);
    s=std::clamp((B*t-D)/std::max(A,1e-6f),0.f,1.f);return simd_length(w+u*s-v*t);
}
// The performer's own arms, legs and trunk, as fat bones, out of the way of the lens and of the line to the face.
static bool unmasked(const Beat &b,F3 way){
    F3 from=b.head+way*1.12f,to=b.head+simd_normalize(way)*.2f;auto &at=b.at;
    for(int i=1;i<24;i++){
        if(i>=16&&i<=19)continue;                       // neck and head
        const bool arm=(i>=13&&i<=15)||(i>=21&&i<=23);
        F3 tip=at[i];if(i==15||i==23)tip+=simd_normalize(at[i]-at[Stance::parent[i]])*.17f;   // fingers
        if(gap(from,to,at[Stance::parent[i]],tip)<(arm?.09f:.15f))return false;
    }
    return true;
}
// Other people between the two, bone by bone.
static bool crowded(const void *star,F3 from,F3 to){
    for(auto &f:figures){
        SCNNode *n=f.node;if(!n||n.hidden||(__bridge const void*)n==star)continue;
        const auto place=n.simdWorldTransform;F3 at[24];at[0]=simd_mul(place,simd_make_float4(f.at[0],1)).xyz;
        if(simd_distance(at[0],to)>3.2f)continue;
        for(int i=1;i<24;i++)at[i]=simd_mul(place,simd_make_float4(f.at[i],1)).xyz;
        for(int i=1;i<24;i++)if(gap(from,to,at[Stance::parent[i]],at[i])<(i>=16&&i<=19?.13f:i<=12&&i>8?.18f:.10f))return true;
    }
    return false;
}
// Nothing of the set in between, and nothing right behind the lens to be inside of.
static bool clear(SCNNode *world,const void *star,F3 head,F3 way){
    F3 to=head+simd_normalize(way)*.17f,from=head+way*1.12f;
    if(crowded(star,from,to))return false;
    auto hits=[&](SCNHitTestSearchMode mode){return [world hitTestWithSegmentFromPoint:SCNVector3Make(from.x,from.y,from.z) toPoint:SCNVector3Make(to.x,to.y,to.z)
        options:@{SCNHitTestBackFaceCullingKey:@NO,SCNHitTestOptionSearchMode:@(mode),SCNHitTestOptionCategoryBitMask:@(NSUInteger(~Head::figureBit&0x7fffffff))}];};
    if(!hits(SCNHitTestSearchModeAny).count)return true;
    // Dust can be seen through.
    for(SCNHitTestResult *hit in hits(SCNHitTestSearchModeAll))if(hit.node.opacity>.5)return false;
    return true;
}
// Height of whatever is underfoot at p, or NAN over nothing.
static float under(SCNNode *world,F3 p){
    NSArray<SCNHitTestResult*> *hits=[world hitTestWithSegmentFromPoint:SCNVector3Make(p.x,p.y+.35,p.z) toPoint:SCNVector3Make(p.x,p.y-1.2,p.z)
        options:@{SCNHitTestBackFaceCullingKey:@NO,SCNHitTestOptionSearchMode:@(SCNHitTestSearchModeClosest),SCNHitTestOptionCategoryBitMask:@(NSUInteger(~Head::figureBit&0x7fffffff))}];
    return hits.count?float(hits.firstObject.worldCoordinates.y):NAN;
}
constexpr float lying=.15f,floorSeen=-.2f;   // lens above the ground; a cheek is enough from down here
// The same bearing with the lens laid on the ground, or nothing if there is none to lie on.
static bool grounded(SCNNode *world,F3 head,F3 &way){
    F3 flat=F3{way.x,0,way.z};const float y=under(world,head+flat),here=under(world,head);
    if(std::isnan(y)||std::isnan(here)||head.y-here>.5f||std::abs(y-here)>.35f)return false;
    way=flat;way.y=std::max(y+lying,here+.10f)-head.y;return true;
}
// Stay with the face as it turns, no faster than an operator could.
static F3 follow(F3 way,F3 want,float dt){
    const float reach=simd_length(way);
    want.y=std::max(want.y,-.12f)+.14f;want=simd_normalize(want);way=simd_normalize(way);
    float off=std::acos(std::clamp(simd_dot(way,want),-1.f,1.f));F3 axis=simd_cross(way,want);
    if(off>.45f&&simd_length(axis)>1e-3f){
        F3 next=simd_act(simd_quaternion(std::min(off-.45f,1.5f*dt),simd_normalize(axis)),way);
        if(simd_length(F3{next.x,0,next.z})>.35f)way=next;
    }
    return way*reach;
}
static bool good(const Beat &b,F3 way,float least){return simd_dot(simd_normalize(way),b.front)>least&&unmasked(b,way);}
// How long the face stays in view of a lens that starts at `way`, in seconds of the take. Without a set, only the
// body itself is in the way, which costs next to nothing to find out.
static double lasts(SCNNode *world,const std::vector<Beat> &track,size_t from,F3 way,bool low=false){
    const double start=track[from].t;double shown=0,looked=-9;
    for(size_t i=from;i<track.size()&&track[i].who==track[from].who;i++){
        auto &b=track[i];if(b.t>start+hold)break;
        if(i>from&&!low)way=follow(way,b.front,float(b.t-track[i-1].t));
        if(!good(b,way,low?floorSeen:i==from?seen:lost))break;
        if(world&&b.t-looked>.05){looked=b.t;if((low&&!grounded(world,b.head,way))||!clear(world,b.who,b.head,way))break;}
        shown=b.t-start;
    }
    return shown;
}
// Something has come between them: move in past it, else swing round to a side that is open.
static bool dodge(SCNNode *world,F3 head,const Lead &l,SCNNode *who){
    if(low)return false;
    const void *me=(__bridge const void*)who;
    const F3 way=simd_normalize(offset);
    for(float r:{.8f,.65f,nearest})if(r<simd_length(offset)-.05f&&clear(world,me,head,way*r)){offset=way*r;return true;}
    const Beat now=beat(const_cast<Lead&>(l),who);
    for(float turn:{.6f,-.6f,1.1f,-1.1f}){
        F3 round=simd_act(simd_quaternion(turn,F3{0,1,0}),way)*.8f;
        if(good(now,round,seen)&&clear(world,me,head,round)){offset=round;return true;}
    }
    return false;
}
// A long drop with nothing to hit on the way is worth a look as well: frightened, falling, and no blow about to follow.
static bool plunging(const Lead &l,const std::vector<Beat> &track,size_t at){
    if(l.face.shock<.6)return false;
    const Beat &b=track[at];
    for(size_t i=at;i<track.size()&&track[i].t<b.t+1.6;i++)if(track[i].ache>b.ache+.2)return false;
    for(size_t i=at;i<track.size();i++)if(track[i].t>=b.t+least)return track[i].head.y<b.head.y-2.f;
    return false;
}
// Called after a scene has put its own camera where it wants it, with whoever carries the scene.
static void film(SCNNode *lens,SCNNode *world,SCNNode *who){
    Lead &l=leadOf(who);const double now=l.clock;
    if(!replay){
        end(lens);last=tried=-9;clock=-1;
        if(now<0)return;
        if(rolls.empty()||(!rolls.back().empty()&&now<rolls.back().back().t-1e-6)){
            if(rolls.size()>=4)rolls.erase(rolls.begin());
            rolls.emplace_back();
        }
        if(rolls.back().empty()||now>rolls.back().back().t+1e-6)rolls.back().push_back(beat(l,who));
        return;
    }
    const double step=clock<0?0:now-clock;
    if(step<-1e-6){end(lens);last=tried=-9;}
    clock=now;
    if(!star){
        const bool hurt=l.face.joltAge<=late&&l.face.ache>=.36;
        if(who.hidden||l.guest||(!hurt&&l.face.shock<.6)||now-last<apart||now-tried<.03)return;
        tried=now;
        // The roll whose performer is where this one is now.
        const std::vector<Beat> *track=nullptr;size_t at=0;const F3 head=l.headIn(who);
        for(size_t k=rolls.size();k-->0&&!track;){
            auto &roll=rolls[k];auto find=[&](double t){return size_t(std::lower_bound(roll.begin(),roll.end(),t,[](const Beat &b,double t){return b.t<t;})-roll.begin());};
            size_t here=find(now-1e-6);if(here>=roll.size()||roll[here].who!=(__bridge const void*)who||roll[here].t>now+.05||simd_distance(roll[here].head,head)>.6f)continue;
            at=find(now+.03);if(at<roll.size()&&roll[at].who==roll[here].who&&roll[at].t<now+.15)track=&roll;
        }
        if(!track||(!hurt&&!plunging(l,*track,at)))return;
        // Straight on if possible, else from whichever side keeps the face longest; close in unless something is there.
        struct Try {double length;F3 way;};std::vector<Try> tries;
        for(float reach:reaches)for(float turn:{.42f,-.42f,.85f,-.85f,0.f}){
            F3 way=simd_act(simd_quaternion(turn,F3{0,1,0}),(*track)[at].front);way.y=std::max(way.y,-.12f)+.14f;
            if(simd_length(F3{way.x,0,way.z})<.35f)continue;
            way=simd_normalize(way)*reach;
            double length=lasts(nullptr,*track,at,way);if(length>=least)tries.push_back({length,way});
        }
        std::stable_sort(tries.begin(),tries.end(),[](const Try &a,const Try &b){return std::lround(a.length*10)>std::lround(b.length*10);});
        for(auto &t:tries){
            double length=lasts(world,*track,at,t.way);if(length<least)continue;
            offset=t.way;wanted=simd_length(offset);star=&l;began=(*track)[at].t;until=began+length;seenAt=now;break;
        }
        // Face down there is nothing to see from above. Get on the ground beside it, level with a cheek.
        if(const Beat &b=(*track)[at];!star&&hurt&&b.front.y<-.3f){
            tries.clear();
            for(float reach:{.95f,.75f})for(float side:{1.f,-1.f})for(float turn:{.5f,.15f,1.f,-.3f}){
                F3 flat=F3{b.side.x,0,b.side.z}*side;if(simd_length(flat)<.3f)continue;
                F3 ahead=F3{b.front.x,0,b.front.z};if(simd_length(ahead)<.15f)ahead=simd_cross(flat,F3{0,1,0})*side;
                F3 way=simd_normalize(simd_normalize(flat)+simd_normalize(ahead)*turn)*reach;
                if(!grounded(world,b.head,way))continue;
                double length=lasts(nullptr,*track,at,way,true);if(length>=least)tries.push_back({length,way});
            }
            std::stable_sort(tries.begin(),tries.end(),[](const Try &a,const Try &b){return std::lround(a.length*10)>std::lround(b.length*10);});
            for(auto &t:tries){
                double length=lasts(world,*track,at,t.way,true);if(length<least)continue;
                offset=t.way;wanted=simd_length(offset);star=&l;began=b.t;until=began+length;seenAt=now;low=true;lows++;break;
            }
        }
        if(star){star->filmed=true;last=now;}
        return;   // the working face is ready from the next frame
    }
    if(star!=&l||who.hidden||now>until+1e-6){end(lens);return;}
    if(now<began-1e-6)return;
    F3 head=l.headIn(who);
    const void *me=(__bridge const void*)who;
    if(low){F3 way=offset;if(grounded(world,head,way)){const float most=.6f*float(step),rise=way.y-offset.y;offset.y=on?offset.y+std::clamp(rise,-most-.02f,most+.02f):way.y;}}
    else if(on)offset=follow(offset,l.facing(who),float(step));
    if(!clear(world,me,head,offset)){   // traffic, or a twig the trial run looked between
        if(dodge(world,head,l,who)){dodged++;seenAt=now;}
        else if(now-seenAt>.05){end(lens);return;}
    }else if(float r=simd_length(offset);seenAt=now,!low&&r<wanted-.01f){
        // Ease back out once it has passed.
        F3 out=offset*(std::min(wanted,r+.5f*float(step))/r);if(clear(world,me,head,out*1.1f))offset=out;
    }
    if(!on){on=true;shots++;nearWas=lens.camera.zNear;wideWas=lens.camera.fieldOfView;hazeWas=lens.camera.screenSpaceAmbientOcclusionDepthThreshold;}
    place(lens,head);
}
}

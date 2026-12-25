#pragma once
// Replays cut to the performer's face for a moment after a bad hit. The original keeps its cameras behind the body and
// shows the face only in the corner window; here the figure in the shot can carry the same performance.
namespace Cutaway {
constexpr double hold=.85,least=.5,apart=3.2;      // seconds of the take, which a replay runs at half speed
constexpr float reach=1.3f,seen=.42f,lost=.12f;   // metres to the lens; how squarely the face must look at it
static double began=-9,last=-9,clock=-1;  // on the take's clock
static F3 offset={};static Lead *star=nullptr;static bool on=false;static int shots=0;
static double nearWas=0,wideWas=0,until=-1;
// Where the performer was while the take was being shot. The replay shows the same poses, so a shot can be tried first.
struct Beat {double t;const void *who;F3 head,front,at[24];};
static std::vector<Beat> track;
static Beat beat(Lead &l,SCNNode *who){
    Beat b{l.clock,(__bridge const void*)who,l.headIn(who),l.facing(who),{}};
    for(int i=0;i<24;i++)b.at[i]=simd_mul(who.simdWorldTransform,simd_make_float4(l.joints[i],1)).xyz;
    return b;
}
static void end(SCNNode *lens){
    if(on){lens.camera.zNear=nearWas;lens.camera.fieldOfView=wideWas;}
    on=false;if(star)star->filmed=false;star=nullptr;
}
static void place(SCNNode *lens,F3 head){
    lens.simdPosition=head+offset;lens.camera.zNear=.08;lens.camera.fieldOfView=33;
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
// Nothing of the set in between, and nothing right behind the lens to be inside of.
static bool clear(SCNNode *world,F3 head,F3 way){
    F3 to=head+simd_normalize(way)*.17f,from=head+way*1.12f;
    return [world hitTestWithSegmentFromPoint:SCNVector3Make(from.x,from.y,from.z) toPoint:SCNVector3Make(to.x,to.y,to.z)
        options:@{SCNHitTestBackFaceCullingKey:@NO,SCNHitTestOptionSearchMode:@(SCNHitTestSearchModeAny)}].count==0;
}
// Stay with the face as it turns, no faster than an operator could.
static F3 follow(F3 way,F3 want,float dt){
    want.y=std::max(want.y,-.12f)+.14f;want=simd_normalize(want);way=simd_normalize(way);
    float off=std::acos(std::clamp(simd_dot(way,want),-1.f,1.f));F3 axis=simd_cross(way,want);
    if(off>.45f&&simd_length(axis)>1e-3f){
        F3 next=simd_act(simd_quaternion(std::min(off-.45f,1.5f*dt),simd_normalize(axis)),way);
        if(simd_length(F3{next.x,0,next.z})>.35f)way=next;
    }
    return way*reach;
}
static bool good(const Beat &b,F3 way,float least){return simd_dot(simd_normalize(way),b.front)>least&&unmasked(b,way);}
// How long the face stays in view of a lens that starts at `way`, in seconds of the take.
static double lasts(SCNNode *world,size_t from,F3 way){
    const double start=track[from].t;double shown=0,looked=-9;
    for(size_t i=from;i<track.size()&&track[i].who==track[from].who;i++){
        auto &b=track[i];if(b.t>start+hold)break;
        if(i>from)way=follow(way,b.front,float(b.t-track[i-1].t));
        if(!good(b,way,i==from?seen:lost))break;
        if(b.t-looked>.12){looked=b.t;if(!clear(world,b.head,way))break;}
        shown=b.t-start;
    }
    return shown;
}
// Called after a scene has put its own camera where it wants it, with whoever carries the scene.
static void film(SCNNode *lens,SCNNode *world,SCNNode *who){
    Lead &l=leadOf(who);const double now=l.clock;
    if(!replay){
        end(lens);last=-9;clock=-1;
        if(!track.empty()&&now<track.back().t-1e-6)track.clear();
        if(now>=0&&(track.empty()||now>track.back().t+1e-6))track.push_back(beat(l,who));
        return;
    }
    const double step=clock<0?0:now-clock;
    if(step<-1e-6){end(lens);last=-9;}
    clock=now;
    if(!star){
        if(who.hidden||l.guest||l.face.joltAge>.5||l.face.ache<.36||now-last<apart)return;
        size_t at=std::lower_bound(track.begin(),track.end(),now+.03,[](const Beat &b,double t){return b.t<t;})-track.begin();
        if(at>=track.size()||track[at].who!=(__bridge const void*)who||track[at].t>now+.15)return;
        // Straight on if possible, else from whichever side keeps the face longest.
        double best=least;
        for(float turn:{.42f,-.42f,.85f,-.85f,0.f}){
            F3 way=simd_act(simd_quaternion(turn,F3{0,1,0}),track[at].front);way.y=std::max(way.y,-.12f)+.14f;
            if(simd_length(F3{way.x,0,way.z})<.35f)continue;
            way=simd_normalize(way)*reach;
            double length=lasts(world,at,way);
            if(length>best+.05){best=length;offset=way;star=&l;began=track[at].t;until=began+length;}
        }
        if(star){star->filmed=true;last=now;}
        return;   // the working face is ready from the next frame
    }
    if(star!=&l||who.hidden||now>until+1e-6){end(lens);return;}
    if(now<began-1e-6)return;
    F3 head=l.headIn(who);
    if(on)offset=follow(offset,l.facing(who),float(step));
    else{on=true;shots++;nearWas=lens.camera.zNear;wideWas=lens.camera.fieldOfView;}
    if(!clear(world,head,offset)){end(lens);return;}   // traffic
    place(lens,head);
}
}

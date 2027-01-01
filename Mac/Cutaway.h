#pragma once
// Replays cut to the performer's face for a moment after a bad hit. The original keeps its cameras behind the body and
// shows the face only in the corner window; here the figure in the shot can carry the same performance.
namespace Cutaway {
constexpr double hold=.85,least=.5,apart=3.2,late=1.1;   // seconds of the take, which a replay runs at half speed
constexpr float reaches[]={1.05f,.8f,1.3f},nearest=.55f; // metres to the lens
constexpr float seen=.42f,lost=.12f;                     // how squarely the face must look at it
static double balked=-9,earlier=-9,began=-9,last=-9,clock=-1,tried=-9;  // on the take's clock
static F3 offset={};static float wanted=1;static Lead *star=nullptr;static bool on=false;static int shots=0,dodged=0;
static bool low=false;static int lows=0;      // lying on the ground beside a face that is pressed into it
static double hazeWas=0;                    // how deep a gap ambient occlusion bridges
static double nearWas=0,wideWas=0,until=-1,seenAt=-1,movedAt=-9,soughtAt=-9;
// Where the performer was while the take was being shot. The replay shows the same poses, so a shot can be tried first.
struct Beat {double t;const void *who;F3 head,front,side,at[24];double ache;simd_float4x4 ride;};
// The shopping cart rolls on through the shot. A trial shot meets it where it was on that beat, not where it is now.
static SCNNode *rolling=nil;static const Beat *foreseen=nullptr;
// One roll per throw or round: each starts its clock again, and the replay may show any of them.
static std::vector<std::vector<Beat>> rolls;
static Beat beat(Lead &l,SCNNode *who){
    Beat b{l.clock,(__bridge const void*)who,l.headIn(who),l.facing(who),
        simd_normalize(simd_mul(who.simdWorldTransform,simd_make_float4(simd_act(l.turns[17],F3{1,0,0}),0)).xyz),{},l.face.ache,rolling?rolling.simdWorldTransform:matrix_identity_float4x4};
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
static NSArray<SCNHitTestResult*> *met(SCNNode *in,F3 from,F3 to,SCNHitTestSearchMode mode){
    return [in hitTestWithSegmentFromPoint:SCNVector3Make(from.x,from.y,from.z) toPoint:SCNVector3Make(to.x,to.y,to.z)
        options:@{SCNHitTestBackFaceCullingKey:@NO,SCNHitTestOptionSearchMode:@(mode),SCNHitTestOptionCategoryBitMask:@(Head::setBits)}];
}
static bool rolledInto(const Beat &b,F3 from,F3 to){
    if(!rolling||simd_distance(b.ride.columns[3].xyz,to)>2.2f)return false;
    const auto back=simd_inverse(b.ride);
    for(SCNHitTestResult *hit in met(rolling,simd_mul(back,simd_make_float4(from,1)).xyz,simd_mul(back,simd_make_float4(to,1)).xyz,SCNHitTestSearchModeAll))if(Head::solid(hit.node))return true;
    return false;
}
// Something between the two that cannot be seen through, as dust can.
static bool struck(SCNNode *world,F3 from,F3 to){
    if(met(world,from,to,SCNHitTestSearchModeAny).count)for(SCNHitTestResult *hit in met(world,from,to,SCNHitTestSearchModeAll)){
        if(!Head::solid(hit.node))continue;
        if(foreseen&&rolling){SCNNode *n=hit.node;while(n&&n!=rolling)n=n.parentNode;if(n)continue;}
        return true;
    }
    return foreseen&&rolledInto(*foreseen,from,to);
}
// Nothing of the set in between, and nothing right behind the lens to be inside of.
static bool clear(SCNNode *world,const void *star,F3 head,F3 way){
    F3 to=head+simd_normalize(way)*.17f,from=head+way*1.12f;
    if(crowded(star,from,to))return false;
    return !struck(world,from,to);
}
// Things that cover part of the face without reaching the middle of it: lines to a ring just in front of the skin. For a
// lens on the ground the ring is kept off the ground.
constexpr float lying=.15f;                  // lens above the ground when it lies there
// The point the lens turns on is the mouth; `up` is the way to the crown, and the ring sits round the middle of the face.
static void line(F3 head,F3 up,F3 way,int which,bool low,F3 &from,F3 &to){
    F3 z=simd_normalize(way),x=simd_normalize(simd_cross(F3{0,1,0},z)),y=simd_cross(z,x);
    const float a=which*float(M_PI)/4+(which>>3)*.39f,r=which<8?.075f:which<16?.055f:.028f;
    F3 off=(x*std::cos(a)+y*std::sin(a))*r;to=head+up*.045f+z*.08f+off;from=head+way+off*.12f;
    if(low)to.y=std::max(to.y,head.y+way.y-lying+.03f);
}
static bool veiled(SCNNode *world,F3 head,F3 up,F3 way,int which,bool low){F3 from,to;line(head,up,way,which,low,from,to);return struck(world,from,to);}
// Before a cut the inside of the ring is looked at as well, because the wire of a cart is thin.
static F3 crown(const Beat &b){return simd_normalize(simd_cross(b.front,b.side));}
static bool open(SCNNode *world,const Beat &b,F3 way,bool low,int bars=0){for(int k=0;k<(low?8:24);k++)if(veiled(world,b.head,crown(b),way,k,low)&&bars--<=0)return false;return true;}
// The same lines once the shot is on air, six a beat, each remembered until its turn comes round again. A caster or a pole
// that has rolled across the face is on two of them or more.
static bool across[24];static int turnOf=0,atFirst=0;
static int crossed(SCNNode *world,const Beat &b,F3 way,bool low,bool all=false){
    for(int k=0;k<(all?24:6);k++){turnOf=(turnOf+7)%24;across[turnOf]=veiled(world,b.head,crown(b),way,turnOf,low);}
    return int(std::count(across,across+24,true));
}
// Height of whatever is underfoot at p, or NAN over nothing.
static float under(SCNNode *world,F3 p){
    NSArray<SCNHitTestResult*> *hits=[world hitTestWithSegmentFromPoint:SCNVector3Make(p.x,p.y+.35,p.z) toPoint:SCNVector3Make(p.x,p.y-1.2,p.z)
        options:@{SCNHitTestBackFaceCullingKey:@NO,SCNHitTestOptionSearchMode:@(SCNHitTestSearchModeClosest),SCNHitTestOptionCategoryBitMask:@(Head::setBits)}];
    return hits.count?float(hits.firstObject.worldCoordinates.y):NAN;
}
constexpr float floorSeen=-.2f;              // a cheek is enough from down here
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
// How many of those lines the rolling cart lies across on a beat of the take.
static int rolledOver(const Beat &b,F3 way,bool low){int n=0;if(rolling&&simd_distance(b.ride.columns[3].xyz,b.head)<2.2f)for(int k=0;k<24;k++){F3 from,to;line(b.head,crown(b),way,k,low,from,to);n+=rolledInto(b,from,to);}return n;}
// How long the face stays in view of a lens that starts at `way`, in seconds of the take. Without a set, only the
// body itself is in the way, which costs next to nothing to find out.
static double lasts(SCNNode *world,const std::vector<Beat> &track,size_t from,F3 way,bool low=false){
    const double start=track[from].t;double shown=0,looked=-9,rolled=-9;int first=-1,turn=0;unsigned barred=0;
    for(size_t i=from;i<track.size()&&track[i].who==track[from].who;i++){
        auto &b=track[i];if(b.t>start+hold)break;
        if(i>from&&!low)way=follow(way,b.front,float(b.t-track[i-1].t));
        if(!good(b,way,low?floorSeen:i==from?seen:lost))break;
        if(world&&b.t-looked>.05){
            looked=b.t;foreseen=&b;const bool fine=(!low||grounded(world,b.head,way))&&clear(world,b.who,b.head,way);foreseen=nullptr;if(!fine)break;
            // What stands still gets a few lines of the ring a time.
            foreseen=&b;for(int k=0;k<4;k++){turn=(turn+7)%24;barred=(barred<<1|unsigned(veiled(world,b.head,crown(b),way,turn,low)))&0xffffff;}foreseen=nullptr;
            if(__builtin_popcount(barred)>=3)break;
        }
        // Its wire is thin and it is quick, so look for the cart more often.
        if(world&&b.t-rolled>.02){rolled=b.t;const int over=rolledOver(b,way,low);if(first<0)first=std::min(over,3);if(over>=first+2)break;}
        shown=b.t-start;
    }
    return shown;
}
// Something has come between them: move in past it, else swing round to a side that is open.
static bool dodge(SCNNode *world,F3 head,const Lead &l,SCNNode *who,bool lostIt){
    const void *me=(__bridge const void*)who;
    const F3 way=simd_normalize(offset);
    if(low){   // stay on the ground: closer, past whatever it is, or round to one side of it
        const Beat now=beat(const_cast<Lead&>(l),who);const float far=simd_length(offset);
        for(float r:{.8f,.65f,nearest})for(float turn:{0.f,.45f,-.45f,.9f,-.9f}){
            if(!turn&&r>far-.05f)continue;
            F3 round=simd_act(simd_quaternion(turn,F3{0,1,0}),simd_normalize(F3{way.x,0,way.z}))*r;
            if(grounded(world,head,round)&&good(now,round,floorSeen)&&clear(world,me,head,round)&&open(world,now,round,true)){offset=round;return true;}
        }
        return false;
    }
    const Beat now=beat(const_cast<Lead&>(l),who);
    // Somewhere with the whole face in view; if there is none and the middle of it is gone, somewhere with the middle.
    for(bool whole:{true,false}){
        if(!whole&&!lostIt)break;
        for(float r:{.8f,.65f,nearest})if(r<simd_length(offset)-.05f&&clear(world,me,head,way*r)&&(!whole||open(world,now,way*r,false))){offset=way*r;return true;}
        for(float r:{.8f,.65f})for(float turn:{.6f,-.6f,1.1f,-1.1f}){
            if(!whole&&r<.8f)break;
            F3 round=simd_act(simd_quaternion(turn,F3{0,1,0}),way)*r;
            if(good(now,round,seen)&&clear(world,me,head,round)&&(!whole||open(world,now,round,false))){offset=round;return true;}
        }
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
static void film(SCNNode *lens,SCNNode *world,SCNNode *who,SCNNode *cart=nil){
    rolling=cart;
    Lead &l=leadOf(who);const double now=l.clock;
    if(!replay){
        end(lens);last=tried=balked=-9;clock=-1;
        if(now<0)return;
        if(rolls.empty()||(!rolls.back().empty()&&now<rolls.back().back().t-1e-6)){
            if(rolls.size()>=4)rolls.erase(rolls.begin());
            rolls.emplace_back();
        }
        if(rolls.back().empty()||now>rolls.back().back().t+1e-6)rolls.back().push_back(beat(l,who));
        return;
    }
    const double step=clock<0?0:now-clock;
    if(step<-1e-6){end(lens);last=tried=balked=-9;}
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
        for(float reach:reaches)for(float turn:{.42f,-.42f,.85f,-.85f,0.f,1.08f,-1.08f}){
            F3 way=simd_act(simd_quaternion(turn,F3{0,1,0}),(*track)[at].front);way.y=std::max(way.y,-.12f)+.14f;
            if(simd_length(F3{way.x,0,way.z})<.35f)continue;
            way=simd_normalize(way)*reach;
            double length=lasts(nullptr,*track,at,way);if(length>=least)tries.push_back({length,way});
        }
        std::stable_sort(tries.begin(),tries.end(),[](const Try &a,const Try &b){return std::lround(a.length*10)>std::lround(b.length*10);});
        // A view with nothing across the face goes before a longer one through the bars of a cart.
        // While it is fresh, wait for the cart to roll off instead.
        double best=0;auto take=[&](F3 way,double length){
            if(length<least||length<best+.05)return;
            best=length;offset=way;wanted=simd_length(offset);star=&l;began=(*track)[at].t;until=began+length;seenAt=now;
        };
        for(bool plain:{true,false}){if(best>0)break;for(auto &t:tries){
            if(best>hold-.1)break;
            if(!plain&&!star){if(now-balked>1.5)balked=now;if(now-balked<.5){tried=now+.05;return;}}
            if(!open(world,(*track)[at],t.way,false,plain?0:3))continue;   // a bar or two at worst, or no shot
            take(t.way,lasts(world,*track,at,t.way));
        }}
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
                if(!open(world,b,t.way,true))continue;
                take(t.way,lasts(world,*track,at,t.way,true));if(best>hold-.1)break;
            }
            if(star){low=true;lows++;}
        }
        if(star){star->filmed=true;earlier=last;last=now;}
        return;   // the working face is ready from the next frame
    }
    if(star!=&l||who.hidden||now>until+1e-6){end(lens);return;}
    if(now<began-1e-6)return;
    F3 head=l.headIn(who);
    const void *me=(__bridge const void*)who;
    if(low){F3 way=offset;if(grounded(world,head,way)){const float most=.6f*float(step),rise=way.y-offset.y;offset.y=on?offset.y+std::clamp(rise,-most-.02f,most+.02f):way.y;}}
    else if(on)offset=follow(offset,l.facing(who),float(step));
    // Something rolling in across part of it: round that, once, or back to the wide shot.
    if(on&&step>1e-6&&crossed(world,beat(l,who),offset,low)>=atFirst+2&&now-soughtAt>.06&&crossed(world,beat(l,who),offset,low,true)>=atFirst+2){
        soughtAt=now;
        if(now-movedAt>.35&&dodge(world,head,l,who,false)){movedAt=now;dodged++;atFirst=0;std::fill(across,across+24,false);}
        else if(now-began>.3){end(lens);return;}
    }
    if(!clear(world,me,head,offset)){   // traffic, or a twig the trial run looked between
        if(dodge(world,head,l,who,true)){dodged++;seenAt=movedAt=now;atFirst=crossed(world,beat(l,who),offset,low,true);}
        else if(now-seenAt>.05){end(lens);return;}
    }else if(float r=simd_length(offset);seenAt=now,!low&&r<wanted-.01f){
        // Ease back out once it has passed.
        F3 out=offset*(std::min(wanted,r+.5f*float(step))/r);if(clear(world,me,head,out*1.1f))offset=out;
    }
    if(!on&&!open(world,beat(l,who),offset,low)){   // it rolled in between choosing and cutting: nothing has been shown yet, so try again
        if(now-balked>1.5)balked=now;
        if(now-balked<.5){end(lens);last=earlier;tried=now;return;}
    }
    if(!on){on=true;shots++;movedAt=soughtAt=-9;atFirst=crossed(world,beat(l,who),offset,low,true);nearWas=lens.camera.zNear;wideWas=lens.camera.fieldOfView;hazeWas=lens.camera.screenSpaceAmbientOcclusionDepthThreshold;}
    place(lens,head);
}
}

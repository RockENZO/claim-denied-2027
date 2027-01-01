// --contact leave [performer|builds] [frames] [trace] [piece/pieces]: how far the drawn legs, arms and trunk of someone jumping out of
// the golf cart go into it over the first 0.6 s, against the curved panels as they are drawn rather than a box round them, and how
// far the elbows are bent meanwhile. Twelve moments, the same as --contact tumble golf.
namespace Leaving {
using Outline=std::vector<NSPoint>;
static Outline flat(NSBezierPath *path){
    path.flatness=.003;auto f=path.bezierPathByFlatteningPath;Outline out;
    for(NSInteger i=0;i<f.elementCount;i++){NSPoint p[3];auto kind=[f elementAtIndex:i associatedPoints:p];if(kind==NSBezierPathElementMoveTo||kind==NSBezierPathElementLineTo)out.push_back(p[0]);}
    return out;
}
// Depth of (z, y) inside an outline, negative outside.
static double within(const Outline &o,double z,double y){
    bool in=false;double near=9;
    for(size_t i=0,j=o.size()-1;i<o.size();j=i++){
        const double ax=o[j].x,ay=o[j].y,bx=o[i].x,by=o[i].y;
        if((ay>y)!=(by>y)&&z<(bx-ax)*(y-ay)/(by-ay)+ax)in=!in;
        const double dx=bx-ax,dy=by-ay,l=dx*dx+dy*dy,t=l>0?std::clamp(((z-ax)*dx+(y-ay)*dy)/l,0.,1.):0;
        near=std::min(near,std::hypot(z-ax-t*dx,y-ay-t*dy));
    }
    return in?near:-near;
}
// The curves of Buggy::build(), as (z, y).
static const Outline* outlines(){
    static Outline o[3];if(!o[0].empty())return o;
    using Buggy::at;using Buggy::arch;
    auto nose=[&](NSBezierPath *p){[p curveToPoint:at(-1.20,.80) controlPoint1:at(-.90,1.02) controlPoint2:at(-1.13,.93)];[p curveToPoint:at(-1.285,.46) controlPoint1:at(-1.26,.71) controlPoint2:at(-1.285,.60)];};
    auto mid=[NSBezierPath bezierPath];[mid moveToPoint:at(-.72,.32)];[mid lineToPoint:at(-.72,.985)];nose(mid);[mid lineToPoint:at(-1.25,.32)];[mid closePath];o[0]=flat(mid);
    auto wing=[NSBezierPath bezierPath];[wing moveToPoint:at(-.72,.985)];nose(wing);[wing lineToPoint:at(-1.27,.34)];[wing lineToPoint:at(-1.18,.34)];
    arch(wing,-.84,170,10);[wing lineToPoint:at(-.455,.34)];[wing curveToPoint:at(-.70,.76) controlPoint1:at(-.455,.60) controlPoint2:at(-.66,.60)];[wing closePath];o[1]=flat(wing);
    auto side=[NSBezierPath bezierPath];[side moveToPoint:at(-.14,.30)];[side lineToPoint:at(-.16,.66)];[side curveToPoint:at(.30,.70) controlPoint1:at(-.10,.71) controlPoint2:at(.12,.69)];
    [side curveToPoint:at(.56,.90) controlPoint1:at(.42,.71) controlPoint2:at(.42,.90)];[side lineToPoint:at(1.20,.90)];[side curveToPoint:at(1.27,.80) controlPoint1:at(1.25,.90) controlPoint2:at(1.27,.87)];
    [side lineToPoint:at(1.27,.40)];[side lineToPoint:at(1.133,.40)];arch(side,.81,20,170);[side lineToPoint:at(.46,.30)];[side closePath];o[2]=flat(side);
    return o;
}
static double tube(V p,V a,V b,double r){V d=b-a;double t=std::clamp(dot(p-a,d)/dot(d,d),0.,1.);return r-(p-a-d*t).len();}
template<class F> static void body(V p,F hit){
    if(std::abs(p.x)>.95||p.y<.02||p.y>2.2||std::abs(p.z)>1.35)return;
    auto o=outlines();const double x=std::abs(p.x);
    auto slab=[&](const Outline &shape,double lo,double hi,const char *name){double side=std::min(x-lo,hi-x);if(side>0)if(double d=within(shape,p.z,p.y);d>0)hit(std::min(d,side),name);};
    slab(o[0],-1,.545,"cowl");slab(o[1],.5405,.7555,"wing");slab(o[2],.687,.757,"side panel");
    for(double z:{-.84,.81})hit(std::min(.277-std::hypot(p.y-.278,p.z-z),.105-std::abs(x-.66)),"wheel");
    hit(tube({x,p.y,p.z},{.66,.93,-.80},{.72,1.985,-.98},.021),"front post");hit(tube({x,p.y,p.z},{.715,.86,.50},{.745,1.985,.74},.021),"rear post");
    Buggy::solids(p,[&](double d,const char *name){if(strcmp(name,"cowl")&&strcmp(name,"tray"))hit(d,name);});
    hit(Buggy::rimDepth(p),"steering wheel");
}
struct Tally {double deep[Contact::PartCount]={};const char *where[Contact::PartCount]={};int tick[Contact::PartCount]={},bad=0,legs=0,panels=0,rim=0,frames=0;double body=0;double straight[2]={},flat[2]={};};
static int run(Play *view,int who,bool builds,int beat,bool trace,int k0,int n0){
    view.scene=nil;motion.enabled=true;life.salt=721;Tally all;int turn=-1;
    auto crew=Falls::bodies();if(!builds)crew={Contact::Cast{std::max(0,who),"chosen"}};
    for(auto &c:crew)for(int v=0;v<12;v++){
        if(++turn%n0!=k0)continue;
        life.cast=c.id;wardrobe();auto part=Contact::parts(look);Tally t;
        const int at=300+50*v;[view selectEvent:26];view.scene=nil;roundGolf.phase=Golf::Drive;
        for(int i=0;i<at+72;i++)@autoreleasepool{
            if(i==at)roundGolf.bail();roundGolf.step(.3*sin(i*.01),1);
            if(i<at-2||(i-at)%beat)continue;
            Links::sync();if(i<at)continue;
            auto s=Falls::drawn(Links::driver);auto in=simd_inverse(Links::car.simdWorldTransform);double now=0,leg=0,panel=0;const char *what="";
            for(size_t k=0;k<s.p.size();k+=2){
                F3 q=simd_mul(in,simd_make_float4(s.p[k],1)).xyz;const int p=part[k];
                body({q.x,q.y,q.z},[&](double d,const char *name){
                    // Someone sitting is let into the cushion by as much as the driving check allows.
                    if(d<=0)return;if(d>t.deep[p]){t.deep[p]=d;t.where[p]=name;t.tick[p]=i-at;}
                    now=std::max(now,d);if((p==Contact::Legs||p==Contact::Feet)&&d>leg){leg=d;what=name;}
                    if((p==Contact::Legs||p==Contact::Feet)&&strcmp(name,"steering wheel"))panel=std::max(panel,d);
                });
            }
            // Skin meets the rim only at its thin tube. Whether a whole thigh has it inside shows in the bones.
            auto &limbs=leadOf(Links::driver).joints;bool ringed=false;
            for(int b:{1,2,5,6})for(int k=0;k<=12;k++){F3 a=simd_mul(in,simd_make_float4(simd_mix(limbs[b],limbs[b+1],k/12.f),1)).xyz;ringed|=Buggy::rimDepth({a.x,a.y,a.z})>.0155-.045;}
            t.rim+=ringed;
            t.frames++;t.bad+=now>.01;t.legs+=leg>.01;t.panels+=panel>.01;t.body=std::max(t.body,panel);auto &lead=leadOf(Links::driver);double bend[2];
            for(int a=0;a<2;a++){
                auto &j=lead.joints;F3 u=simd_normalize(j[14+8*a]-j[13+8*a]),f=simd_normalize(j[15+8*a]-j[14+8*a]);bend[a]=std::acos(std::clamp(simd_dot(u,f),-1.f,1.f))*180/M_PI;
                t.straight[a]+=bend[a];t.flat[a]+=bend[a]<20;
            }
            if(trace){
                auto to=[&](F3 p){return simd_mul(in,simd_make_float4(p,1)).xyz;};
                printf("  %2d legs %4.1f %-10s elbows %3.0f %3.0f |",i-at,leg*100,what,bend[0],bend[1]);
                for(int j:{0,2,3,6,7}){F3 q=to(lead.joints[j]);printf(" %5.2f %4.2f %5.2f |",q.x,q.y,q.z);}
                {F3 h=to(lead.joints[16]),c=to(lead.head);printf(" neck %5.2f %4.2f %5.2f head %5.2f %4.2f %5.2f |",h.x,h.y,h.z,c.x,c.y,c.z);}
                printf(" physics neck, feet");for(int j:{2,8,10}){F3 q=to(point(roundGolf.man.body[j]));printf(" %5.2f %4.2f %5.2f |",q.x,q.y,q.z);}printf("\n");
            }
        }
        printf("leave %-10s %2d | legs in the cart %2d of %d, anything %2d |",c.why,v,t.legs,t.frames,t.bad);
        for(int k=0;k<Contact::PartCount;k++)if(t.deep[k]>.005)printf(" %s %.1f (%s, %d)",Contact::partNames[k],t.deep[k]*100,t.where[k],t.tick[k]);
        printf(" | elbows bent %.0f and %.0f degrees, nearly straight %.0f and %.0f ticks\n",t.straight[0]/t.frames,t.straight[1]/t.frames,t.flat[0],t.flat[1]);fflush(stdout);
        for(int k=0;k<Contact::PartCount;k++)if(t.deep[k]>all.deep[k]){all.deep[k]=t.deep[k];all.where[k]=t.where[k];}
        all.legs+=t.legs;all.bad+=t.bad;all.panels+=t.panels;all.rim+=t.rim;all.body=std::max(all.body,t.body);all.frames+=t.frames;for(int a=0;a<2;a++){all.straight[a]+=t.straight[a];all.flat[a]+=t.flat[a];}
    }
    printf("Apart from the steering wheel: legs deeper than 1 cm in %d frames, at most %.1f cm; the rim right inside a leg in %d\n",all.panels,all.body*100,all.rim);
    printf("TOTAL leave: legs deeper than 1 cm in %d of %d frames, anything %d;",all.legs,all.frames,all.bad);
    for(int k=0;k<Contact::PartCount;k++)printf(" %s %.1f",Contact::partNames[k],all.deep[k]*100);
    printf(" cm; elbows bent %.1f and %.1f degrees, nearly straight in %.0f and %.0f\n",all.straight[0]/all.frames,all.straight[1]/all.frames,all.flat[0],all.flat[1]);
    return std::max(all.deep[Contact::Legs],all.deep[Contact::Feet])<.08?0:1;
}
}

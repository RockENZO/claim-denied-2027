// Live reaction window: the performer's bust rendered in its own small studio
// scene, with continuous expression deltas instead of the
// three pre-rendered stills. The stills remain as a fallback.
#include "../Unreal/Source/Claims/Face.h"
#import <QuartzCore/QuartzCore.h>
namespace FaceCam {
#include "Reaction.h"
static Claims::Face face;
static SCNRenderer *renderer;
static SCNNode *bust,*neck,*bindSpace,*lens;
static SCNMaterial *skin;
static int cast=-1;
// Head-and-shoulders cut of one scan, built once per scan.
struct Cut {
    std::vector<uint32_t> kept;      // source vertex for each bust vertex
    std::vector<float> neck;         // 0 at the collarbone, 1 above the jaw
    SCNGeometryElement *triangles=nil;
    SCNGeometrySource *uv=nil;
};
static Cut cuts[5];                  // 0-3: performers with their own scan, 4: shared scan
static NSImage *frame;
static double lastClock=-1,lastWall=0,shownAt=-1,renderMs=0;
static int renders=0;
static bool failed=false,adaptive=false;
static int reused=0;
// 0 in daylight, 1 when the take is shot under the crew's lamps.
static double late=0;
struct Practical {SCNLight *light;double day,night;NSColor *noon;int dark;};
static std::vector<Practical> practicals;
static const F3 pivot={0,1.462f,-.012f};

// Expression deltas in bind space, calibrated to the scanned head: eye line at
// y 1.636, brow ridge 1.662, nose tip 1.59, mouth line 1.553, chin 1.51.
static F3 perform(F3 p,const Claims::Face &f,const FaceMap &m,const Features &a){
    float dy=a.eye*.001f-.033f,dz=m.front-.03f;
    float mouth=1.6f+a.mouth*.001f-dy;
    p.y-=dy;p.z-=dz;
    if(p.y<1.47f||p.y>1.71f||p.z<.03f)return F3{p.x,p.y+dy,p.z+dz};
    auto band=[](float d){float a=std::max(0.f,1-d*d);return a*a;};
    auto ramp=[](float a,float b,float x){float t=std::clamp((x-a)/(b-a),0.f,1.f);return t*t*(3-2*t);};
    float ax=std::abs(p.x-.001f*a.x);
    float mask=std::clamp((p.z-.03f)/.04f,0.f,1.f);

    // Lids need a flat-topped weight so the whole aperture closes, not just its middle.
    // The upper lid plateau ends at the crease (1.646) so the brow skin is never dragged down.
    float lid=(p.y>1.633f?1-ramp(1.642f,1.649f,p.y):ramp(1.619f,1.626f,p.y))
             *(1-ramp(.55f,1.f,std::abs(ax-a.spacing*.001f)/.026f))*mask;
    float brow=band((p.y-1.662f)/.02f)*band((ax-.032f)/.04f)*mask;
    float inner=band((p.y-1.656f)/.016f)*band((ax-.012f)/.016f)*mask;
    float cheek=band((p.y-1.607f)/.022f)*band((ax-.045f)/.028f)*mask;
    float lip=band((p.y-mouth)/.022f)*band(ax/.034f)*mask;
    float corner=band((p.y-mouth)/.014f)*band((ax-.027f)/.014f)*mask;
    // Everything below the mouth line rides the jaw; the hinge sits behind the cheek.
    float jaw=(1-ramp(mouth-.006f,mouth+.002f,p.y))*band(p.x/.075f)*ramp(.0f,.05f,p.z);
    float tense=f.tense,shock=f.shock,squint=f.squint,pain=f.pain,blink=f.blink,open=f.jaw;
    // Brows lift in shock, knit and drop when bracing or hurting.
    p.y+=brow*(.013f*shock-.0035f*tense-.004f*pain)-inner*.0045f*(tense+pain);
    p.x-=std::copysign(inner*.003f*(tense+pain),p.x);
    // Lids shut on blink and impact, narrow under strain and widen in shock.
    float close=std::max({blink,std::min(1.f,squint*1.3f),pain*.55f,tense*.32f})-.38f*shock*(1-squint);
    p.y-=(p.y-1.633f)*lid*std::clamp(close,-.4f,.99f);
    p.z-=lid*.002f*std::max(0.f,close);
    // Cheeks bunch up under a squint or a wince.
    float bunch=std::max(squint*.8f,pain);
    p.y+=cheek*.005f*bunch;p.z+=cheek*.0025f*bunch;
    // Jaw drops and swings back; the lips stretch into a grimace and corners pull wide.
    p.y+=brow*.0045f*float(f.lookBack)*(p.x>0?1:-1);
    float raised=(p.x*f.side>0?1.f:-.28f)*float(f.smirk);
    p.y+=corner*(.003f*float(f.lookBack)*(p.x>0?-1:1)+.009f*raised);
    p.y+=cheek*.006f*raised+brow*.004f*float(f.catchBreath);
    p.z+=cheek*(.004f*raised+.002f*float(f.catchBreath));
    p.y-=jaw*.019f*open;p.z-=jaw*.006f*open;
    p.x+=p.x*lip*(.30f*tense+.22f*pain-.12f*shock);
    p.y+=corner*.003f*(tense-.8f*pain);p.z-=corner*.004f*(tense+pain);
    return F3{p.x,p.y+dy,p.z+dz};
}
static Cut &cutFor(int style){
    bool own=independent(style);
    Cut &c=cuts[own?style:4];
    if(c.triangles)return c;
    NSData *mesh=own?ownBody[style].data:sourceData;
    SCNGeometryElement *source=own?ownBody[style].element:element;
    auto src=(const float*)mesh.bytes;
    int count=int(mesh.length/52);
    // Keep the head, neck and the top of the shoulders.
    std::vector<int> remap(count,-1);
    for(int i=0;i<count;i++){
        const float *v=src+13*i;
        if(v[1]>1.25f&&std::abs(v[0])<.34f){remap[i]=int(c.kept.size());c.kept.push_back(i);}
    }
    auto faces=(const uint32_t*)source.data.bytes;
    std::vector<uint32_t> tris;
    for(NSInteger t=0;t<source.primitiveCount;t++){
        uint32_t a=faces[3*t],b=faces[3*t+1],d=faces[3*t+2];
        if(remap[a]>=0&&remap[b]>=0&&remap[d]>=0)tris.insert(tris.end(),{uint32_t(remap[a]),uint32_t(remap[b]),uint32_t(remap[d])});
    }
    int kept=int(c.kept.size());
    std::vector<float> coords(kept*2);
    c.neck.resize(kept);
    for(int i=0;i<kept;i++){
        const float *v=src+13*c.kept[i];
        coords[2*i]=v[6];coords[2*i+1]=v[7];
        float t=std::clamp((v[1]-1.40f)/.12f,0.f,1.f);
        c.neck[i]=t*t*(3-2*t);
    }
    NSData *uvData=[NSData dataWithBytes:coords.data() length:coords.size()*4];
    c.uv=[SCNGeometrySource geometrySourceWithData:uvData semantic:SCNGeometrySourceSemanticTexcoord vectorCount:kept floatComponents:YES componentsPerVector:2 bytesPerComponent:4 dataOffset:0 dataStride:8];
    c.triangles=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tris.data() length:tris.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tris.size()/3 bytesPerIndex:4];
    return c;
}
static bool prepare(){
    if(renderer)return true;
    if(failed||!sourceData)return false;
    // Studio: warm key, cool rim and a soft fill, like a handheld on-set light.
    auto studio=[SCNScene scene];auto stage=studio.rootNode;
    studio.background.contents=NSColor.clearColor;
    bust=node(stage,nil,{},0);
    neck=node(stage,nil,{pivot.x,pivot.y,pivot.z},0);
    bindSpace=node(neck,nil,{-pivot.x,-pivot.y,-pivot.z},0);
    auto light=[&](SCNLightType type,double intensity,int color,V at,double night,int dark){
        auto n=node(stage,nil,at,0);n.light=[SCNLight light];n.light.type=type;
        n.light.intensity=intensity;n.light.color=rgb(color);
        if(type!=SCNLightTypeAmbient)[n lookAt:xyz({0,1.52,0})];
        practicals.push_back({n.light,intensity,night,n.light.color,dark});
        return n;
    };
    light(SCNLightTypeDirectional,1150,0xfff0dc,{-.9,2.3,1.4},1080,0xfff1dd);
    light(SCNLightTypeDirectional,620,0xbcd6ff,{1.2,1.9,-1.1},760,0x86a4ff);
    light(SCNLightTypeDirectional,260,0xffe2c4,{.8,1.2,1.2},110,0xffb070);
    light(SCNLightTypeAmbient,380,0xd9dde6,{},190,0x94a4d8);
    lens=node(stage,nil,{-.15,1.585,.80},0);lens.camera=[SCNCamera camera];
    lens.camera.zNear=.05;lens.camera.zFar=4;lens.camera.fieldOfView=30;
    [lens lookAt:xyz({0,1.552,0})];
    renderer=[SCNRenderer rendererWithDevice:nil options:nil];
    if(!renderer){failed=true;return false;}
    renderer.scene=studio;renderer.pointOfView=lens;
    return true;
}
static void dress(){
    static SCNMaterial *dressed;
    if(cast==look&&dressed==ownDress&&(ownDress||independent(look)||skin.diffuse.contents==fabric.diffuse.contents))return;
    cast=look;dressed=ownDress;skin=[(independent(look)?(ownDress?:ownBody[look].material):fabric) copy];
    NSString *cloth=skin.shaderModifiers[SCNShaderModifierEntryPointSurface]?:@"";
    skin.shaderModifiers=@{SCNShaderModifierEntryPointSurface:[reactionShader() stringByAppendingString:
        [cloth stringByReplacingOccurrencesOfString:@"#pragma body" withString:@""]]};
    // costume() places head props from rig[17]; author them once in bind space.
    auto orientation=rig[17].simdOrientation;auto position=rig[17].simdPosition;
    rig[17].simdOrientation=simd_quaternion(0.f,F3{0,1,0});
    rig[17].simdPosition=restPos[17]-restPos[17];
    costume(bindSpace,independent(look)?0:look);
    rig[17].simdOrientation=orientation;rig[17].simdPosition=position;
}
// The marks live in scan coordinates so the same vertices follow the eyelids,
// jaw and neck. They are a visual cue for accumulated injury, not a diagnosis.
static F3 tint(F3 p,const FaceMap &map,float hurt){
    float y=p.y-map.eye,z=p.z-map.front;
    float front=std::clamp(z/.038f,0.f,1.f);
    auto patch=[&](float x,float dy,float w,float h){
        float a=(p.x-x)/w,b=(y-dy)/h;
        float k=std::max(0.f,1-a*a-b*b);
        return k*k;
    };
    float cheek=patch(-.043f,-.022f,.035f,.018f)+.53f*patch(-.059f,-.038f,.017f,.024f);
    float brow=patch(.042f,.022f,.041f,.021f)+.45f*patch(.051f,-.023f,.028f,.019f);
    float amount=std::min(1.f,front*(hurt*cheek+std::max(0.f,hurt-.36f)*brow));
    return {1-(.35f+.29f*hurt)*amount,1-.81f*amount,1-.40f*amount};
}
static void pose(float injury){
    auto f=face;
    auto head=simd_mul(simd_quaternion(float(f.yaw),F3{0,1,0}),
              simd_mul(simd_quaternion(float(f.pitch),F3{1,0,0}),simd_quaternion(float(f.roll),F3{0,0,1})));
    neck.simdOrientation=head;
    const auto &a=landmarks();
    auto parameter=[](NSString *name,float x,float y,float z,float w){
        [skin setValue:[NSValue valueWithSCNVector4:SCNVector4Make(x,y,z,w)] forKey:name];
    };
    auto inv=simd_inverse(head).vector;
    parameter(@"inverseHead",inv.x,inv.y,inv.z,inv.w);
    // View ray in head space for iris and tooth parallax. Orthographic probes
    // need parallel rays rather than the vector to the camera's position.
    F3 ray=lens.camera.usesOrthographicProjection?-lens.simdWorldFront:lens.simdPosition-pivot;
    ray=simd_act(simd_inverse(head),ray);
    if(!lens.camera.usesOrthographicProjection)ray-=F3{0,.138f,.085f};
    ray=simd_normalize(ray);
    parameter(@"viewer",ray.x,ray.y,ray.z,0);
    double closure=std::max({f.blink,std::min(1.,1.3*f.squint),.55*f.pain,.32*f.tense});
    parameter(@"acting",f.lookBack+f.smirk*f.side,f.pain+f.smirk,f.catchBreath,0);
    parameter(@"eyeLine",a.x,a.eye,a.spacing,a.height);
    parameter(@"eyeMotion",f.gazeX,f.gazeY,(1-closure)*(1+.32*f.shock),a.blue);
    parameter(@"lipLine",a.mouth,a.width*(1+.06*f.pain-.1*f.shock),f.jaw,
              (independent(look)?ownBody[look].map:runnerMap).front*1000+9);
    // Precompute partial neck rotations so the skin bends instead of shearing.
    constexpr int steps=24;
    simd_quatf partial[steps+1];
    auto still=simd_quaternion(0.f,F3{0,1,0});
    for(int i=0;i<=steps;i++)partial[i]=simd_slerp(still,head,float(i)/steps);
    float breath=std::sin(float(f.breath))*(f.reduced?.4f:1.f);
    Cut &c=cutFor(look);
    const FaceMap &map=independent(look)?ownBody[look].map:runnerMap;
    int keptCount=int(c.kept.size());
    auto src=(const float*)fittedMesh(look,true).bytes;
    NSMutableData *out=[NSMutableData dataWithLength:keptCount*32];
    auto dst=(simd_float4*)out.mutableBytes;
    NSMutableData *colors=injury>0?[NSMutableData dataWithLength:keptCount*sizeof(simd_float4)]:nil;
    auto color=(simd_float4*)colors.mutableBytes;
    for(int i=0;i<keptCount;i++){
        const float *v=src+13*c.kept[i];
        F3 n={v[3],v[4],v[5]},rest=build(v,bulk),p=perform(rest,f,map,a);
        if(color)color[i]=simd_make_float4(tint(rest,map,injury),1);
        // Chest and shoulders rise slightly with each breath.
        float chest=1-c.neck[i];
        p.y+=chest*.0032f*breath;p.z+=chest*std::max(0.f,v[2])*.012f*breath;
        auto q=partial[int(c.neck[i]*steps+.5f)];
        p=simd_act(q,p-pivot)+pivot;n=simd_act(q,n);
        dst[2*i]=simd_make_float4(p,1);dst[2*i+1]=simd_make_float4(n,0);
    }
    // Update the shading over the moving jaw, lids and cheeks. Retain the
    // original scan normals at UV splits and on almost stationary skin.
    float blend=std::min(.52, .47*f.jaw+.24*f.pain+.29*f.squint+.25*f.blink);
    if(blend>.005f){
        std::vector<F3> normals(keptCount,F3{});
        auto tri=(const uint32_t*)c.triangles.data.bytes;
        for(NSInteger i=0;i<c.triangles.primitiveCount;i++,tri+=3){
            F3 a=dst[2*tri[0]].xyz,b=dst[2*tri[1]].xyz,d=dst[2*tri[2]].xyz;
            F3 normal=simd_cross(b-a,d-a);
            for(int j=0;j<3;j++)normals[tri[j]]+=normal;
        }
        for(int i=0;i<keptCount;i++){
            if(simd_length_squared(normals[i])<1e-18f||dst[2*i].y<1.47f)continue;
            F3 n=dst[2*i+1].xyz,t=simd_normalize(normals[i]);
            if(simd_dot(n,t)<0)t=-t;
            dst[2*i+1]=simd_make_float4(simd_normalize(simd_mix(n,t,blend)),0);
        }
    }
    auto input=[&](NSString *kind,int offset){
        return [SCNGeometrySource geometrySourceWithData:out semantic:kind vectorCount:keptCount floatComponents:YES componentsPerVector:3 bytesPerComponent:4 dataOffset:offset dataStride:32];
    };
    auto sources=[NSMutableArray arrayWithObjects:input(SCNGeometrySourceSemanticVertex,0),input(SCNGeometrySourceSemanticNormal,16),c.uv,nil];
    if(colors)[sources addObject:[SCNGeometrySource geometrySourceWithData:colors semantic:SCNGeometrySourceSemanticColor
        vectorCount:keptCount floatComponents:YES componentsPerVector:4 bytesPerComponent:4 dataOffset:0 dataStride:16]];
    auto geo=[SCNGeometry geometryWithSources:sources elements:@[c.triangles]];
    geo.firstMaterial=skin;bust.geometry=geo;
}
// Advance the face on the given clock (simulation seconds), or on wall time when
// the caller has none. A clock that runs backwards (replay restart) resets it.
static NSImage *image(double stress,double clock,bool reduced,double injury=0,double hitAge=-1){
    if(!prepare())return nil;
    double now=CACurrentMediaTime();
    static Claims::Face painted;
    static SCNMaterial *paintedSkin;
    static double paintedInjury=-1;
    static float paintedBulk=0;
    static double paintedLate=0;
    if(late!=paintedLate)for(auto &p:practicals){
        p.light.intensity=late>0?p.day+(p.night-p.day)*late:p.day;
        p.light.color=late>0?[p.noon blendedColorWithFraction:late ofColor:rgb(p.dark)]:p.noon;
    }
    bool restart=clock>=0&&(clock<lastClock-1e-6||lastClock<0||now-shownAt>.5);
    double dt;
    if(clock<0){dt=lastWall>0?now-lastWall:0;}
    else{
        if(restart){
            face.reset(0x5eed0000u+look);
            // A popup can be the first rendered frame of a collision.
            if(hitAge>=0)dt=std::max(hitAge,1./120);
            else{face.input=face.level=stress;dt=0;}
        }else dt=clock-lastClock;
        lastClock=clock;
    }
    if(clock<0)lastClock=-1;
    lastWall=now;shownAt=now;
    face.reduced=reduced;
    // Sub-step so the filters behave the same at 60 Hz and 120 Hz.
    for(dt=std::min(dt,.25);dt>1e-6;dt-=1./120)face.step(stress,std::min(dt,1./120));
    dress();
    // Always integrate at simulation speed. Reuse only a quiet portrait for
    // one 60 Hz beat. Capture runs retain every requested sample.
    if(adaptive&&!restart&&frame&&paintedSkin==skin&&paintedInjury==injury&&paintedBulk==bulk&&paintedLate==late&&
       face.canHold(painted)){
        ++reused;return frame;
    }
    painted=face;paintedSkin=skin;paintedInjury=injury;paintedBulk=bulk;paintedLate=late;
    double start=CACurrentMediaTime();
    pose(std::clamp(injury/80.,0.,1.));
    frame=[renderer snapshotAtTime:face.clock withSize:CGSizeMake(320,320) antialiasingMode:SCNAntialiasingModeMultisampling4X];
    renderMs+=(CACurrentMediaTime()-start)*1000;renders++;
    return frame;
}
static bool live(){return shownAt>0&&CACurrentMediaTime()-shownAt<.25;}
}

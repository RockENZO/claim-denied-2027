// Live reaction window: the performer's bust rendered in its own small studio
// scene, with continuous expression deltas instead of the
// three pre-rendered stills. The stills remain as a fallback.
#import <QuartzCore/QuartzCore.h>
namespace FaceCam {
static Head::Parts parts;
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
// The running game hands a portrait to the graphics chip and goes on with its work: the window shows it one drawing later.
// Waiting for it meant waiting for the big picture before it as well. Stills and tests ask for the finished article.
static bool ahead=false;
struct Print {id<MTLCommandBuffer> work;id<MTLBuffer> pixels;};
static std::vector<Print> prints;static id<MTLTexture> film[3];
// 0 in daylight, 1 when the take is shot under the crew's lamps.
static double late=0;
struct Practical {SCNLight *light;double day,night;NSColor *noon;int dark;};
static std::vector<Practical> practicals;
static const F3 pivot={0,1.462f,-.012f};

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
    skin=independent(look)?(ownDress?:ownBody[look].material):fabric;
    if(cast==look&&dressed==skin)return;
    cast=look;dressed=skin;
    // costume() places head props from rig[17]; author them once in bind space.
    auto orientation=rig[17].simdOrientation;auto position=rig[17].simdPosition;
    rig[17].simdOrientation=simd_quaternion(0.f,F3{0,1,0});
    rig[17].simdPosition=restPos[17]-restPos[17];
    costume(bindSpace,independent(look)?0:look);
    rig[17].simdOrientation=orientation;rig[17].simdPosition=position;
}
static void pose(float injury){
    auto f=face;
    auto head=simd_mul(simd_quaternion(float(f.yaw),F3{0,1,0}),
              simd_mul(simd_quaternion(float(f.pitch),F3{1,0,0}),simd_quaternion(float(f.roll),F3{0,0,1})));
    neck.simdOrientation=head;
    const int kind=independent(look)?look:0;const auto &a=features[kind];
    // Precompute partial neck rotations so the skin bends instead of shearing.
    constexpr int steps=24;
    simd_quatf partial[steps+1];
    auto still=simd_quaternion(0.f,F3{0,1,0});
    for(int i=0;i<=steps;i++)partial[i]=simd_slerp(still,head,float(i)/steps);
    float breath=std::sin(float(f.breath))*(f.reduced?.4f:1.f);
    Cut &c=cutFor(look);
    const FaceMap &map=independent(look)?ownBody[look].map:runnerMap;
    int keptCount=int(c.kept.size());
    const bool own=independent(look);NSData *shape=fittedMesh(look,true);auto src=(const float*)shape.bytes;
    const auto *grain=grainOf(shape,own?ownBody[look].element:element,own?ownBody[look].painted:paintedEyes).data();
    auto out=skinRoom(keptCount);
    auto dst=(simd_float4*)out.contents;const auto *turned=partial;const int *kept=(const int*)c.kept.data();const float *neckOf=c.neck.data();
    NSMutableData *colors=injury>0?[NSMutableData dataWithLength:keptCount*sizeof(simd_float4)]:nil;
    auto color=(simd_float4*)colors.mutableBytes;
    constexpr int pieces=8;
    dispatch_apply(pieces,dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE,0),^(size_t part){for(int i=int(keptCount*part/pieces);i<int(keptCount*(part+1)/pieces);i++){
        const float *v=src+13*kept[i];
        F3 n={v[3],v[4],v[5]},rest=build(v,bulk),p=Head::perform(rest,f,map.front,a,Head::lips[kind],false);
        if(color)color[i]=simd_make_float4(Head::tint(rest,map,injury),1);
        // Chest and shoulders rise slightly with each breath.
        float chest=1-neckOf[i];
        p.y+=chest*.0032f*breath;p.z+=chest*std::max(0.f,v[2])*.012f*breath;
        auto q=turned[int(neckOf[i]*steps+.5f)];
        p=simd_act(q,p-pivot)+pivot;n=simd_act(q,n);
        const auto t=grain[kept[i]];
        dst[3*i]=simd_make_float4(p,1);dst[3*i+1]=simd_make_float4(n,0);dst[3*i+2]=simd_make_float4(simd_act(q,t.xyz),t.w);
    }});
    // Update the shading over the moving jaw, lids and cheeks. Retain the
    // original scan normals at UV splits and on almost stationary skin.
    float blend=std::min(.52, .47*f.jaw+.24*f.pain+.29*f.squint+.25*f.blink);
    if(blend>.005f){
        std::vector<F3> normals(keptCount,F3{});
        auto tri=(const uint32_t*)c.triangles.data.bytes;
        for(NSInteger i=0;i<c.triangles.primitiveCount;i++,tri+=3){
            F3 a=dst[3*tri[0]].xyz,b=dst[3*tri[1]].xyz,d=dst[3*tri[2]].xyz;
            F3 normal=simd_cross(b-a,d-a);
            for(int j=0;j<3;j++)normals[tri[j]]+=normal;
        }
        for(int i=0;i<keptCount;i++){
            if(simd_length_squared(normals[i])<1e-18f||dst[3*i].y<1.47f)continue;
            F3 n=dst[3*i+1].xyz,t=simd_normalize(normals[i]);
            if(simd_dot(n,t)<0)t=-t;
            dst[3*i+1]=simd_make_float4(simd_normalize(simd_mix(n,t,blend)),0);
        }
    }
    auto input=[&](NSString *kind,int offset,int parts=3){
        return skinLane(out,kind,offset,parts,keptCount);
    };
    auto sources=[NSMutableArray arrayWithObjects:input(SCNGeometrySourceSemanticVertex,0),input(SCNGeometrySourceSemanticNormal,16),input(SCNGeometrySourceSemanticTangent,32,4),c.uv,nil];
    if(colors)[sources addObject:[SCNGeometrySource geometrySourceWithData:colors semantic:SCNGeometrySourceSemanticColor
        vectorCount:keptCount floatComponents:YES componentsPerVector:4 bytesPerComponent:4 dataOffset:0 dataStride:16]];
    auto geo=[SCNGeometry geometryWithSources:sources elements:@[c.triangles]];
    geo.firstMaterial=skin;bust.geometry=geo;
    if(!parts.root)parts.raise(bindSpace);
    auto &built=Head::anatomies[kind];parts.dress(kind,built,skin,injury,map);
    parts.act(f,built,map.front,injury,float(late));
}
constexpr int across=320;
// The same picture snapshotAtTime makes, without standing by until it is done.
static bool send(double clock){
    static id<MTLCommandQueue> queue;static MTLRenderPassDescriptor *pass;id<MTLDevice> chip=renderer.device;if(!chip)return false;
    if(!queue){
        queue=[chip newCommandQueue];
        auto kind=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB width:across height:across mipmapped:NO];
        kind.usage=MTLTextureUsageRenderTarget;kind.storageMode=MTLStorageModePrivate;film[0]=[chip newTextureWithDescriptor:kind];
        kind.textureType=MTLTextureType2DMultisample;kind.sampleCount=4;film[1]=[chip newTextureWithDescriptor:kind];
        kind.pixelFormat=MTLPixelFormatDepth32Float;film[2]=[chip newTextureWithDescriptor:kind];
        pass=[MTLRenderPassDescriptor renderPassDescriptor];auto ink=pass.colorAttachments[0];ink.texture=film[1];ink.resolveTexture=film[0];
        ink.loadAction=MTLLoadActionClear;ink.clearColor=MTLClearColorMake(0,0,0,0);ink.storeAction=MTLStoreActionMultisampleResolve;
        pass.depthAttachment.texture=film[2];pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.storeAction=MTLStoreActionDontCare;
    }
    if(!queue||!film[0]||!film[1]||!film[2])return false;
    auto work=[queue commandBuffer];auto pixels=[chip newBufferWithLength:across*across*4 options:MTLResourceStorageModeShared];if(!work||!pixels)return false;
    [SCNTransaction flush];   // or it draws the pose before this one
    [renderer renderAtTime:clock viewport:CGRectMake(0,0,across,across) commandBuffer:work passDescriptor:pass];
    auto copy=[work blitCommandEncoder];
    [copy copyFromTexture:film[0] sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(across,across,1) toBuffer:pixels destinationOffset:0 destinationBytesPerRow:across*4 destinationBytesPerImage:across*across*4];
    [copy endEncoding];[work commit];prints.push_back({work,pixels});return true;
}
static NSImage *developed(id<MTLBuffer> pixels){
    static CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto from=CGDataProviderCreateWithData((void*)CFBridgingRetain(pixels),pixels.contents,across*across*4,[](void *held,const void*,size_t){CFRelease(held);});
    auto image=CGImageCreate(across,across,8,32,across*4,space,CGBitmapInfo(kCGImageAlphaPremultipliedFirst)|kCGBitmapByteOrder32Little,from,nullptr,false,kCGRenderingIntentDefault);
    CGDataProviderRelease(from);if(!image)return nil;
    auto made=[[NSImage alloc]initWithCGImage:image size:NSMakeSize(across,across)];CGImageRelease(image);return made;
}
// The newest finished portrait, if there is a newer one than the one on show.
static void collect(bool wait=false){
    if(wait&&!prints.empty())[prints.back().work waitUntilCompleted];
    for(size_t k=prints.size();k-->0;){
        const auto state=prints[k].work.status;if(state==MTLCommandBufferStatusError){prints.erase(prints.begin()+k);continue;}
        if(state!=MTLCommandBufferStatusCompleted)continue;
        if(auto made=developed(prints[k].pixels))frame=made;
        prints.erase(prints.begin(),prints.begin()+k+1);return;
    }
}
// The first portrait after a start builds the studio and its shaders, clean skin and bruised skin apiece. Better while an event
// is being set up than on the tick of the first knock. Nothing of it is shown, and no face is changed.
static void ready(){
    static int done[5]={};if(!ahead||look<0||look>4||done[look]++||!prepare())return;
    dress();for(float hurt:{0.f,.5f}){pose(hurt);if(!send(0))return;}
    prints.clear();
}
// A portrait that pops up mid-take was sent off this tick and is not back yet: leave its place empty for now.
static bool developing=false;
// Advance the face on the given clock (simulation seconds), or on wall time when
// the caller has none. A clock that runs backwards (replay restart) resets it.
static NSImage *image(double stress,double clock,bool reduced,double injury=0,double hitAge=-1){
    developing=false;
    if(!prepare())return nil;
    double now=CACurrentMediaTime();
    static Claims::Face painted;
    static SCNMaterial *paintedSkin;
    static double paintedInjury=-1;
    static float paintedBulk=0;
    static double paintedLate=0;static int paintedCast=-1;
    if(late!=paintedLate)for(auto &p:practicals){
        p.light.intensity=late>0?p.day+(p.night-p.day)*late:p.day;
        p.light.color=late>0?[p.noon blendedColorWithFraction:late ofColor:rgb(p.dark)]:p.noon;
    }
    const bool popup=ahead&&now-shownAt>.5&&(hitAge>=0||(clock<0&&!frame));   // clock<0: the bill, which fades in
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
    // The figure in the shot and the window over it are the same person: borrow the face it is already wearing.
    for(auto &l:leads){
        SCNNode *who=l->target;
        if(clock>=0&&who&&!who.hidden&&!l->guest&&l->style==look&&std::abs(l->clock-clock)<1e-6&&now-l->wall<.2){face=l->face;dt=0;break;}
    }
    lastWall=now;shownAt=now;
    face.reduced=reduced;
    // Sub-step so the filters behave the same at 60 Hz and 120 Hz.
    for(dt=std::min(dt,.25);dt>1e-6;dt-=1./120)face.step(stress,std::min(dt,1./120));
    dress();collect(!frame);
    // Always integrate at simulation speed. Reuse only a quiet portrait for
    // one 60 Hz beat. Capture runs retain every requested sample.
    if(adaptive&&!restart&&frame&&paintedSkin==skin&&paintedInjury==injury&&paintedBulk==bulk&&paintedLate==late&&
       face.canHold(painted)){
        ++reused;return frame;
    }
    painted=face;paintedSkin=skin;paintedInjury=injury;paintedBulk=bulk;paintedLate=late;
    double start=CACurrentMediaTime();
    pose(std::clamp(injury/80.,0.,1.));
    // A new face, a replay from the top or a window that has just opened starts with the finished picture, except that a
    // window thrown up by a knock opens one tick later: waiting for it held up the whole game at the moment of impact.
    if(popup){prints.clear();frame=nil;developing=send(face.clock);paintedCast=look;}
    if(developing);
    else if(!ahead||restart||!frame||prints.size()>2||paintedCast!=look||!send(face.clock)){
        prints.clear();paintedCast=look;
        frame=[renderer snapshotAtTime:face.clock withSize:CGSizeMake(across,across) antialiasingMode:SCNAntialiasingModeMultisampling4X];
    }
    renderMs+=(CACurrentMediaTime()-start)*1000;renders++;
    return frame;
}
static bool live(){return shownAt>0&&CACurrentMediaTime()-shownAt<.25;}
}

// Import the bundled Grab3D runner's interleaved mesh, joints and run take.
using F3=simd_float3;
using Mat=simd_float4x4;
static SCNNode *rig[24];
static F3 restPos[24],stridePose[64][9];
static int frames;
static SCNNode *actor;
static NSData *sourceData;
static SCNGeometryElement *element;
static SCNMaterial *fabric;
static int look=0;
// Facial landmarks per scanned head, in bind space. Expression regions are placed from these.
struct FaceMap {float eye=1.636f,mouth=1.553f,front=.03f;};
// A performer with their own scan: mesh, topology, UVs, material and face landmarks,
// retargeted onto the shared skeleton so physics and posing stay identical.
struct Body {NSData *data=nil;SCNGeometryElement *element=nil;SCNGeometrySource *uv=nil;SCNMaterial *material=nil;FaceMap map;};
static Body ownBody[4];
static FaceMap runnerMap;
static bool independent(int style){return style>=0&&style<4&&ownBody[style].data;}
static void costume(SCNNode *target,int style){
    auto hat=[target childNodeWithName:@"cast" recursively:NO];
    if(!style){hat.hidden=YES;return;}
    if(!hat||hat.categoryBitMask!=(NSUInteger)(1<<style)){
        [hat removeFromParentNode];
        hat=node(target,nil,{},0);hat.name=@"cast";hat.categoryBitMask=1<<style;
        int tint=style==1?0xa62d17:style==2?0x1b543b:0x192441;
        auto crown=node(hat,[SCNSphere sphereWithRadius:.110],{.004,.703,.034},tint);
        crown.scale=xyz({1,style==2?1.13:1.01,1.2});
        ((SCNSphere*)crown.geometry).geodesic=NO;
        crown.geometry.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:@"#pragma body\n_geometry.position.y=max(_geometry.position.y,0.0);"};
        auto brim=node(hat,[SCNCylinder cylinderWithRadius:style==2?.114:.10 height:style==2?.035:.011],
            {.004,.708,.034+(style==2?0.:style==1?.102:-.102)},tint);
        brim.scale=xyz({.94,1,1.13});
        if(style==2||style==3){
            // Frames and lenses are separate head-mounted geometry, not a face decal.
            for(double sign:{-1.,1.}){
                auto rim=node(hat,[SCNTorus torusWithRingRadius:.031 pipeRadius:.0035],
                              {sign*.036,.64,.151},style==2?0x28201c:0xe1a851);
                rim.eulerAngles=xyz({M_PI_2,0,0});rim.scale=xyz({1.09,1,.78});
                auto glass=node(hat,[SCNSphere sphereWithRadius:.029],{sign*.036,.64,.151},0x25333a);
                glass.scale=xyz({1.09,.78,.105});glass.opacity=style==2?.84:.16;
                auto arm=node(hat,[SCNBox boxWithWidth:.006 height:.007 length:.13 chamferRadius:.002],
                              {sign*.079,.643,.087},0x28201c);
                arm.eulerAngles=xyz({0,-sign*.14,0});
            }
            node(hat,[SCNBox boxWithWidth:.022 height:.005 length:.007 chamferRadius:.002],{0,.646,.153},0x33261b);
        }
    }
    hat.hidden=NO;
    hat.simdOrientation=rig[17].simdOrientation;
    hat.simdPosition=rig[17].simdPosition+simd_act(hat.simdOrientation,restPos[0]);
}
static SCNGeometrySource *texcoords;
// Author the cast in bind space once. The wrist, ankle and neck seams stay pinned.
static NSData *fittedMesh(int style,bool cast=false){
    if(cast&&independent(style))return ownBody[style].data;
    static NSData *fits[4];
    if(fits[style])return fits[style];
    struct Fit {float shoulders,waist,jaw,cheeks;};
    constexpr Fit cut[]={{.014f,-.006f,.002f,.001f},{.026f,.013f,.009f,.004f},
                         {-.009f,-.012f,-.005f,-.002f},{.022f,-.009f,.004f,-.003f}};
    const Fit fit=cut[style];
    NSMutableData *data=[sourceData mutableCopy];
    auto v=(float*)data.mutableBytes;
    auto falloff=[](float t){float a=std::max(0.f,1.f-t*t);return a*a;};
    for(size_t i=0;i<data.length/52;i++,v+=13){
        float x=v[0],y=v[1],z=v[2];
        // Each performer has their own head proportions, nose bridge and leg silhouette.
        constexpr float skull[]={0,.082f,-.067f,.035f},nose[]={0,-.013f,.006f,-.007f};
        constexpr float chin[]={0,-.009f,.007f,-.015f},denim[]={0,.008f,-.004f,.005f};
        if(y>.20f&&y<.97f&&std::abs(x)<.29f){
            float bulk=denim[style]*falloff((y-.67f)/.39f);
            v[0]+=bulk*v[3];v[2]+=bulk*v[5];
        }
        if(y>1.46f&&std::abs(x)<.14f){
            float mask=falloff((y-1.619f)/.16f);
            v[0]+=x*skull[style]*mask;
            v[2]+=nose[style]*falloff(x/.027f)*falloff((y-1.59f)/.053f)*std::clamp((z-.06f)*25,0.f,1.f);
            v[1]+=chin[style]*falloff((y-1.51f)/.075f)*falloff(x/.082f);
        }
        if(y<.88f||y>1.69f)continue;
        float chest=falloff((y-1.32f)/.21f)*falloff(x/.38f);
        float waist=falloff((y-1.04f)/.18f)*falloff(x/.27f);
        float shape=chest*fit.shoulders+waist*fit.waist;
        // Diagonal folds taper into the side seams above the hem.
        float fold=falloff((y-1.07f)/.135f)*falloff(x/.24f);
        float phase=119*y+12*x+1.7f*std::sin(18*x+5*z);
        float offset=shape+.0034f*fold*std::sin(phase);
        v[0]+=offset*v[3];v[1]+=offset*v[4]*.35f;v[2]+=offset*v[5];
        v[4]-=.4046f*fold*std::cos(phase)*(1-v[4]*v[4]);
        if(y>1.46f&&std::abs(x)<.13f){
            float face=falloff((z-.032f)/.107f);
            float width=fit.jaw*falloff((y-1.515f)/.059f)+fit.cheeks*falloff((y-1.583f)/.073f);
            v[0]+=face*width*std::clamp(x*18.f,-1.f,1.f);
        }
    }
    fits[style]=data;return data;
}
// Facial deltas in local mesh coordinates, evaluated before skinning.
static F3 expression(F3 p,float strain,float blink,const FaceMap &m=runnerMap){
    // Shift into the reference head's landmark frame, deform, then shift back.
    float dy=m.eye-1.636f,dz=m.front-.03f;
    p.y-=dy;p.z-=dz;
    if(p.y<1.47f||p.y>1.70f||p.z<.043f){p.y+=dy;p.z+=dz;return p;}
    auto band=[](float d){float a=std::max(0.f,1-d*d);return a*a;};
    float mask=std::clamp((p.z-.043f)/.04f,0.f,1.f);
    float eye=band((std::abs(p.x)-.033f)/.029f)*mask;
    float brow=band((p.y-1.65f)/.027f)*eye;
    float lid=band((p.y-1.622f)/.021f)*eye;
    float jaw=band((p.y-1.522f)/.052f)*band(p.x/.082f)*mask;
    float lip=band((p.y-1.55f)/.028f)*band(p.x/.043f)*mask;
    p.y+=strain*(brow*.011f-jaw*.020f-lip*.003f);
    p.y-=(p.y-1.622f)*lid*std::max(blink*.95f,strain*.46f);
    p.x+=p.x*lip*strain*.24f;
    p.z+=strain*(lip*.004f-jaw*.007f);
    p.y+=dy;p.z+=dz;
    return p;
}
static void deform(SCNNode *target,SCNMaterial *material,float strain,float blink,int style,bool cast=false){
    bool own=cast&&independent(style);
    NSData *mesh=own?ownBody[style].data:sourceData;
    const FaceMap &map=own?ownBody[style].map:runnerMap;
    if(own)material=ownBody[style].material;
    // Dual-quaternion skinning keeps twisted sleeves and bent knees full.
    simd_float4 real[24],dual[24];
    for(int j=0;j<24;j++){
        auto rotation=rig[j].simdOrientation;
        auto translation=simd_quaternion(simd_make_float4(rig[j].simdPosition,0));
        real[j]=rotation.vector;
        dual[j]=simd_mul(translation,rotation).vector*.5f;
    }
    int count=int(mesh.length/52);
    NSMutableData *out=[NSMutableData dataWithLength:count*32];
    auto dst=(simd_float4*)out.mutableBytes;
    auto src=(const float*)fittedMesh(style,cast).bytes;
    for(int i=0;i<count;i++,src+=13){
        auto ids=(const unsigned char*)(src+8);
        simd_float4 r={},d={};
        for(int j=0;j<4;j++)if(src[9+j]>0){
            int bone=ids[j];
            float weight=simd_dot(real[bone],real[ids[0]])<0?-src[9+j]:src[9+j];
            r+=weight*real[bone];d+=weight*dual[bone];
        }
        float inv=1.f/std::sqrt(std::max(1e-10f,simd_length_squared(r)));
        auto rotation=simd_quaternion(r*inv);
        F3 translation=simd_mul(simd_quaternion(d*inv),simd_conjugate(rotation)).vector.xyz*2.f;
        F3 v=simd_act(rotation,expression(F3{src[0],src[1],src[2]},strain,blink,map))+translation;
        F3 n=simd_normalize(simd_act(rotation,F3{src[3],src[4],src[5]}));
        dst[2*i]=simd_make_float4(v,1);dst[2*i+1]=simd_make_float4(n,0);
    }
    auto input=[&](NSString *kind,int offset){
        return [SCNGeometrySource geometrySourceWithData:out semantic:kind vectorCount:count floatComponents:YES componentsPerVector:3 bytesPerComponent:4 dataOffset:offset dataStride:32];
    };
    auto geo=[SCNGeometry geometryWithSources:@[input(SCNGeometrySourceSemanticVertex,0),input(SCNGeometrySourceSemanticNormal,16),own?ownBody[style].uv:texcoords] elements:@[own?ownBody[style].element:element]];
    geo.firstMaterial=material;target.geometry=geo;
}
static F3 point(V p){return F3{float(p.x),float(p.y),float(p.z)};}
static SCNMaterial *scanMaterial(NSData *diffuse,NSData *normal,NSData *packed){
    auto cloth=[SCNMaterial material];
    cloth.diffuse.contents=[[NSImage alloc]initWithData:diffuse];
    cloth.normal.contents=[[NSImage alloc]initWithData:normal];
    cloth.normal.intensity=.72;
    auto channels=[[NSImage alloc]initWithData:packed];
    cloth.lightingModelName=SCNLightingModelPhysicallyBased;
    cloth.roughness.contents=channels;cloth.roughness.textureComponents=SCNColorMaskGreen;
    cloth.metalness.contents=channels;cloth.metalness.textureComponents=SCNColorMaskBlue;
    cloth.diffuse.mipFilter=SCNFilterModeLinear;cloth.diffuse.maxAnisotropy=8;
    cloth.doubleSided=YES;
    return cloth;
}
// Load another Grab3D scan with the same 24-joint rig. Each vertex is moved by its
// skin-weighted joint offsets so the scan binds to the shared skeleton exactly.
static void loadPerformer(int style,NSString *name,FaceMap map){
    NSData *file=[NSData dataWithContentsOfURL:[NSBundle.mainBundle URLForResource:name withExtension:@"glb"]];
    if(file.length<28)return;   // Missing asset: the performer falls back to the shared scan.
    auto bytes=(const uint8_t*)file.bytes;
    unsigned length=0;memcpy(&length,bytes+12,4);
    NSDictionary *g=[NSJSONSerialization JSONObjectWithData:[file subdataWithRange:NSMakeRange(20,length)] options:0 error:nullptr];
    if([g[@"bufferViews"] count]<6||[g[@"skins"][0][@"joints"] count]!=24)return;
    auto chunk=[&](int i){
        NSDictionary *v=g[@"bufferViews"][i];
        return [file subdataWithRange:NSMakeRange(28+length+[v[@"byteOffset"] unsignedIntValue],[v[@"byteLength"] unsignedIntValue])];
    };
    if([g[@"bufferViews"][3][@"byteStride"] intValue]!=52)return;
    NSMutableData *data=[chunk(3) mutableCopy];
    NSData *matrices=chunk(5);
    F3 offset[24];
    for(int i=0;i<24;i++){
        Mat m;memcpy(&m,(const char*)matrices.bytes+64*i,64);
        offset[i]=restPos[i]-simd_inverse(m).columns[3].xyz;
    }
    int count=int(data.length/52);
    auto v=(float*)data.mutableBytes;
    for(int i=0;i<count;i++,v+=13){
        auto ids=(const unsigned char*)(v+8);
        F3 shift={};
        for(int j=0;j<4;j++)if(ids[j]<24)shift+=v[9+j]*offset[ids[j]];
        v[0]+=shift.x;v[1]+=shift.y;v[2]+=shift.z;
    }
    NSData *faces=chunk(4);
    Body &b=ownBody[style];
    b.element=[SCNGeometryElement geometryElementWithData:faces primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:faces.length/12 bytesPerIndex:4];
    b.uv=[SCNGeometrySource geometrySourceWithData:data semantic:SCNGeometrySourceSemanticTexcoord vectorCount:count floatComponents:YES componentsPerVector:2 bytesPerComponent:4 dataOffset:24 dataStride:52];
    b.material=scanMaterial(chunk(1),chunk(0),chunk(2));
    b.map=map;b.data=data;
}
static void loadRunner(){
    NSURL *url=[NSBundle.mainBundle URLForResource:@"Runner" withExtension:@"glb"];
    NSData *file=[NSData dataWithContentsOfURL:url];
    if(!file)abort();
    auto bytes=(const uint8_t*)file.bytes;
    unsigned length=0;memcpy(&length,bytes+12,4);
    NSDictionary *g=[NSJSONSerialization JSONObjectWithData:[file subdataWithRange:NSMakeRange(20,length)] options:0 error:nullptr];
    auto chunk=[&](int i){
        NSDictionary *v=g[@"bufferViews"][i];
        return [file subdataWithRange:NSMakeRange(28+length+[v[@"byteOffset"] unsignedIntValue],[v[@"byteLength"] unsignedIntValue])];
    };
    NSData *data=chunk(3);
    int count=int(data.length/52);
    auto src=[&](NSString *kind,int offset,int n,int size=4){
        return [SCNGeometrySource geometrySourceWithData:data semantic:kind vectorCount:count floatComponents:size==4 componentsPerVector:n bytesPerComponent:size dataOffset:offset dataStride:52];
    };
    NSData *faces=chunk(4);
    auto el=[SCNGeometryElement geometryElementWithData:faces primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:faces.length/12 bytesPerIndex:4];
    auto geo=[SCNGeometry geometryWithSources:@[src(SCNGeometrySourceSemanticVertex,0,3),src(SCNGeometrySourceSemanticNormal,12,3),src(SCNGeometrySourceSemanticTexcoord,24,2)] elements:@[el]];
    auto mesh=node(root,geo,{},white);
    geo.firstMaterial.diffuse.contents=[[NSImage alloc]initWithData:chunk(1)];
    geo.firstMaterial.normal.contents=[[NSImage alloc]initWithData:chunk(0)];
    geo.firstMaterial.normal.intensity=.72;
    auto channels=[[NSImage alloc]initWithData:chunk(2)];
    auto cloth=geo.firstMaterial;
    cloth.lightingModelName=SCNLightingModelPhysicallyBased;
    cloth.roughness.contents=channels;cloth.roughness.textureComponents=SCNColorMaskGreen;
    cloth.metalness.contents=channels;cloth.metalness.textureComponents=SCNColorMaskBlue;
    cloth.diffuse.mipFilter=SCNFilterModeLinear;cloth.diffuse.maxAnisotropy=8;
    actor=mesh;sourceData=data;element=el;fabric=geo.firstMaterial;texcoords=src(SCNGeometrySourceSemanticTexcoord,24,2);
    NSData *matrices=chunk(5);
    for(int i=0;i<24;i++){
        Mat m;memcpy(&m,(const char*)matrices.bytes+64*i,64);
        restPos[i]=simd_inverse(m).columns[3].xyz;
        rig[i]=[SCNNode node];
    }
    NSDictionary *anim=g[@"animations"][0];
    auto sample=[&](int track,int f){
        int index=[anim[@"samplers"][track][@"output"] intValue];
        NSDictionary *a=g[@"accessors"][index];
        int view=[a[@"bufferView"] intValue];
        return (const float*)(bytes+28+length+[g[@"bufferViews"][view][@"byteOffset"] intValue]+[a[@"byteOffset"] intValue])+([a[@"type"] isEqual:@"VEC3"]?3:4)*std::min(f,[a[@"count"] intValue]-1);
    };
    frames=std::min(63,[g[@"accessors"][7][@"count"] intValue]-1);
    for(int f=0;f<=frames;f++){
        simd_quatf rot[9];
        for(int i=0;i<9;i++){
            int parent=i==1||i==5?0:i-1;
            auto q=sample(i*3+1,f),p=sample(i*3,f);
            simd_quatf local=simd_quaternion(q[0],q[1],q[2],q[3]);
            rot[i]=i?simd_mul(rot[parent],local):local;
            stridePose[f][i]=i?stridePose[f][parent]+simd_act(rot[parent],F3{p[0],p[1],p[2]}*.01f):F3{0,p[1]*.01f,0};
        }
    }
    // Kit Fox: Grab3D Hiker scan (CC0), see Assets/NOTICE.md.
    loadPerformer(1,@"Kit",FaceMap{1.616f,1.552f,-.007f});
    // Sam Vale: Grab3D Boxer scan. Vic Reed: Grab3D Fisherman scan. Both CC0.
    loadPerformer(2,@"Sam",FaceMap{1.638f,1.560f,-.012f});
    loadPerformer(3,@"Vic",FaceMap{1.642f,1.552f,-.032f});
}
static void animateRunner(const Game &g,SCNNode *target=actor,SCNMaterial *material=fabric,const V *shoe=nullptr,float stress=-1,int cast=-1){
    const F3 up={0,1,0};
    auto turn=simd_quaternion(float(M_PI),up);
    auto lean=simd_mul(simd_quaternion(-.59f,F3{1,0,0}),turn);
    bool run=g.phase==Game::Drive&&g.vel.len()>.15;
    float cycle=run?std::min(double(frames)-.0001,fmod(g.travel/stride,1.)*frames):0;
    int f=int(cycle);
    F3 legs[9];
    for(int i=0;i<9;i++)legs[i]=simd_mix(stridePose[f][i],stridePose[f+1][i],cycle-f);
    F3 hip=point(g.body[0]);
    bool loose=g.phase==Game::Fall||g.phase==Game::Result;
    if(loose){

        lean=simd_mul(simd_quaternion(up,simd_normalize(point(g.body[1])-hip)),turn);
    }
    auto set=[&](int i,F3 p,simd_quatf q){
        rig[i].simdOrientation=q;
        rig[i].simdPosition=p-simd_act(q,restPos[i]);
    };
    auto link=[&](int i,int j,F3 p,F3 target){
        auto base=loose?lean:turn;
        F3 direction=target-p;
        auto q=base;
        if(simd_length_squared(direction)>1e-9f)
            q=simd_mul(simd_quaternion(simd_normalize(simd_act(base,restPos[j]-restPos[i])),simd_normalize(direction)),base);
        set(i,p,q);
        return q;
    };
    for(int i=0;i<24;i++)set(i,hip+simd_act(lean,restPos[i]-restPos[0]),lean);
    if(loose){
        // Limit neck flexion even if the head contact point is pushed behind the spine.
        F3 axis=point(g.body[2]-g.body[1]);
        if(simd_length_squared(axis)>1e-8f){
            auto swing=simd_quaternion(simd_act(lean,up),simd_normalize(axis));
            float angle=simd_angle(swing);
            if(angle>.68f)swing=simd_slerp(simd_quaternion(0.f,up),swing,.68f/angle);
            auto neck=simd_mul(swing,lean);
            F3 pivot=hip+simd_act(lean,restPos[16]-restPos[0]);
            for(int i=16;i<=19;i++)set(i,pivot+simd_act(neck,restPos[i]-restPos[16]),neck);
        }
    }
    if(!loose)for(int i=16;i<=19;i++)set(i,hip+simd_act(lean,restPos[16]-restPos[0])+simd_act(turn,restPos[i]-restPos[16]),turn);
    for(int s=0;s<2;s++){
        int a=1+4*s,b=13+8*s;
        float sign=s?1:-1;
        F3 thigh=hip+simd_act(loose?lean:turn,restPos[a]-restPos[0]);
        F3 knee=point(g.body[7+2*s]),ankle=point(g.body[8+2*s]);
        F3 toe=ankle+F3{0,-.115f,-.1f};
        if(shoe)toe=ankle+point(*shoe);
        else if(loose){
            // A tumbling shoe follows the shin, with dorsiflexion limited by the calf.
            F3 shin=ankle-knee;
            if(simd_length_squared(shin)>1e-7f){
                auto swing=simd_quaternion(simd_act(lean,-up),simd_normalize(shin));
                toe=ankle+simd_act(swing,simd_act(lean,F3{0,-.115f,.1f}));
            }
        }
        if(run&&!g.feet[s].planted){
            float lift=std::clamp((ankle.y-.15f)*5.f,0.f,1.f);
            toe=simd_mix(toe,ankle+simd_act(turn,legs[a+3]-legs[a+2]),lift);
        }
        link(a,a+1,thigh,knee);link(a+1,a+2,knee,ankle);
        auto foot=link(a+2,a+3,ankle,toe);set(a+3,toe,foot);
        F3 shoulder=hip+simd_act(lean,restPos[b]-restPos[0]);
        F3 wrist=loose?point(g.body[4+s*2]):point(g.cart)+F3{sign*.245f,1.06f,.65f};
        F3 elbow=point(g.body[3+s*2]);
        if(!loose){
            // Solve the two arm links using the actual bind lengths and a fixed handle grip.
            float upper=simd_distance(restPos[b],restPos[b+1]),lower=simd_distance(restPos[b+1],restPos[b+2]);
            float reach=std::max(.001f,simd_distance(shoulder,wrist));
            F3 axis=(wrist-shoulder)/reach,pole={sign*.54f,-1.f,.32f};
            float along=(upper*upper-lower*lower+reach*reach)/(2*reach);
            float bend=std::sqrt(std::max(.0001f,upper*upper-along*along));
            elbow=shoulder+axis*along+simd_normalize(pole-axis*simd_dot(pole,axis))*bend;
        }
        link(b,b+1,shoulder,elbow);auto lower=link(b+1,b+2,elbow,wrist);set(b+2,wrist,lower);
    }
    int style=cast>=0?cast:material==fabric?look:1;
    float strain=stress>=0?stress:std::min(1.,g.fall*3+g.impact*.08);
    float blink=std::max(0.,1.-std::abs(std::fmod(g.time+style*.49,3.2)-1.8)/.085);
    bool performer=material==fabric||cast>=0;
    deform(target,material,strain,blink,style,performer);
    if(performer)costume(target,independent(style)?0:style);
}

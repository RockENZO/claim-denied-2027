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
    }
    hat.hidden=NO;
    hat.simdOrientation=rig[17].simdOrientation;
    hat.simdPosition=rig[17].simdPosition+simd_act(hat.simdOrientation,restPos[0]);
}
static SCNGeometrySource *texcoords;
static void deform(SCNNode *target,SCNMaterial *material){
    Mat m[24];
    for(int j=0;j<24;j++)m[j]=rig[j].simdTransform;
    int count=int(sourceData.length/52);
    NSMutableData *out=[NSMutableData dataWithLength:count*32];
    auto dst=(simd_float4*)out.mutableBytes;
    auto src=(const float*)sourceData.bytes;
    for(int i=0;i<count;i++,src+=13){
        auto ids=(const unsigned char*)(src+8);
        simd_float4 p={src[0],src[1],src[2],1},n={src[3],src[4],src[5],0};
        simd_float4 v={},w={};
        for(int j=0;j<4;j++)if(src[9+j]>0){
            v+=simd_mul(m[ids[j]],p)*src[9+j];
            w+=simd_mul(m[ids[j]],n)*src[9+j];
        }
        dst[2*i]=v;dst[2*i+1]=w;
    }
    auto input=[&](NSString *kind,int offset){
        return [SCNGeometrySource geometrySourceWithData:out semantic:kind vectorCount:count floatComponents:YES componentsPerVector:3 bytesPerComponent:4 dataOffset:offset dataStride:32];
    };
    auto geo=[SCNGeometry geometryWithSources:@[input(SCNGeometrySourceSemanticVertex,0),input(SCNGeometrySourceSemanticNormal,16),texcoords] elements:@[element]];
    geo.firstMaterial=material;target.geometry=geo;
}
static F3 point(V p){return F3{float(p.x),float(p.y),float(p.z)};}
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
    geo.firstMaterial.normal.intensity=.45;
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
}
static void animateRunner(const Game &g,SCNNode *target=actor,SCNMaterial *material=fabric,const V *shoe=nullptr){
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
        auto q=simd_mul(simd_quaternion(simd_normalize(simd_act(turn,restPos[j]-restPos[i])),simd_normalize(target-p)),turn);
        set(i,p,q);
        return q;
    };
    for(int i=0;i<24;i++)set(i,hip+simd_act(lean,restPos[i]-restPos[0]),lean);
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
        F3 elbow=loose?point(g.body[3+s*2]):(shoulder+wrist)*.5f+F3{sign*.08f,-.078f,.065f};
        link(b,b+1,shoulder,elbow);auto lower=link(b+1,b+2,elbow,wrist);set(b+2,wrist,lower);
    }
    deform(target,material);
    if(material==fabric)costume(target,look);
}

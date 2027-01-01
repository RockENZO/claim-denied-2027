// The seven sets after dark. A take is shot in the light of the hour it starts, and its replay keeps that light.
// By day nothing here is drawn and every value a set was built with is put back exactly.
// At night one lamp with a shadow takes over from the sun, so there is still a single shadow pass.
// Everything else that glows is paint: lit windows, bulbs, and additive pools lying on the ground.
namespace Dark {
struct Look {
    double key;int keyTint;double fill;int fillTint;double env;int fog;double near,far;
    double lamp;int lampTint;double inner,outer;
    V stand;double reach;   // where the lamp hangs from the performer (right, up, back) and how far ahead it points
};
enum Set {Checkout,Descent,Delivery,Avenue,Derby,Course};
static const Look looks[]={
    {230,0x9db4f2,270,0x93a6dc,.16,0x10151f,34,420, 1300,0xfff0da,40,80,{-5.5,9.5,5.5},5.5},
    {150,0xa3b8f4,170,0x8b9dd6,.10,0x0b1019,30,170, 1350,0xfff0dc,34,84,{-4.,11.,6.},9.},
    {260,0xa3b8f4,290,0x92a5dd,.14,0x0e1420,60,340, 1000,0xfff2e0,36,84,{-7.,15.,9.},5.},
    {170,0x9db4f2,205,0x8fa3dc,.12,0x0d131e,34,260, 1250,0xfff0da,34,82,{-5.,11.5,6.},9.},
    {210,0x9db4f2,270,0x93a6dc,.15,0x10151f,40,330, 1050,0xf4f6ff,56,104,{-6.,15.,5.},3.},
    {165,0xa3b8f4,185,0x8fa5d6,.10,0x0c131d,46,260, 1200,0xfff3e0,34,84,{-6.,13.,7.},10.},
};
struct Dimmer {SCNMaterialProperty *map;double day,night;};
struct Flood {SCNMaterial *paint;double night;};
// Lamps on one vehicle, measured from its own outline. Bits of `broken`: front left, front right, tail left, tail right.
struct Headset {
    SCNNode *car=nil,*mount=nil;V nose;double front,back,mid,wide,high,reach,core=.45;V lo,hi;unsigned broken=0;double lens=0;   // lens: radius of round headlamps, 0 for a bar
    V seat[4],at[4];   // where each lamp sits in the bodywork as built, and as it is now
    V place(double ahead,double side,double y)const{return std::abs(nose.x)>.5?V{nose.x*ahead,y,side}:V{side,y,nose.z*ahead};}
};
struct Rig {
    SCNNode *road=nil;std::vector<Headset> headsets;   // moving vehicles, and what their headlamps throw on the road
    SCNScene *scene=nil;SCNNode *key=nil,*fill=nil,*dome=nil,*lit=nil,*lamp=nil;
    double keyLevel=0,fillLevel=0,env=0,from=0,to=0;NSColor *keyTint=nil,*fillTint=nil,*haze=nil;SCNNode *day=nil;NSInteger order=0;BOOL deep=NO;
    NSMutableArray<SCNNode*> *carried=nil;std::vector<Dimmer> dimmers;std::vector<Flood> floods;
    double level=0;
    std::vector<SCNNode*> thrown;std::vector<SCNNode*> people,things;   // light from the headlamps, and what it can fall on
};
static Rig rigs[5];
static int hourOverride=-1;             // captures pick an hour without touching the career
static double level=0;                  // of the take on screen
static V subject,heading={0,0,-1};
static Set current(){return golf?Course:bumper?Derby:street?Avenue:outdoors?(hill.sling?Delivery:Descent):Checkout;}
static Rig &rig(Set s){return rigs[s<=Descent?s:s-1];}   // both valleys share a slot, they are rebuilt in turn
static SCNScene *stageOf(Set s){return s==Course?Links::scene:s==Derby?arena:s==Avenue?avenue:s==Checkout?roofScene:valley;}

// ---- Skies ----
static NSImage *city(){static NSImage *made=nightCity();return made;}
static NSBitmapImageRep *canvas(int w,int h){
    return [[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES
        isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:4*w bitsPerPixel:32];
}
// Stars over whatever stood on the horizon by day. `glow` is the town below it.
static NSImage *starry(NSImage *day,bool land,int glow){
    constexpr int W=2048,H=1024;auto rep=canvas(W,H);
    [NSGraphicsContext saveGraphicsState];NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    [day drawInRect:NSMakeRect(0,0,W,H)];[NSGraphicsContext restoreGraphicsState];
    auto px=rep.bitmapData;std::vector<int> ridge(W,H/2);
    double tint[]={(glow>>16)/255.,(glow>>8&255)/255.,(glow&255)/255.};
    auto lum=[&](int x,int y){auto p=px+4*(y*W+x);return (.3*p[0]+.59*p[1]+.11*p[2])/255.;};
    // Land starts where the picture stops being blue.
    if(land)for(int x=0;x<W;x++){int y=int(.40*H);while(y<int(.56*H)){auto p=px+4*(y*W+x);if(p[2]<p[0]+6&&lum(x,y)<.62)break;y++;}ridge[x]=y;}
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        auto p=px+4*(y*W+x);double v=double(y)/H,L=lum(x,y);
        if(!land||y<ridge[x]){
            double low=std::exp(-std::pow((v-.5)/.10,2)),cloud=land?0:std::max(0.,L-.72)*.10;
            double base[]={.016+.022*low,.026+.036*low,.060+.060*low};
            for(int c=0;c<3;c++)p[c]=(unsigned char)std::clamp(255*(base[c]+cloud+.16*tint[c]*std::exp(-std::pow((v-.5)/.045,2))),0.,255.);
        }else{double k[]={.085,.105,.165};for(int c=0;c<3;c++)p[c]=(unsigned char)(255*std::min(1.,L*k[c]));}
    }
    for(int k=0;k<2300;k++){
        int x=int(hash1(k*3+77)*W),y=int(std::pow(hash1(k*3+78),.8)*.48*H);if(x<1||x>W-2||y>=ridge[x]-4)continue;
        double b=(.14+.66*std::pow(hash1(k*3+79),5))*(1-.7*y/(.48*H));
        auto put=[&](int at,double s){auto p=px+4*(y*W+at);for(int c=0;c<3;c++)p[c]=(unsigned char)std::min(255.,p[c]+255*b*s);};
        put(x,1);if(b>.42){put(x-1,.4);put(x+1,.4);}
    }
    auto image=[[NSImage alloc]initWithSize:NSMakeSize(W,H)];[image addRepresentation:rep];return image;
}

// ---- Things that glow ----
static float straight(double c){return float(c<=.04045?c/12.92:std::pow((c+.055)/1.055,2.4));}
// The light a painted colour gives off once dimmed to this strength.
static F3 linear(int hex,double strength=1){
    auto c=[[rgb(0) blendedColorWithFraction:strength ofColor:rgb(hex)] colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
    return {straight(c.redComponent),straight(c.greenComponent),straight(c.blueComponent)};
}
// All additive light of one cell, or of one car, is a single mesh: the colour is in the vertices, so one paint serves
// every lamp. Haze is added to additive paint as well, which would outline each pool as a grey card. This paint skips it
// and thins out with distance instead. Alpha stays 0: ambient occlusion takes an opaque card for a step in the ground.
static SCNMaterial *glowPaint(){
    static SCNMaterial *m=nil;if(m)return m;
    m=[SCNMaterial material];m.lightingModelName=SCNLightingModelConstant;m.blendMode=SCNBlendModeAdd;m.writesToDepthBuffer=NO;
    // The street's pools of light, at a typical strength, set the fall-off: read one back and bring its middle up to white.
    auto stage=[SCNNode node];NSImage *art=pool(stage,{},1,1,0xffffff,.46).geometry.firstMaterial.diffuse.contents;constexpr int N=128;
    auto rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:N pixelsHigh:N bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSCalibratedRGBColorSpace bytesPerRow:4*N bitsPerPixel:32];
    rep=[rep bitmapImageRepByRetaggingWithColorSpace:NSColorSpace.sRGBColorSpace];
    [NSGraphicsContext saveGraphicsState];NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    [art drawInRect:NSMakeRect(0,0,N,N)];[NSGraphicsContext restoreGraphicsState];
    auto px=rep.bitmapData;const NSInteger row=rep.bytesPerRow;const float full=straight(px[N/2*row+N/2*4]/255.);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){auto p=px+y*row+4*x;double v=std::min(1.f,straight(p[0]/255.)/full);
        v=v<=.0031308?12.92*v:1.055*std::pow(v,1/2.4)-.055;p[0]=p[1]=p[2]=(unsigned char)std::lround(255*v);p[3]=255;}
    auto image=[[NSImage alloc]initWithSize:NSMakeSize(N,N)];[image addRepresentation:rep];m.diffuse.contents=image;
    // Which way a flare's corner reaches across the screen is in the normal, how far is in the alpha. Light lying on something reaches nowhere.
    m.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:@"#pragma body\n"
            "float2 reach=normalize(_geometry.normal.xy+float2(0.00001,0.0))*(_geometry.color.a*8.0);\n"
            "_geometry.position.xyz+=(scn_node.inverseModelViewTransform*float4(reach,0.0,0.0)).xyz;\n"
            "_geometry.normal=float3(0.0,0.0,1.0);_geometry.color.a=1.0;\n",
        SCNShaderModifierEntryPointFragment:@"#pragma body\n_output.color=float4(_surface.diffuse.rgb*exp(-length(_surface.position)*0.008),0.0);\n"};
    return m;
}
struct Glow {
    std::vector<SCNVector3> at,reach;std::vector<CGPoint> uv;std::vector<float> tint;std::vector<unsigned> tri;double wide=0;
    void corners(int color,double strength,double far=0){
        unsigned k=unsigned(uv.size());F3 c=linear(color,strength);
        for(int i=0;i<4;i++){uv.push_back(CGPointMake(i==1||i==2,i>1));tint.insert(tint.end(),{c.x,c.y,c.z,float(far/8)});}
        tri.insert(tri.end(),{k,k+1,k+2,k,k+2,k+3});
    }
    // Light lying on a surface that spans r and u, half a width each. It faces r x u.
    void lay(V c,V r,V u,int color,double strength){
        for(int i=0;i<4;i++){at.push_back(xyz(c+r*(i==1||i==2?1:-1)+u*(i>1?1:-1)));reach.push_back(SCNVector3Make(0,0,1));}
        corners(color,strength);
    }
    void floor(V c,double w,double d,int color,double strength){lay(c,{w/2,0,0},{0,0,-d/2},color,strength);}
    // Soft flare round a lamp. It turns to the lens in the vertex shader.
    void halo(V c,double size,int color,double strength=.5){
        for(int i=0;i<4;i++){at.push_back(xyz(c));reach.push_back(SCNVector3Make(i==1||i==2?M_SQRT1_2:-M_SQRT1_2,i>1?M_SQRT1_2:-M_SQRT1_2,0));}
        corners(color,strength,size*M_SQRT1_2);wide=std::max(wide,size*.71);
    }
    SCNNode *hang(SCNNode *to)const{
        if(at.empty())return nil;
        auto paint=[SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:tint.data() length:tint.size()*4] semantic:SCNGeometrySourceSemanticColor vectorCount:at.size() floatComponents:YES componentsPerVector:4 bytesPerComponent:4 dataOffset:0 dataStride:16];
        auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
        auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:at.data() count:at.size()],[SCNGeometrySource geometrySourceWithNormals:reach.data() count:at.size()],
            [SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()],paint] elements:@[el]];
        g.firstMaterial=glowPaint();auto n=[SCNNode nodeWithGeometry:g];n.castsShadow=NO;
        // Flares reach past their own points.
        SCNVector3 lo,hi;[g getBoundingBoxMin:&lo max:&hi];
        lo=SCNVector3Make(lo.x-wide,lo.y-wide,lo.z-wide);hi=SCNVector3Make(hi.x+wide,hi.y+wide,hi.z+wide);[n setBoundingBoxMin:&lo max:&hi];
        [to addChildNode:n];return n;
    }
};
// Bulbs share a paint the same way, and so does the ironwork. Unlit, so only the outline of the rounded box counts.
static SCNNode *bulb(SCNNode *to,V p,V s,int tint){
    static SCNMaterial *m=nil;if(!m){m=[SCNMaterial material];m.lightingModelName=SCNLightingModelConstant;m.diffuse.contents=NSColor.whiteColor;m.doubleSided=YES;}
    const double half[]={s.x/2,s.y/2,s.z/2},round=std::min({s.x,s.y,s.z})*.3;
    std::vector<SCNVector3> at;std::vector<unsigned> tri;
    // Three points at every corner, one on each face that meets there.
    for(int k=0;k<8;k++)for(int face=0;face<3;face++){double q[3];for(int i=0;i<3;i++)q[i]=(k>>i&1?1:-1)*(half[i]-(i==face?0:round));at.push_back(SCNVector3Make(q[0],q[1],q[2]));}
    auto quad=[&](unsigned a,unsigned b,unsigned c,unsigned d){tri.insert(tri.end(),{a,b,c,a,c,d});};
    for(int face=0;face<3;face++){
        unsigned u=1u<<(face+1)%3,v=1u<<(face+2)%3,w=1u<<face;
        for(unsigned side:{0u,w})quad(3*side+face,3*(side|u)+face,3*(side|u|v)+face,3*(side|v)+face);
        for(unsigned k:{0u,u,v,u|v}){unsigned n1=(face+1)%3,n2=(face+2)%3;quad(3*k+n1,3*(k|w)+n1,3*(k|w)+n2,3*k+n2);}
    }
    for(unsigned k=0;k<8;k++)tri.insert(tri.end(),{3*k,3*k+1,3*k+2});
    F3 c=linear(tint);std::vector<float> rgba;for(size_t i=0;i<at.size();i++)rgba.insert(rgba.end(),{c.x,c.y,c.z,1.f});
    auto paint=[SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:rgba.data() length:rgba.size()*4] semantic:SCNGeometrySourceSemanticColor vectorCount:at.size() floatComponents:YES componentsPerVector:4 bytesPerComponent:4 dataOffset:0 dataStride:16];
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:at.data() count:at.size()],paint] elements:@[el]];
    g.firstMaterial=m;auto n=[SCNNode nodeWithGeometry:g];n.position=xyz(p);n.castsShadow=NO;[to addChildNode:n];return n;
}
static SCNNode *iron(SCNNode *n){
    static SCNMaterial *m=nil;if(!m){m=[SCNMaterial material];m.lightingModelName=SCNLightingModelBlinn;m.diffuse.contents=rgb(0x2a2e32);}
    n.geometry.firstMaterial=m;return n;
}
// Fixed light is collected in 48 m cells and each cell is merged.
struct Wiring {
    typedef std::pair<int,int> Cell;
    SCNNode *lit;std::map<Cell,SCNNode*> cells;std::map<Cell,Glow> glows;int seed;
    Wiring(SCNNode *n,int s):lit(n),seed(s){}
    static Cell cell(V p){return {int(std::floor(p.x/48)),int(std::floor(p.z/48))};}
    SCNNode *at(V p){auto &n=cells[cell(p)];if(!n)n=node(lit,nil,{},0);return n;}
    Glow &glow(V p){return glows[cell(p)];}
    void window(V p,double w,double h,double yaw){litWindow(at(p),p,w,h,yaw,seed++);}
    void lamp(V p,V s,int tint){bulb(at(p),p,s,tint);}
    void spill(V p,double w,double d,int tint,double strength){glow(p).floor(p,w,d,tint,strength);}
    void halo(V p,double size,int tint,double strength=.5){glow(p).halo(p,size,tint,strength);}
    void bar(V a,V b,double r){iron(pipe3(at(a),a,b,r,0));}
    void post(V foot,double tall){bar(foot,foot+V{0,tall,0},.055);}
    // A crew work light: a mast with a bank of four, facing `toward`.
    void mast(V foot,double tall,V toward,int tint=0xf3f6ff){
        post(foot,tall);V top=foot+V{0,tall,0},f=unit(V{toward.x-foot.x,0,toward.z-foot.z}),r={-f.z,0,f.x};double yaw=std::atan2(f.x,f.z);
        iron(box(at(foot),top,{1.5,.07,.07},0)).eulerAngles=xyz({0,yaw,0});
        for(int k=0;k<4;k++){V c=top+r*((k-1.5)*.36)+V{0,k%2?.17:-.17,0};
            iron(box(at(foot),c-f*.07,{.31,.27,.14},0)).eulerAngles=xyz({0,yaw,0});
            auto face=bulb(at(foot),c+f*.02,{.26,.22,.05},tint);face.eulerAngles=xyz({0,yaw,0});}
        halo(top+f*.2,3.4,tint,.46);
    }
    void finish(){for(auto &c:cells){auto n=fused(c.second);n.castsShadow=NO;[lit addChildNode:n];[c.second removeFromParentNode];}
        for(auto &g:glows)g.second.hang(lit);}
};
// Head and tail lamps on anything with wheels, from its own outline. nose: which way it drives in its own space.
static void fitLamps(Headset &h){
    for(SCNNode *old in [h.mount.childNodes copy])[old removeFromParentNode];
    bool along=std::abs(h.nose.x)>.5;V size=along?V{.05,.10,.17}:V{.17,.10,.05};Glow g;
    for(int k=0;k<4;k++)if(!(h.broken>>k&1)){
        V p=h.at[k],out=h.nose*(k<2?1:-1);
        if(k<2&&h.lens)oval(h.mount,p,{along?.018:h.lens,h.lens,along?h.lens:.018},0).geometry.firstMaterial=shining(0xfff3d4);
        else bulb(h.mount,p-out*.005,size,k<2?0xfff3d4:0xff2418);
        g.halo(p+out*.06,k<2?.95:.6,k<2?0xffe9bd:0xff2a1c,k<2?.55:.42);
    }
    g.hang(h.mount);
}
static void vehicleLamps(Rig &r,SCNNode *car,V nose,double reach){
    SCNVector3 a,b;[car getBoundingBoxMin:&a max:&b];
    Headset h;h.car=car;h.nose=nose;h.reach=reach;h.lo={a.x,a.y,a.z};h.hi={b.x,b.y,b.z};const V lo=h.lo,hi=h.hi;
    bool along=std::abs(nose.x)>.5;h.wide=along?hi.z-lo.z:hi.x-lo.x;h.mid=along?(hi.z+lo.z)/2:(hi.x+lo.x)/2;
    h.front=along?(nose.x>0?hi.x:-lo.x):(nose.z>0?hi.z:-lo.z);h.back=along?(nose.x>0?-lo.x:hi.x):(nose.z>0?-lo.z:hi.z);
    h.high=lo.y+std::min(.70,(hi.y-lo.y)*.42);
    // The outline takes in mirrors and the soft shadow underneath, so feel for the panels themselves.
    auto feel=[&](V from,V to)->V{
        for(SCNHitTestResult *hit in [car hitTestWithSegmentFromPoint:xyz(from) toPoint:xyz(to) options:@{SCNHitTestIgnoreHiddenNodesKey:@NO,SCNHitTestBackFaceCullingKey:@NO,SCNHitTestOptionSearchMode:@(SCNHitTestSearchModeClosest)}]){
            auto q=[car convertPosition:hit.worldCoordinates fromNode:nil];return {q.x,q.y,q.z};}
        return to;
    };
    for(int k=0;k<4;k++){
        double end=k<2?h.front:-h.back,in=k<2?-1:1,s=k&1?1:-1,y=k<2?h.high-.05:h.high,out=k<2?.72:.86;   // tail lamps sit at the corners
        V flank=feel(h.place(end+in*.45,h.mid+s*(h.wide/2+.5),y),h.place(end+in*.45,h.mid,y));double half=std::abs((along?flank.z:flank.x)-h.mid);
        if(half<.3)half=h.wide*.45;
        h.seat[k]=h.at[k]=feel(h.place(end-in*.5,h.mid+s*half*out,y),h.place(end+in*.6,h.mid+s*half*out,y));
    }
    h.mount=node(car,nil,{},0);h.mount.hidden=YES;[r.carried addObject:h.mount];fitLamps(h);r.headsets.push_back(h);
}
// Lamps go in with the panel that holds them, by the same fall-off as crumple(). One pushed in more than a hand's breadth
// is broken: it goes out, and its beam with it.
static void smashLamps(SCNNode *car,const Chassis::Dent *dents,int count){
    for(auto &r:rigs)for(auto &h:r.headsets)if(h.car==car){
        h.broken=0;bool along=std::abs(h.nose.x)>.5;
        for(int k=0;k<4;k++){
            V &p=h.at[k]=h.seat[k];double pushed=0;
            for(int i=0;i<count;i++){
                V d=dents[i].at,q=along?V{d.x*h.nose.x,d.y,d.z*h.nose.x}:V{-d.z*h.nose.z,d.y,d.x*h.nose.z};
                q={std::clamp(q.x,h.lo.x,h.hi.x),std::clamp(q.y,h.lo.y,h.hi.y),std::clamp(q.z,h.lo.z,h.hi.z)};
                double u=(p-q).len()/.62;if(u>=1)continue;
                double in=(1-u*u)*(1-u*u)*dents[i].deep*1.9;V core=along?V{inward(p.x,h.lo.x,h.hi.x),h.core,0}:V{0,h.core,inward(p.z,h.lo.z,h.hi.z)};
                p=p+unit(core-p)*in;pushed+=in;
            }
            if(pushed>.10)h.broken|=1u<<k;
        }
        fitLamps(h);
    }
}

// A crew lamp trained on one thing from `toward`, worked out in its own paint: no light, no shadow pass. By day it adds nothing.
// gloss: how much of the lamp itself shows in the lacquer.
// from: only counts this many metres from the lens and grows from there, for people the lamps already reach up close.
static void trained(Rig &r,SCNMaterial *m,V toward,int tint,double strength,double from=0,double gloss=0){
    for(auto &f:r.floods)if(f.paint==m)return;
    auto mods=[NSMutableDictionary dictionaryWithDictionary:m.shaderModifiers?:@{}];V d=unit(toward);F3 c=linear(tint);
    NSString *was=mods[SCNShaderModifierEntryPointSurface]?:@"",*given=@"";
    auto cut=[was rangeOfString:@"#pragma body\n"];
    if(cut.length){given=[[was substringToIndex:cut.location] stringByReplacingOccurrencesOfString:@"#pragma arguments\n" withString:@""];was=[was substringFromIndex:NSMaxRange(cut)];}
    mods[SCNShaderModifierEntryPointSurface]=[NSString stringWithFormat:@"#pragma arguments\nfloat flood;\n%@#pragma body\n%@"
        "float facing=dot(_surface.normal,normalize((scn_frame.viewTransform*float4(%.4f,%.4f,%.4f,0.0)).xyz));\n"
        "_surface.emission.rgb+=_surface.diffuse.rgb*float3(%.4f,%.4f,%.4f)*(flood*smoothstep(-0.15,1.0,facing)*smoothstep(%.3f,%.3f,-_surface.position.z)*%s);\n"
        "float3 half0=normalize(normalize((scn_frame.viewTransform*float4(%.4f,%.4f,%.4f,0.0)).xyz)-normalize(_surface.position));\n"
        "_surface.emission.rgb+=float3(%.4f,%.4f,%.4f)*(flood*%.3f*pow(max(dot(_surface.normal,half0),0.0),30.0));\n",given,was,d.x,d.y,d.z,c.x,c.y,c.z,from-.01,from*2.2,from>0?"clamp(-_surface.position.z/30.0,1.0,2.4)":"1.0",d.x,d.y,d.z,c.x,c.y,c.z,gloss];
    m.shaderModifiers=mods;[m setValue:@0.f forKey:@"flood"];r.floods.push_back({m,strength});
}
// ---- Set by set ----
static SCNNode *beams;   // the golf cart's headlamps on the grass
static void wireCheckout(Rig &r){
    Wiring w(r.lit,2000);
    for(double s:{-1.,1.})for(int i=0;i<8;i++){double z=6-10*i;
        w.lamp({s*7.655,.48,z},{.045,.09,.205},0xffb765);w.spill({s*6.7,.0125,z},3.0,5.4,0xff9d45,.50);}
    // Hazard lamps along the stop. This is the line that matters.
    for(int i=-7;i<=7;i+=2){w.lamp({i*1.,.46,-25.8},{.11,.09,.11},0xff3320);if(i%4==1||i%4==-3)w.halo({i*1.,.50,-25.72},.8,0xff3a22,.5);}
    w.spill({0,.0128,-25.0},18,3.0,0xff3a20,.42);
    // The crew's light stands are on the neighbour's side. The other side belongs to the camera.
    for(double z:{-12.,-30.,-47.}){w.mast({8.5,0,z},5.4,{0,0,z});w.spill({3.2,.0122,z},13,15,0xdfe8ff,.20);}
    auto loft=[&](double side,double z,double top,double distance){
        for(int i=0;i<10;i++)for(int j=0;j<6;j++)for(int face=0;face<3;face++){
            double y=top-2.3-i*3.45,o=-6.35+2.54*j;
            V p=face?V{side*distance+o,y,z+(face==1?8.146:-8.146)}:V{side*distance-side*7.646,y,z+o};
            w.window(p,1.7,2.09,face?(face==1?0:M_PI):-side*M_PI_2);
        }
    };
    loft(1,9,6,31);loft(1,-38,8,36);loft(-1,-13,3,31);
    for(int i=0;i<12;i++)for(int floor=0;floor<3;floor++)w.window({-8.093,-3.55-floor*3.4,-29-35.6+i*5.9+2.95},4.2,2.1,-M_PI_2);
    w.finish();
}
static void wireDescent(Rig &r){
    Wiring w(r.lit,3000);
    for(double d:{4.,34.,72.,112.})for(double s:{-1.,1.}){
        double x=s*7.9,z=-d-(s>0?7:0);V foot={x,Canyon::ground(x,z)-.1,z};
        w.mast(foot,4.6,{0,0,z+5},0xfff2dc);   // turned uphill, so they also mark the way down
    }
    // Yellow is the way through, red is rock.
    for(int gate=0;gate<3;gate++)for(int side=0;side<2;side++){
        double x=Canyon::lane(gate)+(side?2.1:-2.1),z=-Canyon::splits[gate];V p={x,Canyon::ground(x,z)+3.06,z};
        w.lamp(p,{.17,.17,.17},0xffd34a);w.halo(p,1.5,0xffc23a,.55);
            }
    for(int k=0;k<=16;k++){double u=k/16.,x=-6+12*u,sag=.55*4*u*(1-u);V p={x,Canyon::ground(6,-Canyon::finish)+4.95-sag,-Canyon::finish};
        w.lamp(p,{.10,.12,.10},k%2?0xfff0c8:0xffb84d);if(k%4==0)w.halo(p,1.0,0xffdf9a,.4);}
    // The masts face uphill, so they catch the side of every rock a performer is about to meet.
    SCNMaterial *caught=[obstacles[0].geometry.firstMaterial copy];trained(r,caught,{0,.55,1},0xfff2dc,.75);
    for(int i=0;i<19;i++){
        auto rock=obstacles[i];rock.geometry.firstMaterial=caught;SCNVector3 lo,hi;[rock getBoundingBoxMin:&lo max:&hi];double k=1/rocks[i].r;
        auto n=node(rock,nil,{(lo.x+hi.x)/2,hi.y,(lo.z+hi.z)/2},0);n.scale=xyz({k,k,k});n.hidden=YES;[r.carried addObject:n];
        iron(pipe3(n,{0,-.35,0},{0,.36,0},.018,0));bulb(n,{0,.42,0},{.10,.17,.10},0xff4a26);Glow g;g.halo({0,.42,0},1.1,0xff4222,.55);g.hang(n);
    }
    w.finish();
}
// Houses, flats and street lamps are found where the set builder put them.
static void wireHomes(Wiring &w,SCNNode *set){
    auto wires=&w;
    [set enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){
        if(!n.name)return;
        bool house=[n.name isEqualToString:@"bungalow"],flats=[n.name isEqualToString:@"walkup"],lamp=[n.name isEqualToString:@"streetlamp"];
        if(!house&&!flats&&!lamp)return;
        auto world=n.simdWorldTransform;double yaw=std::atan2(world.columns[2].x,world.columns[2].z);
        auto at=[&](V p){auto q=simd_mul(world,simd_make_float4(point(p),1));return V{q.x,q.y,q.z};};
        if(house){
            for(double x:{-3.81,-1.85,1.85,3.81})wires->window(at({x,1.65,3.662}),1.41,1.35,yaw);
            wires->lamp(at({0,2.62,3.9}),{.15,.12,.15},0xffe0a0);wires->spill(at({0,.235,4.5}),3.4,3.0,0xffa850,.42);
        }else if(flats){
            for(double y:{1.55,4.75})for(double x:{-4.2,4.2})wires->window(at({x,y,4.127}),1.3,1.35,yaw);
            for(double y:{2.55,5.62})for(double x:{-1.4,1.4})wires->lamp(at({x+.75,y,4.12}),{.14,.18,.10},0xffd896);
            wires->spill(at({0,.06,5.6}),10,3.4,0xffa850,.34);
        }else{
            V p=at({0,-.09,0});wires->lamp(p,{.62,.04,.24},0xffe3ac);wires->spill({p.x,.120,p.z},12.5,14,0xff9d45,.46);wires->spill({p.x,.123,p.z},5.6,6.2,0xffc884,.30);
        }
    }];
}
static void wireDelivery(Rig &r){
    Wiring w(r.lit,4000);wireHomes(w,valley.rootNode);
    constexpr int warm=0xffcf85;
    for(double x=-14.4;x<=14.5;x+=1.6)w.lamp({x,1.09,-9.3},{.08,.10,.08},warm);
    for(double z:{-33.8,-45.4})for(double x=-14;x<=14.1;x+=2)w.lamp({x,1.70,z},{.09,.11,.09},warm);
    w.spill({0,.05,2},17,17,0xffc27a,.26);w.mast({-13.6,0,-3},4.6,{0,0,-10},0xfff0d8);w.mast({13.6,0,-3},4.6,{0,0,-10},0xfff0d8);
    // The addresses on the docket each carry their own colour of light.
    V m=Yard::mat;double q=Yard::matHalf+.12;
    for(double a:{-1.,1.})for(double b:{-1.,1.}){V p={m.x+a*q,m.y+.10,m.z+b*q};w.lamp(p,{.12,.08,.12},0x59b8ff);w.halo(p,.8,0x4aa8ff,.5);}
    w.spill({m.x,.05,m.z},9,9,0x3f8fe0,.55);
    w.mast({-6.6,0,-33.3},5.0,{-.5,0,-27});w.spill({-.5,.06,-28.6},11,10,0xe9f0ff,.30);w.halo({-.5,3.75,-32.5},1.1,0xfff2d2,.5);w.lamp({-.5,3.74,-32.5},{.5,.07,.1},0xfff6e0);
    w.lamp({9.5,3.44,-27.7},{.09,.05,6.2},0xffb0dc);w.spill({9.5,.80,-27.7},6.6,7.4,0xf06ab4,.60);w.spill({9.5,.06,-27.7},11,12,0xe066a8,.50);
    // Lamps under the water: the tiles glow through it and wash over the coping.
    if(auto lido=[valley.rootNode childNodeWithName:@"lido" recursively:YES])for(int k:{0,2}){
        auto m=lido.geometry.materials[k];m.emission.contents=m.diffuse.contents;m.emission.contentsTransform=m.diffuse.contentsTransform;
        m.emission.wrapS=m.diffuse.wrapS;m.emission.wrapT=m.diffuse.wrapT;m.emission.intensity=0;r.dimmers.push_back({m.emission,0,.80});
    }
    V c=Yard::pool;w.spill({c.x,.075,c.z},Yard::poolA*2.9,Yard::poolB*3.1,0x2f9fc4,.30);
    // The yard keeps a lamp on the red one, in case somebody wants to buy it.
    w.mast({-13.4,0,-48.4},4.4,{-6.6,0,-55.6},0xfff0d8);w.spill({-6.4,.06,-54.6},13,9,0xffe2b8,.30);
    for(SCNNode *n in redWreck.childNodes)if(n.geometry&&![n.name hasSuffix:@"Glass"]&&![n.name isEqualToString:@"wheel"]&&n.name)trained(r,n.geometry.firstMaterial,{-6.8,5,7.2},0xfff0d8,1.75,0,.30);
    w.lamp({9.755,.95,-40},{.02,1.6,.74},0xffc879);w.spill({8.6,.06,-40},3.4,4.0,0xffa850,.36);
    w.spill({8,.06,-46.9},12.5,5.2,0xeaf3ff,.40);for(double x:{4.6,8.,11.4}){w.lamp({x,5.16,-47.72},{.5,.07,.16},0xfff2d6);w.halo({x,5.05,-47.6},1.4,0xffdca0,.4);}
    for(double x:{-52.,-34.,-17.,17.,34.,52.}){
        w.post({x,0,-59.4},5.7);w.lamp({x,5.62,-60.7},{.24,.05,.62},0xffe0a6);w.bar({x,5.7,-59.4},{x,5.72,-60.9},.045);
        w.halo({x,5.55,-60.7},1.7,0xffb866,.45);w.spill({x,.065,-63.4},15,10.5,0xff9d45,.42);
    }
    for(double s:{-1.,1.})w.mast({s*13.8,0,-91.4},5.2,{0,0,-80});w.spill({-5,.09,-81.5},17,15,0xe3ebff,.24);
    for(int i=0;i<Yard::vehicleCount;i++){
        vehicleLamps(r,vehicles[i],{1,0,0},10);r.things.push_back(vehicles[i]);
        // Only the cab of a flatbed gives, so its lamps go in by the outline of the cab and not of the whole truck.
        if(Yard().traffic[i].kind){auto &h=r.headsets.back();SCNVector3 a,b;[geometry(@"Cab") getBoundingBoxMin:&a max:&b];h.lo={cabAt-b.z,a.y,a.x};h.hi={cabAt-a.z,b.y,b.x};h.core=cabCore;
            for(int k=0;k<2;k++)h.seat[k]=h.at[k]={cabAt+.845,.765,k?.691:-.691};h.lens=.105;fitLamps(h);}   // in the glasses the cab was built with
    }
    for(auto n:looseNodes)r.things.push_back(n);r.people.push_back(hero);for(auto n:locals)r.people.push_back(n);
    w.finish();
}
static void wireAvenue(Rig &r){
    Wiring w(r.lit,5000);
    wireHomes(w,avenue.rootNode);
    for(auto &f:shopfronts){
        double yaw=std::atan2(f.at.columns[2].x,f.at.columns[2].z);
        auto at=[&](V p){auto q=simd_mul(f.at,simd_make_float4(point(p),1));return V{q.x,q.y,q.z};};
        for(int floor=0;floor*3.2<f.top-2;floor++)for(int i=0;i<6;i++)if(floor||i!=3)w.window(at({-f.side*.101,1.5+floor*3.2,-6.5+i*2.6}),1.8,1.9,yaw-f.side*M_PI_2);
        // Somebody left the shop light on.
        auto door=[SCNNode nodeWithGeometry:[SCNPlane planeWithWidth:1.58 height:1.94]];door.geometry.firstMaterial=evening(0);
        V p=at({-f.side*.279,1.43,1.3});door.position=xyz(p);door.eulerAngles=xyz({0,yaw-f.side*M_PI_2,0});[w.at(p) addChildNode:door];
        w.spill(at({-f.side*2.3,.122,1.3}),4.4,8.6,0xffc070,.42);
        for(double z:{-2.6,0.,2.6})w.lamp(at({-f.side*1.22,3.50,z}),{.10,.06,.42},0xfff0cc);
    }
    for(double start:Route::ramps){
        Route at(start);for(double s:{-1.,1.})for(int j=0;j<=4;j++){double u=j*.25;
            w.lamp(at.p+at.world({1.65+s*1.09,Route::rampRun*Route::rampSlope*u+.06,-Route::rampRun*u}),{.08,.08,.08},0x62ff8e);}
    }
    for(int i=0;i<hurdleCount;i++){
        auto n=node(gates[i],nil,{},0);n.hidden=YES;[r.carried addObject:n];
        Glow g;for(double s:{-1.,1.}){bulb(n,{s*1.66,.60,0},{.16,.16,.16},0xffb01c);g.halo({s*1.66,.62,0},1.15,0xffa012,.6);}
        g.floor({0,.03,1.3},5.2,3.2,0xff8a1c,.44);g.hang(n);
    }
    // Parked cars are dark. The pickup carries the camera crew's lamp, so its beam points up the road.
    for(int i=0;i<trafficCount;i++)if(traffic[i].speed>0)vehicleLamps(r,cars[i],{0,0,-1},10);
    vehicleLamps(r,tug,{0,0,-1},13);
    for(auto n:cars)r.things.push_back(n);for(auto n:gates)r.things.push_back(n);r.things.push_back(tug);r.things.push_back(boardNode);
    for(int i=0;i<Kerb::count;i++)for(auto n:{kerbProps[i],kerbPosts[i]})if(n)r.things.push_back(n);
    r.people.push_back(skater);for(int i=0;i<Kerb::crowd;i++)for(auto n:{folk[i],folkGear[i]})if(n)r.people.push_back(n);
    w.finish();
}
static void wireDerby(Rig &r){
    Wiring w(r.lit,6000);
    for(double x:{-1.,1.})for(double z:{-1.,1.}){w.mast({x*15.25,-.4,z*15.25},6.4,{0,0,0});w.spill({x*8.2,.018,z*8.2},16,16,0xdfe8ff,.24);}
    // A lit rim: past it there is no roof.
    for(double s:{-1.,1.}){
        w.lamp({0,.045,s*14.52},{29.1,.03,.07},0xff5a2a);w.lamp({s*14.52,.045,0},{.07,.03,29.1},0xff5a2a);
        w.spill({0,.021,s*14.2},30,2.0,0xff4a20,.40);w.spill({s*14.2,.021,0},2.0,30,0xff4a20,.40);
    }
    for(int j=0;j<4;j++)for(int k=-1;k<=1;k++){
        double top=5+((j+2)*(k+4)*7)%16,a=j*M_PI_2;
        for(int m=0;m<7;m++)for(int col=-3;col<=3;col++){
            V p={17.*k+col*2.1,top-1-3.33*(m+.5),46.+2*k-4.115};
            w.window({p.x*cos(a)+p.z*sin(a),p.y,-p.x*sin(a)+p.z*cos(a)},1.36,2.4,a+M_PI);
        }
    }
    // Headlamps need a roof to land on: past the kerb, and from a car on its way down, there is nothing for them to light.
    SCNMaterial *roofed=[glowPaint() copy];auto mods=[NSMutableDictionary dictionaryWithDictionary:roofed.shaderModifiers];
    mods[SCNShaderModifierEntryPointFragment]=[mods[SCNShaderModifierEntryPointFragment] stringByAppendingString:
        @"float3 lies=(scn_frame.inverseViewTransform*float4(_surface.position,1.0)).xyz;\n"
        "_output.color*=step(max(abs(lies.x),abs(lies.z)),15.0)*(1.0-smoothstep(0.12,0.5,abs(lies.y)));\n"];roofed.shaderModifiers=mods;
    for(auto car:dodgems){
        auto n=node(car,nil,{},0);n.hidden=YES;[r.carried addObject:n];Glow g,floor;
        for(double s:{-1.,1.}){
            V eye=Dodgem::skin(s*.44,.36),tail=Dodgem::skin(M_PI,.10)+V{s*.20,0,.045};
            auto lens=oval(n,eye,{.129,.075,.064},0);lens.geometry.firstMaterial=shining(0xfff3d4);lens.eulerAngles=xyz({0,-s*.44,0});
            bulb(n,tail,{.14,.066,.03},0xff2a1c);g.halo(eye+V{s*.05,.02,-.12},.7,0xffe9bd,.5);
            floor.floor({s*.42,.032,-3.7},2.2,5.4,0xffedc4,.46);
        }
        g.hang(n);floor.hang(n).geometry.firstMaterial=roofed;
    }
    w.finish();
}
static void wireCourse(Rig &r){
    Wiring w(r.lit,7000);
    auto turf=[&](V p,double size,int tint,double strength){
        p=Links::surfaceAt(p);V up=Golf::normal(p);auto q=simd_mul(simd_quaternion(F3{0,1,0},point(up)),simd_quaternion(float(-M_PI_2),F3{1,0,0}));
        auto span=[&](F3 d){F3 v=simd_act(q,d*float(size/2));return V{v.x,v.y,v.z};};
        w.glow(p).lay(p+up*.06,span(F3{1,0,0}),span(F3{0,1,0}),tint,strength);
    };
    for(int i=0;i<Golf::pinCount;i++){
        auto n=node(Links::pins[i],nil,{},0);n.hidden=YES;[r.carried addObject:n];
        bulb(n,{0,3.12,0},{.15,.15,.15},0xffd873);Glow g;g.halo({0,3.12,0},1.5,0xffc24a,.55);g.hang(n);
        bulb(n,{0,1.5,0},{.075,2.2,.075},0xffe6ae);
        turf(Golf::holes[i],8.4,0xffc878,.40);
    }
    for(auto board:Links::boards){
        auto n=node(board,nil,{},0);n.hidden=YES;[r.carried addObject:n];
        Glow g;for(double s:{-1.,1.})g.lay({0,1.45,s*.085},{s*1.45,0,0},{0,.85,0},0xffdca8,.42);g.hang(n);
        for(double x:{-.7,.7})bulb(n,{x,2.11,.16},{.22,.06,.14},0xfff0cc);
    }
    // The ground staff work the night shift in head torches, so a target on foot can be picked out from the far side of the green.
    for(int i=0;i<Golf::crowd;i++)if(auto hat=Golf::posts[i].staff?Links::caps[i]:nil){
        auto n=node(hat,nil,{},0);n.hidden=YES;[r.carried addObject:n];
        bulb(n,{.004,.735,.158},{.075,.05,.04},0xf2fbff);Glow g;g.halo({.004,.735,.20},1.15,0xcfeaff,.62);g.hang(n);
        for(double x:{-.105,.105})bulb(n,{x,.72,.03},{.018,.022,.12},0xffc23a);
        // Past the reach of the cart's lamp the masts have to pick them out. They stand round the edge, so light comes from all sides.
        trained(r,Links::keeperCloth[i],{0,1,.35},0xf0f6ff,2.4,16);
    }
    for(auto at:Golf::statues)turf(at,9,0xffb0a0,.34);
    static constexpr int washes[Golf::setCount]={0xffc27a,0x63c8e8,0xffd08a,0xff6a2a,0xff8ad0,0xffc27a,0xff8ad0,0xffd08a,0xffd796,0xffd796};
    for(int k=0;k<Golf::setCount;k++)turf(Golf::setBase(k),k<Golf::paidSets?13:5,washes[k],.40);
    // Flush studs: down both banks of the creek and along the path. Nothing here can be driven into.
    for(double x=-64;x<=64;x+=4)for(double s:{-1.,1.}){V p=Links::surfaceAt({x,0,Golf::creek(x)+s*5.4});V b=Golf::bridgeLocal(p);if(std::abs(b.x)<2.2&&std::abs(b.z)<Golf::bridgeLong+2.6)continue;w.lamp(p+V{0,.03,0},{.17,.05,.17},0x53d6ff);turf(p,1.7,0x38b4e4,.42);}
    for(double z=-62;z<=62;z+=6){double x=16*sin(z*.081)+12;for(double s:{-1.,1.}){V p=Links::surfaceAt({x+s*2.0,0,z});if(std::abs(p.z-Golf::creek(p.x))<6)continue;
        w.lamp(p+V{0,.03,0},{.15,.05,.15},0xffd796);turf(p,1.9,0xffb45c,.36);}}
    // The bridge is edged with the same studs; the ship keeps a lantern at the stern, one at the bow and a light in the cabin.
    for(int s:{-1,1})for(int k=-2;k<=2;k++){V p=Golf::bridgeWorld({s*(Golf::bridgeWide-.10),Golf::bridgeTop+.02,k*2.3});w.lamp(p,{.12,.04,.12},0xffd796);w.glow(p).lay(p+V{0,.03,0},V{.8,0,0},V{0,0,-.8},0xffb45c,.40);}
    for(V p:{Links::aboard(.93,5.42,.9),Links::aboard(-.95,4.3,.35)}){w.lamp(p,{.20,.30,.20},0xffc860);w.glow(p).halo(p,2.6,0xffb040,.60);}
    for(int k=0;k<3;k++){V p=Links::aboard(.64+k*.12,3.3,Golf::shipBeam*.95);w.glow(p).halo(p+V{0,0,.12},1.3,0xffb040,.42);}
    for(int i=0;i<2;i++){auto &k=Golf::rocks[i];turf({k.x,0,k.z},7,0xbcd0ff,.30);}
    for(int i=0;i<8;i++){double a=i*M_PI_4+.39;V p={64*cos(a),0,64*sin(a)};p=Links::surfaceAt(p);w.mast(p,9.5,{0,0,0});}
    auto n=node(Links::car,nil,{},0);n.hidden=YES;[r.carried addObject:n];Glow g;
    for(double s:{-1.,1.}){V eye={s*.42,.77,-1.225};auto lens=oval(n,eye,{.088,.063,.037},0);lens.geometry.firstMaterial=shining(0xfff3d4);lens.eulerAngles=xyz({.25,0,0});
        g.halo(eye+V{0,0,-.08},.8,0xffe9bd,.5);
        bulb(n,{s*.40,.55,1.30},{.13,.07,.04},0xff2a1c);}
    g.hang(n);w.finish();
    beams=node(Links::scene.rootNode,nil,{},0);beams.hidden=YES;[r.carried addObject:beams];
    r.dimmers.push_back({Buggy::canopy.diffuse,1,.62});r.dimmers.push_back({Buggy::liner.emission,1,.16});
}
// Where the cart's headlamps land. They follow the turf and fade as the nose leaves it: light does not hang in the air.
static void shineBeams(Rig &r){
    const Golf &g=Links::current();V fore=g.forward(),side=g.right();const double up=g.pos.y+g.lift-g.under(g.pos);
    beams.opacity=r.lit.opacity*(1-Game::ease(up/1.6))*Game::ease(((g.world({0,1,0})-g.world({})).y-.45)/.4);
    if(beams.opacity<=.001)return;
    constexpr int across=4,along=7;static std::vector<SCNVector3> at((across+1)*(along+1)*2);size_t k=0;
    for(double s:{-1.,1.})for(int j=0;j<=along;j++)for(int i=0;i<=across;i++){
        V p=g.pos+side*(s*.42+(double(i)/across-.5)*3.0)+fore*(1.5+8.2*j/along);at[k++]=xyz(V{p.x,Golf::bed({p.x,0,p.z})+.07,p.z});
    }
    static SCNGeometrySource *facing,*uv,*paint;static SCNGeometryElement *el;
    if(!el){
        std::vector<SCNVector3> n(at.size(),SCNVector3Make(0,0,1));std::vector<CGPoint> t;std::vector<float> tint;std::vector<unsigned> tri;F3 c=linear(0xffedc4,.46);
        for(int s=0;s<2;s++)for(int j=0;j<=along;j++)for(int i=0;i<=across;i++){
            t.push_back(CGPointMake(double(i)/across,double(j)/along));tint.insert(tint.end(),{c.x,c.y,c.z,0.f});
            if(i<across&&j<along){unsigned a=unsigned(s*(along+1)+j)*(across+1)+i,b=a+across+1;tri.insert(tri.end(),{a,a+1,b+1,a,b+1,b});}
        }
        facing=[SCNGeometrySource geometrySourceWithNormals:n.data() count:n.size()];uv=[SCNGeometrySource geometrySourceWithTextureCoordinates:t.data() count:t.size()];
        paint=[SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:tint.data() length:tint.size()*4] semantic:SCNGeometrySourceSemanticColor vectorCount:at.size() floatComponents:YES componentsPerVector:4 bytesPerComponent:4 dataOffset:0 dataStride:16];
        el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    }
    auto geo=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:at.data() count:at.size()],facing,uv,paint] elements:@[el]];
    geo.firstMaterial=glowPaint();beams.geometry=geo;beams.castsShadow=NO;
}
static constexpr double thrownLevel=620;
// The drawn road under a beam: carriageway, pavement, and the plywood of a kicker.
static double roadway(Set s,V p){
    if(s==Delivery)return std::abs(p.z+65)<4.35?.022:.07;
    return std::max(Route::ramp(p),Route::roadOffset(p)>4.98?.12:0.);
}
// Headlamps of everything that drives, as one mesh. It is laid on the road every frame, so a car that dips its nose
// or rocks on its springs does not push its light under the tarmac or lift it into the air.
static constexpr int beamAcross=6,beamAlong=13;
static V beamPoint(const Headset &h,int side,double u,double v){
    auto m=h.car.simdWorldTransform;auto f4=simd_mul(m,simd_make_float4(point(h.nose),0));V fore=unit(V{f4.x,0,f4.z}),right={-fore.z,0,fore.x};
    V at={m.columns[3].x,m.columns[3].y,m.columns[3].z};
    return at+right*(h.mid+(side?1:-1)*.62+(u-.5)*3.1)+fore*(h.front+h.reach*(v-.03));
}
static void shineRoad(Rig &r,Set s){
    std::vector<SCNVector3> at;std::vector<CGPoint> uv;std::vector<float> tint;std::vector<unsigned> tri;F3 c=linear(0xffedc4,.50);
    for(auto &h:r.headsets){
        if(h.car.hidden||(h.broken&3)==3)continue;
        V spot={h.car.position.x,h.car.position.y,h.car.position.z};
        if((spot-subject).len()>110)continue;
        float strong=float(h.car.opacity*(1-Game::ease((spot.y-roadway(s,spot))/1.2)));if(strong<.01f)continue;
        for(int side=0;side<2;side++)if(!(h.broken>>side&1)){
            const unsigned first=unsigned(at.size());
            for(int j=0;j<=beamAlong;j++)for(int i=0;i<=beamAcross;i++){
                double u=double(i)/beamAcross,v=double(j)/beamAlong;V p=beamPoint(h,side,u,v);
                at.push_back(xyz(V{p.x,roadway(s,p)+.035,p.z}));uv.push_back(CGPointMake(u,v));tint.insert(tint.end(),{c.x*strong,c.y*strong,c.z*strong,0.f});
            }
            for(int j=0;j<beamAlong;j++)for(int i=0;i<beamAcross;i++){
                unsigned a=first+unsigned(j*(beamAcross+1)+i),b=a+beamAcross+1;double y[]={at[a].y,at[a+1].y,at[b].y,at[b+1].y};
                if(*std::max_element(y,y+4)-*std::min_element(y,y+4)>.3)continue;   // the open side of a kicker, nothing there to light
                tri.insert(tri.end(),{a,a+1,b+1,a,b+1,b});
            }
        }
    }
    if(tri.empty()){r.road.geometry=nil;return;}
    std::vector<SCNVector3> n(at.size(),SCNVector3Make(0,0,1));
    auto paint=[SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:tint.data() length:tint.size()*4] semantic:SCNGeometrySourceSemanticColor vectorCount:at.size() floatComponents:YES componentsPerVector:4 bytesPerComponent:4 dataOffset:0 dataStride:16];
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:at.data() count:at.size()],[SCNGeometrySource geometrySourceWithNormals:n.data() count:n.size()],
        [SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()],paint] elements:@[el]];
    g.firstMaterial=glowPaint();r.road.geometry=g;
}
// The painted pool only ever lies on the road. Whoever or whatever stands in the way is lit by a few real lamps without
// shadows, which see nothing but the people, cars, bins and barriers marked for them. The nearest working cars get them.
static constexpr int throws=3;
static void mark(SCNNode *root){[root enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){if(!(n.categoryBitMask&Head::beamBit))n.categoryBitMask|=Head::beamBit;}];}
static int marked=0;   // frames since the people were last gone over: heads, hats and stains are hung on them as they are drawn
static void throwLight(Rig &r,Set s){
    if(marked--<=0){marked=12;for(auto n:r.people)if(!n.hidden)mark(n);}
    struct Near {double far;const Headset *h;double strong;};static std::vector<Near> near;near.clear();
    for(auto &h:r.headsets){
        if(h.car.hidden||(h.broken&3)==3)continue;
        V spot={h.car.position.x,h.car.position.y,h.car.position.z};
        const double strong=h.car.opacity*(1-Game::ease((spot.y-roadway(s,spot))/1.2));if(strong<.01)continue;
        const double far=(beamPoint(h,0,.7,.5)-subject).len();if(far<60)near.push_back({far,&h,strong});
    }
    std::sort(near.begin(),near.end(),[](auto &a,auto &b){return a.far<b.far;});
    // One that is about to lose its lamp to a nearer car has already faded by then.
    const double edge=near.size()>throws?near[throws].far:60;
    for(int k=0;k<throws;k++){
        auto n=r.thrown[k];if(k>=int(near.size())){if(n.light.intensity)n.light.intensity=0;continue;}
        auto &h=*near[k].h;const bool left=!(h.broken&1),right=!(h.broken&2);
        const F3 lamp=point((left&&right?(h.at[0]+h.at[1])*.5:h.at[left?0:1])+h.nose*.06);
        auto m=h.car.simdWorldTransform;auto q=simd_mul(m,simd_make_float4(lamp,1)),f=simd_mul(m,simd_make_float4(point(h.nose),0));
        n.simdPosition=F3{q.x,q.y,q.z};[n lookAt:xyz(V{q.x+f.x,q.y+f.y-.05,q.z+f.z}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
        n.light.attenuationEndDistance=h.reach+9;
        n.light.intensity=thrownLevel*(left&&right?1:.5)*near[k].strong*Game::ease((edge-near[k].far)/6)*r.lit.opacity;
    }
}
static Rig &wired(Set s){
    auto &r=rig(s);auto scene=stageOf(s);if(r.scene==scene)return r;
    r=Rig{};r.scene=scene;auto stage=scene.rootNode;
    for(SCNNode *n in stage.childNodes)if(n.light){
        if(!r.key&&n.light.type==SCNLightTypeDirectional)r.key=n;
        if(!r.fill&&n.light.type==SCNLightTypeAmbient)r.fill=n;
    }
    assert(r.key&&r.fill);
    r.keyLevel=r.key.light.intensity;r.fillLevel=r.fill.light.intensity;r.keyTint=r.key.light.color;r.fillTint=r.fill.light.color;
    r.env=scene.lightingEnvironment.intensity;r.haze=scene.fogColor;r.from=scene.fogStartDistance;r.to=scene.fogEndDistance;
    r.carried=[NSMutableArray array];r.lit=node(stage,nil,{},0);r.lit.hidden=YES;
    r.road=node(stage,nil,{},0);r.road.castsShadow=NO;r.road.hidden=YES;[r.carried addObject:r.road];
    auto day=s==Course?Links::dome:s==Derby?arenaSky:s==Avenue?skyline:s==Checkout?sky:distant;
    r.day=day;r.order=day.renderingOrder;r.deep=day.geometry.firstMaterial.writesToDepthBuffer;
    auto ball=[SCNSphere sphereWithRadius:((SCNSphere*)day.geometry).radius-1.5];auto paint=ball.firstMaterial;
    paint.lightingModelName=SCNLightingModelConstant;paint.doubleSided=YES;paint.writesToDepthBuffer=NO;
    static NSImage *desert,*suburb;
    if(s==Descent&&!desert)desert=starry(surface(@"Desert"),true,0xb07a4c);
    if((s==Delivery||s==Course)&&!suburb)suburb=starry(suburbSky(),false,0xd89a5c);
    paint.diffuse.contents=s==Descent?desert:s==Delivery||s==Course?suburb:city();
    r.dome=node(day,nil,{},0);r.dome.geometry=ball;r.dome.castsShadow=NO;r.dome.renderingOrder=-99;r.dome.hidden=YES;
    r.lamp=node(stage,nil,{},0);auto l=r.lamp.light=[SCNLight light];l.type=SCNLightTypeSpot;l.intensity=0;
    l.shadowMapSize=r.key.light.shadowMapSize;l.shadowRadius=3;l.shadowSampleCount=r.key.light.shadowSampleCount;l.shadowColor=[NSColor colorWithWhite:0 alpha:.72];
    l.zNear=1;l.zFar=s==Delivery?46:70;l.attenuationStartDistance=s==Delivery?34:16;l.attenuationEndDistance=s==Delivery?100:58;l.attenuationFalloffExponent=1;r.lamp.hidden=YES;
    // Painted scenery does not know the sun has gone.
    auto dim=[&](SCNMaterialProperty *p,double night){for(auto &d:r.dimmers)if(d.map==p)return;r.dimmers.push_back({p,p.intensity,night});};
    if(s==Avenue)dim(hills.geometry.firstMaterial.emission,.075);
    if(s==Course)dim(Links::horizon.geometry.firstMaterial.emission,.02);
    [stage enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){for(SCNMaterial *m in n.geometry.materials){
        if([m.emission.contents isKindOfClass:NSColor.class]&&[m.emission.contents isEqual:rgb(0x565451)])dim(m.emission,.12);
        if([m.selfIllumination.contents isKindOfClass:NSColor.class]&&([m.selfIllumination.contents isEqual:rgb(0x485e34)]||[m.selfIllumination.contents isEqual:rgb(0x343434)]))dim(m.selfIllumination,.16);
    }}];
    if(s==Checkout)wireCheckout(r);else if(s==Descent)wireDescent(r);else if(s==Delivery)wireDelivery(r);
    else if(s==Avenue)wireAvenue(r);else if(s==Derby)wireDerby(r);else wireCourse(r);
    if(!r.headsets.empty()){
        for(int k=0;k<throws;k++){
            auto n=node(stage,nil,{},0);n.hidden=YES;auto l=n.light=[SCNLight light];l.type=SCNLightTypeSpot;l.intensity=0;l.color=rgb(0xffedc4);l.castsShadow=NO;
            l.categoryBitMask=Head::beamBit;l.spotInnerAngle=16;l.spotOuterAngle=64;l.attenuationStartDistance=3;l.attenuationFalloffExponent=1.4;
            r.thrown.push_back(n);[r.carried addObject:n];
        }
        for(auto n:r.things)mark(n);
    }
    return r;
}
static void apply(Rig &r,const Look &k,double n){
    if(!r.scene||r.level==n)return;
    r.level=n;auto mix=[&](double a,double b){return n<=0?a:a+(b-a)*n;};double low=4*n*(1-n);
    auto tint=[&](NSColor *a,int b,int dusk,double much){return n<=0?a:[[a blendedColorWithFraction:n ofColor:rgb(b)] blendedColorWithFraction:much*low ofColor:rgb(dusk)];};
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    auto key=r.key.light,fill=r.fill.light;bool after=n>=.5;
    key.intensity=mix(r.keyLevel,k.key);key.color=tint(r.keyTint,k.keyTint,0xff8a4a,.7);
    fill.intensity=mix(r.fillLevel,k.fill);fill.color=tint(r.fillTint,k.fillTint,0xb08a90,.3);
    if(key.castsShadow==after)key.castsShadow=!after;
    r.scene.lightingEnvironment.intensity=mix(r.env,k.env);
    r.scene.fogColor=tint(r.haze,k.fog,0x9a6a58,.45);r.scene.fogStartDistance=mix(r.from,k.near);r.scene.fogEndDistance=mix(r.to,k.far);
    // The night sky goes over the day one, so that one has to be laid down first in every set.
    r.day.renderingOrder=n>0?-100:r.order;r.day.geometry.firstMaterial.writesToDepthBuffer=n>0?NO:r.deep;
    r.dome.hidden=n<=0;r.dome.opacity=Game::ease(n);
    double glow=Game::ease((n-.1)/.6);
    r.lit.hidden=glow<=0;r.lit.opacity=glow;for(SCNNode *c in r.carried){c.hidden=glow<=0;c.opacity=glow;}
    r.lamp.hidden=glow<=0;auto l=r.lamp.light;l.intensity=k.lamp*glow;l.color=rgb(k.lampTint);l.spotInnerAngle=k.inner;l.spotOuterAngle=k.outer;
    if(l.castsShadow!=after)l.castsShadow=after;
    for(auto &d:r.dimmers)d.map.intensity=mix(d.day,d.night);
    for(auto &f:r.floods)[f.paint setValue:@(float(f.night*glow)) forKey:@"flood"];
    [SCNTransaction commit];
}
static void follow(){
    if(level<=0)return;
    auto s=current();auto &r=rig(s);if(r.scene!=stageOf(s)||r.lamp.hidden)return;
    auto &k=looks[s];V f=unit(V{heading.x,0,heading.z}),side={-f.z,0,f.x};
    V at=subject,up={0,k.stand.y,0};
    // In flight the addresses below matter as much as the performer, so the lamp stays on the ground they cover.
    if(s==Delivery){at.y=std::min(at.y,1.);up.y=std::max(k.stand.y,subject.y+7-at.y);}
    r.lamp.position=xyz(at+side*k.stand.x+up-f*k.stand.z);
    [r.lamp lookAt:xyz(at+f*k.reach-V{0,.8,0})];
    if(s==Course)shineBeams(r);
    if(!r.headsets.empty()){shineRoad(r,s);throwLight(r,s);}
    // The banners glow in whatever colour they are flying.
    if(s==Descent)for(auto &gate:pennants)for(auto flag:gate){auto m=flag.geometry.firstMaterial;m.emission.contents=m.diffuse.contents;m.emission.intensity=.62*r.lit.opacity;}
}
// Builders copy the rooftop's sun and sky, so those have to be in daylight first.
static void rest(){apply(rigs[0],looks[Checkout],0);}
// Set the light for a new take from the clock on the call sheet.
static void shoot(){
    Schedule at;at.clock=life.plan.clock;level=Schedule::darkness(hourOverride>=0?hourOverride:at.hour());
    auto s=current();if(level<=0&&rig(s).scene!=stageOf(s))return;   // never wired, still as built
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    marked=0;apply(wired(s),looks[s],level);follow();
    [SCNTransaction commit];
}
}
static void smashLamps(SCNNode *car,const Chassis::Dent *dents,int count){Dark::smashLamps(car,dents,count);}
static void nightFollow(V at,V toward){
    Dark::subject=at;if(std::hypot(toward.x,toward.z)>.3)Dark::heading=toward;
    Dark::follow();
}
// The menu shows the sets as they look at this hour.
static bool lateCovers(){return Schedule::darkness(Dark::hourOverride>=0?Dark::hourOverride:life.plan.hour())>=.5;}
static double onAir(){return menu||town?0:Dark::level;}

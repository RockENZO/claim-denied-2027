// Water thrown up by whatever falls into the creek or drives through it: a hundred or so small drops and some mist in one
// draw call, flown by the shader from the time and size of the splash, so a replay throws the same drops.
namespace Spray {
// Left half: one drop, bright above and dark below. Right half: a puff of mist.
static NSImage *sprite(){
    static NSImage *made=drawn(128,64,^{
        for(int k=0;k<24;k++){double r=29*(1-k/24.);[[NSColor colorWithWhite:.74+.26*k/24. alpha:k<4?.22:.5] setFill];[[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(32-r,32-r+k*.25,2*r,2*r)] fill];}
        for(int k=0;k<20;k++){double r=30*std::pow(1-k/20.,.8);[[NSColor colorWithWhite:1 alpha:.004+.0016*k] setFill];[[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(96-r,32-r,2*r,2*r)] fill];}
    });
    return made;
}
// flight: sets c (centre), v (speed) and w (half width) of one drop from its random numbers h and j, in the node's own space.
static SCNNode *cloud(SCNNode *root,int drops,int mist,NSString *flight){
    std::vector<SCNVector3> seed,up;std::vector<CGPoint> uv,corner;std::vector<unsigned> tri;
    auto h=[](double n){double x=std::sin(n*12.9898+4.1)*43758.5453;return x-std::floor(x);};
    for(int i=0;i<drops+mist;i++){
        const unsigned at=unsigned(seed.size());const double half=i<drops?0:.5;
        for(int k=0;k<4;k++){
            const double x=k&1,y=k>>1;seed.push_back(xyz({h(i),h(i+.31),h(i+.67)}));up.push_back(xyz({0,i<drops?1.:2.,0}));
            uv.push_back(CGPointMake(half+.5*x,1-y));corner.push_back(CGPointMake(x*2-1,y*2-1));
        }
        for(unsigned t:{0,1,2,2,1,3})tri.push_back(at+t);
    }
    auto body=[NSData dataWithBytes:tri.data() length:tri.size()*4];
    auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:seed.data() count:seed.size()],[SCNGeometrySource geometrySourceWithNormals:up.data() count:up.size()],
        [SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:corner.data() count:corner.size()]]
        elements:@[[SCNGeometryElement geometryElementWithData:body primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4]]];
    auto m=g.firstMaterial;m.lightingModelName=SCNLightingModelLambert;m.diffuse.contents=sprite();m.diffuse.mipFilter=SCNFilterModeLinear;
    m.doubleSided=YES;m.writesToDepthBuffer=NO;m.blendMode=SCNBlendModeScreen;   // alpha blending draws more specks of ambient occlusion round the cards
    m.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:[NSString stringWithFormat:@"#pragma arguments\nfloat4 jet;\n#pragma body\n"
        "float3 h=_geometry.position.xyz;float j=fract(h.x*57.31+h.y*13.7);bool mist=_geometry.normal.y>1.5;_geometry.normal=float3(0.0,1.0,0.0);"
        "float3 c=float3(0.0),v=float3(0.0);float w=0.0;%@"
        "if(c.y<0.0)w=0.0;"
        // Turned to the lens, and drawn out along its path as an exposure would show it.
        "float3 eye=(scn_node.modelViewTransform*float4(c,1.0)).xyz;float2 way=(scn_node.modelViewTransform*float4(v,0.0)).xy;float pace=length(way);"
        "way=pace>0.01?way/pace:float2(0.0,1.0);float longer=w+(mist?0.0:min(pace*0.007,w*2.2));"
        "eye.xy+=float2(-way.y,way.x)*_geometry.texcoords[1].x*w+way*_geometry.texcoords[1].y*longer;"
        "_geometry.position=scn_node.inverseModelViewTransform*float4(eye,1.0);\n",flight]};
    [m setValue:[NSValue valueWithSCNVector4:SCNVector4Make(0,0,0,0)] forKey:@"jet"];
    SCNVector3 low=xyz({-4,-.5,-4}),high=xyz({4,4,4});[g setBoundingBoxMin:&low max:&high];
    auto n=[SCNNode nodeWithGeometry:g];n.castsShadow=NO;n.renderingOrder=9;n.hidden=YES;[root addChildNode:n];return n;
}
static void set(SCNNode *n,double a,double b,double c,double d){[n.geometry.firstMaterial setValue:[NSValue valueWithSCNVector4:SCNVector4Make(a,b,c,d)] forKey:@"jet"];}
// Something falling in. jet: age, size.
static SCNNode *crown(SCNNode *root){
    return cloud(root,190,34,@"float a=h.x*6.2832,t=jet.x,wide=(0.25+0.10*jet.y)*(0.25+h.y),lift=(0.9+0.40*jet.y)*(0.25+0.75*h.z)*(1.15-0.5*h.y);"
        "if(mist){lift*=0.55;wide*=0.8;}lift=min(lift,5.5);"
        "c=float3(cos(a)*(0.08+wide*t*1.8),lift*t-4.9*t*t,sin(a)*(0.08+wide*t*1.8));v=float3(cos(a)*wide*1.8,lift-9.8*t,sin(a)*wide*1.8);"
        "w=mist?(0.06+0.16*j)*(0.6+0.05*jet.y)*(1.0+t*2.0):(0.004+0.012*j*j*j)*(0.85+0.05*jet.y);");
}
// Wheels ploughing through. jet: time, sideways slip, speed ahead. The node sits on the water under the cart, turned with it.
static SCNNode *wake(SCNNode *root){
    return cloud(root,130,26,@"float t=fract(h.x+jet.x*(1.9+1.3*h.y)),side=h.z<0.5?-1.0:1.0,f=fract(h.z*2.0),go=min(1.0,abs(jet.z)/7.0);"
        "float lift=(1.0+2.6*j)*go;c=float3(side*(0.70+t*(0.25+0.7*f))-jet.y*t*0.2,lift*t*(1.0-t),(f<0.5?0.84:-0.81)*-1.0+jet.z*t*0.16+(h.y-0.5)*0.3);"
        "v=float3(side*1.2,lift*(1.0-2.0*t)*2.0,jet.z*0.4);w=(mist?(0.06+0.09*j)*(0.7+t):0.005+0.012*j*j)*smoothstep(0.0,0.08,t)*(1.0-t*0.4)*go;");
}
// A ripple, lying on the water: soft inside and out, with a fainter one behind it. One across.
static SCNNode *ripple(SCNNode *root){
    static NSImage *ring=drawn(256,256,^{
        for(int k=-9;k<=9;k++)for(int o=0;o<2;o++){
            const double at=(o?78:113)+k,fall=std::cos(k/9.5*M_PI_2);[[NSColor colorWithWhite:1 alpha:(o?.13:.30)*fall*fall] setStroke];
            auto p=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(128-at,128-at,2*at,2*at)];p.lineWidth=2;[p stroke];
        }
    });
    auto plane=[SCNPlane planeWithWidth:2.2 height:2.2];auto m=plane.firstMaterial;m.diffuse.contents=ring;m.lightingModelName=SCNLightingModelLambert;m.writesToDepthBuffer=NO;m.doubleSided=YES;m.blendMode=SCNBlendModeScreen;
    auto n=[SCNNode node],flat=[SCNNode nodeWithGeometry:plane];flat.eulerAngles=xyz({-M_PI_2,0,0});flat.castsShadow=NO;flat.renderingOrder=8;n.hidden=YES;[n addChildNode:flat];[root addChildNode:n];return n;
}
}

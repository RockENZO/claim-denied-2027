// Tiled noise sampled in the grain direction. Generated once per finish.
enum class RoomFinish { Oak,Stone,Linen,Plaster };
static NSImage *grain(RoomFinish finish){
    static NSImage *tiles[4];
    auto &tile=tiles[int(finish)];
    if(tile)return tile;
    constexpr int N=512;
    auto bitmap=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil pixelsWide:N pixelsHigh:N
        bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:N*4 bitsPerPixel:32];
    auto hash=[](int x,int y){
        unsigned n=x*131719u+y*318127u;n^=n>>13;n*=0x85ebca6bu;n^=n>>16;
        return double(n&65535)/65535.-.5;
    };
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        double u=double(x)/N,v=double(y)/N;
        auto noise=[&](int a,int b){
            int i=u*a,j=v*b;double f=u*a-i,g=v*b-j;
            f=f*f*(3-2*f);g=g*g*(3-2*g);
            auto row=[&](int k){return (1-f)*hash(i,k)+f*hash((i+1)%a,k);};
            return (1-g)*row(j)+g*row((j+1)%b);
        };
        double d=hash(x,y),value=0;
        switch(finish){
            case RoomFinish::Oak:{
                double w=v+.019*noise(4,5)+.005*noise(9,12);
                value=217+37*noise(3,24)+19*sin(2*M_PI*42*w)+11*sin(2*M_PI*93*w)+40*noise(12,197)+13*d;break;
            }
            case RoomFinish::Stone:{
                double vein=std::abs(noise(6,9)+.24*noise(13,38)+.11*noise(55,85));
                value=229+29*noise(5,6)+26*noise(17,38)+20*noise(69,125)-22*exp(-vein*110)+15*d;break;
            }
            case RoomFinish::Linen:value=218+21*noise(8,10)+14*sin(x*M_PI/2)+12*cos(y*M_PI/2)+42*d;break;
            case RoomFinish::Plaster:value=236+22*noise(5,4)+12*noise(23,29)+22*d;break;
        }
        auto p=bitmap.bitmapData+4*(N*y+x);p[0]=p[1]=p[2]=std::clamp(value,0.,255.);p[3]=255;
    }
    tile=[[NSImage alloc]initWithSize:NSMakeSize(N,N)];[tile addRepresentation:bitmap];return tile;
}
static SCNNode *finishBox(SCNNode *room,V pos,V size,int color,RoomFinish finish,double radius=0){
    auto n=box(room,pos,size,color,radius);
    auto m=n.geometry.firstMaterial;
    double repeat=finish==RoomFinish::Linen?1.45:finish==RoomFinish::Oak?.65:.45;
    repeatMap(m.diffuse,grain(finish),std::max(.35,std::max(size.x,size.z)*repeat),
              std::max(.26,std::max(size.y,std::min(size.x,size.z))*repeat));
    m.multiply.contents=rgb(color);
    m.specular.contents=rgb(finish==RoomFinish::Stone?0x302c27:finish==RoomFinish::Oak?0x191612:0x070707);
    m.shininess=finish==RoomFinish::Stone?.34:.12;
    return n;
}
static void roomShade(SCNNode *room,V pos,double w,double d){
    static NSImage *shadow=drawn(128,128,^{
        auto g=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:.015 alpha:.81]
            endingColor:[NSColor colorWithWhite:.015 alpha:0]];
        [g drawFromCenter:NSMakePoint(64,64) radius:20 toCenter:NSMakePoint(64,64) radius:64 options:NSGradientDrawsBeforeStartingLocation];   // and no hole in the middle
    });
    auto n=node(room,[SCNPlane planeWithWidth:w height:d],pos,0);
    n.eulerAngles=xyz({-M_PI_2,0,0});n.castsShadow=NO;
    auto m=n.geometry.firstMaterial;m.diffuse.contents=shadow;m.writesToDepthBuffer=NO;
    m.lightingModelName=SCNLightingModelConstant;
}
// Broad diffuse bounce from a shaded practical on the adjacent surface.
static void spill(SCNNode *parent,V pos,double w,double h,double yaw,double alpha){
    static NSImage *light=drawn(128,128,^{
        auto g=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithSRGBRed:1 green:.61 blue:.26 alpha:1]
             endingColor:[NSColor colorWithSRGBRed:1 green:.48 blue:.2 alpha:0]];
        [g drawFromCenter:NSMakePoint(64,64) radius:0 toCenter:NSMakePoint(64,64) radius:64 options:0];
    });
    auto n=node(parent,[SCNPlane planeWithWidth:w height:h],pos,0);
    n.eulerAngles=xyz({0,yaw,0});n.castsShadow=NO;n.opacity=alpha;
    auto m=n.geometry.firstMaterial;m.diffuse.contents=light;m.writesToDepthBuffer=NO;
    m.lightingModelName=SCNLightingModelConstant;m.blendMode=SCNBlendModeAdd;
}
static SCNNode *practical[2],*glow[2];
// The scans are physically based and answer a near lamp far more strongly than the painted
// furniture does, so lamps that can be dimmed while somebody lies beside them are kept here.
static std::vector<std::pair<SCNNode*,double>> bedLamps[2];
static SCNNode *roomLight(SCNNode *room,V p,int color,double power,double reach){
    auto n=node(room,nil,p,0);n.light=[SCNLight light];n.light.type=SCNLightTypeOmni;
    n.light.color=rgb(color);n.light.intensity=power;
    n.light.attenuationFalloffExponent=2;n.light.attenuationStartDistance=.58;n.light.attenuationEndDistance=reach;return n;
}

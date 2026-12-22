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
        [g drawFromCenter:NSMakePoint(64,64) radius:20 toCenter:NSMakePoint(64,64) radius:64 options:0];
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
static SCNNode *hillsRoom(){
    auto r=[SCNNode node];
    constexpr auto stone=RoomFinish::Stone,oak=RoomFinish::Oak,cloth=RoomFinish::Linen;
    int walnut=0x795238,cream=0xe8dcc6,bronze=0x392d25;
    // The lounge opens onto a sheltered terrace. A stone pier screens the sleeping alcove.
    for(int i=-4;i<=4;i++)for(int j=-2;j<3;j++)
        finishBox(r,{1.36*i,-.055,1.43*j},{1.356,.11,1.426},0xb9ab97+((i+5*j+20)%3)*0x020202,stone);
    for(int i=0;i<24;i++)finishBox(r,{0,-.065,-3.68-i*.16},{12,.11,.158},walnut,oak);
    for(int side:{-1,1})finishBox(r,{side*5.88,1.98,0},{.16,3.96,7.24},walnut,oak);
    finishBox(r,{0,3.56,-1.5},{12,.22,9.8},0x805c44,oak);
    for(int i=0;i<7;i++)box(r,{-5.74+i*1.91,1.74,-3.56},{.046,3.48,.09},bronze);
    for(double y:{.035,3.32})box(r,{0,y,-3.56},{11.75,.07,.14},bronze);
    for(int i=-4;i<=4;i++)box(r,{i*1.55,.54,-6.76},{.028,1.08,.028},bronze);
    box(r,{0,1.08,-6.76},{12,.032,.048},bronze);
    for(int i=0;i<18;i++){
        double a=i*2.4;
        V pot={1.69,-.03,-4.84};
        if(!i)node(r,[SCNCylinder cylinderWithRadius:.35 height:.56],pot+V{0,.28,0},0x57473f);
        V top=pot+V{.68*cos(a),.96+.094*i,.64*sin(a)};
        pipe3(r,pot+V{0,.53,0},top,.012,0x464527);
        auto leaf=oval(r,top,{.135,.51,.039},i%2?0x475a37:0x637548);
        leaf.eulerAngles=xyz({.88*sin(a),a*.33,-.93*cos(a)});
    }
    // Bookmatched stone fireplace wall and a cantilevered hearth.
    finishBox(r,{-4.54,1.78,-3.18},{2.75,3.56,.81},0x88796a,stone);
    finishBox(r,{-4.42,.255,-2.54},{2.78,.23,.95},0xb9a48a,stone);
    box(r,{-4.46,.66,-2.748},{2.35,.62,.11},0x191613);
    for(int i=0;i<11;i++)box(r,{-5.37+.18*i,.414,-2.61},{.172,.063,.21},0x39322d,.026);
    finishBox(r,{2.77,1.8,-2.74},{.44,3.6,1.63},0xaa9983,stone);
    for(int i=0;i<6;i++)finishBox(r,{3.21+i*.46,1.76,-2.34},{.445,3.52,.14},walnut,oak);
    // Low sectional facing the hearth, with an inset plinth and loose cushions.
    finishBox(r,{-3.31,.013,.02},{4.65,.025,4.88},0x9a8b7b,cloth);
    finishBox(r,{-4.98,.205,.24},{1.08,.26,3.75},0x45362b,oak,.036);
    finishBox(r,{-5.43,.72,.24},{.28,.89,3.86},cream,cloth,.093);
    for(int i=0;i<4;i++){
        double z=-1.19+i*.955;
        finishBox(r,{-4.9,.44,z},{.94,.26,.945},cream,cloth,.099);
        finishBox(r,{-5.25,.81,z},{.235,.64,.93},cream,cloth,.112).eulerAngles=xyz({.024*sin(i*3.),0,.19});
        if(i!=1)finishBox(r,{-4.99,.82,z+.14},{.205,.56,.59},i==2?0x956042:0xb2a393,cloth,.099).eulerAngles=xyz({i*.16,.13,.37});
    }
    finishBox(r,{-3.74,.092,1.65},{1.29,.134,.77},bronze,oak,.024);
    finishBox(r,{-3.74,.31,1.65},{1.48,.54,.93},cream,cloth,.12);
    finishBox(r,{-4.3,.64,2.06},{2.63,.81,.22},cream,cloth,.09);
    // Embers sit in the firebox, behind a thin black lip.
    for(int i=0;i<39;i++){
        auto coal=oval(r,{-5.47+.054*i,.46+.021*sin(i*2.75),-2.58},{.044,.037,.06},0x48210c);
        coal.geometry.firstMaterial.selfIllumination.contents=rgb(i%3?0xc74909:0xf68613);
    }
    box(r,{-4.44,.425,-2.49},{2.27,.064,.058},bronze);
    finishBox(r,{-3.14,.24,-.21},{1.46,.39,.76},bronze,oak,.038);
    finishBox(r,{-3.14,.46,-.21},{1.88,.095,1.02},0xcbbaa3,stone,.024);
    for(int i=0;i<3;i++)box(r,{-2.74,.53+i*.044,-.18},{.48,.043,.33},i==1?0x323339:cream).eulerAngles=xyz({0,i*.11,0});
    oval(r,{-3.59,.68,-.27},{.165,.21,.165},0x503c2b);
    for(int i=0;i<7;i++){
        V a={-3.59,.76,-.27},b=a+V{.34*sin(i*1.7),.27+.036*i,.22*cos(i*1.7)};
        pipe3(r,a,b,.008,0x454332);oval(r,b,{.058,.106,.035},0x62704a).eulerAngles=xyz({.42,i*.56,i*.85});
    }
    // The bed faces across the room instead of occupying the skyline.
    finishBox(r,{4.08,.02,.09},{3.19,.037,3.62},0xd0bba1,cloth);
    finishBox(r,{5.64,1.18,.07},{.19,2.36,4.38},walnut,oak);
    for(int i=0;i<7;i++)finishBox(r,{5.45,.949,-1.15+.404*i},{.21,1.31,.396},0x947760,cloth,.047);
    finishBox(r,{4.16,.13,.06},{2.48,.20,2.31},walnut,oak,.05);
    finishBox(r,{4.17,.29,.06},{2.40,.16,2.22},cream,cloth,.05);
    for(int side:{-1,1}){
        finishBox(r,{5.13,.34,.06+side*1.62},{.79,.28,.66},walnut,oak,.027);
        pipe3(r,{5.04,1.42,side*1.57},{5.04,3.46,side*1.57},.011,bronze);
        oval(r,{5.04,1.41,side*1.57},{.15,.155,.15},cream).geometry.firstMaterial.selfIllumination.contents=rgb(0xffc17a);
    }
    // Leather reading pouf. Top is 45 cm above the floor.
    node(r,[SCNCylinder cylinderWithRadius:.353 height:.12],{-1.78,.091,1.95},bronze);
    finishBox(r,{-1.78,.275,1.95},{.79,.35,.79},0xa36542,cloth,.143);
    finishBox(r,{-1.78,.447,1.95},{.65,.028,.65},0xb77d52,cloth,.014);
    auto set=r.flattenedClone;
    roomShade(set,{-1.78,.031,1.95},1.42,1.42);
    roomShade(set,{-3.11,.031,-.21},3.38,2.1);
    roomShade(set,{-4.91,.031,.22},2.68,5.69);
    spill(set,{-4.39,.59,-2.5},2.53,.54,0,.39);
    for(int side:{-1,1})spill(set,{5.535,1.27,.06+side*1.61},1.12,2.12,-M_PI_2,.46);
    roomLight(set,{-4.37,.74,-2.34},0xff7829,220,2.5);
    roomShade(set,{4.18,.043,.06},4.39,3.94);
    bedLamps[1].push_back({roomLight(set,{4.7,1.33,1.51},0xffbb71,365,3.6),365});
    bedLamps[1].push_back({roomLight(set,{4.7,1.31,-1.51},0xffb369,300,3.2),300});
    return set;
}

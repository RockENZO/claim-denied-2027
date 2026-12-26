// The Hills villa: lounge, sleeping alcove and the terrace behind the glass.
static SCNNode *hillsRoom(){
    auto r=[SCNNode node],soft=[SCNNode node];
    constexpr auto stone=RoomFinish::Stone,oak=RoomFinish::Oak,cloth=RoomFinish::Linen;
    int walnut=0x795238,cream=0xe8dcc6,bronze=0x392d25;
    // The lounge opens onto a sheltered terrace. A stone pier screens the sleeping alcove.
    for(int i=-4;i<=4;i++)for(int j=-2;j<3;j++)
        finishBox(r,{1.36*i,-.055,1.43*j},{1.356,.11,1.426},0xb9ab97+((i+5*j+20)%3)*0x020202,stone);
    for(int side:{-1,1})finishBox(r,{side*5.88,1.98,0},{.16,3.96,7.24},walnut,oak);
    finishBox(r,{0,3.56,-1.5},{12,.22,9.8},0x805c44,oak);
    for(int i=0;i<7;i++)box(r,{-5.74+i*1.91,1.74,-3.56},{.046,3.48,.09},bronze);
    box(r,{0,3.32,-3.56},{11.75,.07,.14},bronze);
    openBay(r);
    // Bookmatched stone fireplace wall and a cantilevered hearth.
    finishBox(r,{-4.54,1.78,-3.18},{2.75,3.56,.81},0x88796a,stone);
    finishBox(r,{-4.42,.255,-2.54},{2.78,.23,.95},0xb9a48a,stone);
    box(r,{-4.46,.66,-2.748},{2.35,.62,.11},0x191613);
    for(int i=0;i<11;i++)box(r,{-5.37+.18*i,.414,-2.61},{.172,.063,.21},0x39322d,.026);
    finishBox(r,{2.77,1.8,-2.74},{.44,3.6,1.63},0xaa9983,stone);
    for(int i=0;i<6;i++)finishBox(r,{3.21+i*.46,1.76,-2.34},{.445,3.52,.14},walnut,oak);
    // Low sectional facing the hearth, with an inset plinth and loose cushions.
    auto rug=[&](const District::Mat &m,double thick,int color){
        finishBox(r,{(m.x0+m.x1)/2,m.top-thick/2,(m.z0+m.z1)/2},{m.x1-m.x0,thick,m.z1-m.z0},color,cloth);
    };
    rug(District::lounge,.025,0x9a8b7b);
    finishBox(r,{-4.98,.205,.24},{1.08,.26,3.75},0x45362b,oak,.036);
    finishBox(r,{-5.43,.72,.24},{.28,.89,3.86},cream,cloth,.093);
    for(int i=0;i<4;i++){
        double z=-1.19+i*.955;
        Textile::cushion(soft,{-4.9,.44,z},{.94,.26,.95},cream,{},i);
        Textile::cushion(soft,{-5.25,.81,z},{.235,.64,.93},cream,{.024*sin(i*3.),0,.19},i+7);
        if(i!=1)Textile::cushion(soft,{-4.99,.82,z+.14},{.205,.56,.59},i==2?0x956042:0xb2a393,{i*.16,.13,.37},i+13);
    }
    finishBox(r,{-3.74,.092,1.65},{1.29,.134,.77},bronze,oak,.024);
    Textile::cushion(soft,{-3.74,.36,1.65},{1.48,.42,.93},cream,{},4);
    Textile::cushion(soft,{-4.3,.64,2.06},{2.63,.81,.23},cream,{},5);
    Textile::throwOver(soft,{-3.62,1.066,2.06},.285,.66,.05,.40,0x8a4b33,0xe3d5bb,true);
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
    rug(District::alcove,.037,0xd0bba1);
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
    auto set=r.flattenedClone;
    [set addChildNode:soft.flattenedClone];[set addChildNode:terrace()];
    // Fixed glazing right of the opening, and the slid panel parked over the bay on its left.
    pane(set,{(District::doorRight+2.55)/2,1.70,-3.555},2.55-District::doorRight,3.18,.45);
    fourthWall(set);
    pane(set,{(District::doorLeft-3.17)/2,1.70,-3.475},3.17+District::doorLeft,3.18,.45);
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

// The starter's flag arm is baked once and sampled by time. The marshal is posed from his own simulation (Marshal.h).
static SCNNode *starter,*marshal;   // the marshal waits by the stop bar
static SCNGeometry *starterPose[13];static SCNMaterial *marshalCloth;
static void prepareCrew(){
    SCNMaterial *shirt=[fabric copy];shirt.multiply.contents=rgb(0x86abc3);
    for(int f=0;f<=12;f++){
        SCNNode *mesh=[SCNNode node];double t=f/12.,angle=.5+2.3*t;
        Game actorPose;actorPose.phase=Game::Fall;
        auto &p=actorPose.body;
        p[0]={0,.96,0};p[1]={0,1.31,0};p[2]={0,1.56,0};
        for(int i=0;i<2;i++){
            double side=i?1.:-1.;
            p[7+2*i]={side*.16,.51,-.1};p[8+2*i]={side*.2,.15,side*.1};
        }
        p[3]={-.25,1.33-.26*cos(angle),-.26*sin(angle)};
        p[4]={-.25,1.33-.5*cos(angle),-.5*sin(angle)};
        p[5]={.27,1.10,-.06};p[6]={.21,.88,-.22};
        animateRunner(actorPose,mesh,shirt);starterPose[f]=mesh.geometry;
    }
    marshalCloth=[fabric copy];marshalCloth.diffuse.contents=Stagehand::figure(false).paint;marshalCloth.shaderModifiers=@{SCNShaderModifierEntryPointSurface:   // black work clothes, skin untouched
        @"#pragma body\n"
        @"float3 col = _surface.diffuse.rgb;\n"
        @"float cloth = 1.0-smoothstep(-0.01,0.03,col.r-col.b);\n"
        @"_surface.diffuse.rgb = mix(col, col*0.22+0.006, cloth);"};
    starter=node(root,nil,{},0);starter.eulerAngles=xyz({0,M_PI_2,0});
    marshal=node(root,nil,{},0);
    box(root,{0,.016,-.68},{15.6,.01,.13},0xd04427);
    for(int j=0;j<24;j++)for(int k=0;k<2;k++)
        box(root,{-5.75+.5*j,.015,-.31+k*.25},{.49,.01,.24},(j+k)%2?0x303136:0xc9c4ae);
}
static void cueStarter(const Game &g,const Game &other,bool duel){
    starter.position=xyz({duel?0.:2.28,0,-.96});
    starter.geometry=starterPose[int(12*std::clamp(1.-g.time*2.4,0.,1.))];
    // Between the lanes in the duel, getting out of the way of a cart that crowds the middle.
    // Alone he watches from the plant pad next door, where nothing can land on him.
    const Marshal &m=crewman();marshal.position=xyz(m.w.p);
    // Skin him again only when he has visibly moved; most of a take he just stands there.
    static std::array<V,11> drawn{};static double shout=-1;double change=std::abs(m.shock-shout)*.1;
    for(int i=0;i<11;i++)change=std::max(change,(m.body[i]-m.w.p-drawn[i]).len());
    if(marshal.geometry&&change<.0015)return;
    static Game shown;shown.phase=Game::Fall;shown.released=false;shown.stature=1;shown.side=m.side;shown.time=.4;shown.fall=shown.impact=0;
    for(int i=0;i<11;i++)shown.body[i]=drawn[i]=m.body[i]-m.w.p;
    shout=m.shock;extra=Extra{};extra.body=-1;extra.head=1;extra.dress=marshalCloth;extra.shape=Stagehand::figure(false).mesh;extra.limp=0;
    for(int k=0;k<2;k++){extra.flat[k]=float(People::level(m.w,k));extra.toe[k]=float(m.look*.8);}
    held.on=held.pavement=true;held.under=[](F3 q){return -q.y;};
    animateRunner(shown,marshal,marshalCloth,nullptr,float(m.shock*.85));extra=Extra{};held={};
}

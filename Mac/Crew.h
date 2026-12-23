// Bake a small set of skeletal poses once. Replay samples the same poses from simulation time.
static SCNNode *starter,*marshal;   // the marshal waits by the stop bar
static SCNGeometry *crewPose[2][13];
static constexpr int marshalFrames=48;
static SCNGeometry *sidestep[marshalFrames+1];
static void prepareCrew(){
    for(int role=0;role<2;role++){
        SCNMaterial *shirt=[fabric copy];
        if(!role)shirt.multiply.contents=rgb(0x86abc3);
        else shirt.shaderModifiers=@{SCNShaderModifierEntryPointSurface:   // black work clothes, skin untouched
            @"#pragma body\n"
            @"float3 col = _surface.diffuse.rgb;\n"
            @"float cloth = 1.0-smoothstep(-0.01,0.03,col.r-col.b);\n"
            @"_surface.diffuse.rgb = mix(col, col*0.22+0.006, cloth);"};
        auto mesh=[SCNNode node];
        for(int f=0;f<=(role?12+marshalFrames:12);f++){
            bool walking=f>12;
            double t=walking?0:f/12.;
            Game actorPose;actorPose.phase=Game::Fall;
            auto &p=actorPose.body;
            p[0]={0,.96-.16*t*role,0};p[1]={0,1.31-.17*t*role,.10*t*role};
            p[2]={0,1.56-.17*t*role,.10*t*role};
            for(int i=0;i<2;i++){
                double side=i?1.:-1.;
                p[7+2*i]={side*.16,.51,-.1-.16*t*role};
                p[8+2*i]={side*.2,.15,side*.1};
                if(!role&&!i){
                    double angle=.5+2.3*t;
                    p[3]={-.25,1.33-.26*cos(angle),-.26*sin(angle)};
                    p[4]={-.25,1.33-.5*cos(angle),-.5*sin(angle)};
                }else{
                    // The marshal keeps his forearms folded in front, then throws both hands up.
                    double fold=role?1-t:0;
                    p[3+2*i]={side*(.27+.18*t*role+.02*fold),1.10+.22*t*role-.04*fold,-.06+.02*fold};
                    p[4+2*i]={side*(.21-.16*fold),.88+.55*t*role+(.20+.05*i)*fold,-.22-.05*fold-.04*i*fold};
                }
            }
            if(walking){
                auto a=Game::shuffle(double(f-12)/marshalFrames);
                double dip=.045*sin(M_PI*(f-12)/marshalFrames);
                for(int j=0;j<7;j++)p[j].y-=dip;
                for(int i=0;i<2;i++){
                    // Facing back down the track, local -X is the escape direction.
                    double shift=a.centre-a.foot[i];
                    p[8+2*i].x+=shift;p[8+2*i].y+=a.lift[i];
                    p[7+2*i].x+=shift*.5;p[7+2*i].z-=a.lift[i];
                }
            }
            animateRunner(actorPose,mesh,shirt);
            if(walking)sidestep[f-12]=mesh.geometry;else crewPose[role][f]=mesh.geometry;
        }
    }
    starter=node(root,nil,{},0);starter.eulerAngles=xyz({0,M_PI_2,0});
    marshal=node(root,nil,{},0);
    box(root,{0,.016,-.68},{15.6,.01,.13},0xd04427);
    for(int j=0;j<24;j++)for(int k=0;k<2;k++)
        box(root,{-5.75+.5*j,.015,-.31+k*.25},{.49,.01,.24},(j+k)%2?0x303136:0xc9c4ae);
}
static void cueStarter(const Game &g,const Game &other,bool duel){
    starter.position=xyz({duel?0.:2.28,0,-.96});
    starter.geometry=crewPose[0][int(12*std::clamp(1.-g.time*2.4,0.,1.))];
    // Between the lanes in the duel, stepping aside for a cart that crowds the middle.
    // Alone he watches from the plant pad next door, where nothing can land on him.
    int step=duel?int(std::round(g.avoid*marshalFrames)):0;
    marshal.position=xyz(duel?V{Game::shuffle(double(step)/marshalFrames).centre,0,-24.6}:V{8.75,-.24,-24.6});
    marshal.eulerAngles=xyz({0,duel?M_PI:M_PI+.75,0});
    auto scare=[](const Game &a){return a.phase==Game::Fall||(a.phase==Game::Result&&!a.stopped)?Game::ease(a.fall/.3)*(1-.75*Game::ease((a.fall-1.6)/.9)):0;};
    marshal.geometry=step>0&&step<marshalFrames?sidestep[step]:crewPose[1][int(12*std::max(scare(g),duel?scare(other):0))];
}

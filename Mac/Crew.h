// Bake a small set of skeletal poses once. Replay samples the same poses from simulation time.
static SCNNode *starter;
static SCNGeometry *crewPose[2][13];
static void prepareCrew(){
    for(int role=0;role<2;role++){
        SCNMaterial *shirt=[fabric copy];
        shirt.multiply.contents=rgb(role?0xffc48a:0x86abc3);
        auto mesh=[SCNNode node];
        for(int f=0;f<=12;f++){
            double t=f/12.;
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
                    p[3+2*i]={side*(.27+.18*t*role),1.10+.22*t*role,-.06};
                    p[4+2*i]={side*.21,.88+.55*t*role,-.22};
                }
            }
            animateRunner(actorPose,mesh,shirt);crewPose[role][f]=mesh.geometry;
        }
    }
    starter=node(root,nil,{},0);starter.eulerAngles=xyz({0,M_PI_2,0});
    box(root,{0,.016,-.68},{15.6,.01,.13},0xd04427);
    for(int j=0;j<24;j++)for(int k=0;k<2;k++)
        box(root,{-5.75+.5*j,.015,-.31+k*.25},{.49,.01,.24},(j+k)%2?0x303136:0xc9c4ae);
}
static void cueStarter(const Game &g,bool duel){
    starter.position=xyz({duel?0.:2.28,0,-.96});
    starter.geometry=crewPose[0][int(12*std::clamp(1.-g.time*2.4,0.,1.))];
}

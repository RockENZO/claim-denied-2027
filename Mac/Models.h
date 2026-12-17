static SCNNode *oval(SCNNode *parent,V p,V radii,int c){
    auto n=node(parent,[SCNSphere sphereWithRadius:1],p,c);n.scale=xyz(radii);return n;
}
static SCNNode *pipe3(SCNNode *parent,V a,V b,double r,int c){
    SCNCylinder *g=[SCNCylinder cylinderWithRadius:r height:(b-a).len()];g.radialSegmentCount=10;
    SCNNode *n=node(parent,g,{},c);aim(n,a,b);return n;
}
static SCNNode *wheels[4];
static void makeModels(){
    int wheel=0;
    constexpr int steel=0x91a5ae,trim=0xdee7e9,leather=0x182130,red=0xcf291b,cream=0xffe7bf;
    cart=node(root,nil,{},0);
    for(double s:{-1.,1.}){
        double x=s*.41;
        pipe3(cart,{x,.29,.58},{x,.29,-.61},.027,steel);
        pipe3(cart,{x,.29,-.32},{x,.64,.42},.026,steel);
        pipe3(cart,{x,.29,.55},{s*.485,1.22,.71},.029,trim);
        for(double z:{-.53,.48}){
            auto assembly=wheels[wheel++]=node(cart,nil,{x,.114,z},0);
            assembly.name=[NSString stringWithFormat:@"wheel%d",wheel];
            auto w=pipe3(assembly,{-.044,0,0},{.044,0,0},.114,leather);
            box(assembly,{s*.046,.084,0},{.007,.044,.018},cream);
            ((SCNCylinder*)w.geometry).radialSegmentCount=32;
            for(double k:{-1.,1.}){
                pipe3(cart,{x,.114,z},{x+.048*k,.114,z},.076,steel);
                pipe3(cart,{x+.059*k,.114,z},{x+.059*k,.25,z-.042},.021,trim);
                pipe3(cart,{x,.114,z},{x+.082*k,.114,z},.029,red);
            }
            pipe3(cart,{x,.23,z-.04},{x,.31,z-.04},.051,steel);
        }
        for(int i=0;i<=17;i++){
            double t=i/17.;
            pipe3(cart,{x,.55,t*1.09-.58},{s*.48,1.03,t*1.29-.7},.006,trim);
        }
        for(double t:{0.,.45,.86,1.}){
            double a=s*(.41+.07*t),y=.55+t*.48,b=s>0?.51+.08*t:-.58-.12*t;
            pipe3(cart,{a,y,-.58-.12*t},{a,y,.51+.08*t},t==1?.019:.01,t==1?red:steel);
            pipe3(cart,{-std::abs(a),y,b},{std::abs(a),y,b},.009,steel);
        }
        for(int i=-7;i<=7;i++)pipe3(cart,{i*.054,.55,s>0?.51:-.58},{i*.063,1.03,s>0?.59:-.70},.006,steel);
    }
    for(double z:{-.55,.5})pipe3(cart,{-.41,.29,z},{.41,.29,z},.026,steel);
    for(int i=-6;i<=6;i++)pipe3(cart,{i*.065,.55,-.58},{i*.065,.55,.51},.01,steel);
    pipe3(cart,{-.51,1.22,.71},{.51,1.22,.71},.035,red);
    for(double x:{-.51,.51})oval(cart,{x,1.22,.71},{.044,.043,.045},leather);
    box(cart,{0,.8,.57},{.55,.19,.023},red,.01);
    for(int i=-2;i<=2;i++)box(cart,{i*.078,.8,.588},{.044,.115,.006},cream).eulerAngles=xyz({0,0,-.4});
    for(SCNNode *part in cart.childNodes){
        SCNMaterial *m=part.geometry.firstMaterial;
        NSColor *color=m.diffuse.contents;
        if([color isEqual:rgb(steel)]||[color isEqual:rgb(trim)]){
            m.lightingModelName=SCNLightingModelPhysicallyBased;
            m.metalness.contents=@.77;m.roughness.contents=@.28;
        }
    }
    // Soft contact patches at the caster footprints. Sun shadows handle the tall frame.
    for(double x:{-.41,.41})for(double z:{-.53,.48}){
        for(int i=0;i<3;i++){
            auto contact=oval(cart,{x,.012+.001*i,z},{.08+.045*i,.002,.056+.04*i},0x100e0b);
            contact.opacity=.25-.065*i;contact.castsShadow=NO;
        }
    }
    cart.scale=xyz({.84,.84,.84});
    loadRunner();
}

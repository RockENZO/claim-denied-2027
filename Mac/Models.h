static SCNNode *oval(SCNNode *parent,V p,V radii,int c){
    auto n=node(parent,[SCNSphere sphereWithRadius:1],p,c);n.scale=xyz(radii);return n;
}
static SCNNode *pipe3(SCNNode *parent,V a,V b,double r,int c){
    SCNCylinder *g=[SCNCylinder cylinderWithRadius:r height:(b-a).len()];g.radialSegmentCount=10;
    SCNNode *n=node(parent,g,{},c);aim(n,a,b);return n;
}
static SCNNode *wheels[4];
static void makeModels(){
    auto finish=paintedMetal(@"cart");
    cart=prop(root,@"Cart",finish);
    int wheel=0;
    for(double s:{-1.,1.})for(double z:{-.456,.4}){
        auto assembly=prop(cart,@"Caster",finish,{s*.267,.056,z});
        wheels[wheel++]=assembly;
        assembly.name=[NSString stringWithFormat:@"wheel%d",wheel];
        for(int i=0;i<3;i++){
            auto patch=oval(cart,{s*.267,.01+.001*i,z},{.05+.04*i,.001,.045+.035*i},0x171311);
            patch.opacity=.25-.06*i;patch.castsShadow=NO;
        }
    }
    loadRunner();
}

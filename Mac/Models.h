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
        // The mesh was cut out of the cart 7 cm off its own middle; put back as it was, both wheels of a pair leaned to one side.
        auto assembly=prop(cart,@"Caster",finish,{s*.267+.0696,.056,z});
        wheels[wheel++]=assembly;
        assembly.name=[NSString stringWithFormat:@"wheel%d",wheel];
    }
    loadRunner();
}

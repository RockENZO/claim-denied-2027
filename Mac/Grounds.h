// The rest of the original's course: the wood that closes the view on every side, the castles, the blue-roofed fortress and the
// striped lighthouse behind the fence, kerbed paths from green to green and the banks of long grass along them.
// Everything here is baked into a few meshes. What a body meets is in Golf.h: sets, thicket, wallFrom.
namespace Links {
// Stonework in one mesh, its texture laid on in metres so the courses run level round every corner.
struct Mason {
    std::vector<SCNVector3> p,q;std::vector<CGPoint> uv;std::vector<unsigned> tri;double scale=.5;
    void quad(V a,V b,V c,V d,V n,double u0,double u1){
        unsigned f=unsigned(p.size());const V at[]={a,b,c,d};const double u[]={u0,u1,u1,u0};
        for(int i=0;i<4;i++){p.push_back(xyz(at[i]));q.push_back(xyz(n));uv.push_back(CGPointMake(u[i]*scale,-(std::abs(n.y)>.9?at[i].z:at[i].y)*scale));}
        V e=b-a,g=d-a,w{e.y*g.z-e.z*g.y,e.z*g.x-e.x*g.z,e.x*g.y-e.y*g.x};
        if(dot(w,n)>0)tri.insert(tri.end(),{f,f+1,f+2,f,f+2,f+3});else tri.insert(tri.end(),{f,f+2,f+1,f,f+3,f+2});
    }
    // foot: middle of the underside.
    void block(V foot,V size){
        double x=size.x/2,z=size.z/2,h=size.y;auto at=[&](double i,double j,double k){return foot+V{i*x,j*h,k*z};};
        for(double s:{-1.,1.}){
            quad(at(-1,0,s),at(1,0,s),at(1,1,s),at(-1,1,s),{0,0,s},foot.x-x,foot.x+x);
            quad(at(s,0,-1),at(s,0,1),at(s,1,1),at(s,1,-1),{s,0,0},foot.z-z,foot.z+z);
        }
        quad(at(-1,1,-1),at(1,1,-1),at(1,1,1),at(-1,1,1),{0,1,0},foot.x-x,foot.x+x);
    }
    // Round, r0 at the foot, r1 at the top.
    void drum(V foot,double r0,double r1,double h,int around=18){
        unsigned f=unsigned(p.size());double l=std::hypot(h,r0-r1);
        for(int k=0;k<=around;k++)for(int j=0;j<2;j++){double a=k*2*M_PI/around,r=j?r1:r0;V o{std::cos(a),0,std::sin(a)};p.push_back(xyz(foot+o*r+V{0,j*h,0}));q.push_back(xyz(o*(h/l)+V{0,(r0-r1)/l,0}));uv.push_back(CGPointMake(a*std::max(r0,r1)*scale,-(foot.y+j*h)*scale));}
        for(int k=0;k<around;k++){unsigned i=f+2*k;tri.insert(tri.end(),{i,i+1,i+3,i,i+3,i+2});}
    }
    // Teeth along the top of a wall from a to b.
    void teeth(V a,V b,double wide,double high,double deep){
        V d=b-a;double l=d.len();int n=std::max(2,int(l/(2*wide)+.5));bool alongX=std::abs(d.x)>std::abs(d.z);
        for(int i=0;i<=n;i++)block(a+d*(double(i)/n),alongX?V{wide,high,deep}:V{deep,high,wide});
    }
    // A square tower with a wider head and teeth all round it.
    void tower(V foot,double w,double h){
        block(foot,{w,h-.55,w});block(foot+V{0,h-.55,0},{w*1.16,.55,w*1.16});double e=w*.5;
        for(double s:{-1.,1.}){teeth(foot+V{-e,h,s*e},foot+V{e,h,s*e},w*.24,.30,w*.18);teeth(foot+V{s*e,h,-e},foot+V{s*e,h,e},w*.24,.30,w*.18);}
    }
    SCNNode *built(SCNNode *root,SCNMaterial *m)const{
        auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
        auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:q.data() count:q.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]];
        g.firstMaterial=m;auto n=[SCNNode nodeWithGeometry:g];[root addChildNode:n];return n;
    }
};
// Rubble laid in rough courses.
static NSImage *rubbleWall(unsigned seed,std::array<int,5> tones,int joint){
    return drawn(512,512,^{
        wash(0,0,512,512,joint);unsigned s=seed;auto next=[&s](int n){s=s*1664525u+1013904223u;return int((s>>12)%unsigned(n));};
        for(int r=0;r<12;r++){
            double y=r*512/12.;for(double x=-next(40);x<512;){
                double w=34+next(46);[rgb(tones[next(5)]) setFill];
                [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x+2,y+2+next(3),w-4,38-next(4)) xRadius:7 yRadius:7] fill];
                overlay(x+6,y+33,w-12,4,0x3a352e,.22);overlay(x+6,y+5,w-12,3,0xffffff,.20);
                for(int k=0;k<4;k++)overlay(x+5+next(std::max(1,int(w)-12)),y+7+next(26),3+next(8),2,next(2)?0x4a443a:0xffffff,.13);
                x+=w;
            }
        }
    });
}
static SCNMaterial *limestone(){
    static SCNMaterial *m;if(m)return m;static NSImage *im=rubbleWall(5,{0xcfc8b8,0xbdb5a4,0xdad3c4,0xaea695,0xc6beac},0x8b8373);
    m=tiled(im,1,1);m.lightingModelName=SCNLightingModelBlinn;return m;
}
static void pennant(Painted &m,V foot,double pole,double yaw,double size,int colour=0xc4202c){
    m.tube(foot,foot+V{0,pole,0},.028,.02,0xd8d4c8,6);V out{std::cos(yaw),0,std::sin(yaw)},side{-out.z,0,out.x};
    for(int i=0;i<=5;i++){
        double t=i/5.;V c=foot+V{0,pole-.04-size*.26-.05*t,0}+out*(size*t)+side*(.07*size*std::sin(t*6.)*t);V up{0,size*.26*(1-t*.86),0};
        unsigned a=m.add(c+up,side,colour),b=m.add(c-up,side,i%2?colour:0xa81a26);if(i)m.tri.insert(m.tri.end(),{a-2,b-2,b,a-2,b,a});
    }
}
// One of the pair of toy castles, gate toward -z.
static SCNNode *castle(SCNNode *root,int k,NSString *name){
    auto n=standing(root,k);auto &b=Golf::sets[k];const double w=1.45,e=b.hx-w/2+.05;Mason m;
    const double high[2][2]={{3.55,4.35},{4.05,3.35}};
    for(int x=0;x<2;x++)for(int z=0;z<2;z++)m.tower({x?e:-e,-.5,z?e:-e},w,high[x][z]+.5);
    for(double s:{-1.,1.}){
        m.block({s*(e+.1),-.5,0},{.7,3.1,2*e});m.teeth({s*(e+.28),2.6,-e+w/2},{s*(e+.28),2.6,e-w/2},.28,.32,.24);
        m.block({0,-.5,s*(e+.1)},{2*e,3.1,.7});m.teeth({-e+w/2,2.6,s*(e+.28)},{e-w/2,2.6,s*(e+.28)},.28,.32,.24);
    }
    m.block({0,-.5,0},{2*e,2.6,2*e});m.built(n,limestone());
    // The gate: a dark arch with a grille, a red banner either side and the sign over it.
    const double f=-(e+.1+.35);auto dark=0x1f1a1c;
    box(n,{0,.72,f-.012},{1.0,1.44,.03},dark);auto arch=node(n,[SCNCylinder cylinderWithRadius:.5 height:.03],{0,1.44,f-.012},dark);arch.eulerAngles=xyz({M_PI_2,0,0});
    for(int i=-2;i<3;i++)box(n,{i*.19,.85,f-.035},{.035,1.7,.03},0x5b5048);for(double y:{.5,1.1})box(n,{0,y,f-.035},{.98,.035,.03},0x5b5048);
    Painted flags;for(double s:{-1.,1.}){box(n,{s*.70,1.38,f-.02},{.26,1.25,.03},0xb8202c,.005);box(n,{s*.70,1.38,f-.04},{.09,.80,.012},0xf0d9a0);}
    for(int x=0;x<2;x++)for(int z=0;z<2;z++)pennant(flags,{x?e:-e,high[x][z],z?e:-e},1.35,.35+x*.2+z*.15,.62);
    auto cloth=[SCNNode nodeWithGeometry:flags.made()];[n addChildNode:cloth];
    auto board=node(n,[SCNPlane planeWithWidth:2.1 height:.46],{0,2.27,f-.03},white);board.eulerAngles=xyz({0,M_PI,0});
    board.geometry.firstMaterial.diffuse.contents=drawn(560,124,^{wash(0,0,560,124,0xf4e6c4);print(name,280,18,78,0x8d1f2b);});
    // What is left of it: lumps of wall, a length of battlement and a flag.
    for(int j=0;j<Golf::blockCount;j++){
        auto part=piece(root,k,j);
        if(j==9){Painted one;pennant(one,{0,-.7,0},1.4,.3,.62);[part addChildNode:[SCNNode nodeWithGeometry:one.made()]];continue;}
        Mason lump;V s{.74+.22*std::sin(j*1.3),.58+.14*std::cos(j*2.1),.48};lump.block({0,-s.y/2,0},s);if(j%4==0)lump.teeth({-s.x*.35,s.y/2,0},{s.x*.35,s.y/2,0},.2,.24,.40);lump.built(part,limestone());
    }
    return n;
}
// flattenedClone drops the offset of a group inside a group, so every piece is hung straight from the top first.
static SCNNode *baked(SCNNode *set){
    auto flat=[SCNNode node];
    [set enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){
        if(!n.geometry)return;
        auto m=n.simdTransform;for(SCNNode *up=n.parentNode;up&&n!=set;up=up.parentNode){m=simd_mul(up.simdTransform,m);if(up==set)break;}
        auto one=[SCNNode nodeWithGeometry:n.geometry];one.simdTransform=m;[flat addChildNode:one];
    }];
    return fused(flat);
}
// The pair of elephants. The second is a little smaller, as in the original.
static void herd(SCNNode *root,int k){
    auto &b=Golf::sets[k];const double size=b.hy/1.65;auto stand=standing(root,k),whole=[SCNNode node];auto n=node(whole,nil,{},0);n.scale=xyz({size,size,size});auto hide=plain(pink,.55);
    auto part=[&](SCNNode *to,V p,V r){auto o=oval(to,p,r,pink);o.geometry.firstMaterial=hide;return o;};
    part(n,{0,1.98,-.15},{1.05,1.08,1.42});part(n,{0,2.12,-.95},{.90,.92,.78});part(n,{0,2.20,.72},{.80,.86,.70});
    for(double x:{-1.,1.})for(double z:{-1.,1.})elephantLeg(n,{x*.52,1.55,z*.98-.12},1.55);
    elephantHead(n,{0,2.62,1.48},true);
    pipe3(n,{0,2.3,-1.68},{0,1.35,-1.98},.045,pinkDeep);oval(n,{0,1.30,-1.99},{.07,.13,.07},0x3b2030);
    if(k==Golf::Elephant)placard(n,{-1.9,1.2,1.4},-.1,2.2,@"PRE-EXISTING",@"condition");
    // Some fifty ovals and cones: bake them.
    [stand addChildNode:baked(whole)];
    std::vector<CGPoint> bowl;for(int j=0;j<=8;j++){double a=.02+j*M_PI_2/8.6;bowl.push_back({std::sin(a),std::cos(a)});}
    for(int j=0;j<Golf::blockCount;j++){
        auto lot=[SCNNode node];auto p=node(lot,nil,{},0);p.scale=n.scale;
        if(!j)elephantHead(p,{0,.25,-.1},true);
        else if(j<3){auto s=node(p,lathe(bowl,28),{0,0,-.35},pink);s.eulerAngles=xyz({M_PI_2,0,0});s.scale=xyz({.95,.70,1.2});s.geometry.firstMaterial.doubleSided=YES;auto in=node(p,lathe(bowl,28),{0,0,-.36},0x8c8579);in.eulerAngles=s.eulerAngles;in.scale=xyz({.92,.66,1.17});in.geometry.firstMaterial.doubleSided=YES;}
        else if(j<7)elephantLeg(p,{0,.75,0},1.5);
        else{auto e=node(p,[SCNShape shapeWithPath:[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(-.5,-.62,1.0,1.24)] extrusionDepth:.06],{},pink);e.geometry.firstMaterial=plain(j%2?pink:pinkDeep,.55);}
        [piece(root,k,j) addChildNode:baked(lot)];
    }
}
// Behind the fence at the far end: a long brown wall with teeth, round towers under blue cones, and a gatehouse with a steep blue roof.
static void fortress(SCNNode *root){
    static NSImage *old=rubbleWall(9,{0x8f8066,0x7d7059,0x9c8d72,0x6e634f,0x877960},0x4a4236),*dim=rubbleWall(3,{0x6a6256,0x5b544a,0x746b5d,0x4f4941,0x645c50},0x37322c);
    auto brown=tiled(old,1,1),grey=tiled(dim,1,1);brown.lightingModelName=grey.lightingModelName=SCNLightingModelBlinn;
    Mason wall,towers;wall.scale=towers.scale=.24;const double z=-Golf::cliff-1.1;auto floor=[&](double x){return Golf::height({x,0,z});};
    const double base=floor(Golf::wallFrom)-3.2,top=floor(38)+5.2;auto blue=plain(0x3d6388,.6);
    wall.block({(Golf::wallFrom+Golf::wallTo)/2,base,z},{Golf::wallTo-Golf::wallFrom,top-base,1.6});
    wall.teeth({Golf::wallFrom+.4,top,z+.6},{Golf::wallTo-.4,top,z+.6},.62,.75,.4);
    auto cone=[&](V at,double r,double h){auto c=node(root,[SCNCone coneWithTopRadius:0 bottomRadius:r height:h],at+V{0,h/2,0},0);c.geometry.firstMaterial=blue;c.castsShadow=NO;};
    for(double x:{44.,49.5}){double h=top+2.6-base;towers.drum({x,base,z-.4},1.75,1.6,h,22);towers.drum({x,base+h-.5,z-.4},1.85,1.95,.5,22);cone({x,base+h,z-.4},2.3,4.4);}
    // Its gate between the towers' shoulder and the gatehouse.
    box(root,{38.5,floor(38.5)+1.6,z+.84},{3.0,4.4,.06},0x2a231d,.02);
    // Gatehouse: two storeys with a gable to the front, a dark door behind bars, red banners.
    const double gx=28,gw=9,gh=top+2.4;towers.block({gx,base,z-1.8},{gw,gh-base,6.4});const double front=z-1.8+3.2;
    {
        auto gable=[SCNShape shapeWithPath:[&]{auto p=[NSBezierPath bezierPath];[p moveToPoint:{-gw/2,0}];[p lineToPoint:{gw/2,0}];[p lineToPoint:{0,6.6}];[p closePath];return p;}() extrusionDepth:6.2];
        SCNMaterial *side=[grey copy];side.diffuse.contentsTransform=SCNMatrix4MakeScale(2.2,1.6,1);gable.materials=@[side,side,blue];
        auto n=[SCNNode nodeWithGeometry:gable];n.position=xyz({gx,gh,z-1.8});n.castsShadow=NO;[root addChildNode:n];
        // The roof stands proud of the gable.
        for(double s:{-1.,1.}){double l=std::hypot(gw/2+.5,6.6*(gw/2+.5)/(gw/2));auto r=box(root,{gx+s*(gw/4-.1),gh+3.35,z-1.8},{l,.22,7.0},0);r.geometry.firstMaterial=blue;r.eulerAngles=xyz({0,0,-s*std::atan2(6.6,gw/2)});r.castsShadow=NO;}
        const double y=floor(gx);box(root,{gx,y+1.9,front+.03},{2.8,4.6,.08},0x17120f,.02);
        for(int i=-3;i<4;i++)box(root,{gx+i*.38,y+1.9,front+.10},{.07,4.6,.05},0x51483d);for(int i=0;i<4;i++)box(root,{gx,y+.5+i*1.1,front+.10},{2.8,.07,.05},0x51483d);
        for(double s:{-1.,1.}){box(root,{gx+s*2.7,y+3.0,front+.05},{.95,3.7,.06},0xb01c28,.01);box(root,{gx+s*2.7,y+3.2,front+.09},{.3,1.9,.03},0xecd9a4);}
        for(double x:{-1.,1.})box(root,{gx+x*2.2,gh-1.3,front+.04},{.8,1.5,.06},0x17120f,.02);
    }
    for(double x:{Golf::wallFrom+1.,Golf::wallTo-1.}){double h=top+1.1-base;towers.drum({x,base,z},1.5,1.4,h,20);cone({x,base+h,z},1.95,3.3);}
    wall.built(root,brown).castsShadow=NO;towers.built(root,grey).castsShadow=NO;
}
static void lighthouse(SCNNode *root){
    V at=surfaceAt({75.6,0,12});at.y-=.6;Painted m;double y=0,r=1.25;
    for(int k=0;k<7;k++){double next=r-.085;m.tube(at+V{0,y,0},at+V{0,y+1.5,0},r,next,k%2?0xf1ece0:0xb8262e,20);y+=1.5;r=next;}
    m.tube(at+V{0,y,0},at+V{0,y+.22,0},1.05,1.05,0x3a3230,20);m.dome(at+V{0,y+.22,0},{0,1,0},1.05,.01,0x3a3230,0x3a3230);
    m.tube(at+V{0,y+.2,0},at+V{0,y+1.25,0},.5,.5,0xfff3c4,16);m.tube(at+V{0,y+1.25,0},at+V{0,y+2.0,0},.74,.02,0xb8262e,18);
    auto n=[SCNNode nodeWithGeometry:m.made()];n.castsShadow=NO;[root addChildNode:n];
}
// The wood. Each tree is two crossed cards with a picture of the project's own tree model on them: --golf wood bakes the pictures.
static void forest(SCNNode *root){
    std::vector<SCNVector3> p,q;std::vector<CGPoint> uv;std::vector<float> tint;std::vector<unsigned> tri;
    auto hash=[](int a,int b){double h=std::sin(a*127.1+b*311.7)*43758.5453;return h-std::floor(h);};
    // How far behind the fence each row stands: tall narrow ones in front, broad dark crowns above them.
    static constexpr double rows[]={75.6,77.6,80.2,83.4};
    for(int side=0;side<4;side++)for(int row=0;row<4;row++)for(int i=0;;i++){
        double pitch=row<2?2.5:3.7,u=-86+i*pitch+(row%2)*pitch*.5+(hash(i,side*4+row)-.5)*1.3;if(u>86)break;
        double far=rows[row]+(hash(i+40,side*4+row)-.5)*1.2;V at=side==0?V{u,0,-far}:side==1?V{far,0,u}:side==2?V{u,0,far}:V{-far,0,u};
        // Cliffs and the fortress stand in the first rows' place.
        bool stone=(side==3&&u<13)||(side==0&&(u<-23||(u>Golf::wallFrom-2&&u<Golf::wallTo+2)));if(stone&&row<2)continue;
        if(side==1&&row<2&&std::abs(u-12)<2.4)continue;
        const bool tall=row<2;double w=(tall?4.3:7.4)*(.85+.35*hash(i,7+row)),h=(tall?7.0:8.8)*(.80+.42*hash(i,side+17+row));int cell=(tall?0:2)+(hash(i,side+31)>.5);
        V edge=at;edge.x=std::clamp(edge.x,-80.,80.);edge.z=std::clamp(edge.z,-80.,80.);at.y=Golf::height(edge)-.35;
        V in=unit(V{-at.x,0,-at.z}),n=unit(in*.75+V{0,.8,0});float tone=float((tall?.92:.60)*(.78+.42*hash(i,side*9+row)));float warm=float(.9+.25*hash(i,side+77));double a=hash(i,side+3)*M_PI;
        for(int c=0;c<2;c++){
            V d{std::cos(a+c*M_PI_2),0,std::sin(a+c*M_PI_2)};unsigned f=unsigned(p.size());
            for(int k=0;k<4;k++){bool right=k==1||k==2,up=k>1;p.push_back(xyz(at+d*(right?w/2:-w/2)+V{0,up?h:0,0}));q.push_back(xyz(n));
                uv.push_back(CGPointMake((cell+(right?.995:.005))/4.,up?.004:.996));float foot=up?1:.62f;tint.insert(tint.end(),{tone*warm*foot,tone*foot,tone*.86f*foot,1.f});}
            tri.insert(tri.end(),{f,f+1,f+2,f,f+2,f+3});
        }
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:q.data() count:q.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()],groundTint(tint)] elements:@[el]];
    auto m=skin(@"woods_diff",nil,@"woods_mask");m.lightingModelName=SCNLightingModelLambert;m.selfIllumination.contents=rgb(0x343434);
    // Leaf or no leaf: a half-clear edge would keep the sky it was drawn over, as a pale line round every tree.
    m.shaderModifiers=@{SCNShaderModifierEntryPointFragment:@"#pragma transparent\n#pragma body\nif(_output.color.a<0.5)discard_fragment();_output.color.rgb/=_output.color.a;_output.color.a=1.0;"};g.firstMaterial=m;
    auto n=[SCNNode nodeWithGeometry:g];n.castsShadow=NO;n.renderingOrder=-50;[root addChildNode:n];   // before the leafy trees that blend over it
}
// Four pictures side by side, two narrow trees leafy to the ground and two broad crowns, from copies of the CC0 tree the course already has.
static bool bakeWood(NSString *folder){
    constexpr int cell=512,high=640;auto studio=[SCNScene scene];auto root=studio.rootNode;
    auto tree=[SCNNode node];auto bark=skin(@"tree_small_02_branch_diff_1k"),leaves=skin(@"tree_small_02_leaves_diff_1k",nil,@"tree_small_02_opacity"),trunk=skin(@"tree_small_02_diff_1k");
    prop(tree,@"Tree0",bark);prop(tree,@"Tree1",leaves);prop(tree,@"Tree2",trunk);
    SCNVector3 lo,hi;[tree getBoundingBoxMin:&lo max:&hi];double tall=hi.y-lo.y,wide=std::max(hi.x-lo.x,hi.z-lo.z);
    for(int c=0;c<4;c++){
        auto put=[&](double x,double y,double sx,double sy,double yaw){auto t=[tree clone];t.position=xyz({c+.5+x,y,0});t.scale=xyz({sx/wide,sy/tall,sx/wide});t.eulerAngles=xyz({0,yaw,0});[root addChildNode:t];};
        if(c<2)for(int k=0;k<9;k++){double t=k/8.;put(.10*std::sin(k*2.3+c*2),-.42+t*.92,.66-.26*t,.72,k*1.7+c);}
        else for(int k=0;k<8;k++){double a=k*2.4+c;put(.17*std::cos(a),(k<3?-.35:.02)+.17*std::sin(a),.56,k<3?.85:.92,a);}
    }
    auto eye=node(root,nil,{2,.625,6},0);eye.camera=[SCNCamera camera];eye.camera.usesOrthographicProjection=YES;eye.camera.orthographicScale=.625;eye.camera.zNear=.1;eye.camera.zFar=20;
    auto lamp=node(root,nil,{},0);lamp.light=[SCNLight light];lamp.light.type=SCNLightTypeDirectional;lamp.light.intensity=1250;lamp.eulerAngles=xyz({-1.0,-.35,0});
    auto fill=node(root,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=520;
    auto r=[SCNRenderer rendererWithDevice:nil options:nil];r.scene=studio;r.pointOfView=eye;
    auto save=[&](NSString *name){
        auto pic=[r snapshotAtTime:0 withSize:CGSizeMake(4*cell,high) antialiasingMode:SCNAntialiasingModeMultisampling4X];auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
        return bool([[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.84}] writeToFile:[folder stringByAppendingPathComponent:name] atomically:YES]);
    };
    studio.background.contents=rgb(0x2c3f1c);if(!save(@"woods_diff.jpg"))return false;
    studio.background.contents=NSColor.blackColor;for(SCNMaterial *m in @[bark,leaves,trunk]){m.lightingModelName=SCNLightingModelConstant;m.diffuse.contents=NSColor.whiteColor;}
    return save(@"woods_mask.jpg");
}
// Long grass, all of it in a few meshes that share one material. The shader lays each clump over as the cart, or whoever fell off it, comes through.
struct Meadow {
    struct Patch {std::vector<SCNVector3> p,q;std::vector<float> c;std::vector<CGPoint> root,foot;std::vector<unsigned> tri;};
    std::map<int,Patch> patches;
    // pts are about the clump's own root; at is where that root stands.
    void add(const Painted &m,V at,double yaw,V size,double lay){
        auto &b=patches[int((at.x+80)/40)*8+int((at.z+80)/40)];unsigned first=unsigned(b.p.size());double c=std::cos(yaw),s=std::sin(yaw);
        for(size_t i=0;i<m.p.size();i++){
            V p{m.p[i].x*size.x,m.p[i].y*size.y,m.p[i].z*size.z},q{m.n[i].x,m.n[i].y,m.n[i].z};
            b.p.push_back(xyz(at+V{p.x*c+p.z*s,p.y,p.z*c-p.x*s}));b.q.push_back(xyz({q.x*c+q.z*s,q.y,q.z*c-q.x*s}));b.root.push_back(CGPointMake(at.x,at.z));b.foot.push_back(CGPointMake(at.y,lay));
        }
        b.c.insert(b.c.end(),m.c.begin(),m.c.end());for(unsigned t:m.tri)b.tri.push_back(first+t);
    }
    SCNMaterial *built(SCNNode *root){
        auto m=[SCNMaterial material];m.doubleSided=YES;m.diffuse.contents=NSColor.whiteColor;
        m.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:@"#pragma arguments\nfloat4 cart;\nfloat4 fallen;\n#pragma body\n"
            "float3 stem=float3(_geometry.texcoords[0].x,_geometry.texcoords[1].x,_geometry.texcoords[0].y);float lay=_geometry.texcoords[1].y;"
            "float2 ahead=float2(sin(cart.w),-cos(cart.w)),right=float2(cos(cart.w),sin(cart.w));float3 gap=stem-cart.xyz;"
            "float gx=dot(gap.xz,right),gz=dot(gap.xz,ahead);float press=abs(gap.y)>1.2?0.0:smoothstep(0.0,1.0,(1.35-max(abs(gx)/1.25,abs(gz)/1.9))/0.5);"
            "float2 away=right*(gx<0.0?-0.8:0.8)+ahead*(gz>0.0?0.9:-0.5);"
            "float2 body=stem.xz-fallen.xz;float under=abs(stem.y-fallen.y)>0.9?0.0:fallen.w*smoothstep(0.0,1.0,(1.15-length(body))/0.6);"
            "if(under>press){press=under;away=body+float2(0.001,0.0);}"
            "if(press>0.0){away=normalize(away);float3 axis=float3(away.y,0.0,-away.x);float angle=lay*press,c=cos(angle),s=sin(angle);"
            "float3 v=_geometry.position.xyz-stem;_geometry.position.xyz=stem+v*c+cross(axis,v)*s+axis*dot(axis,v)*(1.0-c);"
            "float3 n=_geometry.normal;_geometry.normal=n*c+cross(axis,n)*s+axis*dot(axis,n)*(1.0-c);}\n"};
        [m setValue:[NSValue valueWithSCNVector4:SCNVector4Make(0,-99,0,0)] forKey:@"cart"];[m setValue:[NSValue valueWithSCNVector4:SCNVector4Make(0,-99,0,0)] forKey:@"fallen"];
        for(auto &[k,b]:patches){
            auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:b.tri.data() length:b.tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:b.tri.size()/3 bytesPerIndex:4];
            auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:b.p.data() count:b.p.size()],[SCNGeometrySource geometrySourceWithNormals:b.q.data() count:b.q.size()],groundTint(b.c),
                [SCNGeometrySource geometrySourceWithTextureCoordinates:b.root.data() count:b.root.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:b.foot.data() count:b.foot.size()]] elements:@[el]];
            g.firstMaterial=m;[root addChildNode:[SCNNode nodeWithGeometry:g]];
        }
        return m;
    }
};
// A low round cushion of long grass, light at the tips: the original's banks are rows of these. Lean enough to plant by the hundred.
static Painted cushion(int seed){
    Painted m;
    for(int i=0;i<160;i++){
        double a=i*2.39996+seed,u=(i+.5)/160,r=.52*std::sqrt(u),h=(.60+.10*std::sin(i*5.3+seed))*std::sqrt(1.12-u);V out{std::cos(a),0,std::sin(a)},side{-out.z,0,out.x};
        V from=out*r,tip=from+out*(.05+.13*u)+V{0,h,0},mid=from+out*(.03+.07*u)+V{0,h*.62,0},up=unit(out*(.35+.6*u)+V{0,.8,0});int low=0x3f5c24,half=i%3?0x7a9c38:0x6b8f33,top=i%4==0?0xc3cf62:i%2?0xa3bb48:0x8fae42;
        unsigned f=m.add(from-side*.022,up,low);m.add(from+side*.022,up,low);m.add(mid-side*.027,up,half);m.add(mid+side*.027,up,half);m.add(tip,up,top);
        m.tri.insert(m.tri.end(),{f,f+1,f+3,f,f+3,f+2,f+2,f+3,f+4});
    }
    return m;
}
// Room for something soft on the ground here?
static bool open(V p,double r){
    if(std::max(std::abs(p.x),std::abs(p.z))>Golf::fence-1.2||Golf::height(p)<.05||Golf::sand(p)>.3)return false;
    auto near=[&](double x,double z,double d){return std::hypot(p.x-x,p.z-z)<d+r;};
    for(V a:Golf::stamps)if(near(a.x,a.z,2.9))return false;for(V a:Golf::statues)if(near(a.x,a.z,.7))return false;for(V a:Golf::trees)if(near(a.x,a.z,.3))return false;
    for(V a:Golf::signs)if(near(a.x,a.z,1.3))return false;for(V a:Golf::huts)if(near(a.x,a.z,2.1))return false;for(V a:Golf::planters)if(near(a.x,a.z,1.0))return false;
    for(auto &a:Golf::rocks)if(near(a.x,a.z,std::max(a.hx,a.hz)+.1))return false;
    {V q=Golf::bridgeLocal(p);if(std::abs(q.x)<Golf::bridgeWide+.4+r&&std::abs(q.z)<Golf::bridgeLong+1+r)return false;}
    for(V a:Golf::holes)if(near(a.x,a.z,1.6))return false;for(auto &a:Golf::posts)if(near(a.x,a.z,.55))return false;
    for(auto &a:Golf::sets)if(near(a.x,a.z,std::hypot(a.hx,a.hz)))return false;
    return !(std::abs(p.x)<5+r&&p.z>1&&p.z<14);   // the ramp
}
// Paved edges: a mown path between two kerbs, and a kerb round every green, broken where a path comes in.
static std::vector<std::vector<V>> ways;
static void paths(SCNNode *root,SCNMaterial *lawn,SCNMaterial *stone){
    // On from the first green to the third; from the fifth green to the second on the far side of the creek; from the eighth to the fourth.
    ways.push_back(curve({{10.4,0,27.2},{13.4,0,28.4},{17.2,0,28.7},{21.4,0,28.0},{25.4,0,25.8},{28.4,0,23.4},{30.6,0,21.8}}));
    ways.push_back(curve({{5.2,0,-35.6},{2.2,0,-33.2},{-.8,0,-29.6},{-2.8,0,-25.0},{-5.0,0,-20.6},{-9.0,0,-17.0},{-13.0,0,-14.6},{-15.8,0,-13.5}}));
    ways.push_back(curve({{-47.6,0,-21.6},{-45.6,0,-25.0},{-43.4,0,-29.0},{-41.2,0,-32.6},{-39.4,0,-34.8}}));
    // Over the bridge: from the third green along the creek to the planks, and from the planks to the path at the fifth.
    const V near=landing(1),over=landing(-1);
    ways.push_back(curve({near,near+V{-.1,0,1.3},{9.7,0,7.2},{12.6,0,7.5},{16.8,0,7.4},{22,0,6.9},{27,0,8.4},{30.4,0,11.8},{31.9,0,14.8}}));
    ways.push_back(curve({over,over+V{.25,0,-1.8},{10.5,0,-11},{8.7,0,-15.2},{7,0,-19.6},{5.3,0,-24},{3.2,0,-28},{1.3,0,-30.6}}));
    for(size_t w=1;w<ways.size();w++){
        strip(root,ways[w],-1.35,1.35,.018+.002*(w>3),0,lawn,2.6);
        // No kerb across the mouth of another path.
        for(double s:{-1.,1.}){
            std::vector<V> run;auto lay=[&]{if(run.size()>4)strip(root,run,s*1.52-.17,s*1.52+.17,.004,.05,stone,1.9);run.clear();};auto &way=ways[w];
            for(size_t i=0;i<way.size();i++){
                V d=unit(way[std::min(i+1,way.size()-1)]-way[i?i-1:0]),p=way[i]+V{-d.z,0,d.x}*(s*1.52);bool gap=false;
                for(size_t o=1;o<ways.size();o++)if(o!=w)for(size_t k=0;k<ways[o].size();k+=2)gap|=std::hypot(ways[o][k].x-p.x,ways[o][k].z-p.z)<1.5;
                if(gap)lay();else run.push_back(way[i]);
            }
            lay();
        }
    }
    // Slabs where the turf ends and the planks begin.
    for(int s:{-1,1}){std::vector<V> slab;for(double z=0;z<=2.4;z+=.3)slab.push_back(Golf::bridgeWorld({0,0,s*(Golf::bridgeLong-.05+z)}));strip(root,slab,-1.78,1.78,.030,0,stone,1.9);}
    for(V at:Golf::holes){
        std::vector<V> run;auto lay=[&]{if(run.size()>4)strip(root,run,-.17,.17,.004,.05,stone,1.9);run.clear();};
        for(int k=0;k<=132;k++){
            double a=k*2*M_PI/132;V p=at+V{7.35*std::cos(a),0,6.32*std::sin(a)};bool gap=Golf::height(p)<.06||Golf::sand(p)>.25;
            for(auto &w:ways)for(size_t i=0;i<w.size();i+=2)gap|=std::hypot(w[i].x-p.x,w[i].z-p.z)<1.5;
            if(gap)lay();else run.push_back(p);
        }
        lay();
    }
}
// The grey path along the inside of the fence, past the back of the huts, as in the original. It stops at the creek.
static constexpr double lap=65.0;
static void perimeter(SCNNode *root,SCNMaterial *stone){
    std::vector<V> run;auto lay=[&]{if(run.size()>4)strip(root,run,-.62,.62,.012,0,stone,1.9);run.clear();};
    constexpr double turn=7,flat=2*(lap-turn),bend=turn*M_PI_2,round=4*(flat+bend);const int steps=int(round/.4);
    for(int i=0;i<=steps;i++){
        double u=round*i/steps;int side=std::min(3,int(u/(flat+bend)));u-=side*(flat+bend);
        // One side runs from corner to corner, then a quarter of a circle.
        V p=u<flat?V{u-flat/2,0,-lap}:V{flat/2+turn*std::sin((u-flat)/turn),0,-lap+turn-turn*std::cos((u-flat)/turn)};
        for(int k=0;k<side;k++)p={-p.z,0,p.x};
        bool gap=Golf::height(p)<.06;for(V h:Golf::huts)gap|=std::hypot(h.x-p.x,h.z-p.z)<2.75;
        if(gap)lay();else run.push_back(p);
    }
    lay();
}
// A clipped-looking round bush, grey-green, leaves standing out all over it.
static Painted globe(int seed){
    Painted m;const V mid{0,.66,0};
    // A dark heart, so that the wood behind does not show between the leaves.
    constexpr int rings=7,around=12;unsigned first=unsigned(m.p.size());
    for(int j=0;j<=rings;j++)for(int k=0;k<=around;k++){double e=j*M_PI/rings,a=k*2*M_PI/around;V o{std::sin(e)*std::cos(a),std::cos(e),std::sin(e)*std::sin(a)};m.add(mid+o*.66,o,o.y>.2?0x55753a:0x35502a);}
    for(int j=0;j<rings;j++)for(int k=0;k<around;k++){unsigned i=first+j*(around+1)+k,n=i+around+1;m.tri.insert(m.tri.end(),{i,i+1,n+1,i,n+1,n});}
    for(int i=0;i<260;i++){
        double a=i*2.39996+seed,y=1-1.7*(i+.5)/260,r=std::sqrt(std::max(0.,1-y*y));V out{r*std::cos(a),y,r*std::sin(a)};
        double reach=.24+.06*std::sin(3*a+seed)+.05*std::sin(i*5.1);V across=unit({-out.z+1e-6,.5*std::sin(i*1.7),out.x});
        m.blade(mid+out*.58,unit(out+across*(.5*std::sin(i*2.9))+V{0,.25,0})*reach,across*.075,out,0x4c6b38,i%4==0?0xa0b878:i%2?0x7f9c58:0x6d8c4c);
    }
    return m;
}
// Just outside the wire, wherever neither cliff, castle, ship nor windmill stands there.
static void hedgehogs(Meadow &field){
    static const Painted kinds[]={globe(0),globe(3),globe(7)};
    for(int side=0;side<4;side++)for(int i=0;i<19;i++){
        double u=-63+i*7+1.6*std::sin(i*2.3+side*1.9),d=70.1+.35*std::sin(i*3.7+side);const bool far=side<2;const double way=side%2?1:-1;V p=far?V{u,0,way*d}:V{way*d,0,u};bool stone;Golf::outer(p,far,way,stone);
        if(Golf::height(p)<.05||(far&&way<0&&Golf::walled(p.x))||std::hypot(p.x-Golf::windmill.x,p.z-Golf::windmill.z)<4)continue;
        if(p.z<-Golf::fence&&std::abs(p.x-Golf::ship.x)<Golf::shipLong+2)continue;
        bool clear=true;for(auto &k:Golf::rocks)clear&=std::hypot(p.x-k.x,p.z-k.z)>std::max(k.hx,k.hz)+1;
        for(int j=0;j<Golf::beltCount;j++)clear&=!Golf::beltStands(j)||(p-Golf::belt(j)).len()>.9;
        if(!clear)continue;double s=1.0+.18*std::sin(i*1.3+side*2);field.add(kinds[(i+side)%3],surfaceAt(p)-V{0,.06,0},i*1.7,{s,s*.95,s},0);
    }
}
static SCNMaterial *grass;
static void banks(Meadow &field){
    static const Painted kinds[]={cushion(0),cushion(2),cushion(5),cushion(8)};int seed=0;std::vector<V> put;
    auto plant=[&](V at,double size,double r=.35){
        at.y=0;if(!open(at,r))return;for(auto &w:ways)for(size_t i=0;i<w.size();i+=2)if(std::hypot(w[i].x-at.x,w[i].z-at.z)<2.0)return;
        seed++;double s=size*(.9+.25*std::sin(seed*2.7)),tall=s*(.92+.2*std::cos(seed*1.9));field.add(kinds[seed%4],surfaceAt(at)-V{0,.03,0},seed*2.1,{s,tall,s},1.25);
    };
    // Both sides of the paths, in long runs with gaps to drive through.
    for(size_t w=1;w<ways.size();w++)for(double s:{-1.,1.}){
        double run=0;for(size_t i=1;i+1<ways[w].size();i++){run+=(ways[w][i]-ways[w][i-1]).len();if(std::fmod(run+(s>0?4.5:0),11.)>7.6)continue;if(i%2)continue;V d=unit(ways[w][i+1]-ways[w][i-1]);plant(ways[w][i]+V{-d.z,0,d.x}*(s*(2.35+.12*std::sin(i*1.7))),.98);}
    }
    // Behind each green, away from the tee, so the flag is still seen on the way in.
    for(V at:Golf::holes)for(int k=-7;k<=7;k++){if(k>-2&&k<1)continue;double a=-M_PI_2+k*.105+.3*std::sin(at.x);plant(at+V{8.5*std::cos(a),0,7.5*std::sin(a)},1.02);}
    // Down both banks of the creek, two or three together.
    for(int i=0;i<27;i++)for(double s:{-1.,1.}){double x=-64+i*4.9+(s>0?2.2:0);for(int k=0;k<2+(i+(s>0))%2;k++){double u=x+k*.82;plant({u,0,Golf::creek(u)+s*(5.0+.35*std::sin(i*3.+k*2))},.92+.1*std::sin(i+k*2.));}}
    // Bushes at the four corners of the bridge.
    for(int s:{-1,1})for(int e:{-1,1})for(int k=0;k<3;k++){V at=Golf::bridgeWorld({s*(2.45+.5*(k%2)),0,e*(Golf::bridgeLong-.45+.62*k)});seed++;double z=.95+.12*std::sin(seed*2.);field.add(kinds[seed%4],surfaceAt(at)-V{0,.03,0},seed*2.1,{z,z,z},1.25);}
    // In front of the pyramid, the castles and the huts, and here and there along the fence.
    auto row=[&](V from,V to,double size){double l=(to-from).len();for(double u=0;u<=l;u+=.66)plant(from+(to-from)*(u/l)+V{0,0,.12*std::sin(u*5)},size);};
    row({-21.5,0,-34.2},{-10.8,0,-33.6},1.0);row({40,0,-13.4},{44,0,-19.6},1.0);row({-35.5,0,33.6},{-28,0,35.8},1.0);row({31.8,0,-57.6},{39,0,-57.2},.9);row({56.4,0,-37},{57.2,0,-44},.9);
    for(int side=0;side<4;side++)for(int i=0;i<13;i++){double u=-60+i*10+4*std::sin(i*2.+side);V p=side==0?V{u,0,-66.4}:side==1?V{66.4,0,u}:side==2?V{u,0,66.4}:V{-66.4,0,u};plant(p,1.25);}
    hedgehogs(field);
}
}

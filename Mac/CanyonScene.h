#include "../Unreal/Source/Claims/Canyon.h"
static Canyon hill;
static bool outdoors=false,menu=true,padUI=false;
static int selection=1,hillHigh=0;
static std::vector<Canyon> hillTape;
static const Canyon& runNow(){return replay?hillTape[cursor]:hill;}
static SCNScene *roofScene,*valley;
static SCNNode *lens,*distant,*hero,*sunlight,*hoops[3],*bands[2];
static SCNNode *obstacles[19];
static SCNGeometry *landscape(bool flat){
    std::vector<SCNVector3> pts,normals;
    std::vector<CGPoint> uv;
    std::vector<unsigned> tri;
    for(unsigned j=0;j<=620;j++)for(unsigned i=0;i<=144;i++){
        double x=(double(i)-72)*.25,z=8.-j*.25;
        double h=Canyon::ground(x,z,flat);
        pts.push_back(xyz({x,h,z}));
        normals.push_back(xyz(unit({(h-Canyon::ground(x+.02,z,flat))*50,1,(h-Canyon::ground(x,z+.02,flat))*50})));
        uv.push_back(CGPointMake(x/5,z/5));
        if(i&&j){unsigned k=j*145+i;tri.insert(tri.end(),{k-146,k-145,k,k-146,k,k-1});}
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto geo=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:pts.data() count:pts.size()],[SCNGeometrySource geometrySourceWithNormals:normals.data() count:pts.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]];
    repeatMap(geo.firstMaterial.diffuse,surface(@"dry_ground_rocksDiffuse"),1,1);
    repeatMap(geo.firstMaterial.normal,surface(@"dry_ground_rocksnor_gl"),1,1);
    return geo;
}
// Weathered sandstone with sloping strata. Keep the collision silhouette close
// to the inscribed sphere while breaking up the horizon on the canyon walls.
static SCNGeometry *outcrop(int seed,bool obstacle){
    std::vector<SCNVector3> positions,normals;
    std::vector<CGPoint> coords;
    std::vector<unsigned> indices;
    const int n=22;
    for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
        double u=i*6.2831853/n,v=(j*1./n-.5)*3.14159265;
        V p={cos(u)*cos(v),sin(v),sin(u)*cos(v)};
        auto shape=[&](double x){return std::copysign(pow(std::abs(x),obstacle?.81:.53),x);};
        double scale=1+(obstacle?.042:.095)*(sin(p.x*6+p.z*3+seed)+cos(p.y*14+seed+p.x*2)+.4*sin(p.z*13+p.y*38));
        V q={shape(p.x),shape(p.y),shape(p.z)};
        q.x+=p.y*(obstacle?.04:.19)*sin(seed);
        positions.push_back(xyz(q*scale));
        normals.push_back(xyz(unit({p.x,p.y+.17*cos(14*p.y+seed+p.x*2),p.z})));
        coords.push_back(CGPointMake(i*1./n,j*1./n));
        if(i&&j){unsigned k=j*(n+1)+i;indices.insert(indices.end(),{k-n-2,k,k-n-1,k-n-2,k-1,k});}
    }
    auto elem=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:indices.data() length:indices.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:indices.size()/3 bytesPerIndex:4];
    return [SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:positions.data() count:positions.size()],[SCNGeometrySource geometrySourceWithNormals:normals.data() count:normals.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:coords.data() count:coords.size()]] elements:@[elem]];
}
static void makeValley(bool flat){
    valley=[SCNScene scene];auto stage=valley.rootNode;
    valley.fogColor=rgb(0xe7c5a4);valley.fogStartDistance=26;valley.fogEndDistance=208;
    lens=node(stage,nil,{},0);lens.camera=[SCNCamera camera];lens.camera.zFar=175;
    hero=node(stage,nil,{},0);
    distant=node(stage,[SCNSphere sphereWithRadius:96],{},white);
    distant.scale=xyz({-1,1,1});distant.castsShadow=NO;
    auto skyMat=distant.geometry.firstMaterial;skyMat.doubleSided=YES;
    skyMat.lightingModelName=SCNLightingModelConstant;skyMat.diffuse.contents=surface(@"Desert");
    sunlight=node(stage,nil,{-9,12,4},0);[sunlight lookAt:xyz({0,0,0})];
    auto sun=[SCNLight light];sunlight.light=sun;sun.type=SCNLightTypeDirectional;
    sun.color=rgb(0xffe7ca);sun.intensity=1360;sun.castsShadow=YES;
    sun.shadowColor=[NSColor colorWithWhite:0 alpha:.62];sun.shadowRadius=3;sun.shadowSampleCount=6;
    sun.orthographicScale=13;sun.shadowMapSize=CGSizeMake(2048,2048);
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;
    fill.light.intensity=610;fill.light.color=rgb(0xc6dafa);
    auto floor=node(stage,landscape(flat),{},white);
    repeatMap(floor.geometry.firstMaterial.diffuse,surface(@"dry_ground_rocksDiffuse"),1,1);
    auto stone=surface(@"sandstone_cracksDiffuse"),bump=surface(@"sandstone_cracksnor_gl");
    auto rock=[&](V p,V size,int tint){
        auto shape=outcrop(int(p.z*21),tint==0xc2ac94);
        auto b=node(stage,shape,p,tint);b.scale=xyz(size);
        auto mat=shape.firstMaterial;mat.doubleSided=YES;
        repeatMap(mat.diffuse,stone,std::max(1.,size.x*1.55),std::max(1.,size.y*.7));
        repeatMap(mat.normal,bump,std::max(1.,size.x*1.55),std::max(1.,size.y*.7));
        mat.multiply.contents=rgb(tint);
        return b;
    };
    for(int i=0;i<55;i++){
        double side=i%2?1:-1,z=5.-i*2.65,x=side*(15+i*11%5);
        double h=Canyon::ground(side*9,z,flat);
        double r=3.4+(i*7%13)*.21;
        auto b=rock({x,h,z},{r,2.+i*17%8,5.1},i%3?0xc99878:0xcca58a);
        b.eulerAngles=xyz({.13*sin(i),i*.52,.14*cos(i)});
        for(int k=0;k<4;k++){
            double px=side*(8.6+.45*k),pz=z+.73*k;
            double scale=.12+.19*(i*k%4);
            rock({px,Canyon::ground(px,pz,flat),pz},{scale,.84*scale,scale},0xad8260);
        }
        if(i%3==0){
            V p={side*8.35,Canyon::ground(side*8.35,z,flat)-.15,z};
            pipe3(stage,p,p+V{0,1.65,0},.102,0x495d37);
            for(double s:{-1.,1.}){
                V a=p+V{0,.73+s*.15,0},b=a+V{s*.32,.08,0};
                pipe3(stage,a,b,.069,0x566941);pipe3(stage,b,b+V{0,.42,0},.07,0x566941);
            }
        }
    }
    if(flat){
        for(int i=0;i<3;i++){
            auto ring=node(stage,[SCNTorus torusWithRingRadius:1.85 pipeRadius:.083],Canyon::ring(i),flame);
            ring.eulerAngles=xyz({M_PI_2,0,0});hoops[i]=ring;
        }
        for(int i=0;i<2;i++){
            double x=i?1.4:-1.4;
            pipe3(stage,{x,-.2,-1},{x,2.1,-1},.13,0x68422e);
            bands[i]=pipe3(stage,{0,0,0},{0,1,0},.048,0x392b27);
        }
    }else{
        int i=0;
        for(auto b:rocks)obstacles[i++]=rock(Canyon::center(b),{b.r,b.r,b.r},0xc2ac94);
        for(double x:{-6.,6.}){
            V p={x,Canyon::ground(x,-Canyon::finish),-Canyon::finish};
            pipe3(stage,p,p+V{0,5,0},.09,white);
            for(int j=0;j<6;j++)for(int k=0;k<3;k++)
                box(stage,p+V{(j+.5)*(x>0?-1:1)*.29,4.+.29*k,0},{.29,.29,.04},(j+k)%2?dark:white);
        }
    }
}
static void syncHill(){
    const auto& c=runNow();
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    animateRunner(c.man,hero,fabric);
    V hip=c.man.body[0],p=hip;
    if(c.sling){
        for(int i=0;i<3;i++)hoops[i].geometry.firstMaterial.diffuse.contents=rgb(c.targets&(1<<i)?lime:flame);
        for(int i=0;i<2;i++){
            bands[i].hidden=c.state>=Canyon::Flying;
            V start={i?1.4:-1.4,2.1,-1};
            aim(bands[i],start,hip);bands[i].scale=xyz({1,(hip-start).len(),1});
        }
    }
    double h=Canyon::ground(p.x,p.z,c.sling);
    double side=replay?3.2:.85;
    V eye={p.x+side,std::max(h+(c.sling?2.6:4.6),p.y+2.15),p.z+(c.sling?4.4+2.2*std::max(0.,1.-(c.state==Canyon::Flying||c.state==Canyon::Done?c.time:0.)*2):5.6)};
    if(!c.sling){
        eye.x=std::clamp(p.x*.75+side,-6.8,6.8);
        eye.y=std::max(eye.y,Canyon::ground(eye.x,eye.z)+2.45);
        for(int i=1;i<9;i++){
            double t=i*.1;
            V ray=p+(eye-p)*t;
            double extra=Canyon::ground(ray.x,ray.z)+.12-ray.y;
            if(extra>0)eye.y+=std::min(.7,extra/t);
        }
    }
    lens.position=xyz(eye);lens.camera.fieldOfView=c.sling?49:48;
    [lens lookAt:xyz({p.x,p.y+(c.sling?(.54+.8*std::max(0.,1.-(c.state>=Canyon::Flying?c.time:0.)*2)):-.55),p.z-1.65}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    distant.position=lens.position;sunlight.position=xyz(p+V{-9,12,4});
    if(!c.sling)for(int i=0;i<19;i++){
        V d=Canyon::center(rocks[i])-eye,line=p-eye;
        double t=dot(d,line)/dot(line,line);
        obstacles[i].opacity=t>0&&t<1.09&&(d-line*t).len()<rocks[i].r+.65?.12:1;
    }
    [SCNTransaction commit];
}

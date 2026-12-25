// Soft bed: a quilt draped over the mattress and pillows that give way under the
// actor's own skinned surface, so every body type gets its own hollow.
struct Bedding {
    V corner,along,across;          // foot end of the open edge, towards the head, away from the edge
    double length,width;
    int quilt,band,sheet,slip;      // colours
    double bandFrom,bandTo,cover;   // stripe and turned-down end, metres from the foot
    SCNNode *cloth=nil,*pillow[2]={};
    static constexpr double cell=.03,hang=.24,round=.055;
    int nx=0,ny=0;                  // cells over the mattress top
    std::vector<float> dent;        // lowest body surface over each cell, relaxed outwards
    double pressed=-1;
    // Contact read-out for the checks: deepest compression and touching area.
    double depth=0,area=0,headDepth=0;

    V at(double a,double y,double c)const{return corner+along*a+across*c+V{0,y,0};}
    double rest(double a,double c)const{
        // Long diagonal pulls plus a few shorter creases, calmer on the sheet.
        double calm=a>cover?.45:1;
        double w=std::sin(5.1*a+3.4*c+1.1*std::sin(2.3*c+a)),v=std::sin(11.7*c-6.2*a+1.7*std::sin(3.1*a));
        double crease=std::pow(std::abs(std::sin(7.3*a+10.9*c+1.9*std::sin(4.7*c))),9);
        double step=a>cover?-.022:std::exp(-std::pow((a-cover+.045)/.035,2))*.014;
        return Rest::bed+step+calm*(.007*w+.005*v-.011*crease);
    }
    double hollow(double a,double c)const{
        double x=std::clamp(a/cell-.5,0.,nx-1.001),y=std::clamp(c/cell-.5,0.,ny-1.001);
        int i=int(x),j=int(y);double u=x-i,v=y-j;
        auto d=[&](int i,int j){return double(dent[i*ny+j]);};
        return (d(i,j)*(1-v)+d(i,j+1)*v)*(1-u)+(d(i+1,j)*(1-v)+d(i+1,j+1)*v)*u;
    }
    static SCNGeometry *mesh(const std::vector<V> &p,const std::vector<simd_float3> &tint,int rows,int cols,bool wrap,double tile){
        std::vector<float> out;out.reserve(p.size()*11);
        for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
            auto q=[&](int a,int b){
                a=std::clamp(a,0,rows-1);b=wrap?(b+cols-1)%(cols-1):std::clamp(b,0,cols-1);
                return p[a*cols+b];
            };
            V n=unit(Drape::perpendicular(q(i,j+1)-q(i,j-1),q(i+1,j)-q(i-1,j)));
            V v=p[i*cols+j];auto c=tint[i*cols+j];
            for(double x:{v.x,v.y,v.z,n.x,n.y,n.z})out.push_back(float(x));
            out.push_back(float(i*tile));out.push_back(float(j*tile));
            out.push_back(c.x);out.push_back(c.y);out.push_back(c.z);
        }
        NSData *data=[NSData dataWithBytes:out.data() length:out.size()*4];
        auto src=[&](NSString *kind,int offset,int n){
            return [SCNGeometrySource geometrySourceWithData:data semantic:kind vectorCount:p.size() floatComponents:YES componentsPerVector:n bytesPerComponent:4 dataOffset:offset*4 dataStride:44];
        };
        std::vector<uint32_t> tri;tri.reserve(rows*cols*6);
        for(int i=0;i+1<rows;i++)for(int j=0;j+1<cols;j++){
            uint32_t a=i*cols+j,b=a+1,c=a+cols,d=c+1;
            for(uint32_t k:{a,b,c,b,d,c})tri.push_back(k);
        }
        auto faces=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4]
            primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
        return [SCNGeometry geometryWithSources:@[src(SCNGeometrySourceSemanticVertex,0,3),src(SCNGeometrySourceSemanticNormal,3,3),
            src(SCNGeometrySourceSemanticTexcoord,6,2),src(SCNGeometrySourceSemanticColor,8,3)] elements:@[faces]];
    }
    static simd_float3 shade(int c){
        // Vertex colours are linear.
        auto f=[](int v){return float(std::pow(v/255.,2.2));};
        return {f(c>>16&255),f(c>>8&255),f(c&255)};
    }
    static SCNMaterial *linen(){
        auto m=[SCNMaterial material];
        repeatMap(m.diffuse,grain(RoomFinish::Linen),1,1);
        m.specular.contents=rgb(0x070707);m.doubleSided=YES;return m;
    }
    void drawCloth(){
        int rows=int((length+hang)/cell)+1,cols=int((width+2*hang)/cell)+1;
        std::vector<V> p;std::vector<simd_float3> tint;
        // How far past the rounded edge a cell is: outward shift and drop.
        auto fall=[&](double over,double &out,double &drop){
            constexpr double arc=round*M_PI_2;
            if(over<=0){out=over;drop=0;}
            else if(over<arc){out=round*std::sin(over/round);drop=round*(1-std::cos(over/round));}
            else{out=round;drop=round+over-arc;}
        };
        for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
            double a=-hang+i*(length+hang)/(rows-1),c=-hang+j*(width+2*hang)/(cols-1);
            double outA,dropA,outC,dropC;
            fall(round-a,outA,dropA);
            bool near=c<width*.5;
            fall(near?round-c:c-width+round,outC,dropC);
            double x=round-outA,z=near?round-outC:width-round+outC,drop=std::max(dropA,dropC);
            double pleat=std::clamp((drop-.03)/.2,0.,1.);
            if(dropC>.03)z+=(near?-1:1)*pleat*(.012+.016*std::sin(13*a+2*std::sin(5*a)));
            if(dropA>.03)x-=pleat*(.012+.016*std::sin(14*c+1.3));
            double inA=std::clamp(x,0.,length),inC=std::clamp(z,0.,width);
            double y=rest(inA,inC);
            if(!dent.empty())y=std::min(y,hollow(inA,inC));
            p.push_back(at(x,y-drop,z));
            // Creases and hollows hold a little shadow.
            double low=std::max(0.,rest(inA,inC)-y),fold=rest(inA,inC)-Rest::bed;
            float dim=float(1-.62*std::min(1.,low/.055)+std::clamp(fold*7,-.16,.08)*(drop<.05));
            tint.push_back(shade(a>cover?sheet:a>bandFrom&&a<bandTo?band:quilt)*dim);
        }
        auto m=cloth.geometry.firstMaterial?:linen();
        cloth.geometry=mesh(p,tint,rows,cols,false,.05);cloth.geometry.firstMaterial=m;
    }
    void drawPillow(int k){
        constexpr int rows=25,cols=41;
        double ha=.25,hc=std::min(.40,width*.235),mid=length-.33,c=width*(k?.735:.265);
        std::vector<V> p;std::vector<simd_float3> tint;
        for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
            double v=M_PI*(i/(rows-1.)-.5),u=2*M_PI*(j%(cols-1))/(cols-1);
            auto sq=[](double x,double e){return std::copysign(std::pow(std::abs(x),e),x);};
            double r=std::pow(std::max(0.,std::cos(v)),.55);
            double a=mid+ha*r*sq(std::cos(u),.5),z=c+hc*r*sq(std::sin(u),.5),s=std::sin(v);
            // Full in the middle, thin at the seams, propped a little towards the headboard.
            double y=Rest::bed+.05+.088*sq(s,.8)*(s>0?1:.55)+.10*(a-mid)
                +.0045*std::sin(19*z+7*a)*std::max(0.,s);
            double full=y;
            if(!dent.empty()&&s>0)y=std::min(y,std::max(Rest::bed-.02,hollow(a,z)));
            p.push_back(at(a,y,z));
            tint.push_back(shade(slip)*float(1-.5*std::min(1.,(full-y)/.06)-.3*std::max(0.,-s)));
        }
        auto m=pillow[k].geometry.firstMaterial?:linen();
        pillow[k].geometry=mesh(p,tint,rows,cols,true,.04);pillow[k].geometry.firstMaterial=m;
    }
    void make(SCNNode *room){
        nx=int(length/cell);ny=int(width/cell);
        cloth=node(room,[SCNPlane planeWithWidth:1 height:1],{},white);cloth.geometry=nil;
        for(auto &n:pillow){n=[SCNNode node];[room addChildNode:n];}
        drawCloth();drawPillow(0);drawPillow(1);
    }
    // Rest the bed on the actor's skin. head: how far up the bed the actor's local origin is.
    void press(SCNNode *who,double nap,double head){
        if(nap==pressed)return;
        pressed=nap;depth=area=headDepth=0;
        if(nap<=0){dent.clear();drawCloth();drawPillow(0);return;}
        auto source=[who.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
        auto bytes=(const char*)source.data.bytes+source.dataOffset;
        std::vector<float> body(nx*ny,9);
        for(NSInteger i=0;i<source.vectorCount;i++){
            float v[3];memcpy(v,bytes+i*source.dataStride,12);
            double a=head-v[0],c=v[2];
            if(a<0||c<0||a>=length||c>=width||v[1]<Rest::bed-.2)continue;
            auto &low=body[std::min(nx-1,int(a/cell))*ny+std::min(ny-1,int(c/cell))];
            low=std::min(low,v[1]);
        }
        for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
            double a=(i+.5)*cell,c=(j+.5)*cell,low=body[i*ny+j],top=rest(a,c);
            bool cushion=a>length-.55&&c<width*.5;
            if(!cushion){if(c>round&&top-low>depth)depth=top-low;if(low<top+.004)area+=cell*cell;}
            else if(low<9)headDepth=std::max(headDepth,Rest::bed+.12-low);
        }
        // Fabric spans from the body back to rest height at a limited slope.
        dent=body;
        constexpr float slope=.62f*cell;
        for(int pass=0;pass<2;pass++){
            for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
                auto &d=dent[i*ny+j];
                if(i)d=std::min(d,dent[(i-1)*ny+j]+slope);if(j)d=std::min(d,dent[i*ny+j-1]+slope);
                if(i&&j)d=std::min(d,dent[(i-1)*ny+j-1]+slope*1.41f);
            }
            for(int i=nx-1;i>=0;i--)for(int j=ny-1;j>=0;j--){
                auto &d=dent[i*ny+j];
                if(i<nx-1)d=std::min(d,dent[(i+1)*ny+j]+slope);if(j<ny-1)d=std::min(d,dent[i*ny+j+1]+slope);
                if(i<nx-1&&j<ny-1)d=std::min(d,dent[(i+1)*ny+j+1]+slope*1.41f);
            }
        }
        // Bilinear cells must stay under the skin between samples too.
        auto tight=dent;
        for(int i=0;i<nx;i++)for(int j=0;j<ny;j++)for(int s=-1;s<2;s++)for(int t=-1;t<2;t++)
            if(i+s>=0&&i+s<nx&&j+t>=0&&j+t<ny)tight[i*ny+j]=std::min(tight[i*ny+j],dent[(i+s)*ny+j+t]+.004f);
        dent=tight;for(auto &d:dent)d-=.003f;
        drawCloth();drawPillow(0);
    }
};
static Bedding beds[2]={
    {{-1.65,0,-.12},{0,0,-1},{-1,0,0},2.44,1.62,0x90afaa,0x295763,0xf4ecdc,0xf1e7d3,1.52,1.78,1.78},
    {{2.95,0,1.22},{1,0,0},{0,0,-1},2.42,2.32,0xf5efe6,0x70574a,0xeee4d4,0xfff8e7,.30,.86,1.74}};

// The working burner: flame ring, pot with a loose lid, and steam that turns to smoke.
struct Hob {
    SCNNode *flames,*lid,*light,*puffs[18];   // steam, then smoke
    static constexpr double x=3.02,z=-.67,top=1.062;
    void make(SCNNode *room){
        flames=node(room,nil,{x,1.028,z},0);
        for(int i=0;i<18;i++){
            double a=i*M_PI/9;
            auto f=node(flames,[SCNCone coneWithTopRadius:0 bottomRadius:.011 height:.04],{.118*cos(a),.018,.118*sin(a)},0x3f7dff);
            f.geometry.firstMaterial.lightingModelName=SCNLightingModelConstant;f.castsShadow=NO;
            f.geometry.firstMaterial.blendMode=SCNBlendModeAdd;
        }
        node(room,[SCNCylinder cylinderWithRadius:.174 height:.21],{x,top+.105,z},0xb73424);
        for(int s:{-1,1})box(room,{x,top+.155,z+s*.196},{.09,.022,.055},0x282422,.01);
        lid=node(room,nil,{x,top+.219,z},0);
        node(lid,[SCNCylinder cylinderWithRadius:.178 height:.018],{},0xe9dcbe);
        node(lid,[SCNCylinder cylinderWithRadius:.03 height:.045],{0,.03,0},0x282422);
        light=node(room,nil,{x-.34,1.06,z},0);light.light=[SCNLight light];light.light.type=SCNLightTypeOmni;
        light.light.color=rgb(0x7fa8ff);light.light.attenuationEndDistance=1.1;light.light.attenuationFalloffExponent=2;
        NSImage *vapour[2];
        for(int k=0;k<2;k++)vapour[k]=drawn(64,64,^{
            // Smoke multiplies the room behind it, so its card is opaque and fades out to white.
            if(k){[NSColor.whiteColor setFill];NSRectFill(NSMakeRect(0,0,64,64));}
            auto g=[[NSGradient alloc]initWithStartingColor:k?[NSColor colorWithSRGBRed:.62 green:.58 blue:.55 alpha:1]:[NSColor colorWithWhite:.96 alpha:.8]
                endingColor:[NSColor colorWithSRGBRed:1 green:1 blue:1 alpha:k]];
            [g drawFromCenter:NSMakePoint(32,32) radius:0 toCenter:NSMakePoint(32,32) radius:32 options:0];
        });
        for(int i=0;i<18;i++){
            auto &n=puffs[i];
            n=node(room,[SCNPlane planeWithWidth:.26 height:.26],{x,1.3,z},white);n.castsShadow=NO;
            auto m=n.geometry.firstMaterial;m.diffuse.contents=vapour[i/9];if(i>=9)m.blendMode=SCNBlendModeMultiply;m.lightingModelName=SCNLightingModelConstant;m.writesToDepthBuffer=NO;
            n.constraints=@[[SCNBillboardConstraint billboardConstraint]];
        }
        sync({});
    }
    void sync(const District &d){
        double t=motion.enabled?d.clock:0,steam=std::clamp((d.heat-.35)/.65,0.,1.);
        flames.hidden=!d.burner;light.light.intensity=d.burner?5+.6*std::sin(t*31):0;
        for(int i=0;i<int(flames.childNodes.count);i++)flames.childNodes[i].scale=xyz({1,1+.22*std::sin(t*29+i*2.4),1});
        double boil=d.simmering()?std::min(1.,.35+d.boil/District::burnTime):0;
        lid.position=xyz({x,top+.219+.011*boil*std::abs(std::sin(t*19)),z});
        lid.eulerAngles=xyz({.05*boil*std::sin(t*23),0,.045*boil*std::sin(t*17+1)});
        for(int i=0;i<18;i++){
            double u=std::fmod(t*.42+i/9.,1.),fade=std::sin(M_PI*std::pow(u,.7)),s=(.45+1.7*u)*(d.burnt?steam*std::sqrt(fade):1);
            puffs[i].position=xyz({x-.10-.09*u+.05*std::sin(5*u+i),top+.24+.62*u,z+.06*std::sin(i*2.3)+.05*std::sin(4*u+i*1.7)});
            puffs[i].scale=xyz({s,s,s});
            puffs[i].opacity=d.burnt?1:steam*.30*fade;
            puffs[i].hidden=steam<=0||d.burnt!=(i>=9);
        }
    }
};
static Hob hob;

// A rounded upholstered shell, separate from the static villa so the welt moves with the seat.
struct Pouf {
    SCNNode *cover=nil;
    double depth=0;
    static constexpr double top=.461;
    static constexpr int N=41;
    double dent[N][N]{};
    double sample(double x,double z)const{
        double a=std::clamp(x*50+20,0.,39.999),b=std::clamp(z*50+20,0.,39.999);
        int i=int(a),j=int(b);double u=a-i,v=b-j;
        return (dent[i][j]*(1-u)+dent[i+1][j]*u)*(1-v)+(dent[i][j+1]*(1-u)+dent[i+1][j+1]*u)*v;
    }
    // Height of the untouched leather: flat on top, rounding over towards the welt.
    static double crown(double x,double z){
        double r=std::pow(x*x*x*x+z*z*z*z,.25);
        return r<=.321?top:r>=.394?-9:top-.355*Game::ease(std::asin((r-.321)/.073)/M_PI);
    }
    // Every bit of skin over the seat, as footprint position and distance below the leather there.
    template<class F> static void under(SCNNode *actor,F each){
        auto src=[actor.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
        const char *bytes=(const char*)src.data.bytes+src.dataOffset;
        for(NSInteger k=0;k<src.vectorCount;k++){
            float q[3];memcpy(q,bytes+k*src.dataStride,12);
            if(q[1]>top+.2||q[2]<.30||q[2]>1.02)continue;
            double x=.154+cos(-2.93)*q[0]+sin(-2.93)*q[2],z=.716-sin(-2.93)*q[0]+cos(-2.93)*q[2];
            if(std::abs(x)<=.39&&std::abs(z)<=.39)each(x,z,crown(x,z)-(q[1]+.024));
        }
    }
    static double deepest(SCNNode *actor){double d=-.2;under(actor,[&](double,double,double v){d=std::max(d,v);});return d;}
    // Heavier people sit deeper.
    static double give(double mass){return std::clamp(.020+.0009*(mass-70),.014,.065);}
    void press(SCNNode *actor,double lowering){
        if(!cover||(!lowering&&!depth&&cover.geometry))return;
        double old=depth;depth=0;
        if(lowering>0||old>0)memset(dent,0,sizeof dent);
        if(lowering>0){
            under(actor,[&](double x,double z,double d){
                if(d<=0||d>.14)return;
                depth=std::max(depth,d);
                int a=int(x*50+20),b=int(z*50+20);
                for(int i=std::max(0,a-8);i<=std::min(40,a+9);i++)
                    for(int j=std::max(0,b-8);j<=std::min(40,b+9);j++){
                        double dx=(i-20)*.02-x,dz=(j-20)*.02-z;
                        dent[i][j]=std::max(dent[i][j],d*(1-Game::ease((sqrt(dx*dx+dz*dz)-.025)/.15)));
                    }
            });
        }
        if(!old&&!depth&&cover.geometry)return;
        constexpr int cols=81,rows=32;
        std::vector<V> points;std::vector<simd_float3> tint;
        for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
            double angle=2*M_PI*j/(cols-1),x=cos(angle),z=sin(angle);
            double radius=1/std::pow(x*x*x*x+z*z*z*z,.25);
            double edge=std::max(0.,(i-20)/11.);
            double r=i<=20?.001+.016*i:.321+.073*sin(edge*M_PI);
            double crease=pow(.5+.5*cos(29*angle+.6*sin(9*edge)),7);
            r+=(depth*.19-.006*crease)*sin(edge*M_PI);
            if(i==21||i==29)r+=.006;
            x*=r*radius;z*=r*radius;
            double depression=sample(x,z);
            double h=top-.355*Game::ease(edge)-depression*(1-Game::ease(edge*2));
            points.push_back({x,h,z});
            auto color=Bedding::shade(i==21||i==29?0x61341f:i<=20?0xb77d52:0xa36542);
            tint.push_back(color*float(1-.11*crease*edge-std::min(.34,3*depression)));
        }
        SCNMaterial *m=cover.geometry?cover.geometry.firstMaterial:Bedding::linen();
        cover.geometry=Bedding::mesh(points,tint,rows,cols,true,.041);cover.geometry.firstMaterial=m;
    }
    void make(SCNNode *room){
        cover=node(room,nil,{-1.78,0,1.95},0);press(nil,0);
    }
};
static Pouf pouf;

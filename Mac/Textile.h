// Household cloth as real folds: pleated curtains, towels on a peg, stuffed cushions and a throw.
namespace Textile {
// One material for all of it, so a whole suite flattens into a single draw.
static SCNMaterial *weave(){static SCNMaterial *m=Bedding::linen();return m;}
static SCNNode *place(SCNNode *room,const std::vector<V> &p,const std::vector<simd_float3> &tint,int rows,int cols,bool wrap,double tile=.045){
    auto g=Bedding::mesh(p,tint,rows,cols,wrap,tile);g.firstMaterial=weave();
    auto n=[SCNNode nodeWithGeometry:g];[room addChildNode:n];return n;
}
// Pinched under the rail, opening into deeper and slightly uneven folds towards the hem.
static void curtain(SCNNode *room,double x0,double x1,double z,double top,double bottom,int color,int hem){
    constexpr int rows=30,cols=113,folds=7;
    std::vector<V> p;std::vector<simd_float3> tint;
    double mid=(x0+x1)/2,side=mid>.7?1:-1;
    for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
        double t=double(i)/(rows-1),s=double(j)/(cols-1);
        double phase=2*M_PI*folds*s+.55*t*std::sin(3.1*s*M_PI+side)+.25*std::sin(5*t+9*s);
        double pinch=1-.55*std::exp(-std::pow((t-.05)/.035,2)),deep=(.020+.019*Game::ease(t*1.3))*pinch;
        double wave=std::sin(phase),x=mid+(s-.5)*(x1-x0)*(.90+.13*Game::ease(t))+.010*std::sin(2*phase)*pinch;
        p.push_back({x,top+(bottom-top)*t-.012*t*std::sin(phase*.5),z+deep*(wave+.22*std::sin(2.7*phase+4*t))});
        float dim=float(.80+.20*wave);
        tint.push_back(Bedding::shade(t>.90&&t<.955?hem:color)*dim);
    }
    place(room,p,tint,rows,cols,false);
}
// Hung by its middle: everything falls away from the peg, and the corners drop lowest.
static void towel(SCNNode *room,V peg,double length,int color,int stripe,double seed){
    constexpr int rows=34,cols=61;
    for(int layer=0;layer<2;layer++){
        std::vector<V> p;std::vector<simd_float3> tint;
        double reach=layer?length:length*.86;
        for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
            double t=double(i)/(rows-1),s=2.*j/(cols-1)-1,open=Game::ease(t*1.7);
            double fan=5.2*s*M_PI+seed+.6*std::sin(2*s+seed),wave=std::cos(fan);
            double half=.022+.135*open,deep=.010+.020*open;
            double drop=reach*t+.085*open*std::pow(std::abs(s),1.6)+.012*std::sin(4*s+seed)*t;
            p.push_back({peg.x+(layer?-.028:.012)+deep*wave,peg.y+.022*(1-s*s)*(1-open)-drop,peg.z+half*s+.011*std::sin(2*fan)*open});
            tint.push_back(Bedding::shade((t>.80&&t<.84)||(t>.86&&t<.88)?stripe:color)*float((layer?.74:.86)+.17*wave));
        }
        place(room,p,tint,rows,cols,false);
    }
}
// Stuffed block with piping, a sat-in crown and creases pulling in from the corners. Thinnest side is the thickness.
static void cushion(SCNNode *room,V pos,V size,int color,V turn,double seed){
    constexpr int side=10,cap=13,cols=97;   // rows round the edge, rows closing each face
    constexpr int rows=side+2*cap+1;
    int thin=size.x<size.y&&size.x<size.z?0:size.y<size.z?1:2;
    double h[3]={size.x/2,size.y/2,size.z/2};int a=(thin+1)%3,b=(thin+2)%3;
    std::vector<V> p;std::vector<simd_float3> tint;
    double corner=.075,round=std::min(.055,h[thin]*.7);
    // Even steps round a rectangle with rounded corners.
    auto ring=[&](double u,double &x,double &y){
        double w=h[a]-corner,d=h[b]-corner,arc=corner*M_PI_2,l=u*4*(w+d+arc);
        int quarter=int(l/(w+d+arc))&3;l-=quarter*(w+d+arc);
        double first=quarter%2?w:d,second=quarter%2?d:w,outer=quarter%2?h[b]:h[a],px,py;
        if(l<first){px=outer;py=l;}
        else if(l<first+arc){double k=(l-first)/corner;px=outer-corner+corner*std::cos(k);py=first+corner*std::sin(k);}
        else{px=second-(l-first-arc);py=(quarter%2?h[a]:h[b]);}
        double qx[]={px,-py,-px,py},qy[]={py,px,-py,-px};x=qx[quarter];y=qy[quarter];
    };
    for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
        double u=double(j%(cols-1))/(cols-1),rx,ry;ring(u,rx,ry);
        int from=i<cap?cap-i:i>cap+side?i-cap-side:0;
        double face=i<cap+side/2.?-1:1,shrink=std::max(.002,1-std::pow(double(from)/cap,1.1));
        double q[3],lift=h[thin],inset=0;
        if(!from){double k=M_PI*(double(i-cap)/side-.5);lift=h[thin]-round+round*std::abs(std::sin(k));inset=round*(1-std::cos(k));}
        else inset=round;
        q[a]=rx*(1-inset/h[a])*shrink;q[b]=ry*(1-inset/h[b])*shrink;
        double x=q[a]/h[a],y=q[b]/h[b],mid=(1-x*x)*(1-y*y),tip=std::pow(std::abs(x*y),2);
        double pull=std::pow(std::abs(std::sin(5.5*(x*face+.6*y)+seed+1.4*std::sin(3*y+seed))),7)*(1-mid);
        double wrinkle=.006*std::sin(8*x+5*y+seed)*mid+.004*std::sin(17*y-6*x+2*seed);
        double give=.022*mid-.034*mid*mid*(thin==1&&face>0)-.013*pull-.012*tip+wrinkle;
        q[thin]=face*(lift+give);
        // The sides puff out between the seams.
        if(!from){double puff=(.006+.004*std::sin(23*u*2*M_PI+seed))*(1-std::pow(2.*(i-cap)/side-1,2));q[a]+=puff*x;q[b]+=puff*y;}
        bool cord=i==cap+1||i==cap+side-1;
        if(cord){q[a]+=.006*(x>0?1:-1)*std::pow(std::abs(x),8);q[b]+=.006*(y>0?1:-1)*std::pow(std::abs(y),8);}
        p.push_back({q[0],q[1],q[2]});
        tint.push_back(Bedding::shade(color)*float((cord?.60:1)-.22*pull*(from>0)-.10*tip+.05*mid));
    }
    double around=4*(h[a]+h[b])/(cols-1);
    auto n=place(room,p,tint,rows,cols,true,std::clamp(around*1.7,.04,.2));n.position=xyz(pos);n.eulerAngles=xyz(turn);
}
// A blanket laid along x across a flat top, hanging over both ends. depth runs along z.
static void throwOver(SCNNode *room,V top,double width,double depth,double round,double hang,int color,int stripe,bool turned=false){
    constexpr int rows=61,cols=41;
    std::vector<V> p;std::vector<simd_float3> tint;
    double arc=round*M_PI_2,flat=width/2-round,total=2*(flat+arc+hang);
    for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
        double l=total*(double(i)/(rows-1)-.5),s=2.*j/(cols-1)-1,over=std::abs(l)-flat,sign=l<0?-1:1;
        double x=std::min(std::abs(l),flat),y=0,out=0;
        if(over>0){double a=std::min(over/round,M_PI_2);x+=round*std::sin(a);y=-round*(1-std::cos(a));out=std::sin(a);y-=std::max(0.,over-arc);}
        double loose=std::clamp((over-arc)/hang,0.,1.);
        double fold=std::sin(7.5*s+1.3*std::sin(2.2*l)+sign),ripple=(.006+.017*loose)*fold+.004*std::sin(19*s+5*l);
        x+=out*(.010+std::max(-.008,ripple));y+=(1-out)*(.010+std::abs(ripple)*.8);
        double z=s*depth/2*(1-.05*std::cos(3*l)-.04*loose);
        V q={sign*x,y,z};
        p.push_back(top+(turned?V{q.z,q.y,-q.x}:q));
        double end=total/2-std::abs(l);
        bool band=(end>.05&&end<.075)||(end>.10&&end<.16);
        tint.push_back(Bedding::shade(band?stripe:color)*float(.86+.14*fold));
    }
    place(room,p,tint,rows,cols,false);
}
}

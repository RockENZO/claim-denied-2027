#pragma once
#include "Vehicle.h"
namespace Roof {
// The neighbourhood is a grid. The tow runs up and down it in nine straights joined by eight bends,
// about as long as the original's ninety second street.
constexpr double avenues[]={0,72,168,264,360};   // x of every north-south road
constexpr double crossings[]={-54,-204};         // z of every east-west road
namespace Street {
constexpr double quarter=1.5707963267948966, radius=11, arc=radius*quarter;
constexpr int legCount=9;
// One straight: where it starts, its direction, its heading in quarter turns, the stations it covers
// and which way the bend after it goes (+1 right, -1 left, 0 the end).
struct Leg {double x,z,dx,dz;int heading;double from,to;int turn;};
struct Plan {
    Leg leg[legCount]{};
    constexpr Plan(){
        constexpr double stops[legCount+1][2]={{0,0},{0,-54},{72,-54},{72,-204},{168,-204},{168,-54},{264,-54},{264,-204},{360,-204},{360,-54}};
        double at=0;int heading=0;
        for(int i=0;i<legCount;i++){
            double dx=stops[i+1][0]-stops[i][0],dz=stops[i+1][1]-stops[i][1],length=(dx<0?-dx:dx)+(dz<0?-dz:dz);
            dx/=length;dz/=length;
            double in=i?radius:0,out=i+1<legCount?radius:0;
            leg[i]={stops[i][0]+dx*in,stops[i][1]+dz*in,dx,dz,heading,at,at+length-in-out,0};
            at=leg[i].to+arc;
            if(i+1<legCount){
                double ex=stops[i+2][0]-stops[i+1][0],ez=stops[i+2][1]-stops[i+1][1];
                leg[i].turn=dx*ez-dz*ex>0?1:-1;heading+=leg[i].turn;
            }
        }
    }
};
}
// Station is arc length along the tow line. Tangent points north at the start.
struct Route {
    static constexpr double quarter=Street::quarter, radius=Street::radius, arc=Street::arc;
    static constexpr int legCount=Street::legCount;
    static constexpr double first=43,second=first+arc+50;   // where the first two bends begin
    using Leg=Street::Leg;
    static constexpr Street::Plan plan{};
    V p,forward,right;
    double angle,bend=0;        // bend: where the road curves, signed, 0 on straights and 1 halfway round a right-hander
    explicit Route(double s){
        int i=0;while(i+1<legCount&&s>=plan.leg[i+1].from)i++;
        const Leg &l=plan.leg[i];
        angle=l.heading*quarter;
        if(s<l.to||!l.turn){
            p={l.x+l.dx*(s-l.from),0,l.z+l.dz*(s-l.from)};
            forward={l.dx,0,l.dz};right={-l.dz,0,l.dx};return;
        }
        double t=(s-l.to)/radius,length=l.to-l.from;
        angle+=l.turn*t;bend=l.turn*std::sin(2*t);
        forward={std::sin(angle),0,-std::cos(angle)};
        right={std::cos(angle),0,std::sin(angle)};
        V centre{l.x+l.dx*length-l.dz*l.turn*radius,0,l.z+l.dz*length+l.dx*l.turn*radius};
        p=centre-right*(l.turn*radius);
    }
    V world(V v)const{return right*v.x+V{0,v.y,0}-forward*v.z;}
    // Nearest point of the tow line. Roads the tow passes only once, so position alone is enough.
    static double project(V b){
        double best=1e18,station=0;
        for(int i=0;i<legCount;i++){
            const Leg &l=plan.leg[i];double length=l.to-l.from,x=b.x-l.x,z=b.z-l.z;
            double u=x*l.dx+z*l.dz,off=z*l.dx-x*l.dz;       // along, and to the right of, the straight
            double held=std::min(i?std::max(0.,u):u,l.turn?length:1e9),gap=off*off+(u-held)*(u-held);
            if(gap<best){best=gap;station=l.from+held;}
            if(!l.turn)continue;
            double a=radius-l.turn*off,c=u-length;
            if(a<0||c<0)continue;
            double miss=std::hypot(a,c)-radius;
            if(miss*miss<best){best=miss*miss;station=l.to+radius*std::atan2(c,a);}
        }
        return station;
    }
    static double roadOffset(V b){
        double gap=1e9;
        for(double x:avenues)gap=std::min(gap,std::abs(b.x-x));
        for(double z:crossings)gap=std::min(gap,std::abs(b.z-z));
        return gap;
    }
    // Plywood kickers beside the line, each ten metres ahead of a barrier.
    static constexpr double ramps[]={77,445,690};
    static constexpr int rampCount=sizeof(ramps)/sizeof(ramps[0]);
    static constexpr double rampRun=5.5,rampSlope=.235,rampLane=1.65;
    // The ramp under b, with the distance up it, or -1.
    static int rampUnder(V b,double &along){
        for(int k=0;k<rampCount;k++){
            int i=0;while(ramps[k]>=plan.leg[i].to)i++;
            const Leg &l=plan.leg[i];double x=b.x-l.x,z=b.z-l.z;
            along=x*l.dx+z*l.dz-(ramps[k]-l.from);
            if(along>=0&&along<=rampRun&&std::abs(z*l.dx-x*l.dz-rampLane)<=1.05)return k;
        }
        return -1;
    }
    static double ramp(V b){double along;return rampUnder(b,along)<0?0:along*rampSlope;}
    static V rampNormal(V b){double along;int k=rampUnder(b,along);return k<0?V{0,1,0}:unit(V{0,1,0}-Route(ramps[k]).forward*rampSlope);}
    // Which ramp leads over the barrier at this station, or -1.
    static int rampBefore(double hurdle){for(int k=0;k<rampCount;k++)if(std::abs(ramps[k]+10-hurdle)<.5)return k;return -1;}
    static double height(V b){return std::max(ramp(b),std::clamp((roadOffset(b)-5.)*.24,0.,.12));}
};
// wake: when a later car sets off. lead: how far beyond its meeting point it starts.
struct Traffic { double x,start,speed;int model;double wake=0,lead=0; };
// A car that passes the tow truck at this station, on the road for twelve seconds before that.
constexpr Traffic meet(double x,double station,double speed,int model){
    double at=(station-8)/11.5,wake=at>12?at-12:0;
    return {x,station,speed,model,wake,speed*(at-wake)};
}
constexpr Traffic traffic[]={{-3,34,4,Wagon},{3,26,0,SedanB},{-3,108,4,SedanA},{3,95,0,Taxi},{-3,202,5,Van},{3,153,0,Hatch},{-3,250,5,SedanB,0,15},
    // These cars cross the upcoming junction ahead of the tow vehicle.
    {3,Route::first+Route::arc+20,10.5,SedanA},{0,Route::second+Route::arc+67,9,Wagon},
    // Two wheels up on the kerb, nose to tail, like the original street.
    {-6.2,6,0,SedanA},{6.2,5,0,SedanB},{-6.2,31,0,SedanB},{6.2,34,0,Van},{-6.2,66,0,Hatch},{-6.2,72,0,SedanA},{-6.2,88,0,SedanB},
    {6.2,92,0,Wagon},{6.2,134,0,SedanB},{-6.2,133,0,SedanA},{-6.2,139,0,Wagon},{6.2,150,0,Pickup},{-6.2,152,0,SedanB},{6.2,172,0,SedanA},{-6.2,174,0,Hatch},
    // The rest of the neighbourhood: parked square to the kerb, so the pavement stays open like the original's,
        {5.3,202,0,SedanA},{5.3,231,0,Hatch},{-5.3,203,0,Wagon},{5.3,294.5,0,SedanB},{5.3,300.5,0,Pickup},{5.3,329.5,0,SedanB},{-5.3,295,0,Van},
        {-5.3,328.5,0,SedanA},{-5.3,334.5,0,Wagon},{5.3,391,0,Hatch},{5.3,397,0,SedanA},{5.3,434,0,Hatch},{5.3,440,0,Wagon},{-5.3,386,0,SedanB},
        {-5.3,392,0,Pickup},{-5.3,424.5,0,SedanB},{-5.3,462.5,0,Van},{5.3,538,0,SedanA},{5.3,575.5,0,Wagon},{-5.3,534.5,0,Hatch},{-5.3,570.5,0,SedanA},
        {5.3,629,0,Hatch},{5.3,659,0,Wagon},{5.3,665,0,SedanB},{5.3,693,0,Pickup},{5.3,722.5,0,SedanB},{-5.3,623.5,0,Van},{-5.3,656,0,SedanA},
        {-5.3,687.5,0,Wagon},{5.3,770,0,Hatch},{5.3,809,0,SedanA},{-5.3,774,0,Hatch},{-5.3,807.5,0,Wagon},{-5.3,813.5,0,SedanB},{5.3,858.5,0,Pickup},
        {5.3,864.5,0,SedanB},{5.3,922.5,0,Van},{-5.3,865,0,SedanA},{-5.3,871,0,Wagon},{-5.3,901,0,Hatch},{-5.3,907,0,SedanA},
    // four double-parked in the towed lane,
        {3,203,0,Pickup},{3,409,0,Van},{3,566,0,SedanA},{3,806,0,Taxi},
    // and oncoming traffic on every street.
        meet(-3,206,5,Taxi),meet(-3,292,6,Pickup),meet(-3,326,5,Hatch),meet(-3,376,6,Wagon),meet(-3,414,5,SedanA),meet(-3,462,6,Van),
        meet(-3,522,5,SedanB),meet(-3,560,6,Taxi),meet(-3,618,5,Wagon),meet(-3,655,6,SedanA),meet(-3,708,5,Pickup),
        meet(-3,764,6,Van),meet(-3,798,5,Hatch),meet(-3,852,6,SedanB),meet(-3,894,5,Wagon),meet(-3,926,6,Taxi)};
constexpr int trafficCount=sizeof(traffic)/sizeof(traffic[0]);
constexpr double planters[]={22,99,163,236,470,716,890};
inline V planterCenter(double station,double side){
    Route r(station);return r.p+r.right*(side*7.7)+V{0,.64,0};
}
constexpr double hurdles[]={29,87,151,218,310,400,455,548,640,700,785,868,915};
constexpr int hurdleCount=sizeof(hurdles)/sizeof(hurdles[0]);
}

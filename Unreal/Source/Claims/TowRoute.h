#pragma once
#include "Vehicle.h"
namespace Roof {
// Station is arc length along the tow line. Tangent points north at the start.
struct Route {
    static constexpr double quarter=1.5707963267948966, radius=11;
    static constexpr double first=43, arc=radius*quarter, second=first+arc+50;
    static constexpr double north=54, east=72;
    V p,forward,right;
    double angle;
    explicit Route(double s){
        angle=0;
        if(s<first)p={0,0,-s};
        else if(s<first+arc){
            angle=(s-first)/radius;
            p={radius*(1-std::cos(angle)),0,-first-radius*std::sin(angle)};
        }else if(s<second){
            angle=quarter;p={radius+s-first-arc,0,-north};
        }else if(s<second+arc){
            angle=quarter-(s-second)/radius;
            p={east-radius+radius*std::cos(angle),0,-north-radius+radius*std::sin(angle)};
        }else p={east,0,-north-radius-(s-second-arc)};
        forward={std::sin(angle),0,-std::cos(angle)};
        right={std::cos(angle),0,std::sin(angle)};
    }
    V world(V v)const{return right*v.x+V{0,v.y,0}-forward*v.z;}
    static double project(V b){
        if(b.z>=-first&&b.x<radius)return -b.z;
        if(b.x<radius)return first+radius*std::atan2(-b.z-first,radius-b.x);
        if(b.x<east-radius)return first+arc+b.x-radius;
        if(b.z<=-north-radius)return second+arc-b.z-north-radius;
        return second+radius*std::atan2(b.x-east+radius,b.z+north+radius);
    }
    static double roadOffset(V b){
        return std::min({std::abs(b.x),std::abs(b.x-east),std::abs(b.z+north)});
    }
    static constexpr double rampStart=77,rampEnd=82.5,rampSlope=.235;
    static double ramp(V b){
        double along=b.x-(rampStart-first-arc+radius);
        if(along<0||along>rampEnd-rampStart||std::abs(b.z+north-1.65)>1.05)return 0;
        return along*rampSlope;
    }
    static double height(V b){return std::max(ramp(b),std::clamp((roadOffset(b)-5.)*.24,0.,.12));}
};
struct Traffic { double x,start,speed;int model; };
constexpr Traffic traffic[]={{-3,34,4,Wagon},{3,26,0,SedanB},{-3,108,4,SedanA},{3,95,0,Taxi},{-3,202,5,Van},{3,153,0,Hatch},{-3,265,5,SedanB},
    // These cars cross the upcoming junction ahead of the tow vehicle.
    {3,Route::first+Route::arc+20,10.5,SedanA},{0,Route::second+Route::arc+67,9,Wagon},
    // Two wheels up on the kerb, nose to tail, like the original street.
    {-6.2,6,0,SedanA},{6.2,5,0,SedanB},{-6.2,31,0,SedanB},{6.2,34,0,Van},{-6.2,66,0,Hatch},{-6.2,72,0,SedanA},{-6.2,88,0,SedanB},
    {6.2,92,0,Wagon},{6.2,134,0,SedanB},{-6.2,133,0,SedanA},{-6.2,139,0,Wagon},{6.2,150,0,Pickup},{-6.2,152,0,SedanB},{6.2,172,0,SedanA},{-6.2,174,0,Hatch}};
constexpr int trafficCount=sizeof(traffic)/sizeof(traffic[0]);
constexpr double planters[]={22,99,163};
inline V planterCenter(double station,double side){
    Route r(station);return r.p+r.right*(side*7.7)+V{0,.64,0};
}
constexpr double hurdles[]={29,87,151};
}

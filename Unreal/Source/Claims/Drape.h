#pragma once
#include "Stunt.h"

namespace Roof {
// A skirt in local pose coordinates. The waist stays on the pelvis while the lower panels wrap around the legs:
// down to the knee, or on down both shins for a long one.
struct Drape {
    static constexpr int rows=10,cols=36;
    V point[rows][cols];
    // The rings of a long skirt are a hand's breadth apart, and the cloth between two of them cut through a raised knee.
    // It is drawn from three times as many, each kept off the legs for itself.
    static constexpr int between=3,finer=(rows-1)*between+1;
    V fine[finer][cols];
    static V perpendicular(V a,V b){
        return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
    }
    Drape(const V *body,V side,bool brief=false){
        V hip=body[0],up=unit(body[1]-hip);
        V knee=(body[7]+body[9])*.5,ankle=(body[8]+body[10])*.5;
        V thigh=unit(knee-hip),shin=unit(ankle-knee);
        V split=(body[9]-body[7])*.5,feet=(body[10]-body[8])*.5;
        V axis=unit(side);
        // Ease the fabric out as the knees bend. Let it gather above
        // the shins instead of stretching the lower edge over both legs.
        double flex=std::clamp(1-dot(thigh,shin),0.,1.);
        double squat=std::clamp(1+dot(thigh,up),0.,1.);
        double tuck=brief?std::max(flex,squat):0;
        // With raised knees the opening faces down. With outstretched
        // legs it follows the thighs, keeping the lower seam off the lap.
        const double follow=tuck*(1-Game::ease((knee.y-hip.y+.14)/.20));
        const double last=brief?8:4,wide=brief?.095:.11;
        // Folded at the hip, evenly turning rings would run lengthwise through the thighs. Instead they turn on the spot there:
        // gathered in the lap, fanned out round the seat. Only then do they set off for the knees.
        const double folded=Game::ease((squat-.10)/.35);
        const V socket[2]={hip-side*.10-up*.09,hip+side*.10-up*.09};
        // How far the hem gives up turning down the shins: hardly at all, or she could be seen up it, but rather more sitting up.
        const double crease=brief?std::max(folded,Game::ease((flex-.12)/.4))*(.12+.58*Game::ease((up.y-.2)/.4)*Game::ease((knee.y-hip.y)/.2)):0;
        V way[rows][cols];
        for(int row=0;row<rows;row++){
            const double even=std::min(1.,row/last),t=even+(std::max(0.,(even-.35)/.65)-even)*folded,turn=even+(std::min(1.,even/.42)-even)*folded,u=brief?std::max(0,row-8)*.10:std::max(0.,(row-6)*.225);
            V centre=hip+(knee-hip)*t+(ankle-knee)*u;
            if(!row)centre=hip+up*.079;else centre=centre-up*(.09*std::min(1.,row*.5)*(1-t));
            double bend=std::clamp((row-(brief?7:4))*.5,0.,1.);
            bend*=1-std::max(.84*follow,crease);
            centre=centre+thigh*((.036*tuck+.034*follow)*t*t);
            V normal=turn<1?unit(up*(turn-1)+thigh*turn):unit(thigh*(1-bend)+shin*bend);
            if(normal.len()<.5)normal=up*-1;
            V delta=side*(wide*(1-t))+split*(t-u)+feet*u;
            // Parallel transport avoids reversing the seam as the feet cross.
            V next=axis-normal*dot(axis,normal);
            if(next.len()<.01)next=perpendicular(normal,std::abs(normal.y)<.9?V{0,1,0}:V{1,0,0});
            axis=unit(next);
            V front=unit(perpendicular(normal,axis));
            for(int j=0;j<cols;j++){
                double a=2*M_PI*j/cols,x=std::cos(a),z=std::sin(a);
                V out=axis*x+front*z;
                // Rounded envelope around the two limbs, with softer pleats at the waist.
                double fold=(.005+(brief?.007:.014)*row/9.)*std::cos(9*a+.24*row);
                double radius=(row==0?.107:brief?.136-.036*t:row==1?.146:.143+.017*u)+fold;
                radius+=tuck*(.019+.007*t);
                V at=centre+out*radius+delta*std::tanh(dot(out,delta)*19);
                if(!row)at=centre+axis*(x*(brief?.160:.162))+front*(z*(brief?.130:.132));
                // With knees raised, the side panels hang down past the seat.
                // Leave the top of the knee clear so the cloth cannot sink through it.
                double seated=std::clamp((knee.y-hip.y+.12)*2.,0.,1.);
                double drop=std::clamp(1-out.y*1.8,0.,1.)*seated;
                at.y-=drop*(1-.08*tuck-.55*follow)*std::min(1.,row*.37)*(brief?.10:.32-.18*u);
                if(!brief&&row>6)at.y-=u*(.039+.012*std::sin(5*a));
                // Whatever the pose, the cloth lies outside the seat and both legs.
                if(row)for(int pass=0;pass<2;pass++){
                    clear(at,socket[0],socket[1],.112,.112,out);clear(at,hip-up*.06,hip+up*.05,.125,.125,out);
                    for(int k=0;k<2;k++){
                        clear(at,socket[k],body[7+2*k],.092,.069,out);
                        clear(at,body[7+2*k],body[8+2*k],.071,.050,out);
                    }
                }
                point[row][j]=at;way[row][j]=out;
            }
        }
        // Cloth has no corners of its own. Rounding them off draws it into the lap and the seat, so ease it back out each time.
        for(int pass=0;pass<5;pass++){
            V was[rows][cols];for(int r=0;r<rows;r++)for(int j=0;j<cols;j++)was[r][j]=point[r][j];
            const double keep=pass<2?.4:.7,share=(1-keep)/4;
            for(int r=1;r<rows;r++)for(int j=0;j<cols;j++){
                V &at=point[r][j];
                at=was[r][j]*keep+(was[r][(j+1)%cols]+was[r][(j+cols-1)%cols])*share+(r+1<rows?(was[r-1][j]+was[r+1][j])*share:was[r][j]*(2*share));
                if(!pass)continue;
                const V out=way[r][j];
                for(int k=0;k<2;k++){lift(at,socket[k],body[7+2*k],.094,.084,out);lift(at,body[7+2*k],body[8+2*k],.084,.050,out);lift(at,body[7+2*k],body[7+2*k],.102,.102,out);}
                lift(at,socket[0],socket[1],.116,.116,out);lift(at,hip-up*.06,hip+up*.05,.125,.125,out);
            }
        }
        for(auto &ring:point)for(auto &p:ring)p.y=std::max(.013,p.y);
        if(brief)return;
        for(int row=0;row<finer;row++){
            const int r=std::min(rows-2,row/between);const double t=double(row-r*between)/between,t2=t*t,t3=t2*t;
            for(int j=0;j<cols;j++){
                const V a=point[r][j],b=point[r+1][j],before=r?point[r-1][j]:a*2-b,after=r+2<rows?point[r+2][j]:b*2-a,out=unit(way[r][j]*(1-t)+way[r+1][j]*t);
                V &at=fine[row][j];at=(before*(-t+2*t2-t3)+a*(2-5*t2+3*t3)+b*(t+4*t2-3*t3)+after*(t3-t2))*.5;
                if(!row)continue;
                for(int k=0;k<2;k++){cover(at,body[7+2*k],body[8+2*k],.090,.056,out);cover(at,body[7+2*k],body[7+2*k],.094,.094,out);}
                for(int k=0;k<2;k++){lift(at,socket[k],body[7+2*k],.094,.084,out);lift(at,body[7+2*k],body[8+2*k],.084,.050,out);lift(at,body[7+2*k],body[7+2*k],.094,.094,out);}
                at.y=std::max(.013,at.y);
            }
        }
    }
private:
    // Cloth that has ended up behind a limb, seen from outside, comes round in front of it. Too far behind, it belongs elsewhere.
    static void cover(V &p,V a,V b,double ra,double rb,V out){
        V d=b-a;double t=std::clamp(dot(p-a,d)/std::max(1e-9,dot(d,d)),0.,1.),r=ra+(rb-ra)*t;V away=p-a-d*t;
        const double s=dot(away,out),h=(away-out*s).len();if(h>=r)return;
        const double lack=std::sqrt(r*r-h*h)-s;if(lack>0)p=p+out*(lack*(1-Game::ease((lack-.17)/.09)));
    }
    // The short way out of a tapered limb, but never to the far side of it.
    static void lift(V &p,V a,V b,double ra,double rb,V out){
        V d=b-a;double t=std::clamp(dot(p-a,d)/std::max(1e-9,dot(d,d)),0.,1.),r=ra+(rb-ra)*t;V away=p-a-d*t;double gap=away.len();if(gap>=r)return;
        V to=unit(away*(1/std::max(gap,1e-6))+out*.4);if(dot(to,out)<.1)to=unit(to+out*(.1-dot(to,out)+.5));
        // Along that line to the surface.
        double along=dot(away,to);p=p+to*(std::sqrt(std::max(0.,along*along+r*r-gap*gap))-along);
    }
    // Move a point outward until it is clear of a tapered limb. Along its own ray, so panels never change sides.
    static void clear(V &p,V a,V b,double ra,double rb,V out){
        V d=b-a;double most=std::max(1e-9,dot(d,d));
        for(int k=0;k<8;k++){
            double t=std::clamp(dot(p-a,d)/most,0.,1.),r=ra+(rb-ra)*t;V away=p-a-d*t;double gap=away.len();if(gap>=r-1e-5)return;
            p=p+out*((r-gap)/std::max(.35,gap>1e-6?dot(away,out)/gap:1.));
        }
    }
};
}

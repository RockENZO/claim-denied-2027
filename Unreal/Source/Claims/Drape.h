#pragma once
#include "Stunt.h"

namespace Roof {
// A skirt in local pose coordinates. The waist stays on the pelvis while the lower panels wrap around the legs:
// down to the knee, or on down both shins for a long one.
struct Drape {
    static constexpr int rows=10,cols=36;
    V point[rows][cols];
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
        for(int row=0;row<rows;row++){
            double t=std::min(1.,row/last),u=brief?std::max(0,row-8)*.10:std::max(0.,(row-6)*.225);
            V centre=hip+(knee-hip)*t+(ankle-knee)*u;
            if(!row)centre=hip+up*.079;else centre=centre-up*(.09*std::min(1.,row*.5)*(1-t));
            double bend=std::clamp((row-(brief?7:4))*.5,0.,1.);
            bend*=1-.84*follow;
            centre=centre+thigh*((.036*tuck+.034*follow)*t*t);
            V normal=t<1?unit(up*(t-1)+thigh*t):unit(thigh*(1-bend)+shin*bend);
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
                    V socket[2]={hip-side*.10-up*.09,hip+side*.10-up*.09};
                    clear(at,socket[0],socket[1],.112,.112,out);clear(at,hip-up*.06,hip+up*.05,.125,.125,out);
                    for(int k=0;k<2;k++){
                        clear(at,socket[k],body[7+2*k],.092,.069,out);
                        clear(at,body[7+2*k],body[8+2*k],.071,.050,out);
                    }
                }
                point[row][j]=at;
            }
        }
        // Cloth has no corners of its own.
        for(int pass=0;pass<2;pass++){
            V was[rows][cols];for(int r=0;r<rows;r++)for(int j=0;j<cols;j++)was[r][j]=point[r][j];
            for(int r=1;r<rows;r++)for(int j=0;j<cols;j++)
                point[r][j]=was[r][j]*.4+(was[r][(j+1)%cols]+was[r][(j+cols-1)%cols])*.15+(r+1<rows?(was[r-1][j]+was[r+1][j])*.15:was[r][j]*.3);
        }
        for(auto &ring:point)for(auto &p:ring)p.y=std::max(.013,p.y);
    }
private:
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

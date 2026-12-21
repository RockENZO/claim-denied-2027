#pragma once
#include "Stunt.h"

namespace Roof {
// Dress in local pose coordinates. The waist stays on the pelvis while the
// lower panels wrap around the knee bend and continue down both shins.
struct Drape {
    static constexpr int rows=10,cols=36;
    V point[rows][cols];
    static V perpendicular(V a,V b){
        return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
    }
    Drape(const V *body,V side){
        V hip=body[0],up=unit(body[1]-hip);
        V knee=(body[7]+body[9])*.5,ankle=(body[8]+body[10])*.5;
        V thigh=unit(knee-hip),shin=unit(ankle-knee);
        V split=(body[9]-body[7])*.5,feet=(body[10]-body[8])*.5;
        V axis=unit(side);
        for(int row=0;row<rows;row++){
            double t=std::min(1.,row/4.),u=std::max(0.,(row-6)*.225);
            V centre=hip+(knee-hip)*t+(ankle-knee)*u;
            if(!row)centre=hip+up*.079;
            double bend=std::clamp((row-4)*.5,0.,1.);
            V normal=row<4?unit(up*(t-1)+thigh*t):unit(thigh*(1-bend)+shin*bend);
            if(normal.len()<.5)normal=up*-1;
            V delta=side*(.11*(1-t))+split*(t-u)+feet*u;
            // Parallel transport avoids reversing the seam as the feet cross.
            V next=axis-normal*dot(axis,normal);
            if(next.len()<.01)next=perpendicular(normal,std::abs(normal.y)<.9?V{0,1,0}:V{1,0,0});
            axis=unit(next);
            V front=unit(perpendicular(normal,axis));
            for(int j=0;j<cols;j++){
                double a=2*M_PI*j/cols,x=std::cos(a),z=std::sin(a);
                V out=axis*x+front*z;
                // Rounded envelope around the two limbs, with softer pleats at the waist.
                double fold=(.005+.014*row/9.)*std::cos(9*a+.24*row);
                double radius=(row==0?.107:row==1?.146:.143+.017*u)+fold;
                V at=centre+out*radius+delta*std::tanh(dot(out,delta)*19);
                if(!row)at=centre+axis*(x*.189)+front*(z*.152);
                // With knees raised, the side panels hang down past the seat.
                // Leave the top of the knee clear so the cloth cannot sink through it.
                double seated=std::clamp((knee.y-hip.y+.12)*2.,0.,1.);
                double drop=std::clamp(1-out.y*1.8,0.,1.)*seated;
                at.y-=drop*std::min(1.,row*.37)*(.32-.18*u);
                if(row>6)at.y-=u*(.039+.012*std::sin(5*a));
                at.y=std::max(.013,at.y);
                point[row][j]=at;
            }
        }
    }
};
}

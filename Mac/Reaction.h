#pragma once
static const Features &landmarks(){return features[independent(look)?look:0];}
// The scans have no eyeballs or mouth cavity. Shade both apertures on the moving
// face in head coordinates. The existing skin supplies the lid folds and lip edges.
static NSString *reactionShader(){
    return [NSString stringWithUTF8String:R"metal(
#pragma arguments
float4 inverseHead;
float4 viewer;
float4 eyeLine;
float4 eyeMotion;
float4 lipLine;
float4 acting;
#pragma body
float3 basePos=(scn_node.inverseModelViewTransform*float4(_surface.position,1.)).xyz;
float3 offset=basePos-float3(0.,1.462,-.012);
float3 q=inverseHead.xyz;
float3 localMM=1000.*(offset+2.*cross(q,cross(q,offset)+inverseHead.w*offset)+float3(0.,-.138,-.012));
float fx=localMM.x-eyeLine.x;
if(localMM.z>lipLine.w && abs(fx)<60.){
    float2 slope=clamp(viewer.xy/max(.42,viewer.z),float2(-1.65),float2(1.65));
    float ex=fx-sign(fx)*eyeLine.z;
    float ey=localMM.y-eyeLine.y;
    float rim=1.-pow(abs(ex)*.063,2.);
    float height=eyeLine.w*eyeMotion.z*(1.+.19*sign(fx)*acting.x+.21*acting.z);
    if(rim>0. && abs(ey)<11.){
        // A crease survives the last millimetre of closure.
        float fold=(1.-smoothstep(.24,1.24,abs(ey+1.35*rim)))*smoothstep(0.,.56,rim);
        _surface.diffuse.rgb*=1.-.54*fold*(1.-smoothstep(.3,2.2,height));
        float aperture=height*pow(rim,.72);
        float cover=(1.-smoothstep(aperture-.8,aperture+.65,abs(ey)))*smoothstep(.1,1.4,height);
        float2 iris=float2(ex-eyeMotion.x*6.5+sign(fx)*.65,ey-eyeMotion.y*4.-.55);
        // The pupil sits behind the eyelid aperture. The wet highlight
        // moves with the camera, independently from the iris.
        float2 glint=iris-float2(-1.7,1.65)-viewer.xy*2.8;
        iris-=slope*1.65;
        float radius=length(iris);
        float3 irisColor=mix(float3(.098,.046,.019),float3(.06,.096,.11),eyeMotion.w);
        irisColor*=1.-.5*smoothstep(3.9,5.6,radius);
        irisColor=mix(float3(.009,.005,.004),irisColor,smoothstep(2.,2.9,radius));
        float3 sclera=float3(.34,.30,.26)*(.53+.47*rim);
        float3 eyeColor=mix(irisColor,sclera,smoothstep(5.,6.1,radius));
        eyeColor*=1.-.54*smoothstep(.1,1.,ey/max(.1,aperture));
        eyeColor+=float3(.46)*(1.-smoothstep(.12,1.22,length(glint)));
        _surface.diffuse.rgb=mix(_surface.diffuse.rgb,eyeColor,cover);
    }
    float opening=lipLine.z;
    float x=fx/lipLine.y;
    if(opening>.025 && abs(x)<1.05){
        float edge=max(0.,1.-x*x);
        float curl=acting.x*x*2.8+acting.y*(2.*x*x-1.);
        float top=lipLine.x+curl+opening*(3.2-4.*x*x)-.7*exp(-x*x*36.);
        float depth=top-localMM.y;
        float gap=opening*21.*pow(edge,.70+acting.y*.25)*(1.+.12*x*acting.x);
        float inset=min(depth,gap-depth);
        float alpha=smoothstep(-.7,.8,inset)*smoothstep(.065,.26,opening);
        if(alpha>0.){
            float3 inside=float3(.023,.003,.004);
            // Tongue behind the lower lip. Teeth recede into shadow toward the corners.
            inside+=float3(.16,.025,.029)*smoothstep(.56,.96,depth/max(.1,gap))*edge;
            // Project through the opening onto a recessed arch. The near
            // corner hides the back teeth instead of painting them onto the lip.
            float2 arch=float2(fx,depth)-float2(slope.x,-slope.y)*(3.2+3.*x*x);
            float dental=arch.x/lipLine.y;
            float tooth=abs(fract(arch.x/(8.1-1.1*min(1.,abs(dental))))-.5)*2.;
            float bevel=tooth*tooth*tooth;
            float upper=min(gap*.40,5.5-1.9*abs(x)-bevel*.86);
            float lower=min(gap*.15,2.1-.6*bevel);
            float enamel=1.-smoothstep(-.5,.55,min(arch.y-upper,gap-arch.y-lower));
            float shade=(.36+.64*edge)*(.53+.47*smoothstep(.0,2.,depth))*(1.-.32*bevel);
            shade*=smoothstep(.1,2.5,inset)*.45+.55;
            shade*=1.-.38*abs(viewer.x);
            float3 teeth=float3(.64,.564,.445)*shade*(depth>gap*.5?.55:1.);
            inside=mix(inside,teeth,enamel*smoothstep(.06,.40,opening)*smoothstep(.12,.55,edge)*(1.-smoothstep(.68,.93,abs(dental))));
            _surface.diffuse.rgb=mix(_surface.diffuse.rgb,inside,alpha);
            _surface.specular.rgb*=1.-alpha;
        }
    }
}
)metal"];
}

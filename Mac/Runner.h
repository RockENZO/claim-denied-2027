// Import the bundled Grab3D runner's interleaved mesh, joints and run take.
#include "Landmarks.h"
#include <memory>
#include <unordered_map>
#import <QuartzCore/QuartzCore.h>
#include <functional>
using F3=simd_float3;
using Mat=simd_float4x4;
constexpr F3 sackLow={-.169f,1.054f,-.385f},sackHigh={.161f,1.555f,-.136f};   // Kit's rucksack, in bind space
static SCNNode *rig[24];
static F3 restPos[24];
static SCNNode *actor;
static NSData *sourceData;
static SCNGeometryElement *element;
static SCNMaterial *fabric;
static int look=0;
static float bulk=0,jitters=1;   // jitters: how strongly strain reaches the face (nerve)
   // generated performer's build: -1 slim .. 1 heavy, player body only
// Bind-space build. Pushes the torso and limbs along their normals, with extra belly
// for heavy builds. Head, hands and feet stay untouched so the rig seams hold.
static simd_float3 build(const float *v,float girth){
    simd_float3 p={v[0],v[1],v[2]},n={v[3],v[4],v[5]};
    if(girth==0||p.y<.16f||p.y>1.47f)return p;
    auto ramp=[](float a,float b,float x){float t=std::clamp((x-a)/(b-a),0.f,1.f);return t*t*(3-2*t);};
    // Hands, feet and the neck up keep their scanned shape.
    auto ids=(const unsigned char*)(v+8);float fixed=0;
    for(int j=0;j<4;j++){int b=ids[j];if(b==15||b==23||b==3||b==4||b==7||b==8||(b>=16&&b<=19))fixed+=v[9+j];}
    float mask=ramp(.16f,.30f,p.y)*(1-ramp(1.38f,1.47f,p.y))*std::clamp(1-1.6f*fixed,0.f,1.f);
    float belly=girth>0?ramp(.0f,.12f,p.z)*ramp(.86f,.98f,p.y)*(1-ramp(1.16f,1.30f,p.y))*(1-ramp(.12f,.22f,std::abs(p.x))):0;
    float push=mask*girth*(girth>0?.034f:.016f)+belly*girth*.075f;
    // Keep garment folds intact. Broad mass follows the rib cage, not each
    // little triangle normal (which used to puff seams and backpack straps).
    float torso=(1-ramp(.185f,.275f,std::abs(p.x)))*ramp(.77f,.96f,p.y)*(1-ramp(1.29f,1.44f,p.y));
    F3 radial={p.x*1.6f,0,p.z+.012f};
    F3 outward=radial/std::max(.09f,simd_length(radial));
    return p+push*simd_mix(n,outward,.78f*torso);
}
// Facial landmarks per scanned head, in bind space. Expression regions are placed from these.
struct FaceMap {float eye=1.636f,front=.03f;};
// A performer with their own scan: mesh, topology, UVs, material and face landmarks,
// retargeted onto the shared skeleton so physics and posing stay identical.
struct Body {NSData *data=nil,*faces=nil,*diffuse=nil;SCNGeometryElement *element=nil,*painted=nil;SCNGeometrySource *uv=nil;SCNMaterial *material=nil;FaceMap map;};
static Body ownBody[4];
static FaceMap runnerMap;
static SCNGeometryElement *paintedEyes;   // the shared scan's own eyes, drawn when the face has no eyeballs of its own
static bool independent(int style){return style>=0&&style<4&&ownBody[style].data;}
namespace Head {
constexpr NSUInteger figureBit=1u<<20,beamBit=1u<<21;   // drawn people; things the headlamps of passing cars fall on
constexpr NSUInteger setBits=0x7fffffff&~(figureBit|beamBit);   // the set without its people
}
static void costume(SCNNode *target,int style){
    auto hat=[target childNodeWithName:@"cast" recursively:NO];
    if(!style){hat.hidden=YES;return;}
    if(!hat||(hat.categoryBitMask&~Head::beamBit)!=(NSUInteger)(1<<style)){
        [hat removeFromParentNode];
        hat=node(target,nil,{},0);hat.name=@"cast";hat.categoryBitMask=1<<style;
        int tint=style==1?0xa62d17:style==2?0x1b543b:0x192441;
        auto crown=node(hat,[SCNSphere sphereWithRadius:.110],{.004,.703,.034},tint);
        crown.scale=xyz({1,style==2?1.13:1.01,1.2});
        ((SCNSphere*)crown.geometry).geodesic=NO;
        crown.geometry.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:@"#pragma body\n_geometry.position.y=max(_geometry.position.y,0.0);"};
        auto brim=node(hat,[SCNCylinder cylinderWithRadius:style==2?.114:.10 height:style==2?.035:.011],
            {.004,.708,.034+(style==2?0.:style==1?.102:-.102)},tint);
        brim.scale=xyz({.94,1,1.13});
        if(style==2||style==3){
            // Frames and lenses are separate head-mounted geometry, not a face decal.
            for(double sign:{-1.,1.}){
                auto rim=node(hat,[SCNTorus torusWithRingRadius:.031 pipeRadius:.0035],
                              {sign*.036,.64,.151},style==2?0x28201c:0xe1a851);
                rim.eulerAngles=xyz({M_PI_2,0,0});rim.scale=xyz({1.09,1,.78});
                auto glass=node(hat,[SCNSphere sphereWithRadius:.029],{sign*.036,.64,.151},0x25333a);
                glass.scale=xyz({1.09,.78,.105});glass.opacity=style==2?.84:.16;
                auto arm=node(hat,[SCNBox boxWithWidth:.006 height:.007 length:.13 chamferRadius:.002],
                              {sign*.079,.643,.087},0x28201c);
                arm.eulerAngles=xyz({0,-sign*.14,0});
            }
            node(hat,[SCNBox boxWithWidth:.022 height:.005 length:.007 chamferRadius:.002],{0,.646,.153},0x33261b);
        }
    }
    hat.hidden=NO;
    hat.simdOrientation=rig[17].simdOrientation;
    hat.simdPosition=rig[17].simdPosition+simd_act(hat.simdOrientation,restPos[0]);
}
static SCNGeometrySource *texcoords;
static NSData *runnerDiffuse,*runnerFaces;
// UV-space region map of one scan: each texel gets the code of the bind-space
// triangle covering it, grown 4 texels into the gutter so filtering never
// samples an undyed border. Head-weighted triangles are skipped.
// Work through a texture in bands of rows, one per core. Bands share nothing, so the result does not depend on timing.
template<class F> static void bands(int H,F work){
    constexpr int parts=12;dispatch_apply(parts,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^(size_t k){work(int(H*k/parts),int(H*(k+1)/parts));});
}
static std::vector<uint8_t> regions(NSData *mesh,NSData *faces,int W,int H,uint8_t (*kind)(float y),bool skull=false){
    std::vector<uint8_t> region(size_t(W)*H,0);
    auto v=(const float*)mesh.bytes;auto idx=(const uint32_t*)faces.bytes;
    auto head=[](const float *v){auto ids=(const unsigned char*)(v+8);float w=0;for(int j=0;j<4;j++)if(ids[j]>=17&&ids[j]<=19)w+=v[9+j];return w;};
    for(size_t t=0;t<faces.length/12;t++){
        const float *a=v+13*idx[3*t],*b=v+13*idx[3*t+1],*c=v+13*idx[3*t+2];
        if((head(a)+head(b)+head(c)>.9f)!=skull)continue;
        uint8_t k=kind((a[1]+b[1]+c[1])/3);
        if(!k)continue;
        float ax=a[6]*W,ay=a[7]*H,bx=b[6]*W,by=b[7]*H,cx=c[6]*W,cy=c[7]*H;
        int x0=std::max(0,int(std::min({ax,bx,cx}))),x1=std::min(W-1,int(std::max({ax,bx,cx}))+1);
        int y0=std::max(0,int(std::min({ay,by,cy}))),y1=std::min(H-1,int(std::max({ay,by,cy}))+1);
        float area=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax);
        if(std::abs(area)<1e-9f)continue;
        for(int py=y0;py<=y1;py++)for(int px=x0;px<=x1;px++){
            float sx=px+.5f,sy=py+.5f;
            float w0=((bx-sx)*(cy-sy)-(by-sy)*(cx-sx))/area,w1=((cx-sx)*(ay-sy)-(cy-sy)*(ax-sx))/area,w2=1-w0-w1;
            if(w0>=-.02f&&w1>=-.02f&&w2>=-.02f)region[size_t(py)*W+px]=k;
        }
    }
    for(int pass=0;pass<4;pass++){
        auto grown=region;
        for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
            size_t i=size_t(y)*W+x;if(region[i])continue;
            grown[i]=region[i-1]|region[i+1]?std::max(region[i-1],region[i+1]):std::max(region[i-W],region[i+W]);
        }
        region.swap(grown);
    }
    return region;
}
static NSBitmapImageRep *rgba(NSData *encoded){
    auto source=[NSBitmapImageRep imageRepWithData:encoded];
    auto rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nullptr pixelsWide:source.pixelsWide pixelsHigh:source.pixelsHigh bitsPerSample:8 samplesPerPixel:4
        hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:source.pixelsWide*4 bitsPerPixel:32];
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    [source drawInRect:NSMakeRect(0,0,source.pixelsWide,source.pixelsHigh)];
    [NSGraphicsContext restoreGraphicsState];
    return rep;
}
static NSImage *picture(NSBitmapImageRep *rep){
    auto image=[[NSImage alloc]initWithSize:NSMakeSize(rep.pixelsWide,rep.pixelsHigh)];[image addRepresentation:rep];
    return image;
}
// Re-dye the shared scan's tee and jeans for a generated hire. Colour tests keep skin, hair and seams.
// shaven: paint skin over the scan's beard, for passers-by who should not have one.
static NSImage *dyed(const float tee[3],int pants,bool shaven=false,const float *hair=nullptr){
    static NSBitmapImageRep *base=rgba(runnerDiffuse);
    int W=int(base.pixelsWide),H=int(base.pixelsHigh);
    // 1 tee, 2 jeans, 3 the hem where either can show: decided by colour.
    static auto region=regions(sourceData,runnerFaces,W,H,[](float y)->uint8_t{return y>1.f&&y<1.58f?1:y>.86f&&y<=1.f?3:y>.13f&&y<=.86f?2:0;});
    constexpr float denim[][3]={{.16f,.2f,.36f},{.09f,.09f,.1f},{.42f,.36f,.24f},{.25f,.26f,.27f},{.12f,.22f,.16f}};
    const float *jean=denim[pants%5];
    NSBitmapImageRep *out=[base copy];
    uint8_t *p=out.bitmapData;
    bands(H,[&](int from,int to){for(size_t i=size_t(W)*from;i<size_t(W)*to;i++){
        uint8_t kind=region[i];if(!kind)continue;
        uint8_t *q=p+4*i;
        float r=q[0]/255.f,g=q[1]/255.f,b=q[2]/255.f,lum=.3f*r+.59f*g+.11f*b;
        float rgb[3];
        bool jeans=kind==2||(kind==3&&b-r>.02f);
        if(!jeans){
            // Grey cotton only: skin is warm, hair and the collar shadow are dark.
            float cotton=std::clamp(1-(r-b-.01f)/.05f,0.f,1.f)*std::clamp((lum-.07f)/.07f,0.f,1.f);
            if(cotton<=0)continue;
            for(int k=0;k<3;k++)rgb[k]=(1-cotton)*q[k]/255.f+cotton*std::min(1.f,lum*tee[k]/.38f);
        }else{
            float blue=std::clamp((b-r-.01f)/.03f,0.f,1.f);
            if(blue<=0)continue;
            for(int k=0;k<3;k++)rgb[k]=(1-blue)*q[k]/255.f+blue*std::min(1.f,lum*jean[k]/.19f);
        }
        for(int k=0;k<3;k++)q[k]=uint8_t(std::clamp(rgb[k]*255.f+.5f,0.f,255.f));
    }});
    if(hair){
        // Recolour hair and beard, leaving the eyes and the skin alone.
        static auto scalp=regions(sourceData,runnerFaces,W,H,[](float y)->uint8_t{return y>1.44f&&(y<1.617f||y>1.645f)?1:0;},true);
        for(size_t i=0;i<size_t(W)*H;i++)if(scalp[i]){
            uint8_t *q=p+4*i;float r=q[0]/255.f,g=q[1]/255.f,b=q[2]/255.f,lum=.3f*r+.59f*g+.11f*b;
            float dark=std::clamp((.40f-lum)/.16f,0.f,1.f);
            for(int k=0;k<3;k++)q[k]=uint8_t(255*std::clamp((1-dark)*q[k]/255.f+dark*hair[k]*(.45f+2.1f*lum),0.f,1.f));
        }
    }
    if(shaven){
        static auto jaw=regions(sourceData,runnerFaces,W,H,[](float y)->uint8_t{return y>1.44f&&y<1.602f?1:0;},true);
        for(size_t i=0;i<size_t(W)*H;i++)if(jaw[i]){
            uint8_t *q=p+4*i;float r=q[0]/255.f,g=q[1]/255.f,b=q[2]/255.f,lum=.3f*r+.59f*g+.11f*b;
            // Stubble and beard are darker and greyer than the cheeks around them.
            float hair=std::clamp((.50f-lum)/.14f,0.f,1.f);
            constexpr float cheek[]={.74f,.55f,.46f};
            for(int k=0;k<3;k++)q[k]=uint8_t(255*((1-hair)*q[k]/255.f+hair*cheek[k]*(.90f+.30f*lum)));
        }
    }
    return picture(out);
}
// Long sleeves on a dyed shirt: the bare arm down to the wrist takes the cloth's colour.
static NSImage *sleeved(NSImage *shirt,const float tee[3]){
    auto out=rgba(shirt.TIFFRepresentation);int W=int(out.pixelsWide),H=int(out.pixelsHigh);
    // The region map sorts by height, so hand it the distance down the forearm in place of that.
    NSMutableData *mesh=[sourceData mutableCopy];auto v=(float*)mesh.mutableBytes;
    for(size_t i=0;i<mesh.length/52;i++,v+=13){
        auto ids=(const unsigned char*)(v+8);float arm=0;const int elbow=v[0]>0?14:22;for(int j=0;j<4;j++)if(ids[j]>=elbow-1&&ids[j]<=elbow+1)arm+=v[9+j];
        F3 a=restPos[elbow],d=restPos[elbow+1]-a;v[1]=arm>.5f?10+simd_dot(F3{v[0],v[1],v[2]}-a,d)/simd_dot(d,d):0;
    }
    auto region=regions(mesh,runnerFaces,W,H,[](float u)->uint8_t{return u>8&&u<10.95f?1:0;});uint8_t *p=out.bitmapData;
    for(size_t i=0;i<size_t(W)*H;i++)if(region[i]){
        uint8_t *q=p+4*i;float r=q[0]/255.f,b=q[2]/255.f,lum=.3f*r+.59f*q[1]/255.f+.11f*b,bare=std::clamp((r-b-.005f)/.03f,0.f,1.f);
        for(int k=0;k<3;k++)q[k]=uint8_t(255*std::clamp((1-bare)*q[k]/255.f+bare*tee[k]*(.62f+.75f*lum),0.f,1.f));
    }
    return picture(out);
}
// Print a word across the shoulders of the shared scan's shirt. Works back from each texel to the point on the
// back it covers, so the letters run straight over seams in the texture.
static NSImage *stencilled(NSImage *shirt,NSString *word){
    auto out=rgba(shirt.TIFFRepresentation);int W=int(out.pixelsWide),H=int(out.pixelsHigh);
    constexpr int w=520,h=170;constexpr float half=.125f,top=1.375f,tall=.082f;
    auto ink=rgba([NSImage imageWithSize:NSMakeSize(w,h) flipped:NO drawingHandler:^BOOL(NSRect){
        auto look=@{NSFontAttributeName:[NSFont fontWithName:@"Arial-BoldMT" size:158]?:[NSFont boldSystemFontOfSize:158],NSForegroundColorAttributeName:NSColor.whiteColor};
        NSSize s=[word sizeWithAttributes:look];[word drawAtPoint:NSMakePoint((w-s.width)/2,(h-s.height)/2) withAttributes:look];return YES;}].TIFFRepresentation);
    int iw=int(ink.pixelsWide),ih=int(ink.pixelsHigh);
    auto v=(const float*)sourceData.bytes;auto idx=(const uint32_t*)runnerFaces.bytes;uint8_t *p=out.bitmapData;const uint8_t *q=ink.bitmapData;
    for(size_t t=0;t<runnerFaces.length/12;t++){
        const float *a=v+13*idx[3*t],*b=v+13*idx[3*t+1],*c=v+13*idx[3*t+2];
        if(a[5]+b[5]+c[5]>-.6f||std::max({a[1],b[1],c[1]})<top-tall||std::min({a[1],b[1],c[1]})>top||std::min({std::abs(a[0]),std::abs(b[0]),std::abs(c[0])})>half)continue;
        float ax=a[6]*W,ay=a[7]*H,bx=b[6]*W,by=b[7]*H,cx=c[6]*W,cy=c[7]*H,area=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax);
        if(std::abs(area)<1e-9f)continue;
        int x0=std::max(0,int(std::min({ax,bx,cx}))),x1=std::min(W-1,int(std::max({ax,bx,cx}))+1),y0=std::max(0,int(std::min({ay,by,cy}))),y1=std::min(H-1,int(std::max({ay,by,cy}))+1);
        for(int py=y0;py<=y1;py++)for(int px=x0;px<=x1;px++){
            float sx=px+.5f,sy=py+.5f,w0=((bx-sx)*(cy-sy)-(by-sy)*(cx-sx))/area,w1=((cx-sx)*(ay-sy)-(cy-sy)*(ax-sx))/area,w2=1-w0-w1;
            if(w0<-.02f||w1<-.02f||w2<-.02f)continue;
            float x=w0*a[0]+w1*b[0]+w2*c[0],y=w0*a[1]+w1*b[1]+w2*c[1],u=(half-x)/(2*half),d=(top-y)/tall;
            if(u<0||u>=1||d<0||d>=1)continue;
            float k=q[4*(int(d*ih)*iw+int(u*iw))+3]/255.f*.93f;uint8_t *o=p+4*(size_t(py)*W+px);
            for(int j=0;j<3;j++)o[j]=uint8_t(o[j]*(1-k)+232*k);
        }
    }
    return picture(out);
}
// The scanned hires' signature garment (Kit's jacket, Sam's trunks and gloves, Vic's
// raincoat), found by hue and saturation inside the body region and re-dyed.
static SCNMaterial *ownDress;   // the player's dyed copy of a scan material, nil for the stock look
static NSImage *garment(int style,const float colour[3]){
    struct Spec {float hue,width,sat,low;};
    constexpr Spec specs[4]={{0,0,1,0},{355,18,.50f,.5f},{352,16,.55f,0},{42,16,.62f,0}};
    const Spec s=specs[style];
    static NSBitmapImageRep *bases[4];static std::vector<uint8_t> maps[4];
    Body &b=ownBody[style];
    if(!bases[style]){
        bases[style]=rgba(b.diffuse);
        static float low;low=s.low;
        maps[style]=regions(b.data,b.faces,int(bases[style].pixelsWide),int(bases[style].pixelsHigh),[](float y)->uint8_t{return y>low&&y<1.58f?1:0;});
    }
    NSBitmapImageRep *out=[bases[style] copy];
    size_t n=size_t(out.pixelsWide)*out.pixelsHigh;
    uint8_t *p=out.bitmapData;
    auto weight=[&](const uint8_t *q){
        float r=q[0]/255.f,g=q[1]/255.f,b=q[2]/255.f,hi=std::max({r,g,b}),lo=std::min({r,g,b});
        if(hi<.04f)return 0.f;
        float sat=(hi-lo)/hi,h=hi==lo?0:hi==r?60*std::fmod((g-b)/(hi-lo)+6,6.f):hi==g?60*((b-r)/(hi-lo)+2):60*((r-g)/(hi-lo)+4);
        float d=std::abs(std::fmod(h-s.hue+540,360.f)-180);
        return std::clamp((sat-s.sat)/.1f,0.f,1.f)*std::clamp((s.width-d)/6,0.f,1.f);
    };
    double sum=0,count=0;
    for(size_t i=0;i<n;i++)if(maps[style][i]){float w=weight(p+4*i);if(w>.5f){auto q=p+4*i;sum+=std::max({q[0],q[1],q[2]})/255.;count++;}}
    float value=count?float(sum/count):.6f;
    for(size_t i=0;i<n;i++){
        if(!maps[style][i])continue;
        uint8_t *q=p+4*i;float w=weight(q);if(w<=0)continue;
        float shade=std::max({q[0],q[1],q[2]})/255.f/value;
        for(int k=0;k<3;k++)q[k]=uint8_t(std::clamp(((1-w)*q[k]/255.f+w*std::min(1.f,colour[k]*1.1f*shade))*255.f+.5f,0.f,255.f));
    }
    return picture(out);
}
// Author the cast in bind space once. The wrist, ankle and neck seams stay pinned.
static NSData *fittedMesh(int style,bool cast=false){
    if(cast&&independent(style))return ownBody[style].data;
    static NSData *fits[4];
    if(fits[style])return fits[style];
    struct Fit {float shoulders,waist,jaw,cheeks;};
    constexpr Fit cut[]={{.014f,-.006f,.002f,.001f},{.026f,.013f,.009f,.004f},
                         {-.009f,-.012f,-.005f,-.002f},{.022f,-.009f,.004f,-.003f}};
    const Fit fit=cut[style];
    NSMutableData *data=[sourceData mutableCopy];
    auto v=(float*)data.mutableBytes;
    auto falloff=[](float t){float a=std::max(0.f,1.f-t*t);return a*a;};
    for(size_t i=0;i<data.length/52;i++,v+=13){
        float x=v[0],y=v[1],z=v[2];
        // Each performer has their own head proportions, nose bridge and leg silhouette.
        constexpr float skull[]={0,.082f,-.067f,.035f},nose[]={0,-.013f,.006f,-.007f};
        constexpr float chin[]={0,-.009f,.007f,-.015f},denim[]={0,.008f,-.004f,.005f};
        if(y>.20f&&y<.97f&&std::abs(x)<.29f){
            float bulk=denim[style]*falloff((y-.67f)/.39f);
            v[0]+=bulk*v[3];v[2]+=bulk*v[5];
        }
        if(y>1.46f&&std::abs(x)<.14f){
            float mask=falloff((y-1.619f)/.16f);
            v[0]+=x*skull[style]*mask;
            v[2]+=nose[style]*falloff(x/.027f)*falloff((y-1.59f)/.053f)*std::clamp((z-.06f)*25,0.f,1.f);
            v[1]+=chin[style]*falloff((y-1.51f)/.075f)*falloff(x/.082f);
        }
        if(y<.88f||y>1.69f)continue;
        float chest=falloff((y-1.32f)/.21f)*falloff(x/.38f);
        float waist=falloff((y-1.04f)/.18f)*falloff(x/.27f);
        float shape=chest*fit.shoulders+waist*fit.waist;
        // Diagonal folds taper into the side seams above the hem.
        float fold=falloff((y-1.07f)/.135f)*falloff(x/.24f);
        float phase=119*y+12*x+1.7f*std::sin(18*x+5*z);
        float offset=shape+.0034f*fold*std::sin(phase);
        v[0]+=offset*v[3];v[1]+=offset*v[4]*.35f;v[2]+=offset*v[5];
        v[4]-=.4046f*fold*std::cos(phase)*(1-v[4]*v[4]);
        if(y>1.46f&&std::abs(x)<.13f){
            float face=falloff((z-.032f)/.107f);
            float width=fit.jaw*falloff((y-1.515f)/.059f)+fit.cheeks*falloff((y-1.583f)/.073f);
            v[0]+=face*width*std::clamp(x*18.f,-1.f,1.f);
        }
    }
    fits[style]=data;return data;
}
// Facial deltas in local mesh coordinates, evaluated before skinning.
static F3 expression(F3 p,float strain,float blink,const FaceMap &map,const Features &a){
    if(p.y<1.46f||p.y>1.71f||p.z<map.front)return p;
    auto band=[](float d){float w=std::max(0.f,1-d*d);return w*w;};
    float mask=std::clamp((p.z-map.front)/.042f,0.f,1.f);
    float x=std::abs(p.x-a.x*.001f),eyeY=p.y-(1.6f+a.eye*.001f);
    float lipY=p.y-(1.6f+a.mouth*.001f);
    float orbit=band((x-.001f*a.spacing)/.03f)*mask;
    float lid=orbit*band(eyeY/.019f);
    float brow=orbit*band((eyeY-.024f)/.021f);
    float cheek=band((x-.044f)/.032f)*band((eyeY+.027f)/.027f)*mask;
    float lip=band(lipY/.023f)*band(x/(.001f*a.width+.019f))*mask;
    float jaw=band((lipY+.029f)/.043f)*band(x/.081f)*mask;
    p.y+=strain*(brow*.009f+cheek*.004f-jaw*.015f-lip*.003f);
    p.y-=eyeY*lid*std::max(blink*.98f,strain*.34f);
    p.x+=p.x*lip*strain*.22f;
    p.z+=strain*(lip*.004f-jaw*.006f+cheek*.003f);
    return p;
}
#include "Head.h"
// Cut one scan along its lids and lips. The painted eyes stay available as a second element.
static void carve(int style){
    const bool own=independent(style);if(style&&!own)return;
    NSData *mesh=own?ownBody[style].data:sourceData,*faces=own?ownBody[style].faces:runnerFaces;
    const Features &f=features[style];const FaceMap &map=own?ownBody[style].map:runnerMap;
    Head::Skin s;auto v=(const float*)mesh.bytes;s.v.assign(v,v+mesh.length/4);auto t=(const uint32_t*)faces.bytes;s.t.assign(t,t+faces.length/4);
    auto front=[&](F3 p){return p.z>map.front+.02f;};
    auto eyes=[&](F3 p){return front(p)&&std::abs((p.y-1.6f)*1000-f.eye)<15&&std::abs(std::abs(p.x*1000-f.x)-f.spacing)<22;};
    auto mouth=[&](F3 p){return front(p)&&std::abs((p.y-1.6f)*1000-f.mouth)<14&&std::abs(p.x*1000-f.x)<f.width+7;};
    Head::refine(s,[&](F3 p){return eyes(p)||mouth(p);});
    auto stay=[](std::vector<uint32_t> &out,const uint32_t *c,int n,bool){out.insert(out.end(),c,c+n);};
    Head::split(s,mouth,[&](F3 p){return p.y-Head::lipLine(f,Head::lips[style],p.x);},stay);
    Head::split(s,eyes,[&](F3 p){return Head::inEye(f,p.x,p.y);},[&](std::vector<uint32_t> &out,const uint32_t *c,int n,bool inside){
        auto &to=inside?s.lids:out;to.insert(to.end(),c,c+n);});
    Head::anatomy(style,s.v,s.t,s.lids,map.front);
    auto element=[](const std::vector<uint32_t> &t){return [SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:t.data() length:t.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:t.size()/3 bytesPerIndex:4];};
    NSData *data=[NSData dataWithBytes:s.v.data() length:s.v.size()*4];
    std::vector<uint32_t> all=s.t;all.insert(all.end(),s.lids.begin(),s.lids.end());NSData *every=[NSData dataWithBytes:all.data() length:all.size()*4];
    auto uv=[SCNGeometrySource geometrySourceWithData:data semantic:SCNGeometrySourceSemanticTexcoord vectorCount:data.length/52 floatComponents:YES componentsPerVector:2 bytesPerComponent:4 dataOffset:24 dataStride:52];
    if(own){auto &b=ownBody[style];b.data=data;b.faces=every;b.element=element(s.t);b.painted=element(s.lids);b.uv=uv;}
    else{sourceData=data;runnerFaces=every;::element=element(s.t);paintedEyes=element(s.lids);texcoords=uv;}
}
// Joints have inertia. Where a limb folds flat or straightens, the two or three points the physics knows allow opposite
// answers one tick apart, and a drawn elbow, knee or wrist would jump from one to the other. A joint that is asked to
// change speed faster than flesh can keeps going as it was, and what it missed is let out over the next third of a second.
// Anything slower passes through untouched, so there is no lag. Runs on the take's clock: replays move the same way.
struct Momentum {
    static constexpr float sudden=900,firm=14,longest=.1f;   // rad/s per second a joint may follow at once; stiffness of the return
    simd_quatf was[24],off[24];F3 rate[24]={},back[24]={};double clock=-1;bool busy=false;
    static F3 turnOf(simd_quatf q){float s=simd_length(q.vector.xyz);return s<1e-7f?q.vector.xyz*2.f:q.vector.xyz*(2*std::atan2(s,q.vector.w)/s);}
    static simd_quatf by(F3 r){float a=simd_length(r);return a<1e-7f?simd_quaternion(0.f,F3{0,1,0}):simd_quaternion(a,r/a);}
    static float angle(simd_quatf q){return 2*std::atan2(simd_length(q.vector.xyz),std::abs(q.vector.w));}
    static simd_quatf shortest(simd_quatf q){if(q.vector.w<0)q.vector=-q.vector;return q;}
    void rest(){for(int i=0;i<24;i++){off[i]=simd_quaternion(0.f,F3{0,1,0});rate[i]=back[i]={};}busy=false;}
    // q: every joint's turn relative to its parent, replaced by what should be drawn. loose: whether sudden turns are softened at all.
    void step(double now,simd_quatf *q,bool loose,float armStep,bool leaving,bool skirt){
        const float h=float(now-clock);
        if(clock<0||h<-1e-6f||h>longest||(!loose&&!busy)){
            const bool fresh=clock<0||h<-1e-6f||h>longest;
            if(fresh)rest();else if(h>1e-6f)for(int i=0;i<24;i++)rate[i]=turnOf(shortest(simd_mul(q[i],simd_conjugate(was[i]))))/h;
            for(int i=0;i<24;i++)was[i]=q[i];
            clock=now;return;
        }
        if(h>1e-6f){
            busy=false;
            // The physics runs at 120 Hz. Only cover missing poses on slower
            // screens, keeping full-rate contact and backpack clearance intact.
            // Capped at one physics tick's worth, and a slower screen does not earn a bigger jump: what the eye sees between two
            // pictures is the change of speed times the time between them, so at 60 Hz a joint may change speed by half as much.
            const float most=sudden/120*(h<1.f/120?h*120:std::max(.5f,1/(h*120)));
            const float armLimit=h>1.5f/120?armStep/h:0.f;
            for(int i=0;i<24;i++){
                // A turn has two spellings; staying with one keeps the offset from unwinding the long way round.
                if(simd_dot(q[i].vector,was[i].vector)<0)q[i].vector=-q[i].vector;
                F3 v=turnOf(shortest(simd_mul(q[i],simd_conjugate(was[i]))))/h,change=v-rate[i];
                const float n=simd_length(change);
                // A skirt follows the legs' pose: legs that trail behind it show, so there they keep the full tick's worth.
                const float cap=skirt&&i<9?sudden*std::min(h,1.f/120):most;
                if(loose&&n>cap)v=rate[i]+change*(cap/n);
                // A folded limb can swap bend planes while leaving the seat. Limit the
                // accumulated spin too, without clipping the physical impact later.
                const bool arm=(i>=13&&i<=15)||i>=21;
                const bool limb=(i>=1&&i<=8)||arm;
                const float maxSpin=leaving&&limb?12.f:(arm?armLimit:0.f);
                const bool brake=loose&&maxSpin>0&&simd_length_squared(v)>maxSpin*maxSpin;
                if(brake)v=simd_normalize(v)*maxSpin;
                if(loose&&(n>most||brake)){
                    // Same place as before plus the turn it could manage; the rest goes into the offset.
                    off[i]=simd_mul(simd_mul(simd_mul(off[i],by(v*h)),was[i]),simd_conjugate(q[i]));
                }
                rate[i]=v;was[i]=q[i];
                F3 x=turnOf(off[i]);
                if(simd_length_squared(x)+simd_length_squared(back[i])*1e-3f<1e-8f){off[i]=simd_quaternion(0.f,F3{0,1,0});back[i]={};continue;}
                // Critically damped, solved exactly so that any frame rate gives the same path.
                // One flung more than a radian off comes back more gently, or the way back would be a whip of its own.
                const float pull=firm/std::sqrt(std::max(1.f,simd_length(x)));
                F3 b=back[i]+x*pull;float fade=std::exp(-pull*h);
                F3 to=(x+b*h)*fade;back[i]=(back[i]-b*(pull*h))*fade;off[i]=by(to);busy=true;
            }
            clock=now;
        }
        for(int i=0;i<24;i++)q[i]=simd_mul(off[i],q[i]);
    }
};
// The face a full figure is wearing. It runs on the take's own clock, so a replay pulls the same faces.
struct Lead {
    __weak SCNNode *target=nil;Claims::Face face;Head::Parts parts;double clock=-1;int style=-1;float bruise=-1;SCNGeometrySource *marks=nil;NSInteger count=0;bool close=false,guest=false,filmed=false;double wall=0;
    Momentum momentum;
    // How far each joint of the arms and legs is turned aside, after its inertia, for the ground, the shoulder or a rucksack.
    // Kept so that it comes and goes gradually.
    struct Nudge {simd_quatf by[14];double clock=-1;bool on=false;} nudge;
    double felt=0;                        // hardest blow the body has reported so far
    // The trunk as physics last had it: a sudden change of speed is a knock, however small beside the worst one.
    struct Trunk {V at[3],v[3];int known=0;} trunk;
    static inline bool tender=true;       // tests: false reacts to the worst blow so far and nothing else
    int knocks=0;
    // A replay goes by at half speed and so looks twice as often. It repeats the knocks of the take instead of judging again.
    struct Knock {double at,force;V where;};std::vector<Knock> took;
    void jostle(const Game &g,bool loose,double h){
        if(replay){
            trunk.known=0;if(!tender||h<1e-6||h>.5)return;
            for(size_t k=took.size();k-->0;)if(took[k].at>g.time-h+1e-7&&took[k].at<=g.time+1e-7&&(took[k].where-g.body[1]).len()<.4){face.knock(took[k].force);break;}
            return;
        }
        if(!loose||h>.05){trunk.known=0;return;}
        if(h<1e-6)return;
        double most=0;bool leapt=false;
        for(int i=0;i<3;i++){
            V v=(g.body[i]-trunk.at[i])*(1/h);
            if(trunk.known>0&&v.len()*h>.8)leapt=true;            // moved, not thrown
            // Being thrown is no knock, being stopped or turned aside is.
            if(trunk.known>4&&v.len()<trunk.v[i].len()+.4)most=std::max(most,(v-trunk.v[i]).len());
            trunk.at[i]=g.body[i];trunk.v[i]=v;
        }
        trunk.known=leapt?1:std::min(trunk.known+1,5);
        if(tender&&!leapt&&most>2.2&&face.joltAge>.3){
            const double force=std::min(.5,most*.06);face.knock(force);if(took.size()>=256)took.erase(took.begin(),took.begin()+64);took.push_back({g.time,force,g.body[1]});
        }
    }
    F3 head={},front={0,0,-1};            // in the figure's own space, middle of the face and the way it looks
    F3 joints[24]={};simd_quatf turns[24]={};   // the rest of the body
    simd_quatf chest=simd_quaternion(0.f,F3{0,1,0});F3 chestAt={};   // rib cage, as rig[11]
    F3 headIn(SCNNode *who)const{return simd_mul(who.simdWorldTransform,simd_make_float4(head,1)).xyz;}
    F3 facing(SCNNode *who)const{return simd_normalize(simd_mul(who.simdWorldTransform,simd_make_float4(front,0)).xyz);}
    void step(double now,double stress,int who,bool calm,double impact=0){
        if(style!=who||clock<0||now<clock-1e-6||now-clock>.5){parts.wipe();felt=impact;face.reset(0x5eed0000u+who);face.input=face.level=stress;style=who;}
        else{face.reduced=calm;for(double dt=now-clock;dt>1e-6;dt-=1./120)face.step(stress,std::min(dt,1./120));}
        // Falling keeps the stress up, so the landing itself has to be told apart.
        if(impact>felt+1){felt=impact;face.knock(impact*.09);}
        clock=now;wall=CACurrentMediaTime();
    }
};
static std::vector<std::unique_ptr<Lead>> leads;
// Everybody drawn as a skinned body, by their joints: what stands in the way of a lens is worked out from these.
struct Figure {__weak SCNNode *node;F3 at[24];simd_quatf turn[24];};
static std::vector<Figure> figures;
static void noteJoints(SCNNode *target,float size){
    Figure *f=nullptr;for(auto &k:figures)if(k.node==target){f=&k;break;}
    if(!f){figures.erase(std::remove_if(figures.begin(),figures.end(),[](auto &k){return !k.node;}),figures.end());figures.push_back({target,{}});f=&figures.back();}
    for(int i=0;i<24;i++){f->turn[i]=rig[i].simdOrientation;f->at[i]=rig[i].simdPosition+simd_act(f->turn[i],restPos[i]*size);}
    if((target.categoryBitMask&~Head::beamBit)!=Head::figureBit)target.categoryBitMask=Head::figureBit;
}
static Lead& leadOf(SCNNode *target){
    for(auto &l:leads)if(l->target==target)return *l;
    leads.erase(std::remove_if(leads.begin(),leads.end(),[](auto &l){return !l->target;}),leads.end());
    leads.push_back(std::make_unique<Lead>());leads.back()->target=target;return *leads.back();
}
static double careerInjury();
static bool calm=false;               // the player asked for less motion
static double wounds=-1;              // injury to show on the player's face, or -1 for the career's
static SCNNode *(*filming)()=nullptr; // whichever camera is on air
static int closeUp=-1;                // tests: 1 always draws the working face, 0 never
// Scan to dress a passer-by in, with its own dyed copy of that scan's material. Set around one animateRunner call.
// turf: the ground is at zero and toes stay above it.
// flat: how level each shoe is kept, for people who are standing rather than tumbling.
// stride: how much of a walking or running step this is, with `ball` the toe joint the gait asks for.
// limp: how slack the trunk is, 0 in control to 1 tumbling; negative works it out from the pose.
// firm: keep the back straight, for poses fitted to furniture.
// whole: bones keep their length from the first tick of a release, however much of the old pose is still in it.
// seated: how much of the weight is in a seat, where the hips cannot turn with the knees.
// hold: what each hand is holding. ground: depth of a point below the ground in the figure's space, for loose bodies.
// settle: how much of that the pose itself makes room for, for people on their way back to their feet.
// hem: how much of a trouser leg may crumple on the floor instead of lifting the shoe, metres.
// rug: how far a point is above the floor somebody stands or sits on, in the figure's space. Trouser cloth folds on it, and whatever
// lies against a planted sole stays with the shoe. planted: how much of that second part applies to each foot.
// strapped: something is still throwing them, which is not a blow.
// from, keep: ease out of another figure's joints, `keep` of the way still in them. still: pose the joints, draw nothing.
// A round bar in one hand. In its own frame the bar runs along x, the palm comes down on it from +y and the fingers point
// along -z. turn: how far the hand has settled onto it. close: how far the fingers are round it.
// placed: the wrist goes where this hand's shape needs it for the bar to pass through `at`; otherwise it stays put.
struct Clasp {float turn=0,close=0,radius=.022f;simd_quatf frame=simd_quaternion(0.f,F3{0,1,0});bool placed=false;F3 at={};
    float bend=0;F3 inward={};   // bend: 1 / radius of a rim, curving toward `inward` in the bar's own frame
    bool shafted=false;F3 foot={};};   // shafted: the bar is the handle of a stick whose other end is at `foot`
struct Extra {int body=-1,head=1;SCNMaterial *dress=nil;float flat[2]={0,0};bool turf=false;float hem=0,planted[2]={0,0};std::function<float(F3)> rug;float toe[2]={0,0};
    Clasp hold[2];std::function<float(F3)> ground;std::function<F3(F3)> berth;float settle=1;   // berth: how a point has to move to be clear of whatever somebody is getting out of
    float armStep=0; // max arm turn per drawing when skipping physics ticks, radians (zero disables)
    float stride=0;V ball[2];float limp=-1,seated=0;bool firm=false,whole=false,strapped=false;
    const struct Stance *from=nullptr;float keep=0;bool still=false,skirt=false;NSData *shape=nil;   // shape: this passer-by's own cut of the shared scan; skirt: cloth hangs on the legs
    void grab(float turn,float close){for(auto &h:hold){h=Clasp{};h.turn=turn;h.close=close;}}};
static Extra extra;
// Somebody in the crowd who has been knocked over: they lie on the ground like the performer, and it lets go of the pose
// again as their soles take over. risen: how far through getting up, or negative while they are down.
static void onGround(std::function<float(F3)> ground,double risen){
    extra.ground=std::move(ground);extra.settle=risen<0?1:1-float(Game::ease((risen-2.3)/.5));
}
static bool momentous=true;   // tests: false draws every joint exactly where the pose puts it
static bool flattened=true;   // tests: false leaves skin wherever the pose puts it
static Clasp clasped[2];   // what the figure being drawn holds
// A scanned hand has one bone. This is where its fingers point, which way the thumb and the palm are, and where the
// knuckles sit along it, all in bind space, so the fingers can be rolled round something without joints of their own.
struct Palm {F3 wrist={},finger={0,-1,0},thumb={0,0,1},palm={1,0,0};float knuckle=.1f,length=.2f,middle=0,half=.009f,edge=1,opposed=0,bend[2]={};};
static const Palm& palmOf(int style,int side){
    static Palm made[5][2];static bool done[5][2];auto &h=made[style+1][side];
    if(done[style+1][side])return h;
    done[style+1][side]=true;
    const int bone=side?23:15;NSData *mesh=style<0?sourceData:ownBody[style].data;
    std::vector<F3> all;auto v=(const float*)mesh.bytes;
    for(size_t i=0;i<mesh.length/52;i++,v+=13){
        auto ids=(const unsigned char*)(v+8);float w=0;for(int j=0;j<4;j++)if(ids[j]==bone)w+=v[9+j];
        if(w>.8f)all.push_back(F3{v[0],v[1],v[2]});
    }
    h.wrist=restPos[bone];if(all.size()<50)return h;
    auto mean=[&](float from){F3 sum={};int n=0;for(auto &p:all)if(simd_dot(p-h.wrist,h.finger)>from){sum+=p;n++;}return sum/float(std::max(n,1));};
    auto reach=[&]{float far=0;for(auto &p:all)far=std::max(far,simd_dot(p-h.wrist,h.finger));return far;};
    for(int k=0;k<4;k++)h.finger=simd_normalize(mean(.62f*reach())-h.wrist);
    h.length=reach();h.knuckle=.50f*h.length;
    // The fingers lie side by side: their widest spread is the knuckle line, and the thumb end of it is in front.
    F3 centre=mean(.62f*h.length),a=simd_normalize(simd_cross(h.finger,F3{0,0,1})),b=simd_cross(a,h.finger);
    float aa=0,ab=0,bb=0;
    for(auto &p:all){F3 d=p-centre;if(simd_dot(p-h.wrist,h.finger)<.62f*h.length)continue;float x=simd_dot(d,a),y=simd_dot(d,b);aa+=x*x;ab+=x*y;bb+=y*y;}
    float angle=.5f*std::atan2(2*ab,aa-bb);
    h.thumb=a*std::cos(angle)+b*std::sin(angle);if(h.thumb.z<0)h.thumb=-h.thumb;
    h.palm=side?simd_cross(h.thumb,h.finger):simd_cross(h.finger,h.thumb);
    auto sorted=[&](F3 way,auto pick){
        std::vector<float> v;for(auto &p:all){F3 d=p-h.wrist;if(pick(simd_dot(d,h.finger)/h.length,simd_dot(d,h.thumb)))v.push_back(simd_dot(d,way));}
        std::sort(v.begin(),v.end());return v;
    };
    // Where the index finger ends and the thumb begins, the thickness of the fingers just past the knuckles,
    // and how far in front of the palm the thumb hangs.
    if(auto v=sorted(h.thumb,[](float u,float){return u>.78f;});v.size()>20)h.edge=v[v.size()*49/50]+.002f;
    if(auto v=sorted(h.palm,[&](float u,float t){return u>.5f&&u<.62f&&t<h.edge-.008f;});v.size()>20){float lo=v[v.size()/10],hi=v[v.size()*9/10];h.middle=(lo+hi)/2;h.half=(hi-lo)/2;}
    if(auto v=sorted(h.palm,[&](float u,float t){return u>.5f&&t>h.edge+.008f;});v.size()>20)h.opposed=(v[v.size()/20]+v[v.size()*19/20])/2-h.middle;
    // Relaxed fingers already hang a little curled: a parabola along their middle, taken out before they are rolled up.
    double ss=0,sc=0,cc=0,sh=0,ch=0;
    for(auto &p:all){
        F3 d=p-h.wrist;double s=simd_dot(d,h.finger)-h.knuckle,y=simd_dot(d,h.palm)-h.middle;
        if(s<=0||simd_dot(d,h.thumb)>h.edge-.004f)continue;
        ss+=s*s;sc+=s*s*s;cc+=s*s*s*s;sh+=s*y;ch+=s*s*y;
    }
    double det=ss*cc-sc*sc;if(det>1e-20){h.bend[0]=float((sh*cc-ch*sc)/det);h.bend[1]=float((ss*ch-sc*sh)/det);}
    return h;
}
// Where the wrist goes, from the middle of a round rail along x, and how the hand is turned there.
constexpr float railDip=.30f,railYaw=.26f,railRadius=.022f;
static simd_quatf railHand(const Palm &h,int side){
    float sign=side?1:-1;
    F3 finger={-sign*std::sin(railYaw)*std::cos(railDip),-std::sin(railDip),-std::cos(railYaw)*std::cos(railDip)};
    F3 thumb=simd_normalize(F3{-sign*std::cos(railYaw),0,std::sin(railYaw)}),palm=side?simd_cross(thumb,finger):simd_cross(finger,thumb);
    return simd_quaternion(simd_mul(simd_matrix(finger,thumb,palm),simd_transpose(simd_matrix(h.finger,h.thumb,h.palm))));
}
static F3 railWrist(const Palm &h,int side,float size,float radius=railRadius){
    return -simd_act(railHand(h,side),h.finger*h.knuckle*size+h.palm*((h.middle+h.half)*size+radius));
}
// The frame of a wheel rim where a hand holds it. up: along the rim toward the top, where the thumb goes.
// out: away from the hub. back: off the face of the wheel, toward the driver.
static simd_quatf rimHold(int side,F3 up,F3 out,F3 back){
    F3 x=side?-up:up,y=simd_normalize(out*.80f+back*.60f);
    return simd_quaternion(simd_matrix(x,y,simd_cross(x,y)));
}
// One hand on a steering wheel, `angle` round from the top and positive to the right.
static Clasp onRim(int side,V hub,double rake,double ring,double angle,float turn=1,float close=1){
    F3 across={1,0,0},top={0,float(std::sin(rake)),-float(std::cos(rake))},back={0,float(std::cos(rake)),float(std::sin(rake))};
    F3 out=across*float(std::sin(angle))+top*float(std::cos(angle)),up=(across*-float(std::cos(angle))+top*float(std::sin(angle)))*(side?1.f:-1.f);
    Clasp c;c.turn=turn;c.close=close;c.radius=.0155f;c.frame=rimHold(side,up,out,back);c.placed=true;
    c.at=F3{float(hub.x),float(hub.y),float(hub.z)}+out*float(ring);c.bend=float(1/ring);c.inward=simd_act(simd_conjugate(c.frame),-out);
    return c;
}
// Cloth and shoe leather this close to the sole (height in bind space) are held by the floor, not by the shin above.
// SceneKit works out tangents for every mesh that comes without them, on one core, each time a body is drawn in a new
// pose. They only turn with the skin, so each scan gets its own once, at rest: xyz along the picture's u, w its hand.
struct Grain {NSData *mesh=nil;std::vector<simd_float4> at;};
static const std::vector<simd_float4>& grainOf(NSData *mesh,SCNGeometryElement *faces,SCNGeometryElement *more=nil){
    static std::map<const void*,Grain> known;auto &g=known[(__bridge const void*)mesh];if(g.mesh)return g.at;
    g.mesh=mesh;auto v=(const float*)mesh.bytes;const size_t n=mesh.length/52;std::vector<F3> along(n,F3{}),across(n,F3{});
    for(SCNGeometryElement *el in more?@[faces,more]:@[faces]){
        assert(el.bytesPerIndex==4&&el.primitiveType==SCNGeometryPrimitiveTypeTriangles);auto tri=(const uint32_t*)el.data.bytes;
        for(NSInteger i=0;i<el.primitiveCount;i++,tri+=3){
            const float *a=v+13*tri[0],*b=v+13*tri[1],*c=v+13*tri[2];
            F3 p=F3{b[0],b[1],b[2]}-F3{a[0],a[1],a[2]},q=F3{c[0],c[1],c[2]}-F3{a[0],a[1],a[2]};
            const float s1=b[6]-a[6],t1=b[7]-a[7],s2=c[6]-a[6],t2=c[7]-a[7],area=s1*t2-s2*t1;if(std::abs(area)<1e-14f)continue;
            F3 u=(p*t2-q*t1)/area,w=(q*s1-p*s2)/area;
            for(int k=0;k<3;k++){along[tri[k]]+=u;across[tri[k]]+=w;}
        }
    }
    g.at.resize(n);
    for(size_t i=0;i<n;i++){
        const float *q=v+13*i;F3 up={q[3],q[4],q[5]};up=simd_length_squared(up)>1e-12f?simd_normalize(up):F3{0,1,0};
        F3 t=along[i]-up*simd_dot(up,along[i]);
        if(simd_length_squared(t)<1e-16f)t=simd_cross(up,std::abs(up.x)<.9f?F3{1,0,0}:F3{0,1,0});
        t=simd_normalize(t);g.at[i]=simd_make_float4(t,simd_dot(simd_cross(up,t),across[i])<0?-1:1);
    }
    return g.at;
}
static float gripped(float y){float t=std::clamp((.085f-y)/.045f,0.f,1.f);return t*t*(3-2*t);}
static bool inSack(const float *v){return v[2]<-.125f&&v[1]>1.f&&v[1]<1.75f&&!(v[1]>1.6f&&v[2]>-.16f);}
// A posed figure is new every frame. Written straight into memory the graphics chip reads, it need not be copied again
// while SceneKit draws. The mesh holds on to its buffer, so a frame still being drawn is never written over.
static id<MTLBuffer> skinRoom(int count){static id<MTLDevice> chip=MTLCreateSystemDefaultDevice();return [chip newBufferWithLength:std::max(1,count)*48 options:MTLResourceStorageModeShared];}
static SCNGeometrySource *skinLane(id<MTLBuffer> room,NSString *kind,int offset,int parts,int count){
    return [SCNGeometrySource geometrySourceWithBuffer:room vertexFormat:parts==4?MTLVertexFormatFloat4:MTLVertexFormatFloat3 semantic:kind vertexCount:count dataOffset:offset dataStride:48];
}
static void deform(SCNNode *target,SCNMaterial *material,float strain,float blink,int style,bool cast=false,float size=1,Lead *lead=nullptr){
    bool own=cast&&independent(style);
    NSData *mesh=own?ownBody[style].data:sourceData;
    const FaceMap &map=own?ownBody[style].map:runnerMap;
    bool heavy=material==fabric&&bulk!=0;   // only the player's performer carries the generated build
    if(own&&extra.body>=0)material=extra.dress;
    else if(own)material=material==fabric?(ownDress?:ownBody[style].material):ownBody[style].material;
    // Dual-quaternion skinning keeps twisted sleeves and bent knees full.
    simd_float4 real[24],dual[24];
    for(int j=0;j<24;j++){
        auto rotation=rig[j].simdOrientation;
        auto translation=simd_quaternion(simd_make_float4(rig[j].simdPosition,0));
        real[j]=rotation.vector;
        dual[j]=simd_mul(translation,rotation).vector*.5f;
    }
    const int kind=own?style:0;
    int count=int(mesh.length/52);
    auto out=skinRoom(count);
    auto dst=(simd_float4*)out.contents;
    NSData *shape=extra.shape?:fittedMesh(style,cast);auto mesh0=(const float*)shape.bytes;
    const auto *grain=grainOf(shape,own?ownBody[style].element:element,own?ownBody[style].painted:paintedEyes).data();
    const Palm *hands[2]={};float curl[2]={};F3 sag[2]={};
    for(int s=0;s<2;s++)if(auto &c=clasped[s];c.turn>0||c.close>0){
        hands[s]=&palmOf(own?style:-1,s);
        if(c.bend>0)sag[s]=simd_act(simd_conjugate(railHand(*hands[s],s)),c.inward)*(.5f*c.bend*size*std::max(c.turn,c.close));
        curl[s]=std::max(.02f,c.close)/(c.radius/size+hands[s]->half*1.05f);
    }
    // A body on the ground is pressed flat where it lies: cloth and flesh by millimetres, a rucksack by much more.
    const auto *ground=extra.ground&&flattened?&extra.ground:nullptr;
    if(ground){float near=9;for(int j=0;j<24;j++)near=std::min(near,-(*ground)(rig[j].simdPosition+simd_act(rig[j].simdOrientation,restPos[j]*size)));if(near>.55f)ground=nullptr;}
    // Where the bar each hand is closed round really runs, once the arm is posed.
    struct Bar {bool on=false;F3 at,way;float radius,press;} bars[2];
    for(int s=0;s<2;s++)if(auto &c=clasped[s];hands[s]&&c.bend==0){
        const Palm &h=*hands[s];auto q=rig[s?23:15].simdOrientation;
        bars[s]={true,rig[s?23:15].simdPosition+simd_act(q,h.wrist*size+h.finger*h.knuckle*size+h.palm*((h.middle+h.half)*size+c.radius)),
            simd_act(simd_mul(q,simd_conjugate(railHand(h,s))),F3{1,0,0}),c.radius,std::clamp(c.turn,0.f,1.f)*std::clamp(c.close*2,0.f,1.f)};
    }
    F3 rest0[24];for(int j=0;j<24;j++)rest0[j]=restPos[j]*size;
    const bool standing=extra.rug&&flattened;
    // Vertices are independent, so a crowd of skinned people spreads over the idle cores.
    auto skinRange=[&](int from,int to){
    auto src=mesh0+13*size_t(from);
    for(int i=from;i<to;i++,src+=13){
        auto ids=(const unsigned char*)(src+8);
        simd_float4 r={},d={};float cloth=0;
        for(int j=0;j<4;j++)if(src[9+j]>0){
            int bone=ids[j];float share=src[9+j];
            if(standing&&(bone==2||bone==6)){
                cloth+=share;
                if(float k=extra.planted[bone==6]*gripped(src[1]);k>0){
                    const int foot=bone+1;float weight=share*k*(simd_dot(real[foot],real[ids[0]])<0?-1:1);
                    r+=weight*real[foot];d+=weight*dual[foot];share*=1-k;
                }
            }
            float weight=simd_dot(real[bone],real[ids[0]])<0?-share:share;
            r+=weight*real[bone];d+=weight*dual[bone];
        }
        float inv=1.f/std::sqrt(std::max(1e-10f,simd_length_squared(r)));
        auto rotation=simd_quaternion(r*inv);
        F3 translation=simd_mul(simd_quaternion(d*inv),simd_conjugate(rotation)).vector.xyz*2.f;
        F3 rest=heavy?build(src,bulk):F3{src[0],src[1],src[2]},facing={src[3],src[4],src[5]},weave=grain[i].xyz;
        if((ids[0]==15||ids[0]==23)&&hands[ids[0]==23]){
            // Past the knuckles the hand follows an arc about the rail instead of a straight line.
            // The thumb comes up beside the index finger first and goes over the top with the rest.
            const Palm &h=*hands[ids[0]==23];const float k=curl[ids[0]==23];
            const Clasp &c=clasped[ids[0]==23];const float press=std::max(c.turn,c.close);
            F3 d=rest-h.wrist;
            auto ramp=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);};
            float along=ramp((simd_dot(d,h.finger)/h.length-.22f)/.24f),beside=ramp((simd_dot(d,h.thumb)-h.edge)/.012f+.5f);
            F3 raise=h.palm*(-press*h.opposed*along*beside);rest+=raise;d+=raise;
            // The rail crosses the hand at an angle, so each finger bends where the rail passes under it.
            float s=std::max(0.f,simd_dot(d,h.finger)-h.knuckle),u=simd_dot(d,h.finger)-h.knuckle-simd_dot(d,h.thumb)*std::tan(railYaw),up=simd_dot(d,h.palm)-h.middle;
            const float was=up,tube=c.radius/size,near=std::clamp(-u/tube,0.f,1.f);
            up-=c.close*(1-beside)*s*(h.bend[0]+s*h.bend[1]);
            // Whatever still reaches into the rail is pressed flat against it.
            if(u>-tube)up=std::min(up,simd_mix(up,h.half+tube*(1-std::sqrt(1-near*near)),press));
            rest+=h.palm*(up-was);
            if(u>0){
                float a=u*k,r=1/k-up;
                rest+=h.finger*(r*std::sin(a)-u)+h.palm*(1/k-r*std::cos(a)-up);
                auto bend=simd_quaternion(a,simd_cross(h.finger,h.palm));facing=simd_act(bend,facing);weave=simd_act(bend,weave);
            }
            // A steering wheel curves away under the outer fingers.
            if(c.bend>0){float t=simd_dot(d,h.thumb);rest+=sag[ids[0]==23]*std::min(t*t,.0036f)*ramp((simd_dot(d,h.finger)/h.length-.1f)/.3f);}
        }
        F3 shaped=lead?Head::perform(rest,lead->face,map.front,features[kind],Head::lips[kind],!lead->close):expression(rest,strain,blink,map,features[kind]);
        if(size!=1){
            // Height scales the body; adult heads vary much less, so the skull keeps most of its size.
            float skull=0;for(int j=0;j<4;j++)if(ids[j]>=17&&ids[j]<=19)skull+=src[9+j];
            shaped=shaped*size+(shaped-restPos[17])*(skull*(1-size)*.6f);
        }
        F3 v=simd_act(rotation,shaped)+translation;
        if(ground){
            const float give=own&&style==1&&inSack(src)?.022f:.005f,high=-(*ground)(v);
            if(high<6*give)v.y+=give*std::log1p(std::exp(high/give))-high;
        }
        if(standing&&src[1]<.4f&&v.y<.12f){
            // Leather stops at the rug. Cloth folds there: what cannot go down goes outwards, away from the ankle.
            const float give=.0015f*std::min(1.f,cloth*4),high=extra.rug(v);
            const float to=give>1e-5f?give*std::log1p(std::exp(std::min(high/give,40.f))):std::max(0.f,high),up=high>12*give?0:to-high;
            if(up>0){
                v.y+=up;
                const int foot=src[0]*restPos[3].x>0?3:7;F3 out=v-(rig[foot].simdPosition+simd_act(rig[foot].simdOrientation,rest0[foot]));out.y=0;
                const float far=simd_length(out);if(far>.01f)v+=out/far*(.55f*up*std::min(1.f,cloth*2));
            }
        }
        if((ids[0]==15||ids[0]==23)&&bars[ids[0]==23].on){
            // The heel of the hand and the thumb flatten where they lean on the bar.
            const Bar &b=bars[ids[0]==23];F3 out=v-b.at;out-=b.way*simd_dot(out,b.way);
            const float away=simd_length(out);if(away<b.radius&&away>.3f*b.radius)v+=out/away*((b.radius-away)*b.press);
        }
        F3 n=simd_normalize(simd_act(rotation,facing));
        dst[3*i]=simd_make_float4(v,1);dst[3*i+1]=simd_make_float4(n,0);dst[3*i+2]=simd_make_float4(simd_act(rotation,weave),grain[i].w);
    }
    };
    constexpr int pieces=8;auto *work=&skinRange;F3 least[pieces],most[pieces],*lows=least,*highs=most;
    dispatch_apply(pieces,dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE,0),^(size_t k){
        const int from=int(count*k/pieces),to=int(count*(k+1)/pieces);(*work)(from,to);
        F3 low=dst[3*from].xyz,high=low;for(int i=from;i<to;i++){low=simd_min(low,dst[3*i].xyz);high=simd_max(high,dst[3*i].xyz);}
        lows[k]=low;highs[k]=high;
    });
    for(int k=1;k<pieces;k++){least[0]=simd_min(least[0],least[k]);most[0]=simd_max(most[0],most[k]);}
    auto input=[&](NSString *kind,int offset,int parts=3){
        return skinLane(out,kind,offset,parts,count);
    };
    auto sources=[NSMutableArray arrayWithObjects:input(SCNGeometrySourceSemanticVertex,0),input(SCNGeometrySourceSemanticNormal,16),input(SCNGeometrySourceSemanticTangent,32,4),own?ownBody[style].uv:texcoords,nil];
    auto shown=[NSMutableArray arrayWithObject:own?ownBody[style].element:element];
    const bool working=lead&&lead->close;
    if(auto eyes=own?ownBody[style].painted:paintedEyes;eyes&&!working)[shown addObject:eyes];
    if(lead){
        // Bruises build up in the open, not only in the reaction window.
        float hurt=material==fabric||material==ownDress||material==ownBody[style].material?std::clamp(float((wounds>=0?wounds:careerInjury())/80),0.f,1.f):0;
        if(target!=actor&&lead->guest)hurt=0;
        float step=std::round(hurt*24)/24;
        if(step!=lead->bruise||lead->count!=count){
            lead->bruise=step;lead->count=count;lead->marks=nil;
            if(step>0){
                NSMutableData *paint=[NSMutableData dataWithLength:count*12];auto c=(float*)paint.mutableBytes;
                for(int i=0;i<count;i++,c+=3){const float *q=mesh0+13*size_t(i);F3 k=q[1]>1.5f&&q[1]<1.7f&&q[2]>map.front?Head::tint(F3{q[0],q[1],q[2]},map,step):F3{1,1,1};for(int j=0;j<3;j++)c[j]=k[j];}
                lead->marks=[SCNGeometrySource geometrySourceWithData:paint semantic:SCNGeometrySourceSemanticColor vectorCount:count floatComponents:YES componentsPerVector:3 bytesPerComponent:4 dataOffset:0 dataStride:12];
            }
        }
        if(lead->marks)[sources addObject:lead->marks];
        auto &p=lead->parts;
        auto &a=Head::anatomies[kind];p.floor=true;
        p.seep(kind,a,lead->face.clock,simd_act(simd_conjugate(rig[17].simdOrientation),simd_normalize(simd_mul(simd_transpose(target.simdWorldTransform),simd_float4{0,-1,0,0}).xyz)),lead->guest?0:Head::bleeding(step));
        if(working){
            if(!p.root)p.raise(target);
            p.dress(kind,a,material,step,map);
            const float k=(1-size)*.6f;auto turn=rig[17].simdOrientation;
            p.root.simdOrientation=turn;p.root.simdScale=F3{1,1,1}*(size+k);p.root.simdPosition=rig[17].simdPosition-simd_act(turn,restPos[17]*k);
            p.act(lead->face,a,map.front,step,float(onAir()));
        }
        p.root.hidden=!working;
    }
    auto geo=[SCNGeometry geometryWithSources:sources elements:shown];
    // Left to itself SceneKit goes through every vertex again, on one core, to find out how big the figure is.
    SCNVector3 low=SCNVector3FromFloat3(least[0]),high=SCNVector3FromFloat3(most[0]);
    static const bool measure=getenv("BOX_CHECK");
    if(measure){SCNVector3 a,b;[geo getBoundingBoxMin:&a max:&b];static double off=0;static int seen=0;
        off=std::max({off,std::abs(a.x-low.x),std::abs(a.y-low.y),std::abs(a.z-low.z),std::abs(b.x-high.x),std::abs(b.y-high.y),std::abs(b.z-high.z)});if(++seen%500==0)printf("box check: %d figures, worst difference %g m\n",seen,off);}
    [geo setBoundingBoxMin:&low max:&high];
    geo.firstMaterial=material;target.geometry=geo;noteJoints(target,size);
}
static F3 point(V p){return F3{float(p.x),float(p.y),float(p.z)};}
static SCNMaterial *scanMaterial(NSData *diffuse,NSData *normal,NSData *packed){
    auto cloth=[SCNMaterial material];
    cloth.diffuse.contents=[[NSImage alloc]initWithData:diffuse];
    cloth.normal.contents=[[NSImage alloc]initWithData:normal];
    cloth.normal.intensity=.72;
    auto channels=[[NSImage alloc]initWithData:packed];
    cloth.lightingModelName=SCNLightingModelPhysicallyBased;
    cloth.roughness.contents=channels;cloth.roughness.textureComponents=SCNColorMaskGreen;
    cloth.metalness.contents=channels;cloth.metalness.textureComponents=SCNColorMaskBlue;
    cloth.diffuse.mipFilter=SCNFilterModeLinear;cloth.diffuse.maxAnisotropy=8;
    cloth.doubleSided=YES;
    return cloth;
}
// Load another Grab3D scan with the same 24-joint rig. Each vertex is moved by its
// skin-weighted joint offsets so the scan binds to the shared skeleton exactly.
static void loadPerformer(int style,NSString *name,FaceMap map){
    NSData *file=[NSData dataWithContentsOfURL:[NSBundle.mainBundle URLForResource:name withExtension:@"glb"]];
    if(file.length<28)return;   // Missing asset: the performer falls back to the shared scan.
    auto bytes=(const uint8_t*)file.bytes;
    unsigned length=0;memcpy(&length,bytes+12,4);
    NSDictionary *g=[NSJSONSerialization JSONObjectWithData:[file subdataWithRange:NSMakeRange(20,length)] options:0 error:nullptr];
    if([g[@"bufferViews"] count]<6||[g[@"skins"][0][@"joints"] count]!=24)return;
    auto chunk=[&](int i){
        NSDictionary *v=g[@"bufferViews"][i];
        return [file subdataWithRange:NSMakeRange(28+length+[v[@"byteOffset"] unsignedIntValue],[v[@"byteLength"] unsignedIntValue])];
    };
    if([g[@"bufferViews"][3][@"byteStride"] intValue]!=52)return;
    NSMutableData *data=[chunk(3) mutableCopy];
    NSData *matrices=chunk(5);
    F3 offset[24];
    for(int i=0;i<24;i++){
        Mat m;memcpy(&m,(const char*)matrices.bytes+64*i,64);
        offset[i]=restPos[i]-simd_inverse(m).columns[3].xyz;
    }
    int count=int(data.length/52);
    auto v=(float*)data.mutableBytes;
    for(int i=0;i<count;i++,v+=13){
        auto ids=(const unsigned char*)(v+8);
        F3 shift={};
        for(int j=0;j<4;j++)if(ids[j]<24)shift+=v[9+j]*offset[ids[j]];
        v[0]+=shift.x;v[1]+=shift.y;v[2]+=shift.z;
    }
    NSData *faces=chunk(4);
    Body &b=ownBody[style];
    b.element=[SCNGeometryElement geometryElementWithData:faces primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:faces.length/12 bytesPerIndex:4];
    b.uv=[SCNGeometrySource geometrySourceWithData:data semantic:SCNGeometrySourceSemanticTexcoord vectorCount:count floatComponents:YES componentsPerVector:2 bytesPerComponent:4 dataOffset:24 dataStride:52];
    b.material=scanMaterial(chunk(1),chunk(0),chunk(2));
    b.map=map;b.data=data;b.faces=faces;b.diffuse=chunk(1);
}
static void loadRunner(){
    NSURL *url=[NSBundle.mainBundle URLForResource:@"Runner" withExtension:@"glb"];
    NSData *file=[NSData dataWithContentsOfURL:url];
    if(!file)abort();
    auto bytes=(const uint8_t*)file.bytes;
    unsigned length=0;memcpy(&length,bytes+12,4);
    NSDictionary *g=[NSJSONSerialization JSONObjectWithData:[file subdataWithRange:NSMakeRange(20,length)] options:0 error:nullptr];
    auto chunk=[&](int i){
        NSDictionary *v=g[@"bufferViews"][i];
        return [file subdataWithRange:NSMakeRange(28+length+[v[@"byteOffset"] unsignedIntValue],[v[@"byteLength"] unsignedIntValue])];
    };
    NSData *data=chunk(3);
    int count=int(data.length/52);
    auto src=[&](NSString *kind,int offset,int n,int size=4){
        return [SCNGeometrySource geometrySourceWithData:data semantic:kind vectorCount:count floatComponents:size==4 componentsPerVector:n bytesPerComponent:size dataOffset:offset dataStride:52];
    };
    NSData *faces=chunk(4);
    auto el=[SCNGeometryElement geometryElementWithData:faces primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:faces.length/12 bytesPerIndex:4];
    auto geo=[SCNGeometry geometryWithSources:@[src(SCNGeometrySourceSemanticVertex,0,3),src(SCNGeometrySourceSemanticNormal,12,3),src(SCNGeometrySourceSemanticTexcoord,24,2)] elements:@[el]];
    auto mesh=node(root,geo,{},white);
    geo.firstMaterial.diffuse.contents=[[NSImage alloc]initWithData:chunk(1)];
    geo.firstMaterial.normal.contents=[[NSImage alloc]initWithData:chunk(0)];
    geo.firstMaterial.normal.intensity=.72;
    auto channels=[[NSImage alloc]initWithData:chunk(2)];
    auto cloth=geo.firstMaterial;
    cloth.lightingModelName=SCNLightingModelPhysicallyBased;
    cloth.roughness.contents=channels;cloth.roughness.textureComponents=SCNColorMaskGreen;
    cloth.metalness.contents=channels;cloth.metalness.textureComponents=SCNColorMaskBlue;
    cloth.diffuse.mipFilter=SCNFilterModeLinear;cloth.diffuse.maxAnisotropy=8;
    runnerDiffuse=chunk(1);runnerFaces=faces;
    actor=mesh;sourceData=data;element=el;fabric=geo.firstMaterial;texcoords=src(SCNGeometrySourceSemanticTexcoord,24,2);
    NSData *matrices=chunk(5);
    for(int i=0;i<24;i++){
        Mat m;memcpy(&m,(const char*)matrices.bytes+64*i,64);
        restPos[i]=simd_inverse(m).columns[3].xyz;
        rig[i]=[SCNNode node];
    }
    // Kit Fox: Grab3D Hiker scan (CC0), see Assets/NOTICE.md.
    loadPerformer(1,@"Kit",FaceMap{1.616f,-.007f});
    // Sam Vale: Grab3D Boxer scan. Vic Reed: Grab3D Fisherman scan. Both CC0.
    loadPerformer(2,@"Sam",FaceMap{1.638f,-.012f});
    loadPerformer(3,@"Vic",FaceMap{1.642f,-.032f});
    for(int style=0;style<4;style++)carve(style);
}
static bool releaseBlend=true;
// A figure held in a pose (pushing, riding, sitting) rather than tumbling. Its limbs keep the scan's own
// bone lengths, and soles rest on whatever `under` describes: depth of a point below the footing.
// weight: how firmly, for somebody on the way out of it.
struct Held {bool on=false,pavement=false;float weight=1;F3 up={0,1,0};std::function<double(F3)> under;};
static Held held;
// Lowest points of each scan's shoe and trouser hem in bind space, with their share of shin, foot and toe bone.
struct Tip {F3 p;float shin,foot,toe;};
static const std::vector<Tip>& shoeOf(int style,int side){
    static std::vector<Tip> shoes[5][2];auto &shoe=shoes[style+1][side];
    if(!shoe.empty())return shoe;
    int a=side?7:3;NSData *mesh=style<0?sourceData:ownBody[style].data;
    std::vector<Tip> all[3];auto v=(const float*)mesh.bytes;
    for(size_t i=0;i<mesh.length/52;i++,v+=13){
        auto ids=(const unsigned char*)(v+8);float w[3]={};
        for(int j=0;j<4;j++)for(int k=0;k<3;k++)if(ids[j]==a-1+k)w[k]+=v[9+j];
        float sum=w[0]+w[1]+w[2];if(sum<.6f||v[1]>.12f)continue;
        all[std::max_element(w,w+3)-w].push_back({F3{v[0],v[1],v[2]},w[0]/sum,w[1]/sum,w[2]/sum});
    }
    for(auto &part:all)for(int i=0;i<12&&!part.empty();i++)for(float down:{.25f,1.f,3.f}){
        float t=float(i*M_PI/6);F3 d={std::cos(t),-down,std::sin(t)};
        shoe.push_back(*std::max_element(part.begin(),part.end(),[&](const Tip &p,const Tip &q){return simd_dot(p.p,d)<simd_dot(q.p,d);}));
    }
    if(shoe.empty())shoe.push_back({restPos[a],0,1,0});
    return shoe;
}
// Middle joint of a two-bone limb, bending toward `pole`. Pulls the far end in if it is out of reach.
static F3 hinge(F3 root,F3 &end,float upper,float lower,F3 pole){
    F3 d=end-root;float reach=std::max(1e-4f,simd_length(d)),limit=(upper+lower)*.9995f;F3 axis=d/reach;
    if(reach>limit){reach=limit;end=root+axis*reach;}
    float along=(upper*upper-lower*lower+reach*reach)/(2*reach);
    F3 out=pole-axis*simd_dot(pole,axis);float n=simd_length(out);
    return root+axis*along+(n>1e-5f?out/n:F3{0,0,0})*std::sqrt(std::max(0.f,upper*upper-along*along));
}
// The same for a slack limb, whose hand or foot may end up right beside the shoulder or hip. Aiming at a point that
// close throws the whole limb round in one tick, so a folded limb is laid out bone by bone from the physics' own two
// directions, and no joint folds further than flesh allows. `pole` still says which way a straight limb gives.
// loose: the way a limb folded flat opens, where the two directions alone would let it hop from side to side.
static F3 slung(F3 root,F3 joint,F3 &end,float upper,float lower,F3 pole,F3 loose={}){
    F3 u=joint-root,f=end-joint;
    if(simd_length_squared(u)<1e-8f||simd_length_squared(f)<1e-8f)return hinge(root,end,upper,lower,joint-(root+end)*.5f+pole);
    u=simd_normalize(u);f=simd_normalize(f);
    constexpr float tight=-.77f;                     // cosine of 140 degrees between the two bones
    if(float c=simd_dot(u,f);c<tight){
        F3 aside=f-u*c+(loose-u*simd_dot(loose,u))*(.5f*std::min(1.f,(tight-c)/.15f));if(simd_length(aside)<1e-4f)aside=pole-u*simd_dot(pole,u);
        if(simd_length(aside)>1e-6f)f=u*tight+simd_normalize(aside)*std::sqrt(1-tight*tight);
    }
    const float open=std::clamp((simd_distance(root,end)/(upper+lower)-.42f)/.34f,0.f,1.f),aimed=open*open*(3-2*open);
    const F3 bent=root+u*upper;
    end=simd_mix(bent+f*lower,end,aimed);
    return hinge(root,end,upper,lower,bent-(root+end)*.5f+pole*aimed);
}
// Hips, two lumbar joints and the rib cage. The physics only knows a hip and a neck, so the bend between them
// is read off the limbs: the pelvis follows the knees, the ribs follow the elbows, and the back curls as the
// knees come up. Hip and neck stay on their line. A pure function of the pose, so replays need nothing extra.
struct Trunk {bool on=false;simd_quatf q[4],yaw;F3 p[4];};
// How far the kicking foot is behind the hips while pushing, -1 to 1, fading out with the push itself and on the rack.
static float effort(const Game &g){
    return float(g.footing)*(1-float(g.hang()))*(1-float(g.ride))*std::clamp(float(g.body[10].z-g.body[0].z)/(.45f*float(g.stature)),-1.f,1.f);
}
// posed: 1 behind the cart, 0 once the body is its own. limp: 1 for a tumbling body, 0 for someone in control.
static Trunk flex(const Game &g,F3 hip,simd_quatf lean,const F3 *rest,float posed,float limp){
    Trunk t;if(extra.firm)return t;
    F3 right=simd_act(lean,F3{-1,0,0}),up=simd_act(lean,F3{0,1,0}),front=simd_act(lean,F3{0,0,1});
    F3 knees=point(g.body[9]-g.body[7]),elbows=point(g.body[5]-g.body[3]);
    float size=float(g.stature);
    auto part=[&](F3 line,F3 way){return simd_dot(line,way)/(simd_length(line)+.25f*size);};
    auto gain=[&](float calm,float slack,float push){float k=calm+(slack-calm)*limp;return k+(push-k)*posed;};
    float pelvisYaw=gain(.26f,.72f,.50f)*part(knees,front),pelvisRoll=gain(.12f,.34f,.24f)*part(knees,up);
    const float free=(1-extra.seated)*(1-posed*float(g.ride));pelvisYaw*=free;pelvisRoll*=free;
    // Both hands are on the bar while pushing, so the ribs only counter the hips.
    float chestYaw=gain(.26f,.70f,0)*part(elbows,front)-.75f*posed*pelvisYaw,chestRoll=gain(.10f,.42f,0)*part(elbows,up)-1.1f*posed*pelvisRoll;
    float raised=0;for(int k:{7,9}){F3 d=point(g.body[k])-hip;raised+=.5f*simd_dot(d,front)/(simd_length(d)+.05f);}
    float curl=gain(0,std::clamp(raised*1.5f,-.50f,1.f),.34f*std::clamp(float(g.lean),0.f,1.f)*(1-float(g.ride)));
    auto bent=[&](float yaw,float pitch,float roll){return simd_mul(simd_mul(simd_mul(simd_quaternion(yaw,up),simd_quaternion(-pitch,right)),simd_quaternion(roll,-front)),lean);};
    auto low=bent(pelvisYaw,-curl*.5f,pelvisRoll),high=bent(chestYaw,curl*.5f,chestRoll);
    constexpr float share[]={0,.28f,.66f,1};constexpr int joint[]={0,9,10,11};
    F3 p=hip;
    for(int k=0;k<4;k++){
        if(k)p+=simd_act(t.q[k-1],rest[joint[k]]-rest[joint[k-1]]);
        t.q[k]=simd_slerp(low,high,share[k]);t.p[k]=p;
    }
    // Turn the finished curve so the neck comes out on its old line.
    F3 neck=p+simd_act(t.q[3],rest[16]-rest[11])-hip,line=simd_act(lean,rest[16]-rest[0]);
    if(posed>0){
        // Pushing works the whole back: it drives down and forward as the kicking leg goes behind, comes up as the
        // foot swings through, and sways over whichever foot has the weight.
        float work=posed*float(g.footing)*(1-float(g.hang()))*(1-float(g.ride));
        float weight=g.feet[1].planted?1.f:std::cos(float(2*M_PI*g.feet[1].swing));
        line=simd_act(simd_mul(simd_quaternion(-.10f*posed*effort(g),F3{1,0,0}),simd_quaternion(-.065f*work*weight,F3{0,0,1})),line);
    }
    auto fix=simd_quaternion(simd_normalize(neck),simd_normalize(line));
    for(int k=0;k<4;k++){t.q[k]=simd_mul(fix,t.q[k]);t.p[k]=hip+simd_act(fix,t.p[k]-hip);}
    t.yaw=simd_quaternion(pelvisYaw,F3{0,1,0});t.on=true;return t;
}
// How a posed figure (held, seated, hands on a wheel) differs from the same joints drawn loose. Easing that difference
// out lets the loose body start from exactly what was on screen, however fast it is already turning.
struct Stance {
    simd_quatf q[24];F3 bone[24];
    static constexpr int parent[]={-1,0,1,2,3,0,5,6,7,0,9,10,11,12,13,14,11,16,17,18,11,20,21,22};
    static F3 joint(int i,float size){return rig[i].simdPosition+simd_act(rig[i].simdOrientation,restPos[i]*size);}
    static F3 limb(int i,float size){return simd_act(simd_conjugate(rig[parent[i]].simdOrientation),joint(i,size)-joint(parent[i],size));}
    // posed and loose each pose the rig without drawing it.
    template<class A,class B> static Stance between(float size,A posed,B loose){
        Stance s;extra.still=true;posed();
        for(int i=0;i<24;i++){s.q[i]=rig[i].simdOrientation;s.bone[i]=i?limb(i,size):F3{};}
        loose();extra.still=false;
        for(int i=0;i<24;i++)s.q[i]=simd_mul(simd_conjugate(rig[i].simdOrientation),s.q[i]);
        return s;
    }
    // Softens whatever the pose asks of a joint too suddenly. The hip stays put, bones keep their length.
    static void carry(Momentum &m,double clock,simd_quatf space,float size,bool loose,float armStep,bool leaving,bool skirt){
        simd_quatf q[24],turn[24];F3 bone[24],at[24];
        for(int i=0;i<24;i++)q[i]=simd_normalize(simd_mul(i?simd_conjugate(rig[parent[i]].simdOrientation):space,rig[i].simdOrientation));
        m.step(clock,q,loose,armStep,leaving,skirt);if(!m.busy)return;
        for(int i=1;i<24;i++)bone[i]=limb(i,size);
        at[0]=joint(0,size);turn[0]=simd_mul(simd_conjugate(space),q[0]);
        for(int i=1;i<24;i++){turn[i]=simd_mul(turn[parent[i]],q[i]);at[i]=at[parent[i]]+simd_act(turn[parent[i]],bone[i]);}
        for(int i=0;i<24;i++){rig[i].simdOrientation=turn[i];rig[i].simdPosition=at[i]-simd_act(turn[i],restPos[i]*size);}
    }
    // What an arm or a leg that lags behind its pose runs into on the way. Only for nudged(): on its own it can turn a
    // whole limb by 70 degrees in one tick.
    // under: depth of a point below the ground. A limb still swinging back is held up by it instead of passing through.
    static void settle(const Momentum &m,float size,float slack,const std::function<float(F3)> &under){
        if(!m.busy)return;
        simd_quatf turn[24];F3 bone[24],at[24];
        for(int i=0;i<24;i++){turn[i]=rig[i].simdOrientation;at[i]=joint(i,size);bone[i]=i?limb(i,size):F3{};}
        // An arm that lags behind its pose cuts corners: keep it off the top of the shoulder too, as firmly as the pose does.
        if(slack>0)for(int s=0;s<2;s++){
            const int a=13+8*s;const F3 d=simd_normalize(at[a+1]-at[a]),to=overhead(turn[11],s,d,slack);
            if(simd_dot(d,to)>.999999f)continue;
            const auto q=simd_quaternion(d,to);
            for(int i=a;i<a+3;i++){turn[i]=simd_mul(q,turn[i]);at[i]=at[a]+simd_act(q,at[i]-at[a]);}
        }
        if(under)for(int a:{1,5,13,21}){
            const bool leg=a<13;float astray=0;
            for(int i=0;i<24;i++)if(i==a||i==a+1||i==a+2||(!leg&&i==a-1)||i==0||(!leg&&i>=9&&i<=11))astray+=Momentum::angle(m.off[i]);
            float held=std::clamp(astray/.35f,0.f,1.f);held*=held*(3-2*held);if(held<=0)continue;
            const float upper=simd_distance(at[a],at[a+1]),lower=simd_distance(at[a+1],at[a+2]);
            // Never by more than a hand's breadth or two: a sudden shove off the ground is a jump of its own, and what
            // is still under for those few ticks is pressed flat like the rest of the skin.
            constexpr float cap=.2f;
            auto lift=[&](F3 p,float thick){float s=std::max(0.f,under(p)+thick*size);return F3{0,held*s/(1+s/cap),0};};
            // The bend keeps to the side it was on, however straight the limb is.
            F3 mid=at[a+1]+lift(at[a+1],leg?.065f:.045f),end=at[a+2]+lift(at[a+2],leg?.07f:.035f),side=at[a+1]-(at[a]+at[a+2])*.5f;
            mid=hinge(at[a],end,upper,lower,mid-(at[a]+end)*.5f+side);
            auto aim=[](F3 from,F3 to){return simd_quaternion(simd_normalize(from),simd_normalize(to));};
            turn[a]=simd_mul(aim(at[a+1]-at[a],mid-at[a]),turn[a]);turn[a+1]=simd_mul(aim(at[a+2]-at[a+1],end-mid),turn[a+1]);
            at[a+1]=mid;at[a+2]=end;
            // Then the fingers or the toes, about the wrist or the ankle.
            const F3 d=leg?simd_act(turn[a+2],bone[a+3]):simd_act(turn[a+2],simd_normalize(restPos[a+2]-restPos[a+1]))*(.17f*size);const float len=simd_length(d);
            // Straight down says nothing about which way to tip, so such a hand is left where it stands.
            float sure=std::clamp(std::hypot(d.x,d.z)/(.6f*len),0.f,1.f);sure*=sure*(3-2*sure);
            F3 tip=end+d;tip.y=std::max(tip.y,std::min(end.y,tip.y+sure*lift(tip,.025f).y));const F3 way=simd_normalize(tip-end);
            turn[a+2]=simd_mul(aim(d,way),turn[a+2]);if(leg){at[a+3]=end+way*len;turn[a+3]=simd_mul(aim(d,way),turn[a+3]);}
        }
        for(int i=0;i<24;i++){rig[i].simdOrientation=turn[i];rig[i].simdPosition=at[i]-simd_act(turn[i],restPos[i]*size);}
    }
    // Where an upper arm may point. Seen from straight overhead, `u` is how far it leans outward and `v` how far forward:
    // the arm keeps to the outer side of a parabola, so one swinging from behind the back to the front goes round by the
    // side. Straight over the top its skin would turn inside out in a single tick.
    // aside: without it the arm only stops short of the top, for people getting up, whose arms are half posed.
    static F3 overhead(simd_quatf chest,int side,F3 d,float weight,bool aside=true){
        const int b=13+8*side;const F3 top=-simd_normalize(restPos[b+1]-restPos[b]);F3 out=F3{restPos[b].x<0?-1.f:1.f,0,0};
        out=simd_normalize(out-top*simd_dot(out,top));const F3 front=simd_cross(top,out);
        const F3 q=simd_act(simd_conjugate(chest),d);const float gap=std::acos(std::clamp(simd_dot(q,top),-1.f,1.f));
        if(gap>2.3f||weight<=0)return d;
        const float x=simd_dot(q,out),z=simd_dot(q,front),n=std::hypot(x,z);
        float u=n>1e-5f?gap*x/n:0,v=n>1e-5f?gap*z/n:0;const float need=.60f-1.4f*v*v-u;
        float fade=std::clamp((2.3f-gap)/.7f,0.f,1.f);fade*=fade*(3-2*fade);
        const float near=aside?.5f:.6f,from=aside?.9f:1.05f;
        if(aside&&need>0)u+=need*fade*weight;else if(gap>=from)return d;
        // One brought only part of the way round still stops short of the top itself.
        const float at=std::hypot(u,v);if(at<1e-5f)return d;
        const float far=at<from?at+(near+at*(from-near)/from-at)*weight:at;u*=far/at;v*=far/at;
        return simd_act(chest,top*std::cos(far)+(out*(u/far)+front*(v/far))*std::sin(far));
    }
    // An elbow folds until flesh meets flesh, about 145 degrees. Folded flat it could open again on any side, and would.
    // Returns what the forearm has to be turned by.
    static simd_quatf unfolded(F3 shoulder,F3 elbow,F3 wrist){
        const F3 back=simd_normalize(shoulder-elbow),d=simd_normalize(wrist-elbow);
        constexpr float near=.60f,from=.80f;const float gap=std::acos(std::clamp(simd_dot(back,d),-1.f,1.f));
        const F3 axis=simd_cross(back,d);const float n=simd_length(axis);
        if(gap>=from||n<1e-5f)return simd_quaternion(0.f,F3{0,1,0});
        return simd_quaternion(near+gap*(from-near)/from-gap,axis/n);
    }
    // The drawn arms, after anything that turns them joint by joint.
    static void unfold(float size){
        for(int b:{13,21}){
            const F3 pivot=joint(b+1,size);const auto q=unfolded(joint(b,size),pivot,joint(b+2,size));
            if(simd_length_squared(q.vector.xyz)>1e-12f)for(int j=b+1;j<b+3;j++){rig[j].simdPosition=pivot+simd_act(q,rig[j].simdPosition-pivot);rig[j].simdOrientation=simd_mul(q,rig[j].simdOrientation);}
            // A wrist stops short of a right angle.
            const auto bent=Momentum::shortest(simd_mul(rig[b+2].simdOrientation,simd_conjugate(rig[b+1].simdOrientation)));const float a=Momentum::angle(bent);
            constexpr float free=.95f,give=.45f;if(a<=free)continue;
            const F3 wrist=joint(b+2,size);const auto kept=simd_mul(Momentum::by(Momentum::turnOf(bent)*((free+give*(1-std::exp(-(a-free)/give)))/a)),rig[b+1].simdOrientation);
            rig[b+2].simdOrientation=kept;rig[b+2].simdPosition=wrist-simd_act(kept,restPos[b+2]*size);
        }
    }
    // An upper arm wrung half round in its socket has its shoulder's skin change sides in one tick. Past `free` the turn
    // about its own length is let out again into the elbow, where the limb is thin; bones and hand stay where they are.
    static void unwind(float size){
        constexpr float free=1.9f;
        for(int b:{13,21}){
            const auto rel=Momentum::shortest(simd_mul(simd_conjugate(rig[parent[b]].simdOrientation),rig[b].simdOrientation));
            const F3 u=simd_normalize(restPos[b+1]-restPos[b]);
            const float t=std::remainder(2*std::atan2(simd_dot(rel.vector.xyz,u),rel.vector.w),float(2*M_PI)),a=std::abs(t);if(a<=free)continue;
            const float kept=free*(float(M_PI)-a)/(float(M_PI)-free);const F3 at=joint(b,size);
            const auto q=simd_mul(rig[b].simdOrientation,simd_quaternion(std::copysign(kept,t)-t,u));
            rig[b].simdOrientation=q;rig[b].simdPosition=at-simd_act(q,restPos[b]*size);
        }
    }
    // Skin of one of Kit's arms: rings of the outermost points down the upper arm, the forearm and the hand.
    struct Rub {F3 p;int bone[4];float share[4];int part;};
    static const std::vector<Rub>& sleeve(int side,float girth){
        static std::vector<Rub> made[2];static float built[2]={-9,-9};auto &out=made[side];
        if(built[side]==girth)return out;
        out.clear();built[side]=girth;const int b=13+8*side;const F3 at[]={restPos[b],restPos[b+1],restPos[b+2]};
        const F3 way[]={simd_normalize(at[1]-at[0]),simd_normalize(at[2]-at[1]),simd_normalize(at[2]-at[1])};
        const float len[]={simd_distance(at[0],at[1]),simd_distance(at[1],at[2]),.19f};
        std::vector<std::pair<float,Rub>> best(3*6*8,{-1.f,{}});auto v=(const float*)ownBody[1].data.bytes;
        for(size_t i=0;i<ownBody[1].data.length/52;i++,v+=13){
            auto ids=(const unsigned char*)(v+8);int most=0;for(int j=1;j<4;j++)if(v[9+j]>v[9+most])most=j;
            const int part=ids[most]-b;if(part<0||part>2)continue;
            Rub q;q.p=girth?build(v,girth):F3{v[0],v[1],v[2]};q.part=part;for(int j=0;j<4;j++){q.bone[j]=ids[j];q.share[j]=v[9+j];}
            F3 d=q.p-at[part];const float along=simd_dot(d,way[part]);d-=way[part]*along;
            const int ring=std::clamp(int(along/len[part]*6),0,5),turn=int((std::atan2(d.x,d.z)/M_PI+1)*4)&7;
            if(auto &to=best[(part*6+ring)*8+turn];simd_length(d)>to.first)to={simd_length(d),q};
        }
        for(auto &q:best)if(q.first>0)out.push_back(q.second);
        return out;
    }
    // The last word on a rucksack: whatever skin of the arms is still inside it, the shoulder, elbow and wrist give until
    // it lies beside the pack. Bones keep their length, and an arm that is clear is not touched.
    static void unload(float size,float girth,float weight,int passes){
        const F3 at=rig[11].simdPosition;const auto chest=rig[11].simdOrientation,back=simd_conjugate(chest);
        auto soft=[](float x){x=std::clamp(x/.022f,0.f,1.f);return x*x*(3-2*x);};
        for(int s=0;s<2;s++){
            const int b=13+8*s;const float outward=restPos[b].x<0?-1:1,edge=(outward<0?-sackLow.x:sackHigh.x)+.004f;
            const F3 aside=simd_act(chest,F3{outward,0,0});auto &skin=sleeve(s,girth);
            for(int pass=0;pass<passes;pass++)for(int k=0;k<3;k++){
                const F3 pivot=joint(b+k,size);F3 sum={};float total=0;
                for(auto &q:skin){
                    if(k==0?q.part!=0:k==1?q.part<1:q.part!=2)continue;
                    F3 p={};for(int j=0;j<4;j++)if(q.share[j]>0)p+=q.share[j]*(rig[q.bone[j]].simdPosition+simd_act(rig[q.bone[j]].simdOrientation,q.p*size));
                    const F3 in=simd_act(back,p-at)/size;const float deep=edge-in.x*outward;if(deep<=0)continue;
                    const float need=deep*size*soft(sackHigh.z-in.z)*soft(in.z-sackLow.z)*soft(in.y-sackLow.y)*soft(sackHigh.y-in.y);if(need<1e-5f)continue;
                    const F3 arc=simd_cross(p-pivot,aside);const float reach=std::max(simd_length(arc),.07f*size);
                    // The deepest points decide, but not one alone, or the answer would hop as they change places.
                    const F3 swing=arc*(need*(k==1&&q.part==2?.7f:1.f)/(reach*reach));float w=simd_length_squared(swing);w*=w;sum+=swing*w;total+=w;
                }
                if(total<=0)continue;
                F3 swing=sum/total;float a=simd_length(swing);if(a<1e-6f)continue;
                const auto q=simd_quaternion(std::min(a,.5f)*weight,swing/a);
                for(int j=b+k;j<b+3;j++){rig[j].simdPosition=pivot+simd_act(q,rig[j].simdPosition-pivot);rig[j].simdOrientation=simd_mul(q,rig[j].simdOrientation);}
            }
        }
    }
    // Skin of the legs of any scan: rings round the thigh and the shin, and the outermost points of the shoe.
    static const std::vector<Rub>& legging(int style,int side,float girth){
        struct Made {float girth=-9;std::vector<Rub> skin;};static Made made[5][2];auto &m=made[style+1][side];
        if(m.girth==girth)return m.skin;
        m.girth=girth;m.skin.clear();const int b=1+4*side;NSData *mesh=style<0?sourceData:ownBody[style].data;
        const F3 at[]={restPos[b],restPos[b+1]},way[]={simd_normalize(restPos[b+1]-restPos[b]),simd_normalize(restPos[b+2]-restPos[b+1])};
        const float len[]={simd_distance(restPos[b],restPos[b+1]),simd_distance(restPos[b+1],restPos[b+2])};
        std::vector<std::pair<float,Rub>> best(2*6*8+27,{-9.f,{}});auto v=(const float*)mesh.bytes;
        for(size_t i=0;i<mesh.length/52;i++,v+=13){
            auto ids=(const unsigned char*)(v+8);int most=0;for(int j=1;j<4;j++)if(v[9+j]>v[9+most])most=j;
            const int part=ids[most]-b;if(part<0||part>3)continue;
            Rub q;q.p=girth?build(v,girth):F3{v[0],v[1],v[2]};q.part=std::min(part,2);for(int j=0;j<4;j++){q.bone[j]=ids[j];q.share[j]=v[9+j];}
            auto offer=[&](int slot,float far){if(auto &to=best[slot];far>to.first)to={far,q};};
            if(part>1){for(int k=0;k<27;k++)if(k!=13)offer(96+k,simd_dot(q.p,simd_normalize(F3{float(k%3-1),float(k/3%3-1),float(k/9-1)})));continue;}
            F3 d=q.p-at[part];const float along=simd_dot(d,way[part]);d-=way[part]*along;
            offer((part*6+std::clamp(int(along/len[part]*6),0,5))*8+(int((std::atan2(d.x,d.z)/M_PI+1)*4)&7),simd_length(d));
        }
        for(auto &q:best)if(q.first>-8)m.skin.push_back(q.second);
        return m.skin;
    }
    // Legs on their way out past something solid: the ankle and the knee give until the skin is clear of it. Bones keep
    // their length and the shoe the way it points.
    static void sidle(float size,int style,float girth,const std::function<F3(F3)> &berth){
        for(int s=0;s<2;s++){
            const int a=1+4*s;auto &skin=legging(style,s,girth);
            for(int pass=0;pass<4;pass++){
                F3 at[4];for(int k=0;k<4;k++)at[k]=joint(a+k,size);
                const float upper=simd_distance(at[0],at[1]),lower=simd_distance(at[1],at[2]);
                F3 sum[2]={};float total[2]={};
                for(auto &q:skin){
                    F3 p={};for(int j=0;j<4;j++)if(q.share[j]>0)p+=q.share[j]*(rig[q.bone[j]].simdPosition+simd_act(rig[q.bone[j]].simdOrientation,q.p*size));
                    F3 d=berth(p);float n=simd_length(d);if(n<1e-4f)continue;
                    // What moving the knee or the ankle by one does to this point.
                    const int end=q.part>0;if(q.part<2)d/=std::max(.35f,simd_dot(p-at[q.part],simd_normalize(at[q.part+1]-at[q.part]))/(q.part?lower:upper));
                    float w=n*n;w*=w;sum[end]+=d*w;total[end]+=w;
                }
                if(total[0]+total[1]<=0)break;
                const F3 shove=total[0]>0?sum[0]/total[0]:F3{},pull=shove+(total[1]>0?sum[1]/total[1]:F3{});
                F3 end=at[2]+pull,mid=hinge(at[0],end,upper,lower,at[1]+shove-(at[0]+end)*.5f);
                auto aim=[](F3 from,F3 to){return simd_quaternion(simd_normalize(from),simd_normalize(to));};
                simd_quatf turn[4];for(int k=0;k<4;k++)turn[k]=rig[a+k].simdOrientation;
                turn[0]=simd_mul(aim(at[1]-at[0],mid-at[0]),turn[0]);turn[1]=simd_mul(aim(at[2]-at[1],end-mid),turn[1]);
                const F3 moved=end-at[2];at[1]=mid;at[2]=end;at[3]+=moved;
                for(int k=0;k<4;k++){rig[a+k].simdOrientation=turn[k];rig[a+k].simdPosition=at[k]-simd_act(turn[k],restPos[a+k]*size);}
            }
        }
    }
    // A forearm on its way back must not pass through the ribs with only the hand showing. The arm swings at the shoulder until
    // the forearm lies on the outside of an oval chest. For nudged(), which also evens out the change of side in the middle.
    static void unbury(float size,float weight){
        if(weight<=0)return;
        const auto chest=rig[11].simdOrientation,back=simd_conjugate(chest);const F3 at=joint(11,size),middle={0,0,-.005f};
        constexpr float wide=.180f,thick=.135f;auto soft=[](float x){x=std::clamp(x/.05f,0.f,1.f);return x*x*(3-2*x);};
        for(int b:{13,21})for(int pass=0;pass<2;pass++)for(float u:{.45f,1.f}){
            const F3 pivot=joint(b,size),p=simd_mix(joint(b+1,size),joint(b+2,size),u);
            const F3 q=simd_act(back,p-at)/size+restPos[11]-middle;const float r=std::hypot(q.x/wide,q.z/thick);
            const float need=(1-r)*thick*soft(q.y-1.f)*soft(1.44f-q.y);if(r>=1||need<1e-4f)continue;
            F3 out={q.x/(wide*wide),0,q.z/(thick*thick)};const float n=simd_length(out);if(n<1e-4f)continue;
            const F3 arc=simd_cross(p-pivot,simd_act(chest,out/n));const float reach=simd_length(arc);if(reach<.05f*size)continue;
            const auto turn=simd_quaternion(std::min(need*size/reach,.6f)*weight,arc/reach);
            for(int j=b;j<b+3;j++){rig[j].simdPosition=pivot+simd_act(turn,rig[j].simdPosition-pivot);rig[j].simdOrientation=simd_mul(turn,rig[j].simdOrientation);}
        }
    }
    // Lets `apply` turn the limbs, but each joint may change how far it gives way by only so much a tick.
    struct Limb {int first,joints,from;};
    static constexpr Limb limbs[]={{13,3,0},{21,3,3},{1,4,6},{5,4,10}};
    template<class F> static void nudged(Lead::Nudge &n,double clock,float size,F apply){
        const float h=float(clock-n.clock);const bool fresh=n.clock<0||h<-1e-6f||h>Momentum::longest;n.clock=clock;
        const auto none=simd_quaternion(0.f,F3{0,1,0});if(fresh){n.on=false;for(auto &q:n.by)q=none;}
        auto own=[](int j){return simd_mul(simd_conjugate(rig[parent[j]].simdOrientation),rig[j].simdOrientation);};
        simd_quatf was[14],by[14];for(auto &l:limbs)for(int k=0;k<l.joints;k++)was[l.from+k]=own(l.first+k);
        apply();
        float most=0;
        for(auto &l:limbs)for(int k=0;k<l.joints;k++){
            const int i=l.from+k;by[i]=Momentum::shortest(simd_mul(own(l.first+k),simd_conjugate(was[i])));
            most=std::max(most,Momentum::angle(by[i]));
        }
        if(!n.on&&most<1e-4f)return;
        if(fresh){for(int i=0;i<14;i++)n.by[i]=by[i];n.on=true;return;}
        n.on=false;
        for(int i=0;i<14;i++){
            // An arm kept off a rucksack is pushed out on one picture and let back in on the next. A screen slower than the
            // physics shows that as a whip of the hand, so there it goes two thirds of the way at a time, and no faster than 11.
            const bool slow=h>1.5f/120&&i<6;const float step=(i<6?(slow?11:14):9)*std::max(h,0.f);   // radians a second, arms and legs
            const F3 off=Momentum::turnOf(Momentum::shortest(simd_mul(by[i],simd_conjugate(n.by[i]))));const float a=simd_length(off);
            if(slow||a>step)by[i]=simd_mul(Momentum::by(off*std::min(slow?.65f:1.f,step/std::max(a,1e-6f))),n.by[i]);
            n.by[i]=by[i];n.on|=Momentum::angle(by[i])>1e-4f;
        }
        for(auto &l:limbs){
            F3 at[4],bone[4];for(int k=0;k<l.joints;k++)at[k]=joint(l.first+k,size);
            for(int k=0;k+1<l.joints;k++)bone[k]=simd_act(simd_conjugate(rig[l.first+k].simdOrientation),at[k+1]-at[k]);
            for(int k=0;k<l.joints;k++){
                const int j=l.first+k;if(k)at[k]=at[k-1]+simd_act(rig[j-1].simdOrientation,bone[k-1]);
                const auto q=simd_normalize(simd_mul(rig[parent[j]].simdOrientation,simd_mul(by[l.from+k],was[l.from+k])));
                rig[j].simdOrientation=q;rig[j].simdPosition=at[k]-simd_act(q,restPos[j]*size);
            }
        }
    }
    // The hip stays with the new pose; the rest follows from it joint by joint.
    void ease(float size,float keep)const{
        F3 at[24];simd_quatf turn[24];
        for(int i=0;i<24;i++)turn[i]=simd_mul(rig[i].simdOrientation,simd_slerp(simd_quaternion(0.f,F3{0,1,0}),q[i],keep));
        at[0]=joint(0,size);
        for(int i=1;i<24;i++)at[i]=at[parent[i]]+simd_act(turn[parent[i]],simd_mix(limb(i,size),bone[i],keep));
        for(int i=0;i<24;i++){rig[i].simdOrientation=turn[i];rig[i].simdPosition=at[i]-simd_act(turn[i],restPos[i]*size);}
    }
};
// The outermost points of the trunk, the head and whatever is on the back, each riding on one bone.
struct Prop {F3 p;int bone;float along,give;};   // along: 0 at the hips, 1 at the neck
static const std::vector<Prop>& propsOf(int style,float girth){
    static std::vector<Prop> made[5][2];static float built[5][2]={};
    auto &out=made[style+1][girth!=0];if(!out.empty()&&built[style+1][girth!=0]==girth)return out;
    out.clear();built[style+1][girth!=0]=girth;
    NSData *mesh=style<0?sourceData:ownBody[style].data;auto v=(const float*)mesh.bytes;
    std::vector<Prop> all[4];                        // pelvis, chest, head, rucksack
    for(size_t i=0;i<mesh.length/52;i++,v+=13){
        auto ids=(const unsigned char*)(v+8);int best=0;for(int j=1;j<4;j++)if(v[9+j]>v[9+best])best=j;
        const int b=ids[best];const bool sack=style==1&&inSack(v)&&(b==0||(b>=9&&b<=12)||b==20||(b>=16&&b<=19));
        // The seat hangs on the thigh bones and the shoulders on the upper arms.
        const bool seat=(b==1||b==5)&&v[1]>restPos[b].y-.13f,cap=(b==13||b==21)&&std::abs(v[0]-restPos[b].x)<.07f;
        const int kind=sack?3:b>=16&&b<=19?2:b==0||b==9||seat?0:b==10||b==11||b==12||b==20||cap?1:-1;if(kind<0)continue;
        F3 p=girth?build(v,girth):F3{v[0],v[1],v[2]};
        all[kind].push_back({p,b,std::clamp((p.y-restPos[0].y)/(restPos[16].y-restPos[0].y),0.f,1.f),kind==3?.07f:kind==2?.008f:.02f});
    }
    constexpr int ways=56;int first[4],many=0;for(int j=0;j<4;j++){first[j]=many;if(!all[j].empty())many+=ways;}
    out.resize(many);auto *to=out.data();auto *from=all;const int *start=first;
    dispatch_apply(4*ways,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^(size_t n){
        auto &part=from[n/ways];if(part.empty())return;
        const int k=int(n%ways);float y=1-(k+.5f)/28,a=k*2.39996f,q=std::sqrt(1-y*y);F3 d={q*std::cos(a),y,q*std::sin(a)};
        const Prop *best=part.data();float far=simd_dot(best->p,d);
        for(auto &p:part)if(float u=simd_dot(p.p,d);u>far){far=u;best=&p;}
        to[start[n/ways]+k]=*best;
    });
    return out;
}
// Going through a whole scan for these took 45 ms, in the middle of the first fall. Done while a set is being put up instead.
static void readyToFall(){
    for(int k=-1;k<4;k++)if(k<0||ownBody[k].data)propsOf(k,0);
    if(bulk)propsOf(independent(look)?look:-1,bulk);
}
#include "Sculpt.h"
#include "Lady.h"
#include "Stagehand.h"
// Where a bar runs through a closed hand as drawn, in the figure's space.
static F3 inHand(int side,float radius,float size=1){
    const Palm &h=palmOf(-1,side);auto q=rig[side?23:15].simdOrientation;
    return rig[side?23:15].simdPosition+simd_act(q,restPos[side?23:15]*size)+simd_act(q,h.finger*h.knuckle*size+h.palm*((h.middle+h.half)*size+radius));
}
// The handle of a stick is square to its shaft, so a hand closed round it has to be as well: turned at the wrist, the short
// way, until it is. Otherwise the handle runs slantwise through the palm.
static simd_quatf squared(const Clasp &c,const Palm &h,int side,F3 wrist,simd_quatf hand,float size){
    const F3 middle=h.finger*h.knuckle*size+h.palm*((h.middle+h.half)*size+c.radius),bar=simd_act(simd_conjugate(railHand(h,side)),F3{1,0,0});
    for(int k=0;k<4;k++){
        const F3 shaft=simd_normalize(wrist+simd_act(hand,middle)-c.foot),along=simd_act(hand,bar);
        const float off=std::asin(std::clamp(simd_dot(along,shaft),-1.f,1.f));const F3 about=simd_cross(shaft,along);const float len=simd_length(about);
        if(std::abs(off)<1e-3f||len<1e-3f)break;
        hand=simd_mul(simd_quaternion(off,about/len),hand);
    }
    return simd_normalize(hand);
}
static double gripStretch=0; // worst shoulder-to-grip distance over arm length while pushing
static void animateRunner(const Game &given,SCNNode *target=actor,SCNMaterial *material=fabric,const V *shoe=nullptr,float stress=-1,int cast=-1){
    static bool settling=false;static Game lifted;static const Game *bare=nullptr;   // bare: as physics has it, before the lift
    if(extra.ground&&!settling&&extra.settle>0&&given.phase!=Game::Drive&&given.phase!=Game::Ready){
        // The physics carries the trunk on a hip and a neck of one size for everybody. Lift the drawn trunk until this
        // body's own back, belly, head and rucksack lie on the ground, not in it. A function of the pose alone.
        const bool stranger=extra.dress!=nil,guest=stranger?extra.body>=0:material==fabric||cast>=0;
        const int style=stranger?extra.body:cast>=0?cast:material==fabric?look:1;
        auto &props=propsOf(guest&&independent(style)?style:-1,material==fabric?bulk:0);const float size=given.stature;
        const bool quiet=extra.still;const float ease=extra.settle*(given.released?float(Game::ease((given.fall-.12)/.2)):1);
        lifted=given;settling=true;extra.still=true;
        if(ease>0)for(int pass=0;pass<2;pass++){
            animateRunner(lifted,target,material,shoe,stress,cast);float low=0,high=0;
            for(auto &q:props){
                float sunk=extra.ground(rig[q.bone].simdPosition+simd_act(rig[q.bone].simdOrientation,q.p*size))-q.give*size;
                if(sunk<=0||sunk>.6f)continue;
                float share=sunk/((1-q.along)*(1-q.along)+q.along*q.along);
                low=std::max(low,share*(1-q.along));high=std::max(high,share*q.along);
            }
            // Knees, elbows and wrists carry flesh of their own.
            float up[11]={};constexpr int joint[][2]={{3,14},{5,22},{4,15},{6,23},{7,2},{9,6}};
            for(auto &j:joint){
                float thick=(j[0]>=7?.072f:j[0]==4||j[0]==6?.034f:.052f)*size+.016f*std::max(0.f,material==fabric?bulk:0.f);
                up[j[0]]=std::clamp(extra.ground(Stance::joint(j[1],size))+thick,0.f,.2f)*ease;
            }
            for(int i=3;i<=9;i++)lifted.body[i].y+=up[i];
            low*=ease;high*=ease;lifted.body[0].y+=low;for(int i:{1,2})lifted.body[i].y+=high;
        }
        extra.still=quiet;bare=&given;animateRunner(lifted,target,material,shoe,stress,cast);bare=nullptr;settling=false;return;
    }
    const Game &g=given;
    const F3 up={0,1,0};
    const float size=g.stature;
    F3 rest[24];for(int i=0;i<24;i++)rest[i]=restPos[i]*size;
    auto turn=simd_quaternion(float(M_PI),up);
    auto lean=simd_mul(simd_quaternion(-float(g.lean),F3{1,0,0}),turn);
    // The kicking foot trails toe-down behind the cart; the other one stands on the rack.
    const float peel=float(g.peel());
    bool letting=releaseBlend&&g.phase==Game::Fall&&g.released&&g.fall<.16;
    F3 hip=point(g.body[0]);
    bool loose=g.phase==Game::Fall||(g.phase==Game::Result&&!g.stopped);
    // Letting go takes a moment: cross from the push pose to the ragdoll instead of snapping.
    float go=1;
    if(loose){
        // Spine plus tracked roll give a full orientation, so the chest turns with the limbs.
        F3 spine=simd_normalize(point(g.body[1])-hip),across=point(g.side);
        across-=spine*simd_dot(across,spine);
        across=simd_length_squared(across)>1e-6f?simd_normalize(across):F3{1,0,0};
        auto fallen=simd_mul(simd_quaternion(simd_matrix(across,spine,simd_cross(across,spine))),turn);
        if(g.released)go=releaseBlend?float(Game::ease(g.fall/.16)):1;
        lean=simd_slerp(lean,fallen,go);
    }
    auto trunk=loose?simd_slerp(turn,lean,go):turn;
    auto set=[&](int i,F3 p,simd_quatf q){
        rig[i].simdOrientation=q;
        rig[i].simdPosition=p-simd_act(q,rest[i]);
    };
    auto link=[&](int i,int j,F3 p,F3 target,simd_quatf base){
        F3 direction=target-p;
        auto q=base;
        if(simd_length_squared(direction)>1e-9f)
            q=simd_mul(simd_quaternion(simd_normalize(simd_act(base,rest[j]-rest[i])),simd_normalize(direction)),base);
        set(i,p,q);
        return q;
    };
    for(int i=0;i<24;i++)set(i,hip+simd_act(lean,rest[i]-rest[0]),lean);
    const float limp=extra.limp>=0?extra.limp:loose&&!held.on&&!extra.stride&&!extra.turf&&!extra.flat[0]&&!extra.flat[1]?1:0;
    const float posed=loose?1-go:1;
    const float landed=!extra.ground||!loose?0:extra.settle*(g.released?float(Game::ease((g.fall-.16)/.2)):1);
    // In a slack body the shin and the forearm hang from the thigh and upper arm; measured from the hips, a fully
    // folded limb points the opposite way to its rest pose and its skin spins round in one tick.
    auto hung=[&](simd_quatf body,simd_quatf upper){return limp>0?simd_slerp(body,upper,limp):body;};
    const Trunk spine=flex(g,hip,lean,rest,posed,limp);
    if(spine.on)for(int k=0;k<4;k++){constexpr int joint[]={0,9,10,11};set(joint[k],spine.p[k],spine.q[k]);}
    const auto chest=spine.on?spine.q[3]:lean;
    const auto pelvis=!spine.on?trunk:simd_slerp(simd_mul(spine.yaw,turn),spine.q[0],(loose?go:0)*(1-extra.seated));
    // Anything carried by the rib cage: shoulders, collar bones, the root of the neck.
    auto carried=[&](int i){return spine.on?spine.p[3]+simd_act(chest,rest[i]-rest[11]):hip+simd_act(lean,rest[i]-rest[0]);};
    // The neck takes `q`, the skull on top of it takes `skull`.
    auto crane=[&](F3 pivot,simd_quatf q,simd_quatf skull){
        set(16,pivot,q);F3 atlas=pivot+simd_act(q,rest[17]-rest[16]);
        for(int i=17;i<=19;i++)set(i,atlas+simd_act(skull,rest[i]-rest[17]),skull);
    };
    // Eyes go where the cart is going, and dip with each push.
    auto gaze=turn;
    if(spine.on&&posed>0)gaze=simd_mul(simd_mul(simd_quaternion(-std::clamp(float(g.vel.x)*.13f,-.4f,.4f),up),simd_quaternion(-.09f*effort(g),F3{1,0,0})),turn);
    if(loose){
        // Limit neck flexion even if the head contact point is pushed behind the spine.
        F3 axis=point(g.body[2]-g.body[1]);
        if(simd_length_squared(axis)>1e-8f){
            auto swing=simd_quaternion(simd_act(lean,up),simd_normalize(axis));
            float angle=simd_angle(swing);
            if(angle>.68f)swing=simd_slerp(simd_quaternion(0.f,up),swing,.68f/angle);
            auto skull=simd_slerp(gaze,simd_mul(swing,lean),go);
            if(limp>0&&(cast>=0?cast:look)==1&&independent(1)&&!extra.dress&&(material==fabric||cast>=0)){
                // A full rucksack stands behind the neck and stops the head going back.
                F3 crown=simd_act(simd_conjugate(chest),simd_act(skull,up)),kept=crown;kept.z=std::max(kept.z,-.12f);
                if(crown.z<kept.z){
                    kept.y=std::max(kept.y,.3f);kept=simd_normalize(kept);
                    auto upright=simd_mul(simd_quaternion(simd_act(chest,crown),simd_act(chest,kept)),skull);skull=simd_slerp(skull,upright,limp);
                }
            }
            crane(carried(16),spine.on?simd_slerp(chest,skull,.5f):skull,skull);
        }
    }
    if(!loose)crane(carried(16),spine.on?simd_slerp(chest,gaze,.5f):turn,gaze);
    bool stranger=extra.dress!=nil;
    int style=stranger?(extra.body>=0?extra.body:extra.head):cast>=0?cast:material==fabric?look:1;
    bool performer=stranger?extra.body>=0:material==fabric||cast>=0;
    // How firmly the pose holds: fully while posed, fading out as a released body takes over.
    const float fixedWeight=held.on?held.weight:!loose?1:letting?1-go:0;
    const float whole=loose&&(extra.whole||(g.released&&limp>0))?1:limp;
    for(int s=0;s<2;s++){
        int a=1+4*s,b=13+8*s;
        float sign=s?1:-1;
        F3 thigh=hip+simd_act(pelvis,rest[a]-rest[0]);
        F3 knee=point(g.body[7+2*s]),ankle=point(g.body[8+2*s]);
        if(letting){
            // The ragdoll shortens an overreaching stride in one tick; spread that over the release.
            knee=simd_mix(hip+point(g.letgo[2*s]),knee,go);
            ankle=simd_mix(hip+point(g.letgo[1+2*s]),ankle,go);
        }
        F3 toe=ankle+size*F3{0,-.115f,-.1f};
        if(loose){
            // A tumbling shoe follows the shin, with dorsiflexion limited by the calf.
            F3 shin=ankle-knee;
            if(simd_length_squared(shin)>1e-7f){
                auto swing=simd_quaternion(simd_act(lean,-up),simd_normalize(shin));
                toe=simd_mix(toe,ankle+simd_act(swing,simd_act(lean,size*F3{0,-.115f,.1f})),go);
            }
            // A slack shoe hangs from its own shin. Read off the trunk, it spun round whenever the shin folded up past it.
            if(limp>0){
                auto calf=hung(pelvis,link(a,a+1,thigh,knee,pelvis));calf=hung(pelvis,link(a+1,a+2,knee,ankle,calf));
                toe=simd_mix(toe,ankle+simd_act(calf,size*F3{0,-.115f,.1f}),limp*go);
            }
        }
        if(shoe)toe=simd_mix(toe,ankle+size*point(*shoe),held.on?held.weight:1);
        float sole=(held.on||extra.dress?(s?peel:0.f):s?peel+float(g.heel()):float(g.brace()))*(loose?1-go:1);
        if(sole!=0)toe=ankle+simd_act(simd_quaternion(sole,F3{1,0,0}),toe-ankle);
        if(extra.flat[s]>0){
            F3 front=simd_cross(up,point(g.side));front.y=0;
            // A planted shoe keeps pointing where it was put down while the body turns above it.
            if(extra.toe[s])front=simd_act(simd_quaternion(extra.toe[s],F3{0,1,0}),front);
            toe=simd_mix(toe,ankle+size*(F3{0,-.115f,0}+.1f*front),extra.flat[s]);
        }
        if(extra.stride>0){
            // The gait knows where the ball of the foot goes; the leg keeps its real length under a moving pelvis.
            toe=simd_mix(toe,point(extra.ball[s]),extra.stride);
            F3 end=ankle,mid=hinge(thigh,end,simd_distance(rest[a],rest[a+1]),simd_distance(rest[a+1],rest[a+2]),knee-(thigh+ankle)*.5f);
            knee=simd_mix(knee,mid,extra.stride);toe+=(end-ankle)*extra.stride;ankle=simd_mix(ankle,end,extra.stride);
        }
        if(extra.turf)toe.y=std::max(toe.y,.035f);
        const float upperLeg=simd_distance(rest[a],rest[a+1]),lowerLeg=simd_distance(rest[a+1],rest[a+2]);
        // Slack legs keep the scan's own bone lengths. A straight one still needs to know which way its knee goes.
        auto fit=[&](float by){
            F3 end=ankle,mid=slung(thigh,knee,end,upperLeg,lowerLeg,simd_act(pelvis,F3{0,0,.05f*size}));
            knee=simd_mix(knee,mid,by);toe+=(end-ankle)*by;ankle=simd_mix(ankle,end,by);
        };
        if(whole>0)fit(whole);
        F3 ball=toe;
        const float hold=held.pavement?extra.flat[s]:fixedWeight;
        if(hold>0){
            float upper=simd_distance(rest[a],rest[a+1]),lower=simd_distance(rest[a+1],rest[a+2]);
            auto &shoe=shoeOf(performer&&independent(style)?style:-1,s);
            F3 dir=simd_normalize(toe-ankle)*simd_distance(rest[a+2],rest[a+3]);
            auto stance=trunk;
            if(held.pavement){
                // A sole on the floor ignores how far the trunk leans; only its own heading turns it.
                F3 out=point(g.side);out.y=0;
                out=simd_act(simd_quaternion(extra.toe[s],F3{0,1,0}),simd_length_squared(out)>1e-6f?simd_normalize(out):F3{1,0,0});
                stance=simd_mul(simd_quaternion(simd_matrix(out,F3{0,1,0},simd_cross(out,F3{0,1,0}))),turn);
            }
            auto level=simd_mul(simd_quaternion(simd_normalize(simd_act(stance,rest[a+3]-rest[a+2])),simd_normalize(dir)),stance);
            // The ankle's own axis. Taken from the slope of the foot it changed sides as the kicking toe passed straight down.
            F3 up=held.on?held.up:F3{0,1,0},across=simd_act(level,F3{-1,0,0});across=simd_normalize(across-dir*simd_dot(across,dir));
            auto depth=[&](F3 p){return held.on?held.under?float(held.under(p)):-1.f:float(g.below({p.x,p.y,p.z}));};
            // Roll up onto the ball of the foot by `lift`, then stand the shoe on its footing.
            auto stand=[&](float lift,F3 &heel,F3 &front){
                auto roll=simd_quaternion(-lift,across);
                front=ankle+dir;heel=front-simd_act(roll,dir);
                auto tilted=simd_mul(roll,level);
                // A stance foot may lower onto the pavement. Preserve toe lift
                // during a stride and the original one-way test on vehicles.
                // Measured from the floor itself, and in proportion: tall people have thicker soles.
                float sunk=held.pavement?-std::clamp(.165f*std::max(1.f,size)-(extra.rug?extra.rug(ankle):ankle.y),0.f,.035f):0.f;
                auto shin=simd_mul(simd_quaternion(simd_normalize(simd_act(trunk,rest[a+2]-rest[a+1])),simd_normalize(heel-knee)),trunk);
                for(auto &t:shoe){
                    const float held=t.shin*extra.planted[s]*gripped(t.p.y),calf=t.shin-held,foot=t.foot+held;   // as deform() will skin it
                    sunk=std::max(sunk,-extra.hem*std::min(1.f,t.shin*7)+depth(heel*(calf+foot)+front*t.toe+simd_act(shin,t.p*size-rest[a+2])*calf
                    +simd_act(tilted,t.p*size-rest[a+2])*foot+simd_act(level,t.p*size-rest[a+3])*t.toe));}
                heel+=up*sunk;front+=up*sunk;
            };
            F3 heel,front;stand(0,heel,front);
            float limit=(upper+lower)*.997f;
            if(simd_distance(thigh,heel)>limit){
                // The leg is out of length: the heel comes up instead of the bones stretching.
                // Only as far as the shortfall asks: a leg too short even on tiptoe must not throw the heel up all at once.
                float low=0,high=std::min(.95f,(simd_distance(thigh,heel)-limit)*19/size);
                for(int k=0;k<9;k++){float mid=(low+high)/2;stand(mid,heel,front);(simd_distance(thigh,heel)>limit?low:high)=mid;}
                stand(high,heel,front);
            }
            F3 before=heel,pole=knee-(thigh+ankle)*.5f,mid=hinge(thigh,heel,upper,lower,pole);front+=heel-before;
            // Stepping up behind the cart: the knee swings out past the wire instead of through it.
            // By just as much as it needs, easing in and out at the ends of the gate, so the knee never hops across.
            if(!held.on){
                float level=mid.y-float(g.cart.y),near=std::clamp(std::min((level-.37f)/.08f,(1.06f-level)/.08f),0.f,1.f);
                auto swung=[&](float a){return hinge(thigh,heel,upper,lower,simd_normalize(pole)+F3{sign*a,0,0});};
                auto clear=[&](F3 p){return g.wire({p.x,std::clamp(double(p.y)-g.cart.y,.46,.97)+g.cart.y,p.z})>=.095*size;};
                if(near>0&&!clear(mid)){
                    float low=0,high=1.8f;
                    for(int k=0;k<9;k++){float a=(low+high)/2;(clear(swung(a))?high:low)=a;}
                    mid=swung(high*near);
                }
            }
            knee=simd_mix(knee,mid,hold);ball=simd_mix(toe,front,hold);ankle=simd_mix(ankle,heel,hold);
            auto shoeTurn=simd_slerp(simd_quaternion(simd_normalize(simd_act(level,rest[a+3]-rest[a+2])),simd_normalize(toe-ankle)),simd_quaternion(0.f,up),hold);
            auto calf=hung(pelvis,link(a,a+1,thigh,knee,pelvis));link(a+1,a+2,knee,ankle,calf);link(a+2,a+3,ankle,ball,calf);
            // The foot turns with its own sole. Measured from the thigh, a pointed toe under a raised knee flipped the ankle.
            set(a+2,ankle,simd_slerp(rig[a+2].simdOrientation,
                simd_mul(simd_quaternion(simd_normalize(simd_act(level,rest[a+3]-rest[a+2])),simd_normalize(ball-ankle)),level),hold));
            set(a+3,ball,simd_mul(shoeTurn,level));
        }else{
            if(landed>0){
                // The shoe tips up until its toe is out of the ground, then the whole of it comes to rest on its lowest point.
                const float len=simd_distance(rest[a+2],rest[a+3]);auto &shoe=shoeOf(performer&&independent(style)?style:-1,s);
                F3 way=simd_normalize(toe-ankle);
                float room=std::clamp((-extra.ground(ankle)-.045f*size)/(.23f*size),-.1f,1.f);
                if(-way.y>room){
                    // Straight down says nothing about where to tip it, so such a shoe stands on its toe instead.
                    F3 flat=F3{way.x,0,way.z};float sure=std::clamp(simd_length(flat)/.6f,0.f,1.f);sure*=sure*(3-2*sure);
                    if(sure>0){F3 tipped=simd_normalize(flat)*std::sqrt(1-room*room);tipped.y=-room;way=simd_normalize(simd_mix(way,tipped,landed*sure));}
                }
                toe=ankle+way*len;
                auto calf=hung(pelvis,link(a,a+1,thigh,knee,pelvis));calf=hung(pelvis,link(a+1,a+2,knee,ankle,calf));
                auto foot=simd_mul(simd_quaternion(simd_normalize(simd_act(calf,rest[a+3]-rest[a+2])),way),calf);float sunk=0;
                for(auto &t:shoe)if(t.foot+t.toe>.6f)sunk=std::max(sunk,extra.ground(ankle+simd_act(foot,t.p*size-rest[a+2])));
                sunk=std::min(sunk,.20f)*landed;ankle.y+=sunk;toe.y+=sunk;fit(landed*std::min(1.f,sunk/.01f));
            }
            auto calf=hung(pelvis,link(a,a+1,thigh,knee,pelvis));calf=hung(pelvis,link(a+1,a+2,knee,ankle,calf));
            auto foot=link(a+2,a+3,ankle,toe,calf);set(a+3,toe,foot);
        }
        // Hands close round the padded middle of the push bar. Figures read off Cart.mesh.
        const Palm &palm=palmOf(performer&&independent(style)?style:-1,s);
        Clasp clasp=extra.hold[s];
        if(!clasp.turn&&!clasp.close&&!extra.ground.operator bool()&&!loose){clasp.turn=clasp.close=1;clasp.radius=.0215f;}
        else if(loose&&go<1&&g.released){clasp.turn=1-go;clasp.close=std::max(0.f,1-go*2);clasp.radius=.0215f;}
        const F3 bar=F3{sign*.18f,1.022f,.596f}+railWrist(palm,s,size,.0215f);
        F3 wrist=loose?point(g.body[4+s*2]):point(g.cart)+bar;
        if(clasp.placed)wrist=simd_mix(wrist,clasp.at+simd_act(clasp.frame,railWrist(palm,s,size,clasp.radius)),clasp.turn);
        clasped[s]=clasp;
        F3 elbow=point(g.body[3+s*2]),free=elbow,shoulder=carried(b);
        if(spine.on){
            // The collar bone lifts once the arm goes above it, and reaches forward with it.
            F3 root=carried(b-1),arm=simd_normalize(wrist-shoulder);
            float lift=.42f*std::clamp(simd_dot(arm,simd_act(chest,up))*.8f+.1f,0.f,1.f),forth=.22f*simd_dot(arm,simd_act(chest,F3{0,0,1}));
            auto girdle=simd_mul(simd_mul(simd_quaternion(sign*lift,simd_act(chest,F3{0,0,-1})),simd_quaternion(sign*forth,simd_act(chest,up))),chest);
            set(b-1,root,girdle);shoulder=root+simd_act(girdle,rest[b]-rest[b-1]);
        }
        // The drawn grip sits slightly inside the physics wrist; fade that offset out.
        if(loose)wrist+=(1-go)*(bar-point(pose[4+s*2]));
        if(!loose||go<1){
            // Solve the two arm links using the actual bind lengths and a fixed handle grip.
            float upper=simd_distance(rest[b],rest[b+1]),lower=simd_distance(rest[b+1],rest[b+2]);
            float reach=std::max(.001f,simd_distance(shoulder,wrist));
            F3 axis=(wrist-shoulder)/reach,pole={sign*.54f,-1.f,.32f};
            float along=(upper*upper-lower*lower+reach*reach)/(2*reach);
            float bend=std::sqrt(std::max(.0001f,upper*upper-along*along));
            elbow=shoulder+axis*along+simd_normalize(pole-axis*simd_dot(pole,axis))*bend;
            if(loose)elbow=simd_mix(elbow,free,go);
        }
        if(held.on&&!held.pavement){
            F3 hand=wrist,bent=hinge(shoulder,hand,simd_distance(rest[b],rest[b+1]),simd_distance(rest[b+1],rest[b+2]),elbow-(shoulder+wrist)*.5f);
            elbow=simd_mix(elbow,bent,held.weight);wrist=simd_mix(wrist,hand,held.weight);
        }
        if(held.on&&held.pavement&&clasp.placed){
            // The hand is where the stick is; the elbow gives.
            F3 hand=wrist;elbow=hinge(shoulder,hand,simd_distance(rest[b],rest[b+1]),simd_distance(rest[b+1],rest[b+2]),elbow-(shoulder+wrist)*.5f);wrist=hand;
        }
        // Arms swing past a rucksack, not through it: each stays on its own side of it.
        const bool laden=loose&&performer&&style==1&&independent(1)&&limp>0;
        const float outward=rest[b].x<0?-1:1;
        auto past=[&](F3 p,float thick){
            F3 q=simd_act(simd_conjugate(chest),p-carried(11))/size+restPos[11];
            auto ramp=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);};
            float deep=ramp((sackHigh.z+.10f-q.z)/.10f)*ramp((q.z-sackLow.z+.12f)/.12f)*ramp((q.y-sackLow.y+.12f)/.12f)*ramp((sackHigh.y+.12f-q.y)/.12f);
            float want=sackHigh.x+.008f+thick,x=q.x*outward;if(x>=want||deep<=0)return p;
            return p+simd_act(chest,F3{outward*(want-x)*deep*limp*size,0,0});
        };
        if(loose&&whole>0){
            const float slack=whole;
            for(int k=0;k<(laden?3:1);k++){
                if(laden){elbow=past(elbow,.072f+.02f*std::max(0.f,bulk));wrist=past(wrist,.055f);}
                F3 end=wrist,mid=slung(shoulder,elbow,end,simd_distance(rest[b],rest[b+1]),simd_distance(rest[b+1],rest[b+2]),-simd_act(chest,F3{0,0,.05f*size}),laden?-simd_act(chest,up):F3{});
                elbow=simd_mix(elbow,mid,slack);wrist=simd_mix(wrist,end,slack);
            }
            // An upper arm goes overhead past the outside of the head, never straight over the shoulder or across the neck.
            const float upper=simd_distance(rest[b],rest[b+1]);
            auto aim=[&](F3 to){F3 d=simd_normalize(to-shoulder),held=simd_mix(elbow,shoulder+Stance::overhead(chest,s,d,slack,!stranger)*upper,slack);wrist+=held-elbow;elbow=held;};
            aim(elbow);
            if(laden)aim(past(elbow,.066f));
        }
        if(!loose)gripStretch=std::max(gripStretch,double(simd_distance(shoulder,wrist)/(simd_distance(rest[b],rest[b+1])+simd_distance(rest[b+1],rest[b+2]))));
        const auto sleeve=spine.on?simd_slerp(turn,chest,loose?go:0):trunk;
        auto lower=link(b+1,b+2,elbow,wrist,hung(sleeve,link(b,b+1,shoulder,elbow,sleeve)));
        if(clasp.turn>0){
            // The palm settles on the handrail whatever the forearm does, and the forearm takes half of the twist.
            auto hand=simd_slerp(lower,simd_mul(clasp.frame,railHand(palm,s)),clasp.turn);
            if(clasp.shafted)hand=squared(clasp,palm,s,wrist,hand,size);
            F3 d=simd_normalize(wrist-elbow);auto between=simd_mul(hand,simd_conjugate(lower));
            if(between.vector.w<0)between.vector=-between.vector;
            float twist=2*std::atan2(simd_dot(between.vector.xyz,d),between.vector.w);
            set(b+1,elbow,simd_mul(simd_quaternion(.5f*twist,d),lower));lower=hand;
        }
        if(extra.turf||landed>0){
            // A palm pressed on the ground bends back at the wrist.
            const float high=extra.turf?wrist.y:-extra.ground(wrist);
            F3 d=simd_normalize(simd_act(lower,rest[b+2]-rest[b+1]));float floor=std::clamp((.035f-high)/.19f,-1.f,0.f);
            if(d.y<floor){
                // A forearm standing straight up says nothing about where the fingers point: lean on the chest for that.
                F3 flat=F3{d.x,0,d.z},ahead=simd_cross(up,point(g.side));ahead.y=0;
                float sure=std::clamp(simd_length(flat)/(extra.turf?.45f:.6f),0.f,1.f);sure*=sure*(3-2*sure);if(extra.turf)flat+=ahead*(1-sure);
                if(simd_length(flat)<.02f)flat=ahead;
                F3 bent=simd_normalize(flat)*std::sqrt(1-floor*floor);bent.y=floor;
                if(landed>0)bent=simd_normalize(simd_mix(d,bent,landed*sure));
                lower=simd_mul(simd_quaternion(d,bent),lower);
            }
        }
        if(laden)for(int k=0;k<3;k++){
            // The hand too, fingertips and all, whichever way the ground has bent it.
            F3 d=simd_normalize(simd_act(lower,rest[b+2]-rest[b+1])),tip=past(wrist+d*(.19f*size),.055f),mid=past(wrist+d*(.10f*size),.05f);
            F3 want=(tip-wrist)+(mid-wrist)*.6f;if(simd_length(want)>.02f)lower=simd_mul(simd_quaternion(d,simd_normalize(want)),lower);
        }
        set(b+2,wrist,lower);
    }
    float strain=stress>=0?stress:std::min(1.,g.fall*3+g.impact*.08);
    float blink=std::max(0.,1.-std::abs(std::fmod(g.time+style*.49,3.2)-1.8)/.085);
    if(extra.from&&extra.keep>0)extra.from->ease(size,extra.keep);
    if(extra.still)return;
    // Asked for before the joints' inertia, so an arm swung round the pack takes its time over it.
    const float worn=loose&&performer&&style==1&&independent(1)&&limp>0?limp*(1-extra.keep)*(g.released?float(Game::ease(g.fall/.16)):1):0;
    // The joints' own limits may push an arm back in, so the two take turns.
    auto clear=[&]{if(worn>0)for(int k=0;k<3;k++){Stance::unload(size,material==fabric?bulk:0,worn,2);Stance::unfold(size);}};
    clear();
    auto sidle=[&]{if(extra.berth&&performer&&loose)Stance::sidle(size,independent(style)?style:-1,material==fabric?bulk:0,extra.berth);};
    sidle();
    if(momentous){
        auto &by=leadOf(target);
        Stance::carry(by.momentum,g.time,target.simdWorldOrientation,size,loose&&(limp>0||extra.turf||extra.from||g.released),extra.armStep,letting||extra.seated>0,extra.skirt);
        // Then whatever is still in the way: the top of the shoulder, the ground, the pack. Eased round it, by too little a tick to be a jump.
        Stance::nudged(by.nudge,g.time,size,[&]{
            Stance::unwind(size);
            Stance::settle(by.momentum,size,loose&&!stranger?whole:0,extra.ground?extra.ground:stranger?std::function<float(F3)>([](F3 p){return -p.y;}):nullptr);
            Stance::unbury(size,loose?limp*(1-extra.keep):0);
            clear();sidle();
        });
    }
    // The ground and the joints' inertia have had their say about the arm; the hand still has hold of the stick.
    for(int k=0;k<2;k++)if(auto &c=clasped[k];c.shafted&&c.turn>0){
        const int b=k?23:15;const F3 wrist=rig[b].simdPosition+simd_act(rig[b].simdOrientation,restPos[b]*size);
        rig[b].simdOrientation=squared(c,palmOf(performer&&independent(style)?style:-1,k),k,wrist,rig[b].simdOrientation,size);
        rig[b].simdPosition=wrist-simd_act(rig[b].simdOrientation,restPos[b]*size);
        // A wrist does not twist, the forearm does. It takes half of what is left, and lets go before a full half turn,
        // where the short way round changes sides.
        const F3 elbow=rig[b-1].simdPosition+simd_act(rig[b-1].simdOrientation,restPos[b-1]*size),d=simd_normalize(wrist-elbow);
        auto between=simd_mul(rig[b].simdOrientation,simd_conjugate(rig[b-1].simdOrientation));if(between.vector.w<0)between.vector=-between.vector;
        const float twist=2*std::atan2(simd_dot(between.vector.xyz,d),between.vector.w),over=std::max(0.f,std::abs(twist)-.9f);
        const float give=std::copysign(.6f*over*float(1-Game::ease((std::abs(twist)-2.1)/1.0)),twist);
        rig[b-1].simdOrientation=simd_mul(simd_quaternion(give,d),rig[b-1].simdOrientation);
        rig[b-1].simdPosition=elbow-simd_act(rig[b-1].simdOrientation,restPos[b-1]*size);
    }
    Lead *lead=nullptr;
    if(performer&&!stranger&&Head::anatomies[independent(style)?style:0].made){
        lead=&leadOf(target);lead->guest=material!=fabric;
        const double since=lead->clock<0||g.time<lead->clock?1:g.time-lead->clock;
        lead->step(g.time,std::clamp(strain*(lead->guest?1.f:jitters),0.f,1.f),style,calm||NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion,g.impact);
        lead->jostle(bare?*bare:g,loose&&!extra.strapped&&!extra.seated&&(extra.from==nullptr||extra.keep<=0),since);
        lead->knocks+=lead->face.joltAge<1e-9;
        // Eyeballs are worth drawing only when the face covers more than a few pixels.
        SCNNode *view=filming?filming():nil;float away=0;
        if(view){F3 at=simd_mul(target.simdWorldTransform,simd_make_float4(rig[17].simdPosition+simd_act(rig[17].simdOrientation,restPos[17]*size),1)).xyz;
            away=simd_distance(at,view.simdWorldPosition)*std::tan(float(view.camera.fieldOfView)*float(M_PI)/360);}
        for(int i=0;i<24;i++)lead->turns[i]=rig[i].simdOrientation,lead->joints[i]=rig[i].simdPosition+simd_act(rig[i].simdOrientation,restPos[i]*size);
        lead->chest=rig[11].simdOrientation;lead->chestAt=rig[11].simdPosition;
        lead->front=simd_act(rig[17].simdOrientation,F3{0,0,1});lead->head=rig[17].simdPosition+simd_act(rig[17].simdOrientation,(restPos[17]+F3{0,.085f,.05f})*size);
        lead->close=lead->filmed||(closeUp>=0?closeUp:away<(lead->close?3.3f:3.f));
    }
    deform(target,material,strain,blink,style,performer,size,lead);
    if(performer&&!stranger)costume(target,independent(style)?0:style);
}

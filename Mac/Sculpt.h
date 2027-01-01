// Shared tools for cutting another person out of the bundled scan in bind space: same topology, texture layout and joints.
#include <unordered_map>
namespace Sculpt {
static float ramp(float a,float b,float x){float t=std::clamp((x-a)/(b-a),0.f,1.f);return t*t*(3-2*t);}
static float bump(float d){float w=std::max(0.f,1-d*d);return w*w;}
// Closest point on a bone, as a share of its length, and the offset from it.
static F3 off(F3 p,F3 a,F3 b,float &t){F3 d=b-a;t=simd_dot(p-a,d)/simd_dot(d,d);return p-a-d*std::clamp(t,0.f,1.f);}
static float along(std::initializer_list<std::pair<float,float>> curve,float t){
    auto a=curve.begin();if(t<=a->first)return a->second;
    for(auto b=a+1;b!=curve.end();a=b++)if(t<=b->first)return a->second+(b->second-a->second)*ramp(a->first,b->first,t);
    return a->second;
}
// Texture seams split vertices that share a place: which place each vertex belongs to.
struct Weld {std::vector<uint32_t> of;size_t n=0;};
static Weld weld(){
    const size_t count=sourceData.length/52;auto src=(const float*)sourceData.bytes;Weld made;auto &of=made.of;of.resize(count);
    std::unordered_map<uint64_t,uint32_t> places;places.reserve(count);
    for(size_t i=0;i<count;i++){
        auto v=src+13*i;auto q=[&](int k){return uint64_t(int64_t(std::lround(v[k]*50000))+1000000)&0x1fffff;};
        of[i]=places.emplace(q(0)|q(1)<<21|q(2)<<42,uint32_t(places.size())).first->second;
    }
    made.n=places.size();return made;
}
// Rub out creases: a step in and nearly the same step back out each time, so the shape keeps its size.
// With `back` positive it melts lumps down instead.
static void smooth(std::vector<F3> &spot,const std::vector<float> &loose,const Weld &w0,int passes,float back=-.52f){
    const size_t n=w0.n,tris=runnerFaces.length/12;auto &of=w0.of;auto idx=(const uint32_t*)runnerFaces.bytes;
    std::vector<F3> sum(n);std::vector<float> w(n);
    for(int pass=0;pass<passes;pass++){
        std::fill(sum.begin(),sum.end(),F3{});std::fill(w.begin(),w.end(),0);
        for(size_t t=0;t<tris;t++)for(int k=0;k<3;k++){uint32_t a=of[idx[3*t+k]],b=of[idx[3*t+(k+1)%3]];if(loose[a]>0||loose[b]>0){sum[a]+=spot[b];w[a]++;sum[b]+=spot[a];w[b]++;}}
        for(size_t i=0;i<n;i++)if(loose[i]>0&&w[i]>0)spot[i]+=(sum[i]/w[i]-spot[i])*((pass%2?back:.5f)*loose[i]);
    }
}
// Fresh normals for a new shape, shared across the seams.
static void normals(NSMutableData *data,const Weld &w0){
    const size_t n=w0.n,count=data.length/52,tris=runnerFaces.length/12;auto &of=w0.of;auto idx=(const uint32_t*)runnerFaces.bytes;
    auto v=(float*)data.mutableBytes;std::vector<F3> sum(n,F3{});auto at=[&](uint32_t i){return F3{v[13*i],v[13*i+1],v[13*i+2]};};
    for(size_t t=0;t<tris;t++){F3 a=at(idx[3*t]),c=simd_cross(at(idx[3*t+1])-a,at(idx[3*t+2])-a);for(int k=0;k<3;k++)sum[of[idx[3*t+k]]]+=c;}
    for(size_t i=0;i<count;i++){F3 m=sum[of[i]];float l=simd_length(m);if(l<1e-12f)continue;m/=l;if(simd_dot(m,F3{v[13*i+3],v[13*i+4],v[13*i+5]})<0)continue;for(int k=0;k<3;k++)v[13*i+3+k]=m[k];}
}
// Repaint the scan's texture through the same layout. `paint` gets each texel, the zones blended across its triangle, so their
// borders are not saw-toothed, and the point of the scan it covers.
template<size_t N,class Paint> static void overpaint(NSBitmapImageRep *out,const std::vector<std::array<float,N>> &zone,Paint paint){
    const int W=int(out.pixelsWide),H=int(out.pixelsHigh);uint8_t *px=out.bitmapData;const size_t tris=runnerFaces.length/12;
    auto src=(const float*)sourceData.bytes;auto idx=(const uint32_t*)runnerFaces.bytes;const std::vector<uint8_t> scan(px,px+4*size_t(W)*H);
    std::vector<uint8_t> done(size_t(W)*H,0);std::vector<float> gap(size_t(W)*H,9);
    bands(H,[&](int top,int end){for(size_t t=0;t<tris;t++){
        const uint32_t *f=idx+3*t;const float *a=src+13*f[0],*b=src+13*f[1],*c=src+13*f[2];
        float ax=a[6]*W,ay=a[7]*H,bx=b[6]*W,by=b[7]*H,cx=c[6]*W,cy=c[7]*H,area=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax);if(std::abs(area)<1e-9f)continue;
        // Two texels over the edge, so filtering at a seam finds the new colour. The nearest triangle has the say there: some are
        // too thin to hold the middle of any texel, and whichever came first used to leave specks of skin along the sleeves.
        const float tall[]={std::abs(area)/std::max(1e-4f,std::hypot(cx-bx,cy-by)),std::abs(area)/std::max(1e-4f,std::hypot(ax-cx,ay-cy)),std::abs(area)/std::max(1e-4f,std::hypot(bx-ax,by-ay))};
        int x0=std::max(0,int(std::min({ax,bx,cx}))-2),x1=std::min(W-1,int(std::max({ax,bx,cx}))+3),y0=std::max(top,int(std::min({ay,by,cy}))-2),y1=std::min(end-1,int(std::max({ay,by,cy}))+3);
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
            float sx=x+.5f,sy=y+.5f,w0=((bx-sx)*(cy-sy)-(by-sy)*(cx-sx))/area,w1=((cx-sx)*(ay-sy)-(cy-sy)*(ax-sx))/area,w2=1-w0-w1;
            float low=std::min({w0,w1,w2});auto &mark=done[size_t(y)*W+x];if(mark==2)continue;
            if(low<-.001f){
                const float out=std::max({-w0*tall[0],-w1*tall[1],-w2*tall[2]});auto &best=gap[size_t(y)*W+x];
                if(out>2.2f||out>=best)continue;
                best=out;w0=std::max(0.f,w0);w1=std::max(0.f,w1);w2=std::max(0.f,w2);const float all=w0+w1+w2;w0/=all;w1/=all;w2/=all;
            }
            std::array<float,N> z;for(size_t k=0;k<N;k++)z[k]=std::clamp(w0*zone[f[0]][k]+w1*zone[f[1]][k]+w2*zone[f[2]][k],0.f,1.f);
            const size_t at=4*(size_t(y)*W+x);std::copy_n(&scan[at],3,px+at);
            paint(px+at,z,w0*F3{a[0],a[1],a[2]}+w1*F3{b[0],b[1],b[2]}+w2*F3{c[0],c[1],c[2]});mark=low>=-.001f?2:1;
        }
    }});
    // Carry the colours a little further into the gutters for the smaller mip levels.
    for(int pass=0;pass<4;pass++){
        std::vector<size_t> edge;for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){size_t i=size_t(y)*W+x;if(!done[i]&&(done[i-1]|done[i+1]|done[i-W]|done[i+W]))edge.push_back(i);}
        std::vector<uint8_t> tone(edge.size()*3);
        for(size_t e=0;e<edge.size();e++){int sum[3]={},n=0;for(long d:{-1l,1l,-long(W),long(W)})if(done[edge[e]+d]){n++;for(int k=0;k<3;k++)sum[k]+=px[4*(edge[e]+d)+k];}for(int k=0;k<3;k++)tone[3*e+k]=uint8_t(sum[k]/n);}
        for(size_t e=0;e<edge.size();e++){done[edge[e]]=1;std::copy_n(&tone[3*e],3,px+4*edge[e]);}
    }
}
}

#undef NDEBUG
#include "../Unreal/Source/Claims/Commentary.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
using C=Claims::Commentary;
// Length of a clip the game can play, or 0 while the line is caption-only.
static double seconds(const std::string &path){
    std::ifstream f(path,std::ios::binary);if(!f)return 0;
    std::string d((std::istreambuf_iterator<char>(f)),{});
    auto u32=[&](size_t i){uint32_t v;std::memcpy(&v,d.data()+i,4);return v;};
    auto u16=[&](size_t i){uint16_t v;std::memcpy(&v,d.data()+i,2);return v;};
    assert(d.size()>44&&d.compare(0,4,"RIFF")==0&&u16(20)==1&&u16(22)==1&&u32(24)==24000&&u16(34)==16);
    size_t at=12;while(d.compare(at,4,"data")){at+=8+u32(at+4);assert(at+8<d.size());}
    return u32(at+4)/48000.;
}
int main(){
    auto &all=C::lines();
    assert(all.size()<=C().shown.size());
    std::set<std::string> names,texts;
    double longest=0,total=0;int silent=0;
    for(auto &l:all){
        assert(names.insert(l.clip).second);
        if(l.host!=C::Monitor)assert(texts.insert(l.text).second&&std::strlen(l.text)<64);
        double s=seconds(std::string("Assets/Booth/")+l.clip+".wav");
        if(s==0){assert(&l-all.data()>10);silent++;continue;}   // the directly cued lines always need a recording
        assert(s>.4&&s<8.1);
        total+=s;if(l.host!=C::Monitor)longest=std::max(longest,s);
    }
    std::set<int> used;
    for(int m=0;m<C::MomentCount;m++){
        auto &pool=C::options(C::Moment(m));assert(!pool.empty());
        for(int i:pool){assert(i>10||i==C::find("duel")||i==C::find("airbags")||i==C::find("parking"));used.insert(i);}
        // The caption before anything was settled is the first option, and asking twice changes nothing.
        C c;assert(c.caption(C::Moment(m))==all[pool[0]].text&&c.turn==0);
        // Same ending over and over: no back-to-back repeat, every option used equally.
        for(uint32_t roll=0;roll<4;roll++){
            C r;std::vector<int> count(all.size());int last=-1;
            for(int k=0;k<60;k++){
                auto v=r.settle(C::Moment(m),k*12.,roll);
                if(pool.size()>1)assert(v.line!=last);
                assert(r.caption(C::Moment(m))==all[v.line].text);
                last=v.line;count[v.line]++;
            }
            for(int i:pool)assert(count[i]==60/int(pool.size()));
        }
    }
    // The phone: one line per event and three about lost bookings, all recorded, none shared with an ending.
    for(int what=0;what<C::CallCount;what++){
        int i=C::call(what);assert(i>10&&i<int(all.size())&&!std::strncmp(all[i].clip,"call-",5));
        assert(seconds(std::string("Assets/Booth/")+all[i].clip+".wav")>0);
        assert(used.insert(i).second);
    }
    // The marshal: recorded, his own voice, never offered as an ending.
    for(int k=0;k<C::shouts;k++){
        int i=C::shout(k);assert(i>10&&i<int(all.size())&&all[i].host==C::Crew&&used.insert(i).second);
        double s=seconds(std::string("Assets/Booth/")+all[i].clip+".wav");assert(s>.4&&s<1.5);
    }
    // The top of the slope: numbers that fit their 0.7 s, a yell that ends before the landing, and the man with the boot.
    for(int k=3;k>0;k--){int i=C::count(k);assert(used.insert(i).second&&all[i].clip==std::string("count-")+char('0'+k));double s=seconds(std::string("Assets/Booth/")+all[i].clip+".wav");assert(s>.25&&s<.7);}
    for(int i:{C::next(),C::yell()}){assert(i>10&&used.insert(i).second);double s=seconds(std::string("Assets/Booth/")+all[i].clip+".wav");assert(s>.3&&s<1.05);}
    for(int i=11;i<int(all.size());i++)assert(used.count(i));   // no orphan clips
    // An evening of random endings, one every 20 s.
    C c;std::vector<double> said(all.size(),-1e9);uint32_t s=7;int aloud=0,echo=0,last=-1;
    for(int k=0;k<2000;k++){
        s=s*1664525u+1013904223u;
        auto m=C::Moment((s>>16)%C::MomentCount);
        auto v=c.settle(m,k*20.,s>>8);
        if(v.aloud){assert(k*20.-said[v.line]>=C::rest);said[v.line]=k*20.;aloud++;}
        echo+=v.line==last&&C::options(m).size()>1;last=v.line;
    }
    assert(echo==0);
    // Hammering retry on one ending: the host speaks at most once per line per rest period.
    C fast;int talk=0;for(int k=0;k<45;k++)talk+=fast.settle(C::CartLost,k*4.).aloud;
    assert(talk==4);
    printf("commentary: %zu lines, %d caption-only, %.0f s of audio, longest %.2f s. %d of 2000 endings aloud, %d of 45 quick retries\n",all.size(),silent,total,longest,aloud,talk);
}

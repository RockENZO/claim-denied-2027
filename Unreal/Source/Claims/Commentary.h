#pragma once
#include <array>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

// Who says what at the end of a take. Plain data and a chooser, no audio, so it can be tested
// and shared with the UE5 port. scripts/booth.py reads lines() to render the clips.
// A line may exist before its recording does: the game then shows it as a caption only.
namespace Claims {
struct Commentary {
    enum Host {Ryan,Aiden,Monitor,Crew,Cast};
    struct Line {const char *clip;Host host;const char *text;};
    // Order matters: Mac/Booth.h names the first eleven. Add new lines at the end of their group.
    static const std::vector<Line>& lines(){
        static const std::vector<Line> all={
            {"action",Ryan,"action!"},
            {"duel",Ryan,"Ed wants a rematch. The cart wants a lawyer."},
            {"airbags",Ryan,"At least the airbags work."},
            {"parking",Ryan,"Parking was free. The ambulance wasn’t."},
            {"villa",Aiden,"Congratulations. You now own a bigger problem."},
            {"care",Aiden,"We accept cash. And organs."},
            {"recast",Aiden,"The studio found a cheaper lead."},
            {"pause",Aiden,"Reality can wait."},
            {"saved",Aiden,"Your pulse is back. Your deductible isn’t."},
            {"heart-lost",Monitor,""},
            {"heart-saved",Monitor,""},
            // Solo cart
            {"cart-won-1",Ryan,"The boxes have filed a joint complaint."},
            {"cart-won-2",Ryan,"Five boxes down. One invoice up."},
            {"cart-parked-1",Aiden,"Nobody got hurt. Legal is furious."},
            {"cart-parked-2",Aiden,"Perfect parking. Terrible television."},
            {"cart-passenger-1",Aiden,"The cart did the stunt. We paid the cart."},
            {"cart-passenger-2",Ryan,"You were supposed to leave the cart."},
            {"cart-lost-1",Ryan,"Cardboard wins this round."},
            {"cart-lost-2",Aiden,"The boxes didn’t even need a lawyer."},
            // Duel
            {"duel-lost",Aiden,"Ed won. He also has insurance."},
            {"duel-tied",Aiden,"A tie. Both hospitals win."},
            {"round-won-1",Ryan,"That round is yours. So is the bill."},
            {"round-won-2",Ryan,"Ed is asking for a smaller cart."},
            {"round-lost-1",Ryan,"Ed takes the round. You take the stairs."},
            {"round-lost-2",Aiden,"Ed is winning. Nobody is proud."},
            {"round-tied",Aiden,"No winner. Two invoices."},
            // Downhill
            {"hill-won-1",Aiden,"Mountain rescue charged by the bounce."},
            {"hill-won-2",Ryan,"You reached the bottom. Most of you."},
            {"hill-gold",Ryan,"Three gold gates. No gold medal."},
            {"hill-lost-1",Aiden,"Gravity had one job."},
            {"hill-lost-2",Aiden,"The mountain kept your deposit."},
            // Slingshot
            {"air-won-1",Ryan,"Delivered. Fragile was a suggestion."},
            {"air-won-2",Aiden,"Signed, sealed, sedated."},
            {"air-lost-1",Ryan,"Return to sender. In pieces."},
            {"air-lost-2",Aiden,"Postage due. So is surgery."},
            // Bystanders, shared by the street and the yard
            {"public-1",Aiden,"You met the public. The public lawyered up."},
            {"public-2",Ryan,"Bystanders should not stand by."},
            // Skitching
            {"tow-car",Ryan,"The car would like to exchange details."},
            {"tow-won-1",Aiden,"Your commute is no longer reimbursable."},
            {"tow-won-2",Ryan,"You made it to work. You’re fired."},
            {"tow-released",Aiden,"You let go. So did HR."},
            {"tow-lost",Ryan,"The bin lid made it. HR has questions."},
            // Roof riot
            {"riot-fell",Aiden,"The elevator was included in the rental."},
            {"riot-won",Ryan,"Last car standing. First car repossessed."},
            {"riot-bailed",Aiden,"You left early. The car filed a report."},
            {"riot-time",Ryan,"The clock won. The meter is still running."},
            {"golf-bail",Ryan,"The cart kept your deposit."},
            {"golf-time",Aiden,"Your membership lasted ninety seconds."},
            {"golf-roll",Ryan,"Nice roll. Wrong ball."},
            // The production office on the phone, in the order of the call sheet, then what became of the booking.
            {"call-checkout",Ryan,"You’re on call. The boxes are waiting."},
            {"call-downhill",Ryan,"You’re on call. The mountain has an opening."},
            {"call-airmail",Aiden,"You’re on call. Please sign for yourself."},
            {"call-rushhour",Ryan,"You’re on call. The pickup won’t wait."},
            {"call-riot",Ryan,"You’re on call. Three drivers want your spot."},
            {"call-parole",Aiden,"You’re on call. The golf club regrets it already."},
            {"call-duel",Ryan,"You’re on call. Ed is already warming up."},
            {"call-moved",Aiden,"You missed the call. So did your fee."},
            {"call-last",Aiden,"Last chance. They are measuring your understudy."},
            {"call-dropped",Aiden,"Your job went to somebody punctual."},
            // The man by the stop bar, shouted across the roof. Never a caption: it is his own voice, not the show's.
            {"crew-whoa",Crew,"Whoa, whoa, whoa!"},
            {"crew-watch",Crew,"Hey! Watch it!"},
            {"crew-look",Crew,"Look out!"},
            // The man in black at the top of the slope, once the performer is on his way.
            {"crew-next",Crew,"Next!"},
            // Counting a take in. The original only lets the numbers land with a boom; the voice is ours.
            {"count-3",Ryan,"Three!"},
            {"count-2",Ryan,"Two!"},
            {"count-1",Ryan,"One!"},
            // The performer leaving the ledge. A yell, so there is nothing to caption.
            {"cast-yell",Cast,"Aaaaaaaah!"},
        };
        return all;
    }
    enum Moment {CartWon,CartParked,CartPassenger,CartLost,DuelWon,DuelLost,DuelTied,RoundWon,RoundLost,RoundTied,
        HillWon,HillGold,HillLost,AirWon,AirLost,Public,TowCar,TowWon,TowReleased,TowLost,RiotFell,RiotWon,RiotBailed,RiotTime,GolfBail,GolfTime,GolfRoll,MomentCount};
    // Phone calls about the booking. The first ones follow the events on the call sheet.
    enum Call {OnCall,Moved=7,LastChance,Dropped,CallCount};
    static int call(int what){static const int first=find("call-checkout");return first+what;}
    static constexpr int shouts=3;
    static int shout(int which){static const int first=find("crew-whoa");return first+which;}
    static int next(){static const int line=find("crew-next");return line;}
    static int count(int number){static const int first=find("count-3");return first+3-number;}
    static int yell(){static const int line=find("cast-yell");return line;}
    static int find(const std::string &clip){
        auto &all=lines();
        for(int i=0;i<int(all.size());i++)if(clip==all[i].clip)return i;
        return -1;
    }
    // Candidates of each ending. The first one is the caption the game has always shown there.
    static const std::vector<int>& options(Moment m){
        static const auto table=[]{
            std::array<std::vector<int>,MomentCount> t;
            auto set=[&](Moment k,std::initializer_list<const char*> clips){for(auto c:clips)t[k].push_back(find(c));};
            set(CartWon,{"cart-won-1","cart-won-2"});set(CartParked,{"cart-parked-1","cart-parked-2"});
            set(CartPassenger,{"cart-passenger-1","cart-passenger-2"});set(CartLost,{"cart-lost-1","cart-lost-2"});
            set(DuelWon,{"duel"});set(DuelLost,{"duel-lost"});set(DuelTied,{"duel-tied"});
            set(RoundWon,{"round-won-1","round-won-2"});set(RoundLost,{"round-lost-1","round-lost-2"});set(RoundTied,{"round-tied"});
            set(HillWon,{"hill-won-1","hill-won-2"});set(HillGold,{"hill-gold","hill-won-1","hill-won-2"});set(HillLost,{"hill-lost-1","hill-lost-2"});
            set(AirWon,{"air-won-1","air-won-2"});set(AirLost,{"air-lost-1","air-lost-2"});
            set(Public,{"public-1","public-2"});
            set(TowCar,{"airbags","tow-car"});set(TowWon,{"tow-won-1","tow-won-2"});
            set(TowReleased,{"tow-released","tow-lost"});set(TowLost,{"tow-lost"});
            set(RiotFell,{"riot-fell"});set(RiotWon,{"parking","riot-won"});
            set(RiotBailed,{"riot-bailed","parking"});set(RiotTime,{"riot-time","parking"});
            set(GolfBail,{"golf-bail"});set(GolfTime,{"golf-time"});set(GolfRoll,{"golf-roll"});
            return t;
        }();
        return table[m];
    }
    // A host who repeats himself is worse than a quiet one: after this many seconds a line may be spoken again.
    static constexpr double rest=90;
    struct Verdict {int line=-1;bool aloud=false;};
    Moment moment=MomentCount;
    int line=-1,turn=0;
    std::array<int,96> shown{};
    std::array<double,96> spoken;
    Commentary(){spoken.fill(-1e9);}
    // Call once, when a live take settles. Picks the line of this ending shown longest ago. `roll` only
    // breaks ties between lines not shown yet, so two sessions need not open with the same joke.
    Verdict settle(Moment m,double now,uint32_t roll=0){
        auto &pool=options(m);
        const int n=int(pool.size());
        int best=-1;
        for(int k=0;k<n;k++){
            int i=pool[(k+roll%n)%n];
            if(best<0||shown[i]<shown[best])best=i;
        }
        moment=m;line=best;shown[best]=++turn;
        bool aloud=now-spoken[best]>=rest;
        if(aloud)spoken[best]=now;
        return {best,aloud};
    }
    // What the settlement prints. Drawing must never advance the rotation.
    const char* caption(Moment m)const{return lines()[m==moment&&line>=0?line:options(m)[0]].text;}
};
}

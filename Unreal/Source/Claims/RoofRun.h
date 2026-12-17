#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Duel.h"
#include "RoofRun.generated.h"

// Blueprint bridge. Positions exposed to UE are in centimetres, Z up.
UCLASS(ClassGroup=(Stunts), meta=(BlueprintSpawnableComponent))
class CLAIMS_API URoofRun : public UActorComponent
{
    GENERATED_BODY()
    Roof::Game Run;
    Roof::Duel Match;
    double Remaining=0;
    static FVector Convert(Roof::V V){ return FVector(-V.z,V.x,V.y)*100.; }
public:
    UFUNCTION(BlueprintCallable) void ResetTake(){Match.setup(Run);Remaining=0;}
    UFUNCTION(BlueprintCallable) void StartSeries(bool Versus){Match.reset(Run,Versus);Remaining=0;}
    UFUNCTION(BlueprintCallable) void NextRound(){Match.advance(Run);Remaining=0;}
    UFUNCTION(BlueprintPure) int32 RoundNumber() const {return Match.round;}
    UFUNCTION(BlueprintPure) int32 RoundsWon(bool Rival) const {return Rival?Match.rivalWins:Match.playerWins;}
    UFUNCTION(BlueprintPure) bool RoundSettled() const {return Match.settled;}
    UFUNCTION(BlueprintPure) FVector RivalPosition() const {return Convert(Match.rival.body[0]);}
    UFUNCTION(BlueprintPure) float CartPitchDegrees() const {return FMath::RadiansToDegrees(float(Run.pitch));}
    UFUNCTION(BlueprintCallable) void PushOrBail(){
        if(Run.phase==Roof::Game::Ready) Run.phase=Roof::Game::Drive;
        else Run.eject(true);
    }
    UFUNCTION(BlueprintCallable) void Advance(float Seconds,float Steering,bool Brake){
        Remaining+=FMath::Clamp(Seconds,0.f,.06f);
        while(Remaining>=Roof::dt){
            Match.step(Run,FMath::Clamp(Steering,-1.f,1.f),Brake);
            Remaining-=Roof::dt;
        }
    }
    UFUNCTION(BlueprintPure) FVector CartPosition() const {return Convert(Run.cart);}
    UFUNCTION(BlueprintPure) FVector JointPosition(int32 Index) const {return Convert(Run.body[FMath::Clamp(Index,0,10)]);}
    UFUNCTION(BlueprintPure) FVector BoxPosition(int32 Index) const {return Convert(Run.crates[FMath::Clamp(Index,0,29)].p);}
    UFUNCTION(BlueprintPure) int32 TakeScore() const {return Run.score();}
    UFUNCTION(BlueprintPure) bool Passed() const {return Run.phase==Roof::Game::Result && Run.won();}
};

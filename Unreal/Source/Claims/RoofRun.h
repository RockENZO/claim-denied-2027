#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Stunt.h"
#include "RoofRun.generated.h"

// Blueprint bridge. Positions exposed to UE are in centimetres, Z up.
UCLASS(ClassGroup=(Stunts), meta=(BlueprintSpawnableComponent))
class CLAIMS_API URoofRun : public UActorComponent
{
    GENERATED_BODY()
    Roof::Game Run;
    double Remaining=0;
    static FVector Convert(Roof::V V){ return FVector(-V.z,V.x,V.y)*100.; }
public:
    UFUNCTION(BlueprintCallable) void ResetTake(){Run=Roof::Game();Remaining=0;}
    UFUNCTION(BlueprintCallable) void PushOrBail(){
        if(Run.phase==Roof::Game::Ready) Run.phase=Roof::Game::Drive;
        else Run.eject(true);
    }
    UFUNCTION(BlueprintCallable) void Advance(float Seconds,float Steering,bool Brake){
        Remaining+=FMath::Clamp(Seconds,0.f,.06f);
        while(Remaining>=Roof::dt){
            Run.step(FMath::Clamp(Steering,-1.f,1.f),Brake);
            Remaining-=Roof::dt;
        }
    }
    UFUNCTION(BlueprintPure) FVector CartPosition() const {return Convert(Run.cart);}
    UFUNCTION(BlueprintPure) FVector JointPosition(int32 Index) const {return Convert(Run.body[FMath::Clamp(Index,0,10)]);}
    UFUNCTION(BlueprintPure) FVector BoxPosition(int32 Index) const {return Convert(Run.crates[FMath::Clamp(Index,0,29)].p);}
    UFUNCTION(BlueprintPure) int32 TakeScore() const {return Run.score();}
    UFUNCTION(BlueprintPure) bool Passed() const {return Run.phase==Roof::Game::Result && Run.won();}
};

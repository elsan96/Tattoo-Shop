#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShopData.h"
#include "ShopTest.generated.h"

/** Plays the game by itself when started with -ShopTest: checks every system, logs TEST PASS / TEST FAIL and takes pictures. */
UCLASS() class AShopTest : public AActor
{
	GENERATED_BODY()
public:
	AShopTest() { PrimaryActorTick.bCanEverTick = true; }
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
private:
	TArray<TFunction<float()>> Steps; int32 At = 0; float Wait = 1; int32 Fails = 0, Passes = 0; double Began = 0, FrameSum = 0; int32 Frames = 0;
	void Check(bool b, const FString& What); void Shot(const FString& Name); void View(float X, float Y, float Yaw, float Pitch = 0);
	class AShopGameMode* M() const; class AShopGameState* G() const; class AShopController* PC() const; class AShopCharacter* Me() const;
	class AShopProp* Prop(const TCHAR* Tag) const; class ACustomer* Cust = nullptr; bool Face(AActor* A, float Dist = 125);
	int32 I0 = 0, I1 = 0, FilmAt = 0;
	UPROPERTY() TObjectPtr<class ACameraActor> FilmCam; UPROPERTY() TArray<TObjectPtr<AShopCharacter>> Friends;
	// a person at the minigames: real mouse events, one hand speed, some shake
	void Mini(EService Sv, int32 Design, int32 Spot, float Speed, float Shake, const FString& Name, float Min, float Max, float Assist = .6f); void Patient(bool bFemale, EService Sv, int32 Outfit = -1); float Hand(float Dt);
	class AStation* Bed = nullptr; int32 Line = 0; float Along = 0, Speed = 1, Shake = 0, Sec = 0; bool bRest = false;
};

/** Started with -ShopNetTest on a host and on a friend who joins it: the two of them work in one shop. */
UCLASS() class AShopNetTest : public AActor
{
	GENERATED_BODY()
public:
	AShopNetTest() { PrimaryActorTick.bCanEverTick = true; }
	virtual void Tick(float Dt) override;
private:
	int32 At = 0, Fails = 0, Passes = 0, N0 = 0; float In = 0, Total = 0; FVector Start = FVector::ZeroVector;
	void Check(bool b, const TCHAR* What); void Next() { ++At; In = 0; }
};

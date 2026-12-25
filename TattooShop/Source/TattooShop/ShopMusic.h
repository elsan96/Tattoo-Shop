#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "ShopMusic.generated.h"
class UAudioComponent; class USoundBase;

/** Background music: its own songs for the menu, inside the shop and out in the street. Each place keeps its spot in the song while another one is heard. */
UCLASS() class UShopMusic : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()
public:
	enum EPlace { Menu, Shop, Street, Places };
	virtual void Initialize(FSubsystemCollectionBase& C) override;
	virtual void Deinitialize() override;
	virtual void Tick(float Dt) override;
	virtual bool IsTickable() const override { return !IsTemplate() && bReady; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UShopMusic, STATGROUP_Tickables); }
	int32 Count(int32 Place) const { return Songs[Place].Num(); }
	/** Where the player is now. */
	int32 Where() const;
	/** How loud a place is heard right now, 0 to 1; -1 when it is not playing. */
	float Heard(int32 Place) const;
	int32 Song(int32 Place) const { return Last[Place]; }
	/** For the test: jumps to the last seconds of the song. */
	void ToEnd(int32 Place);
private:
	void Forget(UWorld* W, bool, bool);
	void Next(int32 Place);
	UPROPERTY() TArray<TObjectPtr<USoundBase>> Keep;
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Players;
	TArray<USoundBase*> Songs[Places];
	TArray<int32> Queue[Places]; int32 Last[Places] = {-1, -1, -1}; float Level[Places] = {0, 0, 0}, Wait[Places] = {0, 0, 0};
	bool bReady = false;
};

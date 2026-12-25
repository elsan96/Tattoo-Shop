#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShopCharacter.h"
#include "ShopTown.h"
#include "ShopGameMode.generated.h"

UCLASS() class AShopGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AShopGameMode();
	virtual void StartPlay() override;
	virtual void Tick(float Dt) override;
	virtual void RestartPlayer(AController* C) override;
	virtual void Logout(AController* C) override;

	void Use(AShopController* PC, AShopCharacter* C, AActor* What);
	void Order(AShopController* PC, int32 Product);
	void Buy(AShopController* PC, FName Upgrade);
	void Learn(AShopController* PC, FName Skill);
	void Price(int32 Product, int32 Delta);
	void Finish(AShopCharacter* C, AStation* St, float Quality, bool bCancelled, const TArray<uint32>& Lines = {});
	void NextDay();
	void Dismiss(FName Duty);
	void Mix(class AShopController* PC, int32 Recipe, int32 Times);
	/** A player starts working on the player lying at this station. */
	void Mark(AShopController* PC, AShopCharacter* C, AStation* St, int32 What, uint8 Ink, uint8 Spot);
	void Stand(AShopCharacter* C);
	void Style(AShopController* PC, int32 Slot, int32 I);
	void NameShop(const FString& N);
	void TownBuy(AShopController* PC, AShopCharacter* C, int32 Product);
	void Pack(AShopController* PC, AShopCharacter* C, int32 I);
	void Unload(AShopCharacter* C, class AScooter* K);
	void Save();
private:
	friend class AShopTest;
	class AShopGameState* S() const;
	UPROPERTY() TObjectPtr<class AScooter> Scooter;
	float EventAt = 0, WebIn = 40; bool bEventDone = true; int32 Vip = 0, Thieves = 0;
	void NewDay();
	void DayEvent();
	void Count(EGoal K, int32 N);
	ADeliveryBox* Hand(AShopCharacter* C, int32 Product, int32 Qty, int32 Pay);
	float SpawnIn = 3; int32 Players = 0; bool bClosingSaid = false;
	UPROPERTY() TArray<TObjectPtr<AStaff>> Crew;
	void Work(AStaff* W, float Dt);
	void Unpack(ADeliveryBox* B);
	void Note(uint8 Msg, int32 N = 0);
	void SpawnCustomer();
	/** What this customer wants and where on the body. */
	void Wish(ACustomer* C);
	void Think(ACustomer* C, float Dt);
	void Book(ACustomer* C);
	bool Seat(ACustomer* C);
	void CheckOut(ACustomer* C);
	void Leave(ACustomer* C, bool bAngry);
	void ToRegister(ACustomer* C);
	void Complete(AStation* St, float Quality, const TArray<uint32>& Lines = {});
	bool TakeSupplies(EService Sv, int32 Ink = -1);
	TMap<TWeakObjectPtr<AStation>, FBodyMark> Pending;
	void Staff(float Dt);
	int32 FreeSlot(ECustomerState A, ECustomerState B, int32 Max) const;
	void Load();
	void Gain(int32 XP);
};

UCLASS() class AMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AMenuGameMode() { PlayerControllerClass = AMenuController::StaticClass(); DefaultPawnClass = nullptr; }
};

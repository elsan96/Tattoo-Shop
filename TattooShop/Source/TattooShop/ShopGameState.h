#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/SaveGame.h"
#include "Engine/GameInstance.h"
#include "ShopBody.h"
#include "ShopData.h"
#include "ShopGameState.generated.h"

USTRUCT() struct FDayStats
{
	GENERATED_BODY()
	UPROPERTY() int32 Services = 0;
	UPROPERTY() int32 Sales = 0;
	UPROPERTY() int32 Income = 0;
	UPROPERTY() int32 Spent = 0;
	UPROPERTY() int32 Lost = 0;
	UPROPERTY() int32 Rent = 0;
	UPROPERTY() int32 Wages = 0;
};
USTRUCT() struct FReview
{
	GENERATED_BODY()
	UPROPERTY() uint8 Stars = 5;
	UPROPERTY() uint8 Reason = 0;	// index into the review lines, so each player reads it in their own language
};

USTRUCT() struct FGoal
{
	GENERATED_BODY()
	UPROPERTY() uint8 Kind = 0;		// EGoal
	UPROPERTY() int32 Need = 1;
	UPROPERTY() int32 Have = 0;
};
USTRUCT() struct FWebOrder
{
	GENERATED_BODY()
	UPROPERTY() TArray<uint8> Items;
	UPROPERTY() int32 Pay = 0;
};

DECLARE_MULTICAST_DELEGATE(FShopChanged);

/** Everything the co-op crew shares. Only the server changes it. */
UCLASS() class AShopGameState : public AGameStateBase
{
	GENERATED_BODY()
public:
	AShopGameState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing = OnRep_Shop) int32 Money = 350;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) int32 XP = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) int32 Level = 1;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) int32 SkillPoints = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) float Reputation = 3.f;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) float Hygiene = 100.f;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) int32 Day = 1;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) float Clock = 9 * 60;	// minutes since midnight
	UPROPERTY(ReplicatedUsing = OnRep_Shop) bool bOpen = false;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) bool bDayOver = false;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<int32> Stock;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<int32> PricePct;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<FName> Owned;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<FName> SkillsOwned;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<FReview> Reviews;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) FDayStats Today;

	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<uint8> Style;			// chosen decor per EDecor
	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<uint8> StyleOwned;	// slot * 16 + choice
	UPROPERTY(ReplicatedUsing = OnRep_Shop) FString ShopName;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<FName> Art;			// designs found on the street
	UPROPERTY(ReplicatedUsing = OnRep_Shop) EDayEvent Event = EDayEvent::None;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<FGoal> Goals;
	UPROPERTY(ReplicatedUsing = OnRep_Shop) TArray<FWebOrder> Web;

	virtual void BeginPlay() override;
	bool OwnsStyle(int32 Slot, int32 I) const { return I == 0 || StyleOwned.Contains(Slot * 16 + I); }
	bool KnowsDesign(int32 I) const;
	/** Prices move a little every day; one thing across the road is on offer. */
	float DayFactor(int32 I) const;
	int32 Deal() const;
	int32 TownCost(int32 I) const;
	/** Allowed by level and equipment, wherever it is bought. */
	bool CanStock(int32 I) const;
	int32 GoalPay() const { return 30 + 20 * Level; }

	FShopChanged Changed;
	UFUNCTION() void OnRep_Shop() { Changed.Broadcast(); }
	void Touch() { Changed.Broadcast(); ForceNetUpdate(); }

	bool Has(FName Id) const { return Owned.Contains(Id); }
	bool Skilled(FName Id) const { return SkillsOwned.Contains(Id); }
	bool TagUnlocked(const FString& Tag) const;
	bool Unlocked(EService S) const;
	int32 ServicePrice(EService S) const;
	/** With the design and the ink of this customer. */
	int32 JobPrice(EService S, int32 Design, int32 Ink) const;
	/** A design that has to be found in the neighbourhood instead of earned with levels. */
	static bool StreetArt(int32 I);
	int32 ProductPrice(int32 I) const;
	int32 OrderCost(int32 I) const;
	bool CanSell(int32 I) const;
	/** Plants, flash wall, neon: each makes every service worth a bit more. */
	int32 Decor() const { return Has("Plants") + Has("Flash") + Has("Neon") + (StyleOwned.Num() >= 3); }
	int32 Points(EBranch B) const;
	/** The branch the shop is known for, once it has two skills there and leads. */
	bool Specialism(EBranch& Out) const;
	int32 Rent() const { return 20 + Level * 10 + Owned.Num() * 9; }
	int32 Wages() const;

	// server only
	void Earn(int32 Amount) { Money += Amount; Today.Income += Amount; Touch(); }
	void AddXP(int32 Amount);
	void Review(int32 Stars, uint8 Reason);
};

UCLASS() class UShopSave : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 Version = 1;
	UPROPERTY() int32 Money = 0;
	UPROPERTY() int32 XP = 0;
	UPROPERTY() int32 Level = 1;
	UPROPERTY() int32 SkillPoints = 0;
	UPROPERTY() int32 Day = 1;
	UPROPERTY() float Reputation = 3;
	UPROPERTY() float Hygiene = 100;
	UPROPERTY() TMap<FString, int32> Stock;
	UPROPERTY() TMap<FString, int32> PricePct;
	UPROPERTY() TArray<FName> Owned;
	UPROPERTY() TArray<FName> SkillsOwned;
	UPROPERTY() TArray<FReview> Reviews;
	UPROPERTY() TArray<uint8> Style;
	UPROPERTY() TArray<uint8> StyleOwned;
	UPROPERTY() FString ShopName;
	UPROPERTY() TArray<FName> Art;
};

UCLASS() class UShopSettings : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() bool bPersian = true;
	/** False until the player has picked a language on the first screen. */
	UPROPERTY() bool bLanguageChosen = false;
	UPROPERTY() float Sensitivity = 1.f;
	UPROPERTY() float MusicVolume = .7f;
	/** How much the needle is drawn to the stencil, 0..1. It never does all the work. */
	UPROPERTY() float Assist = .6f;
	UPROPERTY() FLook Look;
	UPROPERTY() bool bLookChosen = false;
	UPROPERTY() FString LastAddress = TEXT("127.0.0.1");
};

UCLASS() class UShopGameInstance : public UGameInstance
{
	GENERATED_BODY()
public:
	virtual void Init() override;
	UPROPERTY() TObjectPtr<UShopSettings> Settings;
	bool bLoadSave = false;
	FString NewName;		// typed in the menu before a new shop starts
	FString LastError;
	void SaveSettings();
	void Host(bool bContinue);
	/** Opens the running shop to friends on the internet; Online->Code is what they type. */
	void GoOnline();
	TSharedPtr<class FShopOnline> Online;
	bool Client() const;
	void Join(const FString& Address);
	static bool HasSave();
	/** Tests use their own files, so they never touch a real shop. */
	static FString Slot(const TCHAR* Name);
};

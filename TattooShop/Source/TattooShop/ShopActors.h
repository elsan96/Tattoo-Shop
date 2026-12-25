#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShopData.h"
#include "ShopBody.h"
#include "ShopActors.generated.h"

class ACustomer; class AShopCharacter; class AShopGameState; class UStaticMeshComponent; class USkeletalMeshComponent; class UInstancedStaticMeshComponent; class UAnimSequence;

/** Any placed object that depends on progress or that players can use. Tag comes from layout.json. */
UCLASS() class AShopProp : public AActor
{
	GENERATED_BODY()
public:
	AShopProp();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Shop) FString ShopTag;
	UPROPERTY(VisibleAnywhere, Category = Shop) TObjectPtr<UStaticMeshComponent> Mesh;
	/** What the prompt says when a player looks at this; empty means it can't be used now. */
	FString Prompt(const AShopCharacter* Who) const;
	bool Usable(const AShopCharacter* Who) const { return !Prompt(Who).IsEmpty(); }
	void Refresh();
private:
	bool bShown = true; float DoorYaw = 0, BaseYaw = 0; FTimerHandle Poll;
	void SetShown(bool b);
};

/** Shows the stock that is on a shelf or in the case. */
UCLASS() class AStockDisplay : public AActor
{
	GENERATED_BODY()
public:
	AStockDisplay();
	virtual void BeginPlay() override;
	/** 0 = first shelf, 1 = second shelf, 2 = jewellery case */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Shop) int32 Unit = 0;
private:
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sets;
	TArray<int32> Shown;
	void Refresh();
};

/** Where a service happens. The server owns who sits here and who is working. */
UCLASS() class AStation : public AActor
{
	GENERATED_BODY()
public:
	AStation();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = Shop) uint8 Kind = 1;	// EService
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = Shop) FString ShopTag;
	UPROPERTY(Replicated) TObjectPtr<ACustomer> Client;
	UPROPERTY(Replicated) TObjectPtr<AShopCharacter> Artist;
	/** A player lying here for a tattoo, a piercing or a removal by another player. */
	UPROPERTY(Replicated) TObjectPtr<AShopCharacter> Guest;
	UPROPERTY(Replicated) bool bDirty = false;
	UPROPERTY(VisibleAnywhere, Category = Shop) TObjectPtr<class UBoxComponent> Zone;
	EService Service() const { return (EService)Kind; }
	bool Available() const;
	FString Prompt(const AShopCharacter* Who) const;
	FVector SeatSpot() const { return GetActorLocation(); }
	FVector StandSpot() const;
};

/** Delivered stock: carry it inside and unpack it. */
UCLASS() class ADeliveryBox : public AActor
{
	GENERATED_BODY()
public:
	ADeliveryBox();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(Replicated) int32 Product = 0;
	UPROPERTY(Replicated) int32 Qty = 0;
	UPROPERTY(Replicated) int32 Pay = 0;		// more than zero: a packed online order
	UPROPERTY(ReplicatedUsing = OnRep_Carrier) TObjectPtr<AShopCharacter> Carrier;
	UPROPERTY(VisibleAnywhere, Category = Shop) TObjectPtr<UStaticMeshComponent> Mesh;
	UFUNCTION() void OnRep_Carrier();
	void SetCarrier(AShopCharacter* C);
	virtual void Tick(float Dt) override;
	FString Prompt(const AShopCharacter* Who) const;
};

/** Someone the shop hired. The server walks them to their jobs; every player sees them. */
UCLASS() class AStaff : public AActor
{
	GENERATED_BODY()
public:
	AStaff();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(Replicated) uint8 Seed = 40;
	UPROPERTY(Replicated) float MoveSpeed = 0;
	UPROPERTY(Replicated) bool bBusy = false;
	UPROPERTY(VisibleAnywhere, Category = Shop) TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<class UShopBody> Dress;
	// server only
	FName Duty; UPROPERTY() TObjectPtr<AActor> Job; float Timer = 0; bool bCarrying = false;
	void Go(const FVector& To, float FaceYaw); bool Moving() const { return Path.Num() > 0; }
private:
	TArray<FVector> Path; float EndYaw = 0; UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Anims; int32 Playing = -1;
};

UCLASS() class ACustomer : public AActor
{
	GENERATED_BODY()
public:
	ACustomer();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing = OnRep_Look) uint8 Look = 255;
	UPROPERTY(Replicated) ECustomerState State = ECustomerState::Arriving;
	UPROPERTY(Replicated) EService Want = EService::None;
	UPROPERTY(Replicated) uint16 Design = 0;
	UPROPERTY(Replicated) uint8 Spot = 0;		// where on the body the work happens
	UPROPERTY(ReplicatedUsing = OnRep_Marks) TArray<FBodyMark> Marks;	// tattoos this customer has, the ones made here included
	UPROPERTY(Replicated) uint8 Ink = 0;			// product index of the ink this customer wants
	UPROPERTY(Replicated) float Patience = 1;		// 1..0
	UPROPERTY(Replicated) float MoveSpeed = 0;
	UPROPERTY(Replicated) TArray<uint8> Basket;
	UPROPERTY(Replicated) int32 Bill = 0;
	UPROPERTY(Replicated) uint8 Special = 0;	// 1 influencer, 2 thief on the run
	bool bThief = false;
	UPROPERTY(VisibleAnywhere, Category = Shop) TObjectPtr<class UCapsuleComponent> Capsule;
	UPROPERTY(VisibleAnywhere, Category = Shop) TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<class UShopBody> Dress;
	UFUNCTION() void OnRep_Look();
	UFUNCTION() void OnRep_Marks();
	/** The person as dressed, with every mark. */
	FLook Shown() const;
	FString Prompt(const AShopCharacter* Who) const;

	// server only
	UPROPERTY(Replicated) TObjectPtr<AStation> Station;
	float Quality = 0; int32 Tip = 0; int32 Slot = -1; float Timer = 0; float MaxWait = 90;
	void Go(ECustomerState S, const FVector& To, float FaceYaw);
	bool Moving() const { return Path.Num() > 0; }
	bool Waiting() const { return State == ECustomerState::AtDesk || State == ECustomerState::Sofa || State == ECustomerState::OnStation || State == ECustomerState::AtRegister; }
	void Settle();	// arrived: snap to pose
private:
	TArray<FVector> Path; float EndYaw = 0;
	UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Anims;	// idle walk sit lie
	int32 Playing = -1, Jewels = 0; FVector LastPos; float ShownSpeed = 0;
	void Animate(float Dt);
};

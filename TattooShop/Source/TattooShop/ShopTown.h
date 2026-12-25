#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShopTown.generated.h"

class AShopCharacter; class UStaticMeshComponent; class USkeletalMeshComponent; class UInstancedStaticMeshComponent; class UWidgetComponent; class UAnimSequence;

/** The shop's scooter: faster than walking and it carries six boxes. */
UCLASS() class AScooter : public AActor
{
	GENERATED_BODY()
public:
	AScooter();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float Dt) override;
	static constexpr int32 Room = 6;
	UPROPERTY(ReplicatedUsing = OnRep_Rider) TObjectPtr<AShopCharacter> Rider;
	/** Product, quantity, and the pay when it is a parcel. */
	UPROPERTY(Replicated) TArray<FIntVector> Trunk;
	UPROPERTY(VisibleAnywhere, Category = Shop) TObjectPtr<UStaticMeshComponent> Mesh;
	UFUNCTION() void OnRep_Rider();
	void SetRider(AShopCharacter* C);	// server; null gets off
	FString Prompt(const AShopCharacter* Who) const;
};

/** A passer-by. Every computer has its own, they are only there to be seen. */
UCLASS() class AWalker : public AActor
{
	GENERATED_BODY()
public:
	AWalker();
	void Begin(int32 Seed, const TArray<FVector>& Loop, int32 At);
	virtual void Tick(float Dt) override;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<class UShopBody> Dress;
private:
	TArray<FVector> Path; int32 Next = 0; float Speed = 130;
};

/** Local looks of the world: the chosen decor, the shop sign, rain and passers-by. */
UCLASS() class ATown : public AActor
{
	GENERATED_BODY()
public:
	ATown();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	UPROPERTY() TObjectPtr<UWidgetComponent> Sign;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rain;
private:
	TArray<uint8> Shown; FString ShownName; TSharedPtr<class STextBlock> SignText; float Fall = 0;
	UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Sun; UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Sky; UPROPERTY() TObjectPtr<class USkyLightComponent> Glow; UPROPERTY() TArray<TObjectPtr<class ULightComponent>> Street;
	void Daylight(float Hour, bool bRain); void Refresh(); void Apply(const TArray<uint8>& Style);
};

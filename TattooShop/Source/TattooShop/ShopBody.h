#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "ShopData.h"
#include "ShopBody.generated.h"

class USkeletalMeshComponent; class UStaticMeshComponent; class UAnimSequence; class UMaterialInstanceDynamic;

/** One tattoo or piercing a player got from another player. */
USTRUCT() struct FBodyMark
{
	GENERATED_BODY()
	UPROPERTY() uint8 Kind = 1;		// EService: Tattoo or Piercing
	UPROPERTY() uint16 What = 0;	// design, or kind of jewellery
	UPROPERTY() uint8 Spot = 0;
	UPROPERTY() uint8 Ink = 0;		// product index of the ink
	UPROPERTY() uint8 Quality = 100;
	UPROPERTY() uint8 Fade = 0;		// how much of it a laser has taken, 0..255
	UPROPERTY() bool bFresh = false;	// the skin is still red
	UPROPERTY() TArray<uint32> Lines;	// exactly what the needle drew; empty for work nobody saw being made
};
/** Everything the character creator can change, plus the marks collected in play. */
USTRUCT() struct FLook
{
	GENERATED_BODY()
	UPROPERTY() bool bFemale = true;
	UPROPERTY() uint8 Skin = 0;
	UPROPERTY() uint8 Outfit = 0;
	UPROPERTY() uint8 Tint = 0;
	UPROPERTY() uint8 Hair = 0;
	UPROPERTY() uint8 HairColor = 0;
	UPROPERTY() uint8 Hat = 0;
	UPROPERTY() bool bGlasses = false;
	UPROPERTY() bool bChoker = false;
	UPROPERTY() TArray<FBodyMark> Marks;
	void Clean();		// clamps values that came from a client or an old save
	static FLook Random(int32 Seed);
};
namespace Look
{
	constexpr int32 Skins = 6, Outfits = 14, Hairs = 9 /* the last one is bald */, Hats = 4, Tints = 8, HairColors = 10, TattooSpots = 9, PierceSpots = 6, Jewels = 4;
	FLinearColor Tint(int32 I); FLinearColor HairColor(int32 I);
	bool LongHair(const FLook& L);		// covers the neck
	FString SpotName(EService Kind, int32 I); FString JewelName(int32 I); int32 Fitting(int32 Spot, int32 Jewel);
}

/** Dresses a skeletal mesh according to an FLook. */
UCLASS() class UShopBody : public UActorComponent
{
	GENERATED_BODY()
public:
	/** Main is the actor's body mesh; everything else is attached to it. */
	void Dress(USkeletalMeshComponent* Main, const FLook& L);
	void SetOwnerNoSee(bool b);
	/** Lets the preview show 0 idle 1 walk 2 sit 3 lie 4 work for the right gender. */
	static UAnimSequence* Anim(const FLook& L, int32 I);
	static bool PiercePoint(bool bFemale, int32 Spot, FVector& P, FVector& N);
	/** Prepares one place for the needle or the laser: that part of the skin is painted live until the next Dress or EndWork. */
	class FInkCanvas* Work(const FLook& L, int32 Spot, uint8 InkI);
	class FInkCanvas* Canvas() const { return Live.Get(); }	// null when the body was dressed again in the meantime
	void Push();		// shows what has been painted since the last time
	void EndWork(const FLook& L);
private:
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TObjectPtr<class UTexture2D> InkMap;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkinM;
	TSharedPtr<class FInkCanvas> Live; FIntPoint LiveAt = FIntPoint::ZeroValue;
	bool bNoSee = false;
	USkeletalMeshComponent* Wear(USkeletalMeshComponent* Main, const FString& Mesh);
	public: void Jewel(USkeletalMeshComponent* Main, bool bFemale, int32 Spot, int32 What); protected:
	void Pin(USkeletalMeshComponent* Main, const TCHAR* Mesh, FName Bone, const FTransform& At);
	void DrawTattoos(const FLook& L, int32 LiveSpot = -1, uint8 LiveInk = 0);
};

/** Stage for the character creator: a lit figure with its own camera, far below the shop. */
UCLASS() class ALookPreview : public AActor
{
	GENERATED_BODY()
public:
	ALookPreview();
	void Show(const FLook& L); void Turn(float Yaw); void Face(bool bClose);
	virtual void Tick(float Dt) override;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UShopBody> Body;
	UPROPERTY() TObjectPtr<class UCameraComponent> Camera;
private:
	FVector Goal = FVector(330, 45, 98); bool bFemale = true, bClose = false;
};

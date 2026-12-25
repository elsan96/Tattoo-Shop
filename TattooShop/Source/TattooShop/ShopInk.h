#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShopBody.h"
#include "ShopInk.generated.h"

/** One place for a tattoo: a map between the design square (-1..1, y down), the skin texture and the skin itself. Measured in Blender by build_spots.py. */
struct FSpotMap
{
	struct FVert { FVector P; TArray<TPair<FName, float>> W; };
	struct FPoint { int32 I[3]; float B1, B2; };
	FVector2f C = FVector2f::ZeroVector, X = FVector2f::ZeroVector, Y = FVector2f::ZeroVector; float Half = 0; TArray<int32> Bare; TArray<FVert> Verts; TArray<FPoint> Points;
	bool Ok() const { return Points.Num() > 0; }
};
using FInkLines = TArray<TArray<FVector2f>>;

namespace Ink
{
	constexpr int32 N = 25; constexpr float Edge = 1.1f, LineR = .019f;
	constexpr int32 MaxPoints = 700;
	const FSpotMap& Spot(bool bFemale, int32 I);
	/** The clothes, the hair and the choker leave this place free. */
	bool Bare(const FLook& L, int32 Spot);
	/** Lines a hand has drawn, small enough to send and to save. */
	TArray<uint32> Pack(const FInkLines& Lines); FInkLines Unpack(const TArray<uint32>& Data);
	/** What this mark looks like: the lines that were really drawn, or the design as someone of that quality would do it. */
	FInkLines Shape(const FBodyMark& M);
}

/** A square of skin that is painted on the processor: stencil, irritated skin and ink. */
class FInkCanvas
{
public:
	explicit FInkCanvas(int32 InSize, FLinearColor InInk);
	int32 Size; TArray<uint8> InkA, RedA, StencilA; FIntRect Dirty;
	void Line(TArray<uint8>& Plane, FVector2f A, FVector2f B, float R, float Soft, float Strength);
	void Clear(TArray<uint8>& Plane, const FIntRect& R);
	void Burn(FVector2f P, float R, float Amount);	// the laser takes ink away and leaves the skin red
	FIntRect Around(FVector2f P, float R) const;
	void Compose(const FIntRect& R, FColor* Out, int32 Pitch) const;	// Out is the first pixel of R
	static void Finished(FInkCanvas& C, const FBodyMark& M);
private:
	FVector3f Ink3; float At(float V) const { return (V / Ink::Edge + 1) * .5f * Size; }
};

/** The artist's view during a job: a camera close to the skin, a lamp and the tool, and the way from the mouse to a point on the body. Only the working player has one. */
UCLASS() class AInkStage : public AActor
{
	GENERATED_BODY()
public:
	AInkStage();
	bool Open(USkeletalMeshComponent* On, const FLook& L, EService Sv, int32 Spot);
	virtual void Tick(float Dt) override { Super::Tick(Dt); Refresh(); }
	virtual void EndPlay(const EEndPlayReason::Type R) override;
	/** View coordinates: (0,0) is the middle of the screen, y runs from -1 at the top to 1 at the bottom. */
	bool FromView(FVector2f V, FVector2f& P) const; FVector2f ToView(FVector2f P) const;
	FVector Surface(FVector2f P, FVector* Normal = nullptr) const;
	void Orbit(FVector2f D); void Zoom(float D); void Refresh(); void Back() { bBack = true; }
	void HoldTool(FVector2f P, bool bRunning, float Pain); void HideTool();
	float Aspect = 16.f / 9; FVector Middle() const { return Center; }
	int32 Blocked(const AActor* Client) const;	// how much of the work is hidden behind something, 0..9
	UPROPERTY() TObjectPtr<class UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<class USpotLightComponent> Lamp;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Tool;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Target;
private:
	/** Armrests and lamps that would be in the picture are out of the way for this player only. */
	void Clear(); void Restore();
	UPROPERTY() TArray<TObjectPtr<class UPrimitiveComponent>> Gone; mutable TArray<UPrimitiveComponent*> InWay; TArray<TPair<TWeakObjectPtr<UStaticMeshComponent>, int32>> Slots; UPROPERTY() TArray<TObjectPtr<class UMaterialInterface>> Were;
	struct FNode { FVector W, N; FVector2f V; bool bFront; };
	TArray<FNode> Grid; const FSpotMap* Map = nullptr; TMap<FName, FMatrix> RefInv; FVector HeadP, HeadN; float Half = 4, Show = 5; EService Service = EService::Tattoo;
	FVector Center = FVector::ZeroVector, Out = FVector::UpVector, Up = FVector::ForwardVector; FVector2f Turn = FVector2f::ZeroVector; float Near = 1, Fov = 30; bool bBack = false; float Pull = 0;
	FVector2f Project(const FVector& W, const FTransform& Cam, bool& bFront) const;
};

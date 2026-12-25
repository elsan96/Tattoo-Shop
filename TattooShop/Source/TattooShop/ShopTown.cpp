#include "ShopTown.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/LightComponent.h"
#include "ShopActors.h"
#include "ShopBody.h"
#include "ShopCharacter.h"
#include "ShopGameState.h"
#include "ShopUI.h"
#include "Animation/AnimSequence.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

// ------------------------------------------------------------------ scooter
AScooter::AScooter()
{
	bReplicates = true; bAlwaysRelevant = true; SetReplicateMovement(true); PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh"); Mesh->SetupAttachment(RootComponent); Mesh->SetRelativeRotation(FRotator(0, -90, 0)); Mesh->SetCollisionProfileName("BlockAllDynamic");
	static ConstructorHelpers::FObjectFinder<UStaticMesh> M(TEXT("/Game/Meshes/SM_Scooter.SM_Scooter")); if (M.Succeeded()) Mesh->SetStaticMesh(M.Object);
}
void AScooter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const { Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(AScooter, Rider); DOREPLIFETIME(AScooter, Trunk); }
void AScooter::OnRep_Rider() { SetActorEnableCollision(Rider == nullptr); }
void AScooter::SetRider(AShopCharacter* C)
{
	AShopCharacter* Old = Rider; Rider = C; SetReplicateMovement(!C); OnRep_Rider();
	if (Old)
	{
		const FRotator Y(0, Old->GetActorRotation().Yaw, 0); const FVector At = Old->GetActorLocation(); Old->Ride = nullptr; Old->OnRep_Ride(); Old->ForceNetUpdate();
		SetActorLocationAndRotation(FVector(At.X, At.Y, At.Z - 90), Y);
		if (!Old->TeleportTo(At + Y.RotateVector(FVector(0, -75, 4)), Y)) Old->TeleportTo(At + Y.RotateVector(FVector(0, 75, 4)), Y);
	}
	if (C) { C->Ride = this; C->TeleportTo(GetActorLocation() + FVector(0, 0, 94), GetActorRotation(), false, true); C->OnRep_Ride(); C->ForceNetUpdate(); }
	ForceNetUpdate();
}
void AScooter::Tick(float Dt) { Super::Tick(Dt); if (Rider) SetActorLocationAndRotation(Rider->GetActorLocation() - FVector(0, 0, 90), FRotator(0, Rider->GetActorRotation().Yaw, 0)); }
FString AScooter::Prompt(const AShopCharacter* Who) const
{
	if (!Who || Rider) return {};
	const FString N = FString::Printf(TEXT(" (%d/%d)"), Trunk.Num(), Room);
	if (Who->Box) return Trunk.Num() < Room ? Shop::T(TEXT("Load the box"), TEXT("گذاشتن جعبه روی اسکوتر")) + N : FString();
	return Shop::T(TEXT("Ride the scooter"), TEXT("سوار شدن")) + (Trunk.Num() ? Shop::T(TEXT("   G: take a box"), TEXT("   G: برداشتن جعبه")) + N : FString());
}

// ------------------------------------------------------------------ passers-by
AWalker::AWalker()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); Dress = CreateDefaultSubobject<UShopBody>("Dress");
	Body = CreateDefaultSubobject<USkeletalMeshComponent>("Body"); Body->SetupAttachment(RootComponent); Body->SetRelativeRotation(FRotator(0, -90, 0)); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void AWalker::Begin(int32 Seed, const TArray<FVector>& Loop, int32 At)
{
	Path = Loop; if (Seed % 2) Algo::Reverse(Path); Next = (At + 1) % Path.Num(); Speed = 115 + Seed * 37 % 40;
	const FVector A = Path[At % Path.Num()]; SetActorLocation(FMath::Lerp(A, Path[Next], FMath::Frac(Seed * .618f)));
	const FLook L = FLook::Random(Seed * 7 + 3); Dress->Dress(Body, L); if (UAnimSequence* W = UShopBody::Anim(L, 1)) { Body->PlayAnimation(W, true); Body->SetPlayRate(Speed / 135.f); }
}
void AWalker::Tick(float Dt)
{
	Super::Tick(Dt); if (Path.Num() < 2) return;
	const FVector D = Path[Next] - GetActorLocation();
	if (D.Size2D() < 30) { Next = (Next + 1) % Path.Num(); return; }
	SetActorLocation(GetActorLocation() + D.GetSafeNormal2D() * Speed * Dt); SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0, D.Rotation().Yaw, 0), Dt, 4));
}

// ------------------------------------------------------------------ looks
ATown::ATown()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Sign = CreateDefaultSubobject<UWidgetComponent>("Sign"); Sign->SetupAttachment(RootComponent); Sign->SetRelativeLocationAndRotation(Shop::Pos(0, -4.47f, 3.62f), FRotator(0, 90, 0)); Sign->SetRelativeScale3D(FVector(.5f));
	Sign->SetDrawSize(FVector2D(1900, 116)); Sign->SetBlendMode(EWidgetBlendMode::Transparent); Sign->SetBackgroundColor(FLinearColor(0, 0, 0, 0)); Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sign->SetCastShadow(false);
	Sun = CreateDefaultSubobject<UDirectionalLightComponent>("Sun"); Sun->SetupAttachment(RootComponent); Sun->SetMobility(EComponentMobility::Movable); Sun->SetIntensity(0); Sun->SetLightSourceAngle(1.2f);
	Rain = CreateDefaultSubobject<UInstancedStaticMeshComponent>("Rain"); Rain->SetupAttachment(RootComponent); Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision); Rain->SetCastShadow(false); Rain->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> C(TEXT("/Engine/BasicShapes/Cube.Cube")); if (C.Succeeded()) Rain->SetStaticMesh(C.Object);
}
static constexpr float RainStep = 600;
void ATown::BeginPlay()
{
	Super::BeginPlay();
	Sign->SetSlateWidget(SNew(SOverlay) + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SAssignNew(SignText, STextBlock).Font(UI::Font(58, true)).ColorAndOpacity(FLinearColor::White).TextFlowDirection(ETextFlowDirection::Auto)]);
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/MI_Steel.MI_Steel"))) Rain->SetMaterial(0, M);
	// two equal layers above each other, so the fall can loop without a jump; only over the street in front of the shops
	FRandomStream R(3); TArray<FTransform> Drops;
	for (int32 i = 0; i < 2600; ++i) { const FVector P(R.FRandRange(-4000, 4000), R.FRandRange(500, 1840), R.FRandRange(0, RainStep)); for (int32 k = 0; k < 2; ++k) Drops.Add(FTransform(FRotator(4, 0, 0), P + FVector(0, 0, k * RainStep), FVector(.006f, .006f, .28f))); }
	Rain->AddInstances(Drops, false);
	const TArray<FVector> Block = {Shop::Pos(29.5f, -17.6f), Shop::Pos(29.5f, -47), Shop::Pos(-29.5f, -47), Shop::Pos(-29.5f, -17.6f)}, Ours = {Shop::Pos(57, -7.0f), Shop::Pos(-57, -7.0f)}, Far = {Shop::Pos(57, -58.6f), Shop::Pos(-57, -58.6f)};
	for (int32 i = 0; i < 12; ++i) if (AWalker* W = GetWorld()->SpawnActor<AWalker>()) W->Begin(i + 1, i < 6 ? Block : i < 10 ? Ours : Far, i);
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (auto* L = It->FindComponentByClass<USkyLightComponent>()) Glow = L;
		if (It->Tags.IsEmpty()) continue;
		if (It->Tags[0] == "D_Street") { if (auto* L = It->FindComponentByClass<ULightComponent>()) Street.Add(L); }
		else if (It->Tags[0] == "D_Sky") { if (auto* C = It->FindComponentByClass<UStaticMeshComponent>()) Sky = C->CreateAndSetMaterialInstanceDynamic(0); }
	}
	FTimerHandle H; GetWorldTimerManager().SetTimer(H, this, &ATown::Refresh, .4f, true, .05f);
}
void ATown::Tick(float Dt)
{
	Super::Tick(Dt); if (!Rain->IsVisible()) return;
	Fall = FMath::Fmod(Fall + Dt * 900, RainStep); Rain->SetRelativeLocation(FVector(0, 0, -Fall));
}
void ATown::Refresh()
{
	const AShopGameState* G = GetWorld()->GetGameState<AShopGameState>(); if (!G) return;
	Rain->SetVisibility(G->Event == EDayEvent::Rain); Daylight(G->Clock / 60.f, G->Event == EDayEvent::Rain);
	const FString N = G->ShopName.IsEmpty() ? Shop::T(TEXT("TATTOO STUDIO"), TEXT("استودیو تتو")) : G->ShopName;
	if (N != ShownName && SignText) { ShownName = N; SignText->SetText(FText::FromString(N)); }
	if (G->Style.Num() == (int32)EDecor::COUNT && G->Style != Shown) { Shown = G->Style; Apply(Shown); }
}
/** Morning to dusk: the shop day runs from 9 to 21, the sun sets at about 20. */
void ATown::Daylight(float Hour, bool bRain)
{
	const float Up = FMath::Clamp(FMath::Sin((Hour - 6.5f) / 13.5f * PI), 0.f, 1.f), Day = FMath::Pow(Up, .6f), Low = 1 - FMath::Clamp(Up * 1.6f, 0.f, 1.f), Dull = bRain ? .35f : 1;
	Sun->SetWorldRotation(FRotator(-FMath::Lerp(6.f, 52.f, Up), -90 + (Hour - 13) * 11, 0)); Sun->SetIntensity(34 * Day * (bRain ? .06f : 1)); Sun->SetLightColor(FMath::Lerp(FLinearColor(1, .93f, .82f), FLinearColor(1, .45f, .18f), Low));
	if (Sky) Sky->SetScalarParameterValue("Bright", FMath::Lerp(.35f, 5.f, Day * Dull)); if (Glow) { Glow->SetIntensity(FMath::Lerp(.45f, 3.2f, Day * Dull)); Glow->SetLightColor(FMath::Lerp(FLinearColor(.9f, .95f, 1), FLinearColor(1, .72f, .6f), Low * .6f)); }
	const float Lamp = FMath::Clamp((.45f - Day * Dull) * 5, 0.f, 1.f); for (ULightComponent* L : Street) if (L) { L->SetIntensity(9000 * Lamp); L->SetVisibility(Lamp > 0); }
}
void ATown::Apply(const TArray<uint8>& St)
{
	auto Def = [&](EDecor S) -> const FDecorDef& { const auto& A = Shop::Decor((int32)S); return A[St[(int32)S] % A.Num()]; };
	auto Mat = [](const FString& N) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materials/MI_%s.MI_%s"), *N, *N)); };
	auto Index = [](UStaticMeshComponent* C, const TCHAR* Slot) { const int32 I = C->GetMaterialIndex(FName(*(FString(TEXT("M_")) + Slot))); return I >= 0 ? I : C->GetMaterialIndex(FName(Slot)); };
	auto Skin = [&](UStaticMeshComponent* C, const TCHAR* Slot, const FString& M) { const int32 I = Index(C, Slot); UMaterialInterface* X = Mat(M); if (I >= 0 && X) C->SetMaterial(I, X); };
	auto Paint = [&](UStaticMeshComponent* C, const TCHAR* Slot, const TCHAR* Base, FLinearColor Col) { const int32 I = Index(C, Slot); if (I < 0) return; if (UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Mat(Base), C)) { D->SetVectorParameterValue("Color", Col); C->SetMaterial(I, D); } };
	const FString Floor = Def(EDecor::Floor).Mat, Wall = Def(EDecor::Walls).Mat;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->Tags.IsEmpty()) continue; const FName Tag = It->Tags[0];
		if (Tag == "D_Lamp") { if (auto* L = It->FindComponentByClass<ULightComponent>()) L->SetLightColor(Def(EDecor::Lamps).Color); continue; }
		UStaticMeshComponent* C = It->FindComponentByClass<UStaticMeshComponent>(); if (!C) continue;
		if (Tag == "D_Shell") { Skin(C, TEXT("Floor"), Floor); Skin(C, TEXT("Brick"), Wall.IsEmpty() ? TEXT("Brick") : Wall); Skin(C, TEXT("Plaster"), Wall.IsEmpty() ? TEXT("Plaster") : Wall); }
		else if (Tag == "D_Partition") Skin(C, TEXT("Plaster"), Wall.IsEmpty() ? TEXT("Plaster") : Wall);
		else if (Tag == "D_DoorLeaf") Paint(C, TEXT("Red"), TEXT("Red"), Def(EDecor::Door).Color);
		else if (Tag == "D_Storefront") Paint(C, TEXT("Red"), TEXT("Red"), Def(EDecor::Awning).Color);
		else if (Tag == "D_CeilingLamp") Paint(C, TEXT("LightWarm"), TEXT("LightWarm"), Def(EDecor::Lamps).Color);
	}
	const FLinearColor S = Def(EDecor::Sign).Color * 5; Sign->SetTintColorAndOpacity(FLinearColor(S.R, S.G, S.B, 1));
}

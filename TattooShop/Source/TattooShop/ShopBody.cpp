#include "ShopBody.h"
#include "ShopInk.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "TextureResource.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static const TCHAR* PrcSpot[] = {TEXT("nose"), TEXT("septum"), TEXT("brow"), TEXT("lip"), TEXT("ear_l"), TEXT("ear_r")};

namespace Look
{
FLinearColor Tint(int32 I)
{
	static const FLinearColor C[] = {FLinearColor::White, {.02f, .02f, .024f}, {.33f, .012f, .025f}, {.05f, .015f, .16f}, {.012f, .09f, .10f}, {.035f, .07f, .025f}, {.62f, .60f, .55f}, {.55f, .06f, .22f}};
	return C[FMath::Clamp(I, 0, Tints - 1)];
}
FLinearColor HairColor(int32 I)
{
	static const FLinearColor C[] = {{.012f, .009f, .008f}, {.05f, .022f, .010f}, {.16f, .07f, .03f}, {.55f, .36f, .16f}, {.75f, .72f, .68f}, {.42f, .06f, .015f}, {.60f, .01f, .02f}, {.75f, .06f, .30f}, {.02f, .12f, .55f}, {.03f, .35f, .12f}};
	return C[FMath::Clamp(I, 0, HairColors - 1)];
}
bool LongHair(const FLook& L) { return L.bFemale ? L.Hair == 0 || L.Hair == 1 || L.Hair == 3 || L.Hair == 4 : L.Hair == 4; }
FString SpotName(EService Kind, int32 I)
{
	static const FTx A[] = {{TEXT("Left forearm"), TEXT("ساعد چپ")}, {TEXT("Right forearm"), TEXT("ساعد راست")}, {TEXT("Left hand"), TEXT("پشت دست چپ")}, {TEXT("Right hand"), TEXT("پشت دست راست")}, {TEXT("Neck"), TEXT("گردن")}, {TEXT("Left upper arm"), TEXT("بازوی چپ")}, {TEXT("Right upper arm"), TEXT("بازوی راست")}, {TEXT("Left calf"), TEXT("ساق پای چپ")}, {TEXT("Right calf"), TEXT("ساق پای راست")}};
	static const FTx B[] = {{TEXT("Nostril"), TEXT("پره بینی")}, {TEXT("Septum"), TEXT("سپتوم")}, {TEXT("Eyebrow"), TEXT("ابرو")}, {TEXT("Lip"), TEXT("لب")}, {TEXT("Left ear"), TEXT("گوش چپ")}, {TEXT("Right ear"), TEXT("گوش راست")}};
	return Kind == EService::Piercing ? Shop::T(B[FMath::Clamp(I, 0, PierceSpots - 1)]) : Shop::T(A[FMath::Clamp(I, 0, TattooSpots - 1)]);
}
FString JewelName(int32 I)
{
	static const FTx A[] = {{TEXT("Gem stud"), TEXT("نگین")}, {TEXT("Gold ring"), TEXT("حلقه طلایی")}, {TEXT("Barbell"), TEXT("باربل")}, {TEXT("Horseshoe"), TEXT("نعل اسبی")}};
	return Shop::T(A[FMath::Clamp(I, 0, Jewels - 1)]);
}
/** Jewellery people really wear at that place: studs, rings, barbells and horseshoes do not go everywhere. */
int32 Fitting(int32 Spot, int32 J)
{
	static const int32 A[PierceSpots][2] = {{0, 1}, {3, 1}, {2, 1}, {0, 1}, {0, 1}, {0, 1}}; return A[FMath::Clamp(Spot, 0, PierceSpots - 1)][J & 1];
}
}
void FLook::Clean()
{
	auto C = [](uint8& V, int32 N) { if (V >= N) V = 0; };
	C(Skin, Look::Skins); C(Outfit, Look::Outfits); C(Tint, Look::Tints); C(Hair, Look::Hairs); C(HairColor, Look::HairColors); C(Hat, Look::Hats);
	Marks.RemoveAll([](const FBodyMark& M) { return !((M.Kind == 1 && M.Spot < Look::TattooSpots && M.What < Shop::Designs().Num()) || (M.Kind == 2 && M.Spot < Look::PierceSpots && M.What < Look::Jewels)); });
	for (FBodyMark& M : Marks) { if (M.Lines.Num() > Ink::MaxPoints) M.Lines.SetNum(Ink::MaxPoints); M.bFresh = false; }
	if (Marks.Num() > Look::TattooSpots + Look::PierceSpots) Marks.SetNum(Look::TattooSpots + Look::PierceSpots);
}
FLook FLook::Random(int32 Seed)
{
	FRandomStream R(Seed * 7919 + 13); R.GetUnsignedInt(); FLook L; auto D = [&](int32 N) { return (uint8)R.RandHelper(N); };
	L.bFemale = R.FRand() < .5f; L.Skin = D(Look::Skins); L.Outfit = D(Look::Outfits); L.Tint = R.FRand() < .35f ? 0 : D(Look::Tints); L.Hair = D(Look::Hairs - (L.bFemale ? 1 : 0)); L.HairColor = R.FRand() < .6f ? D(5) : D(Look::HairColors);
	L.Hat = R.FRand() < .25f ? D(Look::Hats) : 0; L.bGlasses = R.FRand() < .15f; L.bChoker = R.FRand() < .2f;
	for (int32 i = 0; i < Look::PierceSpots; ++i) if (R.FRand() < .16f) { FBodyMark M; M.Kind = 2; M.Spot = i; M.What = Look::Fitting(i, D(Look::Jewels)); L.Marks.Add(M); }
	return L;
}

/** Where tattoos (UV) and piercings (model space) go; measured in Blender on the bare body. */
static const TSharedPtr<FJsonObject>& Wardrobe(bool bF)
{
	static TSharedPtr<FJsonObject> D[2]; TSharedPtr<FJsonObject>& X = D[bF];
	if (!X)
	{
		FString Raw; const FString P = FPaths::ProjectContentDir() / (bF ? TEXT("Data/wardrobe_F.json") : TEXT("Data/wardrobe_M.json"));
		if (!FFileHelper::LoadFileToString(Raw, *P) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw), X) || !X) { UE_LOG(LogTemp, Error, TEXT("Missing or unreadable %s"), *P); X = MakeShared<FJsonObject>(); }
	}
	return X;
}
static bool Numbers(const TSharedPtr<FJsonObject>& O, const TCHAR* Group, const TCHAR* Item, const TCHAR* Key, FVector& Out)
{
	const TSharedPtr<FJsonObject>*G, *I; const TArray<TSharedPtr<FJsonValue>>* A;
	if (!O->TryGetObjectField(Group, G) || !(*G)->TryGetObjectField(Item, I) || !(*I)->TryGetArrayField(Key, A) || A->Num() < 2) return false;
	Out = FVector((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), A->Num() > 2 ? (*A)[2]->AsNumber() : 0); return true;
}

UAnimSequence* UShopBody::Anim(const FLook& L, int32 I)
{
	static const TCHAR* N[] = {TEXT("Idle"), TEXT("Walk"), TEXT("Sit"), TEXT("Lie"), TEXT("Work")}; const FString A = FString::Printf(TEXT("A_%s_%s"), L.bFemale ? TEXT("F") : TEXT("M"), N[FMath::Clamp(I, 0, 4)]);
	return LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Wardrobe/%s.%s"), *A, *A));
}
USkeletalMeshComponent* UShopBody::Wear(USkeletalMeshComponent* Main, const FString& Name)
{
	USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Wardrobe/%s.%s"), *Name, *Name)); if (!M) return nullptr;
	auto* C = NewObject<USkeletalMeshComponent>(GetOwner()); C->SetSkeletalMeshAsset(M); C->SetupAttachment(Main); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetOwnerNoSee(bNoSee); C->RegisterComponent(); C->SetLeaderPoseComponent(Main); Parts.Add(C); return C;
}
void UShopBody::Pin(USkeletalMeshComponent* Main, const TCHAR* Mesh, FName Bone, const FTransform& At)
{
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Meshes/SM_A_%s.SM_A_%s"), Mesh, Mesh)); if (!M || !Main->GetSkeletalMeshAsset()) return;
	auto* C = NewObject<UStaticMeshComponent>(GetOwner()); C->SetStaticMesh(M); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Main, Bone); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetOwnerNoSee(bNoSee);
	// At is in the space of the rest pose; the bone carries it from there
	C->SetRelativeTransform(FTransform(At.ToMatrixWithScale() * Main->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Bone).Inverse())); C->RegisterComponent(); Parts.Add(C);
}
void UShopBody::SetOwnerNoSee(bool b) { bNoSee = b; for (USceneComponent* C : Parts) if (auto* P = Cast<UPrimitiveComponent>(C)) P->SetOwnerNoSee(b); }

void UShopBody::Dress(USkeletalMeshComponent* Main, const FLook& L)
{
	for (USceneComponent* C : Parts) if (C) C->DestroyComponent(); Parts.Reset(); if (!Main) return;
	const TCHAR* G = L.bFemale ? TEXT("F") : TEXT("M"); const FString Body = FString::Printf(TEXT("SK_%s_Outfit%d"), G, L.Outfit);
	USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Wardrobe/%s.%s"), *Body, *Body)); if (!M) { UE_LOG(LogTemp, Error, TEXT("Missing %s"), *Body); return; }
	Main->EmptyOverrideMaterials(); Main->SetSkeletalMeshAsset(M);
	auto Dyn = [](USkeletalMeshComponent* C, const FString& Slot) -> UMaterialInstanceDynamic* { const int32 I = C->GetMaterialIndex(FName(*Slot)); return I == INDEX_NONE ? nullptr : C->CreateAndSetMaterialInstanceDynamic(I); };
	auto Paint = [](UMaterialInstanceDynamic* D, FLinearColor C) { if (D) { D->SetScalarParameterValue("UseTint", 1); D->SetVectorParameterValue("Tint", C); } };
	UMaterialInstanceDynamic* Skin = Dyn(Main, FString::Printf(TEXT("M_%s_Skin"), G));
	if (Skin) { const FString T = FString::Printf(TEXT("T_%s_Skin%d_D"), G, L.Skin); if (UTexture* X = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Wardrobe/Textures/%s.%s"), *T, *T))) Skin->SetTextureParameterValue("D", X); }
	if (L.Tint) Paint(Dyn(Main, FString::Printf(TEXT("M_%s_Cloth%da"), G, L.Outfit)), Look::Tint(L.Tint));
	Paint(Dyn(Main, FString::Printf(TEXT("M_%s_Brows"), G)), Look::HairColor(L.HairColor) * .6f);
	if (auto* E = Dyn(Main, FString::Printf(TEXT("M_%s_Eyes"), G))) { E->SetScalarParameterValue("UseTint", .75f); E->SetVectorParameterValue("Tint", FLinearColor(1, .94f, .88f)); }	// the painted iris is far too red up close
	if (L.Hair < Look::Hairs - 1)	// under a hat only the hair below the brim is worn
		if (USkeletalMeshComponent* H = Wear(Main, FString::Printf(TEXT("SK_%s_Hair%d%s"), G, L.Hair, L.Hat ? TEXT("h") : TEXT("")))) Paint(Dyn(H, FString::Printf(TEXT("M_%s_Hair"), G)), Look::HairColor(L.HairColor));
	if (L.Hat == 1 || L.Hat == 2) Wear(Main, FString::Printf(TEXT("SK_%s_Hat%d"), G, L.Hat - 1));

	const TSharedPtr<FJsonObject>& W = Wardrobe(L.bFemale); FVector P, N; auto UE = [](FVector V) { return FVector(V.X, -V.Y, V.Z); };
	auto At = [&](const TCHAR* S) { return Numbers(W, TEXT("pierce"), S, TEXT("p"), P) && Numbers(W, TEXT("pierce"), S, TEXT("n"), N); };
	if (L.bGlasses && At(TEXT("eyes"))) Pin(Main, TEXT("Glasses"), "head", FTransform(FQuat::Identity, UE(P) * 100, FVector(N.X / .031f)));
	if (L.bChoker && At(TEXT("neckring"))) Pin(Main, TEXT("Choker"), "neck_01", FTransform(FQuat(FVector(1, 0, 0), -.22f), UE(P) * 100, FVector(N.X / .056f)));
	if (L.Hat == 3 && At(TEXT("crown"))) { const float Z = N.Z + .055f; Pin(Main, TEXT("Beanie"), "head", FTransform(FQuat::Identity, FVector(P.X, -P.Y, Z) * 100, FVector((N.X + .016f) / .1f, (N.Y + .016f) / .1f, (P.Z - Z + .018f) / .135f))); }
	for (const FBodyMark& K : L.Marks) if (K.Kind == 2 && K.Spot < Look::PierceSpots) Jewel(Main, L.bFemale, K.Spot, K.What);
	SkinM = Skin; DrawTattoos(L);
}
/** All tattoos of one body share a texture, one square each; the skin material knows where each square belongs. */
void UShopBody::DrawTattoos(const FLook& L, int32 LiveSpot, uint8 LiveInk)
{
	Live.Reset(); if (!SkinM || GetNetMode() == NM_DedicatedServer) return;
	TArray<const FBodyMark*> Ms; for (const FBodyMark& M : L.Marks) if (M.Kind == 1 && M.Spot != LiveSpot && M.Fade < 250 && Ink::Spot(L.bFemale, M.Spot).Ok()) Ms.Add(&M);
	const int32 Num = Ms.Num() + (LiveSpot >= 0), S = LiveSpot >= 0 || Num <= 2 ? 1024 : 512; if (!Num) { SkinM->SetVectorParameterValue("TatGrid", FLinearColor(1, 1, 0)); return; }
	const int32 Cols = Num <= 1 ? 1 : Num <= 4 ? 2 : 4, Rows = FMath::DivideAndRoundUp(Num, Cols), W = Cols * S, H = Rows * S; TArray<FColor> Px; Px.SetNumZeroed(W * H);
	for (int32 k = 0; k < Num; ++k)
	{
		const bool bLive = k == Ms.Num(); const int32 Spot = bLive ? LiveSpot : Ms[k]->Spot; const FIntPoint At(k % Cols * S, k / Cols * S); auto C = MakeShared<FInkCanvas>(S, Shop::InkColor(bLive ? LiveInk : Ms[k]->Ink));
		if (bLive) { Live = C; LiveAt = At; } else FInkCanvas::Finished(*C, *Ms[k]); C->Compose(FIntRect(0, 0, S, S), &Px[At.Y * W + At.X], W); C->Dirty = FIntRect();
		const FSpotMap& M = Ink::Spot(L.bFemale, Spot); const float Det = M.X.X * M.Y.Y - M.X.Y * M.Y.X;	// texture position -> design square
		SkinM->SetVectorParameterValue(*FString::Printf(TEXT("TatC%d"), k), FLinearColor(M.C.X, M.C.Y, M.Y.Y / Det)); SkinM->SetVectorParameterValue(*FString::Printf(TEXT("TatM%d"), k), FLinearColor(-M.Y.X / Det, -M.X.Y / Det, M.X.X / Det));
	}
	UTexture2D* T = NewObject<UTexture2D>(GetTransientPackage(), NAME_None, RF_Transient); auto* D = new FTexturePlatformData(); D->SizeX = W; D->SizeY = H; D->SetNumSlices(1); D->PixelFormat = PF_B8G8R8A8; T->SetPlatformData(D); T->SRGB = true; T->NeverStream = true; T->Filter = TF_Trilinear; T->AddressX = T->AddressY = TA_Clamp;
	for (int32 w = W, h = H; ; )
	{
		auto* Mip = new FTexture2DMipMap(w, h, 1); D->Mips.Add(Mip); Mip->BulkData.Lock(LOCK_READ_WRITE); FMemory::Memcpy(Mip->BulkData.Realloc(w * h * 4), Px.GetData(), w * h * 4); Mip->BulkData.Unlock();
		if (LiveSpot >= 0 || w <= Cols * 16) break;		// a square being painted has no smaller versions that could go stale
		const int32 w2 = w / 2, h2 = h / 2; TArray<FColor> Q; Q.SetNumUninitialized(w2 * h2);
		for (int32 y = 0; y < h2; ++y) for (int32 x = 0; x < w2; ++x)
		{
			const FColor P[4] = {Px[2 * y * w + 2 * x], Px[2 * y * w + 2 * x + 1], Px[(2 * y + 1) * w + 2 * x], Px[(2 * y + 1) * w + 2 * x + 1]}; int32 A = 0, R = 0, G = 0, B = 0; for (const FColor& c : P) { A += c.A; R += c.R * c.A; G += c.G * c.A; B += c.B * c.A; }
			Q[y * w2 + x] = A ? FColor(R / A, G / A, B / A, (A + 2) / 4) : P[0];
		}
		Px = MoveTemp(Q); w = w2; h = h2;
	}
	T->UpdateResource(); InkMap = T; SkinM->SetTextureParameterValue("Tattoo", T); SkinM->SetVectorParameterValue("TatGrid", FLinearColor(Cols, Rows, Num));
}
FInkCanvas* UShopBody::Work(const FLook& L, int32 Spot, uint8 InkI) { DrawTattoos(L, Spot, InkI); return Live.Get(); }
void UShopBody::EndWork(const FLook& L) { DrawTattoos(L); }
void UShopBody::Push()
{
	if (!Live || !InkMap || Live->Dirty.Area() <= 0) return; const FIntRect R = Live->Dirty; Live->Dirty = FIntRect();
	FColor* Px = new FColor[R.Area()]; Live->Compose(R, Px, R.Width()); auto* Reg = new FUpdateTextureRegion2D(LiveAt.X + R.Min.X, LiveAt.Y + R.Min.Y, 0, 0, R.Width(), R.Height());
	InkMap->UpdateTextureRegions(0, 1, Reg, R.Width() * 4, 4, (uint8*)Px, [Px](uint8*, const FUpdateTextureRegion2D* Q) { delete[] Px; delete Q; });
}
void UShopBody::Jewel(USkeletalMeshComponent* Main, bool bF, int32 Spot, int32 What)
{
	static const TCHAR* Mesh[] = {TEXT("Stud"), TEXT("Ring"), TEXT("Barbell"), TEXT("Septum")}; FVector P, N; if (!Main || !Numbers(Wardrobe(bF), TEXT("pierce"), PrcSpot[Spot], TEXT("p"), P) || !Numbers(Wardrobe(bF), TEXT("pierce"), PrcSpot[Spot], TEXT("n"), N)) return;
	FVector Out = FVector(N.X, -N.Y, N.Z).GetSafeNormal(); if (Spot == 0) Out = FVector(.8f, .6f, 0);		// the nostril's surface curls under
	Pin(Main, Mesh[What % Look::Jewels], "head", FTransform(FRotationMatrix::MakeFromYZ(Out, FVector::UpVector).ToQuat(), FVector(P.X, -P.Y, P.Z) * 100, FVector(1.25f)));
}
bool UShopBody::PiercePoint(bool bF, int32 I, FVector& P, FVector& N)
{
	if (I < 0 || I >= Look::PierceSpots || !Numbers(Wardrobe(bF), TEXT("pierce"), PrcSpot[I], TEXT("p"), P) || !Numbers(Wardrobe(bF), TEXT("pierce"), PrcSpot[I], TEXT("n"), N)) return false;
	P = FVector(P.X, -P.Y, P.Z) * 100; N = FVector(N.X, -N.Y, N.Z).GetSafeNormal(); if (I == 0) N = FVector(.62f, .75f, .1f).GetSafeNormal(); if (I == 3) N = FVector(.35f, .93f, 0).GetSafeNormal(); return true;		// the lip and the side of the nose curl away
}

// ------------------------------------------------------------------ creator stage
ALookPreview::ALookPreview()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>("Mesh"); Mesh->SetupAttachment(RootComponent); Mesh->SetRelativeRotation(FRotator(0, -90, 0)); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body = CreateDefaultSubobject<UShopBody>("Body");
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera"); Camera->SetupAttachment(RootComponent); Camera->SetRelativeLocationAndRotation(Goal, FRotator(0, 180, 0)); Camera->SetFieldOfView(38);
	FPostProcessSettings& P = Camera->PostProcessSettings; P.bOverride_AutoExposureMinBrightness = P.bOverride_AutoExposureMaxBrightness = P.bOverride_VignetteIntensity = true; P.AutoExposureMinBrightness = P.AutoExposureMaxBrightness = 2.6f; P.VignetteIntensity = .4f;
	auto Light = [&](const TCHAR* N, FVector At, float I, FLinearColor C) { auto* L = CreateDefaultSubobject<URectLightComponent>(N); L->SetupAttachment(RootComponent); L->SetRelativeLocationAndRotation(At, (FVector(0, 0, 110) - At).Rotation()); L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(I); L->SetLightColor(C); L->SetSourceWidth(120); L->SetSourceHeight(120); L->SetAttenuationRadius(900); };
	Light(TEXT("Key"), FVector(260, 190, 240), 420, FLinearColor(1, .9f, .8f)); Light(TEXT("Fill"), FVector(260, -240, 130), 150, FLinearColor(.7f, .82f, 1)); Light(TEXT("RimA"), FVector(-160, 190, 210), 380, FLinearColor(1, .12f, .42f)); Light(TEXT("RimB"), FVector(-160, -190, 210), 380, FLinearColor(.15f, .6f, 1));
	for (int32 i = 0; i < 2; ++i)	// floor and back wall
	{
		auto* S = CreateDefaultSubobject<UStaticMeshComponent>(i ? TEXT("Wall") : TEXT("Floor")); S->SetupAttachment(RootComponent); S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		S->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); S->SetRelativeLocation(i ? FVector(-260, 0, 300) : FVector(0, 0, -5)); S->SetRelativeScale3D(i ? FVector(.1f, 20, 7) : FVector(20, 20, .1f));
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, i ? TEXT("/Game/Materials/MI_Plaster.MI_Plaster") : TEXT("/Game/Materials/MI_Charcoal.MI_Charcoal"))) S->SetMaterial(0, M);
	}
}
void ALookPreview::Show(const FLook& L) { bFemale = L.bFemale; Body->Dress(Mesh, L); if (UAnimSequence* A = UShopBody::Anim(L, 0)) Mesh->PlayAnimation(A, true); Face(bClose); }
void ALookPreview::Turn(float Yaw) { Mesh->SetRelativeRotation(FRotator(0, -90 + Yaw, 0)); }
void ALookPreview::Face(bool b) { bClose = b; const float H = bFemale ? 154 : 167; Goal = b ? FVector(150, -27, H) : FVector(500, -95, 92); }
void ALookPreview::Tick(float Dt) { Super::Tick(Dt); Camera->SetRelativeLocation(FMath::VInterpTo(Camera->GetRelativeLocation(), Goal, Dt, 6)); }

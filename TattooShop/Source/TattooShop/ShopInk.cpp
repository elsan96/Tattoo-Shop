#include "ShopInk.h"
#include "Camera/CameraComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static const TCHAR* SpotKey[Look::TattooSpots] = {TEXT("arm_l"), TEXT("arm_r"), TEXT("hand_l"), TEXT("hand_r"), TEXT("neck"), TEXT("upper_l"), TEXT("upper_r"), TEXT("calf_l"), TEXT("calf_r")};
namespace Ink
{
const FSpotMap& Spot(bool bF, int32 I)
{
	static TArray<FSpotMap> All[2]; static const FSpotMap None; TArray<FSpotMap>& A = All[bF];
	if (A.IsEmpty())
	{
		A.SetNum(Look::TattooSpots); FString Raw; TSharedPtr<FJsonObject> Root; const FString Path = FPaths::ProjectContentDir() / (bF ? TEXT("Data/tattoo_spots_F.json") : TEXT("Data/tattoo_spots_M.json"));
		if (!FFileHelper::LoadFileToString(Raw, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw), Root) || !Root) { UE_LOG(LogTemp, Error, TEXT("Missing or unreadable %s"), *Path); }
		else for (int32 s = 0; s < A.Num(); ++s)
		{
			const TSharedPtr<FJsonObject>* O; if (!Root->TryGetObjectField(SpotKey[s], O)) continue; FSpotMap& M = A[s];
			auto Two = [&](const TCHAR* K) { const auto& V = (*O)->GetArrayField(K); return FVector2f(V[0]->AsNumber(), V[1]->AsNumber()); };
			const FVector2f C = Two(TEXT("c")), X = Two(TEXT("x")), Y = Two(TEXT("y")); M.C = FVector2f(C.X, 1 - C.Y); M.X = FVector2f(X.X, -X.Y); M.Y = FVector2f(-Y.X, Y.Y);	// texture rows and design rows both run down here
			M.Half = (*O)->GetNumberField(TEXT("half")) * 100; for (const auto& V : (*O)->GetArrayField(TEXT("bare"))) M.Bare.Add((int32)V->AsNumber());
			for (const auto& V : (*O)->GetArrayField(TEXT("verts"))) { const auto& Q = V->AsArray(); FSpotMap::FVert& W = M.Verts.AddDefaulted_GetRef(); W.P = FVector(Q[0]->AsNumber(), -Q[1]->AsNumber(), Q[2]->AsNumber()) * 100; for (const auto& B : Q[3]->AsArray()) W.W.Add({FName(*B->AsArray()[0]->AsString()), (float)B->AsArray()[1]->AsNumber()}); }
			const auto& P = (*O)->GetArrayField(TEXT("pts")); M.Points.SetNum(P.Num());
			for (int32 i = 0; i < P.Num(); ++i) { const auto& Q = P[i]->AsArray(); FSpotMap::FPoint& W = M.Points[(N - 1 - i / N) * N + i % N]; for (int32 k = 0; k < 3; ++k) W.I[k] = (int32)Q[k]->AsNumber(); W.B1 = Q[3]->AsNumber(); W.B2 = Q[4]->AsNumber(); }
		}
	}
	return A.IsValidIndex(I) ? A[I] : None;
}
bool Bare(const FLook& L, int32 I)
{
	const FSpotMap& M = Spot(L.bFemale, I); if (!M.Ok() || !M.Bare.Contains(L.Outfit)) return false;
	return I != 4 || (!L.bChoker && !Look::LongHair(L));
}
static void Thin(const TArray<FVector2f>& P, int32 A, int32 B, float E, TArray<FVector2f>& Out)
{
	const FVector2f D = P[B] - P[A]; const float L = D.Size(); float Best = E; int32 K = -1;
	for (int32 i = A + 1; i < B; ++i) { const FVector2f Q = P[i] - P[A]; const float T = L > 1e-5f ? FMath::Clamp((Q | D) / (L * L), 0.f, 1.f) : 0; const float R = (Q - D * T).Size(); if (R > Best) { Best = R; K = i; } }
	if (K < 0) { Out.Add(P[B]); return; } Thin(P, A, K, E, Out); Thin(P, K, B, E, Out);
}
TArray<uint32> Pack(const FInkLines& Lines)
{
	TArray<uint32> D; auto Q = [](float V) { return (uint32)FMath::Clamp(FMath::RoundToInt((V + 1.2f) * 10000), 0, 24000); };
	for (float E = .004f; E < .2f; E *= 1.5f)		// long work is simplified a little more, never cut off
	{
		D.Reset(); for (const auto& L : Lines) if (L.Num()) { TArray<FVector2f> T = {L[0]}; if (L.Num() > 1) Thin(L, 0, L.Num() - 1, E, T); if (T.Num() == 1) T.Add(FVector2f(L[0])); for (int32 i = 0; i < T.Num(); ++i) D.Add(Q(T[i].X) | Q(T[i].Y) << 15 | (i ? 0u : 1u << 31)); }
		if (D.Num() <= MaxPoints) return D;
	}
	D.SetNum(MaxPoints); return D;
}
FInkLines Unpack(const TArray<uint32>& Data)
{
	FInkLines L; for (uint32 V : Data) { if (V >> 31 || L.IsEmpty()) L.AddDefaulted(); L.Last().Add(FVector2f((V & 32767) / 10000.f - 1.2f, (V >> 15 & 32767) / 10000.f - 1.2f)); } return L;
}
FInkLines Shape(const FBodyMark& M)
{
	if (M.Lines.Num()) return Unpack(M.Lines);
	const float Wob = .004f + FMath::Max(0.f, .9f - M.Quality / 100.f) * .10f; FInkLines L; int32 k = 0;
	for (const auto& S : Shop::Designs()[M.What % Shop::Designs().Num()].Strokes)
	{
		TArray<FVector2f>& O = L.AddDefaulted_GetRef(); float A = 0;
		for (int32 i = 0; i + 1 < S.Num(); ++i) { const float Len = (S[i + 1] - S[i]).Size(); const int32 C = FMath::Max(1, FMath::CeilToInt(Len / .04f)); for (int32 j = 0; j < C; ++j) { const float T = A + Len * j / C; O.Add(FMath::Lerp(S[i], S[i + 1], (float)j / C) + FVector2f(FMath::Sin(T * 7.3f + k) + .6f * FMath::Sin(T * 17.f), FMath::Cos(T * 6.1f + k * 2) + .6f * FMath::Sin(T * 13.f + 1)) * Wob * .6f); } A += Len; }
		if (S.Num()) O.Add(S.Last()); ++k;
	}
	return L;
}
}

// ------------------------------------------------------------------ painting
FInkCanvas::FInkCanvas(int32 S, FLinearColor C) : Size(S) { InkA.SetNumZeroed(S * S); RedA.SetNumZeroed(S * S); StencilA.SetNumZeroed(S * S); const FColor G = C.ToFColorSRGB(); Ink3 = FVector3f(G.R, G.G, G.B); Dirty = FIntRect(0, 0, S, S); }
FIntRect FInkCanvas::Around(FVector2f P, float R) const { FIntRect Q(FMath::FloorToInt(At(P.X - R)), FMath::FloorToInt(At(P.Y - R)), FMath::CeilToInt(At(P.X + R)) + 1, FMath::CeilToInt(At(P.Y + R)) + 1); Q.Clip(FIntRect(0, 0, Size, Size)); return Q; }
void FInkCanvas::Clear(TArray<uint8>& P, const FIntRect& R) { for (int32 y = R.Min.Y; y < R.Max.Y; ++y) FMemory::Memzero(&P[y * Size + R.Min.X], FMath::Max(0, R.Width())); }
void FInkCanvas::Line(TArray<uint8>& Plane, FVector2f A, FVector2f B, float R, float Soft, float Strength)
{
	const FVector2f a(At(A.X), At(A.Y)), b(At(B.X), At(B.Y)), D = b - a; const float K = Size * .5f / Ink::Edge, r = R * K, s = FMath::Max(Soft * K, .7f), E = r + s, L2 = FMath::Max(D.SizeSquared(), 1e-6f);
	FIntRect Q(FMath::FloorToInt(FMath::Min(a.X, b.X) - E), FMath::FloorToInt(FMath::Min(a.Y, b.Y) - E), FMath::CeilToInt(FMath::Max(a.X, b.X) + E) + 1, FMath::CeilToInt(FMath::Max(a.Y, b.Y) + E) + 1); Q.Clip(FIntRect(0, 0, Size, Size)); if (Q.Width() <= 0 || Q.Height() <= 0) return;
	for (int32 y = Q.Min.Y; y < Q.Max.Y; ++y) for (int32 x = Q.Min.X; x < Q.Max.X; ++x)
	{
		const FVector2f P(x + .5f - a.X, y + .5f - a.Y); const float T = FMath::Clamp((P | D) / L2, 0.f, 1.f), d = (P - D * T).Size(); if (d >= E) continue;
		const uint8 V = (uint8)(255 * Strength * (d <= r ? 1 : 1 - (d - r) / s)); uint8& O = Plane[y * Size + x]; O = FMath::Max(O, V);
	}
	if (Dirty.Area() <= 0) Dirty = Q; else Dirty.Union(Q);
}
void FInkCanvas::Burn(FVector2f P, float R, float Amount)
{
	const FIntRect Q = Around(P, R); if (Q.Width() <= 0 || Q.Height() <= 0) return; const FVector2f C(At(P.X), At(P.Y)); const float K = R * Size * .5f / Ink::Edge;
	for (int32 y = Q.Min.Y; y < Q.Max.Y; ++y) for (int32 x = Q.Min.X; x < Q.Max.X; ++x)
	{
		const float d = (FVector2f(x + .5f, y + .5f) - C).Size() / K; if (d >= 1) continue; const float F = FMath::Min(1.f, (1 - d) * 4); uint8 &I = InkA[y * Size + x], &r = RedA[y * Size + x];
		I = (uint8)FMath::Max(0.f, I - Amount * 255 * F); r = (uint8)FMath::Min(150.f, r + Amount * 45 * F);
	}
	if (Dirty.Area() <= 0) Dirty = Q; else Dirty.Union(Q);
}
void FInkCanvas::Compose(const FIntRect& R, FColor* Out, int32 Pitch) const
{
	static const FVector3f RedC(178, 62, 52), StC(104, 62, 178);
	for (int32 y = R.Min.Y; y < R.Max.Y; ++y) for (int32 x = R.Min.X; x < R.Max.X; ++x)
	{
		const int32 i = y * Size + x; const float r = RedA[i] / 255.f * .42f, s = StencilA[i] / 255.f * .72f, k = InkA[i] / 255.f * .95f; FColor& O = Out[(y - R.Min.Y) * Pitch + x - R.Min.X];
		if (r + s + k <= 0) { O = FColor(Ink3.X, Ink3.Y, Ink3.Z, 0); continue; }
		FVector3f C = RedC * r; float A = r; C = C * (1 - s) + StC * s; A = A * (1 - s) + s; C = C * (1 - k) + Ink3 * k; A = A * (1 - k) + k; C /= A; O = FColor((uint8)C.X, (uint8)C.Y, (uint8)C.Z, (uint8)(A * 255));
	}
}
void FInkCanvas::Finished(FInkCanvas& C, const FBodyMark& M)
{
	const float Left = 1 - M.Fade / 255.f;
	for (const auto& L : Ink::Shape(M)) for (int32 i = 1; i < L.Num(); ++i) { C.Line(C.InkA, L[i - 1], L[i], Ink::LineR, .008f, Left); if (M.bFresh) C.Line(C.RedA, L[i - 1], L[i], Ink::LineR, .07f, .75f); }
}

// ------------------------------------------------------------------ the artist's view
AInkStage::AInkStage()
{
	PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostUpdateWork; RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera"); Camera->SetupAttachment(RootComponent); Camera->SetFieldOfView(Fov);
	FPostProcessSettings& P = Camera->PostProcessSettings; P.bOverride_MotionBlurAmount = P.bOverride_VignetteIntensity = true; P.MotionBlurAmount = 0; P.VignetteIntensity = .55f; P.bOverride_AutoExposureBias = true; P.AutoExposureBias = -.5f;
	Lamp = CreateDefaultSubobject<USpotLightComponent>("Lamp"); Lamp->SetupAttachment(RootComponent); Lamp->SetIntensityUnits(ELightUnits::Lumens); Lamp->SetIntensity(20); Lamp->SetLightColor(FLinearColor(1, .95f, .88f)); Lamp->SetAttenuationRadius(160); Lamp->SetInnerConeAngle(18); Lamp->SetOuterConeAngle(38); Lamp->SetSourceRadius(4); Lamp->SetSpecularScale(.2f);
	Tool = CreateDefaultSubobject<UStaticMeshComponent>("Tool"); Tool->SetupAttachment(RootComponent); Tool->SetMobility(EComponentMobility::Movable); Tool->SetCollisionEnabled(ECollisionEnabled::NoCollision); Tool->SetVisibility(false); Tool->SetCastShadow(false);	// its shadow would lie right on the work
}
static bool Chair(const UPrimitiveComponent* C) { const auto* M = Cast<UStaticMeshComponent>(C); return M && M->GetStaticMesh() && M->GetStaticMesh()->GetName() == TEXT("SM_TattooChair"); }
bool AInkStage::Open(USkeletalMeshComponent* On, const FLook& L, EService Sv, int32 Spot)
{
	Target = On; Service = Sv; if (!On || !On->GetSkeletalMeshAsset()) return false; Grid.SetNum(Ink::N * Ink::N); const USkeletalMesh* M = On->GetSkeletalMeshAsset();
	auto Need = [&](FName B) { if (!RefInv.Contains(B)) RefInv.Add(B, M->GetComposedRefPoseMatrix(B).Inverse()); };
	if (Sv == EService::Piercing) { if (!UShopBody::PiercePoint(L.bFemale, Spot, HeadP, HeadN)) return false; Need("head"); Half = 1.5f; Show = 5.2f; Lamp->SetIntensity(2); Camera->PostProcessSettings.AutoExposureBias = -1.5f; }
	else { Map = &Ink::Spot(L.bFemale, Spot); if (!Map->Ok()) return false; Half = Map->Half; Show = Half * 1.42f; for (const auto& V : Map->Verts) for (const auto& W : V.W) Need(W.Key); }
	const TCHAR* T = Sv == EService::Piercing ? TEXT("PiercingTool") : TEXT("TattooMachine"); if (Sv != EService::Laser) Tool->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Meshes/SM_%s.SM_%s"), T, T)));
	On->bPauseAnims = true; Refresh();
	Clear();
	// look past an armrest or a table if there is one in the way
	int32 Best = 99; FVector2f At = FVector2f::ZeroVector; TArray<FVector2f> Try; for (float x : {0.f, 20.f, -20.f, 38.f, -38.f, 55.f, -55.f}) for (float y : {0.f, 20.f, -20.f, 38.f, -38.f}) Try.Add(FVector2f(x, y)); Try.StableSort([](const FVector2f& A, const FVector2f& B) { return A.SizeSquared() < B.SizeSquared(); });
	for (const FVector2f& A : Try) { Turn = A; Refresh(); const int32 N = Blocked(On->GetOwner()); if (N < Best) { Best = N; At = A; } if (!N) break; }
	Turn = At; Refresh(); if (Best) { Blocked(On->GetOwner()); for (UPrimitiveComponent* C : InWay) if (!Gone.Contains(C)) { Gone.Add(C); C->SetVisibility(false); } } return true;
}
void AInkStage::Clear()
{
	UMaterialInterface* None = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Hidden.M_Hidden")); if (!None) return;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		auto* M = It->FindComponentByClass<UStaticMeshComponent>(); if (!Chair(M) || FVector::Dist2D(M->GetComponentLocation(), Center) > 130) continue;
		for (int32 i = 0; i < M->GetNumMaterials(); ++i) { UMaterialInterface* X = M->GetMaterial(i); if (X && (X->GetName().Contains(TEXT("RedLeather")) || X->GetName().Contains(TEXT("Steel")))) { Slots.Add({M, i}); Were.Add(X); M->SetMaterial(i, None); } }
	}
}
void AInkStage::Restore()
{
	for (int32 i = 0; i < Slots.Num(); ++i) if (Slots[i].Key.IsValid()) Slots[i].Key->SetMaterial(Slots[i].Value, Were[i]); Slots.Reset(); Were.Reset();
	for (UPrimitiveComponent* C : Gone) if (IsValid(C)) C->SetVisibility(true); Gone.Reset();
}
int32 AInkStage::Blocked(const AActor* Client) const
{
	int32 Hidden = 0; InWay.Reset(); const FVector Eye = Camera->GetComponentLocation();
	for (int32 k = 0; k < 9; ++k)
	{
		FVector Nr; const FVector P = Surface(FVector2f(k % 3 - 1, k / 3 - 1) * (Service == EService::Piercing ? .3f : .85f), &Nr); if (Service != EService::Piercing && (Nr | (Eye - P).GetSafeNormal()) < .12f) { ++Hidden; continue; }		// turned away
		FHitResult H; FCollisionQueryParams Q; Q.bTraceComplex = true; Q.AddIgnoredActor(this); Q.AddIgnoredActor(Client);
		for (int32 i = 0; i < 5 && GetWorld()->LineTraceSingleByChannel(H, P + Nr * .5f, Eye, ECC_Visibility, Q); ++i)
		{
			if (!H.GetActor()) break; if (H.Component.IsValid() && H.Component->IsVisible() && !H.Component->IsA<UShapeComponent>() && !Chair(H.Component.Get())) { ++Hidden; if (H.Component->IsA<UStaticMeshComponent>()) InWay.AddUnique(H.Component.Get()); break; } Q.AddIgnoredActor(H.GetActor());
		}
	}
	return Hidden;
}
void AInkStage::EndPlay(const EEndPlayReason::Type R) { Restore(); if (IsValid(Target)) Target->bPauseAnims = false; Super::EndPlay(R); }
void AInkStage::Orbit(FVector2f D) { Turn.X = FMath::Clamp(Turn.X + D.X, -60.f, 60.f); Turn.Y = FMath::Clamp(Turn.Y + D.Y, -45.f, 45.f); }
void AInkStage::Zoom(float D) { Near = FMath::Clamp(Near - D * .08f, .74f, 1.3f); }
FVector2f AInkStage::Project(const FVector& W, const FTransform& Cam, bool& bFront) const
{
	const FVector L = Cam.InverseTransformPositionNoScale(W); bFront = L.X > .1f; const float K = FMath::Tan(FMath::DegreesToRadians(Fov / 2)) / Aspect * FMath::Max(L.X, .1f); return FVector2f(L.Y / K, -L.Z / K);
}
void AInkStage::Refresh()
{
	if (!IsValid(Target) || !Target->GetSkeletalMeshAsset() || Grid.IsEmpty()) return; constexpr int32 N = Ink::N; const float Step = 2 * Ink::Edge / (N - 1);
	TMap<FName, FMatrix> Skin; for (const auto& B : RefInv) Skin.Add(B.Key, B.Value * Target->GetSocketTransform(B.Key).ToMatrixWithScale());
	if (Service == EService::Piercing)
	{
		const FMatrix& M = Skin.FindChecked("head"); const FVector C = M.TransformPosition(HeadP), O = M.TransformVector(HeadN).GetSafeNormal(), U0 = M.TransformVector(FVector::UpVector), U = (U0 - O * (U0 | O)).GetSafeNormal(), S = O ^ U;
		for (int32 i = 0; i < Grid.Num(); ++i) { Grid[i].W = C + (S * (-Ink::Edge + Step * (i % N)) - U * (-Ink::Edge + Step * (i / N))) * Half + O * .1f; Grid[i].N = O; }
	}
	else if (Map)
	{
		TArray<FVector> V; V.Reserve(Map->Verts.Num()); for (const auto& X : Map->Verts) { FVector P = FVector::ZeroVector; for (const auto& W : X.W) P += FVector(Skin.FindChecked(W.Key).TransformPosition(X.P)) * W.Value; V.Add(P); }
		for (int32 i = 0; i < Grid.Num(); ++i) { const auto& P = Map->Points[i]; Grid[i].W = V[P.I[0]] * (1 - P.B1 - P.B2) + V[P.I[1]] * P.B1 + V[P.I[2]] * P.B2; }
		for (int32 y = 0; y < N; ++y) for (int32 x = 0; x < N; ++x) { const FVector A = Grid[y * N + FMath::Min(x + 1, N - 1)].W - Grid[y * N + FMath::Max(x - 1, 0)].W, B = Grid[FMath::Min(y + 1, N - 1) * N + x].W - Grid[FMath::Max(y - 1, 0) * N + x].W; Grid[y * N + x].N = (A ^ B).GetSafeNormal(); }
	}
	const int32 Mid = N / 2 * N + N / 2; Center = Grid[Mid].W; Up = (Grid[Mid - 6 * N].W - Grid[Mid + 6 * N].W).GetSafeNormal(); const FVector Right = (Grid[Mid + 4].W - Grid[Mid - 4].W).GetSafeNormal();
	Out = (Up ^ Right).GetSafeNormal(); FVector Sum = FVector::ZeroVector; for (const FNode& G : Grid) Sum += G.N; if ((Sum | Out) < 0) for (FNode& G : Grid) G.N = -G.N;
	// the design has to read left to right for someone looking at the skin, so the way out follows from right and up
	FVector D = Out.RotateAngleAxis(-Turn.X, Up); const FVector Side = Up ^ D; D = D.RotateAngleAxis(-Turn.Y, Side); const FVector U = Up.RotateAngleAxis(-Turn.Y, Side);
	Pull = bBack ? FMath::FInterpTo(Pull, 1.f, GetWorld()->GetDeltaSeconds(), 2.2f) : 0; const float Dist = Show * Near * (1 + Pull * 1.6f) / (FMath::Tan(FMath::DegreesToRadians(Fov / 2)) / Aspect);
	const FTransform Cam(FRotationMatrix::MakeFromXZ(-D, U).ToQuat(), Center + D * Dist); Camera->SetWorldTransform(Cam); Camera->SetFieldOfView(Fov);
	const FVector L = Center + (D * .8f + U * .55f - Side * .45f).GetSafeNormal() * 55; Lamp->SetWorldLocationAndRotation(L, (Center - L).Rotation());
	for (FNode& G : Grid) { G.V = Project(G.W, Cam, G.bFront); G.bFront &= (G.N | (Cam.GetLocation() - G.W)) > 0; }
}
FVector AInkStage::Surface(FVector2f P, FVector* Nrm) const
{
	if (Grid.IsEmpty()) return FVector::ZeroVector; constexpr int32 N = Ink::N; const float S = (N - 1) / (2 * Ink::Edge), X = FMath::Clamp((P.X + Ink::Edge) * S, 0.f, N - 1.001f), Y = FMath::Clamp((P.Y + Ink::Edge) * S, 0.f, N - 1.001f); const int32 x = (int32)X, y = (int32)Y; const float u = X - x, v = Y - y;
	const FNode &A = Grid[y * N + x], &B = Grid[y * N + x + 1], &C = Grid[(y + 1) * N + x], &D = Grid[(y + 1) * N + x + 1]; auto Mix = [&](const FVector& a, const FVector& b, const FVector& c, const FVector& d) { return u + v <= 1 ? a + (b - a) * u + (c - a) * v : d + (c - d) * (1 - u) + (b - d) * (1 - v); };
	if (Nrm) *Nrm = Mix(A.N, B.N, C.N, D.N).GetSafeNormal(); return Mix(A.W, B.W, C.W, D.W);
}
FVector2f AInkStage::ToView(FVector2f P) const { bool b; return Project(Surface(P), Camera->GetComponentTransform(), b); }
bool AInkStage::FromView(FVector2f V, FVector2f& P) const
{
	constexpr int32 N = Ink::N; const float Step = 2 * Ink::Edge / (N - 1);
	for (int32 y = 0; y + 1 < N && Grid.Num(); ++y) for (int32 x = 0; x + 1 < N; ++x)
	{
		const FNode* Q[4] = {&Grid[y * N + x], &Grid[y * N + x + 1], &Grid[(y + 1) * N + x], &Grid[(y + 1) * N + x + 1]};
		for (int32 t = 0; t < 2; ++t)
		{
			const FNode &A = *Q[t ? 3 : 0], &B = *Q[t ? 2 : 1], &C = *Q[t ? 1 : 2]; if (!A.bFront || !B.bFront || !C.bFront) continue;
			const FVector2f e = B.V - A.V, f = C.V - A.V, d = V - A.V; const float det = e.X * f.Y - e.Y * f.X; if (FMath::Abs(det) < 1e-9f) continue; const float u = (d.X * f.Y - d.Y * f.X) / det, v = (e.X * d.Y - e.Y * d.X) / det;
			if (u < -1e-3f || v < -1e-3f || u + v > 1.002f) continue; const FVector2f O(-Ink::Edge + Step * (x + t), -Ink::Edge + Step * (y + t)); P = t ? O - FVector2f(u, v) * Step : O + FVector2f(u, v) * Step; return true;
		}
	}
	return false;
}
void AInkStage::HoldTool(FVector2f P, bool bRun, float Pain)
{
	if (!Tool->GetStaticMesh()) return; FVector Nr; FVector W = Surface(P, &Nr); const FTransform Cam = Camera->GetComponentTransform(); const bool bPierce = Service == EService::Piercing;
	const FVector Axis = (Nr * .45f + Cam.GetUnitAxis(EAxis::Y) * .72f + Cam.GetUnitAxis(EAxis::Z) * .42f).GetSafeNormal(); if (bRun && !bPierce) W += Axis * FMath::FRandRange(0.f, .05f); else W += Nr * (bPierce ? .15f : .25f);
	const float S = bPierce ? .55f : .15f * Half;	// the same on the screen for a small place and a large one
	 const FQuat Q = FRotationMatrix::MakeFromZX(Axis, Cam.GetUnitAxis(EAxis::X)).ToQuat(); Tool->SetWorldTransform(FTransform(Q, W + Axis * (bPierce ? 4.0f : 3.5f) * S, FVector(S))); Tool->SetVisibility(true);	// the needle ends 3.5 cm below the machine's origin
}
void AInkStage::HideTool() { Tool->SetVisibility(false); }

#include "ShopTest.h"
#include "ShopOnline.h"
#include "ShopActors.h"
#include "ShopCharacter.h"
#include "ShopGameMode.h"
#include "ShopGameState.h"
#include "ShopTown.h"
#include "ShopInk.h"
#include "ShopMusic.h"
#include "ShopUI.h"
#include "Input/Events.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraActor.h"
#include "Engine/SpotLight.h"
#include "Components/SpotLightComponent.h"
#include "Camera/CameraComponent.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

/** The finished game writes no log, so the results also go into a file. */
static void Say(const FString& X) { UE_LOG(LogTemp, Display, TEXT("%s"), *X); FFileHelper::SaveStringToFile(X + LINE_TERMINATOR, *(FPaths::ProjectSavedDir() / TEXT("ShopTest/result.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append); }
AShopGameMode* AShopTest::M() const { return GetWorld()->GetAuthGameMode<AShopGameMode>(); }
AShopGameState* AShopTest::G() const { return GetWorld()->GetGameState<AShopGameState>(); }
AShopController* AShopTest::PC() const { return Cast<AShopController>(GetWorld()->GetFirstPlayerController()); }
AShopCharacter* AShopTest::Me() const { return Cast<AShopCharacter>(PC()->GetPawn()); }
AShopProp* AShopTest::Prop(const TCHAR* Tag) const { for (TActorIterator<AShopProp> It(GetWorld()); It; ++It) if (It->ShopTag == Tag) return *It; return nullptr; }
void AShopTest::Check(bool b, const FString& W) { b ? ++Passes : ++Fails; Say(FString::Printf(TEXT("TEST %s: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *W)); }
/** In English no Persian letter may be on screen, apart from the button that switches to Persian. */
static void FindPersian(const TSharedRef<SWidget>& W, const FString& Where, int32& Seen, TSet<FString>& Bad)
{
	if (!W->GetVisibility().IsVisible()) return; FString X; const FString Type = W->GetTypeAsString();
	if (Type == TEXT("STextBlock")) X = StaticCastSharedRef<STextBlock>(W)->GetText().ToString(); else if (Type == TEXT("SEditableTextBox")) X = StaticCastSharedRef<SEditableTextBox>(W)->GetText().ToString();
	if (!X.IsEmpty()) { ++Seen; for (TCHAR C : X) if (C >= 0x600 && C <= 0x6FF) { if (X != TEXT("فارسی")) Bad.Add(Where + TEXT(": ") + X); break; } }
	FChildren* K = W->GetAllChildren(); for (int32 i = 0; K && i < K->Num(); ++i) FindPersian(K->GetChildAt(i), Where, Seen, Bad);
}
static int32 TextSeen = 0; static TSet<FString> TextBad;
void AShopTest::Shot(const FString& N) { if (!Shop::bPersian) for (const TSharedRef<SWindow>& W : FSlateApplication::Get().GetTopLevelWindows()) FindPersian(W, N, TextSeen, TextBad); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("ShopTest") / N + TEXT(".png"), true, false); }
void AShopTest::View(float X, float Y, float Yaw, float Pitch) { Me()->TeleportTo(Shop::Pos(X, Y, .92f), FRotator(0, Yaw, 0), false, true); PC()->SetControlRotation(FRotator(Pitch, Yaw, 0)); }
/** Stands in front of a thing like a player would and looks at it; true when the game offers to use it. */
bool AShopTest::Face(AActor* A, float Dist)
{
	if (!A) return false; const FBox B = A->GetComponentsBoundingBox(true); const FVector C = B.GetCenter(), Front = FRotator(0, A->GetActorRotation().Yaw, 0).RotateVector(FVector(0, 1, 0));
	for (float D : {Dist, Dist + 40}) for (float Turn : {0.f, 35.f, -35.f, 90.f, -90.f, 180.f})
	{
		const FVector P = C + FRotator(0, Turn, 0).RotateVector(Front) * D; if (!Me()->TeleportTo(FVector(P.X, P.Y, 93), FRotator::ZeroRotator)) continue;
		PC()->SetControlRotation((C - (Me()->GetActorLocation() + FVector(0, 0, 76))).Rotation()); if (Me()->Focus() == A) return true;
		if (D > Dist && Turn == 180) { FHitResult H; FCollisionQueryParams Q; Q.AddIgnoredActor(Me()); const FVector E = Me()->GetActorLocation() + FVector(0, 0, 76); GetWorld()->LineTraceSingleByChannel(H, E, E + Me()->GetControlRotation().Vector() * 260, ECC_Visibility, Q);
			Say(FString::Printf(TEXT("TESTINFO %s: thing %s, me %s, look %s, asked %s, hit %s"), *A->GetName(), *C.ToCompactString(), *Me()->GetActorLocation().ToCompactString(), *Me()->GetControlRotation().ToCompactString(), *P.ToCompactString(), H.GetActor() ? *H.GetActor()->GetName() : TEXT("nothing"))); }
	}
	return false;
}
void AShopTest::BeginPlay()
{
	Super::BeginPlay(); Began = FPlatformTime::Seconds();
	auto Add = [this](TFunction<float()> F) { Steps.Add(MoveTemp(F)); };
	auto View1 = [this, Add](const TCHAR* N, float X, float Y, float Yaw, float Pitch) { Add([=, this] { View(X, Y, Yaw, Pitch); return 2.5f; }); Add([=, this] { Shot(N); const FVector L = PC()->PlayerCameraManager->GetCameraLocation(); Say(FString::Printf(TEXT("TESTINFO %s: camera %s, turned %s, player %s"), N, *L.ToCompactString(), *PC()->PlayerCameraManager->GetCameraRotation().ToCompactString(), *Me()->GetActorLocation().ToCompactString())); return .4f; }); };
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopTestMusic")))	// needs a run with sound
	{
		auto Mu = [this] { return GetGameInstance()->GetSubsystem<UShopMusic>(); };
		auto Hear = [this, Mu](const TCHAR* N, int32 P) { Say(FString::Printf(TEXT("TESTINFO %s: place %d, menu %.2f, shop %.2f, street %.2f"), N, Mu()->Where(), Mu()->Heard(0), Mu()->Heard(1), Mu()->Heard(2))); Check(Mu()->Where() == P && Mu()->Heard(P) > .95f && Mu()->Heard(P == 1 ? 2 : 1) < .05f, FString::Printf(TEXT("only the right music is heard: %s"), N)); };
		Add([this] { PC()->CloseUI(); View(1.9f, 1.6f, 90, 0); return 5.f; }); Add([=, this] { Hear(TEXT("in the shop"), 1); View(-8, -6.6f, 20, 0); return 4.f; }); Add([=, this] { Hear(TEXT("in the street"), 2); View(1.9f, 1.6f, 90, 0); return 4.f; }); Add([=, this] { Hear(TEXT("back in the shop"), 1); PC()->TogglePause(); return 1.f; }); Add([this] { Shot(TEXT("music_pause")); return .5f; });
		Add([=, this] { PC()->CloseUI(); I0 = Mu()->Song(1); Mu()->ToEnd(1); return 6.f; }); Add([=, this] { Check(Mu()->Song(1) != I0 && Mu()->Heard(1) > .95f, TEXT("when a song ends another one starts")); return .1f; });
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopTrailer")))	// frames for a trailer: a camera of its own, nothing of the interface
	{
		const bool bCrowd = !FParse::Param(FCommandLine::Get(), TEXT("ShopTrailerRest"));	// the rest: without the three scenes that need a full shop
		auto Reel = [this, Add](const FString& N, int32 Count, TFunction<void(float)> F) { Add([=, this] { F((float)FilmAt / Count); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("ShopTest/trailer") / FString::Printf(TEXT("%s_%03d.png"), *N, FilmAt), false, false); if (++FilmAt < Count) return -1.f; FilmAt = 0; return .1f; }); };
		auto Cine = [this](FVector From, FVector To, float Fov, float Stop)	// looks at a point and is sharp there
		{
			if (!FilmCam) FilmCam = GetWorld()->SpawnActor<ACameraActor>(); UCameraComponent* C = FilmCam->GetCameraComponent(); C->bConstrainAspectRatio = false; C->SetFieldOfView(Fov); FilmCam->SetActorLocationAndRotation(From, (To - From).Rotation());
			FPostProcessSettings& P = C->PostProcessSettings; P.bOverride_DepthOfFieldFstop = P.bOverride_DepthOfFieldFocalDistance = P.bOverride_DepthOfFieldSensorWidth = P.bOverride_VignetteIntensity = P.bOverride_MotionBlurAmount = P.bOverride_BloomIntensity = true;
			P.DepthOfFieldFstop = Stop; P.DepthOfFieldFocalDistance = (To - From).Size(); P.DepthOfFieldSensorWidth = 36; P.VignetteIntensity = .6f; P.MotionBlurAmount = .35f; P.BloomIntensity = 1.1f;
			if (PC()->GetViewTarget() != FilmCam) PC()->SetViewTarget(FilmCam);
			for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->IsA<ACustomer>() || (It->IsA<ACharacter>() && *It != Me())) It->SetActorHiddenInGame(FVector::Dist2D(It->GetActorLocation(), From) < 170);
		};
		auto Mix = [](FVector A, FVector B, float T) { return FMath::Lerp(A, B, T); }; auto Pt = [](float X, float Y, float Z) { return Shop::Pos(X, Y, Z); };
		auto Style = [this](std::initializer_list<int32> W) { int32 s = 0; for (int32 I : W) M()->Style(PC(), s++, I); };
		auto Away = [this] { PC()->CloseUI(); Me()->SetActorHiddenInGame(true); View(-11, -19, 0, 0); };
		Add([=, this] { GAreScreenMessagesEnabled = false; PC()->CloseUI(); G()->Money = 200000; G()->Level = 8; for (const FUpgradeDef& U : Shop::Upgrades()) M()->Buy(PC(), U.Id); for (int32& N : G()->Stock) N = FMath::Max(N, 14); Style({5, 6, 6, 4, 0, 1}); G()->Reputation = 4.8f; G()->Event = EDayEvent::None; G()->Clock = 12 * 60; G()->Touch();
			M()->Use(PC(), Me(), Prop(TEXT("door"))); M()->SpawnIn = 0; UGameplayStatics::SetGlobalTimeDilation(this, 3); return bCrowd ? 60.f : 45.f; });
		if (bCrowd) for (int32 k = 0; k < 3; ++k) Add([this] { for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) if (It->State == ECustomerState::AtDesk && !It->Moving()) M()->Use(PC(), Me(), *It); return 25.f; });
		// the busy shop, close to the floor
		const FVector A0 = Pt(2.9f, 3.1f, 1.15f), A1 = Pt(1.7f, 2.95f, 1.3f), AT = Pt(-1.6f, -.6f, 1.05f);
		Add([=, this] { UGameplayStatics::SetGlobalTimeDilation(this, 1); FApp::SetUseFixedTimeStep(true); FApp::SetFixedDeltaTime(1 / 30.); Away(); Cine(A0, AT, 62, 4); return 3.f; });
		if (bCrowd) Reel(TEXT("shop"), 44, [=](float T) { Cine(Mix(A0, A1, T), AT, 62, 4); });
		// the street at night
		const FVector B0 = Pt(-2.6f, -13.2f, .75f), B1 = Pt(-1.7f, -11.4f, .95f), BT = Pt(.4f, -4, 2.3f), C1 = Pt(.4f, -9.4f, 1.6f), C0 = Pt(.4f, -10.6f, 1.6f), CT = Pt(.4f, -4, 2.35f);
		Add([=, this] { G()->Clock = 20.6f * 60; Cine(B0, BT, 58, 2.8f); return 5.f; });
		if (bCrowd) Reel(TEXT("night"), 44, [=](float T) { Cine(Mix(B0, B1, T), BT, 58, 2.8f); });
		Add([=] { Cine(C0, CT, 62, 2.8f); return 2.f; });
		if (bCrowd) Reel(TEXT("title"), 76, [=](float T) { Cine(Mix(C0, C1, T), CT, 62, 2.8f); });
		// four friends in front of their shop
		const FVector D0 = Pt(-.7f, -10.1f, 1.f), D1 = Pt(-.25f, -9.3f, 1.05f), DT = Pt(0, -5.4f, 1.12f);
		Add([=, this] { for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) if (It->GetActorLocation().Y > 420) It->Destroy();
			for (int32 k = 0; k < 4; ++k) { const FTransform At(FRotator(0, 90 + (k - 1.5f) * -9, 0), Pt(-1.2f + k * .8f, -5.4f + (k % 2) * .28f, .92f)); AShopCharacter* F = GetWorld()->SpawnActorDeferred<AShopCharacter>(AShopCharacter::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				FLook L; L.bFemale = k % 2 == 0; L.Skin = (k * 2 + 1) % Look::Skins; L.Outfit = k == 0 ? 3 : k == 1 ? 5 : k == 2 ? 1 : 0; L.Hair = k * 2 + 1; L.HairColor = k == 0 ? 7 : k == 2 ? 8 : k; L.Hat = k == 3 ? 2 : 0; L.bGlasses = k == 1; L.bChoker = k == 0 || k == 2;
				for (int32 i = 0; i < Look::TattooSpots; ++i) { FBodyMark K; K.Kind = 1; K.What = (i * 131 + k * 57) % Shop::Designs().Num(); K.Ink = Shop::ProductIndex(TEXT("InkBlack")); K.Spot = i; K.Quality = 96; L.Marks.Add(K); }
				F->Look = L; F->FinishSpawning(At); Friends.Add(F); }
			auto Film = [&](FVector At, FLinearColor C, float I) { ASpotLight* L = GetWorld()->SpawnActor<ASpotLight>(At, (DT - At).Rotation()); USpotLightComponent* S = Cast<USpotLightComponent>(L->GetLightComponent()); S->SetMobility(EComponentMobility::Movable); S->SetIntensityUnits(ELightUnits::Lumens); S->SetIntensity(I); S->SetLightColor(C); S->SetOuterConeAngle(38); S->SetSourceRadius(25); S->SetAttenuationRadius(900); };
			Film(Pt(-2.4f, -9.6f, 2.6f), FLinearColor(1, .35f, .62f), 2600); Film(Pt(2.4f, -9.4f, 2.4f), FLinearColor(.5f, .82f, 1), 2600);
			Cine(D0, DT, 43, 2.8f); return 1.f; });
		Add([=, this] { for (int32 k = 0; k < Friends.Num(); ++k) Friends[k]->GetMesh()->SetPosition(k * .9f); return 2.5f; });
		Reel(TEXT("friends"), 40, [=](float T) { Cine(Mix(D0, D1, T), DT, 43, 2.8f); });
		// the same room in three moods
		const FVector E0 = Pt(-.2f, 2.9f, 1.35f), E1 = Pt(-.75f, 2.7f, 1.35f), ET = Pt(-4.2f, -1.2f, 1.2f); const TArray<TArray<int32>> Moods = {{0, 0, 0, 0, 0, 0}, {4, 5, 3, 2, 2, 2}, {5, 6, 6, 4, 0, 1}};
		Add([=, this] { for (AShopCharacter* F : Friends) F->Destroy(); Friends.Reset(); for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) { if (It->Station) It->Station->Client = nullptr; It->Destroy(); } for (TActorIterator<AStaff> It(GetWorld()); It; ++It) It->SetActorHiddenInGame(true); G()->Clock = 15 * 60; return 1.f; });
		for (int32 k = 0; k < 3; ++k) { Add([=, this] { int32 s = 0; for (int32 I : Moods[k]) M()->Style(PC(), s++, I); Cine(E0, ET, 66, 5.6f); return 3.f; }); Reel(FString::Printf(TEXT("mood%d"), k), 24, [=](float T) { Cine(Mix(E0, E1, (k + T) / 3), ET, 66, 5.6f); }); }
		// the work itself
		Add([this] { G()->Clock = 14 * 60; PC()->CloseUI(); Me()->SetActorHiddenInGame(false); PC()->SetViewTarget(Me()); Patient(true, EService::Tattoo, 0); return 1.5f; });
		Add([this] { const auto& D = Shop::Designs(); const int32 B = FMath::Max(D.IndexOfByPredicate([](const auto& X) { return X.Name == TEXT("Wolf Head"); }), 0); if (Cust && Bed) { Cust->Design = B; GetGameInstance<UShopGameInstance>()->Settings->Assist = 1; Bed->Artist = Me(); Me()->bWorking = true; Cust->State = ECustomerState::InService; PC()->ClientStart_Implementation(Bed, EService::Tattoo, B, Shop::ProductIndex(TEXT("InkBlack")), 0); } Line = 0; Along = 0; Speed = D[B].Length / 5; Shake = .004f; Sec = 10; bRest = false; return .8f; });
		Add([this] { if (PC()->Work && FilmAt == 0) { PC()->Work->Orbit(FVector2f(-24, 12)); PC()->Work->Zoom(4); } Hand(1 / 30.f); if (++FilmAt < 80) return -1.f; FilmAt = 0; return 0.f; });
		Reel(TEXT("ink"), 44, [this](float) { Hand(1 / 30.f); if (PC()->Work) PC()->Work->Orbit(FVector2f(.45f, -.2f)); });
		Add([this] { Hand(1 / 30.f); if (PC()->Mini && !PC()->Mini->bDone && ++FilmAt < 600) return -1.f; FilmAt = 0; return 0.f; });
		Reel(TEXT("done"), 34, [this](float) { Hand(1 / 30.f); });
		Add([this] { if (PC()->Mini) PC()->Mini->Close(); PC()->CloseUI(); Patient(false, EService::Piercing, 2); return 1.5f; });
		Add([this] { if (Cust && Bed) { Bed->Artist = Me(); Me()->bWorking = true; Cust->State = ECustomerState::InService; PC()->ClientStart_Implementation(Bed, EService::Piercing, 0, 0, 2); } Sec = 10; return 1.f; });
		Reel(TEXT("pierce"), 30, [this](float) { if (PC()->Work) { PC()->Work->Orbit(FVector2f(.5f, 0)); PC()->Work->Zoom(.06f); } });
		Add([this] { if (PC()->Mini) PC()->Mini->Close(); PC()->CloseUI(); Patient(false, EService::Laser, 0); if (Cust) { FBodyMark K; K.What = Cust->Design = 3; K.Spot = 0; K.Ink = Cust->Ink; Cust->Marks.Add(K); Cust->OnRep_Marks(); } return 1.5f; });
		Add([this] { if (Cust && Bed) { Bed->Artist = Me(); Me()->bWorking = true; Cust->State = ECustomerState::InService; PC()->ClientStart_Implementation(Bed, EService::Laser, Cust->Design, Shop::ProductIndex(TEXT("InkBlack")), 0); } Line = 0; Along = 0; Speed = 1.2f; Shake = .004f; Sec = 10; bRest = false; return .8f; });
		Reel(TEXT("laser"), 60, [this](float) { Hand(1 / 30.f); });
		// faces
		auto FaceCam = [=](int32 k, float T) { const FVector O(0, 0, -3000); const float H = k == 1 ? 137 : k ? 124 : 152; Cine(O + FVector((k ? 215 : 128) - T * 14, k ? 0 : -5, H + 3), O + FVector(8, k ? 0 : -5, H), 38, 2.8f); };
		Add([this] { if (PC()->Mini) PC()->Mini->Close(); PC()->CloseUI(); PC()->OpenLook(); return 1.f; });
		for (int32 k = 0; k < 3; ++k)
		{
			Add([=, this] { FLook L; L.bFemale = k != 1; L.Skin = k * 2 % Look::Skins; L.Outfit = k == 2 ? 1 : 0; L.Hair = k == 1 ? 1 : 2 + k; L.HairColor = k == 1 ? 8 : 7; L.bChoker = k != 1;
				for (int32 i = 0; i < Look::TattooSpots; ++i) { FBodyMark K; K.Kind = 1; K.What = (i * 131 + k * 57) % Shop::Designs().Num(); K.Ink = Shop::ProductIndex(TEXT("InkBlack")); K.Spot = i; K.Quality = 96; L.Marks.Add(K); }
				for (int32 i = 0; i < Look::PierceSpots; ++i) { FBodyMark K; K.Kind = 2; K.What = i % Look::Jewels; K.Spot = i; K.Quality = 96; L.Marks.Add(K); }
				PC()->Stage->Show(L); PC()->Stage->Turn(0); FaceCam(k, 0); FPostProcessSettings& P = FilmCam->GetCameraComponent()->PostProcessSettings; P.bOverride_AutoExposureMinBrightness = P.bOverride_AutoExposureMaxBrightness = true; P.AutoExposureMinBrightness = P.AutoExposureMaxBrightness = 2.4f; return 3.f; });
			Reel(FString::Printf(TEXT("face%d"), k), 24, [=, this](float T) { PC()->Stage->Turn(-28 + T * 26); FaceCam(k, T); });
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopFilm")))	// frames for a short video, 30 a second whatever the computer manages
	{
		auto Film = [this, Add](const FString& N, int32 Count, int32 Every, TFunction<void(float)> Cam) { Add([=, this] { Cam((float)FilmAt / (Count * Every)); if (FilmAt % Every == 0) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("ShopTest/film") / FString::Printf(TEXT("%s_%03d.png"), *N, FilmAt / Every), true, false); if (++FilmAt < Count * Every) return -1.f; FilmAt = 0; return .1f; }); };
		auto Ease = [](float A, float B, float T) { return FMath::InterpEaseInOut(A, B, T, 1.6f); };
		Add([this] { GAreScreenMessagesEnabled = false; PC()->CloseUI(); G()->Money = 200000; G()->Level = 8; for (const FUpgradeDef& U : Shop::Upgrades()) M()->Buy(PC(), U.Id); for (int32& N : G()->Stock) N = FMath::Max(N, 14); const uint8 Want[] = {5, 6, 6, 4, 0, 1}; for (int32 s = 0; s < 6; ++s) M()->Style(PC(), s, Want[s]); G()->Money = 12480; G()->Reputation = 4.8f; G()->Event = EDayEvent::None; G()->Clock = 12 * 60; G()->Touch();
			M()->Use(PC(), Me(), Prop(TEXT("door"))); M()->SpawnIn = 0; View(4.2f, 3.4f, 125, -10); UGameplayStatics::SetGlobalTimeDilation(this, 3); return 60.f; });
		for (int32 k = 0; k < 3; ++k) Add([this] { for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) if (It->State == ECustomerState::AtDesk && !It->Moving()) M()->Use(PC(), Me(), *It); return 25.f; });
		Add([this] { UGameplayStatics::SetGlobalTimeDilation(this, 1); FApp::SetUseFixedTimeStep(true); FApp::SetFixedDeltaTime(1 / 30.); View(3.4f, 3.2f, 135, -9); return 2.f; });
		Film(TEXT("c"), 64, 1, [=, this](float T) { View(Ease(3.4f, 2.4f, T), Ease(3.2f, 2.9f, T), Ease(135, 156, T), -9); const FVector E = Me()->GetActorLocation(); for (TActorIterator<ACharacter> It(GetWorld()); It; ++It) if (*It != Me()) It->SetActorHiddenInGame(FVector::Dist2D(It->GetActorLocation(), E) < 130); });
		Add([this] { G()->Clock = 20.4f * 60; View(1.6f, -15.5f, -96, 6); return 4.f; });
		Film(TEXT("b"), 60, 1, [=, this](float T) { View(Ease(1.6f, .3f, T), Ease(-15.5f, -11.6f, T), Ease(-96, -88, T), Ease(5, 7, T)); });
		Add([this] { G()->Clock = 14 * 60; Patient(true, EService::Tattoo, 0); return 1.5f; });
		Add([this] { const auto& D = Shop::Designs(); int32 B = 0; for (int32 i = 0; i < D.Num(); ++i) if (D[i].Name.Contains(TEXT("Skull")) && D[i].Length > 4.5f && (!D[B].Name.Contains(TEXT("Skull")) || D[i].Length < D[B].Length)) B = i; Say(FString::Printf(TEXT("TESTINFO design %s, length %.1f"), *D[B].Name, D[B].Length)); if (Cust && Bed) { Cust->Design = B; GetGameInstance<UShopGameInstance>()->Settings->Assist = .9f; Bed->Artist = Me(); Me()->bWorking = true; Cust->State = ECustomerState::InService; PC()->ClientStart_Implementation(Bed, EService::Tattoo, B, Shop::ProductIndex(TEXT("InkBlack")), 0); } Line = 0; Along = 0; Speed = D[B].Length / 3.4f; Shake = .008f; Sec = 10; bRest = false; return .8f; });
		Film(TEXT("d"), 112, 2, [this](float) { Hand(1 / 30.f); });
		Add([this] { if (PC()->Mini) PC()->Mini->Close(); PC()->CloseUI(); G()->Clock = 12 * 60; View(1.9f, 1.6f, 90, 0); PC()->OpenComputer(8); return 1.f; });
		Film(TEXT("e"), 26, 1, [](float) {}); Add([this] { PC()->OpenComputer(6); return .6f; }); Film(TEXT("f"), 24, 1, [](float) {});
		Add([this] { PC()->CloseUI(); PC()->OpenLook(); return 3.f; });
		for (int32 k = 0; k < 3; ++k) { Add([=, this] { FLook L; L.bFemale = true; L.Skin = k; L.Outfit = k + 1; L.Hair = k * 2 + 1; L.HairColor = 7 + k % 2; L.Hat = k == 1 ? 2 : 0; L.bChoker = k != 1; L.Outfit = k == 1 ? 0 : k + 1; for (int32 i = 0; i < 5; ++i) { FBodyMark K; K.Kind = 1; K.What = (i * 131 + k * 57) % Shop::Designs().Num(); K.Ink = Shop::ProductIndex(TEXT("InkBlack")); K.Spot = i; K.Quality = 96; L.Marks.Add(K); } PC()->Stage->Show(L); PC()->Stage->Turn(0); return 1.5f; });
			Film(FString::Printf(TEXT("g%d"), k), 14, 1, [=, this](float T) { PC()->Stage->Turn(k * 25 + T * 22); }); }
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopTestMenus")))	// a picture of every menu
	{
		Add([this] { PC()->CloseUI(); View(1.9f, 1.6f, 90, 0); G()->Money = 5000; G()->Level = 8; G()->Touch(); return 4.f; }); Add([this] { Shot(TEXT("n_hud")); return .4f; });
		for (int32 T : {0, 1, 2, 3, 4, 6, 8, 10}) { Add([this, T] { PC()->OpenComputer(T); return 1.f; }); Add([this, T] { Shot(FString::Printf(TEXT("n_laptop_%02d"), T)); return .4f; }); }
		Add([this] { PC()->CloseUI(); PC()->TogglePause(); return 1.f; }); Add([this] { Shot(TEXT("n_pause")); return .5f; }); Add([this] { PC()->CloseUI(); PC()->OpenLook(); return 3.f; }); Add([this] { Shot(TEXT("n_creator")); return .5f; });
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopTestLooks")))	// a picture of every outfit and hairstyle
	{
		Add([this] { PC()->CloseUI(); PC()->OpenLook(); return 2.f; });
		for (int32 g = 0; g < 2; ++g) for (int32 i = 0; i < Look::Outfits + (Look::Hairs - 1) * 2 + 3; ++i)
		{
			const int32 h = i - Look::Outfits; Add([=, this] { FLook L; L.bFemale = !g; L.Skin = i % Look::Skins; L.Outfit = h < 0 ? i : (g ? 5 : 4); L.Hair = h < 0 ? i % (Look::Hairs - 1) : h < 16 ? h / 2 : (h - 16) * 2; L.HairColor = h < 0 ? i % 6 : (h / 2 + 1) % Look::HairColors; L.Hat = h >= 16 ? h - 15 : 0;
				PC()->Stage->Show(L); PC()->Stage->Face(h >= 0); PC()->Stage->Turn(h >= 0 && h < 16 && h % 2 ? 120 : 20); return i ? 1.f : 2.5f; });
			Add([=, this] { Shot(FString::Printf(TEXT("look_%d_%02d"), g, i)); return .3f; });
		}
		Add([this] { PC()->CloseUI(); G()->Event = EDayEvent::None; G()->Clock = 12 * 60; return 1.f; });
		View1(TEXT("car_desk"), 1.9f, 1.6f, 90, -14); View1(TEXT("car_till"), 1.0f, 1.4f, 60, -18);
		TArray<AActor*> Cars; for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It) for (const FName& N : It->Tags) if (N.ToString().StartsWith(TEXT("D_Car")) && !N.ToString().StartsWith(TEXT("D_Card"))) Cars.Add(*It);
		Check(Cars.Num() == 7, FString::Printf(TEXT("seven real cars are parked in the streets (%d)"), Cars.Num()));
		for (AActor* A : Cars) for (int32 k = 0; k < 2; ++k)	// the nose of a car looks along +Y of its own
		{
			const FString N = A->Tags[0].ToString().Mid(2); Add([=, this] { const FVector C = A->GetActorLocation(), P = C + FRotator(0, A->GetActorRotation().Yaw, 0).RotateVector(FVector(k ? -330 : 330, k ? -430 : 430, 0)); Me()->TeleportTo(FVector(P.X, P.Y, 93), FRotator::ZeroRotator, false, true); PC()->SetControlRotation((C + FVector(0, 0, 60) - FVector(P.X, P.Y, 165)).Rotation()); return 2.5f; });
			Add([=, this] { Shot(FString::Printf(TEXT("car_%s_%d"), *N, k)); return .3f; });
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopTestMini")))
	{
		Add([this] { PC()->CloseUI(); return 1.f; });
		for (int32 g = 0; g < 2; ++g) for (int32 c = 0; c < 2; ++c)	// marks and jewellery on both bodies
		{
			Add([=, this] { PC()->OpenLook(); FLook L; L.bFemale = !g; L.Outfit = g ? 0 : 1; L.Hair = g ? 1 : 2; L.HairColor = g ? 0 : 7; L.Skin = g; L.bGlasses = c && g; L.bChoker = c > 0; L.Hat = c && g ? 3 : 0;
				for (int32 i = 0; i < Look::TattooSpots; ++i) { FBodyMark K; K.Kind = 1; K.What = (i * 3 + g) % Shop::Designs().Num(); K.Ink = Shop::ProductIndex(i % 2 ? TEXT("InkRed") : TEXT("InkBlack")); K.Spot = i; K.Quality = 96; L.Marks.Add(K); }
				for (int32 i = 0; i < Look::PierceSpots; ++i) { FBodyMark K; K.Kind = 2; K.What = i % Look::Jewels; K.Spot = i; K.Quality = 96; L.Marks.Add(K); }
				PC()->Stage->Show(L); PC()->Stage->Face(c == 1); return 3.f; });
			Add([=, this] { Shot(FString::Printf(TEXT("08_body_%d%d"), g, c)); return .4f; }); Add([this] { PC()->CloseUI(); return .3f; });
		}
		{
			// the whole catalogue: every design is there, fits its square, has a name in both languages and gets harder and dearer
			Add([this] { const auto& D = Shop::Designs(); int32 Bad = 0, Low = 0, High = 0; float LowP = 0, HighP = 0; TSet<FString> En, Fa; for (const auto& X : D) { bool b = X.Name.IsEmpty() || X.Fa.IsEmpty() || X.Length < 1 || X.Length > 30; for (const auto& L : X.Strokes) { b |= L.Num() < 2; for (const auto& P : L) b |= FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > 1.02f; } Bad += b; En.Add(X.Name); Fa.Add(X.Fa); if (X.Level <= 5) { ++Low; LowP += X.Pay; } if (X.Level >= 26) { ++High; HighP += X.Pay; } }
				Check(D.Num() >= 1000 && !Bad && En.Num() == D.Num() && Fa.Num() == D.Num(), FString::Printf(TEXT("%d different designs, %d bad"), D.Num(), Bad)); Check(LowP / Low * 2 < HighP / High, FString::Printf(TEXT("the last designs pay much more than the first: %.0f%% and %.0f%%"), HighP / High, LowP / Low));
				int32 Prev = 0; bool bUp = true; const int32 Lv = G()->Level; for (int32 l = 1; l <= Shop::DesignLevels; ++l) { G()->Level = l; int32 N = 0; for (int32 i = 0; i < D.Num(); ++i) N += G()->KnowsDesign(i); bUp &= N > Prev; Prev = N; } G()->Level = Lv; Check(bUp && Prev >= 1000, FString::Printf(TEXT("every level unlocks more, %d at the top"), Prev)); return .1f; });
			Mini(EService::Tattoo, 0, 0, .55f, .015f, TEXT("a careful first tattoo"), .85f, 1); Mini(EService::Tattoo, 0, 0, .9f, .11f, TEXT("a careless tattoo is worse"), 0, .6f); Mini(EService::Tattoo, 0, 0, .55f, .05f, TEXT("an ordinary hand with the assist"), .7f, .93f, .6f); Mini(EService::Tattoo, 0, 0, .55f, .05f, TEXT("the same hand without it"), .2f, .7f, 0); Mini(EService::Tattoo, 0, 0, 6, .012f, TEXT("rushing it"), 0, .85f);
			if (FParse::Param(FCommandLine::Get(), TEXT("ShopTestQuick"))) { Mini(EService::Tattoo, 1217, 4, 1.4f, .012f, TEXT("neck"), .7f, 1); Mini(EService::Tattoo, 1217, 7, 1.4f, .012f, TEXT("calf"), .7f, 1); Mini(EService::Piercing, 0, 0, 1, 0, TEXT("nostril"), .8f, 1); Mini(EService::Piercing, 2, 2, 1, 0, TEXT("eyebrow"), .8f, 1); return; }
			const int32 N = Shop::Designs().Num(); int32 k = 0; for (int32 Sp = 0; Sp < Look::TattooSpots; ++Sp) for (int32 g = 0; g < 2; ++g) { if (!Ink::Spot(!g, Sp).Ok()) continue; const int32 D = (++k * N) / 19 + 3; Add([=, this] { I1 = g; return 0.f; }); Mini(EService::Tattoo, D % N, Sp, 1.4f, .012f, FString::Printf(TEXT("design %d on the %s, %s"), D % N, *Look::SpotName(EService::Tattoo, Sp), g ? TEXT("man") : TEXT("woman")), .7f, 1); }
			for (int32 Sp = 0; Sp < 4; ++Sp) { Add([=, this] { I1 = Sp % 2; return 0.f; }); Mini(EService::Piercing, Sp, Sp, 1, 0, FString::Printf(TEXT("a careful piercing: %s"), *Look::SpotName(EService::Piercing, Sp)), .8f, 1); }
			Mini(EService::Laser, 5, 0, 1.1f, .01f, TEXT("a careful removal"), .8f, 1); return;
		}
	}
	// ---- first minutes
	Add([this] { PC()->OpenLook(); return 3.f; }); Add([this] { Shot(TEXT("01_creator")); return .5f; }); Add([this] { PC()->CloseUI(); return .5f; });
	View1(TEXT("02_start_inside"), -.9f, 3.f, 60, -6); View1(TEXT("03_start_desk"), 1.9f, 1.6f, 90, -8); View1(TEXT("04_front"), .5f, -14.5f, -90, 5); View1(TEXT("05_street"), -8, -6.6f, 20, 2);
	Add([this]
	{
		{ const UShopMusic* Mu = GetGameInstance()->GetSubsystem<UShopMusic>(); Check(Mu->Count(0) > 0 && Mu->Count(1) > 0 && Mu->Count(2) > 0, FString::Printf(TEXT("the songs are in the game: menu %d, shop %d, street %d"), Mu->Count(0), Mu->Count(1), Mu->Count(2))); }
		Check(G()->Goals.Num() == 3, TEXT("three goals on day one")); Check(!G()->Has("Hall") && G()->Money == 350, TEXT("starts small: no hall, 350 dollars"));
		for (const TCHAR* T : {TEXT("computer"), TEXT("door"), TEXT("mop"), TEXT("sup_0"), TEXT("sup_1"), TEXT("sup_2"), TEXT("sup_3"), TEXT("art_Rose"), TEXT("art_Dagger"), TEXT("art_Snake"), TEXT("art_Butterfly"), TEXT("art_Eye"), TEXT("art_Mandala"), TEXT("art_Wave")})
		{ if (FString(T) == TEXT("mop")) G()->Hygiene = 60; Check(Face(Prop(T)), FString::Printf(TEXT("a player can reach and use '%s'"), T)); }
		G()->Hygiene = 100; const int32 Ink = Shop::ProductIndex(TEXT("InkBlack")); I0 = G()->Stock[Ink]; I1 = G()->Money; M()->Order(PC(), Ink); return .5f;
	});
	Add([this]
	{
		ADeliveryBox* B = nullptr; for (TActorIterator<ADeliveryBox> It(GetWorld()); It; ++It) B = *It;
		Check(B && G()->Money < I1, TEXT("ordering on the laptop delivers a box and costs money")); if (!B) return 0.f;
		Check(Face(B, 90), TEXT("the box can be picked up")); M()->Use(PC(), Me(), B); Check(Me()->Box == B, TEXT("the box is carried")); Check(Face(Prop(TEXT("sink"))), TEXT("supplies are unpacked at the sink"));
		M()->Use(PC(), Me(), Prop(TEXT("sink"))); Check(G()->Stock[Shop::ProductIndex(TEXT("InkBlack"))] == I0 + 10 && !Me()->Box, TEXT("unpacking adds the stock")); return .2f;
	});
	// ---- one tattoo from door to till
	Add([this] { View(-.9f, .6f, 20); M()->Use(PC(), Me(), Prop(TEXT("door"))); Check(G()->bOpen, TEXT("the shop opens at the door")); M()->SpawnIn = 9999; M()->SpawnCustomer(); for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) Cust = *It; Check(Cust && Cust->Want == EService::Tattoo, TEXT("the first customers want a tattoo")); if (Cust) Cust->MaxWait = 600; return 14.f; });
	Add([this] { Shot(TEXT("06_customer")); return .3f; });
	Add([this] { Check(Cust && Cust->State == ECustomerState::AtDesk, TEXT("the customer walks to the desk")); if (Cust) { Check(Face(Cust, 110), TEXT("the customer can be spoken to")); M()->Use(PC(), Me(), Cust); } return 9.f; });
	Add([this] { Check(Cust && Cust->State == ECustomerState::OnStation, TEXT("the customer lies down on the chair")); if (Cust && Cust->Station) { Me()->TeleportTo(Cust->Station->StandSpot() + FVector(0, 0, 93), FRotator::ZeroRotator, false, true); PC()->SetControlRotation((Cust->Station->GetActorLocation() + FVector(0, 0, 70) - Me()->GetActorLocation() - FVector(0, 0, 76)).Rotation()); Check(Me()->Focus() != nullptr, TEXT("the tattoo can be started from beside the chair")); } return 2.f; });
	Add([this] { Shot(TEXT("07_on_chair")); return .4f; }); Add([this] { if (Cust && Cust->Station) M()->Use(PC(), Me(), Cust->Station); return 1.5f; });
	Add([this] { Shot(TEXT("08_minigame")); return .4f; });
	Add([this] { I0 = G()->Money; I1 = G()->ServicePrice(EService::Tattoo); FInkLines L; if (PC()->Mini) L = PC()->Mini->Lines; PC()->FinishMiniGame(.9f, false, Ink::Pack(L)); return 9.f; });
	Add([this] { Check(Cust && Cust->State == ECustomerState::AtRegister && Cust->Bill > 0, TEXT("after the tattoo the customer goes to pay")); Check(Cust && Cust->Marks.ContainsByPredicate([this](const FBodyMark& M) { return M.Kind == 1 && M.Spot == Cust->Spot && M.What == Cust->Design && M.Lines.Num() > 1; }), TEXT("the tattoo is still on the body at the till")); Check(Cust && Shop::Designs()[Cust->Design].Level <= 1, TEXT("a new shop is only asked for designs it can do")); if (Cust) M()->Use(PC(), Me(), Cust); Check(G()->Money > I0, TEXT("the money arrives")); for (TActorIterator<AStation> It(GetWorld()); It; ++It) if (It->bDirty) { M()->Use(PC(), Me(), *It); Check(!It->bDirty, TEXT("the chair can be cleaned")); } return 1.f; });
	// ---- buy everything
	Add([this]
	{
		G()->Money = 200000; G()->Level = 8; for (const FUpgradeDef& U : Shop::Upgrades()) if (!U.Wage) M()->Buy(PC(), U.Id); int32 Miss = 0; for (const FUpgradeDef& U : Shop::Upgrades()) Miss += !U.Wage && !G()->Has(U.Id); Check(!Miss, TEXT("every upgrade can be bought in order"));
		for (int32& N : G()->Stock) N = FMath::Max(N, 14); G()->Touch(); return 2.f;
	});
	View1(TEXT("10_full_hall"), 4.2f, 3.4f, 125, -10); View1(TEXT("11_full_lounge"), -.6f, 3.1f, 135, -8); View1(TEXT("12_shelves"), 2.4f, 1.5f, 0, -8); View1(TEXT("13_piercing"), -.9f, 4.7f, -130, -12); View1(TEXT("14_laser"), .7f, 4.7f, -50, -12);
	Add([this]
	{
		for (const TCHAR* T : {TEXT("bench"), TEXT("mirror")}) Check(Face(Prop(T)), FString::Printf(TEXT("a player can reach and use '%s'"), T));
		const int32 Gold = Shop::ProductIndex(TEXT("SGold")); I0 = G()->Stock[Gold]; M()->Mix(PC(), 3, 2); Check(G()->Stock[Gold] == I0 + 4, TEXT("ink base and gold make gold ink"));
		AScooter* K = M()->Scooter; Check(K != nullptr, TEXT("the scooter is parked outside")); if (K) Check(Face(K, 120), TEXT("the scooter can be used"));
		const int32 P = Shop::ProductIndex(TEXT("MGold")); Face(Prop(TEXT("sup_1"))); I1 = G()->Money; M()->TownBuy(PC(), Me(), P); Check(Me()->Box && G()->Money < I1, TEXT("buying at the metal shop puts the box in your hands"));
		Check(G()->TownCost(P) < G()->OrderCost(P), TEXT("the neighbourhood is cheaper than the laptop"));
		if (K && Me()->Box) { M()->Use(PC(), Me(), K); Check(K->Trunk.Num() == 1 && !Me()->Box, TEXT("the box goes on the scooter")); Face(K, 120); M()->Unload(Me(), K); Check(Me()->Box && !K->Trunk.Num(), TEXT("and comes off again")); }
		if (Me()->Box) { ADeliveryBox* B = Me()->Box; B->SetCarrier(nullptr); B->Destroy(); }
		if (K) { M()->Use(PC(), Me(), K); Check(Me()->Ride == K, TEXT("the scooter can be ridden")); } I0 = Me()->GetActorLocation().X; return 1.f;
	});
	Add([this] { Me()->ToggleView(); PC()->SetControlRotation(FRotator(-6, 0, 0)); return 1.5f; }); Add([this] { Shot(TEXT("15_scooter")); return .4f; });
	for (int32 k = 0; k < 40; ++k) Add([this] { Me()->AddMovementInput(FVector(1, 0, 0)); return 0.f; });
	Add([this] { Check(Me()->GetVelocity().Size2D() > 40, TEXT("it drives")); Me()->ToggleView(); M()->Stand(Me()); Check(!Me()->Ride, TEXT("and you can get off")); return .5f; });
	View1(TEXT("16_supplier"), -6.5f, -17.2f, 90, -4); View1(TEXT("17_park"), 0, -20, 90, 4);
	Add([this] { G()->Clock = 20.4f * 60; return 1.f; }); View1(TEXT("19_evening_front"), .5f, -14.5f, -90, 5); View1(TEXT("19_evening_street"), -14, -6.2f, 20, 2); View1(TEXT("19_evening_inside"), -.6f, 3.1f, 135, -8); Add([this] { G()->Clock = 12 * 60; return .5f; });
	Add([this]
	{
		M()->Use(PC(), Me(), Prop(TEXT("art_Rose"))); Check(G()->Art.Contains("Rose"), TEXT("street art unlocks a design"));
		FWebOrder O; O.Items = {(uint8)Shop::ProductIndex(TEXT("Balm"))}; O.Pay = 25; G()->Web = {O}; I0 = G()->Money; M()->Pack(PC(), Me(), 0); Check(Me()->Box && Me()->Box->Pay == 25, TEXT("an online order is packed")); Check(Face(Prop(TEXT("post"))), TEXT("the mailbox takes parcels")); M()->Use(PC(), Me(), Prop(TEXT("post"))); Check(!Me()->Box && G()->Money >= I0 + 25, TEXT("posting it pays"));
		for (uint8 E : {3, 4, 5}) { G()->Event = (EDayEvent)E; I1 = G()->Money; G()->Hygiene = 90; M()->DayEvent(); if (E == 3) Check(G()->Money > I1, TEXT("a clean shop passes the inspection")); }
		Check(M()->Vip == 1 && M()->Thieves > 0, TEXT("influencer and thief are on their way")); G()->Event = EDayEvent::Rain; M()->Vip = 0; return 1.f;
	});
	View1(TEXT("18_rain"), 1, -6, 60, 3);
	Add([this] { G()->Event = EDayEvent::None; G()->Clock = 20.2f * 60; M()->NameShop(TEXT(" ")); View(-1.2f, -11.2f, -84, 5); return 3.f; }); Add([this] { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / (Shop::bPersian ? TEXT("ShopTest/menu.png") : TEXT("ShopTest/menu_en.png")), false, false); return .5f; }); Add([this] { G()->Clock = 12 * 60; return .3f; });
	// ---- decor
	Add([this] { const uint8 Want[] = {5, 6, 6, 4, 0, 1}; for (int32 s = 0; s < 6; ++s) M()->Style(PC(), s, Want[s]); M()->NameShop(Shop::T(TEXT("Sara Ink"), TEXT("تتوی سارا"))); Check(G()->Style[0] == 5 && G()->Style[1] == 6 && G()->ShopName.Len() >= 8, TEXT("floor, wallpaper, colours and name can be changed")); G()->Event = EDayEvent::None; return 1.f; });
	View1(TEXT("20_decor_skulls"), 4.2f, 3.4f, 125, -10); View1(TEXT("21_front_named"), .5f, -11.5f, -90, 8);
	Add([this] { const uint8 Want[] = {6, 7, 3, 3, 0, 4}; for (int32 s = 0; s < 6; ++s) M()->Style(PC(), s, Want[s]); return 1.f; }); View1(TEXT("22_decor_roses"), -4.2f, -3.3f, -45, -8);
	for (int32 T : {0, 1, 2, 3, 4, 5, 6, 7, 8, 10}) { Add([this, T] { PC()->OpenComputer(T); return 1.f; }); Add([this, T] { Shot(FString::Printf(TEXT("30_laptop_%02d"), T)); return .4f; }); }
	// ---- staff run the shop for a while
	Add([this]
	{
		PC()->CloseUI(); for (const FUpgradeDef& U : Shop::Upgrades()) if (U.Wage) M()->Buy(PC(), U.Id); I0 = G()->Today.Services; I1 = G()->Today.Sales; M()->SpawnIn = 0; G()->Clock = 12 * 60; G()->Reputation = 5; for (TActorIterator<AStation> It(GetWorld()); It; ++It) It->bDirty = true;
		M()->Order(PC(), Shop::ProductIndex(TEXT("Pins"))); View(-1.0f, -1.2f, -20, -8); UGameplayStatics::SetGlobalTimeDilation(this, 3); return 60.f;
	});
	Add([this] { Shot(TEXT("40_busy")); return .5f; });
	for (int32 k = 0; k < 9; ++k) Add([this] { for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) if (It->State == ECustomerState::AtDesk && !It->Moving()) M()->Use(PC(), Me(), *It); return 25.f; });
	Add([this]
	{
		Check(M()->Crew.Num() == 6, TEXT("six kinds of staff are in the shop")); Check(G()->Today.Services > I0, FString::Printf(TEXT("staff finished %d jobs alone"), G()->Today.Services - I0)); Check(G()->Today.Sales > I1, FString::Printf(TEXT("%d products were sold"), G()->Today.Sales - I1));
		int32 B = 0; for (TActorIterator<ADeliveryBox> It(GetWorld()); It; ++It) ++B; Check(!B, TEXT("the stock keeper unpacked the delivery")); Shot(TEXT("41_busy")); M()->Dismiss("Cashier"); G()->Clock = 21 * 60; return 1.f;
	});
	Add([this] { Check(M()->Crew.Num() == 5, TEXT("a dismissed cashier leaves")); return 200.f; });
	Add([this] { for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) if (It->State == ECustomerState::AtRegister) M()->Use(PC(), Me(), *It); return 60.f; });
	Add([this]
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 1); int32 N = 0; for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) { ++N; Say(FString::Printf(TEXT("TEST still inside: state %d at %s"), (int32)It->State, *It->GetActorLocation().ToString())); }
		Check(G()->bDayOver, TEXT("the day ends after the last customer")); I0 = G()->Day; M()->NextDay(); Check(G()->Day == I0 + 1 && !G()->bDayOver, TEXT("the next day starts"));
		const int32 Money = G()->Money, L = G()->Level; const TArray<int32> St = G()->Stock; const FString Nm = G()->ShopName; M()->Save(); G()->Money = 1; G()->Level = 1; G()->ShopName = TEXT("x"); G()->Stock[0] = 0; G()->Art.Reset(); M()->Load();
		Check(G()->Money == Money && G()->Level == L && G()->ShopName == Nm && G()->Stock == St && G()->Art.Num() == 1, TEXT("saving and loading bring everything back")); return 1.f;
	});
}
void AShopTest::Tick(float Dt)
{
	Super::Tick(Dt); if (!PC() || !Me()) return;
#if WITH_EDITOR
	if (At == 0 && GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Wait = 3; return; }
#endif
	FrameSum += FApp::GetDeltaTime(); ++Frames; if ((Wait -= Dt) > 0) return;
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopTestShort")) && At == 14) At = Steps.Num();
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopTestFace")) && At == 13) At = Steps.Num();
	if (At < Steps.Num()) { const float W = Steps[At](); if (W < 0) { Wait = 0; return; } Wait = W; ++At; return; }
	if (!Shop::bPersian) { for (const FString& X : TextBad) Say(TEXT("TEST PERSIAN TEXT ") + X); Check(TextSeen > (FParse::Param(FCommandLine::Get(), TEXT("ShopTestMusic")) ? 5 : 100) && TextBad.IsEmpty(), FString::Printf(TEXT("no Persian in the English game (%d texts read)"), TextSeen)); }
	Say(FString::Printf(TEXT("TEST DONE: %d passed, %d failed, %.0f s, average %.1f fps"), Passes, Fails, FPlatformTime::Seconds() - Began, Frames / FMath::Max(FrameSum, .001))); FPlatformMisc::RequestExit(false); SetActorTickEnabled(false);
}

// ------------------------------------------------------------------ minigames
/** Somebody to work on: lies on the chair at once, in clothes that leave the place bare. */
void AShopTest::Patient(bool bF, EService Sv, int32 Spot)
{
	for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) { if (It->Station) It->Station->Client = nullptr; It->Destroy(); } Cust = nullptr; for (TActorIterator<AStation> It(GetWorld()); It; ++It) if (It->Service() == Sv) { Bed = *It; break; }
	if (!Bed) return; Bed->bDirty = false; Bed->Artist = nullptr; int32 Seed = 0; for (; Seed < 250; ++Seed) { const FLook L = FLook::Random(Seed); if (L.bFemale == bF && (Sv == EService::Piercing ? !L.Hat && !L.bGlasses && !L.Marks.ContainsByPredicate([&](const FBodyMark& M) { return M.Kind == 2 && M.Spot == Spot; }) : Ink::Bare(L, Spot))) break; }
	const FTransform T(FRotator(0, 90, 0), Bed->SeatSpot() + FVector(0, 0, 92)); ACustomer* C = GetWorld()->SpawnActorDeferred<ACustomer>(ACustomer::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); C->Want = Sv; C->Look = Seed; C->Spot = Spot; C->Ink = Shop::ProductIndex(TEXT("InkBlack")); C->State = ECustomerState::OnStation; C->MaxWait = 9999; C->Station = Bed; C->FinishSpawning(T); Bed->Client = C; Cust = C;
	Me()->TeleportTo(Bed->StandSpot() + FVector(0, 0, 93), FRotator(0, 180, 0), false, true);
}
void AShopTest::Mini(EService Sv, int32 D, int32 Spot, float Sp, float Sh, const FString& Name, float Min, float Max, float As)
{
	Steps.Add([=, this] { Patient(!I1, Sv, Spot); if (!Cust) { Check(false, Name + TEXT(": nobody to work on")); return 0.f; } Cust->Design = D; if (Sv == EService::Laser) { FBodyMark M; M.What = D; M.Spot = Spot; M.Ink = Cust->Ink; Cust->Marks.Add(M); Cust->OnRep_Marks(); } for (int32& N : G()->Stock) N = FMath::Max(N, 9); GetGameInstance<UShopGameInstance>()->Settings->Assist = As; return 1.2f; });
	Steps.Add([=, this] { if (Bed) { Bed->Artist = Me(); Me()->bWorking = true; Cust->State = ECustomerState::InService; PC()->ClientStart_Implementation(Bed, Sv, D, Shop::ProductIndex(TEXT("InkBlack")), Spot); } Line = 0; Along = 0; Speed = Sp; Shake = Sh; Sec = 0; bRest = false; return .4f; });
	Steps.Add([this] { return Hand(GetWorld()->GetDeltaSeconds()); });
	Steps.Add([=, this] { const FBodyMark* M = Cust ? Cust->Marks.FindByPredicate([&](const FBodyMark& X) { return X.Kind == (Sv == EService::Piercing ? 2 : 1) && X.Spot == Spot; }) : nullptr;
		Check(PC()->LastQuality >= Min && PC()->LastQuality <= Max, FString::Printf(TEXT("%s: quality %.0f%% in %.0f s"), *Name, PC()->LastQuality * 100, Sec)); Check(Sv == EService::Laser ? !M : M && (Sv == EService::Piercing || (M->Lines.Num() > 5 && M->Lines.Num() <= Ink::MaxPoints)), FString::Printf(TEXT("and it %s (%d points)"), Sv == EService::Laser ? TEXT("is gone from the body") : TEXT("stays on the body"), M ? M->Lines.Num() : 0)); return .2f; });
}
float AShopTest::Hand(float Dt)
{
	TSharedPtr<SMiniGame> W = PC()->Mini; if (!W) return 0; AInkStage* View = PC()->Work; if (!View) return 0; Dt = FMath::Min(Dt, .1f);
	if (W->bDone) { if (W->Shown > 1.3f && W->Shown - Dt <= 1.3f) Shot(FString::Printf(TEXT("09_done_%d_%03d"), (int32)W->Sv, At)); return -1; }
	Sec += Dt; if (Sec > 120) { W->End(); return -1; } if (Sec > 4 && Sec - Dt <= 4) Shot(FString::Printf(TEXT("09_mini_%d_%03d"), (int32)W->Sv, At));
	const FGeometry Geo = W->GetTickSpaceGeometry();	// the mouse is where that point of the skin is on the screen
	auto Ev = [&](FVector2f P, bool bButton) { const FVector2f S(Geo.GetLocalSize()); const FVector2D At2(Geo.LocalToAbsolute(S / 2 + View->ToView(P) * S.Y / 2)); TSet<FKey> K; if (bButton) K.Add(EKeys::LeftMouseButton); return FPointerEvent(0, At2, At2, K, EKeys::LeftMouseButton, 0, FModifierKeysState()); };
	auto Down = [&](FVector2f P) { W->OnMouseButtonDown(Geo, Ev(P, true)); }; auto Up = [&] { W->OnMouseButtonUp(Geo, Ev(W->Mouse, false)); };
	if (W->Sv == EService::Piercing) { if (W->Stage == 0 ? (W->Aim - W->Mark).Size() < .08f : FMath::Abs(FMath::Sin(W->Time * 3.1f)) < .1f) Down(W->Mark); return -1; }
	if (W->Pain > .6f) { bRest = true; Up(); } if (bRest) { if (W->Pain > .1f) return -1; bRest = false; }
	const FVector2f J = FVector2f(FMath::Sin(Sec * 5.1f) + .6f * FMath::Sin(Sec * 11.3f + 1), FMath::Cos(Sec * 4.3f) + .6f * FMath::Sin(Sec * 9.1f)) * Shake * .8f;	// a hand drifts, it does not flicker
	if (W->Sv == EService::Laser)
	{
		const SMiniGame::FDot* Best = nullptr; for (const auto& D : W->Dots) if (D.V > 0 && (!Best || (D.P - W->Mouse).Size() < (Best->P - W->Mouse).Size())) Best = &D;
		if (!Best) return -1; const FVector2f To = Best->P - W->Mouse, P = W->Mouse + To.GetSafeNormal() * FMath::Min(To.Size(), Speed * Dt) + J; if (!W->bDown) Down(P); else W->OnMouseMove(Geo, Ev(P, true)); return -1;
	}
	for (float Left = Speed * Dt; Left > 0; Left -= .02f)
	{
		if (Line >= W->Lines.Num()) { Up(); W->End(); return -1; }
		const auto& L = W->Lines[Line]; Along += FMath::Min(Left, .02f); float A = Along; int32 i = 1; for (; i < L.Num() && A > (L[i] - L[i - 1]).Size(); ++i) A -= (L[i] - L[i - 1]).Size();
		if (i >= L.Num()) { if (L.Num()) W->OnMouseMove(Geo, Ev(L.Last(), true)); Up(); ++Line; Along = 0; continue; }
		const FVector2f P = L[i - 1] + (L[i] - L[i - 1]).GetSafeNormal() * A + J; if (!W->bDown) Down(P); else W->OnMouseMove(Geo, Ev(P, true)); if (W->bDone) return -1;
	}
	return -1;
}

// ------------------------------------------------------------------ two players
void AShopNetTest::Check(bool b, const TCHAR* W) { b ? ++Passes : ++Fails; Say(FString::Printf(TEXT("TEST %s: [%s] %s"), b ? TEXT("PASS") : TEXT("FAIL"), GetNetMode() == NM_Client ? TEXT("friend") : TEXT("host"), W)); }
void AShopNetTest::Tick(float Dt)
{
	static const float Most = FParse::Param(FCommandLine::Get(), TEXT("ShopOnline")) || FParse::Param(FCommandLine::Get(), TEXT("ShopOnlineFresh")) ? 420 : 150; Super::Tick(Dt); Dt = FMath::Min(Dt, .2f); In += Dt; Total += Dt; UWorld* W = GetWorld(); AShopController* PC = Cast<AShopController>(W->GetFirstPlayerController()); AShopCharacter* Me = PC ? Cast<AShopCharacter>(PC->GetPawn()) : nullptr; AShopGameState* G = W->GetGameState<AShopGameState>();
	const bool bHost = GetNetMode() != NM_Client; AShopCharacter* Mate = nullptr; for (TActorIterator<AShopCharacter> It(W); It; ++It) if (*It != Me) Mate = *It;
	AStation* St = nullptr; for (TActorIterator<AStation> It(W); It; ++It) if (It->ShopTag.IsEmpty() && It->Service() == EService::Tattoo) St = *It;
	const int32 Ink = Shop::ProductIndex(TEXT("InkBlack")), Last = bHost ? 6 : 13;
	if (At >= Last || Total > Most || (bHost && At > 0 && !Mate && At < Last))
	{
		if (At < Last) Check(false, *FString::Printf(TEXT("stopped at step %d"), At));
		if (bHost && Mate && Total < Most) return;	// the host stays until the friend has left
		Say(FString::Printf(TEXT("TEST DONE: %s, %d passed, %d failed, %.0f s"), bHost ? TEXT("host") : TEXT("friend"), Passes, Fails, Total)); FPlatformMisc::RequestExit(false); SetActorTickEnabled(false); return;
	}
	if (bHost && FParse::Param(FCommandLine::Get(), TEXT("ShopOnline"))) { const auto& O = GetGameInstance<UShopGameInstance>()->Online; static FString Told; if (O->State == FShopOnline::EState::Hosting && O->Code != Told) { Told = O->Code; FFileHelper::SaveStringToFile(Told, *(FPaths::ProjectSavedDir() / TEXT("ShopTest/code.txt"))); } if (!O->Error.IsEmpty()) { Check(false, *(TEXT("online: ") + O->Error)); O->Error.Empty(); At = 99; return; } }
	if (!Me || !G || !St) return;
	auto Walk = [&](FVector To, float Near) { FVector D = To - Me->GetActorLocation(); D.Z = 0; if (D.Size() < Near) return true; Me->AddMovementInput(D.GetSafeNormal()); return false; };
	if (bHost) switch (At)
	{
	case 0: if (!Mate) { In = 0; if (Total > Most - 10) At = 99; return; } if (In < 2) return; Check(true, TEXT("the friend joined")); PC->CloseUI(); G->Money = 5000; G->Touch(); Start = Mate->GetActorLocation(); Next(); break;
	case 1: if (G->ShopName != TEXT("Duo Ink") && In < 40) return; Check(G->ShopName == TEXT("Duo Ink"), TEXT("the friend can rename the shop")); Check(FVector::Dist2D(Start, Mate->GetActorLocation()) > 60 || In > 1, TEXT("the friend moves on my screen")); Check(Mate->Look.Hair == 4, TEXT("I see the friend's chosen look")); N0 = Me->Look.Marks.Num(); PC->ServerUse(St); Next(); break;
	case 2: if (Me->Seat != St) { if (In > 3) { Check(false, TEXT("I can lie down")); Next(); } return; } Check(true, TEXT("I can lie down for the friend")); Next(); break;
	case 3: if (Me->Look.Marks.Num() == N0 && In < 60) return; Check(Me->Look.Marks.Num() > N0, TEXT("the friend tattooed me")); PC->ServerStand(); Next(); break;
	case 4: if (In < 2) return; Check(!Me->Seat, TEXT("I can get up")); St->bDirty = false; Next(); break;
	case 5: if (Mate->Seat != St) return; if (In < 1) return; if (!PC->Mini) { if (!St->Artist) PC->ServerMark(St, 2, Ink, 1); return; } PC->FinishMiniGame(.95f, false); Check(Mate->Look.Marks.Num() > 0, TEXT("I tattooed the friend")); Next(); break;
	}
	else switch (At)
	{
	case 0: if (!Mate || In < 3) return; Check(true, TEXT("I see the host in the shop")); { PC->CloseUI(); FLook L = Me->Look; L.bFemale = !L.bFemale; L.Hair = 4; L.Outfit = 2; PC->ServerLook(L); } Next(); break;
	case 1: if (G->Money != 5000 && In < 10) return; Check(G->Money == 5000, TEXT("money is shared")); PC->ServerOrder(Ink); Start = Me->GetActorLocation(); N0 = G->Stock[Ink]; Next(); break;
	case 2: { ADeliveryBox* B = nullptr; for (TActorIterator<ADeliveryBox> It(W); It; ++It) B = *It; if (!B) { if (In > 8) { Check(false, TEXT("my order arrives")); Next(); } return; } if (!Walk(B->GetActorLocation(), 110) && In < 15) return; Check(FVector::Dist2D(Start, Me->GetActorLocation()) > 60, TEXT("I can walk")); PC->ServerUse(B); Next(); break; }
	case 3: if (!Me->Box && In < 4) return; Check(Me->Box != nullptr, TEXT("I carry the box I ordered")); Next(); break;
	case 4: { AShopProp* K = nullptr; for (TActorIterator<AShopProp> It(W); It; ++It) if (It->ShopTag == TEXT("sink")) K = *It; const FVector To = K->GetActorLocation(); if (!Walk(In < 4 ? FVector(-60, -60, 0) : To + FVector(-30, 0, 0), In < 4 ? 20 : 130) && In < 16) return; if (In < 4) { In = 4; return; } PC->ServerUse(K); Next(); break; }
	case 5: if (Me->Box && In < 4) return; Check(!Me->Box && G->Stock[Ink] == N0 + 10, TEXT("I unpack it and the stock is shared")); PC->ServerRename(TEXT("Duo Ink")); Next(); break;
	case 6: if (Mate->Seat != St && In < 20) return; Check(Mate->Seat == St, TEXT("I see the host lie down")); N0 = Mate->Look.Marks.Num(); Next(); break;
	case 7: if (In < 1) return; Walk(St->StandSpot(), 60); if (!PC->Mini) { if (In < 12) { if (!St->Artist && FMath::Fmod(In, 1.f) < Dt) PC->ServerMark(St, 0, Ink, 0); return; } Check(false, TEXT("the tattoo opens on my screen")); Next(); return; } Check(true, TEXT("the tattoo opens on my screen")); PC->FinishMiniGame(.93f, false); Next(); break;
	case 8: if (Mate->Look.Marks.Num() == N0 && In < 6) return; Check(Mate->Look.Marks.Num() > N0, TEXT("the host's new tattoo shows on my screen")); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("ShopTest/50_friend_view.png"), false, false); Next(); break;
	case 9: if (In < 1 || (Mate->Seat && In < 10)) return; N0 = Me->Look.Marks.Num(); if (St->bDirty && In < 12) return; PC->ServerUse(St); Next(); break;
	case 10: if (Me->Seat != St && In < 5) return; Check(Me->Seat == St, TEXT("I can lie down too")); Next(); break;
	case 11: if (Me->Look.Marks.Num() == N0 && In < 25) return; Check(Me->Look.Marks.Num() > N0, TEXT("the host tattooed me")); PC->ServerStand(); Next(); break;
	case 12: if (In < 2) return; Check(!Me->Seat, TEXT("I can get up again")); { const UShopGameInstance* GI = GetGameInstance<UShopGameInstance>(); Check(GI->Settings->Look.Marks.Num() > 0, TEXT("my computer remembers my tattoo")); } Next(); break;
	}
}

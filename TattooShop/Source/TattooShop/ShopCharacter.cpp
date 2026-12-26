#include "ShopCharacter.h"
#include "ShopOnline.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "ShopTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "HAL/PlatformMisc.h"
#include "ShopGameMode.h"
#include "ShopGameState.h"
#include "ShopTown.h"
#include "ShopUI.h"
#include "ShopInk.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

AShopCharacter::AShopCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(28, 90); GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera"); Camera->SetupAttachment(GetCapsuleComponent()); Camera->SetRelativeLocation(FVector(6, 0, 76)); Camera->bUsePawnControlRotation = true; Camera->SetFieldOfView(82);
	Body = CreateDefaultSubobject<UShopBody>("Body"); GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -90), FRotator(0, -90, 0)); GetMesh()->SetOwnerNoSee(true); GetMesh()->bCastHiddenShadow = false; GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	UCharacterMovementComponent* M = GetCharacterMovement(); M->MaxWalkSpeed = 330; M->MaxAcceleration = 1600; M->BrakingDecelerationWalking = 1800; M->MaxStepHeight = 25; M->AirControl = .1f;
}
void AShopCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(AShopCharacter, Box); DOREPLIFETIME(AShopCharacter, bWorking); DOREPLIFETIME(AShopCharacter, Look); DOREPLIFETIME(AShopCharacter, Seat); DOREPLIFETIME(AShopCharacter, Ride);
}
void AShopCharacter::BeginPlay() { Super::BeginPlay(); OnRep_Look(); }
void AShopCharacter::OnRep_Look()
{
	Body->SetOwnerNoSee(!bThird); Body->Dress(GetMesh(), Look);
	Anims.Reset(); for (int32 i : {0, 1, 4, 3, 2}) Anims.Add(UShopBody::Anim(Look, i)); Playing = -1;
}
void AShopCharacter::Sit(AStation* St)
{
	AStation* Old = Seat; Seat = St; OnRep_Seat();
	if (St) TeleportTo(St->SeatSpot() + FVector(0, 0, 92), FRotator(0, 90, 0), false, true); else if (Old) TeleportTo(Old->StandSpot() + FVector(0, 0, 92), FRotator(0, 180, 0), false, true);
	ForceNetUpdate();
}
void AShopCharacter::OnRep_Seat()
{
	SetActorEnableCollision(!Seat); bUseControllerRotationYaw = !Seat;
	if (Seat) { GetCharacterMovement()->DisableMovement(); SetActorRotation(FRotator(0, 90, 0)); } else GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
void AShopCharacter::OnRep_Ride()
{
	UCharacterMovementComponent* M = GetCharacterMovement(); M->MaxWalkSpeed = Ride ? 950 : 330; M->MaxAcceleration = Ride ? 650 : 1600; M->BrakingDecelerationWalking = Ride ? 800 : 1800; M->GroundFriction = Ride ? 3 : 8;
	const FVector At(Ride ? -12 : 0, 0, Ride ? -56 : -90); GetMesh()->SetRelativeLocation(At); CacheInitialMeshOffset(At, FRotator(0, -90, 0));		// sits on the saddle
}
void AShopCharacter::ToggleView() { bThird = !bThird; GetMesh()->SetOwnerNoSee(!bThird); Body->SetOwnerNoSee(!bThird); }
void AShopCharacter::Tick(float Dt)
{
	Super::Tick(Dt);
	const float V = GetVelocity().Size2D(); const int32 Want = Ride ? 4 : Seat ? 3 : bWorking ? 2 : V > 20 ? 1 : 0;
	if (Want != Playing && Anims.IsValidIndex(Want) && Anims[Want]) { Playing = Want; GetMesh()->PlayAnimation(Anims[Want], true); GetMesh()->SetPlayRate(1); }
	if (Playing == 1) GetMesh()->SetPlayRate(V / 135.f);
	if (HasAuthority() && !Seat)	// nobody leaves the neighbourhood
	{
		const FVector L = GetActorLocation(), K(FMath::Clamp(L.X, -5950.f, 5950.f), FMath::Clamp(L.Y, -800.f, 5990.f), L.Z);
		if (L.Z < -300) TeleportTo(Shop::Pos(2.7f, -5.2f, 1), GetActorRotation(), false, true); else if (!K.Equals(L)) SetActorLocation(K);
	}
	if (!IsLocallyControlled()) return;
	Bob += Dt * V * .035f;
	const FVector Eye = Seat ? GetMesh()->GetSocketLocation("head") + FVector(0, 0, 14) : GetActorTransform().TransformPosition(FVector(6, 0, (Ride ? 62 : 76) + (Ride ? 0.f : 1.f) * FMath::Sin(Bob) * FMath::Min(V / 330, 1.f) * 1.1f));
	if (bThird)
	{
		const FVector To = Eye + GetControlRotation().RotateVector(FVector(-190, 45, 5)); FHitResult H; FCollisionQueryParams Q; Q.AddIgnoredActor(this); if (Box) Q.AddIgnoredActor(Box); if (Ride) Q.AddIgnoredActor(Ride);
		Camera->SetWorldLocation(GetWorld()->SweepSingleByChannel(H, Eye, To, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(12), Q) ? H.Location : To);
	}
	else Camera->SetWorldLocation(Eye);
}
AActor* AShopCharacter::Focus() const
{
	const FVector A = GetActorLocation() + FVector(0, 0, 76), Dir = GetControlRotation().Vector(); const float Reach = 260;
	FCollisionQueryParams Q; Q.AddIgnoredActor(this); if (Box) Q.AddIgnoredActor(Box);
	// look past things that have nothing to offer, e.g. the chair in front of a station
	TArray<FHitResult> Hits; FHitResult H;
	for (int32 i = 0; i < 5 && GetWorld()->LineTraceSingleByChannel(H, A, A + Dir * Reach, ECC_Visibility, Q); ++i)
	{
		if (!H.GetActor()) break;
		if (!PromptFor(H.GetActor(), this).IsEmpty()) return H.GetActor();
		Q.AddIgnoredActor(H.GetActor());
	}
	return nullptr;
}
FString AShopCharacter::PromptFor(const AActor* A, const AShopCharacter* Who)
{
	if (const auto* P = Cast<AShopProp>(A)) return P->Prompt(Who);
	if (const auto* P = Cast<AStation>(A)) return P->Prompt(Who);
	if (const auto* P = Cast<ACustomer>(A)) return P->Prompt(Who);
	if (const auto* P = Cast<ADeliveryBox>(A)) return P->Prompt(Who);
	if (const auto* P = Cast<AScooter>(A)) return P->Prompt(Who);
	return {};
}

// ------------------------------------------------------------------ controller
static AShopGameMode* GM(const AActor* A) { return A->GetWorld()->GetAuthGameMode<AShopGameMode>(); }

void AShopController::Show(TSharedRef<SWidget> W, int32 Z) { if (GetWorld()->GetGameViewport()) GetWorld()->GetGameViewport()->AddViewportWidgetForPlayer(GetLocalPlayer(), W, Z); }
void AShopController::UIMode(bool b)
{
	bShowMouseCursor = b;
	if (b) SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen)); else SetInputMode(FInputModeGameOnly());
}
void AShopController::BeginPlay()
{
	Super::BeginPlay(); if (!IsLocalController()) return;
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopNetTest"))) GetWorld()->SpawnActor<AShopNetTest>();
	UIMode(false); SAssignNew(HUD, SShopHUD).PC(this); Show(HUD.ToSharedRef(), 0);
	if (const UShopGameInstance* GI = GetGameInstance<UShopGameInstance>()) { ServerLook(GI->Settings->Look); if (!GI->Settings->bLookChosen) { FTimerHandle T; GetWorldTimerManager().SetTimer(T, this, &AShopController::OpenLook, .3f, false); } }
}
void AShopController::EndPlay(const EEndPlayReason::Type R)
{
	if (IsLocalController() && GetWorld()->GetGameViewport() && GetLocalPlayer()) for (TSharedPtr<SWidget> W : {TSharedPtr<SWidget>(HUD), TSharedPtr<SWidget>(Computer), TSharedPtr<SWidget>(Mini), TSharedPtr<SWidget>(Pause), TSharedPtr<SWidget>(Picker), TSharedPtr<SWidget>(Editor)}) if (W) GetWorld()->GetGameViewport()->RemoveViewportWidgetForPlayer(GetLocalPlayer(), W.ToSharedRef());
	HUD.Reset(); Computer.Reset(); Mini.Reset(); Pause.Reset(); Picker.Reset(); Editor.Reset(); Super::EndPlay(R);
}
void AShopController::CloseUI()
{
	auto Drop = [&](auto& W) { if (W) { GetWorld()->GetGameViewport()->RemoveViewportWidgetForPlayer(GetLocalPlayer(), W.ToSharedRef()); W.Reset(); } };
	Drop(Computer); Drop(Pause); Drop(Mini); Drop(Picker); Drop(Editor); UIMode(false);
	if (Work) { Work->Destroy(); Work = nullptr; Hide(false); if (GetPawn()) SetViewTarget(GetPawn()); }
	if (IsValid(WorkOn) && WorkOn->Canvas()) { if (const ACustomer* Cu = Cast<ACustomer>(WorkOn->GetOwner())) WorkOn->EndWork(Cu->Shown()); else if (const AShopCharacter* Gu = Cast<AShopCharacter>(WorkOn->GetOwner())) WorkOn->EndWork(Gu->Look); } WorkOn = nullptr;
	if (Stage) { Stage->Destroy(); Stage = nullptr; if (GetPawn()) SetViewTarget(GetPawn()); }
}
void AShopController::OpenLook()
{
	UShopGameInstance* GI = GetGameInstance<UShopGameInstance>(); if (!GI) return;
	CloseUI(); Stage = GetWorld()->SpawnActor<ALookPreview>(FVector(0, 0, -3000), FRotator::ZeroRotator); if (!Stage) return; SetViewTarget(Stage);
	FLook L = GI->Settings->Look; if (const AShopCharacter* C = Cast<AShopCharacter>(GetPawn())) L.Marks = C->Look.Marks;
	SAssignNew(Editor, SLookEditor).Look(L).Stage(Stage).OnDone([this](const FLook& N) { UShopGameInstance* I = GetGameInstance<UShopGameInstance>(); I->Settings->Look = N; I->Settings->bLookChosen = true; I->SaveSettings(); ServerLook(N); CloseUI(); });
	Show(Editor.ToSharedRef(), 15); UIMode(true);
}
void AShopController::ClientKeepLook_Implementation(FLook L) { if (UShopGameInstance* GI = GetGameInstance<UShopGameInstance>()) { GI->Settings->Look.Marks = L.Marks; GI->SaveSettings(); } }
void AShopController::ServerLook_Implementation(FLook L) { if (AShopCharacter* C = Cast<AShopCharacter>(GetPawn())) { if (C->Seat && C->Seat->Artist) return; L.Clean(); C->Look = L; C->OnRep_Look(); C->ForceNetUpdate(); } }
void AShopController::ServerStand_Implementation() { GM(this)->Stand(Cast<AShopCharacter>(GetPawn())); }
void AShopController::ServerStyle_Implementation(uint8 Sl, uint8 I) { GM(this)->Style(this, Sl, I); }
void AShopController::ServerRename_Implementation(const FString& N) { GM(this)->NameShop(N); }
void AShopController::ServerTownBuy_Implementation(int32 I) { GM(this)->TownBuy(this, Cast<AShopCharacter>(GetPawn()), I); }
void AShopController::ServerPack_Implementation(int32 I) { GM(this)->Pack(this, Cast<AShopCharacter>(GetPawn()), I); }
void AShopController::ServerUnload_Implementation(AScooter* K) { GM(this)->Unload(Cast<AShopCharacter>(GetPawn()), K); }
void AShopController::ServerMix_Implementation(int32 R, int32 N) { GM(this)->Mix(this, R, N); }
void AShopController::ServerMark_Implementation(AStation* St, int32 W, uint8 I, uint8 Sp) { GM(this)->Mark(this, Cast<AShopCharacter>(GetPawn()), St, W, I, Sp); }
void AShopController::ClientPick_Implementation(AStation* St) { if (!St || !St->Guest) return; CloseUI(); SAssignNew(Picker, SDesignPicker).PC(this).Station(St); Show(Picker.ToSharedRef(), 10); UIMode(true); }
void AShopController::OpenComputer(int32 Tab) { CloseUI(); SAssignNew(Computer, SShopComputer).PC(this).Tab(Tab); Show(Computer.ToSharedRef(), 10); UIMode(true); }
void AShopController::TogglePause()
{
	if (Mini) { FinishMiniGame(0, true); return; }
	if (Computer || Pause || Picker || Editor) { CloseUI(); return; }
	SAssignNew(Pause, SPauseMenu).PC(this); Show(Pause.ToSharedRef(), 20); UIMode(true);
}
void AShopController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt); if (!IsLocalController()) return;
	AShopCharacter* C = Cast<AShopCharacter>(GetPawn());
	if (WasInputKeyJustPressed(EKeys::Escape) || (WasInputKeyJustPressed(EKeys::P) && !Computer)) TogglePause();		// P is also a letter in the shop name
	PromptText.Empty(); if (!C || Mini || Computer || Pause || Picker || Editor) return;
	const UShopGameInstance* GI = GetGameInstance<UShopGameInstance>(); const float Sens = .09f * (GI && GI->Settings ? GI->Settings->Sensitivity : 1.f);
	float X, Y; GetInputMouseDelta(X, Y);
	FRotator R = GetControlRotation(); R.Yaw += X * Sens * 10; R.Pitch = FMath::Clamp(FRotator::NormalizeAxis(R.Pitch) + Y * Sens * 10, -80.f, 80.f); SetControlRotation(R); if (WasInputKeyJustPressed(EKeys::V)) C->ToggleView();
	if (C->Seat) { if (WasInputKeyJustPressed(EKeys::E) || WasInputKeyJustPressed(EKeys::SpaceBar)) ServerStand(); PromptText = C->Seat->Artist ? FString() : Shop::T(TEXT("Get up"), TEXT("بلند شدن")); return; }
	if (C->Ride)
	{
		const float Turn = IsInputKeyDown(EKeys::D) - IsInputKeyDown(EKeys::A); R.Yaw += Turn * 95 * Dt; SetControlRotation(R);
		C->AddMovementInput(FRotator(0, R.Yaw, 0).Vector(), IsInputKeyDown(EKeys::W) - .35f * IsInputKeyDown(EKeys::S));
		if (WasInputKeyJustPressed(EKeys::E)) ServerStand(); PromptText = C->GetVelocity().Size2D() < 60 ? Shop::T(TEXT("Get off"), TEXT("پیاده شدن")) : FString(); return;
	}
	const FRotator Yaw(0, R.Yaw, 0); const float F = IsInputKeyDown(EKeys::W) - IsInputKeyDown(EKeys::S), S = IsInputKeyDown(EKeys::D) - IsInputKeyDown(EKeys::A);
	C->AddMovementInput(Yaw.RotateVector(FVector(F, S, 0)).GetClampedToMaxSize(1), C->Box ? .7f : 1.f);
	AActor* T = C->Focus(); if (T) PromptText = AShopCharacter::PromptFor(T, C);
	if (T && (WasInputKeyJustPressed(EKeys::E) || WasInputKeyJustPressed(EKeys::LeftMouseButton)))
	{
		const AShopProp* P = Cast<AShopProp>(T);
		if (P && P->ShopTag == TEXT("computer")) OpenComputer(); else if (P && P->ShopTag == TEXT("bench")) OpenComputer(4); else if (P && P->ShopTag.StartsWith(TEXT("sup_"))) OpenComputer(10 + P->ShopTag[4] - TEXT('0')); else if (P && P->ShopTag == TEXT("mirror")) OpenLook(); else ServerUse(T);
	}
	if (WasInputKeyJustPressed(EKeys::G)) { if (C->Box) ServerDrop(); else if (AScooter* K = Cast<AScooter>(T)) ServerUnload(K); }
	if (WasInputKeyJustPressed(EKeys::Tab)) OpenComputer();
}
void AShopController::ServerUse_Implementation(AActor* What)
{
	AShopCharacter* C = Cast<AShopCharacter>(GetPawn());
	// the client says what it looked at; the server decides whether it is close enough and usable
	if (!C || !What || C->bWorking || C->Seat || C->Ride || FVector::Dist2D(C->GetActorLocation(), What->GetActorLocation()) > 420 || AShopCharacter::PromptFor(What, C).IsEmpty()) return;
	GM(this)->Use(this, C, What);
}
void AShopController::ServerDrop_Implementation() { if (AShopCharacter* C = Cast<AShopCharacter>(GetPawn())) if (C->Box) C->Box->SetCarrier(nullptr); }
void AShopController::ServerOrder_Implementation(int32 P) { GM(this)->Order(this, P); }
void AShopController::ServerBuy_Implementation(FName U) { GM(this)->Buy(this, U); }
void AShopController::ServerLearn_Implementation(FName S) { GM(this)->Learn(this, S); }
void AShopController::ServerDismiss_Implementation(FName R) { GM(this)->Dismiss(R); }
void AShopController::ServerPrice_Implementation(int32 P, int32 D) { GM(this)->Price(P, D); }
void AShopController::ServerNextDay_Implementation() { GM(this)->NextDay(); }
void AShopController::ServerFinish_Implementation(AStation* St, float Q, bool bCancel, const TArray<uint32>& L) { GM(this)->Finish(Cast<AShopCharacter>(GetPawn()), St, Q, bCancel, L); }
void AShopController::Hide(bool b) { if (AShopCharacter* C = Cast<AShopCharacter>(GetPawn())) C->GetMesh()->SetVisibility(!b, true); }
void AShopController::ClientStart_Implementation(AStation* St, EService Sv, int32 D, uint8 Ink, uint8 Spot)
{
	CloseUI(); Job = St; USkeletalMeshComponent* On = nullptr; FLook L;
	if (St && St->Client) { On = St->Client->Body; WorkOn = St->Client->Dress; L = St->Client->Shown(); } else if (St && St->Guest) { On = St->Guest->GetMesh(); WorkOn = St->Guest->Body; L = St->Guest->Look; }
	if (On) { Work = GetWorld()->SpawnActor<AInkStage>(FVector::ZeroVector, FRotator::ZeroRotator); if (Work && Work->Open(On, L, Sv, Spot)) { Hide(true); SetViewTarget(Work); } else if (Work) { Work->Destroy(); Work = nullptr; } }
	if (!Work) { UE_LOG(LogTemp, Error, TEXT("No body to work on")); WorkOn = nullptr; ServerFinish(Job, 0, true, {}); Job = nullptr; return; }
	SAssignNew(Mini, SMiniGame).PC(this).Service(Sv).Design(D).InkI(Ink).Spot(Spot).Look(L); Show(Mini.ToSharedRef(), 10); UIMode(true);
}
void AShopController::FinishMiniGame(float Q, bool bCancel, const TArray<uint32>& L) { LastQuality = Q; if (!bCancel) WorkOn = nullptr;	/* the picture stays until the real mark arrives */ CloseUI(); ServerFinish(Job, Q, bCancel, L); Job = nullptr; }
void AShopController::ClientNote_Implementation(uint8 Msg, int32 N)
{
	static const FTx M[] = {
		{TEXT("Shop is open!"),TEXT("مغازه باز شد!")}, {TEXT("Not enough money"),TEXT("پول کافی نیست")}, {TEXT("Your order is at the door"),TEXT("سفارشت دم دره")},
		{TEXT("Level up! You have a new skill point"),TEXT("لول آپ! یه امتیاز مهارت گرفتی")}, {TEXT("Great work! Quality {0}%"),TEXT("کارت عالی بود! کیفیت {0}٪")}, {TEXT("Done. Quality {0}%"),TEXT("تموم شد. کیفیت {0}٪")},
		{TEXT("Paid {0}$"),TEXT("{0} دلار دریافت شد")}, {TEXT("A customer lost patience and left"),TEXT("یه مشتری حوصله‌ش سر رفت و رفت")}, {TEXT("Closing time! Finish the last customers"),TEXT("وقت بستنه! آخرین مشتری‌ها رو راه بنداز")},
		{TEXT("Unlocked! Check the shop"),TEXT("باز شد! یه سر به مغازه بزن")}, {TEXT("Every station is busy or dirty. The customer is waiting on the sofa"),TEXT("همه جاها پره یا کثیفه. مشتری روی مبل منتظره")}, {TEXT("The waiting area is full"),TEXT("جای انتظار پره")},
		{TEXT("Too many boxes at the door"),TEXT("جعبه‌های دم در زیاد شده")}, {TEXT("Unpacked {0}"),TEXT("{0} تا چیده شد")},
		{TEXT("Not enough material for that"),TEXT("مواد لازم برای این کار کافی نیست")}, {TEXT("Mixed {0} bottles of ink"),TEXT("{0} شیشه جوهر ساخته شد")},
		{TEXT("Goal done! +{0}$"),TEXT("مأموریت انجام شد! {0} دلار جایزه")},
		{TEXT("Rainy day: fewer customers, but patient ones"),TEXT("روز بارونیه: مشتری کمتر ولی صبورتر")},
		{TEXT("Street festival today: it will be busy!"),TEXT("امروز فستیواله: حسابی شلوغ میشه!")},
		{TEXT("A health inspector is coming today: keep the shop clean"),TEXT("امروز بازرس بهداشت میاد: مغازه رو تمیز نگه دار")},
		{TEXT("An influencer is coming for a tattoo today"),TEXT("امروز یه اینفلوئنسر برای تتو میاد")},
		{TEXT("A shoplifter is around today: watch your shelves"),TEXT("امروز یه دزد توی محله‌ست: حواست به قفسه‌ها باشه")},
		{TEXT("Inspection passed! +{0}$"),TEXT("بازرسی قبول شد! {0} دلار جایزه")},
		{TEXT("The inspector found a dirty shop: {0}$ fine"),TEXT("بازرس مغازه رو کثیف دید: {0} دلار جریمه")},
		{TEXT("The influencer loved it: your fame is growing!"),TEXT("اینفلوئنسر عاشقش شد: معروف‌تر شدی!")},
		{TEXT("The influencer was not impressed"),TEXT("اینفلوئنسر خوشش نیومد")},
		{TEXT("Thief! Catch them before they get away!"),TEXT("دزد! قبل از اینکه فرار کنه بگیرش!")},
		{TEXT("Got them! The goods are back"),TEXT("گرفتیش! جنس‌ها برگشت")},
		{TEXT("New tattoo design unlocked"),TEXT("طرح تتوی جدید باز شد")},
		{TEXT("The box is in your hands: take it to the shop"),TEXT("جعبه دستته: ببرش مغازه")},
		{TEXT("Loaded on the scooter"),TEXT("رفت روی اسکوتر")},
		{TEXT("Your hands are full"),TEXT("دستت پره")},
		{TEXT("New online order"),TEXT("سفارش آنلاین جدید")},
		{TEXT("Packed! Post it at the mailbox outside"),TEXT("بسته آماده‌ست! بندازش توی صندوق پست بیرون")},
		{TEXT("Parcel posted: +{0}$"),TEXT("بسته پست شد: {0} دلار")},
		{TEXT("{0} new tattoo designs unlocked: see the laptop"),TEXT("{0} طرح تتوی جدید باز شد: از لپ‌تاپ ببین")} };
	if (Msg >= UE_ARRAY_COUNT(M)) return;
	Notes.Add({Shop::T(M[Msg]).Replace(TEXT("{0}"), *FString::FromInt(N)), FPlatformTime::Seconds()}); if (Notes.Num() > 4) Notes.RemoveAt(0);
}

void AMenuController::BeginPlay()
{
	Super::BeginPlay(); bShowMouseCursor = true; SetInputMode(FInputModeUIOnly()); if (UShopGameInstance* GI = GetGameInstance<UShopGameInstance>()) GI->Online->Leave();	// back in the menu: the room is closed
	SAssignNew(Menu, SMainMenu).GI(GetGameInstance<UShopGameInstance>()).OnLook([this] { OpenLook(); }); GetWorld()->GetGameViewport()->AddViewportWidgetForPlayer(GetLocalPlayer(), Menu.ToSharedRef(), 5);
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopTest")) || FParse::Param(FCommandLine::Get(), TEXT("ShopNetTest")))	// the tests go in through the menu, like a player
	{
		static FTimerHandle T; GetWorldTimerManager().SetTimer(T, [this] { UShopGameInstance* GI = GetGameInstance<UShopGameInstance>(); if (FParse::Param(FCommandLine::Get(), TEXT("ShopJoin"))) { FString C; FFileHelper::LoadFileToString(C, *(FPaths::ProjectSavedDir() / TEXT("ShopTest/code.txt"))); GI->Join(FParse::Param(FCommandLine::Get(), TEXT("ShopOnlineFresh")) ? C.TrimStartAndEnd() : FString(TEXT("127.0.0.1"))); } else { GI->NewName = TEXT("Test Ink"); GI->Host(false); } }, 4, false);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopMenuFilm")))	// the menu for the video
	{
		static FTimerHandle F; static int32 N = -60; GAreScreenMessagesEnabled = false; UShopGameInstance* GI = GetGameInstance<UShopGameInstance>(); GI->Settings->bLanguageChosen = true; Shop::bPersian = true;
		GetWorld()->GetGameViewport()->RemoveViewportWidgetForPlayer(GetLocalPlayer(), Menu.ToSharedRef()); SAssignNew(Menu, SMainMenu).GI(GI).OnLook([] {}); GetWorld()->GetGameViewport()->AddViewportWidgetForPlayer(GetLocalPlayer(), Menu.ToSharedRef(), 5);
		GetWorldTimerManager().SetTimer(F, [] { if (N >= 0) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("ShopTest/film/a_%03d.png"), N), true, false); if (++N > 54) FPlatformMisc::RequestExit(false); }, .1f, true);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopMenuShot")))
	{
		auto Snap = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("ShopTest") / N, true, false); }; static FTimerHandle H[8]; auto At = [this](int32 i, float Sec, TFunction<void()> F) { GetWorldTimerManager().SetTimer(H[i], [F] { F(); }, Sec, false); };
		At(0, 4, [Snap] { Snap(TEXT("00_first.png")); }); At(1, 5, [this] { StaticCastSharedPtr<SMainMenu>(Menu)->Choose(false); }); At(2, 6.5f, [Snap] { Snap(TEXT("00_menu_en.png")); }); At(3, 7.5f, [this] { StaticCastSharedPtr<SMainMenu>(Menu)->Naming(); });
		At(4, 9, [Snap] { Snap(TEXT("00_naming_en.png")); }); At(5, 10, [this] { UShopGameInstance* GI = GetGameInstance<UShopGameInstance>(); Shop::bPersian = true; GetWorld()->GetGameViewport()->RemoveViewportWidgetForPlayer(GetLocalPlayer(), Menu.ToSharedRef()); SAssignNew(Menu, SMainMenu).GI(GI).OnLook([] {}); GetWorld()->GetGameViewport()->AddViewportWidgetForPlayer(GetLocalPlayer(), Menu.ToSharedRef(), 5); }); At(6, 11.5f, [Snap] { Snap(TEXT("00_menu.png")); }); At(7, 13, [] { FPlatformMisc::RequestExit(false); });
	}
}
void AMenuController::OpenLook()
{
	UShopGameInstance* GI = GetGameInstance<UShopGameInstance>(); UGameViewportClient* V = GetWorld()->GetGameViewport(); if (Editor || !V || !GI) return;
	Stage = GetWorld()->SpawnActor<ALookPreview>(FVector(0, 0, -3000), FRotator::ZeroRotator); if (!Stage) return; SetViewTarget(Stage); Menu->SetVisibility(EVisibility::Collapsed);
	Editor = SNew(SLookEditor).Look(GI->Settings->Look).Stage(Stage).OnDone([this](const FLook& N)
	{
		UShopGameInstance* I = GetGameInstance<UShopGameInstance>(); I->Settings->Look = N; I->Settings->bLookChosen = true; I->SaveSettings();
		TSharedPtr<SWidget> Old = Editor; GetWorld()->GetGameViewport()->RemoveViewportWidgetForPlayer(GetLocalPlayer(), Old.ToSharedRef()); Editor.Reset();
		if (Stage) Stage->Destroy(); Stage = nullptr; SetViewTarget(this); Menu->SetVisibility(EVisibility::Visible);
	});
	V->AddViewportWidgetForPlayer(GetLocalPlayer(), Editor.ToSharedRef(), 6);
}
void AMenuController::EndPlay(const EEndPlayReason::Type R)
{
	if (Editor && GetWorld()->GetGameViewport() && GetLocalPlayer()) GetWorld()->GetGameViewport()->RemoveViewportWidgetForPlayer(GetLocalPlayer(), Editor.ToSharedRef());
	Editor.Reset();
	if (Menu && GetWorld()->GetGameViewport() && GetLocalPlayer()) GetWorld()->GetGameViewport()->RemoveViewportWidgetForPlayer(GetLocalPlayer(), Menu.ToSharedRef());
	Menu.Reset(); Super::EndPlay(R);
}

#include "ShopGameMode.h"
#include "ShopGameState.h"
#include "ShopTest.h"
#include "ShopInk.h"
#include "Misc/CommandLine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

AShopGameMode::AShopGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	GameStateClass = AShopGameState::StaticClass(); PlayerControllerClass = AShopController::StaticClass(); DefaultPawnClass = AShopCharacter::StaticClass();
}
AShopGameState* AShopGameMode::S() const { return GetGameState<AShopGameState>(); }
void AShopGameMode::Note(uint8 M, int32 N) { for (TActorIterator<AShopController> It(GetWorld()); It; ++It) It->ClientNote(M, N); }
void AShopGameMode::StartPlay() { Super::StartPlay(); if (UShopGameInstance* GI = GetGameInstance<UShopGameInstance>()) { if (GI->bLoadSave) Load(); else if (!GI->NewName.IsEmpty()) NameShop(GI->NewName); } NewDay();
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopTest"))) GetWorld()->SpawnActor<AShopTest>();
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopOnline"))) if (UShopGameInstance* GI = GetGameInstance<UShopGameInstance>()) GI->GoOnline();
}
void AShopGameMode::RestartPlayer(AController* C)
{
	if (!C) return;
	const int32 I = Players++; const FTransform T(FRotator(0, -90, 0), Shop::Pos(-.2f + (I % 4) * .7f, .5f, 1.f));
	RestartPlayerAtTransform(C, T);
	C->SetControlRotation(FRotator(0, 90, 0));	// facing the street: Blender -Y is Unreal +Y
}
void AShopGameMode::Logout(AController* C)
{
	if (AShopCharacter* P = C ? Cast<AShopCharacter>(C->GetPawn()) : nullptr)
	{
		if (P->Box) P->Box->SetCarrier(nullptr);
		if (P->Ride) P->Ride->SetRider(nullptr);
		for (TActorIterator<AStation> It(GetWorld()); It; ++It) { if (It->Guest == P) { if (It->Artist) { It->Artist->bWorking = false; It->Artist = nullptr; } It->Guest = nullptr; } if (It->Artist == P) Finish(P, *It, 0, true); }
	}
	Super::Logout(C);
}
void AShopGameMode::Gain(int32 XP) { const int32 L = S()->Level; S()->AddXP(XP); if (S()->Level > L) { Note(3); int32 N = 0; for (int32 l = L + 1; l <= S()->Level; ++l) N += Shop::NewDesigns(l); if (N) Note(35, N); } }

// ------------------------------------------------------------------ the day
void AShopGameMode::Tick(float Dt)
{
	Super::Tick(Dt); AShopGameState* G = S(); if (!G) return;
	int32 Inside = 0;
	for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) { ++Inside; Think(*It, Dt); }
	if (G->bOpen)
	{
		G->Clock += Dt * 1.2f;		// a 12-hour day lasts ten minutes
		if (!bEventDone && G->Clock >= EventAt) DayEvent();
		if (G->Has("Web") && (WebIn -= Dt) <= 0)
		{
			WebIn = FMath::FRandRange(45.f, 90.f); TArray<int32> Can; for (int32 i = 0; i < Shop::Products().Num(); ++i) if (G->CanSell(i)) Can.Add(i);
			if (Can.Num() && G->Web.Num() < 4) { FWebOrder O; for (int32 k = FMath::RandRange(1, 3); k > 0; --k) { const int32 i = Can[FMath::RandHelper(Can.Num())]; O.Items.Add(i); O.Pay += FMath::RoundToInt(Shop::Products()[i].Price * 1.3f); } O.Pay += 6; G->Web.Add(O); G->Touch(); Note(32); }
		}
		if (G->Clock >= 21 * 60) { G->bOpen = false; Note(8); G->Touch(); }
		if ((SpawnIn -= Dt) <= 0)
		{
			float Gap = FMath::Lerp(34.f, 15.f, (G->Reputation - 1) / 4) / (1 + .12f * (G->Has("Shelf1") + G->Has("Case") + G->Has("Chair2") + G->Has("Piercing") + G->Has("Laser"))) / (G->Has("Sign") ? 1.25f : 1.f) / (1 + .02f * G->Level) / (1 + .3f * FMath::Max(0, GetNumPlayers() - 1));
			Gap *= G->Event == EDayEvent::Rain ? 1.35f : G->Event == EDayEvent::Festival ? .62f : 1.f;
			SpawnIn = Gap * FMath::FRandRange(.6f, 1.4f); if (Inside < 12) SpawnCustomer();
		}
	}
	else if (!G->bDayOver && G->Clock >= 21 * 60 && !Inside)
	{
		G->bDayOver = true; G->Today.Rent = G->Rent(); G->Today.Wages = G->Wages(); G->Money -= G->Today.Rent + G->Today.Wages; G->Touch(); Save();
	}
	Staff(Dt);
}
void AShopGameMode::NextDay()
{
	AShopGameState* G = S(); if (!G->bDayOver) return;
	G->bDayOver = false; ++G->Day; G->Clock = 9 * 60; G->Today = FDayStats(); SpawnIn = 4; NewDay(); G->Touch(); Save();
}
/** Mostly plain colours; special inks are only asked for when the shop has them ready. */
static uint8 PickInk(const AShopGameState* G)
{
	const auto& P = Shop::Products(); TArray<int32> Plain, Special;
	for (int32 i = 0; i < P.Num(); ++i) if (P[i].Level <= G->Level) { if (P[i].Cat == ECategory::Ink && (G->Stock[i] > 0 || FMath::FRand() < .15f)) Plain.Add(i); if (P[i].Cat == ECategory::Special && G->Stock[i] > 0) Special.Add(i); }
	if (Special.Num() && FMath::FRand() < .4f) return Special[FMath::RandHelper(Special.Num())];
	return Plain.Num() && FMath::FRand() < .6f ? Plain[FMath::RandHelper(Plain.Num())] : Shop::ProductIndex(TEXT("InkBlack"));
}
void AShopGameMode::Wish(ACustomer* C)
{
	const AShopGameState* G = S(); const auto& D = Shop::Designs(); const FLook L = FLook::Random(C->Look); C->Marks.Reset();
	// people come for what the shop is known for: mostly the newest designs, sometimes anything it can do
	TArray<int32> All, New; const int32 Top = FMath::Min(G->Level, Shop::DesignLevels); for (int32 i = 0; i < D.Num(); ++i) if (G->KnowsDesign(i)) { All.Add(i); if (D[i].Level >= Top - 3) New.Add(i); }
	auto Any = [&] { const TArray<int32>& P = New.Num() && FMath::FRand() < .65f ? New : All; return P.Num() ? P[FMath::RandHelper(P.Num())] : 0; };
	C->Design = Any(); TArray<int32> Big, Free; for (int32 i = 0; i < Look::TattooSpots; ++i) if (Ink::Bare(L, i)) { Free.Add(i); if (i < 2 || i > 4) Big.Add(i); }
	auto Place = [&](int32 Not) { TArray<int32>& P = Big.Num() && FMath::FRand() < .75f ? Big : Free; int32 I = P.Num() ? P[FMath::RandHelper(P.Num())] : 2; for (int32 k = 0; k < 8 && I == Not; ++k) I = Free.Num() ? Free[FMath::RandHelper(Free.Num())] : 3; return I; };
	auto Old = [&](int32 Spot) { FBodyMark M; M.Kind = 1; M.What = FMath::RandHelper(FMath::Min(D.Num(), 400)); M.Spot = Spot; M.Ink = Shop::ProductIndex(FMath::FRand() < .75f ? TEXT("InkBlack") : TEXT("InkRed")); M.Quality = FMath::RandRange(70, 95); C->Marks.Add(M); };
	if (C->Want == EService::Piercing)
	{
		TArray<int32> P; for (int32 i = 0; i < Look::PierceSpots; ++i) if ((i < 4 || (!Look::LongHair(L) && !L.Hat)) && !L.Marks.ContainsByPredicate([&](const FBodyMark& M) { return M.Kind == 2 && M.Spot == i; })) P.Add(i);
		C->Spot = P.Num() ? P[FMath::RandHelper(P.Num())] : FMath::RandHelper(4); C->Design = Look::Fitting(C->Spot, FMath::RandHelper(2)); return;
	}
	C->Spot = Place(-1); if (C->Want == EService::Laser) { Old(C->Spot); C->Design = C->Marks[0].What; C->Ink = C->Marks[0].Ink; }
	if (FMath::FRand() < .3f) { const int32 P = Place(C->Spot); if (P != C->Spot) Old(P); }
}
void AShopGameMode::SpawnCustomer()
{
	AShopGameState* G = S(); const bool bLeft = FMath::RandBool();
	EBranch Sp; const bool bSp = G->Specialism(Sp);
	auto W = [&](EBranch B, float Base) { return Base * (bSp && Sp == B ? 2.2f : 1.f); };
	const bool bShelves = G->Has("Shelf1") || G->Has("Case");
	const float A[] = { bShelves ? W(EBranch::Retail, G->Skilled("Ret1") ? 1.35f : 1.f) : 0, W(EBranch::Ink, 1.f), G->Unlocked(EService::Piercing) ? W(EBranch::Piercing, .8f) : 0, G->Unlocked(EService::Laser) ? W(EBranch::Laser, .6f) : 0 };
	float R = FMath::FRand() * (A[0] + A[1] + A[2] + A[3]); int32 K = 0; while (K < 3 && (R -= A[K]) > 0) ++K; if (A[K] <= 0) K = 1;
	ACustomer* C = GetWorld()->SpawnActorDeferred<ACustomer>(ACustomer::StaticClass(), FTransform(Shop::Pos(bLeft ? -11 : 11, -5.7f, .92f)));
	C->Want = (EService)K; C->Look = FMath::FRand() < .25f ? FMath::RandHelper(6) : 6 + FMath::RandHelper(249); C->Ink = PickInk(G); Wish(C);
	C->MaxWait = FMath::FRandRange(75.f, 110.f) * (G->Skilled("Car2") ? 1.5f : 1.f) * (G->Event == EDayEvent::Rain ? 1.4f : 1.f);
	if (Vip && K == 1) { --Vip; C->Special = 1; } if (Thieves && K == 0) { --Thieves; C->bThief = true; }
	C->FinishSpawning(FTransform(Shop::Pos(bLeft ? -11 : 11, -5.7f, .92f)));
	if (K == 0) { TArray<int32> Un; if (G->Has("Shelf1")) Un.Add(0); if (G->Has("Shelf2")) Un.Add(1); if (G->Has("Case")) Un.Add(2); C->Slot = Un[FMath::RandHelper(Un.Num())]; C->Go(ECustomerState::ToShelf, C->Slot == 2 ? Shop::Pos(3.75f, -1.5f) : Shop::Pos(3.95f, C->Slot ? 2.2f : .95f), 0); }
	else { C->Slot = FreeSlot(ECustomerState::Arriving, ECustomerState::AtDesk, 4); if (C->Slot < 0) { C->Destroy(); return; } C->Go(ECustomerState::Arriving, Shop::QueueSpot(C->Slot), -90); }
}
int32 AShopGameMode::FreeSlot(ECustomerState A, ECustomerState B, int32 Max) const
{
	// the desk queue is shared by people booking and people paying
	const bool bDesk = A == ECustomerState::Arriving || A == ECustomerState::ToRegister;
	for (int32 i = 0; i < Max; ++i)
	{
		bool bTaken = false;
		for (TActorIterator<ACustomer> It(GetWorld()); It; ++It)
		{
			const ECustomerState X = It->State; const bool bSame = bDesk ? (X == ECustomerState::Arriving || X == ECustomerState::AtDesk || X == ECustomerState::ToRegister || X == ECustomerState::AtRegister) : (X == A || X == B);
			bTaken |= bSame && It->Slot == i;
		}
		if (!bTaken) return i;
	}
	return -1;
}
void AShopGameMode::Think(ACustomer* C, float Dt)
{
	AShopGameState* G = S(); if (C->Moving()) return;
	switch (C->State)
	{
	case ECustomerState::Arriving: C->State = ECustomerState::AtDesk; break;
	case ECustomerState::ToRegister: C->State = ECustomerState::AtRegister; break;
	case ECustomerState::Leaving: C->Destroy(); return;
	case ECustomerState::ToSofa: C->State = ECustomerState::Sofa; C->SetActorLocation(Shop::SofaSpot(C->Slot) + FVector(0, 0, 92)); C->SetActorRotation(FRotator(0, 0, 0)); break;
	case ECustomerState::ToStation:
		C->State = ECustomerState::OnStation;
		if (C->Station) { C->SetActorLocation(C->Station->SeatSpot() + FVector(0, 0, 92)); C->SetActorRotation(FRotator(0, 90, 0)); }
		break;
	case ECustomerState::ToShelf: C->State = ECustomerState::Browsing; C->Timer = FMath::FRandRange(4.f, 8.f); break;
	case ECustomerState::Browsing:
		if ((C->Timer -= Dt) <= 0)
		{
			TArray<int32> Can; const auto& P = Shop::Products(); bool bPricey = false;
			for (int32 i = 0; i < P.Num(); ++i) if (G->Stock[i] > 0 && G->CanSell(i))
			{
				// the higher you price above the usual, the fewer people buy
				if (FMath::FRand() < FMath::Clamp(1.f - (G->PricePct[i] - 100) / 80.f, .05f, 1.f)) Can.Add(i); else bPricey = true;
			}
			const int32 N = FMath::Min(Can.Num(), C->bThief ? 3 : FMath::RandRange(1, G->Has("Card") ? 4 : 2));
			for (int32 k = 0; k < N; ++k)
			{
				const int32 J = FMath::RandHelper(Can.Num()), i = Can[J]; Can.RemoveAt(J);
				--G->Stock[i]; C->Basket.Add(i); C->Bill += G->ProductPrice(i);
			}
			if (C->bThief && N) { C->bThief = false; C->Bill = 0; C->Special = 2; Note(26); G->Touch(); Leave(C, true); break; }
			if (!N) { G->Review(bPricey ? 2 : 3, bPricey ? 2 : 3); ++G->Today.Lost; Leave(C, false); } else { G->Touch(); ToRegister(C); }
		}
		break;
	default: break;
	}
	if (C->Slot > 0 && (C->State == ECustomerState::AtDesk || C->State == ECustomerState::AtRegister))	// queue moves up
	{
		const int32 F = FreeSlot(ECustomerState::Arriving, ECustomerState::AtDesk, C->Slot);
		if (F >= 0) { C->Slot = F; C->Go(C->State == ECustomerState::AtDesk ? ECustomerState::Arriving : ECustomerState::ToRegister, Shop::QueueSpot(F), -90); return; }
	}
	if (C->State == ECustomerState::Sofa && Seat(C)) return;
	if (C->Waiting())
	{
		C->Patience -= Dt / (C->MaxWait * (C->State == ECustomerState::AtDesk ? 1.f : 1.6f));
		if (C->Patience <= 0) { ++G->Today.Lost; G->Review(1, 0); Note(7); for (uint8 i : C->Basket) ++G->Stock[i]; Leave(C, true); }
	}
}
void AShopGameMode::Leave(ACustomer* C, bool)
{
	if (C->Station) { if (C->Station->Client == C) C->Station->Client = nullptr; C->Station = nullptr; }
	C->Slot = -1; C->Go(ECustomerState::Leaving, Shop::Pos(FMath::RandBool() ? -11 : 11, -5.7f), 0);
}
void AShopGameMode::ToRegister(ACustomer* C)
{
	int32 F = FreeSlot(ECustomerState::ToRegister, ECustomerState::AtRegister, 12); C->Slot = FMath::Max(F, 0); C->Patience = FMath::Max(C->Patience, .6f);
	C->Go(ECustomerState::ToRegister, Shop::QueueSpot(FMath::Min(C->Slot, 7)), -90);
}

// ------------------------------------------------------------------ player actions
void AShopGameMode::Use(AShopController* PC, AShopCharacter* C, AActor* What)
{
	AShopGameState* G = S();
	if (ACustomer* Cu = Cast<ACustomer>(What))
	{
		if (Cu->Special == 2) { Cu->Special = 0; for (uint8 i : Cu->Basket) ++G->Stock[i]; Cu->Basket.Reset(); Gain(25); Note(27); G->Touch(); return; }
		if (Cu->State == ECustomerState::AtDesk) { Book(Cu); return; }
		if (Cu->State == ECustomerState::AtRegister) { CheckOut(Cu); return; }
		What = Cu->Station;
	}
	if (ADeliveryBox* B = Cast<ADeliveryBox>(What)) { if (!B->Carrier && !C->Box) B->SetCarrier(C); return; }
	if (AStation* St = Cast<AStation>(What))
	{
		if (!St->bDirty && !St->Client)
		{
			if (!St->Guest && !St->Artist && !C->Box) { St->Guest = C; C->Sit(St); }
			else if (St->Guest && St->Guest != C && !St->Artist) PC->ClientPick(St);
			return;
		}
		if (St->bDirty) { St->bDirty = false; G->Hygiene = FMath::Min(100.f, G->Hygiene + 4); Gain(2); return; }
		if (!St->Client || St->Artist || St->Client->State != ECustomerState::OnStation || !TakeSupplies(St->Service(), St->Client->Ink)) return;
		St->Artist = C; C->bWorking = true; St->Client->State = ECustomerState::InService; PC->ClientStart(St, St->Service(), St->Client->Design, St->Client->Ink, St->Client->Spot); return;
	}
	if (AScooter* K = Cast<AScooter>(What))
	{
		if (K->Rider) return;
		if (ADeliveryBox* B = C->Box) { if (K->Trunk.Num() >= AScooter::Room) return; K->Trunk.Add(FIntVector(B->Product, B->Qty, B->Pay)); B->SetCarrier(nullptr); B->Destroy(); }
		else K->SetRider(C);
		return;
	}
	AShopProp* P = Cast<AShopProp>(What); if (!P) return;
	if (P->ShopTag.StartsWith(TEXT("art_"))) { G->Art.AddUnique(FName(*P->ShopTag.Mid(4))); Gain(20); Note(28); G->Touch(); Save(); return; }
	if (ADeliveryBox* B = C->Box)
	{
		if (P->ShopTag == TEXT("post")) { const int32 Pay = B->Pay; G->Today.Sales += B->Qty; G->Earn(Pay); PC->ClientNote(34, Pay); Gain(8); Count(EGoal::Web, 1); Count(EGoal::Earn, Pay); }
		else if (P->ShopTag != TEXT("trash")) { G->Stock[B->Product] += B->Qty; PC->ClientNote(13, B->Qty); G->Touch(); }
		B->SetCarrier(nullptr); B->Destroy(); return;
	}
	if (P->ShopTag == TEXT("door") && !G->bOpen && !G->bDayOver && G->Clock < 21 * 60) { G->bOpen = true; Note(0); G->Touch(); }
	else if (P->ShopTag == TEXT("mop")) { G->Hygiene = FMath::Min(100.f, G->Hygiene + 25); G->Touch(); }
	else if (P->ShopTag == TEXT("register")) { ACustomer* Best = nullptr; for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) if (It->State == ECustomerState::AtRegister && !It->Moving() && (!Best || It->Slot < Best->Slot)) Best = *It; if (Best) CheckOut(Best); }
}
bool AShopGameMode::Seat(ACustomer* C)
{
	for (TActorIterator<AStation> It(GetWorld()); It; ++It) if (It->Service() == C->Want && It->Available())
	{
		It->Client = C; C->Station = *It; C->Patience = FMath::Max(C->Patience, .7f); C->Go(ECustomerState::ToStation, It->StandSpot(), 180); return true;
	}
	return false;
}
void AShopGameMode::Book(ACustomer* C)
{
	if (Seat(C)) return;
	const int32 F = S()->Has("Sofa") ? FreeSlot(ECustomerState::ToSofa, ECustomerState::Sofa, 2) : -1; if (F < 0) { Note(11); return; }
	C->Slot = F; Note(10); C->Go(ECustomerState::ToSofa, Shop::SofaSpot(F) + FVector(75, 0, 0), 0);
}
bool AShopGameMode::TakeSupplies(EService Sv, int32 InkI)
{
	AShopGameState* G = S(); if (Sv == EService::Laser) return true;
	int32 &N = G->Stock[Shop::ProductIndex(TEXT("Needle"))], &Gl = G->Stock[Shop::ProductIndex(TEXT("Glove"))];
	if (Sv == EService::Tattoo && (!Shop::Products().IsValidIndex(InkI) || !Shop::IsInk(Shop::Products()[InkI].Cat))) return false;
	int32 None = 0, &I = Sv == EService::Tattoo ? G->Stock[InkI] : None;
	if (N < 1 || Gl < 1 || (Sv == EService::Tattoo && I < 1)) return false;
	--N; --Gl; if (Sv == EService::Tattoo) --I; G->Touch(); return true;
}
/** A good session takes nearly everything; what is left can be treated again. */
static void Lasered(TArray<FBodyMark>& Marks, uint8 Spot, float Q)
{
	for (FBodyMark& M : Marks) if (M.Kind == 1 && M.Spot == Spot) M.Fade = FMath::Min(255, M.Fade + FMath::RoundToInt(Q * 270));
	Marks.RemoveAll([&](const FBodyMark& M) { return M.Kind == 1 && M.Spot == Spot && M.Fade >= 225; });
}
void AShopGameMode::Finish(AShopCharacter* C, AStation* St, float Q, bool bCancel, const TArray<uint32>& Lines)
{
	if (!C || !St || St->Artist != C) return;	// only the artist who started this job can end it
	St->Artist = nullptr; C->bWorking = false; Q = FMath::IsFinite(Q) ? FMath::Clamp(Q, 0.f, 1.f) : 0.f;
	if (St->Guest)
	{
		FBodyMark M; if (!Pending.RemoveAndCopyValue(St, M) || bCancel) return;
		AShopCharacter* P = St->Guest; M.Quality = FMath::RoundToInt(Q * 100);
		if (M.Kind == (uint8)EService::Laser) Lasered(P->Look.Marks, M.Spot, Q);
		else { P->Look.Marks.RemoveAll([&](const FBodyMark& X) { return X.Kind == M.Kind && X.Spot == M.Spot; }); if (M.Kind == 1) { M.Lines = Lines; M.bFresh = true; if (M.Lines.Num() > Ink::MaxPoints) M.Lines.SetNum(Ink::MaxPoints); } P->Look.Marks.Add(M); }
		P->OnRep_Look(); P->ForceNetUpdate(); if (AShopController* PC = Cast<AShopController>(P->GetController())) PC->ClientKeepLook(P->Look); St->bDirty = true; Gain(12);
		for (AShopCharacter* W : {C, P}) if (AShopController* PC = Cast<AShopController>(W->GetController())) PC->ClientNote(Q > .8f ? 4 : 5, M.Quality);
		return;
	}
	if (!St->Client) return;
	if (bCancel) { St->Client->State = ECustomerState::OnStation; St->Client->Patience = FMath::Min(St->Client->Patience, .5f); return; }
	if (Q >= .85f) Count(EGoal::Quality, 1);
	Complete(St, Q, Lines); if (AShopController* PC = Cast<AShopController>(C->GetController())) PC->ClientNote(Q > .8f ? 4 : 5, FMath::RoundToInt(Q * 100));
}
void AShopGameMode::Complete(AStation* St, float Q, const TArray<uint32>& Lines)
{
	AShopGameState* G = S(); ACustomer* C = St->Client; if (!C) return;
	const int32 Base = G->JobPrice(C->Want, C->Design, C->Ink);
	if (C->Want == EService::Laser) Lasered(C->Marks, C->Spot, Q);
	else
	{
		FBodyMark M; M.Kind = (uint8)C->Want; M.What = C->Design; M.Spot = C->Spot; M.Ink = C->Ink; M.Quality = FMath::RoundToInt(Q * 100); C->Marks.RemoveAll([&](const FBodyMark& X) { return X.Kind == M.Kind && X.Spot == M.Spot; });
		if (M.Kind == 1) { M.bFresh = true; M.Lines = Lines; if (M.Lines.Num() > Ink::MaxPoints) M.Lines.SetNum(Ink::MaxPoints); } C->Marks.Add(M);
	}
	C->OnRep_Marks(); C->ForceNetUpdate();
	C->Quality = Q; C->Bill = FMath::RoundToInt(Base * FMath::GetMappedRangeValueClamped(FVector2D(.2, .7), FVector2D(.4, 1), Q));
	C->Tip = Q > .75f ? FMath::RoundToInt(Base * (Q - .7f) * (G->Skilled("Car3") ? 2.f : 1.f)) : 0; C->Bill += C->Tip;
	if (C->Want == EService::Piercing && Q > .7f && G->Skilled("Prc2"))
		for (int32 i = 0; i < Shop::Products().Num(); ++i) if (Shop::Products()[i].Cat == ECategory::Jewellery && G->Stock[i] > 0 && G->CanSell(i)) { --G->Stock[i]; C->Basket.Add(i); C->Bill += G->ProductPrice(i); break; }
	const int32 Care = Shop::ProductIndex(C->Want == EService::Piercing ? TEXT("Saline") : TEXT("Balm"));	// aftercare sells itself after a good job
	if (Q > .6f && G->Stock[Care] > 0 && G->CanSell(Care) && FMath::FRand() < .5f) { --G->Stock[Care]; C->Basket.Add(Care); C->Bill += G->ProductPrice(Care); }
	if (C->Want == EService::Tattoo) Count(EGoal::Tattoo, 1);
	if (C->Special == 1) { const bool bGood = Q >= .8f; C->Special = 0; G->Reputation = FMath::Clamp(G->Reputation + (bGood ? .3f : -.2f), 1.f, 5.f); if (bGood) { C->Bill += 60; Gain(40); } Note(bGood ? 24 : 25); }
	++G->Today.Services; St->Client = nullptr; St->bDirty = true; C->Station = nullptr;
	G->Hygiene = FMath::Max(0.f, G->Hygiene - (G->Skilled("Car1") ? 4 : 8));
	Gain(FMath::RoundToInt((C->Want == EService::Laser ? 34 : C->Want == EService::Piercing ? 20 : 26 * Shop::Designs()[C->Design % Shop::Designs().Num()].Pay / 100.f) * (.4f + Q * .8f)));
	ToRegister(C);
}
void AShopGameMode::CheckOut(ACustomer* C)
{
	AShopGameState* G = S(); if (C->State != ECustomerState::AtRegister || C->Bill <= 0) return;
	G->Earn(C->Bill); Note(6, C->Bill); G->Today.Sales += C->Basket.Num(); Gain(3 * C->Basket.Num() + 1); Count(EGoal::Serve, 1); Count(EGoal::Earn, C->Bill); if (C->Basket.Num()) Count(EGoal::Sell, C->Basket.Num());
	const bool bServed = C->Want != EService::None; float St = bServed ? 1 + C->Quality * 4.3f : 4.6f; uint8 Why = bServed ? (C->Quality > .8f ? 4 : C->Quality > .5f ? 5 : 6) : 7;
	if (G->Hygiene < 45) { St -= 1.6f; Why = 1; } if (C->Patience < .3f) St -= .7f;
	G->Review(FMath::RoundToInt(St), Why); C->Bill = 0; Leave(C, false);
}
void AShopGameMode::Order(AShopController* PC, int32 I)
{
	AShopGameState* G = S(); if (!Shop::Products().IsValidIndex(I) || !G->CanStock(I) || Shop::TownOnly(I)) return;
	const int32 Cost = G->OrderCost(I); if (G->Money < Cost) { PC->ClientNote(1, 0); return; }
	int32 N = 0; for (TActorIterator<ADeliveryBox> It(GetWorld()); It; ++It) N += !It->Carrier; if (N >= 12) { PC->ClientNote(12, 0); return; }
	G->Money -= Cost; G->Today.Spent += Cost; G->Touch();
	// stacked just inside the window, left of the door
	ADeliveryBox* B = GetWorld()->SpawnActorDeferred<ADeliveryBox>(ADeliveryBox::StaticClass(), FTransform(Shop::Pos(1.4f - (N % 4) * .55f, -3.45f, .01f + (N / 4) * .33f)));
	B->Product = I; B->Qty = Shop::Products()[I].BoxQty; B->FinishSpawning(B->GetTransform()); PC->ClientNote(2, 0);
}
void AShopGameMode::Buy(AShopController* PC, FName Id)
{
	AShopGameState* G = S(); const FUpgradeDef* U = Shop::Upgrade(Id);
	if (!U || G->Has(Id) || G->Level < U->Level || (*U->Needs && !G->Has(U->Needs))) return;
	if (G->Money < U->Cost) { PC->ClientNote(1, 0); return; }
	G->Money -= U->Cost; G->Today.Spent += U->Cost; G->Owned.Add(Id); G->Touch(); Note(9); Save();
}
void AShopGameMode::Mix(AShopController* PC, int32 R, int32 Times)
{
	AShopGameState* G = S(); if (!Shop::Recipes().IsValidIndex(R) || !G->Has("Bench") || G->Level < Shop::Recipes()[R].Level) return;
	const FRecipeDef& D = Shop::Recipes()[R]; int32 &B = G->Stock[Shop::ProductIndex(TEXT("InkBase"))], &M = G->Stock[Shop::ProductIndex(D.Material)];
	const int32 N = FMath::Min(FMath::Clamp(Times, 1, 10), FMath::Min(B, M)); if (N < 1) { PC->ClientNote(14, 0); return; }
	B -= N; M -= N; G->Stock[Shop::ProductIndex(D.Out)] += N * D.Qty; Gain(3 * N); PC->ClientNote(15, N * D.Qty); Count(EGoal::Mix, N * D.Qty); G->Touch();
}
void AShopGameMode::Mark(AShopController* PC, AShopCharacter* C, AStation* St, int32 What, uint8 Ink, uint8 Spot)
{
	if (!C || !St || !St->Guest || St->Guest == C || St->Artist || St->bDirty || C->bWorking || C->Box || FVector::Dist2D(C->GetActorLocation(), St->GetActorLocation()) > 420) return;
	if (What < 0 || What > MAX_uint16) return;
	const EService Sv = St->Service(); FBodyMark M; M.Kind = (uint8)Sv; M.What = What; M.Ink = Ink; M.Spot = Spot;
	if (Sv == EService::Piercing ? (Spot >= Look::PierceSpots || What >= Look::Jewels) : (Spot >= Look::TattooSpots || (Sv == EService::Tattoo && !S()->KnowsDesign(What)))) return;
	if (Sv == EService::Laser)
	{
		const FBodyMark* Old = St->Guest->Look.Marks.FindByPredicate([&](const FBodyMark& X) { return X.Kind == 1 && X.Spot == Spot; }); if (!Old) return;
		M.What = Old->What; M.Ink = Old->Ink;
	}
	if (!TakeSupplies(Sv, Ink)) { PC->ClientNote(14, 0); return; }
	Pending.Add(St, M); St->Artist = C; C->bWorking = true; PC->ClientStart(St, Sv, M.What, M.Ink, Spot);
}
void AShopGameMode::Stand(AShopCharacter* C)
{
	if (C && C->Ride) { C->Ride->SetRider(nullptr); return; }
	AStation* St = C ? C->Seat : nullptr; if (!St || St->Artist) return;	// not while the needle is running
	St->Guest = nullptr; C->Sit(nullptr);
}
void AShopGameMode::Learn(AShopController*, FName Id)
{
	AShopGameState* G = S(); const FSkillDef* K = Shop::Skill(Id);
	if (!K || G->SkillPoints < 1 || G->Skilled(Id) || G->Points(K->Branch) != K->Tier - 1) return;
	--G->SkillPoints; G->SkillsOwned.Add(Id); G->Touch(); Save();
}
void AShopGameMode::Price(int32 I, int32 D) { AShopGameState* G = S(); if (G->PricePct.IsValidIndex(I)) { G->PricePct[I] = FMath::Clamp(G->PricePct[I] + FMath::Clamp(D, -10, 10), 50, 200); G->Touch(); } }

// ------------------------------------------------------------------ goals, events, decor and the neighbourhood
void AShopGameMode::NewDay()
{
	AShopGameState* G = S(); G->Web.Reset(); G->Goals.Reset(); WebIn = 40; Vip = Thieves = 0;
	TArray<EGoal> Can = {EGoal::Tattoo, EGoal::Quality, EGoal::Serve, EGoal::Earn, EGoal::Town}; if (G->Has("Shelf1") || G->Has("Case")) Can.Add(EGoal::Sell); if (G->Has("Bench")) Can.Add(EGoal::Mix); if (G->Has("Web")) Can.Add(EGoal::Web);
	for (int32 k = 0; k < 3; ++k)
	{
		const int32 J = FMath::RandHelper(Can.Num()); const EGoal Kind = Can[J]; Can.RemoveAt(J); const int32 L = G->Level; int32 N = 2;
		switch (Kind) { case EGoal::Tattoo: N = 2 + L / 2; break; case EGoal::Quality: N = 1 + L / 3; break; case EGoal::Serve: N = 5 + L; break; case EGoal::Earn: N = 200 + 130 * (L - 1); break; case EGoal::Sell: N = 5 + 2 * L; break; case EGoal::Mix: N = 4; break; default: break; }
		FGoal X; X.Kind = (uint8)Kind; X.Need = N; G->Goals.Add(X);
	}
	const bool bCalm = G->Day < 2 || FMath::FRand() < .4f; G->Event = bCalm ? EDayEvent::None : (EDayEvent)FMath::RandRange(1, (int32)EDayEvent::COUNT - 1);
	if (G->Event == EDayEvent::Thief && !G->Has("Shelf1") && !G->Has("Case")) G->Event = EDayEvent::Festival;
	EventAt = FMath::FRandRange(11.f, 16.f) * 60; bEventDone = G->Event < EDayEvent::Inspector;
	if (G->Event != EDayEvent::None) Note(16 + (uint8)G->Event); G->Touch();
}
void AShopGameMode::DayEvent()
{
	AShopGameState* G = S(); bEventDone = true;
	if (G->Event == EDayEvent::Influencer) Vip = 1;
	if (G->Event == EDayEvent::Thief) Thieves = 1 + G->Level / 4;
	if (G->Event == EDayEvent::Inspector)
	{
		const int32 N = 60 + 25 * G->Level;
		if (G->Hygiene >= 70) { G->Earn(N); G->Reputation = FMath::Min(5.f, G->Reputation + .15f); Gain(20); Note(22, N); } else { G->Money -= N; G->Today.Spent += N; G->Reputation = FMath::Max(1.f, G->Reputation - .15f); G->Touch(); Note(23, N); }
	}
}
void AShopGameMode::Count(EGoal K, int32 N)
{
	AShopGameState* G = S();
	for (FGoal& X : G->Goals) if (X.Kind == (uint8)K && X.Have < X.Need)
	{
		X.Have = FMath::Min(X.Need, X.Have + N); if (X.Have < X.Need) { G->Touch(); continue; }
		const int32 Pay = G->GoalPay(); G->Earn(Pay); Note(16, Pay); Gain(15);
	}
}
void AShopGameMode::Style(AShopController* PC, int32 Slot, int32 I)
{
	AShopGameState* G = S(); if (Slot < 0 || Slot >= (int32)EDecor::COUNT || !Shop::Decor(Slot).IsValidIndex(I)) return;
	const FDecorDef& D = Shop::Decor(Slot)[I];
	if (!G->OwnsStyle(Slot, I))
	{
		if (G->Level < D.Level) return; if (G->Money < D.Cost) { PC->ClientNote(1, 0); return; }
		G->Money -= D.Cost; G->Today.Spent += D.Cost; G->StyleOwned.Add(Slot * 16 + I);
	}
	G->Style[Slot] = I; G->Touch(); Save();
}
void AShopGameMode::NameShop(const FString& N) { FString X = N.Left(26).TrimStartAndEnd(); X.ReplaceInline(TEXT("\n"), TEXT(" ")); S()->ShopName = X; S()->Touch(); Save(); }
ADeliveryBox* AShopGameMode::Hand(AShopCharacter* C, int32 I, int32 Qty, int32 Pay)
{
	const FTransform T(C->GetActorLocation()); ADeliveryBox* B = GetWorld()->SpawnActorDeferred<ADeliveryBox>(ADeliveryBox::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	B->Product = I; B->Qty = Qty; B->Pay = Pay; B->FinishSpawning(T); B->SetCarrier(C); return B;
}
void AShopGameMode::TownBuy(AShopController* PC, AShopCharacter* C, int32 I)
{
	AShopGameState* G = S(); if (!C || !Shop::Products().IsValidIndex(I) || !G->CanStock(I)) return;
	const FString Tag = FString::Printf(TEXT("sup_%d"), Shop::Supplier(I)); bool bNear = false;
	for (TActorIterator<AShopProp> It(GetWorld()); It; ++It) bNear |= It->ShopTag == Tag && FVector::Dist2D(It->GetActorLocation(), C->GetActorLocation()) < 450;
	if (!bNear) return;
	const bool bTrunk = C->Box != nullptr; if (bTrunk && (!Scooter || Scooter->Trunk.Num() >= AScooter::Room || FVector::Dist2D(Scooter->GetActorLocation(), C->GetActorLocation()) > 2000)) { PC->ClientNote(31, 0); return; }
	const int32 Cost = G->TownCost(I), Qty = Shop::Products()[I].BoxQty; if (G->Money < Cost) { PC->ClientNote(1, 0); return; }
	G->Money -= Cost; G->Today.Spent += Cost;
	if (bTrunk) Scooter->Trunk.Add(FIntVector(I, Qty, 0)); else Hand(C, I, Qty, 0);
	PC->ClientNote(bTrunk ? 30 : 29, 0); Count(EGoal::Town, 1); G->Touch();
}
void AShopGameMode::Pack(AShopController* PC, AShopCharacter* C, int32 I)
{
	AShopGameState* G = S(); if (!C || !G->Web.IsValidIndex(I)) return;
	if (C->Box) { PC->ClientNote(31, 0); return; }
	const FWebOrder O = G->Web[I]; TArray<int32> Left = G->Stock; for (uint8 k : O.Items) if (--Left[k] < 0) { PC->ClientNote(14, 0); return; }
	G->Stock = Left; G->Web.RemoveAt(I); Hand(C, O.Items[0], O.Items.Num(), O.Pay); PC->ClientNote(33, 0); G->Touch();
}
void AShopGameMode::Unload(AShopCharacter* C, AScooter* K)
{
	if (!C || C->Box || C->Ride || !K || K->Rider || !K->Trunk.Num() || FVector::Dist2D(C->GetActorLocation(), K->GetActorLocation()) > 420) return;
	const FIntVector X = K->Trunk.Pop(); Hand(C, X.X, X.Y, X.Z);
}

static FTransform StaffHome(FName R)
{
	if (R == "Cashier") return FTransform(FRotator(0, 90, 0), Shop::Pos(2.6f, .15f));
	if (R == "Cleaner") return FTransform(FRotator(0, 90, 0), Shop::Pos(1.5f, 3.35f));
	if (R == "Stocker") return FTransform(FRotator(0, 180, 0), Shop::Pos(4.0f, 2.9f));
	if (R == "Piercer") return FTransform(FRotator(0, 90, 0), Shop::Pos(-3.2f, 5.1f));
	if (R == "LaserTech") return FTransform(FRotator(0, 90, 0), Shop::Pos(3.4f, 5.1f));
	return FTransform(FRotator(0, 90, 0), Shop::Pos(-.75f, .9f));
}
void AShopGameMode::Staff(float Dt)
{
	AShopGameState* G = S(); int32 K = 0;
	if (!Scooter && G->Has("Scooter")) Scooter = GetWorld()->SpawnActor<AScooter>(Shop::Pos(7.4f, -6.0f), FRotator(0, 90, 0));
	for (const FUpgradeDef& U : Shop::Upgrades()) if (U.Wage && ++K && G->Has(U.Id) && !Crew.ContainsByPredicate([&](const AStaff* W) { return W && W->Duty == U.Id; }))
	{
		AStaff* W = GetWorld()->SpawnActorDeferred<AStaff>(AStaff::StaticClass(), StaffHome(U.Id)); W->Duty = U.Id; W->Seed = 40 + K * 11; W->FinishSpawning(StaffHome(U.Id)); Crew.Add(W);
	}
	for (int32 i = Crew.Num() - 1; i >= 0; --i)
	{
		AStaff* W = Crew[i]; if (!W) { Crew.RemoveAt(i); continue; }
		if (G->Has(W->Duty)) { Work(W, Dt); continue; }
		if (AStation* St = Cast<AStation>(W->Job)) if (St->Client && St->Client->State == ECustomerState::InService && !St->Artist) St->Client->State = ECustomerState::OnStation;	// hand the customer back
		W->Destroy(); Crew.RemoveAt(i);
	}
}
void AShopGameMode::Work(AStaff* W, float Dt)
{
	AShopGameState* G = S(); if (W->Moving()) return; W->Timer -= Dt;
	const EService Sv = W->Duty == "Apprentice" ? EService::Tattoo : W->Duty == "Piercer" ? EService::Piercing : W->Duty == "LaserTech" ? EService::Laser : EService::None;
	auto Home = [&] { W->Job = nullptr; W->bBusy = false; W->Go(StaffHome(W->Duty).GetLocation(), StaffHome(W->Duty).Rotator().Yaw); };
	if (Sv != EService::None)
	{
		if (AStation* St = Cast<AStation>(W->Job))
		{
			if (!St->Client || St->Client->State != ECustomerState::InService) { Home(); return; }
			if (!W->bBusy) { W->bBusy = true; W->Timer = 22; }
			else if (W->Timer <= 0) { Complete(St, FMath::FRandRange(.55f, .78f)); Home(); }
			return;
		}
		for (TActorIterator<AStation> It(GetWorld()); It; ++It)		// leaves a new customer to the players for a moment first
			if (It->Service() == Sv && It->Client && !It->Artist && It->Client->State == ECustomerState::OnStation && It->Client->Patience < .85f && TakeSupplies(Sv, It->Client->Ink))
			{ W->Job = *It; It->Client->State = ECustomerState::InService; W->Go(It->StandSpot(), 180); return; }
	}
	else if (W->Duty == "Cashier")
	{
		if (W->Timer > 0) return; W->Timer = 4;
		for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) if (It->State == ECustomerState::AtRegister && !It->Moving() && It->Slot == 0) { CheckOut(*It); break; }
	}
	else if (W->Duty == "Cleaner")
	{
		if (AStation* St = Cast<AStation>(W->Job))
		{
			if (!St->bDirty) { Home(); return; }
			if (!W->bBusy) { W->bBusy = true; W->Timer = 4; } else if (W->Timer <= 0) { St->bDirty = false; G->Hygiene = FMath::Min(100.f, G->Hygiene + 4); G->Touch(); Home(); }
			return;
		}
		for (TActorIterator<AStation> It(GetWorld()); It; ++It) if (It->bDirty) { W->Job = *It; W->Go(It->StandSpot(), 180); return; }
		if (W->Timer <= 0) { W->Timer = 8; if (G->Hygiene < 90) { G->Hygiene += 5; G->Touch(); } }
	}
	else if (W->Duty == "Stocker")
	{
		ADeliveryBox* B = Cast<ADeliveryBox>(W->Job);
		if (B && !W->bCarrying)
		{
			if (B->Carrier) { Home(); return; }		// a player was faster
			W->bCarrying = true; B->SetActorEnableCollision(false); B->AttachToActor(W, FAttachmentTransformRules::KeepWorldTransform); B->SetActorRelativeLocation(FVector(45, 0, 95)); B->SetActorRelativeRotation(FRotator::ZeroRotator);
			W->Go(Shop::IsRetail(Shop::Products()[B->Product].Cat) ? Shop::Pos(3.95f, 1.6f) : Shop::Pos(.2f, 3.0f), Shop::IsRetail(Shop::Products()[B->Product].Cat) ? 0 : -90); return;
		}
		if (B) { Unpack(B); W->bCarrying = false; Home(); return; }
		W->bCarrying = false;
		if (W->Timer <= 0) { W->Timer = 1; for (TActorIterator<ADeliveryBox> It(GetWorld()); It; ++It) if (!It->Carrier && !It->Pay) { W->Job = *It; W->Go(It->GetActorLocation() * FVector(1, 1, 0) + FVector(0, -55, 0), 90); return; } }
	}
}
void AShopGameMode::Unpack(ADeliveryBox* B) { S()->Stock[B->Product] += B->Qty; S()->Touch(); B->Destroy(); }
void AShopGameMode::Dismiss(FName R) { const FUpgradeDef* U = Shop::Upgrade(R); if (U && U->Wage && S()->Owned.Remove(R)) { S()->Touch(); Save(); } }

// ------------------------------------------------------------------ saving
void AShopGameMode::Save()
{
	const AShopGameState* G = S(); UShopSave* V = NewObject<UShopSave>(this); const auto& P = Shop::Products();
	V->Money = G->Money; V->XP = G->XP; V->Level = G->Level; V->SkillPoints = G->SkillPoints; V->Day = G->bDayOver ? G->Day + 1 : G->Day; V->Reputation = G->Reputation; V->Hygiene = G->Hygiene;
	V->Owned = G->Owned; V->SkillsOwned = G->SkillsOwned; V->Reviews = G->Reviews; V->Style = G->Style; V->StyleOwned = G->StyleOwned; V->ShopName = G->ShopName; V->Art = G->Art;
	for (int32 i = 0; i < P.Num(); ++i) { V->Stock.Add(P[i].Id, G->Stock[i]); V->PricePct.Add(P[i].Id, G->PricePct[i]); }
	auto Keep = [&](int32 I, int32 Qty, int32 Pay) { if (Pay > 0) V->Money += Pay; else V->Stock[P[I].Id] += Qty; };	// unopened boxes and parcels are not lost
	for (TActorIterator<ADeliveryBox> It(GetWorld()); It; ++It) if (!It->IsActorBeingDestroyed()) Keep(It->Product, It->Qty, It->Pay);
	if (Scooter) for (const FIntVector& X : Scooter->Trunk) Keep(X.X, X.Y, X.Z);
	if (!UGameplayStatics::SaveGameToSlot(V, UShopGameInstance::Slot(TEXT("Shop")), 0)) UE_LOG(LogTemp, Error, TEXT("Could not write the save game"));
}
void AShopGameMode::Load()
{
	const UShopSave* V = Cast<UShopSave>(UGameplayStatics::LoadGameFromSlot(UShopGameInstance::Slot(TEXT("Shop")), 0)); AShopGameState* G = S(); if (!V || !G) return;
	const auto& P = Shop::Products();
	G->Money = V->Money; G->XP = V->XP; G->Level = V->Level; G->SkillPoints = V->SkillPoints; G->Day = V->Day; G->Reputation = V->Reputation; G->Hygiene = V->Hygiene;
	G->Owned = V->Owned; G->SkillsOwned = V->SkillsOwned; G->Reviews = V->Reviews; G->Style = V->Style; G->Style.SetNumZeroed((int32)EDecor::COUNT); G->StyleOwned = V->StyleOwned; G->ShopName = V->ShopName; if (G->ShopName == TEXT("استودیو تتو") || G->ShopName == TEXT("TATTOO STUDIO")) G->ShopName.Empty(); G->Art = V->Art;
	for (int32 i = 0; i < P.Num(); ++i) { if (const int32* N = V->Stock.Find(P[i].Id)) G->Stock[i] = *N; if (const int32* N = V->PricePct.Find(P[i].Id)) G->PricePct[i] = *N; }
	G->Touch();
}

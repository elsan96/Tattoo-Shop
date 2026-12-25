#include "ShopGameState.h"
#include "ShopTown.h"
#include "ShopOnline.h"
#include "ShopGameMode.h"
#include "Engine/NetDriver.h"
#include "Engine/NetConnection.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

AShopGameState::AShopGameState()
{
	Stock.Init(0, Shop::Products().Num()); PricePct.Init(100, Shop::Products().Num());
	auto Give = [&](const TCHAR* Id, int32 N) { Stock[Shop::ProductIndex(Id)] = N; };
	Give(TEXT("InkBlack"), 8); Give(TEXT("InkRed"), 3); Give(TEXT("Needle"), 10); Give(TEXT("Glove"), 12); Give(TEXT("Balm"), 6); Give(TEXT("Pins"), 8);
	Style.Init(0, (int32)EDecor::COUNT); SetNetUpdateFrequency(10.f);
}
void AShopGameState::BeginPlay() { Super::BeginPlay(); if (GetNetMode() != NM_DedicatedServer) GetWorld()->SpawnActor<ATown>(); }
bool AShopGameState::KnowsDesign(int32 I) const
{
	const auto& D = Shop::Designs(); if (!D.IsValidIndex(I)) return false;
	return StreetArt(I) ? Art.Contains(FName(*D[I].Name)) : D[I].Level <= Level;
}
bool AShopGameState::StreetArt(int32 I)
{
	static const TSet<FString> Street = {TEXT("Rose"), TEXT("Dagger"), TEXT("Snake"), TEXT("Butterfly"), TEXT("Eye"), TEXT("Mandala"), TEXT("Wave")};
	return I >= 0 && I < 12 && Street.Contains(Shop::Designs()[I].Name);
}
int32 AShopGameState::JobPrice(EService S, int32 Design, int32 Ink) const
{
	const auto& D = Shop::Designs(); return FMath::RoundToInt(ServicePrice(S) * (S == EService::Tattoo && D.IsValidIndex(Design) ? D[Design].Pay / 100.f * Shop::InkPay(Ink) : 1.f));
}
float AShopGameState::DayFactor(int32 I) const { FRandomStream R(Day * 7919 + I * 104729); R.FRand(); return R.FRandRange(.85f, 1.2f); }
int32 AShopGameState::Deal() const
{
	FRandomStream R(Day * 15485863); R.FRand(); const auto& P = Shop::Products();
	for (int32 k = 0; k < 200; ++k) { const int32 I = R.RandRange(0, P.Num() - 1); if (P[I].Cat != ECategory::Special && P[I].Level <= 2 + Day / 3) return I; }
	return 0;
}
int32 AShopGameState::TownCost(int32 I) const { return FMath::Max(1, FMath::RoundToInt(OrderCost(I) * (I == Deal() ? .5f : .75f))); }
bool AShopGameState::CanStock(int32 I) const
{
	const FProductDef& P = Shop::Products()[I];
	return P.Level <= Level && P.Cat != ECategory::Special && (P.Cat != ECategory::Jewellery || Has("Case")) && (P.Cat != ECategory::Material || Has("Bench"));
}
void AShopGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AShopGameState, Money); DOREPLIFETIME(AShopGameState, XP); DOREPLIFETIME(AShopGameState, Level); DOREPLIFETIME(AShopGameState, SkillPoints);
	DOREPLIFETIME(AShopGameState, Reputation); DOREPLIFETIME(AShopGameState, Hygiene); DOREPLIFETIME(AShopGameState, Day); DOREPLIFETIME(AShopGameState, Clock);
	DOREPLIFETIME(AShopGameState, bOpen); DOREPLIFETIME(AShopGameState, bDayOver); DOREPLIFETIME(AShopGameState, Stock); DOREPLIFETIME(AShopGameState, PricePct);
	DOREPLIFETIME(AShopGameState, Owned); DOREPLIFETIME(AShopGameState, SkillsOwned); DOREPLIFETIME(AShopGameState, Reviews); DOREPLIFETIME(AShopGameState, Today);
	DOREPLIFETIME(AShopGameState, Style); DOREPLIFETIME(AShopGameState, StyleOwned); DOREPLIFETIME(AShopGameState, ShopName); DOREPLIFETIME(AShopGameState, Art); DOREPLIFETIME(AShopGameState, Event); DOREPLIFETIME(AShopGameState, Goals); DOREPLIFETIME(AShopGameState, Web);
}
bool AShopGameState::TagUnlocked(const FString& Tag) const
{
	for (const FUpgradeDef& U : Shop::Upgrades()) if (*U.Tag && Tag == U.Tag) return Has(U.Id);
	return true;
}
bool AShopGameState::Unlocked(EService S) const
{
	return S == EService::Tattoo || (S == EService::Piercing && Has("Piercing")) || (S == EService::Laser && Has("Laser"));
}
int32 AShopGameState::ServicePrice(EService S) const
{
	float P = 0;
	if (S == EService::Tattoo) P = (44 + Level * 8) * (Skilled("Ink2") ? 1.25f : 1.f) * (Skilled("Ink3") ? 1.5f : 1.f) * (1 + .03f * Art.Num());
	if (S == EService::Piercing) P = (50 + Level * 6) * (Skilled("Prc3") ? 1.6f : 1.f);
	if (S == EService::Laser) P = (140 + Level * 12) * (Skilled("Las3") ? 1.6f : 1.f);
	return FMath::RoundToInt(P * (1 + .04f * Decor()));
}
int32 AShopGameState::ProductPrice(int32 I) const
{
	const FProductDef& P = Shop::Products()[I];
	return FMath::Max(1, FMath::RoundToInt(P.Price * PricePct[I] / 100.f * (P.Cat == ECategory::Punk && Skilled("Ret3") ? 1.4f : 1.f)));
}
int32 AShopGameState::OrderCost(int32 I) const
{
	const FProductDef& P = Shop::Products()[I];
	const int32 Box = Shop::IsRetail(P.Cat) ? P.Cost * P.BoxQty : P.Cost;
	return FMath::RoundToInt(Box * (Skilled("Ret2") ? .8f : 1.f) * DayFactor(I));
}
bool AShopGameState::CanSell(int32 I) const
{
	const FProductDef& P = Shop::Products()[I];
	if (P.Level > Level || !Shop::IsRetail(P.Cat)) return false;
	if (P.Cat == ECategory::Jewellery) return Has("Case");
	int32 Place = 0; for (int32 k = 0; k < I; ++k) Place += Shop::Products()[k].Cat == ECategory::Aftercare || Shop::Products()[k].Cat == ECategory::Punk;
	return Place < 8 ? Has("Shelf1") : Has("Shelf2");		// eight kinds fit on a shelf unit
}
int32 AShopGameState::Points(EBranch B) const
{
	int32 N = 0; for (FName S : SkillsOwned) if (const FSkillDef* D = Shop::Skill(S)) N += D->Branch == B; return N;
}
bool AShopGameState::Specialism(EBranch& Out) const
{
	int32 Best = 1; bool bTie = true;
	for (int32 b = 0; b < (int32)EBranch::COUNT; ++b)
	{
		const int32 N = Points((EBranch)b);
		if (N > Best) { Best = N; Out = (EBranch)b; bTie = false; } else if (N == Best) bTie = true;
	}
	return Best >= 2 && !bTie;
}
int32 AShopGameState::Wages() const { int32 W = 0; for (const FUpgradeDef& U : Shop::Upgrades()) if (Has(U.Id)) W += U.Wage; return W; }
void AShopGameState::AddXP(int32 Amount)
{
	XP += Amount;
	while (XP >= Shop::XPForLevel(Level)) { XP -= Shop::XPForLevel(Level); ++Level; ++SkillPoints; }
	Touch();
}
void AShopGameState::Review(int32 Stars, uint8 Reason)
{
	Stars = FMath::Clamp(Stars, 1, 5);
	Reputation = FMath::Clamp(FMath::Lerp(Reputation, (float)Stars, .08f), 1.f, 5.f);
	FReview R; R.Stars = Stars; R.Reason = Reason; Reviews.Insert(R, 0); if (Reviews.Num() > 12) Reviews.SetNum(12);
	Touch();
}

void UShopGameInstance::Init()
{
	Super::Init(); Online = MakeShared<FShopOnline>();
	Settings = Cast<UShopSettings>(UGameplayStatics::LoadGameFromSlot(Slot(TEXT("Settings")), 0));
	if (!Settings) Settings = NewObject<UShopSettings>(this);
	Shop::bPersian = (Settings->bPersian || FParse::Param(FCommandLine::Get(), TEXT("ShopPersian"))) && !FParse::Param(FCommandLine::Get(), TEXT("ShopEnglish"));
	if (GEngine) GEngine->OnNetworkFailure().AddWeakLambda(this, [this](UWorld*, UNetDriver*, ENetworkFailure::Type, const FString& E) { LastError = E; });
	if (GEngine) GEngine->OnTravelFailure().AddWeakLambda(this, [this](UWorld*, ETravelFailure::Type, const FString& E) { LastError = E; });
}
void UShopGameInstance::SaveSettings() { Settings->bPersian = Shop::bPersian; UGameplayStatics::SaveGameToSlot(Settings, Slot(TEXT("Settings")), 0); }
bool UShopGameInstance::HasSave() { return UGameplayStatics::DoesSaveGameExist(Slot(TEXT("Shop")), 0); }
FString UShopGameInstance::Slot(const TCHAR* N) { return FString(N) + (FParse::Param(FCommandLine::Get(), TEXT("ShopTest")) || FParse::Param(FCommandLine::Get(), TEXT("ShopNetTest")) || FParse::Param(FCommandLine::Get(), TEXT("ShopMenuShot")) ? TEXT("_Test") : TEXT("")); }
void UShopGameInstance::Host(bool bContinue) { bLoadSave = bContinue; LastError.Empty(); UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/L_Shop"), true, TEXT("listen?bUseIPSockets")); }
bool UShopGameInstance::Client() const { return GetWorld() && GetWorld()->GetNetMode() == NM_Client; }
void UShopGameInstance::GoOnline()
{
	UWorld* W = GetWorld(); if (!W || !W->GetAuthGameMode<AShopGameMode>() || Online->State != FShopOnline::EState::Off) return;
	if (W->GetNetDriver() && W->GetNetDriver()->ClientConnections.Num()) { Online->Error = Shop::T(FTx{TEXT("a friend is already here by address; ask them to leave first"), TEXT("یه دوست با آدرس IP وصله؛ اول باید بره بیرون")}); return; }
	Online->Host([this](bool b)
	{
		UWorld* X = GetWorld(); if (!b) return; if (!X || !X->GetAuthGameMode<AShopGameMode>()) { Online->Leave(); return; }
		auto Open = [X](bool bEpic) { GEngine->ShutdownWorldNetDriver(X); FURL U = X->URL; U.RemoveOption(TEXT("bUseIPSockets")); U.RemoveOption(TEXT("listen")); U.AddOption(TEXT("listen")); if (!bEpic) U.AddOption(TEXT("bUseIPSockets")); return X->Listen(U); };
		if (!Open(true)) { Online->Leave(); Online->Error = Shop::T(FTx{TEXT("the room could not be opened"), TEXT("اتاق آنلاین باز نشد")}); Open(false); }
	});
}
void UShopGameInstance::Join(const FString& Address)
{
	LastError.Empty(); Settings->LastAddress = Address; SaveSettings(); FString Code;
	if (FShopOnline::IsCode(Address, Code))
	{
		Online->Find(Code, [this](const FString& To) { APlayerController* PC = GetFirstLocalPlayerController(); if (To.IsEmpty()) LastError = Online->Error; else if (PC) PC->ClientTravel(To, TRAVEL_Absolute); }); return;
	}
	if (APlayerController* PC = GetFirstLocalPlayerController()) PC->ClientTravel(Address, TRAVEL_Absolute);
}

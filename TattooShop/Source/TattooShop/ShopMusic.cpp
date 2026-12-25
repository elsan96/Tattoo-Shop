#include "ShopMusic.h"
#include "ShopGameState.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"

void UShopMusic::Initialize(FSubsystemCollectionBase& C)
{
	Super::Initialize(C); const TCHAR* Names[Places] = {TEXT("Menu"), TEXT("Shop"), TEXT("Street")}; Players.SetNum(Places);
	for (int32 p = 0; p < Places; ++p) for (int32 i = 0;; ++i)
	{
		const FString N = FString::Printf(TEXT("S_%s_%d"), Names[p], i), Path = TEXT("/Game/Music/") + N; if (!FPackageName::DoesPackageExist(Path)) break;
		if (USoundBase* S = LoadObject<USoundBase>(nullptr, *(Path + TEXT(".") + N))) { Songs[p].Add(S); Keep.Add(S); }
	}
	FWorldDelegates::OnWorldCleanup.AddUObject(this, &UShopMusic::Forget); bReady = true;
}
void UShopMusic::Deinitialize() { bReady = false; FWorldDelegates::OnWorldCleanup.RemoveAll(this); Players.Empty(); Super::Deinitialize(); }
void UShopMusic::Forget(UWorld* W, bool, bool)
{
	if (W != GetGameInstance()->GetWorld()) return;
	for (int32 p = 0; p < Players.Num(); ++p) { if (Players[p]) Players[p]->DestroyComponent(); Players[p] = nullptr; Level[p] = 0; Wait[p] = 0; }
}
int32 UShopMusic::Where() const
{
	const UWorld* W = GetGameInstance()->GetWorld(); if (!W) return Menu; if (!W->GetGameState<AShopGameState>() || W->GetMapName().Contains(TEXT("L_Menu"))) return Menu;
	const APlayerController* PC = GetGameInstance()->GetFirstLocalPlayerController(); const APawn* P = PC ? PC->GetPawn() : nullptr; if (!P) return Shop;
	const FVector L = P->GetActorLocation(); return FMath::Abs(L.X) < 520 && L.Y < 420 && L.Y > -1000 ? Shop : Street;	// the walls of the shop
}
float UShopMusic::Heard(int32 p) const { return Players.IsValidIndex(p) && Players[p] && Players[p]->IsPlaying() ? Level[p] : -1; }
void UShopMusic::ToEnd(int32 p) { if (Players[p] && Players[p]->Sound) Players[p]->Play(FMath::Max(0.f, Players[p]->Sound->GetDuration() - 2)); }
void UShopMusic::Next(int32 p)
{
	if (Queue[p].IsEmpty())	// a new round in a new order, never the same song twice in a row
	{
		for (int32 i = 0; i < Songs[p].Num(); ++i) Queue[p].Insert(i, FMath::RandHelper(i + 1));
		if (Queue[p].Num() > 1 && Queue[p].Last() == Last[p]) Queue[p].Swap(0, Queue[p].Num() - 1);
	}
	Last[p] = Queue[p].Pop(); USoundBase* S = Songs[p][Last[p]];
	if (!Players[p]) { Players[p] = UGameplayStatics::CreateSound2D(GetGameInstance()->GetWorld(), S, 1, 1, 0, nullptr, false, false); if (!Players[p]) { Wait[p] = 5; return; } Players[p]->bIsUISound = true; }
	else Players[p]->SetSound(S);
	Players[p]->SetVolumeMultiplier(0.001f); Players[p]->Play(); Wait[p] = 2; UE_LOG(LogTemp, Display, TEXT("MUSIC %s"), *S->GetName());
}
void UShopMusic::Tick(float Dt)
{
	const UShopGameInstance* GI = Cast<UShopGameInstance>(GetGameInstance()); UWorld* W = GI ? GI->GetWorld() : nullptr; if (!W || !GI->Settings || !W->HasBegunPlay() || W->bIsTearingDown) return;
	Dt = FMath::Min(Dt, .1f); const int32 Here = Where(); const float Loud = GI->Settings->MusicVolume * GI->Settings->MusicVolume;	// squared: the slider feels even to the ear
	for (int32 p = 0; p < Places; ++p)
	{
		if (Songs[p].IsEmpty()) continue; Wait[p] -= Dt; Level[p] = FMath::FInterpConstantTo(Level[p], p == Here ? 1.f : 0.f, Dt, .7f);
		if (p == Here && Wait[p] <= 0 && (!Players[p] || !Players[p]->IsPlaying())) Next(p);
		if (Players[p]) Players[p]->SetVolumeMultiplier(FMath::Max(Level[p] * Loud, 0.0001f));
	}
}

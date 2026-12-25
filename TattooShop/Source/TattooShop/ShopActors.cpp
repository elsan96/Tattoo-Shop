#include "ShopActors.h"
#include "ShopBody.h"
#include "ShopCharacter.h"
#include "ShopGameState.h"
#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

static AShopGameState* GS(const AActor* A) { return A->GetWorld() ? A->GetWorld()->GetGameState<AShopGameState>() : nullptr; }

// ------------------------------------------------------------------ props
AShopProp::AShopProp()
{
	PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh"); Mesh->SetMobility(EComponentMobility::Movable);
}
void AShopProp::BeginPlay()
{
	Super::BeginPlay(); BaseYaw = GetActorRotation().Yaw;
	SetActorTickEnabled(ShopTag == TEXT("door"));
	if (ShopTag == TEXT("door")) Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);	// it swings open as you walk up
	// the replicated state may arrive after this actor, so poll instead of binding once
	if (!ShopTag.IsEmpty()) GetWorldTimerManager().SetTimer(Poll, this, &AShopProp::Refresh, .4f, true, 0.f);
}
void AShopProp::Refresh()
{
	const AShopGameState* S = GS(this); if (!S) return;
	FString Room = ShopTag; const bool bWall = Room.RemoveFromStart(TEXT("wall_"));
	if (Room == TEXT("scooter")) { SetShown(false); return; }		// the real scooter is spawned once it is bought
	SetShown(bWall ? !S->TagUnlocked(Room) : S->TagUnlocked(Room));
}
void AShopProp::SetShown(bool b) 
{
	if (b == bShown) return;
	bShown = b; SetActorHiddenInGame(!b); SetActorEnableCollision(b);
	TArray<AActor*> Kids; GetAttachedActors(Kids);		// lamps that belong to this piece
	for (AActor* A : Kids) if (A->GetRootComponent()) A->GetRootComponent()->SetVisibility(b, true);
}
void AShopProp::Tick(float Dt)
{
	Super::Tick(Dt);	// only the door ticks
	bool bNear = false; const FVector C = Shop::Pos(2.715f, -4.1f);
	for (TActorIterator<ACustomer> It(GetWorld()); It && !bNear; ++It) bNear = FVector::Dist2D(It->GetActorLocation(), C) < 150;
	for (TActorIterator<AShopCharacter> It(GetWorld()); It && !bNear; ++It) bNear = FVector::Dist2D(It->GetActorLocation(), C) < 150;
	DoorYaw = FMath::FInterpTo(DoorYaw, bNear ? -95.f : 0.f, Dt, 5.f);
	SetActorRotation(FRotator(0, BaseYaw + DoorYaw, 0));
}
FString AShopProp::Prompt(const AShopCharacter* Who) const
{
	const AShopGameState* S = GS(this); if (!S || !bShown || !Who) return {};
	if (const ADeliveryBox* B = Who->Box)
	{
		if (B->Pay > 0) return ShopTag == TEXT("post") ? Shop::T(TEXT("Post the parcel: "), TEXT("پست کردن بسته: ")) + Shop::Money(B->Pay) : FString();
		const ECategory Cat = Shop::Products()[B->Product].Cat;
		if ((ShopTag.StartsWith(TEXT("shelf")) && (Cat == ECategory::Aftercare || Cat == ECategory::Punk)) || (ShopTag == TEXT("case") && Cat == ECategory::Jewellery) || (ShopTag == TEXT("sink") && !Shop::IsRetail(Cat)))
			return Shop::T(TEXT("Unpack "), TEXT("چیدن ")) + Shop::T(Shop::Products()[B->Product].Name);
		if (ShopTag == TEXT("trash")) return Shop::T(TEXT("Throw the box away"), TEXT("دور انداختن جعبه"));
		return {};
	}
	if (ShopTag == TEXT("computer")) return Shop::T(TEXT("Use the laptop"), TEXT("لپ‌تاپ مغازه"));
	if (ShopTag.StartsWith(TEXT("sup_"))) return Shop::T(TEXT("Shop at "), TEXT("خرید از ")) + Shop::T(Shop::SupplierName(ShopTag[4] - TEXT('0')));
	if (ShopTag.StartsWith(TEXT("art_"))) return S->Art.Contains(FName(*ShopTag.Mid(4))) ? FString() : Shop::T(TEXT("Photograph this art: unlocks a tattoo design"), TEXT("عکس گرفتن از نقاشی: طرح تتوی جدید"));
	if (ShopTag == TEXT("bench")) return Shop::T(TEXT("Mix special inks"), TEXT("ترکیب جوهر خاص"));
	if (ShopTag == TEXT("mirror")) return Shop::T(TEXT("Change your look"), TEXT("تغییر ظاهر"));
	if (ShopTag == TEXT("door") && !S->bOpen && !S->bDayOver) return Shop::T(TEXT("Open the shop"), TEXT("باز کردن مغازه"));
	if (ShopTag == TEXT("mop") && S->Hygiene < 95) return Shop::T(TEXT("Mop the floor"), TEXT("تی کشیدن مغازه"));
	if (ShopTag == TEXT("register"))
		for (TActorIterator<ACustomer> It(GetWorld()); It; ++It) if (It->State == ECustomerState::AtRegister && It->Bill > 0)
			return Shop::T(TEXT("Check out: "), TEXT("حساب کردن: ")) + Shop::Money(It->Bill);
	return {};
}

// ------------------------------------------------------------------ stock on display
AStockDisplay::AStockDisplay() { RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); }
void AStockDisplay::BeginPlay()
{
	Super::BeginPlay(); FTimerHandle H; GetWorldTimerManager().SetTimer(H, this, &AStockDisplay::Refresh, .5f, true, .1f);
}
void AStockDisplay::Refresh()
{
	const AShopGameState* S = GS(this); if (!S || S->Stock == Shown) return;
	if (!S->Has(Unit == 2 ? "Case" : Unit ? "Shelf2" : "Shelf1")) return;
	Shown = S->Stock; for (auto& C : Sets) if (C) C->DestroyComponent(); Sets.Reset();
	const auto& P = Shop::Products(); int32 SlotI = 0;
	for (int32 i = 0; i < P.Num(); ++i)
	{
		const bool bCase = P[i].Cat == ECategory::Jewellery;
		if (!Shop::IsRetail(P[i].Cat) || bCase != (Unit == 2)) continue;
		const int32 Place = SlotI++;
		if (!bCase && Place / 8 != Unit) continue;		// 12 shelf products: 8 on the first unit, 4 on the second
		UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Meshes/SM_%s.SM_%s"), P[i].Mesh, P[i].Mesh));
		if (!M || S->Stock[i] <= 0) continue;
		auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(RootComponent); C->RegisterComponent(); Sets.Add(C);
		const FVector Size = M->GetBoundingBox().GetSize(); const float W = FMath::Max(Size.X, 3.f) * 1.12f, Dp = FMath::Max(Size.Y, 3.f) * 1.2f;
		// the display's local X runs along the shelf, local -Y... +Y faces the customer
		const float Left = bCase ? -52.f + Place * 21.f : (Place % 2 ? 4.f : -54.f), Room = bCase ? 18.f : 50.f, Depth = bCase ? 36.f : 34.f;
		const float Z = bCase ? 78.8f : 22.f + (Place % 8 / 2) * 50.f;
		const int32 Cols = FMath::Max(1, (int32)(Room / W)), Rows = FMath::Max(1, (int32)(Depth / Dp));
		for (int32 k = 0; k < FMath::Min(S->Stock[i], Cols * Rows * 2); ++k)
		{
			const int32 Layer = k / (Cols * Rows), c = k % Cols, r = (k / Cols) % Rows;
			if (Layer && Size.Z > 18) break;
			C->AddInstance(FTransform(FRotator(0, (k * 37 % 9) - 4.f, 0), FVector(Left + W * (c + .5f), Depth / 2 - Dp * (r + .5f), Z + Layer * Size.Z)));
		}
	}
}

// ------------------------------------------------------------------ stations
AStation::AStation()
{
	bReplicates = true; bAlwaysRelevant = true;
	RootComponent = Zone = CreateDefaultSubobject<UBoxComponent>("Zone"); Zone->SetBoxExtent(FVector(55, 105, 60)); Zone->SetRelativeLocation(FVector::ZeroVector);
	Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly); Zone->SetCollisionResponseToAllChannels(ECR_Ignore); Zone->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}
void AStation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AStation, Kind); DOREPLIFETIME(AStation, ShopTag); DOREPLIFETIME(AStation, Client); DOREPLIFETIME(AStation, Artist); DOREPLIFETIME(AStation, Guest); DOREPLIFETIME(AStation, bDirty);
}
bool AStation::Available() const { const AShopGameState* S = GS(this); return S && S->TagUnlocked(ShopTag) && !Client && !Guest && !bDirty; }
FVector AStation::StandSpot() const { return GetActorLocation() + FVector(Kind == 2 ? 75 : 95, 0, 0); }
FString AStation::Prompt(const AShopCharacter* Who) const
{
	const AShopGameState* S = GS(this); if (!S || !S->TagUnlocked(ShopTag) || !Who || Who->Box) return {};
	if (bDirty) return Shop::T(TEXT("Clean and sterilise the station"), TEXT("تمیز و استریل کردن میز کار"));
	if (Client && !Artist && Client->State == ECustomerState::OnStation)
	{
		if (Service() != EService::Laser && (S->Stock[Shop::ProductIndex(TEXT("Needle"))] < 1 || S->Stock[Shop::ProductIndex(TEXT("Glove"))] < 1)) return Shop::T(TEXT("Out of needles or gloves: order more"), TEXT("سوزن یا دستکش تموم شده، سفارش بده"));
		if (Service() == EService::Tattoo && S->Stock[Client->Ink] < 1) return Shop::T(TEXT("You are out of: "), TEXT("تموم شده: ")) + Shop::T(Shop::Products()[Client->Ink].Name);
		return Service() == EService::Tattoo ? Shop::T(TEXT("Start the tattoo: "), TEXT("شروع تتو: ")) + Shop::DesignName(Client->Design) + Shop::T(TEXT(", "), TEXT("، ")) + Look::SpotName(EService::Tattoo, Client->Spot) + Shop::T(TEXT(", "), TEXT("، ")) + Shop::T(Shop::Products()[Client->Ink].Name) : Service() == EService::Piercing ? Shop::T(TEXT("Start the piercing"), TEXT("شروع پیرسینگ")) : Shop::T(TEXT("Start the laser session"), TEXT("شروع لیزر"));
	}
	if (Client || Artist) return {};
	if (Guest) return Guest == Who ? FString() : Service() == EService::Tattoo ? Shop::T(TEXT("Tattoo your friend"), TEXT("تتو زدن برای دوستت")) : Service() == EService::Piercing ? Shop::T(TEXT("Pierce your friend"), TEXT("پیرسینگ زدن برای دوستت")) : Shop::T(TEXT("Remove your friend's tattoo"), TEXT("پاک کردن تتوی دوستت"));
	return Service() == EService::Tattoo ? Shop::T(TEXT("Lie down: a friend can tattoo you"), TEXT("دراز بکش تا دوستت برات تتو بزنه")) : Service() == EService::Piercing ? Shop::T(TEXT("Lie down: a friend can pierce you"), TEXT("دراز بکش تا دوستت برات پیرسینگ بزنه")) : Shop::T(TEXT("Lie down for tattoo removal"), TEXT("دراز بکش برای پاک کردن تتو"));
}

// ------------------------------------------------------------------ boxes
ADeliveryBox::ADeliveryBox()
{
	bReplicates = true; SetReplicateMovement(true); PrimaryActorTick.bCanEverTick = true;
	RootComponent = Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh"); Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName("BlockAllDynamic"); Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> M(TEXT("/Game/Meshes/SM_DeliveryBox.SM_DeliveryBox")); if (M.Succeeded()) Mesh->SetStaticMesh(M.Object);
}
void ADeliveryBox::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(ADeliveryBox, Product); DOREPLIFETIME(ADeliveryBox, Qty); DOREPLIFETIME(ADeliveryBox, Pay); DOREPLIFETIME(ADeliveryBox, Carrier);
}
void ADeliveryBox::SetCarrier(AShopCharacter* C)
{
	if (Carrier) Carrier->Box = nullptr;
	const AShopCharacter* Old = Carrier; Carrier = C; if (C) C->Box = this;
	SetReplicateMovement(!C); OnRep_Carrier();
	if (!C && Old) SetActorLocationAndRotation(FVector(Old->GetActorLocation() + Old->GetActorForwardVector() * 70) * FVector(1, 1, 0) + FVector(0, 0, 1), FRotator(0, Old->GetActorRotation().Yaw, 0));
}
void ADeliveryBox::OnRep_Carrier() { SetActorEnableCollision(Carrier == nullptr); }
void ADeliveryBox::Tick(float Dt)
{
	Super::Tick(Dt);
	if (Carrier) { const FRotator Y(0, Carrier->GetControlOrBaseYaw(), 0); SetActorLocationAndRotation(Carrier->GetActorLocation() + Y.RotateVector(FVector(58, 0, -22)), Y); }
}
FString ADeliveryBox::Prompt(const AShopCharacter* Who) const
{
	if (Carrier || !Who || Who->Box) return {};
	if (Pay > 0) return Shop::T(TEXT("Pick up the parcel: post it at the mailbox outside"), TEXT("برداشتن بسته: بندازش توی صندوق پست بیرون"));
	return Shop::T(TEXT("Pick up: "), TEXT("برداشتن: ")) + Shop::T(Shop::Products()[Product].Name) + FString::Printf(TEXT(" ×%d"), Qty);
}

// ------------------------------------------------------------------ customers
ACustomer::ACustomer()
{
	bReplicates = true; SetReplicateMovement(true); PrimaryActorTick.bCanEverTick = true; SetNetUpdateFrequency(20.f);
	RootComponent = Capsule = CreateDefaultSubobject<UCapsuleComponent>("Capsule"); Capsule->InitCapsuleSize(32, 92);
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly); Capsule->SetCollisionResponseToAllChannels(ECR_Ignore); Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Body = CreateDefaultSubobject<USkeletalMeshComponent>("Body"); Body->SetupAttachment(Capsule); Body->SetRelativeLocationAndRotation(FVector(0, 0, -92), FRotator(0, -90, 0)); Dress = CreateDefaultSubobject<UShopBody>("Dress"); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void ACustomer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACustomer, Look); DOREPLIFETIME(ACustomer, State); DOREPLIFETIME(ACustomer, Want); DOREPLIFETIME(ACustomer, Design); DOREPLIFETIME(ACustomer, Spot); DOREPLIFETIME(ACustomer, Marks); DOREPLIFETIME(ACustomer, Ink); DOREPLIFETIME(ACustomer, Patience);
	DOREPLIFETIME(ACustomer, MoveSpeed); DOREPLIFETIME(ACustomer, Basket); DOREPLIFETIME(ACustomer, Bill); DOREPLIFETIME(ACustomer, Special); DOREPLIFETIME(ACustomer, Station);
}
void ACustomer::BeginPlay()
{
	Super::BeginPlay(); LastPos = GetActorLocation();
	if (HasAuthority() && Look == 255) Look = FMath::RandHelper(250);
	OnRep_Look();
}
void ACustomer::OnRep_Look()
{
	if (Look == 255) return;
	const FLook L = Shown(); Jewels = 0; for (const FBodyMark& M : Marks) Jewels += M.Kind == 2; Dress->Dress(Body, L); Anims.Reset(); for (int32 i = 0; i < 4; ++i) Anims.Add(UShopBody::Anim(L, i));	// the same wardrobe the players use
	Playing = -1;
}
FLook ACustomer::Shown() const { FLook L = FLook::Random(Look); L.Marks.Append(Marks); return L; }
void ACustomer::OnRep_Marks()
{
	if (Look == 255 || !Body->GetSkeletalMeshAsset()) return; int32 N = 0; for (const FBodyMark& M : Marks) N += M.Kind == 2;
	if (N != Jewels) OnRep_Look(); else Dress->EndWork(Shown());	// new jewellery needs new parts, ink only a new picture
}
void ACustomer::Go(ECustomerState S, const FVector& To, float FaceYaw)
{
	// get off the furniture before walking
	SetActorLocation(FVector(GetActorLocation().X, GetActorLocation().Y, 92));
	State = S; Path = Shop::Route(GetActorLocation(), To); EndYaw = FaceYaw; ForceNetUpdate();
}
void ACustomer::Settle() { MoveSpeed = 0; SetActorRotation(FRotator(0, EndYaw, 0)); }
void ACustomer::Tick(float Dt)
{
	Super::Tick(Dt);
	if (HasAuthority())
	{
		if (Path.Num())
		{
			FVector T = Path[0]; T.Z = 92; const FVector D = T - GetActorLocation(); const float Dist = D.Size2D(); const float V = Special == 2 ? 230 : 135;
			MoveSpeed = V;
			if (Dist < V * Dt + 1)
			{
				SetActorLocation(T); Path.RemoveAt(0); if (!Path.Num()) Settle();
			}
			else
			{
				SetActorLocation(GetActorLocation() + D.GetSafeNormal2D() * V * Dt);
				SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0, D.Rotation().Yaw, 0), Dt, 7));
			}
		}
	}
	Animate(Dt);
}
void ACustomer::Animate(float Dt)
{
	int32 Want2 = 0; const bool bWalk = MoveSpeed > 1;
	if (bWalk) Want2 = 1; else if (State == ECustomerState::Sofa) Want2 = 2; else if (State == ECustomerState::OnStation || State == ECustomerState::InService) Want2 = 3;
	if (Want2 != Playing && Anims.IsValidIndex(Want2) && Anims[Want2]) { Playing = Want2; Body->PlayAnimation(Anims[Want2], true); }
	if (bWalk) Body->SetPlayRate(MoveSpeed / 135.f);
}
FString ACustomer::Prompt(const AShopCharacter* Who) const
{
	if (Who && Special == 2) return Shop::T(TEXT("Catch the thief!"), TEXT("دزد رو بگیر!"));
	if (!Who || Who->Box) return {};
	if (State == ECustomerState::AtDesk && MoveSpeed < 1)
	{
		const FString W = Want == EService::Tattoo ? Shop::T(TEXT("Book the tattoo"), TEXT("قبول مشتری تتو")) : Want == EService::Piercing ? Shop::T(TEXT("Book the piercing"), TEXT("قبول مشتری پیرسینگ")) : Shop::T(TEXT("Book the laser session"), TEXT("قبول مشتری لیزر"));
		const AShopGameState* S = GS(this); return !S ? W : (Special == 1 ? FString(TEXT("★ ")) : FString()) + W + (Want == EService::Tattoo ? TEXT(" - ") + Shop::DesignName(Design) + TEXT(" ") + FString::ChrN(Shop::Stars(Design), TEXT('★')) + Shop::T(TEXT(", "), TEXT("، ")) + Shop::T(Shop::Products()[Ink].Name) : FString()) + TEXT(" (") + Shop::Money(S->JobPrice(Want, Design, Ink)) + TEXT(")");
	}
	if (State == ECustomerState::AtRegister && Bill > 0 && MoveSpeed < 1) return Shop::T(TEXT("Check out: "), TEXT("حساب کردن: ")) + Shop::Money(Bill);
	if (State == ECustomerState::OnStation && Station) return Station->Prompt(Who);
	return {};
}

// ------------------------------------------------------------------ staff
AStaff::AStaff()
{
	bReplicates = true; SetReplicateMovement(true); PrimaryActorTick.bCanEverTick = true; SetNetUpdateFrequency(20.f); RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
	Body = CreateDefaultSubobject<USkeletalMeshComponent>("Body"); Body->SetupAttachment(RootComponent); Body->SetRelativeRotation(FRotator(0, -90, 0)); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); Dress = CreateDefaultSubobject<UShopBody>("Dress");
}
void AStaff::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const { Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(AStaff, Seed); DOREPLIFETIME(AStaff, MoveSpeed); DOREPLIFETIME(AStaff, bBusy); }
void AStaff::BeginPlay()
{
	Super::BeginPlay(); FLook L = FLook::Random(Seed); L.Tint = 1;		// the crew wears black
	Dress->Dress(Body, L); for (int32 i : {0, 1, 4}) Anims.Add(UShopBody::Anim(L, i));
}
void AStaff::Go(const FVector& To, float FaceYaw) { Path = Shop::Route(GetActorLocation(), To); EndYaw = FaceYaw; bBusy = false; }
void AStaff::Tick(float Dt)
{
	Super::Tick(Dt);
	if (HasAuthority())
	{
		if (Path.Num())
		{
			FVector T = Path[0]; T.Z = 0; const FVector D = T - GetActorLocation(); constexpr float V = 150; MoveSpeed = V;
			if (D.Size2D() < V * Dt + 1) { SetActorLocation(T); Path.RemoveAt(0); if (!Path.Num()) { MoveSpeed = 0; SetActorRotation(FRotator(0, EndYaw, 0)); } }
			else { SetActorLocation(GetActorLocation() + D.GetSafeNormal2D() * V * Dt); SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0, D.Rotation().Yaw, 0), Dt, 7)); }
		}
		else MoveSpeed = 0;
	}
	const int32 Want = MoveSpeed > 1 ? 1 : bBusy ? 2 : 0;
	if (Want != Playing && Anims.IsValidIndex(Want) && Anims[Want]) { Playing = Want; Body->PlayAnimation(Anims[Want], true); }
}

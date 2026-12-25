#pragma once
#include "CoreMinimal.h"
#include "ShopData.generated.h"

UENUM() enum class EService : uint8 { None, Tattoo, Piercing, Laser };
UENUM() enum class EBranch : uint8 { Ink, Piercing, Laser, Retail, Care, COUNT };
UENUM() enum class ECategory : uint8 { Aftercare, Punk, Jewellery, Supply, Ink, Material, Special };	// up to Jewellery it is sold on the shelves; Special is mixed, never ordered
UENUM() enum class ECustomerState : uint8 { Arriving, AtDesk, ToSofa, Sofa, ToStation, OnStation, InService, ToShelf, Browsing, ToRegister, AtRegister, Leaving };

UENUM() enum class EDecor : uint8 { Floor, Walls, Door, Awning, Lamps, Sign, COUNT };
UENUM() enum class EDayEvent : uint8 { None, Rain, Festival, Inspector, Influencer, Thief, COUNT };
UENUM() enum class EGoal : uint8 { Tattoo, Quality, Sell, Serve, Earn, Mix, Town, Web, COUNT };

/** Text in both languages; the player picks one in the menu. */
struct FTx { const TCHAR* En; const TCHAR* Fa; };

struct FProductDef { const TCHAR* Id; FTx Name; const TCHAR* Mesh; ECategory Cat; int32 Cost, Price, Level, BoxQty; };
struct FUpgradeDef { const TCHAR* Id; FTx Name; FTx Desc; int32 Cost, Level; const TCHAR* Needs; const TCHAR* Tag; int32 Wage; };
/** One mix: 1 ink base + 1 material gives Qty bottles. */
struct FRecipeDef { const TCHAR* Out; const TCHAR* Material; int32 Level, Qty; };
struct FSkillDef { const TCHAR* Id; FTx Name; FTx Desc; EBranch Branch; int32 Tier; };

/** One choice on the decor page: a material for floors and walls, a colour for the rest. */
struct FDecorDef { FTx Name; int32 Cost, Level; const TCHAR* Mat; FLinearColor Color; };

namespace Shop
{
	extern bool bPersian;
	FString T(const FTx& X);
	inline FString T(const TCHAR* En, const TCHAR* Fa) { return bPersian ? Fa : En; }
	const TArray<FProductDef>& Products();
	const TArray<FUpgradeDef>& Upgrades();
	const TArray<FSkillDef>& Skills();
	const TArray<FRecipeDef>& Recipes();
	const TArray<FDecorDef>& Decor(int32 Slot);
	FTx DecorSlot(int32 Slot);
	FTx EventName(EDayEvent E);
	FTx EventText(EDayEvent E);
	FString GoalText(EGoal K, int32 Need);
	/** Which of the four suppliers across the road sells this: 0 ink, 1 metal, 2 medical, 3 punk. */
	int32 Supplier(int32 Product);
	FTx SupplierName(int32 K);
	bool TownOnly(int32 Product);
	inline bool IsRetail(ECategory C) { return C <= ECategory::Jewellery; }
	inline bool IsInk(ECategory C) { return C == ECategory::Ink || C == ECategory::Special; }
	FLinearColor InkColor(int32 Product);
	/** What a tattoo in this ink pays, compared with plain black. */
	float InkPay(int32 Product);
	int32 ProductIndex(const FString& Id);
	const FUpgradeDef* Upgrade(FName Id);
	const FSkillDef* Skill(FName Id);
	FTx BranchName(EBranch B);
	FTx BranchTitle(EBranch B);
	int32 XPForLevel(int32 Level);
	FString Money(int64 V);
	/** Blender metres (Y forward, right-handed) to Unreal centimetres. */
	inline FVector Pos(float X, float Y, float Z = 0) { return FVector(X * 100, -Y * 100, Z * 100); }

	/** One ready tattoo. Harder ones come with a higher level and pay more. */
	struct FDesign { FString Name, Fa; int32 Level = 1, Pay = 100; float Length = 0; TArray<TArray<FVector2f>> Strokes; };
	const TArray<FDesign>& Designs();
	FString DesignName(int32 I);
	/** 1 easy .. 5 master work */
	int32 Stars(int32 I);
	/** How many designs a shop of exactly this level gets. */
	int32 NewDesigns(int32 Level);
	constexpr int32 DesignLevels = 30;
	/** Walkable route between two points, following the shop's fixed aisles. */
	TArray<FVector> Route(const FVector& From, const FVector& To);
	FVector QueueSpot(int32 I);
	FVector SofaSpot(int32 I);
}

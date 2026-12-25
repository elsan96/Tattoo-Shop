#include "ShopUI.h"
#include "ShopCharacter.h"
#include "ShopGameState.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using Shop::T;

namespace UI
{
const FLinearColor Pink(1.f, .06f, .32f), Cyan(.1f, .72f, 1.f), Dim(.52f, .53f, .58f), Good(.2f, .85f, .4f), Bad(1.f, .2f, .16f);
FSlateFontInfo Font(int32 Size, bool bBold)
{
	auto Load = [](const TCHAR* F) -> TSharedRef<const FCompositeFont>
	{
		auto C = MakeShared<FStandaloneCompositeFont>(NAME_None, FPaths::ProjectContentDir() / F, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		C->FallbackTypeface.Typeface.AppendFont(NAME_None, FPaths::ProjectContentDir() / TEXT("Data/Symbols.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);	// stars and ticks
		return C;
	};
	static const TSharedRef<const FCompositeFont> Regular = Load(TEXT("Data/Vazirmatn-Regular.ttf")), Bold = Load(TEXT("Data/Vazirmatn-Bold.ttf"));
	return FSlateFontInfo(bBold ? Bold : Regular, Size);
}
const FSlateBrush* Panel() { static FSlateRoundedBoxBrush B(FLinearColor(.012f, .012f, .016f, .94f), 14.f, FLinearColor(1, 1, 1, .08f), 1.f); return &B; }
const FSlateBrush* Card() { static FSlateRoundedBoxBrush B(FLinearColor(.035f, .036f, .045f, .95f), 9.f); return &B; }
const FSlateBrush* Solid() { static FSlateColorBrush B(FLinearColor::White); return &B; }
static FButtonStyle Make(FLinearColor N, FLinearColor O)
{
	FButtonStyle S; S.SetNormal(FSlateRoundedBoxBrush(N, 8.f)); S.SetHovered(FSlateRoundedBoxBrush(O, 8.f)); S.SetPressed(FSlateRoundedBoxBrush(N * .7f, 8.f)); S.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(.03f, .03f, .035f, .8f), 8.f));
	S.SetNormalPadding(FMargin(14, 7)); S.SetPressedPadding(FMargin(14, 8, 14, 6)); return S;
}
const FButtonStyle* Button() { static FButtonStyle S = Make(FLinearColor(.07f, .072f, .09f), FLinearColor(.13f, .13f, .17f)); return &S; }
const FButtonStyle* Accent() { static FButtonStyle S = Make(FLinearColor(.62f, .02f, .16f), FLinearColor(.95f, .05f, .28f)); return &S; }
TSharedRef<SWidget> Text(TAttribute<FString> X, int32 Size, FLinearColor C, bool bBold)
{
	return SNew(STextBlock).Font(Font(Size, bBold)).ColorAndOpacity(C).AutoWrapText(true).TextFlowDirection(ETextFlowDirection::Auto)
		.Text(X.IsBound() ? TAttribute<FText>::CreateLambda([X] { return FText::FromString(X.Get()); }) : TAttribute<FText>(FText::FromString(X.Get())));
}
TSharedRef<SWidget> Btn(TAttribute<FString> X, TFunction<void()> F, bool bAccent, TAttribute<bool> En, int32 Size)
{
	return SNew(SButton).ButtonStyle(bAccent ? Accent() : Button()).IsEnabled(En).HAlign(HAlign_Center).VAlign(VAlign_Center).IsFocusable(false).OnClicked_Lambda([F] { F(); return FReply::Handled(); })[
		SNew(STextBlock).Font(Font(Size, bAccent)).TextFlowDirection(ETextFlowDirection::Auto).Text(X.IsBound() ? TAttribute<FText>::CreateLambda([X] { return FText::FromString(X.Get()); }) : TAttribute<FText>(FText::FromString(X.Get())))];
}
static TSharedRef<SWidget> Bar(TAttribute<float> P, FLinearColor C, float H = 6)
{
	return SNew(SBox).HeightOverride(H)[SNew(SProgressBar).BackgroundImage(Card()).FillImage(Solid()).FillColorAndOpacity(C).BorderPadding(FVector2D::ZeroVector).Percent(TAttribute<TOptional<float>>::CreateLambda([P] { return TOptional<float>(P.Get()); }))];
}
}
#define LIVE(...) TAttribute<FString>::CreateLambda([this]() -> FString { __VA_ARGS__; })

// ================================================================== HUD
AShopGameState* SShopHUD::G() const { return PC.IsValid() ? PC->GetWorld()->GetGameState<AShopGameState>() : nullptr; }
FString SShopHUD::Task() const
{
	const AShopGameState* S = G(); if (!S) return {};
	if (S->bDayOver) return T(TEXT("The day is over: read the report on the laptop (Tab)"), TEXT("روز تموم شد: گزارش رو از لپ‌تاپ ببین (Tab)"));
	for (const TCHAR* N : {TEXT("Needle"), TEXT("Glove"), TEXT("InkBlack")}) if (S->Stock[Shop::ProductIndex(N)] < 3) return T(TEXT("Supplies are low: order more, then unpack at the sink"), TEXT("لوازم داره تموم میشه: سفارش بده و کنار روشویی بچین"));
	if (S->Day == 1 && !S->Has("Shelf1") && S->Money >= 150) return T(TEXT("Buy your first shelf on the laptop (Tab), under Upgrades"), TEXT("اولین قفسه‌ت رو از لپ‌تاپ بخر (Tab)، بخش خرید و ارتقا"));
	if (!S->bOpen && S->Clock < 21 * 60) return T(TEXT("Stock the shelves, then open the shop at the front door"), TEXT("قفسه‌ها رو پر کن، بعد از در ورودی مغازه رو باز کن"));
	if (S->SkillPoints > 0) return T(TEXT("You have a skill point: spend it on the laptop (Tab)"), TEXT("یه امتیاز مهارت داری: از لپ‌تاپ خرجش کن (Tab)"));
	if (S->Hygiene < 50) return T(TEXT("The shop is dirty: use the mop"), TEXT("مغازه کثیفه: تی بکش"));
	return {};
}
void SShopHUD::Construct(const FArguments& A)
{
	PC = A._PC; SetVisibility(EVisibility::HitTestInvisible);
	auto Stat = [&](TAttribute<FString> V, FLinearColor C) { const TSharedRef<SWidget> X = UI::Text(V, 17, C, true); StaticCastSharedRef<STextBlock>(X)->SetAutoWrapText(false); return SNew(SBox).Padding(FMargin(12, 0))[X]; };
	TSharedRef<SVerticalBox> Notes = SNew(SVerticalBox);
	for (int32 i = 0; i < 4; ++i) Notes->AddSlot().AutoHeight().Padding(0, 3)[SNew(SBorder).BorderImage(UI::Panel()).Padding(FMargin(14, 7)).Visibility_Lambda([this, i] { return PC.IsValid() && PC->Notes.IsValidIndex(i) && FPlatformTime::Seconds() - PC->Notes[i].Value < 5 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[UI::Text(TAttribute<FString>::CreateLambda([this, i] { return PC.IsValid() && PC->Notes.IsValidIndex(i) ? PC->Notes[i].Key : FString(); }), 14)]];
	ChildSlot[SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 18)[SNew(SBorder).BorderImage(UI::Panel()).Padding(FMargin(10, 8))[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? Shop::Money(S->Money) : FString()), UI::Good)]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? FString::Printf(TEXT("%s %d   %02d:%02d"), *T(TEXT("Day"), TEXT("روز")), S->Day, (int32)S->Clock / 60, (int32)S->Clock % 60) : FString()), FLinearColor::White)]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? FString::Printf(TEXT("%s %d"), *T(TEXT("Level"), TEXT("سطح")), S->Level) : FString()), UI::Cyan)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(90)[UI::Bar(TAttribute<float>::CreateLambda([this] { auto* S = G(); return S ? (float)S->XP / Shop::XPForLevel(S->Level) : 0.f; }), UI::Cyan)]]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? FString::Printf(TEXT("★ %.1f"), S->Reputation) : FString()), FLinearColor(1, .7f, .15f))]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? FString::Printf(TEXT("%s %d%%"), *T(TEXT("Clean"), TEXT("تمیزی")), (int32)S->Hygiene) : FString()), UI::Dim)]]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 78)[SNew(SBox).MaxDesiredWidth(720)[UI::Text(LIVE(return Task()), 14, FLinearColor(1, .82f, .45f))]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(5).HeightOverride(5)[SNew(SImage).Image(UI::Solid()).ColorAndOpacity_Lambda([this] { return PC.IsValid() && !PC->PromptText.IsEmpty() ? UI::Pink : FLinearColor(1, 1, 1, .55f); })]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 110, 0, 0)[SNew(SBorder).BorderImage(UI::Panel()).Padding(FMargin(16, 8)).Visibility_Lambda([this] { return PC.IsValid() && !PC->PromptText.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
			[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[UI::Text(FString(TEXT("E")), 17, UI::Pink, true)] + SHorizontalBox::Slot().AutoWidth()[UI::Text(LIVE(return PC.IsValid() ? PC->PromptText : FString()), 16)]]]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24, 18)[SNew(SBorder).BorderImage(UI::Panel()).Padding(FMargin(14, 9))[UI::Text(LIVE(
			const AShopGameState* S = G(); if (!S) return FString(); FString X = T(TEXT("Today's goals"), TEXT("مأموریت‌های امروز"));
			for (const FGoal& Q : S->Goals) X += TEXT("\n") + FString(Q.Have >= Q.Need ? TEXT("✓ ") : TEXT("• ")) + Shop::GoalText((EGoal)Q.Kind, Q.Need) + (Q.Have >= Q.Need ? FString() : FString::Printf(TEXT(" (%d)"), Q.Have));
			if (S->Event != EDayEvent::None) X += TEXT("\n★ ") + T(Shop::EventName(S->Event)); return X), 13)]]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(24)[Notes]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(24)[UI::Text(LIVE(
			const AShopCharacter* C = PC.IsValid() ? Cast<AShopCharacter>(PC->GetPawn()) : nullptr;
			if (C && C->Box) return T(TEXT("G  put the box down"), TEXT("G  زمین گذاشتن جعبه"));
			return T(TEXT("WASD move   E use   V view   Tab laptop   Esc menu"), TEXT("WASD حرکت   E استفاده   V تغییر دید   Tab لپ‌تاپ   Esc منو"))), 12, UI::Dim)]];
}

// ================================================================== computer
SShopComputer::~SShopComputer() { if (State.IsValid()) State->Changed.Remove(H); }
/** Only rebuild the page when something on it changed, not on every clock tick. */
uint32 SShopComputer::Hash() const
{
	const AShopGameState* S = State.Get(); if (!S) return 0;
	uint32 X = HashCombine(GetTypeHash(S->Money), GetTypeHash(S->Level * 1000 + S->SkillPoints)); X = HashCombine(X, S->Owned.Num() * 100 + S->SkillsOwned.Num() + S->bDayOver * 7777);
	for (int32 V : S->Style) X = HashCombine(X, V); X = HashCombine(X, S->StyleOwned.Num() * 13 + S->Web.Num() * 501 + (int32)S->Event); for (const FGoal& V : S->Goals) X = HashCombine(X, V.Have); X = HashCombine(X, GetTypeHash(S->ShopName));
	for (int32 V : S->Stock) X = HashCombine(X, V); for (int32 V : S->PricePct) X = HashCombine(X, V); return HashCombine(X, S->Reviews.Num() * 31 + S->Today.Income + S->Today.Lost);
}
void SShopComputer::Construct(const FArguments& A)
{
	PC = A._PC; Tab = A._Tab; State = PC.IsValid() ? PC->GetWorld()->GetGameState<AShopGameState>() : nullptr;
	if (State.IsValid()) { H = State->Changed.AddSP(this, &SShopComputer::Build); if (State->bDayOver) Tab = 3; }
	const FTx Tabs[] = {{TEXT("Order stock"), TEXT("سفارش جنس")}, {TEXT("Grow the shop"), TEXT("خرید و ارتقا")}, {TEXT("Skills"), TEXT("تخصص‌ها")}, {TEXT("Report"), TEXT("گزارش")}, {TEXT("Mix inks"), TEXT("ترکیب جوهر")}, {TEXT("Staff"), TEXT("کارمندها")}, {TEXT("Decor"), TEXT("دکور")}, {TEXT("Online"), TEXT("سفارش آنلاین")}};
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	if (Tab >= 10) Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[UI::Text(T(Shop::SupplierName(Tab - 10)), 22, UI::Pink, true)];
	else for (int32 i : {0, 4, 1, 6, 5, 7, 2, 3}) Row->AddSlot().AutoWidth().Padding(4)[UI::Btn(T(Tabs[i]), [this, i] { Tab = i; Shown = 0; Build(); }, false, true, 13)];
	Row->AddSlot().FillWidth(1)[SNullWidget::NullWidget];
	Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0)[UI::Text(LIVE(return State.IsValid() ? Shop::Money(State->Money) : FString()), 18, UI::Good, true)];
	Row->AddSlot().AutoWidth().Padding(4)[UI::Btn(T(TEXT("Close"), TEXT("بستن")), [this] { if (PC.IsValid()) PC->CloseUI(); }, true)];
	ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(1180).HeightOverride(720)[SNew(SBorder).BorderImage(UI::Panel()).Padding(20)[SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Row] + SVerticalBox::Slot().FillHeight(1).Padding(0, 14, 0, 0)[SAssignNew(Page, SBox)]]]];
	Build();
}
void SShopComputer::Build()
{
	const uint32 X = Hash(); if (!State.IsValid() || !Page || (X == Shown && X) || (NameBox && NameBox->HasKeyboardFocus())) return; Shown = X; NameBox.Reset();
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
	if (Tab == 0) Orders(*V); else if (Tab == 1 || Tab == 5) Upgrades(*V); else if (Tab == 2) SkillTree(*V); else if (Tab == 4) Mixing(*V); else if (Tab == 6) Decor(*V); else if (Tab == 7) WebOrders(*V); else if (Tab >= 10) Supplier(*V, Tab - 10); else Report(*V);
	Page->SetContent(SNew(SScrollBox) + SScrollBox::Slot()[V]);
}
static TSharedRef<SWidget> CardRow(TSharedRef<SWidget> L, TSharedRef<SWidget> R)
{
	return SNew(SBorder).BorderImage(UI::Card()).Padding(FMargin(16, 10))[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[L] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 0)[R]];
}
void SShopComputer::Orders(SVerticalBox& V)
{
	const AShopGameState* S = State.Get(); const auto& P = Shop::Products(); auto C = PC;
	const FTx Cats[] = {{TEXT("Aftercare"), TEXT("مراقبت تتو و پیرسینگ")}, {TEXT("Punk gear"), TEXT("اجناس پانکی")}, {TEXT("Piercing jewellery"), TEXT("زیورآلات پیرسینگ")}, {TEXT("Work supplies"), TEXT("لوازم کار")}, {TEXT("Inks"), TEXT("جوهرها")}, {TEXT("Materials for special inks"), TEXT("مواد ساخت جوهر خاص")}};
	for (int32 c : {3, 4, 5, 0, 1, 2})
	{
		V.AddSlot().AutoHeight().Padding(4, 12, 4, 4)[UI::Text(T(Cats[c]), 17, UI::Pink, true)];
		for (int32 i = 0; i < P.Num(); ++i) if ((int32)P[i].Cat == c)
		{
			const bool bTown = Shop::TownOnly(i), bCan = !bTown && S->CanStock(i); const int32 Cost = S->OrderCost(i);
			TSharedRef<SHorizontalBox> R = SNew(SHorizontalBox);
			if (c < 3 && bCan)
			{
				R->AddSlot().AutoWidth()[UI::Btn(FString(TEXT("−")), [C, i] { if (C.IsValid()) C->ServerPrice(i, -5); })];
				R->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0)[SNew(SBox).WidthOverride(90).HAlign(HAlign_Center)[UI::Text(FString::Printf(TEXT("%s (%d%%)"), *Shop::Money(S->ProductPrice(i)), S->PricePct[i]), 13)]];
				R->AddSlot().AutoWidth()[UI::Btn(FString(TEXT("+")), [C, i] { if (C.IsValid()) C->ServerPrice(i, 5); })];
			}
			const FString Lab = bCan ? T(TEXT("Order "), TEXT("سفارش ")) + Shop::Money(Cost) : S->Level < P[i].Level ? T(TEXT("Level "), TEXT("سطح ")) + FString::FromInt(P[i].Level) : bTown ? T(TEXT("Only in town"), TEXT("فقط توی محله")) : c == 5 ? T(TEXT("Needs the bench"), TEXT("نیاز به میز ترکیب")) : T(TEXT("Needs the case"), TEXT("نیاز به ویترین"));
			R->AddSlot().AutoWidth().Padding(14, 0, 0, 0)[SNew(SBox).WidthOverride(170)[UI::Btn(Lab, [C, i] { if (C.IsValid()) C->ServerOrder(i); }, true, bCan && S->Money >= Cost)]];
			const float Day = S->DayFactor(i); const FString Trend = Day > 1.08f ? T(TEXT("    ▲ dear today"), TEXT("    ▲ امروز گرونه")) : Day < .93f ? T(TEXT("    ▼ cheap today"), TEXT("    ▼ امروز ارزونه")) : FString();
			V.AddSlot().AutoHeight().Padding(4)[CardRow(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[UI::Text(T(P[i].Name) + Trend, 15, bCan ? FLinearColor::White : UI::Dim, true)]
				+ SVerticalBox::Slot().AutoHeight()[UI::Text(FString::Printf(TEXT("%s: %d    %s: %d"), *T(TEXT("In stock"), TEXT("موجودی")), S->Stock[i], *T(TEXT("Per box"), TEXT("تعداد جعبه")), P[i].BoxQty), 12, S->Stock[i] < 3 && bCan ? UI::Bad : UI::Dim)], R)];
		}
	}
}
void SShopComputer::Upgrades(SVerticalBox& V)
{
	const AShopGameState* S = State.Get(); auto C = PC;
	if (Tab == 5) V.AddSlot().AutoHeight().Padding(4, 8)[UI::Text(T(TEXT("Hiring costs once, wages are paid every evening. Wages now: "), TEXT("هزینه استخدام یک باره، ولی حقوق هر شب پرداخت میشه. حقوق فعلی: ")) + Shop::Money(S->Wages()), 15, FLinearColor(1, .82f, .45f))];
	for (const FUpgradeDef& U : Shop::Upgrades())
	{
		if ((U.Wage > 0) != (Tab == 5)) continue;
		const FName Id(U.Id); const bool bHas = S->Has(Id), bNeed = *U.Needs && !S->Has(U.Needs), bCan = !bHas && !bNeed && S->Level >= U.Level;
		const FString Lab = bHas ? T(TEXT("Owned"), TEXT("داری")) : S->Level < U.Level ? T(TEXT("Level "), TEXT("سطح ")) + FString::FromInt(U.Level) : bNeed ? T(TEXT("Needs: "), TEXT("نیاز به: ")) + T(Shop::Upgrade(U.Needs)->Name) : Shop::Money(U.Cost);
		FString D = T(U.Desc); if (U.Wage) D += FString::Printf(TEXT("  %s: %s"), *T(TEXT("Daily wage"), TEXT("حقوق روزانه")), *Shop::Money(U.Wage));
		V.AddSlot().AutoHeight().Padding(4)[CardRow(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[UI::Text(T(U.Name), 16, bHas ? UI::Good : FLinearColor::White, true)] + SVerticalBox::Slot().AutoHeight()[UI::Text(D, 13, UI::Dim)],
			SNew(SBox).WidthOverride(230)[bHas && U.Wage ? UI::Btn(T(TEXT("Dismiss"), TEXT("اخراج")), [C, Id] { if (C.IsValid()) C->ServerDismiss(Id); }) : UI::Btn(Lab, [C, Id] { if (C.IsValid()) C->ServerBuy(Id); }, true, bCan && S->Money >= U.Cost)])];
	}
}
void SShopComputer::Supplier(SVerticalBox& V, int32 K)
{
	const AShopGameState* S = State.Get(); const auto& P = Shop::Products(); auto C = PC; const int32 Deal = S->Deal();
	V.AddSlot().AutoHeight().Padding(4, 8)[UI::Text(T(TEXT("Cheaper than the laptop. You carry the box yourself, or put it on the scooter."), TEXT("ارزون‌تر از لپ‌تاپه. جعبه رو خودت می‌بری یا می‌ذاری روی اسکوتر.")), 15, FLinearColor(1, .82f, .45f))];
	if (Shop::Supplier(Deal) != K) V.AddSlot().AutoHeight().Padding(4, 0, 4, 8)[UI::Text(T(TEXT("Today's offer: "), TEXT("تخفیف امروز: ")) + T(P[Deal].Name) + TEXT(" - ") + T(Shop::SupplierName(Shop::Supplier(Deal))), 13, UI::Cyan)];
	for (int32 i = 0; i < P.Num(); ++i) if (P[i].Cat != ECategory::Special && Shop::Supplier(i) == K)
	{
		const bool bCan = S->CanStock(i); const int32 Cost = S->TownCost(i);
		const FString Lab = bCan ? Shop::Money(Cost) : S->Level < P[i].Level ? T(TEXT("Level "), TEXT("سطح ")) + FString::FromInt(P[i].Level) : P[i].Cat == ECategory::Material ? T(TEXT("Needs the bench"), TEXT("نیاز به میز ترکیب")) : T(TEXT("Needs the case"), TEXT("نیاز به ویترین"));
		FString N = T(P[i].Name); if (i == Deal) N += T(TEXT("   ★ today's offer"), TEXT("   ★ تخفیف امروز")); if (Shop::TownOnly(i)) N += T(TEXT("   (only here)"), TEXT("   (فقط اینجا)"));
		V.AddSlot().AutoHeight().Padding(4)[CardRow(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[UI::Text(N, 15, !bCan ? UI::Dim : i == Deal ? UI::Good : FLinearColor::White, true)]
			+ SVerticalBox::Slot().AutoHeight()[UI::Text(FString::Printf(TEXT("%s: %d    %s: %d    %s: %s"), *T(TEXT("In stock"), TEXT("موجودی")), S->Stock[i], *T(TEXT("Per box"), TEXT("تعداد جعبه")), P[i].BoxQty, *T(TEXT("On the laptop"), TEXT("قیمت لپ‌تاپ")), Shop::TownOnly(i) ? TEXT("-") : *Shop::Money(S->OrderCost(i))), 12, UI::Dim)],
			SNew(SBox).WidthOverride(180)[UI::Btn(Lab, [C, i] { if (C.IsValid()) C->ServerTownBuy(i); }, true, bCan && S->Money >= Cost)])];
	}
}
void SShopComputer::Decor(SVerticalBox& V)
{
	const AShopGameState* S = State.Get(); auto C = PC;
	V.AddSlot().AutoHeight().Padding(4, 8, 4, 4)[UI::Text(T(TEXT("Shop name on the sign"), TEXT("اسم مغازه روی تابلو")), 17, UI::Pink, true)];
	V.AddSlot().AutoHeight().Padding(4)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[SAssignNew(NameBox, SEditableTextBox).Font(UI::Font(16)).HintText(FText::FromString(T(TEXT("TATTOO STUDIO"), TEXT("استودیو تتو")))).Text(FText::FromString(S->ShopName)).HintText(FText::FromString(T(TEXT("TATTOO STUDIO"), TEXT("استودیو تتو"))))]
		+ SHorizontalBox::Slot().AutoWidth()[UI::Btn(T(TEXT("Put it on the sign"), TEXT("بزن روی تابلو")), [this, C] { if (C.IsValid() && NameBox) C->ServerRename(NameBox->GetText().ToString()); }, true)]];
	for (int32 s = 0; s < (int32)EDecor::COUNT; ++s)
	{
		V.AddSlot().AutoHeight().Padding(4, 14, 4, 4)[UI::Text(T(Shop::DecorSlot(s)), 17, UI::Pink, true)];
		TSharedRef<SWrapBox> W = SNew(SWrapBox).UseAllottedSize(true); const auto& D = Shop::Decor(s);
		for (int32 i = 0; i < D.Num(); ++i)
		{
			const bool bHas = S->OwnsStyle(s, i), bOn = S->Style[s] == i, bLevel = S->Level >= D[i].Level;
			const FString Lab = T(D[i].Name) + TEXT("\n") + (bOn ? T(TEXT("In use"), TEXT("استفاده شده")) : bHas ? T(TEXT("Use"), TEXT("استفاده کن")) : bLevel ? Shop::Money(D[i].Cost) : T(TEXT("Level "), TEXT("سطح ")) + FString::FromInt(D[i].Level));
			TSharedRef<SHorizontalBox> R = SNew(SHorizontalBox); if (!*D[i].Mat && s >= (int32)EDecor::Door) R->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[SNew(SBox).WidthOverride(14)[SNew(SImage).Image(UI::Solid()).ColorAndOpacity(D[i].Color)]];
			R->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(190).HeightOverride(62)[UI::Btn(Lab, [C, s, i] { if (C.IsValid()) C->ServerStyle(s, i); }, bOn, bOn || bHas || (bLevel && S->Money >= D[i].Cost), 13)]]; W->AddSlot().Padding(5)[R];
		}
		V.AddSlot().AutoHeight()[W];
	}
}
void SShopComputer::WebOrders(SVerticalBox& V)
{
	const AShopGameState* S = State.Get(); auto C = PC; const auto& P = Shop::Products();
	V.AddSlot().AutoHeight().Padding(4, 8)[UI::Text(!S->Has("Web") ? T(TEXT("Buy the online store first, under Grow the shop."), TEXT("اول فروشگاه آنلاین رو از «خرید و ارتقا» بخر.")) : S->Web.IsEmpty() ? T(TEXT("No orders now. They come in while the shop is open."), TEXT("الان سفارشی نیست. وقتی مغازه بازه سفارش میاد.")) : T(TEXT("Pack an order, then carry the parcel to the mailbox outside."), TEXT("سفارش رو بسته‌بندی کن و ببر بنداز توی صندوق پست بیرون.")), 15, FLinearColor(1, .82f, .45f))];
	for (int32 w = 0; w < S->Web.Num(); ++w)
	{
		FString N; TArray<int32> Left = S->Stock; bool bOk = true; for (uint8 i : S->Web[w].Items) { if (!P.IsValidIndex(i)) continue; if (!N.IsEmpty()) N += TEXT(" + "); N += T(P[i].Name); bOk &= --Left[i] >= 0; }
		V.AddSlot().AutoHeight().Padding(4)[CardRow(UI::Text(N, 15, bOk ? FLinearColor::White : UI::Dim), SNew(SBox).WidthOverride(210)[UI::Btn(bOk ? T(TEXT("Pack "), TEXT("بسته‌بندی ")) + Shop::Money(S->Web[w].Pay) : T(TEXT("Not in stock"), TEXT("موجود نیست")), [C, w] { if (C.IsValid()) { C->ServerPack(w); C->CloseUI(); } }, true, bOk)])];
	}
}
void SShopComputer::Mixing(SVerticalBox& V)
{
	const AShopGameState* S = State.Get(); auto C = PC; const auto& P = Shop::Products(); const int32 Base = Shop::ProductIndex(TEXT("InkBase"));
	V.AddSlot().AutoHeight().Padding(4, 8)[UI::Text(S->Has("Bench") ? T(TEXT("One ink base and one material make two bottles. Tattoos in special inks pay much more."), TEXT("یه بیس جوهر با یه ماده، دو تا شیشه جوهر خاص میده. تتو با جوهر خاص خیلی گرون‌تره.")) : T(TEXT("Buy the ink mixing bench first."), TEXT("اول باید میز ترکیب جوهر رو بخری.")), 15, FLinearColor(1, .82f, .45f))];
	V.AddSlot().AutoHeight().Padding(4)[UI::Text(T(P[Base].Name) + FString::Printf(TEXT(": %d"), S->Stock[Base]), 16, UI::Cyan, true)];
	for (int32 r = 0; r < Shop::Recipes().Num(); ++r)
	{
		const FRecipeDef& R = Shop::Recipes()[r]; const int32 O = Shop::ProductIndex(R.Out), M = Shop::ProductIndex(R.Material); const bool bCan = S->Has("Bench") && S->Level >= R.Level && S->Stock[Base] > 0 && S->Stock[M] > 0;
		auto Mix = [&](int32 N) { return UI::Btn(S->Level < R.Level ? T(TEXT("Level "), TEXT("سطح ")) + FString::FromInt(R.Level) : T(TEXT("Mix "), TEXT("ساخت ")) + FString::Printf(TEXT("×%d"), N), [C, r, N] { if (C.IsValid()) C->ServerMix(r, N); }, N == 1, bCan); };
		V.AddSlot().AutoHeight().Padding(4)[CardRow(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[SNew(SBox).WidthOverride(26).HeightOverride(38)[SNew(SImage).Image(UI::Solid()).ColorAndOpacity(Shop::InkColor(O))]]
			+ SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[UI::Text(FString::Printf(TEXT("%s (%d)"), *T(P[O].Name), S->Stock[O]), 16, FLinearColor::White, true)]
				+ SVerticalBox::Slot().AutoHeight()[UI::Text(FString::Printf(TEXT("%s + %s (%d)   %s ×%.1f"), *T(P[Base].Name), *T(P[M].Name), S->Stock[M], *T(TEXT("pay"), TEXT("دستمزد")), Shop::InkPay(O)), 13, UI::Dim)]],
			SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(4)[Mix(1)] + SHorizontalBox::Slot().AutoWidth().Padding(4)[Mix(5)])];
	}
}
void SShopComputer::SkillTree(SVerticalBox& V)
{
	const AShopGameState* S = State.Get(); auto C = PC; EBranch Sp;
	V.AddSlot().AutoHeight().Padding(4)[UI::Text(T(TEXT("Skill points: "), TEXT("امتیاز مهارت: ")) + FString::FromInt(S->SkillPoints), 18, UI::Cyan, true)];
	V.AddSlot().AutoHeight().Padding(4, 0, 4, 8)[UI::Text(S->Specialism(Sp) ? T(TEXT("Your shop is known as: "), TEXT("مغازه‌ت معروف شده به: ")) + T(Shop::BranchTitle(Sp))
		: T(TEXT("Lead with two skills in one branch and the shop becomes a specialist: far more customers of that kind."), TEXT("اگه توی یه شاخه با دو مهارت جلو باشی، مغازه تخصصی میشه و مشتری اون کار خیلی بیشتر میاد.")), 14, FLinearColor(1, .82f, .45f))];
	TSharedRef<SHorizontalBox> Cols = SNew(SHorizontalBox);
	for (int32 b = 0; b < (int32)EBranch::COUNT; ++b)
	{
		TSharedRef<SVerticalBox> Col = SNew(SVerticalBox); Col->AddSlot().AutoHeight().Padding(4)[UI::Text(T(Shop::BranchName((EBranch)b)), 15, UI::Pink, true)];
		for (const FSkillDef& K : Shop::Skills()) if ((int32)K.Branch == b)
		{
			const FName Id(K.Id); const bool bHas = S->Skilled(Id), bCan = !bHas && S->SkillPoints > 0 && S->Points(K.Branch) == K.Tier - 1;
			Col->AddSlot().AutoHeight().Padding(4)[SNew(SBorder).BorderImage(UI::Card()).Padding(12)[SNew(SBox).HeightOverride(142)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[UI::Text(T(K.Name), 14, bHas ? UI::Good : FLinearColor::White, true)] + SVerticalBox::Slot().FillHeight(1)[UI::Text(T(K.Desc), 12, UI::Dim)]
				+ SVerticalBox::Slot().AutoHeight()[UI::Btn(bHas ? T(TEXT("Learned"), TEXT("یاد گرفتی")) : T(TEXT("Learn"), TEXT("یاد گرفتن")), [C, Id] { if (C.IsValid()) C->ServerLearn(Id); }, true, bCan, 12)]]]];
		}
		Cols->AddSlot().FillWidth(1)[Col];
	}
	V.AddSlot().AutoHeight()[Cols];
}
void SShopComputer::Report(SVerticalBox& V)
{
	const AShopGameState* S = State.Get(); const FDayStats& D = S->Today; auto C = PC;
	auto Line = [&](const FString& L, const FString& R, FLinearColor Col = FLinearColor::White) { V.AddSlot().AutoHeight().Padding(4, 2)[CardRow(UI::Text(L, 15), UI::Text(R, 15, Col, true))]; };
	V.AddSlot().AutoHeight().Padding(4)[UI::Text(T(TEXT("Day "), TEXT("روز ")) + FString::FromInt(S->Day), 20, UI::Pink, true)];
	if (S->Event != EDayEvent::None) V.AddSlot().AutoHeight().Padding(4)[UI::Text(T(Shop::EventName(S->Event)) + TEXT(": ") + T(Shop::EventText(S->Event)), 15, FLinearColor(1, .82f, .45f))];
	for (const FGoal& X : S->Goals) Line(Shop::GoalText((EGoal)X.Kind, X.Need), X.Have >= X.Need ? T(TEXT("Done"), TEXT("انجام شد")) : FString::Printf(TEXT("%d / %d   +%s"), X.Have, X.Need, *Shop::Money(S->GoalPay())), X.Have >= X.Need ? UI::Good : UI::Cyan);
	Line(T(TEXT("Services done"), TEXT("کارهای انجام‌شده")), FString::FromInt(D.Services)); Line(T(TEXT("Products sold"), TEXT("محصول فروخته‌شده")), FString::FromInt(D.Sales)); Line(T(TEXT("Customers lost"), TEXT("مشتری از دست رفته")), FString::FromInt(D.Lost), D.Lost ? UI::Bad : FLinearColor::White);
	Line(T(TEXT("Income"), TEXT("درآمد")), Shop::Money(D.Income), UI::Good); Line(T(TEXT("Orders and upgrades"), TEXT("خرید و ارتقا")), Shop::Money(-D.Spent), UI::Bad);
	const int32 Rent = S->bDayOver ? D.Rent : S->Rent(), W = S->bDayOver ? D.Wages : S->Wages(); Line(T(TEXT("Rent and wages"), TEXT("اجاره و حقوق")), Shop::Money(-(Rent + W)), UI::Bad);
	Line(T(TEXT("Balance"), TEXT("تراز روز")), Shop::Money(D.Income - D.Spent - Rent - W), D.Income >= D.Spent + Rent + W ? UI::Good : UI::Bad);
	if (S->bDayOver) V.AddSlot().AutoHeight().Padding(4, 12)[UI::Btn(T(TEXT("Start the next day"), TEXT("شروع روز بعد")), [C] { if (C.IsValid()) { C->ServerNextDay(); C->CloseUI(); } }, true, true, 17)];
	static const FTx R[] = { {TEXT("I waited forever and left."),TEXT("انقدر معطل شدم که رفتم.")}, {TEXT("The place was dirty."),TEXT("مغازه کثیف بود.")}, {TEXT("Way too expensive."),TEXT("خیلی گرون بود.")}, {TEXT("They didn't have what I wanted."),TEXT("چیزی که می‌خواستم نداشتن.")},
		{TEXT("Amazing work, I'm in love with it!"),TEXT("کارشون فوق‌العاده‌ست، عاشقش شدم!")}, {TEXT("Good job overall."),TEXT("در کل خوب بود.")}, {TEXT("Not what I hoped for."),TEXT("اون چیزی نشد که می‌خواستم.")}, {TEXT("Cool stuff on the shelves."),TEXT("جنس‌هاشون خیلی باحاله.")} };
	V.AddSlot().AutoHeight().Padding(4, 14, 4, 4)[UI::Text(T(TEXT("Latest reviews"), TEXT("آخرین نظرها")), 17, UI::Pink, true)];
	for (const FReview& X : S->Reviews) { FString Stars; for (int32 i = 0; i < 5; ++i) Stars += i < X.Stars ? TEXT("★") : TEXT("☆"); Line(T(R[FMath::Min<int32>(X.Reason, 7)]), Stars, FLinearColor(1, .7f, .15f)); }
}

// ================================================================== working on a friend
void SDesignPicker::Construct(const FArguments& A) { PC = A._PC; St = A._Station; Build(); }
void SDesignPicker::Build()
{
	const AShopGameState* S = PC.IsValid() ? PC->GetWorld()->GetGameState<AShopGameState>() : nullptr; if (!S || !St.IsValid() || !St->Guest) return;
	const EService Sv = St->Service(); const auto& P = Shop::Products(); TSharedRef<SVerticalBox> V = SNew(SVerticalBox); auto Pc = PC;
	auto Head = [&](const FString& X) { V->AddSlot().AutoHeight().Padding(4, 12, 4, 4)[UI::Text(X, 16, UI::Pink, true)]; };
	auto Choices = [&](int32 N, int32& Cur, TFunctionRef<FString(int32)> Name, TFunctionRef<bool(int32)> Ok)
	{
		TSharedRef<SWrapBox> W = SNew(SWrapBox).UseAllottedSize(true); int32* Q = &Cur;
		for (int32 i = 0; i < N; ++i) if (Ok(i)) { if (Cur < 0) Cur = i; W->AddSlot().Padding(4)[UI::Btn(Name(i), [this, Q, i] { *Q = i; Build(); }, Cur == i, true, 13)]; }
		V->AddSlot().AutoHeight()[W];
	};
	auto HasInk = [&](int32 i) { return Shop::IsInk(P[i].Cat) && S->Stock[i] > 0; };
	auto Marked = [&](int32 i) { return St->Guest->Look.Marks.ContainsByPredicate([&](const FBodyMark& M) { return M.Kind == 1 && M.Spot == i; }); };
	if (Sv == EService::Tattoo)
	{
		static const TMap<FString, FString> Fa = {{TEXT("Heart"), TEXT("قلب")}, {TEXT("Bolt"), TEXT("صاعقه")}, {TEXT("Star"), TEXT("ستاره")}, {TEXT("Anchor"), TEXT("لنگر")}, {TEXT("Skull"), TEXT("اسکلت")}, {TEXT("Rose"), TEXT("رز")}, {TEXT("Dagger"), TEXT("خنجر")}, {TEXT("Snake"), TEXT("مار")}, {TEXT("Butterfly"), TEXT("پروانه")}, {TEXT("Eye"), TEXT("چشم")}, {TEXT("Mandala"), TEXT("ماندالا")}, {TEXT("Wave"), TEXT("موج")}};
		Head(T(TEXT("Design"), TEXT("طرح"))); Choices(Shop::Designs().Num(), What, [](int32 i) { const FString& N = Shop::Designs()[i].Name; const FString* F = Fa.Find(N); return Shop::bPersian && F ? *F : N; }, [S](int32 i) { return S->KnowsDesign(i); });
		Head(T(TEXT("Ink"), TEXT("جوهر"))); Choices(P.Num(), Ink, [&](int32 i) { return FString::Printf(TEXT("%s (%d)"), *T(P[i].Name), S->Stock[i]); }, HasInk);
	}
	if (Sv == EService::Piercing) { Head(T(TEXT("Jewellery"), TEXT("زیور"))); Choices(Look::Jewels, What, [](int32 i) { return Look::JewelName(i); }, [](int32) { return true; }); }
	Head(Sv == EService::Laser ? T(TEXT("Which tattoo should go?"), TEXT("کدوم تتو پاک بشه؟")) : T(TEXT("Place"), TEXT("جای کار")));
	Choices(Sv == EService::Piercing ? Look::PierceSpots : Look::TattooSpots, Spot, [&](int32 i) { return Look::SpotName(Sv, i); }, [&](int32 i) { return Sv != EService::Laser || Marked(i); });
	const bool bReady = Spot >= 0 && (Sv != EService::Tattoo || Ink >= 0);
	if (!bReady) V->AddSlot().AutoHeight().Padding(4)[UI::Text(Sv == EService::Laser ? T(TEXT("No tattoos to remove."), TEXT("تتویی برای پاک کردن نیست.")) : T(TEXT("You are out of ink."), TEXT("جوهر نداری.")), 14, UI::Bad)];
	V->AddSlot().AutoHeight().Padding(4, 20, 4, 0)[SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[UI::Btn(T(TEXT("Start"), TEXT("شروع")), [this] { auto C = PC; if (C.IsValid() && St.IsValid()) { C->ServerMark(St.Get(), What, FMath::Max(Ink, 0), Spot); C->CloseUI(); } }, true, bReady, 17)]
		+ SHorizontalBox::Slot().AutoWidth()[UI::Btn(T(TEXT("Cancel"), TEXT("بی‌خیال")), [Pc] { if (Pc.IsValid()) Pc->CloseUI(); }, false, true, 17)]];
	ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(760)[SNew(SBorder).BorderImage(UI::Panel()).Padding(26)[V]]];
}

// ================================================================== character creator
void SLookEditor::Construct(const FArguments& A) { L = A._Look; Stage = A._Stage; Done = A._OnDone; Apply(); Build(); }
FReply SLookEditor::OnMouseMove(const FGeometry&, const FPointerEvent& E)
{
	if (!HasMouseCapture()) return FReply::Unhandled();
	Yaw -= E.GetCursorDelta().X * .5f; if (Stage.IsValid()) Stage->Turn(Yaw); return FReply::Handled();
}
void SLookEditor::Apply() { if (Stage.IsValid()) { Stage->Show(L); Stage->Turn(Yaw); Stage->Face(bClose); } }
void SLookEditor::Build()
{
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
	auto Row = [&](const FString& Name, TSharedRef<SWidget> W) { V->AddSlot().AutoHeight().Padding(0, 5)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[UI::Text(Name, 15)] + SHorizontalBox::Slot().AutoWidth()[W]]; };
	auto Step = [&](const FString& Name, uint8* X, int32 N, const FString& Label, bool bFace)
	{
		auto Go = [this, X, N, bFace](int32 D) { *X = (*X + N + D) % N; bClose = bFace; Apply(); Build(); };
		Row(Name, SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[UI::Btn(FString(TEXT("‹")), [Go] { Go(-1); })] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(130).HAlign(HAlign_Center)[UI::Text(Label, 14, UI::Cyan)]] + SHorizontalBox::Slot().AutoWidth()[UI::Btn(FString(TEXT("›")), [Go] { Go(1); })]);
	};
	auto Colors = [&](const FString& Name, uint8* X, int32 N, FLinearColor (*Col)(int32), bool bOriginal)
	{
		TSharedRef<SWrapBox> W = SNew(SWrapBox).PreferredSize(236);
		for (int32 i = 0; i < N; ++i) W->AddSlot().Padding(2)[SNew(SBorder).BorderImage(UI::Solid()).BorderBackgroundColor(*X == i ? UI::Pink : FLinearColor(0, 0, 0, 0)).Padding(2)[SNew(SButton).ButtonStyle(UI::Button()).ContentPadding(0).IsFocusable(false).OnClicked_Lambda([this, X, i] { *X = i; Apply(); Build(); return FReply::Handled(); })
			[SNew(SBox).WidthOverride(8).HeightOverride(12)[!i && bOriginal ? UI::Text(FString(TEXT("○")), 9) : StaticCastSharedRef<SWidget>(SNew(SImage).Image(UI::Solid()).ColorAndOpacity(Col(i)))]]]];
		Row(Name, W);
	};
	auto Num = [](int32 I) { return FString::FromInt(I + 1); };
	const FString None = T(TEXT("None"), TEXT("هیچی"));
	V->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[UI::Text(T(TEXT("Your character"), TEXT("شخصیت تو")), 26, UI::Pink, true)];
	Row(T(TEXT("Gender"), TEXT("جنسیت")), SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(4, 0)[UI::Btn(T(TEXT("Female"), TEXT("زن")), [this] { L.bFemale = true; Apply(); Build(); }, L.bFemale)] + SHorizontalBox::Slot().AutoWidth()[UI::Btn(T(TEXT("Male"), TEXT("مرد")), [this] { L.bFemale = false; Apply(); Build(); }, !L.bFemale)]);
	Step(T(TEXT("Skin"), TEXT("پوست")), &L.Skin, Look::Skins, Num(L.Skin), true);
	Step(T(TEXT("Hair"), TEXT("مو")), &L.Hair, Look::Hairs, L.Hair == Look::Hairs - 1 ? T(TEXT("Shaved"), TEXT("تراشیده")) : Num(L.Hair), true);
	Colors(T(TEXT("Hair colour"), TEXT("رنگ مو")), &L.HairColor, Look::HairColors, &Look::HairColor, false);
	Step(T(TEXT("Clothes"), TEXT("لباس")), &L.Outfit, Look::Outfits, Num(L.Outfit), false);
	Colors(T(TEXT("Clothes colour"), TEXT("رنگ لباس")), &L.Tint, Look::Tints, &Look::Tint, true);
	const FTx Hats[] = {{TEXT("None"), TEXT("هیچی")}, {TEXT("Fedora"), TEXT("فدورا")}, {TEXT("Tilted fedora"), TEXT("فدورای کج")}, {TEXT("Beanie"), TEXT("بافت")}};
	Step(T(TEXT("Hat"), TEXT("کلاه")), &L.Hat, Look::Hats, T(Hats[L.Hat % 4]), true);
	Row(T(TEXT("Glasses"), TEXT("عینک")), UI::Btn(L.bGlasses ? T(TEXT("On"), TEXT("داره")) : None, [this] { L.bGlasses = !L.bGlasses; bClose = true; Apply(); Build(); }, L.bGlasses));
	Row(T(TEXT("Spiked choker"), TEXT("چوکر میخ‌دار")), UI::Btn(L.bChoker ? T(TEXT("On"), TEXT("داره")) : None, [this] { L.bChoker = !L.bChoker; bClose = true; Apply(); Build(); }, L.bChoker));
	V->AddSlot().AutoHeight().Padding(0, 14, 0, 4)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[UI::Btn(T(TEXT("Surprise me"), TEXT("شانسی")), [this] { const TArray<FBodyMark> M = L.Marks; L = FLook::Random(FMath::Rand()); L.Marks = M; Apply(); Build(); })]
		+ SHorizontalBox::Slot().FillWidth(1)[UI::Btn(bClose ? T(TEXT("Full body"), TEXT("تمام قد")) : T(TEXT("Face"), TEXT("نمای صورت")), [this] { bClose = !bClose; Apply(); Build(); })]];
	V->AddSlot().AutoHeight()[UI::Btn(T(TEXT("Done"), TEXT("همین خوبه")), [this] { auto F = Done; const FLook N = L; F(N); }, true, true, 18)];
	V->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[UI::Text(T(TEXT("Drag to turn. Tattoos and piercings come from your friends in the shop."), TEXT("با ماوس بکش تا بچرخه. تتو و پیرسینگ رو دوستات توی مغازه برات می‌زنن.")), 12, UI::Dim)];
	ChildSlot.HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 70, 0)[SNew(SBox).WidthOverride(470)[SNew(SBorder).BorderImage(UI::Panel()).Padding(28)[V]]];
}

// ================================================================== menus
static TSharedRef<SWidget> LanguageButton(TWeakObjectPtr<UShopGameInstance> GI, TFunction<void()> After)
{
	return UI::Btn(FString(Shop::bPersian ? TEXT("English") : TEXT("فارسی")), [GI, After] { Shop::bPersian = !Shop::bPersian; if (GI.IsValid()) GI->SaveSettings(); After(); });
}
static TSharedRef<SWidget> MusicSlider(TWeakObjectPtr<UShopGameInstance> GI)
{
	const TWeakObjectPtr<UShopGameInstance> G = GI; return SNew(SSlider).Value(GI.IsValid() ? GI->Settings->MusicVolume : 1.f).OnValueChanged_Lambda([G](float V) { if (G.IsValid()) G->Settings->MusicVolume = V; }).OnMouseCaptureEnd_Lambda([G] { if (G.IsValid()) G->SaveSettings(); });
}
void SPauseMenu::Construct(const FArguments& A)
{
	TWeakObjectPtr<AShopController> PC = A._PC; TWeakObjectPtr<UShopGameInstance> GI = PC->GetGameInstance<UShopGameInstance>();
	ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBorder).BorderImage(UI::Panel()).Padding(30)[SNew(SBox).WidthOverride(360)[SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 16)[UI::Text(T(TEXT("Paused"), TEXT("منو")), 24, UI::Pink, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 5)[UI::Btn(T(TEXT("Back to the shop"), TEXT("برگشت به مغازه")), [PC] { if (PC.IsValid()) PC->CloseUI(); }, true, true, 16)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 5)[UI::Btn(T(TEXT("Change my look"), TEXT("تغییر ظاهر")), [PC] { if (PC.IsValid()) PC->OpenLook(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 2)[UI::Text(T(TEXT("Mouse sensitivity"), TEXT("حساسیت ماوس")), 13, UI::Dim)]
		+ SVerticalBox::Slot().AutoHeight()[SNew(SSlider).MinValue(.2f).MaxValue(3.f).Value(GI.IsValid() ? GI->Settings->Sensitivity : 1.f).OnValueChanged_Lambda([GI](float V) { if (GI.IsValid()) GI->Settings->Sensitivity = V; }).OnMouseCaptureEnd_Lambda([GI] { if (GI.IsValid()) GI->SaveSettings(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 2)[UI::Text(T(TEXT("Music volume"), TEXT("بلندی موزیک")), 13, UI::Dim)]
		+ SVerticalBox::Slot().AutoHeight()[MusicSlider(GI)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 5)[LanguageButton(GI, [PC] { if (PC.IsValid()) PC->CloseUI(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 5)[UI::Btn(T(TEXT("Quit to the main menu"), TEXT("خروج به منوی اصلی")), [PC] { if (PC.IsValid()) UGameplayStatics::OpenLevel(PC.Get(), TEXT("/Game/Maps/L_Menu")); })]]]];
}
void SMainMenu::Construct(const FArguments& A)
{
	GI = A._GI; OnLook = A._OnLook; Build();
}
void SMainMenu::Choose(bool bPersian) { Shop::bPersian = bPersian; if (GI.IsValid()) { GI->Settings->bLanguageChosen = true; GI->SaveSettings(); } Build(); }
void SMainMenu::Build()
{
	const bool bSave = UShopGameInstance::HasSave(), bAsk = GI.IsValid() && !GI->Settings->bLanguageChosen; auto Me = GI;
	// the sign in the picture is written in the player's language
	BackTex.Reset(Shop::bPersian && !bAsk ? LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Menu.T_Menu")) : LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_MenuEn.T_MenuEn")));
	if (BackTex) { Back.SetResourceObject(BackTex.Get()); Back.ImageSize = FVector2D(1920, 1080); Back.DrawAs = ESlateBrushDrawType::Image; }
	if (bAsk)
	{
		ChildSlot[SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(BackTex ? &Back : UI::Solid()).ColorAndOpacity(BackTex ? FLinearColor(.22f, .22f, .25f) : FLinearColor::Black)]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBorder).BorderImage(UI::Panel()).Padding(40)[SNew(SBox).WidthOverride(560)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[UI::Text(FString(TEXT("Choose your language")), 28, UI::Pink, true)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 26)[UI::Text(FString(TEXT("زبان بازی رو انتخاب کن")), 22, FLinearColor::White, true)]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[SNew(SBox).HeightOverride(84)[UI::Btn(FString(TEXT("English")), [this] { Choose(false); }, true, true, 24)]]
					+ SHorizontalBox::Slot().FillWidth(1).Padding(8, 0, 0, 0)[SNew(SBox).HeightOverride(84)[UI::Btn(FString(TEXT("فارسی")), [this] { Choose(true); }, true, true, 24)]]]]]]];
		return;
	}
	if (bNaming)
	{
		auto Start = [this] { if (!GI.IsValid()) return; const FString N = ShopName->GetText().ToString().TrimStartAndEnd(); GI->NewName = N; /* without a name the sign shows the standard one in each player's own language */ GI->Host(false); };
		ChildSlot[SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(BackTex ? &Back : UI::Solid()).ColorAndOpacity(BackTex ? FLinearColor(.45f, .45f, .48f) : FLinearColor::Black)]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBorder).BorderImage(UI::Panel()).Padding(34)[SNew(SBox).WidthOverride(520)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[UI::Text(T(TEXT("Name your shop"), TEXT("اسم مغازه‌ت چیه؟")), 30, UI::Pink, true)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 16)[UI::Text(T(TEXT("It goes on the sign outside. You can change it later on the shop laptop."), TEXT("روی تابلوی بیرون نوشته میشه. بعداً از لپ‌تاپ مغازه هم می‌تونی عوضش کنی.")), 14, UI::Dim)]
				+ SVerticalBox::Slot().AutoHeight()[SAssignNew(ShopName, SEditableTextBox).Font(UI::Font(22)).HintText(FText::FromString(T(TEXT("TATTOO STUDIO"), TEXT("استودیو تتو")))).OnTextChanged_Lambda([this](const FText& X) { if (X.ToString().Len() > 26) ShopName->SetText(FText::FromString(X.ToString().Left(26))); }).OnTextCommitted_Lambda([Start](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) Start(); })]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[UI::Text(bSave ? T(TEXT("This replaces your saved shop."), TEXT("با این کار مغازه ذخیره‌شده قبلی پاک میشه.")) : FString(), 13, UI::Bad)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 0)[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[UI::Btn(T(TEXT("Open my shop"), TEXT("شروع کن")), Start, true, true, 18)]
					+ SHorizontalBox::Slot().AutoWidth()[UI::Btn(T(TEXT("Back"), TEXT("برگشت")), [this] { bNaming = false; Build(); }, false, true, 18)]]]]]];
		return;
	}
	ChildSlot[SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SImage).Image(BackTex ? &Back : UI::Solid()).ColorAndOpacity(BackTex ? FLinearColor(.75f, .75f, .78f) : FLinearColor::Black)]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(90, 0)[SNew(SBorder).BorderImage(UI::Panel()).Padding(34)[SNew(SBox).WidthOverride(420)[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[UI::Text(T(TEXT("Tattoo Shop"), TEXT("تتو شاپ")), 40, UI::Pink, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 22)[UI::Text(T(TEXT("Simulator"), TEXT("شبیه‌ساز مغازه تتو")), 17, UI::Cyan)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 5)[UI::Btn(T(TEXT("Continue"), TEXT("ادامه بازی")), [Me] { if (Me.IsValid()) Me->Host(true); }, true, bSave, 18)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 5)[UI::Btn(T(TEXT("New shop"), TEXT("مغازه جدید")), [this] { bNaming = true; Build(); }, !bSave, true, 18)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 5)[UI::Btn(T(TEXT("My character"), TEXT("شخصیت من")), [this] { OnLook(); }, false, true, 18)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 20, 0, 4)[UI::Text(T(TEXT("Friends can join your shop at your address. Join a friend:"), TEXT("دوستات با آدرس IP تو وارد مغازه‌ت میشن. ورود به مغازه دوست:")), 13, UI::Dim)]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[SAssignNew(Address, SEditableTextBox).Font(UI::Font(15)).Text(FText::FromString(GI.IsValid() ? GI->Settings->LastAddress : FString()))]
				+ SHorizontalBox::Slot().AutoWidth()[UI::Btn(T(TEXT("Join"), TEXT("ورود")), [this] { const FString X = Address->GetText().ToString().TrimStartAndEnd(); if (GI.IsValid() && !X.IsEmpty() && !X.Contains(TEXT("/")) && !X.Contains(TEXT("?"))) GI->Join(X); }, true)]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[UI::Text(LIVE(return GI.IsValid() && !GI->LastError.IsEmpty() ? T(TEXT("Could not connect: "), TEXT("وصل نشد: ")) + GI->LastError : FString()), 12, UI::Bad)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 2)[UI::Text(T(TEXT("Music volume"), TEXT("بلندی موزیک")), 13, UI::Dim)]
			+ SVerticalBox::Slot().AutoHeight()[MusicSlider(GI)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 5)[LanguageButton(GI, [this] { Build(); })]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 5)[UI::Btn(T(TEXT("Quit"), TEXT("خروج")), [Me] { if (Me.IsValid()) UKismetSystemLibrary::QuitGame(Me->GetWorld(), nullptr, EQuitPreference::Quit, false); })]]]]];
}

// ================================================================== minigames
bool SMiniGame::Skilled(const TCHAR* Id) const { const AShopGameState* S = PC.IsValid() ? PC->GetWorld()->GetGameState<AShopGameState>() : nullptr; return S && S->Skilled(Id); }
bool SMiniGame::Owned(const TCHAR* Id) const { const AShopGameState* S = PC.IsValid() ? PC->GetWorld()->GetGameState<AShopGameState>() : nullptr; return S && S->Has(Id); }
void SMiniGame::NewMark() { Mark = FVector2f(FMath::FRandRange(-.35f, .35f), FMath::FRandRange(-.35f, .35f)); }
void SMiniGame::Construct(const FArguments& A)
{
	PC = A._PC; Sv = A._Service; Ink = A._Ink; const auto& D = Shop::Designs(); Lines = D[A._Design % D.Num()].Strokes;
	Tol = .045f * (Skilled(TEXT("Ink1")) ? 1.35f : 1.f) * (Owned(TEXT("ProMachine")) ? 1.3f : 1.f); NewMark();
	if (Sv != EService::Piercing) for (auto& L : Lines) for (FVector2f& P : L) P *= .82f;
	// even spacing, so every part of the design counts the same
	if (Sv != EService::Piercing) for (const auto& L : Lines) for (int32 i = 1; i < L.Num(); ++i) { const float Len = (L[i] - L[i - 1]).Size(); const int32 N = FMath::Max(1, FMath::CeilToInt(Len / .03f)); for (int32 k = 0; k < N; ++k) Dots.Add({FMath::Lerp(L[i - 1], L[i], (float)k / N), Sv == EService::Laser ? 1.f : 0.f}); }
	ChildSlot[SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 24)[SNew(SBorder).BorderImage(UI::Panel()).Padding(FMargin(22, 10))[SNew(SBox).MaxDesiredWidth(820)[UI::Text(LIVE(return Help()), 17)]]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 24)[SNew(SBorder).BorderImage(UI::Panel()).Padding(FMargin(22, 12))[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[UI::Text(T(TEXT("Progress"), TEXT("پیشرفت")), 14)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(220)[UI::Bar(TAttribute<float>::CreateLambda([this] { return Progress(); }), UI::Good, 10)]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(26, 0, 10, 0)[UI::Text(Sv == EService::Laser ? T(TEXT("Skin heat"), TEXT("داغی پوست")) : T(TEXT("Pain"), TEXT("درد مشتری")), 14)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(220)[UI::Bar(TAttribute<float>::CreateLambda([this] { return Pain; }), UI::Bad, 10)]]
			+ SHorizontalBox::Slot().AutoWidth().Padding(26, 0, 0, 0)[UI::Btn(T(TEXT("Finish"), TEXT("تموم شد")), [this] { End(); }, true, TAttribute<bool>::CreateLambda([this] { return Sv != EService::Piercing && Progress() > .5f; }))]]]];
}
FString SMiniGame::Help() const
{
	if (Pain > .8f) return T(TEXT("Careful, let the customer rest!"), TEXT("مواظب باش، بذار مشتری استراحت کنه!"));
	if (Sv == EService::Tattoo) return T(TEXT("Hold the left button and trace the purple stencil. Release to let the pain drop."), TEXT("کلیک چپ رو نگه دار و روی خط بنفش بکش. ول کنی، درد کم میشه."));
	if (Sv == EService::Laser) return T(TEXT("Hold the left button and sweep over the ink. Don't stay in one place: skin burns."), TEXT("کلیک چپ رو نگه دار و روی جوهر حرکت بده. یه جا نمون، پوست می‌سوزه."));
	return Stage == 0 ? T(TEXT("Click when the needle is right on the mark"), TEXT("وقتی سوزن دقیقاً روی علامته کلیک کن")) : T(TEXT("Click when the bar is in the green zone"), TEXT("وقتی نشونگر توی ناحیه سبزه کلیک کن"));
}
float SMiniGame::Progress() const
{
	if (Sv == EService::Piercing) return (Round * 2 + Stage) / 6.f; if (Dots.IsEmpty()) return 1;
	float S = 0; for (const FDot& D : Dots) S += D.V; S /= Dots.Num(); return Sv == EService::Laser ? 1 - S : S;
}
void SMiniGame::End()
{
	if (bDone) return; bDone = true; float Q;
	if (Sv == EService::Piercing) Q = (Score[0] + Score[1] + Score[2]) / 3;
	else if (Sv == EService::Tattoo) Q = Progress() * (1 - 1.1f * (Travel > 0 ? Off / Travel : 1)) - Slips * .08f;
	else Q = Progress() * 1.05f - Slips * .15f;
	if (PC.IsValid()) PC->FinishMiniGame(FMath::Clamp(Q, 0.f, 1.f), false);
}
FVector2f SMiniGame::ToCanvas(const FGeometry& Geo, const FVector2D& Screen) const
{
	const FVector2f L = FVector2f(Geo.AbsoluteToLocal(Screen)), S = FVector2f(Geo.GetLocalSize()); return (L - S / 2) / (S.Y * .36f);
}
FReply SMiniGame::OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& E)
{
	if (E.GetEffectingButton() != EKeys::LeftMouseButton || bDone) return FReply::Unhandled();
	Mouse = Last = ToCanvas(Geo, E.GetScreenSpacePosition()); bDown = true;
	if (Sv == EService::Piercing)
	{
		if (Stage == 0) { AimScore = FMath::Clamp(1.12f - (Aim - Mark).Size() * 3.2f, 0.f, 1.f); Stage = 1; Time = 0; }
		else { const float X = FMath::Abs(FMath::Sin(Time * 3.1f)); Score[Round] = AimScore * .5f + FMath::Clamp(1.1f - X * 1.7f, 0.f, 1.f) * .5f; Pain = FMath::Min(1.f, Pain + .15f + (1 - Score[Round]) * .3f); Stage = 0; Time = 0; NewMark(); if (++Round >= 3) { Round = 2; Stage = 2; End(); } }
		return FReply::Handled();
	}
	if (Sv == EService::Tattoo) Drawn.AddDefaulted_GetRef().Add(Mouse);
	return FReply::Handled().CaptureMouse(SharedThis(this));
}
FReply SMiniGame::OnMouseButtonUp(const FGeometry&, const FPointerEvent&) { bDown = false; return HasMouseCapture() ? FReply::Handled().ReleaseMouseCapture() : FReply::Handled(); }
FReply SMiniGame::OnMouseMove(const FGeometry& Geo, const FPointerEvent& E)
{
	Mouse = ToCanvas(Geo, E.GetScreenSpacePosition()); if (!bDown || Sv != EService::Tattoo || Drawn.IsEmpty()) return FReply::Handled();
	const float Len = (Mouse - Last).Size(); if (Len < .006f) return FReply::Handled();
	const int32 N = FMath::Clamp(FMath::CeilToInt(Len / .015f), 1, 64);
	for (int32 k = 1; k <= N; ++k)
	{
		const FVector2f P = FMath::Lerp(Last, Mouse, (float)k / N); float Best = 9;
		for (FDot& D : Dots) { const float R = (D.P - P).Size(); Best = FMath::Min(Best, R); if (R < Tol) D.V = 1; }
		Travel += Len / N; if (Best > Tol) Off += Len / N;
	}
	Drawn.Last().Add(Mouse); Last = Mouse; return FReply::Handled();
}
void SMiniGame::Tick(const FGeometry& Geo, const double Now, const float Dt)
{
	SCompoundWidget::Tick(Geo, Now, Dt); if (bDone) return; Time += Dt;
	if (Sv == EService::Piercing) { const float V = Skilled(TEXT("Prc1")) ? .7f : 1.f; Aim = Mark + FVector2f(FMath::Sin(Time * 2.3f * V) * .42f, FMath::Sin(Time * 3.4f * V + .6f) * .3f); return; }
	if (Sv == EService::Tattoo) Pain += bDown ? Dt * .085f : -Dt * .30f;
	else if (bDown)
	{
		const float R = Skilled(TEXT("Las2")) ? .17f : .115f; bool bInk = false;
		for (FDot& D : Dots) if ((D.P - Mouse).Size() < R && D.V > 0) { D.V = FMath::Max(0.f, D.V - Dt * 2.4f); bInk = true; }
		const float Move = (Mouse - Last).Size() / FMath::Max(Dt, .001f); Last = Mouse;	// staying still or firing at bare skin heats faster
		Pain += Dt * (Move < .15f ? .5f : .15f) * (bInk ? 1.f : 1.35f) * (Skilled(TEXT("Las1")) ? .65f : 1.f);
	}
	else Pain -= Dt * .32f;
	if (Pain >= 1) { ++Slips; Pain = .55f; bDown = false; }
	Pain = FMath::Clamp(Pain, 0.f, 1.f); if (Progress() > .985f) End();
}
int32 SMiniGame::OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 L, const FWidgetStyle& Style, bool bEn) const
{
	const FVector2f S = FVector2f(Geo.GetLocalSize()); const float K = S.Y * .36f; auto At = [&](FVector2f P) { return S / 2 + P * K; };
	auto Box = [&](FVector2f C, FVector2f H, const FSlateBrush* B, FLinearColor Col) { FSlateDrawElement::MakeBox(Out, L, Geo.ToPaintGeometry(H * 2, FSlateLayoutTransform(C - H)), B, ESlateDrawEffect::None, Col); };
	auto Line = [&](const TArray<FVector2f>& P, FLinearColor Col, float W) { if (P.Num() < 2) return; TArray<FVector2f> Q; Q.Reserve(P.Num()); for (const auto& X : P) Q.Add(At(X)); FSlateDrawElement::MakeLines(Out, L, Geo.ToPaintGeometry(), MoveTemp(Q), ESlateDrawEffect::None, Col, true, W); };
	auto Ring = [&](FVector2f C, float R, FLinearColor Col, float W) { TArray<FVector2f> P; for (int32 i = 0; i <= 40; ++i) P.Add(C + FVector2f(FMath::Cos(i * PI / 20), FMath::Sin(i * PI / 20)) * R); Line(P, Col, W); };
	static FSlateRoundedBoxBrush Skin(FLinearColor::White, 60.f); static FSlateRoundedBoxBrush Round8(FLinearColor::White, 6.f);
	Box(S / 2, S / 2, UI::Solid(), FLinearColor(0, 0, 0, .72f)); ++L;
	const FLinearColor Tone = FMath::Lerp(FLinearColor(.72f, .42f, .29f), FLinearColor(.80f, .20f, .15f), Pain * .55f);
	Box(S / 2 + FVector2f(0, 8), FVector2f(K * 1.27f, K * 1.13f), &Skin, FLinearColor(0, 0, 0, .5f)); ++L; Box(S / 2, FVector2f(K * 1.25f, K * 1.1f), &Skin, Tone); ++L;
	for (int32 i = 0; i < 70; ++i) Box(At(FVector2f(FMath::Frac(i * .618034f) * 2.3f - 1.15f, FMath::Frac(i * .754877f) * 2 - 1)), FVector2f(1.2f, 1.2f), &Round8, FLinearColor(.42f, .19f, .11f, .35f));	// pores
	++L;
	if (Sv == EService::Tattoo)
	{
		for (const auto& P : Lines) Line(P, FLinearColor(.25f, .08f, .55f, .55f), 3.f); ++L;
		for (const auto& P : Drawn) Line(P, FLinearColor(.15f, .02f, .03f, .30f), 9.f); ++L; for (const auto& P : Drawn) Line(P, Ink, 4.5f); ++L;
		const FVector2f N = At(Mouse), J = bDown ? FVector2f(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f)) : FVector2f::ZeroVector;	// needle vibration
		TArray<FVector2f> A = {N + J, N + J + FVector2f(24, -46)}, B = {A[1], A[1] + FVector2f(48, -92)};
		FSlateDrawElement::MakeLines(Out, L, Geo.ToPaintGeometry(), A, ESlateDrawEffect::None, FLinearColor(.75f, .76f, .8f), true, 4.f); FSlateDrawElement::MakeLines(Out, L, Geo.ToPaintGeometry(), B, ESlateDrawEffect::None, FLinearColor(.62f, .36f, .08f), true, 22.f);
	}
	else if (Sv == EService::Laser)
	{
		for (const FDot& D : Dots) if (D.V > .02f) Box(At(D.P), FVector2f(5.5f, 5.5f), &Round8, Ink.CopyWithNewOpacity(D.V * .92f)); ++L;
		const float R = Skilled(TEXT("Las2")) ? .17f : .115f; Ring(Mouse, R, UI::Cyan, 3); if (bDown && FMath::Frac(Time * 9) < .5f) Box(At(Mouse), FVector2f(R * K * .8f), &Skin, FLinearColor(.5f, .9f, 1, .75f));
	}
	else
	{
		Box(At(Mark), FVector2f(6, 6), &Round8, FLinearColor(.2f, .05f, .5f)); Ring(Mark, .10f, FLinearColor(.2f, .05f, .5f, .5f), 2); ++L;
		if (Stage == 0) { Ring(Aim, .07f, UI::Pink, 3); Line({Aim - FVector2f(.12f, 0), Aim + FVector2f(.12f, 0)}, UI::Pink, 2); Line({Aim - FVector2f(0, .12f), Aim + FVector2f(0, .12f)}, UI::Pink, 2); }
		else
		{
			const FVector2f C = At(FVector2f(0, .8f)); Box(C, FVector2f(K * .8f, 15), &Round8, FLinearColor(.02f, .02f, .03f)); ++L; Box(C, FVector2f(K * .8f * .28f, 15), &Round8, FLinearColor(.75f, .55f, .05f)); ++L;
			Box(C, FVector2f(K * .8f * .1f, 15), &Round8, UI::Good); ++L; Box(C + FVector2f(FMath::Sin(Time * 3.1f) * K * .8f, 0), FVector2f(4, 22), &Round8, FLinearColor::White);
		}
	}
	return SCompoundWidget::OnPaint(Args, Geo, Cull, Out, L + 1, Style, bEn);
}

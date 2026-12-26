#include "ShopUI.h"
#include "ShopOnline.h"
#include "ShopNeon.h"
#include "HAL/PlatformApplicationMisc.h"
#include "ShopCharacter.h"
#include "ShopGameState.h"
#include "ShopInk.h"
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
const FSlateBrush* Panel() { static FSlateRoundedBoxBrush B(FLinearColor(.010f, .006f, .022f, .93f), 14.f); return &B; }
const FSlateBrush* Card() { static FSlateRoundedBoxBrush B(FLinearColor(.026f, .018f, .055f, .92f), 10.f, FLinearColor(.16f, .07f, .42f, .75f), 1.f); return &B; }
const FSlateBrush* Solid() { static FSlateColorBrush B(FLinearColor::White); return &B; }
static FButtonStyle Make(FLinearColor N, FLinearColor O)
{
	FButtonStyle S; S.SetNormal(FSlateRoundedBoxBrush(N, 8.f)); S.SetHovered(FSlateRoundedBoxBrush(O, 8.f)); S.SetPressed(FSlateRoundedBoxBrush(N * .7f, 8.f)); S.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(.03f, .03f, .035f, .8f), 8.f));
	S.SetNormalPadding(FMargin(14, 7)); S.SetPressedPadding(FMargin(14, 8, 14, 6)); return S;
}
const FButtonStyle* Button() { static FButtonStyle S = Make(FLinearColor(.014f, .018f, .045f, .95f), FLinearColor(.015f, .13f, .24f, .97f)); return &S; }
const FButtonStyle* Accent() { static FButtonStyle S = Make(FLinearColor(.46f, .008f, .15f, .97f), FLinearColor(.88f, .03f, .30f)); return &S; }
TSharedRef<SWidget> Text(TAttribute<FString> X, int32 Size, FLinearColor C, bool bBold)
{
	return SNew(STextBlock).Font(Font(Size, bBold)).ColorAndOpacity(C).AutoWrapText(true).TextFlowDirection(ETextFlowDirection::Auto)
		.Text(X.IsBound() ? TAttribute<FText>::CreateLambda([X] { return FText::FromString(X.Get()); }) : TAttribute<FText>(FText::FromString(X.Get())));
}
TSharedRef<SWidget> Btn(TAttribute<FString> X, TFunction<void()> F, bool bAccent, TAttribute<bool> En, int32 Size)
{
	TSharedRef<SNeonButton> B = SNew(SNeonButton).ButtonStyle(bAccent ? Accent() : Button()).IsEnabled(En).HAlign(HAlign_Center).VAlign(VAlign_Center).IsFocusable(false).OnClicked_Lambda([F] { F(); return FReply::Handled(); })[
		SNew(STextBlock).Font(Font(Size, bAccent)).ColorAndOpacity(bAccent ? FLinearColor::White : FLinearColor(.72f, .88f, 1.f)).TextFlowDirection(ETextFlowDirection::Auto).Text(X.IsBound() ? TAttribute<FText>::CreateLambda([X] { return FText::FromString(X.Get()); }) : TAttribute<FText>(FText::FromString(X.Get())))];
	B->bHot = bAccent; return B;
}
static TSharedRef<SWidget> Bar(TAttribute<float> P, FLinearColor C, float H = 6)
{
	return SNew(SBox).HeightOverride(H)[SNew(SProgressBar).BackgroundImage(Card()).FillImage(Neon::Line()).FillColorAndOpacity(C).BorderPadding(FVector2D::ZeroVector).Percent(TAttribute<TOptional<float>>::CreateLambda([P] { return TOptional<float>(P.Get()); }))];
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
	PC = A._PC; SetVisibility(TAttribute<EVisibility>::CreateLambda([this] { return PC.IsValid() && PC->Work ? EVisibility::Collapsed : EVisibility::HitTestInvisible; }));	// nothing over the skin while working
	auto Stat = [&](TAttribute<FString> V, FLinearColor C) { const TSharedRef<SWidget> X = UI::Text(V, 17, C, true); StaticCastSharedRef<STextBlock>(X)->SetAutoWrapText(false); return SNew(SBox).Padding(FMargin(12, 0))[X]; };
	TSharedRef<SVerticalBox> Notes = SNew(SVerticalBox);
	for (int32 i = 0; i < 4; ++i) Notes->AddSlot().AutoHeight().Padding(0, 3)[SNew(SNeonSoft).BorderImage(UI::Panel()).Padding(FMargin(14, 7)).Visibility_Lambda([this, i] { return PC.IsValid() && PC->Notes.IsValidIndex(i) && FPlatformTime::Seconds() - PC->Notes[i].Value < 5 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[UI::Text(TAttribute<FString>::CreateLambda([this, i] { return PC.IsValid() && PC->Notes.IsValidIndex(i) ? PC->Notes[i].Key : FString(); }), 14)]];
	ChildSlot[SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 18)[SNew(SNeonSoft).BorderImage(UI::Panel()).Padding(FMargin(10, 8))[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? Shop::Money(S->Money) : FString()), UI::Good)]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? FString::Printf(TEXT("%s %d   %02d:%02d"), *T(TEXT("Day"), TEXT("روز")), S->Day, (int32)S->Clock / 60, (int32)S->Clock % 60) : FString()), FLinearColor::White)]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? FString::Printf(TEXT("%s %d"), *T(TEXT("Level"), TEXT("سطح")), S->Level) : FString()), UI::Cyan)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(90)[UI::Bar(TAttribute<float>::CreateLambda([this] { auto* S = G(); return S ? (float)S->XP / Shop::XPForLevel(S->Level) : 0.f; }), UI::Cyan)]]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? FString::Printf(TEXT("★ %.1f"), S->Reputation) : FString()), FLinearColor(1, .7f, .15f))]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(LIVE(auto* S = G(); return S ? FString::Printf(TEXT("%s %d%%"), *T(TEXT("Clean"), TEXT("تمیزی")), (int32)S->Hygiene) : FString()), UI::Dim)]]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 78)[SNew(SBox).MaxDesiredWidth(720)[UI::Text(LIVE(return Task()), 14, FLinearColor(1, .82f, .45f))]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(5).HeightOverride(5)[SNew(SImage).Image(UI::Solid()).ColorAndOpacity_Lambda([this] { return PC.IsValid() && !PC->PromptText.IsEmpty() ? UI::Pink : FLinearColor(1, 1, 1, .55f); })]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 110, 0, 0)[SNew(SNeonSoft).BorderImage(UI::Panel()).Padding(FMargin(16, 8)).Visibility_Lambda([this] { return PC.IsValid() && !PC->PromptText.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
			[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[UI::Text(FString(TEXT("E")), 17, UI::Pink, true)] + SHorizontalBox::Slot().AutoWidth()[UI::Text(LIVE(return PC.IsValid() ? PC->PromptText : FString()), 16)]]]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24, 18)[SNew(SNeonSoft).BorderImage(UI::Panel()).Padding(FMargin(14, 9))[UI::Text(LIVE(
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
	for (int32 V : S->Style) X = HashCombine(X, V); X = HashCombine(X, S->Art.Num() * 977 + S->Level); X = HashCombine(X, S->StyleOwned.Num() * 13 + S->Web.Num() * 501 + (int32)S->Event); for (const FGoal& V : S->Goals) X = HashCombine(X, V.Have); X = HashCombine(X, GetTypeHash(S->ShopName));
	for (int32 V : S->Stock) X = HashCombine(X, V); for (int32 V : S->PricePct) X = HashCombine(X, V); return HashCombine(X, S->Reviews.Num() * 31 + S->Today.Income + S->Today.Lost);
}
static FString TabName(int32 i)
{
	const FTx Tabs[] = {{TEXT("Order stock"), TEXT("سفارش جنس")}, {TEXT("Grow the shop"), TEXT("خرید و ارتقا")}, {TEXT("Skills"), TEXT("تخصص‌ها")}, {TEXT("Report"), TEXT("گزارش")}, {TEXT("Mix inks"), TEXT("ترکیب جوهر")}, {TEXT("Staff"), TEXT("کارمندها")}, {TEXT("Decor"), TEXT("دکور")}, {TEXT("Online"), TEXT("سفارش آنلاین")}, {TEXT("Designs"), TEXT("طرح‌های تتو")}};
	return i >= 10 ? T(Shop::SupplierName(i - 10)) : T(Tabs[i]);
}
void SShopComputer::Construct(const FArguments& A)
{
	PC = A._PC; Tab = A._Tab; State = PC.IsValid() ? PC->GetWorld()->GetGameState<AShopGameState>() : nullptr;
	if (State.IsValid()) { H = State->Changed.AddSP(this, &SShopComputer::Build); if (State->bDayOver) Tab = 3; }
	if (State.IsValid()) Leaf = FMath::Clamp(State->Level, 1, Shop::DesignLevels); SetFlowDirectionPreference(Shop::bPersian ? EFlowDirectionPreference::RightToLeft : EFlowDirectionPreference::LeftToRight);
	auto Chip = [](TAttribute<FString> X, FLinearColor C) { const TSharedRef<SWidget> W = UI::Text(X, 18, C, true); StaticCastSharedRef<STextBlock>(W)->SetAutoWrapText(false); return SNew(SBorder).BorderImage(UI::Card()).Padding(FMargin(16, 7))[W]; };
	const bool bTown = Tab >= 10;
	ChildSlot[Neon::Shade(SNew(SBox).WidthOverride(bTown ? 1180 : 1440).HeightOverride(850)[SNew(SNeon).BorderImage(UI::Panel()).Padding(FMargin(26, 20))[SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Neon::Title(bTown ? TabName(Tab) : LIVE(return State.IsValid() && !State->ShopName.IsEmpty() ? State->ShopName : T(TEXT("TATTOO STUDIO"), TEXT("استودیو تتو"))), 28, UI::Pink)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0)[Chip(LIVE(return State.IsValid() ? T(TEXT("Level "), TEXT("سطح ")) + FString::FromInt(State->Level) : FString()), UI::Cyan)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 18, 0)[Chip(LIVE(return State.IsValid() ? Shop::Money(State->Money) : FString()), UI::Good)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[UI::Btn(T(TEXT("Close"), TEXT("بستن")), [this] { if (PC.IsValid()) PC->CloseUI(); }, true, true, 15)]]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 16)[SNew(SBox).HeightOverride(2)[SNew(SImage).Image(Neon::Line()).ColorAndOpacity(FLinearColor(.45f, .06f, .9f, .7f))]]
		+ SVerticalBox::Slot().FillHeight(1)[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(bTown ? 0 : 236).Padding(FMargin(4, 2)).Visibility(bTown ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible)[SAssignNew(Side, SBox)]]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(bTown ? 0 : 22, 0, 0, 0)[SAssignNew(Page, SBox)]]]])];
	Build();
}
void SShopComputer::Build()
{
	const uint32 X = Hash(); if (!State.IsValid() || !Page || (X == Shown && X) || (NameBox && NameBox->HasKeyboardFocus())) return; Shown = X; NameBox.Reset();
	if (Tab < 10)
	{
		TSharedRef<SVerticalBox> Menu = SNew(SVerticalBox); for (int32 i : {0, 8, 4, 1, 6, 5, 7, 2, 3}) Menu->AddSlot().AutoHeight().Padding(0, 0, 0, 13)[SNew(SBox).HeightOverride(54)[UI::Btn(TabName(i), [this, i] { Tab = i; Shown = 0; Build(); }, Tab == i, true, 16)]]; Side->SetContent(Menu);
	}
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox); if (Tab < 10) V->AddSlot().AutoHeight().Padding(6, 0, 6, 8)[Neon::Title(TabName(Tab), 22, UI::Cyan)];
	if (Tab == 0) Orders(*V); else if (Tab == 1 || Tab == 5) Upgrades(*V); else if (Tab == 2) SkillTree(*V); else if (Tab == 4) Mixing(*V); else if (Tab == 6) Decor(*V); else if (Tab == 7) WebOrders(*V); else if (Tab == 8) Designs(*V); else if (Tab >= 10) Supplier(*V, Tab - 10); else Report(*V);
	Page->SetContent(SNew(SScrollBox).ScrollBarStyle(Neon::ScrollBar()) + SScrollBox::Slot()[V]);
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
	V.AddSlot().AutoHeight().Padding(4)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[SAssignNew(NameBox, SEditableTextBox).Style(Neon::Field()).Font(UI::Font(16)).HintText(FText::FromString(T(TEXT("TATTOO STUDIO"), TEXT("استودیو تتو")))).Text(FText::FromString(S->ShopName)).HintText(FText::FromString(T(TEXT("TATTOO STUDIO"), TEXT("استودیو تتو"))))]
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
			R->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(190).HeightOverride(74)[UI::Btn(Lab, [C, s, i] { if (C.IsValid()) C->ServerStyle(s, i); }, bOn, bOn || bHas || (bLevel && S->Money >= D[i].Cost), 13)]]; W->AddSlot().Padding(5)[R];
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
static FString StarsText(int32 I) { const int32 N = Shop::Stars(I); return FString::ChrN(N, TEXT('★')) + FString::ChrN(5 - N, TEXT('☆')); }
/** ‹ Level 7 ›: turns the pages of the catalogue, one level each. */
static TSharedRef<SWidget> Leaves(int32 At, int32 Max, const FString& Title, TFunction<void(int32)> Go)
{
	return SNew(SHorizontalBox).FlowDirectionPreference(EFlowDirectionPreference::LeftToRight)
		+ SHorizontalBox::Slot().AutoWidth().Padding(2)[UI::Btn(FString(TEXT("−5")), [Go, At] { Go(FMath::Max(1, At - 5)); }, false, At > 1, 13)] + SHorizontalBox::Slot().AutoWidth().Padding(2)[UI::Btn(FString(TEXT("−")), [Go, At] { Go(At - 1); }, false, At > 1, 13)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(260).HAlign(HAlign_Center)[UI::Text(Title, 17, UI::Cyan, true)]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(2)[UI::Btn(FString(TEXT("+")), [Go, At] { Go(At + 1); }, false, At < Max, 13)] + SHorizontalBox::Slot().AutoWidth().Padding(2)[UI::Btn(FString(TEXT("+5")), [Go, At, Max] { Go(FMath::Min(Max, At + 5)); }, false, At < Max, 13)];
}
int32 SDesignThumb::OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 L, const FWidgetStyle& Style, bool) const
{
	const FVector2f Z = FVector2f(Geo.GetLocalSize()); const float K = FMath::Min(Z.X, Z.Y) * .46f; const FLinearColor Col = C * Style.GetColorAndOpacityTint();
	for (const auto& P : Shop::Designs()[D % Shop::Designs().Num()].Strokes) { if (P.Num() < 2) continue; TArray<FVector2f> Q; Q.Reserve(P.Num()); for (const FVector2f& X : P) Q.Add(Z / 2 + X * K); FSlateDrawElement::MakeLines(Out, L, Geo.ToPaintGeometry(), MoveTemp(Q), ESlateDrawEffect::None, Col, true, 1.6f); }
	return L + 1;
}
void SShopComputer::Designs(SVerticalBox& V)
{
	const AShopGameState* S = State.Get(); const auto& D = Shop::Designs(); int32 Know = 0; for (int32 i = 0; i < D.Num(); ++i) Know += S->KnowsDesign(i);
	V.AddSlot().AutoHeight().Padding(4)[UI::Text(FString::Printf(TEXT("%s: %d / %d"), *T(TEXT("Designs you can do"), TEXT("طرح‌هایی که می‌تونی بزنی")), Know, D.Num()), 18, UI::Pink, true)];
	V.AddSlot().AutoHeight().Padding(4)[UI::Text(T(TEXT("Every level brings new designs. Harder ones take a steadier hand and pay more."), TEXT("هر لول طرح‌های جدید میاره. طرح‌های سخت‌تر دقت بیشتری می‌خوان و پول بیشتری میدن.")), 13, UI::Dim)];
	V.AddSlot().AutoHeight().Padding(4, 8).HAlign(HAlign_Center)[Leaves(Leaf, Shop::DesignLevels, T(TEXT("Level "), TEXT("سطح ")) + FString::FromInt(Leaf) + (Leaf > S->Level ? T(TEXT("  (locked)"), TEXT("  (قفل)")) : FString()), [this](int32 L) { Leaf = L; Shown = 0; Build(); })];
	TSharedRef<SWrapBox> W = SNew(SWrapBox).UseAllottedSize(true);
	auto Card = [&](int32 i)
	{
		const bool bOk = S->KnowsDesign(i), bStreet = AShopGameState::StreetArt(i);
		W->AddSlot().Padding(5)[SNew(SBorder).BorderImage(UI::Card()).Padding(10)[SNew(SBox).WidthOverride(150)[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SDesignThumb).Design(i).Size(112).Color(bOk ? FLinearColor(.93f, .9f, .86f) : FLinearColor(.25f, .25f, .29f))]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)[UI::Text(Shop::DesignName(i), 13, bOk ? FLinearColor::White : UI::Dim, true)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[UI::Text(StarsText(i), 11, FLinearColor(1, .7f, .15f))]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[UI::Text(bOk ? Shop::Money(S->JobPrice(EService::Tattoo, i, Shop::ProductIndex(TEXT("InkBlack")))) : bStreet ? T(TEXT("Find it outside"), TEXT("بیرون پیداش کن")) : T(TEXT("Level "), TEXT("سطح ")) + FString::FromInt(D[i].Level), 13, bOk ? UI::Good : UI::Dim)]]]];
	};
	for (int32 i = 0; i < D.Num(); ++i) if (AShopGameState::StreetArt(i) ? Leaf == 1 : D[i].Level == Leaf) Card(i);
	V.AddSlot().AutoHeight().HAlign(HAlign_Fill)[W];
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
void SDesignPicker::Construct(const FArguments& A) { PC = A._PC; St = A._Station; SetFlowDirectionPreference(Shop::bPersian ? EFlowDirectionPreference::RightToLeft : EFlowDirectionPreference::LeftToRight); Build(); }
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
		const auto& D = Shop::Designs(); const int32 Max = FMath::Clamp(S->Level, 1, Shop::DesignLevels); if (!Leaf) Leaf = Max; TArray<int32> Can; for (int32 i = 0; i < D.Num(); ++i) if (S->KnowsDesign(i) && (AShopGameState::StreetArt(i) ? Leaf == 1 : D[i].Level == Leaf)) Can.Add(i);
		if (Can.Num() && !Can.Contains(What)) What = Can[0];
		Head(T(TEXT("Design"), TEXT("طرح")) + TEXT(": ") + Shop::DesignName(What) + TEXT("  ") + StarsText(What));
		V->AddSlot().AutoHeight().HAlign(HAlign_Center)[Leaves(Leaf, Max, T(TEXT("Level "), TEXT("سطح ")) + FString::FromInt(Leaf), [this](int32 L) { Leaf = L; Build(); })];
		TSharedRef<SWrapBox> W = SNew(SWrapBox).UseAllottedSize(true);
		for (int32 i : Can) W->AddSlot().Padding(3)[SNew(SButton).ButtonStyle(What == i ? UI::Accent() : UI::Button()).ContentPadding(FMargin(-8, 0)).IsFocusable(false).ToolTipText(FText::FromString(Shop::DesignName(i))).OnClicked_Lambda([this, i] { What = i; Build(); return FReply::Handled(); })[SNew(SDesignThumb).Design(i).Size(72)]];
		V->AddSlot().AutoHeight().Padding(0, 6)[SNew(SBox).HeightOverride(250)[SNew(SScrollBox).ScrollBarStyle(Neon::ScrollBar()) + SScrollBox::Slot()[W]]];
		Head(T(TEXT("Ink"), TEXT("جوهر"))); Choices(P.Num(), Ink, [&](int32 i) { return FString::Printf(TEXT("%s (%d)"), *T(P[i].Name), S->Stock[i]); }, HasInk);
	}
	if (Sv == EService::Piercing) { Head(T(TEXT("Jewellery"), TEXT("زیور"))); Choices(Look::Jewels, What, [](int32 i) { return Look::JewelName(i); }, [](int32) { return true; }); }
	Head(Sv == EService::Laser ? T(TEXT("Which tattoo should go?"), TEXT("کدوم تتو پاک بشه؟")) : T(TEXT("Place"), TEXT("جای کار")));
	Choices(Sv == EService::Piercing ? Look::PierceSpots : Look::TattooSpots, Spot, [&](int32 i) { return Look::SpotName(Sv, i); }, [&](int32 i) { return Sv == EService::Laser ? Marked(i) && Ink::Bare(St->Guest->Look, i) : Sv != EService::Tattoo || Ink::Bare(St->Guest->Look, i); });
	const bool bReady = Spot >= 0 && (Sv != EService::Tattoo || Ink >= 0);
	if (!bReady) V->AddSlot().AutoHeight().Padding(4)[UI::Text(Sv == EService::Laser ? T(TEXT("No tattoos to remove."), TEXT("تتویی برای پاک کردن نیست.")) : T(TEXT("You are out of ink."), TEXT("جوهر نداری.")), 14, UI::Bad)];
	V->AddSlot().AutoHeight().Padding(4, 20, 4, 0)[SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[UI::Btn(T(TEXT("Start"), TEXT("شروع")), [this] { auto C = PC; if (C.IsValid() && St.IsValid()) { C->ServerMark(St.Get(), What, FMath::Max(Ink, 0), Spot); C->CloseUI(); } }, true, bReady, 17)]
		+ SHorizontalBox::Slot().AutoWidth()[UI::Btn(T(TEXT("Cancel"), TEXT("بی‌خیال")), [Pc] { if (Pc.IsValid()) Pc->CloseUI(); }, false, true, 17)]];
	ChildSlot[Neon::Shade(SNew(SBox).WidthOverride(760)[SNew(SNeon).BorderImage(UI::Panel()).Padding(26)[V]], .35f)];
}

// ================================================================== character creator
void SLookEditor::Construct(const FArguments& A) { L = A._Look; Stage = A._Stage; Done = A._OnDone; SetFlowDirectionPreference(Shop::bPersian ? EFlowDirectionPreference::RightToLeft : EFlowDirectionPreference::LeftToRight); Apply(); Build(); }
FReply SLookEditor::OnMouseMove(const FGeometry&, const FPointerEvent& E)
{
	if (!HasMouseCapture()) return FReply::Unhandled();
	Yaw -= E.GetCursorDelta().X * .5f; if (Stage.IsValid()) Stage->Turn(Yaw); return FReply::Handled();
}
void SLookEditor::Apply() { if (Stage.IsValid()) { Stage->Show(L); Stage->Turn(Yaw); Stage->Face(bClose); } }
void SLookEditor::Build()
{
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
	auto Row = [&](const FString& Name, TSharedRef<SWidget> W) { V->AddSlot().AutoHeight().Padding(0, 4)[SNew(SBorder).BorderImage(UI::Card()).Padding(FMargin(14, 7))[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[UI::Text(Name, 15)] + SHorizontalBox::Slot().AutoWidth()[W]]]; };
	auto Step = [&](const FString& Name, uint8* X, int32 N, const FString& Label, bool bFace)
	{
		auto Go = [this, X, N, bFace](int32 D) { *X = (*X + N + D) % N; bClose = bFace; Apply(); Build(); };
		Row(Name, SNew(SHorizontalBox).FlowDirectionPreference(EFlowDirectionPreference::LeftToRight) + SHorizontalBox::Slot().AutoWidth()[UI::Btn(FString(TEXT("‹")), [Go] { Go(-1); })] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(130).HAlign(HAlign_Center)[UI::Text(Label, 14, UI::Cyan)]] + SHorizontalBox::Slot().AutoWidth()[UI::Btn(FString(TEXT("›")), [Go] { Go(1); })]);
	};
	auto Colors = [&](const FString& Name, uint8* X, int32 N, FLinearColor (*Col)(int32), bool bOriginal)
	{
		TSharedRef<SWrapBox> W = SNew(SWrapBox).PreferredSize(240);
		for (int32 i = 0; i < N; ++i) W->AddSlot().Padding(1)[SNew(SBorder).BorderImage(*X == i ? Neon::Ring() : FStyleDefaults::GetNoBrush()).Padding(5)[SNew(SButton).ButtonStyle(Neon::Bare()).ContentPadding(0).IsFocusable(false).OnClicked_Lambda([this, X, i] { *X = i; Apply(); Build(); return FReply::Handled(); })
			[SNew(SBox).WidthOverride(34).HeightOverride(24)[!i && bOriginal ? StaticCastSharedRef<SWidget>(SNew(SBorder).BorderImage(UI::Card()).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0)[UI::Text(FString(TEXT("○")), 11)]) : StaticCastSharedRef<SWidget>(SNew(SImage).Image(Neon::Dot()).ColorAndOpacity(Col(i)))]]]];
		Row(Name, W);
	};
	auto Num = [](int32 I) { return FString::FromInt(I + 1); };
	const FString None = T(TEXT("None"), TEXT("هیچی"));
	V->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[Neon::Title(T(TEXT("Your character"), TEXT("شخصیت تو")), 28, UI::Pink)];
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
	V->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[UI::Btn(T(TEXT("Done"), TEXT("همین خوبه")), [this] { auto F = Done; const FLook N = L; F(N); }, true, true, 18)];
	V->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[UI::Text(T(TEXT("Drag to turn. Tattoos and piercings come from your friends in the shop."), TEXT("با ماوس بکش تا بچرخه. تتو و پیرسینگ رو دوستات توی مغازه برات می‌زنن.")), 12, UI::Dim)];
	ChildSlot.HAlign(Shop::bPersian ? HAlign_Left : HAlign_Right).VAlign(VAlign_Center).Padding(Shop::bPersian ? 80 : 0, 0, Shop::bPersian ? 0 : 80, 0)[SNew(SBox).WidthOverride(500)[SNew(SNeon).BorderImage(UI::Panel()).Padding(28)[V]]];
}

// ================================================================== menus
static TSharedRef<SWidget> LanguageButton(TWeakObjectPtr<UShopGameInstance> GI, TFunction<void()> After)
{
	return UI::Btn(FString(Shop::bPersian ? TEXT("English") : TEXT("فارسی")), [GI, After] { Shop::bPersian = !Shop::bPersian; if (GI.IsValid()) GI->SaveSettings(); After(); });
}
static TSharedRef<SWidget> MusicSlider(TWeakObjectPtr<UShopGameInstance> GI)
{
	const TWeakObjectPtr<UShopGameInstance> G = GI; return SNew(SSlider).Style(Neon::Slider()).Value(GI.IsValid() ? GI->Settings->MusicVolume : 1.f).OnValueChanged_Lambda([G](float V) { if (G.IsValid()) G->Settings->MusicVolume = V; }).OnMouseCaptureEnd_Lambda([G] { if (G.IsValid()) G->SaveSettings(); });
}
/** Open the shop to friends: a button, then the code to give them. */
static TSharedRef<SWidget> OnlineBox(TWeakObjectPtr<UShopGameInstance> GI)
{
	if (!GI.IsValid() || GI->Client() || !FShopOnline::Configured()) return SNullWidget::NullWidget;
	auto Is = [GI](FShopOnline::EState S) { return GI.IsValid() && GI->Online->State == S; }; auto See = [](bool b) { return b ? EVisibility::Visible : EVisibility::Collapsed; };
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda([=] { return See(Is(FShopOnline::EState::Off)); })[UI::Btn(T(TEXT("Play online with friends"), TEXT("بازی آنلاین با دوستان")), [GI] { if (GI.IsValid()) GI->GoOnline(); })]]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SBox).Visibility_Lambda([=] { return See(Is(FShopOnline::EState::Working)); })[UI::Text(T(TEXT("Opening the shop..."), TEXT("دارم مغازه رو آنلاین می‌کنم...")), 14, UI::Dim)]]
		+ SVerticalBox::Slot().AutoHeight()[SNew(SBorder).BorderImage(UI::Card()).Padding(12).Visibility_Lambda([=] { return See(Is(FShopOnline::EState::Hosting)); })[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[UI::Text(T(TEXT("Give your friends this code:"), TEXT("این کد رو به دوستات بده:")), 13, UI::Dim)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[UI::Text(TAttribute<FString>::CreateLambda([GI]() -> FString { return GI.IsValid() ? GI->Online->Code : FString(); }), 30, UI::Cyan, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)[UI::Btn(T(TEXT("Copy the code"), TEXT("کپی کد")), [GI] { if (GI.IsValid()) FPlatformApplicationMisc::ClipboardCopy(*GI->Online->Code); })]]]
		+ SVerticalBox::Slot().AutoHeight()[UI::Text(TAttribute<FString>::CreateLambda([GI]() -> FString { return GI.IsValid() && !GI->Online->Error.IsEmpty() ? T(TEXT("Online did not work: "), TEXT("آنلاین نشد: ")) + GI->Online->Error : FString(); }), 12, UI::Bad)];
}
void SPauseMenu::Construct(const FArguments& A)
{
	TWeakObjectPtr<AShopController> PC = A._PC; TWeakObjectPtr<UShopGameInstance> GI = PC->GetGameInstance<UShopGameInstance>();
	ChildSlot[Neon::Shade(SNew(SNeon).BorderImage(UI::Panel()).Padding(FMargin(38, 30))[SNew(SBox).WidthOverride(420)[SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 16)[Neon::Title(T(TEXT("Paused"), TEXT("منو")), 34, UI::Pink)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[UI::Btn(T(TEXT("Back to the shop"), TEXT("برگشت به مغازه")), [PC] { if (PC.IsValid()) PC->CloseUI(); }, true, true, 16)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[OnlineBox(GI)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[UI::Btn(T(TEXT("Change my look"), TEXT("تغییر ظاهر")), [PC] { if (PC.IsValid()) PC->OpenLook(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 2)[UI::Text(T(TEXT("Mouse sensitivity"), TEXT("حساسیت ماوس")), 13, UI::Dim)]
		+ SVerticalBox::Slot().AutoHeight()[SNew(SSlider).Style(Neon::Slider()).MinValue(.2f).MaxValue(3.f).Value(GI.IsValid() ? GI->Settings->Sensitivity : 1.f).OnValueChanged_Lambda([GI](float V) { if (GI.IsValid()) GI->Settings->Sensitivity = V; }).OnMouseCaptureEnd_Lambda([GI] { if (GI.IsValid()) GI->SaveSettings(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 2)[UI::Text(T(TEXT("Music volume"), TEXT("بلندی موزیک")), 13, UI::Dim)]
		+ SVerticalBox::Slot().AutoHeight()[MusicSlider(GI)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 2)[UI::Text(T(TEXT("Tattoo assist: how much it steadies your hand"), TEXT("دستیار تتو: چقدر دستت رو ثابت نگه داره")), 13, UI::Dim)]
		+ SVerticalBox::Slot().AutoHeight()[SNew(SSlider).Style(Neon::Slider()).Value(GI.IsValid() ? GI->Settings->Assist : .6f).OnValueChanged_Lambda([GI](float V) { if (GI.IsValid()) GI->Settings->Assist = V; }).OnMouseCaptureEnd_Lambda([GI] { if (GI.IsValid()) GI->SaveSettings(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 20, 0, 8)[LanguageButton(GI, [PC] { if (PC.IsValid()) PC->CloseUI(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[UI::Btn(T(TEXT("Quit to the main menu"), TEXT("خروج به منوی اصلی")), [PC] { if (PC.IsValid()) UGameplayStatics::OpenLevel(PC.Get(), TEXT("/Game/Maps/L_Menu")); })]]])];}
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
			+ SOverlay::Slot()[SNew(SImage).Image(BackTex ? &Back : UI::Solid()).ColorAndOpacity(BackTex ? FLinearColor(.20f, .16f, .27f) : FLinearColor::Black)]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SNeon).BorderImage(UI::Panel()).Padding(40)[SNew(SBox).WidthOverride(560)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Neon::Title(FString(TEXT("Choose your language")), 30, UI::Pink)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 26)[Neon::Title(FString(TEXT("زبان بازی رو انتخاب کن")), 24, UI::Cyan)]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[SNew(SBox).HeightOverride(84)[UI::Btn(FString(TEXT("English")), [this] { Choose(false); }, true, true, 24)]]
					+ SHorizontalBox::Slot().FillWidth(1).Padding(8, 0, 0, 0)[SNew(SBox).HeightOverride(84)[UI::Btn(FString(TEXT("فارسی")), [this] { Choose(true); }, true, true, 24)]]]]]]];
		return;
	}
	if (bNaming)
	{
		auto Start = [this] { if (!GI.IsValid()) return; const FString N = ShopName->GetText().ToString().TrimStartAndEnd(); GI->NewName = N; /* without a name the sign shows the standard one in each player's own language */ GI->Host(false); };
		ChildSlot[SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(BackTex ? &Back : UI::Solid()).ColorAndOpacity(BackTex ? FLinearColor(.26f, .21f, .34f) : FLinearColor::Black)]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SNeon).BorderImage(UI::Panel()).Padding(34)[SNew(SBox).WidthOverride(520)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Neon::Title(T(TEXT("Name your shop"), TEXT("اسم مغازه‌ت چیه؟")), 32, UI::Pink)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 16)[UI::Text(T(TEXT("It goes on the sign outside. You can change it later on the shop laptop."), TEXT("روی تابلوی بیرون نوشته میشه. بعداً از لپ‌تاپ مغازه هم می‌تونی عوضش کنی.")), 14, UI::Dim)]
				+ SVerticalBox::Slot().AutoHeight()[SAssignNew(ShopName, SEditableTextBox).Style(Neon::Field()).Font(UI::Font(22)).HintText(FText::FromString(T(TEXT("TATTOO STUDIO"), TEXT("استودیو تتو")))).OnTextChanged_Lambda([this](const FText& X) { if (X.ToString().Len() > 26) ShopName->SetText(FText::FromString(X.ToString().Left(26))); }).OnTextCommitted_Lambda([Start](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) Start(); })]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[UI::Text(bSave ? T(TEXT("This replaces your saved shop."), TEXT("با این کار مغازه ذخیره‌شده قبلی پاک میشه.")) : FString(), 13, UI::Bad)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 0)[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[UI::Btn(T(TEXT("Open my shop"), TEXT("شروع کن")), Start, true, true, 18)]
					+ SHorizontalBox::Slot().AutoWidth()[UI::Btn(T(TEXT("Back"), TEXT("برگشت")), [this] { bNaming = false; Build(); }, false, true, 18)]]]]]];
		return;
	}
	ChildSlot[SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SImage).Image(BackTex ? &Back : UI::Solid()).ColorAndOpacity(BackTex ? FLinearColor(.50f, .42f, .60f) : FLinearColor::Black)]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(90, 0)[SNew(SNeon).BorderImage(UI::Panel()).Padding(FMargin(42, 34))[SNew(SBox).WidthOverride(460)[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Neon::Title(T(TEXT("Tattoo Shop"), TEXT("تتو شاپ")), 52, UI::Pink)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 22)[Neon::Title(T(TEXT("Simulator"), TEXT("شبیه‌ساز مغازه تتو")), 20, UI::Cyan)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[UI::Btn(T(TEXT("Continue"), TEXT("ادامه بازی")), [Me] { if (Me.IsValid()) Me->Host(true); }, true, bSave, 21)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[UI::Btn(T(TEXT("New shop"), TEXT("مغازه جدید")), [this] { bNaming = true; Build(); }, !bSave, true, 21)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[UI::Btn(T(TEXT("My character"), TEXT("شخصیت من")), [this] { OnLook(); }, false, true, 21)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 20, 0, 4)[UI::Text(T(TEXT("Join a friend: type the code of their shop (or an address)"), TEXT("ورود به مغازه دوست: کد مغازه‌ش رو بنویس (یا آدرس IP)")), 13, UI::Dim)]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)[SAssignNew(Address, SEditableTextBox).Style(Neon::Field()).Font(UI::Font(15)).Text(FText::FromString(GI.IsValid() ? GI->Settings->LastAddress : FString()))]
				+ SHorizontalBox::Slot().AutoWidth()[UI::Btn(T(TEXT("Join"), TEXT("ورود")), [this] { const FString X = Address->GetText().ToString().TrimStartAndEnd(); if (GI.IsValid() && !X.IsEmpty() && !X.Contains(TEXT("/")) && !X.Contains(TEXT("?"))) GI->Join(X); }, true)]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[UI::Text(LIVE(return GI.IsValid() && GI->Online->State == FShopOnline::EState::Working ? T(TEXT("Looking for the shop..."), TEXT("دارم مغازه رو پیدا می‌کنم...")) : GI.IsValid() && !GI->LastError.IsEmpty() ? T(TEXT("Could not connect: "), TEXT("وصل نشد: ")) + GI->LastError : FString()), 12, UI::Bad)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 2)[UI::Text(T(TEXT("Music volume"), TEXT("بلندی موزیک")), 13, UI::Dim)]
			+ SVerticalBox::Slot().AutoHeight()[MusicSlider(GI)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 18, 0, 8)[LanguageButton(GI, [this] { Build(); })]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[UI::Btn(T(TEXT("Quit"), TEXT("خروج")), [Me] { if (Me.IsValid()) UKismetSystemLibrary::QuitGame(Me->GetWorld(), nullptr, EQuitPreference::Quit, false); })]]]]];
}

// ================================================================== working on the body
bool SMiniGame::Skilled(const TCHAR* Id) const { const AShopGameState* S = PC.IsValid() ? PC->GetWorld()->GetGameState<AShopGameState>() : nullptr; return S && S->Skilled(Id); }
bool SMiniGame::Owned(const TCHAR* Id) const { const AShopGameState* S = PC.IsValid() ? PC->GetWorld()->GetGameState<AShopGameState>() : nullptr; return S && S->Has(Id); }
AInkStage* SMiniGame::View() const { return PC.IsValid() ? PC->Work.Get() : nullptr; }
FInkCanvas* SMiniGame::Skin() const { return PC.IsValid() && IsValid(PC->WorkOn) ? PC->WorkOn->Canvas() : nullptr; }
void SMiniGame::Construct(const FArguments& A)
{
	PC = A._PC; Sv = A._Service; const auto& D = Shop::Designs(); if (Sv != EService::Piercing) Lines = D[A._Design % D.Num()].Strokes;
	if (const UShopGameInstance* GI = PC.IsValid() ? PC->GetGameInstance<UShopGameInstance>() : nullptr) Assist = FMath::Clamp(GI->Settings->Assist, 0.f, 1.f);
	Hard = Sv == EService::Tattoo ? (Shop::Stars(A._Design) - 1) / 4.f : 0; Tol = FMath::Lerp(.042f, .036f, Hard) * (Skilled(TEXT("Ink1")) ? 1.35f : 1.f) * (Owned(TEXT("ProMachine")) ? 1.3f : 1.f);
	if (Sv != EService::Piercing && IsValid(PC->WorkOn))
	{
		PC->WorkOn->Work(A._Look, A._Spot, A._InkI);
		if (FInkCanvas* C = Skin())
		{
			if (Sv == EService::Tattoo) { for (const auto& L : Lines) for (int32 i = 1; i < L.Num(); ++i) C->Line(C->StencilA, L[i - 1], L[i], .011f, .008f, 1); }
			else if (const FBodyMark* M = A._Look.Marks.FindByPredicate([&](const FBodyMark& X) { return X.Kind == 1 && X.Spot == A._Spot; })) { FBodyMark K = *M; K.bFresh = false; FInkCanvas::Finished(*C, K); Lines = Ink::Shape(K); }
			PC->WorkOn->Push();
		}
	}
	// even spacing, so every part of the design counts the same
	for (const auto& L : Lines) for (int32 i = 1; i < L.Num(); ++i) { const float Len = (L[i] - L[i - 1]).Size(); const int32 N = FMath::Max(1, FMath::CeilToInt(Len / .03f)); for (int32 k = 0; k < N; ++k) Dots.Add({FMath::Lerp(L[i - 1], L[i], (float)k / N), Sv == EService::Laser ? 1.f : 0.f}); }
	What = A._Design; Where = A._Spot; bLady = A._Look.bFemale;
	const FString Title = Sv == EService::Piercing ? Look::JewelName(A._Design) + TEXT("   ") + Look::SpotName(Sv, A._Spot) : Shop::DesignName(A._Design) + TEXT(" ") + StarsText(A._Design) + TEXT("   ") + Look::SpotName(Sv, A._Spot);
	auto Work = [this] { return bDone ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; };
	ChildSlot[SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 20)[SNew(SNeonSoft).BorderImage(UI::Panel()).Padding(FMargin(22, 9)).Visibility_Lambda(Work)[SNew(SBox).MinDesiredWidth(640).MaxDesiredWidth(900)[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[UI::Text(Title, 15, UI::Pink, true)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[UI::Text(LIVE(return Help()), 15)]]]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 20)[SNew(SNeonSoft).BorderImage(UI::Panel()).Padding(FMargin(22, 10)).Visibility_Lambda(Work)[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[UI::Text(T(TEXT("Progress"), TEXT("پیشرفت")), 14)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(200)[UI::Bar(TAttribute<float>::CreateLambda([this] { return Progress(); }), UI::Good, 10)]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(26, 0, 10, 0)[UI::Text(Sv == EService::Laser ? T(TEXT("Skin heat"), TEXT("داغی پوست")) : T(TEXT("Pain"), TEXT("درد مشتری")), 14)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(200)[UI::Bar(TAttribute<float>::CreateLambda([this] { return Pain; }), UI::Bad, 10)]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(26, 0, 0, 0)[UI::Text(T(TEXT("Wheel: zoom   Right button: turn"), TEXT("چرخ ماوس: زوم   کلیک راست: چرخش دید")), 12, UI::Dim)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(26, 0, 0, 0)[UI::Btn(T(TEXT("Finish"), TEXT("تموم شد")), [this] { End(); }, true, TAttribute<bool>::CreateLambda([this] { return Sv != EService::Piercing && Progress() > .5f; }))]]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 60)[SNew(SNeonSoft).BorderImage(UI::Panel()).Padding(FMargin(30, 14)).Visibility_Lambda([this] { return bDone ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[UI::Text(LIVE(return FString::Printf(TEXT("%s  %d%%"), *(Final > .85f ? T(TEXT("Beautiful work!"), TEXT("عالی شد!")) : Final > .6f ? T(TEXT("Good work"), TEXT("خوب شد")) : T(TEXT("Could be cleaner"), TEXT("می‌تونست تمیزتر باشه"))), FMath::RoundToInt(Final * 100))), 24, FLinearColor::White, true)]]];
}
FString SMiniGame::Help() const
{
	if (Pain > .8f) return T(TEXT("Careful, let the customer rest!"), TEXT("مواظب باش، بذار مشتری استراحت کنه!"));
	if (Sv == EService::Tattoo && bDown && Rate > 2.2f) return T(TEXT("Slower: a fast hand shakes"), TEXT("آروم‌تر: دست تند می‌لرزه"));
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
	if (bDone) return; bDone = true; bDown = false; float Q;
	if (Sv == EService::Piercing) Q = (Score[0] + Score[1] + Score[2]) / 3;
	else if (Sv == EService::Tattoo) Q = Progress() * (1 - 1.1f * (Travel > 0 ? Off / Travel : 1)) - Slips * .08f - .4f * FMath::Clamp((Travel > 0 ? Wander / Travel : 1) / (Tol * 1.1f) - .15f, 0.f, 1.f);	// beside the line, and wobbly on it
	else Q = Progress() * 1.05f - Slips * .15f;
	Final = FMath::Clamp(Q, 0.f, 1.f); Shown = 0; if (AInkStage* W = View()) { W->HideTool(); W->Back(); if (Sv == EService::Piercing && IsValid(PC->WorkOn)) PC->WorkOn->Jewel(W->Target, bLady, Where, What); }		// lean back and look at it
	if (FInkCanvas* C = Skin()) { C->Clear(C->StencilA, FIntRect(0, 0, C->Size, C->Size)); C->Dirty = FIntRect(0, 0, C->Size, C->Size); PC->WorkOn->Push(); }
}
void SMiniGame::Close() { if (PC.IsValid()) PC->FinishMiniGame(Final, false, Sv == EService::Tattoo ? Ink::Pack(Drawn) : TArray<uint32>()); }
FVector2f SMiniGame::ToView(const FGeometry& Geo, const FVector2D& Screen) { const FVector2f L = FVector2f(Geo.AbsoluteToLocal(Screen)), S = FVector2f(Geo.GetLocalSize()); return (L - S / 2) / FMath::Max(S.Y / 2, 1.f); }
FVector2f SMiniGame::Nearest(FVector2f P) const
{
	float Best = MAX_flt; FVector2f O = P;
	for (const auto& L : Lines) for (int32 i = 1; i < L.Num(); ++i) { const FVector2f D = L[i] - L[i - 1]; const float Q = D.SizeSquared(); const FVector2f X = L[i - 1] + D * (Q > 1e-9f ? FMath::Clamp(((P - L[i - 1]) | D) / Q, 0.f, 1.f) : 0.f); const float R = (X - P).SizeSquared(); if (R < Best) { Best = R; O = X; } }
	return O;
}
/** The assist: close to the stencil the needle leans towards it, further away the hand is on its own. */
FVector2f SMiniGame::Guided(FVector2f H) const { const FVector2f N = Nearest(H); const float D = (N - H).Size(), Reach = .13f; return D < Reach ? H + (N - H) * (.75f * Assist * (1 - FMath::Square(D / Reach))) : H; }
void SMiniGame::Draw(FVector2f To)
{
	const float Len = (To - Last).Size(); if (Len < .004f || Drawn.IsEmpty()) return; const int32 N = FMath::Clamp(FMath::CeilToInt(Len / .015f), 1, 64);
	for (int32 k = 1; k <= N; ++k)
	{
		const FVector2f P = FMath::Lerp(Last, To, (float)k / N); const float Best = (Nearest(P) - P).Size(); for (FDot& D : Dots) if ((D.P - P).SizeSquared() < Tol * Tol) D.V = 1;
		Travel += Len / N; Wander += FMath::Min(Best, .1f) * Len / N; if (Best > Tol) Off += Len / N;
	}
	if (FInkCanvas* C = Skin()) { C->Line(C->InkA, Last, To, Ink::LineR, .008f, 1); C->Line(C->RedA, Last, To, Ink::LineR, .07f, .75f); }
	Drawn.Last().Add(To); Moved += Len; Last = To;
}
FReply SMiniGame::OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& E)
{
	AInkStage* W = View(); if (bDone) { if (Shown > .6f) Close(); return FReply::Handled(); } if (!W) return FReply::Unhandled();
	if (E.GetEffectingButton() == EKeys::RightMouseButton) { if (bDown) return FReply::Handled(); bTurn = true; return FReply::Handled().CaptureMouse(SharedThis(this)); }
	if (E.GetEffectingButton() != EKeys::LeftMouseButton || bTurn) return FReply::Unhandled();
	if (Sv == EService::Piercing)
	{
		if (Stage == 0) { AimScore = FMath::Clamp(1.12f - (Aim - Mark).Size() * 3.2f, 0.f, 1.f); Stage = 1; Time = 0; }
		else { const float X = FMath::Abs(FMath::Sin(Time * 3.1f)); Score[Round] = AimScore * .5f + FMath::Clamp(1.1f - X * 1.7f, 0.f, 1.f) * .5f; Pain = FMath::Min(1.f, Pain + .15f + (1 - Score[Round]) * .3f); Stage = 0; Time = 0; if (++Round >= 3) { Round = 2; Stage = 2; End(); } }
		return FReply::Handled();
	}
	FVector2f P; bOver = W->FromView(ToView(Geo, E.GetScreenSpacePosition()), P); if (!bOver) return FReply::Handled();
	Mouse = P; Needle = Last = Sv == EService::Tattoo ? Guided(P) : P; bDown = true; Shake = FVector2f::ZeroVector; if (Sv == EService::Tattoo) Drawn.AddDefaulted_GetRef().Add(Needle);
	return FReply::Handled().CaptureMouse(SharedThis(this));
}
FReply SMiniGame::OnMouseButtonUp(const FGeometry&, const FPointerEvent& E)
{
	if (E.GetEffectingButton() == EKeys::RightMouseButton) bTurn = false; else bDown = false;
	return HasMouseCapture() && !bDown && !bTurn ? FReply::Handled().ReleaseMouseCapture() : FReply::Handled();
}
FReply SMiniGame::OnMouseWheel(const FGeometry&, const FPointerEvent& E) { if (AInkStage* W = View()) if (!bDone && !bDown) W->Zoom(E.GetWheelDelta()); return FReply::Handled(); }
FReply SMiniGame::OnMouseMove(const FGeometry& Geo, const FPointerEvent& E)
{
	AInkStage* W = View(); if (!W || bDone) return FReply::Handled();
	if (bTurn) { W->Orbit(FVector2f(E.GetCursorDelta()) * FVector2f(.25f, -.25f)); return FReply::Handled(); }
	FVector2f P; bOver = W->FromView(ToView(Geo, E.GetScreenSpacePosition()), P); if (!bOver) { bDown &= Sv != EService::Tattoo; return FReply::Handled(); }		// off the skin: the needle lifts
	Mouse = P; if (Sv != EService::Tattoo) { Needle = P; return FReply::Handled(); }
	Needle = Guided(P) + (bDown ? Shake : FVector2f::ZeroVector); if (bDown) Draw(Needle); return FReply::Handled();
}
void SMiniGame::Tick(const FGeometry& Geo, const double Now, const float Dt)
{
	SCompoundWidget::Tick(Geo, Now, Dt); AInkStage* W = View(); if (W) W->Aspect = FMath::Max(.2f, (float)(Geo.GetLocalSize().X / FMath::Max(Geo.GetLocalSize().Y, 1.f)));
	if (bDone) { if ((Shown += Dt) > 2.6f) Close(); return; } Time += Dt;
	if (Sv == EService::Piercing) { const float V = Skilled(TEXT("Prc1")) ? .7f : 1.f; if (Stage == 0) Aim = Mark + FVector2f(FMath::Sin(Time * 2.3f * V) * .62f, FMath::Sin(Time * 3.4f * V + .6f) * .45f); if (W) W->HoldTool(Aim, Stage == 1, Pain); return; }
	if (Sv == EService::Tattoo)
	{
		Pain += bDown ? Dt * .085f : -Dt * .30f; Rate = FMath::Lerp(Rate, Moved / FMath::Max(Dt, .001f), FMath::Min(1.f, Dt * 8)); Moved = 0;
		// skin is never quite still, fine work shows it more; a rushing hand trembles, and a customer in pain does not lie still
		const float Amp = FMath::Lerp(.006f, .014f, Hard) + FMath::Clamp((Rate - 1.7f) * .022f, 0.f, .05f) + FMath::Clamp((Pain - .65f) * .11f, 0.f, .04f); Shake = FVector2f(FMath::Sin(Time * 23) + .7f * FMath::Sin(Time * 41 + 1), FMath::Cos(Time * 19) + .7f * FMath::Sin(Time * 37)) * Amp * .7f;
	}
	else if (bDown)
	{
		const float R = Skilled(TEXT("Las2")) ? .19f : .135f, Take = Dt * 2.4f; bool bInk = false; if (FInkCanvas* C = Skin()) C->Burn(Mouse, R * 1.15f, Take);
		for (FDot& D : Dots) if ((D.P - Mouse).Size() < R && D.V > 0) { D.V = FMath::Max(0.f, D.V - Take); bInk = true; }
		const float Move = (Mouse - Last).Size() / FMath::Max(Dt, .001f); Last = Mouse;	// staying still or firing at bare skin heats faster
		Pain += Dt * (Move < .15f ? .5f : .15f) * (bInk ? 1.f : 1.35f) * (Skilled(TEXT("Las1")) ? .65f : 1.f);
	}
	else Pain -= Dt * .32f;
	if (Pain >= 1) { ++Slips; Pain = .55f; bDown = false; }
	Pain = FMath::Clamp(Pain, 0.f, 1.f); if (W && Sv == EService::Tattoo) { if (bOver && !bTurn) W->HoldTool(Needle, bDown, Pain); else W->HideTool(); }
	if (IsValid(PC->WorkOn)) PC->WorkOn->Push(); if (Progress() > .985f) End();
}
int32 SMiniGame::OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 L, const FWidgetStyle& Style, bool bEn) const
{
	const AInkStage* W = View(); if (bDone || !W) return SCompoundWidget::OnPaint(Args, Geo, Cull, Out, L, Style, bEn);
	const FVector2f S = FVector2f(Geo.GetLocalSize()); const float K = S.Y * .36f; auto At = [&](FVector2f P) { return S / 2 + W->ToView(P) * S.Y / 2; };
	auto Box = [&](FVector2f C, FVector2f H, const FSlateBrush* B, FLinearColor Col) { FSlateDrawElement::MakeBox(Out, L, Geo.ToPaintGeometry(H * 2, FSlateLayoutTransform(C - H)), B, ESlateDrawEffect::None, Col); };
	auto Ring = [&](FVector2f C, float R, FLinearColor Col, float Wd) { TArray<FVector2f> Q; for (int32 i = 0; i <= 40; ++i) Q.Add(At(C + FVector2f(FMath::Cos(i * PI / 20), FMath::Sin(i * PI / 20)) * R)); FSlateDrawElement::MakeLines(Out, L, Geo.ToPaintGeometry(), MoveTemp(Q), ESlateDrawEffect::None, Col, true, Wd); };
	static FSlateRoundedBoxBrush Round8(FLinearColor::White, 6.f);
	if (Sv == EService::Tattoo)
	{
		if (!bDown && Assist > 0 && Dots.Num())	// where to go on: the nearest bit of the stencil without ink
		{
			const FDot* B = nullptr; float Best = MAX_flt; for (const FDot& D : Dots) if (D.V < 1) { const float R = (D.P - Mouse).SizeSquared(); if (R < Best) { Best = R; B = &D; } }
			if (B) Ring(B->P, .05f + .02f * FMath::Sin(Time * 6), UI::Cyan.CopyWithNewOpacity(.9f), 2.5f);
		}
	}
	else if (Sv == EService::Laser)
	{
		if (bOver) { const float R = Skilled(TEXT("Las2")) ? .19f : .135f; Ring(Mouse, R, UI::Cyan, 3); if (bDown && FMath::Frac(Time * 9) < .5f) Ring(Mouse, R * .5f, FLinearColor(.7f, .95f, 1, .8f), S.Y * .02f); }
	}
	else
	{
		Box(At(Mark), FVector2f(5, 5), &Round8, FLinearColor(.2f, .05f, .5f)); Ring(Mark, .14f, FLinearColor(.35f, .12f, .8f, .8f), 2); ++L;
		if (Stage == 0) Ring(Aim, .09f, UI::Pink, 3);
		else
		{
			const FVector2f C = S / 2 + FVector2f(0, K * .8f); Box(C, FVector2f(K * .8f, 15), &Round8, FLinearColor(.02f, .02f, .03f)); ++L; Box(C, FVector2f(K * .8f * .28f, 15), &Round8, FLinearColor(.75f, .55f, .05f)); ++L;
			Box(C, FVector2f(K * .8f * .1f, 15), &Round8, UI::Good); ++L; Box(C + FVector2f(FMath::Sin(Time * 3.1f) * K * .8f, 0), FVector2f(4, 22), &Round8, FLinearColor::White);
		}
	}
	return SCompoundWidget::OnPaint(Args, Geo, Cull, Out, L + 1, Style, bEn);
}

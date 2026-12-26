#include "ShopNeon.h"
#include "ShopUI.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace Neon
{
struct FTube { FSlateBrush Brush; float Out = 0; };
static const FTube& Tube(ETube K)
{
	static FTube All[COUNT]; static bool bMade = false; if (bMade) return All[K]; bMade = true;
	const FLinearColor Pink(1.f, .05f, .38f), Violet(.42f, .08f, 1.f), Cyan(.0f, .46f, 1.f); const FLinearColor From[] = {Pink, Cyan, Pink}, To[] = {Cyan, Violet, FLinearColor(1.f, .16f, .72f)};
	for (int32 k = 0; k < COUNT; ++k)
	{
		const int32 N = 128; const float Out = k == Frame ? 26 : 15, R = k == Frame ? 14 : 9, In = k == Frame ? 16 : 8, Fall = k == Frame ? 7 : 4.2f; TArray<FColor> Px; Px.SetNum(N * N);
		for (int32 y = 0; y < N; ++y) for (int32 x = 0; x < N; ++x)
		{
			const FVector2f H(N / 2.f - Out - R), Q = FVector2f(FMath::Abs(x + .5f - N / 2.f), FMath::Abs(y + .5f - N / 2.f)) - H;
			const float D = FVector2f(FMath::Max(Q.X, 0.f), FMath::Max(Q.Y, 0.f)).Size() + FMath::Min(FMath::Max(Q.X, Q.Y), 0.f) - R;	// how far outside the rounded box
			const float Tube = FMath::Clamp(1.6f - FMath::Abs(D - .3f), 0.f, 1.f), Halo = D > 0 ? .85f * FMath::Exp(-D / Fall) * FMath::Square(FMath::Max(0.f, 1 - D / Out)) : .34f * FMath::Exp(D / (Fall * .8f)) * FMath::Max(0.f, 1 + D / In);
			FLinearColor C = FMath::Lerp(From[k], To[k], (float)x / (N - 1)); C = FMath::Lerp(C, FLinearColor::White, .22f * Tube); C.A = FMath::Max(Tube, Halo); Px[y * N + x] = C.ToFColor(true);
		}
		UTexture2D* T = UTexture2D::CreateTransient(N, N, PF_B8G8R8A8); T->SRGB = true; T->NeverStream = true; T->LODGroup = TEXTUREGROUP_UI; T->AddToRoot();
		FTexture2DMipMap& M = T->GetPlatformData()->Mips[0]; FMemory::Memcpy(M.BulkData.Lock(LOCK_READ_WRITE), Px.GetData(), Px.Num() * sizeof(FColor)); M.BulkData.Unlock(); T->UpdateResource();
		All[k].Out = Out; FSlateBrush& B = All[k].Brush; B.SetResourceObject(T); B.ImageSize = FVector2D(N, N); B.DrawAs = ESlateBrushDrawType::Box; B.Margin = FMargin((Out + R + In * .6f) / N);
	}
	return All[K];
}
void Glow(ETube Kind, const FGeometry& Geo, FSlateWindowElementList& Out, int32 Layer, float Power)
{
	const FTube& T = Tube(Kind); const FVector2f O(T.Out), S = FVector2f(Geo.GetLocalSize()); if (S.X < 4 || S.Y < 4 || Power <= 0) return;
	FSlateDrawElement::MakeBox(Out, Layer, Geo.ToPaintGeometry(S + O * 2, FSlateLayoutTransform(-O)), &T.Brush, ESlateDrawEffect::None, FLinearColor(1, 1, 1, FMath::Min(Power, 1.f)));
}
TSharedRef<SWidget> Title(TAttribute<FString> X, int32 Size, FLinearColor C)
{
	TSharedRef<SOverlay> O = SNew(SOverlay); const TAttribute<FText> Words = X.IsBound() ? TAttribute<FText>::CreateLambda([X] { return FText::FromString(X.Get()); }) : TAttribute<FText>(FText::FromString(X.Get()));
	const float K = Size / 30.f; const TPair<float, float> Halo[] = {{13, .025f}, {11, .03f}, {9, .04f}, {7.5f, .05f}, {6, .06f}, {4.5f, .08f}, {3, .11f}, {1.8f, .2f}};
	for (const auto& H : Halo) { FSlateFontInfo F = UI::Font(Size, true); F.OutlineSettings = FFontOutlineSettings(FMath::Max(1, FMath::RoundToInt(H.Key * K)), C.CopyWithNewOpacity(H.Value)); O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Font(F).ColorAndOpacity(FLinearColor(0, 0, 0, 0)).TextFlowDirection(ETextFlowDirection::Auto).Text(Words)]; }
	O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Font(UI::Font(Size, true)).ColorAndOpacity(FMath::Lerp(C, FLinearColor::White, .62f)).TextFlowDirection(ETextFlowDirection::Auto).Text(Words)];
	const float Left = Shop::bPersian ? 1 : 0; TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox).FlowDirectionPreference(EFlowDirectionPreference::LeftToRight);	// at the side where reading starts
	if (Left > 0) Line->AddSlot().FillWidth(1)[SNullWidget::NullWidget]; Line->AddSlot().AutoWidth().Padding(FMargin(-11 * K, -8 * K))[O]; return Line;
}
const FSliderStyle* Slider()
{
	static FSliderStyle S = [] { const FSlateRoundedBoxBrush B(FLinearColor(.02f, .30f, .55f), 3.f), T(UI::Pink, 9.f, FLinearColor(1, .8f, .9f), 2.f, FVector2D(18, 18)), H(FLinearColor(1, .3f, .55f), 9.f, FLinearColor::White, 2.f, FVector2D(18, 18));
		FSliderStyle X; X.SetNormalBarImage(B).SetHoveredBarImage(B).SetDisabledBarImage(B).SetNormalThumbImage(T).SetHoveredThumbImage(H).SetDisabledThumbImage(T).SetBarThickness(5); return X; }(); return &S;
}
const FEditableTextBoxStyle* Field()
{
	static FEditableTextBoxStyle S = [] { FEditableTextBoxStyle X = FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox"); const FLinearColor F(.008f, .01f, .022f, .95f);
		X.SetBackgroundImageNormal(FSlateRoundedBoxBrush(F, 8.f, FLinearColor(.03f, .36f, .6f, .8f), 1.5f)).SetBackgroundImageHovered(FSlateRoundedBoxBrush(F, 8.f, UI::Cyan, 1.5f)).SetBackgroundImageFocused(FSlateRoundedBoxBrush(F, 8.f, UI::Pink, 2.f)).SetForegroundColor(FLinearColor::White).SetFocusedForegroundColor(FLinearColor::White).SetPadding(FMargin(12, 8)); return X; }(); return &S;
}
const FScrollBarStyle* ScrollBar()
{
	static FScrollBarStyle S = [] { FScrollBarStyle X = FCoreStyle::Get().GetWidgetStyle<FScrollBarStyle>("ScrollBar"); X.SetNormalThumbImage(FSlateRoundedBoxBrush(FLinearColor(.5f, .03f, .22f), 4.f)).SetHoveredThumbImage(FSlateRoundedBoxBrush(UI::Pink, 4.f)).SetDraggedThumbImage(FSlateRoundedBoxBrush(UI::Pink, 4.f)); return X; }(); return &S;
}
const FButtonStyle* Bare() { static FButtonStyle S = [] { FButtonStyle X; X.SetNormal(FSlateNoResource()).SetHovered(FSlateRoundedBoxBrush(FLinearColor(1, 1, 1, .12f), 8.f)).SetPressed(FSlateNoResource()).SetDisabled(FSlateNoResource()); X.SetNormalPadding(FMargin(0)); X.SetPressedPadding(FMargin(0)); return X; }(); return &S; }
const FSlateBrush* Dot() { static FSlateRoundedBoxBrush B(FLinearColor::White, 6.f); return &B; }
const FSlateBrush* Ring() { static FSlateRoundedBoxBrush B(FLinearColor(1, .06f, .32f, .25f), 9.f, UI::Pink, 2.5f); return &B; }
const FSlateBrush* Line() { static FSlateRoundedBoxBrush B(FLinearColor(1, 1, 1, 1), 1.f); return &B; }
TSharedRef<SWidget> Shade(TSharedRef<SWidget> Menu, float Dark)
{
	return SNew(SOverlay) + SOverlay::Slot()[SNew(SImage).Image(UI::Solid()).ColorAndOpacity(FLinearColor(.004f, .001f, .012f, Dark)).Visibility(EVisibility::HitTestInvisible)] + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Menu];
}
}

int32 SNeonButton::OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WS, bool bEnabled) const
{
	const bool bOn = ShouldBeEnabled(bEnabled); Heat = FMath::FInterpTo(Heat, bOn && IsHovered() ? 1.f : 0.f, FMath::Min(Args.GetDeltaTime(), .1f), 12);
	Neon::Glow(bHot ? Neon::Hot : Neon::Cool, Geo, Out, Layer, (bOn ? FMath::Lerp(bHot ? .85f : .42f, 1.f, Heat) : .10f) * WS.GetColorAndOpacityTint().A);
	return SButton::OnPaint(Args, Geo, Cull, Out, Layer + 1, WS, bEnabled);
}
int32 SNeon::OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WS, bool bEnabled) const
{
	Neon::Glow(Neon::Frame, Geo, Out, Layer, Power * (.93f + .07f * FMath::Sin((float)Args.GetCurrentTime() * 1.8f)));	// breathes a little
	return SBorder::OnPaint(Args, Geo, Cull, Out, Layer + 1, WS, bEnabled);
}

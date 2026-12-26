#pragma once
#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"

/** The neon look of every menu: soft light around frames and buttons, drawn from small textures made when the game starts. */
namespace Neon
{
	enum ETube { Frame, Cool, Hot, COUNT };
	/** Light around a box, a little outside it. Power 0..1. */
	void Glow(ETube Kind, const FGeometry& Geo, FSlateWindowElementList& Out, int32 Layer, float Power);
	/** A glowing headline. */
	TSharedRef<SWidget> Title(TAttribute<FString> X, int32 Size, FLinearColor C);
	const FSliderStyle* Slider(); const FEditableTextBoxStyle* Field(); const FScrollBarStyle* ScrollBar(); const FButtonStyle* Bare(); const FSlateBrush* Dot(); const FSlateBrush* Ring(); const FSlateBrush* Line();
	/** Darkens the shop behind an open menu. */
	TSharedRef<SWidget> Shade(TSharedRef<SWidget> Menu, float Dark = .5f);
}

class SNeonButton : public SButton
{
public:
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WS, bool bEnabled) const override;
	bool bHot = false;
private:
	mutable float Heat = 0;
};
/** A menu panel. */
class SNeon : public SBorder
{
public:
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WS, bool bEnabled) const override;
protected:
	float Power = 1;
};
/** The same for the small panels one plays with. */
class SNeonSoft : public SNeon { public: SNeonSoft() { Power = .5f; } };

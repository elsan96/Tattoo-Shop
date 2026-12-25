#pragma once
#include "CoreMinimal.h"
#include "ShopBody.h"
#include "ShopData.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class AShopController; class AShopGameState; class UShopGameInstance; class SVerticalBox; class SEditableTextBox;

namespace UI
{
	FSlateFontInfo Font(int32 Size, bool bBold = false);
	const FSlateBrush* Panel(); const FSlateBrush* Card(); const FSlateBrush* Solid(); const FButtonStyle* Button(); const FButtonStyle* Accent();
	extern const FLinearColor Pink, Cyan, Dim, Good, Bad;
	TSharedRef<SWidget> Text(TAttribute<FString> T, int32 Size, FLinearColor C = FLinearColor::White, bool bBold = false);
	TSharedRef<SWidget> Btn(TAttribute<FString> T, TFunction<void()> F, bool bAccent = false, TAttribute<bool> Enabled = true, int32 Size = 14);
}

class SShopHUD : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SShopHUD) {} SLATE_ARGUMENT(TWeakObjectPtr<AShopController>, PC) SLATE_END_ARGS()
	void Construct(const FArguments& A);
private:
	TWeakObjectPtr<AShopController> PC; AShopGameState* G() const; FString Task() const;
};

class SShopComputer : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SShopComputer) : _Tab(0) {} SLATE_ARGUMENT(TWeakObjectPtr<AShopController>, PC) SLATE_ARGUMENT(int32, Tab) SLATE_END_ARGS()
	void Construct(const FArguments& A);
	virtual ~SShopComputer() override;
private:
	TWeakObjectPtr<AShopController> PC; TWeakObjectPtr<AShopGameState> State; int32 Tab = 0; TSharedPtr<class SBox> Page; FDelegateHandle H; uint32 Shown = 0;
	void Build(); uint32 Hash() const;
	void Orders(SVerticalBox& V); void Upgrades(SVerticalBox& V); void SkillTree(SVerticalBox& V); void Report(SVerticalBox& V); void Mixing(SVerticalBox& V); void Decor(SVerticalBox& V); void WebOrders(SVerticalBox& V); void Supplier(SVerticalBox& V, int32 K);
	TSharedPtr<SEditableTextBox> NameBox;
};

/** What to put on a friend: design, ink and place; jewellery and place; or which tattoo to remove. */
class SDesignPicker : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDesignPicker) {} SLATE_ARGUMENT(TWeakObjectPtr<AShopController>, PC) SLATE_ARGUMENT(TWeakObjectPtr<class AStation>, Station) SLATE_END_ARGS()
	void Construct(const FArguments& A);
private:
	TWeakObjectPtr<AShopController> PC; TWeakObjectPtr<AStation> St; int32 What = 0, Ink = -1, Spot = -1; void Build();
};

/** Character creator; the figure itself stands on the stage behind it. */
class SLookEditor : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLookEditor) {} SLATE_ARGUMENT(FLook, Look) SLATE_ARGUMENT(TWeakObjectPtr<ALookPreview>, Stage) SLATE_ARGUMENT(TFunction<void(const FLook&)>, OnDone) SLATE_END_ARGS()
	void Construct(const FArguments& A);
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override { return FReply::Handled().CaptureMouse(SharedThis(this)); }
	virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { return FReply::Handled().ReleaseMouseCapture(); }
	virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent& E) override;
private:
	FLook L; TWeakObjectPtr<ALookPreview> Stage; TFunction<void(const FLook&)> Done; float Yaw = 20; bool bClose = false; void Build(); void Apply();
};

class SPauseMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPauseMenu) {} SLATE_ARGUMENT(TWeakObjectPtr<AShopController>, PC) SLATE_END_ARGS()
	void Construct(const FArguments& A);
};

class SMainMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMainMenu) {} SLATE_ARGUMENT(TWeakObjectPtr<UShopGameInstance>, GI) SLATE_ARGUMENT(TFunction<void()>, OnLook) SLATE_END_ARGS()
	void Construct(const FArguments& A);
	void Choose(bool bPersian); void Naming() { bNaming = true; Build(); }
private:
	TFunction<void()> OnLook;
	TWeakObjectPtr<UShopGameInstance> GI; TSharedPtr<SEditableTextBox> Address, ShopName; bool bNaming = false; FSlateBrush Back; TStrongObjectPtr<UTexture2D> BackTex; void Build();
};

/** Tattoo = trace the stencil; piercing = aim, then time the needle; laser = fade the ink without burning the skin. */
class SMiniGame : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMiniGame) : _Service(EService::Tattoo), _Design(0) {} SLATE_ARGUMENT(TWeakObjectPtr<AShopController>, PC) SLATE_ARGUMENT(EService, Service) SLATE_ARGUMENT(int32, Design) SLATE_ARGUMENT(FLinearColor, Ink) SLATE_END_ARGS()
	void Construct(const FArguments& A);
	virtual void Tick(const FGeometry& Geo, const double Now, const float Dt) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& E) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geo, const FPointerEvent& E) override;
	virtual FReply OnMouseMove(const FGeometry& Geo, const FPointerEvent& E) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& E) override { bDown = false; }
	virtual FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override { return FCursorReply::Cursor(EMouseCursor::Crosshairs); }
private:
	friend class AShopTest;
	struct FDot { FVector2f P; float V; };	// V: inked 0..1 for tattoos, ink left for laser
	TWeakObjectPtr<AShopController> PC; EService Sv = EService::Tattoo;
	TArray<TArray<FVector2f>> Lines; TArray<FDot> Dots; TArray<TArray<FVector2f>> Drawn;
	FLinearColor Ink = FLinearColor::Black; FVector2f Mouse = FVector2f::ZeroVector, Last = FVector2f::ZeroVector, Aim = FVector2f::ZeroVector, Mark = FVector2f::ZeroVector;
	bool bDown = false, bDone = false; float Pain = 0, Time = 0, Tol = .05f, Slips = 0, Travel = 0, Off = 0; int32 Stage = 0, Round = 0; float Score[3] = {}, AimScore = 0;
	bool Skilled(const TCHAR* Id) const; bool Owned(const TCHAR* Id) const;
	FVector2f ToCanvas(const FGeometry& Geo, const FVector2D& Screen) const; float Progress() const; void End(); FString Help() const; void NewMark();
};

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "ShopActors.h"
#include "ShopBody.h"
#include "ShopCharacter.generated.h"

class SDesignPicker; class SLookEditor; class SShopHUD; class SShopComputer; class SMiniGame; class SPauseMenu;

UCLASS() class AShopCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	AShopCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(Replicated) TObjectPtr<ADeliveryBox> Box;
	UPROPERTY(Replicated) bool bWorking = false;
	UPROPERTY(ReplicatedUsing = OnRep_Look) FLook Look;
	/** Where this player is lying to be worked on. */
	UPROPERTY(ReplicatedUsing = OnRep_Seat) TObjectPtr<AStation> Seat;
	UPROPERTY(ReplicatedUsing = OnRep_Ride) TObjectPtr<class AScooter> Ride;
	UFUNCTION() void OnRep_Ride();
	UPROPERTY() TObjectPtr<UShopBody> Body;
	UPROPERTY(VisibleAnywhere, Category = Shop) TObjectPtr<class UCameraComponent> Camera;
	UFUNCTION() void OnRep_Look();
	UFUNCTION() void OnRep_Seat();
	void Sit(AStation* St);		// server; null stands up
	void ToggleView();
	float GetControlOrBaseYaw() const { return Controller ? GetControlRotation().Yaw : GetActorRotation().Yaw; }
	/** What this player is looking at, within arm's reach. */
	AActor* Focus() const;
	static FString PromptFor(const AActor* A, const AShopCharacter* Who);
private:
	UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Anims; int32 Playing = -1; float Bob = 0; bool bThird = false;
};

UCLASS() class AShopController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;
	virtual void PlayerTick(float Dt) override;

	UFUNCTION(Server, Reliable) void ServerUse(AActor* What);
	UFUNCTION(Server, Reliable) void ServerDrop();
	UFUNCTION(Server, Reliable) void ServerOrder(int32 Product);
	UFUNCTION(Server, Reliable) void ServerBuy(FName Upgrade);
	UFUNCTION(Server, Reliable) void ServerLearn(FName Skill);
	UFUNCTION(Server, Reliable) void ServerDismiss(FName Duty);
	UFUNCTION(Server, Reliable) void ServerPrice(int32 Product, int32 Delta);
	UFUNCTION(Server, Reliable) void ServerNextDay();
	UFUNCTION(Server, Reliable) void ServerFinish(AStation* Station, float Quality, bool bCancelled, const TArray<uint32>& Lines);
	UFUNCTION(Server, Reliable) void ServerLook(FLook L);
	UFUNCTION(Server, Reliable) void ServerStand();
	UFUNCTION(Server, Reliable) void ServerStyle(uint8 Slot, uint8 I);
	UFUNCTION(Server, Reliable) void ServerRename(const FString& N);
	UFUNCTION(Server, Reliable) void ServerTownBuy(int32 Product);
	UFUNCTION(Server, Reliable) void ServerPack(int32 I);
	UFUNCTION(Server, Reliable) void ServerUnload(class AScooter* K);
	UFUNCTION(Server, Reliable) void ServerMix(int32 Recipe, int32 Times);
	UFUNCTION(Server, Reliable) void ServerMark(AStation* Station, int32 What, uint8 Ink, uint8 Spot);
	UFUNCTION(Client, Reliable) void ClientStart(AStation* Station, EService Service, int32 Design, uint8 Ink, uint8 Spot);
	/** Opens the choice of design, ink and place for a friend on the chair. */
	UFUNCTION(Client, Reliable) void ClientPick(AStation* Station);
	/** Marks belong to the player, so their own computer remembers them. */
	UFUNCTION(Client, Reliable) void ClientKeepLook(FLook L);
	/** Message id plus a number, so each player reads it in their own language. */
	UFUNCTION(Client, Reliable) void ClientNote(uint8 Msg, int32 N);

	void OpenComputer(int32 Tab = 0); void OpenLook(); void CloseUI(); void FinishMiniGame(float Quality, bool bCancelled, const TArray<uint32>& Lines = {}); void TogglePause();
	FString PromptText; TArray<TPair<FString, double>> Notes;
	UPROPERTY() TObjectPtr<AStation> Job;
	float LastQuality = 0;
	/** The close view of the skin while this player works; null otherwise. */
	UPROPERTY() TObjectPtr<class AInkStage> Work;
	UPROPERTY() TObjectPtr<UShopBody> WorkOn;
private:
	void Hide(bool b);		// the artist's own body is not in the way of the close view
	friend class AShopTest; friend class AShopNetTest;
	TSharedPtr<SShopHUD> HUD; TSharedPtr<SShopComputer> Computer; TSharedPtr<SMiniGame> Mini; TSharedPtr<SPauseMenu> Pause; TSharedPtr<SDesignPicker> Picker; TSharedPtr<SLookEditor> Editor;
	UPROPERTY() TObjectPtr<ALookPreview> Stage;
	void Show(TSharedRef<SWidget> W, int32 Z); void UIMode(bool b);
};

UCLASS() class AMenuController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;
private:
	TSharedPtr<SWidget> Menu, Editor; UPROPERTY() TObjectPtr<ALookPreview> Stage;
	void OpenLook();
};

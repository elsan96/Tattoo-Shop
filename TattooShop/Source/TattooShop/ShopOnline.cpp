#include "ShopOnline.h"
#include "ShopData.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "EOSShared.h"
#include "IEOSSDKManager.h"
#include "SocketSubsystemEOS.h"
#include "SocketSubsystemEOSUtils.h"
#include "eos_connect.h"
#include "eos_lobby.h"
#include "eos_sdk.h"

static const char* Bucket = "TattooShop"; static const int64 RoomVersion = 1;	// raise it when old and new copies can no longer play together
static FString T(const TCHAR* En, const TCHAR* Fa) { return Shop::bPersian ? Fa : En; }

static const TMap<FString, FString>& Keys()
{
	static TMap<FString, FString> K; static bool bRead = false; if (bRead) return K; bRead = true; FString S;
	if (!FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("Data/online.txt"))))
	{
#if !UE_BUILD_SHIPPING
		FFileHelper::LoadFileToString(S, *(FPaths::ProjectDir() / TEXT("../Online/epic.txt")));
#endif
	}
	TArray<FString> L; S.ParseIntoArrayLines(L); FString A, B; for (const FString& X : L) if (X.Split(TEXT("="), &A, &B)) K.Add(A.TrimStartAndEnd(), B.TrimStartAndEnd()); return K;
}
static FString Key(const TCHAR* N) { const FString* X = Keys().Find(N); return X ? *X : FString(); }
bool FShopOnline::Configured() { for (const TCHAR* N : {TEXT("ProductId"), TEXT("SandboxId"), TEXT("DeploymentId"), TEXT("ClientId"), TEXT("ClientSecret")}) if (Key(N).IsEmpty()) return false; return true; }

struct FShopOnline::FImpl
{
	IEOSPlatformHandlePtr Platform; EOS_HConnect Connect = nullptr; EOS_HLobby Lobby = nullptr; EOS_ProductUserId Me = nullptr;
	FString LobbyId; EOS_NotificationId Expiry = EOS_INVALID_NOTIFICATIONID, Status = EOS_INVALID_NOTIFICATIONID; bool bDevice = false;
};
/** What the engine's Epic sockets want to know about the player. */
class FShopSockets : public ISocketSubsystemEOSUtils
{
public:
	virtual EOS_ProductUserId GetLocalUserId() override { return Me; }
	virtual FString GetSessionId() override { return FString(); }
	virtual FName GetSubsystemInstanceName() override { return NAME_None; }
	virtual bool IsLoggedIn() override { return Me != nullptr; }
	EOS_ProductUserId Me = nullptr;
};
// freed by CloseSockets: connections still use them while the game closes
static TSharedPtr<FShopSockets, ESPMode::ThreadSafe>& Utils = *new TSharedPtr<FShopSockets, ESPMode::ThreadSafe>(); static TSharedPtr<FSocketSubsystemEOS, ESPMode::ThreadSafe>& Sockets = *new TSharedPtr<FSocketSubsystemEOS, ESPMode::ThreadSafe>();

void FShopOnline::CloseSockets()
{
	if (Sockets) static_cast<ISocketSubsystem*>(Sockets.Get())->Shutdown();
	Sockets.Reset(); Utils.Reset();
}

/** One answer from Epic. It arrives on the game thread, perhaps after we are gone. */
template<class D> struct TAnswer
{
	TWeakPtr<FShopOnline> Owner; TFunction<void(const D*)> F;
	static void EOS_CALL Fn(const D* X)
	{
		if (!EOS_EResult_IsOperationComplete(X->ResultCode)) return;	// it tries again by itself
		TAnswer* A = (TAnswer*)X->ClientData; if (const TSharedPtr<FShopOnline> O = A->Owner.Pin()) A->F(X); delete A;
	}
};
static FString Why(EOS_EResult R)
{
	UE_LOG(LogTemp, Warning, TEXT("Epic: %s"), *LexToString(R));
	if (R == EOS_EResult::EOS_NoConnection || R == EOS_EResult::EOS_TimedOut || R == EOS_EResult::EOS_ServiceFailure) return T(TEXT("no internet connection to Epic"), TEXT("اینترنت به سرور اپیک نمی‌رسه"));
	if (R == EOS_EResult::EOS_InvalidCredentials || R == EOS_EResult::EOS_AccessDenied || R == EOS_EResult::EOS_InvalidParameters) return T(TEXT("Epic did not accept the keys of this copy"), TEXT("اپیک کدهای این نسخه رو قبول نکرد")) + TEXT(" (") + LexToString(R) + TEXT(")");
	return LexToString(R);
}

FShopOnline::~FShopOnline()
{
	if (!P) return; Leave();
	if (P->Connect && P->Expiry != EOS_INVALID_NOTIFICATIONID) EOS_Connect_RemoveNotifyAuthExpiration(P->Connect, P->Expiry);
	if (P->Lobby && P->Status != EOS_INVALID_NOTIFICATIONID) EOS_Lobby_RemoveNotifyLobbyMemberStatusReceived(P->Lobby, P->Status);
}
bool FShopOnline::Fail(const FString& W) { Error = W; State = EState::Off; Code.Empty(); return false; }

void FShopOnline::SignIn(TFunction<void(bool)> Done)
{
	Error.Empty(); State = EState::Working; if (P && P->Me) { Done(true); return; }
	if (!Configured()) { Done(Fail(T(TEXT("online play is not set up in this copy"), TEXT("بازی آنلاین توی این نسخه راه‌اندازی نشده")))); return; }
	if (!P)
	{
		IEOSSDKManager* M = IEOSSDKManager::Get(); if (!M) { Done(Fail(TEXT("EOS SDK"))); return; }
		FEOSSDKPlatformConfig C; C.Name = TEXT("TattooShop"); C.ProductId = Key(TEXT("ProductId")); C.SandboxId = Key(TEXT("SandboxId")); C.DeploymentId = Key(TEXT("DeploymentId")); C.ClientId = Key(TEXT("ClientId")); C.ClientSecret = Key(TEXT("ClientSecret"));
		C.bDisableOverlay = C.bDisableSocialOverlay = true; C.bEnableRTC = false; M->AddPlatformConfig(C, true);
		auto N = MakeShared<FImpl>(); N->Platform = M->CreatePlatform(C.Name); if (!N->Platform) { Done(Fail(T(TEXT("the Epic keys are not right"), TEXT("کدهای اپیک درست نیستن")))); return; }
		N->Connect = EOS_Platform_GetConnectInterface(*N->Platform); N->Lobby = EOS_Platform_GetLobbyInterface(*N->Platform); P = N;
	}
	auto Create = [=, this]
	{
		EOS_Connect_CreateDeviceIdOptions O = {}; O.ApiVersion = 1; O.DeviceModel = "PC";
		auto* A = new TAnswer<EOS_Connect_CreateDeviceIdCallbackInfo>{AsWeak(), [=, this](const EOS_Connect_CreateDeviceIdCallbackInfo* X)
		{
			if (X->ResultCode != EOS_EResult::EOS_Success && X->ResultCode != EOS_EResult::EOS_DuplicateNotAllowed) { Done(Fail(Why(X->ResultCode))); return; }	// a duplicate: this computer already has one
			P->bDevice = true; Login(Done);
		}};
		EOS_Connect_CreateDeviceId(P->Connect, &O, A, &TAnswer<EOS_Connect_CreateDeviceIdCallbackInfo>::Fn);
	};
	if (P->bDevice) { Login(Done); return; }
	if (FParse::Param(FCommandLine::Get(), TEXT("ShopOnlineFresh")))	// for tests: a second player on the same computer
	{
		EOS_Connect_DeleteDeviceIdOptions O = {}; O.ApiVersion = 1;
		EOS_Connect_DeleteDeviceId(P->Connect, &O, new TAnswer<EOS_Connect_DeleteDeviceIdCallbackInfo>{AsWeak(), [Create](const EOS_Connect_DeleteDeviceIdCallbackInfo*) { Create(); }}, &TAnswer<EOS_Connect_DeleteDeviceIdCallbackInfo>::Fn); return;
	}
	Create();
}
void FShopOnline::Login(TFunction<void(bool)> Done)
{
	auto In = [=, this](EOS_ProductUserId Id)
	{
		P->Me = Id; if (!Utils) Utils = MakeShared<FShopSockets, ESPMode::ThreadSafe>(); Utils->Me = Id;
		if (!Sockets)
		{
			Sockets = MakeShared<FSocketSubsystemEOS, ESPMode::ThreadSafe>(P->Platform, Utils); FString E; static_cast<ISocketSubsystem*>(Sockets.Get())->Init(E);
		}
		Watch(); Done(true);
	};
	EOS_Connect_Credentials C = {}; C.ApiVersion = 1; C.Token = nullptr; C.Type = EOS_EExternalCredentialType::EOS_ECT_DEVICEID_ACCESS_TOKEN;
	EOS_Connect_UserLoginInfo U = {}; U.ApiVersion = 2; U.DisplayName = "Player"; EOS_Connect_LoginOptions O = {}; O.ApiVersion = 2; O.Credentials = &C; O.UserLoginInfo = &U;
	EOS_Connect_Login(P->Connect, &O, new TAnswer<EOS_Connect_LoginCallbackInfo>{AsWeak(), [=, this](const EOS_Connect_LoginCallbackInfo* X)
	{
		if (X->ResultCode == EOS_EResult::EOS_Success) { In(X->LocalUserId); return; }
		if (X->ResultCode != EOS_EResult::EOS_InvalidUser || !X->ContinuanceToken) { Done(Fail(Why(X->ResultCode))); return; }
		EOS_Connect_CreateUserOptions N = {}; N.ApiVersion = 1; N.ContinuanceToken = X->ContinuanceToken;		// first time here
		EOS_Connect_CreateUser(P->Connect, &N, new TAnswer<EOS_Connect_CreateUserCallbackInfo>{AsWeak(), [=, this](const EOS_Connect_CreateUserCallbackInfo* Y) { if (Y->ResultCode == EOS_EResult::EOS_Success) In(Y->LocalUserId); else Done(Fail(Why(Y->ResultCode))); }}, &TAnswer<EOS_Connect_CreateUserCallbackInfo>::Fn);
	}}, &TAnswer<EOS_Connect_LoginCallbackInfo>::Fn);
}
/** A sign-in lasts an hour and the room can be lost with the connection: renew both quietly. */
void FShopOnline::Watch()
{
	if (P->Expiry == EOS_INVALID_NOTIFICATIONID)
	{
		EOS_Connect_AddNotifyAuthExpirationOptions O = {}; O.ApiVersion = 1;
		P->Expiry = EOS_Connect_AddNotifyAuthExpiration(P->Connect, &O, this, [](const EOS_Connect_AuthExpirationCallbackInfo* X) { FShopOnline* Me = (FShopOnline*)X->ClientData; const EState S = Me->State; const FString C = Me->Code; Me->Login([Me, S, C](bool b) { if (!b) { Me->State = S; Me->Code = C; } }); });
	}
	if (P->Status == EOS_INVALID_NOTIFICATIONID)
	{
		EOS_Lobby_AddNotifyLobbyMemberStatusReceivedOptions O = {}; O.ApiVersion = 1;
		P->Status = EOS_Lobby_AddNotifyLobbyMemberStatusReceived(P->Lobby, &O, this, [](const EOS_Lobby_LobbyMemberStatusReceivedCallbackInfo* X)
		{
			FShopOnline* Me = (FShopOnline*)X->ClientData; if (Me->State != EState::Hosting || Me->P->LobbyId != UTF8_TO_TCHAR(X->LobbyId)) return;
			const bool bMine = X->CurrentStatus == EOS_ELobbyMemberStatus::EOS_LMS_CLOSED || (X->TargetUserId == Me->P->Me && X->CurrentStatus != EOS_ELobbyMemberStatus::EOS_LMS_JOINED && X->CurrentStatus != EOS_ELobbyMemberStatus::EOS_LMS_PROMOTED);
			if (bMine) { Me->P->LobbyId.Empty(); Me->Room([](bool) {}); }
		});
	}
}

bool FShopOnline::IsCode(const FString& X, FString& Clean)
{
	Clean = X.ToUpper().Replace(TEXT(" "), TEXT("")).Replace(TEXT("-"), TEXT("")); if (Clean.Len() != 6) return false;
	for (TCHAR C : Clean) if (!((C >= 'A' && C <= 'Z') || (C >= '2' && C <= '9'))) return false; return true;
}
void FShopOnline::Host(TFunction<void(bool)> Done)
{
	if (State != EState::Off) return; const int32 Me = ++Serial;
	SignIn([=, this](bool b)
	{
		if (Me != Serial) return; if (!b) { Done(false); return; }
		static const TCHAR* A = TEXT("ABCDEFGHJKLMNPQRSTUVWXYZ23456789"); const FGuid G = FGuid::NewGuid(); Code.Empty(); for (int32 i = 0; i < 6; ++i) Code.AppendChar(A[(G[i % 4] >> (8 * (i / 4))) & 31]);	// 32 letters without the ones that look alike
		Room(Done);
	});
}
void FShopOnline::Room(TFunction<void(bool)> Done)
{
	const int32 Me = Serial; EOS_Lobby_CreateLobbyOptions O = {}; O.ApiVersion = 10; O.LocalUserId = P->Me; O.MaxLobbyMembers = 4; O.PermissionLevel = EOS_ELobbyPermissionLevel::EOS_LPL_PUBLICADVERTISED; O.BucketId = Bucket; O.bDisableHostMigration = EOS_TRUE;
	EOS_Lobby_CreateLobby(P->Lobby, &O, new TAnswer<EOS_Lobby_CreateLobbyCallbackInfo>{AsWeak(), [=, this](const EOS_Lobby_CreateLobbyCallbackInfo* X)
	{
		if (X->ResultCode != EOS_EResult::EOS_Success) { Done(Fail(Why(X->ResultCode))); return; }
		P->LobbyId = UTF8_TO_TCHAR(X->LobbyId); if (Me != Serial) { Leave(); return; }
		EOS_HLobbyModification H = nullptr; EOS_Lobby_UpdateLobbyModificationOptions Q = {}; Q.ApiVersion = 1; Q.LocalUserId = P->Me; Q.LobbyId = X->LobbyId;
		EOS_EResult R = EOS_Lobby_UpdateLobbyModification(P->Lobby, &Q, &H); const FTCHARToUTF8 C(*Code);
		auto Add = [&](const char* K, auto Set) { EOS_Lobby_AttributeData D = {}; D.ApiVersion = 1; D.Key = K; Set(D); EOS_LobbyModification_AddAttributeOptions W = {}; W.ApiVersion = 2; W.Attribute = &D; W.Visibility = EOS_ELobbyAttributeVisibility::EOS_LAT_PUBLIC; if (R == EOS_EResult::EOS_Success) R = EOS_LobbyModification_AddAttribute(H, &W); };
		Add("CODE", [&](EOS_Lobby_AttributeData& D) { D.ValueType = EOS_ELobbyAttributeType::EOS_AT_STRING; D.Value.AsUtf8 = C.Get(); }); Add("VERSION", [&](EOS_Lobby_AttributeData& D) { D.ValueType = EOS_ELobbyAttributeType::EOS_AT_INT64; D.Value.AsInt64 = RoomVersion; });
		if (R != EOS_EResult::EOS_Success) { if (H) EOS_LobbyModification_Release(H); const FString W = Why(R); Leave(); Done(Fail(W)); return; }
		EOS_Lobby_UpdateLobbyOptions U = {}; U.ApiVersion = 1; U.LobbyModificationHandle = H;
		EOS_Lobby_UpdateLobby(P->Lobby, &U, new TAnswer<EOS_Lobby_UpdateLobbyCallbackInfo>{AsWeak(), [=, this](const EOS_Lobby_UpdateLobbyCallbackInfo* Y)
		{
			if (Me != Serial) return; if (Y->ResultCode != EOS_EResult::EOS_Success && Y->ResultCode != EOS_EResult::EOS_NoChange) { const FString W = Why(Y->ResultCode); Leave(); Done(Fail(W)); return; }
			State = EState::Hosting; Done(true);
		}}, &TAnswer<EOS_Lobby_UpdateLobbyCallbackInfo>::Fn); EOS_LobbyModification_Release(H);
	}}, &TAnswer<EOS_Lobby_CreateLobbyCallbackInfo>::Fn);
}
void FShopOnline::Find(const FString& InCode, TFunction<void(const FString&)> Done)
{
	if (State != EState::Off) return; const int32 Me = ++Serial;
	SignIn([=, this](bool b)
	{
		if (Me != Serial) return; if (!b) { Done(FString()); return; }
		EOS_HLobbySearch S = nullptr; EOS_Lobby_CreateLobbySearchOptions O = {}; O.ApiVersion = 1; O.MaxResults = 1; EOS_EResult R = EOS_Lobby_CreateLobbySearch(P->Lobby, &O, &S); const FTCHARToUTF8 C(*InCode);
		EOS_Lobby_AttributeData D = {}; D.ApiVersion = 1; D.Key = "CODE"; D.ValueType = EOS_ELobbyAttributeType::EOS_AT_STRING; D.Value.AsUtf8 = C.Get(); EOS_LobbySearch_SetParameterOptions W = {}; W.ApiVersion = 1; W.Parameter = &D; W.ComparisonOp = EOS_EComparisonOp::EOS_CO_EQUAL;
		if (R == EOS_EResult::EOS_Success) R = EOS_LobbySearch_SetParameter(S, &W);
		if (R == EOS_EResult::EOS_Success) { D.Key = EOS_LOBBY_SEARCH_BUCKET_ID; D.Value.AsUtf8 = Bucket; R = EOS_LobbySearch_SetParameter(S, &W); }
		if (R != EOS_EResult::EOS_Success) { if (S) EOS_LobbySearch_Release(S); Fail(Why(R)); Done(FString()); return; }
		EOS_LobbySearch_FindOptions F = {}; F.ApiVersion = 1; F.LocalUserId = P->Me;
		EOS_LobbySearch_Find(S, &F, new TAnswer<EOS_LobbySearch_FindCallbackInfo>{AsWeak(), [=, this](const EOS_LobbySearch_FindCallbackInfo* X)
		{
			FString To; EOS_HLobbyDetails H = nullptr; EOS_LobbySearch_CopySearchResultByIndexOptions I = {}; I.ApiVersion = 1;
			if (X->ResultCode != EOS_EResult::EOS_Success && X->ResultCode != EOS_EResult::EOS_NotFound) Fail(Why(X->ResultCode));
			else if (X->ResultCode == EOS_EResult::EOS_NotFound || EOS_LobbySearch_CopySearchResultByIndex(S, &I, &H) != EOS_EResult::EOS_Success || !H) Fail(T(TEXT("no open shop has this code"), TEXT("مغازه بازی با این کد پیدا نشد")));
			else
			{
				EOS_Lobby_Attribute* V = nullptr; EOS_LobbyDetails_CopyAttributeByKeyOptions K = {}; K.ApiVersion = 1; K.AttrKey = "VERSION"; const bool bSame = EOS_LobbyDetails_CopyAttributeByKey(H, &K, &V) == EOS_EResult::EOS_Success && V && V->Data && V->Data->Value.AsInt64 == RoomVersion; if (V) EOS_Lobby_Attribute_Release(V);
				EOS_LobbyDetails_GetLobbyOwnerOptions G = {}; G.ApiVersion = 1; const EOS_ProductUserId Id = EOS_LobbyDetails_GetLobbyOwner(H, &G); char Text[EOS_PRODUCTUSERID_MAX_LENGTH + 1]; int32_t N = sizeof(Text);
				if (!bSame) Fail(T(TEXT("your friend has another version of the game"), TEXT("نسخه بازی دوستت با مال تو فرق داره")));
				else if (Id == P->Me) Fail(T(TEXT("this is your own shop"), TEXT("این کد مغازه خودته")));
				else if (EOS_ProductUserId_ToString(Id, Text, &N) != EOS_EResult::EOS_Success) Fail(TEXT("EOS")); else { To = FString::Printf(TEXT("[EOS:%s]:7777"), UTF8_TO_TCHAR(Text));	/* in brackets, or Unreal takes EOS for a protocol */ State = EState::Off; }
			}
			if (H) EOS_LobbyDetails_Release(H); EOS_LobbySearch_Release(S); if (Me == Serial) Done(To);
		}}, &TAnswer<EOS_LobbySearch_FindCallbackInfo>::Fn);
	});
}
void FShopOnline::Leave()
{
	++Serial; State = EState::Off; Code.Empty(); if (!P || P->LobbyId.IsEmpty()) return;
	const FTCHARToUTF8 Id(*P->LobbyId); EOS_Lobby_DestroyLobbyOptions O = {}; O.ApiVersion = 1; O.LocalUserId = P->Me; O.LobbyId = Id.Get(); EOS_Lobby_DestroyLobby(P->Lobby, &O, nullptr, [](const EOS_Lobby_DestroyLobbyCallbackInfo*) {}); P->LobbyId.Empty();
}

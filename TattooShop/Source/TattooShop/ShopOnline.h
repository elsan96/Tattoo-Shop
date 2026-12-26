#pragma once
#include "CoreMinimal.h"

/** Playing with friends over the internet through Epic Online Services: nobody needs an account, an address or an open port.
	The host gets a short room code; a friend types it. The keys come from Content/Data/online.txt (see Tools/package.sh). */
class FShopOnline : public TSharedFromThis<FShopOnline>
{
public:
	enum class EState : uint8 { Off, Working, Hosting };
	~FShopOnline();
	static bool Configured();
	/** Only while the game closes, after the last connection is gone. */
	static void CloseSockets();
	/** Signs in and puts a room with a new code on the list. */
	void Host(TFunction<void(bool)> Done);
	/** Signs in and looks the code up; gives the address to travel to, or nothing. */
	void Find(const FString& InCode, TFunction<void(const FString&)> Done);
	void Leave();
	static bool IsCode(const FString& X, FString& Clean);
	EState State = EState::Off;
	FString Code, Error;
private:
	struct FImpl; TSharedPtr<FImpl> P; int32 Serial = 0;
	void SignIn(TFunction<void(bool)> Done); void Login(TFunction<void(bool)> Done); void Room(TFunction<void(bool)> Done); void Watch();
	bool Fail(const FString& Why);
};

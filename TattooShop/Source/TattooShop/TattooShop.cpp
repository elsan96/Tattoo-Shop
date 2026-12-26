#include "Modules/ModuleManager.h"
#include "ShopOnline.h"

/** The game's own code. When the game closes it is unloaded after the last connections are gone and before Epic's own code: the moment to close Epic's sockets. */
class FTattooShopModule : public FDefaultGameModuleImpl
{
public:
	virtual void ShutdownModule() override { FShopOnline::CloseSockets(); }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FTattooShopModule, TattooShop, "TattooShop");

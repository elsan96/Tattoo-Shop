#include "ShopData.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace Shop
{
bool bPersian = true;
FString T(const FTx& X) { return bPersian ? X.Fa : X.En; }

const TArray<FProductDef>& Products()
{
	using C = ECategory;
	static const TArray<FProductDef> P = {
		{TEXT("Needle"),   {TEXT("Sterile needles"),TEXT("سوزن استریل")},      TEXT("S_NeedleBox"),C::Supply, 35, 0, 1, 20},
		{TEXT("Glove"),    {TEXT("Gloves"),TEXT("دستکش")},                    TEXT("S_Gloves"),   C::Supply, 25, 0, 1, 30},
		{TEXT("Balm"),     {TEXT("Aftercare balm"),TEXT("بالم مراقبت تتو")},   TEXT("P_AftercareBalm"),C::Aftercare, 6, 14, 1, 12},
		{TEXT("Soap"),     {TEXT("Antibacterial soap"),TEXT("صابون آنتی‌باکتریال")},TEXT("P_AntibacterialSoap"),C::Aftercare, 4, 10, 1, 12},
		{TEXT("Skin"),     {TEXT("Second-skin film"),TEXT("پانسمان شفاف تتو")},TEXT("P_SecondSkin"),C::Aftercare, 8, 19, 3, 10},
		{TEXT("Sun"),      {TEXT("Tattoo sunscreen"),TEXT("ضدآفتاب تتو")},     TEXT("P_Sunscreen"),C::Aftercare, 7, 17, 4, 10},
		{TEXT("Saline"),   {TEXT("Piercing saline spray"),TEXT("اسپری سالین پیرسینگ")},TEXT("P_SalineSpray"),C::Aftercare, 5, 13, 3, 12},
		{TEXT("Pins"),     {TEXT("Punk pins"),TEXT("پیکسل پانک")},            TEXT("P_PatchPins"),C::Punk, 3, 8, 1, 16},
		{TEXT("Choker"),   {TEXT("Spiked choker"),TEXT("چوکر میخ‌دار")},       TEXT("P_SpikedChoker"),C::Punk, 9, 22, 2, 8},
		{TEXT("Chain"),    {TEXT("Wallet chain"),TEXT("زنجیر شلوار")},         TEXT("P_WalletChain"),C::Punk, 7, 18, 2, 8},
		{TEXT("Tee"),      {TEXT("Skull band tee"),TEXT("تیشرت اسکلت")},       TEXT("P_BandTee"),  C::Punk, 12, 30, 3, 8},
		{TEXT("Belt"),     {TEXT("Studded belt"),TEXT("کمربند میخ‌دار")},      TEXT("P_StuddedBelt"),C::Punk, 14, 35, 4, 6},
		{TEXT("Beanie"),   {TEXT("Beanie"),TEXT("کلاه بافت")},                TEXT("P_Beanie"),   C::Punk, 8, 20, 3, 8},
		{TEXT("Boots"),    {TEXT("Combat boots"),TEXT("بوت پانک")},           TEXT("P_CombatBoots"),C::Punk, 45, 99, 6, 4},
		{TEXT("Stud"),     {TEXT("Gem studs"),TEXT("گوشواره نگین‌دار")},       TEXT("P_StudGem"),  C::Jewellery, 6, 16, 2, 10},
		{TEXT("Hoop"),     {TEXT("Nose hoop"),TEXT("حلقه بینی")},             TEXT("P_HoopRing"), C::Jewellery, 7, 19, 3, 10},
		{TEXT("Barbell"),  {TEXT("Titanium barbell"),TEXT("باربل تیتانیوم")},  TEXT("P_Barbell"),  C::Jewellery, 9, 24, 4, 10},
		{TEXT("Septum"),   {TEXT("Septum ring"),TEXT("پیرسینگ سپتوم")},       TEXT("P_Septum"),   C::Jewellery, 10, 27, 5, 10},
		{TEXT("Plug"),     {TEXT("Ear plugs"),TEXT("تانل گوش")},              TEXT("P_GaugePlug"),C::Jewellery, 12, 32, 6, 8},
		{TEXT("InkBlack"), {TEXT("Black ink"),TEXT("جوهر مشکی")}, TEXT("S_InkSet"), C::Ink, 22, 0, 1, 10},
		{TEXT("InkWhite"), {TEXT("White ink"),TEXT("جوهر سفید")}, TEXT("S_InkSet"), C::Ink, 24, 0, 1, 10},
		{TEXT("InkRed"), {TEXT("Red ink"),TEXT("جوهر قرمز")}, TEXT("S_InkSet"), C::Ink, 26, 0, 1, 10},
		{TEXT("InkBlue"), {TEXT("Blue ink"),TEXT("جوهر آبی")}, TEXT("S_InkSet"), C::Ink, 28, 0, 2, 10},
		{TEXT("InkGreen"), {TEXT("Green ink"),TEXT("جوهر سبز")}, TEXT("S_InkSet"), C::Ink, 28, 0, 2, 10},
		{TEXT("InkYellow"), {TEXT("Yellow ink"),TEXT("جوهر زرد")}, TEXT("S_InkSet"), C::Ink, 28, 0, 3, 10},
		{TEXT("InkPurple"), {TEXT("Purple ink"),TEXT("جوهر بنفش")}, TEXT("S_InkSet"), C::Ink, 30, 0, 3, 10},
		{TEXT("InkBase"), {TEXT("Ink base"),TEXT("بیس جوهر")}, TEXT("S_InkSet"), C::Material, 30, 0, 2, 10},
		{TEXT("MCopper"), {TEXT("Copper powder"),TEXT("پودر مس")}, TEXT("S_InkSet"), C::Material, 45, 0, 2, 5},
		{TEXT("MSilver"), {TEXT("Silver powder"),TEXT("پودر نقره")}, TEXT("S_InkSet"), C::Material, 60, 0, 2, 5},
		{TEXT("MUV"), {TEXT("UV pigment"),TEXT("رنگدانه فرابنفش")}, TEXT("S_InkSet"), C::Material, 80, 0, 3, 5},
		{TEXT("MGold"), {TEXT("Gold powder"),TEXT("پودر طلا")}, TEXT("S_InkSet"), C::Material, 110, 0, 3, 5},
		{TEXT("MPearl"), {TEXT("Pearl powder"),TEXT("پودر صدف")}, TEXT("S_InkSet"), C::Material, 70, 0, 4, 5},
		{TEXT("MRose"), {TEXT("Rose gold powder"),TEXT("پودر رزگلد")}, TEXT("S_InkSet"), C::Material, 95, 0, 4, 5},
		{TEXT("SCopper"), {TEXT("Copper ink"),TEXT("جوهر مسی")}, TEXT("S_InkSet"), C::Special, 0, 0, 2, 0},
		{TEXT("SSilver"), {TEXT("Silver ink"),TEXT("جوهر نقره‌ای")}, TEXT("S_InkSet"), C::Special, 0, 0, 2, 0},
		{TEXT("SUV"), {TEXT("UV ink"),TEXT("جوهر فرابنفش")}, TEXT("S_InkSet"), C::Special, 0, 0, 3, 0},
		{TEXT("SGold"), {TEXT("Gold ink"),TEXT("جوهر طلایی")}, TEXT("S_InkSet"), C::Special, 0, 0, 3, 0},
		{TEXT("SPearl"), {TEXT("Pearl ink"),TEXT("جوهر صدفی")}, TEXT("S_InkSet"), C::Special, 0, 0, 4, 0},
		{TEXT("SRose"), {TEXT("Rose gold ink"),TEXT("جوهر رزگلد")}, TEXT("S_InkSet"), C::Special, 0, 0, 4, 0},
		{TEXT("MGlow"), {TEXT("Glow pigment"),TEXT("پودر شب‌تاب")}, TEXT("S_InkSet"), C::Material, 130, 0, 4, 5},
		{TEXT("MDiamond"), {TEXT("Diamond dust"),TEXT("پودر الماس")}, TEXT("S_InkSet"), C::Material, 240, 0, 5, 5},
		{TEXT("SGlow"), {TEXT("Glow-in-the-dark ink"),TEXT("جوهر شب‌تاب")}, TEXT("S_InkSet"), C::Special, 0, 0, 4, 0},
		{TEXT("SDiamond"), {TEXT("Diamond ink"),TEXT("جوهر الماس")}, TEXT("S_InkSet"), C::Special, 0, 0, 5, 0},
	};
	return P;
}
const TArray<FUpgradeDef>& Upgrades()
{
	static const TArray<FUpgradeDef> U = {
		{TEXT("Shelf1"),{TEXT("First shelf"),TEXT("قفسه اول")},{TEXT("Lets you sell aftercare and punk goods."),TEXT("با این می‌تونی محصولات مراقبت و پانکی بفروشی.")},150,1,TEXT(""),TEXT("shelf1"),0},
		{TEXT("Plants"),{TEXT("Plants"),TEXT("گلدون‌ها")},{TEXT("A nicer shop: every service pays 4% more."),TEXT("مغازه قشنگ‌تر: دستمزد همه کارها ۴٪ بیشتر.")},90,1,TEXT(""),TEXT("plants"),0},
		{TEXT("Bench"),{TEXT("Ink mixing bench"),TEXT("میز ترکیب جوهر")},{TEXT("Mix special inks: gold, silver, copper, rose gold, UV and pearl."),TEXT("ساخت جوهرهای خاص: طلایی، نقره‌ای، مسی، رزگلد، فرابنفش و صدفی.")},380,2,TEXT(""),TEXT("bench"),0},
		{TEXT("Hall"),{TEXT("Knock down the wall"),TEXT("خراب کردن دیوار و بزرگ کردن مغازه")},{TEXT("Doubles the shop. Needed for the lounge, a second chair and the back rooms."),TEXT("مغازه دو برابر میشه. لازمه برای مبل، صندلی دوم و اتاق‌های پشتی.")},700,2,TEXT(""),TEXT("hall"),0},
		{TEXT("Sofa"),{TEXT("Waiting area"),TEXT("مبل و جای انتظار")},{TEXT("Two customers can wait here for a free chair."),TEXT("دو تا مشتری می‌تونن اینجا منتظر صندلی خالی بمونن.")},260,2,TEXT("Hall"),TEXT("sofa"),0},
		{TEXT("Case"),{TEXT("Jewellery case"),TEXT("ویترین زیورآلات")},{TEXT("Lets you sell piercing jewellery."),TEXT("فروش انواع زیورآلات پیرسینگ رو باز می‌کنه.")},350,2,TEXT(""),TEXT("case"),0},
		{TEXT("Shelf2"),{TEXT("Second shelf"),TEXT("قفسه دوم")},{TEXT("Room for more kinds of punk goods."),TEXT("جا برای اجناس پانکی بیشتر.")},320,3,TEXT("Shelf1"),TEXT("shelf2"),0},
		{TEXT("Flash"),{TEXT("Flash art wall"),TEXT("دیوار طرح‌های تتو")},{TEXT("Every service pays 4% more."),TEXT("دستمزد همه کارها ۴٪ بیشتر.")},240,2,TEXT("Hall"),TEXT("flash"),0},
		{TEXT("Neon"),{TEXT("Neon sign and mirror"),TEXT("تابلوی نئون و آینه")},{TEXT("Every service pays 4% more."),TEXT("دستمزد همه کارها ۴٪ بیشتر.")},420,3,TEXT("Hall"),TEXT("neon"),0},
		{TEXT("Chair2"),{TEXT("Second tattoo chair"),TEXT("صندلی تتوی دوم")},{TEXT("Two tattoos at the same time."),TEXT("همزمان دو تا تتو.")},1100,3,TEXT("Hall"),TEXT("tattoo2"),0},
		{TEXT("Piercing"),{TEXT("Piercing room and tools"),TEXT("اتاق و دستگاه پیرسینگ")},{TEXT("Opens the left back room: bed, tools and autoclave."),TEXT("اتاق پشتی سمت چپ با تخت، ابزار و اتوکلاو باز میشه.")},1500,4,TEXT("Hall"),TEXT("piercing"),0},
		{TEXT("Laser"),{TEXT("Laser removal room"),TEXT("اتاق تتو ریموور لیزری")},{TEXT("Opens the right back room with a Q-switch laser."),TEXT("اتاق پشتی سمت راست با دستگاه لیزر باز میشه.")},4500,6,TEXT("Piercing"),TEXT("laser"),0},
		{TEXT("ProMachine"),{TEXT("Pro rotary machine"),TEXT("دستگاه تتوی حرفه‌ای")},{TEXT("Steadier line: more forgiving tracing."),TEXT("خط ثابت‌تر، خطای کمتر موقع تتو.")},1200,4,TEXT(""),TEXT(""),0},
		{TEXT("Sign"),    {TEXT("Street advertising"),TEXT("تبلیغات خیابونی")},{TEXT("25% more visitors."),TEXT("۲۵٪ مشتری بیشتر.")},900,3,TEXT(""),TEXT(""),0},
		{TEXT("Card"),    {TEXT("Card terminal"),TEXT("کارت‌خوان")},{TEXT("Bigger baskets: customers buy up to 4 items."),TEXT("مشتری‌ها تا ۴ جنس می‌خرن.")},600,2,TEXT(""),TEXT(""),0},
		{TEXT("Scooter"),{TEXT("Delivery scooter"),TEXT("اسکوتر")},{TEXT("Get around the neighbourhood faster and carry six boxes."),TEXT("توی محله سریع‌تر برو و شش تا جعبه با هم بیار.")},650,2,TEXT(""),TEXT("scooter"),0},
		{TEXT("Web"),{TEXT("Online store"),TEXT("فروشگاه آنلاین")},{TEXT("Orders come in on the laptop: pack them and post them outside."),TEXT("سفارش‌ها توی لپ‌تاپ میان: بسته‌بندی کن و بیرون پست کن.")},450,3,TEXT("Shelf1"),TEXT(""),0},
		{TEXT("Cashier"), {TEXT("Hire a cashier"),TEXT("استخدام صندوق‌دار")},{TEXT("Checks customers out for you."),TEXT("خودش پول مشتری‌ها رو حساب می‌کنه.")},400,4,TEXT(""),TEXT(""),70},
		{TEXT("Cleaner"), {TEXT("Hire a cleaner"),TEXT("استخدام نظافتچی")},{TEXT("Keeps stations and floor sterile."),TEXT("میز کارها و مغازه رو تمیز نگه می‌داره.")},300,3,TEXT(""),TEXT(""),50},
		{TEXT("Apprentice"),{TEXT("Hire an apprentice"),TEXT("استخدام شاگرد تتوکار")},{TEXT("Works on waiting tattoo customers."),TEXT("مشتری‌های تتوی منتظر رو انجام میده.")},900,5,TEXT(""),TEXT(""),120},
		{TEXT("Stocker"),{TEXT("Hire a stock keeper"),TEXT("استخدام انباردار")},{TEXT("Unpacks deliveries onto the shelves and into storage."),TEXT("جعبه‌های سفارش رو خودش باز می‌کنه و می‌چینه.")},350,3,TEXT(""),TEXT(""),45},
		{TEXT("Piercer"),{TEXT("Hire a piercer"),TEXT("استخدام پیرسر")},{TEXT("Works on waiting piercing customers."),TEXT("مشتری‌های پیرسینگ منتظر رو انجام میده.")},1000,5,TEXT("Piercing"),TEXT(""),110},
		{TEXT("LaserTech"),{TEXT("Hire a laser technician"),TEXT("استخدام تکنسین لیزر")},{TEXT("Works on waiting laser customers."),TEXT("مشتری‌های لیزر منتظر رو انجام میده.")},1900,7,TEXT("Laser"),TEXT(""),170},
	};
	return U;
}
const TArray<FSkillDef>& Skills()
{
	using B = EBranch;
	static const TArray<FSkillDef> S = {
		{TEXT("Ink1"),{TEXT("Steady hand"),TEXT("دست ثابت")},{TEXT("Wider tracing tolerance."),TEXT("موقع کشیدن خط، خطای مجاز بیشتره.")},B::Ink,1},
		{TEXT("Ink2"),{TEXT("Custom flash"),TEXT("طرح اختصاصی")},{TEXT("Tattoos pay 25% more."),TEXT("دستمزد تتو ۲۵٪ بیشتر.")},B::Ink,2},
		{TEXT("Ink3"),{TEXT("Ink master"),TEXT("استاد جوهر")},{TEXT("Large pieces: tattoos pay another 50%."),TEXT("کارهای بزرگ: دستمزد تتو ۵۰٪ دیگه هم بیشتر.")},B::Ink,3},
		{TEXT("Prc1"),{TEXT("Clean mark"),TEXT("علامت‌گذاری دقیق")},{TEXT("Slower piercing target."),TEXT("هدف پیرسینگ کندتر حرکت می‌کنه.")},B::Piercing,1},
		{TEXT("Prc2"),{TEXT("Jewellery upsell"),TEXT("فروش زیور همراه")},{TEXT("Good piercings also sell jewellery."),TEXT("بعد از پیرسینگ خوب، مشتری زیورآلات هم می‌خره.")},B::Piercing,2},
		{TEXT("Prc3"),{TEXT("Body-mod expert"),TEXT("متخصص پیرسینگ")},{TEXT("Piercings pay 60% more."),TEXT("دستمزد پیرسینگ ۶۰٪ بیشتر.")},B::Piercing,3},
		{TEXT("Las1"),{TEXT("Cooling air"),TEXT("خنک‌کننده پوست")},{TEXT("Skin heats 35% slower."),TEXT("پوست ۳۵٪ دیرتر داغ میشه.")},B::Laser,1},
		{TEXT("Las2"),{TEXT("Wide spot"),TEXT("پرتوی پهن")},{TEXT("Laser clears a wider area."),TEXT("لیزر سطح بیشتری رو پاک می‌کنه.")},B::Laser,2},
		{TEXT("Las3"),{TEXT("Removal clinic"),TEXT("کلینیک ریموو")},{TEXT("Laser sessions pay 60% more."),TEXT("دستمزد لیزر ۶۰٪ بیشتر.")},B::Laser,3},
		{TEXT("Ret1"),{TEXT("Window display"),TEXT("ویترین جذاب")},{TEXT("More shoppers."),TEXT("خریدار بیشتر.")},B::Retail,1},
		{TEXT("Ret2"),{TEXT("Wholesale deal"),TEXT("خرید عمده")},{TEXT("Orders cost 20% less."),TEXT("سفارش جنس ۲۰٪ ارزون‌تر.")},B::Retail,2},
		{TEXT("Ret3"),{TEXT("Punk label"),TEXT("برند پانک")},{TEXT("Punk goods sell for 40% more."),TEXT("اجناس پانکی ۴۰٪ گرون‌تر فروش میره.")},B::Retail,3},
		{TEXT("Car1"),{TEXT("Sterile routine"),TEXT("روتین استریل")},{TEXT("Shop gets dirty half as fast."),TEXT("مغازه نصف سرعت کثیف میشه.")},B::Care,1},
		{TEXT("Car2"),{TEXT("Good host"),TEXT("مهمون‌نواز")},{TEXT("Customers wait 50% longer."),TEXT("مشتری‌ها ۵۰٪ بیشتر صبر می‌کنن.")},B::Care,2},
		{TEXT("Car3"),{TEXT("Five-star studio"),TEXT("استودیوی پنج‌ستاره")},{TEXT("Tips are doubled."),TEXT("انعام‌ها دو برابر میشه.")},B::Care,3},
	};
	return S;
}
const TArray<FRecipeDef>& Recipes()
{
	static const TArray<FRecipeDef> R = {{TEXT("SCopper"),TEXT("MCopper"),2,2},{TEXT("SSilver"),TEXT("MSilver"),2,2},{TEXT("SUV"),TEXT("MUV"),3,2},{TEXT("SGold"),TEXT("MGold"),3,2},{TEXT("SPearl"),TEXT("MPearl"),4,2},{TEXT("SRose"),TEXT("MRose"),4,2},{TEXT("SGlow"),TEXT("MGlow"),4,2},{TEXT("SDiamond"),TEXT("MDiamond"),5,2}};
	return R;
}
const TArray<FDecorDef>& Decor(int32 Slot)
{
	static const TArray<FDecorDef> D[] = {
		{{{TEXT("Oak parquet"),TEXT("پارکت بلوط")},0,1,TEXT("Floor"),FLinearColor::White},
			{{TEXT("Light parquet"),TEXT("پارکت روشن")},120,1,TEXT("FloorOak"),FLinearColor::White},
			{{TEXT("Grey parquet"),TEXT("پارکت خاکستری")},150,2,TEXT("FloorGrey"),FLinearColor::White},
			{{TEXT("Walnut"),TEXT("چوب گردو")},220,2,TEXT("DarkWood"),FLinearColor::White},
			{{TEXT("Concrete"),TEXT("بتن صیقلی")},180,2,TEXT("Concrete"),FLinearColor::White},
			{{TEXT("Checkerboard"),TEXT("شطرنجی")},260,3,TEXT("TileChecker"),FLinearColor::White},
			{{TEXT("Moroccan tiles"),TEXT("کاشی مراکشی")},340,4,TEXT("TileMoroccan"),FLinearColor::White}},
		{{{TEXT("Brick and dark paint"),TEXT("آجر و رنگ تیره")},0,1,TEXT(""),FLinearColor::White},
			{{TEXT("All brick"),TEXT("تمام آجر")},140,1,TEXT("Brick"),FLinearColor::White},
			{{TEXT("White paint"),TEXT("رنگ سفید")},90,1,TEXT("WallWhite"),FLinearColor::White},
			{{TEXT("Wine paint"),TEXT("رنگ زرشکی")},90,1,TEXT("WallWine"),FLinearColor::White},
			{{TEXT("Violet paint"),TEXT("رنگ بنفش")},90,2,TEXT("WallViolet"),FLinearColor::White},
			{{TEXT("Sand paint"),TEXT("رنگ شنی")},90,2,TEXT("WallSand"),FLinearColor::White},
			{{TEXT("Skull wallpaper"),TEXT("کاغذ دیواری اسکلت")},240,2,TEXT("PaperSkulls"),FLinearColor::White},
			{{TEXT("Rose wallpaper"),TEXT("کاغذ دیواری رز")},260,3,TEXT("PaperRoses"),FLinearColor::White},
			{{TEXT("Striped wallpaper"),TEXT("کاغذ دیواری راه‌راه")},260,3,TEXT("PaperStripes"),FLinearColor::White},
			{{TEXT("Mandala wallpaper"),TEXT("کاغذ دیواری ماندالا")},300,4,TEXT("PaperMandala"),FLinearColor::White}},
		{{{TEXT("Red"),TEXT("قرمز")},0,1,TEXT(""),FLinearColor(.55f,.02f,.025f)},
			{{TEXT("Black"),TEXT("مشکی")},60,1,TEXT(""),FLinearColor(.015f,.015f,.018f)},
			{{TEXT("White"),TEXT("سفید")},60,1,TEXT(""),FLinearColor(.75f,.74f,.70f)},
			{{TEXT("Teal"),TEXT("سبزآبی")},60,1,TEXT(""),FLinearColor(.01f,.24f,.25f)},
			{{TEXT("Purple"),TEXT("بنفش")},60,2,TEXT(""),FLinearColor(.16f,.03f,.36f)},
			{{TEXT("Yellow"),TEXT("زرد")},60,2,TEXT(""),FLinearColor(.80f,.45f,.03f)},
			{{TEXT("Pink"),TEXT("صورتی")},60,2,TEXT(""),FLinearColor(.75f,.08f,.28f)}},
		{{{TEXT("Red"),TEXT("قرمز")},0,1,TEXT(""),FLinearColor(.55f,.02f,.025f)},
			{{TEXT("Black"),TEXT("مشکی")},110,1,TEXT(""),FLinearColor(.015f,.015f,.018f)},
			{{TEXT("White"),TEXT("سفید")},110,1,TEXT(""),FLinearColor(.75f,.74f,.70f)},
			{{TEXT("Teal"),TEXT("سبزآبی")},110,1,TEXT(""),FLinearColor(.01f,.24f,.25f)},
			{{TEXT("Purple"),TEXT("بنفش")},110,2,TEXT(""),FLinearColor(.16f,.03f,.36f)},
			{{TEXT("Yellow"),TEXT("زرد")},110,2,TEXT(""),FLinearColor(.80f,.45f,.03f)},
			{{TEXT("Pink"),TEXT("صورتی")},110,2,TEXT(""),FLinearColor(.75f,.08f,.28f)}},
		{{{TEXT("Warm"),TEXT("گرم")},0,1,TEXT(""),FLinearColor(1.f,.76f,.52f)},
			{{TEXT("Daylight"),TEXT("سفید")},80,1,TEXT(""),FLinearColor(.90f,.95f,1.f)},
			{{TEXT("Amber"),TEXT("کهربایی")},80,1,TEXT(""),FLinearColor(1.f,.52f,.18f)},
			{{TEXT("Pink"),TEXT("صورتی")},140,2,TEXT(""),FLinearColor(1.f,.25f,.50f)},
			{{TEXT("Blue"),TEXT("آبی")},140,2,TEXT(""),FLinearColor(.25f,.50f,1.f)},
			{{TEXT("Violet"),TEXT("بنفش")},140,3,TEXT(""),FLinearColor(.55f,.25f,1.f)},
			{{TEXT("Green"),TEXT("سبز")},140,3,TEXT(""),FLinearColor(.30f,1.f,.45f)}},
		{{{TEXT("White"),TEXT("سفید")},0,1,TEXT(""),FLinearColor(.90f,.88f,.82f)},
			{{TEXT("Pink neon"),TEXT("نئون صورتی")},90,1,TEXT(""),FLinearColor(1.f,.05f,.35f)},
			{{TEXT("Blue neon"),TEXT("نئون آبی")},90,1,TEXT(""),FLinearColor(.05f,.45f,1.f)},
			{{TEXT("Red neon"),TEXT("نئون قرمز")},90,2,TEXT(""),FLinearColor(1.f,.03f,.03f)},
			{{TEXT("Gold"),TEXT("طلایی")},160,2,TEXT(""),FLinearColor(1.f,.55f,.12f)},
			{{TEXT("Green neon"),TEXT("نئون سبز")},90,2,TEXT(""),FLinearColor(.10f,1.f,.25f)},
			{{TEXT("Violet neon"),TEXT("نئون بنفش")},90,3,TEXT(""),FLinearColor(.50f,.10f,1.f)}} };
	return D[FMath::Clamp(Slot, 0, (int32)EDecor::COUNT - 1)];
}
FTx DecorSlot(int32 I) { static const FTx N[] = {{TEXT("Floor"),TEXT("کف")},{TEXT("Walls"),TEXT("دیوار و کاغذ دیواری")},{TEXT("Door"),TEXT("در")},{TEXT("Awning"),TEXT("سایه‌بان")},{TEXT("Lamps"),TEXT("نور چراغ‌ها")},{TEXT("Sign colour"),TEXT("رنگ تابلو")}}; return N[I]; }
FTx EventName(EDayEvent E) { static const FTx N[] = {{TEXT("An ordinary day"),TEXT("یه روز معمولی")},{TEXT("Rainy day"),TEXT("روز بارونی")},{TEXT("Street festival"),TEXT("فستیوال خیابونی")},{TEXT("Health inspection"),TEXT("بازرسی بهداشت")},{TEXT("Influencer visit"),TEXT("اومدن اینفلوئنسر")},{TEXT("Shoplifter around"),TEXT("دزد توی محله")}}; return N[(int32)E]; }
FTx EventText(EDayEvent E) { static const FTx N[] = {{TEXT("Nothing special today."),TEXT("امروز خبر خاصی نیست.")},{TEXT("Fewer people are out, but they wait longer."),TEXT("مشتری کمتره ولی بیشتر صبر می‌کنن.")},{TEXT("The street is full: many more customers."),TEXT("خیابون شلوغه: مشتری خیلی بیشتر میاد.")},{TEXT("An inspector comes today. Keep the shop above 70% clean."),TEXT("امروز بازرس میاد. تمیزی مغازه رو بالای ۷۰٪ نگه دار.")},{TEXT("A famous customer wants a tattoo. Do it above 80%."),TEXT("یه آدم معروف تتو می‌خواد. کیفیت رو بالای ۸۰٪ ببر.")},{TEXT("Someone may run off with your goods. Catch them!"),TEXT("ممکنه یکی جنس برداره و فرار کنه. بگیرش!")}}; return N[(int32)E]; }
FString GoalText(EGoal K, int32 Need) { static const FTx N[] = {{TEXT("Do {0} tattoos"),TEXT("{0} تا تتو بزن")},{TEXT("Do {0} jobs above 85%"),TEXT("{0} تا کار با کیفیت بالای ۸۵٪")},{TEXT("Sell {0} products"),TEXT("{0} تا محصول بفروش")},{TEXT("Serve {0} customers"),TEXT("{0} تا مشتری راه بنداز")},{TEXT("Take in ${0}"),TEXT("{0} دلار درآمد داشته باش")},{TEXT("Mix {0} bottles of ink"),TEXT("{0} شیشه جوهر خاص بساز")},{TEXT("Buy {0} boxes across the road"),TEXT("{0} تا جعبه از فروشگاه‌های محله بخر")},{TEXT("Post {0} online orders"),TEXT("{0} تا سفارش آنلاین پست کن")}}; return T(N[(int32)K]).Replace(TEXT("{0}"), *FString::FromInt(Need)); }
int32 Supplier(int32 I)
{
	const FProductDef& P = Products()[I]; const FString Id = P.Id;
	if (P.Cat == ECategory::Punk) return 3; if (P.Cat == ECategory::Supply || P.Cat == ECategory::Aftercare) return 2; if (P.Cat == ECategory::Jewellery) return 1;
	return Id == TEXT("MCopper") || Id == TEXT("MSilver") || Id == TEXT("MGold") || Id == TEXT("MRose") || Id == TEXT("MDiamond") ? 1 : 0;
}
FTx SupplierName(int32 K) { static const FTx N[] = {{TEXT("Ink & Pigment"),TEXT("فروشگاه جوهر و رنگدانه")},{TEXT("Metal Works"),TEXT("فروشگاه فلزات و زیورآلات")},{TEXT("Medi Supply"),TEXT("لوازم پزشکی")},{TEXT("Punk Wholesale"),TEXT("عمده‌فروشی پانک")}}; return N[FMath::Clamp(K, 0, 3)]; }
bool TownOnly(int32 I) { const FString Id = Products()[I].Id; return Id == TEXT("MGlow") || Id == TEXT("MDiamond"); }
struct FInkDef { const TCHAR* Id; FLinearColor Color; float Pay; };
static const FInkDef* Ink(int32 I)
{
	static const FInkDef D[] = {{TEXT("InkBlack"),{.035f,.035f,.045f},1},{TEXT("InkWhite"),{.85f,.83f,.78f},1.05f},{TEXT("InkRed"),{.55f,.02f,.03f},1.1f},{TEXT("InkBlue"),{.03f,.12f,.55f},1.1f},{TEXT("InkGreen"),{.03f,.30f,.09f},1.1f},{TEXT("InkYellow"),{.85f,.55f,.04f},1.1f},{TEXT("InkPurple"),{.22f,.04f,.45f},1.15f},
		{TEXT("SCopper"),{.62f,.23f,.08f},1.5f},{TEXT("SSilver"),{.62f,.64f,.68f},1.6f},{TEXT("SUV"),{.25f,.95f,.55f},1.8f},{TEXT("SGold"),{.90f,.58f,.13f},2.1f},{TEXT("SPearl"),{.85f,.72f,.88f},1.9f},{TEXT("SRose"),{.80f,.36f,.30f},2.2f},{TEXT("SGlow"),{.45f,1.f,.35f},2.5f},{TEXT("SDiamond"),{.75f,.92f,1.f},3.f}};
	if (Products().IsValidIndex(I)) for (const FInkDef& X : D) if (!FCString::Strcmp(X.Id, Products()[I].Id)) return &X;
	return D;
}
FLinearColor InkColor(int32 I) { return Ink(I)->Color; }
float InkPay(int32 I) { return Ink(I)->Pay; }
int32 ProductIndex(const FString& Id) { return Products().IndexOfByPredicate([&](const FProductDef& P) { return Id == P.Id; }); }
const FUpgradeDef* Upgrade(FName Id) { return Upgrades().FindByPredicate([&](const FUpgradeDef& U) { return Id == FName(U.Id); }); }
const FSkillDef* Skill(FName Id) { return Skills().FindByPredicate([&](const FSkillDef& U) { return Id == FName(U.Id); }); }
FTx BranchName(EBranch B)
{
	static const FTx N[] = {{TEXT("Tattooing"),TEXT("تتو")},{TEXT("Piercing"),TEXT("پیرسینگ")},{TEXT("Laser removal"),TEXT("تتو ریموور")},{TEXT("Punk store"),TEXT("فروشگاه پانک")},{TEXT("Hospitality"),TEXT("خدمات و بهداشت")}};
	return N[(int32)B];
}
FTx BranchTitle(EBranch B)
{
	static const FTx N[] = {{TEXT("Ink Master Studio"),TEXT("استودیوی استادان تتو")},{TEXT("Body-Mod Parlour"),TEXT("پارلر پیرسینگ")},{TEXT("Laser Removal Clinic"),TEXT("کلینیک تتو ریموور")},{TEXT("Punk Boutique"),TEXT("بوتیک پانک")},{TEXT("Five-Star Studio"),TEXT("استودیوی پنج‌ستاره")}};
	return N[(int32)B];
}
int32 XPForLevel(int32 L) { return 60 + (L - 1) * 40 + (L - 1) * (L - 1) * 2; }		// thirty levels of designs should be within reach
FString Money(int64 V) { return (V < 0 ? TEXT("-$") : TEXT("$")) + FText::AsNumber(FMath::Abs(V), nullptr, FInternationalization::Get().GetInvariantCulture()).ToString(); }

const TArray<FDesign>& Designs()
{
	static TArray<FDesign> D;
	if (D.IsEmpty())
	{
		TArray<FString> Rows; FFileHelper::LoadFileToStringArray(Rows, *(FPaths::ProjectContentDir() / TEXT("Data/tattoos.txt"))); D.Reserve(Rows.Num());
		for (const FString& R : Rows)
		{
			TArray<FString> F; R.ParseIntoArray(F, TEXT("|"), false); if (F.Num() < 5) continue; FDesign& X = D.AddDefaulted_GetRef(); X.Name = F[0]; X.Fa = F[1]; X.Level = FMath::Clamp(FCString::Atoi(*F[2]), 1, DesignLevels); X.Pay = FCString::Atoi(*F[3]);
			TArray<FVector2f>* S = &X.Strokes.AddDefaulted_GetRef(); const TCHAR* C = *F[4];		// x,y x,y;x,y ... in thousandths, y up
			while (*C)
			{
				TCHAR* E; const int32 A = FCString::Strtoi(C, &E, 10); if (E == C || *E != TEXT(',')) break; C = E + 1; const int32 B = FCString::Strtoi(C, &E, 10); if (E == C) break; C = E; const FVector2f P(A / 1000.f, -B / 1000.f);
				if (S->Num()) X.Length += (P - S->Last()).Size(); S->Add(P); if (*C == TEXT(';')) S = &X.Strokes.AddDefaulted_GetRef(); if (*C) ++C;
			}
		}
		if (D.IsEmpty())	// never leave the needle without something to trace
		{
			UE_LOG(LogTemp, Error, TEXT("Content/Data/tattoos.txt is missing or unreadable"));
			FDesign& X = D.AddDefaulted_GetRef(); X.Name = TEXT("Circle"); X.Fa = TEXT("دایره"); TArray<FVector2f>& S = X.Strokes.AddDefaulted_GetRef();
			for (int32 i = 0; i <= 40; ++i) S.Add(FVector2f(FMath::Cos(i * PI / 20), FMath::Sin(i * PI / 20)) * .8f);
		}
	}
	return D;
}
FString DesignName(int32 I) { const auto& D = Designs(); return D.IsValidIndex(I) ? (bPersian ? D[I].Fa : D[I].Name) : FString(); }
int32 Stars(int32 I) { const auto& D = Designs(); const int32 P = D.IsValidIndex(I) ? D[I].Pay : 100; return P < 140 ? 1 : P < 185 ? 2 : P < 235 ? 3 : P < 300 ? 4 : 5; }
int32 NewDesigns(int32 L) { static TArray<int32> N; if (N.IsEmpty()) { N.SetNumZeroed(DesignLevels + 1); for (const FDesign& D : Designs()) ++N[D.Level]; } return N.IsValidIndex(L) ? N[L] : 0; }

FVector QueueSpot(int32 I) { return Pos(2.55f - I * .75f, -1.45f - (I % 2) * .12f); }
FVector SofaSpot(int32 I) { return Pos(-4.15f, -1.4f + (I % 2 ? -.44f : .44f)); }

TArray<FVector> Route(const FVector& From, const FVector& To)
{
	static const FVector N[] = {
		Pos(-11,-5.7f), Pos(11,-5.7f), Pos(2.72f,-5.5f), Pos(2.72f,-3.4f), Pos(0,-2.1f),       // 0-4 street, door, hall
		Pos(-3.4f,-2.4f), Pos(2.55f,-1.5f), Pos(3.8f,-1.4f), Pos(3.85f,.4f), Pos(3.9f,1.6f),   // 5 sofa, 6 desk, 7 case, 8 aisle, 9 shelves
		Pos(-.6f,.2f), Pos(-1.15f,1.0f), Pos(-1.15f,3.3f), Pos(-2.5f,3.5f), Pos(-2.5f,4.7f),   // 10-14 to the piercing room
		Pos(3.1f,3.2f), Pos(2.5f,3.6f), Pos(2.5f,4.7f), Pos(1.55f,.9f) };                       // 15-17 to the laser room, 18 chair 2
	static const int32 E[][2] = {{0,2},{1,2},{2,3},{3,4},{3,6},{3,7},{4,5},{4,6},{6,7},{7,8},{8,9},{9,15},{15,16},{16,17},{4,10},{10,11},{11,12},{12,13},{13,14},{10,18}};
	constexpr int32 Num = UE_ARRAY_COUNT(N);
	auto Nearest = [&](const FVector& P) { int32 B = 0; for (int32 i = 1; i < Num; ++i) if (FVector::DistSquared2D(N[i], P) < FVector::DistSquared2D(N[B], P)) B = i; return B; };
	const int32 S = Nearest(From), G = Nearest(To);
	float D[Num]; int32 Prev[Num]; bool Done[Num];
	for (int32 i = 0; i < Num; ++i) { D[i] = MAX_flt; Prev[i] = -1; Done[i] = false; }
	D[S] = 0;
	for (int32 k = 0; k < Num; ++k)
	{
		int32 U = -1; for (int32 i = 0; i < Num; ++i) if (!Done[i] && (U < 0 || D[i] < D[U])) U = i;
		Done[U] = true;
		for (const auto& Ed : E) for (int32 w = 0; w < 2; ++w) if (Ed[w] == U)
		{
			const int32 V = Ed[1 - w]; const float C = D[U] + FVector::Dist2D(N[U], N[V]);
			if (C < D[V]) { D[V] = C; Prev[V] = U; }
		}
	}
	TArray<FVector> R; for (int32 i = G; i >= 0; i = Prev[i]) R.Insert(N[i], 0);
	// skip a first node that would mean walking backwards
	if (R.Num() > 1 && FVector::Dist2D(From, R[1]) < FVector::Dist2D(R[0], R[1])) R.RemoveAt(0);
	R.Add(To); return R;
}
}

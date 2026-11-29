///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Resources.inc
/// Description  :  Single list of embedded files, included by Nexus.rc and Resources.h.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

/* X-macro list: no include guard, every includer defines PACK_FILE and PACK_FILE_COMPRESSED (name, type, path) before including. */
/* Paths are relative to the project directory. Names are case-insensitive and must be unique. */
/* Type is an EPackFileType category, not a file format. */
/* PACK_FILE embeds the file as it is, PACK_FILE_COMPRESSED embeds it gzip-compressed (tools/compress-resources.ps1) and GetBytes() inflates it on first access. */
/* Compress only what shrinks: PNG and other compressed formats gain nothing and the inflated copy stays in memory. */

PACK_FILE_COMPRESSED(ThirdPartyNotices,         Text,  "..\\THIRDPARTYSOFTWAREREADME.TXT")

/* Seasonal */
PACK_FILE(IconSnowflake,             Image, "Resources\\Images\\MainWindow\\SnowflakeShaded.png")
PACK_FILE(IconLeafVariant1,          Image, "Resources\\Images\\MainWindow\\LeafShaded_Variant1.png")
PACK_FILE(IconLeafVariant2,          Image, "Resources\\Images\\MainWindow\\LeafShaded_Variant2.png")
PACK_FILE(IconLeafVariant3,          Image, "Resources\\Images\\MainWindow\\LeafShaded_Variant3.png")

/* Fonts */
PACK_FILE_COMPRESSED(FontMenomonia,             Font,  "Resources\\Fonts\\Menomonia.ttf")
PACK_FILE_COMPRESSED(FontFiraSans,              Font,  "Resources\\Fonts\\FiraSans.ttf")
PACK_FILE_COMPRESSED(FontInter,                 Font,  "Resources\\Fonts\\Inter.ttf")
PACK_FILE_COMPRESSED(FontAwesome7Solid,         Font,  "Resources\\Fonts\\FontAwesome-7.3.1-Solid.otf")
PACK_FILE_COMPRESSED(FontAwesome7Brands,        Font,  "Resources\\Fonts\\FontAwesome-7.3.1-Brands.otf")

/* QuickAccess */
PACK_FILE(IconNexus,                 Image, "Resources\\Images\\QuickAccess\\Nexus.png")
PACK_FILE(IconNexusHover,            Image, "Resources\\Images\\QuickAccess\\Nexus_Hover.png")
PACK_FILE(IconNexusHalloween,        Image, "Resources\\Images\\QuickAccess\\NexusHalloween.png")
PACK_FILE(IconNexusHalloweenHover,   Image, "Resources\\Images\\QuickAccess\\NexusHalloween_Hover.png")
PACK_FILE(IconNexusXmas,             Image, "Resources\\Images\\QuickAccess\\NexusXmas.png")
PACK_FILE(IconNexusXmasHover,        Image, "Resources\\Images\\QuickAccess\\NexusXmas_Hover.png")

PACK_FILE(IconNotification1,         Image, "Resources\\Images\\QuickAccess\\Notification1.png")
PACK_FILE(IconNotification2,         Image, "Resources\\Images\\QuickAccess\\Notification2.png")
PACK_FILE(IconNotification3,         Image, "Resources\\Images\\QuickAccess\\Notification3.png")
PACK_FILE(IconNotification4,         Image, "Resources\\Images\\QuickAccess\\Notification4.png")
PACK_FILE(IconNotification5,         Image, "Resources\\Images\\QuickAccess\\Notification5.png")
PACK_FILE(IconNotification6,         Image, "Resources\\Images\\QuickAccess\\Notification6.png")
PACK_FILE(IconNotification7,         Image, "Resources\\Images\\QuickAccess\\Notification7.png")
PACK_FILE(IconNotification8,         Image, "Resources\\Images\\QuickAccess\\Notification8.png")
PACK_FILE(IconNotification9,         Image, "Resources\\Images\\QuickAccess\\Notification9.png")
PACK_FILE(IconNotificationX,         Image, "Resources\\Images\\QuickAccess\\NotificationTooMany.png")
PACK_FILE(IconContextMenuAvailable,  Image, "Resources\\Images\\QuickAccess\\ContextMenu.png")

/* MainWindow */
PACK_FILE(IconAddons,                Image, "Resources\\Images\\MainWindow\\Pages\\AddonsShaded.png")
PACK_FILE(IconOptions,               Image, "Resources\\Images\\MainWindow\\Pages\\SettingsShaded.png")
PACK_FILE(IconBinds,                 Image, "Resources\\Images\\MainWindow\\Pages\\BindsShaded.png")
PACK_FILE(IconLog,                   Image, "Resources\\Images\\MainWindow\\Pages\\LogShaded.png")
PACK_FILE(IconDebug,                 Image, "Resources\\Images\\MainWindow\\Pages\\DebugShaded.png")
PACK_FILE(IconDashboard,             Image, "Resources\\Images\\MainWindow\\Pages\\HomeShaded.png")
PACK_FILE(IconAbout,                 Image, "Resources\\Images\\MainWindow\\Pages\\AboutShaded.png")

/* Addon Policy Tiers */
PACK_FILE(IconTierUnknown,           Image, "Resources\\Images\\MainWindow\\Pages\\Addons\\PolicyUnknown.png")
PACK_FILE(IconTier1,                 Image, "Resources\\Images\\MainWindow\\Pages\\Addons\\PolicyTier1.png")
PACK_FILE(IconTier2,                 Image, "Resources\\Images\\MainWindow\\Pages\\Addons\\PolicyTier2.png")
PACK_FILE(IconTier3,                 Image, "Resources\\Images\\MainWindow\\Pages\\Addons\\PolicyTier3.png")

/* Generic */
PACK_FILE(IconRaidcore,              Image, "Resources\\Images\\MainWindow\\RaidcoreTag.png")
PACK_FILE(IconPopout,                Image, "Resources\\Images\\MainWindow\\ExternalShaded.png")
PACK_FILE(IconClose,                 Image, "Resources\\Images\\MainWindow\\CloseShaded.png")
PACK_FILE(IconChevronRt,             Image, "Resources\\Images\\MainWindow\\ChevronRtShaded.png")
PACK_FILE(IconList,                  Image, "Resources\\Images\\MainWindow\\ListShaded.png")
PACK_FILE(IconTiles,                 Image, "Resources\\Images\\MainWindow\\TilesShaded.png")
PACK_FILE(IconCanFavorite,           Image, "Resources\\Images\\MainWindow\\CanFavoriteShaded.png")
PACK_FILE(IconFavorite,              Image, "Resources\\Images\\MainWindow\\FavoriteShaded.png")
PACK_FILE(IconRefresh,               Image, "Resources\\Images\\MainWindow\\RefreshShaded.png")
PACK_FILE(IconFilter,                Image, "Resources\\Images\\MainWindow\\FilterShaded.png")
PACK_FILE(IconUpdate,                Image, "Resources\\Images\\MainWindow\\UpdateShaded.png")
PACK_FILE(IconGitHub,                Image, "Resources\\Images\\MainWindow\\GitHubShaded.png")
PACK_FILE(BannerDiscord,             Image, "Resources\\Images\\Social\\Banners\\Discord.png")

/* Locales (primary) */
PACK_FILE_COMPRESSED(LocaleDisplayStringsEN,    Text,  "Resources\\Locales\\en\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsEN,         Text,  "Resources\\Locales\\en\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsEN,        Text,  "Resources\\Locales\\en\\InputBinds.json")
PACK_FILE_COMPRESSED(LocaleDisplayStringsDE,    Text,  "Resources\\Locales\\de\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsDE,         Text,  "Resources\\Locales\\de\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsDE,        Text,  "Resources\\Locales\\de\\InputBinds.json")
PACK_FILE_COMPRESSED(LocaleDisplayStringsFR,    Text,  "Resources\\Locales\\fr\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsFR,         Text,  "Resources\\Locales\\fr\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsFR,        Text,  "Resources\\Locales\\fr\\InputBinds.json")
PACK_FILE_COMPRESSED(LocaleDisplayStringsES,    Text,  "Resources\\Locales\\es\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsES,         Text,  "Resources\\Locales\\es\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsES,        Text,  "Resources\\Locales\\es\\InputBinds.json")
PACK_FILE_COMPRESSED(LocaleDisplayStringsCN,    Text,  "Resources\\Locales\\cn\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsCN,         Text,  "Resources\\Locales\\cn\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsCN,        Text,  "Resources\\Locales\\cn\\InputBinds.json")
PACK_FILE_COMPRESSED(LocaleDisplayStringsKR,    Text,  "Resources\\Locales\\kr\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsKR,         Text,  "Resources\\Locales\\kr\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsKR,        Text,  "Resources\\Locales\\kr\\InputBinds.json")

/* Locales (secondary) */
PACK_FILE_COMPRESSED(LocaleDisplayStringsBR,    Text,  "Resources\\Locales\\br\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsBR,         Text,  "Resources\\Locales\\br\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsBR,        Text,  "Resources\\Locales\\br\\InputBinds.json")
PACK_FILE_COMPRESSED(LocaleDisplayStringsCZ,    Text,  "Resources\\Locales\\cz\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsCZ,         Text,  "Resources\\Locales\\cz\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsCZ,        Text,  "Resources\\Locales\\cz\\InputBinds.json")
PACK_FILE_COMPRESSED(LocaleDisplayStringsIT,    Text,  "Resources\\Locales\\it\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsIT,         Text,  "Resources\\Locales\\it\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsIT,        Text,  "Resources\\Locales\\it\\InputBinds.json")
PACK_FILE_COMPRESSED(LocaleDisplayStringsPL,    Text,  "Resources\\Locales\\pl\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsPL,         Text,  "Resources\\Locales\\pl\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsPL,        Text,  "Resources\\Locales\\pl\\InputBinds.json")
PACK_FILE_COMPRESSED(LocaleDisplayStringsRU,    Text,  "Resources\\Locales\\ru\\DisplayStrings.json")
PACK_FILE_COMPRESSED(LocaleGameBindsRU,         Text,  "Resources\\Locales\\ru\\GameBinds.json")
PACK_FILE_COMPRESSED(LocaleInputBindsRU,        Text,  "Resources\\Locales\\ru\\InputBinds.json")

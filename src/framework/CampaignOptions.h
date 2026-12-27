#pragma once

namespace jkx {
constexpr const char *setupLanguages[]	 = { "english", "french",	 "german",	  "spanish",  "italian",
											 "polish",	"russian",	 "brazilian", "czech",	  "hungarian",
											 "turkish", "ukrainian", "korean",	  "japanese", "chinese" };
constexpr int		  SetupLanguageCount = sizeof( setupLanguages ) / sizeof( setupLanguages[ 0 ] );

// setup.menu and ingamesetup.menu use the same campaign cvars.
// The session has no world while choosing a campaign, so the caller
// supplies the selected title rather than reading a previous map.
constexpr const char *CampaignOptionName( int row, bool academy, bool censored ) {
	switch ( row ) {
		case 44:
			return "cg_drawCrosshair";
		case 45:
			return "cg_crosshairIdentifyTarget";
		case 46:
			return "d_slowmodeath";
		case 47:
			return academy ? nullptr : "cg_saberAutoThird";
		case 48:
			return "cg_gunAutoFirst";
		case 49:
			return censored ? nullptr : "g_dismemberment";
		case 50:
		case 61:
			return "ui_disableWeaponSway";
		case 53:
			return "g_subtitles";
		case 55:
			return academy ? "cg_footsteps" : nullptr;
		default:
			return nullptr;
	}
}

constexpr int CampaignOptionValue( int row, int current ) {
	switch ( row ) {
		case 46:
		case 53:
		case 55:
			return current;
		case 49:
			return current > 0 ? 3 : 0;
		default:
			return current != 0 ? 1 : 0;
	}
}

constexpr bool CampaignOptionAllowed( int row, int value ) {
	switch ( row ) {
		case 46:
			return value >= 0 && value <= 6;
		case 49:
			return value == 0 || value == 3;
		case 53:
			// Both menus omit All Voiceovers (1). Preserve it until the player cycles this row.
			return value == 0 || value == 2;
		case 55:
			return value >= 0 && value <= 3;
		default:
			return value == 0 || value == 1;
	}
}
}

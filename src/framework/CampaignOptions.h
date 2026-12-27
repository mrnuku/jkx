#pragma once

namespace jkx {
// UI_DrawGLInfo places the SP extensions below a separate format
// line. Both PC arena builds instead wrap pairs of names per line.
constexpr int DriverRows( bool multiplayer, int height ) {
	if ( multiplayer ) {
		return height < 45 ? 0 : 1 + ( height - 45 ) / 11;
	}
	return height < 60 ? 0 : 1 + ( height - 60 ) / 16;
}

// OpenJK bounds the extension list to visible rows. Consume an entire
// token even when only its first characters fit in the text cell.
inline bool NextDriverExtension( const char *&at, char *out, int capacity ) {
	if ( capacity < 1 ) {
		return false;
	}
	int length = 0;
	while ( at && *at == ' ' ) {
		++at;
	}
	while ( at && *at && *at != ' ' ) {
		if ( length + 1 < capacity ) {
			out[ length++ ] = *at;
		}
		++at;
	}
	out[ length ] = '\0';
	return length != 0;
}

// The four PC menus name the banks independently of the subtitle language.
constexpr const char *voiceLanguages[]	 = { "english", "francais", "deutsch", "espanol" };
constexpr int		  VoiceLanguageCount = sizeof( voiceLanguages ) / sizeof( voiceLanguages[ 0 ] );

constexpr const char *VoiceBank( int language ) {
	return language == 1 ? "chr_f" : language == 2 ? "chr_d" : language == 3 ? "chr_e" : "chars";
}

// Sample names are canonical lowercase paths at this boundary. Do not treat
// arbitrary directories containing "chars" or stock /vo/ samples as dialogue.
constexpr bool CharacterVoice( const char *path ) {
	const char *pattern = "sound/jk?/chars/";
	for ( int i = 0; pattern[ i ]; ++i ) {
		if ( pattern[ i ] == '?' ? path[ i ] != '2' && path[ i ] != '3' && path[ i ] != 'x'
								 : path[ i ] != pattern[ i ] ) {
			return false;
		}
	}
	return true;
}


constexpr const char *setupLanguages[]	 = { "english", "french",	 "german",	  "spanish",  "italian",
											 "polish",	"russian",	 "brazilian", "czech",	  "hungarian",
											 "turkish", "ukrainian", "korean",	  "japanese", "chinese" };
constexpr int		  SetupLanguageCount = sizeof( setupLanguages ) / sizeof( setupLanguages[ 0 ] );

// setup.menu and ingamesetup.menu use the same campaign cvars.
// The session has no world while choosing a campaign, so the caller
// supplies the selected title rather than reading a previous map.
constexpr const char *CampaignOptionName( int row, bool academy, bool censored ) {
	switch ( row ) {
		case 37:
			return "g_classicDynamicLights";
		case 38:
			return "cg_shadows";
		case 39:
			return "g_decals";
		case 40:
			return academy ? nullptr : "image_anisotropy";
		case 41:
			return academy ? nullptr : "r_swapInterval";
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
		case 40:
			return current > 1 ? 1 : 0;
		case 38:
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
		case 38:
			return value >= 0 && value <= 2;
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

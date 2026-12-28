// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PC menus index r_mode differently from native Q4. Never interpret
// the desktop or a custom widescreen size as an entry in the PC list.
struct videoSize_t {
	int mode;
	int width;
	int height;
};

constexpr videoSize_t setupModes[] = { { 3, 640, 480 },	  { 4, 800, 600 },	  { 5, 960, 720 },
									   { 6, 1024, 768 },  { 7, 1152, 864 },	  { 8, 1280, 1024 },
									   { 9, 1600, 1200 }, { 10, 2048, 1536 }, { 12, 2400, 600 } };

constexpr int SetupMode( int width, int height ) {
	for ( const videoSize_t &size : setupModes ) {
		if ( size.width == width && size.height == height ) {
			return size.mode;
		}
	}
	return -1;
}

struct videoDraft_t {
	int preset;
	int mode;
	int fullscreen;
	int picmip;
	int filter;
	int width;
	int height;

	constexpr bool Changed( const videoDraft_t &before ) const {
		return mode != before.mode || fullscreen != before.fullscreen || picmip != before.picmip ||
			   filter != before.filter;
	}

	// UI_Update sets full screen and 800x600 for High, 640x480 for
	// Normal and both Fast profiles. Custom leaves the individual rows.
	constexpr void Preset( int value ) {
		preset = value;
		if ( value >= 0 && value < 4 ) {
			fullscreen = 1;
			mode	   = value == 0 ? 4 : 3;
			picmip	   = value;
			filter	   = value >= 2 ? 1 : 0;
		}
	}

	// Raven's UI_UpdateVideoSetup commits the edited copy on confirmation.
	// R_GetInitialWindowSize reads a different size pair for each window
	// state. Carry the selected size across a toggle, including widescreen
	// sizes outside the original menu, and leave the inactive pair alone.
	template<class CVars> constexpr bool Apply( const videoDraft_t &before, CVars *vars ) const {
		if ( !Changed( before ) ) {
			return false;
		}
		if ( mode != before.mode || fullscreen != before.fullscreen ) {
			int targetWidth	 = before.width;
			int targetHeight = before.height;
			for ( const videoSize_t &size : setupModes ) {
				if ( size.mode == mode ) {
					targetWidth	 = size.width;
					targetHeight = size.height;
					break;
				}
			}
			if ( fullscreen ) {
				vars->SetCVarInteger( "r_mode", -1 );
				vars->SetCVarInteger( "r_customWidth", targetWidth );
				vars->SetCVarInteger( "r_customHeight", targetHeight );
			} else {
				vars->SetCVarInteger( "r_windowWidth", targetWidth );
				vars->SetCVarInteger( "r_windowHeight", targetHeight );
			}
		}
		if ( fullscreen != before.fullscreen ) {
			vars->SetCVarBool( "r_fullscreen", fullscreen != 0 );
		}
		if ( picmip != before.picmip ) {
			vars->SetCVarInteger( "image_picmip", picmip );
		}
		if ( filter != before.filter ) {
			vars->SetCVarString( "image_filter", filter ? "GL_LINEAR_MIPMAP_NEAREST" : "GL_LINEAR_MIPMAP_LINEAR" );
		}
		return true;
	}
};

constexpr int NextVideoMode( int mode, bool academy, int step ) {
	// Academy drops 960x720 and adds surround. Both lists have eight rows.
	int order[ 8 ] = { };
	int count	   = 0;
	int current	   = -1;
	for ( const videoSize_t &size : setupModes ) {
		if ( size.mode == ( academy ? 5 : 12 ) ) {
			continue;
		}
		if ( size.mode == mode ) {
			current = count;
		}
		order[ count++ ] = size.mode;
	}
	return order[ current < 0 ? 0 : ( current + step + count ) % count ];
}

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
		case 43:
			return academy ? "r_flares" : nullptr;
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

// The front end has no active map. Use the same options as the arena
// pause menu without deriving multiplayer from the previous session.
constexpr const char *ArenaOptionName( int row, bool academy ) {
	switch ( row ) {
		case 45:
			return "cg_drawCrosshairNames";
		case 56:
			return "cg_forceModel";
		case 57:
			return "cg_deferPlayers";
		case 58:
			return "cg_teamChatsOnly";
		case 59:
			// Only style 1 requests Raven's item icons. Other Q4 styles
			// retain their appearance until the player changes this row.
			return "g_simpleItems";
		case 60:
			return "cg_drawTeamOverlay";
		case 44:
		case 50:
		case 55:
		case 61:
			return CampaignOptionName( row, academy, false );
		default:
			return nullptr;
	}
}

constexpr int ArenaOptionValue( int row, int current ) {
	return row == 59 ? int( current == 1 ) : row == 55 ? current : int( current != 0 );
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

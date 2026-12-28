// Copyright (C) 2026 JKX
#include "../mp/MapMedia.h"

namespace jkx {
// These graphics have no owning map entity. Touch the native declarations
// before the first hit, water contact or weapon switch, including on restore.
static void RegisterSceneMedia( gameVariant_t variant ) {
	if ( variant == gameVariant_t::NONE ) {
		return;
	}
	const bool		  academy		= variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP;
	const bool		  arena			= variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
	const char		 *title			= academy ? "jk3" : "jk2";
	const char *const commonMedia[] = { "actor/markShadow",
										"actor/wake",
										"body/electric",
										"body/electric2",
										"body/shield",
										"classic/borgeyeflare",
										"classic/dmgshader_shields",
										"classic/dmgshader_shieldsandhealth",
										"classic/backtile",
										"classic/force_swirl",
										"classic/wedge",
										"classic/lock",
										"hud/ergoec",
										"hud/ocr_a",
										"hud/charsgrid_med" };
	for ( const char *name : commonMedia ) {
		declManager->FindMaterial( va( "%s/%s", title, name ), false );
	}
	const char *const saber[] = { "blade_gradient", "blade_halo", "blade_streak", "clash_flash" };
	for ( const char *name : saber ) {
		declManager->FindMaterial( va( "jkx/saber/%s", name ), false );
	}
	const idDict *force = gameLocal.FindEntityDefDict( "force_assets", false );
	if ( force ) {
		// A menu may have parsed this declaration with media caching disabled.
		gameLocal.CacheDictionaryMedia( force );
	}
	// CG_RegisterGraphics warms every selectable reticle, not just the
	// current crosshair. The HUD may have been parsed before BeginLevelLoad.
	const idDict *reticles = gameLocal.FindEntityDefDict( "jk2_crosshairs", false );
	if ( reticles ) {
		const idKeyValue *entry = NULL;
		while ( ( entry = reticles->MatchPrefix( "crosshair_", entry ) ) != NULL ) {
			declManager->FindMaterial( entry->GetValue( ), false );
		}
	}
	const idDict *media = gameLocal.FindEntityDefDict( academy ? "academy_hud_media" : "classic_hud_media", false );
	if ( media ) {
		gameLocal.CacheDictionaryMedia( media );
	}
	if ( academy ) {
		declManager->FindMaterial( "jk3/body/protect", false );
		const idDict *layout = gameLocal.FindEntityDefDict( "academy_classic", false );
		if ( layout ) {
			const idKeyValue *entry = NULL;
			while ( ( entry = layout->MatchPrefix( "pic_", entry ) ) != NULL ) {
				if ( !entry->GetValue( ).IsEmpty( ) && ( arena || entry->GetKey( ).Icmp( "pic_mp_timer_frame" ) ) ) {
					declManager->FindMaterial( entry->GetValue( ), false );
				}
			}
		}
	} else if ( !arena ) {
		declManager->FindMaterial( "jk2/body/irid_shield", false );
		declManager->FindMaterial( "jk2/body/whiteFlareMult", false );
	}
}

static void RegisterArenaMedia( gameVariant_t variant ) {
	const bool	academy = variant == gameVariant_t::JK3MP;
	const char *title	= academy ? "jk3" : "jk2";
	const bool	team	= gameLocal.IsTeamGame( );
	const bool	flags	= gameLocal.IsFlagGameType( );
	for ( int i = 1; i <= 52; ++i ) {
		if ( RegisterAnnouncementMP( variant, i, team, flags ) ) {
			declManager->FindSound( va( "sound/%s/interface/40mom%03d", title, i ), false );
		}
	}
	declManager->FindSound( va( "sound/%s/interface/talk", title ), false );
	const char *const icons[] = { "net", "lag", "chat_icon", "team_red", "team_blue", "menu_buttonback" };
	for ( const char *icon : icons ) {
		declManager->FindMaterial( va( "%s/classic/%s", title, icon ), false );
	}
	// UI_InitForceShaders uses the filled star for both zero-cost states.
	for ( int cost = 0; cost <= 8; ++cost ) {
		declManager->FindMaterial( va( "%s/classic/forcestar%d", title, cost ), false );
		if ( cost ) {
			declManager->FindMaterial( va( "%s/classic/forcecircle%d", title, cost ), false );
		}
	}
	if ( academy ) {
		declManager->FindMaterial( "jk3/classic/vchat_icon", false );
	}
}

// The scoring team and listener can change without loading a new map.
// Cache the two audiences of this map only, including bonus objectives.
static void RegisterObjectiveMedia( const idDict &map, bool siege ) {
	for ( int side = 1; side <= 2; ++side ) {
		for ( int recipient = 1; recipient <= 2; ++recipient ) {
			for ( int goal = 0; goal <= 16; ++goal ) {
				const char *key = goal ? va( "siege%d_obj%d_sound%d", side, goal, recipient )
									   : va( "siege%d_roundover_sound_%s", side, recipient == 1 ? "wewon" : "welost" );
				const char *sound = map.GetString( key );
				if ( *sound ) {
					declManager->FindSound( sound, false );
				}
			}
		}
	}
	if ( !siege ) {
		return;
	}
	idStr stem = gameLocal.serverInfo.GetString( "si_map" );
	stem.StripPath( );
	stem.StripFileExtension( );
	const idDict *page = gameLocal.FindEntityDefDict( "jk3/hud/" + stem, false );
	if ( page ) {
		for ( int i = 0; i < page->GetNumKeyVals( ); ++i ) {
			const idStr &name = page->GetKeyVal( i )->GetValue( );
			if ( !name.Icmpn( "jk3/hud/siege/", 14 ) ) {
				declManager->FindMaterial( name, false );
			}
		}
	}
}
}

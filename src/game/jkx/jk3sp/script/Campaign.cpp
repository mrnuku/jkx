#include "../../../Game_local.h"
#include "../../../../framework/GameDirPolicy.h"
#include "../../hud/ClassicHud.h"
#include "../../weapon/WeaponIdentity.h"
#include "Campaign.h"

namespace {
enum page_t {
	CLOSED,
	MISSIONS,
	FORCE,
	WEAPONS,
	CONFIRM
};

struct option_t {
	const char *key;
	const char *label;
};

const option_t missions[] = {
	{ "t1_sour", "T1_SOUR_TITLE" },		{ "t1_surprise", "T1_SURPRISE_TITLE" }, { "t1_fatal", "T1_FATAL_TITLE" },
	{ "t1_danger", "T1_DANGER_TITLE" }, { "t1_rail", "T1_RAIL_TITLE" },			{ "t2_rancor", "T2_RANCOR_TITLE" },
	{ "t2_trip", "T2_TRIP_TITLE" },		{ "t2_wedge", "T2_WEDGE_TITLE" },		{ "t2_rogue", "T2_ROGUE_TITLE" },
	{ "t2_dpred", "T2_DPRED_TITLE" },	{ "t3_rift", "T3_RIFT_TITLE" },			{ "t3_stamp", "T3_STAMPEDE_TITLE" },
	{ "t3_hevil", "T3_HEVIL_TITLE" },	{ "t3_byss", "T3_BYSS_TITLE" },			{ "t3_bounty", "T3_BOUNTY_TITLE" } };
const option_t powers[] = {
	{ "force_heal_level", "FORCE_HEAL" },			{ "force_mindtrick_level", "FORCE_MINDTRICK" },
	{ "force_protect_level", "FORCE_PROTECT" },		{ "force_absorb_level", "FORCE_ABSORB" },
	{ "force_drain_level", "FORCE_DRAIN" },			{ "force_grip_level", "FORCE_GRIP" },
	{ "force_lightning_level", "FORCE_LIGHTNING" }, { "force_rage_level", "DARK_RAGE" } };
const char *const mandatory[] = { "hoth2", "vjun1", "taspir1" };
const char *const academy[]	  = { "academy2", "academy4", "academy6" };
const char *const ammoKeys[]  = { "ammo_blaster",	"ammo_powercell",	"ammo_powercell",	"ammo_metal_bolts",
								  "ammo_powercell", "ammo_metal_bolts", "ammo_metal_bolts", "ammo_rocketlauncher",
								  "ammo_thermal",	"ammo_tripmine",	"ammo_detpack" };
const int		  amounts[]	  = { 300, 300, 300, 400, 300, 400, 400, 10, 10, 5, 5 };

void ClearSelection( idDict &state ) {
	while ( const idKeyValue *entry = state.MatchPrefix( "selection_" ) ) {
		const idStr key = entry->GetKey( );
		state.Delete( key );
	}
}

bool Completed( const idDict &state, const char *map ) {
	const idStr list = idStr( " " ) + state.GetString( "tiers_complete" ) + " ";
	return list.Find( va( " %s ", map ), false ) >= 0;
}

void SetPage( idDict &state, int page ) {
	state.SetInt( "selection_page", page );
	state.SetInt( "selection_cursor", 0 );
	state.SetBool( "selection_failed", false );
	gameLocal.Printf( "JKX campaign page=%d tier=%d story=%d\n", page, state.GetInt( "selection_tier" ),
					  state.GetInt( "selection_story" ) );
}

bool CanAllocate( const idDict &state ) {
	for ( const option_t &power : powers ) {
		if ( state.GetInt( power.key ) < 3 ) {
			return true;
		}
	}
	return false;
}

int Rows( const idDict &state ) {
	switch ( state.GetInt( "selection_page" ) ) {
		case MISSIONS:
			return state.GetInt( "selection_story" ) % 6 == 5 || state.GetInt( "selection_story" ) % 6 == 0 ? 6 : 5;
		case FORCE:
			return 9;
		case WEAPONS:
			return 13;
		default:
			return 2;
	}
}

void Confirm( idPlayer &player ) {
	idDict	   &state = player.spawnArgs;
	const idStr map	  = state.GetString( "selection_map" );
	const idStr path  = idStr( "maps/jk3/" ) + map;
	if ( !player.CanChangeCampaignMap( ) || !idGameDirPolicy::IsPortableSegment( map ) ||
		 fileSystem->ReadFile( path + ".map", NULL ) <= 0 || fileSystem->ReadFile( path + ".proc", NULL ) <= 0 ) {
		state.SetBool( "selection_failed", true );
		gameLocal.Warning( "JKX campaign destination unavailable: %s", map.c_str( ) );
		return;
	}
	if ( !state.GetBool( "selection_return" ) ) {
		const int	 power	 = state.GetInt( "selection_power", "-1" );
		const int	 weapons = state.GetInt( "selection_weapons" );
		unsigned int bits	 = 0;
		for ( int i = 0; i < 13; ++i ) {
			if ( i >= 2 && !( weapons & ( 1 << ( i - 2 ) ) ) ) {
				continue;
			}
			const char *name = academyWeapons[ i ].weapon;
			int			slot = 0;
			for ( ; slot < MAX_WEAPONS; ++slot ) {
				const char *candidate = jkx::GiveWeaponName( int( jkx::CampaignWeapon( slot, true ) ) );
				if ( candidate && !idStr::Icmp( name, candidate ) ) {
					break;
				}
			}
			if ( slot == MAX_WEAPONS || !gameLocal.FindEntityDef( name, false ) ) {
				gameLocal.Warning( "JKX campaign weapon unavailable: %s", name );
				state.SetBool( "selection_failed", true );
				return;
			}
			bits |= 1u << slot;
		}
		if ( power >= 0 && power < 8 && state.GetInt( powers[ power ].key ) < 3 ) {
			state.SetInt( powers[ power ].key, state.GetInt( powers[ power ].key ) + 1 );
		}
		state.SetInt( "selection_bits", bits );
	}
	state.SetInt( "tier_storyinfo", state.GetInt( "selection_story" ) );
	state.Set( "tiers_complete", state.GetString( "selection_complete" ) );
	state.Set( "storyhead", state.GetString( "selection_head" ) );
	state.SetInt( "weapon_menu", state.GetInt( "selection_mandatory" ) );
	state.SetBool( "selection_committed", true );
	gameLocal.sessionCommand = idStr( "map jk3/" ) + map;
}
}

void jkxCampaign::Store( const idDict &state, idDict &persistent ) {
	static const char *const keys[] = { "tier_storyinfo", "tiers_complete", "storyhead", "weapon_menu", "saber_menu" };
	for ( const char *key : keys ) {
		if ( state.FindKey( key ) ) {
			persistent.Set( key, state.GetString( key ) );
		}
	}
	const bool selected = state.GetBool( "selection_committed" ) && state.FindKey( "selection_bits" );
	if ( !selected && !state.GetBool( "tier_loadout" ) ) {
		return;
	}
	persistent.SetBool( "tier_loadout", true );
	// RestoreInventory grants the default "weapon" in addition to weapon_bits.
	persistent.Set( "weapon", "" );
	if ( selected ) {
		persistent.SetInt( "weapon_bits", state.GetInt( "selection_bits" ) );
	}
	// An uncollected gun may have no binding in the departing map.
	for ( int i = 0; i < MAX_WEAPONS; ++i ) {
		if ( !( persistent.GetInt( "weapon_bits" ) & ( 1u << i ) ) ) {
			continue;
		}
		const jkx::weapon_t weapon = jkx::CampaignWeapon( i, true );
		const char		   *name   = jkx::GiveWeaponName( int( weapon ) );
		if ( name ) {
			persistent.Set( va( "def_weapon%d", i ), name );
			persistent.SetBool( va( "weapon%d_cycle", i ), true );
			if ( selected && weapon == jkx::weapon_t::WP_SABER ) {
				persistent.SetInt( "current_weapon", i );
			}
		}
	}
	if ( !selected ) {
		return;
	}
	persistent.SetInt( "previous_weapon", -1 );
	for ( const char *key : ammoKeys ) {
		persistent.SetInt( key, 0 );
	}
	const int weapons = state.GetInt( "selection_weapons" );
	for ( int i = 0; i < 11; ++i ) {
		if ( weapons & ( 1 << i ) ) {
			persistent.SetInt( ammoKeys[ i ], amounts[ i ] );
		}
	}
}

void jkxCampaign::RecordExit( idDict &state, const idDict &exit ) {
	idStr map = gameLocal.GetMapName( );
	map.StripPath( );
	map.StripFileExtension( );
	bool completed = false;
	for ( const option_t &mission : missions ) {
		if ( !map.Icmp( mission.key ) ) {
			completed = Completed( state, map );
			if ( !completed ) {
				state.Set( "tiers_complete", idStr( state.GetString( "tiers_complete" ) ) + map + " " );
			}
			break;
		}
	}
	const idStr story = exit.GetString( "tier_storyinfo" );
	if ( story == "++" ) {
		if ( !completed ) {
			state.SetInt( "tier_storyinfo", state.GetInt( "tier_storyinfo" ) + 1 );
		}
	} else if ( !story.IsEmpty( ) ) {
		state.SetInt( "tier_storyinfo", exit.GetInt( "tier_storyinfo" ) );
	}
	state.Set( "storyhead", exit.GetString( "storyhead", map ) );
	state.SetInt( "weapon_menu", exit.GetInt( "weapon_menu" ) );
	state.SetInt( "saber_menu", exit.GetInt( "saber_menu" ) );
}

bool jkxCampaign::Open( idPlayer &player, const idDict &exit ) {
	idDict &state = player.spawnArgs;
	if ( state.GetInt( "selection_page" ) ) {
		return true;
	}
	const idStr menu   = exit.GetString( "nextMap" );
	const bool	direct = !menu.Icmp( "+ingameWpnSelect" );
	if ( !direct && menu.Icmp( "+ingameGotoTier" ) && menu.Icmp( "+ingameMissionSelect" ) &&
		 menu.Icmp( "+ingameMissionSelect1" ) && menu.Icmp( "+ingameMissionSelect2" ) &&
		 menu.Icmp( "+ingameMissionSelect3" ) ) {
		return false;
	}
	idDict pending;
	pending.Copy( state );
	RecordExit( pending, exit );
	const int story		 = pending.GetInt( "tier_storyinfo" );
	const int weaponMenu = pending.GetInt( "weapon_menu" );
	if ( direct ? weaponMenu < 1 || weaponMenu > 3 : story < 1 || story > 18 ) {
		return false;
	}
	ClearSelection( state );
	state.SetInt( "selection_story", story );
	state.SetInt( "selection_tier", direct ? weaponMenu - 1 : ( story - 1 ) / 6 );
	state.Set( "selection_complete", pending.GetString( "tiers_complete" ) );
	state.Set( "selection_head", pending.GetString( "storyhead" ) );
	state.SetInt( "selection_mandatory", direct ? weaponMenu : 0 );
	if ( direct ) {
		state.Set( "selection_map", mandatory[ weaponMenu - 1 ] );
	}
	state.SetBool( "selection_pressed", true );
	SetPage( state, direct ? WEAPONS : MISSIONS );
	return true;
}

bool jkxCampaign::HandleInput( idPlayer &player, const usercmd_t &cmd ) {
	idDict	 &state = player.spawnArgs;
	const int page	= state.GetInt( "selection_page" );
	if ( !page || gameLocal.CampaignTitle( ) != jkx::GAME_JK3 ) {
		return false;
	}
	if ( player.health <= 0 ) {
		ClearSelection( state );
		return false;
	}
	const int  move	   = cmd.forwardmove < -32 || cmd.rightmove > 32   ? 1
						 : cmd.forwardmove > 32 || cmd.rightmove < -32 ? -1
																	   : 0;
	const bool accept  = ( cmd.buttons & ( BUTTON_ATTACK | BUTTON_USE ) ) != 0;
	const bool back	   = ( cmd.buttons & BUTTON_ZOOM ) != 0;
	const bool pressed = state.GetBool( "selection_pressed" );
	state.SetBool( "selection_pressed", move || accept || back );
	if ( pressed || state.GetBool( "selection_committed" ) ) {
		return true;
	}
	const int cursor = state.GetInt( "selection_cursor" );
	const int count	 = Rows( state );
	if ( move || accept || back ) {
		gameLocal.DPrintf( "JKX campaign input page=%d cursor=%d move=%d accept=%d back=%d weapons=%d\n", page, cursor,
						   move, accept, back, state.GetInt( "selection_weapons" ) );
	}
	if ( move ) {
		state.SetInt( "selection_cursor", ( cursor + move + count ) % count );
		return true;
	}
	if ( back || ( accept && page != MISSIONS && cursor == count - 1 ) ) {
		if ( page == MISSIONS || ( page == WEAPONS && state.GetInt( "selection_mandatory" ) ) ) {
			ClearSelection( state );
		} else if ( page == CONFIRM && state.GetBool( "selection_return" ) ) {
			SetPage( state, MISSIONS );
		} else {
			SetPage( state, page == WEAPONS && !CanAllocate( state ) ? MISSIONS : page - 1 );
		}
		return true;
	}
	if ( !accept ) {
		return true;
	}
	if ( page == MISSIONS ) {
		const int	tier = state.GetInt( "selection_tier" );
		const char *map	 = cursor == 5 ? academy[ tier ] : missions[ tier * 5 + cursor ].key;
		idDict		pending;
		pending.Set( "tiers_complete", state.GetString( "selection_complete" ) );
		if ( Completed( pending, map ) ) {
			return true;
		}
		state.Set( "selection_map", map );
		state.SetBool( "selection_return", cursor == 5 );
		SetPage( state, cursor == 5 ? CONFIRM : CanAllocate( state ) ? FORCE : WEAPONS );
	} else if ( page == FORCE ) {
		if ( state.GetInt( powers[ cursor ].key ) < 3 ) {
			state.SetInt( "selection_power", cursor );
			SetPage( state, WEAPONS );
		}
	} else if ( page == WEAPONS ) {
		int bits = state.GetInt( "selection_weapons" );
		int guns = 0;
		for ( int i = 0; i < 8; ++i ) {
			guns += ( bits >> i ) & 1;
		}
		if ( cursor == 11 ) {
			if ( guns == 2 && ( bits & 0x700 ) ) {
				SetPage( state, CONFIRM );
			}
		} else if ( cursor >= 8 ) {
			state.SetInt( "selection_weapons", ( bits & 255 ) | ( 1 << cursor ) );
		} else if ( guns < 2 || ( bits & ( 1 << cursor ) ) ) {
			state.SetInt( "selection_weapons", bits ^ ( 1 << cursor ) );
		}
	} else if ( page == CONFIRM ) {
		Confirm( player );
	}
	return true;
}

static void DrawBriefing( const idDict &strings, const char *map, const idMaterial *font, int y ) {
	const char *key = strings.GetString( va( "briefing_%s", map ) );
	if ( !key[ 0 ] ) {
		return;
	}
	const idStr text	= common->GetLocalizedString( key );
	const int	columns = 480 / SMALLCHAR_WIDTH;
	int			first	= 0;
	while ( first < text.Length( ) && y + SMALLCHAR_HEIGHT <= 448 ) {
		int end = Min( text.Length( ), first + columns );
		if ( end < text.Length( ) ) {
			while ( end > first && text[ end ] != ' ' ) {
				--end;
			}
			if ( end == first ) {
				end = first + columns;
			}
		}
		const idStr line = text.Mid( first, end - first );
		renderSystem->DrawSmallStringExt( 80, y, line, colorWhite, true, font );
		y += SMALLCHAR_HEIGHT;
		first = end;
		while ( first < text.Length( ) && text[ first ] == ' ' ) {
			++first;
		}
	}
}

void jkxCampaign::Draw( const idPlayer &player ) {
	const idDict &state = player.spawnArgs;
	const int	  page	= state.GetInt( "selection_page" );
	if ( !page || gameLocal.CampaignTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	const idDict *strings = gameLocal.FindEntityDefDict( "jk3_presentation", false );
	const idDict *hud	  = gameLocal.FindEntityDefDict( "academy_classic", false );
	if ( !strings || !hud ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( true );
	const idMaterial *font = declManager->FindMaterial( "fonts/english/bigchars" );
	renderSystem->SetColor( idVec4( 0.02f, 0.04f, 0.1f, 0.96f ) );
	renderSystem->DrawStretchPic( 58, 24, 524, 432, 0, 0, 1, 1, declManager->FindMaterial( "_white" ) );
	static const char *const headers[] = { "", "menu_MISSIONS", "menu_FORCE_POWERS", "menu_WEAPONS",
										   "menu_BEGIN_MISSION" };
	renderSystem->DrawBigStringExt( 80, 48, common->GetLocalizedString( strings->GetString( headers[ page ] ) ),
									colorWhite, true, font );
	const int rows = Rows( state );
	for ( int i = 0; i < rows; ++i ) {
		idStr label;
		bool  chosen = false;
		if ( page == MISSIONS && i < 5 ) {
			const option_t &mission = missions[ state.GetInt( "selection_tier" ) * 5 + i ];
			label					= strings->GetString( va( "menu_%s", mission.label ) );
			chosen					= idStr( state.GetString( "selection_complete" ) ).Find( mission.key ) >= 0;
		} else if ( page == MISSIONS ) {
			label = strings->GetString( "menu_RETURN_TO_ACADEMY" );
		} else if ( i == rows - 1 ) {
			label = strings->GetString( "menu_BACK_CAPS" );
		} else if ( page == FORCE ) {
			label = common->GetLocalizedString( strings->GetString( va( "menu_%s", powers[ i ].label ) ) );
			label += va( "   %d/3", state.GetInt( powers[ i ].key ) );
		} else if ( page == WEAPONS && i < 11 ) {
			label  = hud->GetString( academyWeapons[ i + 2 ].title );
			chosen = ( state.GetInt( "selection_weapons" ) & ( 1 << i ) ) != 0;
		} else {
			label = strings->GetString( page == CONFIRM ? "menu_BEGIN_MISSION" : "menu_NEXT" );
		}
		const bool cursor = i == state.GetInt( "selection_cursor" );
		renderSystem->DrawSmallStringExt(
			84, 88 + ( page == MISSIONS ? 19 : 25 ) * i,
			va( "%s %s %s", cursor ? ">" : " ", chosen ? "[x]" : "[ ]", common->GetLocalizedString( label ) ),
			cursor ? colorYellow : colorWhite, true, font );
	}
	if ( page == MISSIONS ) {
		const int tier	 = state.GetInt( "selection_tier" );
		const int cursor = state.GetInt( "selection_cursor" );
		DrawBriefing( *strings, cursor == 5 ? academy[ tier ] : missions[ tier * 5 + cursor ].key, font, 220 );
	}
	if ( page == CONFIRM ) {
		int y = 210;
		if ( !state.GetBool( "selection_return" ) ) {
			const int power = state.GetInt( "selection_power", "-1" );
			if ( power >= 0 && power < 8 ) {
				renderSystem->DrawSmallStringExt(
					84, y, common->GetLocalizedString( strings->GetString( va( "menu_%s", powers[ power ].label ) ) ),
					colorYellow, true, font );
				y += 22;
			}
			for ( int i = 0; i < 11; ++i ) {
				if ( state.GetInt( "selection_weapons" ) & ( 1 << i ) ) {
					renderSystem->DrawSmallStringExt(
						84, y, common->GetLocalizedString( hud->GetString( academyWeapons[ i + 2 ].title ) ),
						colorWhite, true, font );
					y += 22;
				}
			}
		}
		const char *map	  = state.GetString( "selection_map" );
		const char *title = state.GetBool( "selection_return" ) ? strings->GetString( "menu_RETURN_TO_ACADEMY" ) : NULL;
		for ( const option_t &mission : missions ) {
			if ( !idStr::Icmp( mission.key, map ) ) {
				title = strings->GetString( va( "menu_%s", mission.label ) );
				break;
			}
		}
		if ( title && title[ 0 ] ) {
			renderSystem->DrawSmallStringExt( 84, 165, common->GetLocalizedString( title ), colorWhite, true, font );
		} else {
			DrawBriefing( *strings, map, font, 310 );
		}
	}
	if ( page == WEAPONS ) {
		const int selection = state.GetInt( "selection_weapons" );
		int		  count		= 0;
		for ( int i = 0; i < 8; ++i ) {
			count += ( selection >> i ) & 1;
		}
		renderSystem->DrawSmallStringExt( 84, 418, va( "%d/2    +    %d/1", count, ( selection & 0x700 ) ? 1 : 0 ),
										  colorWhite, true, font );
	}
	if ( state.GetBool( "selection_failed" ) ) {
		renderSystem->DrawSmallStringExt( 84, 416, common->GetLocalizedString( "#str_41105" ), colorRed, true, font );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

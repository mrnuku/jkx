// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../../framework/GameDirPolicy.h"
#include "../../hud/ClassicHud.h"
#include "MissionMotion.h"
#include "../../weapon/WeaponIdentity.h"
#include "../../sp/Inventory.h"
#include "../../sp/hud/Datapad.h"
#include "../../sp/hud/Result.h"
#include "../../sp/hud/MenuFocus.h"
#include "../../sp/hud/MenuStack.h"
#include "../hud/MenuScroll.h"
#include "../../sp/hud/MenuSound.h"
#include "Campaign.h"
#include "../../hud/MenuCursor.h"
#include "Loadout.h"
#include "../../hud/MenuCondition.h"
#include "../../hud/MenuPaint.h"
#include "../weapon/SaberMenu.h"
#include "../../mp/ForceMenu.h"
#include "../weapon/SaberReward.h"

namespace {
idCVar ui_campaignMenu( "ui_campaignMenu", "0", CVAR_GAME | CVAR_BOOL | CVAR_ROM,
						"Campaign menu owns navigation keys" );

enum page_t {
	CLOSED,
	MISSIONS,
	FORCE,
	WEAPONS,
	CONFIRM,
	BRIEFING,
	ACKNOWLEDGMENT,
	VICTORY,
	STORY,
	ALIGNMENT
};

// Single local campaign view. Hold only text and metrics, never materials,
// across frames. No gameplay or save state belongs to this menu control.
struct campaignScroll_t {
	idStr			   text;
	idStrList		   lines;
	idVec4			   rect = idVec4( 0, 0, 0, 0 );
	jkx::listCapture_t capture;
	jkx::menuScroll_t  range;
	int				   start;
	int				   page;
	bool			   dragging;
};

// ingameforceselect.menu shows force_desc and leveltext together.
// Each owns its wrapped text and scroll offset, just like separate itemDefs.
campaignScroll_t campaignScrolls[ 2 ];
idUserInterface *missionMenu;
idStrList		 missionSlots;

void CloseMissionMenu( ) {
	if ( missionMenu ) {
		uiManager->DeAlloc( missionMenu );
		missionMenu = NULL;
		missionSlots.Clear( );
	}
}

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
	return jkx::MenuValue( state.GetString( "tiers_complete" ), map );
}

int ForceStatus( const idDict &state ) {
	int light = 0;
	int total = 0;
	for ( int i = 0; i < 8; ++i ) {
		const int level = state.GetInt( powers[ i ].key );
		if ( i < 4 ) {
			light += level;
		}
		total += level;
	}
	if ( !total ) {
		return 2;
	}
	const float percent = float( light ) / total;
	return percent >= 0.9f ? 0 : percent > 0.6f ? 1 : percent > 0.4f ? 2 : percent > 0.1f ? 3 : 4;
}

int Rows( const idDict &state );
unsigned int EnabledRows( const idDict &state, int page );

// Fade and transition2 run on separate item clocks. Keep the current
// marker sizes and opacity if Back interrupts a zoom. A saved briefing
// can also resume from the existing selection_zoom checkpoint.
struct missionMotion_t {
	jkx::menuTransition_t	 galaxy{ 1 };
	jkx::menuTransition_t	 markers{ 1 };
	jkx::planetMotionJK3SP_t planets;
	jkx::menuTransition_t	 caption;
	int						 zoom = -1;
	int						 last = -1;
};

missionMotion_t missionMotion;

// Both Help windows are children of their corresponding selection menu.
// Menus_CloseByName pops only the top window, without rerunning onOpen.
void PushHelp( idDict &state ) {
	if ( state.GetBool( "selection_help" ) ) {
		return;
	}
	state.SetInt( "selection_parent_cursor", state.GetInt( "selection_cursor" ) );
	state.SetBool( "selection_help", true );
}

void PopHelp( idDict &state, int page ) {
	const int count	 = Rows( state );
	const int saved	 = state.GetInt( "selection_parent_cursor", "-1" );
	const int cursor = saved < 0 ? state.GetInt( "selection_cursor" ) : saved;
	state.SetBool( "selection_help", false );
	state.Delete( "selection_parent_cursor" );
	state.SetInt( "selection_cursor",
				  jkx::RestoreFocusJK3SP( cursor, count + 1, EnabledRows( state, page ) | ( 1u << count ) ) );
	gameLocal.Printf( "JKX campaign dismissed help page=%d\n", page );
}

void ResetCampaignScroll( ) {
	for ( campaignScroll_t &field : campaignScrolls ) {
		field = campaignScroll_t{ };
	}
}

void SetPage( idDict &state, int page ) {
	ResetCampaignScroll( );
	const int old = state.GetInt( "selection_page" );
	if ( page == BRIEFING && old == MISSIONS ) {
		state.SetInt( "selection_zoom", gameLocal.time );
		missionMotion.zoom	  = gameLocal.time;
		missionMotion.caption = jkx::menuTransition_t( );
	} else if ( page == MISSIONS ) {
		if ( old == BRIEFING ) {
			state.SetInt( "selection_zoom", gameLocal.time );
			missionMotion.zoom = gameLocal.time;
		} else {
			state.Delete( "selection_zoom" );
			missionMotion = missionMotion_t( );
		}
	}
	if ( page == MISSIONS ) {
		state.Delete( "selection_power" );
		state.Delete( "selection_weapons" );
		state.Delete( "selection_removed" );
		for ( int i = 0; i < 3; ++i ) {
			state.Delete( va( "selection_slot%d", i ) );
		}
	}
	state.SetInt( "selection_page", page );
	state.Delete( "selection_preview" );
	state.Delete( "selection_hover" );
	state.SetBool( "selection_help", false );
	state.Delete( "selection_parent_cursor" );
	const unsigned int enabled = EnabledRows( state, page );
	const int		   first   = page == FORCE && state.GetInt( "selection_power", "-1" ) >= 0 ? 8 : 0;
	state.SetInt( "selection_cursor", jkx::CampaignFocus( first - 1, 1, Rows( state ), enabled ) );
	if ( jkx::CampaignInstructionsJK3SP( state.GetInt( "selection_story" ), page == FORCE, page == WEAPONS,
										 old == CONFIRM ) ) {
		PushHelp( state );
	}
	state.SetBool( "selection_failed", false );
	gameLocal.Printf( "JKX campaign page=%d tier=%d story=%d\n", page, state.GetInt( "selection_tier" ),
					  state.GetInt( "selection_story" ) );
}

const char *StorySpeaker( const idDict &layout, bool victory, const char *head ) {
	const char *const actors[] = { "luke", "kyle", "protocol", "wedge" };
	for ( const char *actor : actors ) {
		const char *name	= victory && !idStr::Cmp( actor, "protocol" ) ? "prot" : actor;
		const char *choices = layout.GetString( va( "headtest_%s_%s", victory ? "summary" : "goto", name ) );
		if ( jkx::MenuValue( choices, head ) ) {
			return actor;
		}
	}
	return "";
}

void PlayCampaignSound( idPlayer &player, const char *key, bool voice ) {
	const idDict *layout = gameLocal.FindEntityDefDict( "academy_selection", false );
	if ( !layout ) {
		return;
	}
	const char *path = layout->GetString( key );
	if ( !*path ) {
		return;
	}
	// Selection media contains direct wave paths. Let the sound manager
	// construct their implicit shaders, keeping focus separate from speech.
	const idSoundShader *sound = declManager->FindSound( path );
	if ( sound ) {
		player.StartSoundShader( sound, voice ? SND_CHANNEL_RADIO : SND_CHANNEL_ITEM, voice ? SSF_GLOBAL : 0, false,
								 NULL );
	}
}

static const char *const summaryPowers[] = {
	"absorb", "heal",		   "mindtrick",		"protect",	   "jump",	"pull", "push",		 "sight",
	"speed",  "saber_defense", "saber_offense", "saber_throw", "drain", "grip", "lightning", "rage" };

static void CaptureSelectionStats( idPlayer &player ) {
	// set_mission_stats_cvars runs once at the exit. A projectile already
	// in flight can score after the debrief opens, but not change its totals.
	idDict			 &state		 = player.spawnArgs;
	const char *const counters[] = { "enemiesKilled", "saberThrownCnt", "saberBlocksCnt",
									 "legAttacksCnt", "armAttacksCnt",	"torsoAttacksCnt" };
	for ( const char *counter : counters ) {
		state.SetInt( va( "selection_stat_%s", counter ), state.GetInt( counter ) );
	}
	for ( const char *power : summaryPowers ) {
		const idStr key = idStr( "forceUsed_" ) + power;
		state.SetInt( idStr( "selection_stat_" ) + key, state.GetInt( key ) );
	}
	state.SetInt( "selection_stat_total", gameLocal.world->spawnArgs.GetInt( "newTotalSecrets" ) );
	state.SetInt( "selection_stat_found", player.inventory.secretAreasDiscovered );
}

void SummaryPage( idPlayer &player, int page ) {
	idDict	   &state	= player.spawnArgs;
	const int	story	= state.GetInt( "selection_story" );
	const idStr head	= state.GetString( "selection_head" );
	const char *speaker = "";
	const idDict *layout  = gameLocal.FindEntityDefDict( "academy_selection", false );
	idStr		line;
	if ( page == ALIGNMENT ) {
		const bool kyle = gameLocal.random.RandomInt( 101 ) < 50;
		speaker			= kyle ? "kyle" : "luke";
		line			= va( "alignment_%d", ForceStatus( state ) + ( kyle ? 5 : 0 ) );
	} else if ( page == VICTORY ) {
		line = "victory_" + head;
		for ( int i = 0; i < 15; ++i ) {
			if ( !head.Icmp( missions[ i ].key ) ) {
				speaker = i == 7 ? "wedge" : i == 0 || i == 1 || i == 4 || i == 12 ? "luke" : "kyle";
				break;
			}
		}
	} else {
		line = va( "story_%d", story );
		if ( story % 6 == 1 ) {
			if ( !head.Icmp( "protocol" ) || !head.Icmp( "prot" ) || !head.Icmp( "academy3" ) ) {
				speaker = "protocol";
			} else if ( !head.Icmp( "luke" ) || !head.Icmp( "yavin2" ) ) {
				speaker = "luke";
			} else if ( !head.Icmp( "kyle" ) ) {
				speaker = "kyle";
			}
		} else {
			speaker = story == 8 ? "protocol" : story == 3 || story == 4 || story == 10 ? "luke" : "kyle";
		}
	}
	if ( layout && layout->FindKey( "headtest_summary_luke" ) &&
		 ( page == VICTORY || ( page == STORY && story % 6 == 1 ) ) ) {
		speaker = StorySpeaker( *layout, page == VICTORY, head );
	}
	state.Set( "selection_line", line );
	state.Set( "selection_speaker", speaker );
	SetPage( state, page );
	if ( !state.GetBool( "selection_silent" ) ) {
		PlayCampaignSound( player, "voice_" + line, true );
	}
	state.SetBool( "selection_silent", false );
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
		case ACKNOWLEDGMENT:
			return 1;
		case FORCE:
			return 10;
		case WEAPONS:
			return 13;
		default:
			return 2;
	}
}

const char *powerItems[]  = { "heal", "mindtrick", "protect", "absorb", "drain", "grip",   "lightning", "rage",
							  "jump", "pull",	   "push",	  "sense",	"speed", "sabdef", "saboff",	"sabthrow" };
const char *weaponItems[] = { "brifle", "disruptor", "bowcaster", "repeater", "demp",  "flechette", "concussion",
							  "rocket", "thermal",	 "tripmine",  "detpack",  "saber", "bpistol" };

enum controlState_t {
	CONTROL_HIDDEN,
	CONTROL_DISABLED,
	CONTROL_ACTIVE
};

// Item_EnableShowViaCvar gates painting separately from input. These are
// campaign state snapshots, not arbitrary cvars supplied by a menu script.
controlState_t ControlState( const idDict &layout, const idDict &state, const idStr &item ) {
	const char *condition  = layout.GetString( "condition_" + item );
	const char *list	   = layout.GetString( "complete_" + item );
	const bool	completion = *list != 0;
	const char *value	   = state.GetString( "selection_complete" );
	if ( !completion ) {
		list  = layout.GetString( "storytest_" + item );
		value = state.GetString( "selection_story", "0" );
		if ( !*list ) {
			list  = layout.GetString( "weapontest_" + item );
			value = state.GetString( "selection_mandatory", "0" );
		}
	}
	// Prior converted menus only stored disabled mission or visible story lists.
	const bool visible	= *condition
							  ? ( jkx::MenuEqual( condition, "showcvar" ) || jkx::MenuEqual( condition, "hidecvar" ) )
							  : !completion;
	const bool positive = *condition
							  ? ( jkx::MenuEqual( condition, "showcvar" ) || jkx::MenuEqual( condition, "enablecvar" ) )
							  : !completion;
	const bool substring = *condition ? layout.GetBool( "substring_" + item ) : completion;
	if ( jkx::MenuCondition( list, value, positive, substring ) ) {
		return CONTROL_ACTIVE;
	}
	return visible ? CONTROL_HIDDEN : CONTROL_DISABLED;
}

// Each button targets the same named action or every member of its group.
// Tier two hides individual acceptance buttons where tiers one and three
// use the accbuttons group.
bool TierItemVisible( const idDict &layout, const idDict &state, int page, const idStr &name ) {
	const idStr tier  = va( "tier%d_", state.GetInt( "selection_tier" ) + 1 );
	const idStr item  = tier + name;
	const char *group = layout.GetString( "group_" + item );
	const char *open  = layout.GetString( "open_" + tier );
	if ( !*open ) {
		return true;
	}
	bool		visible	  = jkx::MenuMatches( name, group, open );
	const int	row		  = state.GetInt( "selection_mission" ) + 1;
	const idStr actions[] = { "backbut", va( "miss%d", row ), va( "accbut%d", row ) };
	const int	count	  = page == MISSIONS ? 1 : page == BRIEFING ? 2 : 3;
	for ( int i = 0; i < count; ++i ) {
		const idStr key = "visible_" + tier + actions[ i ] + "_";
		if ( *group ) {
			visible = layout.GetBool( key + group, visible ? "1" : "0" );
		}
		visible = layout.GetBool( key + name, visible ? "1" : "0" );
	}
	return visible;
}

controlState_t WeaponControl( const idDict *layout, const idDict &state, int index ) {
	if ( !jkx::LoadoutWeaponJK3( state.GetInt( "selection_story" ), index ) ) {
		return CONTROL_HIDDEN;
	}
	return layout ? ControlState( *layout, state, va( "weapon_%s_button", weaponItems[ index ] ) ) : CONTROL_ACTIVE;
}

idVec4 LaunchButton( const idDict &layout, const idDict &state ) {
	// All four retail beginmission items share one name. Only the matching
	// weapon_menu action may consume a click or issue its map transition.
	const idStr item = va( "weapon_beginmission_%d", state.GetInt( "selection_mandatory" ) );
	if ( !layout.FindKey( "weapon_beginmission_0" ) ) {
		return layout.GetVec4( "weapon_beginmission" );
	}
	return ControlState( layout, state, item ) == CONTROL_ACTIVE ? layout.GetVec4( item ) : idVec4( 0, 0, 0, 0 );
}

jkx::loadoutJK3_t Loadout( const idDict &state ) {
	jkx::loadoutJK3_t result;
	if ( state.FindKey( "selection_slot0" ) ) {
		for ( int i = 0; i < 3; ++i ) {
			result.slots[ i ] = state.GetInt( va( "selection_slot%d", i ), "-1" );
		}
	} else {
		// Older saves contain only the selected bits, displayed in weapon order.
		const int bits = state.GetInt( "selection_weapons" );
		for ( int i = 0; i < 11; ++i ) {
			if ( bits & ( 1 << i ) ) {
				result.Toggle( state.GetInt( "selection_story" ), i );
			}
		}
	}
	return result;
}

unsigned int EnabledRows( const idDict &state, int page ) {
	const int	 count	 = Rows( state );
	unsigned int enabled = ( 1u << count ) - 1;
	if ( page == MISSIONS ) {
		const int	  tier		= state.GetInt( "selection_tier" );
		const char	 *completed = state.GetString( "selection_complete" );
		const idDict *layout	= gameLocal.FindEntityDefDict( "academy_selection", false );
		for ( int i = 0; i < 5; ++i ) {
			const idStr name = va( "miss%d", i + 1 );
			const idStr key	 = va( "tier%d_%s", tier + 1, name.c_str( ) );
			if ( layout && layout->FindKey( "complete_" + key ) ) {
				if ( ControlState( *layout, state, key ) != CONTROL_ACTIVE ||
					 !TierItemVisible( *layout, state, page, name ) ) {
					enabled &= ~( 1u << i );
				}
			} else if ( jkx::MenuValue( completed, missions[ tier * 5 + i ].key ) ) {
				enabled &= ~( 1u << i );
			}
		}
	} else if ( page == BRIEFING || page == ACKNOWLEDGMENT ) {
		const idDict *layout = gameLocal.FindEntityDefDict( "academy_selection", false );
		if ( layout ) {
			const char *primary =
				page == BRIEFING ? va( "accbut%d", state.GetInt( "selection_mission" ) + 1 ) : "nextscreen_button";
			if ( !TierItemVisible( *layout, state, page, primary ) ) {
				enabled &= ~1u;
			}
			if ( page == BRIEFING && !TierItemVisible( *layout, state, page, "backbut" ) ) {
				enabled &= ~2u;
			}
		}
	} else if ( page == FORCE ) {
		const int pending = state.GetInt( "selection_power", "-1" );
		for ( int i = 0; i <= 8; ++i ) {
			if ( !jkx::PowerFocusJK3( i, pending, i < 8 ? state.GetInt( powers[ i ].key ) : 0 ) ) {
				enabled &= ~( 1u << i );
			}
		}
	} else if ( page == WEAPONS ) {
		const idDict *layout = gameLocal.FindEntityDefDict( "academy_selection", false );
		const int	  story	 = state.GetInt( "selection_story" );
		for ( int i = 0; i < 11; ++i ) {
			if ( WeaponControl( layout, state, i ) != CONTROL_ACTIVE ) {
				enabled &= ~( 1u << i );
			}
		}
		if ( !Loadout( state ).Complete( story, state.GetInt( "selection_weapons" ) ) ||
			 ( layout && LaunchButton( *layout, state ).z <= 0 ) ) {
			enabled &= ~( 1u << 11 );
		}
	} else if ( page == CONFIRM && !state.GetBool( "selection_return" ) ) {
		const idDict *layout = gameLocal.FindEntityDefDict( "academy_selection", false );
		if ( layout && LaunchButton( *layout, state ).z <= 0 ) {
			enabled &= ~1u;
		}
	}
	return enabled;
}

bool Hit( const idVec4 &r, int x, int y ) {
	return jkx::MenuRect( x, y, r.x, r.y, r.z, r.w );
}

// ingameGotoTier numbers its buttons 1, 6 and 11 for story values
// 1, 7 and 13. The victory page also shares one button between 1 and 2.
// Resolve the imported showCvar lists before either hit testing or painting.
idVec4 SummaryButton( const idDict &layout, const idDict &state, int page, int row ) {
	const int	story = state.GetInt( "selection_story" );
	const idStr value = va( "%d", story );
	if ( page == STORY && ( story % 6 != 1 || state.FindKey( "selection_interlude" ) ) ) {
		const int number = story == 1 ? 2 : story;
		return layout.GetVec4( va( "summary_story%d%s", number, row || !( story % 6 ) ? "_continue" : "" ) );
	}
	const char		 *prefix = page == VICTORY ? "summary_victory" : page == ALIGNMENT ? "status_story" : "goto_story";
	const idStr		  test	 = idStr( "storytest_" ) + prefix;
	const idKeyValue *entry	 = NULL;
	while ( ( entry = layout.MatchPrefix( test, entry ) ) != NULL ) {
		const idStr &name = entry->GetKey( );
		if ( name.Find( "text" ) < 0 && jkx::MenuValue( entry->GetValue( ), value ) ) {
			return layout.GetVec4( name.c_str( ) + idStr::Length( "storytest_" ) );
		}
	}
	return idVec4( 0, 0, 0, 0 );
}

bool ScrollInput( const idDict &state, const char *key, bool press = false, bool held = false ) {
	const int  page	   = state.GetInt( "selection_page" );
	const bool enabled = page && !state.GetBool( "selection_help" ) && !state.GetBool( "selection_committed" );
	const bool mouse   = !key;
	const int  x	   = state.GetInt( "selection_x" );
	const int  y	   = state.GetInt( "selection_y" );
	const bool pointer = state.GetBool( "selection_pointer" );
	jkx::menuScrollTarget_t targets[ 2 ];
	for ( int i = 0; i < 2; ++i ) {
		campaignScroll_t &field	 = campaignScrolls[ i ];
		const bool		  active = enabled && field.page == page && field.range.MaxStart( );
		if ( !active || !mouse || !held ) {
			field.capture  = { };
			field.dragging = false;
		}
		targets[ i ] = { active, field.dragging || field.capture.step, pointer && Hit( field.rect, x, y ) };
	}
	// The Force description is decorative in the PC menu. Allow pointer
	// scrolling for longer translations without taking keyboard focus from powers.
	const int target = jkx::MenuScrollTarget( targets, !pointer && page != FORCE );
	if ( target < 0 ) {
		return false;
	}
	campaignScroll_t &scroll = campaignScrolls[ target ];
	const bool		  focus	 = targets[ target ].hover;
	int				  next	 = scroll.start;
	if ( mouse ) {
		const int offset = y - int( scroll.rect.y );
		if ( scroll.dragging ) {
			scroll.capture.Drag( offset, scroll.range.height, scroll.range.MaxStart( ), next );
		} else if ( scroll.capture.step ) {
			// Raven simulates a click on the captured arrow. Moving inside
			// the paragraph during the hold must not reverse the direction.
			if ( scroll.capture.Repeat( Sys_Milliseconds( ) ) && focus ) {
				next += scroll.capture.step;
			}
		} else if ( press && focus ) {
			using range_t			 = jkx::menuScroll_t;
			const range_t::hit_t hit = scroll.range.Hit( next, scroll.rect.x + scroll.rect.z - x, offset );
			switch ( hit ) {
				case range_t::UP_ARROW:
				case range_t::DOWN_ARROW:
					scroll.capture.Begin( hit == range_t::UP_ARROW ? -1 : 1, offset, Sys_Milliseconds( ) );
					next += scroll.capture.step;
					break;
				case range_t::THUMB:
					scroll.capture.Begin( 0, offset, Sys_Milliseconds( ) );
					scroll.dragging = true;
					break;
				case range_t::PAGE_UP:
				case range_t::PAGE_DOWN:
					next += hit == range_t::PAGE_UP ? -scroll.range.Page( ) : scroll.range.Page( );
					break;
				case range_t::NO_HIT:
					return true;
			}
		} else {
			return false;
		}
	} else if ( !idStr::Icmp( key, "pgup" ) ) {
		next -= scroll.range.Page( );
	} else if ( !idStr::Icmp( key, "pgdn" ) ) {
		next += scroll.range.Page( );
	} else if ( !idStr::Icmp( key, "home" ) ) {
		next = 0;
	} else if ( !idStr::Icmp( key, "end" ) ) {
		next = scroll.range.MaxStart( );
	} else if ( focus && ( !idStr::Icmp( key, "wheelup" ) || !idStr::Icmp( key, "up" ) ) ) {
		--next;
	} else if ( focus && ( !idStr::Icmp( key, "wheeldown" ) || !idStr::Icmp( key, "down" ) ) ) {
		++next;
	} else {
		return false;
	}
	// OpenJK adds wheel navigation and passes it back to the menu at either limit.
	if ( !mouse && ( next < 0 || next > scroll.range.MaxStart( ) ) &&
		 ( !idStr::Icmp( key, "wheelup" ) || !idStr::Icmp( key, "wheeldown" ) ) ) {
		return false;
	}
	next = scroll.range.Clamp( next );
	if ( next != scroll.start ) {
		scroll.start = next;
		gameLocal.DPrintf( "Academy campaign scroll page=%d start=%d max=%d\n", scroll.page, next,
						   scroll.range.MaxStart( ) );
	}
	return true;
}

// ingameForceSelect and ingameWpnSelect both name the Help action
// "backbut". Keep the extra JKX Back action separate on these pages.
const idVec4 selectionBack( 180, 447, 124, 24 );

idVec4 HelpButton( const idDict &layout, int page ) {
	return layout.GetVec4( page == FORCE ? "power_backbut" : "weapon_backbut" );
}

int MenuHit( const idDict &layout, const idDict &state, int page, int x, int y, int &preview ) {
	const int tier = state.GetInt( "selection_tier" ) + 1;
	if ( page == MISSIONS ) {
		for ( int i = 0; i < 5; ++i ) {
			if ( Hit( layout.GetVec4( va( "tier%d_miss%d", tier, i + 1 ) ), x, y ) ) {
				return i;
			}
		}
		if ( Rows( state ) == 6 && Hit( idVec4( 52, 443, 290, 19 ), x, y ) ) {
			return 5;
		}
	} else if ( page == ACKNOWLEDGMENT ) {
		if ( Hit( layout.GetVec4( va( "tier%d_nextscreen_button", tier ) ), x, y ) ) {
			return 0;
		}
	} else if ( page == BRIEFING || state.GetBool( "selection_return" ) ) {
		const int row = state.GetInt( "selection_mission" ) + 1;
		if ( Hit( layout.GetVec4( va( "tier%d_accbut%d", tier, row ) ), x, y ) ) {
			return 0;
		}
		if ( Hit( layout.GetVec4( va( "tier%d_backbut", tier ) ), x, y ) ) {
			return 1;
		}
	} else if ( page == FORCE ) {
		const int pending = state.GetInt( "selection_power", "-1" );
		for ( int i = 0; i < 16; ++i ) {
			if ( !jkx::CampaignPowerVisibleJK3SP( i, pending ) ) {
				continue;
			}
			const idStr button = va( "power_%s_fbutton", powerItems[ i ] );
			const idStr undo   = "undo_" + button;
			if ( Hit( layout.GetVec4( pending == i && layout.FindKey( undo ) ? undo : button ), x, y ) ) {
				// Core powers have mouseEnter descriptions but no allocation action.
				preview = i;
				return i < 8 ? i : -1;
			}
		}
		if ( Hit( selectionBack, x, y ) ) {
			return 9;
		}
		if ( Hit( layout.GetVec4( "power_weaponbutton" ), x, y ) ) {
			return 8;
		}
	} else {
		if ( Hit( page == WEAPONS ? selectionBack : layout.GetVec4( "weapon_backbut" ), x, y ) ) {
			return page == WEAPONS ? 12 : 1;
		}
		if ( Hit( LaunchButton( layout, state ), x, y ) ) {
			return page == WEAPONS ? 11 : 0;
		}
		if ( page == WEAPONS ) {
			// The saber and pistol buttons have an empty action.
			for ( int i = 11; i < 13; ++i ) {
				if ( Hit( layout.GetVec4( va( "weapon_%s_button", weaponItems[ i ] ) ), x, y ) ) {
					preview = i;
					return -1;
				}
			}
			const jkx::loadoutJK3_t loadout = Loadout( state );
			for ( int i = 0; i < 11; ++i ) {
				if ( WeaponControl( &layout, state, i ) != CONTROL_ACTIVE ) {
					continue;
				}
				if ( Hit( layout.GetVec4( va( "weapon_%s_button", weaponItems[ i ] ) ), x, y ) ) {
					return i;
				}
				const int chosen = loadout.Slot( i );
				if ( chosen >= 0 ) {
					const char *slot = chosen < 2 ? va( "weapon_chosenweapon%d_button", chosen + 1 )
												  : "weapon_chosenthrowweapon_button";
					if ( Hit( layout.GetVec4( slot ), x, y ) ) {
						return i;
					}
				}
			}
		}
	}
	return -1;
}

idVec4 HelpRect( const idDict &layout, int page, const char *item ) {
	const idStr prefix = page == FORCE ? "forcehelp_" : "weaponhelp_";
	idVec4		r	   = layout.GetVec4( prefix + item );
	if ( !layout.GetBool( "screen_" + prefix + "window" ) ) {
		r.x += 140;
		r.y += 70;
	}
	return r;
}

bool MovePointer( idDict &state, const usercmd_t &cmd, int move ) {
	const bool initialized = state.GetBool( "selection_mouse_init" );
	const int  dx		   = short( cmd.mx - state.GetInt( "selection_mx" ) );
	const int  dy		   = short( cmd.my - state.GetInt( "selection_my" ) );
	state.SetInt( "selection_mx", cmd.mx );
	state.SetInt( "selection_my", cmd.my );
	state.SetBool( "selection_mouse_init", true );
	if ( !initialized || move ) {
		state.SetBool( "selection_pointer", false );
		return false;
	}
	if ( dx || dy ) {
		state.SetBool( "selection_pointer", true );
		state.SetInt( "selection_x", jkx::MenuCursor( state.GetInt( "selection_x", "320" ), dx, 640 ) );
		state.SetInt( "selection_y", jkx::MenuCursor( state.GetInt( "selection_y", "240" ), dy, 480 ) );
	}
	return state.GetBool( "selection_pointer" );
}

bool UpdatePointer( idDict &state, const usercmd_t &cmd, int page, int move ) {
	if ( !MovePointer( state, cmd, move ) ) {
		return false;
	}
	// Menu_HandleMouseMove leaves focus alone while the scrollbar owns
	// the pointer. Still update its position above for thumb dragging.
	for ( const campaignScroll_t &field : campaignScrolls ) {
		if ( field.page == page && ( field.dragging || field.capture.step ) ) {
			return true;
		}
	}
	const idDict *layout = gameLocal.FindEntityDefDict( "academy_selection", false );
	if ( !layout ) {
		return false;
	}
	if ( state.GetBool( "selection_help" ) ) {
		return !Hit( HelpRect( *layout, page, "inst_done_button" ), state.GetInt( "selection_x" ),
					 state.GetInt( "selection_y" ) );
	}
	if ( page >= VICTORY ) {
		const int count = page == STORY && state.GetInt( "selection_story" ) % 6 == 5 ? 2 : 1;
		for ( int i = 0; i < count; ++i ) {
			if ( Hit( SummaryButton( *layout, state, page, i ), state.GetInt( "selection_x" ),
					  state.GetInt( "selection_y" ) ) ) {
				state.SetInt( "selection_cursor", i );
				return false;
			}
		}
		return true;
	}
	if ( ( page == FORCE || page == WEAPONS ) &&
		 Hit( HelpButton( *layout, page ), state.GetInt( "selection_x" ), state.GetInt( "selection_y" ) ) ) {
		state.SetInt( "selection_cursor", Rows( state ) );
		state.Delete( "selection_hover" );
		return false;
	}
	int		  preview = -1;
	const int hit =
		MenuHit( *layout, state, page, state.GetInt( "selection_x" ), state.GetInt( "selection_y" ), preview );
	if ( page == FORCE || page == WEAPONS ) {
		if ( page == WEAPONS && hit >= 0 && hit < 11 ) {
			preview = hit;
		}
		if ( state.GetInt( "selection_hover", "-1" ) != preview ) {
			state.SetInt( "selection_hover", preview );
		}
		// mouseExit dims the icon, but doesn't hide the last description.
		if ( preview >= 0 && preview != state.GetInt( "selection_preview", "-1" ) ) {
			state.SetInt( "selection_preview", preview );
		}
	}
	// The tier mouseExit scripts restore the inactive marker and hide
	// the glow and planet name without clearing Enter's action focus.
	const bool active = hit >= 0 && ( EnabledRows( state, page ) & ( 1u << hit ) );
	if ( page == MISSIONS || page == BRIEFING ) {
		const int hover = active ? hit : -1;
		if ( hover != state.GetInt( "selection_hover", "-1" ) ) {
			state.SetInt( "selection_hover", hover );
		}
	}
	if ( active ) {
		state.SetInt( "selection_cursor", hit );
		return false;
	}
	return true;
}

const char *MissionDestination( int tier, int row, int slot ) {
	if ( tier < 0 || tier >= 3 || slot < 0 || slot > 3 || ( !slot && ( row < 0 || row >= 5 ) ) ) {
		return "";
	}
	const idDict *layout = gameLocal.FindEntityDefDict( "academy_selection", false );
	if ( !layout || !layout->FindKey( "launch_0" ) ) {
		// Earlier converted declarations stored only labels and artwork.
		return slot ? mandatory[ slot - 1 ] : missions[ tier * 5 + row ].key;
	}
	if ( slot ) {
		return layout->GetString( va( "launch_%d", slot ) );
	}
	if ( idStr::Icmp( layout->GetString( "launch_0" ), "tier_mapname" ) ) {
		return "";
	}
	return layout->GetString( va( "map_tier%d_accbut%d", tier + 1, row + 1 ) );
}

void Confirm( idPlayer &player ) {
	idDict	   &state = player.spawnArgs;
	const idStr map	  = state.GetString( "selection_map" );
	const idStr path  = idStr( "maps/jk3/" ) + map;
	// A mission script can redirect a pending choice before the player confirms it.
	if ( ( !player.CanChangeCampaignMap( ) && !state.GetBool( "missionFailedRetry" ) ) ||
		 !idGameDirPolicy::IsPortableSegment( map ) || fileSystem->ReadFile( path + ".map", NULL ) <= 0 ||
		 fileSystem->ReadFile( path + ".proc", NULL ) <= 0 ) {
		state.SetBool( "selection_failed", true );
		gameLocal.Warning( "JKX campaign destination unavailable: %s", map.c_str( ) );
		return;
	}
	if ( !state.GetBool( "selection_return" ) ) {
		const int  power	= state.GetInt( "selection_power", "-1" );
		const int  weapons	= state.GetInt( "selection_weapons" );
		const bool allocate = !state.GetInt( "selection_mandatory" ) && CanAllocate( state );
		if ( !Loadout( state ).Complete( state.GetInt( "selection_story" ), weapons ) ||
			 ( allocate ? power < 0 || power >= 8 || state.GetInt( powers[ power ].key ) >= 3 : power != -1 ) ) {
			state.SetBool( "selection_failed", true );
			return;
		}
		unsigned int bits = 0;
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
		if ( allocate ) {
			state.SetInt( powers[ power ].key, state.GetInt( powers[ power ].key ) + 1 );
		}
		state.SetInt( "tier_force_increment", allocate ? power : -1 );
		state.SetInt( "selection_bits", bits );
	}
	state.SetInt( "tier_storyinfo", state.GetInt( "selection_story" ) );
	state.Set( "tiers_complete", state.GetString( "selection_complete" ) );
	state.Set( "storyhead", state.GetString( "selection_head" ) );
	state.SetInt( "weapon_menu", state.GetInt( "selection_mandatory" ) );
	state.SetInt( "saber_menu", state.GetInt( "selection_saber_menu" ) );
	state.SetBool( "selection_committed", true );
	gameLocal.sessionCommand = idStr( "map jk3/" ) + map;
}
}

void jkxCampaign::Store( const idDict &state, idDict &persistent ) {
	static const char *const keys[] = { "tier_storyinfo", "tier_force_increment", "tiers_complete",
										"storyhead",	  "weapon_menu",		  "saber_menu" };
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
	// UI_ClearInventory clears Raven holdables, not arbitrary Q4 inventory records.
	// Profile changes are deferred until travel so Back and failed loads do not consume gear.
	persistent.SetInt( "sentry_count", 0 );
	persistent.SetInt( "seeker_count", 0 );
	int		  kept	= 0;
	const int count = persistent.GetInt( "items" );
	for ( int i = 0; i < count; ++i ) {
		const idStr prefix = va( "item_%d ", i );
		idDict		item;
		while ( const idKeyValue *entry = persistent.MatchPrefix( prefix ) ) {
			const idStr key = entry->GetKey( );
			item.Set( key.c_str( ) + prefix.Length( ), entry->GetValue( ) );
			persistent.Delete( key );
		}
		if ( jkx::HoldableCounterSP( item, "" ) ) {
			continue;
		}
		for ( int j = 0; j < item.GetNumKeyVals( ); ++j ) {
			const idKeyValue &entry = *item.GetKeyVal( j );
			persistent.Set( va( "item_%d %s", kept, entry.GetKey( ).c_str( ) ), entry.GetValue( ) );
		}
		++kept;
	}
	persistent.SetInt( "items", kept );
	// UI_ClearWeapons resets ownership only. Deselecting clears that weapon's
	// ammo unless the other slot uses it, so grant the remaining selections last.
	for ( int i = 0; i < 11; ++i ) {
		if ( state.GetInt( "selection_removed" ) & ( 1 << i ) ) {
			persistent.SetInt( ammoKeys[ i ], 0 );
		}
	}
	const int weapons = state.GetInt( "selection_weapons" );
	const idDict *layout  = gameLocal.FindEntityDefDict( "academy_selection", false );
	for ( int i = 0; i < 11; ++i ) {
		if ( weapons & ( 1 << i ) ) {
			const int grant = layout ? layout->GetInt( va( "ammo_select%d", i ) ) : 0;
			persistent.SetInt( ammoKeys[ i ], jkx::CampaignGrantJK3SP( grant, amounts[ i ] ) );
		}
	}
}

void jkxCampaign::RecordExit( idDict &state, const idDict &exit ) {
	idStr map = gameLocal.GetMapName( );
	map.StripPath( );
	map.StripFileExtension( );
	const idStr story = exit.GetString( "tier_storyinfo" );
	if ( !story.IsEmpty( ) ) {
		state.Set( "storyhead", exit.GetString( "storyhead", map ) );
	}
	const bool increment = !story.IsEmpty( ) && story[ 0 ] == '+';
	const int  next		 = increment ? state.GetInt( "tier_storyinfo" ) + 1 : exit.GetInt( "tier_storyinfo" );
	if ( next >= 0 ) {
		const bool tier =
			map.Length( ) >= 3 && map[ 0 ] == 't' && map[ 1 ] >= '1' && map[ 1 ] <= '3' && map[ 2 ] == '_';
		const bool completed = tier && Completed( state, map );
		if ( tier && !completed ) {
			state.Set( "tiers_complete", idStr( state.GetString( "tiers_complete" ) ) + map + " " );
		}
		if ( !story.IsEmpty( ) && ( !increment || !completed ) ) {
			state.SetInt( "tier_storyinfo", next );
		}
	}
	state.SetInt( "weapon_menu", exit.GetInt( "weapon_menu" ) );
	if ( exit.FindKey( "saber_menu" ) ) {
		state.SetInt( "saber_menu", exit.GetInt( "saber_menu" ) );
	}
}

static bool CampaignDatapad( const idPlayer &player );
static void CloseCampaignOverlay( idPlayer &player );

bool jkxCampaign::Open( idPlayer &player, const idDict &exit ) {
	if ( gameLocal.CampaignTitle( ) != jkx::GAME_JK3 || !player.CanChangeCampaignMap( ) ) {
		return false;
	}
	idDict &state = player.spawnArgs;
	if ( state.GetInt( "selection_page" ) || state.GetInt( "selection_reward" ) ) {
		return true;
	}
	const idStr menu   = exit.GetString( "nextMap" );
	const int	reward = jkx::SaberStoryJK3SP( !menu.Icmp( "+saberstyleMenu" ), !menu.Icmp( "+saberMenu" ),
											   exit.GetInt( "saber_menu" ) );
	if ( reward ) {
		CloseCampaignOverlay( player );
		ClearSelection( state );
		state.SetInt( "selection_reward", reward );
		jkx::OpenSaberRewardJK3SP( player, reward );
		return true;
	}
	const bool direct = !menu.Icmp( "+ingameWpnSelect" );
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
	CloseCampaignOverlay( player );
	ClearSelection( state );
	state.SetInt( "selection_story", story );
	state.SetInt( "selection_tier", direct ? weaponMenu - 1 : ( story - 1 ) / 6 );
	state.Set( "selection_complete", pending.GetString( "tiers_complete" ) );
	state.Set( "selection_head", pending.GetString( "storyhead" ) );
	state.SetInt( "selection_mandatory", direct ? weaponMenu : 0 );
	state.SetInt( "selection_saber_menu", pending.GetInt( "saber_menu" ) );
	if ( direct ) {
		state.Set( "selection_map", MissionDestination( weaponMenu - 1, 0, weaponMenu ) );
	}
	state.SetBool( "selection_pressed", true );
	ui_campaignMenu.SetBool( true );
	state.SetBool( "selection_silent", ( exit.GetInt( "spawnflags" ) & 2 ) != 0 );
	if ( !menu.Icmp( "+ingameGotoTier" ) ) {
		CaptureSelectionStats( player );
		SummaryPage( player, STORY );
	} else if ( !menu.Icmp( "+ingameMissionSelect" ) ) {
		CaptureSelectionStats( player );
		SummaryPage( player, VICTORY );
	} else {
		SetPage( state, direct ? WEAPONS : MISSIONS );
	}
	return true;
}

void jkxCampaign::ContinueSaber( idPlayer &player ) {
	idDict	 &state = player.spawnArgs;
	const int story = state.GetInt( "selection_reward" );
	if ( story != 7 && story != 13 ) {
		return;
	}
	ClearSelection( state );
	// Continue commits the tier and narrator immediately. The next map's
	// weapon and power drafts remain tentative until their own confirmation.
	state.SetInt( "tier_storyinfo", story );
	state.Set( "storyhead", story == 7 ? "protocol" : "kyle" );
	state.SetInt( "selection_story", story );
	state.SetInt( "selection_tier", ( story - 1 ) / 6 );
	state.Set( "selection_complete", state.GetString( "tiers_complete" ) );
	state.Set( "selection_head", state.GetString( "storyhead" ) );
	state.SetBool( "selection_pressed", true );
	ui_campaignMenu.SetBool( true );
	CaptureSelectionStats( player );
	SummaryPage( player, STORY );
}

static bool SelectionInput( idPlayer &player, const usercmd_t &cmd, bool keyboard, bool tab = false ) {
	idDict	 &state = player.spawnArgs;
	const int page	= state.GetInt( "selection_page" );
	if ( !page || gameLocal.CampaignTitle( ) != jkx::GAME_JK3 ) {
		return false;
	}
	// Menu_HandleKey reserves Left and Right for controls with their
	// own horizontal stepping. Tier and loadout actions are buttons.
	if ( keyboard && cmd.rightmove && !cmd.forwardmove ) {
		return true;
	}
	const int  move	  = cmd.forwardmove < -32 || cmd.rightmove > 32	  ? 1
						: cmd.forwardmove > 32 || cmd.rightmove < -32 ? -1
																	  : 0;
	const bool accept = ( cmd.buttons & ( BUTTON_ATTACK | BUTTON_USE ) ) != 0;
	const bool back	  = ( cmd.buttons & BUTTON_ZOOM ) != 0;
	if ( keyboard || move ) {
		if ( keyboard && accept && state.GetBool( "selection_pointer" ) && !state.GetBool( "selection_help" ) ) {
			const int hover = state.GetInt( "selection_hover", "-1" );
			if ( ( page == FORCE && hover >= 0 &&
				   ( hover >= 8 || !( EnabledRows( state, page ) & ( 1u << hover ) ) ) ) ||
				 ( page == WEAPONS && hover >= 11 ) ) {
				return true;
			}
		}
		state.SetBool( "selection_pointer", false );
	}
	const int  prior   = state.GetInt( "selection_cursor" );
	const bool outside = !keyboard && UpdatePointer( state, cmd, page, move );
	if ( prior != state.GetInt( "selection_cursor" ) ) {
		jkx::MenuFocusSoundSP( player, true );
	}
	const bool pressed = state.GetBool( "selection_pressed" );
	if ( !keyboard ) {
		state.SetBool( "selection_pressed", move || accept || back );
		if ( ScrollInput( state, NULL, !pressed && ( accept || back ), accept || back ) ) {
			return true;
		}
	}
	if ( pressed || state.GetBool( "selection_committed" ) ) {
		return true;
	}
	if ( state.GetBool( "selection_help" ) ) {
		if ( back || ( accept && !outside ) ) {
			if ( !back ) {
				PlayCampaignSound( player, "snd_nomenu", false );
			}
			PopHelp( state, page );
		}
		return true;
	}
	if ( outside && accept && !back ) {
		return true;
	}
	const bool hasHelp = page == FORCE || page == WEAPONS;
	if ( hasHelp && accept && !back && state.GetInt( "selection_cursor" ) == Rows( state ) ) {
		jkx::MenuFocusSoundSP( player, true );
		PushHelp( state );
		return true;
	}
	if ( page >= VICTORY ) {
		const bool choice = page == STORY && state.GetInt( "selection_story" ) % 6 == 5;
		if ( choice && move ) {
			state.SetInt( "selection_cursor", 1 - state.GetInt( "selection_cursor" ) );
			return true;
		}
		if ( accept || ( back && page == ALIGNMENT ) ) {
			player.StopSound( SND_CHANNEL_RADIO, false );
			if ( page == VICTORY ) {
				// Only the victory panel's story buttons run startmap.
				// ingameGotoTier uses its own buttons even for the same story.
				const idDict *layout = gameLocal.FindEntityDefDict( "academy_selection", false );
				if ( layout ) {
					state.Set( "selection_interlude",
							   layout->GetString( va( "story_map_%d", state.GetInt( "selection_story" ) ) ) );
				}
				SummaryPage( player, STORY );
			} else if ( page == STORY && *state.GetString( "selection_interlude" ) ) {
				const idStr destination = state.GetString( "selection_interlude" );
				state.Set( "selection_map", destination );
				state.SetBool( "selection_return", true );
				Confirm( player );
			} else if ( page == ALIGNMENT && !back ) {
				Confirm( player );
			} else if ( page == STORY && ( state.GetInt( "selection_story" ) % 6 == 0 ||
										   ( choice && state.GetInt( "selection_cursor" ) == 1 ) ) ) {
				state.SetBool( "selection_return", true );
				state.Set( "selection_map", academy[ state.GetInt( "selection_tier" ) ] );
				SummaryPage( player, ALIGNMENT );
			} else {
				state.SetBool( "selection_return", false );
				SetPage( state, MISSIONS );
			}
		}
		return true;
	}
	const int cursor = state.GetInt( "selection_cursor" );
	const int count	 = Rows( state );
	if ( move || accept || back ) {
		gameLocal.DPrintf( "JKX campaign input page=%d cursor=%d move=%d accept=%d back=%d weapons=%d\n", page, cursor,
						   move, accept, back, state.GetInt( "selection_weapons" ) );
	}
	if ( move ) {
		const int next = jkx::CampaignMenuFocus( cursor, move, count, EnabledRows( state, page ),
												 hasHelp && ( tab || ( keyboard && cmd.forwardmove ) ) );
		state.SetInt( "selection_cursor", next );
		// Menu_SetNextCursorItem and Menu_SetPrevCursorItem also run
		// Menu_HandleMouseMove. Leaving the icon dims it, but the last
		// description stays visible until another icon receives focus.
		if ( hasHelp ) {
			const bool icon = next >= 0 && next < ( page == FORCE ? 8 : 11 );
			state.SetInt( "selection_hover", icon ? next : -1 );
			if ( icon ) {
				state.SetInt( "selection_preview", next );
			}
		}
		if ( next >= 0 && next != cursor ) {
			jkx::MenuFocusSoundSP( player, true );
		}
		return true;
	}
	if ( accept && !back && ( cursor < 0 || cursor >= count || !( EnabledRows( state, page ) & ( 1u << cursor ) ) ) ) {
		return true;
	}
	// All fifteen accbut actions hide Back and focus nextscreen_button.
	// Only that button closes the acknowledgment and opens Force Select.
	if ( page == ACKNOWLEDGMENT ) {
		if ( accept && !back && cursor == 0 ) {
			jkx::MenuFocusSoundSP( player, true );
			player.StopSound( SND_CHANNEL_RADIO, false );
			SetPage( state, CanAllocate( state ) ? FORCE : WEAPONS );
		}
		return true;
	}
	if ( back || ( accept && page != MISSIONS && cursor == count - 1 ) ) {
		if ( page == BRIEFING ) {
			jkx::MenuSoundSP( player, "sound/jk3/interface/esc" );
		} else if ( page == FORCE ) {
			jkx::MenuFocusSoundSP( player, true );
		}
		if ( page == MISSIONS || ( page == WEAPONS && state.GetInt( "selection_mandatory" ) ) ) {
			ClearSelection( state );
		} else if ( page == BRIEFING || ( page == CONFIRM && state.GetBool( "selection_return" ) ) ) {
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
		const char *map	 = cursor == 5 ? academy[ tier ] : MissionDestination( tier, cursor, 0 );
		state.Set( "selection_map", map );
		state.SetBool( "selection_return", cursor == 5 );
		state.SetInt( "selection_mission", cursor );
		if ( cursor == 5 ) {
			SummaryPage( player, ALIGNMENT );
		} else {
			const idDict *sounds = gameLocal.FindEntityDefDict( "force_assets", false );
			if ( sounds && sounds->FindKey( "snd_protect" ) ) {
				jkx::MenuSoundSP( player, sounds->GetString( "snd_protect" ) );
			}
			SetPage( state, BRIEFING );
		}
	} else if ( page == BRIEFING ) {
		const int	tier  = state.GetInt( "selection_tier" );
		const idStr voice = va( "voice_tier%d_accbut%d", tier + 1, state.GetInt( "selection_mission" ) + 1 );
		if ( jkx::CampaignVoiceFirstJK3SP( tier ) ) {
			PlayCampaignSound( player, voice, true );
		}
		SetPage( state, ACKNOWLEDGMENT );
		jkx::MenuFocusSoundSP( player, true );
		if ( !jkx::CampaignVoiceFirstJK3SP( tier ) ) {
			PlayCampaignSound( player, voice, true );
		}
	} else if ( page == FORCE ) {
		const int pending = state.GetInt( "selection_power", "-1" );
		if ( cursor == 8 ) {
			if ( pending >= 0 ) {
				jkx::MenuFocusSoundSP( player, true );
				SetPage( state, WEAPONS );
			}
		} else if ( cursor == pending ) {
			state.SetInt( "selection_power", -1 );
		} else if ( pending < 0 && state.GetInt( powers[ cursor ].key ) < 3 ) {
			state.SetInt( "selection_power", cursor );
			state.SetInt( "selection_cursor", 8 );
		}
	} else if ( page == WEAPONS ) {
		const int		  story	  = state.GetInt( "selection_story" );
		const int		  bits	  = state.GetInt( "selection_weapons" );
		jkx::loadoutJK3_t loadout = Loadout( state );
		if ( cursor == 11 ) {
			if ( loadout.Complete( story, bits ) ) {
				SetPage( state, CONFIRM );
			}
		} else if ( loadout.Toggle( story, cursor ) ) {
			for ( int i = 0; i < 3; ++i ) {
				state.SetInt( va( "selection_slot%d", i ), loadout.slots[ i ] );
			}
			const int selected = bits ^ ( 1 << cursor );
			state.SetInt( "selection_weapons", selected );
			if ( jkx::CampaignSelectionCueJK3SP( cursor, bits, selected ) ) {
				PlayCampaignSound( player, va( "snd_select%d", cursor ), false );
			}
			state.SetInt( "selection_removed", state.GetInt( "selection_removed" ) | ( bits & ( 1 << cursor ) ) );
		}
	} else if ( page == CONFIRM ) {
		jkx::MenuFocusSoundSP( player, true );
		Confirm( player );
	}
	return true;
}

bool jkxCampaign::OwnsFailure( const idPlayer &player ) {
	return !gameLocal.isMultiplayer && gameLocal.CampaignTitle( ) == jkx::GAME_JK3 &&
		   jkxClassicHud::ClassicHudActive( ) &&
		   ( player.health <= 0 || player.spawnArgs.GetBool( "missionStatusShow" ) );
}

static void FailureActionJK3( idPlayer &player, int move, bool accept ) {
	idDict	 &state	 = player.spawnArgs;
	const int count	 = jkx::FailureRowsJK3( state.GetBool( "missionFailedSelect" ) );
	const int choice = idMath::ClampInt( 0, count - 1, state.GetInt( "missionFailedChoice" ) );
	if ( move ) {
		state.SetBool( "selection_pointer", false );
		state.SetInt( "missionFailedChoice", ( choice + count + move ) % count );
		jkx::MenuFocusSoundSP( player, true );
		return;
	}
	if ( !accept ) {
		return;
	}
	switch ( choice ) {
		case 0:
			gameLocal.sessionCommand = "missionCheckpoint";
			break;
		case 1:
			gameLocal.sessionCommand = "missionLoad";
			break;
		case 2:
			cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "loadGame quick\n" );
			break;
		case 3: {
			const int story = state.GetInt( "tier_storyinfo" );
			if ( story < 1 || story > 18 ) {
				return;
			}
			// UI_DecrementForcePowerLevel refunds only the power chosen
			// before this mission. A second loss must not refund it again.
			const int power = state.GetInt( "tier_force_increment", "-1" );
			if ( power >= 0 && power < 8 ) {
				const char *key = powers[ power ].key;
				state.SetInt( key, Max( 0, state.GetInt( key ) - 1 ) );
				state.Delete( "tier_force_increment" );
			}
			ClearSelection( state );
			state.SetBool( "missionFailedRetry", true );
			state.SetInt( "selection_story", story );
			state.SetInt( "selection_tier", ( story - 1 ) / 6 );
			state.Set( "selection_complete", state.GetString( "tiers_complete" ) );
			state.Set( "selection_head", state.GetString( "storyhead" ) );
			state.SetBool( "selection_pressed", true );
			SetPage( state, MISSIONS );
			break;
		}
	}
}

static void FailureInputJK3( idPlayer &player, const usercmd_t &cmd ) {
	idDict &state = player.spawnArgs;
	if ( state.GetBool( "missionFailedRetry" ) ) {
		SelectionInput( player, cmd, false );
		return;
	}
	const int  story  = state.GetInt( "tier_storyinfo" );
	const bool select = story >= 1 && story <= 18;
	state.SetBool( "missionFailedSelect", select );
	const int  move	   = cmd.forwardmove < -32 ? 1 : cmd.forwardmove > 32 ? -1 : 0;
	const bool accept  = ( cmd.buttons & ( BUTTON_ATTACK | BUTTON_USE ) ) != 0;
	const bool pressed = state.GetBool( "selection_pressed", "1" );
	state.SetBool( "selection_pressed", move || accept );
	if ( MovePointer( state, cmd, move ) ) {
		const int x = state.GetInt( "selection_x" );
		const int y = state.GetInt( "selection_y" );
		if ( x < 170 || x >= 470 || y < jkx::FailureRowYJK3( 0 ) ||
			 y >= jkx::FailureRowYJK3( jkx::FailureRowsJK3( select ) ) ) {
			return;
		}
		const int row = ( y - jkx::FailureRowYJK3( 0 ) ) / 20;
		if ( row != state.GetInt( "missionFailedChoice" ) ) {
			state.SetInt( "missionFailedChoice", row );
			jkx::MenuFocusSoundSP( player, true );
		}
	}
	if ( !pressed ) {
		FailureActionJK3( player, move, accept );
	}
}

bool jkxCampaign::HandleInput( idPlayer &player, const usercmd_t &cmd ) {
	if ( gameLocal.isMultiplayer || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return false;
	}
	if ( OwnsFailure( player ) && player.spawnArgs.GetBool( "missionFailedOpen" ) ) {
		if ( gameLocal.inCinematic || gameLocal.GetCamera( ) || gameLocal.IsPresentationMenuPaused( ) ) {
			return true;
		}
		ui_campaignMenu.SetBool( true );
		FailureInputJK3( player, cmd );
		return true;
	}
	if ( player.health <= 0 || player.spawnArgs.GetBool( "missionStatusShow" ) ) {
		if ( ui_campaignMenu.GetBool( ) || jkx::CampaignSaberMenu( ) || CampaignDatapad( player ) ) {
			CloseCampaignOverlay( player );
		}
		const int page = player.spawnArgs.GetInt( "selection_page" );
		if ( page >= ACKNOWLEDGMENT ) {
			player.StopSound( SND_CHANNEL_RADIO, false );
		}
		if ( page || player.spawnArgs.GetInt( "selection_reward" ) ) {
			ClearSelection( player.spawnArgs );
		}
		if ( OwnsFailure( player ) &&
			 jkx::ShowResultSP( gameLocal.time, player.spawnArgs.GetInt( "missionStatusDeadTime" ), player.health <= 0,
								player.spawnArgs.GetBool( "missionStatusShow" ), gameLocal.IsPresentationMenuPaused( ),
								gameLocal.inCinematic || gameLocal.GetCamera( ) ) ) {
			player.spawnArgs.SetBool( "missionFailedOpen", true );
			ui_campaignMenu.SetBool( true );
			FailureInputJK3( player, cmd );
			return true;
		}
		return false;
	}
	const int reward = player.spawnArgs.GetInt( "selection_reward" );
	if ( reward && gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ) {
		// The draft UI is transient. Restore a pending choice from this
		// actor's saved fields after loading, before accepting gameplay input.
		jkx::OpenSaberRewardJK3SP( player, reward );
		return true;
	}
	const bool handled = SelectionInput( player, cmd, false );
	const bool active  = player.spawnArgs.GetInt( "selection_page" ) || CampaignDatapad( player );
	if ( ui_campaignMenu.GetBool( ) != active ) {
		ui_campaignMenu.SetBool( active );
	}
	return handled;
}

#include "../../sp/hud/CampaignInput.inl"

namespace {
const idVec4 menuBlue( 0.549f, 0.854f, 1, 1 );
const idVec4 menuGold( 1, 0.682f, 0, 1 );
const idVec4 menuInactive( .5f, .5f, .5f, 1 );
const idVec4 menuDim( 0.55f, 0.55f, 0.55f, 1 );

// The retail menus use a 640 by 480 canvas. Keep planets round on wide displays.
void MenuQuad( float x, float y, float w, float h, float s, float t, float s2, float t2, const idMaterial *material ) {
	const float ratio = ( 640.0f * Max( 1, renderSystem->GetScreenHeight( ) ) ) /
						( 480.0f * Max( 1, renderSystem->GetScreenWidth( ) ) );
	const float sx	  = Min( 1.0f, ratio );
	const float sy	  = Min( 1.0f, 1.0f / ratio );
	renderSystem->DrawStretchPic( 320 + ( x - 320 ) * sx, 240 + ( y - 240 ) * sy, w * sx, h * sy, s, t, s2, t2,
								  material );
}

idRenderWorld *portraitWorld;
idAnimator	  *portraitAnimator;
int			   portraitHandle;
idVec3		   portraitCamera;
idStr		   portraitName;

void Portrait( const idVec4 &rect, const char *speaker ) {
	if ( rect.z <= 0 || !speaker[ 0 ] ) {
		return;
	}
	if ( portraitName != speaker ) {
		jkxCampaign::FreePortrait( );
		portraitName	 = speaker;
		portraitAnimator = new idAnimator;
		if ( !portraitAnimator->SetModel( va( "portrait_%s", speaker ) ) || !portraitAnimator->GetAnim( "talk" ) ) {
			gameLocal.Warning( "Missing Academy portrait %s", speaker );
			return;
		}
		portraitAnimator->CycleAnim( ANIMCHANNEL_ALL, portraitAnimator->GetAnim( "talk" ), gameLocal.time, 0 );
		portraitWorld = renderSystem->AllocRenderWorld( );
		portraitWorld->InitFromMap( NULL );
		idDict args;
		args.Set( "classname", "light" );
		args.Set( "origin", "-55 20 55" );
		args.Set( "light_radius", "200 200 200" );
		args.Set( "_color", "0.55 0.55 0.55" );
		renderLight_t light = { };
		gameEdit->ParseSpawnArgsToRenderLight( &args, &light );
		portraitWorld->AddLightDef( &light );
		portraitHandle = -1;
		idVec3				head;
		idMat3				axis;
		const jointHandle_t joint = portraitAnimator->GetJointHandle( "cranium" );
		if ( joint == INVALID_JOINT || !portraitAnimator->GetJointTransform( joint, gameLocal.time, head, axis ) ) {
			gameLocal.Warning( "Missing portrait head %s", speaker );
			jkxCampaign::FreePortrait( );
			return;
		}
		portraitCamera.Set( -head.x - 104, -head.y, head.z + 1 );
		gameLocal.DPrintf( "JKX campaign portrait %s head %s\n", speaker, head.ToString( ) );
	}
	if ( !portraitWorld ) {
		return;
	}
	renderEntity_t entity = { };
	entity.origin.Zero( );
	entity.shaderParms[ 10 ] = 0.22f;
	entity.hModel			 = portraitAnimator->ModelHandle( );
	entity.axis				 = idAngles( 0, 180, 0 ).ToMat3( );
	entity.noShadow			 = true;
	portraitAnimator->CreateFrame( gameLocal.time, true );
	portraitAnimator->GetJoints( &entity.numJoints, &entity.joints );
	portraitAnimator->GetBounds( gameLocal.time, entity.bounds );
	renderView_t view = { };
	for ( int i = 0; i < 4; ++i ) {
		entity.shaderParms[ i ] = 1;
		view.shaderParms[ i ]	= 1;
	}
	if ( portraitHandle < 0 ) {
		portraitHandle = portraitWorld->AddEntityDef( &entity );
	} else {
		portraitWorld->UpdateEntityDef( portraitHandle, &entity );
	}
	const float ratio = ( 640.0f * Max( 1, renderSystem->GetScreenHeight( ) ) ) /
						( 480.0f * Max( 1, renderSystem->GetScreenWidth( ) ) );
	view.x			  = 320 + ( rect.x - 320 ) * Min( 1.0f, ratio );
	view.y			  = 240 + ( Max( 316.0f, rect.y ) - 240 ) * Min( 1.0f, 1.0f / ratio );
	view.width		  = rect.z * Min( 1.0f, ratio );
	view.height		  = ( rect.w + rect.y - Max( 316.0f, rect.y ) ) * Min( 1.0f, 1.0f / ratio );
	view.fov_x		  = 10;
	view.fov_y		  = 10;
	view.fov_y *= ( rect.w + rect.y - Max( 316.0f, rect.y ) ) / rect.w;
	view.vieworg = portraitCamera;
	view.viewaxis.Identity( );
	view.time = gameLocal.time;
	portraitWorld->PushMarkedDefs( );
	portraitWorld->RenderScene( &view, RF_NO_GUI | RF_INDEPENDENT_VIEW );
}

void Picture( const idVec4 &r, const char *path, const idVec4 &tint = colorWhite ) {
	if ( path[ 0 ] && r.z > 0 && r.w > 0 ) {
		renderSystem->SetColor( tint );
		MenuQuad( r.x, r.y, r.z, r.w, 0, 0, 1, 1, declManager->FindMaterial( path ) );
	}
}

const char *Localized( const idDict &dict, const char *key ) {
	return common->GetLocalizedString( dict.GetString( key ) );
}

struct menuGlyph_t {
	float  width;
	float  height;
	float  advance;
	float  offset;
	float  baseline;
	idVec4 uv;
};

// The Academy atlas is byte indexed. Keep ASCII on the original artwork,
// but let the HUD shape and wrap an entire UTF-8 run in the language font.
bool DrawLocalizedMenuText( const idVec4 &r, const char *text, const idVec4 &color, float scale, bool centered,
							bool paragraph, bool nativeOnly = false ) {
	const char *p = text;
	while ( *p && byte( *p ) < 128 ) {
		++p;
	}
	if ( !*p && !nativeOnly ) {
		return false;
	}
	if ( r.z <= 0 || r.w <= 0 ) {
		return true;
	}

	idList<uiHudPrimitive_t> glyphs;
	idBounds				 bounds;
	// Capture with enough vertical room to measure every line before fitting
	// the paragraph. Otherwise the last lines can disappear at the clip edge.
	for ( ;; ) {
		uiManager->BuildHudText( text, 0.3f * scale, paragraph ? r.z : 2048.0f, 2048.0f, glyphs );
		if ( !glyphs.Num( ) ) {
			return true;
		}
		bounds.Clear( );
		for ( int i = 0; i < glyphs.Num( ); ++i ) {
			for ( int j = 0; j < 4; ++j ) {
				const idVec2 &point = glyphs[ i ].points[ j ];
				bounds.AddPoint( idVec3( point.x, point.y, 0 ) );
			}
		}
		if ( !paragraph || bounds[ 1 ].y - bounds[ 0 ].y <= r.w || scale <= 0.45f ) {
			break;
		}
		scale -= 0.04f;
	}
	const float width  = Max( 1.0f, bounds[ 1 ].x - bounds[ 0 ].x );
	const float height = Max( 1.0f, bounds[ 1 ].y - bounds[ 0 ].y );
	const float fit	   = Min( 1.0f, Min( r.z / width, r.w / height ) );
	const float x	   = r.x + ( centered ? ( r.z - width * fit ) * 0.5f : 0 );
	const float y	   = r.y + ( paragraph ? 0 : ( r.w - height * fit ) * 0.5f );
	renderSystem->SetColor( color );
	for ( int i = 0; i < glyphs.Num( ); ++i ) {
		const uiHudPrimitive_t &glyph = glyphs[ i ];
		const idVec2		   &a	  = glyph.points[ 0 ];
		const idVec2		   &b	  = glyph.points[ 2 ];
		MenuQuad( x + ( a.x - bounds[ 0 ].x ) * fit, y + ( a.y - bounds[ 0 ].y ) * fit, ( b.x - a.x ) * fit,
				  ( b.y - a.y ) * fit, glyph.uv.x, glyph.uv.y, glyph.uv.z, glyph.uv.w, glyph.material );
	}
	return true;
}

// Cache only the glyphs touched by this draw. A decl reload cannot leave old metrics behind.
struct selectionView_t {
	const idDict	 &layout;
	const idDict	 &strings;
	const idDict	 &hud;
	const idDict	 &state;
	const idMaterial *font;
	// All tier, loadout and instruction menus use white focusColor.
	const idVec4	  focusColor	= colorWhite * jkx::MenuFocusPulse( gameLocal.realClientTime );
	bool			  loaded[ 256 ] = { };
	menuGlyph_t		  glyphs[ 256 ];
	idVec4			  faceRect = vec4_zero;
	idStr			  speakerName;
	int				  statisticIndex = 0;

	void Speaker( const idVec4 &rect, const char *name ) {
		if ( !missionMenu ) {
			Portrait( rect, name );
			return;
		}
		// The animated head is an independent view. Queue it until the
		// opaque retained panel has been submitted, below the scanlines.
		faceRect	= rect;
		speakerName = name;
	}

	// The document owns element order, typography and canvas fitting.
	// Keep selection and the animated rectangles with the campaign so
	// pointer tests and retained paint consume the same retail controls.
	void Publish( const char *slot, const idVec4 &r, const idVec4 &tint ) const {
		missionSlots.Append( va( "%s_visible", slot ) );
		missionMenu->SetStateBool( missionSlots[ missionSlots.Num( ) - 1 ], true );
		const char *const axes[]	 = { "x", "y", "w", "h" };
		const char *const channels[] = { "r", "g", "b", "a" };
		for ( int i = 0; i < 4; ++i ) {
			missionMenu->SetStateFloat( va( "%s_%s", slot, axes[ i ] ), r[ i ] );
			missionMenu->SetStateFloat( va( "%s_%s", slot, channels[ i ] ), tint[ i ] );
		}
	}

	void Image( const idStr &slot, const idVec4 &r, const char *path, const idVec4 &tint = colorWhite ) const {
		if ( !missionMenu ) {
			Picture( r, path, tint );
		} else if ( *path && r.z > 0 && r.w > 0 ) {
			// The galaxy and scanline transforms live in the document. Focus
			// strips retain the four independently scrolling shader stages.
			const idMaterial *material = declManager->FindMaterial( path, false );
			if ( !material || material->GetState( ) == DS_DEFAULTED ) {
				return;
			}
			const char *image = material->ImageName( );
			if ( !image || !idStr::Icmp( image, "_scratch" ) ) {
				return;
			}
			const bool focus = slot == "glow" || slot == "helpGlow";
			missionMenu->SetStateString( slot + "_image", focus ? va( "q4-decl/%s", path ) : image );
			Publish( slot, r, tint );
		}
	}

	void Layer( const char *slot, const idStr &key, const idVec4 &tint = colorWhite ) const {
		Image( slot, layout.GetVec4( key ), layout.GetString( "pic_" + key ), tint );
	}

	void Caption( const idStr &slot, const idVec4 &r, const char *text, const idVec4 &tint, float scale = .8f,
				  bool centered = true ) {
		if ( !missionMenu ) {
			Label( r, text, tint, scale, centered );
		} else if ( *text ) {
			if ( !slot.Icmpn( "line", 4 ) || !slot.Icmpn( "helpLine", 8 ) ) {
				missionMenu->SetStateFloat( slot + "_size", scale * 16 );
			}
			missionMenu->SetStateString( slot + "_text", text );
			Publish( slot, r, tint );
		}
	}

	void Panel( const char *slot, const idVec4 &rect, const idVec4 &color ) const {
		if ( missionMenu ) {
			Publish( slot, rect, color );
		} else {
			Picture( rect, "jk3/selection/panel", color );
		}
	}

	const menuGlyph_t &Glyph( byte ch ) {
		menuGlyph_t &g = glyphs[ ch ];
		if ( !loaded[ ch ] ) {
			// Label can itself be formatting a temporary va() string while measuring glyphs.
			char key[ 16 ];
			idStr::snPrintf( key, sizeof( key ), "glyph_%d", int( ch ) );
			const char *data = layout.GetString( key );
			if ( sscanf( data, "%f %f %f %f %f %f %f %f %f", &g.width, &g.height, &g.advance, &g.offset, &g.baseline,
						 &g.uv.x, &g.uv.y, &g.uv.z, &g.uv.w ) != 9 ) {
				g = menuGlyph_t{ };
				g.uv.Zero( );
			}
			loaded[ ch ] = true;
		}
		return g;
	}

	float Width( const char *text ) {
		float width = 0;
		while ( *text ) {
			width += Glyph( *text++ ).advance;
		}
		return width;
	}

	void Label( const idVec4 &r, const char *text, const idVec4 &color, float scale = 0.8f, bool centered = true ) {
		if ( DrawLocalizedMenuText( r, text, color, scale, centered, false ) ) {
			return;
		}
		const float width = Width( text );
		if ( width <= 0 ) {
			return;
		}
		scale		  = Min( scale, r.z / width );
		float		x = r.x + ( centered ? ( r.z - width * scale ) * 0.5f : 0 );
		const float y = r.y + r.w * 0.5f + 6 * scale;
		renderSystem->SetColor( color );
		while ( *text ) {
			const menuGlyph_t &g = Glyph( *text++ );
			if ( g.width && g.height ) {
				MenuQuad( x + g.offset * scale, y - g.baseline * scale, g.width * scale, g.height * scale, g.uv.x,
						  g.uv.y, g.uv.z, g.uv.w, font );
			}
			x += g.advance * scale;
		}
	}

	// Keep the last complete UTF-8 character when a word itself exceeds
	// the field. Raven reserves the scrollbar and ten pixels even before
	// the first line has been formed.
	void ScrollLines( campaignScroll_t &scroll, float scale, float reserve = 26 ) {
		const float limit = scroll.rect.z - reserve;
		const char *p	  = scroll.text.c_str( );
		scroll.lines.Clear( );
		while ( *p && scroll.lines.Num( ) < 256 ) {
			while ( *p == ' ' ) {
				++p;
			}
			const char *start = p;
			const char *last  = NULL;
			float		width = 0;
			while ( *p && *p != '\n' && *p != '\r' ) {
				const char *ch = p++;
				while ( ( byte( *p ) & 0xc0 ) == 0x80 ) {
					++p;
				}
				if ( byte( *ch ) < 128 ) {
					width += Glyph( *ch ).advance * scale;
				} else {
					// Localized glyphs come from the native HUD font. Measure
					// these only when the text changes, never split a glyph.
					idList<uiHudPrimitive_t> glyph;
					uiManager->BuildHudText( idStr( ch, 0, int( p - ch ) ), 0.3f * scale, 128, 128, glyph );
					width += glyph.Num( ) ? glyph[ 0 ].points[ 2 ].x - glyph[ 0 ].points[ 0 ].x : 0;
				}
				if ( width >= limit && ch != start ) {
					p = last ? last : ch;
					break;
				}
				if ( *ch == ' ' || byte( *ch ) >= 0xe0 ) {
					last = p;
				}
			}
			scroll.lines.Append( idStr( start, 0, int( p - start ) ) );
			if ( *p == '\r' ) {
				++p;
			}
			if ( *p == '\n' ) {
				++p;
			}
		}
	}

	bool ScrollParagraph( const idVec4 &r, const char *text, const idVec4 &color, int spacing, int inset,
						  int firstLine ) {
		if ( r.z <= 26 || r.w < 50 || !text || !*text ) {
			return false;
		}
		campaignScroll_t &scroll = campaignScrolls[ firstLine ? 1 : 0 ];
		const float		  scale	 = Min( 0.78f, spacing / 20.0f );
		if ( scroll.text != text || scroll.rect != r || scroll.range.lineHeight != spacing ) {
			scroll.capture = { };
			scroll.text	   = text;
			scroll.rect	   = r;
			ScrollLines( scroll, scale );
			scroll.range	= jkx::menuScroll_t{ scroll.lines.Num( ), int( r.w ), spacing };
			scroll.start	= 0;
			scroll.dragging = false;
		}
		const int page = state.GetInt( "selection_page" );
		if ( scroll.range.MaxStart( ) ) {
			scroll.page	  = page;
			const float x = r.x + r.z - 17;
			Image( firstLine ? "upArrow2" : "upArrow", idVec4( x, r.y + 1, 16, 16 ),
				   "jk3/saber_menu/scrollbar_arrow_up_a" );
			Image( firstLine ? "scrollTrack2" : "scrollTrack", idVec4( x, r.y + 16, 16, r.w - 31 ),
				   "jk3/saber_menu/scrollbar" );
			Image( firstLine ? "downArrow2" : "downArrow", idVec4( x, r.y + r.w - 17, 16, 16 ),
				   "jk3/saber_menu/scrollbar_arrow_dwn_a" );
			const int cursorY = state.GetInt( "selection_y" ) - int( r.y );
			const int thumb	  = scroll.range.DrawThumb( scroll.start, cursorY, scroll.dragging );
			Image( firstLine ? "scrollThumb2" : "scrollThumb", idVec4( x, r.y + thumb, 16, 16 ),
				   "jk3/saber_menu/scrollbar_thumb" );
		} else if ( page != FORCE && page != WEAPONS ) {
			return false;
		}
		// Keep the loadout inset and line pitch even when all rows fit.
		const int end = Min( scroll.lines.Num( ), scroll.start + scroll.range.Visible( ) );
		for ( int i = scroll.start; i < end; ++i ) {
			const float y = r.y + ( i - scroll.start ) * spacing;
			Caption( va( "line%d", firstLine + i - scroll.start ), idVec4( r.x + 5 + inset, y, r.z - 26, spacing ),
					 scroll.lines[ i ], color, scale, false );
		}
		return true;
	}

	void Paragraph( const idVec4 &r, const char *text, const idVec4 &color, int spacing = 0, int inset = 0,
					int firstLine = 0, bool help = false ) {
		if ( spacing && ScrollParagraph( r, text, color, spacing, inset, firstLine ) ) {
			return;
		}
		if ( missionMenu ) {
			// Fixed story and acknowledgement fields have no scroll gutter.
			// Reuse the UTF-8 break rules and shrink to the authored rectangle.
			// A power's description, rank and tutorial can coexist. Each has
			// independent line breaks and must survive the other two draws.
			static campaignScroll_t bodies[ 3 ] = { };
			static float			scales[ 3 ] = { };
			const int				field		= help ? 2 : firstLine ? 1 : 0;
			campaignScroll_t	   &body		= bodies[ field ];
			float				   &scale		= scales[ field ];
			const int				capacity	= !help && state.GetInt( "selection_page" ) == FORCE ? 8 : 16;
			if ( body.text != text || body.rect != r ) {
				body.rect = r;
				body.text = text;
				scale	  = .78f;
				for ( ;; ) {
					ScrollLines( body, scale, 0 );
					if ( ( body.lines.Num( ) <= capacity && body.lines.Num( ) * 22 * scale <= r.w ) || scale <= .45f ) {
						break;
					}
					scale = Max( .45f, scale - .04f );
				}
			}
			if ( body.lines.Num( ) > capacity && !help && ScrollParagraph( r, text, color, 18, inset, firstLine ) ) {
				return;
			}
			const float height = Min( 22 * Max( scale, .45f ), r.w / Max( 1, body.lines.Num( ) ) );
			for ( int i = 0; i < body.lines.Num( ) && i < capacity; ++i ) {
				Caption( va( help ? "helpLine%d" : "line%d", firstLine + i ),
						 idVec4( r.x, r.y + i * height, r.z, height ), body.lines[ i ], color,
						 Min( Max( scale, .45f ), height / 20 ), false );
			}
			return;
		}
		if ( DrawLocalizedMenuText( r, text, color, 0.78f, false, true ) ) {
			return;
		}
		idStrList lines;
		float	  scale = 0.78f;
		for ( ;; ) {
			lines.Clear( );
			const char *p = text;
			while ( *p ) {
				while ( *p && *p <= ' ' && *p > 0 ) {
					++p;
				}
				const char *start = p;
				const char *space = NULL;
				float		width = 0;
				while ( *p && *p != '\n' && *p != '\r' ) {
					if ( *p == ' ' ) {
						space = p;
					}
					width += Glyph( *p ).advance * scale;
					if ( width > r.z && p != start ) {
						if ( space ) {
							p = space;
						}
						break;
					}
					++p;
				}
				if ( p != start ) {
					lines.Append( idStr( start, 0, int( p - start ) ) );
				}
			}
			if ( lines.Num( ) * 22 * scale <= r.w || scale <= 0.45f ) {
				break;
			}
			scale -= 0.04f;
		}
		const float height = Min( 22 * scale, r.w / Max( 1, lines.Num( ) ) );
		float		y	   = r.y;
		for ( int i = 0; i < lines.Num( ); ++i ) {
			const idStr &line = lines[ i ];
			Label( idVec4( r.x, y, r.z, height ), line, color, Min( scale, height / 20 ), false );
			y += height;
		}
	}

	void Button( const idVec4 &rect, const char *key, bool active, const char *slot = "nextButton" ) {
		if ( active ) {
			Image( "glow", rect, "jk3/hud/player/menu_buttonback" );
		}
		Caption( slot, rect, Localized( strings, key ), active ? focusColor : menuGold );
	}

	void Statistic( const char *label, const char *key, const char *item, const idVec4 &color ) {
		// Saves made on this page before snapshots use the original counters.
		const idStr frozen	= idStr( "selection_stat_" ) + key;
		const int	value	= state.GetInt( frozen, state.GetString( key, "0" ) );
		const idStr heading = Localized( layout, va( "summary_label_%s", label ) );
		const int	index	= statisticIndex++;
		const idStr slot	= va( "stat%d", index );
		idVec4		rect	= layout.GetVec4( va( "summary_%s", item ), "430 215 150 32" );

		if ( !index ) {
			Caption( slot, rect, va( "%s  %d", heading.c_str( ), value ), color );
			return;
		}
		// Item_TextField_Paint places the value eight units beyond the
		// right-aligned caption. Longer translations grow to the left.
		const float anchor = rect.x + ( index <= 5 ? 100 : 150 );
		const float width  = Min( anchor, index <= 5 ? 160.0f : 130.0f );
		rect.x			   = anchor - width;
		rect.z			   = width;
		if ( !missionMenu ) {
			rect.z = Min( width, Width( heading ) * .8f );
			rect.x = anchor - rect.z;
		}
		Caption( slot, rect, heading, color, .8f, false );
		Caption( va( "count%d", index ), idVec4( anchor + 8, rect.y, 52, rect.w ), va( "%d", value ), color, .8f,
				 false );
	}

	void Statistics( const idPlayer &player ) {
		Caption( "title", layout.GetVec4( "summary_complete" ), Localized( layout, "summary_label_MISSION_COMPLETE" ),
				 menuBlue, 1 );
		const idVec4 divider( .403f, .584f, .741f, 1 );
		idVec4		 border = layout.GetVec4( "summary_border" );
		Panel( "saberRule", border, divider );
		border = layout.GetVec4( "summary_border_second", "70 165 500 2" );
		Panel( "forceRule", border, divider );
		Statistic( "ENEMIESKILLED", "enemiesKilled", "killed", menuBlue );
		// A zero authored total hides this line, even if a target fired.
		const int total =
			state.GetInt( "selection_stat_total", gameLocal.world->spawnArgs.GetString( "newTotalSecrets", "0" ) );
		const int found = state.FindKey( "selection_stat_found" ) ? state.GetInt( "selection_stat_found" )
																  : player.inventory.secretAreasDiscovered;
		if ( total ) {
			const idStr title = Localized( layout, "summary_label_SECRETAREAS" );
			const char *of	  = layout.FindKey( "summary_label_SECRETAREAS_OF" )
									? Localized( layout, "summary_label_SECRETAREAS_OF" )
									: "/";
			Caption( "secrets", layout.GetVec4( "summary_secretsfound" ),
					 va( "%s  %d %s %d", title.c_str( ), found, of, total ), menuBlue );
		}
		Caption( "saberUse", layout.GetVec4( "summary_saberuse" ), Localized( layout, "summary_label_LIGHTSABERUSE" ),
				 menuBlue, 1 );
		Statistic( "THROWN", "saberThrownCnt", "saber_thrown", menuBlue );
		Statistic( "BLOCKS", "saberBlocksCnt", "saber_blocks", menuBlue );
		Statistic( "LEGATTACKS", "legAttacksCnt", "leg_attacks", menuBlue );
		Statistic( "ARMATTACKS", "armAttacksCnt", "arm_attacks", menuBlue );
		Statistic( "BODYATTACKS", "torsoAttacksCnt", "body_attacks", menuBlue );
		Caption( "forceUse", layout.GetVec4( "summary_forceuse" ), Localized( layout, "summary_label_FORCEUSE" ),
				 menuBlue, 1 );
		// Both mission summaries name Drain and Grip "grip". The first
		// rectangle belongs to Drain. Grip uses the second declaration.
		const char	*items[] = { "absorb", "heal",		  "mindtrick", "protection", "jump",	"pull",
								 "push",   "sense",		  "speed",	   "defense",	 "offense", "throw",
								 "grip",   "grip_second", "lightning", "rage" };
		const idVec4 neutral( .631f, .631f, .815f, 1 );
		const char *labels[] = { "ABSORB",		"HEAL",		   "MINDTRICK",		  "PROTECTION", "FORCE_JUMP", "PULL",
								 "PUSH",		"FORCE_SENSE", "SPEED",			  "DEFENSE",	"OFFENSE",	  "THROW",
								 "FORCE_DRAIN", "FORCE_GRIP",  "FORCE_LIGHTNING", "RAGE" };
		for ( int i = 0; i < 16; ++i ) {
			Statistic( labels[ i ], va( "forceUsed_%s", summaryPowers[ i ] ), items[ i ],
					   i < 4	? colorBlue
					   : i < 12 ? neutral
								: colorRed );
		}
	}

	void Summary( int page, const idPlayer &player ) {
		const idStr speaker	  = state.GetString( "selection_speaker" );
		const bool	alignment = page == ALIGNMENT;
		Layer( "background", alignment ? "status_background" : "summary_background" );
		if ( alignment ) {
			Caption( "title", layout.GetVec4( "status_allocate_text" ),
					 Localized( layout, "summary_label_CUR_FORCE_ALLOC" ), menuBlue, 1 );
			for ( int i = 0; i < 8; ++i ) {
				const idStr key	  = idStr( "status_" ) + powerItems[ i ];
				const int	level = idMath::ClampInt( 0, 3, state.GetInt( powers[ i ].key ) );
				Image( va( "hex%d", i ), layout.GetVec4( key + "_hexpic" ),
					   va( "jk3/selection/gfx/menus/hex_pattern_%d", level ) );
				Layer( va( "power%d", i ), key + "_iconpic", level ? colorWhite : menuDim );
			}
		} else {
			Statistics( player );
			Layer( "frame", "summary_eyecandy1" );
			Layer( "panel", "summary_botlf" );
		}
		const idVec4 text = layout.GetVec4( alignment ? "status_luke_neutral" : "goto_story1text" );
		Paragraph( text, Localized( layout, state.GetString( "selection_line" ) ), colorWhite, page == STORY ? 18 : 0,
				   2 );
		const idStr face = alignment ? va( "status_%s_face", speaker.c_str( ) )
									 : va( "summary_%s", speaker == "protocol" ? "prot" : speaker.c_str( ) );
		Speaker( layout.GetVec4( face ), speaker );
		const int progress = state.GetInt( "selection_story" ) % 6;
		idVec4	  primary  = SummaryButton( layout, state, page, 0 );
		// ingameGotoTier uses a left inset. The victory and Force status
		// pages anchor their actions to the right edge, without a glow.
		if ( page == STORY && progress == 1 && !state.FindKey( "selection_interlude" ) ) {
			primary.x += 8;
			primary.z -= 8;
			Caption( "primaryLeft", primary, Localized( layout, "OKAY" ), focusColor, .7f, false );
			return;
		}
		const bool choice = page == STORY && progress == 5;
		const int  cursor = state.GetInt( "selection_cursor" );
		if ( choice ) {
			idVec4 other = SummaryButton( layout, state, page, 1 );
			other.x += 5;
			other.z -= 5;
			Caption( "primaryLeft", other, Localized( strings, "menu_RETURN_TO_ACADEMY" ),
					 cursor == 1 ? focusColor : colorWhite, .7f, false );
		}
		const char *label = alignment || page == VICTORY ? Localized( layout, "summary_label_CONTINUE" )
							: choice					 ? Localized( layout, "summary_label_NEXT_MISSION" )
							: !progress					 ? Localized( strings, "menu_RETURN_TO_ACADEMY" )
														 : Localized( layout, "OKAY" );
		if ( !missionMenu ) {
			const float width = Min( primary.z, Width( label ) * .7f );
			primary.x += primary.z - width;
			primary.z = width;
		}
		Caption( "primary", primary, label, choice && cursor == 1 ? colorWhite : focusColor, .7f, false );
	}

	void Help( int page ) {
		const bool focused = state.GetInt( "selection_cursor" ) == Rows( state );
		Caption( "helpButton", HelpButton( layout, page ), Localized( layout, "HELP" ), focused ? focusColor : menuGold,
				 1, false );
		if ( !state.GetBool( "selection_help" ) ) {
			return;
		}
		if ( !missionMenu ) {
			renderSystem->FlushGui( );
		}
		idVec4 window = HelpRect( layout, page, "window" );
		Panel( "helpOuter", window, idVec4( 0.388f, 0.396f, 0.925f, 1 ) );
		window.x += 5;
		window.y += 5;
		window.z -= 10;
		window.w -= 10;
		Panel( "helpInner", window, idVec4( 0.015f, 0.015f, 0.229f, 1 ) );
		if ( !missionMenu ) {
			renderSystem->FlushGui( );
		}
		Caption( "helpTitle", HelpRect( layout, page, "instruction_title" ), Localized( layout, "HELP" ), menuGold );
		idVec4		 body = HelpRect( layout, page, "instruction_text" );
		const idVec4 done = HelpRect( layout, page, "inst_done_button" );
		body.w			  = Min( body.w, done.y - body.y - 5 );
		Paragraph( body, Localized( layout, page == FORCE ? "FORCE_UPGRADE_HELP" : "WEAPON_SELECTION_HELP" ),
				   colorWhite, 0, 0, 0, true );
		const bool doneFocus = !state.GetBool( "selection_pointer" ) ||
							   Hit( done, state.GetInt( "selection_x" ), state.GetInt( "selection_y" ) );
		if ( doneFocus ) {
			// Script_SetItemRect writes window.rect in screen space, even for the popup.
			Image( "helpGlow",
				   layout.GetVec4( page == FORCE ? "glow_forcehelp_inst_done_button"
												 : "glow_weaponhelp_inst_done_button" ),
				   "jk3/hud/player/menu_buttonback" );
		}
		Caption( "helpDone", done, Localized( layout, "OKAY" ), doneFocus ? focusColor : menuGold );
	}

	void PlanetLabel( const idStr &group, int index, const char *name, float progress ) {
		const idStr row = group + va( "miss%d", index + 1 );
		if ( layout.FindKey( "planet_from_" + row ) && layout.FindKey( "planet_to_" + row ) ) {
			const idVec4 from = layout.GetVec4( "planet_from_" + row );
			const idVec4 to	  = layout.GetVec4( "planet_to_" + row );
			idVec4		 rect = from + ( to - from ) * progress;
			// The autowrapped planet_name has a left text inset, and draws
			// its first line at the top even in tier three's tall window.
			rect.x += 8;
			rect.y -= 1;
			rect.w = 20;
			Caption( "planet", rect, Localized( layout, name ), menuBlue, .8f, false );
		} else if ( progress == 0 ) {
			const idVec4 pos = layout.GetVec4( group + va( "loc_but%02d_on", index + 1 ) );
			Caption( "planet",
					 idVec4( idMath::ClampFloat( 24, 450, pos.x + pos.z * 0.5f - 80 ), pos.y + pos.w, 160, 20 ),
					 Localized( layout, name ), menuBlue );
		} else {
			Caption( "planet", idVec4( 192, 250, 256, 20 ), Localized( layout, name ), menuBlue );
		}
	}

	void Missions( int page, int cursor ) {
		const int	tier  = state.GetInt( "selection_tier" );
		const idStr group = va( "tier%d_", tier + 1 );
		Layer( "background", group + "background" );
		const idVec4 grid = layout.GetVec4( group + "eyecandy1" );
		Image( "grid", grid, "jk3/selection/gfx/menus/mission_bottomleft_galax2" );
		Image( "trim", grid, "jk3/selection/gfx/menus/mission_bottomleft_galax1" );
		Layer( "frame", group + "eyecandy1" );
		Layer( "panel", group + "botlf" );
		const int	hover	  = state.GetBool( "selection_pointer" ) ? state.GetInt( "selection_hover", "-1" ) : cursor;
		const int	index	  = page == MISSIONS ? hover : state.GetInt( "selection_mission" );
		const idStr rowKey	  = group + va( "miss%d", state.GetInt( "selection_mission" ) + 1 );
		const char *planets[] = { "tatooine",  "tatooine", "bakura",  "blenjeel",  "core",
								  "narkreeta", "zonju",	   "krildor", "coruscant", "dosuun",
								  "chandrila", "tanaab",   "yalara",  "byss",	   "ordman" };
		const char *names[]	  = { "TATOOINE",	"TATOOINE", "BAKURA",	"BLENJEEL",	 "CORELLIA",
								  "NAR_KREETA", "ZONJU_V",	"KRIL_DOR", "CORUSCANT", "DOSUUN",
								  "CHANDRILA",	"TANAAB",	"YALARA",	"BYSS",		 "ORD_MANTELL" };
		const int	location  = tier * 5 + idMath::ClampInt( 0, 4, index );
		const int	zoom	  = state.GetInt( "selection_zoom", "-1" );
		const bool	overview  = page == MISSIONS;
		const bool	zooming	  = !overview && !state.GetBool( "selection_return" ) && index >= 0 && index < 5;
		const idStr planet	  = zooming ? layout.GetString( "zoom_item_" + rowKey ) : "";
		int			itemIndex = zooming ? index : -1;
		// Some missions share a transition target. In tier three the action
		// changes the texture on one big_planet item for all five missions.
		for ( int i = 0; i < itemIndex && !planet.IsEmpty( ); ++i ) {
			if ( !planet.Icmp( layout.GetString( va( "zoom_item_%smiss%d", group.c_str( ), i + 1 ) ) ) ) {
				itemIndex = i;
			}
		}
		if ( missionMotion.zoom != zoom || gameLocal.time < missionMotion.last ) {
			missionMotion		  = missionMotion_t( );
			missionMotion.zoom	  = zoom;
			const int	elapsed	  = zoom < 0 ? 500 : gameLocal.time - zoom;
			const float fade	  = jkx::MissionStepJK3( elapsed, 25, 20 );
			const float markers	  = jkx::MissionStepJK3( elapsed, 20, 25 );
			missionMotion.galaxy  = jkx::menuTransition_t( overview ? fade : 1 - fade );
			missionMotion.markers = jkx::menuTransition_t( overview ? markers : 1 - markers );
			if ( zooming ) {
				missionMotion.planets.items[ itemIndex ] =
					jkx::menuTransition_t( jkx::MissionStepJK3( elapsed, 10, 15 ) );
			}
			missionMotion.caption = jkx::menuTransition_t( jkx::MissionStepJK3( elapsed, 20, 15 ) );
		}
		missionMotion.last		  = gameLocal.time;
		const int	 now		  = Sys_Milliseconds( );
		const float	 fraction	  = missionMotion.galaxy.Paint( now, overview ? 1 : 0, 25, 20, .05f );
		const float	 markerSize	  = missionMotion.markers.Paint( now, overview ? 1 : 0, 20, 25 );
		const float	 zoomProgress = missionMotion.planets.Paint( now, itemIndex );
		const idVec4 tint( 1, 1, 1, fraction );
		if ( fraction > 0 ) {
			Layer( "stars", group + "starfield", tint );
		}
		if ( fraction < 1 ) {
			Layer( "closeStars", group + "stars_close", idVec4( 1, 1, 1, 1 - fraction ) );
		}
		// The fading galaxy and its shrinking markers overlay the growing
		// planet in all three mission menus, including the first zoom frame.
		if ( zooming ) {
			const idVec4 from = !planet.IsEmpty( ) ? layout.GetVec4( planet ) : idVec4( 320, 148, 0, 0 );
			const idVec4 to = !planet.IsEmpty( ) ? layout.GetVec4( "zoom_to_" + rowKey ) : idVec4( 192, 20, 256, 256 );
			Image( "planetFrame", from + ( to - from ) * zoomProgress,
				   layout.GetString( va( "planet_%s_%d", planets[ location ], jkx::MissionPlanetFrameJK3SP( now ) ) ) );
		}
		if ( fraction > 0 ) {
			Layer( "galaxy", group + "galaxy", tint );
		}
		if ( markerSize > 0 ) {
			for ( int i = 0; i < 5; ++i ) {
				if ( page == MISSIONS && i == hover ) {
					continue;
				}
				const idStr	 item	= va( "loc_but%02d_off", i + 1 );
				const idStr	 marker = group + item;
				const idVec4 start	= layout.GetVec4( marker );
				const idStr	 target = "collapse_" + rowKey + "_" + item;
				const idVec4 end = layout.FindKey( target )
									   ? layout.GetVec4( target )
									   : idVec4( start.x + int( start.z * .5f ), start.y + int( start.w * .5f ), 0, 0 );
				const idVec4 r	 = end + ( start - end ) * markerSize;
				const controlState_t control = ControlState( layout, state, marker );
				if ( control == CONTROL_HIDDEN ) {
					continue;
				}
				const bool done = control == CONTROL_DISABLED;
				Image( va( "marker%d", i ), r, layout.GetString( "pic_" + marker ), done ? menuDim : colorWhite );
			}
		}
		if ( page == MISSIONS ) {
			Caption( "title", layout.GetVec4( group + "map_title" ), Localized( layout, "GALACTIC_MAP" ), menuBlue, 1 );
			Caption( "heading", layout.GetVec4( group + "missions_title", "10 305 400 20" ),
					 Localized( strings, "menu_MISSIONS" ), menuBlue, 1 );
			const unsigned int available = EnabledRows( state, page );
			for ( int i = 0; i < Rows( state ); ++i ) {
				const idStr name = va( "miss%d", i + 1 );
				if ( i < 5 && ( ControlState( layout, state, group + name ) == CONTROL_HIDDEN ||
								!TierItemVisible( layout, state, page, name ) ) ) {
					continue;
				}
				const bool returning = i == 5;
				const int  row		 = tier * 5 + Min( 4, i );
				const bool done		 = !returning && !( available & ( 1u << i ) );
				idVec4	   r = returning ? idVec4( 52, 443, 290, 19 ) : layout.GetVec4( group + va( "miss%d", i + 1 ) );
				if ( hover == i && !done ) {
					const idStr glow = va( "glow_tier%d_miss%d", tier + 1, i + 1 );
					Image( "glow", layout.FindKey( glow ) ? layout.GetVec4( glow ) : idVec4( 20, r.y - 2, 380, 22 ),
						   "jk3/hud/player/menu_buttonback" );
				}
				r.x += 8;
				const char *label = returning ? "menu_RETURN_TO_ACADEMY" : va( "menu_%s", missions[ row ].label );
				Caption( va( "row%d", i ), r, Localized( strings, label ),
						 done		   ? menuDim
						 : cursor == i ? focusColor
									   : menuGold,
						 0.7f, false );
			}
			if ( index >= 0 && index < 5 ) {
				const idStr marker = group + va( "loc_but%02d_on", index + 1 );
				if ( ControlState( layout, state, marker ) == CONTROL_ACTIVE ) {
					Layer( "activeMarker", marker );
				}
				PlanetLabel( group, index, names[ location ], 0 );
			}
		} else {
			if ( zooming ) {
				PlanetLabel( group, index, names[ location ], missionMotion.caption.Paint( now, 1, 20, 15 ) );
			}
			if ( page == ACKNOWLEDGMENT ) {
				const idStr speaker = layout.GetString( va( "speaker_%s", state.GetString( "selection_map" ) ) );
				Speaker( layout.GetVec4( group + ( speaker == "protocol" ? "prot" : speaker.c_str( ) ) ), speaker );
				const idStr text = group + ( tier == 2 ? "accept_text" : va( "accept%dtext", index + 1 ) );
				Paragraph( layout.GetVec4( text ),
						   Localized( layout, va( "accept_%s", state.GetString( "selection_map" ) ) ), colorWhite,
						   tier == 1 || ( tier == 0 && index == 0 ) ? 18 : 0, 8 );
				if ( TierItemVisible( layout, state, page, "nextscreen_button" ) ) {
					// All three tiers use a wide, left-aligned text button. Its
					// right edge extends beyond the canvas and it has no glow.
					idVec4 next = layout.GetVec4( group + "nextscreen_button" );
					next.x += 8;
					Caption( "primaryLeft", next, Localized( strings, "menu_NEXT" ),
							 cursor == 0 ? focusColor : menuGold, .7f, false );
				}
				return;
			}
			if ( missionMenu ) {
				Publish( "briefingPanel", layout.GetVec4( group + "briefing_background" ), idVec4( 0, 0, .35f, .7f ) );
			}
			Paragraph( layout.GetVec4( group + "briefing_text" ),
					   Localized( strings, va( "briefing_%s", state.GetString( "selection_map" ) ) ), colorWhite, 18,
					   tier == 2 ? 8 : 0 );
			const idStr		   accept	 = group + va( "accbut%d", index + 1 );
			const idStr		   back		 = group + "backbut";
			const idStr		   glow		 = "glow_" + ( cursor ? back : accept );
			const unsigned int available = EnabledRows( state, page );
			if ( hover == cursor && ( available & ( cursor ? 2u : 1u ) ) ) {
				Image( "glow", layout.GetVec4( glow ), "jk3/hud/player/menu_buttonback" );
			}
			if ( available & 2u ) {
				idVec4 button = layout.GetVec4( back );
				button.x += 8;
				Caption( "backLeft", button, Localized( strings, "menu_BACK_CAPS" ), cursor ? focusColor : menuGold,
						 .8f, false );
			}
			if ( available & 1u ) {
				idVec4 button = layout.GetVec4( accept );
				button.x += 8;
				Caption( "primaryLeft", button, Localized( layout, "ACCEPT" ), cursor ? menuGold : focusColor, .7f,
						 false );
			}
		}
	}

	void Force( int cursor ) {
		Layer( "background", "power_background" );
		Caption( "heading", layout.GetVec4( "power_allocate_text" ),
				 Localized( layout, state.GetInt( "selection_power", "-1" ) >= 0 ? "ALLOCATED_FP" : "ALLOCATE_FP" ),
				 colorWhite );
		const char *coreNames[] = { "JUMP",	 "PULL",		  "PUSH",		   "SENSE",
									"SPEED", "SABER_DEFENSE", "SABER_OFFENSE", "SABER_THROW" };
		const int	preview		= state.GetInt( "selection_preview", "-1" );
		const int	hover		= state.GetInt( "selection_hover", "-1" );
		const char *core[] = { "force_jump_level",	"force_pull_level", "force_push_level", "force_sight_level",
							   "force_speed_level", "saber_defense",	"saber_offense",	"saber_throw" };
		for ( int i = 0; i < 16; ++i ) {
			const idStr	 key	 = idStr( "power_" ) + powerItems[ i ];
			const bool	 pending = state.GetInt( "selection_power", "-1" ) == i;
			const int	 level	 = state.GetInt( i < 8 ? powers[ i ].key : core[ i - 8 ] );
			const int	 rank	 = jkx::CampaignLevelJK3SP( level, pending );
			const idVec4 r		 = layout.GetVec4( key + "_hexpic" );
			const bool	 focus	 = pending || ( preview >= 0 ? i == hover : i < 8 && i == cursor );
			const idVec4 tint	 = focus ? colorWhite : idVec4( 0.65f, 0.65f, 0.65f, 1 );
			Image( va( "hex%d", i ), r, va( "jk3/selection/gfx/menus/hex_pattern_%d%s", rank, pending ? "_gold" : "" ),
				   tint );
			Layer( va( "power%d", i ), key + "_iconpic", tint );
			if ( preview >= 0 ? i == preview : focus ) {
				Image( "preview", layout.GetVec4( "power_force_icon" ), layout.GetString( "pic_" + key + "_iconpic" ) );
				const char	 *power		   = i >= 8 ? coreNames[ i - 8 ] : i == 1 ? "MIND_TRICK" : powerItems[ i ];
				const idDict &descriptions = i >= 8 ? hud : layout;
				Paragraph( layout.GetVec4( "power_force_desc" ),
						   Localized( descriptions, va( "FORCE_%s_DESC", power ) ), colorWhite, 14 );
				if ( rank > 0 ) {
					Paragraph( layout.GetVec4( key + va( "_level%ddesc", rank ) ),
							   Localized( descriptions, va( "FORCE_%s_LVL%d_DESC", power, rank ) ), colorWhite, 13, 0,
							   8 );
				}
			}
		}
		Button( selectionBack, "menu_BACK_CAPS", cursor == 9, "backButton" );
		// WINDOW_INACTIVE suppresses interaction, but Item_TextColor
		// still paints the destination in the menu's disabled colour.
		const bool allocated = state.GetInt( "selection_power", "-1" ) >= 0;
		Caption( "nextButton", layout.GetVec4( "power_weaponbutton" ), Localized( strings, "menu_WEAPONS" ),
				 !allocated	   ? menuInactive
				 : cursor == 8 ? focusColor
							   : menuGold,
				 1, false );
	}

	void Weapons( int page, int cursor ) {
		Layer( "background", "weapon_background" );
		const bool				confirm = page == CONFIRM;
		const int				preview = state.GetInt( "selection_preview", "-1" );
		const int				hover	= state.GetInt( "selection_hover", "-1" );
		const int	bits	= state.GetInt( "selection_weapons" );
		const char *slots[] = { "weapon_chosenweapon1", "weapon_chosenweapon2", "weapon_chosenthrowweapon" };
		const jkx::loadoutJK3_t loadout = Loadout( state );
		const int				story	= state.GetInt( "selection_story" );
		// UI_AddWeaponSelection changes the hex colour. The large
		// inventory icon and the chosen slot have independent hover art.
		for ( int slot = 0; slot < 3; ++slot ) {
			Layer( va( "hex%d", 13 + slot ), idStr( slots[ slot ] ) + "_hex_background",
				   slot == 2 ? colorBlue : colorGreen );
		}
		for ( int i = 0; i < 13; ++i ) {
			const controlState_t control = i < 11 ? WeaponControl( &layout, state, i ) : CONTROL_ACTIVE;
			if ( control == CONTROL_HIDDEN ) {
				continue;
			}
			const idStr key		 = idStr( "weapon_" ) + weaponItems[ i ];
			const bool	selected = i < 11 && ( bits & ( 1 << i ) );
			const bool	focus =
				control == CONTROL_ACTIVE && !confirm && ( preview >= 0 ? i == hover : i < 11 && cursor == i );
			const int	slot		= selected ? loadout.Slot( i ) : -1;
			const bool	chosenFocus = focus && slot >= 0 && state.GetBool( "selection_pointer" ) &&
									  Hit( layout.GetVec4( idStr( slots[ slot ] ) + "_button" ),
										   state.GetInt( "selection_x" ), state.GetInt( "selection_y" ) );
			const idStr hex			= key + "_hex_background";
			if ( ControlState( layout, state, hex ) != CONTROL_HIDDEN ) {
				idVec4 tint = i >= 11 ? colorCyan : i >= 8 ? colorBlue : colorGreen;
				if ( !selected && i < 11 ) {
					tint.ToVec3( ) *= .5f;
				}
				Layer( va( "hex%d", i ), hex, tint );
			}
			const idStr icon = key + ( focus && !chosenFocus ? "_icon_lit" : "_icon" );
			if ( ControlState( layout, state, icon ) != CONTROL_HIDDEN ) {
				Layer( va( "power%d", i ), icon, control == CONTROL_DISABLED ? menuDim : colorWhite );
			}
			if ( slot >= 0 ) {
				Image( va( "power%d", 13 + slot ), layout.GetVec4( idStr( slots[ slot ] ) + "_icon" ),
					   layout.GetString( "pic_" + key + ( chosenFocus ? "_icon_lit" : "_icon" ) ) );
			}
			if ( !confirm && ( preview >= 0 ? i == preview : focus ) ) {
				const int weapon = i >= 11 ? i - 11 : i + 2;
				Image( "preview", layout.GetVec4( "weapon_weapon_icon" ), layout.GetString( "pic_" + key + "_icon" ) );
				Paragraph( layout.GetVec4( "weapon_weapon_desc" ),
						   Localized( hud, academyWeapons[ weapon ].description ), colorWhite, 16, 8 );
			}
		}
		Layer( "hex16", "weapon_chosensaber_hex_background", colorCyan );
		Layer( "hex17", "weapon_chosenblaster_hex_background", colorCyan );
		Layer( "power16", "weapon_chosen_sabericon" );
		Layer( "power17", "weapon_chosen_blastericon" );
		const bool ready = loadout.Complete( story, bits );
		Caption( "heading", layout.GetVec4( "weapon_choose_weapons_text" ), Localized( layout, "CHOOSEWEAPONS" ),
				 colorWhite );
		if ( confirm ) {
			const char *map = state.GetString( "selection_map" );
			for ( const option_t &mission : missions ) {
				if ( !idStr::Icmp( mission.key, map ) ) {
					Caption( "title", idVec4( 56, 192, 528, 24 ), Localized( strings, va( "menu_%s", mission.label ) ),
							 menuGold, 1 );
				}
			}
			Paragraph( idVec4( 50, 220, 540, 116 ), Localized( strings, va( "briefing_%s", map ) ), colorWhite );
		}
		Button( confirm ? layout.GetVec4( "weapon_backbut" ) : selectionBack, "menu_BACK_CAPS",
				cursor == ( confirm ? 1 : 12 ), "backButton" );
		const idVec4 launch = LaunchButton( layout, state );
		if ( launch.z > 0 ) {
			const bool active = cursor == ( confirm ? 0 : 11 );
			Caption( "nextButton", launch, Localized( strings, confirm ? "menu_BEGIN_MISSION" : "menu_NEXT" ),
					 !ready	  ? menuInactive
					 : active ? focusColor
							  : menuGold,
					 1, false );
		}
	}
};
}

void jkxCampaign::FreePortrait( ) {
	if ( portraitWorld ) {
		renderSystem->FreeRenderWorld( portraitWorld );
		portraitWorld = NULL;
	}
	delete portraitAnimator;
	portraitAnimator = NULL;
	portraitName.Clear( );
}

void jkxCampaign::StyleDescription( const char *text ) {
	DrawLocalizedMenuText( idVec4( 130, 162, 392, 60 ), text, colorWhite, .78f, false, true, true );
}

void jkxCampaign::Draw( const idPlayer &player ) {
	for ( campaignScroll_t &field : campaignScrolls ) {
		field.page = CLOSED;
	}
	const idDict &state = player.spawnArgs;
	const int	  page	= state.GetInt( "selection_page" );
	const bool	  retained =
		page && gameLocal.CampaignTitle( ) == jkx::GAME_JK3 && cvarSystem->GetCVarBool( "ui_retained" );
	// Returning to the academy uses the galaxy's confirmation controls.
	const bool loadout =
		( page == FORCE || page == WEAPONS || page == CONFIRM ) && !state.GetBool( "selection_return" );
	const char *document = loadout ? "guis/hud/mission_loadout.rui" : "guis/hud/mission_select.rui";
	if ( !retained || ( missionMenu && idStr::Icmp( missionMenu->Name( ), document ) ) ) {
		CloseMissionMenu( );
	}
	if ( portraitAnimator && page < ACKNOWLEDGMENT ) {
		FreePortrait( );
	}
	if ( !page || gameLocal.CampaignTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	const idDict *strings = gameLocal.FindEntityDefDict( "jk3_presentation", false );
	const idDict *hud	  = gameLocal.FindEntityDefDict( "academy_classic", false );
	const idDict *layout  = gameLocal.FindEntityDefDict( "academy_selection", false );
	if ( !strings || !hud || !layout ) {
		return;
	}
	if ( retained && !missionMenu ) {
		missionMenu = uiManager->FindGui( document, true, true );
	}
	if ( missionMenu ) {
		// Mouse exit, completed missions and the optional return row
		// can all remove elements without closing the tier.
		missionMenu->SetStateBool( "foreground", false );
		for ( int i = 0; i < missionSlots.Num( ); ++i ) {
			missionMenu->SetStateBool( missionSlots[ i ], false );
		}
		missionSlots.SetNum( 0, false );
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( !missionMenu ) {
		renderSystem->SetColor( colorBlack );
		renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1, declManager->FindMaterial( "_white" ) );
	}
	selectionView_t view{ *layout, *strings, *hud, state, declManager->FindMaterial( "jk3/selection/fonts/ergoec" ) };
	const int		cursor = state.GetInt( "selection_cursor" );
	if ( page >= VICTORY ) {
		view.Summary( page, player );
	} else if ( page == MISSIONS || page == ACKNOWLEDGMENT || page == BRIEFING ||
				state.GetBool( "selection_return" ) ) {
		view.Missions( page, cursor );
	} else if ( page == FORCE ) {
		view.Force( cursor );
	} else {
		view.Weapons( page, cursor );
	}
	if ( page == FORCE || page == WEAPONS ) {
		view.Help( page );
	}
	if ( !view.speakerName.IsEmpty( ) ) {
		missionMenu->StateChanged( gameLocal.time );
		missionMenu->Redraw( gameLocal.time );
		renderSystem->FlushGui( );
		Portrait( view.faceRect, view.speakerName );
		// Keep the real portrait between the opaque menu and the moving
		// scanlines. The second pass only submits the transparent overlay.
		missionMenu->SetStateBool( "foreground", true );
	}
	view.Image( "scanlines", idVec4( 0, 0, 640, 640 ), "jk3/classic/scanlines" );
	if ( state.GetBool( "selection_failed" ) ) {
		view.Caption( "failure", idVec4( 20, 423, 600, 20 ), common->GetLocalizedString( "#str_41105" ), colorRed );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	if ( missionMenu ) {
		missionMenu->StateChanged( gameLocal.time );
		missionMenu->Redraw( gameLocal.time );
	}
	if ( state.GetBool( "selection_pointer" ) ) {
		jkx::DrawMenuCursor( true, false, state.GetInt( "selection_x" ), state.GetInt( "selection_y" ), true );
	}
}

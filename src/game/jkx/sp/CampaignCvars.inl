#include "CampaignCvars.h"
#include "../jk3sp/script/Prisoner.h"

namespace jkx {

namespace {
idCVar cg_missionstatusscreen( "cg_missionstatusscreen", "0", CVAR_GAME | CVAR_BOOL | CVAR_ROM,
							   "Show Outcast mission statistics on the next loading screen" );
idCVar ui_prisonerobj_currtotal( prisonerCurrentJK3, "0", CVAR_GAME | CVAR_ROM, "current prisoner objective progress" );
idCVar ui_prisonerobj_maxtotal( prisonerMaximumJK3, "0", CVAR_GAME | CVAR_ROM, "prisoner objective goal" );

struct saberPreference_t {
	const char *name;
	int			flags;
	idStr		beforeAcademy;
	idStr		academy;
};

saberPreference_t saberPreferences[] = { { "g_saberAutoBlocking" },
										 { "g_saberAutoAim" },
										 { "g_saberMoveSpeed" },
										 { "g_saberAnimSpeed" },
										 { "g_saberRealisticCombat" } };

gameTitle_t activeTitle = TITLE_UNSET;
int			gravityFlags;
int			speedFlags;

// Keep type, range and modification tracking on the registered variable.
// In particular, realistic combat is serverinfo only outside campaign play.
void SetCampaignFlags( idCVar &setting, int flags ) {
	const cvarFlags_t mask = static_cast<cvarFlags_t>( CVAR_ARCHIVE | CVAR_CHEAT | CVAR_SERVERINFO | CVAR_ROM );
	setting.RemoveFlag( mask );
	setting.SetFlag( static_cast<cvarFlags_t>( flags & mask ) );
}
}

// The engine rewrites the complete archive even while Academy temporarily
// excludes the saber controls. A saved seta or an explicit +set (including
// the default value) takes precedence. Only before static registration can
// we distinguish an absent setting from a deliberate choice of its default.
void RestoreSaberPreferencesSP( ) {
	for ( const saberPreference_t &entry : saberPreferences ) {
		const idCVar *saved = cvarSystem->Find( va( "jk2_%s", entry.name ) );
		if ( saved && ( saved->GetFlags( ) & CVAR_ARCHIVE ) && !cvarSystem->Find( entry.name ) ) {
			cvarSystem->SetCVarString( entry.name, saved->GetString( ) );
		}
	}
}

void MirrorPrisonerTotalsJK3( const idDict *args ) {
	ui_prisonerobj_currtotal.SetString( args ? args->GetString( prisonerCurrentJK3, "0" ) : "0" );
	ui_prisonerobj_maxtotal.SetString( args ? args->GetString( prisonerMaximumJK3, "0" ) : "0" );
}

void SetMissionStatusJK2( bool show ) {
	cg_missionstatusscreen.SetBool( show );
}

static void BeginCampaignCvars( gameTitle_t title ) {
	// Fresh maps and save loads must not inherit the previous exit's HIDEINFO choice.
	SetMissionStatusJK2( false );
	if ( title == GAME_JK3 && gameLocal.world ) {
		MirrorPrisonerTotalsJK3( &gameLocal.world->spawnArgs );
	}
	if ( title == TITLE_UNSET || activeTitle != TITLE_UNSET ) {
		return;
	}
	activeTitle	 = title;
	gravityFlags = g_gravity.GetFlags( );
	// Raven saves world gravity, not a user preference. The world and
	// target_gravity can still use the native, authoritative SetFloat path.
	SetCampaignFlags( g_gravity, CVAR_ROM );
	// Both campaigns protect the base speed. Arena clients instead replay
	// against the value published by the server.
	idCVar &speed = *cvarSystem->Find( "g_speed" );
	speedFlags	  = speed.GetFlags( );
	SetCampaignFlags( speed, CVAR_CHEAT );
	for ( saberPreference_t &entry : saberPreferences ) {
		idCVar &setting = *cvarSystem->Find( entry.name );
		entry.flags		= setting.GetFlags( );
		if ( title == GAME_JK3 ) {
			cvarSystem->SetCVarString( va( "jk2_%s", entry.name ), setting.GetString( ), CVAR_ARCHIVE );
			SetCampaignFlags( setting, CVAR_CHEAT );
			if ( entry.beforeAcademy == setting.GetString( ) && !entry.academy.IsEmpty( ) ) {
				setting.SetString( entry.academy.c_str( ) );
			} else {
				entry.beforeAcademy = setting.GetString( );
			}
		} else {
			SetCampaignFlags( setting, CVAR_ARCHIVE );
		}
	}
}

static void EndCampaignCvars( ) {
	if ( activeTitle == TITLE_UNSET ) {
		return;
	}
	if ( activeTitle == GAME_JK3 ) {
		MirrorPrisonerTotalsJK3( NULL );
	}
	SetCampaignFlags( g_gravity, gravityFlags );
	SetCampaignFlags( *cvarSystem->Find( "g_speed" ), speedFlags );
	for ( saberPreference_t &entry : saberPreferences ) {
		idCVar &setting = *cvarSystem->Find( entry.name );
		if ( activeTitle == GAME_JK3 ) {
			entry.academy = setting.GetString( );
			setting.SetString( entry.beforeAcademy.c_str( ) );
		} else {
			// Speed controls cease to be archived when leaving Outcast.
			cvarSystem->SetCVarString( va( "jk2_%s", entry.name ), setting.GetString( ), CVAR_ARCHIVE );
		}
		SetCampaignFlags( setting, entry.flags );
	}
	activeTitle = TITLE_UNSET;
}

}

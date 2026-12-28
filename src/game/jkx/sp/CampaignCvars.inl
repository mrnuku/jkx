// Copyright (C) 2026 JKX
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
	const char *initial;
	int			flags;
	idStr		beforeAcademy;
	idStr		academy;
	bool		savedNoReset;
};

saberPreference_t saberPreferences[] = { { "g_saberAutoBlocking", "1" },
										 { "g_saberAutoAim", "1" },
										 { "g_saberMoveSpeed", "1" },
										 { "g_saberAnimSpeed", "1" },
										 { "g_saberRealisticCombat", "0" } };

gameTitle_t activeTitle = TITLE_UNSET;
int			gravityFlags;
int			speedFlags;
int			skillFlags;

// Both G_InitCvars tables archive the menu selection. Only Academy protects
// it on cvar_restart. Outcast uses USERINFO merely to serialize it, which
// the native save already handles via g_skill.Selected().
constexpr int CampaignSkillFlags( gameTitle_t title ) {
	return title == GAME_JK3 ? CVAR_ARCHIVE | CVAR_NORESET : CVAR_ARCHIVE;
}

static_assert( CampaignSkillFlags( GAME_JK2 ) == CVAR_ARCHIVE );
static_assert( CampaignSkillFlags( GAME_JK3 ) == ( CVAR_ARCHIVE | CVAR_NORESET ) );

// Keep type, range and modification tracking on the registered variable.
// In particular, realistic combat is serverinfo only outside campaign play.
void SetCampaignFlags( idCVar &setting, int flags ) {
	const cvarFlags_t mask = static_cast<cvarFlags_t>( CVAR_ARCHIVE | CVAR_CHEAT | CVAR_SERVERINFO | CVAR_SERVERCHEAT |
													   CVAR_ROM | CVAR_NORESET );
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
	activeTitle = title;
	skillFlags	= g_skill.GetFlags( );
	SetCampaignFlags( g_skill, CampaignSkillFlags( title ) );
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
			// A console restart deletes user-created variables. Keep the
			// inactive campaign's archive intact until we restore it below.
			const idStr	  key		  = va( "jk2_%s", entry.name );
			const idCVar *saved		  = cvarSystem->Find( key );
			const bool	  fromOutcast = entry.beforeAcademy == setting.GetString( ) ||
										( saved && ( saved->GetFlags( ) & CVAR_ARCHIVE ) &&
										  !idStr::Cmp( saved->GetString( ), setting.GetString( ) ) );
			entry.beforeAcademy		  = setting.GetString( );
			entry.savedNoReset		  = saved && ( saved->GetFlags( ) & CVAR_NORESET );
			cvarSystem->SetCVarString( key, setting.GetString( ), CVAR_ARCHIVE | CVAR_NORESET );
			SetCampaignFlags( setting, CVAR_CHEAT );
			// Academy registers fresh cheat defaults even when the previous
			// Outcast map saved a custom speed or realistic combat.
			if ( fromOutcast ) {
				setting.SetString( entry.academy.IsEmpty( ) ? entry.initial : entry.academy.c_str( ) );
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
	SetCampaignFlags( g_skill, skillFlags );
	SetCampaignFlags( g_gravity, gravityFlags );
	SetCampaignFlags( *cvarSystem->Find( "g_speed" ), speedFlags );
	for ( saberPreference_t &entry : saberPreferences ) {
		idCVar &setting = *cvarSystem->Find( entry.name );
		if ( activeTitle == GAME_JK3 ) {
			entry.academy = setting.GetString( );
			setting.SetString( entry.beforeAcademy.c_str( ) );
			idCVar *saved = cvarSystem->Find( va( "jk2_%s", entry.name ) );
			if ( saved && !entry.savedNoReset ) {
				saved->RemoveFlag( CVAR_NORESET );
			}
		} else {
			// An Outcast edit, including an explicit return to the default,
			// must not replace a previously chosen Academy session value.
			entry.beforeAcademy = setting.GetString( );
			// Speed controls cease to be archived when leaving Outcast.
			cvarSystem->SetCVarString( va( "jk2_%s", entry.name ), setting.GetString( ), CVAR_ARCHIVE );
		}
		SetCampaignFlags( setting, entry.flags );
	}
	activeTitle = TITLE_UNSET;
}
}

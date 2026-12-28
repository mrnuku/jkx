// Copyright (C) 2026 JKX
#include "Password.inl"
#include "ServerSettings.h"

namespace jkx {
idCVar g_doWarmup( "g_doWarmup", "0", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT, "Enable Outcast arena warmup" );
idCVar g_warmup( "g_warmup", "20", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE, "Arena warmup duration in seconds" );
idCVar g_allowHighPingDuelist( "g_allowHighPingDuelist", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
							   "Allow high-ping challengers into Academy duels" );
idCVar g_fraglimitVoteCorrection( "g_fraglimitVoteCorrection", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE,
								  "Adjust the frag limit on votes entering or leaving Academy Duel" );

// Both releases announce these two settings. Pickup_Weapon still uses
// the fixed team delay, and no weapon consumes the assigned s_quadFactor.
static idCVar g_weaponTeamRespawn( "g_weaponTeamRespawn", "5", CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT,
								   "Retail team weapon setting, reported only" );
static idCVar g_quadfactor( "g_quadfactor", "3", CVAR_GAME | CVAR_FLOAT | CVAR_NOCHEAT,
							"Retail quad factor, reported only" );

// G_RegisterCvars seeds the modification counts before G_UpdateCvars can
// announce a change. Observe effective settings without consuming the engine's
// modified flags, which still belong to replication and configuration saving.
struct trackedSetting_t {
	const char *name;
	const char *retailName;
	gameTitle_t title;
	const idCVar *variable;
	idStr value;
	settingChangesMP_t changes;

	const char *EffectiveValue( ) const {
		return ( variable->GetFlags( ) & CVAR_MAPLATCH ) ? gameLocal.serverInfo.GetString( name )
														 : variable->GetString( );
	}
};

static void UpdateServerSettings( gameTitle_t title, bool registering ) {
	static trackedSetting_t settings[] = { { "g_debugMelee", NULL, GAME_JK3 },
										   { "g_stepSlideFix", NULL, GAME_JK3 },
										   { "g_noSpecMove", NULL, GAME_JK3 },
										   { "g_ff_objectives" },
										   { "g_jediVmerc", NULL, GAME_JK3 },
										   { "g_autoMapCycle" },
										   { "dmflags" },
										   { "g_privateDuel" },
										   { "g_allowNPC", NULL, GAME_JK3 },
										   { "g_armBreakage", NULL, GAME_JK3 },
										   { "g_saberLocking" },
										   { "g_saberLockFactor", NULL, GAME_JK3 },
										   { "g_saberTraceSaberFirst", NULL, GAME_JK3 },
										   { "d_saberKickTweak", NULL, GAME_JK3 },
										   { "d_saberGhoul2Collision", NULL, GAME_JK3 },
										   { "g_saberBladeFaces", NULL, GAME_JK3 },
										   { "d_saberAlwaysBoxTrace", NULL, GAME_JK3 },
										   { "d_saberBoxTraceSize", NULL, GAME_JK3 },
										   { "d_siegeSeekerNPC", NULL, GAME_JK3 },
										   { "g_locationBasedDamage", NULL, GAME_JK3 },
										   { "g_allowHighPingDuelist", NULL, GAME_JK3 },
										   { "g_logClientInfo", NULL, GAME_JK3 },
										   { "g_saberDamageScale", NULL, GAME_JK3 },
										   { "g_useWhileThrowing", NULL, GAME_JK3 },
										   { "sv_fps", NULL, GAME_JK3 },
										   { "g_forceRegenTime" },
										   { "g_spawnInvulnerability" },
										   { "g_forcePowerDisable" },
										   { "si_jkRules" },
										   { "g_maxHolocronCarry" },
										   { "g_weaponDisable" },
										   { "g_duelWeaponDisable" },
										   { "g_allowDuelSuicide", NULL, GAME_JK3 },
										   { "g_fraglimitVoteCorrection", NULL, GAME_JK3 },
										   { "si_fragLimit", "fraglimit" },
										   { "duel_fraglimit" },
										   { "si_timeLimit", "timelimit" },
										   { "si_captureLimit", "capturelimit" },
										   { "g_saberInterpolate", NULL, GAME_JK2 },
										   { "d_saberInterpolate", NULL, GAME_JK3 },
										   { "si_teamDamage", "g_friendlyFire" },
										   { "g_friendlySaber" },
										   { "g_warmup" },
										   { "g_doWarmup" },
										   { "g_speed" },
										   { "g_mp_gravity", "g_gravity" },
										   { "g_knockback" },
										   { "g_quadfactor" },
										   { "g_weaponRespawn", "g_weaponrespawn" },
										   { "g_weaponTeamRespawn" },
										   { "g_adaptRespawn", "g_adaptrespawn" },
										   { "g_forcerespawn" },
										   { "g_siegeRespawn", NULL, GAME_JK3 },
										   { "g_inactivity" },
										   { "g_redteam" },
										   { "g_blueteam" },
										   { "g_enableDust" },
										   { "g_enableBreath" },
										   { "g_dismember" },
										   { "g_forceDodge" },
										   { "g_saberDmgVelocityScale", NULL, GAME_JK3 },
										   { "g_saberDmgDelay_Idle", NULL, GAME_JK3 },
										   { "g_saberDmgDelay_Wound", NULL, GAME_JK3 },
										   { "bg_fighterAltControl", NULL, GAME_JK3 },
										   { "g_powerDuelStartHealth", NULL, GAME_JK3 },
										   { "g_powerDuelEndHealth", NULL, GAME_JK3 } };
	for ( trackedSetting_t &setting : settings ) {
		if ( registering ) {
			setting.variable = NULL;
			if ( setting.title == TITLE_UNSET || setting.title == title ) {
				const idCVar *variable = cvarSystem->Find( setting.name );
				if ( variable && ( variable->GetFlags( ) & ( CVAR_STATIC | CVAR_PRIVATE ) ) == CVAR_STATIC ) {
					setting.variable	  = variable;
					setting.value		  = setting.EffectiveValue( );
					setting.changes.count = variable->GetModificationCount( );
				}
			}
			continue;
		}
		if ( !setting.variable || ( setting.variable->GetFlags( ) & CVAR_PRIVATE ) ) {
			continue;
		}
		const bool latched = ( setting.variable->GetFlags( ) & CVAR_MAPLATCH ) != 0;
		if ( !setting.changes.Sample( setting.variable->GetModificationCount( ), latched,
									  latched && setting.value != setting.EffectiveValue( ) ) ) {
			continue;
		}
		// Only the explicitly listed public settings are eligible. Keep
		// team labels on one line and within the reliable print limit.
		const char *name = setting.retailName ? setting.retailName : setting.name;
		setting.value	 = setting.EffectiveValue( );
		char notice[ MAX_PRINT_LEN ];
		idStr::snPrintf( notice, sizeof( notice ), "%s: %s = %s", common->GetLocalizedString( "#str_102047" ), name,
						 setting.value.c_str( ) );
		for ( char *ch = notice; *ch; ++ch ) {
			if ( *ch == '\r' || *ch == '\n' ) {
				*ch = ' ';
			}
		}
		gameLocal.mpGame.PrintMessage( -1, notice );
	}
}
} // namespace jkx

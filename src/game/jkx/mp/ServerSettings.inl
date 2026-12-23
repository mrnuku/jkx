#include "Password.inl"
#include "ServerSettings.h"

namespace jkx {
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
	static trackedSetting_t settings[] = { { "si_fragLimit", "fraglimit" },
										   { "dmflags" },
										   { "si_timeLimit", "timelimit" },
										   { "si_captureLimit", "capturelimit" },
										   { "si_teamDamage", "g_friendlyFire" },
										   { "si_warmup", "g_doWarmup" },
										   { "duel_fraglimit" },
										   { "g_privateDuel" },
										   { "g_forcePowerDisable" },
										   { "g_weaponDisable" },
										   { "g_duelWeaponDisable" },
										   { "g_saberLocking" },
										   { "g_forceRegenTime" },
										   { "g_spawnInvulnerability" },
										   { "g_friendlySaber" },
										   { "g_speed" },
										   { "g_mp_gravity", "g_gravity" },
										   { "g_enableDust" },
										   { "g_enableBreath" },
										   { "g_knockback" },
										   { "g_weaponRespawn" },
										   { "g_weaponTeamRespawn" },
										   { "g_quadfactor" },
										   { "g_forcerespawn" },
										   { "g_adaptRespawn" },
										   { "g_inactivity" },
										   { "g_dismember" },
										   { "g_forceDodge" },
										   { "g_ff_objectives" },
										   { "g_saberInterpolate", NULL, GAME_JK2 },
										   { "g_allowNPC", NULL, GAME_JK3 },
										   { "g_allowDuelSuicide", NULL, GAME_JK3 },
										   { "g_saberDamageScale", NULL, GAME_JK3 },
										   { "g_saberDmgDelay_Idle", NULL, GAME_JK3 },
										   { "g_saberDmgDelay_Wound", NULL, GAME_JK3 },
										   { "g_armBreakage", NULL, GAME_JK3 },
										   { "g_debugMelee", NULL, GAME_JK3 },
										   { "g_locationBasedDamage", NULL, GAME_JK3 },
										   { "g_stepSlideFix", NULL, GAME_JK3 },
										   { "g_noSpecMove", NULL, GAME_JK3 },
										   { "g_powerDuelStartHealth", NULL, GAME_JK3 },
										   { "g_powerDuelEndHealth", NULL, GAME_JK3 },
										   { "g_saberDmgVelocityScale", NULL, GAME_JK3 },
										   { "g_saberLockFactor", NULL, GAME_JK3 },
										   { "g_useWhileThrowing", NULL, GAME_JK3 },
										   { "d_saberKickTweak", NULL, GAME_JK3 } };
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
		// Only named numeric gameplay settings are public. Never echo arbitrary
		// server variables, credentials or user-supplied strings to chat.
		const char *name = setting.retailName ? setting.retailName : setting.name;
		setting.value	 = setting.EffectiveValue( );
		gameLocal.mpGame.PrintMessage( -1, va( "%s: %s = %s", common->GetLocalizedString( "#str_102047" ), name,
											  setting.value.c_str( ) ) );
	}
}
} // namespace jkx

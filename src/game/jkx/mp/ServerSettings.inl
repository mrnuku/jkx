#include "Password.inl"

namespace jkx {
// G_RegisterCvars seeds the modification counts before G_UpdateCvars can
// announce a change. Observe effective settings without consuming the engine's
// modified flags, which still belong to replication and configuration saving.
struct trackedSetting_t {
	const char *name;
	const char *retailName;
	gameTitle_t title;
	const idCVar *variable;
	idStr value;

	const char *EffectiveValue( ) const {
		return ( variable->GetFlags( ) & CVAR_MAPLATCH ) ? gameLocal.serverInfo.GetString( name )
														 : variable->GetString( );
	}
};

static void UpdateServerSettings( gameTitle_t title, bool registering ) {
	static trackedSetting_t settings[] = { { "si_fragLimit", "fraglimit" },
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
										   { "g_knockback" },
										   { "g_weaponRespawn" },
										   { "g_adaptRespawn" },
										   { "g_inactivity" },
										   { "g_dismember" },
										   { "g_forceDodge" },
										   { "g_ff_objectives" },
										   { "g_saberInterpolate", NULL, GAME_JK2 },
										   { "g_allowNPC", NULL, GAME_JK3 },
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
				if ( variable && ( variable->GetFlags( ) & CVAR_STATIC ) ) {
					setting.variable = variable;
					setting.value	 = setting.EffectiveValue( );
				}
			}
			continue;
		}
		if ( !setting.variable || setting.value == setting.EffectiveValue( ) ) {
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

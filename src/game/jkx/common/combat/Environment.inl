// Copyright (C) 2026 JKX
namespace jkx {
static void DrowningSound( idPlayer &player, int damage ) {
	const bool academy = player.GetGameTitle( ) == GAME_JK3;
	const char *title = academy ? "jk3" : "jk2";
	const bool fatal = player.health <= damage;
	const char *cue;
	if ( gameLocal.isMultiplayer ) {
		// In both MP releases the lethal voice event reuses gurp1.
		cue = fatal || ( gameLocal.random.RandomInt( ) & 1 ) ? "gurp1" : "gurp2";
	} else {
		const char *voice = academy ? player.spawnArgs.GetString( "voice_profile" ) : "kyle";
		const char *sample = fatal ? "drown" : jk2::RandomInteger( gameLocal.random, 2 ) ? "gurp2" : "gurp1";
		cue = va( "%s_%s", voice, sample );
	}
	const idSoundShader *shader = declManager->FindSound( va( "%s/movement/%s", title, cue ), false );
	if ( shader ) {
		player.StartSoundShader( shader, gameLocal.isMultiplayer ? SND_CHANNEL_VOICE : SND_CHANNEL_ANY, 0, true, NULL );
	}
}

static void ApplyWorldEffects( idPlayer &player, const worldDamage_t &damage, jkxMultiplayerPlayer *network ) {
	if ( gameLocal.isClient ) {
		return;
	}
	if ( damage.drown ) {
		DrowningSound( player, damage.drown );
		if ( network ) {
			network->SuppressPainMP( gameLocal.time + 200 );
		} else {
			player.SetPainDebounceTime( gameLocal.time + 200 );
		}
		player.Damage( NULL, NULL, vec3_origin, "damage_openq4_drown", damage.drown / 2.0f, INVALID_JOINT );
	}
	if ( damage.lava ) {
		player.Damage( NULL, NULL, vec3_origin, "damage_openq4_lava", damage.lava / 30.0f, INVALID_JOINT );
	}
	if ( damage.slime ) {
		player.Damage( NULL, NULL, vec3_origin, "damage_openq4_slime", damage.slime / 10.0f, INVALID_JOINT );
	}
}
} // namespace jkx

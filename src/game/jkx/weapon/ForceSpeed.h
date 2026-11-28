#pragma once

namespace jkx {

// Outcast SP forceSpeedValue. Durations are measured on the slowed simulation clock.
inline float ForceSpeedScale( int rank ) {
	return 1.0f - 0.25f * idMath::ClampInt( 0, 3, rank );
}

inline float PlayerForceTimeScale( const idPlayer &player ) {
	if ( player.health <= 0 || player.spawnArgs.GetInt( "force_speed_until" ) <= gameLocal.time ) {
		return 1.0f;
	}
	return ForceSpeedScale( player.spawnArgs.GetInt( "force_speed_level" ) );
}

inline float ForceMovementRate( const idActor &actor ) {
	if ( actor.spawnArgs.GetInt( "force_speed_until" ) <= gameLocal.time ) {
		return 1.0f;
	}
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	return player != NULL ? 1.0f / PlayerForceTimeScale( *player ) : 1.0f;
}

} // namespace jkx

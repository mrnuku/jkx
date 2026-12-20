#pragma once

namespace jkx {

constexpr int HURT_FRAME	 = 100;
constexpr int FALL_FADE_TIME = 3000;

constexpr bool HurtSoundMP( bool academy, int flags, int damage ) {
	return !academy && damage != -1 && !( flags & 4 );
}

constexpr int HurtIntervalMP( int flags, int damage ) {
	// Falling volumes must accept every occupant, even during the same frame.
	return damage == -1 ? 0 : ( flags & 16 ) ? 1000 : HURT_FRAME;
}

// A fall can lock the camera for the rest of this life. Keep that lock on
// save restoration, but release it before the next spawn can take damage.
template<class Dict> constexpr void ResetHurtFallSP( Dict &args ) {
	if ( args.GetBool( "hurt_falling" ) ) {
		args.Delete( "slowMoFall" );
	}
	args.Delete( "hurt_camera" );
	args.Delete( "hurt_falling" );
}

constexpr int HurtDamageSP( int damage, int elapsed, int delay ) {
	// Raven's integer division precedes floor. Progress belongs to the volume,
	// so a second occupant can enter an already hot trigger.
	return delay > elapsed ? damage * elapsed / delay : damage;
}

constexpr bool HurtReadySP( int flags, int now, int pain, float wait, bool player, int aim ) {
	return ( now >= pain + wait || ( ( flags & 2048 ) && ( !pain || now == pain ) ) ) && ( !player || aim != now );
}

constexpr bool HurtSiegePlayer( bool siege, bool filter, int team, int playerTeam ) {
	return !siege || !filter || team == playerTeam;
}

constexpr bool SuffocateJK3MP( int now, int next ) {
	return now > next;
}

constexpr int StrikeDelayJK3MP( int wait, int draw ) {
	return ( wait ? wait : 1000 ) + draw;
}

} // namespace jkx

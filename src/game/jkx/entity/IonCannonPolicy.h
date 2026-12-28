// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr float IonCannonWait( float wait ) {
	return wait == 0.0f ? 1500.0f : wait < 500.0f ? 500.0f : wait;
}

constexpr int IonCannonDelay( int delay ) {
	return delay == 0 ? 6000 : delay < 1000 ? 1000 : delay;
}

constexpr int IonCannonNextShot( int now, float wait, float random, float draw ) {
	return int( now + wait + draw * ( random == 0.0f ? 400.0f : random ) );
}

constexpr int IonCannonBurstPause( int now, int delay, float random, float draw ) {
	return int( now + ( IonCannonDelay( delay ) + draw * ( random == 0.0f ? 400.0f : random ) ) );
}

constexpr bool IonCannonPause( int flags, int count ) {
	return ( flags & 2 ) && count == 0;
}

constexpr bool IonCannonDamage( int flags, bool heavy, bool direct ) {
	// A shield lets only saber hits through the first gate, but a saber
	// does not carry the heavy missile flag required by the second.
	return !( flags & 4 ) && heavy && direct;
}

constexpr bool IonCannonBounce( bool demp2, bool alternatePulse ) {
	return !demp2 && !alternatePulse;
}

} // namespace jkx

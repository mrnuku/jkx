// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// A launched copy cannot recharge. Damage and entry replay can share
// a timestamp, in which case the reliable stream defines their order.
constexpr bool AsteroidHealthJK3MP( int time, int previous, int health, int maximum ) {
	return time >= previous && maximum > 0 && health >= 0 && health <= maximum;
}

// OpenJK's SP_trigger_asteroid_field assigns health, not count, when
// count is zero. Such a field never reaches the spawn branch.
constexpr bool AsteroidNeeded( int live, int count ) {
	return live < count;
}

constexpr int AsteroidInterval( int live, int count, bool launched ) {
	return launched && AsteroidNeeded( live + 1, count ) ? 100 : 500;
}

// asteroid_pick_random_asteroid exhausts G_Find before its single
// target return, leaving that pointer null even for one live template.
constexpr bool CanPickAsteroid( int templates ) {
	return templates > 1;
}

constexpr float AsteroidSpeed( float speed ) {
	return speed == 0 ? 10000.0f : speed;
}

constexpr float AsteroidCoordinate( float minimum, float maximum, float draw ) {
	return minimum + draw * ( maximum - minimum );
}

// Q3_Lerp2Origin receives whole seconds rounded up, then converted to
// milliseconds. Guard the signed game deadline on invalid custom fields.
constexpr int AsteroidDuration( float seconds, int available ) {
	if ( !( seconds > 0 ) || seconds > 2147483.0f ) {
		return 0;
	}
	const int whole	   = int( seconds );
	const int duration = ( whole + int( seconds > whole ) ) * 1000;
	return duration <= available ? duration : 0;
}
} // namespace jkx

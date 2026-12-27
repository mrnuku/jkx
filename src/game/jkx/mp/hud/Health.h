#pragma once

namespace jkx {
// Academy publishes a station's remaining charge as health. Only the
// shield wall converter ignores nodrain. Health converters publish no bar.
constexpr bool StationBarJK3MP( bool authoritative, bool shieldWall, bool floorOrAmmo, bool noDrain ) {
	return authoritative && ( shieldWall || ( floorOrAmmo && !noDrain ) );
}

// At 50 percent absorption only as many shield points as remaining
// health can contribute before the player dies.
constexpr int EffectiveHealthMP( int health, int armor ) {
	return health <= 0 ? 0 : health + ( armor < health ? armor : health );
}

constexpr float HealthGreenMP( int count ) {
	return count <= 30 ? 0 : count >= 60 ? 1 : ( count - 30 ) / 30.f;
}

constexpr float HealthBlueMP( int count ) {
	return count <= 66 ? 0 : count >= 100 ? 1 : ( count - 66 ) / 33.f;
}
}

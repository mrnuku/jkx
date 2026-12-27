#pragma once

namespace jkx {
// Both SP_emplaced_gun spawners keep shouldtarget through the warning
// and wreck phases. A depleted station also remains a marked object.
constexpr bool ReticleActiveMP( int health, bool station, bool emplaced ) {
	return health > 0 || station || emplaced;
}

// Hoth marks both halves on spawn. The skeletal gun starts unmarked
// without showhealth and gains the marker on its first respawn.
constexpr bool TurretMarkedJK3MP( bool hoth, int displayMaximum, bool respawned ) {
	return hoth || displayMaximum > 0 || respawned;
}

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

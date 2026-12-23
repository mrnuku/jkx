#pragma once

namespace jkx {
struct speederImpactMP_t {
	int	 selfDamage;
	int	 targetDamage;
	bool slow;
};

// PM_VehicleImpact uses horizontal component magnitudes for the landing
// exemption but full speed for damage. An IMPACT rotor bypasses both
// thresholds and the hit timer. It does not apply the normal wall slowdown.
constexpr speederImpactMP_t SpeederImpactJK3MP( float horizontal, float vertical, float speed, float mass,
												float toughness, bool pilotMissile, bool rotor, bool brush, bool actor,
												int now, int debounce ) {
	const float magnitude = speed * mass / 50.0f;
	if ( pilotMissile || toughness <= 0.0f ||
		 ( !rotor && ( ( horizontal < 100.0f && vertical > -100.0f ) || magnitude < 100.0f || debounce >= now ) ) ) {
		return { };
	}
	const float severity = magnitude / ( toughness * 50.0f );
	// G_Damage floors a truncated hit to one, even on the vehicle itself.
	const int self	 = int( severity * 5.0f );
	const int target = int( severity * ( actor ? 40.0f : 1.0f ) );
	return { self < 1 ? 1 : self, target < 1 ? 1 : target, brush && !rotor };
}
} // namespace jkx

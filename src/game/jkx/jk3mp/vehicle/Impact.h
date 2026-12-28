// Copyright (C) 2026 JKX
#pragma once
#include "Damage.h"

namespace jkx {
enum class crewCreditJK3MP_t {
	HIT,
	RECORDED,
	PILOT_PUSHER
};

// G_Damage records a new hit before player_die. A self hit leaves the
// previous entry intact. Only player_die includes the expiry tick.
constexpr crewCreditJK3MP_t CrewCreditJK3MP( bool self, int deadline, int now ) {
	if ( !self ) {
		return crewCreditJK3MP_t::HIT;
	}
	return deadline > 0 && deadline >= now ? crewCreditJK3MP_t::RECORDED : crewCreditJK3MP_t::PILOT_PUSHER;
}

// OnSameTeam compares the vehicle's session team, not the driver's.
// TEAM_FREE is never an alliance between two vehicle NPCs.
constexpr bool AlliedHullJK3MP( bool teamGame, int hull, int target ) {
	return teamGame && hull != 0 && hull == target;
}

// G_Damage suppresses NPC pain for idle saber contact after armor.
constexpr bool WalkerPainJK3MP( bool saber, int take ) {
	return take > ( saber ? 1 : 0 );
}

constexpr bool ImpactDamageJK3MP( bool fighter, bool terrain, int flags ) {
	return fighter || !terrain || !( flags & 1 );
}

// PM_VehicleImpact tests the pilot's ownership on the server. CGAME
// compares the contact owner with the vehicle before claiming its timer.
constexpr bool OwnImpactMissileJK3MP( bool server, bool pilotOwned, bool vehicleOwned ) {
	return server ? pilotOwned : vehicleOwned;
}

// PM_VehicleImpact keeps m_iHitDebounce in Vehicle_t on each side.
// Only a contact at or before the snapshot can gate the replayed commands.
constexpr int ImpactDelayJK3MP = 200;

constexpr bool RetainSpeederImpactJK3MP( int deadline, int snapshot, bool changedPilot ) {
	return !changedPilot && deadline >= snapshot && deadline - ImpactDelayJK3MP <= snapshot;
}

struct vehicleImpactMP_t {
	int	 selfDamage;
	int	 targetDamage;
	bool slow;
	int	 magnitude;
};

// PM_VehicleImpact uses horizontal component magnitudes for the landing
// exemption but full speed for damage. An IMPACT rotor bypasses both
// thresholds and the hit timer. It does not apply the normal wall slowdown.
constexpr vehicleImpactMP_t VehicleImpactJK3MP( float horizontal, float vertical, float speed, float mass,
												float toughness, bool pilotMissile, bool rotor, bool slow, bool actor,
												int now, int debounce, bool fighter, float multiplier,
												bool vehicle = false ) {
	const float magnitude = speed * mass / 50.0f;
	// All ET_NPC contacts bypass the fighter landing exemption, including
	// another vehicle. Only non-vehicle targets get the humanoid multiplier.
	const bool landing = horizontal < 100.0f && vertical > -100.0f && !( fighter && ( actor || vehicle ) );
	if ( pilotMissile || toughness <= 0.0f || ( !rotor && ( landing || magnitude < 100.0f || debounce >= now ) ) ) {
		return { };
	}
	const float severity = magnitude / ( toughness * 50.0f ) * multiplier;
	// G_Damage floors a truncated hit to one, even on the vehicle itself.
	const int self	 = int( severity * 5.0f );
	const int target = int( severity * ( actor ? ( fighter ? 2000.0f : 40.0f ) : 1.0f ) );
	return { self < 1 ? 1 : self, target < 1 ? 1 : target, slow && !rotor, int( severity ) };
}

constexpr vehicleImpactMP_t SpeederImpactJK3MP( float horizontal, float vertical, float speed, float mass,
												float toughness, bool pilotMissile, bool rotor, bool brush, bool actor,
												int now, int debounce ) {
	return VehicleImpactJK3MP( horizontal, vertical, speed, mass, toughness, pilotMissile, rotor, brush, actor, now,
							   debounce, false, 1.0f );
}

constexpr float FighterImpactScaleJK3MP( float pitch, bool damageable, bool vehicle ) {
	if ( damageable ) {
		return vehicle ? 1.5f : 0.5f;
	}
	return pitch > 10.0f ? pitch * 0.1f : 1.0f;
}

constexpr bool FatalShipImpactJK3MP( int removed, bool vehicle, bool brush, float dot ) {
	return removed && ( vehicle || ( brush && dot <= -0.7f ) );
}

constexpr shipRegionMP_t ImpactPlaneJK3MP( float yaw ) {
	if ( yaw > 130.0f || yaw < -130.0f ) {
		return SHIP_FRONT;
	}
	return yaw > 0.0f ? SHIP_RIGHT : yaw < 0.0f ? SHIP_LEFT : SHIP_BACK;
}

constexpr bool WingProbeJK3MP( int removed, bool right ) {
	const int wings = right ? 0x30 : 0x0c;
	return ( removed & wings ) != wings;
}
} // namespace jkx

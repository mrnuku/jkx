// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Academy publishes a station's remaining charge as health. Only the
// shield wall converter ignores nodrain. Health converters publish no bar.
constexpr bool StationBarJK3MP( bool academyMP, bool shieldWall, bool floorOrAmmo, bool noDrain ) {
	return academyMP && ( shieldWall || ( floorOrAmmo && !noDrain ) );
}

constexpr int StationReserveJK3MP( int charge, int capacity ) {
	return charge < 0 || charge > capacity ? 0 : charge;
}

// g_misc.cpp uses setTime < level.time for both kinds of converter.
constexpr bool StationReady( int now, int setTime ) {
	return setTime < now;
}

constexpr int StationDeadline( int now, bool running ) {
	return now + ( running ? 100 : 1000 );
}

// Campaign converters refresh the pending poll on every use. In the
// arenas only a qualifying packet arms the loop deadline.
constexpr int StationLoopDelay( bool multiplayer, bool academy ) {
	return multiplayer && !academy ? 50 : 500;
}

constexpr bool StationStopsMP( bool academy, int now, int loopUntil, bool user, bool held ) {
	return loopUntil < now || ( academy && ( !user || !held ) );
}

// Shield charge pays only the deficit. Ammo pays once for all receiving pools.
constexpr int StationPacket( int count, int deficit = 4, int maximum = 4 ) {
	const int packet = count < maximum ? count : maximum;
	if ( deficit <= 0 || packet <= 0 ) {
		return 0;
	}
	return deficit < packet ? deficit : packet;
}

enum class station_t {
	INVALID,
	SHIELD,
	AMMO,
	HEALTH
};

constexpr int StationCapacity( station_t type, bool multiplayer, bool academy, int difficulty, int count,
							   bool specified ) {
	if ( multiplayer && academy ) {
		return specified ? count : 200;
	}
	if ( count > 0 ) {
		return count;
	}
	if ( multiplayer ) {
		return type == station_t::SHIELD ? 50 : 100;
	}
	return difficulty == 0 ? 100 : difficulty == 1 ? 75 : 50;
}

constexpr int StationRateMP( station_t type, bool floorUnit, bool academy, int rate ) {
	// Only EnergyShieldStationSettings reads chargerate. Academy also
	// calls it for the generic ammo floor unit. Model ammo and health
	// therefore think every frame after their initial delay.
	if ( type != station_t::SHIELD && !floorUnit ) {
		return 0;
	}
	return rate ? rate : academy ? 100 : 3000;
}

constexpr bool StationRecharges( bool academy, bool held, int now, int next ) {
	return !academy || ( !held && next < now );
}

struct stationLimit_t {
	int	 maximum;
	bool denied;
};

constexpr stationLimit_t StationLimitMP( bool shield, int siegeClass, int maxHealth, int maxArmor ) {
	if ( !shield || siegeClass < 0 ) {
		return { maxHealth, false };
	}
	// Raven's shield_power_converter_use checks a nonzero class for the
	// early empty cue, but still applies the armor cap of class zero.
	return { maxArmor, siegeClass != 0 && maxArmor == 0 };
}

constexpr int StationVitalMP( int &charge, int deficit, bool academy, bool shield, bool noDrain ) {
	const int packet = StationPacket( charge, deficit, !shield && academy ? 5 : 2 );
	// Raven disabled the count decrement in Academy's health converter.
	// The available charge still limits an individual dose.
	if ( !noDrain && ( shield || !academy ) ) {
		charge -= packet;
	}
	return packet;
}

constexpr int StationAmmoJK2MP( int current, int packet, int wireLimit ) {
	// The original computes the largest overcharge but never subtracts
	// it. Preserve excess ammo up to the native snapshot representation.
	return current < 0 || current >= wireLimit ? current : current + packet < wireLimit ? current + packet : wireLimit;
}

struct stationAmmo_t {
	int	 charge;
	bool gaveSome = false;
	bool doubleAmmo = false;
	bool stop	  = true;
};

constexpr int StationAmmoJK3MP( stationAmmo_t &state, int current, int maximum, bool floorUnit, bool noDrain,
								bool siegeRocket ) {
	// EF_DOUBLE_AMMO raises the generic unit's ceiling, never its
	// five-percent packet size or the charge paid for that packet.
	const int capacity = floorUnit && state.doubleAmmo ? maximum * 2 : maximum;
	const int fraction = maximum / ( floorUnit ? 20 : 10 );
	const int add	   = fraction > 0 ? fraction : 1;
	// Only the generic floor unit has Raven's ten-rocket Siege limit.
	// The model converter always fills to ammoData[i].max.
	const bool limitRockets = floorUnit && siegeRocket;
	if ( current >= 0 && current < capacity ) {
		state.gaveSome = !limitRockets || current < 10;
		current += add;
		if ( limitRockets && current >= 10 ) {
			current = 10;
		} else if ( current >= capacity ) {
			current = capacity;
		} else {
			state.stop = false;
		}
	}
	// ammo_generic_power_converter_use deliberately keeps gaveSome
	// outside the loop. Later full pools still consume station charge.
	if ( floorUnit && !noDrain && state.gaveSome ) {
		state.charge -= add / 5 > 0 ? add / 5 : 1;
		if ( state.charge <= 0 ) {
			state.charge = 0;
			state.stop	 = true;
		}
	}
	return current;
}
} // namespace jkx

// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_AbsorbConversion divides before multiplying. One-point attacks
// still refund a point, but Outcast Drain explicitly passes zero.
constexpr int AbsorbConversionMP( int rank, int absorb, int spent, int &energy ) {
	if ( !absorb ) {
		return -1;
	}
	const int gain = ( spent / 3 ) * absorb;
	energy += gain || !spent ? gain : 1;
	if ( energy > 100 ) {
		energy = 100;
	}
	return rank > absorb ? rank - absorb : 0;
}

constexpr int LightningImmunityMP( int residual ) {
	return residual == 0 ? 400 : residual == 1 ? 300 : residual == 2 ? 100 : 0;
}

// G_Damage limits the chargeable portion of a hit, then adds the
// excess to protection. A reserve deficit reduces the amount saved.
// Retain the two separate truncations, even when the deficit exceeds
// the saving and the victim takes more damage than the original hit.
constexpr int ProtectDamageMP( int take, int rank, bool boon, int &energy ) {
	if ( take <= 0 || !energy || rank < 1 || rank > 3 ) {
		return take;
	}
	const int	cap		 = 100 << ( rank - 1 );
	const int	amount	 = take > cap ? cap : take;
	const float cost	 = rank == 1 ? 1.0f : rank == 2 ? 0.5f : 0.25f;
	const float fraction = rank == 1 ? 0.40f : rank == 2 ? 0.60f : 0.80f;
	energy				 = static_cast<int>( energy - amount * cost * ( boon ? 0.5f : 1.0f ) );
	int saved			 = static_cast<int>( amount * fraction + ( take - amount ) );
	if ( energy < 0 ) {
		saved += energy;
		energy = 0;
	}
	return take > saved ? take - saved : 0;
}

constexpr int RageHealthDamageMP( int take, int rank, int health, bool clientHit ) {
	if ( !clientHit || !rank || health <= 0 ) {
		return take;
	}
	const int reduced = take / ( rank + 1 );
	return reduced >= health ? health - 1 : reduced;
}

} // namespace jkx

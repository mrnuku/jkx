// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
enum class rackItem_t {
	NONE,
	BLASTER,
	REPEATER,
	ROCKET,
	ENERGY,
	BOLTS,
	POWERCELL,
	ROCKETS,
	MEDPAC
};

struct rackGood_t {
	rackItem_t item;
	float	   side;
	float	   height;
};

struct rackGoods_t {
	// Raven spawn_rack_goods actually emits all four selected ammo types,
	// even though the shelf is normally filled to three. Leave room above
	// for a matching gun and a medpac.
	rackGood_t slots[ 6 ];
	int		   count;
};

constexpr bool RackWeapon( rackItem_t item ) {
	return item == rackItem_t::BLASTER || item == rackItem_t::REPEATER || item == rackItem_t::ROCKET;
}

constexpr int RackQuantity( rackItem_t item, int skill ) {
	// GunRackAddItem overrides dropped weapon loads before FinishSpawningItem.
	// Only ammunition inherits and then scales the ext_data/items.dat count.
	switch ( item ) {
		case rackItem_t::BLASTER:
			return 15;
		case rackItem_t::REPEATER:
			return 100;
		case rackItem_t::ROCKET:
			return 4;
		case rackItem_t::MEDPAC:
			return 20;
		case rackItem_t::ENERGY:
			// Both games give ten extra blaster rounds against harder enemies.
			return skill >= 2 ? 35 : 25;
		case rackItem_t::BOLTS:
		case rackItem_t::POWERCELL:
		case rackItem_t::ROCKETS: {
			const int count = item == rackItem_t::ROCKETS ? 3 : 100;
			return skill == 1 ? int( count * 0.75f ) : skill == 2 ? int( count * 0.5f ) : count;
		}
		default:
			return 0;
	}
}

// Draws are in [0,1]. Return shelf offsets before the per-item forward and
// angle jitter. The two upper items share a side choice, not a distance.
constexpr rackGoods_t RackGoods( bool gun, int flags, float sideDraw = 0.0f, float weaponDraw = 0.5f,
								 float healthDraw = 0.5f ) {
	rackGoods_t goods	 = { };
	const int	selected = flags & ( gun ? 7 : 39 );
	const bool	blaster	 = !selected || ( selected & 1 );
	if ( blaster ) {
		goods.slots[ goods.count++ ] = { gun ? rackItem_t::BLASTER : rackItem_t::ENERGY, 0, gun ? 23.0f : 7.0f };
	}
	if ( selected & 2 ) {
		goods.slots[ goods.count++ ] = { gun ? rackItem_t::REPEATER : rackItem_t::BOLTS, 0, gun ? 24.5f : 7.0f };
	}
	if ( selected & 32 ) {
		goods.slots[ goods.count++ ] = { rackItem_t::POWERCELL, 0, 7 };
	}
	if ( selected & 4 ) {
		goods.slots[ goods.count++ ] = { gun ? rackItem_t::ROCKET : rackItem_t::ROCKETS, 0, gun ? 25.5f : 7.0f };
	}
	if ( gun || !( flags & 64 ) ) {
		// The first item propagates to all remaining slots, even with two types.
		while ( goods.count < 3 ) {
			goods.slots[ goods.count++ ] = goods.slots[ 0 ];
		}
	}
	for ( int i = 0; i < goods.count; ++i ) {
		goods.slots[ i ].side = ( i - 1 ) * ( gun ? 9.0f : 8.0f );
	}
	if ( gun ) {
		return goods;
	}
	float side = sideDraw > 0.5f ? -1.0f : 1.0f;
	if ( ( flags & 8 ) && ( blaster || ( selected & 6 ) ) ) {
		// Raven prefers the weakest matching weapon. A default blaster
		// without an explicit ammo selection keeps the initial zero offset.
		const rackItem_t weapon		 = blaster			  ? rackItem_t::BLASTER
									   : ( selected & 2 ) ? rackItem_t::REPEATER
														  : rackItem_t::ROCKET;
		const float		 height		 = !selected ? 0.0f : blaster ? 25.5f : ( selected & 2 ) ? 27.0f : 28.0f;
		goods.slots[ goods.count++ ] = { weapon, ( weaponDraw * 6 + 4 ) * side, height };
		side						 = -side;
	}
	if ( flags & 16 ) {
		goods.slots[ goods.count++ ] = { rackItem_t::MEDPAC, ( healthDraw * 4 + 4 ) * side, 24 };
	}
	return goods;
}
} // namespace q3converter

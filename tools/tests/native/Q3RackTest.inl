// Copyright (C) 2026 JKX
#include "../../../src/tools/q3converter/Q3Rack.h"

namespace q3converter {
static_assert( RackGoods( true, 0 ).count == 3 && RackGoods( true, 0 ).slots[ 2 ].item == rackItem_t::BLASTER );
static_assert( RackGoods( true, 6 ).slots[ 2 ].item == rackItem_t::REPEATER );
static_assert( RackGoods( true, 6 ).slots[ 2 ].height == 24.5f && RackGoods( true, 6 ).slots[ 2 ].side == 9 );
static_assert( RackGoods( true, 7 ).slots[ 2 ].height == 25.5f );
static_assert( RackGoods( false, 0 ).count == 3 && RackGoods( false, 0 ).slots[ 1 ].item == rackItem_t::ENERGY );
static_assert( RackGoods( false, 64 | 256 ).count == 1 && RackGoods( false, 64 | 6 ).count == 2 );
static_assert( RackGoods( false, 32 | 64 | 8 ).count == 1 );
static_assert( RackGoods( false, 8 ).slots[ 3 ].height == 0 && RackGoods( false, 9 ).slots[ 3 ].height == 25.5f );
static_assert( RackGoods( false, 8 | 6 ).slots[ 3 ].item == rackItem_t::REPEATER );
static_assert( RackGoods( false, 8 | 4 ).slots[ 3 ].height == 28 );
static_assert( RackGoods( false, 16 | 64 ).slots[ 1 ].side == 6 );
static_assert( RackGoods( false, 63 ).count == 6 );
static_assert( RackGoods( false, 63 ).slots[ 2 ].item == rackItem_t::POWERCELL );
static_assert( RackGoods( false, 63 ).slots[ 3 ].item == rackItem_t::ROCKETS );
static_assert( RackGoods( false, 63 ).slots[ 4 ].item == rackItem_t::BLASTER );
static_assert( RackGoods( false, 63 ).slots[ 5 ].item == rackItem_t::MEDPAC );
static_assert( RackGoods( false, 63, 0.5f, 1, 0 ).slots[ 4 ].side == 10 );
static_assert( RackGoods( false, 63, 0.5f, 1, 0 ).slots[ 5 ].side == -4 );
static_assert( RackGoods( false, 63, 0.6f, 0, 1 ).slots[ 5 ].side == 8 );
static_assert( RackWeapon( rackItem_t::ROCKET ) && !RackWeapon( rackItem_t::ROCKETS ) );
static_assert( RackQuantity( rackItem_t::BLASTER, 2 ) == 15 && RackQuantity( rackItem_t::REPEATER, 1 ) == 100 );
static_assert( RackQuantity( rackItem_t::ROCKET, 2 ) == 4 && RackQuantity( rackItem_t::MEDPAC, 2 ) == 20 );
static_assert( RackQuantity( rackItem_t::ENERGY, 1 ) == 25 && RackQuantity( rackItem_t::ENERGY, 2 ) == 35 );
static_assert( RackQuantity( rackItem_t::BOLTS, 0 ) == 100 && RackQuantity( rackItem_t::BOLTS, 1 ) == 75 );
static_assert( RackQuantity( rackItem_t::POWERCELL, 2 ) == 50 && RackQuantity( rackItem_t::ROCKETS, 0 ) == 3 );
static_assert( RackQuantity( rackItem_t::ROCKETS, 1 ) == 2 && RackQuantity( rackItem_t::ROCKETS, 2 ) == 1 );
} // namespace q3converter

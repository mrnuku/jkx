// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/Damage.h"
#include "src/game/jkx/jk3mp/vehicle/Impact.h"

// Damage starts a timer only after strict expiry, and the expanding pulse
// must not roll a second duration when damage has already started one.
static_assert( jkx::DempDurationJK3MP( 1000, 999, false, false, 0 ) == 300 );
static_assert( jkx::DempDurationJK3MP( 1000, 999, false, false, 500 ) == 800 );
static_assert( jkx::DempDurationJK3MP( 1000, 999, false, true, 0 ) == 3000 );
static_assert( jkx::DempDurationJK3MP( 1000, 999, false, true, 1000 ) == 4000 );
static_assert( jkx::DempDurationJK3MP( 1000, 1000, false, true, 0 ) == 0 );
static_assert( jkx::DempDurationJK3MP( 1000, 4000, false, true, 0 ) == 0 );
static_assert( jkx::DempDurationJK3MP( 1000, 999, true, false, 0 ) == 0 );

// G_MissileImpact extends a speeder's deadline after damage. Unlike the
// damage timer, it can also start on the exact expiry tick.
static_assert( jkx::DempImpactJK3MP( 1000, 4000, true, false, false, 200 ) == 4200 );
static_assert( jkx::DempImpactJK3MP( 1000, 4800, true, false, false, 500 ) == 5000 );
static_assert( jkx::DempImpactJK3MP( 1000, 1000, true, false, false, 200 ) == 1200 );
static_assert( jkx::DempImpactJK3MP( 1000, 999, true, false, false, 500 ) == 1500 );
static_assert( jkx::DempImpactJK3MP( 1000, 999, false, false, false, 500 ) == 999 );
static_assert( jkx::DempImpactJK3MP( 1000, 4000, false, false, false, 500 ) == 4000 );
static_assert( jkx::DempImpactJK3MP( 1000, 4000, true, true, false, 200 ) == 4000 );
static_assert( jkx::DempImpactJK3MP( 1000, 4000, true, false, true, 200 ) == 4000 );

static_assert( jkx::MountModelJK3MP( -1 ) && jkx::MountModelJK3MP( 253 ) );
static_assert( !jkx::MountModelJK3MP( -2 ) && !jkx::MountModelJK3MP( 254 ) );
static_assert( !jkx::ShipHitJK3MP( jkx::SHIP_FRONT, 100 ) && !jkx::ShipHitJK3MP( jkx::SHIP_BACK, 0 ) );
static_assert( jkx::ShipHitJK3MP( jkx::SHIP_BACK, 1 ) && !jkx::ShipHitJK3MP( jkx::SHIP_UNKNOWN, 10 ) );

// With a 50% malfunction threshold the release sets heavy through
// ceil(101 / 8), then light through ceil(101 / 2), then keeps the last state.
static_assert( jkx::ShipDamageFlagsJK3MP( 0, jkx::SHIP_RIGHT, 13, 101, 500, 1000 ) == 0x40 );
static_assert( jkx::ShipDamageFlagsJK3MP( 0x40, jkx::SHIP_RIGHT, 14, 101, 500, 1000 ) == 4 );
static_assert( jkx::ShipDamageFlagsJK3MP( 0, jkx::SHIP_RIGHT, 51, 101, 500, 1000 ) == 4 );
static_assert( jkx::ShipDamageFlagsJK3MP( 0, jkx::SHIP_RIGHT, 52, 101, 500, 1000 ) == 0 );
static_assert( jkx::ShipDamageFlagsJK3MP( 4, jkx::SHIP_RIGHT, 100, 101, 500, 1000 ) == 4 );
static_assert( jkx::ShipDamageFlagsJK3MP( 8, jkx::SHIP_RIGHT, 101, 101, 500, 1000 ) == 0x4c );
static_assert( jkx::ShipDamageFlagsJK3MP( 0, jkx::SHIP_LEFT, 1, 100, 0, 1000 ) == 0x80 );
static_assert( jkx::ShipDamageFlagsJK3MP( 0, jkx::SHIP_LEFT, 100, 0, 500, 1000 ) == 0 );
static_assert( jkx::RemovedShipPartsJK3MP( jkx::SHIP_RIGHT ) == 0x32 );
static_assert( jkx::RemovedShipPartsJK3MP( jkx::SHIP_LEFT ) == 0x0d );
static_assert( jkx::RemovedShipPartsJK3MP( jkx::SHIP_BACK ) == 0x2b );
static_assert( jkx::RemovedShipPartsJK3MP( jkx::SHIP_FRONT ) == 0x40 );
static_assert( jkx::shipStatusMP_t{ 65535, 255, 127 }.Packed( ) == 0x7fffffff );
static_assert( jkx::shipStatusMP_t{ -1, 0, 0 }.Packed( ) == 0 );
static_assert( jkx::ShipStatusJK3MP( 0x2b2209c4 ).shields == 2500 );
static_assert( jkx::ShipStatusJK3MP( 0x2b2209c4 ).flags == 0x22 );
static_assert( jkx::ShipStatusJK3MP( 0x2b2209c4 ).removed == 0x2b );

static_assert( jkx::ShipDamageFlagsJK3MP( 0, jkx::SHIP_FRONT, 0, 0, 0, 0, true ) == 0x11 );
static_assert( jkx::ImpactPlaneJK3MP( 131 ) == jkx::SHIP_FRONT && jkx::ImpactPlaneJK3MP( -131 ) == jkx::SHIP_FRONT );
static_assert( jkx::ImpactPlaneJK3MP( 130 ) == jkx::SHIP_RIGHT && jkx::ImpactPlaneJK3MP( -130 ) == jkx::SHIP_LEFT );
static_assert( jkx::ImpactPlaneJK3MP( 0 ) == jkx::SHIP_BACK );
static_assert( jkx::WingProbeJK3MP( 0x2b, true ) && jkx::WingProbeJK3MP( 0x2b, false ) );
static_assert( !jkx::WingProbeJK3MP( 0x32, true ) && jkx::WingProbeJK3MP( 0x32, false ) );
static_assert( jkx::FatalShipImpactJK3MP( 1, false, true, -0.7f ) );
static_assert( !jkx::FatalShipImpactJK3MP( 1, false, true, -0.699f ) );
static_assert( jkx::FatalShipImpactJK3MP( 1, true, false, 0 ) && !jkx::FatalShipImpactJK3MP( 0, true, true, -1 ) );
static_assert( jkx::OwnImpactMissileJK3MP( true, true, false ) && !jkx::OwnImpactMissileJK3MP( false, true, false ) );
static_assert( !jkx::OwnImpactMissileJK3MP( true, false, true ) && jkx::OwnImpactMissileJK3MP( false, false, true ) );
static_assert( jkx::FighterImpactScaleJK3MP( 45, false, false ) == 4.5f );
static_assert( jkx::FighterImpactScaleJK3MP( -30, true, true ) == 1.5f );
static_assert( jkx::FighterImpactScaleJK3MP( 45, true, false ) == 0.5f );
static_assert(
	jkx::VehicleImpactJK3MP( 50, 0, 50, 1000, 80, false, false, false, true, 1, 0, true, 0.5f ).targetDamage == 250 );
static_assert(
	jkx::VehicleImpactJK3MP( 2000, 0, 2000, 8000, 80, false, false, false, false, 1, 0, true, 7.0f ).magnitude == 560 );

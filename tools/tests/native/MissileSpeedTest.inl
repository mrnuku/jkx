// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/weapon/MissileSpeed.h"

static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_BLASTER_PISTOL, false ) == 1800 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_BRYAR_PISTOL, true ) == 1800 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_BOWCASTER, true ) == 1300 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_REPEATER, false ) == 1600 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_REPEATER, true ) == 1100 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_DEMP2, true ) == 4096 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_FLECHETTE, false ) == 3500 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_FLECHETTE, true ) == 1000 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_CONCUSSION, true ) == 16777216 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_TUSKEN_RIFLE, false ) == 3000 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_ROCKET_LAUNCHER, true ) == 450 );
static_assert( jkx::MissileSpeedJK3SP( jkx::weapon_t::WP_THERMAL, true ) == 600 );

static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_BLASTER, false, 50, 100, true ) == 0 );
static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_BLASTER, false, 50, 101, true ) == 2300 );
static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_BLASTER, true, 49, 100, true ) == 2300 );
static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_BLASTER, false, 49, 100, false ) == 0 );
static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_ROCKET_LAUNCHER, false, 49, 100, true ) == 900 );
static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_ROCKET_LAUNCHER, true, 49, 100, true ) == 0 );
static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_THERMAL, false, 49, 100, true ) == 0 );
static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_DISRUPTOR, true, 49, 100, true ) == 0 );
static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_TRIP_MINE, false, 49, 100, true ) == 0 );
static_assert( jkx::BobaLeadSpeed( jkx::weapon_t::WP_MELEE, false, 49, 100, true ) == 0 );

#include "../../../src/game/jkx/jk3mp/ai/BobaFett.h"

static_assert( jkx::BobaLeadSpeedJK3MP( jkx::weapon_t::WP_BLASTER, true, 49, 100, true ) == 500 );
static_assert( !jkx::BobaLeadSpeedJK3MP( jkx::weapon_t::WP_BLASTER, false, 50, 100, true ) );
static_assert( !jkx::BobaLeadSpeedJK3MP( jkx::weapon_t::WP_BLASTER, false, 49, 100, false ) );
static_assert( jkx::BobaLeadSpeedJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, false, 49, 100, true ) == 500 );
static_assert( !jkx::BobaLeadSpeedJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, true, 49, 100, true ) );
static_assert( !jkx::BobaLeadSpeedJK3MP( jkx::weapon_t::WP_DISRUPTOR, false, 49, 100, true ) );

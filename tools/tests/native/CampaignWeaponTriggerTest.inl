// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/weapon/Trigger.h"

static_assert( !jkx::DrainBlocksTriggerSP( false, 100, 101, 101, true ) );
static_assert( jkx::DrainBlocksTriggerSP( true, 100, 101, 0, false ) );
static_assert( jkx::DrainBlocksTriggerSP( true, 100, 0, 101, true ) );
static_assert( !jkx::DrainBlocksTriggerSP( true, 100, 0, 101, false ) );
static_assert( !jkx::DrainBlocksTriggerSP( true, 100, 100, 100, true ) );

static_assert( jkx::WeaponPauseSP( false, false, false, false ) == jkx::weaponPause_t::None );
static_assert( jkx::WeaponPauseSP( false, false, true, true ) == jkx::weaponPause_t::Recovery );
static_assert( jkx::WeaponPauseSP( false, true, false, false ) == jkx::weaponPause_t::Freeze );
static_assert( jkx::WeaponPauseSP( true, false, true, false ) == jkx::weaponPause_t::Freeze );
static_assert( jkx::WeaponPauseSP( false, true, true, false ) == jkx::weaponPause_t::Recovery );
static_assert( jkx::WeaponPauseSP( false, true, true, true ) == jkx::weaponPause_t::Freeze );
static_assert( jkx::PausedWeaponDeadlineSP( jkx::weaponPause_t::Freeze, 984, 1000, 16 ) == 984 );
static_assert( jkx::PausedWeaponDeadlineSP( jkx::weaponPause_t::Freeze, 985, 1000, 16 ) == 1001 );
static_assert( jkx::PausedWeaponDeadlineSP( jkx::weaponPause_t::Freeze, 1200, 1000, 16 ) == 1216 );
static_assert( jkx::PausedWeaponDeadlineSP( jkx::weaponPause_t::Recovery, 980, 1000, 16 ) == 1000 );
static_assert( jkx::PausedWeaponDeadlineSP( jkx::weaponPause_t::Recovery, 1050, 1000, 16 ) == 1050 );

static_assert( !jkx::SuppressPunchJK3( false, false, true, true ) );
static_assert( !jkx::SuppressPunchJK3( true, false, false, true ) );
static_assert( !jkx::SuppressPunchJK3( false, true, true, false ) );
static_assert( jkx::SuppressPunchJK3( true, false, true, false ) );
static_assert( jkx::SuppressPunchJK3( false, true, false, true ) );
static_assert( !jkx::SuppressPunchJK3( true, true, true, true ) );
static_assert( jkx::HangReadyJK3SP( true, true, false, 200, 200 ) );
static_assert( !jkx::HangReadyJK3SP( true, true, false, 201, 200 ) );
static_assert( !jkx::HangReadyJK3SP( true, false, false, 0, 200 ) );
static_assert( !jkx::HangReadyJK3SP( true, true, true, 0, 200 ) );
static_assert( !jkx::HangReadyJK3SP( false, true, false, 0, 200 ) );

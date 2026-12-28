// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/WalkerDriver.h"

static_assert( jkx::WalkerExitSP( false, true, false ) == jkx::walkerExit_t::Select );
static_assert( jkx::WalkerExitSP( false, false, false ) == jkx::walkerExit_t::Keep );
static_assert( jkx::WalkerExitSP( true, true, false ) == jkx::walkerExit_t::Select );
static_assert( jkx::WalkerExitSP( true, false, false ) == jkx::walkerExit_t::Unarmed );
static_assert( jkx::WalkerExitSP( true, true, true ) == jkx::walkerExit_t::Keep );
static_assert( jkx::WalkerExitSP( true, false, true ) == jkx::walkerExit_t::Keep );
static_assert( jkx::WalkerFirstPersonSP( false, false, false ) );
static_assert( jkx::WalkerFirstPersonSP( true, true, true ) );
static_assert( !jkx::WalkerFirstPersonSP( true, true, false ) );
static_assert( !jkx::WalkerFirstPersonSP( true, false, true ) );
static_assert( jkx::WalkerAmmoAvailableSP( -1, 1 ) );
static_assert( !jkx::WalkerAmmoAvailableSP( 0, 1 ) );
static_assert( jkx::WalkerAmmoAvailableSP( 1, 1 ) );
static_assert( jkx::WalkerAmmoAvailableSP( 0, 0 ) );

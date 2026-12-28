// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/TriggerPolicy.h"

static_assert( jkx::BowcasterButton( true, true ) == jkx::chargeButton_t::PRIMARY );
static_assert( jkx::BowcasterButton( false, true ) == jkx::chargeButton_t::ALT_FIRE );
static_assert( jkx::BowcasterButton( false, false ) == jkx::chargeButton_t::NONE );
static_assert( jkx::ThermalButton( true, true, false, false ) == jkx::chargeButton_t::ALT_FIRE );
static_assert( jkx::ThermalButton( true, false, false, true ) == jkx::chargeButton_t::PRIMARY );
static_assert( jkx::ThermalButton( true, false, true, false ) == jkx::chargeButton_t::NONE );
static_assert( jkx::ThermalButton( true, true, true, false ) == jkx::chargeButton_t::ALT_FIRE );
static_assert( jkx::ThermalButton( true, true, true, true ) == jkx::chargeButton_t::PRIMARY );
static_assert( jkx::ThermalButton( false, false, false, true ) == jkx::chargeButton_t::NONE );
static_assert( jkx::FreePistolHeldJK3MP( 5000 ) && !jkx::FreePistolHeldJK3MP( 5001 ) );

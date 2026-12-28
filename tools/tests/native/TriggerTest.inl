// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/TriggerPolicy.h"

static_assert( jkx::ChargeUpdate( -1, 200, 201 ) == jkx::chargeUpdate_t::Ignore );
static_assert( jkx::ChargeUpdate( 200, 170, 199 ) == jkx::chargeUpdate_t::Ignore );
static_assert( jkx::ChargeUpdate( 200, -1, 199 ) == jkx::chargeUpdate_t::Ignore );
static_assert( jkx::ChargeUpdate( 200, -1, 200 ) == jkx::chargeUpdate_t::Cancel );
static_assert( jkx::ChargeUpdate( 200, 0, 200 ) == jkx::chargeUpdate_t::Accept );
static_assert( jkx::ChargeUpdate( 200, 180, 201 ) == jkx::chargeUpdate_t::Accept );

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

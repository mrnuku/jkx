// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/LightStylePolicy.h"

static_assert( jkx::LightSwitchEligible( jkx::gameVariant_t::JK2SP, true, false ) );
static_assert( !jkx::LightSwitchEligible( jkx::gameVariant_t::JK2MP, true, false ) );
static_assert( !jkx::LightSwitchEligible( jkx::gameVariant_t::JK3SP, false, false ) );
static_assert( jkx::LightSwitchEligible( jkx::gameVariant_t::JK3SP, false, true ) );
static_assert( jkx::LightSwitchEligible( jkx::gameVariant_t::JK3MP, true, false ) );
static_assert( !jkx::LightSwitchEligible( jkx::gameVariant_t::JK3MP, true, true ) );
static_assert( !jkx::LightStyleStartsOn( 4 ) && jkx::LightStyleStartsOn( 1 ) );
static_assert( !jkx::LightStyleStartsOn( 1, true ) && jkx::LightStyleStartsOn( 4, true ) );
static_assert( !jkx::ValidLightStyle( -1 ) && jkx::ValidLightStyle( 0 ) );
static_assert( jkx::ValidLightStyle( 63 ) && !jkx::ValidLightStyle( 64 ) );
static_assert( !jkx::WorldLightStyle( 0 ) && jkx::WorldLightStyle( 1 ) );
static_assert( jkx::WorldLightStyle( 31 ) && !jkx::WorldLightStyle( 32 ) );
static_assert( jkx::LightStyleValue( "", 50 ) == 1.0f );
static_assert( jkx::LightStyleValue( "az", 49 ) == 0.0f );
static_assert( jkx::LightStyleValue( "az", 50 ) == 1.0f );
static_assert( jkx::LightStyleValue( "az", 100 ) == 0.0f );
static_assert( jkx::LightStyleValue( "m", 1000 ) == 122.0f / 255.0f );
static_assert( jkx::LightStyleValue( jkx::DefaultLightStyle( 2, 0 ), 1250 ) == 1.0f );
static_assert( jkx::LightStyleValue( jkx::DefaultLightStyle( 13, 0 ), 0 ) == 0.0f );
static_assert( jkx::LightStyleValue( jkx::DefaultLightStyle( 13, 1 ), 0 ) == 1.0f );
static_assert( jkx::LightStyleValue( jkx::DefaultLightStyle( 13, 2 ), 100 ) == 122.0f / 255.0f );
static_assert( jkx::LightStyleValue( jkx::DefaultLightStyle( 31, 2 ), 100 ) == 1.0f );

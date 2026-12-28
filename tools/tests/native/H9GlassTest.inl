// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/GlassPolygon.h"

static_assert( jkx::GlassGrid( 99, 99, false ).rows == 5 );
static_assert( jkx::GlassGrid( 100, 100, false ).columns == 10 );
static_assert( jkx::GlassGrid( 221, 221, false ).rows == 10 );
static_assert( jkx::GlassGrid( 221, 221, true ).rows == 20 );
static_assert( jkx::GlassGrid( 10, 220, true ).columns == 5 );
static_assert( jkx::GlassGrid( 1300, 100, true ).widthStep == 0.01f );
static_assert( !jkx::SecondGlassFace( -1, 0 ) && jkx::SecondGlassFace( 1, -1 ) );
static_assert( !jkx::SecondGlassFace( -1, -1 ) && !jkx::SecondGlassFace( 1, 0 ) );
static_assert( !jkx::GlassVisible( -1, 1000 ) && !jkx::GlassVisible( 1, 575 ) && jkx::GlassVisible( 0, 576 ) );
static_assert( jkx::GlassAlpha( 5100 ) == 0.15f && jkx::GlassAlpha( 5550 ) == 0.075f && jkx::GlassAlpha( 6000 ) == 0 );
static_assert( jkx::GlassVisible( 0, 256, 16 ) && !jkx::GlassVisible( 0, 255, 16 ) );
static_assert( !jkx::GlassRotate( false, false, true ) && jkx::GlassRotate( true, false, true ) );
static_assert( !jkx::GlassRotate( true, true, false ) && jkx::GlassRotate( false, true, true ) );
static_assert( jkx::GlassAngularStep( false, 20, 30 ) == 20 && jkx::GlassAngularStep( false, 20, 31 ) == 31 );
static_assert( jkx::GlassAngularStep( true, 20, 18 ) == 20 && jkx::GlassAngularStep( true, 20, 17 ) == 17 );
static_assert( jkx::GlassTravel( true, 0.5f ) == 0.625f && jkx::GlassTravel( false, 0.5f ) == 0.5f );

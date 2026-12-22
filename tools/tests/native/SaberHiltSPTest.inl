#include "src/game/jkx/jk3sp/weapon/SaberHilt.h"

static_assert( jkx::TryOffhandSP( true, false ) && !jkx::TryOffhandSP( false, false ) );
static_assert( !jkx::TryOffhandSP( true, true ) );
static_assert( jkx::LearnHiltStyleSP( 4, 7 ) == 132 && jkx::LearnHiltStyleSP( 132, 0 ) == 132 );
static_assert( jkx::LearnHiltStyleSP( 132, 8 ) == 132 && jkx::LearnHiltStyleSP( 132, 1 ) == 134 );
static_assert( jkx::ReloadBladeMaskSP( 3, 1 ) == 1 && jkx::ReloadBladeMaskSP( 2, 2 ) == 2 );
static_assert( jkx::ReloadBladeMaskSP( 0, 8 ) == 0 && jkx::ReloadBladeMaskSP( 255, 8 ) == 255 );
static_assert( !jkx::DarkSaberColorSP( 2, false ) && jkx::DarkSaberColorSP( 2, true ) );
static_assert( !jkx::DarkSaberColorSP( 1, true ) && !jkx::DarkSaberColorSP( 0, true ) );

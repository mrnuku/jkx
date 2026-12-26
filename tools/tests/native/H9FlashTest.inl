#include "../../../src/game/jkx/common/gamesys/EffectFlash.h"
static_assert( jkx::FlashScale( 600.0f, 1.0f ) == 0.0f );
static_assert( jkx::FlashScale( 300.0f, 1.0f ) == 0.75f );
static_assert( jkx::FlashScale( 300.0f, 0.5f ) == 0.375f );
static_assert( jkx::FlashScale( 101.0f, 0.49f ) == 0.0f );
static_assert( jkx::FlashScale( 100.0f, -1.0f ) > 0.0f );
static_assert( jkx::PulseFlashWeight( 0, 1.0f ) == 1.0f );
static_assert( jkx::PulseFlashWeight( 60, 1.0f ) == 0.75f );
static_assert( jkx::PulseFlashWeight( 90, 0.5f ) == 0.1875f );
static_assert( jkx::PulseFlashWeight( 120, 1.0f ) == 0.0f );
static_assert( jkx::FlashEcho( false, 160000, 0.5f ) );
static_assert( !jkx::FlashEcho( false, 160001, 0.9f ) );
static_assert( jkx::FlashEcho( true, 250000, 0.8f ) );
static_assert( !jkx::FlashEcho( true, 0, 0.49f ) );

#include "../../../src/game/jkx/jk3sp/ai/EffectLoop.h"

// Named jet nozzles repeat every 50 ms, the wrist flame every 300.
static_assert( jkx::EffectPulseJK3SP( 100, 50, 0, 0 ).next == 150 );
static_assert( !jkx::EffectPulseJK3SP( 150, 50, 150, 0 ).play );
static_assert( jkx::EffectPulseJK3SP( 151, 50, 150, 0 ).next == 201 );
static_assert( jkx::EffectPulseJK3SP( 999, 300, 150, 0 ).next == 1299 );
static_assert( !jkx::EffectPulseJK3SP( 999, 0, 150, 0 ).play );
static_assert( !jkx::EffectPulseJK3SP( 1001, 50, 1020, 1000 ).play );
static_assert( jkx::EffectPulseJK3SP( 1000, 50, 999, 1000 ).next == 1050 );
static_assert( jkx::EffectPulseJK3SP( 1051, 50, 1050, 1000 ).play );
static_assert( jkx::EffectPulseJK3SP( 1051, 50, 1050, 1000 ).next == 0 );
static_assert( !jkx::EffectPulseJK3SP( 1052, 50, -1, 1000 ).play );
static_assert( jkx::RestoredLoopStopJK3SP( 5000, 5005, 5500 ) == 5495 );
static_assert( jkx::RestoredLoopStopJK3SP( 5000, 5005, 0 ) == 0 );
static_assert( jkx::RestoredLoopStopJK3SP( 5000, 5005, 5002 ) == 4997 );
static_assert( jkx::EffectPulseJK3SP( 5000, 50, 0, 4997 ).next == 0 );

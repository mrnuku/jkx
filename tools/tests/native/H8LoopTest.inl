// Copyright (C) 2026 JKX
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

// A restored Howler repeats immediately without a new howl or attack.
// One late pulse after the 4750 ms window retires the bolt.
static_assert( jkx::RestoredLoopStopJK3SP( 10000, 4300, 4750 ) == 10450 );
static_assert( jkx::EffectPulseJK3SP( 10000, 300, 0, 10450 ).next == 10300 );
static_assert( !jkx::EffectPulseJK3SP( 10300, 300, 10300, 10450 ).play );
static_assert( jkx::EffectPulseJK3SP( 10301, 300, 10300, 10450 ).next == 10601 );
static_assert( jkx::EffectPulseJK3SP( 10602, 300, 10601, 10450 ).next == 0 );

// Mutant Rancor breath uses repeatDelay 280. The game timer remains
// untouched when the visual scheduler restores a residual loop.
static_assert( jkx::EffectPulseJK3SP( 100, 280, 0, 900 ).next == 380 );
static_assert( !jkx::EffectPulseJK3SP( 380, 280, 380, 900 ).play );
static_assert( jkx::EffectPulseJK3SP( 381, 280, 380, 900 ).next == 661 );
static_assert( jkx::RestoredLoopStopJK3SP( 500, 661, 900 ) == 739 );
static_assert( jkx::EffectPulseJK3SP( 500, 280, 0, 739 ).next == 780 );
static_assert( jkx::EffectPulseJK3SP( 781, 280, 780, 739 ).next == 0 );

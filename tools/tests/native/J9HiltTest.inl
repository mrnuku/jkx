// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/HiltState.h"
#include "src/game/jkx/mp/SaberActivation.h"
#include "src/game/jkx/mp/SaberFeedback.h"

static_assert( jkx::SaberClashDueMP( 50, -1, -1, false ) );
static_assert( !jkx::SaberClashDueMP( 50, 50, -1, false ) );
static_assert( !jkx::SaberClashDueMP( 50, -1, 50, true ) );
static_assert( jkx::SaberClashDueMP( 50, -1, 50, false ) );
static_assert( jkx::SaberClashDueMP( 51, 50, 50, true ) );

static_assert( jkx::HiltStateJK3MP( 0, true, true ) == 0 );
static_assert( jkx::HiltStateJK3MP( 3, false, true ) == 11 );
static_assert( jkx::HiltStateJK3MP( 2, true, false ) == 6 );
static_assert( jkx::ValidFlightEventJK3MP( 0, 1 ) );
static_assert( jkx::ValidFlightEventJK3MP( 7, 33 ) );
static_assert( jkx::ValidFlightEventJK3MP( 9, 33 ) );
static_assert( !jkx::ValidFlightEventJK3MP( 9, 1 ) );
static_assert( !jkx::ValidFlightEventJK3MP( 0, 33 ) );
static_assert( !jkx::ValidFlightEventJK3MP( 4, 33 ) );
static_assert( !jkx::ValidFlightEventJK3MP( 8, 33 ) );
static_assert( !jkx::ValidFlightEventJK3MP( 13, 33 ) );
static_assert( jkx::SABER_RETRIEVE_DELAY == 3000 );
static_assert( !jkx::RetrieveSaberJK3MP( 3100, 3100, true ) );
static_assert( jkx::RetrieveSaberJK3MP( 3101, 3100, true ) );
static_assert( !jkx::RetrieveSaberJK3MP( 23100, 3100, false ) );
static_assert( jkx::RetrieveSaberJK3MP( 23101, 3100, false ) );

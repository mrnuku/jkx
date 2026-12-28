// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Flag.h"

// Outcast awards the scorer too, with a single assist even after both plays.
static_assert( jkx::CaptureBonusMP( true, jkx::CaptureAssistsMP( false, true, 25000, 24000, 24500 ) ) == 110 );
static_assert( jkx::CaptureBonusMP( false, jkx::CaptureAssistsMP( false, false, 25000, 24000, 24500 ) ) == 35 );
static_assert( jkx::CaptureAssistsMP( false, false, 25000, 15000, 15001 ) == 1 );
static_assert( jkx::CaptureAssistsMP( false, false, 25000, 15000, 15000 ) == 0 );
static_assert( jkx::CaptureAssistsMP( false, true, 9999, 0, 0 ) == 1 );
static_assert( jkx::CaptureAssistsMP( true, false, 9999, 0, 0 ) == 2 );
static_assert( jkx::CaptureAssistsMP( true, false, 10000, 0, 0 ) == 0 );
static_assert( !jkx::CarrierDangerMP( 1, 0 ) );
static_assert( jkx::CarrierDangerMP( 7994, -5 ) && !jkx::CarrierDangerMP( 7995, -5 ) );
static_assert( jkx::CarrierDangerMP( 10000, 2001 ) && !jkx::CarrierDangerMP( 10000, 2000 ) );
static_assert( jkx::WithinDefenseRadiusMP( 999999.0f ) && !jkx::WithinDefenseRadiusMP( 1000000.0f ) );

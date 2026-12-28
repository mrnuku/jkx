// Copyright (C) 2026 JKX
#include "src/bse/CameraShake.h"
#include "src/game/jkx/gamesys/ViewFeedback.h"

static_assert( openq4::bse::ValidCameraShake( 1, 2, 1500, 400 ) );
static_assert( openq4::bse::ValidCameraShake( 0, 1, 250, 250 ) );
static_assert( !openq4::bse::ValidCameraShake( 0, 1, 0, 250 ) );
static_assert( !openq4::bse::ValidCameraShake( -1, 2, 80, 80 ) );
static_assert( openq4::bse::CameraShakeAmplitude( 2, 200, 0 ) == 2 );
static_assert( openq4::bse::CameraShakeAmplitude( 2, 200, 100 ) == 1 );
static_assert( openq4::bse::CameraShakeAmplitude( 2, 200, 200 ) == 0 );
static_assert( openq4::bse::CameraShakeAmplitude( 2, 200, 201 ) < 0 );
static_assert( openq4::bse::CameraShakeAmplitude( 2, 0, 0 ) < 0 );
// Halfway to the radius halves amplitude. Halfway through the authored
// lifetime the view still moves, even when native attenuation would end it.
static_assert( jkx::ShakeStrength( openq4::bse::CameraShakeAmplitude( 4, 300, 150 ), 250, 500, 90 ) == 1 );
static_assert( jkx::ShakeAmplitude( openq4::bse::CameraShakeAmplitude( 24, 300, 150 ) ) == 12 );

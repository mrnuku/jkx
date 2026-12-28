// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/ActorState.h"

// Server state is a signed integer. Only the low ten bits reach the
// viewer, and zero must undo a profile baked into the converted model.
static_assert( jkx::ModelScaleBitsJK3MP( -25 ) == 999 );
static_assert( jkx::ModelScaleBitsJK3MP( 1025 ) == 1 );
static_assert( jkx::ModelScaleFactorJK3MP( 1024, 1.0f ) == 1.0f );
static_assert( jkx::ModelScaleFactorJK3MP( 125, 1.25f ) == 1.0f );
static_assert( jkx::ModelScaleFactorJK3MP( 75, 1.5f ) == 0.5f );
static_assert( jkx::ModelScaleFactorJK3MP( 0, 0.5f ) == 2.0f );

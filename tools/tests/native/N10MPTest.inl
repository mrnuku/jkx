// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Reaction.h"

namespace {
static_assert( jkx::TrooperPainJK3MP( false, true, false ) );
static_assert( jkx::TrooperPainJK3MP( false, false, true ) );
static_assert( !jkx::TrooperPainJK3MP( false, false, false ) );
static_assert( !jkx::TrooperPainJK3MP( true, true, false ) );
static_assert( !jkx::TrooperPainJK3MP( true, false, true ) );
}

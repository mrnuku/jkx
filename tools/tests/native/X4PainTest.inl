// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/Reaction.h"
#include "../../../src/game/jkx/ai/DroidDeath.h"

namespace {
using jkx::friendlyPain_t;
static_assert( jkx::FriendlyPainJK3MP( false, false, false, true, false ) == friendlyPain_t::Normal );
static_assert( jkx::FriendlyPainJK3MP( true, true, true, true, false ) == friendlyPain_t::Normal );
static_assert( jkx::FriendlyPainJK3MP( true, false, true, false, false ) == friendlyPain_t::Accident );
static_assert( jkx::FriendlyPainJK3MP( true, false, false, true, true ) == friendlyPain_t::Charmed );
static_assert( jkx::FriendlyPainJK3MP( true, false, false, true, false ) == friendlyPain_t::Warn );
static_assert( jkx::FriendlyPainJK3MP( true, false, false, false, false ) == friendlyPain_t::Normal );
static_assert( jkx::ChoosePainJK3MP( false, false, 500, 500, 0 ) );
static_assert( !jkx::ChoosePainJK3MP( false, false, 499, 500, 20 ) );
static_assert( jkx::ChoosePainJK3MP( false, true, 499, 500, 20 ) );
static_assert( !jkx::ChoosePainJK3MP( true, true, 500, 500, 20 ) );
static_assert( !jkx::ChoosePainJK3MP( false, true, 500, 500, -1 ) );
static_assert( !jkx::ProtectPainPoseJK3MP( false, true, true, false ) );
static_assert( jkx::ProtectPainPoseJK3MP( false, true, false, false ) );
static_assert( jkx::ProtectPainPoseJK3MP( false, true, true, true ) );
static_assert( jkx::ProtectPainPoseJK3MP( true, true, true, false ) );
static_assert( jkx::ProbeDeathOffset( ) == 50 && jkx::HeavyDroidDeathOffset( ) == -15 );
static_assert( jkx::MarkDeathRight( 0 ) == 10 && jkx::MarkDeathRight( 1 ) == -10 && jkx::MarkDeathRight( 2 ) == -30 );
}

// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Reaction.h"

namespace {
static_assert( jkx::RetaliateJK3MP( true, 10, true, 4 ) );
static_assert( !jkx::RetaliateJK3MP( true, 9, true, 0 ) );
static_assert( !jkx::RetaliateJK3MP( false, 10, true, 1 ) );
static_assert( jkx::RetaliateJK3MP( false, 0, true, 0 ) );
static_assert( !jkx::RetaliateJK3MP( false, 10, false, 0 ) );
static_assert( !jkx::BeastFlinchJK3MP( false, 100, false ) );
static_assert( jkx::BeastFlinchJK3MP( true, 100, false ) );
static_assert( !jkx::BeastFlinchJK3MP( true, 101, true ) );
static_assert( jkx::DroidPain( true, false, 90, 0, false ) == jkx::droidPain_t::Head );
static_assert( jkx::DroidPain( true, true, 29, 2, false ) == jkx::droidPain_t::None );
static_assert( jkx::DroidPain( false, true, 29, 0, true ) == jkx::droidPain_t::None );
static_assert( jkx::DroidPain( false, true, 30, 2, false ) == jkx::droidPain_t::Spin );
static_assert( jkx::DroidPain( false, false, 29, 0, false ) == jkx::droidPain_t::None );
static_assert( jkx::TrickCostJK3MP( false, false, true ) == 0 );
static_assert( jkx::TrickCostJK3MP( false, true, true ) == 1 );
static_assert( jkx::TrickCostJK3MP( true, false, false ) == 20 );
static_assert( jkx::ConfusionVoiceJK3MP( false, 100, false, 100 ) );
static_assert( !jkx::ConfusionVoiceJK3MP( false, 100, false, 101 ) );
static_assert( jkx::ConfusionVoiceJK3MP( false, 0, true, 101 ) );
}

static_assert( jkx::TrickReactionJK3MP( true, false, true, 3 ) == jkx::trickReactionJK3MP_t::Resist );
static_assert( jkx::TrickReactionJK3MP( true, true, true, 3 ) == jkx::trickReactionJK3MP_t::None );
static_assert( jkx::TrickReactionJK3MP( false, false, false, 2 ) == jkx::trickReactionJK3MP_t::Confuse );
static_assert( jkx::TrickReactionJK3MP( false, false, false, 3 ) == jkx::trickReactionJK3MP_t::None );
static_assert( jkx::TrickReactionJK3MP( false, false, true, 3 ) == jkx::trickReactionJK3MP_t::Charm );
static_assert( !jkx::CharmExpiredJK3MP( 10, 10, true ) && jkx::CharmExpiredJK3MP( 10, 11, true ) );
static_assert( !jkx::CharmExpiredJK3MP( 10, 11, false ) && !jkx::CharmExpiredJK3MP( 0, 1, true ) );

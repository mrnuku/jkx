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
static_assert( jkx::DroidPainJK3MP( true, false, 90, 0, false ) == jkx::droidPain_t::Head );
static_assert( jkx::DroidPainJK3MP( true, true, 29, 2, false ) == jkx::droidPain_t::None );
static_assert( jkx::DroidPainJK3MP( false, true, 29, 0, true ) == jkx::droidPain_t::None );
static_assert( jkx::DroidPainJK3MP( false, true, 30, 2, false ) == jkx::droidPain_t::Spin );
static_assert( jkx::DroidPainJK3MP( false, false, 29, 0, false ) == jkx::droidPain_t::None );
static_assert( jkx::TrickCostJK3MP( false, false, true ) == 0 );
static_assert( jkx::TrickCostJK3MP( false, true, true ) == 1 );
static_assert( jkx::TrickCostJK3MP( true, false, false ) == 20 );
static_assert( jkx::ConfusionVoiceJK3MP( false, 100, false, 100 ) );
static_assert( !jkx::ConfusionVoiceJK3MP( false, 100, false, 101 ) );
static_assert( jkx::ConfusionVoiceJK3MP( false, 0, true, 101 ) );
}

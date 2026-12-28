// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaVoice.h"
#include "../../../src/game/jkx/mp/Communications.h"

static_assert( jkx::OrderRosterJK2MP( true, true, false, true ) );
static_assert( !jkx::OrderRosterJK2MP( true, false, false, true ) );
static_assert( !jkx::OrderRosterJK2MP( true, true, true, true ) );
static_assert( !jkx::OrderRosterJK2MP( false, true, false, true ) );
static_assert( !jkx::OrderRosterJK2MP( true, true, false, false ) );
static_assert( jkx::OrderRecipientJK2MP( -1, 3, 3, -1 ) );
static_assert( !jkx::OrderRecipientJK2MP( -1, 3, 2, -1 ) );
static_assert( !jkx::OrderRecipientJK2MP( 41, 1, 3, 42 ) );
static_assert( jkx::OrderRecipientJK2MP( 41, 1, 3, 41 ) );

static_assert( jkx::VoiceFragRewardJK2MP( false, 0, 2999 ) );
static_assert( !jkx::VoiceFragRewardJK2MP( false, 0, 3000 ) );
static_assert( jkx::VoiceFragRewardJK2MP( false, 6000, 5999 ) );
static_assert( !jkx::VoiceFragRewardJK2MP( false, 6000, 6000 ) );
static_assert( jkx::VoiceFragRewardJK2MP( true, 6000, 6001 ) );
static_assert( jkx::VoiceRewardUntilJK2MP( 7100 ) == 9100 );

static_assert( jkx::VoiceLabelJK3MP( 0 ) == 91206001 );
static_assert( jkx::VoiceLabelJK3MP( 18 ) == 91206042 );
static_assert( jkx::VoiceLabelJK3MP( 28 ) == 91206040 );
static_assert( jkx::VoiceLabelJK3MP( 29 ) == 0 );
static_assert( jkx::VoiceLabelJK3MP( -1 ) == 0 );

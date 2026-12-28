// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Communications.h"

static_assert( jkx::NextOrderJK2MP( 4, false, false ) == 7 );
static_assert( jkx::NextOrderJK2MP( 4, true, true ) == 5 );
static_assert( jkx::NextOrderJK2MP( 4, false, true ) == 6 );
static_assert( jkx::NextOrderJK2MP( 5, true, false ) == 7 );
static_assert( jkx::NextOrderJK2MP( 7, false, false ) == 1 );
static_assert( jkx::SelectMemberJK2MP( 2, 3, true ) == 3 && jkx::SelectMemberJK2MP( 3, 3, true ) == 0 );
static_assert( jkx::SelectMemberJK2MP( 0, 3, false ) == 3 && jkx::SelectMemberJK2MP( 3, 3, false ) == 3 );
static_assert( jkx::VoiceHitJK3MP( 1, 21, 146 ) == 0 && jkx::VoiceHitJK3MP( 1, 21, 165 ) == -1 );
static_assert( jkx::VoiceHitJK3MP( 5, 50, 266 ) == -1 && jkx::VoiceHitJK3MP( 6, 50, 266 ) == 4 );
static_assert( jkx::VoiceHitJK3MP( 5, 100, 337 ) == 4 );
static_assert( jkx::VoiceTitleJK3MP( 6 ) + jkx::VoiceRowsJK3MP( 6 ) == 41 );

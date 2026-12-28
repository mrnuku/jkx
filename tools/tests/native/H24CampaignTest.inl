// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/weapon/SaberReward.h"

static_assert( jkx::SaberStoryJK3SP( true, false, 1 ) == 7 );
static_assert( jkx::SaberStoryJK3SP( false, true, 2 ) == 13 );
static_assert( jkx::SaberStoryJK3SP( false, false, 2 ) == 0 );
static_assert( jkx::SaberStoryJK3SP( false, true, 0 ) == 0 );
static_assert( jkx::SaberStoryJK3SP( true, false, 2 ) == 0 );
static_assert( jkx::StyleFocusJK3SP( 140, 126 ) == -1 );
static_assert( jkx::StyleFocusJK3SP( 141, 125 ) == -1 );
static_assert( jkx::StyleFocusJK3SP( 141, 126 ) == 5 );
static_assert( jkx::StyleFocusJK3SP( 520, 125 ) == -1 );
static_assert( jkx::StyleFocusJK3SP( 320, 60 ) == -1 );
static_assert( jkx::StyleFocusJK3SP( 500, 449 ) == 6 );
static_assert( jkx::StyleFocusJK3SP( 455, 446 ) == -1 );
static_assert( jkx::StyleFocusJK3SP( 456, 444 ) == -1 );

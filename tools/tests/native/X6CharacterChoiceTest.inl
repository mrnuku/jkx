// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/CharacterChoice.h"

static_assert( jkx::CharacterChoiceIndexJK3SP( 6, 5, 1, -1 ) == 0 );
static_assert( jkx::CharacterChoiceIndexJK3SP( 6, 0, -1, -1 ) == 5 );
static_assert( jkx::CharacterChoiceIndexJK3SP( 6, -1, 1, -1 ) == 1 );
static_assert( jkx::CharacterChoiceIndexJK3SP( 1, 0, 1, -1 ) == 0 );
static_assert( jkx::CharacterChoiceIndexJK3SP( 0, 0, -1, -1 ) == -1 );
static_assert( jkx::CharacterChoiceIndexJK3SP( 8, 0, 0, 7 ) == 7 );
static_assert( jkx::CharacterChoiceIndexJK3SP( 8, 0, 0, 8 ) == -1 );
static_assert( jkx::CharacterChoiceIndexJK3SP( 8, 0, 0, -1 ) == -1 );

// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Jedi.h"

static_assert( jkx::JediFollowStepJK3MP( 100, 49, 49, true ) == jkx::jediFollowStep_t::Back );
static_assert( jkx::JediFollowStepJK3MP( 100, 50, 150, false ) == jkx::jediFollowStep_t::Hold );
static_assert( jkx::JediFollowStepJK3MP( 100, 83, 83, true ) == jkx::jediFollowStep_t::Hold );
static_assert( jkx::JediFollowStepJK3MP( 100, 84, 84, true ) == jkx::jediFollowStep_t::Walk );
static_assert( jkx::JediFollowStepJK3MP( 100, 84, 84, false ) == jkx::jediFollowStep_t::Run );
static_assert( jkx::JediFollowStepJK3MP( 100, 133, 133, true ) == jkx::jediFollowStep_t::Run );

// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Reaction.h"
#include "src/game/jkx/sp/ai/Reaction.h"

static_assert( jkx::PainTarget( true, false, false, false, false, true ) == jkx::painTarget_t::Keep );
static_assert( jkx::PainTarget( false, true, false, true, true, true ) == jkx::painTarget_t::Keep );
static_assert( jkx::PainTarget( false, false, true, true, true, false ) == jkx::painTarget_t::Keep );
static_assert( jkx::PainTarget( false, false, false, false, false, false ) == jkx::painTarget_t::Acquire );
static_assert( jkx::PainTarget( false, false, false, true, true, true ) == jkx::painTarget_t::Acquire );
static_assert( jkx::PainTarget( false, false, false, true, false, false ) == jkx::painTarget_t::Keep );
static_assert( jkx::PainTarget( false, false, false, true, false, true ) == jkx::painTarget_t::RememberOnPlayer );
static_assert( !jkx::RememberPain( 0, 0.9f ) && jkx::RememberPain( 0, 0.91f ) );
static_assert( !jkx::RememberPain( 1, 0.5f ) && jkx::RememberPain( 1, 0.51f ) );
static_assert( !jkx::RememberPain( 2, 0.0f ) && jkx::RememberPain( 2, 0.01f ) );
static_assert( jkx::ConfusionCue( false, true, true, 0 ) == 0 );
static_assert( jkx::ConfusionCue( true, false, false, 0 ) == 0 );
static_assert( jkx::ConfusionCue( true, false, true, 0 ) == 1 );
static_assert( jkx::ConfusionCue( true, true, true, 0 ) == 2 );
static_assert( jkx::ConfusionCue( true, true, false, 1 ) == 3 );
static_assert( !jkx::JawaFleeCueJK3( 0, 10, 10, 0 ) );
static_assert( !jkx::JawaFleeCueJK3( 0, 10, 9, 11 ) );
static_assert( !jkx::JawaFleeCueJK3( 1, 10, 9, 10 ) );
static_assert( jkx::JawaFleeCueJK3( 0, 10, 9, 10 ) );

static_assert( jkx::FlinchChanceSP( 1, false, false, true, false, false, false, 7, 7 ) == 1 );
static_assert( jkx::FlinchChanceSP( 1, true, false, true, false, false, false, 7, 7 ) < 0.051f );
static_assert( jkx::FlinchChanceSP( 1, true, true, true, true, false, false, 7, 7 ) == 1.1f );
static_assert( jkx::FlinchChanceSP( 0.5f, false, false, false, true, false, false, 0, 7 ) == 0.25f );
static_assert( jkx::FlinchChanceSP( 0, false, false, false, false, true, false, 0, 7 ) == 1 );
static_assert( jkx::FlinchChanceSP( 0, true, false, false, false, false, true, 0, 7 ) == 1 );
static_assert( jkx::GalakFlinchChanceSP( 201, 99 ) == 0.05f );
static_assert( jkx::GalakFlinchChanceSP( 200, 50 ) == 1.0f );
static_assert( jkx::GalakFlinchChanceSP( 201, 100 ) > 1.0f );

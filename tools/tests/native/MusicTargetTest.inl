// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/MusicTarget.h"
#include "src/game/jkx/sp/script/ScorePolicy.h"
#include "src/game/jkx/common/gamesys/MusicTokens.h"

constexpr jkx::targetMusicTracks_t campaignIntro = jkx::ParseTargetMusic( " music/start.mp3 " );
constexpr jkx::targetMusicTracks_t campaignLoop	 = jkx::ParseTargetMusic( "music/start   \"music/loop 1\" ignored" );
static_assert( jkx::MusicLoopTrack( campaignIntro ) == campaignIntro.intro );
static_assert( jkx::MusicLoopTrack( campaignLoop ) == campaignLoop.loop && campaignLoop.loop[ 11 ] == '1' );
static_assert( jkx::ParseTargetMusic( "  // use the current map" ).intro[ 0 ] == '\0' );

static_assert( jkx::ChangeTargetMusic( jkx::gameVariant_t::JK2SP, false ) );
static_assert( jkx::ChangeTargetMusic( jkx::gameVariant_t::JK3SP, false ) );
static_assert( jkx::ChangeTargetMusic( jkx::gameVariant_t::JK3MP, false ) );
static_assert( !jkx::ChangeTargetMusic( jkx::gameVariant_t::JK2MP, false ) );
static_assert( !jkx::ChangeTargetMusic( jkx::gameVariant_t::NONE, false ) );
static_assert( !jkx::ChangeTargetMusic( jkx::gameVariant_t::JK3MP, true ) );
static_assert( !jkx::ChangeTargetMusic( jkx::gameVariant_t::JK3SP, true ) );
static_assert( !jkx::ChangeTargetMusic( jkx::gameVariant_t::JK2SP, true ) );
static_assert( !jkx::TryScoreProfile( true, false ) );
static_assert( jkx::TryScoreProfile( true, true ) );
static_assert( jkx::TryScoreProfile( false, false ) );

static_assert( jkx::ArenaLevelMusic( jkx::gameVariant_t::JK2MP, false ) );
static_assert( jkx::ArenaLevelMusic( jkx::gameVariant_t::JK3MP, false ) );
static_assert( !jkx::ArenaLevelMusic( jkx::gameVariant_t::JK3MP, true ) );
static_assert( !jkx::ArenaLevelMusic( jkx::gameVariant_t::JK2SP, false ) );
static_assert( !jkx::ArenaLevelMusic( jkx::gameVariant_t::JK3SP, false ) );

static_assert( jkx::TargetMusicFade( true, true, true ) == jkx::targetFade_t::MUTE );
static_assert( jkx::TargetMusicFade( true, true, false ) == jkx::targetFade_t::KEEP );
static_assert( jkx::TargetMusicFade( false, false, true ) == jkx::targetFade_t::MUTE );
static_assert( jkx::TargetMusicFade( false, true, true ) == jkx::targetFade_t::KEEP );
static_assert( jkx::TargetMusicFade( false, true, false ) == jkx::targetFade_t::RESUME );
static_assert( jkx::TargetMusicFade( false, false, false ) == jkx::targetFade_t::KEEP );

static_assert( SCORE_DEAD_SILENCE == 7 && SCORE_BOSS == 8 );
static_assert( jkx::BossMusicState( SCORE_START, false ) == SCORE_EXPLORE );
static_assert( jkx::BossMusicState( SCORE_ACTION, false ) == SCORE_ACTION );
static_assert( jkx::BossMusicState( SCORE_SILENCE, false ) == SCORE_SILENCE );
static_assert( jkx::BossMusicState( SCORE_TRANSITION, false ) == SCORE_TRANSITION );
static_assert( jkx::BossMusicState( SCORE_TRANSITION, true ) == SCORE_BOSS );
static_assert( jkx::BossMusicState( SCORE_DEATH, true ) == SCORE_DEATH );
static_assert( jkx::BossMusicState( SCORE_DEAD_SILENCE, true ) == SCORE_DEAD_SILENCE );
static_assert( !jkx::BossMusicCanYield( false, false ) );
static_assert( jkx::BossMusicCanYield( true, false ) );
static_assert( jkx::BossMusicCanYield( false, true ) );

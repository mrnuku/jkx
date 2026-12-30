// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/hud/Notice.h"

static_assert( jkx::CampaignCaptionBottom( 570, false, 1 ) == 570 );
static_assert( jkx::CampaignCaptionBottom( 570, true, 1 ) == 468 );
static_assert( jkx::CampaignCaptionBottom( 570, false, 2 ) == 468 );
static_assert( jkx::CampaignCaptionBottom( 440, true, 2 ) == 440 );

static_assert( jkx::ObjectiveNoticeSP( jkx::OBJECTIVE_SHOW, 0 ) );
static_assert( jkx::ObjectiveNoticeSP( jkx::OBJECTIVE_SUCCEED, 0 ) );
static_assert( jkx::ObjectiveNoticeSP( jkx::OBJECTIVE_SUCCEED_SILENT, jkx::OBJECTIVE_VISIBLE ) );
static_assert( !jkx::ObjectiveNoticeSP( jkx::OBJECTIVE_SUCCEED_SILENT, jkx::OBJECTIVE_COMPLETE ) );
static_assert( jkx::ObjectiveNoticeSP( jkx::OBJECTIVE_FAIL, jkx::OBJECTIVE_VISIBLE ) );
static_assert( !jkx::ObjectiveNoticeSP( jkx::OBJECTIVE_FAIL, jkx::OBJECTIVE_FAILED ) );
static_assert( !jkx::ObjectiveNoticeSP( jkx::OBJECTIVE_HIDE, jkx::OBJECTIVE_VISIBLE ) );
static_assert( jkx::ObjectiveNoticeY( false, false ) == 345 && jkx::ObjectiveNoticeY( false, true ) == 370 );
static_assert( jkx::ObjectiveNoticeY( true, false ) == 30 && jkx::ObjectiveNoticeY( true, true ) == 30 );
static_assert( jkx::MessageLitJK2SP( false, true, true, 599 ) );
static_assert( !jkx::MessageLitJK2SP( false, true, true, 600 ) );
static_assert( !jkx::MessageLitJK2SP( true, true, true, 1200 ) );
static_assert( !jkx::MessageLitJK2SP( false, false, true, 1200 ) );

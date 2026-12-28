// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Investigation.h"

static_assert( !jkx::HostileDanger( jkx::alertLevel_t::DISCOVERED, false, false, false ) );
static_assert( !jkx::HostileDanger( jkx::alertLevel_t::DANGER, true, true, false ) );
static_assert( !jkx::HostileDanger( jkx::alertLevel_t::DANGER_GREAT, true, false, true ) );
static_assert( jkx::HostileDanger( jkx::alertLevel_t::DANGER, false, false, false ) );
static_assert( jkx::HostileDanger( jkx::alertLevel_t::DANGER, true, false, false ) );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK2SP, jkx::alertLevel_t::DANGER, false, true, 10 ) ==
			   jkx::dangerReaction_t::LONG_FLEE );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK3MP, jkx::alertLevel_t::DANGER, false, true, 10 ) ==
			   jkx::dangerReaction_t::LONG_FLEE );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK2MP, jkx::alertLevel_t::DANGER_GREAT, false, false, 0 ) ==
			   jkx::dangerReaction_t::Ignore );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK3SP, jkx::alertLevel_t::DANGER, false, true, 0 ) ==
			   jkx::dangerReaction_t::SHORT_FLEE );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK3SP, jkx::alertLevel_t::DANGER, false, true, 1 ) ==
			   jkx::dangerReaction_t::Duck );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK3SP, jkx::alertLevel_t::DANGER, false, true, 10 ) ==
			   jkx::dangerReaction_t::Duck );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK3SP, jkx::alertLevel_t::DANGER, false, false, 10 ) ==
			   jkx::dangerReaction_t::LONG_FLEE );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK3SP, jkx::alertLevel_t::DANGER_GREAT, true, false, 0 ) ==
			   jkx::dangerReaction_t::Ignore );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK3SP, jkx::alertLevel_t::DANGER_GREAT, false, true, 1 ) ==
			   jkx::dangerReaction_t::LONG_FLEE );
static_assert( jkx::SeekHiddenCover( jkx::alertLevel_t::DANGER, false, 1, 10 ) );
static_assert( !jkx::SeekHiddenCover( jkx::alertLevel_t::DANGER, false, 2, 10 ) );
static_assert( !jkx::SeekHiddenCover( jkx::alertLevel_t::DANGER, false, 1, 11 ) );
static_assert( jkx::SeekHiddenCover( jkx::alertLevel_t::DANGER, true, 2, 11 ) );
static_assert( jkx::SeekHiddenCover( jkx::alertLevel_t::DANGER_GREAT, false, 2, 11 ) );
static_assert( jkx::PatrolDangerCheck( jkx::gameVariant_t::JK3SP, false ) );
static_assert( !jkx::PatrolDangerCheck( jkx::gameVariant_t::JK2SP, false ) );
static_assert( jkx::PatrolDangerCheck( jkx::gameVariant_t::JK2SP, true ) );
static_assert( !jkx::PatrolDangerCheck( jkx::gameVariant_t::JK3MP, false ) );
static_assert( jkx::InvestigationCount( 0, false ) == 1 && jkx::InvestigationCount( 1, true ) == 3 &&
			   jkx::InvestigationCount( 3, true ) == 4 );
static_assert( jkx::InvestigationQuarter( 249, 1000 ) == 0 && jkx::InvestigationQuarter( 250, 1000 ) == 1 );
static_assert( jkx::InvestigationYaw( jkx::InvestigationQuarter( 499, 1000 ) ) == 0 );
static_assert( jkx::InvestigationYaw( jkx::InvestigationQuarter( 500, 1000 ) ) == 45 );
static_assert( jkx::InvestigationYaw( jkx::InvestigationQuarter( 750, 1000 ) ) == -45 );

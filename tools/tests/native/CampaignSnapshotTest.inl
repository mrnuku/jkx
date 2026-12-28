// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/Snapshot.h"

static_assert( jkx::ActorHistoryResetSP( jkx::gameVariant_t::JK2SP, true, true ) == jkx::historyResetSP_t::PoseAndView );
static_assert( jkx::ActorHistoryResetSP( jkx::gameVariant_t::JK3SP, true, true ) == jkx::historyResetSP_t::PoseAndView );
static_assert( jkx::ActorHistoryResetSP( jkx::gameVariant_t::JK2SP, true, false ) == jkx::historyResetSP_t::Pose );
static_assert( jkx::ActorHistoryResetSP( jkx::gameVariant_t::JK3SP, true, false ) == jkx::historyResetSP_t::Pose );
static_assert( jkx::ActorHistoryResetSP( jkx::gameVariant_t::JK3SP, false, false ) == jkx::historyResetSP_t::None );
static_assert( jkx::ActorHistoryResetSP( jkx::gameVariant_t::JK2MP, true, true ) == jkx::historyResetSP_t::None );
static_assert( jkx::ActorHistoryResetSP( jkx::gameVariant_t::JK3MP, true, true ) == jkx::historyResetSP_t::None );
static_assert( jkx::ActorHistoryResetSP( jkx::gameVariant_t::NONE, true, true ) == jkx::historyResetSP_t::None );

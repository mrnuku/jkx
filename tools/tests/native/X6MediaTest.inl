// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/gamesys/MapMedia.h"

static_assert( !jkx::RegisterAnnouncementMP( jkx::gameVariant_t::NONE, 1, true, true ) );
static_assert( !jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK2SP, 35, false, false ) );
static_assert( !jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK3SP, 5, false, false ) );
static_assert( jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK2MP, 32, false, false ) );
static_assert( !jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK3MP, 32, false, false ) );
static_assert( jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK3MP, 32, true, false ) );
static_assert( jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK3MP, 38, false, false ) );
static_assert( !jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK3MP, 39, true, false ) );
static_assert( jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK3MP, 39, true, true ) );
static_assert( jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK2MP, 43, true, false ) );
static_assert( jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK3MP, 46, true, true ) );
static_assert( !jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK3MP, 47, true, true ) );
static_assert( jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK2MP, 50, true, true ) );
static_assert( !jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK2MP, 50, true, false ) );
static_assert( jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK2MP, 52, false, false ) );
static_assert( !jkx::RegisterAnnouncementMP( jkx::gameVariant_t::JK3MP, 52, false, false ) );

// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/TargetActions.h"
#include "src/game/jkx/jk3mp/ScriptSound.h"

static_assert( jkx::TargetPrintPackage( jkx::gameVariant_t::JK3MP, "@MP_SVGAME_PLCONNECT" ) );
static_assert( !jkx::TargetPrintPackage( jkx::gameVariant_t::JK3MP, "@@@PLCONNECT" ) );
static_assert( !jkx::TargetPrintPackage( jkx::gameVariant_t::JK3MP, "@@note" ) );
static_assert( !jkx::TargetPrintPackage( jkx::gameVariant_t::JK2MP, "@MP_SVGAME_PLCONNECT" ) );
static_assert( !jkx::TargetPrintPackage( jkx::gameVariant_t::JK3SP, "@MENUS_WRONG_WAY" ) );
static_assert( *jkx::CenterPrintJK3MP( "!@MP_SVGAME_PLCONNECT" ) == '@' );

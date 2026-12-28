// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/PresentationPose.h"

namespace {
using jkx::ActorRadius;
using jkx::gameVariant_t;
using jkx::radiusRole_t;
using jkx::SamePoseBinding;

static_assert( ActorRadius( gameVariant_t::NONE, radiusRole_t::Ordinary, 48, 0, 0 ) == 0 );
static_assert( ActorRadius( gameVariant_t::JK2SP, radiusRole_t::Ordinary, 48, 0, 0 ) == 48 );
static_assert( ActorRadius( gameVariant_t::JK2SP, radiusRole_t::PilotWalker, 200, 0, 0 ) == 320 );
static_assert( ActorRadius( gameVariant_t::JK3SP, radiusRole_t::Ordinary, 0, 0, 0 ) == 60 );
static_assert( ActorRadius( gameVariant_t::JK3SP, radiusRole_t::Ordinary, 48, 75, 0 ) == 75 );
static_assert( ActorRadius( gameVariant_t::JK3SP, radiusRole_t::SandCreature, 32, 75, 0 ) == 256 );
static_assert( ActorRadius( gameVariant_t::JK3SP, radiusRole_t::Rancor, 32, 75, 0 ) == 150 );
static_assert( ActorRadius( gameVariant_t::JK3SP, radiusRole_t::MutantRancor, 32, 75, 0 ) == 300 );
static_assert( ActorRadius( gameVariant_t::JK2MP, radiusRole_t::Ordinary, 32, 0, 0 ) == 64 );
static_assert( ActorRadius( gameVariant_t::JK3MP, radiusRole_t::Ordinary, 32, 0, 0 ) == 64 );
static_assert( ActorRadius( gameVariant_t::JK3MP, radiusRole_t::Wampa, 32, 0, 0 ) == 80 );
static_assert( ActorRadius( gameVariant_t::JK3MP, radiusRole_t::Rancor, 32, 0, 0 ) == 255 );
static_assert( ActorRadius( gameVariant_t::JK3MP, radiusRole_t::Vehicle, 32, 0, 0 ) == 255 );
static_assert( ActorRadius( gameVariant_t::JK3MP, radiusRole_t::Vehicle, 32, 255, 640 ) == 640 );
static_assert( SamePoseBinding( 0, 0, 1, 2, -1, 3, true, false ) );
static_assert( SamePoseBinding( 42, 42, 1, 1, -1, -1, true, true ) );
static_assert( !SamePoseBinding( 42, 0, 1, 1, -1, -1, true, true ) );
static_assert( !SamePoseBinding( 42, 43, 1, 1, -1, -1, true, true ) );
static_assert( !SamePoseBinding( 42, 42, 1, 2, -1, -1, true, true ) );
static_assert( !SamePoseBinding( 42, 42, -1, -1, 1, 2, true, true ) );
static_assert( !SamePoseBinding( 42, 42, 1, 1, -1, -1, true, false ) );
} // namespace

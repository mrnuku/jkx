// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/Corpse.h"

namespace {
using corpseVariant_t = jkx::gameVariant_t;
using corpseClass_t	  = jkx::corpseKind_t;
static_assert( !jkx::CorpseVariant( corpseVariant_t::JK2MP ) );
static_assert( !jkx::CorpseVariant( corpseVariant_t::NONE ) );
static_assert( jkx::BodyRemovalPadTime( corpseVariant_t::JK2SP, corpseClass_t::ORDINARY, 0 ) == 10000 );
static_assert( jkx::BodyRemovalPadTime( corpseVariant_t::JK3MP, corpseClass_t::ORDINARY, 30 ) == 10000 );
static_assert( jkx::BodyRemovalPadTime( corpseVariant_t::JK3SP, corpseClass_t::ORDINARY, 0 ) < 0 );
static_assert( jkx::BodyRemovalPadTime( corpseVariant_t::JK3SP, corpseClass_t::PROTOCOL, 5 ) == 5000 );
static_assert( jkx::BodyRemovalPadTime( corpseVariant_t::JK3SP, corpseClass_t::DROID, 0 ) == 0 );
static_assert( jkx::CorpseRetireDelay( corpseVariant_t::JK3SP, corpseClass_t::EXPLODES ) == 50 );
static_assert( jkx::CorpseRetireDelay( corpseVariant_t::JK2SP, corpseClass_t::INTERROGATOR ) == 100 );
static_assert( jkx::CorpseRetireDelay( corpseVariant_t::JK3MP, corpseClass_t::DROID ) == 800 );
static_assert( jkx::CorpseRetireDelay( corpseVariant_t::JK2SP, corpseClass_t::ORDINARY ) == 400 );
static_assert( jkx::KeepSolidCorpse( corpseClass_t::ORDINARY, 500 ) );
static_assert( !jkx::KeepSolidCorpse( corpseClass_t::ORDINARY, 501 ) );
static_assert( jkx::KeepSolidCorpse( corpseClass_t::MARK1, 2000 ) );
static_assert( jkx::KeepSolidCorpse( corpseClass_t::INTERROGATOR, 501 ) );
static_assert( jkx::CheckCorpseView( corpseVariant_t::JK3SP, corpseClass_t::PROTOCOL, false ) );
static_assert( !jkx::CheckCorpseView( corpseVariant_t::JK3MP, corpseClass_t::PROTOCOL, true ) );
static_assert( jkx::CorpseInView( -90, 110 ) && !jkx::CorpseInView( 90, -111 ) );
static_assert( jkx::KeepCorpse( corpseVariant_t::JK2SP, corpseClass_t::ORDINARY, false, false ) );
static_assert( jkx::KeepCorpse( corpseVariant_t::JK3SP, corpseClass_t::ORDINARY, true, true ) );
static_assert( jkx::KeepCorpse( corpseVariant_t::JK2SP, corpseClass_t::GALAK, true, false ) );
static_assert( !jkx::KeepCorpse( corpseVariant_t::JK3SP, corpseClass_t::EXPLODES, false, false ) );
}

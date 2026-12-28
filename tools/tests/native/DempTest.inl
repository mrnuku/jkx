// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/Demp.h"

static_assert( jkx::DempTapMP( 699 ) && !jkx::DempTapMP( 700 ) );
static_assert( jkx::DempDamageMP( 1, true ) == 1 );
static_assert( jkx::DempDamageMP( 1, false ) == 8 );
static_assert( jkx::DempDamageMP( 2, false ) == 12 );
static_assert( jkx::DempDamageMP( 3, false ) == 19 );

static_assert( jkx::DempOwner( jkx::gameVariant_t::JK2SP, false, false ) );
static_assert( jkx::DempOwner( jkx::gameVariant_t::JK2MP, true, false ) );
static_assert( !jkx::DempOwner( jkx::gameVariant_t::JK2MP, false, true ) );
static_assert( jkx::DempOwner( jkx::gameVariant_t::JK3MP, false, true ) );
static_assert( !jkx::DempOwner( jkx::gameVariant_t::JK3MP, false, false ) );

static_assert( jkx::DempRadius( jkx::gameVariant_t::JK2SP, 650, 3 ) == 25.0f );
static_assert( jkx::DempRadius( jkx::gameVariant_t::JK3SP, 1300, 3 ) == 200.0f );
static_assert( jkx::DempRadius( jkx::gameVariant_t::JK2MP, 400, 1 ) == 25.0f );
static_assert( jkx::DempRadius( jkx::gameVariant_t::JK3MP, 800, 2 ) > 239.99f );
static_assert( jkx::DempRadius( jkx::gameVariant_t::JK3MP, 800, 2 ) < 240.01f );
static_assert( jkx::DempRadius( jkx::gameVariant_t::JK2MP, 800, 3 ) == 360.0f );
static_assert( jkx::DempRadius( jkx::gameVariant_t::JK3MP, 832, 3 ) > 360.0f );

static_assert( jkx::DempPulseHit( jkx::gameVariant_t::JK2SP, 1, true, 10, 10, 20 ) );
static_assert( !jkx::DempPulseHit( jkx::gameVariant_t::JK3SP, 3, false, 9.99f, 10, 20 ) );
static_assert( !jkx::DempPulseHit( jkx::gameVariant_t::JK2MP, 1, true, 10, 10, 20 ) );
static_assert( !jkx::DempPulseHit( jkx::gameVariant_t::JK3MP, 2, false, 20, 10, 20 ) );
static_assert( jkx::DempPulseHit( jkx::gameVariant_t::JK3MP, 3, false, 2, 50.9f, 70 ) );
static_assert( !jkx::DempPulseHit( jkx::gameVariant_t::JK2MP, 3, false, 1.99f, 50.9f, 70 ) );

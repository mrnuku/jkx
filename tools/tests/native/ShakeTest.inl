#include "src/game/jkx/jk3mp/entity/ShakePolicy.h"

static_assert( jkx::SendShake( jkx::gameVariant_t::JK3MP, false, true, -1 ) );
static_assert( jkx::SendShake( jkx::gameVariant_t::JK3MP, false, false, 0 ) );
static_assert( !jkx::SendShake( jkx::gameVariant_t::JK3MP, false, false, -1 ) );
static_assert( !jkx::SendShake( jkx::gameVariant_t::JK3MP, true, true, -1 ) );
static_assert( !jkx::SendShake( jkx::gameVariant_t::JK2MP, false, true, -1 ) );
static_assert( !jkx::SendShake( jkx::gameVariant_t::JK3SP, false, true, -1 ) );
static_assert( !jkx::SendShake( jkx::gameVariant_t::JK2SP, false, true, -1 ) );
static_assert( jkx::ShakeFov( jkx::gameVariant_t::JK3MP, 110.0f ) == 90.0f );
static_assert( jkx::ShakeFov( jkx::gameVariant_t::JK3SP, 110.0f ) == 110.0f );

#include "src/game/jkx/entity/WeatherPolicy.h"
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

static_assert( jkx::OutsideShakeAmplitude( jkx::gameVariant_t::JK3SP, true, 1 ) == 0.45f );
static_assert( jkx::OutsideShakeAmplitude( jkx::gameVariant_t::JK3SP, true, 2 ) == 0.45f );
static_assert( jkx::OutsideShakeAmplitude( jkx::gameVariant_t::JK3SP, true, 0.5f ) == 0.225f );
static_assert( !jkx::OutsideShakeAmplitude( jkx::gameVariant_t::JK3SP, true, 0 ) );
static_assert( !jkx::OutsideShakeAmplitude( jkx::gameVariant_t::JK3SP, false, 1 ) );
static_assert( !jkx::OutsideShakeAmplitude( jkx::gameVariant_t::JK2SP, true, 1 ) );
static_assert( !jkx::OutsideShakeAmplitude( jkx::gameVariant_t::JK2MP, true, 1 ) );
static_assert( !jkx::OutsideShakeAmplitude( jkx::gameVariant_t::JK3MP, true, 1 ) );

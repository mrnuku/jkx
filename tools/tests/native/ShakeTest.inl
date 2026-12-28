// Copyright (C) 2026 JKX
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

constexpr bool CheckWeatherSamples( ) {
	using jkx::weatherKind_t;
	jkx::weatherSample_t sample;
	sample.Add( weatherKind_t::FOG, 0 );
	if ( sample.Fizz( ) != 0 || sample.acid || sample.water ) {
		return false;
	}
	sample.Add( weatherKind_t::SNOW, jkx::WeatherCloud( weatherKind_t::SNOW ).gravity );
	if ( sample.Fizz( ) != 0.015f || sample.acid || sample.water != 1 ) {
		return false;
	}
	sample.Add( weatherKind_t::ACID_RAIN, jkx::WeatherCloud( weatherKind_t::ACID_RAIN ).gravity );
	sample.Add( weatherKind_t::DUST, 0 );
	sample.Add( weatherKind_t::HEAVY_FOG, 0 );
	return sample.acid && sample.water == 3 && sample.Fizz( ) == ( 0.015f + 0.1f ) / 3;
}

static_assert( CheckWeatherSamples( ) );
static_assert( !jkx::WeatherGusting( 1000 ) && jkx::WeatherGusting( 1000.25f ) );
static_assert( !jkx::InsideWindAxis( -1, -1, 1 ) && jkx::InsideWindAxis( 0, -1, 1 ) &&
			   !jkx::InsideWindAxis( 1, -1, 1 ) );

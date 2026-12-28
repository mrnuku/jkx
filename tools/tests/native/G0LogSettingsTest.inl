// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ClientInfoLog.h"

static_assert( jkx::LogClientInfoJK3MP( jkx::gameVariant_t::JK3MP, false, true ) );
static_assert( !jkx::LogClientInfoJK3MP( jkx::gameVariant_t::JK3MP, true, true ) );
static_assert( !jkx::LogClientInfoJK3MP( jkx::gameVariant_t::JK3MP, false, false ) );
static_assert( !jkx::LogClientInfoJK3MP( jkx::gameVariant_t::JK2MP, false, true ) );
static_assert( !jkx::LogClientInfoJK3MP( jkx::gameVariant_t::JK3SP, false, true ) );
static_assert( !jkx::LogClientInfoJK3MP( jkx::gameVariant_t::JK2SP, false, true ) );

static bool CheckClientInfoLogJK3MP( ) {
	struct sampleInfo_t {
		const char *GetString( const char *key ) const {
			if ( !strcmp( key, "ui_name" ) ) {
				return "Pilot";
			}
			if ( !strcmp( key, "model" ) ) {
				return "kyle\n\"";
			}
			if ( !strcmp( key, "siegeclass" ) ) {
				return "Scout";
			}
			if ( !strcmp( key, "ui_team" ) || !strcmp( key, "color1" ) || !strcmp( key, "color2" ) ||
				 !strcmp( key, "ui_handicap" ) || !strcmp( key, "saber1" ) || !strcmp( key, "saber2" ) ) {
				return "";
			}
			return "private";
		}
	};

	mpModLogLine_t line;
	jkx::PublicClientInfoJK3MP( line, sampleInfo_t( ), false );
	if ( strcmp( line.text, "{\"n\":\"Pilot\",\"model\":\"kyle\\u000a\\\"\"}\n" ) ) {
		return false;
	}
	jkx::PublicClientInfoJK3MP( line, sampleInfo_t( ), true );
	return !strcmp( line.text, "{\"n\":\"Pilot\",\"model\":\"kyle\\u000a\\\"\",\"siegeclass\":\"Scout\"}\n" );
}

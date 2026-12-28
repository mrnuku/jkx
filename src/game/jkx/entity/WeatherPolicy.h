// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
enum class weatherKind_t {
	NONE,
	RAIN,
	LIGHT_RAIN,
	HEAVY_RAIN,
	ACID_RAIN,
	SNOW,
	WIND,
	WIND_ZONE,
	PUFF,
	DUST,
	FOG,
	LIGHT_FOG,
	HEAVY_FOG
};

struct weatherCloud_t {
	const char *image;
	int			count;
	float		width;
	float		height;
	float		gravity;
	float		fade;
	float		color[ 4 ];
};

// Renderer defaults and overrides from R_WorldEffectCommand. The original
// Outcast CRainSystem and CSnowSystem drive velocities directly. Snow is
// untextured there, while Academy's snowflake1.bmp resolves to retail TGA.
constexpr weatherCloud_t WeatherCloud( weatherKind_t kind, gameVariant_t variant = gameVariant_t::JK3SP ) {
	if ( variant == gameVariant_t::JK2SP ) {
		if ( kind == weatherKind_t::RAIN ) {
			return { "gfx/world/rain.jpg", 500, 0.2f, 5, 0, 0, { 1, 1, 1, 0.15f } };
		}
		if ( kind == weatherKind_t::SNOW ) {
			return { "_white", 1000, 2, 2, 0, 0, { 0.8f, 0.8f, 0.8f, 0.4f } };
		}
	}
	if ( variant != gameVariant_t::JK3SP && variant != gameVariant_t::JK3MP ) {
		return { };
	}
	switch ( kind ) {
		case weatherKind_t::LIGHT_RAIN:
		case weatherKind_t::RAIN:
			return { "gfx/world/rain.jpg",		kind == weatherKind_t::LIGHT_RAIN ? 500 : 1000, 1.2f, 80, 2000, 100,
					 { 0.5f, 0.5f, 0.5f, 0.5f } };
		case weatherKind_t::HEAVY_RAIN:
			return { "gfx/world/rain.jpg", 1000, 1.2f, 80, 2800, 15, { 0.5f, 0.5f, 0.5f, 0.5f } };
		case weatherKind_t::ACID_RAIN:
			return { "gfx/world/rain.jpg", 1000, 2, 80, 2000, 100, { 0.34f, 0.70f, 0.34f, 0.70f } };
		case weatherKind_t::SNOW:
			return { "gfx/effects/snowflake1.tga", 1000, 1, 1, 300, 10, { 0.75f, 0.75f, 0.75f, 0.75f } };
		case weatherKind_t::DUST:
			return { "gfx/effects/snowpuff1.tga", 0, 1.2f, 1.2f, 0, 10, { 0.75f, 0.75f, 0.75f, 0.75f } };
		case weatherKind_t::FOG:
			return { "gfx/effects/alpha_smoke2b.tga", 60, 70, 70, 0, 5, { 0.2f, 0.2f, 0.2f, 0.2f } };
		case weatherKind_t::LIGHT_FOG:
			return { "gfx/effects/alpha_smoke2b.tga", 40, 100, 100, 0, 0.1f, { 0.19f, 0.6f, 0.7f, 0.12f } };
		case weatherKind_t::HEAVY_FOG:
			return { "gfx/effects/alpha_smoke2b.tga", 70, 100, 100, 0, 1, { 0.3f, 0.3f, 0.3f, 0.3f } };
		default:
			return { };
	}
}

struct weatherPolicy_t {
	weatherKind_t kind		   = weatherKind_t::NONE;
	int			  count		   = 0;
	float		  speed		   = 0;
	bool		  wind		   = false;
	bool		  constantWind = false;
	bool		  gustingWind  = false;
	bool		  snowWind	   = false;
	bool		  fog		   = false;
	bool		  lightFog	   = false;
	bool		  heavyFog	   = false;
	bool		  lightning	   = false;
	bool		  outsideShake = false;
};

// The two Academy renderers have different MAX_WIND_ZONES capacities.
constexpr int WeatherWindLimit( gameVariant_t variant ) {
	return variant == gameVariant_t::JK3MP ? 10 : 12;
}

constexpr bool WeatherClass( const char *name, const char *lower ) {
	while ( *name && *lower ) {
		const char c = *name++;
		if ( ( c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c ) != *lower++ ) {
			return false;
		}
	}
	return !*name && !*lower;
}

// R_GetChanceOfSaberFizz averages the individual water systems, irrespective
// of particle count. Fog has no water flag. Even zero-gravity space dust has it.
struct weatherSample_t {
	float chance = 0;
	int	  water	 = 0;
	bool  acid	 = false;

	constexpr void Add( weatherKind_t kind, float gravity ) {
		switch ( kind ) {
			case weatherKind_t::ACID_RAIN:
			case weatherKind_t::RAIN:
			case weatherKind_t::LIGHT_RAIN:
			case weatherKind_t::HEAVY_RAIN:
			case weatherKind_t::SNOW:
			case weatherKind_t::DUST:
				acid = acid || kind == weatherKind_t::ACID_RAIN;
				chance += gravity / 20000.0f;
				++water;
				break;
			default:
				break;
		}
	}

	constexpr float Fizz( ) const {
		return water ? chance / water : 0.0f;
	}
};

constexpr bool WeatherGusting( float speed ) {
	return speed > 1000.0f;
}

constexpr bool InsideWindAxis( float point, float low, float high ) {
	return point > low && point < high;
}

constexpr float OutsideShakeAmplitude( gameVariant_t variant, bool outside, float scale ) {
	if ( variant != gameVariant_t::JK3SP || !outside || scale <= 0 ) {
		return 0;
	}
	return 0.45f * ( scale < 1 ? scale : 1 );
}

constexpr int WeatherCount( int count, float scale ) {
	if ( count <= 0 || !( scale > 0 ) ) {
		return 0;
	}
	const float particles = count * scale;
	return particles >= 2147483648.0f ? 2147483647 : int( particles );
}

constexpr weatherPolicy_t WeatherPolicy( gameVariant_t variant, const char *classname, int spawnflags, int count,
										 float speed, float scale ) {
	weatherPolicy_t policy;
	if ( !classname || variant == gameVariant_t::JK2MP || variant == gameVariant_t::NONE ) {
		return policy;
	}
	const bool rain = WeatherClass( classname, "fx_rain" );
	const bool snow = WeatherClass( classname, "fx_snow" );
	if ( variant == gameVariant_t::JK2SP ) {
		// OpenJK scales the original count at spawn and requests wind for
		// both systems. The released renderer supplied its own gusts.
		if ( ( rain || snow ) && scale > 0 ) {
			policy.kind = rain ? weatherKind_t::RAIN : weatherKind_t::SNOW;
			// Q3Weather writes the spawn default only when count was absent.
			policy.count = WeatherCount( count, scale );
			policy.wind	 = true;
		}
		return policy;
	}
	const bool campaign = variant == gameVariant_t::JK3SP;
	if ( rain ) {
		// OpenJK added flag selection to MP, retaining the original plain
		// rain when no flags are supplied. SP heavy rain also starts thunder.
		if ( !campaign && !spawnflags ) {
			policy.kind = weatherKind_t::RAIN;
		} else if ( spawnflags & 1 ) {
			policy.kind = weatherKind_t::LIGHT_RAIN;
		} else if ( spawnflags & 2 ) {
			policy.kind = weatherKind_t::RAIN;
		} else if ( spawnflags & 4 ) {
			policy.kind		= weatherKind_t::HEAVY_RAIN;
			policy.heavyFog = true;
		} else if ( spawnflags & 8 ) {
			policy.kind = weatherKind_t::ACID_RAIN;
		} else if ( campaign ) {
			// OpenJK 102bfa5b restores a drizzle and wind for legacy maps.
			policy.kind = weatherKind_t::LIGHT_RAIN;
			policy.wind = true;
		}
		policy.lightning	= campaign && ( policy.heavyFog || ( spawnflags & 64 ) );
		policy.outsideShake = campaign && ( spawnflags & 16 );
		policy.fog			= ( spawnflags & 32 ) != 0;
	} else if ( snow ) {
		if ( !campaign ) {
			policy.kind		= weatherKind_t::SNOW;
			policy.snowWind = true;
			policy.fog		= true;
		} else if ( scale != 0 ) {
			// The renderer recognizes only "snow". The lightsnow and
			// heavysnow tokens do not create a cloud, but mist is independent.
			if ( !( spawnflags & 1 ) && ( ( spawnflags & 2 ) || !( spawnflags & 4 ) ) ) {
				policy.kind = weatherKind_t::SNOW;
			}
			policy.fog = !( spawnflags & 7 ) || ( spawnflags & 8 );
		}
	} else if ( WeatherClass( classname, "fx_wind" ) && ( !campaign || scale > 0 ) ) {
		// Independent flags can layer normal, constant and gusting wind.
		// OpenJK 51d18b3c adds the MP producer. Neither renderer implements swirl.
		policy.kind			= weatherKind_t::WIND;
		policy.speed		= speed;
		policy.wind			= ( spawnflags & 1 ) != 0;
		policy.constantWind = ( spawnflags & 2 ) != 0;
		policy.gustingWind	= ( spawnflags & 4 ) != 0;
		policy.fog			= ( spawnflags & 32 ) != 0;
		policy.lightFog		= ( spawnflags & 64 ) != 0;
	} else if ( campaign && WeatherClass( classname, "fx_wind_zone" ) && scale > 0 ) {
		policy.kind	 = weatherKind_t::WIND_ZONE;
		policy.speed = speed;
	} else if ( campaign && WeatherClass( classname, "fx_puff" ) && scale > 0 ) {
		// Preserve the puff command count. No corresponding particle cloud
		// exists in the Academy renderer.
		policy.kind	 = weatherKind_t::PUFF;
		policy.count = WeatherCount( count, scale );
		return policy;
	} else if ( !campaign && WeatherClass( classname, "fx_spacedust" ) ) {
		policy.kind = weatherKind_t::DUST;
		// G_EffectIndex sends the actual count, even if the key is absent.
		policy.count = count > 0 ? count : 0;
		return policy;
	}
	policy.count = WeatherCloud( policy.kind, variant ).count;
	return policy;
}
} // namespace jkx

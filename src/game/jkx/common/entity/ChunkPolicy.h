// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

enum class chunkMaterial_t {
	Metal,
	Glass,
	Electrical,
	ElecMetal,
	DarkStone,
	LightStone,
	GlassMetal,
	Metal2,
	None,
	GreyStone,
	Metal3,
	Crate1,
	Grate,
	Rope,
	Crate2,
	WhiteMetal,
	SnowyRock
};

struct chunkMedia_t {
	const char *model;
	const char *sound;
	const char *bounce;
	float		speed;
	const char *effect;
	int			bursts;
};

constexpr bool StoneChips( chunkMaterial_t material ) {
	return material == chunkMaterial_t::DarkStone || material == chunkMaterial_t::LightStone ||
		   material == chunkMaterial_t::GreyStone || material == chunkMaterial_t::SnowyRock;
}

constexpr int FragmentAlpha( bool arena, bool settled, int remaining ) {
	// SP fades even while falling. MP only fades resting pieces.
	const int interval = arena ? 2000 : 1000;
	if ( ( arena && !settled ) || remaining >= interval ) {
		return 255;
	}
	const int alpha = remaining * 255 / interval;
	return arena && alpha < 1 ? 1 : alpha;
}

constexpr int CampaignChunks( int count, float radius, bool pain ) {
	// Only the arena event truncates to a byte. Bound SP at Raven's
	// local entity pool instead of wrapping a large designer multiplier.
	if ( pain || !( radius > 0 ) ) {
		return count;
	}
	return count * radius >= 512 ? 512 : int( count * radius );
}

// CG_CreateDebris increments by ten while below the diagonal. The last
// fractional piece counts, and the local entity pool holds 512 at most.
constexpr int DebrisCountJK2MP( float diagonal ) {
	if ( !( diagonal > 0 ) ) {
		return 0;
	}
	if ( diagonal >= 5120 ) {
		return 512;
	}
	const int whole = int( diagonal / 10 );
	return whole + ( whole * 10 < diagonal );
}

constexpr float DebrisOffsetJK2MP( float halfExtent, int draw ) {
	// Preserve the two branches. The negative half includes the edge
	// and the positive half stops short of it.
	return draw > halfExtent ? draw - halfExtent : -float( draw );
}

constexpr int CampaignChunkBase( bool model, int draw ) {
	return ( model ? 20 : 18 ) + draw;
}

constexpr int ChunkSize( float size ) {
	return size > 48.0f ? 2 : size > 24.0f ? 1 : 0;
}

constexpr int ChunkBursts( const chunkMedia_t &profile, int size ) {
	return profile.effect ? profile.bursts + 7 * size : 0;
}

constexpr int ChunkCount( int count, float radius, bool pain ) {
	// Scale the number after sizing the chunks. Only pain rounds up.
	const float scaled = radius > 0.0f ? count * radius : float( count );
	if ( !( scaled >= 0.0f && scaled < 2147483648.0f ) ) {
		return 0;
	}
	const int whole = int( scaled );
	// Raven's EV_DEBRIS transmits eventParm as eight bits.
	return ( whole + ( pain && scaled > whole ? 1 : 0 ) ) & 255;
}

constexpr chunkMedia_t ChunkMedia( chunkMaterial_t material, int size, bool second ) {
	switch ( material ) {
		case chunkMaterial_t::Glass:
			return { nullptr, "snd_glass", nullptr, 0, "fx_glassbreak", 5 };
		case chunkMaterial_t::Grate:
			return { nullptr, "snd_grate", nullptr, 0, "fx_grateexplode", 8 };
		case chunkMaterial_t::Electrical:
			return { nullptr, "snd_spark", nullptr, 0, "fx_sparkexplode", 5 };
		case chunkMaterial_t::Rope:
			return { nullptr, nullptr, nullptr, 0, "fx_ropebreak", 20 };
		case chunkMaterial_t::Crate1:
		case chunkMaterial_t::Crate2:
			return { material == chunkMaterial_t::Crate1 ? "crate1" : "crate2",
					 "snd_crate",
					 nullptr,
					 1,
					 "fx_metalexplode",
					 2 };
		case chunkMaterial_t::Metal:
		case chunkMaterial_t::Metal2:
		case chunkMaterial_t::Metal3:
		case chunkMaterial_t::ElecMetal:
			// CG_RegisterGraphics deliberately swaps metal1 and metal2.
			return { material == chunkMaterial_t::Metal2 || ( material == chunkMaterial_t::Metal3 && !second )
						 ? "metal1"
						 : "metal2",
					 "snd_metal",
					 "snd_metalbounce",
					 0.8f,
					 material == chunkMaterial_t::ElecMetal ? "fx_sparkexplode" : "fx_metalexplode",
					 material == chunkMaterial_t::ElecMetal ? 5 : 2 };
		case chunkMaterial_t::GlassMetal:
			return { "metal2", "snd_glass", "snd_metalbounce", 1, second ? "fx_metalexplode" : "fx_glassbreak", 5 };
		case chunkMaterial_t::DarkStone:
		case chunkMaterial_t::LightStone:
		case chunkMaterial_t::GreyStone:
		case chunkMaterial_t::SnowyRock:
		case chunkMaterial_t::WhiteMetal: {
			const char *model =
				material == chunkMaterial_t::WhiteMetal	  ? "white"
				: material == chunkMaterial_t::LightStone ? "rock2"
				: material == chunkMaterial_t::GreyStone || ( material == chunkMaterial_t::SnowyRock && second )
					? "rock1"
					: "rock3";
			return { model, "snd_rock", "snd_rockbounce", 0.5f, size == 2 ? "fx_rockbreaklg" : "fx_rockbreakmed", 13 };
		}
		default:
			return { };
	}
}

}

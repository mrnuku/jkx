// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// RB_SurfaceClouds revolves a radial cross-section in 30-degree increments.
// The shader receives the strip falloff in RGB, leaving alpha fully opaque.
constexpr int CLOUD_SEGMENTS = 12;

struct cloudStrip_t {
	float fraction;
	float brightness;
	float curvature;
};

constexpr cloudStrip_t cloudDisk[] = { { 0, 1, 0 }, { 0.4f, 1, 0 }, { 0.7f, 0.4f, 0.008f }, { 1, 0, 0.02f } };
constexpr cloudStrip_t cloudTube[] = { { 0, 0, 0 },		   { 0.05f, 0.45f, 0.004f }, { 0.1f, 1, 0.006f },
									   { 0.5f, 1, 0.01f }, { 0.7f, 0.45f, 0.006f },	 { 1, 0, 0 } };

struct cloudLayer_t {
	int	  flags;
	float radius;
	float inner;
	float wait;

	constexpr bool Tube( ) const {
		return ( flags & 1 ) != 0;
	}

	constexpr bool Alternate( ) const {
		return ( flags & 2 ) != 0;
	}

	constexpr int Rings( ) const {
		return Tube( ) ? 6 : 4;
	}

	constexpr cloudStrip_t Strip( int i ) const {
		return Tube( ) ? cloudTube[ i ] : cloudDisk[ i ];
	}

	constexpr float Radius( int i ) const {
		const float hole = Tube( ) ? inner : 0;
		return Strip( i ).fraction * ( radius - hole ) + hole;
	}

	constexpr float Height( int i ) const {
		// The tube profile reverses the authored bend.
		return Strip( i ).curvature * radius * ( Tube( ) ? -wait : wait );
	}

	constexpr int Index( int ring, int step ) const {
		return ring * CLOUD_SEGMENTS + step % CLOUD_SEGMENTS;
	}
};
}

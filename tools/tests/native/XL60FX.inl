// Copyright (C) 2026 JKX
#include "src/bse/ParticleMath.h"

// A 2 ms particle lives at both endpoints. Native BSE's retirement
// allowance would consume this entire interval before its first draw.
static_assert( !openq4::bse::RavenVisible( 0.999f, 1.0f, 1.002f ) );
static_assert( openq4::bse::RavenVisible( 1.0f, 1.0f, 1.002f ) );
static_assert( openq4::bse::RavenVisible( 1.002f, 1.0f, 1.002f ) );
static_assert( !openq4::bse::RavenVisible( 1.003f, 1.0f, 1.002f ) );
static_assert( !openq4::bse::ParticleExpired( 1.002f, 1.002f, 0.002f, true ) );
static_assert( openq4::bse::ParticleExpired( 1.003f, 1.002f, 0.002f, true ) );
static_assert( openq4::bse::ParticleExpired( 1.001f, 1.002f, 0.002f, false ) );
static_assert( !openq4::bse::ParticleExpired( 0.999f, 1.002f, 0.002f, false ) );

// Copyright (C) 2026 JKX
#include "src/game/jkx/common/entity/ChunkPolicy.h"
#include "src/game/jkx/entity/GlassPolygon.h"

// The volume classification precedes the designer's count and mass multipliers.
static_assert( jkx::ChunkSize( 24 ) == 0 && jkx::ChunkSize( 24.01f ) == 1 );
static_assert( jkx::ChunkSize( 48 ) == 1 && jkx::ChunkSize( 48.01f ) == 2 );
static_assert( jkx::ChunkBursts( jkx::ChunkMedia( jkx::chunkMaterial_t::None, 2, false ), 2 ) == 0 );
static_assert( jkx::ChunkBursts( jkx::ChunkMedia( jkx::chunkMaterial_t::GlassMetal, 1, true ), 1 ) == 12 );
static_assert( jkx::ChunkBursts( jkx::ChunkMedia( jkx::chunkMaterial_t::Metal, 2, false ), 2 ) == 16 );
static_assert( jkx::ChunkBursts( jkx::ChunkMedia( jkx::chunkMaterial_t::Rope, 2, false ), 2 ) == 34 );
static_assert( jkx::ChunkBursts( jkx::ChunkMedia( jkx::chunkMaterial_t::WhiteMetal, 2, false ), 2 ) == 27 );
static_assert( jkx::GlassLifetime( false, 0.5f ) == 4000 );
static_assert( jkx::GlassImpact( false, 0.99f ) && !jkx::GlassImpact( true, 0.99f ) );

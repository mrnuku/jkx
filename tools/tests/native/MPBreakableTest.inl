// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Breakable.h"
#include "../../../src/game/jkx/jk3mp/BrushPolicy.h"
#include "../../../src/game/jkx/common/entity/ChunkPolicy.h"

static_assert( jkx::BrushTeamProtected( true, false, 1, 1 ) );
static_assert( !jkx::BrushTeamProtected( false, false, 1, 1 ) );
static_assert( !jkx::BrushTeamProtected( true, true, 1, 1 ) );
static_assert( !jkx::BrushTeamProtected( true, false, 2, 1 ) );
static_assert( !jkx::BrushTeamProtected( true, false, 0, 0 ) );

static_assert( !jkx::BrushTakesDamage( false, 1, 200 ) );
static_assert( jkx::BrushTakesDamage( true, 1, 200 ) );
static_assert( !jkx::BrushTakesDamage( true, 1, 0 ) && jkx::BrushTakesDamage( false, 0, 1 ) );
static_assert( !jkx::BrushPlayerUse( false, 128 ) && jkx::BrushPlayerUse( true, 128 | 64 ) );
static_assert( !jkx::BrushPlayerUse( true, 64 ) );
static_assert( jkx::BrushBreakDelay( false, true, 550.5f, 3 ) == 550 );
static_assert( jkx::BrushBreakDelay( false, false, 550.5f, 3 ) == 0 );
static_assert( jkx::BrushBreakDelay( true, true, 550.5f, 0.125f ) == 125 );
static_assert( jkx::BrushBreakDelay( true, false, 550.5f, 0.125f ) == 125 );

namespace {
using jkx::chunkMaterial_t;
static_assert( jkx::ChunkSize( 24 ) == 0 && jkx::ChunkSize( 24.01f ) == 1 );
static_assert( jkx::ChunkSize( 48 ) == 1 && jkx::ChunkSize( 48.01f ) == 2 );
static_assert( jkx::ChunkCount( 3, 0.5f, true ) == 2 );
static_assert( jkx::ChunkCount( 19, 0.5f, false ) == 9 );
static_assert( jkx::ChunkCount( 18, 0, false ) == 18 );
static_assert( jkx::ChunkCount( 20, 13, false ) == 4 );
static_assert( jkx::StoneChips( chunkMaterial_t::SnowyRock ) && jkx::StoneChips( chunkMaterial_t::GreyStone ) );
static_assert( !jkx::StoneChips( chunkMaterial_t::WhiteMetal ) && !jkx::StoneChips( chunkMaterial_t::Glass ) );
static_assert( jkx::ChunkMedia( chunkMaterial_t::Metal, 0, false ).model[ 5 ] == '2' );
static_assert( jkx::ChunkMedia( chunkMaterial_t::Metal2, 0, false ).model[ 5 ] == '1' );
static_assert( jkx::ChunkMedia( chunkMaterial_t::SnowyRock, 2, false ).model[ 4 ] == '3' );
static_assert( jkx::ChunkMedia( chunkMaterial_t::SnowyRock, 2, true ).model[ 4 ] == '1' );
static_assert( jkx::ChunkMedia( chunkMaterial_t::GlassMetal, 1, true ).speed == 1.0f );
static_assert( jkx::ChunkMedia( chunkMaterial_t::WhiteMetal, 2, true ).speed == 0.5f );
static_assert( jkx::ChunkMedia( chunkMaterial_t::ElecMetal, 2, true ).speed == 0.8f );
static_assert( !jkx::ChunkMedia( chunkMaterial_t::Grate, 2, true ).model );
static_assert( !jkx::ChunkMedia( chunkMaterial_t::None, 0, true ).effect );
}

static_assert( jkx::FragmentAlpha( false, false, 500 ) == 127 );
static_assert( jkx::FragmentAlpha( false, true, 1000 ) == 255 );
static_assert( jkx::FragmentAlpha( true, false, 500 ) == 255 );
static_assert( jkx::FragmentAlpha( true, true, 500 ) == 63 );
static_assert( jkx::FragmentAlpha( true, true, 1 ) == 1 );
static_assert( jkx::DebrisCountJK2MP( 0 ) == 0 && jkx::DebrisCountJK2MP( 20 ) == 2 );
static_assert( jkx::DebrisCountJK2MP( 20.25f ) == 3 && jkx::DebrisCountJK2MP( 9000 ) == 512 );
static_assert( jkx::DebrisOffsetJK2MP( 10, 10 ) == -10 && jkx::DebrisOffsetJK2MP( 10, 11 ) == 1 );
static_assert( jkx::CampaignChunkBase( true, 0 ) == 20 && jkx::CampaignChunkBase( true, 5 ) == 25 );
static_assert( jkx::CampaignChunkBase( false, 5 ) == 23 );
static_assert( jkx::CampaignChunks( 20, 13, false ) == 260 );
static_assert( jkx::CampaignChunks( 20, 100, false ) == 512 );
static_assert( jkx::CampaignChunks( 3, 5, true ) == 3 );

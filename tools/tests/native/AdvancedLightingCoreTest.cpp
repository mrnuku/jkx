// Copyright (C) 2026 DarkMatter Productions
//

#include "src/renderer/AdvancedLightingCore.h"
#include "src/renderer/LightGroups.h"
#include "src/renderer/LightGridCpuSample.h"

#include <cstdio>
#include <limits>

static int failures = 0;

static void Check( bool condition, const char *message ) {
	if ( condition ) {
		return;
	}
	std::fprintf( stderr, "AdvancedLightingCoreTest: %s\n", message );
	failures++;
}

static advancedLightingVolume_t Volume( std::uint32_t generation, int stableId ) {
	advancedLightingVolume_t volume = {};
	volume.origin[0] = 1.0f;
	volume.origin[1] = 2.0f;
	volume.origin[2] = 3.0f;
	volume.extents[0] = 64.0f;
	volume.extents[1] = 32.0f;
	volume.extents[2] = 16.0f;
	volume.generation = generation;
	volume.stableId = stableId;
	return volume;
}

struct cpuGridFixture_t {
	int	 columns;
	bool move;
};

static void CpuGridIrradiance( const void *context, int x, int y, float *rgb ) {
	const cpuGridFixture_t &fixture	 = *static_cast<const cpuGridFixture_t *>( context );
	const int				tile	 = x / 4 + y / 4 * fixture.columns;
	const float				values[] = { 0.5f, 0, 0.25f, 1 };
	for ( int axis = 0; axis < 3; ++axis ) {
		rgb[ axis ] = values[ tile ];
	}
}

static void CpuGridMoments( const void *, int, int, float *rgb ) {
	rgb[ 0 ] = 0.1f;
	rgb[ 1 ] = 0.01f;
	rgb[ 2 ] = 1;
}

static void CpuGridMove( const void *context, int column, int row, float *rgb ) {
	const cpuGridFixture_t &fixture = *static_cast<const cpuGridFixture_t *>( context );
	rgb[ 0 ]						= fixture.move && column == 0 && row == 0 ? 1 : 128.0f / 255;
	rgb[ 1 ]						= 128.0f / 255;
	rgb[ 2 ]						= 128.0f / 255;
}

static void TestCpuLightGridSample( ) {
	const float normal[ 3 ] = { 0, 0, 1 };
	const float bottom[ 3 ] = { 0, 0, -1 };
	float		oct[ 2 ];
	oq4grid::CpuOct( bottom, oct );
	Check( oct[ 0 ] == 1 && oct[ 1 ] == 1, "CPU light-grid negative oct hemisphere" );
	for ( int layout = 0; layout < 2; ++layout ) {
		oq4grid::cpuGrid_t grid = { };
		grid.layout				= layout;
		grid.bounds[ 0 ]		= 2;
		grid.bounds[ 1 ]		= 1;
		grid.bounds[ 2 ]		= 2;
		grid.tileSize			= 4;
		grid.border				= 2;
		for ( int axis = 0; axis < 3; ++axis ) {
			grid.spacing[ axis ] = 100;
		}
		grid.relocationDistance	 = 48;
		grid.visibilityDistance	 = 100;
		grid.visibilityFloor	 = 0.1f;
		grid.gamma				 = 1;
		const int		 rows	 = oq4grid::Rows( layout, grid.bounds, grid.tileSize );
		cpuGridFixture_t fixture = { oq4grid::Columns( layout, grid.bounds, grid.tileSize ), true };
		grid.irradiance			 = { fixture.columns * 4, rows * 4, &fixture, CpuGridIrradiance };
		grid.visibility			 = { fixture.columns * 4, rows * 4, &fixture, CpuGridMoments };
		grid.relocation			 = { fixture.columns, rows, &fixture, CpuGridMove };
		oq4grid::cpuSample_t result;
		const float			 middle[ 3 ] = { 50, 0, 0 };
		Check( oq4grid::SampleOwningGrid( grid, middle, normal, result ) && result.validWeight == 0.5f &&
				   result.rgb[ 0 ] == 0.5f,
			   "relocated valid CPU light-grid probe or black-corner renormalization" );
		fixture.move = false;
		Check( oq4grid::SampleOwningGrid( grid, middle, normal, result ) && result.validWeight == 0.5f &&
				   fabsf( result.rgb[ 0 ] - 0.05f ) < 0.00001f,
			   "unrelocated CPU probe must fall to the visibility floor" );
		const float otherLayer[ 3 ] = { 0, 0, 100 };
		grid.gamma					= 2;
		Check( oq4grid::SampleOwningGrid( grid, otherLayer, normal, result ) && result.validWeight == 1 &&
				   result.rgb[ 0 ] == 0.0625f,
			   "CPU grid must decode gamma and use the correct legacy or linear tile" );
		grid.irradiance.width -= 1;
		Check( !oq4grid::SampleOwningGrid( grid, otherLayer, normal, result ),
			   "invalid CPU light-grid atlas dimensions were accepted" );
	}
}

int main() {
	TestCpuLightGridSample( );
	const lightGroup_t surface	= ClassifyLight( "Lights/JK2/test/SURFACE_LIGHT_12" );
	const lightGroup_t subgroup = ClassifyLight( "lights/jk2/test/sublight_fit" );
	Check( surface == LIGHT_SURFACE && subgroup == LIGHT_SUBGROUP &&
			   ClassifyLight( "lights/defaultProjectedLight" ) == LIGHT_UNTAGGED &&
			   ClassifyLight( "lights/jk2/test/sublight_fit_extra" ) == LIGHT_UNTAGGED,
		   "JKX material tag classification changed" );
	Check( LightVisible( surface, true, true, false, false ) && !LightVisible( subgroup, true, true, false, false ) &&
			   !LightVisible( LIGHT_UNTAGGED, true, false, true, false ) &&
			   LightVisible( subgroup, false, false, false, true ),
		   "live light groups or probe-capture bypass changed" );
	const lightGroup_t fixture = ClassifyLight( "lights/jk2/kejim_post/fixture_716_0" );
	const lightGroup_t panels = ClassifyLight( "lights/jk2/kejim_post_fitted/surface_light_1", "JKX surface detail 2" );
	const lightGroup_t accents =
		ClassifyLight( "lights/jk2/kejim_post_fitted/surface_light_2", "JKX surface detail 3" );
	Check( fixture == LIGHT_SURFACE && !LightVisible( fixture, 0, true, false, false ) &&
			   LightVisible( fixture, 1, false, false, false ) && panels == LIGHT_SURFACE_DETAIL_2 &&
			   !LightVisible( panels, 1, true, false, false ) && LightVisible( panels, 2, false, false, false ) &&
			   LightVisible( panels, 3, false, false, false ) && accents == LIGHT_SURFACE_DETAIL_3 &&
			   !LightVisible( accents, 2, true, false, false ) && LightVisible( accents, 3, false, false, false ) &&
			   LightVisible( fixture, 0, false, false, true ) && LightVisible( panels, 0, false, false, true ) &&
			   LightVisible( accents, 0, false, false, true ) && LightVisible( accents, 0, false, false, false, true ),
		   "JKX generated light detail must be cumulative and bypassed during bake and light sweeps" );
	const lightGroup_t sky = ClassifyLight( "lights/jk2/sky_fixture/surface_light_sky" );
	Check( sky == LIGHT_SURFACE && LightVisible( sky, true, false, false, false ) &&
			   !LightVisible( sky, false, true, false, false ) && LightVisible( sky, false, false, false, true ) &&
			   ClassifyLight( "textures/jk2/sky_fixture/sun" ) == LIGHT_UNTAGGED,
		   "parallel sky fill must use the surface light toggle independently of authored sun" );
	const lightGroup_t direct = ClassifyLight( "lights/jk2/test/live_direct" );
	Check( direct == LIGHT_LIVE_DIRECT && ClassifyLight( "lights/jk2/test/live_direct_extra" ) == LIGHT_UNTAGGED &&
			   LightVisible( direct, false, true, false, false ) && !LightVisible( direct, true, false, true, false ) &&
			   !LightVisible( direct, true, true, true, true ) &&
			   LightVisible( direct, false, false, false, false, true ) &&
			   !LightVisible( direct, false, false, false, true, true ),
		   "direct-only lights honor runtime groups and sweeps but never enter a grid capture" );
	const lightGroup_t bakePoint = ClassifyLight( "lights/jk2/test/bake_point" );
	Check( bakePoint == LIGHT_BAKE_POINT && !LightVisible( bakePoint, true, true, true, false ) &&
			   LightVisible( bakePoint, false, false, false, true ),
		   "bake-only point light escaped its capture phase" );
	advancedLightingTransaction_t transaction;
	AdvancedLightingCore_Begin( transaction, true, 7, 2, 1, 4 );
	Check( AdvancedLightingCore_Admit( transaction,
		ADVANCED_LIGHTING_RECORD_PROBE, Volume( 7, 11 ) ),
		"a current finite probe must be admitted" );
	Check( AdvancedLightingCore_Admit( transaction,
		ADVANCED_LIGHTING_RECORD_DECAL, Volume( 7, 21 ) ),
		"a current finite decal must be admitted" );
	Check( AdvancedLightingCore_AddReference( transaction,
		ADVANCED_LIGHTING_RECORD_PROBE )
		&& AdvancedLightingCore_AddReference( transaction,
			ADVANCED_LIGHTING_RECORD_DECAL ),
		"bounded probe/decal references must be admitted" );
	Check( AdvancedLightingCore_Seal( transaction, true )
		&& transaction.complete && transaction.sealed,
		"a lossless resource-complete transaction must seal" );
	Check( !AdvancedLightingCore_Admit( transaction,
		ADVANCED_LIGHTING_RECORD_PROBE, Volume( 7, 12 ) ),
		"sealed transactions must be immutable" );

	AdvancedLightingCore_Begin( transaction, true, 9, 1, 1, 1 );
	Check( !AdvancedLightingCore_Admit( transaction,
		ADVANCED_LIGHTING_RECORD_PROBE, Volume( 8, 1 ) )
		&& transaction.firstReject == ADVANCED_LIGHTING_REJECT_INVALID_GENERATION,
		"a stale generation must poison the complete transaction" );
	advancedLightingVolume_t malformed = Volume( 9, 2 );
	malformed.extents[1] = std::numeric_limits<float>::quiet_NaN();
	Check( !AdvancedLightingCore_Admit( transaction,
		ADVANCED_LIGHTING_RECORD_DECAL, malformed ),
		"non-finite volumes must fail closed" );
	Check( !AdvancedLightingCore_Seal( transaction, true )
		&& !transaction.complete,
		"a rejected record must prevent partial publication" );

	AdvancedLightingCore_Begin( transaction, true, 10, 1, 1, 1 );
	Check( !AdvancedLightingCore_Admit( transaction,
		static_cast<advancedLightingRecordKind_t>( 99 ), Volume( 10, 1 ) )
		&& transaction.firstReject == ADVANCED_LIGHTING_REJECT_INVALID_KIND,
		"an unknown record kind must fail closed" );

	AdvancedLightingCore_Begin( transaction, true, 3, 1, 1, 1 );
	Check( AdvancedLightingCore_Admit( transaction,
		ADVANCED_LIGHTING_RECORD_PROBE, Volume( 3, 1 ) )
		&& !AdvancedLightingCore_Admit( transaction,
			ADVANCED_LIGHTING_RECORD_PROBE, Volume( 3, 2 ) )
		&& transaction.firstReject == ADVANCED_LIGHTING_REJECT_CAPACITY,
		"record overflow must be explicit and atomic" );
	Check( AdvancedLightingCore_AddReference( transaction,
		ADVANCED_LIGHTING_RECORD_PROBE )
		&& !AdvancedLightingCore_AddReference( transaction,
			ADVANCED_LIGHTING_RECORD_DECAL ),
		"reference overflow must be bounded" );

	advancedLightingProbeCandidate_t selected[ADVANCED_LIGHTING_PROBES_PER_CLUSTER] = {};
	for ( int i = 0; i < ADVANCED_LIGHTING_PROBES_PER_CLUSTER; ++i ) {
		selected[i].probeIndex = -1;
		selected[i].stableId = -1;
	}
	const advancedLightingProbeCandidate_t candidates[] = {
		{ 0, 2, 20, 0.8f },
		{ 1, 3, 40, 0.2f },
		{ 2, 3, 10, 0.9f },
		{ 3, 3, 5, 0.9f }
	};
	for ( unsigned int i = 0; i < sizeof( candidates ) / sizeof( candidates[0] ); ++i ) {
		AdvancedLightingCore_SelectProbe( selected, candidates[i] );
	}
	Check( selected[0].probeIndex == 3 && selected[1].probeIndex == 2,
		"priority, weight, and stable identity must order probe selection deterministically" );

	for ( int i = 0; i < ADVANCED_LIGHTING_PROBES_PER_CLUSTER; ++i ) {
		selected[i].probeIndex = -1;
		selected[i].stableId = -1;
	}
	const advancedLightingProbeCandidate_t conservativeEdge = { 4, -1, 1, 0.000256f };
	const advancedLightingProbeCandidate_t positiveLowPriority = { 5, 0, 2, 0.1f };
	const advancedLightingProbeCandidate_t positiveSecond = { 6, 0, 3, 0.05f };
	AdvancedLightingCore_SelectProbe( selected, conservativeEdge );
	AdvancedLightingCore_SelectProbe( selected, positiveLowPriority );
	AdvancedLightingCore_SelectProbe( selected, positiveSecond );
	Check( selected[0].probeIndex == 5 && selected[1].probeIndex == 6,
		"conservative edge references must not crowd positive probe contributors" );

	const advancedLightingVolume_t volume = Volume( 1, 1 );
	const float center[3] = { 1.0f, 2.0f, 3.0f };
	const float edge[3] = { 65.0f, 2.0f, 3.0f };
	const float blend[3] = { 49.0f, 2.0f, 3.0f };
	Check( AdvancedLightingCore_ProbeWeight( volume, center, 16.0f ) == 1.0f,
		"probe center must have full weight" );
	Check( AdvancedLightingCore_ProbeWeight( volume, edge, 16.0f ) == 0.0f,
		"probe boundary must have zero weight" );
	Check( AdvancedLightingCore_ProbeWeight( volume, blend, 32.0f ) > 0.0f
		&& AdvancedLightingCore_ProbeWeight( volume, blend, 32.0f ) < 1.0f,
		"probe blend band must be continuous" );

	const float sphereOrigin[3] = { 0.0f, 0.0f, 0.0f };
	const float sphereCenter[3] = { 0.0f, 0.0f, 0.0f };
	const float sphereBlend[3] = { 7.0f, 0.0f, 0.0f };
	const float sphereEdge[3] = { 8.0f, 0.0f, 0.0f };
	Check( AdvancedLightingCore_SphericalProbeWeight(
		sphereOrigin, 8.0f, sphereCenter, 2.0f ) == 1.0f,
		"spherical probe center must have full weight" );
	Check( AdvancedLightingCore_SphericalProbeWeight(
		sphereOrigin, 8.0f, sphereBlend, 2.0f ) == 0.5f,
		"spherical probe shell must preserve its authored blend width" );
	Check( AdvancedLightingCore_SphericalProbeWeight(
		sphereOrigin, 8.0f, sphereEdge, 2.0f ) == 0.0f,
		"spherical probe boundary must fail closed" );
	Check( AdvancedLightingCore_SphericalProbeWeight(
		sphereOrigin, 8.0f, sphereCenter,
		std::numeric_limits<float>::quiet_NaN() ) == 0.0f,
		"malformed spherical blend distance must fail closed" );

	AdvancedLightingCore_Begin( transaction, false, 1, 1, 1, 1 );
	Check( !AdvancedLightingCore_Seal( transaction, true )
		&& transaction.firstReject == ADVANCED_LIGHTING_REJECT_DISABLED,
		"the default-off master gate must publish no records" );

	if ( failures != 0 ) {
		return 1;
	}
	std::printf( "AdvancedLightingCoreTest: PASS\n" );
	return 0;
}

// Copyright (C) 2026 JKX
#include "Q3Formation.h"
#include "Q3Encounter.h"
#include "Q3EncounterReservations.h"
#include <math.h>

namespace q3converter {
namespace {
// Reserve the largest of the approved infantry hulls so later equipment
// selection cannot invalidate an otherwise legal site.
constexpr float infantryRadius = 16;
constexpr float infantryHeight = 68;
constexpr float separation	   = 52;

struct offset_t {
	float back;
	float across;
};

// Stagger each new rank behind the original firing line. Try flanks and
// a deeper wedge when the first row is obstructed.
constexpr offset_t offsets[] = { { 1, 0.5f }, { 1, -0.5f }, { 2, 0 }, { 0, 1 },	 { 0, -1 },	  { 1, 1.5f }, { 1, -1.5f },
								 { 2, 1 },	  { 2, -1 },	{ 0, 2 }, { 0, -2 }, { 3, 0.5f }, { 3, -0.5f } };

struct member_t {
	int				 runner;
	int				 leader;
	float			 forward[ 2 ];
	encounterFloor_t base;
	int				 next;
	int				 deferred;
	encounterFloor_t adjacent[ sizeof( offsets ) / sizeof( offsets[ 0 ] ) ];
};

bool SameWave( const mapScriptRunner_t &a, const mapScriptRunner_t &b ) {
	const bool initialA = !a.actorSpawnDef[ 0 ] || a.actorSpawnOnStart;
	const bool initialB = !b.actorSpawnDef[ 0 ] || b.actorSpawnOnStart;
	return ( initialA && initialB ) || ( !initialA && !initialB && a.targetName[ 0 ] &&
										 !idStr::Icmp( a.targetName, b.targetName ) && a.actorDelay == b.actorDelay );
}

bool Cluster( const mapSettings_t &settings, const encounterGeometry_t &geometry, idList<member_t> &members,
			  uint64_t &work ) {
	for ( int i = 0; i < members.Num( ); ++i ) {
		member_t &member = members[ i ];
		member.leader	 = i;
		for ( int j = 0; j < i; ++j ) {
			if ( !work ) {
				return false;
			}
			--work;
			const member_t &other = members[ j ];
			if ( other.leader != j ||
				 !SameWave( settings.scriptRunners[ other.runner ], settings.scriptRunners[ member.runner ] ) ) {
				continue;
			}
			const float dx = member.base.feet[ 0 ] - other.base.feet[ 0 ];
			const float dy = member.base.feet[ 1 ] - other.base.feet[ 1 ];
			if ( dx * dx + dy * dy > 256 * 256 || fabsf( member.base.feet[ 2 ] - other.base.feet[ 2 ] ) > 18 ||
				 member.forward[ 0 ] * other.forward[ 0 ] + member.forward[ 1 ] * other.forward[ 1 ] < 0.7071f ) {
				continue;
			}
			bool clear;
			if ( !geometry.ClearPath( other.base, member.base, infantryRadius, infantryHeight, clear ) ) {
				return false;
			}
			if ( clear ) {
				member.leader = j;
				break;
			}
		}
	}
	return true;
}

bool NextSlot( member_t &member, const member_t &leader, const encounterGeometry_t &geometry,
			   encounterReservations_t &reserved, uint64_t &work, formationSlots_t &slots ) {
	// Choose the outer flank first for each wing. Members share the
	// formation's heading, but their own positions anchor the firing line.
	const float	 *forward = leader.forward;
	const float	  dx	  = member.base.feet[ 0 ] - leader.base.feet[ 0 ];
	const float	  dy	  = member.base.feet[ 1 ] - leader.base.feet[ 1 ];
	const float	  sign	  = dy * forward[ 0 ] - dx * forward[ 1 ] < 0 ? -1 : 1;
	constexpr int count	  = sizeof( offsets ) / sizeof( offsets[ 0 ] );
	while ( member.next < count + member.deferred ) {
		const int		 index = member.next++;
		encounterFloor_t site;
		if ( index < count ) {
			const offset_t &offset	 = offsets[ index ];
			const float		origin[] = { member.base.feet[ 0 ] - separation * ( offset.back * forward[ 0 ] +
																				sign * offset.across * forward[ 1 ] ),
										 member.base.feet[ 1 ] - separation * ( offset.back * forward[ 1 ] -
																				sign * offset.across * forward[ 0 ] ),
										 member.base.feet[ 2 ] + 24 };
			if ( !geometry.Place( origin, infantryRadius, infantryHeight, site ) ) {
				return false;
			}
			if ( site.brush < 0 ) {
				continue;
			}
			if ( site.brush != member.base.brush || site.side != member.base.side ) {
				member.adjacent[ member.deferred++ ] = site;
				continue;
			}
		} else {
			site = member.adjacent[ index - count ];
		}
		bool available;
		if ( !reserved.Available( site.feet, infantryRadius, infantryHeight, work, available ) ) {
			return false;
		}
		if ( !available ) {
			continue;
		}
		bool clear;
		if ( !geometry.ClearPath( member.base, site, infantryRadius, infantryHeight, clear ) ) {
			return false;
		}
		if ( clear ) {
			slots.floor[ slots.count++ ] = site;
			reserved.Reserve( site.feet, infantryRadius, infantryHeight );
			break;
		}
	}
	return true;
}

bool Plan( const bspView_t &bsp, const mapSettings_t &settings, uint64_t &work, idList<formationSlots_t> &slots,
		   mapReport_t &report ) {
	const bspSettings_t &limits = settings.geometry.limits;
	if ( uint64_t( settings.scriptRunnerCount ) * ( sizeof( member_t ) + sizeof( formationSlots_t ) ) >
		 limits.memoryLimit ) {
		report.geometry.error = GEOMETRY_MEMORY_LIMIT;
		return false;
	}
	idList<member_t> members;
	for ( int i = 0; i < settings.scriptRunnerCount; ++i ) {
		const mapScriptRunner_t &actor = settings.scriptRunners[ i ];
		if ( ( !actor.actorSpawnDef[ 0 ] && actor.actorKind == MAP_ACTOR_NONE ) || actor.worldTarget ||
			 EncounterDecision( settings, actor ) != ENCOUNTER_ELIGIBLE ) {
			continue;
		}
		member_t member		= { };
		member.runner		= i;
		const float yaw		= actor.actorYaw * ( 3.14159265358979323846f / 180.0f );
		member.forward[ 0 ] = cosf( yaw );
		member.forward[ 1 ] = sinf( yaw );
		members.Append( member );
	}
	if ( !members.Num( ) ) {
		return true;
	}
	encounterReservations_t reserved;
	if ( !reserved.Init( bsp, settings, work ) ) {
		return false;
	}
	encounterGeometry_t geometry( bsp, limits, work, settings.entities );
	int					used = 0;
	for ( int i = 0; i < members.Num( ); ++i ) {
		member_t &member = members[ i ];
		if ( !geometry.Place( settings.scriptRunners[ member.runner ].origin, infantryRadius, infantryHeight,
							  member.base ) ) {
			return false;
		}
		if ( member.base.brush >= 0 ) {
			members[ used++ ] = member;
		} else {
			++report.unsupportedFloors;
		}
	}
	members.SetNum( used );
	if ( !Cluster( settings, geometry, members, work ) ) {
		return false;
	}
	slots.SetNum( settings.scriptRunnerCount );
	// Complete one density tier across the entire map before reserving
	// higher tiers. Lower settings must remain a prefix of higher ones.
	for ( int tier = 0; tier < 3; ++tier ) {
		for ( int i = 0; i < members.Num( ); ++i ) {
			member_t		 &member = members[ i ];
			const member_t	 &leader = members[ member.leader ];
			formationSlots_t &result = slots[ member.runner ];
			result.leader			 = settings.scriptRunners[ leader.runner ].sourceEntity;
			if ( !NextSlot( member, leader, geometry, reserved, work, result ) ) {
				return false;
			}
			if ( result.count > tier ) {
				++report.formationSlots[ tier ];
			}
		}
	}
	return true;
}
}

bool encounterPlan_t::Build( const bspView_t &bsp, const mapSettings_t &settings, mapReport_t &report ) {
	slots.Clear( );
	if ( settings.multiplayerArena || !settings.scriptRunnerCount ) {
		return true;
	}
	const bspSettings_t &limits = settings.geometry.limits;
	uint64_t work = limits.maximumReferences > report.references ? limits.maximumReferences - report.references : 0;
	if ( !Plan( bsp, settings, work, slots, report ) ) {
		slots.Clear( );
		report.error = MAP_GEOMETRY_ERROR;
		if ( report.geometry.error == GEOMETRY_OK ) {
			report.geometry.error = !work													 ? GEOMETRY_WORK_LIMIT
									: limits.cancelled && limits.cancelled( limits.context ) ? GEOMETRY_CANCELLED
																							 : GEOMETRY_BAD_SOURCE;
		}
		return false;
	}
	report.references = limits.maximumReferences - work;
	return true;
}
}

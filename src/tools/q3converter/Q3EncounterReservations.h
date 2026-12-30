// Copyright (C) 2026 JKX
#pragma once

#include "Q3Map.h"
#include "Q3ArenaNPC.h"

namespace q3converter {

// Reserve authored uses of a space before choosing any optional formation.
// Inactive waves and actors filtered by another skill still own their sites.
class encounterReservations_t {
public:
	bool Init( const bspView_t &bsp, const mapSettings_t &settings, uint64_t &work ) {
		sites.Clear( );
		limits = settings.geometry.limits;
		if ( !settings.entities || settings.startCount < 0 || settings.scriptRunnerCount < 0 ||
			 ( settings.startCount && !settings.starts ) ||
			 ( settings.scriptRunnerCount && !settings.scriptRunners ) ) {
			return false;
		}
		const entityView_t &source = *settings.entities;
		// At most one site and one route per source. A runner can add the
		// actor, five patrol legs, exit point and trigger, and three extras.
		const uint64_t records = 2ULL * source.Count( ) + settings.startCount + 11ULL * settings.scriptRunnerCount;
		if ( records > 0x7fffffff ||
			 records * sizeof( site_t ) + 2ULL * source.Count( ) * sizeof( int ) > limits.memoryLimit ) {
			return false;
		}
		idList<int> goals;
		idList<int> exits;
		for ( int i = 0; i < settings.startCount; ++i ) {
			if ( !Charge( work ) ) {
				return false;
			}
			ReserveOrigin( settings.starts[ i ].origin, 48 );
		}
		for ( int i = 1; i < source.Count( ); ++i ) {
			if ( !Charge( work ) ) {
				return false;
			}
			const entityString_t *type = source.LastField( i, "classname" );
			if ( !type ) {
				continue;
			}
			const bool actor = Prefix( source, *type, "NPC_" ) || source.Equal( *type, "misc_atst_drivable" );
			const bool goal	 = Prefix( source, *type, "waypoint_navgoal" ) || source.Equal( *type, "path_corner" );
			const bool exit	 = source.Equal( *type, "target_level_change" );
			if ( !actor && !goal && !exit && !source.Equal( *type, "misc_teleporter_dest" ) &&
				 !source.Equal( *type, "info_player_start" ) ) {
				continue;
			}
			float				  origin[ 3 ] = { };
			const entityString_t *field		  = source.LastField( i, "origin" );
			if ( field && !source.FieldNumbers( *field, origin, 3 ) ) {
				return false;
			}
			if ( exit ) {
				exits.Append( i );
			}
			if ( actor ) {
				const footprint_t hull = ActorFootprint( source, i, type );
				ReserveOrigin( origin, hull.radius, hull.height );
			} else if ( field ) {
				ReserveOrigin( origin, goal ? 24 : 48 );
				if ( goal ) {
					goals.Append( i );
				}
			}
		}
		// Reserve explicit patrol legs, not the entire AI navigation graph.
		for ( int i = 0; i < goals.Num( ); ++i ) {
			const int index = goals[ i ];
			float	  start[ 3 ];
			if ( !source.FieldNumbers( *source.LastField( index, "origin" ), start, 3 ) ||
				 !Link( source, goals, source.LastField( index, "target" ), start, work ) ) {
				return false;
			}
		}
		for ( int i = 0; i < settings.scriptRunnerCount; ++i ) {
			if ( !Charge( work ) ) {
				return false;
			}
			const mapScriptRunner_t &runner = settings.scriptRunners[ i ];
			if ( runner.actorSpawnDef[ 0 ] || runner.actorKind != MAP_ACTOR_NONE || runner.mouseSpawner ) {
				const footprint_t hull =
					ActorFootprint( source, runner.sourceEntity, source.LastField( runner.sourceEntity, "classname" ),
									runner.actorSpawnDef );
				ReserveOrigin( runner.origin, hull.radius, hull.height );
				float start[] = { runner.origin[ 0 ], runner.origin[ 1 ], runner.origin[ 2 ] };
				// Patrol arguments can contain delays or script names. Only
				// connect actual named navigation goals in argument order.
				for ( const char *key : { "parm1", "parm2", "parm3", "parm4", "parm5" } ) {
					if ( !Link( source, goals, source.LastField( runner.sourceEntity, key ), start, work, hull ) ) {
						return false;
					}
				}
			}
			if ( runner.nextMap[ 0 ] || runner.campaignBoundary ) {
				ReserveOrigin( runner.origin, 48 );
			}
			if ( runner.triggerModel > 0 ) {
				for ( int j = 0; j < exits.Num( ); ++j ) {
					if ( !Charge( work ) ) {
						return false;
					}
					const entityString_t *name = source.LastField( exits[ j ], "targetname" );
					if ( !name || !name->length ||
						 ( !source.Equal( *name, runner.relayTarget ) &&
						   !source.Equal( *name, runner.triggerExitTarget ) ) ) {
						continue;
					}
					bspModel_t model;
					if ( !bsp.ReadModel( runner.triggerModel, model ) ) {
						return false;
					}
					site_t site = { };
					for ( int axis = 0; axis < 3; ++axis ) {
						site.low[ axis ]  = runner.origin[ axis ] + model.minimum[ axis ] - 16;
						site.high[ axis ] = runner.origin[ axis ] + model.maximum[ axis ] + 16;
					}
					sites.Append( site );
					break;
				}
			}
		}
		return true;
	}

	void Reserve( const float feet[ 3 ], float radius, float height ) {
		site_t site = { };
		for ( int axis = 0; axis < 3; ++axis ) {
			site.low[ axis ]  = feet[ axis ] - ( axis == 2 ? 0 : radius );
			site.high[ axis ] = feet[ axis ] + ( axis == 2 ? height : radius );
		}
		sites.Append( site );
	}

	bool Available( const float feet[ 3 ], float radius, float height, uint64_t &work, bool &free ) const {
		free = false;
		for ( int i = 0; i < sites.Num( ); ++i ) {
			if ( !Charge( work ) ) {
				return false;
			}
			if ( sites[ i ].Overlaps( feet, radius, height ) ) {
				return true;
			}
		}
		free = true;
		return true;
	}

private:
	struct site_t {
		float low[ 3 ], high[ 3 ], travel[ 3 ];

		// Intersect the interval of overlap on all axes. A diagonal patrol
		// reserves only its swept hull, leaving the corners available.
		bool Overlaps( const float feet[ 3 ], float radius, float height ) const {
			double enter = 0, leave = 1;
			for ( int axis = 0; axis < 3; ++axis ) {
				const double a	   = feet[ axis ] - ( axis == 2 ? 0 : radius ) - high[ axis ];
				const double b	   = feet[ axis ] + ( axis == 2 ? height : radius ) - low[ axis ];
				const double delta = travel[ axis ];
				if ( delta != 0 ) {
					const double first = ( delta > 0 ? a : b ) / delta;
					const double last  = ( delta > 0 ? b : a ) / delta;
					if ( first > enter ) {
						enter = first;
					}
					if ( last < leave ) {
						leave = last;
					}
					if ( enter > leave ) {
						return false;
					}
				} else if ( a > 0 || b < 0 ) {
					return false;
				}
			}
			return true;
		}
	};

	idList<site_t> sites;
	bspSettings_t  limits;

	bool Charge( uint64_t &work ) const {
		if ( !work || ( limits.cancelled && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		--work;
		return true;
	}

	static bool Prefix( const entityView_t &source, const entityString_t &field, const char *prefix ) {
		const int length = int( strlen( prefix ) );
		return field.length >= length && !idStr::Icmpn( source.StringData( field ), prefix, length );
	}

	struct footprint_t {
		float radius;
		float height;
	};

	static footprint_t ActorFootprint( const entityView_t &source, int index, const entityString_t *type,
									   const char *definition = "" ) {
		// mount.def gives the autonomous walker twice the legacy driver's width.
		if ( type && source.Equal( *type, "misc_atst_drivable" ) ) {
			return { 40, 272 };
		}
		if ( type && source.Equal( *type, "NPC_Droid_ATST" ) ) {
			return { 80, 272 };
		}
		const bool	vehicle = type && source.Equal( *type, "NPC_Vehicle" );
		const char *role	= vehicle ? VehicleProfile( source, index, false ) : NULL;
		// Academy's named spawners override NPC_type. In particular bit 1
		// selects a mutant even on an ordinary NPC_Monster_Rancor.
		if ( type && Prefix( source, *type, "NPC_Monster_" ) ) {
			role = AcademySpecialist( source, index, *type, false ).role;
		}
		const entityString_t *alias			   = source.LastField( index, "NPC_type" );
		static constexpr char campaignPrefix[] = "jk3_campaign_npc_";
		if ( !idStr::Icmpn( definition, campaignPrefix, sizeof( campaignPrefix ) - 1 ) ) {
			role = definition + ( sizeof( campaignPrefix ) - 1 );
		}
		char profile[ 64 ];
		if ( !role ) {
			role = alias && source.CopyString( *alias, profile, sizeof( profile ) ) ? profile : "";
		}
		// Dimensions are the feet-relative collision boxes emitted from
		// retail width and height in Q3ArenaNPC.inl and Q3Vehicles.inl.
		if ( !idStr::Icmp( role, "mutant_rancor" ) ) {
			return { 120, 350 };
		}
		if ( !idStr::Icmp( role, "rancor" ) ) {
			return { 60, 160 };
		}
		if ( !idStr::Icmp( role, "wampa" ) ) {
			return { 30, 128 };
		}
		if ( !idStr::Icmp( role, "atst" ) || !idStr::Icmp( role, "atst_vehicle" ) ) {
			return { 80, 272 };
		}
		if ( !idStr::Icmp( role, "tauntaun" ) || !idStr::Icmp( role, "wildtauntaun" ) ||
			 !idStr::Icmp( role, "swoop" ) || !idStr::Icmp( role, "swoop_cin" ) || !idStr::Icmp( role, "swoop_mp" ) ||
			 !idStr::Icmp( role, "swoop_mp2" ) || !idStr::Icmp( role, "swoop_red" ) ) {
			// Cover the entire 128 x 32 mount at any yaw, including the
			// speeder's hover clearance rather than just its central hull.
			return { 66, 68 };
		}
		// Dormant aircraft and unrecognized vehicle profiles get the maximum
		// width and height of the supported SP fighter collision hulls.
		return vehicle ? footprint_t{ 250, 300 } : footprint_t{ 16, 68 };
	}

	void ReserveOrigin( const float origin[ 3 ], float radius, float height = 68 ) {
		const float feet[] = { origin[ 0 ], origin[ 1 ], origin[ 2 ] - 24 };
		Reserve( feet, radius, height );
	}

	bool Link( const entityView_t &source, const idList<int> &goals, const entityString_t *target, float start[ 3 ],
			   uint64_t &work, footprint_t hull = { 20, 68 } ) {
		if ( !target || !target->length ) {
			return true;
		}
		for ( int i = 0; i < goals.Num( ); ++i ) {
			if ( !Charge( work ) ) {
				return false;
			}
			const entityString_t *name = source.LastField( goals[ i ], "targetname" );
			if ( !name || name->length != target->length ||
				 idStr::Icmpn( source.StringData( *name ), source.StringData( *target ), name->length ) ) {
				continue;
			}
			float end[ 3 ];
			if ( !source.FieldNumbers( *source.LastField( goals[ i ], "origin" ), end, 3 ) ) {
				return false;
			}
			ReserveOrigin( start, hull.radius < 20 ? 20 : hull.radius, hull.height );
			for ( int axis = 0; axis < 3; ++axis ) {
				sites[ sites.Num( ) - 1 ].travel[ axis ] = end[ axis ] - start[ axis ];
				start[ axis ]							 = end[ axis ];
			}
			break;
		}
		return true;
	}
};

} // namespace q3converter

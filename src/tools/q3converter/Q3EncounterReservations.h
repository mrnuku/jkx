// Copyright (C) 2026 JKX
#pragma once

#include "Q3Map.h"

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
			const bool actor = Prefix( source, *type, "NPC_" );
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
			if ( field || actor ) {
				ReserveOrigin( origin, actor ? 16 : goal ? 24 : 48 );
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
				ReserveOrigin( runner.origin, 16 );
				float start[] = { runner.origin[ 0 ], runner.origin[ 1 ], runner.origin[ 2 ] };
				// Patrol arguments can contain delays or script names. Only
				// connect actual named navigation goals in argument order.
				for ( const char *key : { "parm1", "parm2", "parm3", "parm4", "parm5" } ) {
					if ( !Link( source, goals, source.LastField( runner.sourceEntity, key ), start, work ) ) {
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

	void ReserveOrigin( const float origin[ 3 ], float radius ) {
		const float feet[] = { origin[ 0 ], origin[ 1 ], origin[ 2 ] - 24 };
		Reserve( feet, radius, 68 );
	}

	bool Link( const entityView_t &source, const idList<int> &goals, const entityString_t *target, float start[ 3 ],
			   uint64_t &work ) {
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
			ReserveOrigin( start, 20 );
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

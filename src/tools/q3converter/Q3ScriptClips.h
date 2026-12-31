// Copyright (C) 2026 JKX
#pragma once

#include "Q3Assets.h"
#include "Q3Entities.h"
#include "Q3Icarus.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
// The loader and animation planners must agree on what constitutes a
// literal SET_ANIM request. Track actor ownership across AFFECT, DO and RUN.
// A task is executed by its caller, not by the actor declaring the task.
struct animationProgram_t {
	idStr path;
	bool  receiver;
};

class scriptClips_t {
public:
	scriptClips_t( assetSet_t &source, bool title, const char *target )
		: assets( source ), academy( title ), actor( target ) {
	}

	// Group filters are evaluated before scanning, so a runner can address
	// an NPC that follows it in the entity lump.
	using rootFilter_t = bool ( * )( const entityView_t &, int );

	bool Discover( const char *map, idStrList &clips, rootFilter_t filter = NULL, rootFilter_t receiverFilter = NULL ) {
		if ( map ) {
			if ( !Roots( map, filter, receiverFilter ) ) {
				return false;
			}
		} else {
			// A reusable actor declaration can be addressed from any level.
			idList<assetReference_t> scripts;
			if ( !actor || !assets.List( "scripts", ".ibi", scripts, bspSettings_t( ), true ) ) {
				return false;
			}
			for ( int i = 0; i < scripts.Num( ); ++i ) {
				if ( !Queue( scripts[ i ].name, false ) ) {
					return false;
				}
			}
		}
		return Collect( clips, receiverFilter != NULL );
	}

	// A BSP alias belongs to a single scene. Keep the queue, task names and
	// receiver selection local even when a different map reuses the alias.
	bool DiscoverReceiver( const entityView_t &entities, int receiver, idStrList &clips ) {
		return Roots( entities, NULL, NULL, receiver ) && Collect( clips, true );
	}

	// Multiple actors sharing a declaration need the union of their poses.
	// Traverse all callers once per group, not once per spawned soldier.
	bool DiscoverReceivers( const entityView_t &entities, const idList<int> &receivers, idStrList &clips ) {
		return Roots( entities, NULL, NULL, -1, &receivers ) && Collect( clips, true );
	}

private:
	bool Collect( idStrList &clips, bool cast ) {
		for ( int i = 0; i < queue.Num( ); ++i ) {
			const animationProgram_t program = queue[ i ];
			assetReference_t		 source;
			if ( !assets.Find( program.path, source ) ) {
				common->Warning( "jkxQ3Convert: missing animation script %s", program.path.c_str( ) );
				continue;
			}
			idList<byte> bytes;
			icarusView_t view;
			if ( !assets.Read( source, bytes, icarusView_t::MAX_BYTES ) || bytes.Num( ) > budget ||
				 !view.Open( bytes.Ptr( ), bytes.Num( ), bspSettings_t( ), academy ) ||
				 !Scan( view, program.receiver, clips, cast ) ) {
				common->Warning( "jkxQ3Convert: invalid animation script %s", source.name );
				return false;
			}
			budget -= bytes.Num( );
		}
		clips.Sort( );
		return true;
	}

	assetSet_t				  &assets;
	bool					   academy;
	const char				  *actor;
	int						   budget = 128 * 1024 * 1024;
	idList<animationProgram_t> queue;
	idDict					   seen;
	idDict					   aliases;

	bool Queue( const char *name, bool receiver ) {
		char path[ 512 ];
		if ( !CanonicalIcarusPath( name, path ) ) {
			return false;
		}
		const idStr key = idStr( receiver ? "+" : "-" ) + path;
		if ( seen.FindKey( key ) ) {
			return true;
		}
		if ( queue.Num( ) >= 8192 ) {
			return false;
		}
		seen.SetBool( key, true );
		queue.Append( animationProgram_t{ path, receiver } );
		return true;
	}

	bool Roots( const char *map, rootFilter_t filter, rootFilter_t receiverFilter ) {
		assetReference_t source;
		idList<byte>	 bytes;
		bspView_t		 bsp;
		entityView_t	 entities;
		if ( !idGameDirPolicy::IsPortableSegment( map ) || !assets.Find( va( "maps/%s.bsp", map ), source ) ||
			 !assets.Read( source, bytes ) || !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !entities.Open( bsp ) ) {
			return false;
		}
		return Roots( entities, filter, receiverFilter, -1 );
	}

	bool Roots( const entityView_t &entities, rootFilter_t filter, rootFilter_t receiverFilter, int selected,
				const idList<int> *receivers = NULL ) {
		for ( int i = 0; i < entities.Count( ); ++i ) {
			if ( filter && !filter( entities, i ) ) {
				continue;
			}
			const entityString_t *type	 = entities.LastField( i, "classname" );
			const entityString_t *target = entities.LastField( i, "NPC_targetname" );
			if ( !target ) {
				target = entities.LastField( i, "script_targetname" );
			}
			if ( !target ) {
				target = entities.LastField( i, "targetname" );
			}
			bool receiver = !actor || ( target && entities.Equal( *target, actor ) );
			bool registerAlias = false;
			if ( selected >= 0 || receivers ) {
				receiver	  = receivers ? receivers->FindIndex( i ) >= 0 : i == selected;
				registerAlias = receiver;
			} else if ( receiverFilter ) {
				// Keep every caller in the scan, but only collect clips on the
				// selected receivers. A cast member may direct a different rig.
				receiver	  = receiverFilter( entities, i );
				registerAlias = receiver;
			} else if ( actor && type && entities.Equal( *type, actor ) ) {
				float flags;
				bool  found;
				if ( !entities.Scalar( i, "spawnflags", flags, found ) ||
					 ( found && ( flags < 0 || flags > 65535 ) ) ) {
					return false;
				}
				// Cinematic doubles share the NPC class but have independent sequencers.
				if ( !found || !( int( flags ) & 32 ) ) {
					receiver = true;
					registerAlias = true;
				}
			}
			if ( registerAlias && target ) {
				char alias[ 512 ];
				if ( !entities.CopyString( *target, alias, sizeof( alias ) ) ) {
					return false;
				}
				aliases.SetBool( alias, true );
			}
			for ( int j = 0; j < entities.Entity( i )->pairCount; ++j ) {
				const entityPair_t &pair = *entities.Pair( i, j );
				// SP_target_scriptrunner installs a use callback, not an
				// automatic startup script. Unaddressed copies are inert.
				if ( !target && type && entities.Equal( *type, "target_scriptrunner" ) &&
					 entities.Equal( pair.key, "usescript" ) ) {
					continue;
				}
				if ( pair.key.length < 6 ||
					 idStr::Icmpn( entities.StringData( pair.key ) + pair.key.length - 6, "script", 6 ) ||
					 !pair.value.length || entities.Equal( pair.value, "NULL" ) ||
					 entities.Equal( pair.value, "none" ) ) {
					continue;
				}
				char script[ 512 ];
				if ( !entities.CopyString( pair.value, script, sizeof( script ) ) ) {
					return false;
				}
				if ( !idStr::Icmpn( script, "bs_", 3 ) || !idStr::Icmp( script, "default" ) ) {
					continue;
				}
				if ( !Queue( script, receiver ) ) {
					return false;
				}
			}
		}
		return true;
	}

	bool Scan( const icarusView_t &view, bool receiver, idStrList &clips, bool cast ) {
		using namespace ravenIcarus;
		idDict tasks;
		for ( int pass = 0; pass < 64; ++pass ) {
			const int			before		   = tasks.GetNumKeyVals( );
			bool				selected[ 65 ] = { receiver };
			int					depth		   = 0;
			int					offset		   = icarusView_t::FIRST_INSTRUCTION;
			icarusInstruction_t op;
			while ( view.ReadInstruction( offset, op ) ) {
				offset			  = op.nextOffset;
				const bool active = selected[ depth ];
				if ( op.opcode == ID_BLOCK_END ) {
					if ( !depth ) {
						return false;
					}
					--depth;
					continue;
				}
				icarusMember_t label;
				if ( op.opcode == ID_AFFECT || op.opcode == ID_TASK || op.opcode == ID_LOOP || op.opcode == ID_IF ||
					 op.opcode == ID_ELSE ) {
					if ( depth == 64 ) {
						return false;
					}
					selected[ ++depth ] = active;
					if ( op.opcode == ID_TASK || op.opcode == ID_AFFECT ) {
						const char *name = view.ReadMember( op, 0, label ) ? label.Text( ) : NULL;
						const bool	selectedActor =
							name && ( ( actor && !idStr::Icmp( name, actor ) ) || aliases.FindKey( name ) != NULL );
						selected[ depth ] =
							( !actor && !cast ) ||
							( op.opcode == ID_TASK ? name && tasks.FindKey( name ) != NULL : selectedActor );
					}
					continue;
				}
				if ( ( actor || cast ) && active && op.opcode == ID_DO && view.ReadMember( op, 0, label ) &&
					 label.Text( ) ) {
					tasks.SetBool( label.Text( ), true );
				}
				const char *dependency = view.LiteralDependency( op );
				if ( dependency && !Queue( dependency, active ) ) {
					return false;
				}
				const char *clip = active ? view.LiteralAnimation( op ) : NULL;
				if ( clip ) {
					idStr name = clip;
					name.ToUpper( );
					if ( !idGameDirPolicy::IsPortableSegment( name ) || clips.Num( ) >= 4096 ) {
						return false;
					}
					clips.AddUnique( name );
				}
			}
			if ( tasks.GetNumKeyVals( ) == before ) {
				return depth == 0;
			}
		}
		return false;
	}
};

} // namespace q3converter

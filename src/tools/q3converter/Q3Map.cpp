// Copyright (C) 2026 JKX
#include "Q3Map.h"
#include "Q3Encounter.h"
#include "Q3Formation.h"
#include "../../idlib/containers/HashIndex.h"
#include "../../game/jkx/common/script/BehaviorFields.h"
#include "Q3ArenaNPC.h"
#include "Q3Flyby.h"
#include "Q3Ghoul.h"
#include "Q3Icarus.h"
#include "Q3Rack.h"
#include "Q3TargetPrint.h"
#include "Q3ArsenalPickups.h"
#include "Q3CampaignSupply.h"
#include "Q3LightLayout.h"
#include "Q3Lights.h"
#include "Q3Surface.h"
#include "RavenFlags.h"
#include "../../framework/GameDirPolicy.h"
#include <math.h>
#include <stdlib.h>
#include <math.h>

namespace q3converter {
const char *mapScriptRunner_t::Behavior( const char *key, const char *existing ) const {
	for ( int i = 0; i < actorBehaviors.Num( ); ++i ) {
		if ( !strcmp( actorBehaviors[ i ].key, key ) ) {
			return actorBehaviors[ i ].function;
		}
	}
	return existing;
}

bool mapScriptRunner_t::AddBehavior( const char *key, const char *function ) {
	// Only script entry points belong here. Ordinary entity edits go through
	// the final map rules after the script dependencies have been resolved.
	static const char *const keys[] = {
		"behavior",			  "blocked_function", "ffdeath_function",	"script_init",		  "spawn_function",
		"mindtrick_function", "attack_function",  "victory_function",	"actor_use_function", "actor_pain_function",
		"anger_function",	  "death_function",	  "mover_use_function", "ffire_function",	  "delayed_function",
		"awakescript",		  "lostenemyscript",  "fleescript" };
	mapActorBehavior_t binding = { };
	if ( !key || !function || !*function || strlen( function ) >= sizeof( binding.function ) ||
		 function[ strspn( function, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_:" ) ] ||
		 *Behavior( key ) ) {
		return false;
	}
	for ( const char *known : keys ) {
		if ( !strcmp( known, key ) ) {
			memcpy( binding.key, key, strlen( key ) + 1 );
			memcpy( binding.function, function, strlen( function ) + 1 );
			actorBehaviors.Append( binding );
			return true;
		}
	}
	return false;
}

namespace {
static bool ValidFogs( const mapSettings_t &settings ) {
	if ( settings.fogCount < 0 || settings.fogCount > 1024 || ( settings.fogCount > 0 && settings.fogs == NULL ) ) {
		return false;
	}
	for ( int i = 0; i < settings.fogCount; ++i ) {
		const mapFog_t &fog = settings.fogs[ i ];
		if ( fog.sourceFog < 0 || ( i > 0 && fog.sourceFog <= settings.fogs[ i - 1 ].sourceFog ) ||
			 !bspView_t::FloatIsFinite( fog.depth ) || fog.depth <= 1 ) {
			return false;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			if ( !bspView_t::FloatIsFinite( fog.origin[ axis ] ) || !bspView_t::FloatIsFinite( fog.radius[ axis ] ) ||
				 fog.radius[ axis ] <= 0 || !( fog.color[ axis ] >= 0 && fog.color[ axis ] <= 1 ) ) {
				return false;
			}
		}
		for ( int component = 0; component < 9; ++component ) {
			if ( !bspView_t::FloatIsFinite( fog.rotation[ component ] ) ) {
				return false;
			}
		}
	}
	return true;
}

static bool SafePath( const char *text ) {
	if ( text == NULL || text[ 0 ] == '\0' ) {
		return false;
	}
	char segment[ 256 ];
	int	 count = 0;
	for ( int i = 0;; ++i ) {
		const char c = text[ i ];
		if ( c == '/' || c == '\0' ) {
			segment[ count ] = '\0';
			if ( !idGameDirPolicy::IsPortableSegment( segment ) ) {
				return false;
			}
			if ( c == '\0' ) {
				return true;
			}
			count = 0;
		} else {
			if ( count == 255 ) {
				return false;
			}
			segment[ count++ ] = c;
		}
		if ( i >= 1023 ) {
			return false;
		}
	}
}

class mapWriter_t {
public:
	mapWriter_t( idFile &destination, const mapSettings_t &options, mapReport_t &result )
		: file( destination ), settings( options ), report( result ) {
	}

	bool Text( const char *text ) {
		if ( report.error != MAP_OK ) {
			return false;
		}
		const size_t length = strlen( text );
		if ( uint64_t( length ) > settings.outputLimit - report.bytesWritten ) {
			report.error = MAP_OUTPUT_LIMIT;
			return false;
		}
		const int written = file.Write( text, int( length ) );
		if ( written > 0 && size_t( written ) <= length ) {
			report.bytesWritten += uint64_t( written );
		}
		if ( written != int( length ) ) {
			report.error = MAP_WRITE_ERROR;
			return false;
		}
		return true;
	}

	bool Integer( int value ) {
		char text[ 32 ];
		idStr::snPrintf( text, sizeof( text ), "%d", value );
		return Text( text );
	}

	bool Scalar( float value ) {
		char text[ 64 ];
		idStr::snPrintf( text, sizeof( text ), "%.9g", double( value ) );
		// Decimal punctuation is part of the map grammar, independent of locale.
		for ( int i = 0; text[ i ] != '\0'; ++i ) {
			if ( text[ i ] == ',' ) {
				text[ i ] = '.';
			}
		}
		return Text( text );
	}

	static bool ZeroOrigin( const float *values ) {
		return values[ 0 ] == 0 && values[ 1 ] == 0 && values[ 2 ] == 0;
	}

	void VectorKey( const char *key, const float *values ) {
		// SoF2Map ignores the zero vector when flooding, even for an explicit
		// origin key.
		if ( !strcmp( key, "origin" ) && ZeroOrigin( values ) ) {
			Text( "\"noFlood\" \"1\"\n" );
		}
		RawVectorKey( key, values );
	}

	void RawVectorKey( const char *key, const float *values ) {
		Text( "\"" );
		Text( key );
		Text( "\" \"" );
		for ( int axis = 0; axis < 3; ++axis ) {
			if ( axis != 0 ) {
				Text( " " );
			}
			Scalar( values[ axis ] );
		}
		Text( "\"\n" );
	}

	void MatrixKey( const char *key, const float ( &values )[ 3 ][ 3 ] ) {
		Text( "\"" );
		Text( key );
		Text( "\" \"" );
		for ( int axis = 0; axis < 3; ++axis ) {
			for ( int component = 0; component < 3; ++component ) {
				if ( axis != 0 || component != 0 ) {
					Text( " " );
				}
				Scalar( values[ axis ][ component ] );
			}
		}
		Text( "\"\n" );
	}

	bool SkillExclusions( int flags ) {
		return ( ( flags & 1 ) == 0 || Text( "\"not_easy\" \"1\"\n" ) ) &&
			   ( ( flags & 2 ) == 0 || Text( "\"not_medium\" \"1\"\n" ) ) &&
			   ( ( flags & 4 ) == 0 || Text( "\"not_hard\" \"1\"\n" ) );
	}

	bool JsonString( const entityView_t &entities, const entityString_t &value ) {
		const char *source = entities.StringData( value );
		if ( source == NULL ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		Text( "\"" );
		char		text[ 512 ];
		int			used = 0;
		const char *hex	 = "0123456789abcdef";
		for ( int i = 0; i < value.length; ++i ) {
			const unsigned char c = static_cast<unsigned char>( source[ i ] );
			if ( c < 32 || c >= 127 ) {
				// Byte-preserving JSON: non-ASCII bytes are escaped, not guessed UTF-8.
				text[ used++ ] = '\\';
				text[ used++ ] = 'u';
				text[ used++ ] = '0';
				text[ used++ ] = '0';
				text[ used++ ] = hex[ c >> 4 ];
				text[ used++ ] = hex[ c & 15 ];
			} else {
				if ( c == '\\' || c == '"' ) {
					text[ used++ ] = '\\';
				}
				text[ used++ ] = char( c );
			}
			if ( used > 500 || i + 1 == value.length ) {
				text[ used ] = '\0';
				if ( !Text( text ) ) {
					return false;
				}
				used = 0;
				if ( settings.geometry.limits.cancelled != NULL &&
					 settings.geometry.limits.cancelled( settings.geometry.limits.context ) ) {
					report.error		  = MAP_GEOMETRY_ERROR;
					report.geometry.error = GEOMETRY_CANCELLED;
					return false;
				}
			}
		}
		return Text( "\"" );
	}

private:
	idFile				&file;
	const mapSettings_t &settings;
	mapReport_t			&report;
};

static bool Poll( const mapSettings_t &settings, mapReport_t &report ) {
	if ( settings.geometry.limits.cancelled != NULL &&
		 settings.geometry.limits.cancelled( settings.geometry.limits.context ) ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_CANCELLED;
		return false;
	}
	return true;
}

// Preserve the established spawnarg order for both direct and spawned NPCs.
static bool WriteActorBehavior( mapWriter_t &out, const mapScriptRunner_t &runner, const char *key,
								const char *existing = "", bool required = false ) {
	const char *function = runner.Behavior( key, existing );
	if ( !*function ) {
		return !required;
	}
	return out.Text( "\"\n\"" ) && out.Text( key ) && out.Text( "\" \"" ) && out.Text( function );
}

static bool WriteActorEvents( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	const char *pain = runner.actorUseOnPain ? runner.Behavior( "actor_use_function", runner.actorUseFunction )
											 : runner.actorPainFunction;
	return WriteActorBehavior( out, runner, "behavior" ) && WriteActorBehavior( out, runner, "blocked_function" ) &&
		   WriteActorBehavior( out, runner, "ffdeath_function" ) &&
		   WriteActorBehavior( out, runner, "attack_function", runner.actorAttackFunction ) &&
		   WriteActorBehavior( out, runner, "victory_function", runner.actorVictoryFunction ) &&
		   WriteActorBehavior( out, runner, "actor_use_function", runner.actorUseFunction ) &&
		   WriteActorBehavior( out, runner, "actor_pain_function", pain ) &&
		   WriteActorBehavior( out, runner, "anger_function", runner.actorAngerFunction ) &&
		   WriteActorBehavior( out, runner, "death_function", runner.actorDeathFunction ) &&
		   WriteActorBehavior( out, runner, "ffire_function" ) && WriteActorBehavior( out, runner, "delayed_function" );
}

static bool WriteActorReactions( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	return WriteActorBehavior( out, runner, "mindtrick_function", runner.actorMindTrickFunction ) &&
		   WriteActorBehavior( out, runner, "awakescript", runner.actorAwakeScript ) &&
		   WriteActorBehavior( out, runner, "lostenemyscript", runner.actorLostEnemyScript ) &&
		   WriteActorBehavior( out, runner, "fleescript" );
}

static bool WriteCampaignNumericParms( mapWriter_t &out, const mapScriptRunner_t &runner, int firstSlot = 0 ) {
	if ( runner.numericParmCount < 0 ||
		 runner.numericParmCount > int( sizeof( runner.numericParms ) / sizeof( runner.numericParms[ 0 ] ) ) ) {
		return false;
	}
	for ( int slot = firstSlot; slot < runner.numericParmCount; ++slot ) {
		if ( !out.Text( "\"source_parm" ) || !out.Integer( slot + 1 ) || !out.Text( "\" \"" ) ||
			 !out.Integer( runner.numericParms[ slot ] ) || !out.Text( "\"\n" ) ) {
			return false;
		}
	}
	return true;
}

template<int FrameLimit>
static void WriteRoffTrack( mapWriter_t &out, const roffTrack_t<FrameLimit> &clip, int clipIndex, bool arena ) {
	AppendRoffNotes( out, clip, clipIndex );
	if ( arena || clip.name[ 0 ] ) {
		out.Text( "\"roff_" );
		out.Integer( clipIndex );
		out.Text( "_name\" \"" );
		out.Text( clip.name );
		out.Text( "\"\n" );
	}
	char header[ 96 ];
	idStr::snPrintf( header, sizeof( header ), "\"roff_%d_frames\" \"%d\"\n\"roff_%d_interval\" \"%d\"\n", clipIndex,
					 clip.frameCount, clipIndex, clip.milliseconds );
	out.Text( header );
	for ( int frame = 0; frame < clip.frameCount + int( arena ); ++frame ) {
		char key[ 48 ];
		idStr::snPrintf( key, sizeof( key ), "roff_%d_%d_pos", clipIndex, frame );
		out.VectorKey( key, clip.samples[ frame ] );
		idStr::snPrintf( key, sizeof( key ), "roff_%d_%d_ang", clipIndex, frame );
		out.VectorKey( key, clip.samples[ frame ] + 3 );
	}
}

static void WriteNamedRoffs( mapWriter_t &out, const idList<flightClip_t> &tracks ) {
	if ( tracks.Num( ) ) {
		out.Text( "\"roff_mover\" \"1\"\n\"roff_named_sp\" \"1\"\n" );
		for ( int i = 0; i < tracks.Num( ); ++i ) {
			WriteRoffTrack( out, tracks[ i ], i, false );
		}
	}
}

static void WriteNamedRoffs( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	WriteNamedRoffs( out, runner.namedRoffs );
}

static void WriteMoverRoffs( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	if ( runner.scriptedRoffs.Num( ) == 0 ) {
		return;
	}
	if ( runner.scriptedRoffs.Num( ) == 1 ) {
		out.Text( "\"roff_hall\" \"1\"\n" );
		if ( runner.scriptedRoffs[ 0 ].frameCount == 160 ) {
			out.Text( "\"roff_hall160\" \"1\"\n" );
		}
	}
	out.Text( "\"roff_mover\" \"1\"\n" );
	for ( int clipIndex = 0; clipIndex < runner.scriptedRoffs.Num( ); ++clipIndex ) {
		const roffClip_t &clip = runner.scriptedRoffs[ clipIndex ];
		WriteRoffTrack( out, clip, clipIndex, false );
	}
}

static bool SameShieldHalfSpace( const collisionSide_t &face, const collisionSide_t &bevel, const bspModel_t &model ) {
	if ( face.compilerBevel || face.source.surface < 0 || !bevel.compilerBevel || bevel.source.surface != -1 ) {
		return false;
	}
	double orientation = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		orientation += double( face.plane.normal[ axis ] ) * bevel.plane.normal[ axis ];
	}
	if ( orientation < 0.999999 || orientation > 1.000001 ) {
		return false;
	}
	// The signed separation is affine. Bounding it at all corners bounds it over the whole model.
	constexpr double tolerance = 0.01;
	for ( int corner = 0; corner < 8; ++corner ) {
		double difference = double( face.plane.distance ) - bevel.plane.distance;
		for ( int axis = 0; axis < 3; ++axis ) {
			const double coordinate = ( corner & ( 1 << axis ) ) != 0 ? model.maximum[ axis ] : model.minimum[ axis ];
			difference -= coordinate * ( double( face.plane.normal[ axis ] ) - bevel.plane.normal[ axis ] );
		}
		if ( difference < -tolerance || difference > tolerance ) {
			return false;
		}
	}
	return true;
}

static bool FindEntitySideProjection( const bspView_t &bsp, const bspModel_t &model, const collisionSide_t &face,
									  const mapScriptRunner_t &owner, const mapSettings_t &settings,
									  mapReport_t &report, float rows[ 2 ][ 3 ] ) {
	const int shader = face.source.shader;
	if ( owner.collisionOnlyMover || settings.brushMaterials[ shader ] == NULL ||
		 ( face.shader.surfaceFlags & raven::SURF_NODRAW ) ||
		 ( owner.consoleSymbolOverlay && strstr( face.shader.name, "_puzzle0" ) == NULL ) ) {
		return false;
	}
	// Prefer the compiler's side link. A split face can instead link from a
	// sibling on the same submodel and shader. Internal sides have no draw UVs.
	for ( int j = -1; j < model.surfaceCount; ++j ) {
		const int index = j < 0 ? face.source.surface : model.firstSurface + j;
		if ( index < model.firstSurface || index >= model.firstSurface + model.surfaceCount ) {
			continue;
		}
		if ( !Poll( settings, report ) || report.references >= settings.geometry.limits.maximumReferences ) {
			report.error = MAP_GEOMETRY_ERROR;
			return false;
		}
		++report.references;
		bspSurface_t surface;
		if ( !bsp.ReadSurface( index, surface ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		if ( surface.type == MST_PLANAR && surface.shader == shader &&
			 settings.entityTextureMatrix(
				 bsp, face, surface,
				 owner.scriptedMover || owner.brushMotion || owner.namedRoffs.Num( ) ? owner.origin : NULL, rows,
				 settings, report ) ) {
			return true;
		}
		if ( report.error != MAP_OK ) {
			return false;
		}
	}
	return false;
}

static int FilterMask( const collisionPolicy_t &policy );
static void Material( mapWriter_t &out, const mapSettings_t &settings, int kind, int profile );

static bool WriteCampaignBrushes( const bspView_t &bsp, const bspModel_t &model, const char *material, mapWriter_t &out,
								  const mapSettings_t &settings, mapReport_t &report, bool canonicalCoreShield = false,
								  const mapScriptRunner_t *owner = NULL ) {
	collisionHull_t hull;
	for ( int i = 0; i < model.brushCount; ++i ) {
		geometrySettings_t geometry = settings.geometry;
		geometry.limits.memoryLimit -= 4096;
		geometry.limits.maximumReferences -= report.references;
		if ( !DecodeBrush( bsp, model.firstBrush + i, geometry, hull, report.geometry ) ) {
			report.error = MAP_GEOMETRY_ERROR;
			return false;
		}
		report.references += report.geometry.referencesProcessed;
		if ( hull.sides.Num( ) < 4 ||
			 ( canonicalCoreShield && ( model.brushCount != 1 || hull.sides.Num( ) != 11 ||
										!SameShieldHalfSpace( hull.sides[ 7 ], hull.sides[ 9 ], model ) ||
										!SameShieldHalfSpace( hull.sides[ 6 ], hull.sides[ 10 ], model ) ) ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		out.Text( "{\nbrushDef3\n{\n" );
		for ( int side = 0; side < hull.sides.Num( ); ++side ) {
			if ( !Poll( settings, report ) ) {
				return false;
			}
			if ( ( canonicalCoreShield && side >= 9 ) || ( owner != NULL && hull.sides[ side ].compilerBevel ) ) {
				continue;
			}
			const bspPlane_t &plane = hull.sides[ side ].plane;
			out.Text( "( " );
			for ( int axis = 0; axis < 3; ++axis ) {
				out.Scalar( plane.normal[ axis ] );
				out.Text( " " );
			}
			out.Scalar( -plane.distance );
			float				   rows[ 2 ][ 3 ];
			const collisionSide_t &face = hull.sides[ side ];
			if ( owner != NULL && FindEntitySideProjection( bsp, model, face, *owner, settings, report, rows ) ) {
				out.Text( " ) ( " );
				for ( int row = 0; row < 2; ++row ) {
					out.Text( "( " );
					for ( int col = 0; col < 3; ++col ) {
						out.Scalar( rows[ row ][ col ] );
						out.Text( " " );
					}
					out.Text( ") " );
				}
				out.Text( ") \"" );
				out.Text( settings.brushMaterials[ face.source.shader ] );
				out.Text( "\"\n" );
				continue;
			}
			if ( report.error != MAP_OK ) {
				return false;
			}
			out.Text( " ) ( ( 0.015625 0 0 ) ( 0 0.015625 0 ) ) \"" );
			if ( owner != NULL && !owner->hologram && !hull.policy.occludes &&
				 !( hull.shader.contents & raven::CONTENTS_SOLID ) && FilterMask( hull.policy ) != 0 ) {
				const int profile =
					settings.surfaceSource != NULL
						? NativeSurfaceKey( NativeRavenSurface( face.shader.surfaceFlags ), settings.academyScene )
						: 0;
				Material( out, settings, FilterMask( hull.policy ), profile );
			} else {
				out.Text( material );
			}
			out.Text( "\"\n" );
		}
		out.Text( "}\n}\n" );
	}
	return report.error == MAP_OK;
}

} // namespace

static bool WriteTargetString( mapWriter_t &out, const entityView_t &entities, int i, const char *source,
							   const char *dest, bool academyPrint );
static bool WriteTargetValue( mapWriter_t &out, const entityView_t &entities, const entityString_t *value,
							  const char *dest, bool academyPrint );

namespace {

// ICARUS GET reads the original BSET strings, not the linked Q4 function names.
// The worldspawn helper receives BSET_SPAWN as its own BSET_USE in G_SpawnEntitiesFromString.
static bool WriteBehaviorNames( mapWriter_t &out, const mapSettings_t &settings, int index, bool worldSpawn = false,
								bool npc = false ) {
	if ( !settings.entities || ( !settings.academyScene && ( settings.multiplayerArena || !settings.jk2Campaign ) ) ) {
		return true;
	}
	const entityView_t &source = *settings.entities;
	if ( worldSpawn ) {
		return WriteTargetString( out, source, 0, "spawnscript", "scriptName_SET_USESCRIPT", false );
	}
	for ( const jkx::campaignBehaviorField_t &slot : jkx::campaignBehaviorFields ) {
		if ( slot.readable && !WriteTargetString( out, source, index, slot.SpawnKey( ), slot.original, false ) ) {
			return false;
		}
	}
	return WriteTargetString( out, source, index, "usescript", "scriptName_SET_USESCRIPT", false ) &&
		   WriteTargetString( out, source, index, "delayscript", "scriptName_SET_DELAYEDSCRIPT", false ) &&
		   ( !npc || WriteTargetString( out, source, index, "delayscripttime", "delayScriptTime", false ) );
}

static bool WriteNPCBehaviorNames( mapWriter_t &out, const mapSettings_t &settings, int index ) {
	return WriteBehaviorNames( out, settings, index, false, true );
}

static bool WriteScriptParms( mapWriter_t &out, const entityView_t &entities, int sourceEntity, int firstSlot ) {
	for ( int slot = firstSlot; slot <= 16; ++slot ) {
		char key[ 24 ];
		idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
		if ( !WriteTargetString( out, entities, sourceEntity, key + 7, key, false ) ) {
			return false;
		}
	}
	return true;
}

static bool WriteSpawnerFields( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	if ( settings.entities && !settings.multiplayerArena && ( settings.jk2Campaign || settings.academyScene ) ) {
		// NPC_Spawn passes the original sparse strings to ICARUS. Their meaning
		// depends on the active script, even when a value looks like a number.
		const entityView_t &source = *settings.entities;
		const int			index  = runner.sourceEntity;
		return WriteScriptParms( out, source, index, 1 ) &&
			   WriteTargetString( out, source, index, "target", "source_spawn_target", false ) &&
			   WriteTargetString( out, source, index, "closetarget", "source_close_target", false );
	}
	const char *const parameters[] = { runner.actorNavParameter, runner.actorSecondNavParameter,
									   runner.actorThirdNavParameter, NULL, runner.actorFifthNavParameter };
	for ( int i = 0; i < 5; ++i ) {
		if ( !parameters[ i ] || !*parameters[ i ] ) {
			continue;
		}
		if ( !out.Text( "\"source_parm" ) || !out.Integer( i + 1 ) || !out.Text( "\" \"" ) ||
			 !out.Text( parameters[ i ] ) || !out.Text( "\"\n" ) ) {
			return false;
		}
	}
	int firstNumeric = 0;
	while ( firstNumeric < 3 && *parameters[ firstNumeric ] ) {
		++firstNumeric;
	}
	return WriteCampaignNumericParms( out, runner, firstNumeric );
}

static bool WriteArenaScriptFields( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &owner ) {
	if ( !WriteBehaviorNames( out, settings, owner.sourceEntity, owner.worldSpawn ) ) {
		return false;
	}
	if ( !settings.multiplayerArena || !settings.academyScene || owner.worldSpawn ) {
		return true;
	}
	if ( owner.siegeOnly ) {
		out.Text( "\"siege_only\" \"1\"\n" );
	}
	if ( owner.arenaSpawn ) {
		out.Text( "\"spawn_function\" \"jk3::icarus_spawn_" );
		out.Integer( owner.sourceEntity );
		out.Text( "\"\n" );
	}
	// BSET_SPAWN and BSET_USE share the receiver's sparse string parameters.
	if ( settings.entities && ( owner.arenaSpawn || owner.arenaRunner || owner.relayCallback || owner.triggerCallback ||
								owner.usableCallback ) ) {
		return WriteScriptParms( out, *settings.entities, owner.sourceEntity, 1 );
	}
	return true;
}

static int CampaignTriggerTeam( const entityView_t &entities, int source, bool academy ) {
	const entityString_t *team = entities.LastField( source, "team" );
	if ( !team || !team->length ) {
		return 0;
	}
	// TranslateTeamName returns TEAM_FREE for unknown names. Academy's
	// TeamTable also takes enum names and returns -1 on a failed lookup.
	const char *const names[]  = { "free", "player", "enemy", "neutral" };
	const char *const tokens[] = { "TEAM_FREE", "TEAM_PLAYER", "TEAM_ENEMY", "TEAM_NEUTRAL" };
	for ( int i = 0; i < 4; ++i ) {
		if ( entities.Equal( *team, names[ i ] ) || ( academy && entities.Equal( *team, tokens[ i ] ) ) ) {
			return i;
		}
	}
	return academy ? -1 : 0;
}

static bool WriteCampaignTrigger( const bspView_t &bsp, const mapScriptRunner_t &trigger, mapWriter_t &out,
								  const mapSettings_t &settings, mapReport_t &report ) {
	bspModel_t model;
	if ( !bsp.ReadModel( trigger.triggerModel, model ) || model.brushCount <= 0 ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( trigger.alwaysOnUseBrush ) {
		out.Text( "{\n\"classname\" \"func_static\"\n\"name\" \"q3_confirm_panel_" );
		out.Integer( trigger.sourceEntity );
		out.Text( "\"\n\"model\" \"q3_confirm_panel_" );
		out.Integer( trigger.sourceEntity );
		out.Text( "\"\n\"solid\" \"1\"\n\"usable\" \"1\"\n\"player_use_brush\" \"1\"\n"
				  "\"use_cooldown_ms\" \"" );
		out.Integer( int( trigger.wait * 1000.0f + 0.5f ) );
		out.Text( "\"\n\"source_targetname\" \"" );
		out.Text( trigger.targetName );
		out.Text( "\"\n\"source_target\" \"" );
		out.Text( trigger.relayTarget );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( trigger.sourceEntity );
		out.Text( "\"\n" );
		if ( trigger.aimUse ) {
			out.Text( "\"aim_use\" \"1\"\n" );
		}
		char material[ 512 ];
		idStr::snPrintf( material, sizeof( material ), "%s/solid_translucent", settings.materialPrefix );
		return WriteCampaignBrushes( bsp, model, material, out, settings, report ) && out.Text( "}\n" );
	}
	out.Text( "{\n\"classname\" \"" );
	out.Text( "trigger_multiple" );
	out.Text( "\"\n\"name\" \"q3_trigger_" );
	out.Integer( trigger.sourceEntity );
	out.Text( "\"\n\"model\" \"q3_trigger_" );
	out.Integer( trigger.sourceEntity );
	out.Text( "\"\n\"brush_trigger\" \"1\"\n\"q3_source_entity\" \"" );
	out.Integer( trigger.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( trigger.targetName );
	out.Text( "\"\n\"source_script_targetname\" \"" );
	out.Text( trigger.scriptTargetName );
	if ( settings.entities ) {
		const entityString_t *type = settings.entities->Find( trigger.sourceEntity, "classname" );
		if ( type && ( settings.entities->Equal( *type, "trigger_once" ) ||
					   settings.entities->Equal( *type, "trigger_multiple" ) ) ) {
			out.Text( "\"\n\"source_classname\" \"" );
			out.Text( settings.entities->Equal( *type, "trigger_once" ) ? "trigger_once" : "trigger_multiple" );
			if ( !settings.multiplayerArena && ( settings.jk2Campaign || settings.academyScene ) ) {
				const int team = CampaignTriggerTeam( *settings.entities, trigger.sourceEntity, settings.academyScene );
				if ( team ) {
					out.Text( "\"\n\"trigger_team\" \"" );
					out.Integer( team );
				}
			}
		}
	}
	out.Text( "\"\n\"source_target\" \"" );
	out.Text( trigger.relayTarget );
	out.Text( "\"\n\"wait\" \"" );
	out.Scalar( trigger.wait );
	out.Text( "\"\n\"random\" \"" );
	out.Scalar( trigger.triggerRandom );
	out.Text( "\"\n\"delay\" \"" );
	out.Scalar( trigger.delay );
	out.Text( "\"\n" );
	if ( settings.entities && ( !settings.multiplayerArena || settings.academyScene ) &&
		 !WriteTargetString( out, *settings.entities, trigger.sourceEntity, "soundSet", "source_soundset", false ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( settings.entities && !settings.multiplayerArena ) {
		if ( settings.academyScene && ( trigger.triggerFlags & 32 ) &&
			 !WriteTargetString( out, *settings.entities, trigger.sourceEntity, "max_pilots", "max_pilots", false ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		float radius = 0;
		bool  found;
		if ( !settings.entities->Scalar( trigger.sourceEntity, "radius", radius, found ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		const bool conceal = found && radius;
		if ( conceal || trigger.triggerFacing ) {
			float angles[ 3 ] = { };
			if ( !settings.entities->Vector( trigger.sourceEntity, "angles", angles, found ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			if ( !found ) {
				angles[ 1 ] = trigger.triggerYaw;
			}
			if ( conceal ) {
				out.Text( "\"hide_radius\" \"" );
				out.Scalar( radius );
				out.Text( "\"\n" );
				out.VectorKey( "hide_angles", angles );
			}
			if ( trigger.triggerFacing ) {
				out.VectorKey( "trigger_angles", angles );
			}
		}
	}
	if ( settings.entities && settings.multiplayerArena && !settings.academyScene &&
		 ( !WriteTargetString( out, *settings.entities, trigger.sourceEntity, "teamnodmg", "teamnodmg", false ) ||
		   !WriteTargetString( out, *settings.entities, trigger.sourceEntity, "roffname", "roffname", false ) ||
		   !WriteTargetString( out, *settings.entities, trigger.sourceEntity, "rofftarget", "rofftarget", false ) ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( trigger.triggerFlags ) {
		out.Text( "\"source_spawnflags\" \"" );
		out.Integer( trigger.triggerFlags );
		out.Text( "\"\n" );
	}
	if ( settings.entities && settings.multiplayerArena && settings.academyScene ) {
		const entityView_t &entities = *settings.entities;
		const int			i		 = trigger.sourceEntity;
		// SP_trigger_once and SP_trigger_multiple replace either field alias
		// with a non-empty team string after G_ParseField has run.
		const entityString_t *team = entities.LastField( i, "team" );
		if ( !team || !team->length ) {
			team = entities.LastField( i, "alliedTeam", "teamuser" );
		}
		if ( !WriteTargetValue( out, entities, team, "alliedTeam", false ) ||
			 !WriteTargetString( out, entities, i, "siegetrig", "siegetrig", false ) ||
			 !WriteTargetString( out, entities, i, "usetime", "usetime", false ) ||
			 !WriteTargetValue( out, entities, entities.LastField( i, "idealclass" ), "idealclass", false ) ) {
			return false;
		}
		const entityString_t *type = entities.Find( i, "classname" );
		if ( type && entities.Equal( *type, "trigger_multiple" ) && entities.Find( i, "teambalance" ) &&
			 ( !WriteTargetString( out, entities, i, "teambalance", "teambalance", false ) ||
			   !WriteTargetString( out, entities, i, "target3", "source_target3", false ) ||
			   !WriteTargetString( out, entities, i, "target4", "source_target4", false ) ) ) {
			return false;
		}
	}
	if ( settings.multiplayerArena && trigger.relayTarget[ 0 ] ) {
		for ( int i = 0; i < settings.scriptRunnerCount; i++ ) {
			const mapScriptRunner_t &mover = settings.scriptRunners[ i ];
			if ( !( mover.slidingDoor || mover.platform ) || idStr::Icmp( mover.targetName, trigger.relayTarget ) ) {
				continue;
			}
			out.Text( "\"target" );
			out.Integer( mover.sourceEntity );
			out.Text( mover.platform ? "\" \"q3_plat_" : "\" \"q3_door_" );
			out.Integer( mover.sourceEntity );
			out.Text( "\"\n" );
		}
	}
	if ( trigger.triggerExitTarget[ 0 ] != '\0' ) {
		out.Text( "\"exit_target\" \"" );
		out.Text( trigger.triggerExitTarget );
		out.Text( "\"\n\"exit_delay\" \"" );
		out.Scalar( trigger.triggerExitDelay > 0 ? trigger.triggerExitDelay : 1.0f );
		out.Text( "\"\n" );
	}
	out.Text( trigger.inactive ? "\"inactive\" \"1\"\n" : "" );
	out.Text( trigger.triggerUse ? "\"require_use\" \"1\"\n" : "" );
	out.Text( trigger.aimUseReplacesTouch ? "\"aim_use_replaced\" \"1\"\n" : "" );
	if ( trigger.triggerSound[ 0 ] != '\0' ) {
		out.Text( "\"snd_trigger\" \"" );
		out.Text( trigger.triggerSound );
		out.Text( "\"\n" );
	}
	if ( trigger.triggerNPCOnly || trigger.triggerAnyActor ) {
		out.Text( trigger.triggerNPCOnly ? "\"noClient\" \"1\"\n\"npc_touch\" \"1\"\n"
										 : "\"anyTouch\" \"1\"\n\"actor_touch\" \"1\"\n" );
		out.Text( "\"npc_touch_name\" \"" );
		out.Text( trigger.triggerNPCName );
		out.Text( "\"\n" );
	}
	if ( trigger.triggerFacing ) {
		out.Text( "\"facing\" \"1\"\n\"angleLimit\" \"60\"\n\"angleFacing\" \"" );
		out.Scalar( trigger.triggerYaw );
		out.Text( "\"\n" );
	}
	if ( trigger.triggerCallback ) {
		out.Text( settings.academyScene ? "\"function\" \"jk3::icarus_runner_" : "\"call\" \"icarus_runner_" );
		out.Integer( trigger.sourceEntity );
		out.Text( "\"\n" );
	}
	return WriteArenaScriptFields( out, settings, trigger ) &&
		   WriteCampaignBrushes( bsp, model, "textures/common/trigmulti", out, settings, report ) && out.Text( "}\n" );
}

static int FilterMask( const collisionPolicy_t &policy ) {
	return ( policy.blocksPlayers ? 1 : 0 ) | ( policy.blocksActors ? 2 : 0 ) | ( policy.blocksShots ? 4 : 0 ) |
		   ( policy.restrictsBots ? 8 : 0 );
}

// Raven's invisible world seals can carry only CONTENTS_OPAQUE. Keep
// these independent of collision masks, liquid volumes and inline models.
static bool NonSolidWorldSeal( const bspShader_t &shader ) {
	return shader.contents == raven::CONTENTS_OPAQUE && ( shader.surfaceFlags & raven::SURF_NODRAW ) != 0;
}

static bool RenderProxyOccludes( const collisionHull_t &hull ) {
	if ( !hull.policy.occludes || ( hull.shader.surfaceFlags & raven::SURF_NODRAW ) == 0 ) {
		return hull.policy.occludes;
	}
	// Raven can store caulk as the brush shader for a solid window. Its
	// visible faces still need a nonopaque proxy so dmap keeps adjacent trim.
	const unsigned int solidTranslucent = raven::CONTENTS_SOLID | raven::CONTENTS_TRANSLUCENT;
	bool			   hasVisibleFace	= false;
	for ( int i = 0; i < hull.sides.Num( ); ++i ) {
		const collisionSide_t &side = hull.sides[ i ];
		if ( side.compilerBevel || ( side.shader.surfaceFlags & raven::SURF_NODRAW ) != 0 ) {
			continue;
		}
		if ( ( side.shader.contents & solidTranslucent ) != solidTranslucent ) {
			return true;
		}
		hasVisibleFace = true;
	}
	return !hasVisibleFace;
}

static void Material( mapWriter_t &out, const mapSettings_t &settings, int kind, int profile = 0 ) {
	out.Text( settings.materialPrefix );
	if ( kind == -2 ) {
		out.Text( "/opaque" );
	} else if ( kind == -1 ) {
		out.Text( "/solid_translucent" );
	} else {
		out.Text( "/filtered_" );
		out.Integer( kind );
	}
	if ( profile != 0 ) {
		out.Text( "/surface_" );
		out.Integer( profile );
	}
}

// Raven BSPs can retain a NODRAW collision patch alongside the planar
// triangles compiled from it. Recover its draw material only from the same
// model, with the same shader, contents and all four UV corners.
static const char *PatchDrawMaterial( const bspView_t &bsp, const bspModel_t &model, const bspSurface_t &patch,
									  const bspShader_t &shader, const mapSettings_t &settings, mapReport_t &report,
									  const idHashIndex *world ) {
	const int	corners[] = { 0, patch.patchWidth - 1, patch.vertexCount - patch.patchWidth, patch.vertexCount - 1 };
	bspVertex_t controls[ 4 ];
	for ( int i = 0; i < 4; ++i ) {
		if ( !bsp.ReadVertex( patch.firstVertex + corners[ i ], controls[ i ] ) ) {
			return NULL;
		}
	}
	int matched = 0;
	const int first	  = world ? world->First( world->GenerateKey( shader.name, false ) ) : 0;
	for ( int i = first; i >= 0 && i < model.surfaceCount; i = world ? world->Next( i ) : i + 1 ) {
		bspSurface_t face;
		bspShader_t	 material;
		if ( !Poll( settings, report ) || !bsp.ReadSurface( model.firstSurface + i, face ) ) {
			return NULL;
		}
		const uint64_t work = 1u + uint64_t( face.vertexCount );
		if ( work > settings.geometry.limits.maximumReferences - report.references ) {
			report.error		  = MAP_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_WORK_LIMIT;
			return NULL;
		}
		report.references += work;
		if ( world && ( *settings.nativeSurfaces )[ model.firstSurface + i ] ) {
			continue;
		}
		if ( face.type != MST_PLANAR || !face.indexCount || !settings.brushMaterials[ face.shader ] ||
			 !bsp.ReadShader( face.shader, material ) || material.contents != shader.contents ||
			 ( material.surfaceFlags ^ shader.surfaceFlags ) != raven::SURF_NODRAW ||
			 idStr::Icmp( material.name, shader.name ) ) {
			continue;
		}
		// World patches must have their own matching quad. Inline models
		// can split the corners across multiple draw batches.
		if ( world ) {
			matched = 0;
		}
		for ( int j = 0; j < face.vertexCount; ++j ) {
			bspVertex_t vertex;
			if ( !bsp.ReadVertex( face.firstVertex + j, vertex ) ) {
				return NULL;
			}
			for ( int k = 0; k < 4; ++k ) {
				const bspVertex_t &corner = controls[ k ];
				if ( corner.xyz[ 0 ] == vertex.xyz[ 0 ] && corner.xyz[ 1 ] == vertex.xyz[ 1 ] &&
					 corner.xyz[ 2 ] == vertex.xyz[ 2 ] ) {
					const float s = corner.st[ 0 ] - vertex.st[ 0 ];
					const float t = corner.st[ 1 ] - vertex.st[ 1 ];
					if ( s == floorf( s ) && t == floorf( t ) ) {
						matched |= 1 << k;
					}
				}
			}
		}
		if ( matched == 15 ) {
			if ( world ) {
				( *settings.nativeSurfaces )[ model.firstSurface + i ] = true;
			}
			return settings.brushMaterials[ face.shader ];
		}
	}
	return NULL;
}

// Preserve the original Bezier control mesh and its texture coordinates.
static bool WritePatchCollision( const bspView_t &bsp, const bspModel_t &model, const mapSettings_t &settings,
								 mapReport_t &report, mapWriter_t &out, const float *origin = NULL,
								 bool requireSolidPatch = false ) {
	bool solidPatch = false;
	idHashIndex quads;
	bool		indexed = false;
	for ( int index = 0; index < model.surfaceCount; ++index ) {
		bspSurface_t surface;
		if ( report.references == settings.geometry.limits.maximumReferences ) {
			report.error		  = MAP_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_WORK_LIMIT;
			return false;
		}
		++report.references;
		if ( !Poll( settings, report ) || !bsp.ReadSurface( model.firstSurface + index, surface ) ) {
			return false;
		}
		if ( surface.type != MST_PATCH ) {
			continue;
		}
		bspShader_t shader;
		if ( !bsp.ReadShader( surface.shader, shader ) ) {
			return false;
		}
		const char *draw = settings.brushMaterials != NULL ? settings.brushMaterials[ surface.shader ] : NULL;
		if ( draw == NULL &&
			 ( ( shader.contents & raven::CONTENTS_SOLID ) == 0 || ( shader.surfaceFlags & raven::SURF_SKY ) != 0 ) ) {
			continue;
		}
		const uint64_t controls = uint64_t( surface.patchWidth ) * surface.patchHeight;
		if ( controls > settings.geometry.limits.maximumReferences - report.references ) {
			report.error		  = MAP_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_WORK_LIMIT;
			return false;
		}
		report.references += controls;
		if ( !draw && settings.brushMaterials && ( shader.contents & raven::CONTENTS_SOLID ) &&
			 ( shader.surfaceFlags & raven::SURF_NODRAW ) ) {
			if ( !requireSolidPatch && !indexed ) {
				// Key world draw candidates once. A large map can contain
				// hundreds of otherwise identical collision patches.
				for ( int j = 0; j < model.surfaceCount; ++j ) {
					if ( report.references >= settings.geometry.limits.maximumReferences ) {
						report.error		  = MAP_GEOMETRY_ERROR;
						report.geometry.error = GEOMETRY_WORK_LIMIT;
						return false;
					}
					++report.references;
					bspSurface_t quad;
					const int	 id = model.firstSurface + j;
					if ( !Poll( settings, report ) || !bsp.ReadSurface( id, quad ) ) {
						return false;
					}
					if ( quad.type != MST_PLANAR || quad.vertexCount != 4 || quad.indexCount != 6 ||
						 ( *settings.nativeSurfaces )[ id ] ) {
						continue;
					}
					bspShader_t material;
					if ( !bsp.ReadShader( quad.shader, material ) ) {
						return false;
					}
					quads.Add( quads.GenerateKey( material.name, false ), j );
				}
				indexed = true;
			}
			draw =
				PatchDrawMaterial( bsp, model, surface, shader, settings, report, requireSolidPatch ? NULL : &quads );
			if ( report.error != MAP_OK ) {
				return false;
			}
		}
		if ( requireSolidPatch && ( shader.contents & raven::CONTENTS_SOLID ) ) {
			if ( !draw ) {
				if ( report.error == MAP_OK ) {
					report.error = MAP_BAD_INPUT;
				}
				return false;
			}
			solidPatch = true;
		}
		out.Text( "{\npatchDef2\n{\n\"" );
		const int profile = settings.surfaceSource != NULL
								? NativeSurfaceKey( NativeRavenSurface( shader.surfaceFlags ), settings.academyScene )
								: 0;
		if ( draw != NULL ) {
			out.Text( draw );
			( *settings.nativeSurfaces )[ model.firstSurface + index ] = true;
		} else {
			Material( out, settings, -1, profile );
		}
		out.Text( "\"\n( " );
		out.Integer( surface.patchWidth );
		out.Text( " " );
		out.Integer( surface.patchHeight );
		out.Text( " 0 0 0 )\n(\n" );
		for ( int x = 0; x < surface.patchWidth; ++x ) {
			out.Text( "( " );
			for ( int y = 0; y < surface.patchHeight; ++y ) {
				bspVertex_t vertex;
				if ( !Poll( settings, report ) ||
					 !bsp.ReadVertex( surface.firstVertex + y * surface.patchWidth + x, vertex ) ) {
					return false;
				}
				out.Text( "( " );
				for ( int axis = 0; axis < 3; ++axis ) {
					out.Scalar( vertex.xyz[ axis ] + ( origin != NULL ? origin[ axis ] : 0.0f ) );
					out.Text( " " );
				}
				out.Scalar( draw != NULL ? vertex.st[ 0 ] : 0 );
				out.Text( " " );
				out.Scalar( draw != NULL ? vertex.st[ 1 ] : 0 );
				out.Text( " ) " );
			}
			out.Text( ")\n" );
		}
		if ( !out.Text( ")\n}\n}\n" ) ) {
			return false;
		}
	}
	if ( requireSolidPatch && !solidPatch ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	return true;
}

// Each root-to-leaf path is a convex intersection of the original split
// half-spaces. Clip one candidate face at a time and stream the active planes.
class structuralWriter_t {
public:
	structuralWriter_t( const bspView_t &source, const mapSettings_t &options, mapReport_t &result,
						mapWriter_t &writer )
		: bsp( source ), settings( options ), report( result ), out( writer ) {
	}

	bool Write( const bspModel_t &model ) {
		const uint64_t scratch = 128u * 1024u;
		if ( uint64_t( bsp.FileBytes( ) ) + scratch > settings.geometry.limits.memoryLimit ) {
			report.error		  = MAP_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_MEMORY_LIMIT;
			return false;
		}
		const uint64_t peak = uint64_t( bsp.FileBytes( ) ) + scratch;
		if ( peak > report.peakMemoryBytes ) {
			report.peakMemoryBytes = peak;
		}
		float low[ 3 ];
		float high[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			low[ axis ]	 = model.minimum[ axis ];
			high[ axis ] = model.maximum[ axis ];
		}
		bool open = false;
		for ( int i = 0; i < bsp.RecordCount( LUMP_LEAVES ); ++i ) {
			bspLeaf_t leaf;
			if ( !Work( 1 ) || !bsp.ReadLeaf( i, leaf ) ) {
				return false;
			}
			if ( leaf.cluster < 0 ) {
				continue;
			}
			open = true;
			for ( int axis = 0; axis < 3; ++axis ) {
				const float leafLow	 = float( leaf.bounds[ 0 ][ axis ] );
				const float leafHigh = float( leaf.bounds[ 1 ][ axis ] );
				if ( leafLow < low[ axis ] ) {
					low[ axis ] = leafLow;
				}
				if ( leafHigh > high[ axis ] ) {
					high[ axis ] = leafHigh;
				}
			}
		}
		if ( !open ) {
			return BadCell( );
		}
		span = 1;
		for ( int axis = 0; axis < 3; ++axis ) {
			low[ axis ] -= 64;
			high[ axis ] += 64;
			if ( low[ axis ] < -65536 || high[ axis ] > 65536 || low[ axis ] >= high[ axis ] ) {
				return BadCell( );
			}
			span += fabs( double( low[ axis ] ) ) + fabs( double( high[ axis ] ) );
			planes[ axis * 2 ]					  = bspPlane_t( );
			planes[ axis * 2 ].normal[ axis ]	  = -1;
			planes[ axis * 2 ].distance			  = -low[ axis ];
			planes[ axis * 2 + 1 ]				  = bspPlane_t( );
			planes[ axis * 2 + 1 ].normal[ axis ] = 1;
			planes[ axis * 2 + 1 ].distance		  = high[ axis ];
		}
		return Visit( 0, 6 ) && ( reachedOpen || BadCell( ) );
	}

private:
	enum {
		MAX_PLANES = 262,
		MAX_POINTS = MAX_PLANES + 4
	};

	struct point_t {
		double value[ 3 ];
	};

	bool BadCell( ) {
		report.error = MAP_STRUCTURAL_ERROR;
		return false;
	}

	bool Work( uint64_t count ) {
		if ( count > settings.geometry.limits.maximumReferences - report.references ) {
			report.error		  = MAP_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_WORK_LIMIT;
			return false;
		}
		report.references += count;
		return Poll( settings, report );
	}

	static double Distance( const point_t &point, const bspPlane_t &plane ) {
		const double d = point.value[ 0 ] * plane.normal[ 0 ] + point.value[ 1 ] * plane.normal[ 1 ] +
						 point.value[ 2 ] * plane.normal[ 2 ] - plane.distance;
		return fabs( d ) <= 1e-7 ? 0 : d;
	}

	int Clip( const point_t *input, int count, point_t *output, const bspPlane_t &plane ) {
		int	   written	= 0;
		int	   previous = count - 1;
		double a		= Distance( input[ previous ], plane );
		for ( int current = 0; current < count; ++current ) {
			const double b = Distance( input[ current ], plane );
			if ( ( a < 0 && b > 0 ) || ( a > 0 && b < 0 ) ) {
				if ( written == MAX_POINTS ) {
					return -1;
				}
				const double fraction = a / ( a - b );
				for ( int axis = 0; axis < 3; ++axis ) {
					output[ written ].value[ axis ] =
						input[ previous ].value[ axis ] +
						fraction * ( input[ current ].value[ axis ] - input[ previous ].value[ axis ] );
				}
				++written;
			}
			if ( b <= 0 ) {
				if ( written == MAX_POINTS ) {
					return -1;
				}
				output[ written++ ] = input[ current ];
			}
			previous = current;
			a		 = b;
		}
		return written;
	}

	bool Face( int face, int planeCount, double &area ) {
		const bspPlane_t &plane			= planes[ face ];
		const double	  x				= plane.normal[ 0 ];
		const double	  y				= plane.normal[ 1 ];
		const double	  z				= plane.normal[ 2 ];
		const double	  lengthSquared = x * x + y * y + z * z;
		const bool		  vertical		= fabs( z ) > .9;
		const double	  u[ 3 ]		= { vertical ? -z : -y, vertical ? 0 : x, vertical ? x : 0 };
		const double	  v[ 3 ]		= { y * u[ 2 ] - z * u[ 1 ], z * u[ 0 ] - x * u[ 2 ], x * u[ 1 ] - y * u[ 0 ] };
		const int		  signs[ 4 ][ 2 ] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
		for ( int i = 0; i < 4; ++i ) {
			for ( int axis = 0; axis < 3; ++axis ) {
				points[ 0 ][ i ].value[ axis ] =
					plane.normal[ axis ] * double( plane.distance ) / lengthSquared +
					span * 4 * ( signs[ i ][ 0 ] * u[ axis ] + signs[ i ][ 1 ] * v[ axis ] );
			}
		}
		int count  = 4;
		int buffer = 0;
		for ( int i = 0; i < planeCount && count >= 3; ++i ) {
			if ( i == face ) {
				continue;
			}
			if ( !Work( uint64_t( count ) ) ) {
				return false;
			}
			count = Clip( points[ buffer ], count, points[ 1 - buffer ], planes[ i ] );
			if ( count < 0 ) {
				return BadCell( );
			}
			buffer = 1 - buffer;
		}
		area				   = 0;
		const point_t *polygon = points[ buffer ];
		for ( int i = 1; i + 1 < count; ++i ) {
			double a[ 3 ];
			double b[ 3 ];
			for ( int axis = 0; axis < 3; ++axis ) {
				a[ axis ] = polygon[ i ].value[ axis ] - polygon[ 0 ].value[ axis ];
				b[ axis ] = polygon[ i + 1 ].value[ axis ] - polygon[ 0 ].value[ axis ];
			}
			area += x * ( a[ 1 ] * b[ 2 ] - a[ 2 ] * b[ 1 ] ) + y * ( a[ 2 ] * b[ 0 ] - a[ 0 ] * b[ 2 ] ) +
					z * ( a[ 0 ] * b[ 1 ] - a[ 1 ] * b[ 0 ] );
		}
		area = fabs( area ) * .5 / lengthSquared;
		return true;
	}

	bool Emit( int leaf, int planeCount ) {
		int	   active[ MAX_PLANES ];
		int	   count  = 0;
		double volume = 0;
		for ( int i = 0; i < planeCount; ++i ) {
			bool duplicate = false;
			for ( int j = 0; j < count; ++j ) {
				const bspPlane_t &other = planes[ active[ j ] ];
				const bspPlane_t &plane = planes[ i ];
				if ( plane.distance == other.distance && plane.normal[ 0 ] == other.normal[ 0 ] &&
					 plane.normal[ 1 ] == other.normal[ 1 ] && plane.normal[ 2 ] == other.normal[ 2 ] ) {
					duplicate = true;
					break;
				}
			}
			if ( duplicate ) {
				continue;
			}
			double area;
			if ( !Face( i, planeCount, area ) ) {
				return false;
			}
			if ( area > 1e-8 ) {
				active[ count++ ] = i;
				volume += area * planes[ i ].distance / 3;
			}
		}
		if ( count < 4 || volume <= 1e-6 ) {
			return true;
		}
		if ( report.structuralBrushes >= 65536 ) {
			return BadCell( );
		}
		out.Text( "// source solid leaf " );
		out.Integer( leaf );
		out.Text( "\n{\nbrushDef3\n{\n" );
		for ( int i = 0; i < count; ++i ) {
			const bspPlane_t &plane = planes[ active[ i ] ];
			out.Text( "( " );
			for ( int axis = 0; axis < 3; ++axis ) {
				out.Scalar( plane.normal[ axis ] );
				out.Text( " " );
			}
			out.Scalar( -plane.distance );
			out.Text( " ) ( ( 0.015625 0 0 ) ( 0 0.015625 0 ) ) \"" );
			Material( out, settings, -2 );
			out.Text( "\"\n" );
		}
		out.Text( "}\n}\n" );
		++report.structuralBrushes;
		return report.error == MAP_OK;
	}

	bool Visit( int index, int planeCount ) {
		if ( !Work( 1 ) ) {
			return false;
		}
		if ( index < 0 ) {
			const int leafIndex = int( -int64_t( index ) - 1 );
			bspLeaf_t leaf;
			if ( !bsp.ReadLeaf( leafIndex, leaf ) ) {
				return BadCell( );
			}
			if ( leaf.cluster >= 0 ) {
				reachedOpen = true;
				return true;
			}
			return Emit( leafIndex, planeCount );
		}
		bspNode_t  node;
		bspPlane_t plane;
		if ( planeCount >= MAX_PLANES || !bsp.ReadNode( index, node ) || !bsp.ReadPlane( node.plane, plane ) ) {
			return BadCell( );
		}
		planes[ planeCount ].distance = -plane.distance;
		for ( int axis = 0; axis < 3; ++axis ) {
			planes[ planeCount ].normal[ axis ] = -plane.normal[ axis ];
		}
		if ( !Visit( node.children[ 0 ], planeCount + 1 ) ) {
			return false;
		}
		planes[ planeCount ] = plane;
		return Visit( node.children[ 1 ], planeCount + 1 );
	}

	const bspView_t		&bsp;
	const mapSettings_t &settings;
	mapReport_t			&report;
	mapWriter_t			&out;
	bspPlane_t			 planes[ MAX_PLANES ];
	point_t				 points[ 2 ][ MAX_POINTS ];
	double				 span;
	bool				 reachedOpen = false;
};
} // namespace

bool WriteBrushCollisionEntity( const bspView_t &bsp, int modelIndex, idFile &file, const mapSettings_t &settings,
								mapReport_t &report ) {
	bspModel_t model;
	if ( !bsp.ReadModel( modelIndex, model ) || model.brushCount <= 0 ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	mapWriter_t out( file, settings, report );
	return out.Text( "{\n\"classname\" \"func_static\"\n" ) &&
		   WriteCampaignBrushes( bsp, model, "textures/common/caulk", out, settings, report ) && out.Text( "}\n" );
}


static const char POINT_LIGHT_MATERIAL[] = "\n{\nlightFalloffImage makeIntensity( gfx/lights/squarelight1a.tga )\n"
										   "{\nmap gfx/lights/squarelight1.tga\ncolored\nzeroClamp\n}\n}\n";

bool WriteBespinDirectLights( idFile &entities, idFile &material, const bespinLightLayout_t &layout, const char *prefix,
							  const mapSettings_t &settings, mapReport_t &report ) {
	if ( !SafePath( prefix ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	mapWriter_t out( entities, settings, report );
	mapWriter_t decl( material, settings, report );
	if ( !decl.Text( prefix ) || !decl.Text( "/live_direct" ) || !decl.Text( POINT_LIGHT_MATERIAL ) ) {
		return false;
	}
	for ( int i = 0; i < layout.lights.Num( ); ++i ) {
		const bespinLayoutLight_t &light = layout.lights[ i ];
		if ( !light.direct ) {
			continue;
		}
		if ( !Poll( settings, report ) ) {
			return false;
		}
		out.Text( "\n{\n\"classname\" \"light\"\n\"name\" \"direct_" );
		out.Integer( layout.sources[ light.firstSource ] );
		out.Text( "\"\n\"live_direct\" \"1\"\n\"layout_sources\" \"" );
		for ( int member = 0; member < light.sourceCount; ++member ) {
			if ( member != 0 ) {
				out.Text( " " );
			}
			out.Integer( layout.sources[ light.firstSource + member ] );
		}
		out.Text( "\"\n\"texture\" \"" );
		out.Text( prefix );
		out.Text( "/live_direct\"\n" );
		const float center[ 3 ] = { light.emitter[ 0 ] - light.origin[ 0 ], light.emitter[ 1 ] - light.origin[ 1 ],
									light.emitter[ 2 ] - light.origin[ 2 ] };
		out.VectorKey( "origin", light.origin );
		out.VectorKey( "light_center", center );
		out.VectorKey( "light_radius", light.radius );
		out.VectorKey( "_color", light.color );
		if ( !light.shadows ) {
			out.Text( "\"noshadows\" \"1\"\n" );
		}
		if ( !out.Text( "}\n" ) ) {
			return false;
		}
	}
	return true;
}

static bool WriteRetainedLight( mapWriter_t &out, const retainedLight_t &light, const pointLightBounds_t &bounds,
								const lightProjector_t *projector, const char *lightPrefix, bool bakeOnly,
								float exposure, bool controlled, bool multiplayer ) {
	out.Text( "{\n\"classname\" \"light\"\n\"name\" \"q3_light_" );
	out.Integer( light.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( light.sourceEntity );
	out.Text( "\"\n\"q3_light_style\" \"" );
	out.Integer( light.style );
	out.Text( "\"\n" );
	out.VectorKey( "origin", light.origin );
	float color[ 3 ] = { };
	if ( !light.subtractive ) {
		for ( int component = 0; component < 3; ++component ) {
			color[ component ] = light.timeZeroColor[ component ] * exposure;
		}
	}
	out.VectorKey( "_color", color );
	if ( controlled && !light.subtractive ) {
		// The first sample can be black. Retain the source intensity so a
		// subsequent channel can brighten without dividing by the first one.
		float		 base[ 3 ];
		const double brightness = double( light.intensity ) * double( light.scale ) / 300.0;
		for ( int component = 0; component < 3; ++component ) {
			base[ component ] = float( brightness * light.sourceColor[ component ] * exposure );
			if ( !bspView_t::FloatIsFinite( base[ component ] ) ) {
				return false;
			}
		}
		out.VectorKey( "q3_light_base", base );
		if ( multiplayer ) {
			// Network the style sample once. Native color packing loses
			// intensity for authored lights brighter than one.
			out.Text( "\"networkSync\" \"0\"\n" );
		}
	}
	if ( light.subtractive ) {
		out.Text( "\"q3_subtractive\" \"1\"\n" );
	}
	if ( bakeOnly || bounds.parentEntity >= 0 ) {
		out.Text( "\"texture\" \"" );
		out.Text( lightPrefix );
		out.Text( bakeOnly			  ? "/bake_point\"\n\"bake_only\" \"1\"\n"
				  : projector != NULL ? "/spot/sublight_fit\"\n"
									  : "/sublight_fit\"\n" );
	}
	if ( bounds.parentEntity >= 0 ) {
		out.Text( "\"light_group\" \"sub\"\n\"parent_light\" \"q3_light_" );
		out.Integer( bounds.parentEntity );
		out.Text( "\"\n\"q3_parent_overlap\" \"" );
		out.Scalar( bounds.parentOverlap );
		out.Text( "\"\n" );
	}
	if ( light.startOff ) {
		out.Text( "\"start_off\" \"1\"\n" );
	}
	if ( light.protectedSource ) {
		out.Text( "\"q3_light_protected\" \"1\"\n" );
	}
	if ( light.missingTargetFallback ) {
		out.Text( "\"q3_light_missing_target\" \"1\"\n" );
	}
	if ( light.ambiguousTargetResolved ) {
		out.Text( "\"q3_light_q3map2_first_exact_target\" \"1\"\n" );
	}
	if ( light.targetEntity < 0 ) {
		const float radius[ 3 ] = { light.nativeRadius, light.nativeRadius, light.nativeRadius };
		out.VectorKey( "light_radius", bounds.trimmed ? bounds.radius : radius );
		if ( bounds.trimmed ) {
			out.VectorKey( "light_origin", bounds.origin );
			out.VectorKey( "light_center", bounds.center );
			out.Text( "\"q3_point_trim_escape_mask\" \"" );
			out.Integer( bounds.escapedFaces );
			out.Text( "\"\n" );
		}
	} else {
		const lightProjector_t &spot = *projector;
		out.VectorKey( "light_target", spot.target );
		out.VectorKey( "light_right", spot.right );
		out.VectorKey( "light_up", spot.up );
		out.VectorKey( "light_start", spot.start );
		out.VectorKey( "light_end", spot.end );
		out.Text( "\"q3_source_light_target\" \"" );
		out.Integer( light.targetEntity );
		out.Text( "\"\n" );
	}
	return out.Text( "}\n" );
}

static bool PreparePointBounds( const bspView_t &bsp, const bspModel_t &model, const retainedLight_t &light,
								const mapSettings_t &settings, mapReport_t &report, pointLightBounds_t &bounds ) {
	if ( settings.pointTrim == NULL ) {
		return true;
	}
	uint64_t work = settings.geometry.limits.maximumReferences - report.references;
	if ( !TrimPointLight( bsp, model, light, *settings.pointTrim, settings.geometry.limits, work, bounds,
						  settings.worldTriangles ) ) {
		report.references		 = settings.geometry.limits.maximumReferences - work;
		report.error			 = MAP_GEOMETRY_ERROR;
		report.failedLightEntity = light.sourceEntity;
		return false;
	}
	report.references = settings.geometry.limits.maximumReferences - work;
	report.pointRays += bounds.rays;
	report.trimmedPointLights += bounds.trimmed ? 1 : 0;
	return true;
}

static bool PrepareRetainedProjector( const bspView_t &bsp, const bspModel_t &model, const retainedLight_t &light,
									  const mapSettings_t &settings, mapReport_t &report,
									  lightProjector_t &projector ) {
	if ( light.targetEntity >= 0 ) {
		projector = SpotlightProjector( light );
		if ( ( settings.spotTrim != NULL || settings.projectorAreas != NULL ) && !light.startOff &&
			 !light.zeroContribution && !light.subtractive ) {
			uint64_t		work = settings.geometry.limits.maximumReferences - report.references;
			projectorTrim_t result;
			bool			sideTrimmed = false;
			if ( ( settings.spotTrim != NULL &&
				   !TrimProjectorDepth( bsp, model, *settings.spotTrim, settings.geometry.limits, work, projector,
										result, settings.worldTriangles ) ) ||
				 ( settings.projectorAreas != NULL &&
				   !FitProjectorAreaSides( *settings.projectorAreas, settings.geometry.limits, work, projector,
										   sideTrimmed, &bsp, &model, settings.worldTriangles ) ) ) {
				report.references		 = settings.geometry.limits.maximumReferences - work;
				report.error			 = MAP_GEOMETRY_ERROR;
				report.failedLightEntity = light.sourceEntity;
				return false;
			}
			report.references = settings.geometry.limits.maximumReferences - work;
			report.spotlightRays += result.rays;
			report.trimmedSpotlights += result.trimmed ? 1 : 0;
			report.areaTrimmedSpotlights += sideTrimmed ? 1 : 0;
			report.tiltedSpotlights += result.tilted ? 1 : 0;
		}
	}
	return true;
}

static bool WriteRetainedLights( const bspView_t &bsp, const bspModel_t &model, mapWriter_t &out,
								 const mapSettings_t &settings, mapReport_t &report ) {
	idList<pointLightBounds_t> groupedBounds;
	idList<lightProjector_t>   groupedProjectors;
	if ( settings.groupPoints ) {
		const int count = settings.retainedLights->Count( );
		if ( count > 4096 ||
			 uint64_t( count + 16 ) * ( sizeof( pointLightBounds_t ) + sizeof( lightProjector_t ) ) >
				 settings.geometry.limits.memoryLimit ||
			 !SafePath( settings.surfaceLightPrefix ) ) {
			report.error = MAP_GEOMETRY_ERROR;
			return false;
		}
		groupedBounds.SetNum( count );
		groupedProjectors.SetNum( count );
		for ( int i = 0; i < count; ++i ) {
			const retainedLight_t &light = *settings.retainedLights->Light( i );
			if ( !PreparePointBounds( bsp, model, light, settings, report, groupedBounds[ i ] ) ||
				 !PrepareRetainedProjector( bsp, model, light, settings, report, groupedProjectors[ i ] ) ) {
				return false;
			}
		}
		uint64_t work = settings.geometry.limits.maximumReferences - report.references;
		if ( !GroupAuthoredLights( *settings.retainedLights, groupedProjectors, groupedBounds, settings.geometry.limits,
								   work ) ) {
			report.error = MAP_GEOMETRY_ERROR;
			return false;
		}
		report.references = settings.geometry.limits.maximumReferences - work;
	}
	for ( int i = 0; i < settings.retainedLights->Count( ); ++i ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		const retainedLight_t &light = *settings.retainedLights->Light( i );
		pointLightBounds_t	   bounds;
		if ( settings.groupPoints ) {
			bounds = groupedBounds[ i ];
			report.groupedAuthoredLights += bounds.parentEntity >= 0 ? 1 : 0;
		} else if ( !PreparePointBounds( bsp, model, light, settings, report, bounds ) ) {
			return false;
		}
		lightProjector_t projector;
		if ( settings.groupPoints ) {
			projector = groupedProjectors[ i ];
		} else if ( !PrepareRetainedProjector( bsp, model, light, settings, report, projector ) ) {
			return false;
		}
		const bool bakeOnly =
			settings.bakeOnlyPoints && light.targetEntity < 0 && !light.protectedSource && !light.zeroContribution;
		// The test arena's six scale-4 bulbs were authored for a baked lightmap.
		// Attenuate their native preview exposure while preserving the authored light positions.
		const float exposure = settings.jk2TavionDuel ? 1.0f / 16.0f : 1.0f;
		const bool	named	   = settings.entities && ( !settings.multiplayerArena || settings.academyScene ) &&
								 settings.entities->Find( light.sourceEntity, "targetname" );
		const bool	controlled = named || ( light.style > 0 && light.style < 64 );
		if ( !WriteRetainedLight( out, light, bounds, light.targetEntity >= 0 ? &projector : NULL,
								  settings.surfaceLightPrefix, bakeOnly, exposure, controlled,
								  settings.multiplayerArena ) ) {
			return false;
		}
		++report.retainedLights;
		report.bakeOnlyPointLights += bakeOnly ? 1 : 0;
	}
	return true;
}

bool WriteRetainedMapLights( const bspView_t &bsp, idFile &file, const mapSettings_t &settings, mapReport_t &report ) {
	report = mapReport_t( );
	bspModel_t model;
	if ( settings.retainedLights == NULL || !settings.retainedLights->IsValid( ) ||
		 ( settings.surfaceSource != NULL && settings.surfaceSource != &bsp ) || !bsp.ReadModel( 0, model ) ||
		 ( settings.bakeOnlyPoints && !SafePath( settings.surfaceLightPrefix ) ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	mapWriter_t out( file, settings, report );
	return WriteRetainedLights( bsp, model, out, settings, report );
}

static void WriteSurfaceLightIdentity( mapWriter_t &out, const mapSurfaceLight_t &light ) {
	out.Integer( light.sourceSurface );
	if ( light.scopedToOwner ) {
		out.Text( "_owner_" );
		out.Integer( light.boundMoverEntity );
	}
}

static bool WriteSurfaceLights( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	for ( int i = 0; i < settings.surfaceLightCount; ++i ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		const mapSurfaceLight_t &light = settings.surfaceLights[ i ];
		out.Text( "{\n\"classname\" \"light\"\n\"name\" \"q3_surface_light_" );
		WriteSurfaceLightIdentity( out, light );
		out.Text( "\"\n\"surface_light\" \"1\"\n" );
		out.Text( "\"texture\" \"" );
		out.Text( settings.surfaceLightPrefix );
		out.Text( "/surface_light_" );
		WriteSurfaceLightIdentity( out, light );
		out.Text( "\"\n" );
		if ( light.scopedToOwner && light.boundMoverEntity <= 0 ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		if ( light.boundMoverEntity >= 0 ) {
			bool found = false;
			for ( int j = 0; j < settings.scriptRunnerCount; ++j ) {
				if ( !Poll( settings, report ) ) {
					return false;
				}
				const mapScriptRunner_t &runner = settings.scriptRunners[ j ];
				if ( runner.sourceEntity == light.boundMoverEntity && runner.scriptedMover && runner.usableModel > 0 ) {
					found = true;
					break;
				}
			}
			if ( !found ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			out.Text( "\"bind\" \"q3_mover_" );
			out.Integer( light.boundMoverEntity );
			out.Text( "\"\n\"noPrelight\" \"1\"\n" );
		}
		out.VectorKey( "origin", light.origin );
		out.VectorKey( "light_origin", light.projector.origin );
		out.VectorKey( "_color", light.color );
		out.VectorKey( "light_target", light.projector.target );
		out.VectorKey( "light_right", light.projector.right );
		out.VectorKey( "light_up", light.projector.up );
		out.VectorKey( "light_start", light.projector.start );
		out.VectorKey( "light_end", light.projector.end );
		out.Text( "}\n" );
	}
	return report.error == MAP_OK;
}

static bool WriteSurfaceFlares( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	for ( int i = 0; i < settings.surfaceLightCount; ++i ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		const mapSurfaceLight_t &light = settings.surfaceLights[ i ];
		if ( !light.fixtureFlare ) {
			continue;
		}
		// Keep each flare in its own model so the deform always sees one quad.
		float center[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			center[ axis ] = light.flareCenter[ axis ] + light.projector.direction[ axis ] * light.flareOffset;
		}
		out.Text( "\n{\n\"classname\" \"func_static\"\n\"name\" \"q3_surface_flare_" );
		WriteSurfaceLightIdentity( out, light );
		out.Text( "\"\n\"model\" \"q3_surface_flare_" );
		WriteSurfaceLightIdentity( out, light );
		out.Text( "\"\n\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n\"noshadows\" \"1\"\n"
				  "\"noFlood\" \"1\"\n\"lightGridBakeExclude\" \"1\"\n" );
		out.RawVectorKey( "origin", center );
		out.Text( "{\npatchDef3\n{\n\"" );
		out.Text( settings.surfaceLightPrefix );
		out.Text( "/" );
		out.Text( light.fixtureFlare->materialSuffix );
		out.Text( "\"\n( 3 3 1 1 0 0 0 )\n(\n" );
		for ( int x = 0; x < 3; ++x ) {
			out.Text( "( " );
			for ( int y = 0; y < 3; ++y ) {
				out.Text( "( " );
				for ( int axis = 0; axis < 3; ++axis ) {
					out.Scalar( center[ axis ] + light.flareRight[ axis ] * ( x - 1 ) +
								light.flareUp[ axis ] * ( 1 - y ) );
					out.Text( " " );
				}
				out.Scalar( x * 0.5f );
				out.Text( " " );
				out.Scalar( y * 0.5f );
				out.Text( " ) " );
			}
			out.Text( ")\n" );
		}
		out.Text( ")\n}\n}\n}\n" );
	}
	return report.error == MAP_OK;
}

bool WriteSurfaceMapFlares( idFile &file, const mapSettings_t &settings, mapReport_t &report ) {
	mapWriter_t out( file, settings, report );
	return WriteSurfaceFlares( out, settings, report );
}

bool WriteSurfaceMapLights( idFile &file, const mapSettings_t &settings, mapReport_t &report ) {
	report = mapReport_t( );
	if ( settings.surfaceLightCount < 0 || settings.scriptRunnerCount < 0 ||
		 ( settings.surfaceLightCount > 0 &&
		   ( settings.surfaceLights == NULL || !SafePath( settings.surfaceLightPrefix ) ) ) ||
		 ( settings.scriptRunnerCount > 0 && settings.scriptRunners == NULL ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	mapWriter_t out( file, settings, report );
	return WriteSurfaceLights( out, settings, report );
}

static bool WriteNonBlockingFaces( const bspView_t &bsp, const bspModel_t &model, const idList<int> &brushes,
								   const mapSettings_t &settings, mapReport_t &report, mapWriter_t &out ) {
	for ( int i = 0; i < brushes.Num( ); ++i ) {
		geometrySettings_t limits = settings.geometry;
		limits.limits.maximumReferences -= report.references;
		collisionHull_t hull;
		if ( !DecodeBrush( bsp, brushes[ i ], limits, hull, report.geometry ) ) {
			report.error = MAP_GEOMETRY_ERROR;
			return false;
		}
		report.references += report.geometry.referencesProcessed;
		bool opened = false;
		for ( int j = 0; j < hull.sides.Num( ); ++j ) {
			const collisionSide_t &side = hull.sides[ j ];
			const int			   id	= side.source.surface;
			if ( side.compilerBevel || id < model.firstSurface || id >= model.firstSurface + model.surfaceCount ||
				 ( *settings.nativeSurfaces )[ id ] ) {
				continue;
			}
			idList<int> fragments;
			for ( int part = -1; part < fragments.Num( ); ++part ) {
				const int drawId = part < 0 ? id : fragments[ part ];
				if ( ( *settings.nativeSurfaces )[ drawId ] ) {
					continue;
				}
				bspSurface_t surface;
				if ( !bsp.ReadSurface( drawId, surface ) || !Poll( settings, report ) ) {
					return false;
				}
				float			   rows[ 2 ][ 3 ];
				idList<bspPlane_t> planes;
				if ( surface.type != MST_PLANAR || side.source.shader != surface.shader ||
					 !settings.brushMaterials[ surface.shader ] ||
					 !settings.nonBlockingFace( bsp, hull, side, surface, rows, planes, part < 0 ? &fragments : NULL,
												settings, report ) ) {
					if ( report.error != MAP_OK ) {
						return false;
					}
					continue;
				}
				if ( !opened ) {
					out.Text(
						"// nonblocking source brush\n{\n\"classname\" \"func_static\"\n\"name\" \"q3_render_brush_" );
					out.Integer( hull.sourceBrush );
					out.Text( "\"\n\"model\" \"q3_render_brush_" );
					out.Integer( hull.sourceBrush );
					out.Text( "\"\n\"origin\" \"0 0 0\"\n\"noFlood\" \"1\"\n\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n" );
					opened = true;
				}
				out.Text( "// draw surface " );
				out.Integer( drawId );
				out.Text( "\n{\nbrushDef3\n{\n" );
				for ( int k = 0; k < planes.Num( ); ++k ) {
					out.Text( "( " );
					for ( int axis = 0; axis < 3; ++axis ) {
						out.Scalar( planes[ k ].normal[ axis ] );
						out.Text( " " );
					}
					out.Scalar( -planes[ k ].distance );
					if ( k == 0 ) {
						out.Text( " ) ( " );
						for ( int c = 0; c < 2; ++c ) {
							out.Text( "( " );
							for ( int e = 0; e < 3; ++e ) {
								out.Scalar( rows[ c ][ e ] );
								out.Text( " " );
							}
							out.Text( ") " );
						}
						out.Text( ") \"" );
						out.Text( settings.brushMaterials[ surface.shader ] );
					} else {
						out.Text( " ) ( ( 0.015625 0 0 ) ( 0 0.015625 0 ) ) \"" );
						Material( out, settings, 0 );
					}
					out.Text( "\"\n" );
				}
				out.Text( "}\n}\n" );
				( *settings.nativeSurfaces )[ drawId ] = true;
			}
		}
		if ( opened ) {
			out.Text( "}\n// end nonblocking source brush\n" );
		}
	}
	return report.error == MAP_OK;
}

// Only discard a planar draw record when every indexed triangle has zero area.
static bool OmitEmptyPlanarSurfaces( const bspView_t &bsp, const bspModel_t &model, const mapSettings_t &settings,
									 mapReport_t &report ) {
	for ( int i = model.firstSurface; i < model.firstSurface + model.surfaceCount; ++i ) {
		if ( ( *settings.nativeSurfaces )[ i ] ) {
			continue;
		}
		bspSurface_t s;
		if ( !Poll( settings, report ) || !bsp.ReadSurface( i, s ) ) {
			return false;
		}
		if ( s.type != MST_PLANAR || s.indexCount < 3 ) {
			continue;
		}
		if ( uint64_t( s.indexCount ) > settings.geometry.limits.maximumReferences - report.references ) {
			report.error		  = MAP_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_WORK_LIMIT;
			return false;
		}
		report.references += s.indexCount;
		bool empty = true;
		for ( int k = 0; empty && k < s.indexCount; k += 3 ) {
			bspVertex_t v[ 3 ];
			for ( int j = 0; j < 3; ++j ) {
				int index;
				if ( !bsp.ReadIndex( s.firstIndex + k + j, index ) ||
					 !bsp.ReadVertex( s.firstVertex + index, v[ j ] ) ) {
					return false;
				}
			}
			for ( int j = 0; j < 3 && empty; ++j ) {
				const int a = ( j + 1 ) % 3;
				const int b = ( j + 2 ) % 3;
				empty =
					( double( v[ 1 ].xyz[ a ] ) - v[ 0 ].xyz[ a ] ) * ( double( v[ 2 ].xyz[ b ] ) - v[ 0 ].xyz[ b ] ) ==
					( double( v[ 1 ].xyz[ b ] ) - v[ 0 ].xyz[ b ] ) * ( double( v[ 2 ].xyz[ a ] ) - v[ 0 ].xyz[ a ] );
			}
		}
		if ( empty ) {
			( *settings.nativeSurfaces )[ i ] = true;
		}
	}
	return true;
}

static bool VehicleSpawnInteger( const entityView_t &entities, int i, const char *key, int &value ) {
	const entityString_t *field		 = entities.LastField( i, key );
	char				  text[ 64 ] = { };
	if ( field && !entities.CopyString( *field, text, sizeof( text ) ) ) {
		return false;
	}
	const long long number = strtoll( text, NULL, 10 );
	if ( number < -2147483648LL || number > 2147483647LL ) {
		return false;
	}
	value = int( number );
	return true;
}

static bool WriteSiegeHealing( mapWriter_t &out, const mapSettings_t &settings, int i );

static bool WriteArenaVehicleKeys( mapWriter_t &out, const entityView_t &entities, int i, bool named ) {
	// codemp G_ParseField reads delay as an integer before SP_NPC_Vehicle
	// scales it to milliseconds. Both team keys write the same member.
	int delay;
	if ( !VehicleSpawnInteger( entities, i, "delay", delay ) || delay < -2147483 || delay > 2147483 ||
		 !WriteTargetValue( out, entities, entities.LastField( i, "alliedTeam", "teamuser" ), "alliedTeam", false ) ) {
		return false;
	}
	if ( !named ) {
		out.Text( "\"spawn_on_start\" \"1\"\n" );
	}
	out.Text( "\"vehicle_delay\" \"" );
	out.Integer( delay * 1000 );
	out.Text( "\"\n" );
	// SP_NPC_Vehicle reads dropTime separately as fractional seconds in MP.
	float drop = 0.0f;
	bool  found;
	if ( !entities.Scalar( i, "dropTime", drop, found ) || drop < -2147483.0f || drop > 2147483.0f ) {
		return false;
	}
	if ( found && drop != 0.0f ) {
		out.Text( "\"vehicle_drop_time\" \"" );
		out.Integer( int( ceil( drop * 1000.0 ) ) );
		out.Text( "\"\n" );
	}
	static const char *const fields[][ 2 ] = { { "NPC_target", "vehicle_death_target" },
											   { "model2", "vehicle_droid" },
											   { "dmg", "vehicle_damage" },
											   { "speed", "vehicle_speed" },
											   { "team", "npc_map_team" },
											   { "teamowner", "teamowner" },
											   { "teamnodmg", "teamnodmg" },
											   { "showhealth", "showhealth" },
											   { "healingsound", "healingsound" } };
	for ( const char *const *field : fields ) {
		if ( !WriteTargetValue( out, entities, entities.LastField( i, field[ 0 ] ), field[ 1 ], false ) ) {
			return false;
		}
	}
	return true;
}

const char *VehicleProfile( const entityView_t &entities, int index, bool arena ) {
	const entityString_t *profile	  = entities.LastField( index, "NPC_type", arena ? NULL : "saberType" );
	const char *const	  supported[] = { "swoop",		 "swoop_cin",	 "swoop_mp",	  "swoop_mp2",	"atst_vehicle",
										  "tauntaun",	 "wildtauntaun", "lambdashuttle", "tie-bomber", "tie-bomber2",
										  "tie-fighter", "x-wing",		 "z-95" };
	for ( const char *candidate : supported ) {
		if ( !profile || entities.Equal( *profile, candidate ) ) {
			return candidate;
		}
	}
	return NULL;
}

// SP_NPC_Vehicle and SP_NPC_Droid_ATST can be dormant spawners. Do not materialize
// a deferred or script-owned spawn as a live driver seat at map load.
static bool WriteCampaignVehicles( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	const bool arena = settings.multiplayerArena;
	if ( ( !settings.academyScene && ( arena || !settings.jk2Campaign ) ) || !settings.entities ) {
		return true;
	}
	const entityView_t &entities = *settings.entities;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
			continue;
		}
		const bool drivable		= !arena && entities.Equal( *type, "misc_atst_drivable" );
		const bool npc			= !arena && entities.Equal( *type, "NPC_Droid_ATST" );
		const bool configurable = settings.academyScene && entities.Equal( *type, "NPC_Vehicle" );
		if ( !drivable && !npc && !configurable ) {
			continue;
		}
		const entityString_t *trigger = configurable ? entities.LastField( i, "targetname" ) : NULL;
		bool				  spawner = arena || trigger;
		const bool			  linked =
			configurable && !arena && settings.vehicleCallbacks && settings.vehicleCallbacks->FindIndex( i ) >= 0;
		const bool scripted =
			entities.Find( i, "spawnscript" ) || ( ( spawner || configurable ) && entities.Find( i, "deathscript" ) );
		if ( ( npc && entities.Find( i, "targetname" ) ) || ( scripted && !linked ) ) {
			++report.deferredVehicles;
			continue;
		}
		const char *definition = NULL;
		if ( drivable ) {
			definition = settings.academyScene ? "academy_atst_drivable" : "misc_atst_drivable";
		} else if ( npc ) {
			definition = settings.academyScene ? "academy_droid_atst" : "npc_droid_atst";
		} else {
			definition = VehicleProfile( entities, i, arena );
			if ( !definition ) {
				++report.deferredVehicles;
				continue;
			}
		}
		float origin[ 3 ];
		float angles[ 3 ] = { };
		float flags		  = 0.0f;
		float health	  = 0.0f;
		bool  found;
		if ( !entities.Vector( i, "origin", origin, found ) || !found ||
			 !entities.Vector( i, "angles", angles, found ) ||
			 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) ||
			 !entities.Scalar( i, "spawnflags", flags, found ) || !entities.Scalar( i, "health", health, found ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		// Native hulls use the foot plane. The SP hull bottom is DEFAULT_MINS_2.
		origin[ 2 ] -= 24.0f;
		// Even unnamed campaign vehicles need NPC_Spawn_Do for SAFE,
		// DROPTOFLOOR and the final allocation's target chain.
		int vehicleFlags = 0;
		if ( configurable && !VehicleSpawnInteger( entities, i, "spawnflags", vehicleFlags ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		const bool immediate =
			configurable && !spawner &&
			( ( vehicleFlags & ( 16 | 4096 ) ) || entities.Find( i, "target" ) || entities.Find( i, "closetarget" ) );
		spawner = spawner || immediate;
		out.Text( "{\n\"classname\" \"" );
		if ( spawner ) {
			// NPC_VehicleSpawnUse calls G_VehicleSpawn directly in SP and
			// optionally after a delay in MP. Use never boards the new mount.
			out.Text( "vehicle_spawner\"\n\"def_vehicle\" \"" );
		}
		if ( configurable ) {
			out.Text( "jk3_vehicle_" );
		}
		out.Text( definition );
		out.Text( "\"\n\"name\" \"q3_vehicle_" );
		out.Integer( i );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n\"q3_spawnflags\" \"" );
		out.Scalar( flags );
		out.Text( "\"\n\"angle\" \"" );
		out.Scalar( angles[ 1 ] );
		out.Text( "\"\n" );
		// NPC_Spawn_Do copies the spawner's final NPC_targetname to both
		// names on the spawned actor. The spawner itself keeps targetname.
		if ( !drivable ) {
			const entityString_t *actorName =
				entities.LastField( i, "NPC_targetname", settings.academyScene && !arena ? "saberColor" : NULL );
			if ( !WriteTargetValue( out, entities, spawner ? trigger : actorName, "source_targetname", false ) ||
				 !WriteTargetValue( out, entities, actorName,
									spawner ? "spawn_actor_alias" : "source_script_targetname", false ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			if ( linked ) {
				// NPC_Spawn_Do copies behavior sets to the allocated actor.
				// These keys must not dispatch on the dormant spawner.
				if ( entities.Find( i, "spawnscript" ) ) {
					out.Text( "\"vehicle_spawn_function\" \"jk3::icarus_vehicle_spawn_" );
					out.Integer( i );
					out.Text( "\"\n" );
				}
				if ( entities.Find( i, "deathscript" ) ) {
					out.Text( "\"vehicle_death_function\" \"jk3::icarus_vehicle_death_" );
					out.Integer( i );
					out.Text( "\"\n" );
				}
				for ( int slot = 1; slot <= 16; ++slot ) {
					char key[ 24 ];
					idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
					if ( !WriteTargetString( out, entities, i, key + 7, key, false ) ) {
						report.error = MAP_BAD_INPUT;
						return false;
					}
				}
			}
			if ( immediate ) {
				out.Text( "\"spawn_on_start\" \"1\"\n" );
			}
			if ( configurable && !arena &&
				 ( !WriteTargetValue( out, entities, entities.LastField( i, "noVisTime", "endFrame" ),
									  "vehicle_no_vis_time", false ) ||
				   !WriteTargetValue( out, entities, entities.LastField( i, "NPC_target" ), "vehicle_death_target",
									  false ) ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			if ( spawner ) {
				int uses;
				if ( !VehicleSpawnInteger( entities, i, "count", uses ) ||
					 !WriteTargetValue( out, entities, entities.LastField( i, "target" ), "vehicle_spawn_target",
										false ) ||
					 !WriteTargetValue( out, entities, entities.LastField( i, "closetarget" ), "vehicle_close_target",
										false ) ||
					 ( arena && ( !WriteArenaVehicleKeys( out, entities, i, trigger != NULL ) ||
								  !WriteSiegeHealing( out, settings, i ) ) ) ) {
					report.error = MAP_BAD_INPUT;
					return false;
				}
				// G_VehicleSpawn defaults zero to one. NPC_Spawn_Do never
				// decrements -1, used by the repeatable speeder spawners.
				out.Text( "\"count\" \"" );
				out.Integer( uses ? uses : 1 );
				out.Text( "\"\n" );
			}
		}
		if ( health > 0.0f ) {
			out.Text( configurable ? "\"veh_armor\" \"" : "\"health\" \"" );
			out.Scalar( health );
			out.Text( "\"\n" );
		}
		out.VectorKey( "origin", origin );
		out.Text( "}\n" );
		++report.vehicleCount;
	}
	return report.error == MAP_OK;
}

const char *PlayerStartClass( const entityView_t &entities, int index, bool academy, bool multiplayer ) {
	const entityString_t *classname = entities.Find( index, "classname" );
	if ( !classname ) {
		return NULL;
	}
	static const char *const ordinary[] = { "info_player_start", "info_player_deathmatch" };
	for ( const char *name : ordinary ) {
		if ( entities.Equal( *classname, name ) ) {
			return name;
		}
	}
	if ( !multiplayer ) {
		return NULL;
	}
	static const char *const team[] = { "team_CTF_redplayer", "team_CTF_blueplayer", "team_CTF_redspawn",
										"team_CTF_bluespawn" };
	for ( const char *name : team ) {
		if ( entities.Equal( *classname, name ) ) {
			return name;
		}
	}
	// OpenJK adds Team FFA's red and blue starts to Academy's spawn table.
	static const char *const academyStarts[] = {
		"info_player_duel",		  "info_player_duel1",		"info_player_duel2",	 "info_player_start_red",
		"info_player_start_blue", "info_player_siegeteam1", "info_player_siegeteam2" };
	static const char *const outcastStarts[] = { "info_player_imperial", "info_player_rebel" };
	if ( academy ) {
		for ( const char *name : academyStarts ) {
			if ( entities.Equal( *classname, name ) ) {
				return name;
			}
		}
	} else {
		for ( const char *name : outcastStarts ) {
			if ( entities.Equal( *classname, name ) ) {
				return name;
			}
		}
	}
	return NULL;
}

const char *WorldTargetClass( const entityView_t &entities, int index, bool academy, bool multiplayer ) {
	const entityString_t *type = entities.Find( index, "classname" );
	if ( !type ) {
		return NULL;
	}
	if ( multiplayer && entities.Equal( *type, "target_remove_powerups" ) ) {
		return "target_remove_powerups";
	}
	if ( multiplayer && academy && entities.Equal( *type, "target_level_change" ) ) {
		return "target_level_change";
	}
	// The MP escape target frees itself outside GT_SINGLE_PLAYER, even in a
	// one-client arena. Neither campaign dispatches codemp's escape rules.
	if ( !multiplayer ) {
		static const char *const campaign[] = { "trigger_entdist", "trigger_visible", "target_change_parm",
												"target_gravity_change", "target_friction_change" };
		for ( const char *name : campaign ) {
			if ( entities.Equal( *type, name ) ) {
				return name;
			}
		}
	}
	static const char *const classes[] = { "target_delay",	 "target_relay",  "target_give",	  "target_kill",
										   "target_score",	 "target_print",  "func_timer",		  "trigger_always",
										   "target_counter", "target_random", "target_teleporter" };
	for ( const char *name : classes ) {
		if ( entities.Equal( *type, name ) ) {
			// Outcast MP's spawn table has neither counters nor random targets.
			if ( multiplayer && !academy &&
				 ( entities.Equal( *type, "target_counter" ) || entities.Equal( *type, "target_random" ) ) ) {
				return NULL;
			}
			return name;
		}
	}
	return NULL;
}

bool GiveOnlyItem( const entityView_t &entities, const char *name ) {
	bool give = false;
	for ( int i = 1; name[ 0 ] && i < entities.Count( ); ++i ) {
		const entityString_t *target = entities.Find( i, "target" );
		if ( target && entities.Equal( *target, name ) ) {
			const entityString_t *type = entities.Find( i, "classname" );
			if ( !type || !entities.Equal( *type, "target_give" ) ) {
				return false;
			}
			give = true;
		}
	}
	return give;
}

static bool WriteTargetString( mapWriter_t &out, const entityView_t &entities, int i, const char *source,
							   const char *dest, bool academyPrint = false ) {
	return WriteTargetValue( out, entities, entities.Find( i, source ), dest, academyPrint );
}

static bool WriteTargetValue( mapWriter_t &out, const entityView_t &entities, const entityString_t *value,
							  const char *dest, bool academyPrint ) {
	if ( !value ) {
		return true;
	}
	char text[ 4096 ];
	if ( !entities.CopyString( *value, text, sizeof( text ) ) ) {
		return false;
	}
	for ( const char *at = text; *at; ++at ) {
		if ( *at == '"' || ( unsigned char )*at < 32 ) {
			return false;
		}
	}
	out.Text( "\"" );
	out.Text( dest );
	out.Text( "\" \"" );
	const int slot = academyPrint ? AcademyTargetString( text ) : 0;
	if ( slot ) {
		out.Text( "#str_" );
		out.Integer( slot );
	} else {
		out.Text( text );
	}
	out.Text( "\"\n" );
	return true;
}

#include "Q3StationMap.inl"
#include "Q3CampaignKey.inl"

static bool WriteRackGoods( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	if ( !settings.campaignModelStem || !*settings.campaignModelStem ) {
		return false;
	}
	const bool		  gun	= runner.rackKind == MAP_RACK_GUN;
	const rackGoods_t goods = RackGoods( gun, runner.rackFlags );
	out.VectorKey( "rack_angles", runner.placedAngles );
	out.Text( gun ? "\"gun_rack\" \"1\"\n" : "\"gun_rack\" \"0\"\n" );
	for ( int i = 0; i < goods.count; ++i ) {
		const rackGood_t &slot = goods.slots[ i ];
		out.Text( "\"def_goods" );
		out.Integer( i );
		out.Text( "\" \"" );
		out.Text( settings.assetNamespace );
		out.Text( "_" );
		out.Text( settings.campaignModelStem );
		out.Text( "_rack_" );
		out.Integer( int( slot.item ) );
		out.Text( "\"\n" );
		char key[ 32 ];
		idStr::snPrintf( key, sizeof( key ), "rack_pose%d", i );
		const float pose[ 3 ] = { slot.side, slot.height,
								  RackWeapon( slot.item )			? 1.0f
								  : slot.item == rackItem_t::MEDPAC ? 2.0f
																	: 0.0f };
		out.VectorKey( key, pose );
	}
	return true;
}

static bool WriteBreakableCallbacks( mapWriter_t &out, const entityView_t *source, const mapScriptRunner_t &runner ) {
	const char *keys[]		= { "function", "pain_function", "death_function" };
	const char *callbacks[] = { runner.actorUseFunction, runner.actorPainFunction, runner.actorDeathFunction };
	for ( int i = 0; i < 3; ++i ) {
		if ( callbacks[ i ][ 0 ] ) {
			out.Text( "\"" );
			out.Text( keys[ i ] );
			out.Text( "\" \"" );
			out.Text( callbacks[ i ] );
			out.Text( "\"\n" );
		}
	}
	if ( source ) {
		if ( !WriteTargetString( out, *source, runner.sourceEntity, "startRGBA", "startRGBA" ) ||
			 !WriteTargetString( out, *source, runner.sourceEntity, "redCrosshair", "redCrosshair" ) ) {
			return false;
		}
		for ( int slot = runner.campaignBrush ? runner.numericParmCount + 1 : 1; slot <= 16; ++slot ) {
			char key[ 24 ];
			idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
			if ( !WriteTargetString( out, *source, runner.sourceEntity, key + 7, key ) ) {
				return false;
			}
		}
	}
	return true;
}

static void WriteDebrisCues( mapWriter_t &out, const mapSettings_t &settings, int entity ) {
	for ( int i = 0; settings.volumeCues && i < settings.volumeCues->Num( ); ++i ) {
		const mapVolumeCue_t &cue = ( *settings.volumeCues )[ i ];
		if ( cue.sourceEntity == entity &&
			 ( !idStr::Icmp( cue.key, "def_chunks" ) || !idStr::Icmp( cue.key, "model_chunk" ) ) ) {
			out.Text( "\"" );
			out.Text( cue.key );
			out.Text( "\" \"" );
			out.Text( cue.shader );
			out.Text( "\"\n" );
		}
	}
}

static bool WriteBreakableModel( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	if ( !idStr::Icmp( runner.sourceModelClass, "misc_replicator_item" ) ) {
		if ( runner.replacementMask < 1 || runner.replacementMask > 6 ) {
			return false;
		}
		out.Text( "{\n\"classname\" \"replicator_item\"\n\"name\" \"q3_replicator_" );
		out.Integer( runner.sourceEntity );
		out.Text( "\"\n\"source_targetname\" \"" );
		out.Text( runner.targetName );
		out.Text( "\"\n" );
		out.VectorKey( "origin", runner.origin );
		for ( int slot = 1; slot <= runner.replacementMask; ++slot ) {
			out.Text( "\"model_choice" );
			out.Integer( slot );
			out.Text( "\" \"" );
			out.Text( runner.replacementStem );
			out.Integer( slot );
			out.Text( ".lwo\"\n" );
		}
		return out.Text( "}\n" );
	}
	if ( !runner.placedModel[ 0 ] ) {
		return false;
	}
	const int			i	   = runner.sourceEntity;
	const bool			mp	   = settings.multiplayerArena;
	const bool			crate  = !idStr::Icmp( runner.sourceModelClass, "misc_exploding_crate" );
	const entityView_t *source = settings.entities && settings.entities->Entity( i ) ? settings.entities : NULL;
	out.Text( mp ? "{\n\"classname\" \"arena_model\"\n" : "{\n\"classname\" \"breakable_model\"\n" );
	out.Text( runner.cargo ? "\"name\" \"q3_cargo_" : "\"name\" \"q3_prop_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n\"source_classname\" \"" );
	out.Text( runner.cargo ? "misc_model_cargo_small" : runner.sourceModelClass );
	out.Text( "\"\n\"model\" \"" );
	out.Text( runner.placedModel );
	out.Text( mp ? "\"\n\"q3_spawnflags\" \"" : "\"\n\"source_spawnflags\" \"" );
	out.Integer( runner.modelFlags | runner.cargoDrops );
	out.Text( "\"\n" );
	if ( !mp && !idStr::Icmp( runner.sourceModelClass, "misc_model_breakable" ) ) {
		WriteNamedRoffs( out, runner );
		WriteDebrisCues( out, settings, i );
		if ( !WriteBehaviorNames( out, settings, i ) || !WriteBreakableCallbacks( out, source, runner ) ) {
			return false;
		}
		if ( runner.modelFrames > 0 ) {
			out.Text( "\"model_frames\" \"" );
			out.Integer( runner.modelFrames );
			out.Text( "\"\n" );
		}
	}
	if ( runner.cargo ) {
		out.Text( "\"def_medpack\" \"rack_medpac\"\n\"def_shields\" \"shield_small\"\n"
				  "\"def_bacta\" \"bacta\"\n\"def_batteries\" \"cargo_battery\"\n" );
	}
	const bool crystal = !idStr::Icmp( runner.sourceModelClass, "misc_crystal_crate" );
	if ( crate || crystal ) {
		if ( !source || !source->Find( i, "health" ) ) {
			out.Text( crystal ? "\"health\" \"80\"\n" : "\"health\" \"40\"\n" );
		}
		if ( !source || !source->Find( i, "splashDamage" ) ) {
			out.Text( crystal ? "\"splashDamage\" \"40\"\n" : "\"splashDamage\" \"50\"\n" );
		}
		if ( !source || !source->Find( i, "splashRadius" ) ) {
			out.Text( crystal ? "\"splashRadius\" \"80\"\n" : "\"splashRadius\" \"128\"\n" );
		}
	}
	const bool barrel = !idStr::Icmp( runner.sourceModelClass, "object_cargo_barrel1" );
	for ( int j = 0; j < 3; ++j ) {
		if ( mp || !( runner.replacementMask & ( 1 << j ) ) ) {
			continue;
		}
		if ( barrel ) {
			out.Text( "\"model_barrel" );
			out.Integer( j );
			out.Text( "\" \"" );
		} else {
			out.Text( j ? "\"model_use\" \"" : "\"model_broken\" \"" );
		}
		out.Text( runner.replacementStem );
		out.Integer( j );
		out.Text( ".lwo\"\n" );
	}
	if ( runner.breakableSound[ 0 ] ) {
		out.Text( "\"snd_break\" \"" );
		out.Text( runner.breakableSound );
		out.Text( "\"\n" );
	}
	if ( source ) {
		const char *keys[][ 2 ] = { { "targetname", "source_targetname" },
									{ "script_targetname", "source_script_targetname" },
									{ "target", "source_target" },
									{ "target2", "source_target2" },
									{ "target3", "source_target3" },
									{ "NPC_targetname", "NPC_targetname" },
									{ "paintarget", "paintarget" },
									{ "health", "health" },
									{ "material", "material" },
									{ "gravity", "gravity" },
									{ "radius", "radius" },
									{ "splashDamage", "splashDamage" },
									{ "splashRadius", "splashRadius" },
									{ "count", "count" } };
		for ( const char *const( &key )[ 2 ] : keys ) {
			if ( !WriteTargetString( out, *source, i, key[ 0 ], key[ 1 ] ) ) {
				return false;
			}
		}
	}
	out.VectorKey( "origin", runner.origin );
	if ( settings.academyScene || ( !mp && runner.modelFrames > 0 ) ) {
		out.VectorKey( "angles", runner.placedAngles );
	}
	out.VectorKey( "mins", runner.placedBounds[ 0 ] );
	out.VectorKey( "maxs", runner.placedBounds[ 1 ] );
	return out.SkillExclusions( runner.excludedSkills ) && out.Text( "}\n" );
}

static bool WriteMoverKeys( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner,
							bool &manual ) {
	const int i = runner.sourceEntity;
	if ( !settings.entities || !settings.entities->Entity( i ) ) {
		return true;
	}
	const entityView_t &entities	= *settings.entities;
	const bool			legacyArena = settings.multiplayerArena && !settings.academyScene;
	const char *const	keys[][ 2 ] = { { "classname", "source_classname" },
										{ "target2", "source_target2" },
										{ "spawnflags", "source_spawnflags" },
										{ "health", "health" },
										{ "linear", "linear" } };
	for ( const char *const( &key )[ 2 ] : keys ) {
		if ( !WriteTargetString( out, entities, i, key[ 0 ], key[ 1 ] ) ) {
			return false;
		}
	}
	bool  found;
	float angles[ 3 ] = { };
	if ( !entities.Vector( i, "angles", angles, found ) ||
		 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) ) {
		return false;
	}
	if ( found ) {
		out.VectorKey( "source_angles", angles );
	}
	// In Academy MP only the door initializer converts delay from seconds.
	const bool delayMilliseconds = legacyArena || ( settings.multiplayerArena && runner.brushTrain );
	if ( !WriteTargetString( out, entities, i, "delay", delayMilliseconds ? "delay_ms" : "openWait" ) ) {
		return false;
	}
	if ( runner.usableCallback ) {
		out.Text( settings.academyScene ? "\"mover_use_function\" \"jk3::icarus_runner_"
										: "\"mover_use_function\" \"icarus_runner_" );
		out.Integer( i );
		out.Text( "\"\n" );
	}
	if ( runner.doorSupplyKey ) {
		WriteSupplyGate( out, runner );
	}
	if ( !runner.slidingDoor ) {
		if ( runner.brushTrain && !settings.multiplayerArena && FighterTrain( entities, i ) ) {
			out.Text( "\"def_flight\" \"" );
			out.Text( settings.assetNamespace );
			out.Text( "_" );
			out.Text( settings.campaignModelStem );
			out.Text( "_fighter_binding\"\n" );
		}
		const char *const moverKeys[] = { "speed",		 "dmg",		   "height",	   "phase",		  "lip",
										  "wait",		 "team",	   "spinangles",   "model2scale", "opentarget",
										  "closetarget", "paintarget", "splashDamage", "splashRadius" };
		for ( const char *key : moverKeys ) {
			if ( !WriteTargetString( out, entities, i, key, key ) ) {
				return false;
			}
		}
		return WriteTargetString( out, entities, i, "target", "source_target" ) &&
			   WriteTargetString( out, entities, i, "target3", "source_target3" ) &&
			   ( !runner.brushTrain || legacyArena || WriteTargetString( out, entities, i, "linear", "train_linear" ) );
	}
	if ( !WriteTargetString( out, entities, i, "spawnflags", "q3_spawnflags" ) ||
		 !WriteTargetString( out, entities, i, "target2", "door_on_closing" ) ||
		 !WriteTargetString( out, entities, i, "teamallow", "teamallow" ) ||
		 !WriteTargetString( out, entities, i, "vehopen", "vehopen" ) ) {
		return false;
	}
	float flags	 = 0;
	float health = 0;
	if ( !entities.Scalar( i, "spawnflags", flags, found ) || !entities.Scalar( i, "health", health, found ) ||
		 flags < 0 || flags > 65535 || flags != int( flags ) ) {
		return false;
	}
	// Think_SpawnNewDoorTrigger expands the shortest team axis by 120
	// on each side in all four games. Raven never reads Q4's triggersize.
	out.Text( "\"triggersize\" \"120\"\n" );
	// Locked doors need the touch trigger even when targeted. A goodie
	// requirement alone does not disable automatic approach in SP.
	const int bits = legacyArena ? 0 : int( flags );
	manual		   = health != 0 || ( bits & ( 2 | 64 ) ) != 0;
	if ( bits & 2 ) {
		out.Text( "\"force_activate\" \"1\"\n" );
	}
	if ( bits & 64 ) {
		out.Text( "\"player_use_brush\" \"1\"\n\"usable\" \"1\"\n" );
	}
	if ( bits & 128 ) {
		out.Text( "\"inactive\" \"1\"\n" );
	}
	return true;
}

// InitMover packs light and color once. CG_EntityEffects follows the
// mover's trajectory origin, distinct from its brush sound midpoint.
static bool WriteMoverLight( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	const int source = runner.sourceEntity;
	if ( !settings.entities || !settings.entities->Entity( source ) ) {
		return true;
	}
	const entityView_t &entities = *settings.entities;
	if ( !entities.Find( source, "light" ) && !entities.Find( source, "color" ) ) {
		return true;
	}
	const entityString_t *type = entities.Find( source, "classname" );
	// InitBBrush packs the same light in both campaigns and Academy MP.
	// Outcast MP only does this for InitMover.
	const bool breakable =
		settings.multiplayerArena ? settings.academyScene && runner.siegeBrush : runner.campaignBrush;
	if ( !type ||
		 !( breakable || runner.platform || runner.slidingDoor || runner.binaryButton || runner.periodicMover ||
			runner.brushTrain || entities.Equal( *type, "func_static" ) || entities.Equal( *type, "func_wall" ) ||
			( settings.multiplayerArena && entities.Equal( *type, "func_usable" ) ) ) ) {
		return true;
	}
	float light		 = 100.0f;
	float color[ 3 ] = { 1, 1, 1 };
	bool  found;
	if ( !entities.Scalar( source, "light", light, found ) || !entities.Vector( source, "color", color, found ) ) {
		return false;
	}
	if ( light < 4.0f ) {
		return true;
	}
	const float radius		= light >= 1020.0f ? 1020.0f : float( int( light / 4 ) * 4 );
	const float extent[ 3 ] = { radius, radius, radius };
	for ( float &channel : color ) {
		channel = channel >= 1.0f ? 1.0f : channel <= 0.0f ? 0.0f : int( channel * 255 ) / 255.0f;
	}
	out.Text( "{\n\"classname\" \"light\"\n\"name\" \"q3_mover_light_" );
	out.Integer( source );
	out.Text( "\"\n\"bind\" \"" );
	out.Text( breakable			   ? "q3_breakable_"
			  : runner.platform	   ? "q3_plat_"
			  : runner.slidingDoor ? "q3_door_"
			  : runner.scriptedMover || runner.binaryButton || runner.periodicMover || runner.brushTrain
				  ? "q3_mover_"
				  : "q3_usable_" );
	out.Integer( source );
	out.Text( "\"\n\"q3_mover_light\" \"1\"\n\"noPrelight\" \"1\"\n\"noshadows\" \"1\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.VectorKey( "light_radius", extent );
	out.VectorKey( "_color", color );
	return out.Text( "}\n" );
}

static bool WriteTrainCorners( mapWriter_t &out, const entityView_t &entities ) {
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || !entities.Equal( *type, "path_corner" ) || !entities.Find( i, "targetname" ) ) {
			continue;
		}
		out.Text( "{\n\"classname\" \"train_corner\"\n\"name\" \"q3_corner_" );
		out.Integer( i );
		out.Text( "\"\n\"source_classname\" \"path_corner\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n" );
		if ( !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) ||
			 !WriteTargetString( out, entities, i, "target", "source_target" ) ||
			 !WriteTargetString( out, entities, i, "spawnflags", "source_spawnflags" ) ||
			 !WriteTargetString( out, entities, i, "origin", "origin" ) ||
			 !WriteTargetString( out, entities, i, "speed", "speed" ) ||
			 !WriteTargetString( out, entities, i, "radius", "radius" ) ||
			 !WriteTargetString( out, entities, i, "wait", "wait" ) || !out.Text( "}\n" ) ) {
			return false;
		}
	}
	return true;
}

#include "Q3Shooters.inl"
#include "Q3Glass.inl"
#include "Q3PanelMap.inl"
#include "Q3VolumeMap.inl"
#include "Q3TurretMap.inl"
#include "Q3EmplacedMap.inl"

static bool WriteMoverAttachment( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	const int source = runner.sourceEntity;
	if ( !settings.entities || !settings.volumeCues || !settings.entities->Find( source, "model2" ) ) {
		return true;
	}
	const entityView_t	 &entities = *settings.entities;
	const entityString_t *type	   = entities.Find( source, "classname" );
	if ( !type ) {
		return false;
	}
	// Academy arena rotors and breakables already write their full cue
	// list alongside damage media. Other movers only consume model2 here.
	if ( settings.multiplayerArena && settings.academyScene &&
		 ( runner.siegeBrush || ( runner.periodicMover && entities.Equal( *type, "func_rotating" ) ) ) ) {
		return true;
	}
	for ( int i = 0; i < settings.volumeCues->Num( ); ++i ) {
		const mapVolumeCue_t &cue = ( *settings.volumeCues )[ i ];
		if ( cue.sourceEntity == source && runner.brushTrain && !settings.multiplayerArena &&
			 !idStr::Icmp( cue.key, "def_train_model" ) ) {
			out.Text( "\"def_train_model\" \"" );
			out.Text( cue.shader );
			out.Text( "\"\n" );
			return WriteTargetString( out, entities, source, "startframe", "anim_start" ) &&
				   WriteTargetString( out, entities, source, "endframe", "anim_end" );
		}
		if ( cue.sourceEntity != source || idStr::Icmp( cue.key, "model2" ) ) {
			continue;
		}
		out.Text( "\"model2\" \"" );
		out.Text( cue.shader );
		out.Text( "\"\n" );
		if ( runner.slidingDoor ) {
			out.VectorKey( "origin", runner.origin );
		}
		if ( !settings.multiplayerArena && settings.academyScene ) {
			float angles[ 3 ];
			bool  found;
			if ( !entities.Vector( source, "modelAngles", angles, found ) ) {
				return false;
			}
			if ( found ) {
				out.VectorKey( "modelAngles", angles );
			}
		} else if ( settings.academyScene && entities.Equal( *type, "func_static" ) ) {
			return WriteTargetString( out, entities, source, "model2scale", "model2scale" );
		}
		break;
	}
	return true;
}

static void WriteMoverModel( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner,
							 bool placedBrushMover, bool editable, bool hasCollision ) {
	if ( !editable && ( runner.collisionOnlyMover || runner.externalBrushClip ) ) {
		out.Text( "\"\n\"clipmodel\" \"models/" );
		out.Text( settings.assetNamespace );
		out.Text( "/" );
		out.Text( settings.campaignModelStem );
		out.Text( "_clip_b" );
		out.Integer( runner.usableModel );
		out.Text( ".lwo" );
	} else if ( hasCollision && !editable ) {
		out.Text( "\"\n\"clipmodel\" \"q3_usable_clip_" );
		out.Integer( runner.sourceEntity );
	}
	out.Text( "\"\n\"model\" \"" );
	if ( placedBrushMover ) {
		out.Text( runner.placedModel );
	} else if ( editable ) {
		out.Text( runner.platform		 ? "q3_plat_"
				  : runner.slidingDoor	 ? "q3_door_"
				  : runner.scriptedMover ? "q3_mover_"
				  : runner.breakable	 ? "q3_breakable_"
										 : "q3_usable_" );
		out.Integer( runner.sourceEntity );
	} else if ( runner.brushTrain && runner.collisionOnlyMover && !settings.multiplayerArena && settings.entities &&
				FighterTrain( *settings.entities, runner.sourceEntity ) ) {
		out.Text( "models/" );
		out.Text( settings.assetNamespace );
		out.Text( "/" );
		out.Text( settings.campaignModelStem );
		out.Text( "_fighter.lwo" );
	} else if ( !runner.collisionOnlyMover ) {
		out.Text( "models/" );
		out.Text( settings.assetNamespace );
		out.Text( "/" );
		out.Text( settings.campaignModelStem );
		out.Text( "_b" );
		out.Integer( runner.usableModel );
		out.Text( ".lwo" );
	}
}

#include "Q3Asteroid.inl"

static bool WriteNavigationKeys( mapWriter_t &out, const entityView_t &entities, int i ) {
	float angles[ 3 ] = { };
	if ( !SourceAngles( entities, i, angles ) || !WriteTargetString( out, entities, i, "spawnflags", "spawnflags" ) ||
		 !WriteTargetString( out, entities, i, "classname", "source_class" ) ) {
		return false;
	}
	out.VectorKey( "source_angles", angles );
	return true;
}

static bool WriteNavigationTargets( mapWriter_t &out, const entityView_t &entities, int i, const char *nameKey ) {
	return WriteTargetString( out, entities, i, "targetname", nameKey ) &&
		   WriteTargetString( out, entities, i, "target", "source_target" ) &&
		   WriteTargetString( out, entities, i, "target2", "source_target2" ) &&
		   WriteTargetString( out, entities, i, "target3", "source_target3" ) &&
		   WriteTargetString( out, entities, i, "target4", "source_target4" ) &&
		   WriteTargetString( out, entities, i, "targetJump", "source_targetJump" );
}

static bool WriteAcademyNodeTargets( mapWriter_t &out, const mapSettings_t &settings, int i ) {
	// Academy SP NAV::SpawnedPoint inserts goals and combat points in the
	// same graph as waypoints. Their names are never live Use receivers.
	if ( !settings.academyScene || settings.multiplayerArena || !settings.entities || i <= 0 ||
		 i >= settings.entities->Count( ) ) {
		return true;
	}
	return WriteNavigationTargets( out, *settings.entities, i, "waypoint_name" );
}

// These are NPC graph inputs. Multiplayer bot routes come from a separate
// file and do not replace the authored edges or their jump restrictions.
#include "Q3ArenaNPCMap.inl"

static bool WriteNavigationPoints( mapWriter_t &out, const mapSettings_t &settings ) {
	if ( settings.multiplayerArena && !settings.academyScene ) {
		return true;
	}
	const entityView_t &entities = *settings.entities;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || ( !entities.Equal( *type, "waypoint" ) && !entities.Equal( *type, "waypoint_small" ) ) ) {
			continue;
		}
		float origin[ 3 ] = { };
		bool  found;
		int	  flags;
		if ( !entities.Vector( i, "origin", origin, found ) || !ShooterFlags( entities, i, flags ) ) {
			return false;
		}
		out.Text( "{\n\"classname\" \"info_map_marker\"\n\"name\" \"q3_waypoint_" );
		out.Integer( i );
		out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n" );
		out.VectorKey( "origin", origin );
		if ( !WriteNavigationKeys( out, entities, i ) ||
			 !WriteNavigationTargets( out, entities, i, "source_targetname" ) ||
			 ( !settings.multiplayerArena && !out.SkillExclusions( flags >> 8 ) ) || !out.Text( "}\n" ) ) {
			return false;
		}
	}
	return true;
}

static bool WriteTargetMusic( mapWriter_t &out, const mapSettings_t &settings, int i ) {
	const entityView_t &entities = *settings.entities;
	for ( int j = 0; j < settings.scriptRunnerCount; ++j ) {
		const mapScriptRunner_t &runner = settings.scriptRunners[ j ];
		if ( runner.sourceEntity == i && runner.cinematicMusic ) {
			return true;
		}
	}
	for ( int j = 0; settings.volumeCues && j < settings.volumeCues->Num( ); ++j ) {
		const mapVolumeCue_t &cue = ( *settings.volumeCues )[ j ];
		if ( cue.sourceEntity != i ) {
			continue;
		}
		float origin[ 3 ] = { };
		bool  found;
		int	  flags;
		if ( !entities.Vector( i, "origin", origin, found ) || !ShooterFlags( entities, i, flags ) ) {
			return false;
		}
		out.Text( "{\n\"classname\" \"cinematic_music\"\n\"name\" \"q3_music_" );
		out.Integer( i );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n\"source_classname\" \"target_play_music\"\n\"s_shader\" \"" );
		out.Text( cue.shader );
		out.Text( "\"\n" );
		if ( !idStr::Icmp( cue.key, "music_dynamic" ) ) {
			out.Text( "\"music_dynamic\" \"1\"\n" );
			if ( j + 1 < settings.volumeCues->Num( ) ) {
				const mapVolumeCue_t &profile = ( *settings.volumeCues )[ j + 1 ];
				if ( profile.sourceEntity == i && !idStr::Icmp( profile.key, "music_profile" ) ) {
					out.Text( "\"music_profile\" \"" );
					out.Text( profile.shader );
					out.Text( "\"\n" );
				}
			}
		}
		out.VectorKey( "origin", origin );
		if ( !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) ||
			 !WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) ||
			 !WriteTargetString( out, entities, i, "music", "music" ) || !WriteWorldUseCallback( out, settings, i ) ||
			 ( !settings.multiplayerArena && !out.SkillExclusions( flags >> 8 ) ) ) {
			return false;
		}
		out.Text( "}\n" );
		break;
	}
	return true;
}

static bool WriteSpeaker( mapWriter_t &out, const mapSettings_t &settings, int i ) {
	const entityView_t &entities = *settings.entities;
	for ( int j = 0; j < settings.scriptRunnerCount; ++j ) {
		const mapScriptRunner_t &runner = settings.scriptRunners[ j ];
		if ( runner.sourceEntity == i && runner.cockpitSound[ 0 ] ) {
			return true;
		}
	}
	float origin[ 3 ] = { };
	bool  found;
	int	  flags;
	if ( !entities.Vector( i, "origin", origin, found ) || !ShooterFlags( entities, i, flags ) ) {
		return false;
	}
	float count = 0;
	if ( !settings.multiplayerArena && !entities.Scalar( i, "sounds", count, found ) ) {
		return false;
	}
	const bool numbered = count > 0;
	int		   samples	= 0;
	for ( int j = 0; settings.volumeCues && j < settings.volumeCues->Num( ); ++j ) {
		const mapVolumeCue_t &cue = ( *settings.volumeCues )[ j ];
		const bool			  voice = settings.multiplayerArena && !idStr::Icmp( cue.key, "speaker_voice" );
		if ( cue.sourceEntity != i || ( !voice && idStr::Icmp( cue.key, "snd_noise" ) ) ) {
			continue;
		}
		if ( !samples ) {
			out.Text( "{\n\"classname\" \"target_speaker\"\n\"name\" \"q3_noise_" );
			out.Integer( i );
			out.Text( "\"\n\"q3_source_entity\" \"" );
			out.Integer( i );
			out.Text( "\"\n\"source_classname\" \"target_speaker\"\n" );
			out.VectorKey( "origin", origin );
			if ( voice ) {
				// Client-relative sounds force the activator flag at spawn.
				out.Text( "\"spawnflags\" \"" );
				out.Integer( flags | 8 );
				out.Text( "\"\n" );
			} else if ( !WriteTargetString( out, entities, i, "spawnflags", "spawnflags" ) ) {
				return false;
			}
			if ( !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) ||
				 !WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) ||
				 !WriteTargetString( out, entities, i, "wait", "wait" ) ||
				 !WriteTargetString( out, entities, i, "random", "random" ) ||
				 !WriteWorldUseCallback( out, settings, i ) ||
				 ( !settings.multiplayerArena && !out.SkillExclusions( flags >> 8 ) ) ) {
				return false;
			}
		}
		++samples;
		out.Text( voice ? "\"speaker_voice" : "\"snd_noise" );
		if ( numbered ) {
			out.Integer( samples );
		}
		out.Text( "\" \"" );
		out.Text( cue.shader );
		out.Text( "\"\n" );
	}
	if ( samples ) {
		if ( numbered && !WriteTargetString( out, entities, i, "sounds", "sounds" ) ) {
			return false;
		}
		out.Text( "}\n" );
	}
	return true;
}

// Only retain fixed point destinations. Movers and damageable targets must
// continue to supply their live bounds, including after destruction.
static bool WritePointAim( mapWriter_t &out, const entityView_t &entities, int i, const char *type, const char *key,
						   uint64_t &work ) {
	const entityString_t *target = entities.Find( i, "target" );
	if ( !target ) {
		return true;
	}
	char name[ 256 ];
	if ( !entities.CopyString( *target, name, sizeof( name ) ) ) {
		return false;
	}
	for ( int j = 1; j < entities.Count( ); ++j ) {
		const uint64_t cost = uint64_t( entities.Entity( j )->pairCount ) + 1;
		if ( cost > work ) {
			return false;
		}
		work -= cost;
		const entityString_t *alias = entities.Find( j, "targetname" );
		if ( !alias || !entities.Equal( *alias, name ) ) {
			continue;
		}
		const entityString_t *kind = entities.Find( j, "classname" );
		if ( kind && entities.Equal( *kind, type ) ) {
			return WriteTargetString( out, entities, j, "origin", key );
		}
		break;
	}
	return true;
}

static bool WriteLaser( mapWriter_t &out, const mapSettings_t &settings, int i, uint64_t &work ) {
	const entityView_t &entities	= *settings.entities;
	float				origin[ 3 ] = { };
	float				angles[ 3 ] = { };
	bool				found;
	int					flags;
	if ( !entities.Vector( i, "origin", origin, found ) || !SourceAngles( entities, i, angles ) ||
		 !ShooterFlags( entities, i, flags ) ) {
		return false;
	}
	out.Text( "{\n\"classname\" \"target_laser\"\n\"name\" \"q3_laser_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n\"source_classname\" \"target_laser\"\n" );
	out.VectorKey( "origin", origin );
	out.VectorKey( "source_angles", angles );
	return WriteTargetString( out, entities, i, "target", "source_target" ) &&
		   WriteTargetString( out, entities, i, "targetname", "source_targetname" ) &&
		   WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) &&
		   WriteTargetString( out, entities, i, "spawnflags", "spawnflags" ) &&
		   WriteTargetString( out, entities, i, "dmg", "dmg" ) &&
		   ( settings.multiplayerArena ||
			 ( WritePointAim( out, entities, i, "misc_camera", "laser_aim", work ) &&
			   WriteWorldUseCallback( out, settings, i ) && out.SkillExclusions( flags >> 8 ) ) ) &&
		   out.Text( "}\n" );
}

static bool WriteCampaignEmitter( mapWriter_t &out, const mapSettings_t &settings, int i, const char *type ) {
	const entityView_t &entities	= *settings.entities;
	float				origin[ 3 ] = { };
	int					flags;
	bool				found;
	if ( !entities.Vector( i, "origin", origin, found ) || !ShooterFlags( entities, i, flags ) ) {
		return false;
	}
	out.Text( "{\n\"classname\" \"" );
	out.Text( type );
	out.Text( "\"\n\"name\" \"q3_" );
	out.Text( type );
	out.Text( "_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n" );
	out.VectorKey( "origin", origin );
	return WriteTargetString( out, entities, i, "classname", "source_classname" ) &&
		   WriteTargetString( out, entities, i, "target", "source_target" ) &&
		   WriteTargetString( out, entities, i, "targetname", "source_targetname" ) &&
		   WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) &&
		   WriteTargetString( out, entities, i, "spawnflags", "spawnflags" ) &&
		   WriteTargetString( out, entities, i, "damage", "damage" ) && out.SkillExclusions( flags >> 8 );
}

static bool WriteTargetBeam( mapWriter_t &out, const mapSettings_t &settings, int i, uint64_t &work ) {
	for ( int j = 0; j < settings.scriptRunnerCount; ++j ) {
		const mapScriptRunner_t &runner = settings.scriptRunners[ j ];
		if ( runner.sourceEntity == i && runner.fixedBeam ) {
			// Keep the prepared material and moving train alias on legacy exports.
			return true;
		}
	}
	const entityView_t &entities = *settings.entities;
	// SP_fx_target_beam reads damage again with default zero, overriding
	// the generic dmg field. duration aliases speed in the spawn table.
	return WriteCampaignEmitter( out, settings, i, "target_beam" ) &&
		   WritePointAim( out, entities, i, "info_null", "beam_endpoint", work ) &&
		   WritePointAim( out, entities, i, "info_notnull", "beam_endpoint", work ) &&
		   WriteTargetString( out, entities, i, "wait", "wait" ) &&
		   WriteTargetString( out, entities, i, "random", "random" ) &&
		   WriteTargetString( out, entities, i, entities.Find( i, "duration" ) ? "duration" : "speed", "speed" ) &&
		   WriteTargetString( out, entities, i, "fxFile", "source_fx" ) &&
		   WriteTargetString( out, entities, i, "fxFile2", "source_impact" ) && out.Text( "}\n" );
}

static bool WriteExplosionTrail( mapWriter_t &out, const mapSettings_t &settings, int i, uint64_t &work ) {
	const entityView_t &entities = *settings.entities;
	if ( !entities.Find( i, "targetname" ) ) {
		return true;
	}
	for ( int j = 0; j < settings.scriptRunnerCount; ++j ) {
		const mapScriptRunner_t &runner = settings.scriptRunners[ j ];
		if ( runner.sourceEntity == i && runner.walkwayTrail ) {
			return true;
		}
	}
	float angles[ 3 ] = { };
	if ( !WriteCampaignEmitter( out, settings, i, "explosion_trail" ) || !SourceAngles( entities, i, angles ) ) {
		return false;
	}
	out.VectorKey( "source_angles", angles );
	static const char *const keys[] = { "speed", "radius", "splashDamage", "splashRadius" };
	for ( const char *key : keys ) {
		if ( !WriteTargetString( out, entities, i, key, key ) ) {
			return false;
		}
	}
	return WritePointAim( out, entities, i, "info_null", "trail_aim", work ) &&
		   WriteTargetString( out, entities, i, "model", "source_model" ) &&
		   WriteTargetString( out, entities, i, "soundSet", "source_soundset" ) &&
		   WriteTargetString( out, entities, i, "fxFile", "source_fx" ) &&
		   WriteTargetString( out, entities, i, "fxFile2", "source_impact" ) && out.Text( "}\n" );
}

static bool WriteScreenShake( mapWriter_t &out, const entityView_t &entities, int i ) {
	float origin[ 3 ] = { };
	bool  found;
	if ( !entities.Vector( i, "origin", origin, found ) ) {
		return false;
	}
	out.Text( "{\n\"classname\" \"arena_screenshake\"\n\"name\" \"q3_shake_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n\"source_classname\" \"target_screenshake\"\n" );
	out.VectorKey( "origin", origin );
	if ( !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) ||
		 !WriteTargetString( out, entities, i, "intensity", "intensity" ) ||
		 !WriteTargetString( out, entities, i, "duration", "duration" ) ||
		 !WriteTargetString( out, entities, i, "globalshake", "globalshake" ) ) {
		return false;
	}
	out.Text( "}\n" );
	return true;
}

// FindIntermissionPoint uses the first generic camera. Preserve its unadjusted
// pose and leave G_PickTarget's random choice to each spectator spawn.
static bool WriteSpectatorStart( mapWriter_t &out, const entityView_t &entities ) {
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.LastField( i, "classname" );
		if ( !type || !entities.Equal( *type, "info_player_intermission" ) ) {
			continue;
		}
		float origin[ 3 ] = { };
		float angles[ 3 ] = { };
		bool  found;
		if ( !entities.Vector( i, "origin", origin, found ) || !SourceAngles( entities, i, angles ) ) {
			return false;
		}
		out.VectorKey( "spectator_origin", origin );
		out.VectorKey( "spectator_angles", angles );
		int					  count	 = 0;
		const entityString_t *target = entities.LastField( i, "target" );
		if ( target && target->length ) {
			for ( int j = 1; j < entities.Count( ); ++j ) {
				const entityString_t *name = entities.LastField( j, "targetname" );
				if ( !name || name->length != target->length ||
					 idStr::Icmpn( entities.StringData( *name ), entities.StringData( *target ), name->length ) ) {
					continue;
				}
				float point[ 3 ] = { };
				if ( !entities.Vector( j, "origin", point, found ) ) {
					return false;
				}
				char key[ 48 ];
				++count;
				idStr::snPrintf( key, sizeof( key ), "spectator_target_origin_%d", count );
				out.VectorKey( key, point );
			}
		}
		out.Text( "\"spectator_target_count\" \"" );
		out.Integer( count );
		out.Text( "\"\n" );
		break;
	}
	return true;
}

// SP_target_interest consumes the point during spawn. Keep its map order
// without spawning a solid or a persistent gameplay entity for it.
static bool WriteInterestPoints( mapWriter_t &out, const entityView_t &entities ) {
	int count = 0;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *name = entities.Find( i, "classname" );
		if ( !name || !entities.Equal( *name, "target_interest" ) ) {
			continue;
		}
		float origin[ 3 ] = { };
		float excluded	  = 0;
		bool  found;
		int	  flags;
		if ( !entities.Vector( i, "origin", origin, found ) || !ShooterFlags( entities, i, flags ) ||
			 !entities.Scalar( i, "notsingle", excluded, found ) ) {
			return false;
		}
		if ( excluded != 0 ) {
			continue;
		}
		char key[ 48 ];
		idStr::snPrintf( key, sizeof( key ), "interest_%d", count );
		out.VectorKey( key, origin );
		idStr::snPrintf( key, sizeof( key ), "interest_%d_target", count );
		if ( !WriteTargetString( out, entities, i, "target", key ) ) {
			return false;
		}
		if ( flags & 0x700 ) {
			out.Text( "\"interest_" );
			out.Integer( count );
			out.Text( "_exclude\" \"" );
			out.Integer( ( flags >> 8 ) & 7 );
			out.Text( "\"\n" );
		}
		++count;
	}
	if ( count ) {
		out.Text( "\"interest_count\" \"" );
		out.Integer( count );
		out.Text( "\"\n" );
	}
	return true;
}

static bool WriteWorldLightStyles( mapWriter_t &out, const entityView_t &entities ) {
	// Slot zero is fixed and slots 32..63 are populated by named switches.
	for ( int style = 1; style < 32; ++style ) {
		for ( int channel = 0; channel < 3; ++channel ) {
			char key[ 16 ];
			idStr::snPrintf( key, sizeof( key ), "ls_%d%c", style, "rgb"[ channel ] );
			if ( !WriteTargetString( out, entities, 0, key, key ) ) {
				return false;
			}
		}
	}
	return true;
}

static bool WriteLightDrivers( mapWriter_t &out, const retainedLightSet_t &lights, bool replicated ) {
	bool animated[ 32 ] = { };
	for ( int i = 0; i < lights.Count( ); ++i ) {
		const retainedLight_t &light = *lights.Light( i );
		const int			   style = light.style;
		if ( style <= 0 || style >= 32 || animated[ style ] || light.subtractive ) {
			continue;
		}
		animated[ style ] = true;
		out.Text( "{\n\"classname\" \"light_switch\"\n\"name\" \"q3_style_" );
		out.Integer( style );
		out.Text( "\"\n\"q3_light_driver\" \"1\"\n\"style\" \"" );
		out.Integer( style );
		out.Text( "\"\n" );
		out.VectorKey( "origin", light.origin );
		if ( replicated ) {
			out.Text( "\"networkSync\" \"1\"\n" );
		}
		if ( !out.Text( "}\n" ) ) {
			return false;
		}
	}
	return true;
}

static bool WriteLightSwitch( mapWriter_t &out, const mapSettings_t &settings, int i, bool misc ) {
	const entityView_t &entities = *settings.entities;
	if ( misc ? settings.multiplayerArena
			  : ( settings.multiplayerArena && !settings.academyScene ) || !entities.Find( i, "targetname" ) ) {
		return true;
	}
	float origin[ 3 ] = { };
	bool  found;
	int	  flags;
	if ( !entities.Vector( i, "origin", origin, found ) || !ShooterFlags( entities, i, flags ) ) {
		return false;
	}
	out.Text( "{\n\"classname\" \"light_switch\"\n\"name\" \"q3_light_switch_" );
	out.Integer( i );
	out.Text( "\"\n" );
	if ( settings.multiplayerArena ) {
		out.Text( "\"networkSync\" \"1\"\n" );
	}
	out.Text( "\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n" );
	out.VectorKey( "origin", origin );
	if ( !WriteTargetString( out, entities, i, "classname", "source_classname" ) ||
		 !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) ||
		 !WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) ||
		 !WriteTargetString( out, entities, i, "spawnflags", "spawnflags" ) ) {
		return false;
	}
	if ( misc ) {
		// SP_misc_dlight uses the generic spawn fields. Only Academy
		// registers bounceCount. It never parses the regular light keys.
		if ( !WriteTargetString( out, entities, i, "ownername", "source_ownername" ) ||
			 ( settings.academyScene && !WriteTargetString( out, entities, i, "bounceCount", "bounceCount" ) ) ) {
			return false;
		}
		static const char *const keys[] = { "count", "speed", "wait", "radius" };
		for ( const char *key : keys ) {
			if ( !WriteTargetString( out, entities, i, key, key ) ) {
				return false;
			}
		}
	} else if ( !WriteTargetString( out, entities, i, "style", "style" ) ||
				!WriteTargetString( out, entities, i, "switch_style", "switch_style" ) ||
				!WriteTargetString( out, entities, i, "style_off", "style_off" ) ) {
		return false;
	}
	return WriteWorldUseCallback( out, settings, i ) &&
		   ( settings.multiplayerArena || out.SkillExclusions( flags >> 8 ) ) && out.Text( "}\n" );
}

// Q3_SetOriginOffset reads s.origin even if an external AFFECT is the
// mover's only script. Its use callback and current position are unrelated.
static bool WriteScriptMoverPivot( mapWriter_t &out, const mapSettings_t &settings, int sourceEntity,
								   const float *origin ) {
	out.VectorKey( "source_origin", origin );
	return !settings.entities ||
		   WriteTargetString( out, *settings.entities, sourceEntity, "speed", "source_mover_speed" );
}

#include "Q3MachineryMap.inl"
#include "Q3FlybyMap.inl"
#include "Q3PortalMap.inl"
#include "Q3RunnerMap.inl"

static bool WriteGhoulModel( mapWriter_t &out, const mapSettings_t &settings, int i ) {
	const entityView_t &entities	= *settings.entities;
	float				origin[ 3 ] = { };
	float				angles[ 3 ] = { };
	float				mins[ 3 ]	= { };
	float				scale[ 3 ];
	bool				found;
	int					flags;
	if ( !settings.assetNamespace || !*settings.assetNamespace || !settings.campaignModelStem ||
		 !*settings.campaignModelStem || !entities.Find( i, "model" ) ||
		 !entities.Vector( i, "origin", origin, found ) || !SourceAngles( entities, i, angles ) ||
		 !GhoulScale( entities, i, scale ) || !entities.Vector( i, "mins", mins, found ) ||
		 !ShooterFlags( entities, i, flags ) ) {
		return false;
	}
	// Both campaigns display the initialized model. The alternating Kyle
	// poses, body hull and health belong to Raven's disabled test branch.
	out.Text( "{\n\"classname\" \"cinematic_hand_prop\"\n\"name\" \"q3_placed_model_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n\"source_class\" \"misc_model_ghoul\"\n" );
	char index[ 16 ];
	idStr::snPrintf( index, sizeof( index ), "%d", i );
	TurretKey( out, settings, "model", "", "_ghoul_", index );
	out.VectorKey( "source_angles", angles );
	out.VectorKey( "source_modelscale", scale );
	out.VectorKey( "source_origin", origin );
	// OpenJK anchors the scaled display at the original bottom of its box.
	origin[ 2 ] += mins[ 2 ] - mins[ 2 ] * scale[ 2 ];
	if ( !bspView_t::FloatIsFinite( origin[ 2 ] ) ) {
		return false;
	}
	out.VectorKey( "origin", origin );
	if ( angles[ 0 ] || angles[ 2 ] || angles[ 1 ] == -1 || angles[ 1 ] == -2 ) {
		// Native map rotation stores the three rows of idAngles::ToMat3.
		constexpr float radians			   = 3.14159265358979323846f / 180.0f;
		const float		sp				   = sinf( angles[ 0 ] * radians );
		const float		cp				   = cosf( angles[ 0 ] * radians );
		const float		sy				   = sinf( angles[ 1 ] * radians );
		const float		cy				   = cosf( angles[ 1 ] * radians );
		const float		sr				   = sinf( angles[ 2 ] * radians );
		const float		cr				   = cosf( angles[ 2 ] * radians );
		const float		rotation[ 3 ][ 3 ] = { { cp * cy, cp * sy, -sp },
											   { sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, sr * cp },
											   { cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp } };
		out.MatrixKey( "rotation", rotation );
	} else {
		out.Text( "\"angle\" \"" );
		out.Scalar( angles[ 1 ] );
		out.Text( "\"\n" );
	}
	return WriteTargetString( out, entities, i, "model", "source_model" ) &&
		   WriteTargetString( out, entities, i, "targetname", "source_targetname" ) &&
		   WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) &&
		   out.SkillExclusions( ( flags >> 8 ) & 7 ) && out.Text( "}\n" );
}

static bool WriteWorldTargets( const bspView_t &bsp, mapWriter_t &out, const mapSettings_t &settings,
							   mapReport_t &report ) {
	if ( !settings.entities ||
		 !( settings.multiplayerArena || settings.jk2Campaign || settings.academyScene || settings.jk2TavionDuel ) ) {
		return true;
	}
	const entityView_t &entities = *settings.entities;
	idList<int>			markerUsers;
	uint64_t			aimWork = settings.geometry.limits.maximumReferences;
	if ( settings.retainedLights &&
		 !WriteLightDrivers( out, *settings.retainedLights, settings.multiplayerArena && settings.academyScene ) ) {
		return false;
	}
	if ( !WriteNavigationPoints( out, settings ) || !WriteTrainCorners( out, entities ) ||
		 !WriteShooters( out, settings, markerUsers ) || !WriteVolumes( bsp, out, settings, report, markerUsers ) ||
		 !WritePanelTurrets( out, settings ) || !WriteMapTurrets( out, settings ) ||
		 !WriteEmplacedGuns( out, settings ) ) {
		return false;
	}
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *target = entities.Find( i, "classname" );
		if ( settings.multiplayerArena && settings.academyScene && target &&
			 entities.Equal( *target, "trigger_asteroid_field" ) ) {
			if ( !WriteAsteroidField( bsp, out, entities, i ) ) {
				return false;
			}
			continue;
		}
		if ( target &&
			 ( entities.Equal( *target, "misc_portal_camera" ) || entities.Equal( *target, "misc_portal_surface" ) ) ) {
			if ( !WritePortal( out, settings, i, entities.Equal( *target, "misc_portal_camera" ) ) ) {
				return false;
			}
			continue;
		}
		if ( target && entities.Equal( *target, "fx_runner" ) ) {
			if ( !WriteEffectRunner( out, settings, i, aimWork ) ) {
				return false;
			}
			continue;
		}
		if ( target && !settings.multiplayerArena ) {
			if ( entities.Equal( *target, "misc_model_ghoul" ) ) {
				if ( !WriteGhoulModel( out, settings, i ) ) {
					return false;
				}
				continue;
			}
			const flybyKind_t flyby = FlybyKind( entities, i, settings.academyScene );
			if ( flyby != FLYBY_NONE ) {
				if ( !WriteFlyby( out, settings, i, flyby ) ) {
					return false;
				}
				continue;
			}
			const char *machine = CampaignMachine( entities, *target, settings.academyScene );
			if ( machine ) {
				if ( !WriteCampaignMachine( out, settings, i, machine, aimWork ) ) {
					return false;
				}
				continue;
			}
		}
		if ( target && ( entities.Equal( *target, "light" ) || entities.Equal( *target, "misc_dlight" ) ) ) {
			if ( !WriteLightSwitch( out, settings, i, entities.Equal( *target, "misc_dlight" ) ) ) {
				return false;
			}
			continue;
		}
		if ( target && ( !settings.multiplayerArena || settings.academyScene ) &&
			 entities.Equal( *target, "target_play_music" ) ) {
			if ( !WriteTargetMusic( out, settings, i ) ) {
				return false;
			}
			continue;
		}
		if ( target && !settings.multiplayerArena && entities.Equal( *target, "fx_target_beam" ) ) {
			if ( !WriteTargetBeam( out, settings, i, aimWork ) ) {
				return false;
			}
			continue;
		}
		if ( target && !settings.multiplayerArena && entities.Equal( *target, "fx_explosion_trail" ) ) {
			if ( !WriteExplosionTrail( out, settings, i, aimWork ) ) {
				return false;
			}
			continue;
		}
		if ( target && entities.Equal( *target, "target_laser" ) ) {
			if ( !WriteLaser( out, settings, i, aimWork ) ) {
				return false;
			}
			continue;
		}
		if ( target && entities.Equal( *target, "target_speaker" ) ) {
			if ( !WriteSpeaker( out, settings, i ) ) {
				return false;
			}
			continue;
		}
		if ( settings.multiplayerArena && settings.academyScene ) {
			if ( target && entities.Equal( *target, "target_screenshake" ) ) {
				if ( !WriteScreenShake( out, entities, i ) ) {
					return false;
				}
				continue;
			}
		}
		const char *type = WorldTargetClass( entities, i, settings.academyScene, settings.multiplayerArena );
		if ( !type ) {
			continue;
		}
		const mapScriptRunner_t *receiver = NULL;
		for ( int j = 0; j < settings.scriptRunnerCount; ++j ) {
			const mapScriptRunner_t &runner = settings.scriptRunners[ j ];
			if ( runner.sourceEntity == i && ( runner.worldTarget || runner.siegeTarget ) ) {
				receiver = &runner;
				break;
			}
		}
		if ( receiver && receiver->siegeTarget ) {
			continue;
		}
		float origin[ 3 ] = { };
		bool  found;
		if ( !entities.Vector( i, "origin", origin, found ) ) {
			return false;
		}
		const bool distance	  = !idStr::Icmp( type, "trigger_entdist" );
		const bool visible	  = !idStr::Icmp( type, "trigger_visible" );
		const bool parameters = !idStr::Icmp( type, "target_change_parm" );
		out.Text( distance || visible ? "{\n\"classname\" \"campaign_trigger\"\n\"name\" \"q3_relay_"
									  : "{\n\"classname\" \"world_target\"\n\"name\" \"q3_relay_" );
		out.Integer( i );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n\"source_classname\" \"" );
		out.Text( type );
		out.Text( "\"\n" );
		out.VectorKey( "origin", origin );

		if ( !idStr::Icmp( type, "target_level_change" ) ) {
			// codemp requires a map name at spawn. Menu exits belong to SP.
			const entityString_t *value = entities.Find( i, "mapname" );
			char				  map[ 96 ];
			if ( !value || !entities.CopyString( *value, map, sizeof( map ) ) || map[ 0 ] == '+' ||
				 !idGameDirPolicy::IsPortableSegment( map ) ||
				 !WriteTargetValue( out, entities, value, "mapname", false ) ) {
				return false;
			}
		}

		struct targetKey_t {
			const char *source;
			const char *dest;
		};

		static const targetKey_t keys[] = { { "target", "source_target" },
											{ "target2", "counter_target2" },
											{ "targetname", "source_targetname" },
											{ "script_targetname", "source_script_targetname" },
											{ "message", "message" } };
		for ( const targetKey_t &key : keys ) {
			const bool academyPrint = settings.academyScene && settings.multiplayerArena &&
									  !idStr::Icmp( type, "target_print" ) && !idStr::Icmp( key.source, "message" );
			if ( !WriteTargetString( out, entities, i, key.source,
									 distance && !idStr::Icmp( key.source, "target2" ) ? "source_target2" : key.dest,
									 academyPrint ) ) {
				return false;
			}
		}
		if ( !idStr::Icmp( type, "target_gravity_change" ) || !idStr::Icmp( type, "target_friction_change" ) ||
			 !idStr::Icmp( type, "target_teleporter" ) ) {
			WriteVolumeCues( out, settings, i );
			if ( !WriteEnvironmentTarget( out, entities, i, type ) ) {
				return false;
			}
		}
		if ( distance && ( !WriteTargetString( out, entities, i, "ownername", "ownername" ) ||
						   !WriteTargetString( out, entities, i, "NPC_target", "NPC_target" ) ||
						   !WriteTargetString( out, entities, i, "distance", "distance" ) ) ) {
			return false;
		}
		if ( visible ) {
			// Raven's field parser assigns aliases to the same member in source order.
			const char *fov	   = "random";
			const char *radius = "radius";
			for ( int j = 0; j < entities.Entity( i )->pairCount; ++j ) {
				const entityString_t &key = entities.Pair( i, j )->key;
				if ( entities.Equal( key, "FOV" ) ) {
					fov = "FOV";
				} else if ( entities.Equal( key, "random" ) ) {
					fov = "random";
				} else if ( entities.Equal( key, "radius" ) ) {
					radius = "radius";
				} else if ( entities.Equal( key, "hiderange" ) ) {
					radius = "hiderange";
				}
			}
			if ( !WriteTargetString( out, entities, i, fov, "FOV" ) ||
				 !WriteTargetString( out, entities, i, radius, "radius" ) ) {
				return false;
			}
		}
		if ( parameters ) {
			for ( int slot = 1; slot <= 16; ++slot ) {
				char key[ 24 ];
				idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
				if ( !WriteTargetString( out, entities, i, key + 7, key ) ) {
					return false;
				}
			}
		}
		// Presence matters. A delay with no wait uses a different fallback from an explicit zero.
		static const char *const numbers[] = { "spawnflags", "wait", "delay", "random", "count", "bounceCount" };
		for ( const char *key : numbers ) {
			float value = 0;
			if ( !entities.Scalar( i, key, value, found ) ) {
				return false;
			}
			if ( found ) {
				out.Text( "\"" );
				out.Text( idStr::Icmp( key, "spawnflags" ) ? key : "source_spawnflags" );
				out.Text( "\" \"" );
				out.Scalar( value );
				out.Text( "\"\n" );
			}
		}
		if ( receiver && !WriteArenaScriptFields( out, settings, *receiver ) ) {
			return false;
		}
		if ( receiver && receiver->relayCallback && !parameters && !visible ) {
			out.Text( settings.academyScene ? "\"function\" \"jk3::icarus_runner_" : "\"function\" \"icarus_runner_" );
			out.Integer( i );
			out.Text( "\"\n" );
			if ( !WriteCampaignNumericParms( out, *receiver ) ) {
				return false;
			}
		}
		out.Text( "}\n" );
	}
	return true;
}

#include "Q3Weather.inl"
#include "Q3Outside.inl"

bool ReadPlacedTransform( const entityView_t &entities, int index, mapScriptRunner_t &runner, bool academyStatic,
						  bool multiplayer ) {
	bool found;
	if ( !entities.Vector( index, "angles", runner.placedAngles, found ) ) {
		return false;
	}
	if ( !found || academyStatic ) {
		float yaw = 0;
		bool  hasYaw;
		if ( !entities.Scalar( index, "angle", yaw, hasYaw ) ) {
			return false;
		}
		if ( hasYaw && !found ) {
			runner.placedAngles[ 1 ] = yaw;
		} else if ( hasYaw && multiplayer ) {
			// Raven CG_CreateModelFromSpawnEnt replaces just yaw when nonzero.
			if ( yaw != 0 ) {
				runner.placedAngles[ 1 ] = yaw;
			}
		} else if ( hasYaw && entities.Find( index, "angle" )->offset > entities.Find( index, "angles" )->offset ) {
			// SP parses fields in source order. F_ANGLEHACK replaces the entire
			// orientation, including pitch and roll, even when yaw is zero.
			runner.placedAngles[ 0 ] = 0;
			runner.placedAngles[ 1 ] = yaw;
			runner.placedAngles[ 2 ] = 0;
		}
	}
	float uniform = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		runner.placedScale[ axis ] = 1;
	}
	if ( !entities.Scalar( index, "modelscale", uniform, found ) ) {
		// Academy SP misc_model_static uses G_SpawnFloat even when the editor
		// wrote a triplet here. Only modelscale_vec supplies per-axis scale.
		float components[ 3 ];
		if ( !academyStatic || multiplayer || !entities.Vector( index, "modelscale", components, found ) || !found ) {
			return false;
		}
		uniform = components[ 0 ];
	}
	bool hasVector = false;
	// SP_misc_model_static replaces all three components before creating
	// the render entity. Some models supply only one value in the overridden
	// vector. Arena culling still needs the original three components.
	if ( ( !academyStatic || multiplayer || uniform == 0 ) &&
		 !entities.Vector( index, "modelscale_vec", runner.placedScale, hasVector ) ) {
		return false;
	}
	runner.academyStatic = academyStatic;
	for ( int axis = 0; axis < 3; ++axis ) {
		// Academy CG_CreateModelFromSpawnEnt computes the diagonal from raw
		// vector scale, even when uniform scale overrides the displayed mesh.
		const float component = runner.placedScale[ axis ];
		runner.placedCullScale[ axis ] =
			multiplayer ? ( hasVector ? component : 0.0f ) : ( uniform != 0 ? uniform : component );
		if ( uniform != 0 ) {
			runner.placedScale[ axis ] = uniform;
		} else if ( runner.placedScale[ axis ] == 0 ) {
			// ScaleModelAxis leaves this basis vector untouched.
			runner.placedScale[ axis ] = 1;
		}
	}
	// CG_DrawMiscEnts adjusts the visibility sample for a bad model pivot.
	// Q4 culls the transformed model bounds. Never translate the mesh here.
	return !academyStatic || entities.Scalar( index, "zoffset", runner.placedCullOffset, found );
}

static void WriteAmbientSets( mapWriter_t &out, const mapSettings_t &settings, int modelIndex ) {
	if ( modelIndex != 0 || !settings.volumeCues ||
		 ( !settings.academyScene &&
		   ( settings.multiplayerArena || !( settings.jk2Campaign || settings.jk2TavionDuel ) ) ) ) {
		return;
	}
	for ( int i = 0; i < settings.volumeCues->Num( ); ++i ) {
		const mapVolumeCue_t &cue = ( *settings.volumeCues )[ i ];
		if ( cue.sourceEntity == 0 && !idStr::Icmpn( cue.key, "ambient_", 8 ) ) {
			out.Text( "\"" );
			out.Text( cue.key );
			out.Text( "\" \"" );
			out.Text( cue.shader );
			out.Text( "\"\n" );
		}
	}
}

static bool TeleportMediaKey( const char *key ) {
	static const char *const keys[] = { "fx_teleport_in",	 "fx_teleport_out",	  "fx_teleport_shell",
										"fx_teleport_light", "fx_teleport_bolt1", "fx_teleport_bolt2",
										"snd_teleport_in",	 "snd_teleport_out" };
	for ( const char *name : keys ) {
		if ( !idStr::Icmp( key, name ) ) {
			return true;
		}
	}
	return false;
}

static void WriteTeleportMedia( mapWriter_t &out, const mapSettings_t &settings, int modelIndex ) {
	if ( modelIndex != 0 || !settings.multiplayerArena || !settings.volumeCues ) {
		return;
	}
	for ( int i = 0; i < settings.volumeCues->Num( ); ++i ) {
		const mapVolumeCue_t &cue = ( *settings.volumeCues )[ i ];
		if ( cue.sourceEntity == 0 && TeleportMediaKey( cue.key ) ) {
			out.Text( "\"" );
			out.Text( cue.key );
			out.Text( "\" \"" );
			out.Text( cue.shader );
			out.Text( "\"\n" );
		}
	}
}

static bool WriteLevelMusic( mapWriter_t &out, const mapSettings_t &settings, int modelIndex ) {
	if ( modelIndex != 0 || !settings.entities ||
		 !( settings.volumeCues || settings.multiplayerArena || settings.jk2Campaign || settings.jk2TavionDuel ||
			settings.academyScene ) ) {
		return true;
	}
	if ( !WriteTargetString( out, *settings.entities, 0, "music", "music" ) ) {
		return false;
	}
	// Keep CS_MUSIC for equality comparisons. The resolved shader belongs
	// to score startup, never to the world's automatic s_shader emitter.
	for ( int i = 0; settings.volumeCues && i < settings.volumeCues->Num( ); ++i ) {
		const mapVolumeCue_t &cue = ( *settings.volumeCues )[ i ];
		if ( cue.sourceEntity == 0 &&
			 ( !idStr::Icmp( cue.key, "snd_level_music" ) || !idStr::Icmp( cue.key, "music_dynamic" ) ||
			   !idStr::Icmp( cue.key, "music_profile" ) ) ) {
			out.Text( "\"" );
			out.Text( cue.key );
			out.Text( "\" \"" );
			out.Text( cue.shader );
			out.Text( "\"\n" );
		}
	}
	return true;
}

static bool WriteCampaignLocation( const bspView_t &bsp, mapWriter_t &out, const mapSettings_t &settings,
								   mapReport_t &report, const mapScriptRunner_t &marker ) {
	bspModel_t model;
	if ( settings.multiplayerArena || marker.locationModel <= 0 || !bsp.ReadModel( marker.locationModel, model ) ||
		 model.brushCount < 1 ) {
		return false;
	}
	out.Text( "{\n\"classname\" \"func_static\"\n\"name\" \"q3_location_" );
	out.Integer( marker.sourceEntity );
	out.Text( "\"\n\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n\"location\" \"" );
	out.Text( marker.locationName );
	out.Text( "\"\n" );
	if ( settings.entities &&
		 ( !WriteTargetString( out, *settings.entities, marker.sourceEntity, "targetname", "source_targetname" ) ||
		   !WriteTargetString( out, *settings.entities, marker.sourceEntity, "script_targetname",
							   "source_script_targetname" ) ||
		   !WriteTargetString( out, *settings.entities, marker.sourceEntity, "NPC_targetname", "NPC_targetname" ) ) ) {
		return false;
	}
	// Raven describes locations as rectangular, but shipped locations can
	// have sloping faces and multiple brushes. Keep CM_TestBoxInBrush's
	// six axial bounds and every remaining separating plane per brush.
	for ( int b = 0; b < model.brushCount; ++b ) {
		bspBrush_t brush;
		if ( !bsp.ReadBrush( model.firstBrush + b, brush ) || brush.sideCount < 6 ||
			 uint64_t( brush.sideCount ) > settings.geometry.limits.maximumReferences - report.references ) {
			return false;
		}
		report.references += brush.sideCount;
		const bool simple = model.brushCount == 1 && brush.sideCount == 6;
		char	   key[ 64 ];
		if ( !simple ) {
			if ( b == 0 ) {
				out.Text( "\"location_brushes\" \"" );
				out.Integer( model.brushCount );
				out.Text( "\"\n" );
			}
			idStr::snPrintf( key, sizeof( key ), "\"location_%d_planes\" \"", b );
			out.Text( key );
			out.Integer( brush.sideCount - 6 );
			out.Text( "\"\n" );
		}
		float bounds[ 2 ][ 3 ];
		for ( int s = 0; s < brush.sideCount; ++s ) {
			bspBrushSide_t side;
			bspPlane_t	   plane;
			if ( !bsp.ReadBrushSide( brush.firstSide + s, side ) || !bsp.ReadPlane( side.plane, plane ) ) {
				return false;
			}
			if ( s < 6 ) {
				const int	axis  = s / 2;
				const int	bound = s % 2;
				const float sign  = bound ? 1.0f : -1.0f;
				for ( int j = 0; j < 3; ++j ) {
					if ( plane.normal[ j ] != ( j == axis ? sign : 0.0f ) ) {
						return false;
					}
				}
				bounds[ bound ][ axis ] = sign * plane.distance + marker.origin[ axis ];
				if ( bound && bounds[ 0 ][ axis ] >= bounds[ 1 ][ axis ] ) {
					return false;
				}
				continue;
			}
			idStr::snPrintf( key, sizeof( key ), "\"location_%d_plane_%d\" \"", b, s - 6 );
			out.Text( key );
			float distance = plane.distance;
			for ( int j = 0; j < 3; ++j ) {
				distance += plane.normal[ j ] * marker.origin[ j ];
				out.Scalar( plane.normal[ j ] );
				out.Text( " " );
			}
			out.Scalar( distance );
			out.Text( "\"\n" );
		}
		if ( simple ) {
			out.VectorKey( "location_min", bounds[ 0 ] );
			out.VectorKey( "location_max", bounds[ 1 ] );
		} else {
			idStr::snPrintf( key, sizeof( key ), "location_%d_min", b );
			out.VectorKey( key, bounds[ 0 ] );
			idStr::snPrintf( key, sizeof( key ), "location_%d_max", b );
			out.VectorKey( key, bounds[ 1 ] );
		}
	}
	return out.Text( "}\n" );
}

static bool WriteStartRestrictions( mapWriter_t &out, const entityView_t &entities, int source ) {
	const char *const restrictions[] = { "nobots", "nohumans" };
	for ( const char *key : restrictions ) {
		float value = 0.0f;
		bool  found;
		if ( !entities.Scalar( source, key, value, found ) ) {
			return false;
		}
		if ( found && ( value >= 1.0f || value <= -1.0f ) ) {
			out.Text( "\"\n\"" );
			out.Text( key );
			out.Text( "\" \"1" );
		}
	}
	return true;
}

static bool WriteDistanceCull( mapWriter_t &out, const mapSettings_t &settings, int modelIndex ) {
	// The same map key is parsed as an integer sight limit input in SP
	// and as a floating-point snapshot distance in MP. Keep its spelling.
	return modelIndex != 0 || !settings.academyScene || !settings.entities ||
		   WriteTargetString( out, *settings.entities, 0, "distanceCull", "distanceCull" );
}

static bool WriteSiegeItem( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
							const mapScriptRunner_t &runner ) {
	if ( !settings.academyScene || !settings.multiplayerArena || !settings.entities || !runner.placedModel[ 0 ] ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	const entityView_t &entities = *settings.entities;
	const int			index	 = runner.sourceEntity;
	out.Text( "{\n\"classname\" \"siege_item\"\n\"name\" \"q3_siege_item_" );
	out.Integer( index );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( index );
	out.Text( "\"\n\"model\" \"" );
	out.Text( runner.placedModel );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.MatrixKey( "rotation", runner.placedAxis );
	// G_ParseField writes the last duplicate. SP_misc_siege_item's
	// subsequent G_Spawn* reads use the first matching pair instead.
	const char *const fields[][ 2 ] = {
		{ "spawnflags", "q3_spawnflags" },
		{ "targetname", "source_targetname" },
		{ "target", "source_target" },
		{ "target2", "source_target2" },
		{ "target3", "source_target3" },
		{ "target4", "source_target4" },
		{ "target5", "source_target5" },
		{ "target6", "source_target6" },
		{ "paintarget", "paintarget" },
		{ "goaltarget", "goaltarget" },
		{ "health", "health" },
		{ "teamnodmg", "teamnodmg" },
		{ "teamowner", "teamowner" },
		{ "wait", "wait" },
	};
	for ( const char *const *entry : fields ) {
		if ( !WriteTargetValue( out, entities, entities.LastField( index, entry[ 0 ] ), entry[ 1 ], false ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
	}
	const char *const keys[] = { "mins",
								 "maxs",
								 "canpickup",
								 "usephysics",
								 "noradar",
								 "pickuponlyonce",
								 "teamnotouch",
								 "teamnocomplete",
								 "mass",
								 "gravity",
								 "bounce",
								 "forcelimit",
								 "showhealth",
								 "health_chargeamt",
								 "health_chargerate",
								 "deathfx",
								 "respawnfx" };
	for ( const char *key : keys ) {
		if ( !WriteTargetString( out, entities, index, key, key, false ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
	}
	if ( runner.keyPickupSound[ 0 ] ) {
		out.Text( "\"snd_pickup\" \"" );
		out.Text( runner.keyPickupSound );
		out.Text( "\"\n" );
	}
	if ( !WriteSiegeHealing( out, settings, index ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( settings.campaignModelStem ) {
		const char *const shaders[] = { "radar", "goalitem", "arrow_w" };
		for ( const char *shader : shaders ) {
			out.Text( "\"mtr_" );
			out.Text( shader );
			out.Text( "\" \"textures/" );
			out.Text( settings.assetNamespace );
			out.Text( "/" );
			out.Text( settings.campaignModelStem );
			out.Text( "_siege_radar/" );
			out.Text( shader );
			out.Text( "\"\n" );
		}
	}
	if ( runner.siegeIcon[ 0 ] ) {
		out.Text( "\"icon\" \"" );
		out.Text( runner.siegeIcon );
		out.Text( "\"\n" );
	}
	out.Text( "}\n" );
	return true;
}

static bool WriteSiegeTarget( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
							  const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"siege_target\"\n\"name\" \"q3_siege_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"source_target\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n" );
	if ( runner.scriptTargetName[ 0 ] ) {
		out.Text( "\"source_script_targetname\" \"" );
		out.Text( runner.scriptTargetName );
		out.Text( "\"\n" );
	}
	if ( !WriteArenaScriptFields( out, settings, runner ) ) {
		return false;
	}
	if ( runner.inactive ) {
		out.Text( "\"inactive\" \"1\"\n" );
	}
	if ( runner.changesActiveState ) {
		out.Text( runner.activeState ? "\"set_active\" \"1\"\n" : "\"set_active\" \"0\"\n" );
		if ( runner.relayCallback ) {
			out.Text( "\"function\" \"jk3::icarus_runner_" );
			out.Integer( runner.sourceEntity );
			out.Text( "\"\n" );
		}
	} else if ( runner.siegeEnd ) {
		out.Text( "\"end_round\" \"1\"\n" );
	} else if ( runner.siegeObjective ) {
		if ( settings.multiplayerArena && settings.academyScene && settings.entities &&
			 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "icon", "radar_icon" ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		if ( runner.siegeDecomplete ) {
			out.Text( "\"decomplete\" \"1\"\n" );
		}
		out.Text( "\"side\" \"" );
		out.Integer( runner.siegeSide );
		out.Text( "\"\n\"objective\" \"" );
		out.Integer( runner.siegeObjective );
		out.Text( "\"\n" );
		if ( runner.radarHidden ) {
			out.Text( "\"startOffRadar\" \"1\"\n" );
		}
	} else if ( runner.counter ) {
		out.Text( "\"count\" \"" );
		out.Integer( runner.count );
		out.Text( "\"\n\"counter_target2\" \"" );
		out.Text( runner.counterTarget2 );
		out.Text( "\"\n" );
	} else if ( runner.wait == -1 ) {
		out.Text( "\"wait\" \"-1\"\n" );
	}
	out.VectorKey( "origin", runner.origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteAimProp( const bspView_t &bsp, mapWriter_t &out, mapReport_t &report,
						  const mapScriptRunner_t &runner ) {
	bspModel_t model;
	if ( !bsp.ReadModel( runner.aimPropModel, model ) || model.surfaceCount != 0 || model.brushCount != 1 ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	out.Text( "{\n\"classname\" \"info_map_marker\"\n\"name\" \"q3_aim_prop_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.VectorKey( "mins", model.minimum );
	out.VectorKey( "maxs", model.maximum );
	out.Text( "}\n" );
	return true;
}

static bool WriteMouseSpawner( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
							   const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"mouse_spawner\"\n\"name\" \"q3_mouse_spawner_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"mouse_alias\" \"" );
	out.Text( runner.scriptTargetName );
	out.Text( "\"\n\"source_spawn_script\" \"" );
	out.Text( runner.sourceScript );
	if ( !WriteActorBehavior( out, runner, "spawn_function", runner.actorSpawnFunction, true ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( runner.mouseOneShot ) {
		out.Text( "\"\n\"mouse_one_shot\" \"1" );
	}
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( !WriteNPCBehaviorNames( out, settings, runner.sourceEntity ) || !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteFaller( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"misc_faller\"\n\"name\" \"q3_faller_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"interval\" \"" );
	out.Integer( runner.fallerInterval );
	out.Text( "\"\n\"fudgefactor\" \"" );
	out.Integer( runner.fallerFudge );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

// Store feet, not Raven origins. These keys describe optional sites on an
// existing entity. They must never add a flood seed or change its origin.
static void WriteFormation( mapWriter_t &out, const formationSlots_t *slots ) {
	if ( !slots ) {
		return;
	}
	out.Text( "\"reinforcement_count\" \"" );
	out.Integer( slots->count );
	out.Text( "\"\n" );
	for ( int i = 0; i < slots->count; ++i ) {
		char key[ 40 ];
		idStr::snPrintf( key, sizeof( key ), "reinforcement_%d_origin", i + 1 );
		out.RawVectorKey( key, slots->floor[ i ].feet );
		out.Text( "\"reinforcement_" );
		out.Integer( i + 1 );
		out.Text( "_density\" \"" );
		out.Integer( i + 2 );
		out.Text( "\"\n" );
	}
}

static bool WriteActorSpawner( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
							   const mapScriptRunner_t &runner, const formationSlots_t *slots ) {
	out.Text( runner.actorSpawnCombat
				  ? "{\n\"classname\" \"combat_actor_spawner\"\n\"name\" \"q3_combat_actor_spawner_"
				  : "{\n\"classname\" \"cinematic_actor_spawner\"\n\"name\" \"q3_cinematic_actor_spawner_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	if ( runner.actorOpenTarget[ 0 ] ) {
		out.Text( "\"\n\"opentarget\" \"" );
		out.Text( runner.actorOpenTarget );
	}
	if ( runner.actorRemoveTarget[ 0 ] != '\0' ) {
		out.Text( "\"\n\"source_target3\" \"" );
		out.Text( runner.actorRemoveTarget );
	}
	if ( !WriteActorReactions( out, runner ) ) {
		return false;
	}
	if ( !runner.actorSpawnCombat && runner.actorSpawnOnStart ) {
		out.Text( "\"\n\"spawn_on_start\" \"1" );
	}
	if ( runner.actorSpawnCombat ) {
		out.Text( "\"\n\"spawn_excluded_skills\" \"" );
		out.Integer( runner.excludedSkills );
		if ( runner.actorSpawnOnStart ) {
			out.Text( "\"\n\"spawn_on_start\" \"1" );
		}
		if ( runner.actorSpawnRemovalAlias ) {
			out.Text( "\"\n\"spawn_actor_removal_alias\" \"1" );
		}
		if ( runner.actorSpawnPatrol ) {
			out.Text( "\"\n\"spawn_patrol\" \"1" );
		}
	}
	if ( runner.relayTarget[ 0 ] != '\0' ) {
		out.Text( "\"\n\"source_death_target\" \"" );
		out.Text( runner.relayTarget );
	}
	if ( runner.scriptTargetName[ 0 ] != '\0' ) {
		out.Text( "\"\n\"spawn_actor_alias\" \"" );
		out.Text( runner.scriptTargetName );
	}
	out.Text( "\"\n\"def_spawn_actor\" \"" );
	out.Text( runner.actorSpawnDef );
	if ( runner.actorRadius > 0 ) {
		out.Text( "\"\n\"radius\" \"" );
		out.Scalar( runner.actorRadius );
	}
	if ( runner.actorCount > 1 || runner.actorCount == -1 ) {
		out.Text( "\"\n\"spawn_count\" \"" );
		out.Integer( runner.actorCount );
	}
	if ( runner.actorHealth > 0 ) {
		out.Text( "\"\n\"health\" \"" );
		out.Integer( runner.actorHealth );
	}
	if ( runner.sourceScript[ 0 ] != '\0' ) {
		out.Text( "\"\n\"source_spawn_script\" \"" );
		out.Text( runner.sourceScript );
	}
	if ( !WriteActorBehavior( out, runner, "spawn_function", runner.actorSpawnFunction,
							  runner.sourceScript[ 0 ] != '\0' ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( !WriteActorEvents( out, runner ) ) {
		return false;
	}
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n" );
	out.Text( "\"source_spawnflags\" \"" );
	out.Integer( runner.actorSpawnFlags );
	if ( runner.noJediDelay ) {
		out.Text( "\"\n\"nodelay\" \"1" );
	}
	if ( runner.randomCultist ) {
		out.Text( "\"\n\"cultist_prefix\" \"academy_" );
	}
	out.Text( "\"\n" );
	if ( runner.actorDelay != 0 ) {
		out.Text( "\"delay\" \"" );
		out.Scalar( runner.actorDelay );
		out.Text( "\"\n" );
	}
	if ( runner.actorWait != 0 ) {
		out.Text( "\"wait\" \"" );
		out.Scalar( runner.actorWait );
		out.Text( "\"\n" );
	}
	if ( runner.checkSpawnFloor ) {
		out.Text( "\"check_spawn_floor\" \"1\"\n" );
	}
	if ( settings.jk2Campaign && settings.entities &&
		 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "fullName", "fullName" ) ) {
		return false;
	}
	// NPC_Spawn preserves the spawner's authored origin. Converting that
	// point to feet here would move dmap's flood seed through thin floors.
	out.VectorKey( "source_origin", runner.origin );
	out.VectorKey( "origin", runner.origin );
	out.Text( "\"actor_z_offset\" \"-24\"\n" );
	WriteFormation( out, slots );
	if ( !WriteCampaignCarrier( out, runner ) ) {
		return false;
	}
	WriteNamedRoffs( out, runner );
	if ( !WriteNPCBehaviorNames( out, settings, runner.sourceEntity ) || !WriteSpawnerFields( out, settings, runner ) ||
		 !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteCampaignActor( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
								const mapScriptRunner_t &runner, const formationSlots_t *slots ) {
	const bool cockpitActor =
		runner.actorKind == MAP_ACTOR_CINEMATIC_JAN || runner.actorKind == MAP_ACTOR_CINEMATIC_KYLE;
	const bool	cinematic3Actor = runner.actorKind == MAP_ACTOR_CINEMATIC3_KYLE ||
								  runner.actorKind == MAP_ACTOR_CINEMATIC3_JAN ||
								  runner.actorKind == MAP_ACTOR_CINEMATIC3_MOTHMA;
	const char *stem			= "jan";
	if ( runner.actorKind == MAP_ACTOR_STORMTROOPER || runner.actorKind == MAP_ACTOR_BASE_AMBUSH_GUARD ) {
		stem = "stormtrooper";
	} else if ( runner.actorKind == MAP_ACTOR_BASE_SECURITY_OFFICER ) {
		stem = "base_security_officer";
	} else if ( runner.actorKind == MAP_ACTOR_CINEMATIC_JAN ) {
		stem = "cinematic_jan";
	} else if ( runner.actorKind == MAP_ACTOR_CINEMATIC_KYLE ) {
		stem = "cinematic_kyle";
	} else if ( runner.actorKind == MAP_ACTOR_CINEMATIC3_KYLE ) {
		stem = "cinematic3_kyle";
	} else if ( runner.actorKind == MAP_ACTOR_CINEMATIC3_JAN ) {
		stem = "cinematic3_jan";
	} else if ( runner.actorKind == MAP_ACTOR_CINEMATIC3_MOTHMA ) {
		stem = "cinematic3_mon_mothma";
	}
	out.Text( "{\n\"classname\" \"" );
	out.Text( stem );
	if ( runner.actorHandProps ) {
		out.Text( "_with_props" );
	}
	out.Text( "\"\n\"name\" \"q3_" );
	out.Text( stem );
	out.Text( "_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( cinematic3Actor || runner.targetName[ 0 ] != '\0' ? runner.targetName : runner.scriptTargetName );
	out.Text( "\"\n\"source_script_targetname\" \"" );
	out.Text( runner.scriptTargetName );
	if ( runner.actorRemoveTarget[ 0 ] != '\0' ) {
		out.Text( "\"\n\"source_target3\" \"" );
		out.Text( runner.actorRemoveTarget );
	}
	if ( !WriteActorReactions( out, runner ) ) {
		return false;
	}
	out.Text( "\"\n\"source_death_target\" \"" );
	out.Text( runner.relayTarget );
	if ( !WriteActorEvents( out, runner ) ) {
		return false;
	}
	if ( runner.actorKind == MAP_ACTOR_BASE_AMBUSH_GUARD ) {
		out.Text( "\"\n\"source_spawn_script\" \"" );
		out.Text( runner.sourceScript );
		if ( runner.actorSpawnParm1 != 0 ) {
			out.Text( "\"\n\"source_parm1\" \"" );
			out.Integer( runner.actorSpawnParm1 );
		}
		if ( runner.actorInitialCrouch ) {
			out.Text( "\"\n\"initial_crouch\" \"1" );
		}
	}
	if ( runner.actorKind == MAP_ACTOR_BASE_SECURITY_OFFICER ) {
		out.Text( "\"\n\"def_security_key\" \"base_security_key" );
		if ( runner.securityKey >= 2 ) {
			out.Integer( runner.securityKey );
			out.Text( "\"\n\"hide\" \"1\"\n\"source_spawn_script\" \"" );
			out.Text( runner.sourceScript );
			if ( runner.actorInitialCrouch ) {
				out.Text( "\"\n\"initial_crouch\" \"1" );
			}
		} else if ( runner.sourceScript[ 0 ] != '\0' ) {
			out.Text( "\"\n\"source_spawn_script\" \"" );
			out.Text( runner.sourceScript );
		}
	}
	if ( !WriteActorBehavior( out, runner, "script_init", runner.actorSpawnFunction, runner.actorSpawnCallback ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( runner.actorKind == MAP_ACTOR_JAN_CROUCH_READY ) {
		out.Text( "\"\n\"model\" \"jan_crouch_model" );
	} else if ( runner.actorKind == MAP_ACTOR_JAN_LIFT_READY ) {
		out.Text( "\"\n\"model\" \"jan_lift_model" );
	} else if ( runner.actorKind == MAP_ACTOR_JAN_ARMED_READY ) {
		out.Text( "\"\n\"model\" \"" );
		out.Text( "jan_armed_model" );
		out.Text( "\"\n"
				  "\"def_attach_e11\" \"jan_e11_held\"\n\"blaster_attachment\" \"jan_e11_held\"\n"
				  "\"action_rangedAttack\" \"1\"\n"
				  "\"action_rangedAttack_anim\" \"ranged_attack\"\n\"action_rangedAttack_rate\" \"0.8\"\n"
				  "\"action_rangedAttack_overrideLegs\" \"0\"\n\"def_attack_e11\" \"projectile_e11_guard" );
	}
	out.Text( "\"\n\"cinematic\" \"" );
	out.Text( runner.actorCinematic ? "1\"\n\"passive\" \"1" : "0" );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n" );
	if ( settings.jk2Campaign && settings.entities &&
		 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "fullName", "npc_map_fullname" ) ) {
		return false;
	}
	out.VectorKey( "source_origin", runner.origin );
	WriteNamedRoffs( out, runner );
	if ( !WriteNPCBehaviorNames( out, settings, runner.sourceEntity ) || !WriteCampaignCarrier( out, runner ) ) {
		return false;
	}
	if ( cinematic3Actor ) {
		out.Text( "\"source_spawnflags\" \"224\"\n" );
	}
	const float footOffset	= ( cockpitActor || cinematic3Actor ) ? 0.0f : 24.0f;
	WriteFormation( out, slots );
	const float origin[ 3 ] = { runner.origin[ 0 ], runner.origin[ 1 ], runner.origin[ 2 ] - footOffset };
	out.VectorKey( "origin", origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteCockpitSound( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	if ( runner.cinematicMusic ) {
		out.Text( "{\n\"classname\" \"cinematic_music\"\n\"name\" \"q3_cinematic_music_" );
	} else if ( runner.stageLoopSpeaker ) {
		out.Text( "{\n\"classname\" \"speaker\"\n\"name\" \"q3_stage_speaker_" );
	} else if ( runner.sourceOneShotSpeaker ) {
		out.Text( "{\n\"classname\" \"speaker\"\n\"name\" \"q3_source_speaker_" );
	} else if ( runner.cinematicAudio ) {
		out.Text( "{\n\"classname\" \"speaker\"\n\"name\" \"q3_cinematic_speaker_" );
	} else {
		out.Text( "{\n\"classname\" \"speaker\"\n\"name\" \"q3_cockpit_speaker_" );
	}
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"s_shader\" \"" );
	out.Text( runner.cockpitSound );
	out.Text( "\"\n" );
	if ( runner.cinematicMusic ) {
		out.Text( "\"s_waitfortrigger\" \"1\"\n" );
	} else if ( runner.sourceOneShotSpeaker ) {
		out.Text( "\"s_looping\" \"0\"\n\"s_waitfortrigger\" \"1\"\n" );
		out.Text( runner.sourceSpeakerGlobal ? "\"s_global\" \"1\"\n" : "\"s_global\" \"0\"\n" );
	} else {
		out.Text( runner.cinematicAudio ? "\"s_looping\" \"1\"\n\"s_waitfortrigger\" \"1\"\n\"s_global\" \"0\"\n"
										: "\"s_looping\" \"1\"\n\"s_waitfortrigger\" \"0\"\n\"s_global\" \"0\"\n" );
	}
	if ( runner.cinematicAudio && !runner.stageLoopSpeaker ) {
		out.Text( "\"cinematic\" \"1\"\n" );
	}
	if ( runner.cinematicAudio && !runner.cinematicMusic ) {
		out.Text( "\"cinematic_speaker_loop\" \"1\"\n" );
	}
	if ( runner.speakerOnActivator ) {
		out.Text( "\"speaker_on_activator\" \"1\"\n" );
	}
	out.VectorKey( "origin", runner.origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteSecurityKeyRelease( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"base_security_key4\"\n\"name\" \"q3_base_security_release_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"start_off\" \"1\"\n\"triggerFirst\" \"1\"\n\"show_on_release\" \"1\"\n"
			  "\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"source_spawn_script\" \"" );
	out.Text( runner.sourceScript );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n" );
	out.VectorKey( "source_origin", runner.origin );
	const float origin[ 3 ] = { runner.origin[ 0 ], runner.origin[ 1 ], runner.origin[ 2 ] - 16.0f };
	out.VectorKey( "origin", origin );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteSecurityCamera( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"security_camera_retail\"\n\"name\" \"q3_security_camera_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"source_script_targetname\" \"" );
	out.Text( runner.scriptTargetName );
	out.Text( "\"\n\"spawnflags\" \"" );
	out.Integer( runner.securityFlags );
	out.Text( "\"\n\"security_wait_ms\" \"" );
	out.Integer( runner.securityWaitMs );
	out.Text( "\"\n\"rotation\" \"" );
	for ( int i = 0; i < 9; ++i ) {
		if ( i > 0 ) {
			out.Text( " " );
		}
		out.Scalar( runner.securityAxis[ i ] );
	}
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	// camera_aim and camera_use resolve the current aliases, even when
	// conversion could also identify a unique native entity at export.
	if ( settings.entities &&
		 ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, "target", "source_target", false ) ||
		   !WriteTargetString( out, *settings.entities, runner.sourceEntity, "target2", "source_target2", false ) ) ) {
		return false;
	}
	if ( !settings.entities && runner.securityAim[ 0 ] != '\0' ) {
		out.Text( "\"security_aim_entity\" \"q3_beam_target_" );
		out.Text( runner.securityAim );
		out.Text( "\"\n" );
	}
	if ( !settings.entities && runner.securityNextEntity >= 0 ) {
		out.Text( "\"security_next_entity\" \"q3_security_camera_" );
		out.Integer( runner.securityNextEntity );
		out.Text( "\"\n" );
	}
	const char *const keys[] = { "source_target3", "source_target4", "security_close_target" };
	for ( int i = 0; i < 3; ++i ) {
		if ( runner.securityOutput[ i ][ 0 ] != '\0' ) {
			out.Text( "\"" );
			out.Text( keys[ i ] );
			out.Text( "\" \"" );
			out.Text( runner.securityOutput[ i ] );
			out.Text( "\"\n" );
		}
	}
	out.Text( "}\n{\n\"classname\" \"func_static\"\n\"name\" \"q3_security_camera_base_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"model\" \"models/jk2/security_camera_base.lwo\"\n"
			  "\"noclipmodel\" \"1\"\n\"solid\" \"0\"\n\"angle\" \"" );
	out.Scalar( runner.securityBaseYaw );
	out.Text( "\"\n" );
	const float baseOrigin[] = { runner.origin[ 0 ], runner.origin[ 1 ], runner.origin[ 2 ] + 16.0f };
	out.VectorKey( "origin", baseOrigin );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteRailMarker( const bspView_t &bsp, mapWriter_t &out, const mapSettings_t &settings,
							 const mapScriptRunner_t &runner ) {
	bspModel_t volume;
	if ( !settings.entities || !bsp.ReadModel( runner.railVolume, volume ) ) {
		return false;
	}
	const int i = runner.sourceEntity;
	out.Text( runner.railTrack ? "{\n\"classname\" \"rail_track\"\n" : "{\n\"classname\" \"rail_lane\"\n" );
	out.Text( "\"name\" \"q3_rail_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n" );
	out.VectorKey( "rail_mins", volume.minimum );
	out.VectorKey( "rail_maxs", volume.maximum );
	const char *const fields[][ 2 ] = { { "classname", "source_classname" },
										{ "targetname", "source_targetname" },
										{ "target", "source_target" },
										{ "spawnflags", "source_spawnflags" },
										{ "speed", "speed" },
										{ "count", "count" },
										{ "radius", "radius" },
										{ "angle", "rail_angle" },
										{ "delay", "delay" } };
	for ( const char *const( &field )[ 2 ] : fields ) {
		if ( !WriteTargetString( out, *settings.entities, i, field[ 0 ], field[ 1 ] ) ) {
			return false;
		}
	}
	if ( runner.railTrack && settings.railSounds ) {
		for ( int j = 0; j < 30; ++j ) {
			const char *name = settings.railSounds[ j ];
			if ( name[ 0 ] ) {
				char key[ 48 ];
				idStr::snPrintf( key, sizeof( key ), "\"snd_woosh%d\" \"", j + 1 );
				out.Text( j == 29 ? "\"snd_whoosh_tunnel\" \"" : key );
				out.Text( name );
				out.Text( "\"\n" );
			}
		}
	}
	out.Text( "}\n" );
	return true;
}

static bool WriteMaglock( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
						  const mapScriptRunner_t &runner ) {
	if ( runner.placedModel[ 0 ] == '\0' ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	out.Text( "{\n\"classname\" \"misc_maglock\"\n\"name\" \"q3_maglock_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"model\" \"" );
	out.Text( runner.placedModel );
	out.Text( "\"\n" );
	if ( settings.entities && settings.entities->Find( runner.sourceEntity, "angles" ) ) {
		if ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, "angles", "angles" ) ) {
			return false;
		}
	} else {
		out.Text( "\"angle\" \"" );
		out.Scalar( runner.actorYaw );
		out.Text( "\"\n" );
	}
	out.Text( "\"source_target\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n" );
	if ( runner.targetName[ 0 ] ) {
		out.Text( "\"source_targetname\" \"" );
		out.Text( runner.targetName );
		out.Text( "\"\n" );
	}
	if ( !settings.multiplayerArena ) {
		if ( runner.breakableSplashDamage ) {
			out.Text( "\"splashDamage\" \"" );
			out.Integer( runner.breakableSplashDamage );
			out.Text( "\"\n" );
		}
		if ( runner.breakableSplashRadius ) {
			out.Text( "\"splashRadius\" \"" );
			out.Integer( runner.breakableSplashRadius );
			out.Text( "\"\n" );
		}
		if ( runner.breakableSound[ 0 ] ) {
			out.Text( "\"snd_break\" \"" );
			out.Text( runner.breakableSound );
			out.Text( "\"\n" );
		}
		WriteVolumeCues( out, settings, runner.sourceEntity );
	}
	out.VectorKey( "origin", runner.origin );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WritePlacedModel( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
							  const mapScriptRunner_t &runner ) {
	if ( runner.placedModel[ 0 ] == '\0' ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	const bool displaySaber = settings.academyScene && idStr::Icmp( runner.placedModel, "cin_hilt_model" ) == 0;
	const bool loose		= runner.throwGravity || runner.throwTarget[ 0 ];
	if ( loose ) {
		out.Text( "{\n\"classname\" \"thrown_model\"\n\"name\" \"q3_placed_model_" );
	} else if ( runner.rackKind != MAP_RACK_NONE ) {
		out.Text( "{\n\"classname\" \"campaign_rack\"\n\"name\" \"q3_placed_model_" );
	} else if ( displaySaber ) {
		out.Text( "{\n\"classname\" \"cinematic_hand_prop\"\n\"cinematic\" \"1\"\n\"name\" \"q3_placed_model_" );
	} else {
		out.Text( runner.scriptedMover ? "{\n\"classname\" \"func_mover\"\n\"name\" \"q3_placed_model_"
									   : "{\n\"classname\" \"func_static\"\n\"name\" \"q3_placed_model_" );
	}
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_class\" \"" );
	const bool gun	= runner.rackKind == MAP_RACK_GUN;
	const bool ammo = runner.rackKind == MAP_RACK_AMMO;
	out.Text( displaySaber ? "weapon_saber"
			  : gun		   ? "misc_model_gun_rack"
						   : ( ammo ? "misc_model_ammo_rack"
									: ( !loose && runner.placedScenery && !runner.modelFrames &&
												( !settings.academyScene || runner.academyStatic )
											? "misc_model_static"
											: "misc_model_breakable" ) ) );
	out.Text( "\"\n\"source_model\" \"" );
	out.Text( runner.placedSource );
	out.Text( "\"\n\"model\" \"" );
	out.Text( runner.placedModel );
	if ( loose ) {
		out.Text( "\"\n\"source_target\" \"" );
		out.Text( runner.relayTarget );
		out.Text( "\"\n\"source_target3\" \"" );
		out.Text( runner.actorRemoveTarget );
		out.Text( "\"\n\"source_usescript\" \"" );
		out.Text( runner.sourceScript );
		out.Text( "\"\n\"source_target4\" \"" );
		out.Text( runner.throwTarget );
		out.Text( "\"\n\"source_targetname\" \"" );
		out.Text( runner.targetName );
		out.Text( "\"\n\"source_script_targetname\" \"" );
		out.Text( runner.scriptTargetName );
		out.Text( "\"\n\"source_spawnflags\" \"" );
		out.Integer( runner.throwFlags );
		out.Text( "\"\n\"health\" \"" );
		out.Integer( int( runner.throwHealth ) );
		out.Text( "\"\n\"mass\" \"" );
		out.Scalar( runner.throwMass );
		out.Text( runner.throwGravity ? "\"\n\"source_gravity\" \"1\"\n\"nodrop\" \"1\"\n"
									  : "\"\n\"source_gravity\" \"0\"\n\"nodrop\" \"1\"\n" );
		if ( !settings.multiplayerArena && !WriteBreakableCallbacks( out, settings.entities, runner ) ) {
			return false;
		}
		if ( settings.entities && settings.entities->Entity( runner.sourceEntity ) ) {
			const char *keys[] = { "paintarget", "NPC_targetname", "splashDamage", "splashRadius",
								   "count",		 "radius",		   "material" };
			for ( const char *key : keys ) {
				if ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, key, key ) ) {
					return false;
				}
			}
		}
		out.Text( ( runner.throwFlags & 1 ) ? "\"solid\" \"1\"\n" : "\"solid\" \"0\"\n" );
	} else {
		out.Text( runner.placedSolid ? "\"\n\"solid\" \"1\"\n" : "\"\n\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n" );
	}
	if ( ( loose || runner.scriptedMover ) && !WriteBehaviorNames( out, settings, runner.sourceEntity ) ) {
		return false;
	}
	out.VectorKey( "origin", runner.origin );
	if ( runner.forceVisible ) {
		out.Text( "\"forcevisible\" \"1\"\n" );
	}
	if ( runner.modelFrames ) {
		if ( !runner.scriptedMover && runner.namedRoffs.Num( ) ) {
			WriteNamedRoffs( out, runner );
			out.Text( "\"cinematic\" \"1\"\n" );
		}
		out.Text( "\"model_frames\" \"" );
		out.Integer( runner.modelFrames );
		out.Text( "\"\n\"source_targetname\" \"" );
		out.Text( runner.targetName );
		out.Text( "\"\n\"source_script_targetname\" \"" );
		out.Text( runner.scriptTargetName );
		out.Text( "\"\n" );
	}
	if ( runner.scriptedMover ) {
		WriteNamedRoffs( out, runner );
		if ( settings.entities &&
			 ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, "ownername", "ownername" ) ||
			   !WriteTargetString( out, *settings.entities, runner.sourceEntity, "dmg", "dmg" ) ) ) {
			return false;
		}
		out.Text( "\"scripted_mover\" \"1\"\n\"cinematic\" \"1\"\n\"source_targetname\" \"" );
		out.Text( runner.targetName );
		out.Text( "\"\n\"source_script_targetname\" \"" );
		out.Text( runner.scriptTargetName );
		out.Text( "\"\n" );
		if ( !WriteScriptMoverPivot( out, settings, runner.sourceEntity, runner.origin ) ) {
			return false;
		}
	}
	if ( settings.academyScene && runner.placedScenery ) {
		out.MatrixKey( "rotation", runner.placedAxis );
		if ( runner.academyStatic ) {
			float diagonal[ 3 ];
			for ( int axis = 0; axis < 3; ++axis ) {
				diagonal[ axis ] = runner.placedExtents[ axis ] * runner.placedCullScale[ axis ];
				if ( !bspView_t::FloatIsFinite( diagonal[ axis ] ) ) {
					return false;
				}
			}
			out.VectorKey( "source_cull_size", diagonal );
		}
		if ( runner.placedCullOffset != 0 ) {
			out.Text( "\"source_zoffset\" \"" );
			out.Scalar( runner.placedCullOffset );
			out.Text( "\"\n" );
		}
	}
	if ( runner.placedSolid ) {
		out.VectorKey( "mins", runner.placedBounds[ 0 ] );
		out.VectorKey( "maxs", runner.placedBounds[ 1 ] );
	}
	if ( ( ( gun || ammo ) && !WriteRackGoods( out, settings, runner ) ) ||
		 !out.SkillExclusions( runner.excludedSkills ) || !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteFloorStation( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	const bool shield = runner.floorStation == MAP_FLOOR_STATION_SHIELD;
	out.Text( "{\n\"classname\" \"" );
	out.Text( shield ? "floor_station_shield" : "floor_station_ammo" );
	out.Text( "\"\n\"name\" \"q3_floor_station_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_class\" \"" );
	out.Text( shield ? "misc_shield_floor_unit" : "misc_ammo_floor_unit" );
	out.Text( "\"\n\"station_count\" \"" );
	out.Integer( runner.floorStationCharge );
	out.Text( "\"\n\"spawnflags\" \"" );
	out.Integer( runner.floorStationFlags );
	if ( runner.targetName[ 0 ] ) {
		out.Text( "\"\n\"source_targetname\" \"" );
		out.Text( runner.targetName );
	}
	if ( runner.scriptTargetName[ 0 ] ) {
		out.Text( "\"\n\"source_script_targetname\" \"" );
		out.Text( runner.scriptTargetName );
	}
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteArsenalPickup( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
								const mapScriptRunner_t &runner ) {
	const jk2ArsenalPickup_t *pickup = JK2ArsenalPickup( runner.arsenalPickupSlot, runner.arsenalAmmoOnly );
	if ( pickup == NULL || runner.arsenalPickupCount < -1000000 || runner.arsenalPickupCount > 1000000 ||
		 runner.arsenalPickupFlags < 0 || runner.arsenalPickupFlags > 65535 ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	out.Text( "{\n\"classname\" \"" );
	out.Text( pickup->nativeClass );
	out.Text( "\"\n\"name\" \"q3_arsenal_pickup_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_class\" \"" );
	out.Text( pickup->sourceClass );
	out.Text( "\"\n\"arsenal_slot\" \"" );
	out.Integer( pickup->slot );
	out.Text( "\"\n\"arsenal_ammo_only\" \"" );
	out.Integer( int( pickup->ammoOnly ) );
	out.Text( "\"\n\"spawnflags\" \"" );
	out.Integer( runner.arsenalPickupFlags );
	out.Text( "\"\n\"count\" \"" );
	out.Integer( runner.arsenalPickupCount );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n" );
	WritePickupActivation( out, runner, runner.arsenalPickupFlags );
	WritePickupOrigin( out, runner );
	if ( !WriteBehaviorNames( out, settings, runner.sourceEntity ) ||
		 !WritePickupTeam( out, settings, runner.sourceEntity ) ) {
		return false;
	}
	if ( runner.targetName[ 0 ] != '\0' ) {
		if ( settings.entities && GiveOnlyItem( *settings.entities, runner.targetName ) ) {
			out.Text( "\"no_respawn\" \"1\"\n" );
		}
		out.Text( "\"source_targetname\" \"" );
		out.Text( runner.targetName );
		out.Text( "\"\n" );
	}
	if ( runner.scriptTargetName[ 0 ] != '\0' ) {
		out.Text( "\"source_script_targetname\" \"" );
		out.Text( runner.scriptTargetName );
		out.Text( "\"\n" );
	}
	if ( runner.relayTarget[ 0 ] != '\0' ) {
		out.Text( "\"pickup_target\" \"" );
		out.Text( runner.relayTarget );
		out.Text( "\"\n" );
	}
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteItemPickup( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	const char *pickupClass;
	const char *namePrefix;
	const char *quantityKey = NULL;
	switch ( runner.pickupKind ) {
		case MAP_PICKUP_BACTA:
			pickupClass = "bacta";
			namePrefix	= "q3_bacta_pickup_";
			break;
		case MAP_PICKUP_GOGGLES:
			pickupClass = "light_amp_goggles";
			namePrefix	= "q3_goggles_pickup_";
			break;
		case MAP_PICKUP_SHIELD_SMALL:
		case MAP_PICKUP_SHIELD_LARGE:
			pickupClass = runner.pickupKind == MAP_PICKUP_SHIELD_SMALL ? "shield_small" : "shield_large";
			namePrefix	= "q3_shield_pickup_";
			break;
		case MAP_PICKUP_BATTERY:
			pickupClass = "cargo_battery";
			namePrefix	= "q3_battery_pickup_";
			quantityKey = "battery_pickup";
			break;
		case MAP_PICKUP_BLASTER_AMMO:
			pickupClass = "rack_energy";
			namePrefix	= "q3_blaster_ammo_pickup_";
			quantityKey = "inv_ammo_blaster";
			break;
		default:
			return false;
	}
	out.Text( "{\n\"classname\" \"" );
	out.Text( pickupClass );
	out.Text( "\"\n\"name\" \"" );
	out.Text( namePrefix );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n" );
	if ( !WriteBehaviorNames( out, settings, runner.sourceEntity ) ||
		 !WritePickupTeam( out, settings, runner.sourceEntity ) ||
		 ( settings.entities && !settings.multiplayerArena &&
		   !WriteTargetString( out, *settings.entities, runner.sourceEntity, "spawnflags", "source_spawnflags" ) ) ) {
		return false;
	}
	if ( runner.targetName[ 0 ] != '\0' ) {
		if ( settings.entities && GiveOnlyItem( *settings.entities, runner.targetName ) ) {
			out.Text( "\"no_respawn\" \"1\"\n" );
		}
		out.Text( "\"source_targetname\" \"" );
		out.Text( runner.targetName );
		out.Text( "\"\n" );
	}
	int pickupFlags = runner.pickupSuspended ? 1 : 0;
	if ( settings.entities ) {
		bool  found;
		float flags = 0;
		if ( !settings.entities->Scalar( runner.sourceEntity, "spawnflags", flags, found ) || flags < 0 ||
			 flags > 65535 || flags != int( flags ) ||
			 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "target", "source_target" ) ||
			 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "classname", "source_classname" ) ) {
			return false;
		}
		pickupFlags |= int( flags );
	}
	WritePickupActivation( out, runner, pickupFlags );
	if ( quantityKey != NULL && runner.pickupCount > 0 ) {
		out.Text( "\"" );
		out.Text( quantityKey );
		out.Text( "\" \"" );
		out.Integer( runner.pickupCount );
		out.Text( "\"\n" );
	}
	if ( !out.SkillExclusions( runner.excludedSkills ) ) {
		return false;
	}
	WritePickupOrigin( out, runner );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WritePlantedBomb( mapWriter_t &out, mapReport_t &report, const mapScriptRunner_t &runner ) {
	if ( !runner.placedModel[ 0 ] || runner.modelFrames < 1 ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	out.Text( "{\n\"classname\" \"planted_bomb\"\n\"name\" \"q3_planted_bomb_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"model\" \"" );
	out.Text( runner.placedModel );
	out.Text( "\"\n\"model_frames\" \"" );
	out.Integer( runner.modelFrames );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"source_target\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n\"snd_run\" \"" );
	out.Text( runner.bombRunSound );
	out.Text( "\"\n\"snd_disarm\" \"" );
	out.Text( runner.breakableSound );
	out.Text( "\"\n\"forcevisible\" \"" );
	out.Integer( runner.forceVisible ? 1 : 0 );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteTripMine( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	out.Text( settings.academyScene ? "{\n\"classname\" \"academy_tripmine\"\n\"name\" \"q3_tripmine_"
									: "{\n\"classname\" \"base_tripmine\"\n\"name\" \"q3_tripmine_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"source_target\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n\"tripmine_start_on\" \"" );
	out.Integer( runner.tripMineStartOn ? 1 : 0 );
	out.Text( "\"\n\"source_spawnflags\" \"" );
	out.Integer( runner.tripMineFlags );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n\"source_delay\" \"" );
	out.Scalar( runner.delay );
	out.Text( "\"\n" );
	out.VectorKey( "tripmine_angles", runner.placedAngles );
	out.VectorKey( "origin", runner.origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteSecurityPanel( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"base_security_panel\"\n\"name\" \"q3_base_security_panel_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"security_key\" \"key" );
	out.Integer( runner.securityKey >= 2 ? runner.securityKey : 1 );
	if ( runner.securityKey >= 2 ) {
		out.Text( "\"\n\"security_inventory_name\" \"#str_" );
		out.Integer( 981107 + runner.securityKey );
	}
	out.Text( "\"\n\"source_target\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteLookPoint( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"info_map_marker\"\n\"name\" \"q3_look_point_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteCameraTrackCorner( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"info_map_marker\"\n\"name\" \"q3_camera_path_" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0\"\n\"camera_track_corner\" \"1\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"camera_track_next\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteReferenceTag( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner,
							   int runnerIndex ) {
	out.Text( "{\n\"classname\" \"" );
	out.Text( runner.cameraTag ? "func_cameraview" : "info_map_marker" );
	out.Text( "\"\n\"ref_tag_name\" \"" );
	out.Text( runner.targetName );
	// Keep the first public alias. Duplicate markers still need distinct native names.
	bool duplicate = false;
	for ( int prior = 0; prior < runnerIndex; ++prior ) {
		const mapScriptRunner_t &other = settings.scriptRunners[ prior ];
		if ( other.referenceTag && !other.tagOwner[ 0 ] && !idStr::Icmp( runner.targetName, other.targetName ) ) {
			duplicate = true;
			break;
		}
	}
	if ( duplicate && !runner.tagOwner[ 0 ] ) {
		out.Text( "\"\n\"name\" \"q3_ref_duplicate_" );
		out.Integer( runner.sourceEntity );
	} else if ( runner.tagOwner[ 0 ] ) {
		out.Text( "\"\n\"ownername\" \"" );
		out.Text( runner.tagOwner );
		out.Text( "\"\n\"name\" \"q3_ref_owned_" );
		out.Integer( runner.sourceEntity );
	} else {
		out.Text( "\"\n\"name\" \"q3_ref_tag_" );
		out.Text( runner.targetName );
	}
	out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0\"\n\"ref_tag\" \"1\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( runner.cameraTag ) {
		out.Text( "\"ignore_enemies\" \"1\"\n\"rotation\" \"" );
		for ( int i = 0; i < 9; ++i ) {
			if ( i > 0 ) {
				out.Text( " " );
			}
			out.Scalar( runner.cameraAxis[ i ] );
		}
		out.Text( "\"\n" );
	}
	out.Text( "}\n" );
	return true;
}

static bool WriteCombatPoint( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"info_map_marker\"\n\"name\" \"q3_combat_point_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"combat_point\" \"1\"\n\"spawnflags\" \"" );
	out.Integer( runner.combatPointFlags );
	out.Text( "\"\n" );
	if ( !WriteAcademyNodeTargets( out, settings, runner.sourceEntity ) ) {
		return false;
	}
	out.VectorKey( "origin", runner.origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteNavigationGoal( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"info_map_marker\"\n\"name\" \"q3_navgoal_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"navgoal_name\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"navgoal_half_width\" \"" );
	out.Integer( runner.navGoalSize );
	out.Text( "\"\n\"navgoal_radius\" \"" );
	out.Scalar( runner.navGoalRadius );
	out.Text( "\"\n\"navgoal_solid_ok\" \"" );
	out.Text( runner.navGoalSolidOK ? "1\"\n" : "0\"\n" );
	if ( !out.SkillExclusions( runner.excludedSkills ) ) {
		return false;
	}
	if ( settings.entities && runner.sourceEntity > 0 && runner.sourceEntity < settings.entities->Count( ) &&
		 !WriteNavigationKeys( out, *settings.entities, runner.sourceEntity ) ) {
		return false;
	}
	if ( !WriteAcademyNodeTargets( out, settings, runner.sourceEntity ) ) {
		return false;
	}
	out.VectorKey( "origin", runner.origin );
	out.Text( "}\n" );
	return true;
}

static bool WriteStaticFrameModel( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"func_static\"\n\"name\" \"q3_frame_model_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_script_targetname\" \"" );
	out.Text( runner.scriptTargetName );
	out.Text( "\"\n\"solid\" \"1\"\n\"shader_frames\" \"1\"\n\"anim_end\" \"" );
	out.Integer( runner.shaderEndFrame );
	out.Text( "\"\n\"model\" \"" );
	out.Text( runner.scriptedModel );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.staticFrameYaw );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.VectorKey( "mins", runner.scriptedModelBounds[ 0 ] );
	out.VectorKey( "maxs", runner.scriptedModelBounds[ 1 ] );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteAlternateModel( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"func_static\"\n\"name\" \"q3_model_toggle_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"solid\" \"0\"\n\"model\" \"" );
	out.Text( runner.scriptedModel );
	out.Text( "\"\n\"model_alternate\" \"" );
	out.Text( runner.alternateModel );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteScriptedModel( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"func_mover\"\n\"name\" \"q3_mover_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"scripted_mover\" \"1\"\n" );
	out.Text( runner.cinematicCrystal || runner.visualMover ? "\"solid\" \"0\"\n" : "\"solid\" \"1\"\n" );
	if ( runner.visualMover ) {
		out.Text( "\"nopush\" \"1\"\n\"cinematic\" \"1\"\n" );
	}
	out.Text( "\"model\" \"" );
	out.Text( runner.scriptedModel );
	out.Text( "\"\n\"source_script_targetname\" \"" );
	out.Text( runner.scriptTargetName );
	out.Text( "\"\n" );
	for ( int slot = 0; slot < 2; ++slot ) {
		if ( runner.scriptedModelParms[ slot ][ 0 ] != '\0' ) {
			out.Text( "\"source_parm" );
			out.Integer( slot + 1 );
			out.Text( "\" \"" );
			out.Text( runner.scriptedModelParms[ slot ] );
			out.Text( "\"\n" );
		}
	}
	if ( runner.cinematicCrystal ) {
		out.Text( "\"nopush\" \"1\"\n\"cinematic_crystal\" \"1\"\n\"angle\" \"" );
		out.Scalar( runner.cinematicCrystalYaw );
		out.Text( "\"\n" );
	}
	if ( settings.entities &&
		 ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, "ownername", "ownername" ) ||
		   !WriteTargetString( out, *settings.entities, runner.sourceEntity, "dmg", "dmg" ) ) ) {
		return false;
	}
	WriteMoverRoffs( out, runner );
	WriteNamedRoffs( out, runner );
	if ( !WriteBehaviorNames( out, settings, runner.sourceEntity ) ) {
		return false;
	}
	if ( !runner.crystalPod && !WriteScriptMoverPivot( out, settings, runner.sourceEntity, runner.origin ) ) {
		return false;
	}
	out.VectorKey( "origin", runner.origin );
	if ( runner.crystalPod ) {
		out.VectorKey( "source_origin", runner.origin );
		out.Text( "\"source_mover_speed\" \"15\"\n\"health\" \"20\"\n"
				  "\"mover_death_damage\" \"damage_crystal_pod\"\n" );
	}
	out.VectorKey( "mins", runner.scriptedModelBounds[ 0 ] );
	out.VectorKey( "maxs", runner.scriptedModelBounds[ 1 ] );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteShotSwitch( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"breakable\"\n\"name\" \"q3_shot_switch_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"breakable\" \"1\"\n\"bmodel\" \"1\"\n\"shot_switch\" \"1\"\n\"health\" \"1\"\n"
			  "\"source_target\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.VectorKey( "mins", runner.shotSwitchBounds[ 0 ] );
	out.VectorKey( "maxs", runner.shotSwitchBounds[ 1 ] );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteHiddenBreakable( mapWriter_t &out, mapReport_t &report, const mapScriptRunner_t &runner ) {
	if ( !runner.breakable || runner.breakableHealth != 0 || runner.breakableHeavy || runner.targetName[ 0 ] == '\0' ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	out.Text( "{\n\"classname\" \"breakable\"\n\"name\" \"q3_breakable_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	if ( !out.Text( "\"\n\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n\"KeepContents\" \"1\"\n"
					"\"breakable\" \"1\"\n\"health\" \"0\"\n}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteDestructibleModel( mapWriter_t &out, mapReport_t &report, const mapScriptRunner_t &runner ) {
	if ( runner.gasTank && runner.placedModel[ 0 ] == '\0' ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	out.Text( runner.gasTank ? "{\n\"classname\" \"gas_tank\"\n\"name\" \"q3_breakable_"
							 : "{\n\"classname\" \"breakable\"\n\"name\" \"q3_breakable_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"model\" \"" );
	out.Text( runner.gasTank ? runner.placedModel : runner.breakableModel );
	if ( runner.breakableWreck != NULL ) {
		out.Text( "\"\n\"broken_model\" \"" );
		out.Text( runner.breakableWreck );
	}
	if ( runner.gasTank ) {
		out.Text( "\"\n\"source_class\" \"misc_gas_tank\"\n\"splashRadius\" \"" );
		out.Integer( runner.gasRadius );
		out.Text( "\"\n\"splashDamage\" \"" );
		out.Integer( runner.gasDamage );
		out.Text( "\"\n\"fx_gas\" \"" );
		out.Text( runner.gasEffect );
		out.Text( "\"\n\"fx_flame\" \"" );
		out.Text( runner.gasFlame );
	}
	if ( runner.targetName[ 0 ] != '\0' ) {
		out.Text( "\"\n\"source_targetname\" \"" );
		out.Text( runner.targetName );
	}
	if ( runner.forceVisible ) {
		out.Text( "\"\n\"forcevisible\" \"1" );
	}
	out.Text( "\"\n\"solid\" \"1\"\n\"breakable\" \"1\"\n\"health\" \"" );
	out.Integer( runner.breakableHealth );
	out.Text( "\"\n\"breakable_splash\" \"" );
	out.Text( runner.breakableUsesAuthoredBounds || runner.gasTank ? "" : "damage_bridge_crate" );
	out.Text( "\"\n\"fx_break\" \"effects/explosions/surface/medium.fx" );
	out.Text( "\"\n\"source_target\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n\"snd_break\" \"" );
	out.Text( runner.breakableSound );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( runner.actorYaw );
	if ( runner.breakableUsesAuthoredBounds ) {
		out.Text( "\"\n\"shot_only\" \"1\"\n\"unlock_damage_on_use\" \"1\"\n" );
		out.VectorKey( "mins", runner.scriptedModelBounds[ 0 ] );
		out.VectorKey( "maxs", runner.scriptedModelBounds[ 1 ] );
	} else {
		out.Text( runner.gasTank ? "\"\n\"mins\" \"-4 -4 0\"\n\"maxs\" \"4 4 40\"\n"
								 : "\"\n\"mins\" \"-24 -24 0\"\n\"maxs\" \"24 24 64\"\n" );
	}
	out.VectorKey( "origin", runner.origin );
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteNavigationObstacle( const bspView_t &bsp, mapWriter_t &out, const mapSettings_t &settings,
									 mapReport_t &report, const mapScriptRunner_t &runner ) {
	bspModel_t model;
	if ( !bsp.ReadModel( runner.navigationObstacleModel, model ) || model.brushCount == 0 ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	out.Text( "{\n\"classname\" \"func_aas_obstacle\"\n\"name\" \"q3_navigation_obstacle_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"model\" \"q3_navigation_obstacle_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"start_on\" \"0\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n" );
	if ( !WriteCampaignBrushes( bsp, model, "textures/editor/aasobstacle", out, settings, report ) ||
		 !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteToggleActorClip( const bspView_t &bsp, mapWriter_t &out, const mapSettings_t &settings,
								  mapReport_t &report, const mapScriptRunner_t &runner ) {
	bspModel_t model;
	if ( runner.targetName[ 0 ] == '\0' || !bsp.ReadModel( runner.toggleActorClipModel, model ) ||
		 model.surfaceCount != 0 || model.brushCount <= 0 ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	out.Text( "{\n\"classname\" \"func_static\"\n\"name\" \"q3_usable_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"model\" \"q3_usable_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"solid\" \"0\"\n\"toggle_actor_clip\" \"1\"\n\"hide\" \"" );
	out.Text( runner.inactive ? "1\"\n" : "0\"\n" );
	char material[ 512 ];
	idStr::snPrintf( material, sizeof( material ), "%s/filtered_3", settings.materialPrefix );
	if ( !WriteCampaignBrushes( bsp, model, material, out, settings, report ) || !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WritePlatformAndRailFields( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
										mapReport_t &asteroidDeclarations, const mapScriptRunner_t &runner,
										const bspModel_t &model, bool editable, bool hasCollision ) {
	bool manual = false;
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( !WriteMoverKeys( out, settings, runner, manual ) ) {
		return false;
	}
	if ( runner.periodicMover && settings.multiplayerArena && settings.academyScene && settings.entities ) {
		const int			  index = runner.sourceEntity;
		const entityString_t *type	= settings.entities->Find( index, "classname" );
		if ( type && settings.entities->Equal( *type, "func_rotating" ) ) {
			if ( !WriteChunkKeys( out, *settings.entities, index ) ||
				 !WriteTargetString( out, *settings.entities, index, "delay", "delay" ) ||
				 !WriteTargetString( out, *settings.entities, index, "teamnodmg", "teamnodmg" ) ||
				 !WriteTargetString( out, *settings.entities, index, "showhealth", "showhealth" ) ) {
				return false;
			}
			WriteVolumeCues( out, settings, index );
		}
	}
	if ( runner.doorSoundSet ) {
		const char *const keys[] = { "snd_open", "snd_move", "snd_opened", "snd_close", "snd_closed" };
		const int		  cues[] = { 0, 1, 2, 0, 2 };
		for ( int j = 0; j < 5; ++j ) {
			out.Text( "\"" );
			out.Text( keys[ j ] );
			out.Text( "\" \"" );
			out.Text( runner.doorSounds[ cues[ j ] ] );
			out.Text( "\"\n" );
		}
	}
	if ( runner.periodicMover && settings.multiplayerArena && settings.academyScene && settings.entities &&
		 AsteroidTemplate( *settings.entities, runner ) &&
		 !WriteAsteroidDef( out, settings, runner, editable, hasCollision, report, asteroidDeclarations ) ) {
		return false;
	}
	if ( runner.railMover ) {
		out.VectorKey( "rail_mins", model.minimum );
		out.VectorKey( "rail_maxs", model.maximum );
	}
	out.Text( "\"q3_mover\" \"1" );
	return true;
}

static bool WriteScriptedMoverFields( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
									  const mapScriptRunner_t &runner ) {
	out.Text( runner.collisionOnlyMover ? "\"\n\"cinematic\" \"1\"\n" : "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( runner.inactive ) {
		out.Text( "\"hide\" \"1\"\n\"toggle_mover\" \"1\"\n" );
	}
	const char *callback = runner.Behavior( "mover_use_function" );
	if ( ( runner.moverUseCallback && !*callback ) ||
		 !WriteScriptMoverPivot( out, settings, runner.sourceEntity, runner.origin ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( *callback ) {
		out.Text( "\"mover_use_function\" \"" );
		out.Text( callback );
		out.Text( "\"\n\"source_use_script\" \"" );
		out.Text( runner.sourceScript );
		out.Text( "\"\n" );
	}
	if ( settings.entities &&
		 ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, "ownername", "ownername" ) ||
		   ( runner.staticBrush && !settings.multiplayerArena &&
			 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "linear", "alt_fire" ) ) ||
		   !WriteTargetString( out, *settings.entities, runner.sourceEntity, "dmg", "dmg" ) ) ) {
		return false;
	}
	if ( runner.scriptedRoffs.Num( ) > 0 ) {
		WriteMoverRoffs( out, runner );
	}
	out.Text( "\"scripted_mover\" \"1" );
	if ( runner.walkwayRoffBreak ) {
		out.Text( "\"\n\"roff_hall_break\" \"1" );
	}
	if ( runner.doorDamage > 0.0f ) {
		out.Text( "\"\n\"damage\" \"" );
		out.Scalar( runner.doorDamage );
		out.Text( "\"\n\"def_crush\" \"damage_tower_crush" );
	}
	if ( runner.doorSoundSet ) {
		const char *const keys[] = { "snd_move_start", "snd_move", "snd_stopped" };
		for ( int cue = 0; cue < 3; ++cue ) {
			out.Text( "\"\n\"" );
			out.Text( keys[ cue ] );
			out.Text( "\" \"" );
			out.Text( runner.doorSounds[ cue ] );
		}
	}
	if ( runner.hologram ) {
		out.Text( "\"\n\"nopush\" \"1\"\n\"cinematic\" \"1" );
	}
	return true;
}

static bool WriteSlidingDoorFields( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	bool manual = false;
	out.Text( "\"\n" );
	if ( !WriteMoverKeys( out, settings, runner, manual ) ) {
		return false;
	}
	out.Text( "\"unpadded_travel\" \"1" );
	// Academy touch doors keep moving while a scripted camera owns the view.
	if ( settings.academyScene ) {
		out.Text( "\"\n\"cinematic\" \"1" );
	}
	if ( runner.doorStartOpen ) {
		out.Text( "\"\n\"start_open\" \"1" );
	}
	out.Text( "\"\n\"movedir\" \"" );
	out.Scalar( runner.doorDirection );
	out.Text( "\"\n\"speed\" \"" );
	out.Scalar( runner.doorSpeed );
	out.Text( "\"\n\"lip\" \"" );
	out.Scalar( runner.doorLip );
	out.Text( "\"\n\"damage\" \"" );
	out.Scalar( runner.doorDamage );
	out.Text( "\"\n\"wait\" \"" );
	// Negative waits retire the use function even on toggle doors.
	out.Scalar( runner.wait );
	if ( runner.doorToggle ) {
		out.Text( "\"\n\"toggle\" \"1" );
	}
	out.Text( "\"\n\"locked\" \"" );
	out.Text( runner.doorLocked ? "2" : "0" );
	if ( runner.doorCrusher ) {
		out.Text( "\"\n\"crusher\" \"1" );
	}
	out.Text( "\"\n\"no_touch\" \"" );
	out.Text( ( !runner.doorLocked && ( manual || runner.targetName[ 0 ] != '\0' ) ) ? "1" : "0" );
	if ( runner.doorTeam[ 0 ] != '\0' ) {
		out.Text( "\"\n\"team\" \"" );
		out.Text( runner.doorTeam );
	}
	const char *const targetKeys[] = { "door_on_opening", "door_on_opened", "door_on_closed" };
	for ( int target = 0; target < 3; ++target ) {
		if ( runner.doorTargets[ target ][ 0 ] != '\0' ) {
			out.Text( "\"\n\"" );
			out.Text( targetKeys[ target ] );
			out.Text( "\" \"" );
			out.Text( runner.doorTargets[ target ] );
		}
	}
	if ( runner.doorSoundSet ) {
		const char *const keys[] = { "snd_open", "snd_close", "snd_move", "snd_opened", "snd_closed" };
		const int		  cues[] = { 0, 0, 1, 2, 2 };
		for ( int cue = 0; cue < 5; ++cue ) {
			out.Text( "\"\n\"" );
			out.Text( keys[ cue ] );
			out.Text( "\" \"" );
			out.Text( runner.doorSounds[ cues[ cue ] ] );
		}
	}
	return true;
}

static bool WriteBreakableBrushFields( const bspView_t &bsp, mapWriter_t &out, const mapSettings_t &settings,
									   mapReport_t &report, const mapScriptRunner_t &runner, const bspModel_t &model,
									   bool hasCollision, bool thinProxy ) {
	if ( !hasCollision && !thinProxy ) {
		out.Text( "\"\n\"noclipmodel\" \"1\"\n\"KeepContents\" \"1" );
	}
	out.Text( "\"\n\"breakable\" \"1\"\n\"health\" \"" );
	out.Integer( runner.breakableHealth );
	// DoImpact checks the source brush flags independently of collision proxies.
	if ( settings.entities && runner.sourceEntity >= 0 && runner.sourceEntity < settings.entities->Count( ) ) {
		float value = 0;
		bool  found = false;
		if ( settings.entities->Scalar( runner.sourceEntity, "spawnflags", value, found ) && found ) {
			out.Text( "\"\n\"q3_spawnflags\" \"" );
			out.Scalar( value );
		}
		if ( settings.entities->Scalar( runner.sourceEntity, "material", value, found ) && found ) {
			out.Text( "\"\n\"q3_material\" \"" );
			out.Scalar( value );
		}
		if ( runner.campaignBrush ) {
			out.Text( "\"\n" );
			WriteDebrisCues( out, settings, runner.sourceEntity );
			if ( !WriteBreakableCallbacks( out, settings.entities, runner ) ) {
				return false;
			}
			if ( runner.brushMotion ) {
				// Both g_spawn tables load "linear" into alt_fire. Keep the
				// original pivot even for world-space brushes at the origin.
				out.Text( "\"scripted_mover\" \"1\"\n" );
				if ( !WriteScriptMoverPivot( out, settings, runner.sourceEntity, runner.origin ) ||
					 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "linear", "alt_fire" ) ||
					 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "dmg", "dmg" ) ) {
					return false;
				}
			}
			const char *keys[] = { "NPC_targetname", "delay", "wait", "splashDamage", "splashRadius", "radius" };
			for ( const char *key : keys ) {
				if ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, key, key ) ) {
					return false;
				}
			}
			out.Text( "\"source_classname\" \"func_breakable" );
			if ( runner.triggerSound[ 0 ] ) {
				out.Text( "\"\n\"snd_explode\" \"" );
				out.Text( runner.triggerSound );
			}
			if ( runner.usableCallback ) {
				out.Text( settings.academyScene ? "\"\n\"function\" \"jk3::icarus_runner_"
												: "\"\n\"function\" \"icarus_runner_" );
				out.Integer( runner.sourceEntity );
			}
		}
		if ( runner.siegeBrush && !settings.academyScene ) {
			out.Text( "\"\n" );
			WriteDebrisCues( out, settings, runner.sourceEntity );
			out.Text( "\"source_classname\" \"func_breakable" );
		} else if ( runner.siegeBrush ) {
			out.Text( "\"\n" );
			// WriteSiegeHealing already writes all the receiver's media.
			if ( ( ( runner.actorUseFunction[ 0 ] || runner.actorPainFunction[ 0 ] ) &&
				   !WriteBreakableCallbacks( out, settings.entities, runner ) ) ||
				 !WriteSiegeHealing( out, settings, runner.sourceEntity ) ||
				 !WriteChunkKeys( out, *settings.entities, runner.sourceEntity ) ||
				 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "NPC_targetname",
									 "npc_targetname" ) ) {
				return false;
			}
			out.Text( "\"source_classname\" \"func_breakable" );
			const char *key = settings.entities->Find( runner.sourceEntity, "teamuser" ) ? "teamuser" : "alliedteam";
			if ( !settings.entities->Scalar( runner.sourceEntity, key, value, found ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			if ( found ) {
				out.Text( "\"\n\"alliedTeam\" \"" );
				out.Scalar( value );
			}
		}
	}
	if ( runner.siegeBrush ) {
		if ( runner.breakableSplashDamage > 0 ) {
			out.Text( "\"\n\"splashDamage\" \"" );
			out.Integer( runner.breakableSplashDamage );
			out.Text( "\"\n\"splashRadius\" \"" );
			out.Integer( runner.breakableSplashRadius );
			if ( runner.triggerSound[ 0 ] ) {
				out.Text( "\"\n\"snd_explode\" \"" );
				out.Text( runner.triggerSound );
			}
		}
		out.Text( "\"\n\"teamnodmg\" \"" );
		out.Integer( runner.teamNoDamage );
		out.Text( "\"\n\"teamowner\" \"" );
		out.Integer( runner.teamOwner );
		out.Text( "\"\n\"delay\" \"" );
		out.Scalar( runner.delay );
		out.Text( "\"\n\"wait\" \"" );
		out.Scalar( runner.wait );
		if ( runner.useNotBreak ) {
			out.Text( "\"\n\"use_not_break\" \"1" );
		}
		if ( runner.showHealth ) {
			out.Text( "\"\n\"showhealth\" \"1" );
		}
	}
	if ( runner.breakableSound[ 0 ] != '\0' ) {
		out.Text( "\"\n\"snd_break\" \"" );
		out.Text( runner.breakableSound );
	}
	out.Text( "\"\n\"source_target\" \"" );
	out.Text( runner.relayTarget );
	if ( runner.painTarget[ 0 ] != '\0' ) {
		out.Text( "\"\n\"paintarget\" \"" );
		out.Text( runner.painTarget );
	}
	if ( runner.breakableGrate ) {
		out.Text( "\"\n\"breakable_grate\" \"1" );
	}
	if ( runner.breakableSaberOnly ) {
		out.Text( "\"\n\"damage_filter\" \"saber" );
	}
	if ( runner.breakableHeavy ) {
		out.Text( "\"\n\"damage_filter\" \"heavy" );
		if ( !runner.breakableNoExplosion && !( runner.siegeBrush && settings.academyScene ) ) {
			out.Text( "\"\n\"fx_break\" \"effects/explosions/surface/medium.fx" );
		}
	} else if ( runner.breakableGlass ) {
		if ( runner.usableCallback ) {
			out.Text( settings.academyScene ? "\"\n\"function\" \"jk3::icarus_runner_"
											: "\"\n\"function\" \"icarus_runner_" );
			out.Integer( runner.sourceEntity );
		}
		if ( runner.inactive ) {
			out.Text( "\"\n\"inactive\" \"1" );
		}
		if ( runner.playerUseBrush ) {
			out.Text( "\"\n\"usable\" \"1\"\n\"player_use_brush\" \"1" );
		}
		if ( settings.multiplayerArena && settings.entities ) {
			out.Text( "\"\n" );
			if ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, "maxshards", "maxshards" ) ) {
				return false;
			}
			out.Text( "\"source_classname\" \"func_glass" );
		}
		out.Text( "\"\n" );
		if ( !WriteGlassFaces( out, bsp, model, runner, settings.multiplayerArena ) ) {
			return false;
		}
		out.Text( "\"breakable_glass\" \"1\"\n\"fx_break\" \"effects/ambient/glass_shatter.fx" );
	} else if ( runner.breakableThin ) {
		out.Text( "\"\n\"fx_break\" \"effects/jk2/bryar_impact.fx" );
	}
	return true;
}

static void WriteUsableBrushFields( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	out.Text( "\"\n\"hide\" \"" );
	out.Text( runner.inactive ? "1" : "0" );
	if ( !runner.worldBrush && runner.playerUseBrush ) {
		out.Text( "\"\n\"usable\" \"1\"\n\"player_use_brush\" \"1\"\n\"source_target\" \"" );
		out.Text( runner.relayTarget );
		if ( runner.wait > 0 ) {
			out.Text( "\"\n\"use_cooldown_ms\" \"" );
			out.Integer( int( runner.wait * 1000.0f + 0.5f ) );
		}
	}
	if ( runner.toggleBrushOutput ) {
		out.Text( "\"\n\"toggle_brush_output\" \"1\"\n\"source_target\" \"" );
		out.Text( runner.relayTarget );
	}
	if ( runner.securityDisplay ) {
		out.Text( "\"\n\"visibility_group\" \"kejim_security_display" );
	}
	if ( !runner.worldBrush && runner.shaderFrames ) {
		out.Text( "\"\n\"shader_frames\" \"1\"\n\"anim_end\" \"" );
		out.Integer( runner.shaderEndFrame );
		if ( runner.shaderEndFrame > 0 ) {
			out.Text( "\"\n\"shaderParm8\" \"1" );
		}
		if ( runner.usableCallback ) {
			out.Text( settings.academyScene ? "\"\n\"function\" \"jk3::icarus_runner_"
											: "\"\n\"function\" \"icarus_runner_" );
			out.Integer( runner.sourceEntity );
		}
		if ( runner.relayTarget[ 0 ] != '\0' ) {
			out.Text( "\"\n\"source_target\" \"" );
			out.Text( runner.relayTarget );
		}
	}
}

static void WriteWorldBrushFields( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	// Keep use semantics on scripted movers too. Their animator and origin
	// still belong to the native mover, independent of activation state.
	if ( !runner.scriptedMover && ( runner.origin[ 0 ] || runner.origin[ 1 ] || runner.origin[ 2 ] ) ) {
		out.Text( "\"\n" );
		out.VectorKey( "origin", runner.origin );
		out.Text( "\"source_classname\" \"" );
	} else {
		out.Text( "\"\n\"source_classname\" \"" );
	}
	out.Text( runner.wallBrush ? "func_wall" : runner.staticBrush ? "func_static" : "func_usable" );
	out.Text( "\"\n\"source_spawnflags\" \"" );
	out.Integer( runner.brushFlags );
	out.Text( "\"\n\"source_target\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n\"source_target2\" \"" );
	out.Text( runner.brushTarget2 );
	out.Text( "\"\n\"wait\" \"" );
	out.Scalar( runner.wait );
	out.Text( "\"\n\"delay\" \"" );
	out.Scalar( runner.delay );
	if ( runner.brushHealth ) {
		out.Text( "\"\n\"health\" \"" );
		out.Integer( runner.brushHealth );
	}
	if ( runner.painTarget[ 0 ] ) {
		out.Text( "\"\n\"paintarget\" \"" );
		out.Text( runner.painTarget );
	}
	// Usable owns the initial shader parameters. ICARUS also
	// needs the frame capability when it changes them later.
	if ( runner.shaderFrames ) {
		out.Text( "\"\n\"shader_frames\" \"1" );
	}
	if ( runner.shaderEndFrame ) {
		out.Text( "\"\n\"anim_end\" \"" );
		out.Integer( runner.shaderEndFrame );
	}
	if ( runner.usableCallback ) {
		// UseBrush and SET_USESCRIPT must agree on the key to clear.
		out.Text( runner.scriptedMover && !settings.multiplayerArena ? "\"\n\"mover_use_function\" \""
																	 : "\"\n\"function\" \"" );
		out.Text( settings.academyScene ? "jk3::icarus_runner_" : "icarus_runner_" );
		out.Integer( runner.sourceEntity );
	}
}

static bool WriteUsableModel( const bspView_t &bsp, mapWriter_t &out, const mapSettings_t &settings,
							  mapReport_t &report, mapReport_t &asteroidDeclarations, const mapScriptRunner_t &runner,
							  bool placedBrushMover ) {
	bspModel_t model;
	if ( settings.campaignModelStem == NULL || ( placedBrushMover && runner.placedModel[ 0 ] == '\0' ) ||
		 !bsp.ReadModel( runner.usableModel, model ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	const bool activationOnlyBreakable = runner.breakable && runner.breakableHealth == 0 && !runner.breakableHeavy;
	// CM_ModelContents includes patches independently of brushes. Require
	// real solid patch geometry for damageable campaign and Siege receivers.
	const bool editable		  = settings.entityTextureMatrix != NULL && !placedBrushMover;
	const bool campaign		  = runner.campaignBrush && !settings.multiplayerArena;
	const bool siege		  = runner.siegeBrush && settings.academyScene && settings.multiplayerArena;
	const bool patchBreakable = !model.brushCount && editable && settings.brushMaterials && ( campaign || siege ) &&
								runner.breakable && !activationOnlyBreakable;
	if ( model.brushCount == 0 && !runner.railMover && !runner.worldBrush && !runner.shaderFrames && !runner.hologram &&
		 !runner.breakableThin && !runner.projectileShield &&
		 !( ( activationOnlyBreakable || patchBreakable ) && model.surfaceCount > 0 ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	const char *spawn = "{\n\"classname\" \"func_static\"\n\"name\" \"q3_usable_";
	if ( runner.worldBrush ) {
		spawn = "{\n\"classname\" \"world_usable\"\n\"name\" \"q3_usable_";
	} else if ( runner.toggleFloor ) {
		spawn = "{\n\"classname\" \"toggle_floor\"\n\"aas_walkable\" \"1\"\n\"toggle_actor_clip\" "
				"\"1\"\n\"name\" \"q3_usable_";
	}
	if ( runner.platform ) {
		spawn = "{\n\"classname\" \"world_binary\"\n\"name\" \"q3_plat_";
	} else if ( runner.binaryButton ) {
		spawn = "{\n\"classname\" \"world_binary\"\n\"name\" \"q3_mover_";
	} else if ( runner.periodicMover ) {
		spawn = "{\n\"classname\" \"world_periodic\"\n\"name\" \"q3_mover_";
	} else if ( runner.railMover ) {
		spawn = "{\n\"classname\" \"rail_mover\"\n\"name\" \"q3_mover_";
	} else if ( runner.brushTrain ) {
		spawn = "{\n\"classname\" \"train\"\n\"name\" \"q3_mover_";
	} else if ( runner.slidingDoor ) {
		spawn = "{\n\"classname\" \"func_door\"\n\"name\" \"q3_door_";
	} else if ( runner.scriptedMover ) {
		spawn = "{\n\"classname\" \"func_mover\"\n\"name\" \"q3_mover_";
	} else if ( runner.breakableGlass ) {
		spawn = "{\n\"classname\" \"glass_pane\"\n\"name\" \"q3_breakable_";
	} else if ( runner.campaignBrush ) {
		spawn = "{\n\"classname\" \"campaign_brush\"\n\"name\" \"q3_breakable_";
	} else if ( runner.siegeBrush ) {
		spawn = "{\n\"classname\" \"siege_brush\"\n\"name\" \"q3_breakable_";
	} else if ( runner.breakable ) {
		spawn = "{\n\"classname\" \"breakable\"\n\"name\" \"q3_breakable_";
	}
	out.Text( spawn );
	out.Integer( runner.sourceEntity );
	const bool hasCollision = ( model.brushCount > 0 || patchBreakable ) && !runner.hologram;
	const bool thinProxy	= runner.breakableThin && !hasCollision;
	const bool shieldProxy	= runner.projectileShield && !hasCollision;
	WriteMoverModel( out, settings, runner, placedBrushMover, editable, hasCollision );
	out.Text( "\"\n\"solid\" \"" );
	out.Text( !runner.railMover && ( hasCollision || thinProxy || shieldProxy ) ? "1" : "0" );
	if ( runner.projectileShield && !shieldProxy ) {
		out.Text( "\"\n\"forcefield\" \"1" );
	}
	if ( thinProxy || shieldProxy ) {
		float minimum[ 3 ];
		float maximum[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			const float center = ( model.minimum[ axis ] + model.maximum[ axis ] ) * 0.5f;
			minimum[ axis ]	   = fminf( model.minimum[ axis ], center - 0.5f );
			maximum[ axis ]	   = fmaxf( model.maximum[ axis ], center + 0.5f );
		}
		out.Text( "\"\n" );
		out.VectorKey( "mins", minimum );
		out.VectorKey( "maxs", maximum );
		out.Text( thinProxy ? "\"breakable_thin\" \"1" : "\"forcefield\" \"1" );
	}
	if ( runner.platform || runner.binaryButton || runner.periodicMover || runner.brushTrain || runner.railMover ) {
		if ( !WritePlatformAndRailFields( out, settings, report, asteroidDeclarations, runner, model, editable,
										  hasCollision ) ) {
			return false;
		}
	} else if ( runner.scriptedMover ) {
		if ( !WriteScriptedMoverFields( out, settings, report, runner ) ) {
			return false;
		}
	} else if ( runner.slidingDoor ) {
		if ( !WriteSlidingDoorFields( out, settings, runner ) ) {
			return false;
		}
	} else if ( runner.breakable ) {
		if ( !WriteBreakableBrushFields( bsp, out, settings, report, runner, model, hasCollision, thinProxy ) ) {
			return false;
		}
	} else {
		WriteUsableBrushFields( out, settings, runner );
	}
	if ( runner.worldBrush ) {
		WriteWorldBrushFields( out, settings, runner );
	}
	out.Text( "\"\n\"source_targetname\" \"" );
	// Native mover teams receive the authored USE once through their master.
	out.Text( runner.doorTeamMember ? "" : runner.targetName );
	out.Text( "\"\n\"source_script_targetname\" \"" );
	out.Text( runner.scriptTargetName );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n" );
	if ( patchBreakable || ( campaign && ( runner.brushMotion || runner.namedRoffs.Num( ) ) ) ) {
		out.VectorKey( "origin", runner.origin );
	}
	WriteNamedRoffs( out, runner );
	if ( !WriteMoverAttachment( out, settings, runner ) ||
		 ( !runner.worldBrush && !WriteBehaviorNames( out, settings, runner.sourceEntity ) ) ||
		 ( runner.worldBrush && !WriteArenaScriptFields( out, settings, runner ) ) ) {
		return false;
	}
	if ( runner.forceVisible ) {
		out.Text( "\"forcevisible\" \"1\"\n" );
	}
	if ( runner.wallBrush ) {
		if ( settings.academyScene && !settings.multiplayerArena ) {
			out.Text( "\"KeepContents\" \"1\"\n" );
		}
		if ( runner.playerUseBrush ) {
			out.Text( "\"player_use_brush\" \"1\"\n" );
		}
		if ( !settings.multiplayerArena && !out.SkillExclusions( runner.brushFlags >> 8 ) ) {
			return false;
		}
	}
	out.Text( "\"bmodel\" \"1\"\n" );
	// CG_SetEntitySoundPosition uses the unrotated inline render bounds.
	// The native clip may be an external brush, a thin proxy or absent.
	float midpoint[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		midpoint[ axis ] = model.minimum[ axis ] + 0.5f * ( model.maximum[ axis ] - model.minimum[ axis ] );
	}
	out.VectorKey( "q3_sound_midpoint", midpoint );
	if ( runner.aimUse ) {
		out.Text( "\"aim_use\" \"1\"\n" );
	}
	if ( !WriteCampaignNumericParms( out, runner ) ||
		 ( ( settings.academyScene || settings.jk2Campaign ) && !settings.multiplayerArena && settings.entities &&
		   runner.worldBrush && runner.usableCallback &&
		   !WriteScriptParms( out, *settings.entities, runner.sourceEntity, runner.numericParmCount + 1 ) ) ) {
		return false;
	}
	if ( editable ) {
		const char *hiddenMaterial = hasCollision ? "textures/common/caulk" : "textures/common/nodraw";
		const bool	localPatches   = runner.scriptedMover || runner.brushMotion || runner.worldBrush ||
									 runner.namedRoffs.Num( ) || patchBreakable;
		if ( !WriteCampaignBrushes( bsp, model, hiddenMaterial, out, settings, report, runner.canonicalCoreShield,
									&runner ) ||
			 !WritePatchCollision( bsp, model, settings, report, out, localPatches ? runner.origin : NULL,
								   patchBreakable ) ) {
			return false;
		}
	}
	if ( !out.Text( "}\n" ) || !WriteMoverLight( out, settings, runner ) ) {
		return false;
	}
	if ( editable || !hasCollision || runner.collisionOnlyMover || runner.externalBrushClip ) {
		return true;
	}
	out.Text( "{\n\"classname\" \"func_static\"\n\"name\" \"q3_usable_clip_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"model\" \"q3_usable_clip_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0" );
	out.Text( "\"\n" );
	char material[ 512 ];
	idStr::snPrintf( material, sizeof( material ), "%s/opaque", settings.materialPrefix );
	if ( !WriteCampaignBrushes( bsp, model, material, out, settings, report, runner.canonicalCoreShield ) ||
		 !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteCinematicSkip( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"script_runner\"\n\"name\" \"q3_skip_runner_" );
	out.Integer( settings.academyScene ? runner.skipIndex : runner.sourceEntity );
	out.Text( "\"\n\"q3_source_parent_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( settings.academyScene ? "\"\n\"function\" \"jk3::icarus_skip_runner_"
									: "\"\n\"function\" \"icarus_skip_runner_" );
	out.Integer( settings.academyScene ? runner.skipIndex : runner.sourceEntity );
	out.Text( "\"\n\"source_script\" \"" );
	out.Text( runner.sourceScript );
	if ( !out.Text( "\"\n}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteMapTransition( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"post_exit\"\n\"name\" \"q3_exit_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( runner.scriptTargetName[ 0 ] ) {
		out.Text( "\"source_script_targetname\" \"" );
		out.Text( runner.scriptTargetName );
		out.Text( "\"\n" );
	}
	if ( !WriteBehaviorNames( out, settings, runner.sourceEntity ) ) {
		return false;
	}
	if ( runner.actorUseFunction[ 0 ] ) {
		out.Text( "\"function\" \"" );
		out.Text( runner.actorUseFunction );
		out.Text( "\"\n" );
	}
	out.Text( "\"nextMap\" \"" );
	out.Text( runner.nextMap );
	if ( runner.nextMap[ 0 ] != '+' && !runner.campaignBoundary && runner.exitSpawnTarget[ 0 ] ) {
		out.Text( "\"\n\"spawntarget\" \"" );
		out.Text( runner.exitSpawnTarget );
	}
	const char *keys[]	 = { "tier_storyinfo", "storyhead", "saber_menu", "weapon_menu", "spawnflags" };
	const char *values[] = { runner.tierStory, runner.storyHead, runner.saberMenu, runner.weaponMenu,
							 runner.exitFlags };
	for ( int field = 0; field < 5; ++field ) {
		if ( values[ field ][ 0 ] ) {
			out.Text( "\"\n\"" );
			out.Text( keys[ field ] );
			out.Text( "\" \"" );
			out.Text( values[ field ] );
		}
	}
	if ( runner.campaignBoundary ) {
		out.Text( "\"\n\"campaign_boundary\" \"1" );
	}
	if ( !out.Text( "\"\n}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteBeamTrain( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	if ( runner.beamTrainCount < 2 || runner.beamTrainCount > MAX_KEJIM_BEAM_TRAIN_CORNERS ) {
		return false;
	}
	out.Text( "{\n\"classname\" \"moving_beam_target\"\n\"name\" \"q3_beam_target_" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"train_count\" \"" );
	out.Integer( runner.beamTrainCount );
	out.Text( runner.beamTrainLoop ? "\"\n\"train_loop\" \"1\"\n" : "\"\n\"train_loop\" \"0\"\n" );
	out.Text( runner.beamTrainStartOn ? "\"train_start_on\" \"1\"\n" : "\"train_start_on\" \"0\"\n" );
	if ( runner.linearAimTrain ) {
		out.Text( "\"train_linear\" \"1\"\n" );
	}
	out.VectorKey( "origin", runner.origin );
	for ( int j = 0; j < runner.beamTrainCount; ++j ) {
		const mapBeamTrainCorner_t &corner = runner.beamTrainCorners[ j ];
		char						key[ 48 ];
		idStr::snPrintf( key, sizeof( key ), "train_corner_%d", j );
		out.VectorKey( key, corner.origin );
		idStr::snPrintf( key, sizeof( key ), "\"train_speed_%d\" \"", j );
		out.Text( key );
		out.Scalar( corner.speed );
		out.Text( "\"\n" );
		if ( corner.fire[ 0 ] != '\0' ) {
			idStr::snPrintf( key, sizeof( key ), "\"train_fire_%d\" \"", j );
			out.Text( key );
			out.Text( corner.fire );
			out.Text( "\"\n" );
		}
		if ( corner.wait != 0 ) {
			idStr::snPrintf( key, sizeof( key ), "\"train_wait_%d\" \"", j );
			out.Text( key );
			out.Scalar( corner.wait );
			out.Text( "\"\n" );
		}
		if ( corner.flags != 0 ) {
			idStr::snPrintf( key, sizeof( key ), "\"train_flags_%d\" \"", j );
			out.Text( key );
			out.Scalar( corner.flags );
			out.Text( "\"\n" );
		}
	}
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteWalkwayTrail( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"post_hall_trail\"\n\"name\" \"q3_hall_trail_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	out.VectorKey( "trail_aim", runner.walkwayTrailAim );
	if ( runner.walkwayTrailEffect != NULL ) {
		out.Text( "\"fx_trail_pulse\" \"" );
		out.Text( runner.walkwayTrailEffect );
		out.Text( "\"\n" );
	}
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteFixedBeam( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "{\n\"classname\" \"fixed_beam\"\n\"name\" \"q3_fixed_beam_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"beam_damage\" \"" );
	out.Integer( runner.fixedBeamDamage );
	out.Text( "\"\n\"beam_wait_ms\" \"" );
	out.Integer( runner.fixedBeamWait );
	out.Text( "\"\n\"beam_random_ms\" \"" );
	out.Integer( runner.fixedBeamRandom );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( runner.movingBeamTarget[ 0 ] == '\0' ) {
		out.VectorKey( "beam_endpoint", runner.fixedBeamEndpoint );
	} else {
		out.Text( "\"beam_target_alias\" \"" );
		out.Text( runner.movingBeamTarget );
		out.Text( "\"\n" );
	}
	if ( !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteSecret( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	if ( settings.multiplayerArena ) {
		return true;
	}
	out.Text( "{\n\"classname\" \"secret\"\n\"name\" \"q3_secret_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"total_secrets\" \"" );
	out.Integer( runner.count );
	out.Text( "\"\n\"snd_secret\" \"" );
	out.Text( runner.triggerSound );
	out.Text( "\"\n" );
	out.VectorKey( "origin", runner.origin );
	if ( !out.SkillExclusions( runner.excludedSkills ) || !out.Text( "}\n" ) ) {
		return false;
	}
	return true;
}

static bool WriteRelayOrScriptRunner( mapWriter_t &out, const mapSettings_t &settings,
									  const mapScriptRunner_t &runner ) {
	const bool relay = runner.counter || runner.checkpoint || runner.relayTarget[ 0 ] != '\0';
	out.Text( relay ? "{\n\"classname\" \"relay\"\n\"name\" \"q3_relay_"
					: "{\n\"classname\" \"script_runner\"\n\"name\" \"q3_runner_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	if ( relay ) {
		out.Text( "\"\n\"source_target\" \"" );
		out.Text( runner.relayTarget );
		if ( runner.counter ) {
			out.Text( "\"\n\"counter_remaining\" \"" );
			out.Integer( runner.count );
			out.Text( "\"\n\"counter_target2\" \"" );
			out.Text( runner.counterTarget2 );
		}
		if ( runner.checkpoint ) {
			out.Text( "\"\n\"checkpoint\" \"1" );
		}
		if ( runner.changesActiveState ) {
			out.Text( runner.activeState ? "\"\n\"set_active\" \"1" : "\"\n\"set_active\" \"0" );
		}
	}
	const bool emptyUse =
		( settings.jk2Campaign || ( runner.arenaRunner && runner.arenaSpawn ) ) && !runner.sourceScript[ 0 ];
	if ( ( !relay && !emptyUse ) || runner.relayCallback ) {
		out.Text( settings.academyScene ? "\"\n\"function\" \"jk3::icarus_runner_"
										: "\"\n\"function\" \"icarus_runner_" );
		out.Integer( runner.sourceEntity );
		if ( !relay && runner.sourceScript[ 0 ] != '\0' ) {
			out.Text( "\"\n\"source_script\" \"" );
			out.Text( runner.sourceScript );
		}
	}
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"source_script_targetname\" \"" );
	out.Text( runner.scriptTargetName );
	out.Text( "\"\n\"count\" \"" );
	out.Integer( runner.count );
	out.Text( "\"\n\"delay\" \"" );
	out.Scalar( runner.delay );
	out.Text( "\"\n\"wait\" \"" );
	out.Scalar( runner.wait );
	out.Text( "\"\n" );
	out.Text( runner.inactive ? "\"inactive\" \"1\"\n" : "" );
	if ( runner.counter && settings.entities &&
		 ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, "spawnflags", "source_spawnflags" ) ||
		   !WriteTargetString( out, *settings.entities, runner.sourceEntity, "bounceCount", "bounceCount" ) ) ) {
		return false;
	}
	out.Text( runner.runOnActivator ? "\"run_on_activator\" \"1\"\n" : "" );
	if ( runner.excludedSkills != 0 ) {
		out.Text( "\"spawn_excluded_skills\" \"" );
		out.Integer( runner.excludedSkills );
		out.Text( "\"\n" );
	}
	if ( !WriteArenaScriptFields( out, settings, runner ) || !WriteCampaignNumericParms( out, runner ) ) {
		return false;
	}
	if ( ( settings.academyScene || settings.jk2Campaign ) && !settings.multiplayerArena && settings.entities &&
		 !runner.worldSpawn && !runner.cinematicSkip && runner.sourceScript[ 0 ] &&
		 !WriteScriptParms( out, *settings.entities, runner.sourceEntity, runner.numericParmCount + 1 ) ) {
		return false;
	}
	if ( runner.worldSpawn ) {
		// This runner has no spatial origin and must not seed a BSP flood.
		out.Text( "\"world_spawn\" \"1\"\n" );
	} else {
		out.VectorKey( "origin", runner.origin );
	}
	out.Text( "}\n" );
	return true;
}

static bool WriteMapRunner( const bspView_t &bsp, mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
							mapReport_t &asteroidDeclarations, int runnerIndex, const formationSlots_t *slots ) {
	const mapScriptRunner_t &runner = settings.scriptRunners[ runnerIndex ];
	if ( runner.worldTarget ) {
		return true;
	}
	if ( runner.siegeItem ) {
		return WriteSiegeItem( out, settings, report, runner );
	}
	if ( runner.siegeTarget ) {
		return WriteSiegeTarget( out, settings, report, runner );
	}
	if ( runner.aimPropModel > 0 ) {
		return WriteAimProp( bsp, out, report, runner );
	}
	if ( runner.mouseSpawner ) {
		return WriteMouseSpawner( out, settings, report, runner );
	}
	if ( runner.faller ) {
		return WriteFaller( out, runner );
	}
	if ( !settings.multiplayerArena && ( runner.actorSpawnDef[ 0 ] || runner.actorKind != MAP_ACTOR_NONE ) ) {
		++report.encounters[ EncounterDecision( settings, runner ) ];
	}
	if ( runner.actorSpawnDef[ 0 ] != '\0' ) {
		return WriteActorSpawner( out, settings, report, runner, slots );
	}
	if ( runner.actorKind != MAP_ACTOR_NONE ) {
		return WriteCampaignActor( out, settings, report, runner, slots );
	}
	if ( runner.cockpitSound[ 0 ] != '\0' ) {
		return WriteCockpitSound( out, runner );
	}
	if ( runner.securityKeyRelease ) {
		return WriteSecurityKeyRelease( out, runner );
	}
	if ( runner.securityCamera ) {
		return WriteSecurityCamera( out, settings, runner );
	}
	if ( runner.campaignPickup ) {
		return WriteCampaignPickup( out, settings, runner );
	}
	if ( runner.floorStation != MAP_FLOOR_STATION_NONE && runner.sourceModelClass[ 0 ] ) {
		if ( !WriteStation( out, settings, runner ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		return true;
	}
	if ( runner.cargo || runner.sourceModelClass[ 0 ] ) {
		if ( !WriteBreakableModel( out, settings, runner ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		return true;
	}
	if ( runner.railTrack || runner.railLane ) {
		return WriteRailMarker( bsp, out, settings, runner );
	}
	if ( runner.maglock ) {
		return WriteMaglock( out, settings, report, runner );
	}
	const bool placedBrushMover = runner.placedSource[ 0 ] != '\0' && runner.scriptedMover && runner.usableModel > 0;
	if ( runner.placedSource[ 0 ] != '\0' && !runner.gasTank && !runner.plantedBomb && !placedBrushMover ) {
		return WritePlacedModel( out, settings, report, runner );
	}
	if ( runner.floorStation != MAP_FLOOR_STATION_NONE ) {
		return WriteFloorStation( out, runner );
	}
	if ( runner.arsenalPickupSlot != 0 ) {
		return WriteArsenalPickup( out, settings, report, runner );
	}
	if ( runner.pickupKind != MAP_PICKUP_NONE ) {
		return WriteItemPickup( out, settings, runner );
	}
	if ( runner.omitHazard ) {
		return true;
	}
	if ( runner.plantedBomb ) {
		return WritePlantedBomb( out, report, runner );
	}
	if ( runner.tripMine ) {
		return WriteTripMine( out, settings, runner );
	}
	if ( runner.baseSecurityPanel ) {
		return WriteSecurityPanel( out, runner );
	}
	if ( runner.lookPoint ) {
		return WriteLookPoint( out, runner );
	}
	if ( runner.cameraTrackCorner ) {
		return WriteCameraTrackCorner( out, runner );
	}
	if ( runner.referenceTag ) {
		return WriteReferenceTag( out, settings, runner, runnerIndex );
	}
	if ( runner.combatPoint ) {
		return WriteCombatPoint( out, settings, runner );
	}
	if ( runner.navGoalSize > 0 ) {
		return WriteNavigationGoal( out, settings, runner );
	}
	if ( runner.locationName[ 0 ] != '\0' ) {
		if ( !WriteCampaignLocation( bsp, out, settings, report, runner ) ) {
			return false;
		}
		return true;
	}
	if ( runner.staticFrameModel ) {
		return WriteStaticFrameModel( out, runner );
	}
	if ( runner.alternateModel[ 0 ] != '\0' ) {
		return WriteAlternateModel( out, runner );
	}
	if ( runner.scriptedMover && runner.scriptedModel[ 0 ] != '\0' ) {
		return WriteScriptedModel( out, settings, runner );
	}
	if ( runner.shotSwitch ) {
		return WriteShotSwitch( out, runner );
	}
	if ( runner.noDrawBreakable ) {
		return WriteHiddenBreakable( out, report, runner );
	}
	if ( runner.breakableModel[ 0 ] != '\0' || runner.gasTank ) {
		return WriteDestructibleModel( out, report, runner );
	}
	if ( runner.navigationObstacleModel > 0 ) {
		return WriteNavigationObstacle( bsp, out, settings, report, runner );
	}
	if ( runner.toggleActorClipModel > 0 ) {
		return WriteToggleActorClip( bsp, out, settings, report, runner );
	}
	if ( runner.usableModel > 0 ) {
		return WriteUsableModel( bsp, out, settings, report, asteroidDeclarations, runner, placedBrushMover );
	}
	if ( runner.cinematicSkip ) {
		return WriteCinematicSkip( out, settings, runner );
	}
	if ( runner.nextMap[ 0 ] != '\0' ) {
		return WriteMapTransition( out, settings, runner );
	}
	if ( runner.beamTrainCount != 0 ) {
		return WriteBeamTrain( out, runner );
	}
	if ( runner.walkwayTrail ) {
		return WriteWalkwayTrail( out, runner );
	}
	if ( runner.fixedBeam ) {
		return WriteFixedBeam( out, runner );
	}
	if ( runner.secret ) {
		return WriteSecret( out, settings, runner );
	}
	if ( runner.triggerModel > 0 ) {
		return WriteCampaignTrigger( bsp, runner, out, settings, report );
	}
	return WriteRelayOrScriptRunner( out, settings, runner );
}

static bool WriteBehaviorPrograms( mapWriter_t &out, const idDict &programs, bool academy ) {
	// Literal callbacks and loops are linked directly. Computed names can
	// only select an exported entry from their own path namespace.
	if ( !programs.FindKey( "__dynamic" ) ) {
		return true;
	}
	const char	*prefix = academy ? "jk3::icarus_" : "icarus_";
	const size_t length = strlen( prefix );
	for ( int i = 0; i < programs.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry	   = programs.GetKeyVal( i );
		const char		 *path	   = entry->GetKey( );
		const char		 *function = entry->GetValue( );
		if ( !idStr::Icmp( path, "__dynamic" ) ) {
			continue;
		}
		char canonical[ 512 ];
		if ( !idStr::Icmpn( path, "sound/", 6 ) ) {
			if ( !SafePath( path ) || !SafePath( function ) || strlen( path ) >= 128 || strlen( function ) >= 128 ||
				 idStr::Icmpn( function, academy ? "sound/jk3/" : "sound/jk2/", 10 ) ) {
				return false;
			}
		} else if ( !CanonicalIcarusPath( path, canonical ) || strcmp( path, canonical ) ||
					strlen( function ) <= length || memcmp( function, prefix, length ) ||
					strlen( function + length ) > 80 ||
					function[ length + strspn( function + length,
											   "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_" ) ] ) {
			return false;
		}
		if ( !out.Text( "\"scriptBinding_" ) || !out.Text( path ) || !out.Text( "\" \"" ) || !out.Text( function ) ||
			 !out.Text( "\"\n" ) ) {
			return false;
		}
	}
	return true;
}

// R_LoadFogs selects the last global entry. Earlier global entries and
// local brush volumes keep the original fog material even during zoom.
static int RangedFogIndex( const mapSettings_t &settings ) {
	if ( settings.academyScene ) {
		for ( int i = settings.fogCount - 1; i >= 0; --i ) {
			if ( settings.fogs[ i ].global ) {
				return i;
			}
		}
	}
	return -1;
}

static bool WriteMapWorldspawn( const bspView_t &bsp, const bspModel_t &model, int modelIndex, mapWriter_t &out,
								const mapSettings_t &settings, mapReport_t &report ) {
	out.Text( "Version 3\n{\n\"classname\" \"worldspawn\"\n" );
	if ( modelIndex == 0 && settings.behaviorPrograms &&
		 !WriteBehaviorPrograms( out, *settings.behaviorPrograms, settings.academyScene ) ) {
		if ( report.error == MAP_OK ) {
			report.error = MAP_BAD_INPUT;
		}
		return false;
	}
	if ( settings.arenaRoffs ) {
		for ( int i = 0; i < settings.arenaRoffs->Num( ); ++i ) {
			WriteRoffTrack( out, ( *settings.arenaRoffs )[ i ], i, true );
		}
	}
	if ( modelIndex == 0 && settings.entities ) {
		if ( settings.multiplayerArena && settings.academyScene ) {
			// Academy cgame reads these overrides from the first entity before
			// spawning the rest of the client scene. Keep fogstart independent
			// of the BSP's local and global fog volumes.
			if ( !WriteTargetString( out, *settings.entities, 0, "fogstart", "fogstart" ) ||
				 !WriteTargetString( out, *settings.entities, 0, "radarrange", "radarrange" ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			// Opt in only when the converter linked an arena callback.
			// An unrelated script beside an ordinary arena must never be loaded.
			// NPC callbacks link directly without creating script runner entities.
			bool linked = settings.behaviorPrograms && settings.behaviorPrograms->GetNumKeyVals( ) > 0;
			for ( int i = 0; !linked && i < settings.scriptRunnerCount; ++i ) {
				const mapScriptRunner_t &runner = settings.scriptRunners[ i ];
				if ( runner.worldSpawn || runner.arenaSpawn || runner.arenaRunner || runner.triggerCallback ||
					 ( runner.worldTarget && runner.relayCallback ) ||
					 ( runner.siegeTarget && runner.changesActiveState && runner.relayCallback ) ||
					 ( runner.worldBrush && runner.usableCallback ) ) {
					linked = true;
				}
			}
			if ( linked ) {
				out.Text( "\"arena_script\" \"1\"\n" );
			}
		}
		if ( !settings.multiplayerArena && settings.objectImpactRoot && settings.objectImpactRoot[ 0 ] ) {
			if ( !SafePath( settings.objectImpactRoot ) ||
				 ( settings.academyScene && ( !settings.assetNamespace || !SafePath( settings.assetNamespace ) ) ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			const char *const keys[][ 2 ] = {
				{ "snd_object_hit", "hit" },		 { "snd_object_break", "break" },
				{ "snd_object_hurt", "hurt" },		 { "snd_object_hit_heavy", "heavy" },
				{ "fx_kick_impact", "kick_impact" }, { "fx_kick_impact_silent", "kick_impact_silent" } };
			for ( int i = 0; i < 6; ++i ) {
				if ( ( i == 2 && !settings.objectHurt ) || ( i >= 3 && !settings.academyScene ) ) {
					continue;
				}
				out.Text( "\"" );
				out.Text( keys[ i ][ 0 ] );
				out.Text( i < 4 ? "\" \"sound/" : "\" \"effects/" );
				out.Text( i < 4 ? settings.objectImpactRoot : settings.assetNamespace );
				if ( i >= 4 ) {
					out.Text( "/melee" );
				}
				out.Text( "/" );
				out.Text( keys[ i ][ 1 ] );
				out.Text( "\"\n" );
			}
		}
		// Campaign rain alternates only the global volume's color.
		if ( settings.academyScene && !settings.multiplayerArena ) {
			if ( !WriteTargetString( out, *settings.entities, 0, "linFogStart", "linFogStart" ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			const int index = RangedFogIndex( settings );
			if ( index >= 0 ) {
				out.Text( "\"global_fog\" \"q3_fog_" );
				out.Integer( settings.fogs[ index ].sourceFog );
				out.Text( "\"\n" );
			}
		}
		if ( ( settings.multiplayerArena && !WriteSpectatorStart( out, *settings.entities ) ) ||
			 ( !settings.multiplayerArena && !WriteInterestPoints( out, *settings.entities ) ) ||
			 !WriteWorldLightStyles( out, *settings.entities ) || !WriteWeather( out, bsp, settings ) ||
			 !WriteWeatherMarkers( out, bsp, model, settings ) ) {
			if ( report.error == MAP_OK ) {
				report.error = MAP_BAD_INPUT;
			}
			return false;
		}
	}
	return true;
}

static void WriteArenaWorldKeys( int modelIndex, mapWriter_t &out, const mapSettings_t &settings ) {
	if ( settings.multiplayerArena ) {
		if ( modelIndex == 0 && settings.remaps ) {
			for ( int i = 0; i < settings.remaps->Num( ); ++i ) {
				const mapRemap_t &row = ( *settings.remaps )[ i ];
				out.Text( "\"remap_" );
				out.Integer( row.sourceEntity );
				out.Text( "\" \"" );
				out.Text( row.value );
				out.Text( "\"\n" );
			}
		}
		if ( settings.academyScene && settings.campaignModelStem && *settings.campaignModelStem &&
			 settings.assetNamespace ) {
			// A class loadout can deploy an E-Web even on a map without pickups.
			TurretKey( out, settings, "def_eweb", "", "_eweb", "_binding" );
		}
		if ( settings.botLevelFlags >= 0 ) {
			out.Text( "\"bot_levelFlags\" \"" );
			out.Integer( settings.botLevelFlags );
			out.Text( "\"\n" );
		}
		out.Text( settings.academyScene ? "\"title\" \"jk3\"\n" : "\"title\" \"jk2\"\n" );
	}
}

static bool WriteMapLevelKeys( int modelIndex, mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	out.Text( "\"q3_source_model\" \"" );
	out.Integer( modelIndex );
	out.Text( "\"\n" );
	if ( settings.nativeSurfaces != NULL ) {
		out.Text( "\"q3_brush_world\" \"1\"\n" );
	}
	if ( !settings.multiplayerArena && ( settings.jk2Campaign || settings.jk2TavionDuel || settings.academyScene ) ) {
		if ( modelIndex == 0 && settings.academyScene && settings.entities &&
			 ( !WriteTargetString( out, *settings.entities, 0, "clearstats", "clearstats" ) ||
			   !WriteTargetString( out, *settings.entities, 0, "tier_storyinfo", "tier_storyinfo" ) ) ) {
			return false;
		}
		out.Text( settings.academyScene ? "\"title\" \"jk3\"\n\"player\" \"player_jaden\"\n" : "\"title\" \"jk2\"\n" );
	}
	WriteAmbientSets( out, settings, modelIndex );
	WriteTeleportMedia( out, settings, modelIndex );
	WriteSiegeSupport( out, settings, modelIndex );
	if ( !WriteDistanceCull( out, settings, modelIndex ) || !WriteLevelMusic( out, settings, modelIndex ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( settings.multiplayerArena || settings.jk2Campaign || settings.jk2TavionDuel || settings.academyScene ) {
		float gravity = 0.0f;
		bool  found	  = false;
		if ( settings.entities != NULL && !settings.entities->Scalar( 0, "gravity", gravity, found ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		if ( found ) {
			out.Text( "\"gravity\" \"" );
			out.Scalar( gravity );
			out.Text( "\"\n" );
		}
		if ( settings.multiplayerArena && settings.entities ) {
			const char *const switches[] = { "enableDust", "enableBreath" };
			for ( const char *key : switches ) {
				float value = 0.0f;
				if ( !settings.entities->Scalar( 0, key, value, found ) ) {
					report.error = MAP_BAD_INPUT;
					return false;
				}
				if ( found ) {
					out.Text( "\"" );
					out.Text( key );
					out.Text( "\" \"" );
					out.Scalar( value );
					out.Text( "\"\n" );
				}
			}
		}
		if ( !settings.multiplayerArena && settings.jk2PlayerDefinition != NULL ) {
			out.Text( "\"player\" \"" );
			out.Text( settings.jk2PlayerDefinition );
			out.Text( "\"\n" );
		}
	}
	return true;
}

// Raven adds collision prisms for triangles in baked map models. They have
// no linked draw face and do not partition the source BSP. Treating them
// as sealing walls fills the air under rock overhangs and cuts terrain.
// Keep the solid hull, including its original surface response.
static bool ModelCollisionPrism( const collisionHull_t &hull, const idList<unsigned char> &splitters,
								 const idList<unsigned char> &triangleShaders ) {
	if ( !splitters.Num( ) )
		return false;
	int					   faces = 0;
	const collisionSide_t *triangle[ 5 ];
	for ( int i = 0; i < hull.sides.Num( ); ++i ) {
		const collisionSide_t &side = hull.sides[ i ];
		if ( side.compilerBevel )
			continue;
		if ( side.source.surface > 0 || faces == 5 || side.source.shader < 0 ||
			 side.source.shader >= triangleShaders.Num( ) || !triangleShaders[ side.source.shader ] ||
			 ( faces && side.source.shader != triangle[ 0 ]->source.shader ) )
			return false;
		triangle[ faces++ ] = &side;
	}
	if ( faces != 5 )
		return false;
	// Q3Map2's model clipper extrudes a triangle one unit along its
	// normal. An axial edge may coincide with an unrelated BSP partition.
	for ( int i = 0; i < faces; ++i ) {
		const bspPlane_t &a = triangle[ i ]->plane;
		for ( int j = 0; j < i; ++j ) {
			const bspPlane_t &b = triangle[ j ]->plane;
			if ( a.normal[ 0 ] == -b.normal[ 0 ] && a.normal[ 1 ] == -b.normal[ 1 ] &&
				 a.normal[ 2 ] == -b.normal[ 2 ] && fabsf( a.distance + b.distance - 1.0f ) <= 0.001f &&
				 !splitters[ triangle[ i ]->source.plane / 2 ] && !splitters[ triangle[ j ]->source.plane / 2 ] )
				return true;
		}
	}
	return false;
}

static bool WriteMapGeometry( const bspView_t &bsp, const bspModel_t &model, int modelIndex, mapWriter_t &out,
							  const mapSettings_t &settings, mapReport_t &report, size_t overhead ) {
	idList<int>		nonBlockingBrushes;
	idList<int>		noDropBrushes;
	idList<unsigned char> splitters, triangleShaders;
	if ( modelIndex == 0 && settings.brushMaterials && bsp.RecordCount( LUMP_NODES ) > 0 ) {
		const int numPlanes = bsp.RecordCount( LUMP_PLANES );
		const int pairs		= ( numPlanes + 1 ) / 2;
		overhead += pairs + bsp.RecordCount( LUMP_SHADERS );
		if ( settings.geometry.limits.memoryLimit < overhead + uint64_t( bsp.FileBytes( ) ) ) {
			report.error		  = MAP_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_MEMORY_LIMIT;
			return false;
		}
		// Model skins can use world textures. Identify their draw geometry
		// from the BSP rather than guessing from the shader directory.
		triangleShaders.SetNum( bsp.RecordCount( LUMP_SHADERS ) );
		for ( int i = 0; i < triangleShaders.Num( ); ++i )
			triangleShaders[ i ] = 0;
		for ( int i = 0; i < model.surfaceCount; ++i ) {
			bspSurface_t surface;
			if ( !bsp.ReadSurface( model.firstSurface + i, surface ) || surface.shader < 0 ||
				 surface.shader >= triangleShaders.Num( ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			if ( surface.type == MST_TRIANGLE_SOUP )
				triangleShaders[ surface.shader ] = 1;
			// Q3Map2 can also flatten a model part into a planar draw.
			// Match the model classification used by SelectCompiledFaces.
			// The prism still needs five unlinked sides and neither cap
			// may be a structural partition in Raven's BSP.
			if ( surface.type == MST_PLANAR && surface.indexCount >= 3 && !triangleShaders[ surface.shader ] ) {
				bspShader_t shader;
				if ( !bsp.ReadShader( surface.shader, shader ) ) {
					report.error = MAP_BAD_INPUT;
					return false;
				}
				if ( !idStr::Icmpn( shader.name, "models/", 7 ) )
					triangleShaders[ surface.shader ] = 1;
			}
		}
		splitters.SetNum( pairs );
		for ( int i = 0; i < pairs; ++i )
			splitters[ i ] = 0;
		for ( int i = 0; i < bsp.RecordCount( LUMP_NODES ); ++i ) {
			bspNode_t node;
			if ( !bsp.ReadNode( i, node ) || node.plane < 0 || node.plane >= numPlanes ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			splitters[ node.plane / 2 ] = 1;
		}
	}
	collisionHull_t hull;
	for ( int i = 0; i < model.brushCount; ++i ) {
		geometrySettings_t geometry = settings.geometry;
		geometry.limits.memoryLimit -= overhead;
		geometry.limits.maximumReferences -= report.references;
		if ( !DecodeBrush( bsp, model.firstBrush + i, geometry, hull, report.geometry ) ) {
			report.error = MAP_GEOMETRY_ERROR;
			return false;
		}
		report.references += report.geometry.referencesProcessed;
		if ( report.geometry.requiredBytes + overhead > report.peakMemoryBytes ) {
			report.peakMemoryBytes = report.geometry.requiredBytes + overhead;
		}
		out.Text( "// source brush " );
		out.Integer( hull.sourceBrush );
		out.Text( "\n" );
		if ( modelIndex == 0 && ( hull.shader.contents & raven::CONTENTS_NODROP ) != 0 ) {
			noDropBrushes.Append( hull.sourceBrush );
		}
		int portalCap = -1;
		if ( hull.areaPortal ) {
			++report.sourceAreaPortals;
			if ( modelIndex != 0 ) {
				continue;
			}
			float thickness = 1e30f;
			for ( int a = 0; a < hull.sides.Num( ); ++a ) {
				if ( !Poll( settings, report ) ) {
					return false;
				}
				const bspPlane_t &first = hull.sides[ a ].plane;
				for ( int b = a + 1; b < hull.sides.Num( ); ++b ) {
					if ( report.references >= settings.geometry.limits.maximumReferences ) {
						report.error		  = MAP_GEOMETRY_ERROR;
						report.geometry.error = GEOMETRY_WORK_LIMIT;
						return false;
					}
					++report.references;
					const bspPlane_t &second = hull.sides[ b ].plane;
					const float dot = first.normal[ 0 ] * second.normal[ 0 ] + first.normal[ 1 ] * second.normal[ 1 ] +
									  first.normal[ 2 ] * second.normal[ 2 ];
					const float width = first.distance + second.distance;
					if ( dot < -0.99999f && width > 0.01f && width < thickness ) {
						portalCap = a;
						thickness = width;
					}
				}
			}
			if ( portalCap < 0 ) {
				report.error				= MAP_STRUCTURAL_ERROR;
				report.geometry.sourceIndex = hull.sourceBrush;
				return false;
			}
		}
		const int  mask = FilterMask( hull.policy );
		const bool seal = modelIndex == 0 && NonSolidWorldSeal( hull.shader );
		if ( portalCap < 0 && mask == 0 && !seal ) {
			++report.nonCollisionBrushes;
			if ( settings.nonBlockingFace != NULL ) {
				nonBlockingBrushes.Append( model.firstBrush + i );
				for ( int j = 0; j < hull.sides.Num( ); ++j ) {
					const collisionSide_t &side = hull.sides[ j ];
					if ( side.compilerBevel || side.source.surface < model.firstSurface ||
						 side.source.surface >= model.firstSurface + model.surfaceCount ) {
						continue;
					}
					bspSurface_t surface;
					if ( !bsp.ReadSurface( side.source.surface, surface ) ) {
						return false;
					}
					float matrix[ 2 ][ 3 ];
					if ( surface.type == MST_PLANAR && side.source.shader == surface.shader &&
						 settings.brushMaterials[ surface.shader ] != NULL ) {
						settings.brushTextureMatrix( bsp, hull, side, surface, matrix, settings, report, NULL, true );
						if ( report.error != MAP_OK ) {
							return false;
						}
					}
				}
			}
			out.Text( "// non-collision source brush: no blocking proxy\n" );
			continue;
		}
		if ( hull.sides.Num( ) < 4 ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		const bool solid = ( hull.shader.contents & raven::CONTENTS_SOLID ) != 0;
		const int  kind =
			RenderProxyOccludes( hull ) && !( solid && ModelCollisionPrism( hull, splitters, triangleShaders ) ) ? -2
			: solid																								 ? -1
																												 : mask;
		out.Text( "{\nbrushDef3\n{\n" );
		int face = 0;
		for ( int sideIndex = 0; sideIndex < hull.sides.Num( ); ++sideIndex ) {
			if ( !Poll( settings, report ) ) {
				return false;
			}
			// Raven's collision compiler adds bevel planes used for swept hulls.
			// Native dmap generates its own collision bevels from the authored hull.
			if ( settings.brushMaterials != NULL && hull.sides[ sideIndex ].compilerBevel ) {
				continue;
			}
			const bspPlane_t	  &plane = hull.sides[ sideIndex ].plane;
			const collisionSide_t &side	 = hull.sides[ sideIndex ];
			bspSurface_t		   surface;
			float				   rows[ 2 ][ 3 ];
			bool				   textured		  = false;
			int					   matchedSurface = -1;
			float				   blend[ 4 ];
			float				  *weight = NULL;
			if ( !seal && settings.brushMaterials != NULL && portalCap < 0 && side.source.shader >= 0 &&
				 side.source.shader < bsp.RecordCount( LUMP_SHADERS ) &&
				 settings.brushMaterials[ side.source.shader ] != NULL ) {
				const bool terrain = idStr::Icmpn( side.shader.name, "textures/", 9 ) == 0 &&
									 !( side.shader.surfaceFlags & raven::SURF_NODRAW );
				// Zero is also Raven's unset draw link. Search for terrain and Academy planar triangles
				// with a matching material, plane and in-hull centroid in this model.
				const int candidates = terrain && side.source.surface == 0 ? model.surfaceCount : 0;
				for ( int j = -1; j < candidates; ++j ) {
					const int id = j < 0 ? side.source.surface : model.firstSurface + j;
					if ( id < model.firstSurface || id >= model.firstSurface + model.surfaceCount ) {
						continue;
					}
					if ( report.references >= settings.geometry.limits.maximumReferences ||
						 !bsp.ReadSurface( id, surface ) ) {
						report.error = MAP_GEOMETRY_ERROR;
						return false;
					}
					++report.references;
					if ( surface.shader != side.source.shader ||
						 !( ( ( j < 0 || settings.academyScene ) && surface.type == MST_PLANAR ) ||
							// A fitted model already draws this soup. Keep its collision hull untextured.
							( terrain && surface.type == MST_TRIANGLE_SOUP &&
							  !( *settings.nativeSurfaces )[ id ] ) ) ) {
						continue;
					}
					weight = settings.terrainBlends && settings.terrainBlends[ surface.shader ] ? blend : NULL;
					if ( settings.brushTextureMatrix( bsp, hull, side, surface, rows, settings, report, weight,
													  false ) ) {
						textured	   = true;
						matchedSurface = id;
						break;
					}
					if ( report.error != MAP_OK ) {
						return false;
					}
				}
			}
			if ( textured && weight ) {
				out.Text( "\"vertexBlend" );
				out.Integer( face );
				out.Text( "\" \"" );
				for ( int n = 0; n < 4; ++n ) {
					if ( n ) {
						out.Text( " " );
					}
					out.Scalar( blend[ n ] );
				}
				out.Text( "\"\n" );
			}
			++face;
			out.Text( "( " );
			for ( int axis = 0; axis < 3; ++axis ) {
				out.Scalar( plane.normal[ axis ] );
				out.Text( " " );
			}
			out.Scalar( -plane.distance );
			if ( textured ) {
				out.Text( " ) ( " );
				for ( int channel = 0; channel < 2; ++channel ) {
					out.Text( "( " );
					for ( int element = 0; element < 3; ++element ) {
						out.Scalar( rows[ channel ][ element ] );
						out.Text( " " );
					}
					out.Text( ") " );
				}
				out.Text( ") \"" );
				out.Text( settings.brushMaterials[ surface.shader ] );
				out.Text( "\"\n" );
				if ( surface.type == MST_PLANAR ) {
					( *settings.nativeSurfaces )[ matchedSurface ] = true;
					if ( settings.projectedSurfaces && modelIndex == 0 && !weight && surface.indexCount > 3 )
						( *settings.projectedSurfaces )[ matchedSurface ] = { hull.sourceBrush, side.source.plane };
				}
				continue;
			}
			out.Text( " ) ( ( 0.015625 0 0 ) ( 0 0.015625 0 ) ) \"" );
			const int profile =
				settings.surfaceSource != NULL
					? NativeSurfaceKey( NativeRavenSurface( hull.sides[ sideIndex ].shader.surfaceFlags ),
										settings.academyScene )
					: 0;
			if ( portalCap >= 0 ) {
				out.Text( sideIndex == portalCap ? "textures/editor/visportal" : "textures/common/nodraw" );
			} else if ( seal ) {
				out.Text( settings.materialPrefix );
				out.Text( "/opaque_nonsolid" );
			} else {
				Material( out, settings, kind, profile );
			}
			out.Text( "\"\n" );
			if ( report.error != MAP_OK ) {
				return false;
			}
		}
		out.Text( "}\n}\n" );
		if ( portalCap >= 0 ) {
			continue;
		}
		++report.brushes;
		if ( seal || kind == -2 ) {
			++report.opaqueBrushes;
		} else if ( kind == -1 ) {
			++report.nonOpaqueBrushes;
		} else {
			++report.filteredBrushes;
		}
	}
	if ( modelIndex == 0 && !WritePatchCollision( bsp, model, settings, report, out ) ) {
		return false;
	}
	if ( settings.structuralCells && modelIndex == 0 && bsp.RecordCount( LUMP_NODES ) > 0 ) {
		structuralWriter_t structural( bsp, settings, report, out );
		if ( !structural.Write( model ) ) {
			return false;
		}
	}
	out.Text( "}\n" );
	// Raven G_RunItem samples the impact point even inside nonblocking death fog.
	// Keep the original hull separate from any solid or liquid policy on the same brush.
	for ( int i = 0; i < noDropBrushes.Num( ); ++i ) {
		bspModel_t volume = { };
		volume.firstBrush = noDropBrushes[ i ];
		volume.brushCount = 1;
		out.Text( "{\n\"classname\" \"trigger_nodrop\"\n\"name\" \"q3_nodrop_" );
		out.Integer( volume.firstBrush );
		out.Text( "\"\n\"model\" \"q3_nodrop_" );
		out.Integer( volume.firstBrush );
		out.Text( "\"\n\"jkx_noDropVolume\" \"1\"\n\"noFlood\" \"1\"\n" );
		if ( !WriteCampaignBrushes( bsp, volume, "textures/common/trigmulti", out, settings, report ) ||
			 !out.Text( "}\n" ) ) {
			return false;
		}
	}
	if ( settings.nonBlockingFace != NULL &&
		 !WriteNonBlockingFaces( bsp, model, nonBlockingBrushes, settings, report, out ) ) {
		return false;
	}
	if ( settings.nativeSurfaces != NULL && !OmitEmptyPlanarSurfaces( bsp, model, settings, report ) ) {
		return false;
	}
	return true;
}

static bool WriteMapScenery( const bspView_t &bsp, const bspModel_t &model, int modelIndex, mapWriter_t &out,
							 const mapSettings_t &settings, mapReport_t &report ) {
	report.requiresRenderModel = settings.renderModel != NULL;
	if ( settings.nativeSurfaces != NULL ) {
		report.requiresRenderModel = false;
		for ( int i = model.firstSurface; i < model.firstSurface + model.surfaceCount; ++i ) {
			bspSurface_t surface;
			bspShader_t	 shader;
			if ( !Poll( settings, report ) || !bsp.ReadSurface( i, surface ) ||
				 !bsp.ReadShader( surface.shader, shader ) ) {
				return false;
			}
			if ( !( *settings.nativeSurfaces )[ i ] && surface.type == MST_TRIANGLE_SOUP && surface.indexCount > 0 &&
				 !( shader.surfaceFlags & raven::SURF_NODRAW ) &&
				 !( ( shader.contents & raven::CONTENTS_FOG ) && settings.brushMaterials[ surface.shader ] == NULL ) ) {
				report.requiresRenderModel = true;
				break;
			}
		}
	}
	if ( report.requiresRenderModel && settings.nativeSurfaces == NULL ) {
		out.Text( "{\n\"classname\" \"func_static\"\n\"name\" \"q3_source_world\"\n\"origin\" \"0 0 0\"\n\"noFlood\" "
				  "\"1\"\n\"model\" \"" );
		out.Text( settings.renderModel );
		out.Text( "\"\n" );
		if ( settings.inlineWorld ) {
			out.Text( "\"inline\" \"1\"\n\"noclipmodel\" \"1\"\n" );
		}
		out.Text( "}\n" );
	}
	bool onlyFogHere = false;
	if ( modelIndex == 0 && !WriteSkyPortal( out, settings, onlyFogHere ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	const int rangedFog = RangedFogIndex( settings );
	for ( int i = 0; i < settings.fogCount; ++i ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		const mapFog_t &fog = settings.fogs[ i ];
		out.Text( "{\n\"classname\" \"light\"\n\"name\" \"q3_fog_" );
		out.Integer( fog.sourceFog );
		if ( onlyFogHere ) {
			out.Text( "\"\n\"onlyfoghere\" \"1" );
		}
		out.Text( "\"\n\"texture\" \"" );
		out.Text( settings.materialPrefix );
		out.Text( i == rangedFog ? "/ranged_fog" : "/fog" );
		out.Text( "\"\n\"noshadows\" \"1\"\n\"shaderParm3\" \"" );
		out.Scalar( fog.depth );
		const char	*keys[ 4 ]	 = { "origin", "light_radius", "light_rotation", "_color" };
		const float *values[ 4 ] = { fog.origin, fog.radius, fog.rotation, fog.color };
		for ( int field = 0; field < 4; ++field ) {
			out.Text( "\"\n\"" );
			out.Text( keys[ field ] );
			out.Text( "\" \"" );
			const int components = field == 2 ? 9 : 3;
			for ( int component = 0; component < components; ++component ) {
				if ( component != 0 ) {
					out.Text( " " );
				}
				out.Scalar( values[ field ][ component ] );
			}
		}
		out.Text( "\"\n}\n" );
	}
	if ( settings.retainedLights != NULL && !WriteRetainedLights( bsp, model, out, settings, report ) ) {
		return false;
	}
	if ( !WriteSurfaceLights( out, settings, report ) || !WriteSurfaceFlares( out, settings, report ) ) {
		return false;
	}
	return true;
}

static bool WriteSiegeRadarMarkers( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	// Siege's independently toggled markers have no completion callback.
	// Keep the authored targetname and use a stable bit in source order.
	if ( settings.multiplayerArena && settings.academyScene && settings.entities ) {
		const entityView_t &entities = *settings.entities;
		int					marker	 = 0;
		for ( int i = 1; i < entities.Count( ); ++i ) {
			const entityString_t *type = entities.Find( i, "classname" );
			if ( !type || !entities.Equal( *type, "info_siege_radaricon" ) ) {
				continue;
			}
			float origin[ 3 ];
			bool  found;
			// SP_info_siege_radaricon requires an icon. Skipping a malformed
			// marker would also shift every subsequent replicated bit.
			const entityString_t *icon = entities.Find( i, "icon" );
			if ( !icon || !icon->length || marker >= 31 || !entities.Vector( i, "origin", origin, found ) || !found ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			out.Text( "{\n\"classname\" \"siege_target\"\n\"name\" \"q3_radar_" );
			out.Integer( i );
			out.Text( "\"\n\"radar_marker\" \"" );
			out.Integer( ++marker );
			out.Text( "\"\n" );
			out.VectorKey( "origin", origin );
			if ( !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) ||
				 !WriteTargetString( out, entities, i, "icon", "radar_icon" ) ||
				 !WriteTargetString( out, entities, i, "startoff", "startOffRadar" ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			out.Text( "}\n" );
		}
	}
	return true;
}

static bool WriteMapEnvironment( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	for ( int i = 0; i < settings.sunCount; ++i ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		const sunLight_t &sun = settings.suns[ i ];
		const bool		  skyFill = sun.sourceSkySurface >= 0;
		if ( skyFill && !SafePath( settings.surfaceLightPrefix ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		out.Text( "{\n\"classname\" \"light\"\n\"name\" \"" );
		out.Text( skyFill ? "q3_sky_fill_" : "q3_sun_" );
		out.Integer( skyFill ? sun.sourceSkySurface : i );
		out.Text( "\"\n\"parallel\" \"1\"\n\"texture\" \"" );
		out.Text( skyFill ? settings.surfaceLightPrefix : settings.materialPrefix );
		out.Text( skyFill ? "/surface_light_sky\"\n" : "/sun\"\n" );
		// Parallel light bounds need not be centered in playable space.
		out.Text( "\"noFlood\" \"1\"\n" );
		out.RawVectorKey( "origin", sun.origin );
		out.VectorKey( "light_radius", sun.radius );
		out.VectorKey( "light_center", sun.direction );
		out.VectorKey( "_color", sun.color );
		out.Text( "}\n" );
	}
	if ( settings.ambient != NULL && settings.ambient->present ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		out.Text( "{\n\"classname\" \"light\"\n\"name\" \"q3_ambient\"\n\"texture\" \"" );
		out.Text( settings.materialPrefix );
		out.Text( "/ambient\"\n\"noshadows\" \"1\"\n\"nospecular\" \"1\"\n" );
		// This volume represents world illumination. Its bounds center is not a map occupant.
		out.Text( "\"noFlood\" \"1\"\n" );
		out.RawVectorKey( "origin", settings.ambient->origin );
		out.VectorKey( "light_radius", settings.ambient->radius );
		out.VectorKey( "_color", settings.ambient->color );
		out.Text( "}\n" );
	}
	return true;
}

static bool WriteDuelPlacements( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	if ( settings.jk2TavionDuel ) {
		int tavion = -1;
		for ( int i = 0; i < report.sourceEntities; ++i ) {
			const entityString_t *name = settings.entities->Find( i, "classname" );
			if ( name != NULL && settings.entities->Equal( *name, "NPC_Tavion" ) ) {
				if ( tavion >= 0 ) {
					report.error = MAP_BAD_INPUT;
					return false;
				}
				tavion = i;
			}
		}
		float origin[ 3 ];
		float angle = 0.0f;
		bool  found;
		if ( tavion < 0 || !settings.entities->Vector( tavion, "origin", origin, found ) || !found ||
			 !settings.entities->Scalar( tavion, "angle", angle, found ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		out.Text( "{\n\"classname\" \"tavion\"\n\"name\" \"tavion\"\n\"q3_source_entity\" \"" );
		out.Integer( tavion );
		out.Text( "\"\n\"angle\" \"" );
		out.Scalar( angle );
		out.Text( "\"\n" );
		out.VectorKey( "origin", origin );
		float mapHealth = 0.0f;
		float flags		= 0.0f;
		if ( !settings.entities->Scalar( tavion, "spawnflags", flags, found ) ||
			 ( found && ( !( flags >= 0.0f && flags <= 65535.0f ) || flags != int( flags ) ) ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		if ( found ) {
			out.Text( "\"spawnflags\" \"" );
			out.Integer( int( flags ) );
			out.Text( "\"\n" );
		}
		if ( !settings.entities->Scalar( tavion, "health", mapHealth, found ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		if ( found && mapHealth > 0.0f ) {
			out.Text( "\"map_health\" \"" );
			out.Integer( int( mapHealth ) );
			out.Text( "\"\n" );
		}
		out.Text( "}\n" );
	}
	return true;
}

static bool WritePlayerStarts( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	for ( int i = 0; i < settings.startCount; ++i ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		const mapStart_t &start		= settings.starts[ i ];
		const char		 *classname = PlayerStartClass( *settings.entities, start.sourceEntity, settings.academyScene,
														settings.multiplayerArena );
		if ( !classname ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		out.Text( "{\n\"classname\" \"" );
		const bool siegeRed	  = !idStr::Icmp( classname, "info_player_siegeteam1" );
		const bool siegeStart = siegeRed || !idStr::Icmp( classname, "info_player_siegeteam2" );
		const bool teamStart  = siegeStart || !idStr::Icmpn( classname, "team_CTF_", 9 );
		// Outcast turns Saga points into DM starts outside Saga. Unlike the
		// generic info_player_start these lack a native entity declaration.
		const bool alias =
			!idStr::Icmp( classname, "info_player_imperial" ) || !idStr::Icmp( classname, "info_player_rebel" );
		out.Text( teamStart ? "info_player_team" : alias ? "info_player_deathmatch" : classname );
		if ( teamStart ) {
			out.Text( "\"\n\"team\" \"" );
			out.Text( ( siegeStart ? siegeRed : classname[ 9 ] == 'r' ) ? "marine" : "strogg" );
		}
		if ( teamStart || alias ) {
			out.Text( "\"\n\"arena_start\" \"" );
			out.Text( classname );
		}
		out.Text( "\"\n" );
		out.Text( "\"name\" \"q3_start_" );
		out.Integer( start.sourceEntity );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( start.sourceEntity );
		// Standalone SP exports also have starts, even without a campaign script.
		if ( !settings.multiplayerArena ) {
			float flags = 0.0f;
			bool  found;
			if ( !settings.entities->Scalar( start.sourceEntity, "spawnflags", flags, found ) ||
				 ( found && ( !( flags >= 0.0f && flags <= 65535.0f ) || flags != int( flags ) ) ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			if ( found ) {
				out.Text( "\"\n\"q3_spawnflags\" \"" );
				out.Integer( static_cast<int>( flags ) );
			}
			if ( settings.academyScene && found && ( static_cast<int>( flags ) & 1 ) ) {
				out.Text( "\"\n\"keep_prev\" \"1" );
			}
		}
		if ( siegeStart ) {
			float disabled = 0.0f;
			bool  found;
			if ( !settings.entities->Scalar( start.sourceEntity, "startoff", disabled, found ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			if ( found && ( disabled >= 1.0f || disabled <= -1.0f ) ) {
				out.Text( "\"\n\"startoff\" \"1" );
			}
		}
		if ( settings.multiplayerArena && !teamStart &&
			 !WriteStartRestrictions( out, *settings.entities, start.sourceEntity ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		// A campaign targetname reserves an incoming entry. The separate
		// spawn_target is fired by the player after arrival.
		const bool campaignStart = !settings.multiplayerArena && ( settings.jk2Campaign || settings.academyScene );
		if ( ( siegeStart || campaignStart ) && start.spawnGroup[ 0 ] ) {
			out.Text( "\"\n\"source_targetname\" \"" );
			out.Text( start.spawnGroup );
		}
		out.Text( "\"\n" );
		out.VectorKey( "origin", start.origin );
		out.Text( "\"rotation\" \"" );
		for ( int axis = 0; axis < 9; ++axis ) {
			if ( axis != 0 ) {
				out.Text( " " );
			}
			out.Scalar( start.rotation[ axis ] );
		}
		if ( campaignStart && start.campaignTarget[ 0 ] != '\0' ) {
			out.Text( "\"\n\"spawn_target\" \"" );
			out.Text( start.campaignTarget );
		}
		// In non-Siege games both Siege classes run SP_info_player_deathmatch.
		if ( siegeStart && !WriteStartRestrictions( out, *settings.entities, start.sourceEntity ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		out.Text( "\"\n" );
		if ( settings.multiplayerArena ) {
			if ( !teamStart && !alias ) {
				out.Text( "\"arena_start\" \"" );
				out.Text( classname );
				out.Text( "\"\n" );
			}
			int flags;
			if ( !ShooterFlags( *settings.entities, start.sourceEntity, flags ) ||
				 !WriteTargetValue( out, *settings.entities,
									settings.entities->LastField( start.sourceEntity, "target" ), "spawn_target",
									false ) ||
				 ( siegeStart && !WriteTargetValue( out, *settings.entities,
													settings.entities->LastField( start.sourceEntity, "idealclass" ),
													"idealclass", false ) ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			out.Text( "\"q3_spawnflags\" \"" );
			out.Integer( flags );
			out.Text( "\"\n" );
		} else if ( !WriteTargetString( out, *settings.entities, start.sourceEntity, "target2", "spawn_target2" ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		out.Text( "}\n" );
		++report.playerStarts;
	}
	return true;
}

bool NonBlockingWorldBrush( const bspShader_t &shader ) {
	return FilterMask( CollisionPolicy( shader.contents ) ) == 0 && !NonSolidWorldSeal( shader );
}

bool WriteMap( const bspView_t &bsp, int modelIndex, idFile &file, const mapSettings_t &settings,
			   mapReport_t &report ) {
	report = mapReport_t( );
	mapReport_t asteroidDeclarations;
	bspModel_t	model;
	if ( ( settings.brushMaterials == NULL ) != ( settings.brushTextureMatrix == NULL ) ||
		 ( settings.brushMaterials == NULL ) != ( settings.nativeSurfaces == NULL ) ||
		 ( settings.nativeSurfaces != NULL && settings.nativeSurfaces->Num( ) != bsp.RecordCount( LUMP_SURFACES ) ) ||
		 ( settings.surfaceSource != NULL && settings.surfaceSource != &bsp ) || !bsp.ReadModel( modelIndex, model ) ||
		 !ValidFogs( settings ) || !SafePath( settings.materialPrefix ) || settings.sunCount < 0 ||
		 settings.surfaceLightCount < 0 || settings.scriptRunnerCount < 0 ||
		 ( settings.scriptRunnerCount > 0 &&
		   ( settings.scriptRunners == NULL ||
			 ( !settings.jk2Campaign && !settings.academyScene && !settings.multiplayerArena ) || modelIndex != 0 ) ) ||
		 ( settings.surfaceLightCount > 0 &&
		   ( settings.surfaceLights == NULL || modelIndex != 0 || !SafePath( settings.surfaceLightPrefix ) ) ) ||
		 ( settings.sunCount > 0 && ( settings.suns == NULL || modelIndex != 0 ) ) ||
		 ( settings.retainedLights != NULL && ( modelIndex != 0 || !settings.retainedLights->IsValid( ) ) ) ||
		 ( settings.renderModel != NULL && !SafePath( settings.renderModel ) ) ||
		 ( settings.inlineWorld && ( modelIndex != 0 || settings.renderModel == NULL ) ) || settings.startCount < 0 ||
		 ( settings.startCount != 0 && ( settings.starts == NULL || settings.entities == NULL ) ) ||
		 ( settings.entities != NULL &&
		   ( !settings.entities->IsValid( ) || settings.startCount > settings.entities->Count( ) ) ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	for ( int i = 0; i < settings.startCount; ++i ) {
		const mapStart_t &start = settings.starts[ i ];
		if ( settings.entities->Entity( start.sourceEntity ) == NULL ||
			 ( i != 0 && start.sourceEntity <= settings.starts[ i - 1 ].sourceEntity ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			if ( !bspView_t::FloatIsFinite( start.origin[ axis ] ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
		}
		for ( int axis = 0; axis < 9; ++axis ) {
			if ( !bspView_t::FloatIsFinite( start.rotation[ axis ] ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
		}
	}
	if ( !Poll( settings, report ) ) {
		return false;
	}
	const size_t overhead = 4096;
	if ( settings.geometry.limits.memoryLimit < overhead + uint64_t( bsp.FileBytes( ) ) ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_MEMORY_LIMIT;
		return false;
	}
	mapWriter_t out( file, settings, report );
	if ( !WriteMapWorldspawn( bsp, model, modelIndex, out, settings, report ) ) {
		return false;
	}
	WriteArenaWorldKeys( modelIndex, out, settings );
	if ( !WriteMapLevelKeys( modelIndex, out, settings, report ) ) {
		return false;
	}
	if ( !WriteMapGeometry( bsp, model, modelIndex, out, settings, report, overhead ) ) {
		return false;
	}
	if ( !WriteMapScenery( bsp, model, modelIndex, out, settings, report ) ) {
		return false;
	}
	if ( !WriteSiegeRadarMarkers( out, settings, report ) ) {
		return false;
	}
	encounterPlan_t plan;
	if ( !plan.Build( bsp, settings, report ) ) {
		return false;
	}
	for ( int i = 0; i < settings.scriptRunnerCount; ++i ) {
		if ( !Poll( settings, report ) ||
			 !WriteMapRunner( bsp, out, settings, report, asteroidDeclarations, i, plan.Slots( i ) ) ) {
			report.failedRunner = settings.scriptRunners[ i ].sourceEntity;
			return false;
		}
	}
	if ( !WriteMapEnvironment( out, settings, report ) ) {
		return false;
	}
	report.sourceEntities = settings.entities != NULL ? settings.entities->Count( ) : 0;
	if ( modelIndex == 0 && !WriteWorldTargets( bsp, out, settings, report ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( modelIndex == 0 && !WriteArenaNPCs( out, settings, report ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( modelIndex == 0 && !WriteCampaignVehicles( out, settings, report ) ) {
		return false;
	}
	if ( !WriteDuelPlacements( out, settings, report ) ) {
		return false;
	}
	if ( !WritePlayerStarts( out, settings, report ) ) {
		return false;
	}
	return report.error == MAP_OK;
}

bool WriteEntityProvenance( idFile &file, const mapSettings_t &settings, mapReport_t &report ) {
	report = mapReport_t( );
	if ( settings.sourceBspSha256 != NULL ) {
		for ( int i = 0; i < 64; ++i ) {
			const char c = settings.sourceBspSha256[ i ];
			if ( !( ( c >= '0' && c <= '9' ) || ( c >= 'a' && c <= 'f' ) ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
		}
		if ( settings.sourceBspSha256[ 64 ] != '\0' ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
	}
	if ( settings.entities == NULL || !settings.entities->IsValid( ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( settings.geometry.limits.memoryLimit < 4096 ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_MEMORY_LIMIT;
		return false;
	}
	const entityView_t &entities = *settings.entities;
	mapWriter_t			out( file, settings, report );
	out.Text( "{\n\"version\":1,\n\"stringEncoding\":\"source-bytes-as-U+0000-U+00FF\",\n\"sourceBspSha256\":" );
	if ( settings.sourceBspSha256 != NULL ) {
		out.Text( "\"" );
		out.Text( settings.sourceBspSha256 );
		out.Text( "\"" );
	} else {
		out.Text( "null" );
	}
	out.Text( ",\n\"entities\":[\n" );
	for ( int i = 0; i < entities.Count( ); ++i ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		if ( report.references == settings.geometry.limits.maximumReferences ) {
			report.error		  = MAP_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_WORK_LIMIT;
			return false;
		}
		++report.references;
		if ( i != 0 ) {
			out.Text( ",\n" );
		}
		const entityRecord_t *entity = entities.Entity( i );
		out.Text( "{\"id\":" );
		out.Integer( i );
		out.Text( ",\"offset\":" );
		out.Integer( entity->offset );
		out.Text( ",\"length\":" );
		out.Integer( entity->length );
		out.Text( ",\"pairs\":[" );
		for ( int pairIndex = 0; pairIndex < entity->pairCount; ++pairIndex ) {
			const entityPair_t *pair = entities.Pair( i, pairIndex );
			const uint64_t		work = uint64_t( pair->key.length ) + uint64_t( pair->value.length ) + 2;
			if ( work > settings.geometry.limits.maximumReferences - report.references ) {
				report.error		  = MAP_GEOMETRY_ERROR;
				report.geometry.error = GEOMETRY_WORK_LIMIT;
				return false;
			}
			report.references += work;
			if ( pairIndex != 0 ) {
				out.Text( "," );
			}
			out.Text( "[" );
			out.JsonString( entities, pair->key );
			out.Text( "," );
			out.JsonString( entities, pair->value );
			out.Text( "]" );
			if ( report.error != MAP_OK || !Poll( settings, report ) ) {
				return false;
			}
		}
		out.Text( "]}" );
		++report.sourceEntities;
	}
	out.Text( "\n]}\n" );
	report.peakMemoryBytes = 4096;
	return report.error == MAP_OK;
}

static bool WriteSurfaceMaterialDeclarations( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	if ( settings.surfaceLightCount > 0 &&
		 ( settings.surfaceLights == NULL || !SafePath( settings.surfaceLightPrefix ) ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	idList<const fixtureFlareSettings_t *> writtenFlares;
	for ( int i = 0; i < settings.surfaceLightCount; ++i ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		const mapSurfaceLight_t &light = settings.surfaceLights[ i ];
		if ( light.fixtureFlare != NULL && writtenFlares.FindIndex( light.fixtureFlare ) < 0 ) {
			const fixtureFlareSettings_t &flare = *light.fixtureFlare;
			out.Text( settings.surfaceLightPrefix );
			out.Text( "/" );
			out.Text( flare.materialSuffix );
			out.Text( "\n{\nsort far\nnoShadows\ntranslucent\nnonsolid\ndeform flare " );
			out.Scalar( flare.spread );
			out.Text( "\n{\nblend add\nmap _quadratic\nrgb " );
			out.Scalar( flare.intensity );
			out.Text( "\nvertexColor\n}\n}\n" );
			writtenFlares.Append( light.fixtureFlare );
		}
		if ( settings.skipProvisionalRamps ) {
			out.Text( settings.surfaceLightPrefix );
			out.Text( "/surface_light_" );
			WriteSurfaceLightIdentity( out, light );
			out.Text( "\n{\ndescription \"" );
			out.Text( PROVISIONAL_SURFACE_RAMP_DESCRIPTION );
			out.Text( "\"\nzeroclamp\nlightFalloffImage _white\n{\nmap _white\nzeroclamp\ncolored\n}\n}\n" );
			continue;
		}
		for ( int field = 0; field < 3; ++field ) {
			out.Text( settings.surfaceLightPrefix );
			out.Text( "/surface_light_" );
			WriteSurfaceLightIdentity( out, light );
			if ( field == 0 ) {
				out.Text( "\n{\n" );
				if ( light.surfaceDetail > 1 ) {
					out.Text( "description \"JKX surface detail " );
					out.Integer( light.surfaceDetail );
					out.Text( "\"\n" );
				}
				out.Text( "zeroclamp\nlightFalloffImage " );
			} else if ( field == 1 ) {
				out.Text( "_z.tga\n{\nmap " );
			} else {
				out.Text( "_xy.tga\nzeroclamp\ncolored\n}\n}\n" );
			}
		}
	}
	return report.error == MAP_OK;
}

bool WriteSurfaceLightMaterials( idFile &file, const mapSettings_t &settings, mapReport_t &report ) {
	report = mapReport_t( );
	if ( settings.surfaceLightCount < 0 ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	mapWriter_t out( file, settings, report );
	return WriteSurfaceMaterialDeclarations( out, settings, report );
}

// Match the stock editor swatches without substituting stock collision flags.
static const char *CollisionEditorImage( int kind ) {
	if ( kind == -2 ) {
		return "textures/common/caulk.tga";
	}
	if ( kind == -1 ) {
		return "textures/common/nodrawsolid.tga";
	}
	switch ( kind & 7 ) {
		case 1:
		case 5:
			return "textures/common/player_clip.tga";
		case 2:
		case 6:
			return "textures/common/monster_clip.tga";
		case 3:
			return "textures/common/clip.tga";
		case 4:
			return "textures/common/shotclip.tga";
		case 7:
			return "textures/common/full_clip.tga";
		default:
			return ( kind & 8 ) != 0 ? "textures/editor/aassolid.tga" : "textures/common/nodraw.tga";
	}
}

bool WriteCollisionMaterials( idFile &file, const mapSettings_t &settings, mapReport_t &report ) {
	report = mapReport_t( );
	if ( !ValidFogs( settings ) || !SafePath( settings.materialPrefix ) ||
		 ( settings.surfaceSource != NULL && !settings.surfaceSource->IsValid( ) ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( settings.geometry.limits.memoryLimit < 4096 ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_MEMORY_LIMIT;
		return false;
	}
	report.peakMemoryBytes = 4096;
	bool profiles[ SURFACE_PROFILE_COUNT ]							= { false };
	profiles[ 0 ]													= true;
	bool needsSeal													= settings.surfaceSource == NULL;
	if ( settings.surfaceSource != NULL ) {
		for ( int i = 0; i < settings.surfaceSource->RecordCount( LUMP_SHADERS ); ++i ) {
			if ( !Poll( settings, report ) ) {
				return false;
			}
			bspShader_t shader;
			if ( !settings.surfaceSource->ReadShader( i, shader ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			profiles[ NativeSurfaceKey( NativeRavenSurface( shader.surfaceFlags ), settings.academyScene ) ] = true;
			needsSeal |= NonSolidWorldSeal( shader );
		}
	}
	mapWriter_t out( file, settings, report );
	if ( !WriteSurfaceMaterialDeclarations( out, settings, report ) ) {
		return false;
	}
	if ( needsSeal ) {
		out.Text( settings.materialPrefix );
		out.Text(
			"/opaque_nonsolid\n{\nqer_editorimage textures/common/caulk.tga\nnoShadows\nnonsolid\nforceOpaque\n}\n" );
	}

	if ( settings.groupPoints || settings.bakeOnlyPoints ) {
		if ( !SafePath( settings.surfaceLightPrefix ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		for ( int role = 0; role < 2; ++role ) {
			if ( !( role == 0 ? settings.groupPoints : settings.bakeOnlyPoints ) ) {
				continue;
			}
			out.Text( settings.surfaceLightPrefix );
			out.Text( role == 0 ? "/sublight_fit" : "/bake_point" );
			out.Text( POINT_LIGHT_MATERIAL );
		}
	}
	if ( settings.groupPoints ) {
		out.Text( settings.surfaceLightPrefix );
		out.Text( "/spot/sublight_fit\n{\nlightFalloffImage _noFalloff\n"
				  "{\nmap gfx/lights/squarelight1.tga\ncolored\nzeroClamp\n}\n}\n" );
	}
	bool explicitSun = false;
	bool skyFill	 = false;
	for ( int i = 0; i < settings.sunCount; ++i ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		explicitSun |= settings.suns[ i ].sourceSkySurface < 0;
		skyFill |= settings.suns[ i ].sourceSkySurface >= 0;
	}
	const char constantLight[] = "\n{\nlightFalloffImage _white\n{\nmap _white\ncolored\n}\n}\n";
	if ( explicitSun ) {
		out.Text( settings.materialPrefix );
		out.Text( "/sun" );
		out.Text( constantLight );
	}
	if ( skyFill ) {
		if ( !SafePath( settings.surfaceLightPrefix ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		out.Text( settings.surfaceLightPrefix );
		out.Text( "/surface_light_sky" );
		out.Text( constantLight );
	}
	if ( settings.ambient != NULL && settings.ambient->present ) {
		out.Text( settings.materialPrefix );
		out.Text( "/ambient\n{\nambientLight\nnoShadows\nlightFalloffImage _white\n{\nmap _white\ncolored\n}\n}\n" );
	}
	if ( settings.fogCount > 0 ) {
		out.Text( settings.materialPrefix );
		out.Text( "/fog\n{\nfogLight\nnoShadows\nlightFalloffImage _noFalloff\n{\nmap _white\ncolored\n}\n}\n" );
		if ( RangedFogIndex( settings ) >= 0 ) {
			out.Text( settings.materialPrefix );
			out.Text( "/ranged_fog\n{\nfogLight\nnoShadows\nlightFalloffImage _noFalloff\n{\nmap "
					  "_rangedFog\ncolored\n}\n}\n" );
		}
	}
	for ( int profile = 0; profile < SURFACE_PROFILE_COUNT; ++profile ) {
		if ( !profiles[ profile ] ) {
			continue;
		}
		for ( int kind = -2; kind < 16; ++kind ) {
			if ( !Poll( settings, report ) ) {
				return false;
			}
			Material( out, settings, kind, profile );
			out.Text( "\n{\nqer_editorimage " );
			out.Text( CollisionEditorImage( kind ) );
			out.Text( "\nnoShadows\n" );
			const nativeSurfaceProfile_t surface = NativeSurfaceFromKey( profile, settings.academyScene );
			const char					*metal	 = MetalStepDescription( surface );
			if ( surface.step != STEP_NATIVE || *metal ) {
				out.Text( "description \"" );
				out.Text( SurfaceStepDescription( surface.step ) );
				if ( surface.step != STEP_NATIVE && *metal ) {
					out.Text( " " );
				}
				out.Text( metal );
				out.Text( "\"\n" );
			}
			const char					*type	 = NativeSurfaceName( surface.type );
			if ( type[ 0 ] != '\0' ) {
				out.Text( type );
				out.Text( "\n" );
			}
			for ( int bit = 0; bit < SURFACE_FLAG_BITS; ++bit ) {
				if ( ( surface.flags & ( 1 << bit ) ) != 0 ) {
					out.Text( NativeSurfaceFlagName( bit ) );
					out.Text( "\n" );
				}
			}
			if ( kind == -2 ) {
				out.Text( "forceOpaque\n" );
			} else {
				out.Text( "translucent\n" );
				if ( kind >= 0 ) {
					out.Text( "nonsolid\n" );
					if ( kind & 1 ) {
						out.Text( "playerclip\n" );
					}
					if ( kind & 2 ) {
						out.Text( "monsterclip\n" );
					}
					if ( kind & 4 ) {
						out.Text( "projectileclip\nshotclip\n" );
					}
					if ( kind & 8 ) {
						out.Text( "aassolid\n" );
					}
				}
			}
			out.Text( "}\n" );
		}
	}
	return report.error == MAP_OK;
}
} // namespace q3converter

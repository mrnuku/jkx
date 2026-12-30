/*
game_worldspawn.cpp

Worldspawn class.  Each map has one worldspawn which handles global spawnargs.

*/

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"
#include "../framework/jkx/Encounters.h"
#include "Projectile.h"
#include "awakening/MissionScripts.h"
#include "jkx/entity/Teleporter.h"
#include "jkx/common/entity/BrushChunk.h"
#include "jkx/mp/ShaderRemap.inl"
#include "jkx/mp/MissileSpeed.inl"
#include "jkx/entity/Weather.h"
#include "jkx/entity/CinematicMusic.h"
#include "jkx/jk3sp/entity/Storm.h"
#include "jkx/jk3sp/entity/Breath.h"
#include "jkx/sp/CampaignCvars.inl"

/*
================
idWorldspawn

Every map should have exactly one worldspawn.
================
*/
const idEventDef EV_StartMapScore( "<jkxStartMapScore>", NULL );

const idEventDef EV_RainThink( "<jkxRainThink>", "dd" );

CLASS_DECLARATION( idEntity, idWorldspawn )
EVENT( EV_RainThink, idWorldspawn::Event_RainThink )
EVENT( EV_StartMapScore, idWorldspawn::Event_StartScore )
EVENT( EV_Remove, idWorldspawn::Event_Remove )
EVENT( EV_SafeRemove, idWorldspawn::Event_Remove )
END_CLASS

void idWorldspawn::SetScriptTimeScale( float scale ) {
	// Keep the pre-map clock local to this session. Only the script request
	// travels with the save. Force Speed and the weapon wheel remain separate.
	const float current = cvarSystem->GetCVarFloat( "timescale" );
	if ( scriptTimeScale == 0 || current != scriptTimeScale ) {
		previousTimeScale = current;
	}
	cvarSystem->SetCVarFloat( "timescale", scale );
	scriptTimeScale = cvarSystem->GetCVarFloat( "timescale" );
	spawnArgs.SetFloat( "script_time_scale", scriptTimeScale );
}

// Spawn arguments survive restore. Rebuild the derived volume index once.
void idWorldspawn::ReadLadders( ) {
	ladderEnds.Clear( );
	ladderPlanes.Clear( );
	const idKeyValue *entry = NULL;
	while ( ( entry = spawnArgs.MatchPrefix( "ladderBrush_", entry ) ) != NULL ) {
		const idStr &key = entry->GetKey( );
		if ( key.Right( 2 ) != "_0" ) {
			continue;
		}
		const idStr stem  = key.Left( key.Length( ) - 1 );
		const int	first = ladderPlanes.Num( );
		for ( int part = 0;; ++part ) {
			const char *text = spawnArgs.GetString( va( "%s%d", stem.c_str( ), part ) );
			if ( !*text ) {
				break;
			}
			idLexer lexer( text, idStr::Length( text ), key, LEXFL_NOFATALERRORS );
			idToken token;
			while ( lexer.ReadToken( &token ) ) {
				lexer.UnreadToken( &token );
				float values[ 4 ];
				for ( float &value : values ) {
					bool error;
					value = lexer.ParseFloat( &error );
					if ( error || FLOAT_IS_NAN( value ) ) {
						gameLocal.Error( "Invalid ladder plane %s", key.c_str( ) );
						return;
					}
				}
				ladderPlanes.Append( idPlane( values[ 0 ], values[ 1 ], values[ 2 ], -values[ 3 ] ) );
			}
		}
		if ( ladderPlanes.Num( ) - first < 4 ) {
			gameLocal.Error( "Incomplete ladder %s", key.c_str( ) );
			return;
		}
		ladderEnds.Append( ladderPlanes.Num( ) );
	}
}

bool idWorldspawn::OnLadder( const idVec3 &feet ) const {
	int plane = 0;
	for ( int i = 0; i < ladderEnds.Num( ); ++i ) {
		const int end = ladderEnds[ i ];
		while ( plane < end && ladderPlanes[ plane ].Distance( feet ) <= 0 ) {
			++plane;
		}
		if ( plane == end ) {
			return true;
		}
		plane = end;
	}
	return false;
}

/*
================
idWorldspawn::Spawn
================
*/
void idWorldspawn::Spawn( void ) {
	ReadLadders( );
	idStr				scriptname;
	idThread			*thread;
	const function_t	*func;
	const idKeyValue	*kv;

	assert( gameLocal.world == NULL );
	gameLocal.world = this;
	jkx::BeginCampaignCvars( gameLocal.CampaignTitle( ) );
	jkx::InitBreath( spawnArgs );
	if ( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		// Same-title travel carries the resolved run. A normal save restores
		// the world dictionary directly and never enters this spawn path.
		const idDict &arrival  = gameLocal.persistentPlayerInfo[ 0 ];
		const idDict &settings = arrival.FindKey( "encounter_seed" ) ? arrival : gameLocal.serverInfo;
		if ( settings.FindKey( "encounter_seed" ) ) {
			jkx::CopyEncounterSettings( settings, spawnArgs );
		} else {
			jkx::CaptureEncounterSettings( spawnArgs );
		}
		if ( jkx::LogEnabled( d_ai, 2 ) ) {
			gameLocal.Printf( "JKX campaign encounters density=%d variety=%d equipment=%d seed=%d\n",
							  spawnArgs.GetInt( "encounter_density" ), spawnArgs.GetInt( "encounter_variety" ),
							  spawnArgs.GetInt( "encounter_equipment" ), spawnArgs.GetInt( "encounter_seed" ) );
		}
		PostEventMS( &EV_StartMapScore, 0 );
		StartStorms( );
	}
	if ( gameLocal.isMultiplayer && gameLocal.gameTitle != jkx::TITLE_UNSET ) {
		// Only the authoritative arena needs BSET_USE callbacks. A map
		// script shared with a campaign must never start its main thread here.
		if ( !gameLocal.isClient && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
			 spawnArgs.GetBool( "arena_script" ) ) {
			scriptname = gameLocal.GetMapName( );
			scriptname.SetFileExtension( ".script" );
			gameLocal.program.CompileFile( scriptname );
		}
		jkxCinematicMusic::StartLevelMusic( );
		return;
	}
	Awakening_PrepareLateMission( spawnArgs );

	// load script
	scriptname = gameLocal.GetMapName();
	scriptname.SetFileExtension( ".script" );
	if ( fileSystem->ReadFile( scriptname, NULL, NULL ) > 0 ) {
		gameLocal.program.CompileFile( Awakening_MissionScriptName( scriptname ) );

		// call the main function by default
		func = gameLocal.program.FindFunction( "main" );
		if ( func != NULL ) {
			thread = new idThread( func );
			thread->DelayedStart( 0 );
		}
	}

	Awakening_PrepareM05M06( spawnArgs );

	// call any functions specified in worldspawn
	kv = spawnArgs.MatchPrefix( "call" );
	while( kv != NULL ) {
		func = gameLocal.program.FindFunction( kv->GetValue() );
		if ( func == NULL ) {
			gameLocal.Error( "Function '%s' not found in script for '%s' key on worldspawn", kv->GetValue().c_str(), kv->GetKey().c_str() );
		}

		thread = new idThread( func );
		thread->DelayedStart( 0 );
		kv = spawnArgs.MatchPrefix( "call", kv );
	}
}

void idWorldspawn::SetAmbientSet( const char *name ) {
	if ( !name || !*name || gameLocal.isClient || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ||
		 gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 !idStr::Cmp( name, spawnArgs.GetString( "ambient_current", spawnArgs.GetString( "ambient_default" ) ) ) ) {
		return;
	}
	if ( gameLocal.isMultiplayer && idStr::Length( name ) >= MAX_EVENT_PARAM_SIZE ) {
		gameLocal.Warning( "Ambient sound set exceeds multiplayer event capacity" );
		return;
	}
	// The selection is a global configstring, independent of the trigger's
	// activator and visibility. Campaign saves already retain world spawnArgs.
	spawnArgs.Set( "ambient_current", name );
	if ( gameLocal.isServer && gameLocal.isMultiplayer ) {
		SendAmbientSet( serverReliableSender.To( -1 ) );
	}
}

void idWorldspawn::SendAmbientSet( const idMessageSender &sender ) const {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	// A joining client already has the map default. Only replay the latest
	// selection, even if the trigger that changed it has since been removed.
	const char *name   = spawnArgs.GetString( "ambient_current" );
	const int	length = idStr::Length( name );
	if ( !length || length >= MAX_EVENT_PARAM_SIZE ) {
		return;
	}
	byte	 buffer[ MAX_GAME_MESSAGE_SIZE ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_AMBIENT_SET );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( length, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteData( name, length );
	sender.Send( msg );
}

void idWorldspawn::ReceiveAmbientSet( const idBitMsg &msg ) {
	if ( !gameLocal.isClient || gameLocal.world != this || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	const int length = msg.GetRemainingData( );
	char	  name[ MAX_EVENT_PARAM_SIZE ];
	if ( length > 0 && length < MAX_EVENT_PARAM_SIZE && msg.ReadData( name, length ) == length ) {
		name[ length ] = '\0';
		if ( idStr::Length( name ) == length ) {
			spawnArgs.Set( "ambient_current", name );
		}
	}
}

/*
=================
idWorldspawn::Save
=================
*/
void idWorldspawn::Save( idSaveGame *savefile ) const {
}

/*
=================
idWorldspawn::Restore
=================
*/
void idWorldspawn::Restore( idRestoreGame *savefile ) {
	assert( gameLocal.world == this );
	if ( spawnArgs.FindKey( "script_time_scale" ) ) {
		SetScriptTimeScale( spawnArgs.GetFloat( "script_time_scale" ) );
	}
	jkx::BeginCampaignCvars( gameLocal.CampaignTitle( ) );
	ReadLadders( );
	jkx::InitBreath( spawnArgs );

	// RAVEN BEGIN
	// bdube: gravity change
	if ( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		g_gravity.SetFloat( -gameLocal.GetGravity( ).z );
	} else {
		g_gravity.SetFloat( spawnArgs.GetFloat( "gravity", va( "%f", DEFAULT_GRAVITY ) ) );
	}
// RAVEN END
}

/*
================
idWorldspawn::~idWorldspawn
================
*/
idWorldspawn::~idWorldspawn() {
	if ( scriptTimeScale > 0 && cvarSystem->GetCVarFloat( "timescale" ) == scriptTimeScale ) {
		cvarSystem->SetCVarFloat( "timescale", previousTimeScale );
	}
	delete weather;
	if ( gameLocal.world == this ) {
		jkx::EndCampaignCvars( );
		gameLocal.world = NULL;
	}
}

/*
================
idWorldspawn::Event_Remove
================
*/
void idWorldspawn::Event_StartScore( ) {
	StartMapScore( );
}

void idWorldspawn::Event_Remove( void ) {
	gameLocal.Error( "Tried to remove world" );
}

// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../weapon/SaberBlade.h"
#include "../common/entity/LightStyle.h"
#include "LightSwitch.h"
#include "TargetPolicy.h"

static const idEventDef EV_LightSwitchLink( "<jkxLightSwitchLink>" );
static const idEventDef EV_LightSwitchSample( "<jkxLightSwitchSample>" );
static const idEventDef EV_LightSwitchFollow( "<jkxLightSwitchFollow>" );

CLASS_DECLARATION( idTarget, jkxLightSwitch )
EVENT( EV_Activate, jkxLightSwitch::Event_Activate )
EVENT( EV_LightSwitchLink, jkxLightSwitch::Event_Link )
EVENT( EV_LightSwitchSample, jkxLightSwitch::Event_Sample )
EVENT( EV_LightSwitchFollow, jkxLightSwitch::Event_Follow )
END_CLASS

bool jkxLightSwitch::MiscLight( ) const {
	return !idStr::Icmp( spawnArgs.GetString( "source_classname" ), "misc_dlight" );
}

int jkxLightSwitch::Style( ) const {
	return spawnArgs.GetInt( MiscLight( ) ? "count" : "style" );
}

bool jkxLightSwitch::IsClient( ) const {
	// Only the Outcast MP animation driver runs client-local events after
	// map startup. There is no SP_light switch to override its world style.
	return gameLocal.isClient &&
		   jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK2MP &&
		   spawnArgs.GetBool( "q3_light_driver" );
}

void jkxLightSwitch::Spawn( ) {
	if ( gameLocal.isClient && !IsClient( ) ) {
		return;
	}
	const bool				 misc	 = MiscLight( );
	const bool				 driver	 = spawnArgs.GetBool( "q3_light_driver" );
	const bool				 named	 = *spawnArgs.GetString( "source_targetname" ) != 0;
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( GetGameTitle( ) == jkx::TITLE_UNSET || ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) ||
		 ( driver ? !jkx::WorldLightStyle( Style( ) ) : !jkx::LightSwitchEligible( variant, named, misc ) ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}

	if ( driver ) {
		SetStyle( );
	} else if ( misc ) {
		// SP_misc_dlight installed misc_dlight_use, not misc_dlight_use_old.
		// Its fade durations have no consumer on this path. STARTOFF skips
		// the initial use altogether, leaving the style untouched.
		if ( *spawnArgs.GetString( "source_ownername" ) ) {
			PostEventMS( &EV_LightSwitchFollow, jkx::TARGET_FRAME_TIME );
		}
		if ( jkx::LightStyleStartsOn( spawnArgs.GetInt( "spawnflags" ), true ) ) {
			Event_Activate( this );
		}
	} else {
		enabled = jkx::LightStyleStartsOn( spawnArgs.GetInt( "spawnflags" ) );
		SetStyle( );
	}
}

void jkxLightSwitch::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// Send Raven's normalized channels, never the light's HDR intensity.
	// Native PackColor would wrap components greater than one.
	msg.WriteBits( assigned, 1 );
	if ( assigned ) {
		for ( int i = 0; i < 3; ++i ) {
			msg.WriteByte( idMath::Ftoi( sample[ i ] * 255.0f + 0.5f ) );
		}
	}
}

void jkxLightSwitch::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	const bool active = msg.ReadBits( 1 ) != 0;
	if ( active ) {
		idVec3 value;
		for ( int i = 0; i < 3; ++i ) {
			value[ i ] = float( msg.ReadByte( ) ) / 255.0f;
		}
		if ( !assigned ) {
			FindLights( );
		}
		if ( !assigned || value != sample ) {
			ApplyColor( value );
		}
	} else if ( assigned ) {
		lights.Clear( );
	}
	assigned = active;
}

void jkxLightSwitch::Save( idSaveGame *savefile ) const {
	owner.Save( savefile );
	savefile->WriteBool( enabled );
	savefile->WriteBool( assigned );
	savefile->WriteInt( lights.Num( ) );
	for ( int i = 0; i < lights.Num( ); ++i ) {
		lights[ i ].Save( savefile );
	}
}

void jkxLightSwitch::Restore( idRestoreGame *savefile ) {
	// Spawn arguments retain the copied configstrings. The native event
	// queue resumes sampling and following without running the use script.
	owner.Restore( savefile );
	savefile->ReadBool( enabled );
	savefile->ReadBool( assigned );
	int count;
	savefile->ReadInt( count );
	lights.SetNum( count );
	for ( int i = 0; i < count; ++i ) {
		lights[ i ].Restore( savefile );
	}
}

void jkxLightSwitch::Event_Follow( ) {
	idEntity *entity = owner.GetEntity( );
	if ( entity && entity->GetInstance( ) == GetInstance( ) ) {
		SetOrigin( entity->IsType( idActor::Type ) ? jkx::OutcastActorOrigin( static_cast<const idActor &>( *entity ) )
												   : entity->GetPhysics( )->GetOrigin( ) );
	} else {
		// The first think consumes ownername even on failure. The first
		// position change occurs one more server frame after that lookup.
		const char *name = spawnArgs.GetString( "source_ownername" );
		if ( !name[ 0 ] ) {
			return;
		}
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *candidate = gameLocal.entities[ i ];
			if ( candidate && candidate->GetInstance( ) == GetInstance( ) &&
				 !idStr::Icmp( candidate->spawnArgs.GetString( "source_targetname" ), name ) ) {
				owner = candidate;
				break;
			}
		}
		spawnArgs.Delete( "source_ownername" );
		if ( !owner.GetEntity( ) ) {
			return;
		}
	}
	PostEventMS( &EV_LightSwitchFollow, jkx::TARGET_FRAME_TIME );
}

void jkxLightSwitch::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isClient || IsUseInactive( ) || spawnArgs.GetBool( "q3_light_driver" ) ) {
		return;
	}
	const idStr callback = spawnArgs.GetString( "function" );
	if ( !callback.IsEmpty( ) ) {
		const function_t *function = FindTargetScript( callback, *this );
		if ( function ) {
			idEntityPtr<idEntity> self( this );
			RunTargetScript( function, this, callback, *this );
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
	}
	enabled = !enabled;
	SetStyle( );
}

jkxLightSwitch *jkxLightSwitch::StyleOwner( int style ) const {
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *candidate = gameLocal.entities[ i ];
		if ( candidate && candidate->GetInstance( ) == GetInstance( ) && candidate->IsType( jkxLightSwitch::Type ) ) {
			jkxLightSwitch *controller = static_cast<jkxLightSwitch *>( candidate );
			if ( controller->assigned && controller->Style( ) == style ) {
				return controller;
			}
		}
	}
	return NULL;
}

void jkxLightSwitch::SetStyle( ) {
	const int style = Style( );
	if ( !jkx::ValidLightStyle( style ) ) {
		gameLocal.Warning( "light '%s': invalid style %d", GetName( ), style );
		return;
	}
	const bool		driver	 = spawnArgs.GetBool( "q3_light_driver" );
	jkxLightSwitch *previous = StyleOwner( style );
	if ( previous && driver ) {
		return;
	}
	int source = 0;
	if ( MiscLight( ) ) {
		if ( enabled && GetGameTitle( ) == jkx::GAME_JK3 ) {
			source = spawnArgs.GetInt( "bounceCount" );
		}
	} else {
		source = driver ? style : spawnArgs.GetInt( enabled ? "switch_style" : "style_off" );
	}
	// The source is copied, never linked. Later writes to another style
	// must not change this one. Each instance has its own last writer.
	const jkxLightSwitch *from	   = source ? StyleOwner( source ) : NULL;
	const idDict		 &settings = from ? from->spawnArgs : gameLocal.world->spawnArgs;
	for ( int i = 0; i < 3; ++i ) {
		const char *pattern = source ? jkx::LightStylePattern( settings, source, i ) : enabled ? "z" : "a";
		char		buffer[ 32 ];
		if ( !driver ) {
			idStr::Copynz( buffer, pattern, sizeof( buffer ) );
			pattern = buffer;
		}
		spawnArgs.Set( va( "switched_%d%c", style, "rgb"[ i ] ), pattern );
	}
	if ( previous ) {
		previous->assigned = false;
		previous->CancelEvents( &EV_LightSwitchLink );
		previous->CancelEvents( &EV_LightSwitchSample );
		previous->lights.Clear( );
	}
	assigned = true;
	// Publish the configuration immediately, but wait for all map light
	// entities to spawn before resolving the affected native fixtures.
	PostEventMS( &EV_LightSwitchLink, 0 );
}

void jkxLightSwitch::Event_Link( ) {
	FindLights( );
	if ( lights.Num( ) ) {
		Event_Sample( );
	}
}

void jkxLightSwitch::FindLights( ) {
	const int style = Style( );
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *candidate = gameLocal.entities[ i ];
		if ( !candidate || candidate->GetInstance( ) != GetInstance( ) || !candidate->IsType( idLight::Type ) ) {
			continue;
		}
		const idDict &args = candidate->spawnArgs;
		// Retained ordinary lights also carry style zero. Only converted
		// switchable lights have a full-strength base color at that index.
		if ( args.GetInt( "q3_light_style", "-1" ) == style && ( style || args.FindKey( "q3_light_base" ) ) ) {
			lights.Alloc( ) = static_cast<idLight *>( candidate );
		}
	}
}

void jkxLightSwitch::Event_Sample( ) {
	idVec3 value;
	bool   animated = false;
	for ( int i = 0; i < 3; ++i ) {
		const char *pattern = jkx::LightStylePattern( spawnArgs, Style( ), i );
		value[ i ]			= jkx::LightStyleValue( pattern, gameLocal.time );
		animated |= pattern[ 0 ] && pattern[ 1 ];
	}
	ApplyColor( value );
	if ( animated ) {
		PostEventMS( &EV_LightSwitchSample, 50 - gameLocal.time % 50 );
	}
}

void jkxLightSwitch::ApplyColor( const idVec3 &value ) {
	sample = value;
	for ( int i = 0; i < lights.Num( ); ++i ) {
		idLight *light = lights[ i ].GetEntity( );
		if ( !light || light->GetInstance( ) != GetInstance( ) ) {
			continue;
		}
		idVec3 color;
		if ( !light->spawnArgs.GetVector( "q3_light_base", "1 1 1", color ) ) {
			color = light->spawnArgs.GetVector( "_color", "1 1 1" );
		}
		for ( int channel = 0; channel < 3; ++channel ) {
			color[ channel ] *= value[ channel ];
		}
		if ( light->GetBaseColor( ) != color ) {
			light->SetColor( color.x, color.y, color.z );
		}
		if ( color != vec3_origin && light->spawnArgs.GetBool( "start_off" ) &&
			 !light->spawnArgs.GetBool( "q3_style_awake" ) ) {
			light->spawnArgs.SetBool( "q3_style_awake", true );
			light->On( );
		}
	}
}

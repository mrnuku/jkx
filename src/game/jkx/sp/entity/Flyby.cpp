// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../entity/TargetPolicy.h"
#include "../../weapon/SaberBlade.h"
#include "BreakableModel.h"
#include "Flyby.h"
#include "FlybyAttack.h"

static const idEventDef EV_Flyby( "<jkxFlyby>" );

CLASS_DECLARATION( idMover, jkxFlyby )
EVENT( EV_Flyby, jkxFlyby::Event_Flyby )
EVENT( EV_Activate, jkxFlyby::Event_Activate )
END_CLASS

jkxFlyby::~jkxFlyby( ) {
	ClearLight( );
}

void jkxFlyby::Spawn( ) {
	const jkx::gameTitle_t title = jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer );
	const char			  *model = spawnArgs.GetString( "source_model" );
	const bool bomber = title == jkx::GAME_JK3 && !idStr::Icmp( model, "models/map_objects/ships/tie_bomber.md3" );
	if ( title == jkx::TITLE_UNSET || TargetExcludedOnSkill( spawnArgs ) ||
		 ( !bomber && idStr::Icmp( model, "models/map_objects/ships/tie_fighter.md3" ) ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const char *keys[] = { "def_flyby", "def_flight" };
	for ( int i = 0; i < 2; ++i ) {
		const char *name = spawnArgs.GetString( keys[ i ] );
		if ( *name ) {
			const idDict *binding = gameLocal.FindEntityDefDict( name, false );
			if ( binding ) {
				spawnArgs.SetDefaults( binding );
			} else {
				gameLocal.Warning( "Missing flyby binding '%s' on '%s'", name, GetName( ) );
			}
		}
	}
	if ( spawnArgs.FindKey( "source_angles" ) ) {
		SetAxis( spawnArgs.GetAngles( "source_angles" ).ToMat3( ) );
	}
	const int flags = spawnArgs.GetInt( "source_spawnflags" );
	if ( flags & 128 ) {
		fl.usable = true;
		spawnArgs.SetBool( "player_use_brush", true );
	}
	fl.takedamage = health > 0;
	GetPhysics( )->SetContents( ( flags & 1 ) ? CONTENTS_SOLID
								: health > 0  ? CONTENTS_PROJECTILECLIP | CONTENTS_RENDERMODEL
											  : 0 );
	if ( title == jkx::GAME_JK3 && ( flags & 4096 ) ) {
		Hide( );
		GetPhysics( )->SetContents( 0 );
		GetPhysics( )->SetClipMask( 0 );
	}
	const bool splash = spawnArgs.GetFloat( "splashDamage" ) > 0 && spawnArgs.GetFloat( "splashRadius" ) > 0;
	mode			  = jkx::FlybyMode( title, bomber, splash );
	if ( !splash ) {
		// The large fighter explosion belongs to the splash branch of misc_model_breakable_die.
		spawnArgs.Delete( "fx_break" );
		spawnArgs.Delete( "snd_break" );
	}
	if ( jkx::FlybyEngineLoop( mode, IsHidden( ), spawnArgs.GetBool( "broken" ) ) ) {
		StartSound( "snd_loop", SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL );
	}
	if ( mode == jkx::flyby_t::PAIRED ) {
		BecomeActive( TH_THINK );
	} else if ( bomber || mode == jkx::flyby_t::FIGHTER ) {
		attackDebounceTime = bomber ? gameLocal.time + 1000 : 0;
		PostEventMS( &EV_Flyby, jkx::TARGET_FRAME_TIME );
	}
}

void jkxFlyby::Hide( ) {
	// CG_EntityEffects drops EF_NODRAW loops even while a mover is idle.
	if ( jkx::FlybyEngineLoop( mode, IsHidden( ), spawnArgs.GetBool( "broken" ) ) ) {
		StopSound( SND_CHANNEL_AMBIENT, false );
	}
	idMover::Hide( );
}

void jkxFlyby::Show( ) {
	const bool hidden = IsHidden( );
	idMover::Show( );
	if ( hidden && jkx::FlybyEngineLoop( mode, IsHidden( ), spawnArgs.GetBool( "broken" ) ) ) {
		StartSound( "snd_loop", SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL );
	}
}

void jkxFlyby::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( static_cast<int>( mode ) );
	savefile->WriteVec3( previousOrigin );
	savefile->WriteInt( attackDebounceTime );
	savefile->WriteInt( flySoundDebounceTime );
}

void jkxFlyby::Restore( idRestoreGame *savefile ) {
	int savedMode;
	savefile->ReadInt( savedMode );
	mode = static_cast<jkx::flyby_t>( savedMode );
	savefile->ReadVec3( previousOrigin );
	savefile->ReadInt( attackDebounceTime );
	savefile->ReadInt( flySoundDebounceTime );
	// The event queue owns the pending attack tick. The mover restores
	// the visual bank with its parametric axis offset.
}

void jkxFlyby::ClearLight( ) {
	if ( light != -1 ) {
		gameRenderWorld->FreeLightDef( light );
		light = -1;
	}
}

void jkxFlyby::Think( ) {
	idMover::Think( );
	if ( mode != jkx::flyby_t::PAIRED || IsHidden( ) || spawnArgs.GetBool( "broken" ) ) {
		ClearLight( );
		return;
	}
	renderLight_t signal = { };
	signal.origin		 = GetPhysics( )->GetOrigin( );
	signal.axis			 = mat3_identity;
	signal.pointLight	 = true;
	signal.noShadows	 = true;
	signal.detailLevel	 = DEFAULT_LIGHT_DETAIL_LEVEL;
	signal.shader		 = declManager->FindMaterial( "lights/defaultPointLight" );
	// Raven's packed constantLight stores intensity in four-unit increments.
	signal.lightRadius.Set( 252, 252, 252 );
	signal.shaderParms[ SHADERPARM_RED ]	   = 1.0f;
	signal.shaderParms[ SHADERPARM_GREEN ]	   = 1.0f;
	signal.shaderParms[ SHADERPARM_BLUE ]	   = 1.0f;
	signal.shaderParms[ SHADERPARM_TIMESCALE ] = 1.0f;
	if ( light == -1 ) {
		light = gameRenderWorld->AddLightDef( &signal );
	} else {
		gameRenderWorld->UpdateLightDef( light, &signal );
	}
}

static idVec3 FlybyVelocity( const idVec3 &forward, float speed ) {
	idVec3 velocity = forward * speed;
	for ( int i = 0; i < 3; ++i ) {
		velocity[ i ] = static_cast<int>( velocity[ i ] );
	}
	return velocity;
}

void jkxFlyby::Event_Activate( idEntity *activator ) {
	if ( IsUseInactive( ) || gameLocal.isMultiplayer ) {
		return;
	}
	if ( mode != jkx::flyby_t::PAIRED || spawnArgs.GetBool( "broken" ) ) {
		jkx::UseModel( *this, activator );
		return;
	}
	if ( !activator ) {
		return;
	}
	const idVec3  origin   = GetPhysics( )->GetOrigin( );
	const idMat3 &axis	   = GetPhysics( )->GetAxis( );
	const idVec3  velocity = FlybyVelocity( axis[ 0 ], 3000 );
	idVec3		  right	   = -axis[ 1 ];
	right.z += 2.0f;
	jkx::FlybyShot( *this, origin - 15.0f * right, velocity, true, 0 );
	right.z -= 4.0f;
	jkx::FlybyShot( *this, origin + 15.0f * right, velocity, true, 0 );
}

void jkxFlyby::Event_Flyby( ) {
	if ( health <= 0 ) {
		return;
	}
	PostEventMS( &EV_Flyby, jkx::TARGET_FRAME_TIME );
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player ) {
		if ( mode == jkx::flyby_t::BOMBER ) {
			TieBomberThink( *player );
		} else if ( mode == jkx::flyby_t::FIGHTER ) {
			TieFighterThink( *player );
		}
	}
}

void jkxFlyby::TieFighterThink( idPlayer &player ) {
	const idVec3 origin		   = GetPhysics( )->GetOrigin( );
	idVec3		 playerDir	   = jkx::OutcastActorOrigin( player ) - origin;
	const float	 playerDist	   = playerDir.Normalize( );
	idVec3		 fighterDir	   = origin - previousOrigin;
	previousOrigin			   = origin;
	const float	  fighterSpeed = fighterDir.Normalize( ) * 1000.0f;
	const idMat3 &axis		   = GetPhysics( )->GetAxis( );
	if ( fighterSpeed || spawnArgs.GetBool( "roff_active" ) ) {
		// Raven modulates the banking speed and caps sharp rolls. The
		// next ROFF sample supplies a fresh basis, independent of the bank.
		const float roll = jkx::FighterBank( fighterSpeed * idMath::Sin( 0.3f ), fighterDir * -axis[ 1 ] );
		physicsObj.SetAxisOffset( idAngles( 0, 0, roll ).ToMat3( ) );
		UpdateVisuals( );
	}
	const float approach = playerDir * fighterDir;
	if ( jkx::FighterAttack( playerDist, approach, playerDir * axis[ 0 ], attackDebounceTime, gameLocal.time ) ) {
		const int sound =
			!jk2::RandomInteger( gameLocal.random, 3 ) ? 1 : 2 + jk2::RandomInteger( gameLocal.random, 2 );
		jkx::FlybyShot( *this, origin, FlybyVelocity( axis[ 0 ], 8000 ), false, sound );
		attackDebounceTime = gameLocal.time + 300 + jk2::RandomInteger( gameLocal.random, 1701 );
	}
	const int next = jkx::FighterPass( playerDist, approach, flySoundDebounceTime, gameLocal.time );
	if ( !flySoundDebounceTime && next ) {
		StartSound( va( "snd_pass%d", 1 + jk2::RandomInteger( gameLocal.random, 5 ) ), SND_CHANNEL_VOICE, 0, false,
					NULL );
	}
	flySoundDebounceTime = next;
}

void jkxFlyby::TieBomberThink( idPlayer &player ) {
	const idVec3 origin	  = GetPhysics( )->GetOrigin( );
	const float	 distance = ( jkx::OutcastActorOrigin( player ) - origin ).Length( );
	if ( jkx::BomberAttack( player.health, distance, attackDebounceTime, gameLocal.time ) ) {
		const idMat3 &axis	= GetPhysics( )->GetAxis( );
		idVec3		  right = -axis[ 1 ];
		right.z -= 0.5f;
		jkx::FlybyBomb( *this, origin - 30.0f * right, FlybyVelocity( axis[ 0 ], 300 ) );
		attackDebounceTime = gameLocal.time + 1000;
	}
}

void jkxFlyby::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
					   float damageScale, int location ) {
	if ( !jkx::BreakableAttacker( *this, attacker ) ) {
		return;
	}
	if ( mode == jkx::flyby_t::BOMBER && spawnArgs.GetBool( "heavy_weapon_only", "1" ) ) {
		const idDict *damageDef = gameLocal.FindEntityDefDict( damageDefName, false );
		if ( !damageDef || !damageDef->GetBool( "filter_heavy" ) ) {
			return;
		}
	}
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

bool jkxFlyby::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	return jkx::ModelPain( *this );
}

void jkxFlyby::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	CancelEvents( &EV_Flyby );
	StopSound( SND_CHANNEL_AMBIENT, false );
	ClearLight( );
	jkx::ModelDie( *this, attacker );
}

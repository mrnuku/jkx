// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Projectile.h"
#include "../../../Target.h"
#include "../../OutcastRandom.h"
#include "IonCannon.h"
#include "../../entity/IonCannonPolicy.h"
#include "../../entity/TargetPolicy.h"

CLASS_DECLARATION( idAnimatedEntity, jkxIonCannon )
EVENT( EV_Activate, jkxIonCannon::Event_Activate )
END_CLASS

jkxIonCannon::~jkxIonCannon( ) {
	FreeShield( );
}

void jkxIonCannon::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ||
		 TargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const char	 *binding	  = spawnArgs.GetString( "def_turret" );
	const idDict *attachments = gameLocal.FindEntityDefDict( binding, false );
	if ( !attachments ) {
		gameLocal.Warning( "JKX_ION_CANNON_UNBOUND %s: missing '%s'", GetName( ), binding );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	spawnArgs.SetDefaults( attachments );
	SetModel( spawnArgs.GetString( "model" ) );
	const int idle = animator.GetAnim( "idle" );
	if ( !idle || !animator.GetAnim( "fire" ) ||
		 animator.GetJointHandle( spawnArgs.GetString( "turret_muzzle_joint" ) ) == INVALID_JOINT ||
		 !spawnArgs.FindKey( "turret_muzzle_offset" ) ||
		 spawnArgs.GetVector( "turret_muzzle_direction" ).LengthSqr( ) < 0.99f ) {
		gameLocal.Warning( "JKX_ION_CANNON_UNBOUND %s: missing animation or flash bolt", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	animator.PlayAnim( ANIMCHANNEL_ALL, idle, gameLocal.time, 0 );
	// Academy doubles the visible model, but retains Outcast's unrotated hull.
	GetPhysics( )->SetAxis( mat3_identity );
	GetPhysics( )->SetClipBox( idBounds( idVec3( -141, -148, 0 ), idVec3( 142, 135, 245 ) ), 1.0f );
	GetPhysics( )->SetContents( CONTENTS_BODY | CONTENTS_PROJECTILECLIP | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP );
	UpdateVisuals( );
	health			= spawnArgs.GetInt( "health", "2000" );
	fl.takedamage	= true;
	fl.neverDormant = true;
	cinematic		= true;
	const int flags = spawnArgs.GetInt( "spawnflags" );
	enabled			= !( flags & 1 );
	if ( enabled ) {
		ScheduleShot( );
		BecomeActive( TH_THINK );
	}
	if ( flags & 2 ) {
		count = jk2::RandomInteger( gameLocal.random, 6 );
	}
}

bool jkxIonCannon::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin.Zero( );
	axis = idAngles( spawnArgs.GetVector( "source_angles" ) ).ToMat3( );
	return true;
}

void jkxIonCannon::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( enabled );
	savefile->WriteInt( nextThink );
	savefile->WriteInt( count );
	savefile->WriteInt( painDebounceTime );
}

void jkxIonCannon::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( enabled );
	savefile->ReadInt( nextThink );
	savefile->ReadInt( count );
	savefile->ReadInt( painDebounceTime );
}

void jkxIonCannon::Event_Activate( idEntity *activator ) {
	if ( !fl.takedamage || IsUseInactive( ) ) {
		return;
	}
	enabled = !enabled;
	if ( enabled ) {
		// Resuming skips the ordinary interval but preserves any remaining burst.
		nextThink = gameLocal.time + jkx::TARGET_FRAME_TIME;
		BecomeActive( TH_THINK );
	}
}

void jkxIonCannon::ScheduleShot( ) {
	nextThink = jkx::IonCannonNextShot( gameLocal.time, jkx::IonCannonWait( spawnArgs.GetFloat( "wait" ) ),
										spawnArgs.GetFloat( "random" ), gameLocal.random.CRandomFloat( ) );
}

void jkxIonCannon::Fire( ) {
	const int flags = spawnArgs.GetInt( "spawnflags" );
	if ( jkx::IonCannonPause( flags, count ) ) {
		// Raven permits a burst of zero shots. This tick only resets the count.
		nextThink = jkx::IonCannonBurstPause( gameLocal.time, spawnArgs.GetInt( "delay" ),
											  spawnArgs.GetFloat( "random" ), gameLocal.random.CRandomFloat( ) );
		count	  = jk2::RandomInteger( gameLocal.random, 6 );
		return;
	}
	if ( flags & 2 ) {
		--count;
	}
	idVec3				origin;
	idMat3				axis;
	const jointHandle_t flash = animator.GetJointHandle( spawnArgs.GetString( "turret_muzzle_joint" ) );
	if ( GetJointWorldTransform( flash, gameLocal.time, origin, axis ) ) {
		origin += spawnArgs.GetVector( "turret_muzzle_offset" ) * axis;
		const idVec3 direction = spawnArgs.GetVector( "turret_muzzle_direction" ) * axis;
		gameLocal.PlayEffect( spawnArgs, "fx_ion_fire", origin, direction.ToMat3( ), false );
	}
	// The cannon itself only plays the effect. target2 fires in sync with it.
	idEntityPtr<idEntity> self( this );
	ActivateNamedTargets( spawnArgs.GetString( "source_target2" ), GetName( ), this );
	if ( !self.GetEntity( ) || !fl.takedamage ) {
		return;
	}
	animator.PlayAnim( ANIMCHANNEL_ALL, animator.GetAnim( "fire" ), gameLocal.time, 0 );
	BecomeActive( TH_ANIMATE );
	ScheduleShot( );
}

void jkxIonCannon::Think( ) {
	if ( enabled && nextThink > 0 && nextThink <= gameLocal.time ) {
		idEntityPtr<idEntity> self( this );
		Fire( );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	idAnimatedEntity::Think( );
	UpdateShield( );
	if ( !enabled && painDebounceTime <= gameLocal.time ) {
		BecomeInactive( TH_THINK );
	}
}

bool jkxIonCannon::Shielded( ) const {
	return fl.takedamage && ( spawnArgs.GetInt( "spawnflags" ) & 4 );
}

bool jkxIonCannon::HitShield( const idDict &missile ) {
	// G_MissileImpact starts the shield flash before DEMP2 vetoes the bounce.
	painDebounceTime = gameLocal.time + 1000;
	BecomeActive( TH_THINK );
	return jkx::IonCannonBounce( !idStr::Icmp( missile.GetString( "def_damage" ), "demp2_damage" ),
								 missile.GetBool( "demp2_alt" ) );
}

void jkxIonCannon::FreeShield( ) {
	if ( shieldHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( shieldHandle );
		shieldHandle = -1;
	}
}

void jkxIonCannon::UpdateShield( ) {
	const int remaining = painDebounceTime - gameLocal.time;
	if ( remaining <= 0 || IsHidden( ) || !renderEntity.hModel ) {
		FreeShield( );
		return;
	}
	// CG_General tints a second pass of the current pose. Keep its visual
	// random draw independent of the game clock's burst and firing draws.
	idRandom	   visual( gameLocal.time ^ entityNumber );
	const float	   t					  = float( remaining ) / 1000.0f * jk2::RandomFloat( visual, 0.0f, 1.0f );
	const float	   color				  = float( int( 255.0f * t ) ) / 255.0f;
	renderEntity_t shell				  = renderEntity;
	shell.noShadow						  = true;
	shell.customShader					  = declManager->FindMaterial( spawnArgs.GetString( "mtr_ion_shield" ) );
	shell.shaderParms[ SHADERPARM_RED ]	  = color;
	shell.shaderParms[ SHADERPARM_GREEN ] = color;
	shell.shaderParms[ SHADERPARM_BLUE ]  = color;
	shell.shaderParms[ SHADERPARM_ALPHA ] = 1.0f;
	if ( shieldHandle == -1 ) {
		shieldHandle = gameRenderWorld->AddEntityDef( &shell );
	} else {
		gameRenderWorld->UpdateEntityDef( shieldHandle, &shell );
	}
}

void jkxIonCannon::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						   float damageScale, int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	const idDict *damage = gameLocal.FindEntityDefDict( damageDefName, false );
	// Clearing the heavy restriction leaves the independent saber-only
	// shield in place. Without either flag ordinary damage is allowed.
	if ( !spawnArgs.GetBool( "heavy_weapon_only", "1" ) ) {
		if ( !Shielded( ) || ( damage && damage->GetBool( "filter_saber" ) ) ) {
			idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
		}
		return;
	}
	if ( !inflictor || !inflictor->IsType( idProjectile::Type ) ) {
		return;
	}
	const bool heavy  = damage && damage->GetBool( "filter_heavy" );
	const bool direct = !idStr::Icmp( inflictor->spawnArgs.GetString( "def_damage" ), damageDefName );
	if ( jkx::IonCannonDamage( spawnArgs.GetInt( "spawnflags" ), heavy, direct ) ) {
		idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	}
}

void jkxIonCannon::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	enabled		  = false;
	fl.takedamage = false;
	health		  = 0;
	FreeShield( );
	SetModel( spawnArgs.GetString( "turret_damaged_model" ) );
	idEntityPtr<idEntity> self( this );
	idEntityPtr<idEntity> killer( attacker );
	ActivateNamedTargets( spawnArgs.GetString( "source_target" ), GetName( ), attacker );
	if ( !self.GetEntity( ) ) {
		return;
	}
	StopSound( SND_CHANNEL_ANY, false );
	GetPhysics( )->SetContents( 0 );
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	gameLocal.PlayEffect( spawnArgs, "fx_ion_explode", origin + idVec3( 0, 0, 20 ), mat3_identity, false );
	if ( spawnArgs.GetInt( "splashDamage" ) > 0 && spawnArgs.GetFloat( "splashRadius" ) > 0.0f ) {
		gameLocal.ExplosionDamage( *this, killer.GetEntity( ), killer.GetEntity( ), spawnArgs.GetString( "def_splash" ),
								   origin );
	}
}

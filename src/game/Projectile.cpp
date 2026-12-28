// RAVEN BEGIN
// bdube: note that this file is no longer merged with Doom3 updates
//
// MERGE_DATE 09/30/2004

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"
#include "ai/AI_Manager.h"
#include "mp/match/MatchDeadline.h"
#include "Projectile.h"
#include "jkx/weapon/Blaster.h"
#include "jkx/weapon/ThermalCylinder.h"
#include "jkx/entity/IonCannon.h"
#include "jkx/entity/Push.h"
#include "jkx/mp/Player.h"
#include "jkx/ai/NPC.h"
#include "jkx/jk3mp/SaberMissileImpact.h"
#include "jkx/mp/DuelContact.h"
#include "jkx/mp/DamageContact.h"
#include "jkx/combat/Accuracy.inl"
#include "jkx/weapon/WeaponSaber.h"
#include "jkx/weapon/RocketIntercept.h"
#include "jkx/jk3sp/ai/BobaDust.inl"
#include "jkx/weapon/DeployedCharge.h"
#include "jkx/weapon/Explosive.h"
#include "jkx/common/weapon/MissileBounce.h"
#include "jkx/sp/weapon/MissileImpact.h"
#include "jkx/mp/ObjectTrajectory.h"
#include "jkx/weapon/TurretBolt.h"
#include "jkx/mp/MissileLaunch.inl"
#include "jkx/mp/MissileFlight.inl"
#include "jkx/common/weapon/Ricochet.inl"
#include "jkx/common/weapon/TerminalWall.inl"
#include "jkx/mp/MissileImpact.inl"
#include "jkx/jk3mp/MissileShield.inl"
#include "jkx/jk3mp/vehicle/ShotFlight.inl"
#include "spawner.h"

// Render Raven-style axial bolt layers on the native projectile trajectory.
// Renderer handles are transient and are rebuilt from the saved spawn args.


/*
===============================================================================

	idProjectile

===============================================================================
*/

static const float BOUNCE_SOUND_MIN_VELOCITY	= 200.0f;
static const float BOUNCE_SOUND_MAX_VELOCITY	= 400.0f;
// openQ4: light ids for projectile lights that cast shadows, clear of the
// weapon, actor and classic flash ids
static const int PROJECTILE_LIGHT_ID_BASE		= 0x7d000000;

const idEventDef EV_Explode( "<explode>", NULL );
const idEventDef EV_Fizzle( "<fizzle>", NULL );
const idEventDef EV_RadiusDamage( "<radiusdmg>", "E" );
const idEventDef EV_ResidualDamage ( "<residualdmg>", "E" );
const idEventDef EV_EmitDamage ( "<emitdmg>", "E" );

CLASS_DECLARATION( idEntity, idProjectile )
	EVENT( EV_Explode,			idProjectile::Event_Explode )
	EVENT( EV_Fizzle,			idProjectile::Event_Fizzle )
	EVENT( EV_Touch,			idProjectile::Event_Touch )
	EVENT( EV_RadiusDamage,		idProjectile::Event_RadiusDamage )
	EVENT( EV_ResidualDamage,	idProjectile::Event_ResidualDamage )
	EVENT( EV_EmitDamage,		idProjectile::Event_EmitDamage )
END_CLASS

/*
================
idProjectile::idProjectile
================
*/
idProjectile::idProjectile( void ) {
	methodOfDeath		= -1;
	owner				= NULL;
	memset( &projectileFlags, 0, sizeof( projectileFlags ) );
	damagePower			= 1.0f;

	memset( &renderLight, 0, sizeof( renderLight ) );

	lightDefHandle		= -1;
	lightOffset.Zero();
	lightStartTime		= 0;
	lightEndTime		= 0;
	lightColor.Zero();

	visualAngles.Zero();
	angularVelocity.Zero();
	speed.Init( 0.0f, 0.0f, 0.0f, 0.0f );
	updateVelocity		= false;

	rotation.Init( 0, 0.0f, mat3_identity.ToQuat(), mat3_identity.ToQuat() );

	flyEffect			= NULL;
	flyEffectIsLiquid	= false;
	flyEffectAttenuateSpeed = 0.0f;
	bounceCount			= 0;
	applyRotation		= true;
	clinging			= false;
	lastLiquidOrigin.Zero();
	lastLiquidContents	= 0;
	hasLastLiquid		= false;
	sticky				= false;
	passThroughActors	= false;
	maxPinDistance		= 0.0f;
	pinClipModelId		= 0;
	pinDir.Zero();
	hitCount			= 0;
	state				= SPAWNED;
	
	fl.networkSync		= true;

	prePredictTime		= 0;
	deadReckonPrestep	= 0;

	syncPhysics			= false;

	launchTime			= 0;
	launchOrig			= vec3_origin;
	launchDir			= vec3_origin;
	launchSpeed			= 0.0f;

	playedDamageEffect = false;
	
	predictedProjectiles = false;
}

/*
================
idProjectile::Spawn
================
*/
void idProjectile::Spawn( void ) {
 	physicsObj.SetSelf( this );
// RAVEN BEGIN
// mwhitlock: Dynamic memory consolidation
	RV_PUSH_HEAP_MEM(this);
// RAVEN END
 	physicsObj.SetClipModel( new idClipModel( GetPhysics()->GetClipModel() ), 1.0f );
// RAVEN BEGIN
// mwhitlock: Dynamic memory consolidation
	RV_POP_HEAP();
// RAVEN END
 	physicsObj.SetContents( 0 );
 	physicsObj.SetClipMask( 0 );
 	physicsObj.PutToRest();
 	SetPhysics( &physicsObj );
	prePredictTime = spawnArgs.GetInt( "predictTime", "0" );
	// Set here rather than in Launch: the terminal-state reconstructions in
	// ReadFromSnapshot rebuild a projectile without Launch ever having run, and they
	// dead reckon too.
	deadReckonPrestep = prePredictTime;
	syncPhysics = spawnArgs.GetBool( "net_syncPhysics", "0" );

	if ( gameLocal.isClient ) {
		Hide();
	}

	// the campaign never predicts projectiles, whatever the archived cvar says
	predictedProjectiles = gameLocal.IsMultiplayerMode() && g_predictedProjectiles.GetBool();
}

// The value a campaign save stores for idProjectile::STUCK (see Save).
static const int PROJECTILE_SAVED_STUCK = 5;

/*
================
idProjectile::Save
================
*/
void idProjectile::Save( idSaveGame *savefile ) const {
	int packedFlags;
	
	savefile->WriteInt( methodOfDeath );				// cnicholson: Added unsaved var
	owner.Save( savefile );
	packedFlags = 0;
	packedFlags |= projectileFlags.detonate_on_world ? BIT( 0 ) : 0;
	packedFlags |= projectileFlags.detonate_on_actor ? BIT( 1 ) : 0;
	packedFlags |= projectileFlags.detonate_on_bounce ? BIT( 2 ) : 0;
	packedFlags |= projectileFlags.randomShaderSpin ? BIT( 3 ) : 0;
	packedFlags |= projectileFlags.isTracer ? BIT( 4 ) : 0;
	savefile->WriteInt( packedFlags );
	savefile->WriteFloat( damagePower );

   	savefile->WriteRenderLight( renderLight );

   	savefile->WriteInt( ( int )lightDefHandle );
	savefile->WriteVec3( lightOffset );
 	savefile->WriteInt( lightStartTime );
 	savefile->WriteInt( lightEndTime );
 	savefile->WriteVec3( lightColor );

	savefile->WriteStaticObject( physicsObj );

	savefile->WriteAngles( visualAngles );				// cnicholson: added unsaved var
	savefile->WriteAngles( angularVelocity );			// cnicholson: moved var

	// Save speed
	savefile->WriteBool ( updateVelocity );
	savefile->WriteFloat( speed.GetStartTime() );
	savefile->WriteFloat( speed.GetDuration() );
	savefile->WriteFloat( speed.GetStartValue() );
	savefile->WriteFloat( speed.GetEndValue() );	

	// rotation; this is a class, so it doesnt get saved here

	flyEffect.Save( savefile );							// cnicholson: added unsaved var
	savefile->WriteFloat( flyEffectAttenuateSpeed );	// cnicholson: added unsaved var
	savefile->WriteInt ( bounceCount );
	savefile->WriteInt ( hitCount );

	// openQ4 (CORE-07): saves keep the single-player numbering, in which STUCK
	// followed EXPLODED. IMPACTED is a predicted multiplayer state, never saved.
 	savefile->WriteInt( state == STUCK ? PROJECTILE_SAVED_STUCK : (int)state );
}

/*
================
idProjectile::Restore
================
*/
void idProjectile::Restore( idRestoreGame *savefile ) {
	ReadStickSettings();
	hasLastLiquid = false;
	lastLiquidContents = 0;
	lastLiquidOrigin.Zero();
	float	fset;
	int		packedFlags;
	idVec3	temp;

	savefile->ReadInt( methodOfDeath );					// cnicholson: Added unrestored var
	owner.Restore( savefile );
	if ( savefile->GetOpenQ4SaveGameCompatibilityVersion() >= OPENQ4_SAVEGAME_TYPED_COMPATIBILITY_VERSION ) {
		savefile->ReadInt( packedFlags );
		projectileFlags.detonate_on_world = ( packedFlags & BIT( 0 ) ) != 0;
		projectileFlags.detonate_on_actor = ( packedFlags & BIT( 1 ) ) != 0;
		projectileFlags.detonate_on_bounce = ( packedFlags & BIT( 2 ) ) != 0;
		projectileFlags.randomShaderSpin = ( packedFlags & BIT( 3 ) ) != 0;
		projectileFlags.isTracer = ( packedFlags & BIT( 4 ) ) != 0;
	} else {
		savefile->Read( &projectileFlags, sizeof( projectileFlags ) );
	}
	savefile->ReadFloat( damagePower );

	savefile->ReadRenderLight( renderLight );
	// Saved handles only describe presence; cleanup must own current renderer IDs.
	int savedLightDefHandle;
	savefile->ReadInt( savedLightDefHandle );
	if ( savedLightDefHandle != -1 ) {
		//get the handle again as it's out of date after a restore!
		lightDefHandle = gameRenderWorld->AddLightDef( &renderLight );
	}
	savefile->ReadVec3( lightOffset );
 	savefile->ReadInt( lightStartTime );
 	savefile->ReadInt( lightEndTime );
 	savefile->ReadVec3( lightColor );

	// Restore the physics
	savefile->ReadPhysicsObject( physicsObj, this );
	RestorePhysics ( &physicsObj );

	savefile->ReadAngles( visualAngles );				// cnicholson: added unrestored var
	savefile->ReadAngles( angularVelocity );			// cnicholson: moved var

	// Restore speed
	savefile->ReadBool ( updateVelocity );
	savefile->ReadFloat( fset );
	speed.SetStartTime( fset );
	savefile->ReadFloat( fset );
	speed.SetDuration( fset );
	savefile->ReadFloat( fset );
	speed.SetStartValue( fset );
	savefile->ReadFloat( fset );
	speed.SetEndValue( fset );
	
	// rotation?

	flyEffect.Restore( savefile );						// cnicholson: added unrestored var
	savefile->ReadFloat( flyEffectAttenuateSpeed );		// cnicholson: added unsaved var
	savefile->ReadInt ( bounceCount );
	savefile->ReadInt ( hitCount );

	int savedState;
	savefile->ReadInt( savedState );
	state = ( savedState == PROJECTILE_SAVED_STUCK ) ? STUCK : (projectileState_t)savedState;

	// openQ4: not saved. An exploded projectile that is still shown is a clinging burst glob,
	// bound to what it clings to or falling from it (ClingTo); its bind and hidden state
	// were restored with the entity.
	clinging = ( state == EXPLODED && !IsHidden() );
}

/*
================
idProjectile::GetOwner
================
*/
idEntity *idProjectile::GetOwner( void ) const {
	return owner.GetEntity();
}

/*
================
idProjectile::SetSpeed
================
*/
void idProjectile::SetSpeed( float s, int accelTime ) {
	idVec3 vel;
	vel = physicsObj.GetLinearVelocity();
	vel.Normalize();
	speed.Init( gameLocal.time, accelTime, speed.GetCurrentValue(gameLocal.time), s );

	if ( accelTime > 0 ) {
		updateVelocity = true;
	} else {
		updateVelocity = false;
	}

	// Update the velocity to match the direction we are facing and include any accelerations
	physicsObj.SetLinearVelocity( speed.GetCurrentValue( gameLocal.time ) * vel );			
}

/*
================
idProjectile::Create
================
*/
void idProjectile::Create( idEntity* _owner, const idVec3 &start, const idVec3 &dir, idEntity* ignore, idEntity* extraPassEntity ) {
	InheritGameTitle( _owner );
	idDict		args;
	idStr		shaderName;
	idVec3		light_color;
	idVec3		light_offset;
	idVec3		tmp;
	idMat3		axis;
	
	Unbind();

	axis = dir.ToMat3();

 	physicsObj.SetOrigin( start );
 	physicsObj.SetAxis( axis );

 	physicsObj.GetClipModel()->SetOwner( ignore ? ignore : _owner );
	physicsObj.extraPassEntity = extraPassEntity;

	owner = _owner;

	memset( &renderLight, 0, sizeof( renderLight ) );
	shaderName = spawnArgs.GetString( "mtr_light_shader" );
	if ( *shaderName ) {
		renderLight.shader = declManager->FindMaterial( shaderName, false );
		renderLight.pointLight = true;
		renderLight.lightRadius[0] =
		renderLight.lightRadius[1] =
		renderLight.lightRadius[2] = spawnArgs.GetFloat( "light_radius" );
		spawnArgs.GetVector( "light_color", "1 1 1", light_color );
		renderLight.shaderParms[0] = light_color[0];
		renderLight.shaderParms[1] = light_color[1];
		renderLight.shaderParms[2] = light_color[2];
		renderLight.shaderParms[3] = 1.0f;
// RAVEN BEGIN
// dluetscher: added detail levels to render lights
		renderLight.detailLevel = DEFAULT_LIGHT_DETAIL_LEVEL;
// dluetscher: set the projectile lights to be no shadows
		renderLight.noShadows = !G_DynamicLightShadowsEnabled();
// RAVEN END
	}
// openQ4 BEGIN
	// With no authored light, the classic layer decides whether this is a
	// bright projectile and gives it an asset-matched dlight to carry.
	else {
		G_ClassicProjectileLight( spawnArgs, renderLight );
	}
// openQ4 END

	// Match the native NPC muzzle flash to its converted bolt flight light.
	// Players already submit their weapon flash; never create a second one here.
	if ( _owner != NULL && !_owner->IsType( idPlayer::GetClassType( ) ) &&
		 IsType( jkxBoltProjectile::GetClassType( ) ) && gameLocal.world != NULL && !gameLocal.isMultiplayer &&
		 GetGameTitle( ) != jkx::TITLE_UNSET && spawnArgs.GetString( "def_bolt" )[ 0 ] != '\0' &&
		 renderLight.shader != NULL && g_muzzleFlash.GetBool( ) && !g_perfTest_weaponNoFX.GetBool( ) ) {
		const float	 radius = spawnArgs.GetFloat( "light_radius" );
		const idVec3 color	= spawnArgs.GetVector( "light_color" );
		if ( radius > 0.0f && radius <= 256.0f && color.x >= 0.0f && color.x <= 1.0f && color.y >= 0.0f &&
			 color.y <= 1.0f && color.z >= 0.0f && color.z <= 1.0f ) {
			idDict flashArgs;
			flashArgs.SetVec4( "flashColor", idVec4( color.x, color.y, color.z, 1.0f ) );
			flashArgs.SetFloat( "flashRadius", radius );
			G_ClassicMuzzleFlash( flashArgs, start );
			_owner->spawnArgs.SetVector( "muzzle_color", color );
			_owner->spawnArgs.SetVector( "muzzle_origin", start );
			_owner->spawnArgs.SetInt( "muzzle_time", gameLocal.time );
		}
	}

	// openQ4: a projectile whose light casts shadows keeps its own model out of
	// them; the light sits inside it.  Stock projectile defs already say
	// "noshadows", but a mod's need not.
	if ( renderLight.shader && !renderLight.noShadows ) {
		renderLight.lightId = PROJECTILE_LIGHT_ID_BASE + entityNumber;
		renderEntity.suppressShadowInLightID = renderLight.lightId;
	}

	spawnArgs.GetVector( "light_offset", "0 0 0", lightOffset );

	lightStartTime = 0;
	lightEndTime = 0;

	damagePower = 1.0f;

 	UpdateVisuals();

	state = CREATED;
}

/*
=================
idProjectile::~idProjectile
=================
*/
idProjectile::~idProjectile() {
	StopSound( SND_CHANNEL_ANY, false );
	FreeLightDef();
	SetPhysics( NULL );
}

/*
=================
idProjectile::FreeLightDef
=================
*/
void idProjectile::FreeLightDef( void ) {
	if ( lightDefHandle != -1 ) {
		gameRenderWorld->FreeLightDef( lightDefHandle );
		lightDefHandle = -1;
	}
}

/*
=================
idProjectile::DeadReckonOrigin

Where the server's copy of this projectile is at atTime, reproduced analytically.

The server folds the def's predictTime into the projectile's FIRST physics step.  Launch
records launchOrig before any physics has run and latches predictTime; the projectile is
appended to gameLocal.activeEntities by BecomeActive and is therefore visited on its own
launch frame by the forward walk in idGameLocal::RunFrame; and idEntity::RunPhysics
evaluates ( endTime - startTime + predictTime ) once and clears it.  So the authoritative
trajectory is launchOrig + v * ( t - launchTime + tic + prestep ).  This helper supplies
the prestep, and every caller is followed by exactly one RunPhysics tic which supplies
the tic.

Every copy of this expression used to omit the prestep, so a client drew
projectile_rocket_mp 46.75 units short of the server for the projectile's whole flight
and snapped backward by that amount on its second visible frame.  Measured on a listen
server, as the flight time the travelled distance implies minus the flight time actually
elapsed: server 65-66 ms, remote client 13-15 ms.
=================
*/
idVec3 idProjectile::DeadReckonOrigin( int atTime ) const {
	// Clamped because a snapshot whose gameTime equals launchTime - ClientReadSnapshot
	// winds the clock back - would otherwise seed a negative flight time and place a
	// nailgun or hyperblaster bolt behind the muzzle, inside the shooter's own bounds.
	const int flightMS = Max( 0, atTime - launchTime + deadReckonPrestep );
	if ( !syncPhysics && jkx::AcceleratedMissileMP( *this ) ) {
		const int elapsed = Max( 0, atTime - launchTime );
		idVec3	  origin  = launchOrig + MS2SEC( elapsed ) * launchSpeed * launchDir;
		origin.z += jkx::MissileFallMP( elapsed, gameLocal.GetMSec( ) );
		return origin;
	}
	return launchOrig + ( flightMS * 0.001f ) * launchSpeed * launchDir;
}

namespace jkx {
static bool ConcussionMissileJK3MP( const idProjectile &missile ) {
	return gameLocal.isMultiplayer && missile.GetGameTitle( ) == GAME_JK3 &&
		   !idStr::Icmp( missile.spawnArgs.GetString( "def_damage" ), "concussion_arena_damage" );
}
} // namespace jkx

/*
=================
idProjectile::Launch
=================
*/
void idProjectile::Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, const float timeSinceFire, const float dmgPower ) {
	float			fuse;
	idVec3			velocity;
	float			linear_friction;
	float			angular_friction;
	float			contact_friction;
	float			bounce;
	float			mass;
	float			gravity;
	float			temp, temp2;
	idVec3			gravVec;
	idVec3			tmp;
	int				contents;
 	int				clipMask;

 	// allow characters to throw projectiles during cinematics, but not the player
 	if ( owner.GetEntity() && !owner.GetEntity()->IsType( idPlayer::GetClassType() ) ) {
 		cinematic = owner.GetEntity()->cinematic;
 	} else {
 		cinematic = false;
 	} 

	// Set the damage
	damagePower = dmgPower;

	if ( !spawnArgs.GetFloat( "speed", "0", temp ) ) {
		spawnArgs.GetVector( "velocity", "0 0 0", tmp );
		temp = tmp[0];
	} else {
		float speedRandom;
		if ( !spawnArgs.GetFloat( "speedRandom", "0", speedRandom ) ) {
			temp += gameLocal.random.CRandomFloat()*speedRandom;
		}
	}
	if ( !spawnArgs.GetFloat( "speed_end", "0", temp2 ) ) {
		temp2 = temp;
	}
	float speedDuration;
	speedDuration = SEC2MS( spawnArgs.GetFloat( "speed_duration", "0" ) );
	speed.Init( gameLocal.time, speedDuration, temp, temp2 );
	if ( speedDuration > 0 && temp != temp2 ) {
		// only support constant velocity projectiles in MP
		// ( we also assume that no MP projectiles use speedRandom )
		assert( !gameLocal.isServer );
		updateVelocity = true;
	}
	launchSpeed = temp;

	spawnArgs.GetAngles( "angular_velocity", "0 0 0", angularVelocity );

	linear_friction		= spawnArgs.GetFloat( "linear_friction" );
	angular_friction	= spawnArgs.GetFloat( "angular_friction" );
	contact_friction	= spawnArgs.GetFloat( "contact_friction" );
	bounce				= spawnArgs.GetFloat( "bounce" );
	mass				= spawnArgs.GetFloat( "mass" );
	gravity				= spawnArgs.GetFloat( "gravity" );
	fuse				= spawnArgs.GetFloat( "fuse" ) + ( spawnArgs.GetFloat( "fuse_random", "0" ) * gameLocal.random.RandomFloat() );
	bounceCount			= spawnArgs.GetInt( "bounce_count", "-1" );
	if ( spawnArgs.GetBool( "bowcaster_alt" ) ) {
		bounceCount = 3;
	} else if ( jkx::FlechetteGrenadeMP( *this ) ) {
		bounceCount = 50;
		jkx::FlechetteBaseMP( *this, start );
	}
	ReadStickSettings();
	
	//spawn impact entity information
	// openQ4: The Awakening's projectiles name it "impactEntity" (the goob gun's
	// glob burst); its game code read that key only. Network play keeps the
	// multiplayer library's def_impactEntity alone.
	impactEntity				= gameLocal.isMultiplayer ? spawnArgs.GetString("def_impactEntity","")
		: spawnArgs.GetString("def_impactEntity", spawnArgs.GetString("impactEntity",""));
	numImpactEntities			= spawnArgs.GetInt("numImpactEntities","0");
	ieMinPitch					= spawnArgs.GetInt("ieMinPitch","0");
	ieMaxPitch					= spawnArgs.GetInt("ieMaxPitch","0");
	ieSlicePercentage			= spawnArgs.GetFloat("ieSlicePercentage","0.0");
	
	projectileFlags.detonate_on_world	= spawnArgs.GetBool( "detonate_on_world" );
	projectileFlags.detonate_on_actor	= spawnArgs.GetBool( "detonate_on_actor" );
	projectileFlags.randomShaderSpin	= spawnArgs.GetBool( "random_shader_spin" );
	projectileFlags.detonate_on_bounce  = spawnArgs.GetBool( "detonate_on_bounce" );

	lightStartTime = 0;
	lightEndTime = 0;

	impactedEntity = 0;

	if ( health ) {
		fl.takedamage = true;
	}

// RAVEN BEGIN
// abahr:
	gravVec = ( idMath::Fabs(gravity) > VECTOR_EPSILON ) ? gameLocal.GetCurrentGravity(this) * gravity : vec3_zero;
// RAVEN END
	if ( gameLocal.isMultiplayer &&
		 ( spawnArgs.GetBool( "repeater_alt" ) || spawnArgs.GetBool( "flechette_grenade" ) ) ) {
		gravVec = jkx::TrajectoryGravity( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), gravVec );
	} else if ( gameLocal.isClient && !syncPhysics && gameLocal.world && spawnArgs.GetBool( "flechette_pellet" ) &&
				gameLocal.world->MissileSpeedMP( gameLocal.GetSpawnId( this ), launchTime ).shrapnelGravity ) {
		// First visibility can be mid-bounce. Skip the linear muzzle
		// prestep before RestoreForceMissileMP samples this flight leg.
		gravVec = jkx::TrajectoryGravity( gameLocal.GameVariant( ), gravVec );
	}

	Unbind();

	contents = 0;
	clipMask = GetClipMask( &spawnArgs );

	if ( gameLocal.isMultiplayer &&
		 jkx::RocketBodyTraceMP( gameLocal.GameVariant( ), !idStr::Icmp( GetEntityDefName( ), "rocket_projectile" ),
								 !idStr::Icmp( GetEntityDefName( ), "rocket_guided" ) ) ) {
		// Keep projectile and map clip bits from the native launch mask.
		clipMask = ( clipMask & ~MASK_SHOT_RENDERMODEL ) | MASK_SHOT_BOUNDINGBOX;
	}

	if ( jkx::ConcussionMissileJK3MP( *this ) ) {
		// Academy's primary traces CONTENTS_LIGHTSABER even though MOD_CONC
		// excludes both saber reflection branches in G_MissileImpact.
		clipMask |= jkxSaberMoveController::HELD_GUARD_CONTENTS;
	} else if ( jk2::ExplodesOnSaberGuard( spawnArgs ) ||
				( IsType( jkxBoltProjectile::Type ) && !spawnArgs.GetString( "def_splash_damage" )[ 0 ] &&
				  ( jk2::SaberMissileWeapon( spawnArgs ) != jkx::weapon_t::WP_NONE ||
					spawnArgs.GetBool( "shield_reflectable", "1" ) ) ) ) {
		if ( !gameLocal.isMultiplayer || ( !jk2::ExplodesOnSaberGuard( spawnArgs ) &&
										   jk2::SaberMissileWeapon( spawnArgs ) != jkx::weapon_t::WP_DEMP2 ) ) {
			clipMask |= jkxSaberMoveController::HELD_GUARD_CONTENTS;
		}
	}

	if ( spawnArgs.GetBool( "corpse_impacts" ) && !spawnArgs.GetBool( "flechette_grenade" ) &&
		 gameLocal.world != NULL && !gameLocal.isMultiplayer && GetGameTitle( ) != jkx::TITLE_UNSET ) {
		clipMask |= CONTENTS_CORPSE;
	}

	if ( spawnArgs.GetBool( "detonate_on_trigger" ) ) {
		contents |= CONTENTS_TRIGGER;
	}

 	if ( !spawnArgs.GetBool( "no_contents", "1" ) ) {
 		contents |= CONTENTS_PROJECTILE;
 	}

	jkx::ArmRocketJK3MP( *this, contents );

	// don't do tracers on client, we don't know origin and direction
	if ( spawnArgs.GetBool( "tracers" ) && gameLocal.random.RandomFloat() > 0.5f ) {
		SetModel( spawnArgs.GetString( "model_tracer" ) );
		projectileFlags.isTracer = true;
	}

	physicsObj.SetMass( mass );
	physicsObj.SetFriction( linear_friction, angular_friction, contact_friction );
	physicsObj.SetBouncyness( bounce, !projectileFlags.detonate_on_bounce );
	physicsObj.SetGravity( gravVec );
	physicsObj.SetContents( contents );
	// Liquid surfaces are presentation boundaries, not physical blockers. Surface crossings are
	// detected from the travelled segment in Think so the projectile can splash without being
	// repeatedly clipped back onto the same contents plane.
	physicsObj.SetClipMask( clipMask );
	idVec3 launchPoint = start;
	velocity		   = dir * speed.GetCurrentValue( gameLocal.time ) + pushVelocity;
	if ( gameLocal.isMultiplayer && IsType( jkxBoltProjectile::Type ) && !IsType( jkxTurretBolt::Type ) ) {
		launchPoint.SnapInt( );
		velocity = jkx::MissileVelocityMP( dir, speed.GetCurrentValue( gameLocal.time ) );
	}
	physicsObj.SetLinearVelocity( velocity );
	physicsObj.SetOrigin( launchPoint );
	physicsObj.SetAxis( dir.ToMat3() );
	
	if ( !gameLocal.isClient ) {
		if ( fuse <= 0 ) {
			// run physics for 1 second
			RunPhysics();
			PostEventMS( &EV_Remove, spawnArgs.GetInt( "remove_time", "1500" ) );
		} else if ( spawnArgs.GetBool( "detonate_on_fuse" ) ) {
			fuse -= timeSinceFire;
			if ( fuse < 0.0f ) {
				fuse = 0.0f;
			}
			PostEventSec( &EV_Explode, fuse );
		} else if ( !IsType( jkxDeployedCharge::Type ) ) {
			// Deployed charges replace the missile think function on contact.
			// Their own timers cover flight, attachment and manual detonation.
			fuse -= timeSinceFire;
			if ( fuse < 0.0f ) {
				fuse = 0.0f;
			}
			PostEventSec( &EV_Fizzle, fuse );
		}
	}

	idQuat q( dir.ToMat3().ToQuat() );
	rotation.Init( gameLocal.GetTime(), 0.0f, q, q );

	if ( projectileFlags.isTracer ) {
		StartSound( "snd_tracer", SND_CHANNEL_BODY, 0, false, NULL );
	} else {
		StartSound( "snd_fly", SND_CHANNEL_BODY, 0, false, NULL );
	}

	// used for the plasma bolts but may have other uses as well
	if ( projectileFlags.randomShaderSpin ) {
		float f = gameLocal.random.RandomFloat();
		f *= 0.5f;
		renderEntity.shaderParms[SHADERPARM_DIVERSITY] = f;
	}

 	UpdateVisuals();

	// Make sure these come after update visuals so the origin and axis are correct
	PlayEffect( "fx_launch", renderEntity.origin, renderEntity.axis );
	
	flyEffect = PlayEffect( "fx_fly", renderEntity.origin, renderEntity.axis, true );
	if ( !flyEffect ) {
		const char* classname = spawnArgs.GetString( "classname" );
		if ( g_grenadeTrail.GetBool() && !idStr::Icmpn( classname, "projectile_grenade", 18 ) ) {
			const idDecl* grenadeTrail = ( const idDecl * )declManager->FindEffect( "effects/weapons/grenadelauncher/trail_mp", false );
			if ( !grenadeTrail ) {
				grenadeTrail = ( const idDecl * )declManager->FindEffect( "effects/weapons/grenadelauncher/trail", false );
			}
			if ( grenadeTrail ) {
				flyEffect = PlayEffect( grenadeTrail, renderEntity.origin, renderEntity.axis, true );
			}
		}
	}
	flyEffectAttenuateSpeed = spawnArgs.GetFloat( "flyEffectAttenuateSpeed", "0" );

	state = LAUNCHED;

	hitCount = 0;
	if ( !gameLocal.isMultiplayer && owner && owner->IsType( idPlayer::Type ) &&
		 owner->GetGameTitle( ) != jkx::TITLE_UNSET &&
		 jkx::MountedAccuracyWeapon( spawnArgs.GetString( "def_damage" ) ) ) {
		jkx::RecordMissionShots( *static_cast<idPlayer *>( owner.GetEntity( ) ), 1 );
	}

	// Only the server integrates the prestep through physics.  A client reproduces it
	// analytically in DeadReckonOrigin, and letting its own RunPhysics consume
	// predictTime as well puts the first visible frame 50 ms ahead and every frame after
	// it 46.75 units behind.  isClient is false on a listen server, so the host keeps the
	// authoritative behaviour.
	predictTime = gameLocal.isClient ? 0 : prePredictTime;

	if ( spawnArgs.GetFloat( "delay_emit_damage" ) > 0.0f ) {
		PostEventSec( &EV_EmitDamage, spawnArgs.GetFloat( "wait_emit_damage", "0" ), this );
	}

	if ( gameLocal.isServer ) {
		// store launch information for networking
		launchTime = gameLocal.time;
		launchOrig = physicsObj.GetOrigin();
		launchDir = dir;
	} else {
		if ( predictedProjectiles && ( syncPhysics || !jkx::AcceleratedMissileMP( *this ) ) ) {
			physicsObj.Evaluate( gameLocal.time - launchTime + deadReckonPrestep, gameLocal.time );
		}
	}

	if ( g_perfTest_noProjectiles.GetBool() ) {
		PostEventMS( &EV_Remove, 0 );
	}
}

/*
================
idProjectile::Think
================
*/
void idProjectile::Think( void ) {
	// run physics
	if ( thinkFlags & TH_PHYSICS ) {
		const idVec3 previousOrigin = physicsObj.GetOrigin();
		int previousLiquid = 0;
		if ( !gameLocal.isClient ) {
			if ( hasLastLiquid && previousOrigin == lastLiquidOrigin ) {
				previousLiquid = lastLiquidContents;
			} else {
				previousLiquid = gameLocal.LiquidContentsAtPoint( previousOrigin, this );
			}
		}

		// Update the velocity to match the changing speed
		if ( updateVelocity ) {
			idVec3 vel;
			vel = physicsObj.GetLinearVelocity ( );
			vel.Normalize ( );
			physicsObj.SetLinearVelocity ( speed.GetCurrentValue ( gameLocal.time ) * vel );			
			if ( speed.IsDone ( gameLocal.time ) ) {
				updateVelocity = false;
			}
		}

		RunProjectilePhysics( );

		// SlideMove can put shrapnel or a grenade to rest during contact.
		// The particle then applies its final gravity impulse. A stationary
		// missile must not be a moving target for Force or saber reflection.
		if ( state == LAUNCHED && physicsObj.IsAtRest( ) && !physicsObj.GetLinearVelocity( ).IsZero( ) &&
			 jkx::FlechetteFlightMP( *this ) ) {
			physicsObj.PutToRest( );
		}

		// FinishProjectile applies lift after Launch. Publish the actual
		// first step (including random speed) or the new post-bounce leg
		// only after the native particle has consumed its gravity impulse.
		if ( gameLocal.isServer && !syncPhysics && state == LAUNCHED && launchTime == gameLocal.time &&
			 gameLocal.world && jkx::AcceleratedMissileMP( *this ) && !physicsObj.IsAtRest( ) && IsMovingMissile( ) ) {
			launchOrig		  = physicsObj.GetOrigin( );
			launchDir		  = physicsObj.GetLinearVelocity( );
			launchSpeed		  = launchDir.Normalize( );
			deadReckonPrestep = 0;
			gameLocal.world->SetMissileSpeedMP( *this, launchSpeed );
		}

		if ( !gameLocal.isMultiplayer && gameLocal.gameTitle != jkx::TITLE_UNSET && state == LAUNCHED &&
			 jkxPush::MassiveMissile( *this ) ) {
			jkxPush::MoverTouchPushTriggers( *this, previousOrigin );
		}

		// openQ4: how far this projectile has travelled along its launch direction, expressed as
		// the flight time that displacement implies, minus the flight time actually elapsed.  Both
		// ends derive it from the same replicated launchOrig/launchTime/launchDir, so the server's
		// figure and a client's are directly comparable with nothing added to the wire.
		if ( gameLocal.isMultiplayer && g_projectilePredictionDebug.GetInteger() > 0 && state == LAUNCHED && launchSpeed > 1.0f ) {
			const float along = ( GetPhysics()->GetOrigin() - launchOrig ) * launchDir;
			const int offsetMS = idMath::Ftoi( ( along / launchSpeed ) * 1000.0f ) - ( gameLocal.time - launchTime );
			gameLocal.Printf( "MPProj: %s ent=%d client=%d offsetMS=%d prestep=%d\n",
				GetEntityDefName(), entityNumber, gameLocal.isClient ? 1 : 0, offsetMS, prePredictTime );
		}

// openQ4 BEGIN
		// The physics mask deliberately excludes liquids. Compare the endpoints of this frame's
		// movement to find entry and exit crossings, place a splash on the actual boundary, and
		// leave the projectile's velocity untouched.
		// Server only: a client reaches this through ClientPredictionThink on a straight,
		// unclipped dead-reckoned line, so it would splash on boundaries the authoritative
		// trajectory never crossed, and it would splash again when the server's broadcast
		// arrived.  The broadcast is the copy that is right for everyone, including clients
		// that are not simulating this projectile.
		const idVec3 currentOrigin = physicsObj.GetOrigin();
		int currentLiquid = 0;
		if ( !gameLocal.isClient && currentOrigin == previousOrigin ) {
			currentLiquid = previousLiquid;
		} else if ( hasLastLiquid && currentOrigin == lastLiquidOrigin ) {
			currentLiquid = lastLiquidContents;
		} else {
			currentLiquid = gameLocal.LiquidContentsAtPoint( currentOrigin, this );
		}
		lastLiquidOrigin = currentOrigin;
		lastLiquidContents = currentLiquid;
		hasLastLiquid = true;
		if ( !gameLocal.isClient && previousLiquid != currentLiquid ) {
			const int crossedLiquid = previousLiquid ? previousLiquid : currentLiquid;
			const idVec3 insidePoint = currentLiquid ? currentOrigin : previousOrigin;
			const idVec3 outsidePoint = currentLiquid ? previousOrigin : currentOrigin;
			const idVec3 surfacePoint = gameLocal.LiquidBoundaryBetween( insidePoint, outsidePoint, crossedLiquid, this );
			idVec3 surfaceNormal = currentOrigin - previousOrigin;
			if ( surfaceNormal.Normalize() <= 0.0f ) {
				surfaceNormal.Set( 0.0f, 0.0f, 1.0f );
			} else if ( currentLiquid ) {
				surfaceNormal = -surfaceNormal;
			}
			// A volume crossing always uses the shared splash and its explicit reliable sound. Caller
			// impact effects are collision-only; choosing one here suppresses the dedicated sound.
			gameLocal.PlayLiquidImpact( crossedLiquid, surfacePoint, surfaceNormal, this, NULL );
			if ( g_debugLiquid.GetBool() ) {
				gameLocal.Printf( "liquid projectile: %s ent=%d %s contents=0x%x surface=(%.1f %.1f %.1f) speed=%.1f time=%d\n",
					GetEntityDefName(), entityNumber, currentLiquid ? "entered" : "left", crossedLiquid,
					surfacePoint.x, surfacePoint.y, surfacePoint.z, physicsObj.GetLinearVelocity().Length(), gameLocal.time );
			}
		}
// openQ4 END
		
		// If we werent at rest and are now then start the atrest fuse
		if ( physicsObj.IsAtRest( ) ) {
			float fuse = spawnArgs.GetFloat( "fuse_atrest" );
			if ( fuse > 0.0f ) {
				if ( spawnArgs.GetBool( "detonate_on_fuse" ) ) {
					CancelEvents( &EV_Explode );
					PostEventSec( &EV_Explode, fuse );
				} else {
					CancelEvents( &EV_Fizzle );
					PostEventSec( &EV_Fizzle, fuse );
				}
			}
		}

// openQ4 BEGIN
		// Smoke does not survive underwater. Swap the fly trail for a bubble trail while the
		// projectile is inside a liquid, and put the original back when it comes out.
		{
			// the crossing test above already asked about this origin
			const int trailLiquid = currentLiquid;
			const bool wantLiquidTrail = ( trailLiquid != 0 );

			if ( wantLiquidTrail != flyEffectIsLiquid ) {
				if ( flyEffect ) {
					flyEffect->Stop();
					flyEffect = NULL;
				}

				if ( wantLiquidTrail ) {
					const idDict *liquidDict = gameLocal.FindEntityDefDict( "liquid_openq4", false );
					const idDecl *bubbles = liquidDict
						? gameLocal.GetEffect( *liquidDict, va( "fx_projectile_trail_%s", gameLocal.LiquidTypeName( trailLiquid ) ) )
						: NULL;
					if ( bubbles ) {
						flyEffect = PlayEffect( bubbles, renderEntity.origin, renderEntity.axis, true );
					}
				} else {
					flyEffect = PlayEffect( "fx_fly", renderEntity.origin, renderEntity.axis, true );
				}

				flyEffectIsLiquid = wantLiquidTrail;
			}
		}
// openQ4 END

		// Stop the trail effect if the physics flag was removed
		if ( flyEffect && flyEffectAttenuateSpeed > 0.0f ) {
			if ( physicsObj.IsAtRest( ) ) {
				flyEffect->Stop( );
				flyEffect = NULL;				
			} else {
				float speed;
				speed = idMath::ClampFloat( 0, flyEffectAttenuateSpeed, physicsObj.GetLinearVelocity ( ).LengthFast ( ) );
				flyEffect->Attenuate( speed / flyEffectAttenuateSpeed );
			}
		}

		if ( applyRotation ) {
		UpdateVisualAngles();
	}
	}
		
	// a stuck projectile may still have a corpse to pin
	if ( state == STUCK && pinVictim.IsValid() ) {
		UpdatePin();
	}

	// a clinging burst glob falls off what it clings to once that is hidden (a gib drops it
	// before the body goes: DropClingingFrom), and burns out where it lands
	if ( clinging ) {
		if ( IsBound() ) {
			if ( GetBindMaster()->IsHidden() ) {
				DropFromAnchor();
			}
		} else if ( physicsObj.IsAtRest() || physicsObj.HasGroundContacts() ) {
			LandDroppedGlob();
		}
	}

	Present();

	if ( state == LAUNCHED && gameLocal.isNewFrame && jkx::VehicleFlightCueJK3MP( *this ) ) {
		jkx::VehicleShotFlightJK3MP( *this, renderEntity.origin, vehicleFlightFrame );
	}

	// add the light
 	if ( renderLight.lightRadius.x > 0.0f && g_projectileLights.GetBool() ) {
		if ( gameLocal.isMultiplayer ) {
			// Composed from the visual transform rather than from physics: the drawn
			// projectile rides the presentation clock, and a light built from physics steps
			// 15 units a tic under an eye that does not.
			renderLight.origin = renderEntity.origin + GetPhysics()->GetAxis() * lightOffset;
		} else {
			renderLight.origin = GetPhysics()->GetOrigin() + GetPhysics()->GetAxis() * lightOffset;
		}
		renderLight.axis = GetPhysics()->GetAxis();
		if ( ( lightDefHandle != -1 ) ) {
			if ( lightEndTime > 0 && gameLocal.time <= lightEndTime + gameLocal.GetMSec() ) {
				idVec3 color( 0, 0, 0 );
				if ( gameLocal.time < lightEndTime ) {
					float frac = ( float )( gameLocal.time - lightStartTime ) / ( float )( lightEndTime - lightStartTime );
					color.Lerp( lightColor, color, frac );
				} 
				renderLight.shaderParms[SHADERPARM_RED] = color.x;
				renderLight.shaderParms[SHADERPARM_GREEN] = color.y;
				renderLight.shaderParms[SHADERPARM_BLUE] = color.z;
			} 
			gameRenderWorld->UpdateLightDef( lightDefHandle, &renderLight );
		} else {
			lightDefHandle = gameRenderWorld->AddLightDef( &renderLight );
		}
	}
}

/*
================
idProjectile::ThinkMatchPaused

Projectile fuses are posted events and are shifted by the central queue pass.
The trajectory is frame-delta driven, but its acceleration, orientation,
cheap-prediction origin and light fade retain absolute engine-time origins.
================
*/
void idProjectile::ThinkMatchPaused( int deltaMsec ) {
	idEntity::ThinkMatchPaused( deltaMsec );
	if ( deltaMsec <= 0 ) {
		return;
	}

	float startTime = speed.GetStartTime();
	mpMatchShiftTimeOrigin( startTime, deltaMsec );
	speed.SetStartTime( startTime );

	startTime = rotation.GetStartTime();
	mpMatchShiftTimeOrigin( startTime, deltaMsec );
	rotation.SetStartTime( startTime );

	if ( state >= LAUNCHED ) {
		mpMatchShiftTimeOrigin( launchTime, deltaMsec );
	}
	if ( lightEndTime > 0 ) {
		mpMatchShiftTimeOrigin( lightStartTime, deltaMsec );
		mpMatchShiftOptionalDeadline( lightEndTime, deltaMsec );
	}
	if ( lightDefHandle != -1 ) {
		renderLight.shaderParms[ SHADERPARM_TIMEOFFSET ] -= MS2SEC( deltaMsec );
		if ( renderLight.shaderParms[ SHADERPARM_TIME_OF_DEATH ] > 0.0f ) {
			renderLight.shaderParms[ SHADERPARM_TIME_OF_DEATH ] += MS2SEC( deltaMsec );
		}
		gameRenderWorld->UpdateLightDef( lightDefHandle, &renderLight );
	}
}

/*
=================
idProjectile::UpdateVisualAngles
=================
*/
void idProjectile::UpdateVisualAngles() {
	idVec3 linearVelocity( GetPhysics()->GetLinearVelocity() );

	if( angularVelocity.Compare(ang_zero, VECTOR_EPSILON) ) {
		rotation.Init( gameLocal.GetTime(), 0.0f, rotation.GetCurrentValue(gameLocal.GetTime()), linearVelocity.ToNormal().ToMat3().ToQuat()  );
		return;
	}

	if( physicsObj.GetNumContacts() ) {
		return;
	}

	if( !rotation.IsDone(gameLocal.GetTime()) ) {
		return;
	}

	if( linearVelocity.Length() <= BOUNCE_SOUND_MIN_VELOCITY ) {
		return;
	}

	visualAngles += angularVelocity;
	idQuat q = visualAngles.ToQuat() * linearVelocity.ToNormal().ToMat3().ToQuat();
	rotation.Init( gameLocal.GetTime(), gameLocal.GetMSec(), rotation.GetCurrentValue(gameLocal.GetTime()), q  );
}

/*
=================
idProjectile::Collide
=================
*/
bool idProjectile::Collide( const trace_t &collision, const idVec3 &velocity ) {
	bool dummy = false;
	return Collide( collision, velocity, dummy );
}

bool idProjectile::Collide( const trace_t &collision, const idVec3 &velocity, bool &hitTeleporter ) {
 	idEntity*	ent;
	idEntity*	actualHitEnt = NULL;
 	idEntity*	ignore;
 	const char*	damageDefName;
 	idVec3		dir;
 	bool		canDamage;
 	
 	hitTeleporter = false;

	if ( state == EXPLODED || state == FIZZLED || state == STUCK || ( state == IMPACTED && predictedProjectiles ) ) {
		return true;
	}

	if ( IsHidden() && predictedProjectiles ) {
		// teleported, ignore impacts
		return false;
	}

	// allow projectiles to hit triggers (teleports)
	// predict this on a client
	if ( collision.c.contents & CONTENTS_TRIGGER ) {
		idEntity* trigger = gameLocal.entities[ collision.c.entityNum ];
		
		if ( trigger ) {
			if ( trigger->RespondsTo( EV_Touch ) || trigger->HasSignal( SIG_TOUCH ) ) {
				
				hitTeleporter = true;
				
				trace_t trace;
				
				trace.endpos = physicsObj.GetOrigin();
				trace.endAxis = physicsObj.GetAxis();

				trace.c.contents = collision.c.contents;
				trace.c.entityNum = collision.c.entityNum;
				if( trigger->GetPhysics()->GetClipModel() ) {
					trace.c.id = trigger->GetPhysics()->GetClipModel()->GetId();
				} else {
					trace.c.id = 0;
				}
				
				// hack to play the effect on clients when mispredicted (Hide() ensures it can't play twice for the same teleport)
				int wasNewFrame = gameLocal.isNewFrame;
				if ( gameLocal.isClient && predictedProjectiles ) {
					gameLocal.isNewFrame = true;
				}

				trigger->Signal( SIG_TOUCH );
				trigger->ProcessEvent( &EV_Touch, this, &trace );

				if ( gameLocal.isClient && predictedProjectiles ) {
					Hide();
					gameLocal.isNewFrame = wasNewFrame;
				}
			}
		}

		// when we hit a trigger, align our velocity to the trigger's coordinate plane
		if( gameLocal.isServer ) {
			idVec3 up( 0.0f, 0.0f, 1.0f );
			idVec3 right = collision.c.normal.Cross( up );
			idMat3 mat( collision.c.normal, right, up );

			physicsObj.SetLinearVelocity( -1.0f * (physicsObj.GetLinearVelocity() * mat.Transpose()) );
			physicsObj.SetLinearVelocity( idVec3( physicsObj.GetLinearVelocity()[ 0 ], -1.0 *physicsObj.GetLinearVelocity()[ 1 ], -1.0 * physicsObj.GetLinearVelocity()[ 2 ] ) );

			// update the projectile's launchdir and launch origin
			// this will propagate the change to the clients for prediction
			// re-launch the projectile

			idVec3 newDir = physicsObj.GetLinearVelocity();
			newDir.Normalize();
			launchTime = gameLocal.time;
			launchDir = newDir;
			physicsObj.SetOrigin( physicsObj.GetOrigin() + idVec3( 0.0f, 0.0f, 32.0f ) );
			physicsObj.SetAxis( newDir.ToMat3() );
			launchOrig = physicsObj.GetOrigin();
		}

		if( !(collision.c.contents & CONTENTS_SOLID) || hitTeleporter ) {
			return false;
		}
	}

	// network clients: heuristic to skip predicting collisions
	if ( gameLocal.isClient ) {
		if ( predictedProjectiles ) {
			if ( syncPhysics ) {
				return false;
			}
		} else {
			if ( spawnArgs.GetBool( "no_impact_prediction" ) || syncPhysics ) {
				return false;
			}
		}
	}

 	// remove projectile when a 'noimpact' surface is hit
 	if ( ( collision.c.material != NULL ) && ( collision.c.material->GetSurfaceFlags() & SURF_NOIMPACT ) ) {
 		PostEventMS( &EV_Remove, 0 );
		StopEffect( "fx_fly" );
		if( flyEffect)	{
			//flyEffect->Event_Remove();
		}
 		return true;
 	}
 
	// get the entity the projectile collided with
	ent = ( collision.c.entityNum >= 0 && collision.c.entityNum < MAX_GENTITIES ) ? gameLocal.entities[ collision.c.entityNum ] : NULL;
	// SP G_RollMissile passes the missile itself to the trace. Once a thermal
	// rolls back to its thrower it can hit them like any other live actor.
	if ( !ent ||
		 ( ent == owner.GetEntity( ) && ( gameLocal.isMultiplayer || !spawnArgs.GetBool( "thermalRolling" ) ) ) ) {
		return true;
	}

	// just get rid of the projectile when it hits a player in noclip
 	if ( ent->IsType( idPlayer::GetClassType() ) && static_cast<idPlayer *>( ent )->noclip ) {
   		PostEventMS( &EV_Remove, 0 );
  		common->DPrintf( "Projectile collision no impact\n" );
   		return true;
   	}

	// If the hit entity is bound to an actor use the actor instead
	if ( ent->GetTeamMaster() && ent->GetTeamMaster()->IsType ( idActor::GetClassType() ) ) {
		actualHitEnt = ent;
		ent = ent->GetTeamMaster();
	}

	// a "passThroughActors" projectile hurts an actor only once
	if ( ent == passedThrough.GetEntity() ) {
		return false;
	}

	// Can the projectile damage?  
	canDamage = ent->fl.takedamage && !(( collision.c.material != NULL ) && ( collision.c.material->GetSurfaceFlags() & SURF_NODAMAGE ));
  
 	// direction of projectile
 	dir = velocity;
 	dir.Normalize();
 
 	// projectiles can apply an additional impulse next to the rigid body physics impulse
// RAVEN BEGIN
// abahr: added call to SkipDamageImpulse changed where push comes from
	damageDefName = NULL;
	if ( collision.c.materialType ) {
		damageDefName = spawnArgs.GetString( va("def_damage_%s", collision.c.materialType->GetName()) );
	}
	if ( !damageDefName || !*damageDefName ) {
		damageDefName = spawnArgs.GetString ( "def_damage" );
	}

	int		   originalShooter;
	const bool redirected	 = spawnArgs.GetInt( "lastEnemy", "0", originalShooter );
	const bool originalOwner = !redirected || originalShooter == owner.GetSpawnId( );
	const bool playerOwner	 = owner && owner->IsType( idPlayer::Type );
	const bool jediOwner	 = playerOwner && owner->GetGameTitle( ) != jkx::TITLE_UNSET;
	// G_MissileImpact ends an outsider's missile before either the
	// blade or body can deflect it. The splash excludes the direct hit.
	if ( gameLocal.isMultiplayer && !gameLocal.isClient && ent->fl.takedamage &&
		 ent->IsType( jkxMultiplayerPlayer::Type ) && jkx::DuelIgnoresShotMP( *ent, GetOwner( ) ) ) {
		SetOrigin( collision.endpos );
		GetPhysics( )->UnlinkClip( );
		DefaultDamageEffect( collision, velocity, damageDefName );
		Explode( &collision, false, collision.c.contents == jkxSaberMoveController::HELD_GUARD_CONTENTS ? NULL : ent );
		return true;
	}
	// G_MissileImpact logs campaign hits before testing for a bounce. A
	// blade clip is not a body contact just because it belongs to a player.
	if ( jediOwner && !gameLocal.isMultiplayer && originalOwner &&
		 collision.c.contents != jkxSaberMoveController::HELD_GUARD_CONTENTS ) {
		jkx::RecordMissileAccuracySP( *static_cast<idPlayer *>( owner.GetEntity( ) ), *ent, damageDefName );
	}

	if ( !gameLocal.isClient && gameLocal.isMultiplayer && ent->GetGameTitle( ) == jkx::GAME_JK3 &&
		 IsType( jkxBoltProjectile::Type ) && jkx::DeflectsBoltJK3MP( *ent, damageDefName ) ) {
		const idVec3 outgoing = jkx::DeflectMissileJK3MP( *ent, collision.c.normal );
		jkx::PlayRicochet( *this, collision, velocity, false, true );
		SetOwner( ent );
		physicsObj.GetClipModel( )->SetOwner( ent );
		physicsObj.SetBouncyness( 0.0f, false );
		launchOrig		  = collision.endpos;
		launchDir		  = outgoing;
		launchTime		  = gameLocal.time;
		deadReckonPrestep = 0;
		physicsObj.SetOrigin( launchOrig );
		physicsObj.SetLinearVelocity( outgoing * velocity.Length( ) );
		physicsObj.SetAxis( outgoing.ToMat3( ) );
		static_cast<jkxBoltProjectile *>( this )->RestartBlasterTrail( );
		return false;
	}

	// Redirect direct bolts before impact, retaining explicit exclusions on the projectile.
	const bool playerSaberGuard = ent->IsType( idPlayer::Type );
	const bool gas = !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.GetBool( "noghri_gas" );
	if ( !gameLocal.isClient && collision.c.contents == jkxSaberMoveController::HELD_GUARD_CONTENTS &&
		 ( gas || jk2::ExplodesOnSaberGuard( spawnArgs ) || jkx::ConcussionMissileJK3MP( *this ) ) ) {
		// G_MissileImpact detonates the DEMP2 pulse before counting saber blocks.
		if ( !gameLocal.isMultiplayer && playerSaberGuard && !spawnArgs.GetBool( "demp2_alt" ) ) {
			ent->spawnArgs.SetInt( "saberBlocksCnt", ent->spawnArgs.GetInt( "saberBlocksCnt" ) + 1 );
		}
		// The blade receives the impact. Its wielder is still in range of the splash.
		SetOrigin( collision.endpos );
		GetPhysics( )->UnlinkClip( );
		DefaultDamageEffect( collision, velocity, damageDefName );
		Explode( &collision, false, NULL );
		return true;
	}
	if ( !gameLocal.isClient && canDamage && !gas && !SkippedGuard( ent ) && IsType( jkxBoltProjectile::Type ) &&
		 spawnArgs.GetString( "def_splash_damage" )[ 0 ] == '\0' ) {
		const float	 speedSquared = velocity.LengthSqr( );
		idVec3		 outgoing;
		idClipModel *clipModel = physicsObj.GetClipModel( );
		const bool	 validFlight = clipModel != NULL && speedSquared > 0.0f && speedSquared < idMath::INFINITY;
		float					 boltSpeed	  = validFlight ? idMath::Sqrt( speedSquared ) : 0.0f;
		idAI::saberBoltContact_t saberContact = idAI::saberBoltContact_t::MISS;
		const jkx::weapon_t		 weapon		  = jk2::SaberMissileWeapon( spawnArgs );
		const bool				 blockable =
			weapon != jkx::weapon_t::WP_NONE || spawnArgs.GetBool( "shield_reflectable", playerSaberGuard ? "0" : "1" );
		const bool canReflect = jk2::CanReflectMissile( weapon, g_skill.GetInteger( ) );
		if ( validFlight && gameLocal.isMultiplayer && ent->IsType( jkxNPC::Type ) &&
			 static_cast<jkxNPC *>( ent )->GetGameTitle( ) == jkx::GAME_JK3 && weapon != jkx::weapon_t::WP_DEMP2 ) {
			saberContact = jkx::BlockMissileJK3MP( *static_cast<jkxNPC *>( ent ), GetOwner( ), collision.endpos, dir,
												   outgoing, boltSpeed );
		} else if ( validFlight && blockable && ent->IsType( idAI::Type ) ) {
			saberContact =
				static_cast<idAI *>( ent )->TrySaberBoltParry( GetOwner( ), collision, dir, outgoing, canReflect );
		} else if ( validFlight && gameLocal.isMultiplayer && ent->IsType( jkxMultiplayerPlayer::Type ) ) {
			if ( weapon != jkx::weapon_t::WP_DEMP2 ) {
				saberContact = static_cast<jkxMultiplayerPlayer *>( ent )->BlockMissileMP( GetOwner( ), collision, dir,
																						   outgoing, boltSpeed );
			}
		} else if ( validFlight && blockable && playerSaberGuard ) {
			saberContact = jkxWeaponSaber::DeflectBolt( *static_cast<idPlayer *>( ent ), GetOwner( ), collision, dir,
														outgoing, canReflect );
		}
		if ( saberContact == idAI::saberBoltContact_t::IMPACT ||
			 ( saberContact == idAI::saberBoltContact_t::MISS &&
			   collision.c.contents == jkxSaberMoveController::HELD_GUARD_CONTENTS ) ) {
			if ( gameLocal.isMultiplayer ||
				 ( !canReflect && collision.c.contents == jkxSaberMoveController::HELD_GUARD_CONTENTS ) ) {
				jkx::PlayRicochet( *this, collision, velocity, true );
			}
			if ( playerSaberGuard ) {
				ent->spawnArgs.SetInt( "saberBlocksCnt", ent->spawnArgs.GetInt( "saberBlocksCnt" ) + 1 );
			}
			Fizzle( );
			return true;
		}
		if ( saberContact == idAI::saberBoltContact_t::REFLECT ) {
			jkx::PlayRicochet( *this, collision, velocity, true );
			RedirectSaberBolt( *static_cast<idActor *>( ent ), collision.endpos + outgoing * CM_CLIP_EPSILON, outgoing,
							   boltSpeed );
			if ( cvarSystem->GetCVarBool( "developer" ) ) {
				gameLocal.Printf( "JKX_SABER_DEFLECT %s %s %.2f\n", GetName( ), ent->GetName( ),
								  physicsObj.GetLinearVelocity( ).Length( ) );
			}
			return false;
		}
	}

	// JK2 reflects direct energy bolts before the ordinary impact and damage path.
	const bool jk2 = !gameLocal.isClient && gameLocal.world != NULL && !gameLocal.isMultiplayer &&
					 GetGameTitle( ) != jkx::TITLE_UNSET;
	const bool forceField =
		jk2 && ( ent->spawnArgs.GetBool( "forcefield" ) ||
				 ( collision.c.material != NULL && ( collision.c.material->GetSurfaceFlags( ) & SURF_BOUNCE ) != 0 ) );
	const idDict *impactDamageDef =
		damageDefName && damageDefName[ 0 ] ? gameLocal.FindEntityDefDict( damageDefName, false ) : NULL;
	// FL_SHIELDED can also be toggled directly by a campaign script.
	const bool sentryShield =
		jk2 && ent->spawnArgs.GetBool( "sentry_shielded" ) && spawnArgs.GetBool( "shield_reflectable" );
	const bool lightBolt	= IsType( jkxBoltProjectile::GetClassType( ) );
	// G_MissileImpact checks the shielded ion cannon after the heavy-weapon
	// exception, so even explosive shots reflect here.
	const bool ionShield = jk2 && ent->IsType( jkxIonCannon::Type ) &&
						   static_cast<jkxIonCannon *>( ent )->Shielded( ) &&
						   static_cast<jkxIonCannon *>( ent )->HitShield( spawnArgs );
	const bool bounceAllowed = !jk2 || !impactDamageDef ||
							   jkx::MissileBounceAllowedSP( impactDamageDef->GetBool( "filter_heavy" ), ionShield,
															impactDamageDef->GetBool( "demp" ) );
	if ( bounceAllowed && ( ionShield || ( !gas && ( sentryShield || ( forceField && lightBolt ) ) &&
										   spawnArgs.GetString( "def_splash_damage" )[ 0 ] == '\0' ) ) ) {
		const int	 reflections  = spawnArgs.GetInt( "shield_reflections" );
		const idVec3 normal		  = collision.c.normal;
		const float	 normalLength = normal.LengthSqr( );
		const float	 approach	  = velocity * normal;
		if ( reflections < 0 ||
			 ( reflections >= 16 && !ionShield && !( forceField && jk2::UsesBlasterImpact( this ) ) ) ||
			 !( normalLength >= 0.99f && normalLength <= 1.01f ) ||
			 !( approach < 0.0f && velocity.LengthSqr( ) < idMath::INFINITY ) ) {
			Fizzle( );
			return true;
		}
		const idVec3 reflected	 = velocity - normal * ( 2.0f * approach / normalLength );
		const idMat3 axis		 = reflected.ToNormal( ).ToMat3( );
		const idQuat orientation = axis.ToQuat( );
		physicsObj.SetOrigin( collision.endpos + normal * CM_CLIP_EPSILON );
		physicsObj.SetBouncyness( 0.0f, false );
		physicsObj.SetLinearVelocity( reflected );
		physicsObj.SetAxis( axis );
		rotation.Init( gameLocal.time, 0.0f, orientation, orientation );
		spawnArgs.SetInt( "shield_reflections", reflections + 1 );
		if ( lightBolt ) {
			static_cast<jkxBoltProjectile *>( this )->RestartBlasterTrail( );
		}
		if ( sentryShield ) {
			ent->spawnArgs.SetInt( "sentry_reflections", ent->spawnArgs.GetInt( "sentry_reflections" ) + 1 );
		}
		if ( forceField && cvarSystem->GetCVarBool( "developer" ) ) {
			gameLocal.Printf( "JKX_FORCEFIELD_REFLECT %s %s %.2f\n", GetName( ), ent->GetName( ), reflected.Length( ) );
		}
		if ( !jkx::PlayRicochet( *this, collision, velocity ) ) {
			StartSound( "snd_ricochet", SND_CHANNEL_ITEM, 0, true, NULL );
		}
		return false;
	}

	const bool deferDeathImpulse =
		canDamage && ent->health > 0 &&
		( ( ent->IsType( idPlayer::Type ) && spawnArgs.GetBool( "death_only_player_impulse" ) ) ||
		  ( ent->IsType( idActor::Type ) && jk2::UsesBlasterImpact( this ) ) );
	// Living JK actors receive one push from the damage transaction. Keep
	// this decision across Damage, which may turn the target into a corpse.
	const bool actorImpulse = canDamage && idActor::UsesDamageImpulse( *ent );
	if ( impactDamageDef && !deferDeathImpulse && !actorImpulse && !jkx::FlechetteGrenadeMP( *this ) ) {
		ent->ApplyImpulse( this, collision.c.id, collision.endpos, dir, impactDamageDef );
	}
// RAVEN END
 
	//Spawn any impact entities if necessary.
	SpawnImpactEntities(collision, velocity);

	//Apply any impact force if the necessary
	ApplyImpactForce(ent, collision, dir);
	//ApplyImpactForce(ent, collision, dir);
 
	// MP: projectiles open doors
	if ( gameLocal.isMultiplayer && ent->IsType( idDoor::GetClassType() ) && !static_cast< idDoor * >(ent)->IsOpen() && !ent->spawnArgs.GetBool( "no_touch" ) ) {
		ent->ProcessEvent( &EV_Activate , this );
	}

// openQ4 BEGIN
	// A liquid surface never stops a projectile, it splashes and lets it through. This used to test
	// only the hit entity's contents, so map water - a world brush - never splashed at all, and the
	// multiplayer tree played no splash whatsoever.
	const int liquidContents = gameLocal.LiquidContentsAtCollision( ent, collision );
	if ( liquidContents ) {
		if ( !physicsObj.IsInWater( ) ) {
			StopEffect( "fx_fly" );
			if( flyEffect)	{
				//flyEffect->Event_Remove();
			}

			const rvDeclMatType* liquidMaterialType = collision.c.materialType;
			if ( liquidMaterialType == NULL ) {
				liquidMaterialType = declManager->FindMaterialType( gameLocal.LiquidTypeName( liquidContents ), false );
			}
			const idDecl *impactEffect = gameLocal.GetEffect( spawnArgs, "fx_impact", liquidMaterialType );
			if ( impactEffect ) {
				gameLocal.PlayEffect( impactEffect, collision.c.point, collision.c.normal.ToMat3(), false, vec3_origin, true );
			} else {
				gameLocal.PlayLiquidImpact( liquidContents, collision.c.point, collision.c.normal, this, &spawnArgs );
			}
		}
		// Pass through the liquid
		return false;
// openQ4 END
	} else if ( canDamage && ent->IsType( idActor::GetClassType() ) ) {
		if ( !projectileFlags.detonate_on_actor ) {
			return false;
		}
	} else {
		// "sticky": a projectile that does not detonate on the world stays where it hits it
		if ( sticky && !projectileFlags.detonate_on_world && !canDamage && !gameLocal.isClient ) {
			DefaultDamageEffect( collision, velocity, damageDefName );
			Stick( collision, ent, dir );
			return true;
		}

		bool bounce = false;
		
		// Determine if the projectile should bounce
		bounce = !physicsObj.IsInWater() && !projectileFlags.detonate_on_world && !canDamage;
		bounce = bounce && (bounceCount == -1 || bounceCount > 0);
		//assert(collision.c.material);
		if ( !bounce && !forceField && !gas && collision.c.material &&
			 ( collision.c.material->GetSurfaceFlags( ) & SURF_BOUNCE ) ) {
			bounce = !projectileFlags.detonate_on_bounce;
		}

		if ( bounce && bounceAllowed ) {
			if ( bounceCount != -1 ) {
				bounceCount--;
			}

			if ( spawnArgs.GetBool( "bowcaster_alt" ) && cvarSystem->GetCVarBool( "developer" ) ) {
				gameLocal.Printf( "JKX_BOWCASTER_BOUNCE entity=%d remaining=%d speed=%.3f position=%.3f %.3f %.3f\n",
								  entityNumber, bounceCount, double( velocity.Length( ) ), double( collision.endpos.x ),
								  double( collision.endpos.y ), double( collision.endpos.z ) );
			}
			const bool pellet = spawnArgs.GetBool( "flechette_pellet" );
			const bool bow	  = spawnArgs.GetBool( "bowcaster_alt" );
			const bool arena  = gameLocal.isMultiplayer;
			if ( pellet || bow || spawnArgs.GetBool( "flechette_grenade" ) ||
				 ( arena && IsType( jkxThermalProjectile::Type ) ) ) {
				const idVec3 normal = collision.c.normal;
				const int	 frame	= gameLocal.time - gameLocal.previousTime;
				const idVec3 impact = jkx::GravityDelta( velocity, physicsObj.GetGravity( ),
														 MS2SEC( int( frame * collision.fraction ) ) );
				const idVec3 reflected =
					( impact - normal * ( 2.0f * ( impact * normal ) ) ) * jkx::MissileDamping( pellet, bow, arena );
				jkx::PlayRicochet( *this, collision, velocity );
				// SlideMove passes its live velocity by reference. Do not have
				// the particle reflect the already redirected shot a second time.
				physicsObj.SetBouncyness( 0.0f, false );
				if ( pellet ) {
					physicsObj.SetGravity(
						jkx::TrajectoryGravity( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ),
												gameLocal.GetCurrentGravity( this ) ) );
				}
				if ( jkx::MissileStops( pellet, bow, arena, normal.z, reflected.z, reflected.LengthSqr( ) ) ) {
					physicsObj.PutToRest( );
					if ( arena && bounceCount >= 0 ) {
						// A stopped arena grenade returns before the count decrement.
						++bounceCount;
					}
					if ( !gameLocal.isClient && ( pellet || !arena ) ) {
						CancelEvents( &EV_Explode );
						PostEventMS( pellet ? &EV_Fizzle : &EV_Explode, pellet ? 100 : 500 );
					}
				} else {
					const idVec3 origin = collision.endpos + normal;
					physicsObj.SetOrigin( origin );
					// Evaluate adds one full gravity step after SlideMove. Begin
					// the new leg at the impact velocity instead of applying it twice.
					physicsObj.SetLinearVelocity( reflected - physicsObj.GetGravity( ) * MS2SEC( frame ) );
					jkx::FlechetteBaseMP( *this, origin );
					if ( gameLocal.isServer && !syncPhysics && jkx::AcceleratedMissileMP( *this ) ) {
						launchTime = gameLocal.time;
					}
					if ( bow && arena && !gameLocal.isClient ) {
						launchOrig		  = origin;
						launchDir		  = reflected.ToNormal( );
						launchTime		  = gameLocal.time;
						deadReckonPrestep = 0;
					}
				}
				return false;
			}
			if ( !jkx::PlayRicochet( *this, collision, velocity ) ) {
				StartSound( "snd_ricochet", SND_CHANNEL_ITEM, 0, true, NULL );
			}

			float len = velocity.Length();
			if ( len > BOUNCE_SOUND_MIN_VELOCITY ) {
				if ( ent->IsType ( idMover::GetClassType ( ) ) ) {			
					ent->PlayEffect( 
						gameLocal.GetEffect(spawnArgs,"fx_bounce",collision.c.materialType), 
						collision.c.point, collision.c.normal.ToMat3(), 
						false, vec3_origin, true );
				} else {
					gameLocal.PlayEffect( 
						gameLocal.GetEffect(spawnArgs,"fx_bounce",collision.c.materialType), 
						collision.c.point, collision.c.normal.ToMat3(), 
						false, vec3_origin, true );
				}			
			} else {
				// FIXME: clean up
				idMat3 axis( rotation.GetCurrentValue(gameLocal.GetTime()).ToMat3() );
				axis[0].ProjectOntoPlane( collision.c.normal );
				axis[0].Normalize();
				axis[2] = collision.c.normal;
				axis[1] = axis[2].Cross( axis[0] ).ToNormal();

				rotation.Init( gameLocal.GetTime(), SEC2MS(spawnArgs.GetFloat("settle_duration")), rotation.GetCurrentValue(gameLocal.GetTime()), axis.ToQuat() );
			}
			if ( actualHitEnt
				&& actualHitEnt != ent
				&& actualHitEnt->spawnArgs.GetBool( "takeBounceDamage" ) )
			{//bleh...
 				if ( damageDefName[0] != '\0' ) {
					idVec3 dir = velocity;
					dir.Normalize();
					actualHitEnt->Damage( this, owner, dir, damageDefName, damagePower, CLIPMODEL_ID_TO_JOINT_HANDLE( collision.c.id ) );
				}
			}
			return false;
		}
	}

	SetOrigin( collision.endpos );
//	SetAxis( collision.endAxis );

	// unlink the clip model because we no longer need it
	GetPhysics()->UnlinkClip();

	ignore = NULL;

// RAVEN BEGIN
// jshepard: Single Player- if the the player is the attacker and the victim is teammate, don't play any blood effects.
	bool willPlayDamageEffect = true;
	const bool countForAccuracy =
		jediOwner ? jkx::AccuracyImpact( gameLocal.isMultiplayer, originalOwner,
										 jkx::LogAccuracyHit( *ent, *static_cast<idPlayer *>( owner.GetEntity( ) ) ),
										 hitCount )
				  : originalOwner && hitCount == 0;

	// jnewquist: Use accessor for static class type
	if ( owner.GetEntity( ) && owner.GetEntity( )->IsType( idPlayer::GetClassType( ) ) ) {
		// if the projectile hit an ai
		if ( ent->IsType( idAI::GetClassType( ) ) ) {
			idPlayer *player = static_cast<idPlayer *>( owner.GetEntity( ) );
			if ( !jediOwner && originalOwner ) {
				player->AddProjectileHits( 1 );
			}
			if ( redirected && cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				gameLocal.Printf( "SABER_RETURN_HIT actor=%s victim=%s accuracy=%d\n", player->GetName( ),
								  ent->GetName( ), int( countForAccuracy ) );
			}

			// jshepard: Single Player- if the the player is the attacker and the victim is teammate, don't play any blood effects.
			idAI *ai_ent = static_cast<idAI *>( ent );
			if ( ai_ent->team == player->team ) {
				willPlayDamageEffect = false;
			}
		}
	}

// RAVEN END

	// if the hit entity takes damage
	if ( canDamage ) {

 		if ( damageDefName[0] != '\0' ) {
			idVec3 dir = velocity;
			if ( GetGameTitle( ) != jkx::TITLE_UNSET && !IsType( jkxDeployedCharge::Type ) ) {
				// G_MissileImpact samples level.time for damage. Only a rebound
				// uses the fractional hit time. SlideMove has yet to apply gravity.
				if ( !gameLocal.isMultiplayer && IsType( jkxThermalProjectile::Type ) ) {
					if ( !spawnArgs.GetBool( "thermalRolling" ) ) {
						dir = static_cast<jkxThermalProjectile *>( this )->ImpactVelocitySP( );
					}
				} else if ( !physicsObj.IsInWater( ) && !physicsObj.IsOnGround( ) ) {
					// RunPhysics clears the launch prestep after Evaluate returns.
					const int frame = gameLocal.time - gameLocal.previousTime + predictTime;
					dir				= jkx::GravityDelta( velocity, physicsObj.GetGravity( ), MS2SEC( frame ) );
				}
				dir = jkx::MissileHeadingSource( dir );
			}
			dir.Normalize();
// RAVEN BEGIN
// jdischler: code from the 'other' project..to ensure that if an attached head is hit, the body will use the head joint
//	otherwise damage zones for head attachments no-worky
			int hitJoint = CLIPMODEL_ID_TO_JOINT_HANDLE(collision.c.id);
			if ( ent->IsType(idActor::GetClassType()) )
			{
				idActor* entActor = static_cast<idActor*>(ent);
				if ( entActor && entActor->GetHead() && entActor->GetHead()->IsType(idAFAttachment::GetClassType()) )
				{
					idAFAttachment* headEnt = static_cast<idAFAttachment*>(entActor->GetHead());
					if ( headEnt && headEnt->entityNumber == collision.c.entityNum )
					{//hit ent's head, get the proper joint for the head
						hitJoint = entActor->GetAnimator()->GetJointHandle("head");
					}
				}
			}	
// RAVEN END
			jkxBoltProjectile *bolt = jk2::UsesBlasterImpact( this ) && ent->IsType( idActor::Type )
										  ? static_cast<jkxBoltProjectile *>( this )
										  : NULL;
			if ( bolt ) {
				bolt->LocateBlasterImpact( *static_cast<idActor *>( ent ), collision, dir );
			}
			if ( !jkx::FlechetteImpactMP( *this, collision.endpos, damagePower ) ) {
				float direct = damagePower;
				if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && impactDamageDef &&
					 spawnArgs.GetBool( "force_pushed" ) &&
					 !idStr::Icmp( spawnArgs.GetString( "def_splash_damage" ), "rocket_damage" ) ) {
					// Pushing a weak NPC rocket raises its direct hit only.
					const int base = impactDamageDef->GetInt( "damage" );
					if ( base > 0 ) {
						direct = Max( direct, 60.0f / base );
					}
				}
				jkx::DamageAtContactMP( *ent, this, owner, dir, damageDefName, direct, hitJoint, collision.endpos );
			}
			if ( bolt ) {
				bolt->ClearImpactRegion( );
			}
			if ( deferDeathImpulse && ent->health <= 0 && impactDamageDef && !actorImpulse &&
				 !jkx::FlechetteGrenadeMP( *this ) ) {
				ent->ApplyImpulse( this, collision.c.id, collision.endpos, dir, impactDamageDef );
			}

			if( owner && owner->IsType( idPlayer::GetClassType() ) && ent->IsType( idActor::GetClassType() ) ) {
				statManager->WeaponHit( ( const idActor * )( owner.GetEntity( ) ), ent, methodOfDeath,
										countForAccuracy );
				if ( jediOwner && gameLocal.isMultiplayer && methodOfDeath >= 0 && methodOfDeath < MAX_WEAPONS &&
					 owner->entityNumber < MAX_CLIENTS && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
					const rvPlayerStat &stats = statManager->GetPlayerStats( )[ owner->entityNumber ];
					gameLocal.Printf( "JKX_ACCURACY slot=%d target=%d weapon=%d eligible=%d hits=%d\n",
									  owner->entityNumber, ent->entityNumber, methodOfDeath, int( countForAccuracy ),
									  stats.weaponHits[ methodOfDeath ] );
				}
				if ( !jediOwner || !gameLocal.isMultiplayer || countForAccuracy ) {
					hitCount++;
				}
			}
		}
	}
	
	ignore = ent;

	// single player plays the hit's damage effects first, also for a hit that
	// sticks in a corpse or passes through a living actor
	if ( !gameLocal.isMultiplayer ) {
		// TODO: fixme
		ent->AddDamageEffect ( collision, velocity, damageDefName, owner );

// RAVEN BEGIN
// jshepard: Single Player- if the the player is the attacker and the victim is teammate, don't play any effects.
// this should make sure that only explosion effects play when the player shoots his comrades. 
		if( willPlayDamageEffect || spawnArgs.GetBool( "friendly_impact") )	{
			DefaultDamageEffect( collision, velocity, damageDefName );
		}
// RAVEN END
	}

	// "freezeEnemies": every hit chills the AI a little more (idAI::AddFreeze)
	if ( spawnArgs.GetBool( "freezeEnemies" ) ) {
		idEntity *victim = ent;
		if ( victim->IsType( idAFAttachment::GetClassType() ) ) {
			victim = static_cast<idAFAttachment *>( victim )->GetBody();
		}
		if ( victim != NULL && victim->IsType( idAI::GetClassType() ) ) {
			static_cast<idAI *>( victim )->AddFreeze( 0.05f );
		}
	}

	// "sticky" projectiles stay in an actor they kill and may pin the corpse (single player only)
	if ( !gameLocal.isClient && canDamage && ent->IsType( idActor::GetClassType() ) && sticky && ent->health <= 0 && !gameLocal.isMultiplayer ) {
		Stick( collision, ent, dir );
		return true;
	}

	// "passThroughActors" projectiles hurt a living actor once and glance off it instead of detonating
	if ( !gameLocal.isClient && canDamage && ent->IsType( idActor::GetClassType() ) && passThroughActors && ent->health > 0 ) {
		if ( gameLocal.isMultiplayer ) {
			ent->AddDamageEffect( collision, velocity, damageDefName, owner );
		}
		passedThrough = ent;
		return false;
	}

	if ( predictedProjectiles ) {
		if ( ( gameLocal.isClient || gameLocal.isListenServer ) && !playedDamageEffect ) {
			ent->AddDamageEffect( collision, velocity, damageDefName, owner );
		}

		// hack to play the effect on clients when mispredicted (state/playedDamageEffect ensure it can't happen twice)
		int wasNewFrame = gameLocal.isNewFrame;
		if ( gameLocal.isClient ) {
			gameLocal.isNewFrame = true;
		}

		// if the the player is the attacker and the victim is teammate, don't play any effects.
		if ( ( gameLocal.isClient || gameLocal.isListenServer ) && !playedDamageEffect && ( willPlayDamageEffect || spawnArgs.GetBool( "friendly_impact") ) ) {
			DefaultDamageEffect( collision, velocity, damageDefName );
			playedDamageEffect = true;
		}

		Explode( &collision, false, ignore );

		gameLocal.isNewFrame = wasNewFrame;
	} else {
		// single player played these before "freezeEnemies"
		if ( gameLocal.isMultiplayer ) {
			ent->AddDamageEffect ( collision, velocity, damageDefName, owner );

			// if the the player is the attacker and the victim is teammate, don't play any effects.
			if ( willPlayDamageEffect || spawnArgs.GetBool( "friendly_impact") ) {
				DefaultDamageEffect( collision, velocity, damageDefName );
			}
		}

		// don't predict explosions on clients
		if ( gameLocal.isClient ) {
			return true;
		}

		Explode( &collision, false, ignore );
	}

	return true;
}

/*
================
idProjectile::ReadStickSettings

"sticky", "passThroughActors" and "maxPinDistance" come from the def. They are
read at launch and again after a restore, so they are not saved.
================
*/
void idProjectile::ReadStickSettings( void ) {
	// openQ4: The Awakening's spike sets "applyRotation" "0" to keep its
	// launch orientation; network play always turns, as the multiplayer library did
	applyRotation		= gameLocal.isMultiplayer || spawnArgs.GetBool( "applyRotation", "1" );
	sticky				= spawnArgs.GetBool( "sticky" );
	passThroughActors	= spawnArgs.GetBool( "passThroughActors" );
	maxPinDistance		= spawnArgs.GetFloat( "maxPinDistance", "0" );
}

/*
================
idProjectile::HoldStuck

Stops the projectile where it is; the client side of Stick.
================
*/
void idProjectile::HoldStuck( void ) {
	physicsObj.SetLinearVelocity( vec3_origin );
	physicsObj.SetAngularVelocity( vec3_origin );
	physicsObj.PutToRest();
	StopEffect( "fx_fly" );
	if ( flyEffect ) {
		flyEffect->Stop();
		flyEffect = NULL;
	}
	state = STUCK;
}

/*
================
idProjectile::Stick

A "sticky" projectile stays where it hits, carried along by whatever it hit
(a mover, or the joint or body of a corpse), until its fuse runs out. One stuck
in a corpse with a "maxPinDistance" may then pin it (UpdatePin): in single
player, unless the corpse's def says "canBePinned" "0".
================
*/
void idProjectile::Stick( const trace_t &collision, idEntity *ent, const idVec3 &dir ) {
	SetOrigin( collision.endpos );
	GetPhysics()->UnlinkClip();
	HoldStuck();
	BindToStruck( collision, ent );

	if ( maxPinDistance > 0.0f && !gameLocal.isMultiplayer && ent != NULL && ent->IsType( idActor::GetClassType() ) &&
		 ent->health <= 0 && ent->spawnArgs.GetBool( "canBePinned", "1" ) ) {
		pinVictim = ent;
		pinClipModelId = collision.c.id;
		pinDir = dir;
		BecomeActive( TH_THINK );
	}

	if ( g_debugDamage.GetBool() ) {
		gameLocal.Printf( "projectile '%s' stuck in '%s'%s\n", GetName(), ent ? ent->GetName() : "", pinVictim.IsValid() ? ", may pin it" : "" );
	}
}

/*
================
idProjectile::BindToStruck

Binds the projectile, where it is, to what a collision struck: the joint that
was hit on an animated entity, the body that was hit on a ragdoll, or else
the entity itself. Nothing for the world.
================
*/
void idProjectile::BindToStruck( const trace_t &collision, idEntity *ent ) {
	if ( ent == NULL || ent == gameLocal.world ) {
		return;
	}
	const jointHandle_t joint = CLIPMODEL_ID_TO_JOINT_HANDLE( collision.c.id );
	if ( joint != INVALID_JOINT && ent->IsType( idAnimatedEntity::GetClassType() ) ) {
		BindToJoint( ent, joint, true );
	} else if ( ent->IsType( idAFEntity_Base::GetClassType() ) && static_cast<idAFEntity_Base *>( ent )->IsActiveAF() ) {
		BindToBody( ent, collision.c.id, true );
	} else {
		Bind( ent, true );
	}
}

/*
================
idProjectile::ClingTo

openQ4: a glob from an impact burst (SpawnImpactEntities) whose parent struck
an entity bursts on it at once and clings there: bound to the joint or body
that was hit, it carries its "fx_impact" lump and its residual burn along until
it is removed. The Awakening's goob gun globs used to pile up on each other in
the air where the parent hit (their clip models had no owner, so they collided
with one another), and the burning lumps they left stayed hanging there when an
enemy they hit moved on or died.
================
*/
void idProjectile::ClingTo( const trace_t &collision, idEntity *anchor ) {
	// Explode backs a projectile 8 units off the surface it hit; the lump belongs where the
	// parent struck
	SetOrigin( collision.endpos - 8.0f * collision.c.normal );
	Explode( &collision, false, NULL );
	if ( state != EXPLODED ) {
		return;
	}

	// something that can move carries the glob; the world and static geometry keep the lump
	// where it is
	const bool moves = anchor != NULL && anchor != gameLocal.world &&
		( !anchor->GetPhysics()->IsType( idPhysics_Static::GetClassType() ) || anchor->GetBindMaster() != NULL );
	if ( moves ) {
		BindToStruck( collision, anchor );
	}
	clinging = IsBound();

	if ( clinging ) {
		// The glob itself is the lump while it rides: the burst's "fx_impact" (the goob gun's
		// globburn) spawns its glob once, in the world, where it would hang behind a moving
		// enemy. The burn the glob's damage lit on the enemy carries its flames.
		Show();
		BecomeActive( TH_THINK );
	} else {
		gameLocal.PlayEffect( gameLocal.GetEffect( spawnArgs, "fx_impact" ), GetPhysics()->GetOrigin(), collision.c.normal.ToMat3() );
	}

	if ( g_debugDamage.GetBool() ) {
		gameLocal.Printf( "projectile '%s' %s '%s'\n", GetName(), clinging ? "clings to" : "burns on", anchor ? anchor->GetName() : "" );
	}
}

/*
================
idProjectile::DropFromAnchor

A clinging burst glob lets go of what it clung to and falls, carrying its
residual burn, until LandDroppedGlob puts it down.
================
*/
void idProjectile::DropFromAnchor( void ) {
	if ( !clinging || !IsBound() ) {
		return;
	}

	const idEntity *anchor = GetBindMaster();
	Unbind();

	// it lands and stays: the goob glob's def inherits a grenade's bounce
	physicsObj.SetClipMask( MASK_SOLID );
	physicsObj.SetBouncyness( 0.0f, false );
	physicsObj.SetLinearVelocity( vec3_origin );
	if ( physicsObj.GetGravity() == vec3_zero ) {
		physicsObj.SetGravity( gameLocal.GetCurrentGravity( this ) );
	}
	physicsObj.Activate();
	BecomeActive( TH_PHYSICS );

	if ( g_debugDamage.GetBool() ) {
		gameLocal.Printf( "projectile '%s' falls off '%s' at %s\n", GetName(), anchor ? anchor->GetName() : "", GetPhysics()->GetOrigin().ToString( 0 ) );
	}
}

/*
================
idProjectile::LandDroppedGlob

A dropped burst glob that reaches the floor rests on it, rather than on its
clip box, and burns out there as the burst's lumps do: "fx_impact" takes over
from the glob's own model.
================
*/
void idProjectile::LandDroppedGlob( void ) {
	const idVec3 start = physicsObj.GetOrigin();
	trace_t tr;
	gameLocal.TracePoint( this, tr, start, start + physicsObj.GetGravityNormal() * 64.0f, MASK_SOLID, this );
	if ( tr.fraction >= 1.0f && !physicsObj.IsAtRest() ) {
		// no floor under it yet: keep falling
		return;
	}
	clinging = false;
	if ( tr.fraction < 1.0f ) {
		physicsObj.SetOrigin( tr.endpos - physicsObj.GetGravityNormal() * 2.0f );
	}
	physicsObj.PutToRest();
	Hide();

	const idVec3 up = -physicsObj.GetGravityNormal();
	gameLocal.PlayEffect( gameLocal.GetEffect( spawnArgs, "fx_impact" ), physicsObj.GetOrigin(),
		( tr.fraction < 1.0f ? tr.c.normal : up ).ToMat3() );

	if ( g_debugDamage.GetBool() ) {
		gameLocal.Printf( "projectile '%s' lands at %s\n", GetName(), physicsObj.GetOrigin().ToString( 0 ) );
	}
}

/*
================
idProjectile::DropClingingFrom

Drops every burst glob clinging to anything in the anchor's bind team, before
the anchor goes away: a gibbed body is removed with everything bound to it.
================
*/
void idProjectile::DropClingingFrom( idEntity *anchor ) {
	if ( anchor == NULL ) {
		return;
	}
	idStaticList<idProjectile *, 128> globs;
	idEntity *master = anchor->GetTeamMaster() ? anchor->GetTeamMaster() : anchor;
	for ( idEntity *ent = master; ent != NULL; ent = ent->GetNextTeamEntity() ) {
		if ( ent->IsType( idProjectile::GetClassType() ) && static_cast<idProjectile *>( ent )->clinging && globs.Num() < globs.Max() ) {
			globs.Append( static_cast<idProjectile *>( ent ) );
		}
	}
	for ( int i = 0; i < globs.Num(); i++ ) {
		globs[ i ]->DropFromAnchor();
	}
}

/*
================
idProjectile::UpdatePin

Pins the corpse this projectile is stuck in once its ragdoll is up: a
ball-and-socket joint from the body it hit to the first surface within
"maxPinDistance" behind that body, free to swing 90 degrees about the
projectile's line. Until a surface is that close the projectile keeps looking.
The joint is transient, left out of saves, so a loaded game has the corpse
unpinned; a corpse takes one pin.
================
*/
void idProjectile::UpdatePin( void ) {
	idEntity *ent = pinVictim.GetEntity();
	if ( ent == NULL || !ent->IsType( idActor::GetClassType() ) ) {
		pinVictim = NULL;
		return;
	}
	idActor *victim = static_cast<idActor *>( ent );
	if ( !victim->IsActiveAF() ) {
		// the ragdoll is not up yet (or never will be, and the fuse ends the wait)
		return;
	}

	idPhysics_AF *afPhysics = victim->GetAFPhysics();
	for ( int i = 0; i < afPhysics->GetNumConstraints(); i++ ) {
		if ( afPhysics->GetConstraint( i )->IsTransient() ) {
			pinVictim = NULL;
			return;
		}
	}

	const int bodyId = victim->BodyForClipModelId( pinClipModelId );
	idAFBody *body = ( bodyId >= 0 && bodyId < afPhysics->GetNumBodies() ) ? afPhysics->GetBody( bodyId ) : NULL;
	if ( body == NULL || body->GetClipModel() == NULL ) {
		pinVictim = NULL;
		return;
	}

	trace_t tr;
	const idVec3 start = body->GetWorldOrigin();
	gameLocal.Translation( victim, tr, start, start + pinDir * maxPinDistance, body->GetClipModel(), body->GetWorldAxis(), MASK_SOLID, victim );
	if ( tr.fraction >= 1.0f ) {
		return;
	}

	idAFConstraint_BallAndSocketJoint *pin = new idAFConstraint_BallAndSocketJoint( va( "pin_%d", entityNumber ), body, NULL );
	pin->SetAnchor( tr.endpos );
	pin->SetConeLimit( -pinDir, 90.0f, -pinDir );
	pin->SetTransient( true );
	afPhysics->AddConstraint( pin );
	pinVictim = NULL;

	if ( g_debugDamage.GetBool() ) {
		gameLocal.Printf( "projectile '%s' pinned '%s' (body %d) at %s\n", GetName(), victim->GetName(), bodyId, tr.endpos.ToString( 0 ) );
	}
}

/*
================
idProjectile::ApplyImpactForce

openQ4: "impactForce" pushes whatever the projectile hits along its flight,
as The Awakening's game code did (the spike gun knocks bodies back towards
the wall it pins them to). An articulated figure takes the push on the body
that was hit, anything else at the middle of its bounds. No retail def sets
the key. Campaign only: the multiplayer library never read it.
================
*/
void idProjectile::ApplyImpactForce( idEntity *ent, const trace_t &collision, const idVec3 &dir ) {
	if ( gameLocal.isMultiplayer ) {
		return;
	}
	const float force = spawnArgs.GetFloat( "impactForce", "0" );
	if ( force == 0.0f || ent == NULL || ent == gameLocal.world || gameLocal.isClient ) {
		return;
	}
	if ( ent->GetPhysics()->IsType( idPhysics_AF::GetClassType() ) ) {
		ent->ApplyImpulse( this, collision.c.id, collision.c.point, dir * force );
		return;
	}
	ent->GetPhysics()->ApplyImpulse( 0, ent->GetPhysics()->GetAbsBounds().GetCenter(), dir * force );
}

void idProjectile::SpawnImpactEntities(const trace_t& collision, const idVec3 velocity)
{
	if( impactEntity.Length() == 0 || numImpactEntities == 0 )
		return;

	const idDict* impactEntityDict = gameLocal.FindEntityDefDict(impactEntity);
	if ( impactEntityDict == NULL || numImpactEntities <= 0 )
		return;

	idVec3 tempDirection;
	idVec3 direction;
	direction.Zero();

	idVec3 up = collision.c.normal;
	if ( up.Normalize() == 0.0f ) {
		up.Set( 0.0f, 0.0f, 1.0f );
	}

	//Calculate the axes for that are oriented to the impact point. 
	idMat3 impactAxes;

	idVec3 right = velocity.Cross(up);
	idVec3 forward;
	if ( right.LengthSqr() > VECTOR_EPSILON ) {
		right.Normalize();
		forward = up.Cross(right);
		forward.Normalize();
	} else {
		up.NormalVectors( right, forward );
	}
	impactAxes[0] = forward;
	impactAxes[1] = right;
	impactAxes[2] = up;

	//Calculate the reflection vector by calculating the forward component and up component of the projectile direction
	//idVec3 reflectionVelocity = (forward * (velocity*0.33f * forward));// - (up * (velocity * up));
	idVec3 reflectionVelocity = up * 0.01f;

	//The algorithm below will launch entities at a random pitch and somewhat random yaw.
	//The yaw is calculated by dividing 360 by the number of entities to spawn. This creates
	//a distribution slice. Then using the slice percentage, this will determine how much of the
	//slice to use.
	//This creates a random,but somewhat even coverage of the circle.

	//Calculate the slice size and pick a random start position.
    int sliceSize = 360 / numImpactEntities;
	int startPosition = rvRandom::irand(0, 360);

	//Move the origin away from the collision point. This prevents the projectiles
	//from colliding with the surface.
	idVec3 origin = collision.endpos;
	origin += 10.0f * collision.c.normal;

	// openQ4: in single player a glob that would burst on contact with what this projectile
	// struck bursts there at once and clings to it (ClingTo)
	idEntity *struck = ( collision.c.entityNum >= 0 && collision.c.entityNum < MAX_GENTITIES ) ? gameLocal.entities[ collision.c.entityNum ] : NULL;
	const bool struckActor = struck != NULL && ( struck->IsType( idActor::GetClassType() ) || struck->IsType( idAFAttachment::GetClassType() ) );
	const bool cling = !gameLocal.isMultiplayer && !gameLocal.isClient && struck != NULL &&
		impactEntityDict->GetBool( struckActor ? "detonate_on_actor" : "detonate_on_world" );

	for(int i = 0;i < numImpactEntities; i++)
	{
		idProjectile* spawnProjectile = NULL;
		idEntity* spawnedEntity = NULL;
		gameLocal.SpawnEntityDef(*impactEntityDict,&spawnedEntity);
		// openQ4: the def decides what spawns. Anything that is not a projectile
		// used to be treated as one, with methodOfDeath written into it.
		if ( spawnedEntity != NULL ) {
			if ( spawnedEntity->IsType( idProjectile::GetClassType() ) ) {
				spawnProjectile = static_cast<idProjectile*>( spawnedEntity );
			} else {
				gameLocal.Warning( "impact entity '%s' of '%s' is not a projectile", spawnedEntity->GetEntityDefName(), GetEntityDefName() );
				spawnedEntity->PostEventMS( &EV_Remove, 0 );
			}
		}
		if(spawnProjectile != NULL)
		{
			int pitch = rvRandom::irand(ieMinPitch, ieMaxPitch);
			int sliceMiddle = (i * sliceSize) + startPosition;
			int sliceSloppiness = (sliceSize * ieSlicePercentage) / 2;

			int yaw = rvRandom::irand(sliceMiddle - sliceSloppiness, sliceMiddle + sliceSloppiness);
			yaw = yaw % 360;

			float cosPitch = idMath::Cos(DEG2RAD(pitch));
			tempDirection.x = cosPitch * idMath::Cos(DEG2RAD(yaw));
			tempDirection.y = cosPitch * idMath::Sin(DEG2RAD(yaw));
			tempDirection.z = idMath::Sin(DEG2RAD(pitch));

			spawnProjectile->SetOwner(owner);
			spawnProjectile->methodOfDeath = methodOfDeath;

			//Now orient the direction to the surface world orientation.
			direction = impactAxes * tempDirection;
			// openQ4: Create gives the glob's clip model its owner, as every other launch does,
			// so a burst neither collides with itself nor stops on the shooter
			spawnProjectile->Create(owner.GetEntity(), origin, direction);
			spawnProjectile->Launch(origin, direction, reflectionVelocity);

			if ( g_debugDamage.GetBool() ) {
				gameLocal.Printf( "projectile '%s' bursts '%s' at %s\n", GetName(), spawnProjectile->GetName(), origin.ToString( 0 ) );
			}

			if ( cling ) {
				spawnProjectile->ClingTo( collision, struck );
			}
		}
	}
}

/*
=================
idProjectile::DefaultDamageEffect
=================
*/
void idProjectile::DefaultDamageEffect( const trace_t &tr, const idVec3 &velocity, const char *damageDefName ) {
	if ( spawnArgs.GetBool( "detonate_fx_only" ) ) {
		return;
	}
	idEntity* ent;
	idMat3	  axis;
	ent = ( tr.c.entityNum >= 0 && tr.c.entityNum < MAX_GENTITIES ) ? gameLocal.entities[ tr.c.entityNum ] : NULL;

	// Make sure we want to play effects
	if  ( (!*spawnArgs.GetString( "def_splash_damage" ) || spawnArgs.GetBool( "bloodyImpactEffect" ))
		&& owner.GetEntity( ) && ent && !ent->CanPlayImpactEffect( owner, ent ) ) {
		return;
	}

	// CG_VehicleWeaponImpact overrides both hit and miss before ordinary
	// weapon selection. Even actor hits use the missile contact normal.
	if ( spawnArgs.GetString( "fx_vehicle_impact" )[ 0 ] ) {
		gameLocal.PlayEffect( spawnArgs, "fx_vehicle_impact", tr.c.point, tr.c.normal.ToMat3( ), false, vec3_origin,
							  spawnArgs.GetBool( "no_impact_prediction" ), true );
		return;
	}

	// Effect axis when hitting actors is along the direction of impact because actor models are 
	// very detailed.
	if ( ent && ( ent->IsType( idActor::GetClassType() ) || ent->IsType( idAFAttachment::GetClassType() ) ) ) {
		idVec3 dir;
		dir = velocity;
		dir.Normalize ( );
		axis = ((-dir + tr.c.normal) * 0.5f).ToMat3();
		
		// Play an actor specific impact effect?
		const idDecl *actorImpactEffect = gameLocal.GetEffect( spawnArgs, "fx_impact_actor", tr.c.materialType );
		if ( actorImpactEffect ) {
			gameLocal.PlayEffect( actorImpactEffect, tr.c.point, axis, false, vec3_origin, true, true );
			return;
		}
	} else {
		axis = tr.c.normal.ToMat3();
	}

	float		  particleAttenuation;
	const idDecl *impact = gameLocal.WeaponImpactEffect( spawnArgs, tr, particleAttenuation );
	const bool	  repeater = gameLocal.gameTitle != jkx::TITLE_UNSET && spawnArgs.GetBool( "repeater_alt" );
	if ( repeater ) {
		const bool actor = ent && ( ent->IsType( idActor::Type ) || ent->IsType( idAFAttachment::Type ) );
		axis			 = jkx::RepeaterRippleUp( gameLocal.isMultiplayer, actor ) ? idVec3( 0, 0, 1 ).ToMat3( )
																				   : tr.c.normal.ToMat3( );
	}
	if ( !ent || ( !ent->IsType( idActor::Type ) && !ent->IsType( idAFAttachment::Type ) ) ) {
		impact = jkx::PelletWallEffect( *this, tr, impact );
	}

	// Play an impact effect on the entity that got hit
	rvClientEffect *effect;
	// Repeater rings expand around the original contact even if a door moves.
	if ( !repeater && ent && ent->IsType( idMover::GetClassType( ) ) ) {
		effect = ent->PlayEffect( impact, tr.c.point, axis, false, vec3_origin,
								  spawnArgs.GetBool( "no_impact_prediction" ), true );
	} else {
		effect = gameLocal.PlayEffect( impact, tr.c.point, axis, false, vec3_origin,
									   spawnArgs.GetBool( "no_impact_prediction" ), true );
	}
	if ( effect != NULL && particleAttenuation != 1.0f ) {
		effect->Attenuate( particleAttenuation );
	}
}

/*
================
idProjectile::Killed
================
*/
void idProjectile::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( spawnArgs.GetBool( "detonate_on_death" ) ) {
		Explode( NULL, true );
		physicsObj.ClearContacts();
		physicsObj.PutToRest();
	} else {
		Fizzle();
	}
}

/*
================
idProjectile::Fizzle
================
*/
void idProjectile::Fizzle( void ) {
	if ( state == EXPLODED || state == FIZZLED ) {
		return;
	}

	if ( predictedProjectiles ) {
		if ( state == IMPACTED ) {
			return;
		}		
	} else {
		if ( gameLocal.isClient ) {
			return;
		}
	}

	StopSound( SND_CHANNEL_BODY, false );
	StartSound( "snd_fizzle", SND_CHANNEL_BODY, 0, false, NULL );

	gameLocal.PlayEffect( spawnArgs, "fx_fuse", GetPhysics()->GetOrigin(), GetPhysics()->GetAxis() );

	fl.takedamage = false;
	physicsObj.SetContents( 0 );
	physicsObj.GetClipModel()->Unlink();
	physicsObj.PutToRest();

	// No more fly effects
	StopEffect( "fx_fly" );
	if( flyEffect)	{
		//flyEffect->Event_Remove();
	}

	Hide();
	FreeLightDef();

	state = FIZZLED;

	int removeTime = spawnArgs.GetInt( "remove_time", "1500" );
	
	if ( predictedProjectiles ) {
		// ensure the projectile makes it in to at least one snapshot
		int snapshotTime = gameLocal.GetMSec() + cvarSystem->GetCVarInteger( "net_serverSnapshotDelay" );	if ( removeTime < snapshotTime )
		if ( removeTime < snapshotTime ) {
			removeTime = snapshotTime;
		}
	}

	// openQ4: a fizzled single-player projectile stops emitting damage
	if ( !gameLocal.isMultiplayer ) {
		CancelEvents( &EV_EmitDamage );
	}

 	CancelEvents( &EV_Fizzle );
	PostEventMS( &EV_Remove, removeTime );
}

/*
================
idProjectile::Event_RadiusDamage
================
*/
void idProjectile::Event_RadiusDamage( idEntity *ignore ) {
	if ( IsType( jkxDeployedCharge::Type ) && static_cast<jkxDeployedCharge *>( this )->ApplyDeploymentSplash( ) ) {
		return;
	}
	if ( jkx::FlechetteSplashMP( *this, ignore, damagePower, hitCount ) ) {
		return;
	}
	const char *splash_damage = spawnArgs.GetString( "def_splash_damage" );
	if ( splash_damage[0] != '\0' ) {
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP &&
			 !idStr::Icmp( GetEntityDefName( ), "rocket_projectile" ) ) {
			jkx::BobaDustFallNear( physicsObj.GetOrigin( ), 10 );
		}
		gameLocal.RadiusDamage( physicsObj.GetOrigin(), this, owner, ignore, this, splash_damage, damagePower, &hitCount );
	}
}

/*
================
idProjectile::Event_ResidualDamage
================
*/
void idProjectile::Event_ResidualDamage ( idEntity* ignore ) {
	const char *residual_damage = spawnArgs.GetString( "def_residual_damage" );
	if ( residual_damage[0] != '\0' ) {
		if ( g_debugDamage.GetBool() ) {
			const idEntity *anchor = GetBindMaster();
			gameLocal.Printf( "projectile '%s' burns at %s%s%s\n", GetName(), physicsObj.GetOrigin().ToString( 0 ),
				anchor ? " on " : "", anchor ? anchor->GetName() : "" );
		}
		gameLocal.RadiusDamage( physicsObj.GetOrigin(), this, owner, ignore, this, residual_damage, damagePower, &hitCount );
	}

	// Keep the loop going
	PostEventSec ( &EV_ResidualDamage, spawnArgs.GetFloat ( "delay_residual" ), ignore );
}

void idProjectile::Event_EmitDamage ( idEntity* ignore ) {
	const char *emit_damage = spawnArgs.GetString( "def_emit_damage" );
	if ( emit_damage[0] != '\0' ) {
		gameLocal.RadiusDamage( physicsObj.GetOrigin(), this, owner, ignore, this, emit_damage, damagePower, &hitCount );
	}

	// Keep the loop going
	PostEventSec ( &EV_EmitDamage, spawnArgs.GetFloat ( "delay_emit_damage" ), ignore );
}

void idProjectile::RedirectSaberBolt( idActor &wielder, const idVec3 &origin, const idVec3 &direction, float speed ) {
	RedirectMissile( wielder, origin, direction, speed, true );
}

void idProjectile::RedirectForceMissile( idActor &wielder, const idVec3 &direction, float velocity ) {
	if ( IsType( idGuidedProjectile::Type ) &&
		 !idStr::Icmp( spawnArgs.GetString( "def_splash_damage" ), "rocket_damage" ) ) {
		static_cast<idGuidedProjectile *>( this )->CancelGuide( );
	}
	if ( gameLocal.isMultiplayer && !idStr::Icmp( spawnArgs.GetString( "def_splash_damage" ), "rocket_damage" ) ) {
		// G_ReflectMissile clears the rocket's think and nextthink.
		CancelEvents( &EV_Fizzle );
	}
	RedirectMissile( wielder, physicsObj.GetOrigin( ), direction, velocity, false );
}

void idProjectile::RestoreForceMissileMP( ) {
	if ( syncPhysics || state != LAUNCHED || !gameLocal.world || !gameLocal.isClient ) {
		return;
	}
	const jkx::missileSpeedMP_t leg		 = gameLocal.world->MissileSpeedMP( gameLocal.GetSpawnId( this ), launchTime );
	const float					velocity = leg.speed;
	// The reliable correction may arrive after its launch snapshot.
	// Never infer a shrapnel bounce from a Force speed change.
	const bool changeGravity = velocity > 0.0f && spawnArgs.GetBool( "flechette_pellet" ) &&
							   ( physicsObj.GetGravity( ).z < 0.0f ) != leg.shrapnelGravity;
	if ( changeGravity ) {
		physicsObj.SetGravity( leg.shrapnelGravity ? jkx::TrajectoryGravity( gameLocal.GameVariant( ), vec3_origin )
												   : vec3_origin );
	}
	if ( jkx::AcceleratedMissileMP( *this ) ) {
		if ( !changeGravity && physicsObj.IsAtRest( ) && ( velocity <= 0.0f || velocity == launchSpeed ) ) {
			return;
		}
		if ( velocity > 0.0f ) {
			launchSpeed = velocity;
		}
		deadReckonPrestep = 0;
		physicsObj.SetOrigin( DeadReckonOrigin( gameLocal.time ) );
		physicsObj.SetLinearVelocity( jkx::FlightVelocityMP( launchSpeed * launchDir, gameLocal.time - launchTime ) );
		UpdateVisuals( );
		return;
	}
	if ( velocity > 0.0f && ( changeGravity || launchSpeed != velocity || deadReckonPrestep ) ) {
		launchSpeed		  = velocity;
		deadReckonPrestep = 0;
		physicsObj.SetOrigin( DeadReckonOrigin( gameLocal.time ) );
		physicsObj.SetLinearVelocity( velocity * launchDir );
		UpdateVisuals( );
	}
}

void idProjectile::RedirectMissile( idActor &wielder, const idVec3 &origin, const idVec3 &direction, float velocity,
									bool saber ) {
	const idMat3 axis		 = direction.ToMat3( );
	const idQuat orientation = axis.ToQuat( );
	// G_ReflectMissile retains the first shooter when a bolt changes hands again.
	if ( owner.GetEntity( ) && !spawnArgs.FindKey( "lastEnemy" ) ) {
		spawnArgs.SetInt( "lastEnemy", owner.GetSpawnId( ) );
	}
	SetOwner( &wielder );
	physicsObj.GetClipModel( )->SetOwner( &wielder );
	if ( IsType( jkxBoltProjectile::Type ) ) {
		static_cast<jkxBoltProjectile *>( this )->RestartBlasterTrail( );
	}
	if ( saber ) {
		physicsObj.SetBouncyness( 0.0f, false );
	} else {
		updateVelocity = false;
		speed.Init( gameLocal.time, 0, velocity, velocity );
	}
	if ( gameLocal.isMultiplayer && !gameLocal.isClient ) {
		// A redirected bolt starts a new flight leg without the muzzle prestep.
		launchOrig		  = origin;
		launchDir		  = direction;
		launchTime		  = gameLocal.time;
		deadReckonPrestep = 0;
		if ( !syncPhysics && gameLocal.world && velocity != launchSpeed ) {
			launchSpeed = velocity;
			gameLocal.world->SetMissileSpeedMP( *this, velocity );
		}
	}
	physicsObj.SetOrigin( origin );
	physicsObj.SetLinearVelocity( direction * velocity );
	physicsObj.SetAxis( axis );
	rotation.Init( gameLocal.time, 0.0f, orientation, orientation );
	if ( saber && wielder.IsType( idPlayer::Type ) ) {
		wielder.spawnArgs.SetInt( "saberBlocksCnt", wielder.spawnArgs.GetInt( "saberBlocksCnt" ) + 1 );
	}
}

static bool AcademyBoltSnapshot( const idProjectile &projectile ) {
	return gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && projectile.IsType( jkxBoltProjectile::Type ) &&
		   projectile.spawnArgs.GetString( "def_bolt" )[ 0 ] && !projectile.spawnArgs.GetString( "model" )[ 0 ];
}

/*
================
idProjectile::Explode
================
*/
void idProjectile::Explode( const trace_t *collision, const bool showExplodeFX, idEntity *ignore, const char *sndExplode ) {
	idVec3		normal, endpos;
	int 		removeTime;

	if ( state == EXPLODED || state == FIZZLED ) {
		return;
	}

	if ( predictedProjectiles && state == IMPACTED ) {
		return;
	} 

	CancelEvents( &EV_EmitDamage );

	if ( spawnArgs.GetVector( "detonation_axis", "", normal ) ) {
		GetPhysics()->SetAxis( normal.ToMat3() );
	} else {
		normal = collision ? collision->c.normal : idVec3( 0, 0, 1 );
	}
	endpos = ( collision ) ? collision->endpos : GetPhysics()->GetOrigin();
	// Dispatch once at terminal contact, never for a fuse or each splash
	// victim. Configured vehicle impacts already queue their own flash.
	if ( collision && state == LAUNCHED && !gameLocal.isMultiplayer ) {
		const char *flash = spawnArgs.GetString( "impact_flash" );
		if ( *flash && !*spawnArgs.GetString( "fx_vehicle_impact" ) ) {
			idPlayer *viewer = gameLocal.GetLocalPlayer( );
			if ( viewer && viewer->GetInstance( ) == GetInstance( ) ) {
				viewer->playerView.QueueEffectFlash( flash, endpos );
			}
		}
	}

	removeTime = spawnArgs.GetInt( "remove_time", "1500" );

	// play sound
	StopSound( SND_CHANNEL_BODY, false );
	StartSound( sndExplode, SND_CHANNEL_BODY, 0, false, NULL );

	if ( spawnArgs.GetBool( "detonate_fx_only" ) ) {
		idVec3	  outward	 = collision != NULL ? collision->c.normal : -physicsObj.GetGravityNormal( );
		const int deployment = spawnArgs.GetInt( "deploy" );
		if ( collision == NULL && state == STUCK && deployment != 0 ) {
			// Trip mines mount along local X and DetPacks rest on local Z.
			outward = physicsObj.GetAxis( )[ deployment == 1 ? 0 : 2 ];
		}
		if ( outward.Normalize( ) == 0.0f ) {
			outward.Set( 0.0f, 0.0f, 1.0f );
		}
		PlayDetonateEffect( endpos + outward * 4.0f, outward.ToMat3( ) );
	} else {
		idVec3 fxDir;
		if ( physicsObj.GetGravityNormal( ) != vec3_zero ) {
			fxDir = -physicsObj.GetGravityNormal( );
		} else {
			fxDir = -physicsObj.GetLinearVelocity( );
			fxDir.Normalize( );
		}

		if ( predictedProjectiles ) {
			if ( ( gameLocal.isClient || gameLocal.isListenServer ) && !playedDamageEffect ) {
				PlayDetonateEffect( endpos, fxDir.ToMat3( ) );
			}
		} else if ( showExplodeFX ) {
			PlayDetonateEffect( endpos, fxDir.ToMat3() );
		}
	}

	// Stop the fly effect without destroying particles to ensure the trail within can persist.
	StopEffect( "fx_fly" );	
	
	// Stop the remaining particles
	StopAllEffects( );

	Hide();
	FreeLightDef();

	// WP_Explode and laserTrapExplode use the mounted origin. The SP
	// thermal fuse even computes a raised point but never passes it to
	// G_RadiusDamage. WP_flechette_alt_blow uses the trajectory point.
	const bool intercepted = !collision && spawnArgs.GetBool( "interceptable_rocket" );
	const bool campaignFuse = !collision && !gameLocal.isMultiplayer && GetGameTitle( ) != jkx::TITLE_UNSET &&
							  ( IsType( jkxThermalProjectile::Type ) || spawnArgs.GetBool( "flechette_grenade" ) );
	if ( !campaignFuse && !IsType( jkxDeployedCharge::Type ) && !intercepted && !jkx::FlechetteGrenadeMP( *this ) ) {
		GetPhysics( )->SetOrigin( GetPhysics( )->GetOrigin( ) + 8.0f * normal );
	}

	fl.takedamage = false;
	physicsObj.SetContents( 0 );
	physicsObj.PutToRest();

	if ( predictedProjectiles ) {
		state = showExplodeFX ? EXPLODED : IMPACTED;
	} else {
		state = EXPLODED;
	}

	if ( g_debugDamage.GetBool() ) {
		const idEntity *hit = collision ? gameLocal.entities[ collision->c.entityNum ] : NULL;
		gameLocal.Printf( "projectile '%s' exploded at %s: %s%s, ground contacts %d\n", GetName(), endpos.ToString( 0 ),
			hit ? "hit " : "fuse", hit ? hit->GetName() : "", physicsObj.HasGroundContacts() ? 1 : 0 );
	}

	if ( gameLocal.isClient ) {
		return;
	}

 	// alert the ai
 	gameLocal.AlertAI( owner.GetEntity() );

	// bind the projectile to the impact entity if necesary
	if ( collision && gameLocal.entities[collision->c.entityNum] && spawnArgs.GetBool( "bindOnImpact" ) ) {
		Bind( gameLocal.entities[collision->c.entityNum], true );
	}

	// A model-less bolt can hit before the first snapshot. Keep the
	// terminal state long enough to retire the owner's local preview.
	const int  interval = Max( gameLocal.GetMSec( ), cvarSystem->GetCVarInteger( "net_serverSnapshotDelay" ) );
	const bool earlyBolt =
		!predictedProjectiles && gameLocal.time - launchTime <= interval && AcademyBoltSnapshot( *this );
	if ( earlyBolt || ( syncPhysics && ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ||
										 gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) ) ) {
		removeTime = Max( spawnArgs.GetInt( "detonate_remove_time", "0" ), 2 * interval + gameLocal.GetMSec( ) );
	} else if ( predictedProjectiles ) {
		removeTime = spawnArgs.GetInt( "detonate_remove_time", "0" );
	
		// ensure the projectile makes it in to at least one snapshot
		int snapshotTime = gameLocal.GetMSec() + cvarSystem->GetCVarInteger( "net_serverSnapshotDelay" );
		if ( removeTime < snapshotTime ) {
			removeTime = snapshotTime;
		}
	} else {
		removeTime = 0;
	}

	// splash damage
	float delay = spawnArgs.GetFloat( "delay_splash" );
	if ( delay ) {
		if ( removeTime < delay * 1000 ) {
			removeTime = ( delay + 0.10 ) * 1000;
		}
		PostEventSec( &EV_RadiusDamage, delay, ignore );
	} else {
		Event_RadiusDamage( ignore );
	}

	// Residual damage (damage over time)
	delay = SEC2MS ( spawnArgs.GetFloat ( "delay_residual" ) );
	if ( delay > 0.0f ) {
		PostEventMS ( &EV_ResidualDamage, delay, ignore );

		// Keep the projectile around until the residual damage is done		
		delay = SEC2MS ( spawnArgs.GetFloat ( "residual_time" ) );
		if ( removeTime < delay ) {
			removeTime = delay;
		}
	}
			
 	CancelEvents( &EV_Explode );
	PostEventMS( &EV_Remove, removeTime );
}

/*
================
idProjectile::GetVelocity
================
*/
idVec3 idProjectile::GetVelocity( const idDict *projectile ) {
	idVec3 velocity;	

	velocity.Zero ( );
	if ( projectile && !projectile->GetFloat ( "speed", "0", velocity.x ) ) {
		projectile->GetVector( "velocity", "0 0 0", velocity );
	}
	return velocity;
}

/*
================
idProjectile::GetGravity
================
*/
idVec3 idProjectile::GetGravity( const idDict *projectile ) {
	if ( projectile ) {
		return gameLocal.GetGravity ( ) * projectile->GetFloat( "gravity" );
	}
	return vec3_origin;
}

/*
================
idProjectile::GetClipMask

openQ4: what a projectile of this def collides with, as Spawn sets it. A VR
gun held in the hand clears its launch with it before the projectile exists
(idPlayer::GetVRAimMarker, rvWeapon::Attack).
================
*/
int idProjectile::GetClipMask( const idDict *projectile ) {
	if ( projectile == NULL ) {
		return MASK_SHOT_RENDERMODEL | CONTENTS_PROJECTILECLIP | CONTENTS_LARGESHOTCLIP | CONTENTS_PROJECTILE;
	}
	int clipMask = projectile->GetBool( "clipmask_rendermodel", "1" ) ? MASK_SHOT_RENDERMODEL : MASK_SHOT_BOUNDINGBOX;

	// all projectiles are projectileclip
	clipMask |= CONTENTS_PROJECTILECLIP;

	if ( projectile->GetBool( "clipmask_largeshot", "1" ) ) {
		clipMask |= CONTENTS_LARGESHOTCLIP;
	}

	if ( projectile->GetBool( "clipmask_moveable", "0" ) ) {
		clipMask |= CONTENTS_MOVEABLECLIP;
	}
	if ( projectile->GetBool( "clipmask_monsterclip", "0" ) ) {
		clipMask |= CONTENTS_MONSTERCLIP;
	}
	return clipMask | CONTENTS_PROJECTILE;
}

/*
================
idProjectile::PlayPainEffect
================
*/
void idProjectile::PlayPainEffect ( idEntity* ent, int damage, const rvDeclMatType* materialType, const idVec3& origin, const idVec3& dir )  {
	static int  damageTable[] = { 100, 50, 25, 10, 0 };
	int			index;

	// Normalize the damage value to the damage table	
	for ( index = 0; damage < damageTable[index] && damageTable[index]; index ++ );
	
	// loop until we find a pain effect, trying lower damage numbers if needed
	for ( ; damageTable[index]; index ++ ) {
		// Try the pain effect for the  current damage value and if it plays then
		// we are done
		if ( ent->PlayEffect( gameLocal.GetEffect( spawnArgs, va( "fx_pain%d", damageTable[index] ), materialType ), origin, dir.ToMat3()  ) ) {
			return;
		}
	}

	// Play the default pain effect		
	ent->PlayEffect( gameLocal.GetEffect ( spawnArgs, "fx_pain", materialType ), origin, dir.ToMat3() );
}

/*
================
idProjectile::PlayDetonateEffect
================
*/
void idProjectile::PlayDetonateEffect( const idVec3& origin, const idMat3& axis, bool forceImpact ) {
// openQ4 BEGIN
	// Classic Quake II/III explosion dlight.  Nothing in the shipped Quake 4
	// detonation effects flashes the room, so this is the whole of it.
	G_ClassicExplosionFlash( spawnArgs, origin );
// openQ4 END
	if ( jkx::PlayRocketBlast( *this, origin, axis ) ) {
		return;
	}

	const bool detonateOnly = spawnArgs.GetBool( "detonate_fx_only" );
	if ( !jkx::PlayDetonationGraph( detonateOnly, gameLocal.isClient, predictedProjectiles ) ) {
		return;
	}
	if ( !detonateOnly && ( physicsObj.HasGroundContacts( ) || ( forceImpact && predictedProjectiles ) ) ) {
		if ( spawnArgs.GetBool( "detonateTestGroundMaterial" ) ) {
			trace_t tr;
			idVec3 down;
			down = GetPhysics()->GetOrigin() + GetPhysics()->GetGravityNormal()*8.0f;
			gameLocal.Translation( this, tr, GetPhysics()->GetOrigin(), down, GetPhysics()->GetClipModel(), GetPhysics()->GetClipModel()->GetAxis(), GetPhysics()->GetClipMask(), this );
			gameLocal.PlayEffect( gameLocal.GetEffect( spawnArgs, "fx_impact", tr.c.materialType, tr.c.material ), origin, axis, false, vec3_origin, true, true );
		} else {
			const idMaterial *groundMat = NULL;
			const rvDeclMatType *groundMatType = NULL;
			G_ProbeGroundTerrainSurface( this, origin, GetPhysics()->GetGravityNormal(), 48.0f, groundMat, groundMatType );
			gameLocal.PlayEffect( gameLocal.GetEffect( spawnArgs, "fx_impact", groundMatType, groundMat ), origin, axis, false, vec3_origin, true, true );
		}
		return;
	}

	const idMaterial *groundMat = NULL;
	const rvDeclMatType *groundMatType = NULL;
	if ( G_ProbeGroundTerrainSurface( this, origin, GetPhysics()->GetGravityNormal(), 48.0f, groundMat, groundMatType ) ) {
		gameLocal.PlayEffect( gameLocal.GetEffect( spawnArgs, "fx_detonate", groundMatType, groundMat ), origin, axis, false, vec3_origin, true, true );
		return;
	}

	gameLocal.PlayEffect( spawnArgs, "fx_detonate", origin, axis, false, vec3_origin, true, true );
}

/*
================
idProjectile::Event_Explode
================
*/
void idProjectile::Event_Explode( void ) {
	// events are processed outside of the think loop, so set the current thinking ent appropriately
	idEntity* think = gameLocal.currentThinkingEntity;
	gameLocal.currentThinkingEntity = this;
	Explode( NULL, true );
	gameLocal.currentThinkingEntity = think;
}

static bool GuidedLauncherMP( const idProjectile &projectile ) {
	return gameLocal.isMultiplayer && projectile.GetGameTitle( ) != jkx::TITLE_UNSET &&
		   !idStr::Icmp( projectile.GetEntityDefName( ), "rocket_guided" ) &&
		   projectile.IsType( idGuidedProjectile::Type );
}

/*
================
idProjectile::Event_Fizzle
================
*/
void idProjectile::Event_Fizzle( void ) {
	// Both MP releases replace CreateMissile's ten-second free with
	// rocketThink while locked. GuideTo runs after Launch posts this event.
	if ( GuidedLauncherMP( *this ) &&
		 static_cast<idGuidedProjectile *>( this )->GetGuideType( ) == idGuidedProjectile::GUIDE_ENTITY ) {
		return;
	}
	idEntity* think = gameLocal.currentThinkingEntity;
	gameLocal.currentThinkingEntity = this;
	Fizzle();
	gameLocal.currentThinkingEntity = think;
}

/*
================
idProjectile::Event_Touch
================
*/
void idProjectile::Event_Touch( idEntity *other, trace_t *trace ) {
	if ( IsHidden() ) {
		return;
	}

	if ( other != owner.GetEntity() ) {
		idEntity* think = gameLocal.currentThinkingEntity;
		gameLocal.currentThinkingEntity = this;

		trace_t collision;

		memset( &collision, 0, sizeof( collision ) );
		collision.c.point = GetPhysics()->GetOrigin();
		collision.c.normal.Set( 0, 0, 1 );
		collision.c.entityNum = other ? other->entityNumber : ENTITYNUM_NONE;

		bool playDefaultDamageEffect = predictedProjectiles ? !playedDamageEffect : true;
		if ( playDefaultDamageEffect ) {
			DefaultDamageEffect( collision, collision.c.normal, NULL );
			playedDamageEffect = true;
		}
		Explode( NULL, !predictedProjectiles );

		gameLocal.currentThinkingEntity = think;
	}
}

/*
================
idProjectile::ClientPredictionThink
================
*/
void idProjectile::ClientPredictionThink( void ) {
	// JKX bolts submit independent beam and sprite handles from Present().
	if ( !renderEntity.hModel && clientEntities.IsListEmpty( ) && !IsType( jkxBoltProjectile::Type ) &&
		 !jkx::VehicleFlightCueJK3MP( *this ) ) {
		return;
	}
	// Prediction may replay the same authoritative snapshot while reconciling a
	// remote client.  Do not advance physics or effect ownership more than once
	// for that snapshot; repeated presentation frames only resubmit transforms.
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	if ( !syncPhysics && state == LAUNCHED ) {
		if ( jkx::AcceleratedMissileMP( *this ) ) {
			if ( physicsObj.IsAtRest( ) || gameLocal.time <= launchTime ) {
				Present( );
				return;
			}
			// Think still advances one native step. Seed the beginning of
			// that step, not the end of the frame we are about to simulate.
			const int start = gameLocal.GetPreviousTime( );
			physicsObj.SetAxis( launchDir.ToMat3( ) );
			physicsObj.SetOrigin( DeadReckonOrigin( start ) );
			physicsObj.SetLinearVelocity( jkx::FlightVelocityMP( launchSpeed * launchDir, start - launchTime ) );
		} else {
			physicsObj.SetAxis( launchDir.ToMat3( ) );
			physicsObj.SetOrigin( DeadReckonOrigin( gameLocal.time ) );
			physicsObj.SetLinearVelocity( launchSpeed * launchDir );
		}
	}
	Think();
}

// The native projectile owner is damage credit. Raven separately gives
// radar the firing vehicle and, only for a vehicle lock, the target hull.
// Send once on acknowledged visibility, including late join and PVS return.
void idProjectile::ReplayRadarJK3MP( int clientNum ) const {
	static_assert( EVENT_VEHICLE_RADAR < 256 );
	byte	 data[ 24 ];
	idBitMsg msg;
	msg.Init( data, sizeof( data ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteLong( gameLocal.GetSpawnId( this ) );
	msg.WriteByte( EVENT_VEHICLE_RADAR );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 8, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	msg.WriteLong( radarVehicleJK3MP );
	msg.WriteLong( radarTargetJK3MP );
	networkSystem->ServerSendReliableMessage( clientNum, msg );
}

bool idProjectile::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_VEHICLE_RADAR ) {
		if ( gameLocal.isClient && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
			 msg.GetRemainingReadBits( ) == 64 ) {
			radarVehicleJK3MP = msg.ReadLong( );
			radarTargetJK3MP  = msg.ReadLong( );
		}
		return true;
	}
	return idEntity::ClientReceiveEvent( event, time, msg );
}

/*
================
idProjectile::WriteToSnapshot
================
*/
void idProjectile::WriteToSnapshot( idBitMsgDelta &msg ) const {
	if ( syncPhysics ) {
		physicsObj.WriteToSnapshot( msg );
	}

	// Report stationary flechettes without binding the server entity or
	// changing the grenade fuse or the short shrapnel removal deadline.
	const bool stopped = jkx::RestingGrenadeMP( jkx::FlechetteFlightMP( *this ), syncPhysics, state == LAUNCHED,
												physicsObj.IsAtRest( ) );
	msg.WriteBits( stopped ? STUCK : state, 3 );
	if ( state >= LAUNCHED ) {
		// feed the client with start position, direction and time. let the client do everything else
		// Each uninterrupted flight leg keeps the same launch fields.
		const idVec3 &origin	= stopped ? physicsObj.GetOrigin( ) : launchOrig;
		const idVec3  direction = stopped ? rotation.GetCurrentValue( gameLocal.time ).ToMat3( )[ 0 ] : launchDir;
		msg.WriteLong( stopped ? physicsObj.GetRestStartTime( ) : launchTime );
		msg.WriteFloat( origin[ 0 ] );
		msg.WriteFloat( origin[ 1 ] );
		msg.WriteFloat( origin[ 2 ] );
		// openQ4: 16 bits a component (protocol 2.42). The 24-bit direction kept 7 bits a
		// component while the server flies the exact one, so a client drew every rocket,
		// nail and bolt up to 0.3 degrees off its real path, about 5 units in 1,000, for
		// the whole flight.
		msg.WriteShort( idMath::ClampInt( -32767, 32767, idMath::FtoiFast( direction[ 0 ] * 32767.0f ) ) );
		msg.WriteShort( idMath::ClampInt( -32767, 32767, idMath::FtoiFast( direction[ 1 ] * 32767.0f ) ) );
		msg.WriteShort( idMath::ClampInt( -32767, 32767, idMath::FtoiFast( direction[ 2 ] * 32767.0f ) ) );

		int ownerNum = (GetOwner() && GetOwner()->entityNumber < MAX_CLIENTS) ? GetOwner()->entityNumber : MAX_CLIENTS;
		msg.WriteBits( ownerNum, idMath::BitsForInteger(MAX_CLIENTS) );
	}
}

/*
================
idProjectile::ReadFromSnapshot
================
*/
void idProjectile::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	projectileState_t newState;
	particlePState_t newPhysicsState;
	idEntity *ownerEnt = NULL;
	int newLaunchTime = launchTime;
	idVec3 newLaunchOrig = launchOrig;
	idVec3 newLaunchDir = launchDir;
	int ownerNum = MAX_CLIENTS;

	if ( syncPhysics ) {
		if ( !physicsObj.DecodeSnapshotState( msg, newPhysicsState ) ) {
			return;
		}
	}

	newState = (projectileState_t) msg.ReadBits( 3 );
	if ( newState >= LAUNCHED ) {
		newLaunchTime = msg.ReadLong();
		newLaunchOrig[ 0 ] = msg.ReadFloat();
		newLaunchOrig[ 1 ] = msg.ReadFloat();
		newLaunchOrig[ 2 ] = msg.ReadFloat();
		if ( gameLocal.LegacySnapshotFormat() ) {
			newLaunchDir = msg.ReadDir( 24 );
		} else {
			newLaunchDir[ 0 ] = msg.ReadShort() * ( 1.0f / 32767.0f );
			newLaunchDir[ 1 ] = msg.ReadShort() * ( 1.0f / 32767.0f );
			newLaunchDir[ 2 ] = msg.ReadShort() * ( 1.0f / 32767.0f );
			if ( newLaunchDir.Normalize() == 0.0f ) {
				newLaunchDir = launchDir;
			}
		}

		ownerNum = msg.ReadBits( idMath::BitsForInteger(MAX_CLIENTS) );
	}
	if ( msg.IsReadOverflowed() ) {
		return;
	}

	// A repeated flight snapshot must not relaunch a locally settled
	// grenade. A new leg or speed correction may still wake it up.
	const bool retainRest = !syncPhysics && state == LAUNCHED && newState == LAUNCHED && physicsObj.IsAtRest( ) &&
							newLaunchOrig == launchOrig && newLaunchDir == launchDir &&
							jkx::AcceleratedMissileMP( *this );

	// A teleporter relaunch on the server re-stamps launchTime AND launchOrig without
	// re-arming predictTime, which RunPhysics already spent on the launch frame, so that
	// leg carries no prestep.  A match-clock shift moves launchTime on both ends by the
	// same delta and never touches launchOrig, so the origin change is what tells the two
	// apart; launchOrig is three full floats on the wire, so exact comparison is valid.
	// Without this a teleported rocket is drawn 46.75 units AHEAD of the server - the
	// same error with the sign flipped, on exactly the maps that have portals.
	if ( state == LAUNCHED && newState == LAUNCHED &&
		 newLaunchTime != launchTime && newLaunchOrig != launchOrig ) {
		deadReckonPrestep = 0;
	}

	if ( syncPhysics ) {
		physicsObj.ApplySnapshotState( newPhysicsState );
	}
	if ( newState >= LAUNCHED ) {
		launchOrig = newLaunchOrig;
		launchDir = newLaunchDir;
		if ( ownerNum >= 0 && ownerNum < MAX_CLIENTS && gameLocal.entities[ ownerNum ] && gameLocal.entities[ ownerNum ]->IsType( idPlayer::GetClassType() ) ) {
			ownerEnt = gameLocal.entities[ ownerNum ];
		}
		if ( ownerEnt && ownerEnt != GetOwner( ) && state == LAUNCHED && newState == LAUNCHED &&
			 ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ||
			   gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) ) {
			// A reflected missile can change hands without being relaunched.
			SetOwner( ownerEnt );
			physicsObj.GetClipModel( )->SetOwner( ownerEnt );
		}

		if ( predictedProjectiles && launchTime != newLaunchTime ) {
			launchTime = newLaunchTime;

			if ( !syncPhysics && !retainRest && state == LAUNCHED && newState == LAUNCHED ) {
				physicsObj.SetAxis( launchDir.ToMat3() );
				physicsObj.SetOrigin( DeadReckonOrigin( gameLocal.time ) );
				physicsObj.SetLinearVelocity( launchSpeed * launchDir );
			}

			if ( state == LAUNCHED && newState == LAUNCHED ) {
				Show();
			}

			UpdateVisuals();
		}
		
		if ( !predictedProjectiles ) {
			launchTime = newLaunchTime;
		}
	}

	const jkx::grenadeCorrectionMP_t correction =
		jkx::GrenadeCorrectionMP( jkx::FlechetteFlightMP( *this ), syncPhysics, newState == STUCK, newState == LAUNCHED,
								  state == STUCK || state == IMPACTED || state == EXPLODED || state == FIZZLED );
	if ( correction != jkx::grenadeCorrectionMP_t::None &&
		 ( state == IMPACTED || state == EXPLODED || state == FIZZLED ) ) {
		// Discard the cleanup and sound from a rejected local impact.
		CancelEvents( &EV_Remove );
		StopSound( SND_CHANNEL_BODY, false );
		playedDamageEffect = false;
	}
	if ( correction == jkx::grenadeCorrectionMP_t::Hold ) {
		// First visibility can be after the last bounce. A predicted hit may
		// also have hidden the model. Reconstruct only the resting proxy:
		// no launch effects, new fuse, attachment, or local detonation.
		if ( state == STUCK && !IsHidden( ) && physicsObj.IsAtRest( ) && physicsObj.GetOrigin( ) == launchOrig &&
			 physicsObj.GetAxis( )[ 0 ] == launchDir ) {
			return;
		}
		if ( state != LAUNCHED && state != STUCK ) {
			Create( ownerEnt, launchOrig, launchDir );
		}
		const idMat3 axis	= launchDir.ToMat3( );
		const idQuat facing = axis.ToQuat( );
		rotation.Init( gameLocal.time, 0, facing, facing );
		physicsObj.SetAxis( axis );
		physicsObj.SetOrigin( launchOrig );
		HoldStuck( );
		Show( );
		UpdateVisuals( );
		Present( );
		return;
	}
	if ( correction == jkx::grenadeCorrectionMP_t::Resume ) {
		Create( ownerEnt, launchOrig, launchDir );
		Launch( launchOrig, launchDir, vec3_origin );
		Show( );
	}

	// A synchronized JK2 throw can first enter the PVS already mounted.
	// Launch initializes effects and resets physics to the muzzle, so restore
	// the received pose before processing the authoritative state transition.
	if ( syncPhysics && state < LAUNCHED && ( newState == LAUNCHED || newState == STUCK ) &&
		 ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ||
		   gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) ) {
		Create( ownerEnt, launchOrig, launchDir );
		Launch( launchOrig, launchDir, vec3_origin );
		launchTime = newLaunchTime;
		physicsObj.ApplySnapshotState( newPhysicsState );
		Show( );
	}

	// we always create and launch at the same time
	// state on a client can be SPAWNED, LAUNCHED, EXPLODED
	// expect never to get a CREATED projectile, they should launch right away
	const bool firstLaunch = state < LAUNCHED && newState >= LAUNCHED;
	if ( firstLaunch && newState == EXPLODED && !syncPhysics && !predictedProjectiles &&
		 AcademyBoltSnapshot( *this ) ) {
		// Collide already sent the impact. This snapshot contains the start
		// of the flight, not an impact point to extrapolate or play again.
		state = EXPLODED;
		Hide( );
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_BOLT_TERMINAL spawn=%d owner=%d\n", gameLocal.GetSpawnId( this ), ownerNum );
		}
	} else if ( predictedProjectiles ) {
		if ( msg.HasChanged() ) {
			if ( !syncPhysics && !retainRest && state == LAUNCHED && newState == LAUNCHED ) {
				physicsObj.SetAxis( launchDir.ToMat3() );
				physicsObj.SetOrigin( DeadReckonOrigin( gameLocal.time ) );
				physicsObj.SetLinearVelocity( launchSpeed * launchDir );
			}
		}
		UpdateVisuals();
		
		assert( state != CREATED && newState != CREATED );
		
		if ( newState != state ) {
			if ( state < LAUNCHED && newState >= LAUNCHED ) {
				Create( ownerEnt, launchOrig, launchDir );
				Launch( launchOrig, launchDir, vec3_origin );
				Show();
			}
			switch ( newState ) {
			case STUCK:
				HoldStuck();
				break;
			case FIZZLED:
				Fizzle();
				break;
			case EXPLODED:
			case IMPACTED:
				Explode( NULL, newState == EXPLODED );
				break;
			}
		}
	} else {
		assert( state != CREATED && state != FIZZLED && newState != CREATED );

		if ( newState != state ) {
			switch ( newState ) {
			case LAUNCHED:
				Create( ownerEnt, launchOrig, launchDir );
				Launch( launchOrig, launchDir, vec3_origin );
				Show();
				break;
			case STUCK:
				if ( state == LAUNCHED ) {
					HoldStuck();
				}
				break;
			case FIZZLED:
				// A short-lived projectile can reach its terminal state before
				// this client receives a LAUNCHED snapshot.  Recreate its visual
				// pose so the terminal effect is not silently lost.
				if ( state < LAUNCHED ) {
					const idVec3 snapshotOrigin = syncPhysics ? physicsObj.GetOrigin() : launchOrig;
					const idVec3 snapshotDir = syncPhysics ? physicsObj.GetAxis()[ 0 ] : launchDir;
					Create( ownerEnt, snapshotOrigin, snapshotDir );
					if ( !syncPhysics ) {
						launchSpeed = GetVelocity( &spawnArgs ).LengthFast();
						physicsObj.SetAxis( launchDir.ToMat3() );
						// Not followed by a RunPhysics, so this lands one tic (15 units for a
						// rocket) short of the authoritative point.  It is a single frame of a
						// projectile that is about to fizzle or explode, and the terminal
						// snapshot carries no impact point to be short of.
						physicsObj.SetOrigin( DeadReckonOrigin( gameLocal.time ) );
						physicsObj.SetLinearVelocity( launchSpeed * launchDir );
					}
					UpdateVisuals();
				}
				if ( state != FIZZLED && state != EXPLODED ) {
					StopSound( SND_CHANNEL_BODY, false );
					StartSound( "snd_fizzle", SND_CHANNEL_BODY, 0, false, NULL );
					gameLocal.PlayEffect( spawnArgs, "fx_fuse", GetPhysics()->GetOrigin(), GetPhysics()->GetAxis() );
					StopAllEffects();
					Hide();
					FreeLightDef();
					state = FIZZLED;
				}
				break;
			case IMPACTED:
			case EXPLODED:
				if ( state < LAUNCHED ) {
					const idVec3 snapshotOrigin = syncPhysics ? physicsObj.GetOrigin() : launchOrig;
					const idVec3 snapshotDir = syncPhysics ? physicsObj.GetAxis()[ 0 ] : launchDir;
					Create( ownerEnt, snapshotOrigin, snapshotDir );
					if ( !syncPhysics ) {
						launchSpeed = GetVelocity( &spawnArgs ).LengthFast();
						physicsObj.SetAxis( launchDir.ToMat3() );
						// Not followed by a RunPhysics, so this lands one tic (15 units for a
						// rocket) short of the authoritative point.  It is a single frame of a
						// projectile that is about to fizzle or explode, and the terminal
						// snapshot carries no impact point to be short of.
						physicsObj.SetOrigin( DeadReckonOrigin( gameLocal.time ) );
						physicsObj.SetLinearVelocity( launchSpeed * launchDir );
					}
					UpdateVisuals();
				}
				if ( state != EXPLODED ) {
					Explode( NULL, true );
				}
				break;
			}
		}

		if ( !syncPhysics && !retainRest && state == LAUNCHED ) {
			physicsObj.SetAxis( launchDir.ToMat3() );
			physicsObj.SetOrigin( DeadReckonOrigin( gameLocal.time ) );
			physicsObj.SetLinearVelocity( launchSpeed * launchDir );
		}
		UpdateVisuals();
	}
	if ( newState == LAUNCHED ) {
		RestoreForceMissileMP( );
	}
	if ( firstLaunch && IsType( jkxBoltProjectile::Type ) ) {
		spawnArgs.SetInt( "bolt_birth", newLaunchTime );
	}
	if ( firstLaunch && ownerEnt && ownerEnt == gameLocal.GetLocalPlayer( ) &&
		 ownerEnt->IsType( jkxMultiplayerPlayer::Type ) && IsType( jkxBoltProjectile::Type ) ) {
		static_cast<jkxMultiplayerPlayer *>( ownerEnt )
			->predictedBolts.Confirm( spawnArgs.GetString( "def_bolt" ), newLaunchTime, newLaunchDir );
	}
	if ( firstLaunch && state == LAUNCHED && IsType( jkxBoltProjectile::Type ) ) {
		Present( );
	}
}

/*
===============
idProjectile::ClientStale
===============
*/
bool idProjectile::ClientStale( void ) {
	// delete stale projectile ents. if they pop back in pvs, they will be re-spawned ( rare case anyway )
	StopAllEffects();
	return true;
}

/*
================
idProjectile::GetPhysicsToVisualTransform
================
*/
bool idProjectile::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	axis = rotation.GetCurrentValue( gameLocal.GetTime() ).ToMat3() * GetPhysics()->GetAxis().Transpose();

	origin.Zero();
	return true;
}

/*
===============================================================================

	idGuidedProjectile

===============================================================================
*/

CLASS_DECLARATION( idProjectile, idGuidedProjectile )
END_CLASS

/*
================
idGuidedProjectile::idGuidedProjectile( void )
================
*/
idGuidedProjectile::idGuidedProjectile( void ) {
	guideType = GUIDE_NONE;
	turn_max.Init ( gameLocal.time, 0, 0.0f, 0.0f );
}

/*
=================
idGuidedProjectile::~idGuidedProjectile
=================
*/
idGuidedProjectile::~idGuidedProjectile() {
}

/*
================
idGuidedProjectile::Save
================
*/
void idGuidedProjectile::Save( idSaveGame *savefile ) const {
	savefile->WriteInt ( guideType );
	guideEnt.Save( savefile );
	savefile->WriteVec3 ( guideDir );
	savefile->WriteVec3 ( guidePos );
	savefile->WriteJoint ( guideJoint );
	savefile->WriteFloat( guideMinDist ); // cnicholson: Added unsaved var

	savefile->WriteInt ( driftTime );
	savefile->WriteInt ( driftRate );
	savefile->WriteFloat ( driftRange );
	savefile->WriteFloat ( driftRadius );
	savefile->WriteFloat ( driftDiversity ); // cnicholson: Added unsaved var
	savefile->WriteFloat ( driftAngle );
	savefile->WriteFloat ( driftAngleStep );
	savefile->WriteFloat ( driftProjectRange );

	savefile->WriteFloat( turn_max.GetStartTime() );
	savefile->WriteFloat( turn_max.GetDuration() );
	savefile->WriteFloat( turn_max.GetStartValue() );
	savefile->WriteFloat( turn_max.GetEndValue() );

	savefile->WriteInt ( launchTime );
	savefile->WriteInt ( guideDelay );
	savefile->WriteInt ( driftDelay );
}

/*
================
idGuidedProjectile::Restore
================
*/
void idGuidedProjectile::Restore( idRestoreGame *savefile ) {
	float set;
	savefile->ReadInt ( guideType );
	guideEnt.Restore( savefile );
	savefile->ReadVec3 ( guideDir );
	savefile->ReadVec3 ( guidePos );
	savefile->ReadJoint ( guideJoint );
	savefile->ReadFloat( guideMinDist ); // cnicholson: Added unrestored var
	
	savefile->ReadInt ( driftTime );
	savefile->ReadInt ( driftRate );
	savefile->ReadFloat ( driftRange );
	savefile->ReadFloat ( driftRadius );
	savefile->ReadFloat ( driftDiversity ); // cnicholson: Added unrestored var
	savefile->ReadFloat ( driftAngle );
	savefile->ReadFloat ( driftAngleStep );
	savefile->ReadFloat ( driftProjectRange );
	
	savefile->ReadFloat( set );
	turn_max.SetStartTime( set );
	savefile->ReadFloat( set );
	turn_max.SetDuration( set );
	savefile->ReadFloat( set );
	turn_max.SetStartValue( set );
	savefile->ReadFloat( set );
	turn_max.SetEndValue( set );

	savefile->ReadInt ( launchTime );
	savefile->ReadInt ( guideDelay );
	savefile->ReadInt ( driftDelay );
}

/*
================
idGuidedProjectile::GetGuideDir
================
*/
bool idGuidedProjectile::GetGuideDir ( idVec3 &outDir, float& outDist  ) {
	// Dont start guiding immeidately?
	if ( gameLocal.GetTime() - launchTime < guideDelay ) {
		return false;
	}
	
	switch ( guideType ) {
		case GUIDE_ENTITY: {
			if ( GuidedLauncherMP( *this ) ) {
				const idEntity *target = guideEnt.GetEntity( );
				const bool		player = target && target->IsType( idPlayer::Type );
				// rocketThink tests enemy->client. Academy's NPC and vehicle
				// records pass that test too, until death or actual cloak.
				const bool npc	 = target && jkx::RocketNPCJK3MP( *target );
				const bool alive = ( player || npc ) && target->health > 0;
				const bool cloaked =
					player ? static_cast<const idPlayer *>( target )->PowerUpActive( POWERUP_INVISIBILITY ) ||
								 ( target->IsType( jkxMultiplayerPlayer::Type ) &&
								   static_cast<const jkxMultiplayerPlayer *>( target )->Cloaked( ) )
						   : npc && target->spawnArgs.GetBool( "cloaked" );
				if ( jkx::LauncherLostTarget( jkx::GameVariant( GetGameTitle( ), true ), alive, cloaked, npc ) ) {
					CancelGuide( );
					if ( !gameLocal.isClient ) {
						CancelEvents( &EV_Fizzle );
						PostEventMS( &EV_Fizzle, jkx::launcherLifetimeMP );
					}
					return false;
				}
			}
			// If the guide entity is gone or dead then cancel the guide
			if ( !guideEnt.GetEntity ( ) || (guideEnt->fl.takedamage && guideEnt->health <= 0 ) ) {
				CancelGuide ( );
				return false;
			}
			// Use eye position for actors and center of bounds for everything else
			if ( guideJoint != INVALID_JOINT && guideEnt->GetAnimator() != NULL ) {
				idMat3 jointAxis;
				guideEnt->GetAnimator()->GetJointTransform( guideJoint, gameLocal.GetTime(), outDir, jointAxis );
				outDir = guideEnt->GetRenderEntity()->origin + (outDir*guideEnt->GetRenderEntity()->axis);
				if ( !guidePos.Compare( vec3_origin ) ) {
					jointAxis = jointAxis * guideEnt->GetRenderEntity()->axis;
					outDir += jointAxis[0]*guidePos[0];
					outDir += jointAxis[1]*guidePos[1];
					outDir += jointAxis[2]*guidePos[2];
				}
			} else {
				outDir = guideEnt->GetPhysics()->GetAbsBounds().GetCenter();
				if ( guideEnt->IsType( idActor::GetClassType() ) ) {
					outDir += static_cast<idActor *>(guideEnt.GetEntity())->GetEyePosition();
					outDir *= 0.5f;
				}
			}
			outDir -= physicsObj.GetOrigin();
			break;
		}

		case GUIDE_POS:
			outDir = guidePos - physicsObj.GetOrigin();
			break;
			
		case GUIDE_DIR:
			// Project our current position on to the desired direction
			outDir = guidePos + guideDir * ((physicsObj.GetOrigin() - guidePos) * guideDir);
			
			// Seek towards a point forward along our desired direction
			outDir = (outDir + guideDir * (guideMinDist * 1.10f)) - physicsObj.GetOrigin();
			break;
			
		default:
			return false;
	}

	// Add drifting
	if ( driftRate && gameLocal.GetTime() - launchTime > driftDelay ) {		
		idMat3 axis;
		
		outDist = outDir.NormalizeFast();
		axis    = outDir.ToMat3();			
			
		if ( gameLocal.time > driftTime ) {				
			driftRadius	= driftRange + gameLocal.random.RandomFloat ( ) * driftRange * driftDiversity;
			driftTime	= gameLocal.time + driftRate;
		} else {
			driftAngle += driftAngleStep * MS2SEC ( gameLocal.msec );
			driftAngle = idMath::AngleNormalize360 ( driftAngle );
		}

		float angle;
		angle = DEG2RAD ( driftAngle );
		outDir = physicsObj.GetOrigin ( ) + outDir * Min( outDist, driftProjectRange );
		outDir += axis[2] * (driftRadius * idMath::Sin ( angle ));
		outDir += axis[1] * (driftRadius * idMath::Cos ( angle ));

		outDir -= physicsObj.GetOrigin();
	}

	outDist = outDir.Normalize ( );
			
	return true;
}

/*
================
idGuidedProjectile::Think
================
*/
void idGuidedProjectile::Think( void ) {

	if ( state == LAUNCHED ) {
		idVec3	dir;
		idVec3	vel;
		float	angle;
		float	maxangle;
		idMat3	axis;
		float	dist;

		// crank up to normal speed ?
		if ( guideDelay && gameLocal.GetTime() - launchTime >= guideDelay ) {
			float newSpeed = spawnArgs.GetFloat( "speed" );
			float newSpeed2;
			if ( !spawnArgs.GetFloat ( "speed_end", "0", newSpeed2 ) ) {
				newSpeed2 = newSpeed;
			}
			float newSpeedDuration;
			newSpeedDuration = SEC2MS( spawnArgs.GetFloat ( "speed_duration", "0" ) );
			speed.Init ( gameLocal.time, newSpeedDuration, newSpeed, newSpeed2 );
			guideDelay = 0;
		}

		if ( !GetGuideDir( dir, dist ) ) {
			idProjectile::Think();
			return;
		}
						
		// Direction of travel
		vel = physicsObj.GetLinearVelocity();
		vel.Normalize();

		// Calculate the angle between the current projectile direction and where we want to go					
		angle = RAD2DEG( idMath::ACos( dir * vel ) );
								
		// Make sure the angle doesnt cross our max turn radius								
		maxangle = turn_max.GetCurrentValue( gameLocal.time );
		if ( angle < -maxangle ) {
			angle = -maxangle;
		} else if ( angle > maxangle ) {
			angle = maxangle;
		}

		// Debug information
		if ( g_debugWeapon.GetBool ( ) ) {
			gameRenderWorld->DebugArrow( colorCyan, physicsObj.GetOrigin(), physicsObj.GetOrigin() + vel * 50.0f, 10.0f );
			gameRenderWorld->DebugArrow( colorMagenta, physicsObj.GetOrigin(), physicsObj.GetOrigin() + dir * 50.0f, 10.0f );
		}
					
		// Calculate the new axis by rotating the current forward vector around the cross of the forward
		// vector and the direction vector.
		vel = vel * idRotation( vec3_origin, dir.Cross ( vel ), angle );
		physicsObj.SetLinearVelocity( vel * GetSpeed ( ) );

		// If within the minium distance to the target anything over a 45 degree change will cancel the guide
		if ( guideMinDist != 0.0f && dist < guideMinDist ) {
			// Stop guiding if we have passed our target
			vel = physicsObj.GetLinearVelocity ( );
			vel.Normalize( );		
			if ( vel * dir < 0.7f ) {
				guideType = GUIDE_NONE;
			}
		}
		
		idProjectile::Think();						
	} else { 
		idProjectile::Think();
	}
}

void idGuidedProjectile::ThinkMatchPaused( int deltaMsec ) {
	idProjectile::ThinkMatchPaused( deltaMsec );
	if ( deltaMsec <= 0 ) {
		return;
	}

	if ( state >= LAUNCHED ) {
		mpMatchShiftTimeOrigin( launchTime, deltaMsec );
	}
	mpMatchShiftOptionalDeadline( driftTime, deltaMsec );
	float startTime = turn_max.GetStartTime();
	mpMatchShiftTimeOrigin( startTime, deltaMsec );
	turn_max.SetStartTime( startTime );
}

/*
=================
idGuidedProjectile::Launch
=================
*/
void idGuidedProjectile::Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, const float timeSinceFire, float dmgPower ) {
	idProjectile::Launch( start, dir, pushVelocity, timeSinceFire, dmgPower );
	
	launchTime = gameLocal.GetTime();

	if ( owner.GetEntity() ) {
		if ( owner.GetEntity()->IsType( idAI::GetClassType() ) ) {
			GuideTo ( static_cast<idAI *>( owner.GetEntity() )->GetEnemy() );
		}
	}

	guideMinDist	= spawnArgs.GetFloat ( "min_dist", "128" );
	guideDelay		= SEC2MS(spawnArgs.GetFloat ( "delayGuide" ) + ( gameLocal.random.RandomFloat ( ) * spawnArgs.GetFloat ( "delayGuide_random")) );

	if ( guideDelay ) {
		float delaySpeed;
		if ( spawnArgs.GetFloat( "delaySpeed", "0", delaySpeed ) )	{
			float delaySpeed2;
			if ( !spawnArgs.GetFloat ( "delaySpeed_end", "0", delaySpeed2 ) ) {
				delaySpeed2 = delaySpeed;
			}
			float delaySpeedDuration;
			delaySpeedDuration = SEC2MS( spawnArgs.GetFloat ( "delaySpeed_duration", "0" ) );
			speed.Init( gameLocal.time, delaySpeedDuration, delaySpeed, delaySpeed2 );
			physicsObj.SetLinearVelocity( dir * speed.GetCurrentValue(gameLocal.time) + pushVelocity );
		}
	}

	driftTime		= 0;
	driftRate		= SEC2MS ( spawnArgs.GetFloat ( "driftRate", "0" ) );
	driftRange		= spawnArgs.GetFloat ( "driftRange" );
	driftDiversity	= spawnArgs.GetFloat ( "driftDiversity", ".5" );
	driftAngle		= gameLocal.random.RandomFloat ( ) * 360.0f;
	driftAngleStep	= spawnArgs.GetFloat ( "driftRotate" );
	driftAngleStep += gameLocal.random.CRandomFloat ( ) * (driftAngleStep * driftDiversity) * (gameLocal.random.RandomFloat()<0.5f?-1.0f:1.0f);
	driftDelay		= SEC2MS(spawnArgs.GetFloat ( "driftDelay" ));
	
	driftProjectRange = spawnArgs.GetFloat ( "driftProjectRange", "128" );

	// Turn rate can be ramped up over time
	turn_max.Init ( gameLocal.time, 
					SEC2MS(spawnArgs.GetFloat ( "turn_accel", "0" )), 
					0, 
					spawnArgs.GetFloat( "turn_max", "180" ) / ( float )gameLocal.GetMHz() );

 	UpdateVisuals();
}

/*
=================
idGuidedProjectile::Launch
=================
*/
void idGuidedProjectile::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( guideEnt.IsValid() ) {
		guideEnt->GuidedProjectileIncoming( NULL );
	}
	idProjectile::Killed( inflictor, attacker, damage, dir, location );
}

/*
===============================================================================

	rvDriftingProjectile

===============================================================================
*/

CLASS_DECLARATION( idProjectile, rvDriftingProjectile )
END_CLASS

/*
================
rvDriftingProjectile::rvDriftingProjectile( void )
================
*/
rvDriftingProjectile::rvDriftingProjectile( void ) {
}

/*
=================
rvDriftingProjectile::~rvDriftingProjectile
=================
*/
rvDriftingProjectile::~rvDriftingProjectile ( void ) {
}

/*
================
rvDriftingProjectile::Save
================
*/
void rvDriftingProjectile::Save( idSaveGame *savefile ) const {
	savefile->WriteVec3 ( startDir );
	savefile->WriteVec3 ( startOrigin );
	savefile->WriteMat3 ( startAxis );
	savefile->WriteFloat ( startSpeed );
	savefile->WriteFloat ( driftOffsetMax );
	savefile->WriteFloat ( driftSpeedMax );
	savefile->WriteFloat ( driftTime );

	savefile->WriteInterpolate( driftSpeed );
	for( int ix = 0; ix < 2; ++ix ) {
		savefile->WriteInterpolate( driftOffset[ix] );
	}
}

/*
================
rvDriftingProjectile::Restore
================
*/
void rvDriftingProjectile::Restore( idRestoreGame *savefile ) {
	savefile->ReadVec3 ( startDir );
	savefile->ReadVec3 ( startOrigin );
	savefile->ReadMat3 ( startAxis );
	savefile->ReadFloat ( startSpeed );
	savefile->ReadFloat ( driftOffsetMax );
	savefile->ReadFloat ( driftSpeedMax );
	savefile->ReadFloat ( driftTime );

	savefile->ReadInterpolate( driftSpeed );
	for( int ix = 0; ix < 2; ++ix ) {
		savefile->ReadInterpolate( driftOffset[ix] );
	}
}

/*
================
rvDriftingProjectile::Think
================
*/
void rvDriftingProjectile::Think( void ) {
	idVec3 diff;
	idVec3 origin;
	idVec3 oldOrigin;
	idVec3 dir;
	float  dist;
	
	oldOrigin = GetPhysics()->GetOrigin ( );
	
	diff   = oldOrigin - startOrigin;
	dist   = diff.Length ( );
	origin = startOrigin + startDir * dist;
	
	if ( driftSpeed.IsDone ( gameLocal.time ) ) {
		driftSpeed.Init ( gameLocal.time, driftTime / 4.0f, driftTime / 4.0f, driftTime + gameLocal.random.RandomFloat() * driftTime,
						  driftSpeed.GetCurrentValue ( gameLocal.time ),
						  gameLocal.random.RandomFloat() * driftSpeedMax * (driftSpeed.GetCurrentValue ( gameLocal.time )<0?1:-1) );
	}
	
	if ( driftOffset[0].IsDone ( gameLocal.time ) ) {
		driftOffset[0].Init ( gameLocal.time, driftTime / 4.0f, driftTime / 4.0f, driftTime + gameLocal.random.RandomFloat() * driftTime, 
						driftOffset[0].GetCurrentValue ( gameLocal.time ),
						gameLocal.random.RandomFloat() * driftOffsetMax * (driftOffset[0].GetCurrentValue ( gameLocal.time )<0?1:-1) );
	}

	if ( driftOffset[1].IsDone ( gameLocal.time ) ) {
		driftOffset[1].Init ( gameLocal.time, driftTime / 4.0f, driftTime / 4.0f, driftTime + gameLocal.random.RandomFloat()*driftTime, 
						driftOffset[1].GetCurrentValue ( gameLocal.time ),
						gameLocal.random.RandomFloat() * driftOffsetMax * (driftOffset[1].GetCurrentValue ( gameLocal.time )<0?1:-1) );
	}

	origin += startAxis[1] * driftOffset[0].GetCurrentValue ( gameLocal.time );
	origin += startAxis[2] * driftOffset[1].GetCurrentValue ( gameLocal.time );
	
	GetPhysics ( )->SetOrigin ( origin );
	GetPhysics ( )->SetLinearVelocity ( startDir * (startSpeed + driftSpeed.GetCurrentValue ( gameLocal.time )) );
	
	idProjectile::Think();

	// Now orient the projectile using the old origin
	dir = GetPhysics()->GetOrigin() - oldOrigin;
	dir.Normalize ( );	
	GetPhysics ( )->SetAxis ( dir.ToMat3 ( ) );
}

void rvDriftingProjectile::ThinkMatchPaused( int deltaMsec ) {
	idProjectile::ThinkMatchPaused( deltaMsec );
	if ( deltaMsec <= 0 ) {
		return;
	}

	for ( int index = 0; index < 2; ++index ) {
		float startTime = driftOffset[ index ].GetStartTime();
		mpMatchShiftTimeOrigin( startTime, deltaMsec );
		driftOffset[ index ].SetStartTime( startTime );
	}
	float startTime = driftSpeed.GetStartTime();
	mpMatchShiftTimeOrigin( startTime, deltaMsec );
	driftSpeed.SetStartTime( startTime );
}

/*
=================
rvDriftingProjectile::Launch
=================
*/
void rvDriftingProjectile::Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, const float timeSinceFire, float dmgPower) {
	startDir	= dir;	
	startOrigin = start;
	startAxis   = dir.ToMat3();

	driftOffsetMax	= spawnArgs.GetFloat ( "driftOffset", "50" );
	driftSpeedMax	= spawnArgs.GetFloat ( "driftSpeed", "50" );
	driftTime	= SEC2MS ( spawnArgs.GetFloat ( "driftTime", ".5" ) );

	idProjectile::Launch ( start, dir, pushVelocity, timeSinceFire, dmgPower );

	startSpeed = GetPhysics()->GetLinearVelocity().Length ( );
}

/*
=================
rvDriftingProjectile::Launch
=================
*/
void rvDriftingProjectile::UpdateVisualAngles ( void ) {
	rotation.Init( gameLocal.GetTime(), 0.0f, rotation.GetCurrentValue(gameLocal.GetTime()), GetPhysics()->GetAxis().ToQuat()  );
}

/*
===============================================================================

	rvSpawnerProjectile

===============================================================================
*/

CLASS_DECLARATION( idProjectile, rvSpawnerProjectile )
	EVENT( EV_PostSpawn,		rvSpawnerProjectile::Event_PostSpawn )
END_CLASS

/*
================
rvSpawnerProjectile::rvSpawnerProjectile( void )
================
*/
rvSpawnerProjectile::rvSpawnerProjectile( void ) {
	spawnState = STATE_NONE;
}

/*
=================
rvSpawnerProjectile::~rvSpawnerProjectile
=================
*/
rvSpawnerProjectile::~rvSpawnerProjectile ( void ) {
	if ( spawnState == STATE_ADDED && spawner ) {
		spawner->RemoveSpawnPoint ( this );
	}
}

/*
=================
rvSpawnerProjectile::SetSpawner
=================
*/
void rvSpawnerProjectile::Spawn ( void ) {
	if ( *spawnArgs.GetString ( "spawner" ) ) {
		PostEventMS ( &EV_PostSpawn, 0 );
	}
}

/*
=================
rvSpawnerProjectile::SetSpawner
=================
*/
void rvSpawnerProjectile::SetSpawner ( rvSpawner* _spawner ) {
	spawner = _spawner;
}

/*
=================
rvSpawnerProjectile::Think
=================
*/
void rvSpawnerProjectile::Think ( void ) {
	idProjectile::Think ( );
	
	if ( physicsObj.IsAtRest ( ) ) {
		if ( spawnState == STATE_NONE && spawner ) {
			spawner->AddSpawnPoint ( this );
			spawnState = STATE_ADDED;
		}
	}
}

/*
=================
rvSpawnerProjectile::Event_PostSpawn
=================
*/
void rvSpawnerProjectile::Event_PostSpawn ( void ) {
	const char* temp;
	temp = spawnArgs.GetString ( "spawner" );
	if ( temp && *temp ) {
		idEntity* ent;
		ent = gameLocal.FindEntity ( temp );
		if ( !ent ) {
			gameLocal.Warning ( "spawner entity ('%s') not found for rvSpawnerProjectile '%s'", temp, GetName ( ) ); 
		} else if ( !ent->IsType ( rvSpawner::GetClassType() ) )  {
			gameLocal.Warning ( "spawner entity ('%s') is not of type rvSpawner for rvSpawnerProjectile '%s'", temp, GetName ( ) ); 
		} else {
			SetSpawner ( static_cast<rvSpawner*>(ent) );
		}
	}
}


/*
===============================================================================

	rvMIRVProjectile

===============================================================================
*/
idEventDef		EV_LaunchWarheads( "launchWarheads" );

CLASS_DECLARATION( idProjectile, rvMIRVProjectile )
	EVENT( EV_LaunchWarheads,		rvMIRVProjectile::Event_LaunchWarheads )
END_CLASS

/*
================
rvMIRVProjectile::rvMIRVProjectile( void )
================
*/
rvMIRVProjectile::rvMIRVProjectile( void ) {

}

/*
=================
rvMIRVProjectile::~rvMIRVProjectile
=================
*/
rvMIRVProjectile::~rvMIRVProjectile ( void ) {
	
}

/*
================
void rvMIRVProjectile::Spawn( void ) 
================
*/
void rvMIRVProjectile::Spawn( void ) {
	
	float launchDelay = spawnArgs.GetFloat("warhead_fuse", "0");
	//post event for warhead launch
	PostEventSec( &EV_LaunchWarheads, launchDelay );
}

/*
================
void rvMIRVProjectile::Event_LaunchWarheads( void )
================
*/
void rvMIRVProjectile::Event_LaunchWarheads( void ) {

	const char* warhead;
	int count;
	
	warhead = spawnArgs.GetString("def_warhead","");
	count = spawnArgs.GetFloat("warhead_count","0");

	if( warhead && warhead[0] && count > 0 )	{
		
		//start launching!
		float angle = (360.0f / count);
		idMat3 normalMat = this->GetPhysics()->GetAxis( );
		idVec3 normal = normalMat[0];
		idVec3 axis = normalMat[1];

		float t;
		idMat3 axisMat;
		idProjectile * warheadEntity;
		
		//hey how 'bout that.
		normal.Normalize();

		for( t = 0; t< count; t++)	{
			
			//rotate axis around normal by angle degrees.
			axisMat = axis.ToMat3();
			axisMat.RotateArbitrary( normal, angle * t);
			idEntity *spawnedEnt = gameLocal.SpawnEntityDef( warhead );
			if ( !spawnedEnt ) {
				continue;
			}
			if ( !spawnedEnt->IsType( idProjectile::GetClassType() ) ) {
				gameLocal.Warning( "rvMIRVProjectile '%s': def_warhead '%s' is not a projectile", GetName(), warhead );
				spawnedEnt->PostEventMS( &EV_Remove, 0 );
				continue;
			}
			warheadEntity = static_cast<idProjectile*>( spawnedEnt );
			warheadEntity->Create( this->GetOwner(), this->GetPhysics()->GetOrigin(), axisMat[0], this );
			warheadEntity->Launch( this->GetPhysics()->GetOrigin(), axisMat[0], axisMat[0] );

		}
		//foom!
		gameLocal.PlayEffect( spawnArgs, "fx_impact", GetPhysics()->GetOrigin(), GetPhysics()->GetAxis() );
		PostEventSec( &EV_Explode, 0 );
	}



}
// RAVEN END

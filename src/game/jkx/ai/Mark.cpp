// Campaign AI_Mark1 and AI_Mark2 share weapon sockets, pursuit and
// component damage. The second model trades the rocket arm for a shield stance.
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "Mark.h"
#include "DroidDeath.h"
#include "Motor.inl"
#include "MarkPolicy.h"
#include "../OutcastRandom.h"
#include "../gamesys/Timer.h"
#include "../weapon/SaberBlade.h"

CLASS_DECLARATION( jkxNPC, jkxMark )
END_CLASS

CLASS_STATES_DECLARATION( jkxMark )
STATE( "State_Combat", jkxMark::State_Mark )
END_CLASS_STATES

bool jkxMark::Second( ) const {
	return !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark2" );
}

void jkxMark::Spawn( ) {
	if ( !Second( ) && !gameLocal.isMultiplayer ) {
		fl.noknockback = true;
		spawnArgs.SetBool( "sentry_shielded", true );
	}
}

bool jkxMark::Socket( const char *name, idVec3 &origin, idMat3 &axis ) {
	const jointHandle_t joint = animator.GetJointHandle( spawnArgs.GetString( va( "%s_joint", name ) ) );
	if ( joint == INVALID_JOINT || !GetJointWorldTransform( joint, gameLocal.time, origin, axis ) ) {
		return false;
	}
	origin += spawnArgs.GetVector( va( "%s_offset", name ) ) * axis;
	axis = spawnArgs.GetAngles( va( "%s_angles", name ) ).ToMat3( ) * axis;
	return true;
}

void jkxMark::ExplodePart( const char *surface, const char *socket ) {
	idVec3 point;
	idMat3 axis;
	if ( Socket( socket, point, axis ) ) {
		gameLocal.PlayEffect( spawnArgs, "fx_explode", point, axis );
		gameLocal.PlayEffect( spawnArgs, "fx_smoke", point, axis );
	}
	if ( surface ) {
		spawnArgs.SetBool( va( "lost_%s", surface ), true );
		HideSurface( spawnArgs.GetString( va( "mtr_%s", surface ), surface ) );
		UpdateVisuals( );
	}
}

bool jkxMark::Pose( const char *name, int channel ) {
	const int clip = animator.GetAnim( name );
	if ( !clip ) {
		return true;
	}
	if ( animator.CurrentAnim( channel )->AnimNum( ) != clip ) {
		animator.PlayAnim( channel, clip, gameLocal.time, 0 );
	}
	return animator.CurrentAnim( channel )->GetEndTime( ) <= gameLocal.time;
}

void jkxMark::HitPart( const char *surface, int damage ) {
	if ( !surface || !*surface || spawnArgs.GetBool( va( "lost_%s", surface ) ) ) {
		return;
	}
	const bool second = Second( );
	if ( !second && !idStr::Icmp( surface, "torso_front" ) ) {
		if ( !jk2::RandomInteger( gameLocal.random, 4 ) && damage > 5 ) {
			Pose( "BOTH_PAIN1", ANIMCHANNEL_ALL );
		}
		return;
	}
	const bool left	 = !second && !idStr::Icmp( surface, "l_arm" );
	const bool right = !second && !idStr::Icmp( surface, "r_arm" );
	if ( !left && !right ) {
		const char *prefix = second ? "torso_canister" : "torso_tube";
		const int	length = idStr::Length( prefix );
		if ( idStr::Icmpn( surface, prefix, length ) || surface[ length ] < '1' ||
			 surface[ length ] > ( second ? '3' : '6' ) || surface[ length + 1 ] ) {
			return;
		}
	}
	const idStr key	  = va( "markDamage_%s", surface );
	const int	total = spawnArgs.GetInt( key ) + damage;
	spawnArgs.SetInt( key, total );
	if ( !jkx::MarkPartDestroyed( second, total ) ) {
		return;
	}
	ExplodePart( surface, left ? "flash3" : right ? "flash4" : surface );
	if ( !second && !left && !right ) {
		Pose( "BOTH_PAIN1", ANIMCHANNEL_ALL );
	}
	// The first destroyed canister kills Mark II. Mark I can keep fighting
	// with either weapon until the second arm fails.
	if ( second || ( spawnArgs.GetBool( "lost_l_arm" ) && spawnArgs.GetBool( "lost_r_arm" ) ) ) {
		Damage( gameLocal.world, gameLocal.world, vec3_origin, second ? "damage_mark_canister" : "damage_mark_failure",
				health, INVALID_JOINT );
	}
}

bool jkxMark::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	const bool pain = jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	// A protection may absorb some of a failure hit. Do not count it as
	// another component strike, even when inside an active saber trace.
	if ( gameLocal.isMultiplayer || health <= 0 ||
		 ( painDamageName && ( !idStr::Icmp( painDamageName, "damage_mark_canister" ) ||
							   !idStr::Icmp( painDamageName, "damage_mark_failure" ) ) ) ) {
		return pain;
	}
	StartSound( "snd_pain", SND_CHANNEL_BODY, 0, false, NULL );
	if ( inflictor && inflictor->IsType( idProjectile::Type ) && dir.LengthSqr( ) > 0 && GetModelDefHandle( ) >= 0 ) {
		// The projectile hits the native hull first. Resolve the incoming
		// ray on the posed mesh before crediting damage to an individual pod.
		const idVec3 point = inflictor->GetPhysics( )->GetOrigin( );
		const idVec3 ray   = dir.ToNormal( ) * GetPhysics( )->GetBounds( ).Size( ).Length( );
		modelTrace_t hit;
		if ( gameRenderWorld->ModelTrace( hit, GetModelDefHandle( ), point - ray, point + ray, 0 ) ) {
			HitPart( hit.surfaceName, damage );
		}
	} else if ( SaberDamageRegion( ) == jkx::HL_ARM_LT || SaberDamageRegion( ) == jkx::HL_ARM_RT ) {
		HitPart( SaberDamageRegion( ) == jkx::HL_ARM_LT ? "l_arm" : "r_arm", damage );
	}
	return pain;
}

void jkxMark::Fire( bool rocket, bool dying ) {
	int bolt = rocket ? 5 : 1;
	if ( !rocket && !Second( ) && !dying ) {
		bolt = spawnArgs.GetInt( "markBarrel" ) % 4 + 1;
		spawnArgs.SetInt( "markBarrel", bolt );
	}
	idVec3 muzzle;
	idMat3 axis;
	if ( !Socket( va( "flash%d", bolt ), muzzle, axis ) ) {
		return;
	}
	idVec3 forward = axis[ 0 ];
	if ( !dying && enemy.ent ) {
		idEntity	*target = enemy.ent.GetEntity( );
		const idVec3 head	= target->IsType( idActor::Type ) ? jk2::ActorHeadSpot( *static_cast<idActor *>( target ) )
															  : target->GetPhysics( )->GetAbsBounds( ).GetCenter( );
		forward				= head - muzzle;
		if ( forward.Normalize( ) == 0 ) {
			return;
		}
	}
	if ( !rocket || dying ) {
		gameLocal.PlayEffect( spawnArgs, "fx_muzzle", muzzle, forward.ToMat3( ) );
	}
	StartSound( "snd_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
	idEntity *ent = gameLocal.SpawnEntityDef( rocket ? "mark_rocket_projectile" : "mark_blaster_projectile", NULL );
	if ( ent && ent->IsType( idProjectile::Type ) ) {
		idProjectile *shot = static_cast<idProjectile *>( ent );
		shot->SetInstance( GetInstance( ) );
		shot->Create( this, muzzle, forward );
		shot->Launch( muzzle, forward, vec3_origin );
	}
}

void jkxMark::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !aifl.dead || gameLocal.isMultiplayer || Second( ) ) {
		jkxNPC::Killed( inflictor, attacker, damage, dir, location );
		return;
	}
	// A second lethal hit on a Mark I wreck triggers DeathFX immediately.
	// It must not replay scoring, callbacks or the original inventory drop.
	if ( !IsHidden( ) && fl.takedamage ) {
		const idVec3 center = jkx::OutcastActorOrigin( *this ) + idVec3( 0, 0, jkx::HeavyDroidDeathOffset( ) );
		for ( int i = 0; i < 3; ++i ) {
			const idVec3 point = center - viewAxis[ 1 ] * jkx::MarkDeathRight( i );
			gameLocal.PlayEffect( spawnArgs, "fx_death", point, idVec3( 0, 0, 1 ).ToMat3( ) );
		}
		StartSound( "snd_explode", SND_CHANNEL_BODY, 0, false, NULL );
		fl.takedamage = false;
		GetPhysics( )->SetContents( 0 );
		Hide( );
		PostEventMS( &EV_Remove, 100 );
	}
}

void jkxMark::OnDeath( ) {
	jkxNPC::OnDeath( );
	spawnArgs.SetBool( "sentry_shielded", false );
	if ( Second( ) ) {
		const idVec3 point = jkx::OutcastActorOrigin( *this ) + idVec3( 0, 0, jkx::HeavyDroidDeathOffset( ) );
		gameLocal.PlayEffect( spawnArgs, "fx_death", point, idVec3( 0, 0, 1 ).ToMat3( ) );
		StartSound( "snd_explode", SND_CHANNEL_BODY, 0, false, NULL );
		return;
	}
	const idStr sound = spawnArgs.GetString( jk2::RandomInteger( gameLocal.random, 2 ) ? "snd_death2" : "snd_death1" );
	spawnArgs.Set( "snd_death", sound );
	spawnArgs.Set( "death_anim", jk2::RandomInteger( gameLocal.random, 10 ) >= 5 ? "BOTH_DEATH2" : "BOTH_DEATH1" );
}

void jkxMark::Dying( ) {
	const int now  = gameLocal.time;
	const int clip = spawnArgs.GetInt( "death_anim_index" );
	if ( !clip || IsInVehicle( ) || idThread::ActorRunning( gameLocal.GetSpawnId( this ) ) ||
		 animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ||
		 animator.CurrentAnim( ANIMCHANNEL_ALL )->GetEndTime( ) <= now || now < spawnArgs.GetInt( "markDeathThink" ) ) {
		return;
	}
	idEntityPtr<idEntity> key;
	if ( key.SetSpawnId( spawnArgs.GetInt( "corpseKeyItem" ) ) && key.GetEntity( ) &&
		 key->spawnArgs.GetInt( "corpse_key" ) == gameLocal.GetSpawnId( this ) && !key->IsHidden( ) ) {
		return;
	}
	spawnArgs.SetInt( "markDeathThink", now + 100 );
	if ( jkx::TimerDone( spawnArgs, "dyingExplosion", now ) ) {
		if ( !jk2::RandomInteger( gameLocal.random, 3 ) ) {
			const idStr flash = va( "flash%d", 8 + jk2::RandomInteger( gameLocal.random, 3 ) );
			ExplodePart( NULL, flash );
		} else {
			const idStr tube = va( "torso_tube%d", 1 + jk2::RandomInteger( gameLocal.random, 6 ) );
			ExplodePart( tube, tube );
		}
		spawnArgs.SetInt( "dyingExplosion", now + 300 + jk2::RandomInteger( gameLocal.random, 701 ) );
	}
	if ( !spawnArgs.GetBool( "lost_l_arm" ) && !jk2::RandomInteger( gameLocal.random, 5 ) ) {
		Fire( false, true );
	}
	if ( !spawnArgs.GetBool( "lost_r_arm" ) && !jk2::RandomInteger( gameLocal.random, 10 ) ) {
		Fire( true, true );
	}
}

void jkxMark::Think( ) {
	jkxNPC::Think( );
	if ( !gameLocal.isMultiplayer && Second( ) && spawnArgs.FindKey( "snd_motor" ) ) {
		jkx::UpdateMotorLoop(
			*this, jkx::MovingLoop( health > 0 && !IsHidden( ) && !IsFrozenSolid( ), move.fl.moving, false, false ) );
	}
	if ( !gameLocal.isMultiplayer && aifl.dead && !IsHidden( ) && !Second( ) ) {
		Dying( );
	}
}

bool jkxMark::CheckActions( ) {
	// State_Mark owns firing cadence. Scripted actions still use the NPC receiver.
	return ( aifl.scripted || spawnArgs.GetBool( "force_fire" ) ) && jkxNPC::CheckActions( );
}

void jkxMark::Hunt( ) {
	if ( move.moveCommand != MOVE_TO_ENEMY || !move.fl.moving ) {
		MoveToEnemy( );
	}
	TurnToward( enemy.ent->GetPhysics( )->GetOrigin( ) );
}

void jkxMark::AttackFirst( bool clear, int distance ) {
	if ( !clear ) {
		Hunt( );
		return;
	}
	const int now = gameLocal.time;
	if ( !jkx::TimerDone( spawnArgs, "attackDelay", now ) ) {
		if ( distance > 128 * 128 ) {
			Hunt( );
		}
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	if ( jkx::MarkRocket( spawnArgs.GetBool( "lost_l_arm" ), spawnArgs.GetBool( "lost_r_arm" ), distance ) ) {
		spawnArgs.SetInt( "attackDelay", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		Pose( "BOTH_ATTACK2", ANIMCHANNEL_TORSO );
		Fire( true, false );
		return;
	}
	const int burst = spawnArgs.GetInt( "markBurst" ) + 1;
	if ( jkx::MarkBurstPause( burst, 1 + jk2::RandomInteger( gameLocal.random, 5 ) ) ) {
		spawnArgs.SetInt( "markBurst", 0 );
		spawnArgs.SetInt( "attackDelay", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		return;
	}
	spawnArgs.SetInt( "markBurst", burst );
	if ( jkx::TimerStart( spawnArgs, "attackDelay2", now, 50 ) ) {
		Fire( false, false );
		Pose( "BOTH_ATTACK1", ANIMCHANNEL_ALL );
	}
}

void jkxMark::AttackSecond( bool clear, int distance ) {
	const int				now	   = gameLocal.time;
	const jkx::markStance_t stance = static_cast<jkx::markStance_t>( spawnArgs.GetInt( "markStance" ) );
	const jkx::markAction_t action =
		jkx::MarkAttack( stance, clear, distance, jkx::TimerDone( spawnArgs, "downTime", now ),
						 jkx::TimerDone( spawnArgs, "runTime", now ) );
	if ( action == jkx::markAction_t::HUNT ) {
		Hunt( );
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	switch ( action ) {
		case jkx::markAction_t::GET_UP:
			spawnArgs.SetInt( "markStance", static_cast<int>( jkx::markStance_t::RISING ) );
			Pose( "BOTH_RUN1STOP", ANIMCHANNEL_ALL );
			spawnArgs.SetInt( "runTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 5001 ) );
			break;
		case jkx::markAction_t::RISE:
			spawnArgs.SetBool( "sentry_shielded", false );
			if ( Pose( "BOTH_RUN1START", ANIMCHANNEL_ALL ) ) {
				spawnArgs.SetInt( "markStance", static_cast<int>( jkx::markStance_t::UP ) );
			}
			break;
		case jkx::markAction_t::LOWER:
			spawnArgs.SetInt( "markStance", static_cast<int>( jkx::markStance_t::DROPPING ) );
			break;
		case jkx::markAction_t::DROP:
			// Refresh on each dropping tick. The last roll delays standing
			// when the enemy keeps moving in and out of sight.
			spawnArgs.SetInt( "downTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 6001 ) );
			if ( Pose( "BOTH_RUN1STOP", ANIMCHANNEL_ALL ) ) {
				spawnArgs.SetBool( "sentry_shielded", true );
				spawnArgs.SetInt( "markStance", static_cast<int>( jkx::markStance_t::DOWN ) );
			}
			break;
		case jkx::markAction_t::FIRE:
			if ( jkx::TimerDone( spawnArgs, "attackDelay", now ) ) {
				const bool up = stance == jkx::markStance_t::UP;
				spawnArgs.SetInt( "attackDelay",
								  now + ( up ? 500 : 100 ) + jk2::RandomInteger( gameLocal.random, up ? 1501 : 401 ) );
				Fire( false, false );
			} else if ( stance == jkx::markStance_t::UP ) {
				Hunt( );
			}
			break;
		default:
			break;
	}
}

stateResult_t jkxMark::State_Mark( const stateParms_t &parms ) {
	if ( gameLocal.isMultiplayer || aifl.scripted || CinematicOwnsBehavior( ) || ForcedMarch( ) ) {
		return State_DefaultCombat( parms );
	}
	if ( !parms.stage ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		return SRESULT_STAGE( 1 );
	}
	if ( gameLocal.time < spawnArgs.GetInt( "markThink" ) || IsFrozenSolid( ) ) {
		return SRESULT_WAIT;
	}
	spawnArgs.SetInt( "markThink", gameLocal.time + 100 );
	if ( enemy.ent && enemy.ent->health <= 0 ) {
		ClearEnemy( );
	}
	if ( !enemy.ent ) {
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
			CheckForEnemy( true, false );
			if ( enemy.ent && !Second( ) ) {
				StartSound( "snd_wakeup", SND_CHANNEL_BODY, 0, false, NULL );
			} else if ( move.fl.moving ) {
				move.fl.idealRunning = false;
			}
		} else if ( !Second( ) ) {
			Pose( "BOTH_SLEEP1", ANIMCHANNEL_ALL );
		}
		return SRESULT_WAIT;
	}
	if ( !Second( ) ) {
		ReconsiderPlayerSP( );
		if ( !enemy.ent ) {
			return SRESULT_WAIT;
		}
	}
	idEntity	*target = enemy.ent.GetEntity( );
	const idVec3 goal	= target->GetPhysics( )->GetOrigin( );
	TurnToward( goal );
	const bool visible	= target->IsType( idActor::Type ) ? TargetVisibleSP( *static_cast<idActor *>( target ), false )
														  : enemy.fl.visible;
	const int  distance = static_cast<int>( GetPhysics( )->GetOrigin( ).Dist2XY( goal ) );
	if ( Second( ) ) {
		AttackSecond( visible && FacingIdeal( ), distance );
	} else {
		AttackFirst( visible && FacingIdeal( ), distance );
	}
	return SRESULT_WAIT;
}

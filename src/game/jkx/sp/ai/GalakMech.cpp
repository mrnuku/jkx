// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Projectile.h"
#include "../../gamesys/Timer.h"
#include "../../common/gamesys/WorldSound.h"
#include "../../weapon/WeaponSaber.h"
#include "../../weapon/WeaponFire.h"
#include "../../ai/Capture.h"
#include "CeilingTurret.h"
#include "GalakMech.h"
#include "GalakPolicy.h"
#include "../../ai/Suppression.h"
#include "../../ai/PortableSentry.h"
#include "../../ai/Stormtrooper.h"

CLASS_DECLARATION( jkxNPC, jkxGalakMech )
END_CLASS

CLASS_STATES_DECLARATION( jkxGalakMech )
STATE( "State_Combat", jkxGalakMech::State_Galak )
END_CLASS_STATES

// Outcast's playerState origin is 24 units above the bottom of the hull.
// Native actors stand at the foot of their hull.
static const idBounds shieldHull( idVec3( -60, -60, 0 ), idVec3( 60, 60, 104 ) );
static const idBounds exposedHull( idVec3( -20, -20, 0 ), idVec3( 20, 20, 88 ) );

#include "GalakBubble.inl"

bool jkxGalakMech::ShieldActive( ) const {
	return health > 0 && shield.armor > 0;
}

bool jkxGalakMech::PickupArmor( int quantity ) {
	if ( !shield.PickupArmor( spawnArgs.GetInt( "health" ), quantity ) ) {
		return false;
	}
	Surface( "torso_shield_off", true );
	return true;
}

void jkxGalakMech::Spawn( ) {
	if ( gameLocal.isMultiplayer ) {
		return;
	}
	const idDict *bindings = gameLocal.FindEntityDefDict( "galak_mech_bindings", false );
	if ( bindings ) {
		spawnArgs.SetDefaults( bindings );
	}
	Cockpit( cinematic );
	Surface( "torso_antenna_base_cap_off", false );
	Surface( "torso_shield_off", !cinematic );
	if ( !cinematic ) {
		fl.noknockback					  = true;
		static const char *const timers[] = { "attackDelay", "flee",	"smackTime",   "beamDelay",
											  "noLob",		 "noRapid", "talkDebounce" };
		for ( const char *name : timers ) {
			spawnArgs.SetInt( name, gameLocal.time );
		}
		shield.Raise( );
		spawnArgs.SetInt( "shieldRaised", gameLocal.time );
		ResizeHull( );
	}
}

void jkxGalakMech::ResizeHull( ) {
	idPhysics	*physics = GetPhysics( );
	idClipModel *clip	 = physics->GetClipModel( );
	clip->LoadModel( idTraceModel( ShieldActive( ) ? shieldHull : exposedHull ), NULL );
	physics->LinkClip( );
}

void jkxGalakMech::Think( ) {
	if ( !gameLocal.isMultiplayer && health > 0 && !cinematic &&
		 shield.NeedsClearance( gameLocal.time, generatorDamage ) ) {
		const idVec3 &origin = GetPhysics( )->GetOrigin( );
		trace_t		  trace;
		if ( !gameLocal.TraceBounds( this, trace, origin, origin, shieldHull, GetPhysics( )->GetClipMask( ), this ) ) {
			shield.Raise( );
			spawnArgs.SetInt( "shieldRaised", gameLocal.time );
			ResizeHull( );
			Surface( "torso_shield_off", true );
		}
	}
	jkxNPC::Think( );
	PresentShield( );
	if ( spawnArgs.GetInt( "galakBeam" ) && !gameLocal.isMultiplayer ) {
		if ( health <= 0 || IsHidden( ) || cinematic || aifl.scripted || !GetEnemy( ) || GetEnemy( )->health <= 0 ) {
			StopLaser( );
		} else {
			TrackLaser( false );
		}
	}
	if ( !gameLocal.isMultiplayer && aifl.dead && !IsHidden( ) && spawnArgs.FindKey( "galakDeath" ) ) {
		Dying( );
	}
}

void jkxGalakMech::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						   float damageScale, int location ) {
	if ( ShieldActive( ) &&
		 ( !idStr::Icmp( damageDefName, "damage_force_lightning" ) || !idStr::Icmp( damageDefName, "demp2_damage" ) ||
		   !idStr::Icmp( damageDefName, "demp2_pulse_damage" ) ) ) {
		shieldShell.Clear( );
		return;
	}
	const bool	  wasQuarter   = quarterDamage;
	const bool	  wasGenerator = generatorHit;
	const idDict *def		   = gameLocal.FindEntityDefDict( damageDefName, false );
	quarterDamage =
		idStr::Icmpn( damageDefName, "damage_saber_", 13 ) == 0 || ( def != NULL && def->GetFloat( "radius" ) > 0 );
	generatorHit = SaberDamageRegion( ) == jkx::HL_GENERIC1 ||
				   ( location != INVALID_JOINT && ( location == animator.GetJointHandle( "SG" ) ||
													location == animator.GetJointHandle( "SG_tag" ) ) );
	if ( !ShieldActive( ) && !generatorHit && inflictor && inflictor->IsType( idProjectile::Type ) &&
		 GetModelDefHandle( ) >= 0 && dir.LengthSqr( ) > 0 ) {
		// Native projectile collision occurs at the outer hull. Resolve
		// the antenna against the posed mesh, as for the Mark I tubes.
		const idVec3 point = inflictor->GetPhysics( )->GetOrigin( );
		const idVec3 ray   = dir.ToNormal( ) * exposedHull.Size( ).Length( );
		modelTrace_t hit;
		generatorHit = gameRenderWorld->ModelTrace( hit, GetModelDefHandle( ), point - ray, point + ray, 0 ) &&
					   hit.surfaceName &&
					   ( !idStr::Icmp( hit.surfaceName, "torso_antenna" ) ||
						 !idStr::Icmp( hit.surfaceName, "torso_antenna_base" ) );
	}
	const int before = shield.armor;
	jkxNPC::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	// Galak's shield debit lives in AdjustHealthByDamage, outside the
	// ordinary NPC armor pool. Its last absorbed hit still lights the suit.
	if ( shield.armor < before && def ) {
		spawnArgs.SetInt( "shieldRipple", gameLocal.time );
		ShieldHit( before - shield.armor, dir, location, inflictor, *def );
	}
	quarterDamage = wasQuarter;
	generatorHit  = wasGenerator;
}

void jkxGalakMech::AdjustHealthByDamage( int damage ) {
	if ( ShieldActive( ) ) {
		shield.SaberDamage( damage );
		if ( !ShieldActive( ) ) {
			ResizeHull( );
			Surface( "torso_shield_off", false );
		}
		return;
	}
	if ( quarterDamage ) {
		damage = shield.SaberDamage( damage );
	}
	if ( generatorHit && damage > 0 ) {
		generatorDamage += damage;
		if ( shield.BreakGenerator( generatorDamage ) && !spawnArgs.GetBool( "generatorBroken" ) ) {
			spawnArgs.SetBool( "generatorBroken", true );
			Explosion( "antenna_base", false );
			Surface( "torso_antenna", false );
			Surface( "torso_antenna_base_cap_off", true );
			const int end = Pose( "BOTH_ALERT1" );
			spawnArgs.SetInt( "attackDelay", end );
			spawnArgs.SetInt( "standTime", end );
			if ( move.moveCommand == MOVE_TO_ENEMY ) {
				StopMove( MOVE_STATUS_DONE );
			}
			PlayNumberedVoice( "snd_death", DecisionDelay( 1, 3 ), true );
		}
	}
	jkxNPC::AdjustHealthByDamage( damage );
}

void jkxGalakMech::Save( idSaveGame *out ) const {
	out->WriteInt( shield.armor );
	out->WriteInt( shield.rechargeCount );
	out->WriteInt( shield.rechargeTime );
	out->WriteInt( generatorDamage );
}

void jkxGalakMech::Restore( idRestoreGame *in ) {
	in->ReadInt( shield.armor );
	in->ReadInt( shield.rechargeCount );
	in->ReadInt( shield.rechargeTime );
	in->ReadInt( generatorDamage );
}

void jkxGalakMech::Surface( const char *name, bool show ) {
	const char *material = spawnArgs.GetString( va( "mtr_%s", name ) );
	if ( !*material ) {
		return;
	}
	if ( show ) {
		ShowSurface( material );
	} else {
		HideSurface( material );
	}
	UpdateVisuals( );
}

void jkxGalakMech::Cockpit( bool open ) {
	static const char *const parts[] = { "torso_galakface_off", "torso_galakhead_off", "torso_eyes_mouth_off",
										 "torso_collar_off", "torso_galaktorso_off" };
	for ( const char *part : parts ) {
		Surface( part, open );
	}
}

void jkxGalakMech::Muzzle( const char *tag, idVec3 &point, idMat3 &axis ) {
	// cg_players selects the left hand for the beam and the lower
	// barrel for lobs. The converted attachment already points along -Y.
	if ( !jkx::MonsterJointJK3( *this, tag, point, axis ) ) {
		point = GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
		axis  = viewAxis;
	}
}

int jkxGalakMech::Pose( const char *name, bool torso ) {
	const int clip = animator.GetAnim( name );
	if ( !clip ) {
		return gameLocal.time;
	}
	const int channel = torso ? ANIMCHANNEL_TORSO : ANIMCHANNEL_ALL;
	animator.PlayAnim( channel, clip, gameLocal.time, 0 );
	const int until = animator.CurrentAnim( channel )->GetEndTime( );
	spawnArgs.SetInt( "galakPose", until );
	return until;
}

void jkxGalakMech::Explosion( const char *tag, bool smallBlast ) {
	idVec3 point;
	idMat3 axis;
	if ( jkx::MonsterJointJK3( *this, tag, point, axis ) ) {
		gameLocal.PlayEffect( spawnArgs, smallBlast ? "fx_small" : "fx_explode", point, axis );
	}
}

void jkxGalakMech::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	const bool first = !aifl.dead && !gameLocal.isMultiplayer;
	if ( first ) {
		// player_die selects the full-body fall before GM_Dying samples
		// its moving bolts. Let idAI::Killed own the held pose and voice.
		StopLaser( );
		spawnArgs.Set( "death_anim", "BOTH_DEATH1" );
	}
	jkxNPC::Killed( inflictor, attacker, damage, dir, location );
	if ( first ) {
		spawnArgs.SetInt( "galakDeath", gameLocal.time );
		Surface( "torso_shield_off", false );
	}
}

void jkxGalakMech::Dying( ) {
	const int now	= gameLocal.time;
	const int death = spawnArgs.GetInt( "galakDeath" );
	if ( !jk2::GalakCorpseDue( now, death, spawnArgs.GetInt( "galakCorpseThink" ) ) ) {
		return;
	}
	if ( jk2::GalakFinalExplosion( now, death ) ) {
		// The origin-only G_PlayEffect overload points up, regardless of facing.
		gameLocal.PlayEffect( spawnArgs, "fx_death", physicsObj.GetOrigin( ) + idVec3( 0, 0, 24 ),
							  idVec3( 0, 0, 1 ).ToMat3( ) );
		spawnArgs.Delete( "galakDeath" );
		fl.takedamage = false;
		PostEventMS( &EV_Remove, 100 );
		return;
	}
	spawnArgs.SetInt( "galakCorpseThink", now + 100 );
	spawnArgs.SetInt( "shockedUntil", now + 1000 );
	if ( !jkx::TimerDone( spawnArgs, "dyingExplosion", now ) ) {
		return;
	}
	const int roll = DecisionDelay( 1, 14 );
	if ( roll <= 2 ) {
		// In GM_Dying only the first loss of a hand emits a burst.
		// Subsequent rolls strip the arm one visible piece at a time.
		static const char *const right[] = { "r_hand", "r_arm_middle" };
		static const char *const left[]	 = { "l_hand", "l_arm_wrist", "l_arm_middle", "l_arm_augment" };
		const char				*key	 = roll == 1 ? "lostRight" : "lostLeft";
		const int				 lost	 = spawnArgs.GetInt( key );
		if ( !lost ) {
			Explosion( jk2::GalakBlastTag( roll ), roll == 1 );
		}
		if ( lost >= 0 && lost < ( roll == 1 ? 2 : 4 ) ) {
			Surface( roll == 1 ? right[ lost ] : left[ lost ], false );
			spawnArgs.SetInt( key, lost + 1 );
		}
	} else {
		Explosion( jk2::GalakBlastTag( roll ), roll >= 11 );
	}
	spawnArgs.SetInt( "dyingExplosion", now + DecisionDelay( 300, 1100 ) );
}

bool jkxGalakMech::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	const int now  = gameLocal.time;
	bool	  pain = false;
	if ( !spawnArgs.GetInt( "galakBeam" ) && now >= spawnArgs.GetInt( "galakPose" ) ) {
		const int count = spawnArgs.GetInt( "galakPain" );
		if ( count < 4 && health > 100 && !generatorHit ) {
			if ( now > spawnArgs.GetInt( "galakTalk" ) ) {
				PlayNumberedVoice( count == 3 ? "snd_detected" : "snd_pushed", count == 3 ? 1 : count + 1, true );
				spawnArgs.SetInt( "galakPain", count + 1 );
				spawnArgs.SetInt( "galakTalk", now + DecisionDelay( 5000, 7000 ) );
			}
		} else {
			pain = jkxNPC::Pain( inflictor, attacker, damage, dir, location );
		}
	} else if ( generatorHit ) {
		spawnArgs.SetInt( "shockedUntil", now + DecisionDelay( 500, 2500 ) );
	}
	// A reflected shot can make him abandon that barrel temporarily.
	if ( inflictor && inflictor->spawnArgs.GetInt( "lastEnemy" ) == gameLocal.GetSpawnId( this ) && painDamageName ) {
		const bool lob	 = !idStr::Icmpn( painDamageName, "repeater_alt_damage", 19 );
		const bool rapid = !idStr::Icmpn( painDamageName, "repeater_primary_damage", 23 );
		if ( ( lob || rapid ) && !DecisionDelay( 0, lob ? 2 : 5 ) ) {
			const bool change = jkx::TimerDone( spawnArgs, lob ? "noRapid" : "noLob", now );
			if ( change ) {
				SetAlternateFire( !lob );
			}
			spawnArgs.SetInt( lob ? "noLob" : "noRapid",
							  now + ( change ? DecisionDelay( 2000, 6000 ) : DecisionDelay( 1000, 2000 ) ) );
		}
	}
	return pain;
}

void jkxGalakMech::RecordOpponentDeath( idEntity *killer, idActor &victim ) {
	if ( gameLocal.isMultiplayer || !killer || !killer->IsType( Type ) || killer->health <= 0 ) {
		return;
	}
	jkxGalakMech &mech = *static_cast<jkxGalakMech *>( killer );
	mech.spawnArgs.SetInt( "gloatTime", gameLocal.time + DecisionDelay( 5000, 8000 ) );
	// NPC_BSGM_Attack plays the cockpit sequence only over the fallen player.
	if ( mech.GetEnemy( ) == &victim && victim.IsType( idPlayer::Type ) ) {
		mech.spawnArgs.SetInt( "galakVictim", gameLocal.GetSpawnId( &victim ) );
		mech.spawnArgs.SetInt( "galakGloat", 0 );
	}
}

void jkxGalakMech::Gloat( idActor &victim ) {
	const idVec3 feet = victim.GetPhysics( )->GetOrigin( );
	TurnToward( feet );
	const int phase = spawnArgs.GetInt( "galakGloat" );
	if ( !phase ) {
		if ( !jk2::GalakGloat( RangedChaseEnabled( ), ( feet - physicsObj.GetOrigin( ) ).ToVec2( ).LengthSqr( ),
							   gameLocal.time, spawnArgs.GetInt( "gloatTime" ) ) ) {
			if ( !move.fl.moving ) {
				MoveTo( feet, 64 );
			}
			return;
		}
		StopMove( MOVE_STATUS_DONE );
		StopLaser( );
		Cockpit( true );
	} else if ( gameLocal.time < spawnArgs.GetInt( "galakPose" ) || phase >= 5 ) {
		return;
	}
	// Raven adds 500 ms to each clip then advances at 500 remaining.
	static const char *const poses[] = { "BOTH_STAND2TO1", "BOTH_TRIUMPHANT1START", "BOTH_TRIUMPHANT1STARTGESTURE",
										 "BOTH_TRIUMPHANT1STOP", "BOTH_STAND1" };
	if ( phase == 1 ) {
		PlayNumberedVoice( "snd_victory", DecisionDelay( 1, 3 ), true );
	}
	Pose( poses[ phase ] );
	spawnArgs.SetInt( "galakGloat", phase + 1 );
}

// Client effects and sound emitters retain their native identifiers in SP
// saves. Keep the two links on the attack, separate from the mech's voice.
static rvClientEffect *GalakEffect( const idDict &args ) {
	rvClientEntityPtr<rvClientEntity> effect;
	if ( effect.SetSpawnId( args.GetInt( "galakFx" ) ) && effect.GetEntity( ) &&
		 effect->IsType( rvClientEffect::Type ) ) {
		return static_cast<rvClientEffect *>( effect.GetEntity( ) );
	}
	return NULL;
}

void jkxGalakMech::StopLaser( ) {
	if ( !spawnArgs.GetInt( "galakBeam" ) ) {
		return;
	}
	if ( rvClientEffect *effect = GalakEffect( spawnArgs ) ) {
		effect->Stop( true );
	}
	const int emitter = spawnArgs.GetInt( "galakCutSound", "-1" );
	if ( emitter > 0 ) {
		soundSystem->FreeSoundEmitter( SOUNDWORLD_GAME, emitter, true );
	}
	StopSound( SND_CHANNEL_WEAPON, false );
	spawnArgs.Delete( "galakCutSound" );
	spawnArgs.Delete( "galakSparkEnd" );
	spawnArgs.Delete( "galakFx" );
	spawnArgs.Delete( "galakBeam" );
}

void jkxGalakMech::TrackLaser( bool damageTick ) {
	idVec3 point;
	idMat3 axis;
	Muzzle( "flashc", point, axis );
	const bool		cutting = spawnArgs.GetInt( "galakBeam" ) == 2;
	trace_t			trace;
	jk2::galakCut_t cut = jk2::galakCut_t::EMBEDDED;
	idVec3			end = vec3_origin;
	if ( cutting && damageTick ) {
		const idBounds box( idVec3( -3, -3, -3 ), idVec3( 3, 3, 3 ) );
		// Native moving traces do not expose startsolid. Test the same box
		// at the bolt before sweeping it along the damaging part of the beam.
		const bool solid = gameLocal.TraceBounds( this, trace, point, point, box, MASK_SHOT_BOUNDINGBOX, this );
		if ( !solid ) {
			gameLocal.TraceBounds( this, trace, point, point + axis[ 0 ] * jk2::GalakBeamRange( true ), box,
								   MASK_SHOT_BOUNDINGBOX, this );
		}
		cut = jk2::GalakCut( solid, trace.fraction );
		end = solid ? point : trace.endpos;
		// NPC_BSGM_Attack has a second loop at the moving cut, in
		// addition to the one emitted by the mech itself.
		const int index = spawnArgs.GetInt( "galakCutSound", "-1" );
		if ( idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) ) {
			const soundShaderParms_t overrides = { };
			emitter->UpdateEmitter( end, 0, &overrides );
		}
	}
	if ( cutting && !damageTick ) {
		// Raven's relative line does a separate point trace every visual update.
		// The larger gameplay hull still controls damage and both cutting loops.
		trace_t visual;
		gameLocal.TracePoint( this, visual, point, point + axis[ 0 ] * jk2::GalakBeamRange( false ),
							  MASK_SHOT_BOUNDINGBOX, this );
		end = visual.endpos;
		if ( jk2::GalakSpark( cutting, damageTick, spawnArgs.GetInt( "galakSparkEnd" ) - gameLocal.time ) ) {
			// The effect chooses the shader independently for each line.
			const char *name = spawnArgs.GetString( "fx_spark" );
			if ( *name ) {
				const idMat3 normal =
					visual.fraction < 1 && visual.c.normal.LengthSqr( ) > 0 ? visual.c.normal.ToMat3( ) : mat3_identity;
				gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, name, false ), end, normal );
			}
		}
	}
	// Start each authored graph once. Track the animated hand every
	// frame without turning the combat decision clock into a damage rate.
	if ( !damageTick && !spawnArgs.FindKey( "galakFx" ) ) {
		rvClientEntityPtr<rvClientEffect> effect;
		effect = gameLocal.PlayEffect( spawnArgs, cutting ? "fx_beam" : "fx_warmup", point, axis, false, end );
		spawnArgs.SetInt( "galakFx", effect.GetSpawnId( ) );
	} else if ( !damageTick ) {
		rvClientEffect *effect = GalakEffect( spawnArgs );
		if ( !effect ) {
			return;
		}
		effect->SetOrigin( point );
		effect->SetAxis( axis );
		if ( cutting ) {
			effect->SetEndOrigin( end );
		}
	}
	if ( !cutting || !damageTick || cut == jk2::galakCut_t::EMBEDDED ) {
		return;
	}
	idEntity			*hit   = cut == jk2::galakCut_t::HIT ? gameLocal.GetTraceEntity( trace ) : NULL;
	const idSoundShader *sound = declManager->FindSound( spawnArgs.GetString( "snd_laserdamage" ), false );
	if ( hit && hit->fl.takedamage ) {
		jkx::SoundAtSpot( end, sound );
		hit->Damage( this, this, axis[ 0 ], "damage_galak_laser", 1, INVALID_JOINT );
	}
	if ( !DecisionDelay( 0, 5 ) ) {
		jkx::SoundAtSpot( end, sound );
	}
}

void jkxGalakMech::Laser( ) {
	const int now	= gameLocal.time;
	const int phase = spawnArgs.GetInt( "galakBeam" );
	if ( !phase ) {
		const int end = Pose( "TORSO_RAISEWEAP2", true );
		spawnArgs.SetInt( "beamDelay", end );
		spawnArgs.SetInt( "attackDelay", end + 3000 );
		spawnArgs.SetInt( "galakBeam", 1 );
		StartSound( "snd_lasercharge", SND_CHANNEL_WEAPON, 0, false, NULL );
	} else if ( phase == 1 ) {
		if ( jkx::TimerDone( spawnArgs, "beamDelay", now ) ) {
			StopLaser( );
			const int end = Pose( DecisionDelay( 0, 1 ) ? "BOTH_ATTACK2" : "BOTH_ATTACK7" );
			spawnArgs.SetInt( "attackDelay", end + DecisionDelay( 1000, 3000 ) );
			spawnArgs.SetInt( "galakBeam", 2 );
			spawnArgs.SetInt( "galakSparkEnd", now + spawnArgs.GetInt( "galakSparkLife" ) );
			StartSound( "snd_lasercutting", SND_CHANNEL_WEAPON, 0, false, NULL );
			const idSoundShader *sound = declManager->FindSound( spawnArgs.GetString( "snd_lasercutting" ), false );
			if ( sound ) {
				const int index = soundSystem->AllocSoundEmitter( SOUNDWORLD_GAME );
				if ( idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) ) {
					spawnArgs.SetInt( "galakCutSound", index );
					// The cover target starts at the muzzle. Its first move
					// to the trace endpoint belongs to the next attack tick.
					idVec3 point;
					idMat3 axis;
					Muzzle( "flashc", point, axis );
					const soundShaderParms_t overrides = { };
					emitter->UpdateEmitter( point, 0, &overrides );
					emitter->StartSound( sound, SND_CHANNEL_WEAPON );
				}
			}
		}
	} else if ( now >= spawnArgs.GetInt( "galakPose" ) ) {
		StopLaser( );
		spawnArgs.SetInt( "attackDelay", Pose( "TORSO_DROPWEAP2", true ) );
	} else {
		TrackLaser( true );
	}
}

void jkxGalakMech::Strike( idActor &target, int attack ) {
	idVec3 dir = target.GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
	dir.z += 30;
	dir.Normalize( );
	const bool shock  = attack == 6;
	const int  damage = ( g_skill.GetInteger( ) + 1 ) * DecisionDelay( 5, 10 );
	if ( !shock ) {
		StartSound( "snd_skewerhit", SND_CHANNEL_BODY, 0, false, NULL );
	}
	target.Damage( this, this, dir, shock ? "damage_galak_contact" : "damage_galak_smack", damage, INVALID_JOINT );
	if ( attack == 4 ) {
		dir.z = 1;
		dir.Normalize( );
	}
	target.GetPhysics( )->SetLinearVelocity( target.GetPhysics( )->GetLinearVelocity( ) +
											 dir * ( attack == 4 ? 50 : 100 ) );
	if ( shock ) {
		target.spawnArgs.SetInt( "shockedUntil", gameLocal.time + 1000 );
		return;
	}
	if ( target.health <= 0 ) {
		return;
	}
	// The mech chooses the fall explicitly, bypassing ordinary Force
	// knockdown strength and difficulty checks.
	const bool	crouched = jk2::CrouchPose( target.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
	const char *clip	 = attack == 5 ? "BOTH_KNOCKDOWN5" : crouched ? "BOTH_KNOCKDOWN4" : "BOTH_KNOCKDOWN1";
	const int	anim	 = target.GetAnimator( )->GetAnim( clip );
	if ( anim && target.IsType( idPlayer::Type ) ) {
		idPlayer &player = static_cast<idPlayer &>( target );
		if ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
			if ( !static_cast<jkxWeaponSaber *>( player.weapon )->PlayThrowReaction( clip ) ) {
				return;
			}
		} else if ( player.StartSaberAttackPose( anim, 0, true ) ) {
			player.spawnArgs.SetInt( "parryFallPose", anim );
		} else {
			return;
		}
		player.spawnArgs.SetInt( "staffFallPose", anim );
	} else if ( anim ) {
		target.GetAnimator( )->PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
	}
}

bool jkxGalakMech::Lob( const idVec3 &start, idEntity &target, idVec3 &velocity ) {
	idVec3 goal = target.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	for ( int i = 0; i < 3; ++i ) {
		goal[ i ] += gameLocal.random.CRandomFloat( ) * 5 +
					 gameLocal.random.CRandomFloat( ) * ( 6 - spawnArgs.GetInt( "currentAim" ) ) * 2;
	}
	const idBounds box( idVec3( -3, -3, -3 ), idVec3( 3, 3, 3 ) );
	idVec3		   direction = goal - start;
	const float	   distance	 = direction.Normalize( );
	velocity.Zero( );
	if ( distance <= 0 ) {
		return false;
	}
	// Raven WP_LobFire tests half-second chords. A walkable surface
	// within 64 units of the requested target is a successful landing.
	for ( int attempt = 0; attempt < 7; ++attempt ) {
		const float	 speed	  = jk2::GalakLobSpeed( attempt );
		const float	 travel	  = distance / speed;
		const idVec3 shot	  = direction * speed - physicsObj.GetGravity( ) * ( 0.5f * travel );
		idVec3		 previous = start;
		bool		 clear	  = true;
		for ( float elapsed = 0; elapsed < travel; ) {
			elapsed			   = Min( travel, elapsed + 0.5f );
			const idVec3 point = start + shot * elapsed + physicsObj.GetGravity( ) * ( 0.5f * elapsed * elapsed );
			trace_t		 path;
			if ( gameLocal.TraceBounds( this, path, previous, point, box, MASK_SHOT_BOUNDINGBOX, this ) ) {
				idEntity *hit = gameLocal.GetTraceEntity( path );
				clear = path.fraction > 0 &&
						( hit == &target || ( path.c.normal.z > 0.7f && ( path.endpos - goal ).LengthSqr( ) < 4096 ) );
				if ( hit && hit->fl.takedamage &&
					 ( !hit->IsType( idActor::Type ) || static_cast<idActor *>( hit )->team != team ) ) {
					velocity = shot;
				}
				break;
			}
			previous = point;
		}
		if ( clear ) {
			velocity = shot;
			return true;
		}
	}
	return false;
}

void jkxGalakMech::Fight( idEntity &target ) {
	const int	 now	  = gameLocal.time;
	const idVec3 origin	  = physicsObj.GetOrigin( );
	const idVec3 goal	  = target.GetPhysics( )->GetOrigin( );
	idVec3		 forward  = goal - origin;
	const float	 distance = forward.LengthSqr( );
	forward.Normalize( );
	const float facing = forward * viewAxis[ 0 ];
	idActor	   *actor  = target.IsType( idActor::Type ) ? static_cast<idActor *>( &target ) : NULL;
	const bool	sentry = target.IsType( jkxPortableSentry::Type );
	// Both fixed and portable guns carry WP_TURRET. Only PAS changes
	// repeater selection, but neither can trigger a laser sweep.
	const bool turret = sentry || target.IsType( jkxCeilingTurret::Type );
	const bool rapid  = jkx::TimerDone( spawnArgs, "noRapid", now );
	const bool lob	  = jkx::TimerDone( spawnArgs, "noLob", now );
	const bool ready  = jkx::TimerDone( spawnArgs, "attackDelay", now );
	const int  smack  = spawnArgs.GetInt( "galakSmack" );
	if ( smack && now < spawnArgs.GetInt( "galakPose" ) ) {
		if ( actor && jkx::TimerDone( spawnArgs, "smackTime", now ) && !spawnArgs.GetBool( "galakStruck" ) &&
			 jk2::GalakSmack( false, distance, facing ) ) {
			spawnArgs.SetBool( "galakStruck", true );
			Strike( *actor, smack );
		}
		return;
	}
	if ( smack ) {
		spawnArgs.Delete( "galakSmack" );
	}
	if ( spawnArgs.GetInt( "galakBeam" ) ) {
		Laser( );
		return;
	}
	if ( ready && actor && jk2::GalakSmack( ShieldActive( ), distance, facing ) &&
		 actor->GetAnimator( )->GetAnim( "BOTH_KNOCKDOWN1" ) ) {
		StopMove( MOVE_STATUS_DONE );
		const int attack = generatorDamage > 25 ? DecisionDelay( 4, 5 ) : 5;
		spawnArgs.SetInt( "galakSmack", attack );
		spawnArgs.SetBool( "galakStruck", false );
		spawnArgs.SetInt( "smackTime", now + 600 );
		const int end = Pose( attack == 4 ? "BOTH_ATTACK4" : "BOTH_ATTACK5" );
		spawnArgs.SetInt( "attackDelay", end + DecisionDelay( 1000, 3000 ) );
		return;
	}
	if ( ready && generatorDamage > 25 && facing > 0.3f &&
		 jk2::GalakLaser( generatorDamage, distance, facing, turret, !rapid && !lob,
						  DecisionDelay( 0, 10 * Max( 0, 2 - g_skill.GetInteger( ) ) ) ) ) {
		StopMove( MOVE_STATUS_DONE );
		Laser( );
		return;
	}
	const bool current	 = UsesAlternateFire( "repeater" );
	const bool alternate = jk2::GalakAlternate( current, distance, sentry, rapid, lob );
	if ( current != alternate ) {
		SetAlternateFire( alternate );
	}
	const bool visible = actor ? TargetVisibleSP( *actor, false ) : enemy.fl.visible;
	const bool pvs	   = visible || SharesPVS( target );
	const bool unsafe  = visible && alternate && distance < 256 * 256;
	idVec3	   muzzle;
	idMat3	   axis;
	Muzzle( alternate ? "flashb" : "flasha", muzzle, axis );
	const idVec3 spot	= actor ? actor->GetEyePosition( ) : target.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const bool	 armed	= !spawnArgs.GetBool( "weapon_none" );
	idVec3		 impact = vec3_origin;
	idEntity	*hit	= NULL;
	bool		 clear	= false;
	if ( pvs && !unsafe && armed ) {
		if ( actor ) {
			HasRifleShot( *actor, muzzle, &hit, &impact );
		} else {
			trace_t trace;
			gameLocal.TracePoint( this, trace, muzzle, spot, MASK_SHOT_BOUNDINGBOX, this );
			impact = trace.endpos;
			hit	   = trace.fraction < 1 ? gameLocal.GetTraceEntity( trace ) : NULL;
		}
		clear =
			hit && ( hit == &target || hit->fl.takedamage ||
					 ( actor && hit->IsType( idActor::Type ) && static_cast<idActor *>( hit )->team == actor->team ) );
	}
	const bool ally =
		visible && !clear && hit && hit->IsType( idActor::Type ) && static_cast<idActor *>( hit )->team == team;
	if ( pvs ) {
		const int adjustment = jk2::GalakAimChange( visible, armed, unsafe, clear );
		if ( adjustment ) {
			jkx::AdjustAimSP( spawnArgs, adjustment );
		}
		spawnArgs.SetInt( "galakSeen", now );
		if ( visible && clear ) {
			spawnArgs.SetVector( "galakSpot", goal + idVec3( 0, 0, 24 ) );
		}
		const int count = spawnArgs.GetInt( "galakChase" );
		if ( !visible && count < 8 && jkx::TimerDone( spawnArgs, "talkDebounce", now ) && !DecisionDelay( 0, 10 ) ) {
			PlayNumberedVoice( count < 3 ? "snd_chase" : count < 6 ? "snd_cover" : "snd_escaping", count % 3 + 1 );
			spawnArgs.SetInt( "galakChase", count + 1 );
			spawnArgs.SetInt( "talkDebounce", now + DecisionDelay( 5000, 7000 ) );
		}
	}
	const bool pursuing	 = move.moveCommand == MOVE_TO_ENEMY;
	const bool standing	 = !jkx::TimerDone( spawnArgs, "standTime", now ) || IsHoldingPosition( );
	const bool otherGoal = move.fl.moving && !pursuing && move.goalEntity && move.goalEntity.GetEntity( ) != &target;
	const bool arrived	 = otherGoal && jk2::GalakReachedGoal( aifl.scripted,
															   physicsObj.GetAbsBounds( ).Expand( 16 ).ContainsPoint(
																   move.goalEntity->GetPhysics( )->GetOrigin( ) ),
															   visible, distance );
	if ( arrived ) {
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.SetInt( "attackDelay", now + DecisionDelay( 250, 500 ) );
	} else if ( !otherGoal && jk2::GalakAdvance( RangedChaseEnabled( ), standing, visible, clear, pursuing ) ) {
		if ( physicsObj.GetSlideMoveEntity( ) == &target || ( pursuing ? move.fl.blocked : !MoveToEnemy( ) ) ) {
			ReleaseCombatPoint( );
			StopMove( MOVE_STATUS_DONE );
		}
	} else if ( pursuing ) {
		StopMove( MOVE_STATUS_DONE );
	}
	const bool faceEnemy = pvs && ( visible || !clear ) && jkx::TimerDone( spawnArgs, "flee", now );
	if ( faceEnemy ) {
		TurnToward( goal );
	}
	if ( physicsObj.GetSlideMoveEntity( ) == &target ||
		 physicsObj.GetAbsBounds( )
			 .Expand( CM_CLIP_EPSILON )
			 .IntersectsBounds( target.GetPhysics( )->GetAbsBounds( ) ) ) {
		// NPC_BSGM_Default also flashes the mech on a contact discharge.
		if ( ShieldActive( ) && ( sentry || ( actor && ready ) ) ) {
			spawnArgs.SetInt( "shieldRipple", gameLocal.time );
			shieldShell.AddHitSP( *this, target.GetPhysics( )->GetAbsBounds( ).GetCenter( ), INVALID_JOINT );
		}
		if ( sentry ) {
			target.Damage( this, this, vec3_origin, "damage_galak_contact", 100, INVALID_JOINT );
		} else if ( actor && ShieldActive( ) && ready ) {
			const int end = Pose( "BOTH_ATTACK6" );
			spawnArgs.SetInt( "attackDelay", end );
			spawnArgs.SetInt( "standTime", end );
			Strike( *actor, 6 );
			return;
		}
	}
	// Each damage threshold unlocks only the next line. A single
	// heavy hit cannot skip directly to the last taunt.
	const int line = spawnArgs.GetInt( "galakAnger" );
	if ( actor && line >= 0 && line < 3 && actor->health > 0 && actor->GetPainDebounceTime( ) > now &&
		 actor->health < 100 - 25 * line && now >= spawnArgs.GetInt( "voice_next" ) ) {
		PlayNumberedVoice( "snd_anger", line ? line : 3 );
		spawnArgs.SetInt( "galakAnger", line + 1 );
		spawnArgs.SetInt( "voice_next", now + DecisionDelay( 2000, 4000 ) );
	}
	if ( arrived || ( !faceEnemy && move.fl.moving ) || !ready || spawnArgs.GetBool( "no_ranged_fire" ) ||
		 spawnArgs.GetBool( "force_fire" ) || EnemyInSaberDuel( ) || now < spawnArgs.GetInt( "weapon_next_repeater" ) ||
		 now < spawnArgs.GetInt( "shotTime" ) ) {
		return;
	}
	idVec3 aim = spot - muzzle;
	if ( !clear ) {
		const int seen = spawnArgs.GetInt( "galakSeen" );
		idVec3	  last;
		if ( unsafe || ally || !seen || now - seen >= 10000 || physicsObj.GetLinearVelocity( ).LengthSqr( ) ||
			 !spawnArgs.GetVector( "galakSpot", NULL, last ) || DecisionDelay( 0, 10 ) ) {
			return;
		}
		if ( impact == vec3_origin ) {
			trace_t trace;
			gameLocal.TracePoint( this, trace, GetEyePosition( ), GetEyePosition( ) + viewAxis[ 0 ] * 8192,
								  MASK_SHOT_BOUNDINGBOX, this );
			impact = trace.endpos;
		}
		if ( !jkx::SuppressiveFire( alternate, now - seen, ( impact - GetEyePosition( ) ).LengthSqr( ),
									( impact - last ).LengthSqr( ) ) ) {
			return;
		}
		aim = last - muzzle;
		TurnToward( last );
	}
	if ( alternate ) {
		idVec3	   velocity;
		const bool arc = Lob( muzzle, target, velocity );
		if ( velocity.LengthSqr( ) == 0 || ( !arc && visible && clear ) ) {
			if ( !visible || !clear || !rapid ) {
				return;
			}
			SetAlternateFire( false );
			spawnArgs.SetInt( "noLob", now + DecisionDelay( 500, 1000 ) );
			Muzzle( "flasha", muzzle, axis );
			aim = spot - muzzle;
		} else {
			aim = velocity;
		}
	}
	// Galak requests WeaponThink here rather than an SDK ranged action.
	if ( ProtectedOpponent( &target ) || spawnArgs.GetBool( "weapon_none" ) ) {
		return;
	}
	CheckAttackScript( );
	spawnArgs.SetVector( "galakAim", aim );
	Attack( "repeater", INVALID_JOINT, &target, vec3_origin );
	spawnArgs.Delete( "galakAim" );
}

bool jkxGalakMech::CheckActions( ) {
	return ( aifl.scripted || spawnArgs.GetBool( "force_fire" ) ) && jkxNPC::CheckActions( );
}

stateResult_t jkxGalakMech::State_Galak( const stateParms_t &parms ) {
	if ( gameLocal.isMultiplayer || cinematic || aifl.scripted || CinematicOwnsBehavior( ) || ForcedMarch( ) ) {
		return State_DefaultCombat( parms );
	}
	if ( !parms.stage ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		return SRESULT_STAGE( 1 );
	}
	if ( gameLocal.time < spawnArgs.GetInt( "galakThink" ) || IsFrozenSolid( ) ) {
		return SRESULT_WAIT;
	}
	spawnArgs.SetInt( "galakThink", gameLocal.time + 100 );
	if ( GetPainDebounceTime( ) > gameLocal.time ) {
		return SRESULT_WAIT;
	}
	if ( spawnArgs.FindKey( "galakVictim" ) ) {
		idEntityPtr<idActor> victim;
		if ( victim.SetSpawnId( spawnArgs.GetInt( "galakVictim" ) ) && victim.GetEntity( ) && victim->health <= 0 ) {
			Gloat( *victim.GetEntity( ) );
			return SRESULT_WAIT;
		}
		spawnArgs.Delete( "galakVictim" );
	}
	if ( !enemy.ent || enemy.ent->health <= 0 ) {
		if ( enemy.ent ) {
			ClearEnemy( );
		}
		StopLaser( );
		if ( !CheckPlayerTeamStealth( ) && move.fl.moving ) {
			move.fl.idealRunning = false;
		}
		return SRESULT_WAIT;
	}
	ReconsiderPlayerSP( );
	if ( GetEnemy( ) ) {
		Fight( *GetEnemy( ) );
	}
	return SRESULT_WAIT;
}

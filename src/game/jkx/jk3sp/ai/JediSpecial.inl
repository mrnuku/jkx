// Copyright (C) 2026 JKX
#include "../../combat/BoltRange.h"
#include "../../entity/Glass.h"
#include "../../entity/Maglock.h"
#include "../../sp/entity/BreakableBrush.h"
#include "../../sp/entity/BreakableModel.h"
#include "../../weapon/SpecialContact.h"
#include "../../weapon/ThermalShockwave.h"
#include "JediRecovery.h"
#include "Tavion.h"

// Raven attaches warmup, beam and sword arcs in weapon space. A missing
// socket must not put an effect at the actor's feet.
static void WeaponEffectJK3( idAnimatedEntity &model, const idDict &sockets, const char *tag, const idDict &effects,
							 const char *key ) {
	const char *name = effects.GetString( key );
	const char *bone = sockets.GetString( va( "%s_joint", tag ) );
	if ( !*name || !*bone ) {
		return;
	}
	const jointHandle_t joint  = model.GetAnimator( )->GetJointHandle( bone );
	const idDecl	   *effect = declManager->FindType( DECL_EFFECT, name, false );
	if ( joint != INVALID_JOINT && effect ) {
		const idVec3 local = sockets.GetVector( va( "%s_origin", tag ) );
		const idMat3 axis  = sockets.GetMatrix( va( "%s_axis", tag ) );
		model.PlayEffect( effect, joint, local, axis, false );
	}
}

static void ScepterFlashJK3( idAnimatedEntity *staff, const idDict *effects, const char *key ) {
	const idDict *profile = staff ? jkx::SaberHiltDefinition( *staff ) : NULL;
	if ( profile ) {
		WeaponEffectJK3( *staff, *profile, "flash", effects ? *effects : *profile, key );
	}
}

static void ScepterBeamJK3( idAnimatedEntity *staff, idDict &args ) {
	if ( jkx::BoltPulseJK3SP( args, "scepterBeamEnd", "scepterBeamNext", 50 ) ) {
		ScepterFlashJK3( staff, NULL, "fx_scepterBeam" );
	}
}

// Unlike weapon-space effects, NPC protection emits in world space at
// each sampled root. Previously emitted particles stay behind.
static void ShieldEffectJK3( jkxJedi &actor, const char *key ) {
	idVec3 origin;
	idMat3 axis;
	if ( !actor.IsHidden( ) && actor.spawnArgs.FindKey( key ) &&
		 actor.GetJointWorldTransform( static_cast<jointHandle_t>( 0 ), gameLocal.time, origin, axis ) ) {
		gameLocal.PlayEffect( actor.spawnArgs, key, origin, axis, false );
	}
}

static void SwordEffectsJK3( jkxJedi &actor, idAnimatedEntity *sword ) {
	idDict &args = actor.spawnArgs;
	if ( sword && !sword->IsHidden( ) && args.FindKey( "fx_sword" ) &&
		 jkx::EffectPulseJK3SP( gameLocal.time, 300, args.GetInt( "swordArcNext" ), 0 ).play ) {
		// NPC_spawn bolts the indefinite arc to *flash. The Sith sword
		// exports that legacy tag as blade1, distinct from *weapon.
		args.SetInt( "swordArcNext", gameLocal.time + 300 );
		const idDict *profile = jkx::SaberHiltDefinition( *sword );
		if ( profile && profile->GetBool( "blade1_legacyFlash" ) ) {
			WeaponEffectJK3( *sword, *profile, "blade1", args, "fx_sword" );
		}
	}
	if ( jkx::BoltPulseJK3SP( args, "swordRechargeEnd", "swordRechargeNext", 200 ) && sword && !sword->IsHidden( ) ) {
		WeaponEffectJK3( *sword, args, "sword_weapon", args, "fx_swordRecharge" );
	}
	if ( jkx::BoltPulseJK3SP( args, "swordShieldEnd", "swordShieldNext", 200 ) ) {
		ShieldEffectJK3( actor, "fx_swordInvincibility" );
	}
}

bool jkxJedi::RechargeSwordJK3( ) {
	const int charges = spawnArgs.GetInt( "swordCharges" );
	if ( !AcademyBehavior( ) || !spawnArgs.GetBool( "sithSword" ) || !hilt.GetEntity( ) || charges <= 0 ||
		 !jkx::TimerDone( spawnArgs, "rechargeDebounce", gameLocal.time ) ||
		 !idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_TAVION_SWORDPOWER" ) ||
		 !StartSpecialJK3( "BOTH_TAVION_SWORDPOWER", "duelist_recharge_loop", 0 ) ) {
		return false;
	}
	// The first successful recharge removes FL_UNDYING. The temporary
	// protection extends ten seconds beyond the animation, even if interrupted.
	spawnArgs.SetBool( "script_undying", false );
	spawnArgs.SetInt( "swordCharges", charges - 1 );
	jkx::SetForceInvincibleSP( spawnArgs, false, 0, phaseEnd + 10000 );
	spawnArgs.SetInt( "swordRechargeEnd", phaseEnd );
	spawnArgs.SetInt( "swordShieldEnd", phaseEnd + 10000 );
	SwordEffectsJK3( *this, hilt.GetEntity( ) );
	spawnArgs.SetInt( "rechargeDebounce", phaseEnd + 20000 + JediRandomInt( 10001 ) );
	return true;
}

// Raven Academy AI_Jedi.cpp. Native actor animation owns the length of each phase.
bool jkxJedi::StartSpecialJK3( const char *clip, const char *sound, int extra ) {
	if ( !StartPhase( RECOVER, clip, false, false ) ) {
		return false;
	}
	StopMove( MOVE_STATUS_DONE );
	physicsObj.SetLinearVelocity( vec3_zero );
	spawnArgs.Set( "jediSpecial", clip );
	spawnArgs.SetInt( "jediSpecialEnd", phaseEnd + extra );
	nextAttack = phaseEnd + extra;
	if ( idStr::Icmp( clip, "BOTH_KYLE_MISS" ) ) {
		SetPainDebounceTime( nextAttack );
	}
	if ( !idStr::Icmp( clip, "BOTH_SCEPTER_START" ) ) {
		ScepterFlashJK3( OffhandHilt( ), &spawnArgs, "fx_beamWarmup" );
	} else if ( !idStr::Icmp( clip, "BOTH_TAVION_SCEPTERGROUND" ) ) {
		ScepterFlashJK3( OffhandHilt( ), &spawnArgs, "fx_slamWarmup" );
	} else if ( !idStr::Icmp( clip, "BOTH_SCEPTER_HOLD" ) ) {
		spawnArgs.SetInt( "scepterBeamEnd", gameLocal.time + 10000 );
		spawnArgs.Delete( "scepterBeamNext" );
		ScepterBeamJK3( OffhandHilt( ), spawnArgs );
	}
	if ( sound ) {
		StartSoundShader( declManager->FindSound( sound ), SND_CHANNEL_ITEM, 0, false, NULL );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_SPECIAL t=%d actor=%s clip=%s end=%d\n", gameLocal.time, GetName( ), clip, nextAttack );
	}
	return true;
}

void jkxJedi::EndSpecialJK3( ) {
	if ( !spawnArgs.FindKey( "jediSpecial" ) ) {
		return;
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "jediSpecial" ), "BOTH_SCEPTER_HOLD" ) ) {
		jkx::StopBoltLoopJK3SP( spawnArgs, "scepterBeamEnd", "scepterBeamNext" );
	}
	StopSound( SND_CHANNEL_ITEM, false );
	if ( spawnArgs.FindKey( "grabTarget" ) ) {
		spawnArgs.Delete( "grabTarget" );
		if ( health > 0 ) {
			spawnArgs.SetBool( "saber_active", true );
		}
	}
	spawnArgs.Delete( "jediSpecial" );
	spawnArgs.Delete( "jediSpecialEnd" );
	spawnArgs.Delete( "scepterSlamDone" );
}

static bool KyleCanDoGrab( jkxJedi &self, idEntity &enemy, float handDistance, bool inPain = false ) {
	if ( !enemy.IsType( idActor::Type ) ) {
		return false;
	}
	const idVec3 delta = jkx::OutcastActorOrigin( static_cast<idActor &>( enemy ) ) - jkx::OutcastActorOrigin( self );
	return jkx::ForceClass( self, "kyle" ) && ( self.spawnArgs.GetInt( "spawnflags" ) & 1 ) &&
		   jkx::TimerDone( self.spawnArgs, "grabEnemyDebounce", gameLocal.time ) && enemy.health > 0 &&
		   self.GetPhysics( )->HasGroundContacts( ) && enemy.GetPhysics( )->HasGroundContacts( ) &&
		   !jkxSaberMoveController::IsPaired( &enemy ) &&
		   !jk2::InKnockdown( *enemy.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) &&
		   jkx::KyleGrabRange( delta.LengthSqr( ), delta.z, handDistance, inPain );
}

bool jkxJedi::TrySpecialJK3( idEntity &opponent ) {
	if ( aifl.scripted || cinematic || saberMoves.Committed( ) || CombatPhase( ) != READY || SaberInFlight( ) ||
		 !GetPhysics( )->HasGroundContacts( ) ) {
		return false;
	}
	const int reach = static_cast<int>( EnemyDistance( opponent ) );
	if ( reach <= 50 && ( reach <= -16 || reach > 0 || spawnArgs.GetInt( "aggression" ) < 4 ) &&
		 nextAttack <= gameLocal.time + 200 && KyleCanDoGrab( *this, opponent, 0 ) && !JediRandomInt( 31 ) &&
		 StartSpecialJK3( "BOTH_KYLE_GRAB", NULL, 200 ) ) {
		spawnArgs.SetInt( "grabTarget", gameLocal.GetSpawnId( &opponent ) );
		spawnArgs.SetBool( "saber_active", false );
		return true;
	}
	if ( spawnArgs.GetBool( "scepter" ) && OffhandHilt( ) ) {
		const bool slam = jkx::ScepterSlamJK3( reach, spawnArgs.GetInt( "aggression" ) );
		if ( slam && JediRandomInt( 21 ) == 0 ) {
			return StartSpecialJK3( "BOTH_TAVION_SCEPTERGROUND", "sound/jk3/weapons/scepter/slam_warmup.wav", 0 );
		}
	}
	return false;
}

void jkxJedi::ScepterDamageJK3( bool slam ) {
	idAnimatedEntity *staff = OffhandHilt( );
	if ( !staff ) {
		return;
	}
	const idDict *def = jkx::SaberHiltDefinition( *staff );
	if ( !def ) {
		return;
	}
	const jointHandle_t joint =
		staff->GetAnimator( )->GetJointHandle( def->GetString( slam ? "weapon_joint" : "flash_joint" ) );
	const jointHandle_t hand = staff->GetBindJoint( );
	idVec3				local;
	idMat3				localAxis;
	if ( hand == INVALID_JOINT || joint == INVALID_JOINT ||
		 !staff->GetAnimator( )->GetJointTransform( joint, gameLocal.time, local, localAxis ) ) {
		return;
	}
	local += def->GetVector( slam ? "weapon_origin" : "flash_origin" ) * localAxis;
	const idMat3 socket = def->GetMatrix( slam ? "weapon_axis" : "flash_axis" ) * localAxis;
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	// The prop itself is rigid. Sample its moving hand, as for the Tusken
	// staff, and stop at the first valid hit across all three beam poses.
	const int span = slam ? 0 : 25;
	for ( int sample = -span; sample <= span; sample += 25 ) {
		idVec3 origin;
		idMat3 axis;
		if ( !GetJointWorldTransform( hand, gameLocal.time + sample, origin, axis ) ) {
			continue;
		}
		const idVec3 base	   = origin + local * axis;
		const idVec3 direction = -socket[ 0 ] * axis;
		const idVec3 end	   = slam ? base - idVec3( 0, 0, 128 ) : base + direction * 512.0f;
		trace_t		 trace;
		gameLocal.TracePoint( this, trace, base, end, MASK_SHOT_RENDERMODEL, this );
		// Even a rejected damage candidate gets a beam impact at each
		// sampled contact. The slam also fires at the end of a clear trace.
		if ( slam || trace.fraction < 1.0f ) {
			const char *key = slam ? "fx_scepterSlam" : "fx_scepterImpact";
			if ( spawnArgs.FindKey( key ) ) {
				const idVec3 normal = trace.fraction < 1.0f ? trace.c.normal : idVec3( 0, 0, 1 );
				gameLocal.PlayEffect( spawnArgs, key, trace.endpos, normal.ToMat3( ), false );
				if ( slam ) {
					const idStr profile = idStr( "ripple/" ) + spawnArgs.GetString( key );
					jkxThermalShockwave::Detonate( *this, trace.endpos, &normal, profile );
				}
			}
		}
		if ( slam ) {
			// The sound stage of scepter/slam.efx plays at the impact point.
			// Only the warmup cue is emitted by Tavion herself.
			ScepterSlamJK3( trace.endpos, skill );
			return;
		}
		idEntity *victim = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
		if ( !victim || !jkx::ScepterBeamHitJK3( victim->fl.takedamage,
												 victim->IsType( idActor::Type ) &&
													 jkx::ForceClass( *victim, spawnArgs.GetString( "npc_class" ) ),
												 victim == GetEnemy( ) ) ) {
			continue;
		}
		const int damage = jkx::ScepterBeamDamageJK3( skill, JediRandomInt( 11 ) );
		victim->Damage( this, this, vec3_zero, "damage_scepter_beam", damage, INVALID_JOINT );
		if ( victim->IsType( idActor::Type ) ) {
			const bool confuse = JediRandomInt( 3 ) == 0;
			const int  line	   = confuse ? 1 + JediRandomInt( 2 ) : 3;
			if ( gameLocal.time >= spawnArgs.GetInt( "voice_next" ) && !IsSpeaking( ) ) {
				PlayNumberedVoice( confuse ? "snd_confuse" : "snd_jdetected", line );
				spawnArgs.SetInt( "voice_next", gameLocal.time + 10000 );
			}
			idActor &actor = *static_cast<idActor *>( victim );
			jkx::ContactThrowSP( actor, direction, jk2::RandomFloat( gameLocal.random, 50.0f, 80.0f ) );
			if ( actor.health > 0 && !JediRandomInt( 3 ) ) {
				StaffKnockdown( actor, direction, false, 300.0f, this );
			}
		}
		break;
	}
	// A look-ahead sample must not leave the authoritative rig in the future.
	animator.CreateFrame( gameLocal.time, false );
}

void jkxJedi::ScepterSlamJK3( const idVec3 &impact, int skill ) {
	idEntity *targets[ 128 ];
	const int count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( impact ).Expand( 300.0f ), MASK_ALL, targets, 128 );
	for ( int i = 0; i < count; ++i ) {
		idEntity *victim = targets[ i ];
		if ( victim == this || victim->fl.noknockback ) {
			continue;
		}
		if ( !victim->IsType( idActor::Type ) ) {
			// Raven checks breakables in the entire search box, before
			// applying the spherical distance test to actors.
			if ( victim->fl.takedamage && jkx::BreakableAttacker( *victim, this ) &&
				 ( victim->IsType( jkxBreakableBrush::Type ) || victim->IsType( jkxBreakableModel::Type ) ||
				   victim->IsType( jkxGlass::Type ) || victim->IsType( jkxMaglock::Type ) ) ) {
				victim->Damage( this, this, vec3_zero, "damage_scepter_slam", 100, INVALID_JOINT );
			}
			continue;
		}
		idActor &actor = *static_cast<idActor *>( victim );
		if ( jkx::CapturedJK3( actor ) ) {
			continue;
		}
		idVec3		dir		 = jkx::OutcastActorOrigin( actor ) - impact;
		const float distance = dir.Normalize( );
		if ( distance > 300.0f ) {
			continue;
		}
		if ( distance < 150.0f ) {
			actor.Damage( this, this, vec3_zero, "damage_scepter_slam", 20 + JediRandomInt( 11 ), INVALID_JOINT );
		}
		if ( jkx::ForceClass( actor, "rancor" ) || jkx::ForceClass( actor, "atst" ) ) {
			continue;
		}
		dir.z += 0.1f;
		dir.Normalize( );
		jkx::ContactThrowSP( actor, dir, jkx::ScepterThrowJK3( distance, skill ) );
		if ( actor.health > 0 && jkx::ScepterKnockdownJK3( distance, actor.GetPhysics( )->HasGroundContacts( ) ) ) {
			StaffKnockdown( actor, vec3_zero, false, 500.0f, this );
		}
	}
}

bool jkxJedi::CultistDestroyer( ) const {
	return AcademyBehavior( ) && jkx::ForceClass( *this, "reborn" ) &&
		   jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_MELEE &&
		   !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "cultist_destroyer" );
}

void jkxJedi::DestroyerAttackJK3( idEntity &opponent ) {
	if ( jkx::DestroyerEnrageJK3( spawnArgs.GetBool( "destroyerEnraged" ),
								  spawnArgs.FindKey( "charmUntil" ) != NULL ) ) {
		spawnArgs.SetBool( "destroyerEnraged", true );
		spawnArgs.SetInt( "force_rage_until", 0x7fffffff );
		StartSoundShader( declManager->FindSound( "duelist_rage" ), SND_CHANNEL_POWERUP, SSF_LOOPING, false, NULL );
	}
	FaceDuelOpponent( opponent );
	// Jedi_Combat delays the pursuit as well as the final attack.
	const int delay = spawnArgs.GetInt( "allyJediDelay" );
	if ( gameLocal.time < delay ) {
		StopMove( MOVE_STATUS_DONE );
		return;
	}
	const float distance = EnemyDistance( opponent );
	if ( !jkx::DestroyerCommitJK3( distance, gameLocal.time, delay ) ) {
		MoveToEnemy( );
		return;
	}
	if ( StartSpecialJK3( "BOTH_FORCE_RAGE", NULL, 0 ) ) {
		fl.takedamage = false;
		SetPainDebounceTime( phaseEnd );
		spawnArgs.SetInt( "force_rage_until", 0x7fffffff );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_DESTROYER t=%d actor=%s commit distance=%.2f end=%d\n", gameLocal.time, GetName( ),
							  distance, phaseEnd );
		}
	}
}

void jkxJedi::DestroyerFinishJK3( ) {
	if ( spawnArgs.GetBool( "destroyerExploded" ) ) {
		return;
	}
	if ( GetEnemy( ) ) {
		FaceDuelOpponent( *GetEnemy( ) );
	}
	if ( gameLocal.time < spawnArgs.GetInt( "jediSpecialEnd" ) ) {
		return;
	}
	spawnArgs.SetBool( "destroyerExploded", true );
	StopSound( SND_CHANNEL_POWERUP, false );
	idEntityPtr<idEntity> opponent;
	opponent		 = GetEnemy( );
	const int before = opponent.GetEntity( ) ? opponent.GetEntity( )->health : 0;
	// WP_Explode uses currentOrigin, and Jedi_InSpecialMove switches
	// to TEAM_FREE so former allies can take the blast too.
	spawnArgs.Set( "npc_team", "free" );
	gameLocal.RadiusDamage( jkx::OutcastActorOrigin( *this ), this, this, this, this, "damage_cultist_destroyer" );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_DESTROYER t=%d actor=%s explode health=%d->%d\n", gameLocal.time, GetName( ), before,
						  opponent.GetEntity( ) ? opponent.GetEntity( )->health : 0 );
	}
	ActivateTargets( this );
	Hide( );
	PostEventMS( &EV_Remove, 50 );
}

bool jkxJedi::InSpecialMoveJK3( ) {
	if ( CultistDestroyer( ) && health > 0 ) {
		DestroyerFinishJK3( );
		return true;
	}
	const idStr clip	  = spawnArgs.GetString( "jediSpecial" );
	const int	deadline  = spawnArgs.GetInt( "jediSpecialEnd" );
	const int	remaining = deadline - gameLocal.time;
	const bool	sameClip  = !clip.Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
	if ( health <= 0 || CinematicOwnsBehavior( ) || cinematic || IsHidden( ) || !AcademyBehavior( ) ||
		 jkx::JediPoseReplacedJK3( sameClip, aifl.scripted, gameLocal.time, phaseEnd ) ) {
		// Release only clocks still belonging to this move. A new pain
		// reaction or a mission animation may already have taken over.
		if ( tactic == RECOVER && nextAttack == deadline && ( phaseEnd == deadline || phaseEnd + 200 == deadline ) ) {
			if ( GetPainDebounceTime( ) == deadline ) {
				SetPainDebounceTime( gameLocal.time );
			}
			nextAttack = gameLocal.time;
			phaseEnd   = gameLocal.time;
			tactic	   = READY;
		}
		EndSpecialJK3( );
		return false;
	}
	// The bolt follows the weapon independently of the slower trace and
	// damage decision. Never replay a hit when restarting its visual pulse.
	if ( clip == "BOTH_SCEPTER_HOLD" && remaining > 100 ) {
		ScepterBeamJK3( OffhandHilt( ), spawnArgs );
	}
	// This path returns before ThinkNPC advances the ordinary behavior
	// clock. A pose transition takes the whole decision, so a beam cannot
	// hit on the very tick which changed its warmup into a hold.
	const int previous = spawnArgs.GetInt( "nextDuelThink" );
	if ( !gameLocal.isNewFrame || gameLocal.time < previous ) {
		return true;
	}
	const int interval = BehaviorInterval( );
	const int decision = previous > 0 && gameLocal.time - previous < interval ? previous : gameLocal.time;
	spawnArgs.SetInt( "nextDuelThink", decision + interval );
	if ( clip == "BOTH_KYLE_GRAB" && remaining <= 200 ) {
		idEntity		   *enemy = GetEnemy( );
		idVec3				hand;
		const bool			caught =
			enemy && enemy->IsType( idActor::Type ) &&
			gameLocal.GetSpawnId( enemy ) == spawnArgs.GetInt( "grabTarget" ) && !SaberInFlight( ) &&
			jkx::GetBoltPosition( *this, "*r_hand", "rhand", hand ) &&
			KyleCanDoGrab( *this, *enemy,
						   ( hand - jkx::OutcastActorOrigin( *static_cast<idActor *>( enemy ) ) ).Length( ),
						   GetPainDebounceTime( ) > gameLocal.time );
		EndSpecialJK3( );
		if ( aifl.scripted ) {
			ScriptedStop( );
		}
		if ( caught && jkxSaberMoveController::BeginKyleGrab( *this, *static_cast<idActor *>( enemy ),
															  JediRandomInt( 2 ) != 0 ) ) {
			spawnArgs.SetInt( "grabEnemyDebounce", animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) + 4000 +
													   JediRandomInt( 16001 ) );
			return true;
		}
		return StartSpecialJK3( "BOTH_KYLE_MISS", NULL, 0 );
	}
	if ( GetEnemy( ) && clip.Find( "BOTH_SCEPTER_" ) == 0 ) {
		FaceDuelOpponent( *GetEnemy( ) );
	}
	if ( clip == "BOTH_TAVION_SCEPTERGROUND" && remaining <= 1200 && !spawnArgs.GetBool( "scepterSlamDone" ) ) {
		spawnArgs.SetBool( "scepterSlamDone", true );
		ScepterDamageJK3( true );
	}
	if ( remaining <= 100 && ( clip == "BOTH_SCEPTER_START" || clip == "BOTH_SCEPTER_HOLD" ) ) {
		EndSpecialJK3( );
		if ( aifl.scripted ) {
			ScriptedStop( );
		}
		return clip == "BOTH_SCEPTER_START" ? StartSpecialJK3( "BOTH_SCEPTER_HOLD", "duelist_beam_loop", 200 )
											: StartSpecialJK3( "BOTH_SCEPTER_STOP", NULL, 0 );
	}
	if ( remaining <= 0 ) {
		EndSpecialJK3( );
		return false;
	}
	if ( clip == "BOTH_TAVION_SWORDPOWER" ) {
		health = jkx::SwordRechargeHealthJK3( health, spawnArgs.GetInt( "max_health", "100" ), JediRandomInt( 2 ) );
	} else if ( clip == "BOTH_SCEPTER_HOLD" ) {
		ScepterDamageJK3( false );
	}
	return true;
}

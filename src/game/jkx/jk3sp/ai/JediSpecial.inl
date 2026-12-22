#include "../../combat/BoltRange.h"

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
		   self.spawnArgs.GetInt( "grabEnemyDebounce" ) <= gameLocal.time && enemy.health > 0 &&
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
	const float reach = EnemyDistance( opponent );
	if ( reach <= 50 && ( reach <= -16 || reach > 0 || spawnArgs.GetInt( "aggression" ) < 4 ) &&
		 nextAttack <= gameLocal.time + 200 && KyleCanDoGrab( *this, opponent, 0 ) && !JediRandomInt( 31 ) &&
		 StartSpecialJK3( "BOTH_KYLE_GRAB", NULL, 200 ) ) {
		spawnArgs.SetInt( "grabTarget", gameLocal.GetSpawnId( &opponent ) );
		spawnArgs.SetBool( "saber_active", false );
		return true;
	}
	if ( spawnArgs.GetBool( "scepter" ) && OffhandHilt( ) ) {
		const bool slam = reach <= -16 || ( reach <= 0 && spawnArgs.GetInt( "aggression" ) < 4 );
		if ( ( slam || ( reach > 50 && reach <= 256 ) ) && JediRandomInt( 21 ) == 0 ) {
			return slam ? StartSpecialJK3( "BOTH_TAVION_SCEPTERGROUND", "sound/jk3/duelist_slam_warmup.wav", 0 )
						: StartSpecialJK3( "BOTH_SCEPTER_START", "sound/jk3/duelist_beam.wav", 200 );
		}
	}
	const int charges = spawnArgs.GetInt( "swordCharges" );
	if ( charges > 0 && hilt.GetEntity( ) && reach > 256 && gameLocal.time >= spawnArgs.GetInt( "rechargeDebounce" ) &&
		 spawnArgs.GetInt( "aggression" ) < JediRandomInt( 21 ) && health < spawnArgs.GetInt( "max_health" ) * 0.75f &&
		 !JediRandomInt( 3 ) &&
		 ( !opponent.IsType( idPlayer::Type ) ||
		   !JediRandomInt( 4 - idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) ) ) &&
		 StartSpecialJK3( "BOTH_TAVION_SWORDPOWER", "sound/jk3/duelist_recharge.wav", 0 ) ) {
		spawnArgs.SetInt( "swordCharges", charges - 1 );
		spawnArgs.SetInt( "swordInvincibleUntil", phaseEnd + 10000 );
		spawnArgs.SetInt( "rechargeDebounce", phaseEnd + 20000 + JediRandomInt( 10001 ) );
		return true;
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
	idVec3 base;
	idMat3 axis;
	if ( joint == INVALID_JOINT || !staff->GetJointWorldTransform( joint, gameLocal.time, base, axis ) ) {
		return;
	}
	base += def->GetVector( slam ? "weapon_origin" : "flash_origin" ) * axis;
	const idMat3 socket = def->GetMatrix( slam ? "weapon_axis" : "flash_axis" ) * axis;
	const idVec3 end	= slam ? base - idVec3( 0, 0, 128 ) : base - socket[ 0 ] * 512.0f;
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, base, end, MASK_SHOT_RENDERMODEL, this );
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( !slam ) {
		if ( trace.fraction >= 1.0f ) {
			return;
		}
		idEntity *victim = gameLocal.entities[ trace.c.entityNum ];
		if ( !victim || !victim->fl.takedamage ||
			 ( victim != GetEnemy( ) && victim->IsType( idActor::Type ) &&
			   jkx::ForceClass( *victim, spawnArgs.GetString( "npc_class" ) ) ) ) {
			return;
		}
		const int damage = ( 10 + JediRandomInt( 11 ) ) * ( skill + 1 );
		victim->Damage( this, this, -socket[ 0 ], "academy_melee_damage", damage, INVALID_JOINT );
		if ( victim->IsType( idActor::Type ) && victim->health > 0 ) {
			victim->GetPhysics( )->SetLinearVelocity( -socket[ 0 ] *
													  ( 50.0f + gameLocal.random.RandomFloat( ) * 30.0f ) );
			if ( !JediRandomInt( 3 ) ) {
				StaffKnockdown( *static_cast<idActor *>( victim ), -socket[ 0 ], false, 300.0f, this );
			}
		}
		return;
	}
	StartSoundShader( declManager->FindSound( "sound/jk3/duelist_slam.wav" ), SND_CHANNEL_ITEM, 0, false, NULL );
	idEntity *targets[ 128 ];
	const int count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( trace.endpos ).Expand( 300.0f ), MASK_ALL, targets, 128 );
	for ( int i = 0; i < count; ++i ) {
		idEntity *victim = targets[ i ];
		if ( victim == this || !victim->IsType( idActor::Type ) || victim->health <= 0 || !victim->fl.takedamage ) {
			continue;
		}
		idVec3		dir		 = victim->GetPhysics( )->GetOrigin( ) - trace.endpos;
		const float distance = dir.Normalize( );
		if ( distance > 300 ) {
			continue;
		}
		if ( distance < 150 ) {
			victim->Damage( this, this, dir, "academy_melee_damage", 20 + JediRandomInt( 11 ), INVALID_JOINT );
		}
		dir.z += 0.1f;
		dir.Normalize( );
		const float strength =
			skill > 1 ? Min( 150.0f, 10.0f + ( 300 - distance ) / 2 ) : Min( 85.0f, 10.0f + ( 300 - distance ) / 4 );
		const bool knock = distance < 150 || victim->GetPhysics( )->HasGroundContacts( );
		victim->GetPhysics( )->SetLinearVelocity( dir * strength );
		if ( knock && victim->health > 0 ) {
			StaffKnockdown( *static_cast<idActor *>( victim ), dir, false, 300.0f, this );
		}
	}
}

bool jkxJedi::CultistDestroyer( ) const {
	return AcademyBehavior( ) && jkx::ForceClass( *this, "reborn" ) &&
		   !idStr::Icmp( spawnArgs.GetString( "npc_weapon" ), "wp_melee" ) &&
		   !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "cultist_destroyer" );
}

void jkxJedi::DestroyerAttackJK3( idEntity &opponent ) {
	if ( !spawnArgs.GetBool( "destroyerEnraged" ) ) {
		spawnArgs.SetBool( "destroyerEnraged", true );
		spawnArgs.SetInt( "force_rage_until", 0x7fffffff );
		StartSoundShader( declManager->FindSound( "duelist_rage" ), SND_CHANNEL_POWERUP, SSF_LOOPING, false, NULL );
	}
	FaceDuelOpponent( opponent );
	const float distance = EnemyDistance( opponent );
	if ( !jkx::DestroyerCommitJK3( distance, gameLocal.time, spawnArgs.GetInt( "allyJediDelay" ) ) ) {
		MoveToEnemy( );
		return;
	}
	if ( StartSpecialJK3( "BOTH_FORCE_RAGE", NULL, 0 ) ) {
		fl.takedamage = false;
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
	gameLocal.RadiusDamage( GetPhysics( )->GetAbsBounds( ).GetCenter( ), this, this, this, this,
							"damage_cultist_destroyer" );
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
	const int	remaining = spawnArgs.GetInt( "jediSpecialEnd" ) - gameLocal.time;
	if ( health <= 0 || gameLocal.inCinematic || cinematic || !AcademyBehavior( ) ||
		 ( remaining > 0 && gameLocal.time < phaseEnd &&
		   clip.Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) ) ) ) {
		EndSpecialJK3( );
		return false;
	}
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
	if ( clip == "BOTH_SCEPTER_HOLD" && gameLocal.isNewFrame &&
		 gameLocal.time >= spawnArgs.GetInt( "scepterTraceTime" ) ) {
		spawnArgs.SetInt( "scepterTraceTime", gameLocal.time + BehaviorInterval( ) );
		ScepterDamageJK3( false );
	}
	return true;
}

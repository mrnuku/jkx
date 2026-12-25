#include "Beast.h"
#include "../entity/ScreenShake.h"
#include "../../ai/BeastPolicy.h"
#include "Throw.h"
#include "../../combat/BoltRange.h"

namespace jkx {

static void BeastSoundJK3MP( jkxNPC &source, const char *key ) {
	if ( *source.spawnArgs.GetString( key ) ) {
		source.StartSound( key, SND_CHANNEL_ANY, 0, true, NULL );
	}
}

static idVec3 BeastThrowDirectionJK3MP( float yaw ) {
	const float turn  = jk2::RandomFloat( gameLocal.random, 25, 50 );
	const float pitch = jk2::RandomFloat( gameLocal.random, -25, -15 );
	return idAngles( pitch, yaw + turn, 0 ).ToForward( );
}

} // namespace jkx

void jkxNPC::BeastContactJK3MP( const char *joint, bool grab, bool smash, bool bite, bool backhand ) {
	const bool	rancor = jkx::SpeciesJK3MP( this, "rancor" );
	const float radius = jkx::BeastRadiusJK3( false, smash, bite );
	idVec3		origin;
	idMat3		axis;
	if ( bite ) {
		// Rancor_Bite requests crotchBolt. UpdateClientRenderinfo clears
		// that humanoid bolt and Rancor_SetBolts never assigns it. Ghoul2
		// returns the world transform's origin for the invalid bolt.
		origin = jkx::OutcastActorOrigin( *this );
	} else if ( !jkx::MonsterJointJK3( *this, joint, origin, axis ) ) {
		return;
	}
	if ( smash ) {
		// The first left-hand impact shakes every view in its PVS, even on a miss.
		jkxScreenShake::Send( *this, EVENT_RANCOR_SHAKE, origin, 4.0f, 1000, false );
		jkx::AddAlertEventJK3MP( *this, jkx::OutcastActorOrigin( *this ), 512, jkx::alertLevel_t::DANGER,
								 jkx::alertType_t::SOUND );
	}
	// Wampa_Slash rolls once per swipe. Rancor damage is rolled for each victim.
	const int			  slash = rancor	 ? 0
								  : backhand ? 10 + jk2::RandomInteger( gameLocal.random, 6 )
											 : 20 + jk2::RandomInteger( gameLocal.random, 11 );
	idEntityPtr<idEntity> nearby[ jkx::MAX_BOLT_ENTITIES ];
	const int			  count = jkx::BeastCandidatesJK3( *this, origin, radius, nearby );
	for ( int i = 0; i < count; ++i ) {
		idEntity *hit = nearby[ i ].GetEntity( );
		if ( !hit || hit == this || !hit->IsType( idActor::Type ) ) {
			continue;
		}
		idActor				   &actor	   = *static_cast<idActor *>( hit );
		const float				distanceSq = ( jkx::OutcastActorOrigin( actor ) - origin ).LengthSqr( );
		const jkx::beastRange_t range = jkx::BeastContactRangeJK3( actor, distanceSq, radius, rancor, smash, bite );
		if ( range == jkx::beastRange_t::Miss ) {
			continue;
		}
		const char *kind = actor.spawnArgs.GetString( "npc_class" );
		if ( grab && !HeldVictimJK3( ) && jkx::BeastGrabClassJK3( kind ) && CaptureVictimJK3( actor, "*r_hand" ) ) {
			SetEnemy( &actor );
			const int end = animator.CurrentAnim( ANIMCHANNEL_ALL )->GetEndTime( );
			spawnArgs.SetInt( "attacking",
							  Max( end, gameLocal.time ) + 500 + jk2::RandomInteger( gameLocal.random, 2001 ) );
			if ( actor.health > 0 ) {
				// Rancor_Swing invokes the pain callback without subtracting health.
				actor.Pain( this, this, 100, vec3_origin, INVALID_JOINT );
			}
			continue;
		}
		const bool stagger = jkx::BeastStaggerClassJK3( kind );
		const bool inner   = range == jkx::beastRange_t::Hit;
		// Rancor_Swing selects the throw angles before rolling damage.
		idVec3 push = vec3_origin;
		if ( rancor && !smash && !bite ) {
			push = jkx::BeastThrowDirectionJK3MP( viewAxis[ 0 ].ToYaw( ) );
		}
		int damage = slash;
		if ( bite ) {
			damage = 15 + jk2::RandomInteger( gameLocal.random, 16 );
		} else if ( smash && inner ) {
			damage = 10 + jk2::RandomInteger( gameLocal.random, 16 );
		} else if ( rancor && !smash && stagger ) {
			damage = 25 + jk2::RandomInteger( gameLocal.random, 16 );
		}
		if ( damage ) {
			actor.Damage( this, this, vec3_origin, "damage_beast_melee", float( damage ), INVALID_JOINT );
		}
		jkx::BeastSoundJK3MP( *this, bite ? "snd_chomp" : "snd_swipehit" );
		bool knock		= false;
		bool thrownDown = false;
		if ( smash ) {
			knock = stagger && ( inner || actor.GetPhysics( )->HasGroundContacts( ) );
		} else if ( rancor && !bite && stagger ) {
			thrownDown = true;
			jkx::ArenaThrowJK3MP( actor, push, 250, true );
		} else if ( backhand ) {
			push = jkx::BeastThrowDirectionJK3MP( viewAxis[ 0 ].ToYaw( ) );
			if ( stagger && idStr::Icmp( kind, "wampa" ) ) {
				thrownDown = jkx::ArenaKnockDownableJK3MP( actor ) && actor.health > 0 &&
							 jk2::RandomInteger( gameLocal.random, 2 ) != 0;
				jkx::ArenaThrowJK3MP( actor, push, 65, thrownDown );
			}
		} else if ( !rancor && actor.health > 0 && !jk2::RandomInteger( gameLocal.random, 4 ) ) {
			// Wampa_Slash draws the two angles even for a stationary knockdown.
			jkx::BeastThrowDirectionJK3MP( viewAxis[ 0 ].ToYaw( ) );
			knock = true;
		}
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_NPC_BEAST_HIT attacker=%d victim=%d time=%d knock=%d\n", entityNumber,
							  actor.entityNumber, gameLocal.time, int( knock || thrownDown ) );
		}
		if ( knock && actor.health > 0 ) {
			if ( actor.IsType( jkxNPC::Type ) ) {
				static_cast<jkxNPC &>( actor ).ApplyThrowJK3MP( 0, true );
			} else if ( actor.IsType( jkxMultiplayerPlayer::Type ) && jkx::ArenaKnockDownableJK3MP( actor ) ) {
				static_cast<jkxMultiplayerPlayer &>( actor ).KnockDown( );
			}
		}
	}
}

bool jkxNPC::BeastRoarJK3MP( bool rancor ) {
	const int now = gameLocal.time;
	if ( !jkx::BeastRoarReadyJK3MP( rancor, spawnArgs.GetInt( "roarTime" ), now ) ) {
		return false;
	}
	spawnArgs.SetInt( "roarTime", rancor ? 1 : now + 5000 + jk2::RandomInteger( gameLocal.random, 15001 ) );
	const char *gesture	 = rancor									   ? "BOTH_STAND1TO2"
						   : jk2::RandomInteger( gameLocal.random, 2 ) ? "BOTH_GESTURE2"
																	   : "BOTH_GESTURE1";
	const int	duration = jkx::PlayClipJK3MP( animator, gesture );
	spawnArgs.SetInt( "rageTime", now + duration );
	return duration > 0;
}

void jkxNPC::BeastAttackJK3MP( bool rancor, float distance, bool charge ) {
	using jkx::beastAttack_t;
	const int now  = gameLocal.time;
	idActor	 *held = rancor ? HeldVictimJK3( ) : NULL;
	if ( !spawnArgs.FindKey( "attacking" ) ) {
		jkx::beastStrike_t strike;
		if ( rancor ) {
			const bool bite	 = held && held->health > 0 && jk2::RandomInteger( gameLocal.random, 2 );
			const bool smash = !held && !charge && !jk2::RandomInteger( gameLocal.random, 2 );
			strike			 = jkx::RancorStrikeJK3MP( held != NULL, bite, charge, smash );
		} else {
			const bool slash = jk2::RandomInteger( gameLocal.random, 3 ) != 0;
			const bool leap =
				!slash && !charge && distance > 270 && distance < 430 && !jk2::RandomInteger( gameLocal.random, 2 );
			strike = jkx::WampaStrikeJK3MP( slash, charge, leap );
			spawnArgs.Delete( "wampaGaitUntil" );
		}
		const int duration = jkx::PlayClipJK3MP( animator, strike.clip );
		if ( !duration ) {
			return;
		}
		if ( move.moveCommand == MOVE_TO_ENEMY ) {
			StopMove( MOVE_STATUS_DONE );
		}
		if ( strike.attack == beastAttack_t::Charge || strike.attack == beastAttack_t::Leap ) {
			idVec3 velocity = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( ) * ( distance * 1.5f );
			velocity.z		= 150;
			physicsObj.SetLinearVelocity( velocity );
		} else if ( strike.attack == beastAttack_t::Devour && held && held->health > 0 ) {
			jkx::MonsterPoseJK3( *held, "BOTH_FALLDEATH1" );
		}
		spawnArgs.SetInt( "beastAttack", int( strike.attack ) );
		spawnArgs.SetInt( "attack_dmg", now + strike.delay );
		spawnArgs.SetInt( "attacking", now + duration + int( jk2::RandomFloat( gameLocal.random, 0, 200 ) ) );
	}
	const beastAttack_t attack = static_cast<beastAttack_t>( spawnArgs.GetInt( "beastAttack" ) );
	const bool			first  = jkx::TimerDone2( spawnArgs, "attack_dmg", now, true );
	const bool			second = !first && jkx::TimerDone2( spawnArgs, "attack_dmg2", now, true );
	if ( first || second ) {
		switch ( attack ) {
			case beastAttack_t::Slash:
			case beastAttack_t::Leap:
				BeastContactJK3MP( first ? "*r_hand" : "*l_hand", false, false, false, false );
				if ( first ) {
					spawnArgs.SetInt( "attack_dmg2", now + 100 );
				}
				break;
			case beastAttack_t::Backhand:
				if ( first ) {
					BeastContactJK3MP( "*l_hand", false, false, false, true );
				}
				break;
			case beastAttack_t::Smash:
				if ( first ) {
					BeastContactJK3MP( "*l_hand", false, true, false, false );
				}
				break;
			case beastAttack_t::Swing:
				if ( first ) {
					BeastContactJK3MP( "*r_hand", true, false, false, false );
				}
				break;
			case beastAttack_t::Charge:
				BeastContactJK3MP( NULL, false, false, true, false );
				if ( first ) {
					spawnArgs.SetInt( "attack_dmg2", now + 450 );
				}
				break;
			case beastAttack_t::Bite:
				if ( first && held ) {
					held->Damage( this, this, vec3_origin, "damage_beast_melee",
								  25 + jk2::RandomInteger( gameLocal.random, 16 ), INVALID_JOINT );
					if ( held->health <= 0 ) {
						jkx::MonsterPoseJK3( *held, "BOTH_SWIM_IDLE1" );
					}
					jkx::BeastSoundJK3MP( *this, "snd_chomp" );
				}
				break;
			case beastAttack_t::Devour:
				if ( held ) {
					if ( held->health > 0 ) {
						held->Damage( this, this, vec3_origin, "damage_beast_melee", held->health + 10, INVALID_JOINT );
					}
					if ( first ) {
						jkx::MonsterPoseJK3( *held, "BOTH_SWIM_IDLE1" );
						spawnArgs.SetInt( "attack_dmg2", now + 1350 );
						jkx::BeastSoundJK3MP( *this, "snd_swipehit" );
					} else {
						jkx::BeastSoundJK3MP( *this, "snd_chomp" );
						if ( CaptureVictimJK3( *held, "*head_mouth" ) ) {
							held->Hide( );
							spawnArgs.SetInt( "clearGrabbed", now + 2600 );
						} else {
							ReleaseVictimJK3( );
						}
					}
				}
				break;
		}
	} else if ( attack == beastAttack_t::Swing ) {
		const int remaining = animator.CurrentAnim( ANIMCHANNEL_ALL )->GetEndTime( ) - now;
		if ( jkx::RancorSwingJK3( false, remaining ) ) {
			const bool grab = remaining < 1200 || remaining > 1350 || !jk2::RandomInteger( gameLocal.random, 3 );
			BeastContactJK3MP( "*r_hand", grab, false, false, false );
		}
	}
	jkx::TimerDone2( spawnArgs, "attacking", now, true );
	if ( attack == beastAttack_t::Slash && distance > physicsObj.GetBounds( )[ 1 ].x + 48 ) {
		MoveToEnemy( );
	}
}

void jkxNPC::BeastBehaviorJK3MP( bool rancor ) {
	const int	 now	= gameLocal.time;
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	if ( rancor ) {
		jkx::AddAlertEventJK3MP( *this, origin, 1024, jkx::alertLevel_t::DANGER_GREAT, jkx::alertType_t::SIGHT, false,
								 50 );
		// Rancor_Crush only hits a grounded humanoid client beneath the feet.
		idEntity *under = physicsObj.GetGroundEntity( );
		if ( under && under->IsType( idActor::Type ) &&
			 ( under->IsType( idPlayer::Type ) ||
			   under->GetAnimator( )->GetJointHandle( "thoracic" ) != INVALID_JOINT ) ) {
			under->Damage( this, this, vec3_origin, "damage_beast_crush", 200, INVALID_JOINT );
		}
		const idAnimBlend *pose = animator.CurrentAnim( ANIMCHANNEL_ALL );
		if ( jkx::TimerDone2( spawnArgs, "clearGrabbed", now, true ) ||
			 ( HeldVictimJK3( ) && pose && pose->GetEndTime( ) > now &&
			   !idStr::Icmp( pose->AnimFullName( ), "BOTH_PAIN2" ) && !jk2::RandomInteger( gameLocal.random, 4 ) &&
			   CanReleaseVictimJK3( ) ) ) {
			ReleaseVictimJK3( );
		}
	}
	idEntity *enemyActor = GetEnemy( );
	if ( !jkx::TimerDone( spawnArgs, "rageTime", now ) ) {
		if ( rancor ) {
			jkx::AddAlertEventJK3MP( *this, origin, 1024, jkx::alertLevel_t::DANGER_GREAT, jkx::alertType_t::SOUND );
		}
		if ( enemyActor ) {
			TurnToward( jkx::ArenaSenseOrigin( *enemyActor ) );
		}
		return;
	}
	if ( !rancor && enemyActor && !jkx::TimerDone( spawnArgs, "attacking", now ) ) {
		const idVec3 spot = jkx::ArenaSenseOrigin( *enemyActor );
		TurnToward( spot );
		BeastAttackJK3MP( false, ( spot - origin ).Length( ), false );
		return;
	}
	if ( enemyActor || HeldVictimJK3( ) ) {
		if ( now > angryNoiseJK3MP ) {
			jkx::BeastSoundJK3MP( *this,
								  va( "snd_anger%d", 1 + jk2::RandomInteger( gameLocal.random, rancor ? 3 : 2 ) ) );
			angryNoiseJK3MP = now + 5000 + gameLocal.random.RandomInt( 5001 );
		} else if ( rancor ) {
			jkx::AddAlertEventJK3MP( *this, origin, 512, jkx::alertLevel_t::DANGER_GREAT, jkx::alertType_t::SOUND );
		}
		if ( HeldVictimJK3( ) ) {
			if ( !spawnArgs.FindKey( "clearGrabbed" ) && !jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ) {
				BeastAttackJK3MP( true, 0, false );
			}
			return;
		}
	} else {
		if ( now > idleNoiseJK3MP ) {
			jkx::BeastSoundJK3MP( *this, rancor ? va( "snd_snort%d", 1 + jk2::RandomInteger( gameLocal.random, 2 ) )
												: "snd_anger3" );
			idleNoiseJK3MP = now + 2000 + gameLocal.random.RandomInt( 2001 );
			if ( rancor ) {
				jkx::AddAlertEventJK3MP( *this, origin, 384, jkx::alertLevel_t::DANGER, jkx::alertType_t::SOUND );
			}
		}
		UpdateGoalJK3MP( );
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) && !move.goalEntity &&
			 jkx::TimerDone( spawnArgs, "patrolTime", now ) ) {
			spawnArgs.SetInt( "patrolTime", now + int( jk2::RandomFloat( gameLocal.random, 0, 10000 ) ) );
		}
		PerceptionJK3MP( );
		return;
	}
	PerceptionJK3MP( );
	enemyActor = GetEnemy( );
	if ( !enemyActor || ( rancor && enemyActor->health <= 0 ) ) {
		UpdateGoalJK3MP( );
		return;
	}
	const idVec3 spot	 = jkx::ArenaSenseOrigin( *enemyActor );
	const idVec3 eyes	 = rancor ? jk2::ActorHeadSpot( *this ) : origin;
	const bool	 visible = jkx::ClearSightJK3MP( *this, *enemyActor, eyes, spot, 3 ) ||
						   ( rancor && enemyActor->IsType( idActor::Type ) &&
							 jkx::ClearSightJK3MP( *this, *enemyActor, eyes,
												   jk2::ActorHeadSpot( static_cast<idActor &>( *enemyActor ) ), 3 ) );
	if ( !visible ) {
		if ( !rancor && !jk2::RandomInteger( gameLocal.random, 11 ) && BeastRoarJK3MP( false ) ) {
			return;
		}
		if ( !MoveToEnemy( ) && rancor ) {
			lookForNewEnemyJK3MP = 0;
			++blockedMovesJK3MP;
		}
		return;
	}
	TurnToward( spot );
	const idVec3   delta	= spot - origin;
	const float	   distance = delta.Length( );
	const bool	   advance	= jkx::AdvanceCreatureJK3MP( rancor, physicsObj.GetBounds( )[ 1 ].x, delta.LengthSqr( ) );
	const idAngles aim		= delta.ToAngles( );
	const bool charge = advance &&
						jkx::BeastChargeJK3MP( rancor, distance, idMath::AngleDelta( aim.yaw, viewAxis[ 0 ].ToYaw( ) ),
											   idMath::AngleNormalize180( aim.pitch ) ) &&
						!jk2::RandomInteger( gameLocal.random, 10 );
	if ( ( ( advance && !charge ) || ( !rancor && spawnArgs.FindKey( "takingPain" ) ) ) &&
		 jkx::TimerDone( spawnArgs, "attacking", now ) ) {
		if ( !jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ) {
			UpdateGoalJK3MP( );
		}
		return;
	}
	if ( !rancor && ( ( !jk2::RandomInteger( gameLocal.random, 21 ) && BeastRoarJK3MP( false ) ) ||
					  jk2::RandomInteger( gameLocal.random, 2 ) ) ) {
		return;
	}
	BeastAttackJK3MP( rancor, distance, charge );
}

// Copyright (C) 2026 JKX
#include "Beast.h"
#include "../../entity/SeveredLimb.h"
#include "../../combat/HitRegion.h"
#include "../entity/ScreenShake.h"
#include "../../ai/BeastPolicy.h"
#include "Throw.h"
#include "../../combat/BoltRange.h"

namespace jkx {

static void BeastSoundJK3MP( jkxNPC &source, const char *key, s_channelType channel = SND_CHANNEL_ANY,
							 idActor *victim = NULL ) {
	const char *cue = source.spawnArgs.GetString( key );
	if ( !*cue ) {
		return;
	}
	if ( victim ) {
		victim->StartSoundShader( declManager->FindSound( cue ), channel, 0, true, NULL );
	} else {
		source.StartSound( key, channel, 0, true, NULL );
	}
}

static void BeastLimbJK3MP( idActor &actor, hitLoc_t part ) {
	if ( !gameLocal.isServer || actor.health > 0 ) {
		return;
	}
	// Both monsters pass currentOrigin directly to G_Dismember. The
	// point-minus-origin impulse is zero, unlike a saber cut at a bolt.
	const idVec3 point	  = OutcastActorOrigin( actor );
	idVec3		 velocity = actor.GetPhysics( )->GetLinearVelocity( );
	velocity.z += BeastLimbLiftJK3MP( part );
	if ( actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer &>( actor ).SeverLimbMP( part, point, velocity );
	} else if ( actor.IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC &>( actor ).SeverBeastLimbJK3MP( part, point, velocity );
	}
}

static void BeastSeverJK3MP( idActor &actor ) {
	// G2_MODELPART_HEAD through RLEG includes the right hand, but not the left.
	static constexpr hitLoc_t parts[] = { HL_HEAD, HL_WAIST, HL_ARM_LT, HL_ARM_RT, HL_HAND_RT, HL_LEG_LT, HL_LEG_RT };
	const hitLoc_t			  part	  = parts[ jk2::RandomInteger( gameLocal.random, 7 ) ];
	if ( part == HL_HEAD || part == HL_WAIST ) {
		MonsterPoseJK3( actor, part == HL_HEAD ? "BOTH_DEATH17" : "BOTH_DEATHBACKWARD2" );
	}
	actor.GetAnimator( )->CreateFrame( gameLocal.time, true );
	BeastLimbJK3MP( actor, part );
}

static idVec3 BeastThrowDirectionJK3MP( float yaw ) {
	const float turn  = jk2::RandomFloat( gameLocal.random, 25, 50 );
	const float pitch = jk2::RandomFloat( gameLocal.random, -25, -15 );
	return idAngles( pitch, yaw + turn, 0 ).ToForward( );
}

} // namespace jkx

void jkxNPC::SeverBeastLimbJK3MP( jkx::hitLoc_t part, const idVec3 &point, const idVec3 &velocity ) {
	if ( !gameLocal.isServer || health > 0 || GetGameTitle( ) != jkx::GAME_JK3 ||
		 !jkx::BeastLimbEventJK3MP( part, jkx::beastLimbBytesJK3MP * 8, beastLimbJK3MP != jkx::HL_NONE ) ) {
		return;
	}
	beastLimbJK3MP = part;
	byte	 buffer[ jkx::beastLimbBytesJK3MP ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( part );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( point[ i ] );
		msg.WriteFloat( velocity[ i ] );
	}
	ServerSendInstanceEvent( EVENT_BEAST_LIMB, &msg, false, -1 );
	if ( gameLocal.isListenServer ) {
		jkxSeveredLimb::DetachMP( *this, part, point, velocity );
	}
}

bool jkxNPC::ReceiveBeastLimbJK3MP( const idBitMsg &msg ) {
	const int bits = msg.GetRemainingReadBits( );
	if ( !gameLocal.isClient || fl.networkStale || bits < 8 ) {
		return true;
	}
	const int part = msg.ReadByte( );
	if ( !jkx::BeastLimbEventJK3MP( part, bits, beastLimbJK3MP != jkx::HL_NONE ) ) {
		return true;
	}
	if ( bits > 8 ) {
		idVec3 point, velocity;
		for ( int i = 0; i < 3; ++i ) {
			point[ i ]	  = msg.ReadFloat( );
			velocity[ i ] = msg.ReadFloat( );
			if ( FLOAT_IS_NAN( point[ i ] ) || FLOAT_IS_NAN( velocity[ i ] ) ) {
				return true;
			}
		}
		spawnArgs.SetVector( "beastLimbPoint", point );
		spawnArgs.SetVector( "beastLimbVelocity", velocity );
	}
	beastLimbJK3MP		  = static_cast<jkx::hitLoc_t>( part );
	beastLimbPendingJK3MP = true;
	PresentBeastLimbJK3MP( );
	return true;
}

void jkxNPC::PresentBeastLimbJK3MP( ) {
	// CG_General waits for EF_DEAD. A reliable event can arrive before
	// the death snapshot, while a later PVS acknowledgement can repeat it.
	if ( !aifl.dead || health > 0 ) {
		return;
	}
	const bool initial = !spawnArgs.FindKey( "beastLimbPoint" );
	jkxSeveredLimb::DetachMP( *this, beastLimbJK3MP, spawnArgs.GetVector( "beastLimbPoint" ),
							  spawnArgs.GetVector( "beastLimbVelocity" ), initial );
	spawnArgs.Delete( "beastLimbPoint" );
	spawnArgs.Delete( "beastLimbVelocity" );
	beastLimbPendingJK3MP = false;
}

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
		const char *kind	= actor.spawnArgs.GetString( "npc_class" );
		const bool	canGrab = grab && jkx::BeastGrabClassJK3( kind );
		if ( canGrab && HeldVictimJK3( ) && spawnArgs.FindKey( "clearGrabbed" ) ) {
			spawnArgs.Delete( "clearGrabbed" );
			ReleaseVictimJK3( );
		}
		if ( canGrab && !HeldVictimJK3( ) && CaptureVictimJK3( actor, "*r_hand" ) ) {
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
		if ( rancor && !bite ) {
			jkx::BeastSoundJK3MP( *this, "snd_swipehit", SND_CHANNEL_ANY, &actor );
		}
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
		if ( jkx::BeastCutJK3MP( rancor, bite, backhand, actor.health ) &&
			 !jk2::RandomInteger( gameLocal.random, 2 ) ) {
			jkx::BeastSeverJK3MP( actor );
		}
		if ( bite ) {
			jkx::BeastSoundJK3MP( *this, "snd_chomp", SND_CHANNEL_ANY, &actor );
		}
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
		if ( !rancor ) {
			jkx::BeastSoundJK3MP( *this, "snd_swipehit", SND_CHANNEL_WEAPON, &actor );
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
	if ( smash ) {
		// Rancor_Attack shakes every view in its PVS after contact, even on a miss.
		jkxScreenShake::Send( *this, EVENT_RANCOR_SHAKE, origin, 4.0f, 1000, false );
	}
}

bool jkxNPC::BeastRoarJK3MP( bool rancor ) {
	const int now = gameLocal.time;
	if ( !jkx::BeastRoarReadyJK3( rancor, spawnArgs.GetInt( "roarTime" ), now ) ) {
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
			idAnimator *rig	 = held->GetAnimator( );
			const int	clip = rig->GetAnim( "BOTH_FALLDEATH1" );
			if ( clip ) {
				rig->PlayAnim( ANIMCHANNEL_TORSO, clip, now, 0 );
			}
		}
		spawnArgs.SetInt( "beastAttack", int( strike.attack ) );
		spawnArgs.SetInt( "attack_dmg", now + strike.delay );
		spawnArgs.SetInt( "attacking", now + duration + int( jk2::RandomFloat( gameLocal.random, 0, 200 ) ) );
	}
	const idAnimBlend *pose = animator.CurrentAnim( ANIMCHANNEL_ALL );
	const char		  *clip = pose && pose->AnimNum( ) ? pose->AnimFullName( ) : "";
	// Both attack callbacks switch on the current leg animation. A due
	// callback after a replacement pose must not hit with the old attack.
	const beastAttack_t attack		= static_cast<beastAttack_t>( spawnArgs.GetInt( "beastAttack" ) );
	const bool			interrupted = idStr::Icmp( clip, jkx::BeastStrikeClipJK3MP( attack ) ) != 0;
	const bool			first		= jkx::TimerDone2( spawnArgs, "attack_dmg", now, true );
	const bool			second		= !first && jkx::TimerDone2( spawnArgs, "attack_dmg2", now, true );
	if ( interrupted ) {
		if ( rancor && held && ( first || second ) ) {
			ReleaseVictimJK3( );
		}
		jkx::TimerDone2( spawnArgs, "attacking", now, true );
		return;
	}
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
						jkx::BeastLimbJK3MP( *held, jkx::HL_HEAD );
						jkx::MonsterPoseJK3( *held, "BOTH_SWIM_IDLE1" );
					}
					jkx::BeastSoundJK3MP( *this, "snd_chomp", SND_CHANNEL_ANY, held );
				}
				break;
			case beastAttack_t::Devour:
				if ( held ) {
					if ( held->health > 0 ) {
						held->Damage( this, this, vec3_origin, "damage_beast_crush", held->health + 10, INVALID_JOINT );
					}
					if ( first && held->health <= 0 ) {
						// The MP limb event consumes the authoritative death life.
						jkx::BeastLimbJK3MP( *held, jkx::HL_WAIST );
					}
					if ( first ) {
						jkx::MonsterPoseJK3( *held, "BOTH_SWIM_IDLE1" );
						spawnArgs.SetInt( "attack_dmg2", now + 1350 );
						jkx::BeastSoundJK3MP( *this, "snd_swipehit", SND_CHANNEL_ANY, held );
					} else {
						jkx::BeastSoundJK3MP( *this, "snd_chomp", SND_CHANNEL_ANY, held );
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
			   ( under->GetAnimator( )->GetJointHandle( "thoracic" ) != INVALID_JOINT &&
				 under->GetAnimator( )->GetJointHandle( "Motion" ) != INVALID_JOINT ) ) ) {
			under->Damage( this, this, vec3_origin, "damage_beast_crush_mp", 200, INVALID_JOINT );
		}
		const idAnimBlend *pose = animator.CurrentAnim( ANIMCHANNEL_ALL );
		if ( jkx::TimerDone2( spawnArgs, "clearGrabbed", now, true ) ||
			 ( HeldVictimJK3( ) && !spawnArgs.FindKey( "clearGrabbed" ) && pose && pose->GetEndTime( ) > now &&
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
								  va( "snd_anger%d", 1 + jk2::RandomInteger( gameLocal.random, rancor ? 3 : 2 ) ),
								  rancor ? SND_CHANNEL_ANY : SND_CHANNEL_VOICE );
			angryNoiseJK3MP = now + 5000 + gameLocal.random.RandomInt( 5001 );
		} else if ( rancor ) {
			jkx::AddAlertEventJK3MP( *this, origin, 512, jkx::alertLevel_t::DANGER_GREAT, jkx::alertType_t::SOUND );
		}
		if ( HeldVictimJK3( ) ) {
			if ( spawnArgs.FindKey( "clearGrabbed" ) ) {
				return;
			}
			if ( jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ) {
				spawnArgs.Delete( "beastWaiting" );
			} else {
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
		spawnArgs.Delete( "beastWaiting" );
		UpdateGoalJK3MP( );
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) && !move.goalEntity &&
			 jkx::TimerDone( spawnArgs, "patrolTime", now ) ) {
			spawnArgs.SetInt( "patrolTime", now + int( jk2::RandomFloat( gameLocal.random, 0, 10000 ) ) );
		}
		PerceptionJK3MP( );
		if ( move.goalEntity ) {
			move.fl.running = rancor || !GetEnemy( );
		}
		return;
	}
	PerceptionJK3MP( );
	enemyActor = GetEnemy( );
	if ( !enemyActor ) {
		UpdateGoalJK3MP( );
		return;
	}
	const idVec3 spot	 = jkx::ArenaSenseOrigin( *enemyActor );
	const idVec3 eyes	 = rancor ? jk2::ActorHeadSpot( *this ) : origin;
	const bool	 visible = jkx::ClearSightJK3MP( *this, *enemyActor, eyes, spot, 3 ) ||
						   ( rancor && enemyActor->IsType( idActor::Type ) &&
							 jkx::ClearSightJK3MP( *this, *enemyActor, eyes,
												   jk2::ActorHeadSpot( static_cast<idActor &>( *enemyActor ) ), 3 ) );
	const bool waiting = spawnArgs.GetBool( "beastWaiting" );
	if ( !visible ) {
		if ( !rancor && !jk2::RandomInteger( gameLocal.random, 11 ) && BeastRoarJK3MP( false ) ) {
			return;
		}
		if ( jkx::BeastPursueJK3MP( rancor, false, waiting ) && !MoveToEnemy( ) && rancor ) {
			lookForNewEnemyJK3MP = 0;
			++blockedMovesJK3MP;
		}
		return;
	}
	// Wampa_Combat gives a pending movement goal priority over a charge.
	// The enemy's 1024-unit navigation box usually counts as reached.
	if ( !rancor && move.goalEntity && move.moveCommand != MOVE_FACE_ENEMY &&
		 ( move.goalEntity.GetEntity( ) != enemyActor ||
		   !physicsObj.GetAbsBounds( ).IntersectsBounds( idBounds( spot, spot ).Expand( 1024 ) ) ) ) {
		if ( !waiting ) {
			MoveToEnemy( );
		}
		return;
	}
	TurnToward( spot );
	const idVec3   delta	= spot - origin;
	const float	   distance = delta.Length( );
	const bool	   advance	= jkx::AdvanceCreatureJK3MP( rancor, physicsObj.GetBounds( )[ 1 ].x, delta.LengthSqr( ) );
	const idAngles aim		= delta.ToAngles( );
	const bool charge = advance && enemyActor->health > 0 &&
						jkx::BeastChargeJK3MP( rancor, distance, idMath::AngleDelta( aim.yaw, viewAxis[ 0 ].ToYaw( ) ),
											   idMath::AngleNormalize180( aim.pitch ) ) &&
						!jk2::RandomInteger( gameLocal.random, 10 );
	if ( ( ( advance && !charge ) || ( !rancor && waiting ) ) && jkx::TimerDone( spawnArgs, "attacking", now ) ) {
		if ( jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ) {
			spawnArgs.Delete( "beastWaiting" );
		} else if ( jkx::BeastPursueJK3MP( rancor, true, waiting ) && !MoveToEnemy( ) && rancor ) {
			++blockedMovesJK3MP;
		}
		return;
	}
	if ( !rancor && ( ( !jk2::RandomInteger( gameLocal.random, 21 ) && BeastRoarJK3MP( false ) ) ||
					  jk2::RandomInteger( gameLocal.random, 2 ) ) ) {
		return;
	}
	BeastAttackJK3MP( rancor, distance, charge );
}

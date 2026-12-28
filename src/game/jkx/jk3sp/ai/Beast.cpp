// Copyright (C) 2026 JKX
// Academy SP AI_Rancor and AI_Wampa. All deadlines use the saved actor
// timer dictionary. Contact uses the animated attachment, not the AI goal.
#include "../../../Game_local.h"
#include "Beast.h"
#include "EffectLoop.inl"
#include "BeastContact.h"
#include "../Character.h"
#include "../../entity/SeveredLimb.h"
#include "../../combat/HitRegion.h"
#include "../../weapon/SpecialContact.h"
#include "../../ai/BeastPolicy.h"
#include "../../ai/Capture.h"
#include "../../ai/AlertEvents.h"
#include "../../combat/BoltRange.h"
#include "../../weapon/SaberBlade.h"
#include "../../gamesys/Timer.h"
#include "../../OutcastRandom.h"
#include "../../entity/Glass.h"
#include "../../entity/Maglock.h"
#include "../../sp/entity/BreakableBrush.h"
#include "../../sp/entity/BreakableModel.h"

CLASS_DECLARATION( jkxNPC, jkxBeast )
END_CLASS

CLASS_STATES_DECLARATION( jkxBeast )
STATE( "State_Combat", jkxBeast::State_Beast )
END_CLASS_STATES

namespace {
int Roll( int lo, int hi ) {
	return lo + jk2::RandomInteger( gameLocal.random, hi - lo + 1 );
}

idVec3 BeastPush( float yaw ) {
	const float turn  = jk2::RandomFloat( gameLocal.random, 25, 50 );
	const float pitch = jk2::RandomFloat( gameLocal.random, -25, -15 );
	return idAngles( pitch, yaw + turn, 0 ).ToForward( );
}

void BeastImpact( const idDict &sounds, idActor &victim, const char *key ) {
	const char *name = sounds.GetString( key );
	if ( *name ) {
		victim.StartSoundShader( declManager->FindSound( name ), SND_CHANNEL_ANY, 0, false, NULL );
	}
}

void SeverVictim( idActor &victim, jkx::hitLoc_t part ) {
	victim.spawnArgs.Delete( "dismembered" );
	jkxSeveredLimb::pose_t pose;
	jkxSeveredLimb::Capture( victim, pose );
	jkxSeveredLimb::Detach( victim, pose, part, jkx::OutcastActorOrigin( victim ) );
}

void BeastCut( idActor &victim, bool wampa, bool held ) {
	// A lethal held wampa swipe always tries to sever. Free strikes only do so half the time.
	if ( !held && Roll( 0, 1 ) ) {
		return;
	}
	const bool			full = jkx::BeastFullCutJK3SP( wampa, cvarSystem->GetCVarInteger( "g_dismemberment" ) );
	const jkx::hitLoc_t part =
		jkx::hitLoc_t( full ? Roll( jkx::HL_WAIST, jkx::HL_HEAD ) : Roll( jkx::HL_BACK_RT, jkx::HL_HAND_LT ) );
	if ( !held && part == jkx::HL_HEAD ) {
		jkx::MonsterPoseJK3( victim, "BOTH_DEATH17" );
	} else if ( !held && part == jkx::HL_WAIST ) {
		jkx::MonsterPoseJK3( victim, "BOTH_DEATHBACKWARD2" );
	}
	SeverVictim( victim, part );
}

int Skill( ) {
	return idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
}

bool Breakable( idEntity *ent, const idEntity &breaker ) {
	return ent && ent->fl.takedamage && jkx::BreakableAttacker( *ent, &breaker ) &&
		   ( ent->IsType( jkxBreakableBrush::Type ) || ent->IsType( jkxBreakableModel::Type ) ||
			 ent->IsType( jkxGlass::Type ) || ent->IsType( jkxMaglock::Type ) );
}

void UpdateRancorObstacle( jkxBeast &beast, int now ) {
	idDict &args = beast.spawnArgs;
	if ( !args.FindKey( "beastObstacle" ) && !args.FindKey( "beastObstructed" ) &&
		 !args.FindKey( "blockedEntityIgnore" ) ) {
		return;
	}
	idEntityPtr<idEntity> obstacle;
	const bool blocked = args.FindKey( "beastObstacle" ) && obstacle.SetSpawnId( args.GetInt( "beastObstacle" ) ) &&
						 Breakable( obstacle.GetEntity( ), beast );
	// NPC_BSRancor_Default runs this before attack, breath and pain returns.
	// Raven clears both clocks on the first tick without a tracked obstruction.
	switch ( jkx::RancorObstacleJK3SP( blocked, !jkx::TimerDone( args, "blockedEntityIgnore", now ),
									   args.FindKey( "beastObstructed" ) != NULL,
									   jkx::TimerDone( args, "beastObstructed", now ) ) ) {
		case jkx::rancorObstacle_t::CLEAR:
			args.Delete( "beastObstacle" );
			args.Delete( "beastObstructed" );
			args.Delete( "blockedEntityIgnore" );
			break;
		case jkx::rancorObstacle_t::START:
			args.SetInt( "beastObstructed", now + 5000 );
			break;
		case jkx::rancorObstacle_t::EXPIRE:
			args.Delete( "beastObstacle" );
			args.Delete( "beastObstructed" );
			args.SetInt( "blockedEntityIgnore", now + 25000 );
			break;
		case jkx::rancorObstacle_t::TRACK:
			break;
	}
}
}

void jkx::CaptiveScreamJK3SP( idActor &victim ) {
	// EV_DEATH1..3 here expresses fright before the kill. The victim's
	// voice bank owns the cue and no death or pain callback should run.
	if ( victim.health <= 0 ) {
		return;
	}
	if ( victim.IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC &>( victim ).PlayNumberedVoice( "snd_death", Roll( 1, 3 ), true );
	} else {
		victim.StartSound( "snd_death", SND_CHANNEL_VOICE, SSF_IS_VO, false, NULL );
	}
}

bool jkxBeast::Wampa( ) const {
	return !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "wampa" );
}

bool jkxBeast::Mutant( ) const {
	return !Wampa( ) && ( spawnArgs.GetInt( "spawnflags" ) & 1 );
}

bool jkxBeast::FastKill( const idEntity &victim ) const {
	return !Wampa( ) && ( spawnArgs.GetInt( "spawnflags" ) & 2 ) && !victim.IsType( idPlayer::Type );
}

int jkxBeast::Play( const char *name ) {
	const int clip = animator.GetAnim( name );
	if ( !clip ) {
		return 0;
	}
	StopMove( MOVE_STATUS_DONE );
	animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	spawnArgs.SetInt( "beastPoseEnd", gameLocal.time + animator.AnimLength( clip ) );
	spawnArgs.Set( "beastPose", name );
	return animator.AnimLength( clip );
}

bool jkxBeast::Playing( const char *name ) {
	// Wampa_Attack and Rancor_CheckAnimDamage test the current legsAnim.
	// A scripted full-body replacement can outlive the original damage timer.
	return !idStr::Icmp( spawnArgs.GetString( "beastPose" ), name ) &&
		   !idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimFullName( ), name );
}

void jkxBeast::DropPose( ) {
	if ( health > 0 && !Playing( "BOTH_STAND2TO1" ) ) {
		Play( "BOTH_STAND2TO1" );
	}
	spawnArgs.SetInt( "attacking", 0 );
}

bool jkxBeast::Roar( ) {
	const int now  = gameLocal.time;
	const int last = spawnArgs.GetInt( "beastRoar" );
	// The rancor's wait is a latch. The wampa can roar again after a delay.
	if ( !jkx::BeastRoarReadyJK3( !Wampa( ), last, now ) ) {
		return false;
	}
	spawnArgs.SetInt( "beastRoar", Wampa( ) ? now + Roll( 5000, 20000 ) : 1 );
	const int duration = Play( Wampa( ) ? ( Roll( 0, 1 ) ? "BOTH_GESTURE2" : "BOTH_GESTURE1" ) : "BOTH_STAND1TO2" );
	spawnArgs.SetInt( "rageTime", now + duration );
	return true;
}

void jkxBeast::Toss( idActor &target, float power, float strength, bool chance ) {
	const idVec3 dir  = BeastPush( viewAxis[ 0 ].ToYaw( ) );
	const char *kind = target.spawnArgs.GetString( "npc_class" );
	if ( target.fl.noknockback || !jkx::BeastStaggerClassJK3( kind ) || ( chance && !idStr::Icmp( kind, "wampa" ) ) ) {
		return;
	}
	// A missed grab rolls its throw strength only after checking immunity.
	jkx::ContactThrowSP( target, dir, power > 0 ? power : Roll( 30, 70 ) );
	if ( target.health > 0 && ( !chance || Roll( 0, 1 ) ) ) {
		// Raven's final qtrue requests a saber-lock break in G_Knockdown.
		// Use ordinary contact pain and evasion, not WP_ForceKnockdown.
		StaffKnockdown( target, dir, false, strength, this );
	}
}

bool jkxBeast::Hold( idActor &target ) {
	if ( !jkx::BeastGrabClassJK3( target.spawnArgs.GetString( "npc_class" ) ) ) {
		return false;
	}
	// Rancor_Swing can clear a swallowed victim for a new grab. A victim
	// still in the hand keeps the slot and the swing becomes a slap.
	if ( idActor *held = HeldVictimJK3( ) ) {
		if ( !jkx::ReplaceSwallowedJK3SP( Wampa( ), spawnArgs.FindKey( "clearGrabbed" ) != NULL, held == &target ) ) {
			return false;
		}
		ReleaseVictimJK3( );
	}
	if ( !CaptureVictimJK3( target, "*r_hand" ) ) {
		return false;
	}
	// Only the first pickup of a newly acquired player gets a reprieve.
	if ( enemy.ent.GetEntity( ) != &target ) {
		spawnArgs.Delete( "beastSniff" );
	}
	SetEnemy( &target );
	spawnArgs.SetInt( "attacking", Max( gameLocal.time, spawnArgs.GetInt( "beastPoseEnd" ) ) + Roll( 500, 2500 ) );
	if ( Wampa( ) ) {
		Play( "BOTH_HOLD_END" );
		spawnArgs.Delete( "takingPain" );
	} else if ( target.health > 0 ) {
		// The campaign calls pain directly on a live grab without taking health.
		target.Pain( this, this, 0, vec3_origin, INVALID_JOINT );
	}
	return true;
}

void jkxBeast::Strike( const char *joint, bool grab, bool smash, bool bite, bool backhand ) {
	// Wampa_Slash draws once per swing, before looking for contacts.
	const bool wampa = Wampa( );
	const int  slash = wampa ? ( backhand ? Roll( 10, 15 ) : Roll( 20, 30 ) ) : 0;
	idVec3	   point;
	idMat3	   axis;
	if ( !jkx::MonsterJointJK3( *this, joint, point, axis ) ) {
		return;
	}
	const bool	 mutant = Mutant( );
	const float	 radius = jkx::BeastRadiusJK3( mutant, smash, bite );
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	if ( smash ) {
		jkx::AddAlertEvent( *this, origin, 512, jkx::alertLevel_t::DANGER, jkx::alertType_t::SOUND );
	}
	idEntityPtr<idEntity> targets[ jkx::MAX_BOLT_ENTITIES ];
	const int			  count = jkx::BeastCandidatesJK3( *this, point, radius, targets );
	if ( !wampa && !bite ) {
		// First sweep the hand's travel, then test the path from the body.
		const idVec3 previous = spawnArgs.GetVector( "lastBeastHand" );
		spawnArgs.SetVector( "lastBeastHand", point );
		trace_t trace;
		gameLocal.TracePoint( this, trace, smash ? point : previous, smash ? previous : point,
							  CONTENTS_SOLID | CONTENTS_BODY, this );
		idEntity *hit	 = gameLocal.GetTraceEntity( trace );
		int		  damage = smash ? 200 : 100;
		if ( !Breakable( hit, *this ) ) {
			idVec3 up = origin;
			if ( !smash ) {
				up.z += ( physicsObj.GetBounds( )[ 1 ].z - 24 ) * 0.75f;
			}
			gameLocal.TracePoint( this, trace, up, point, CONTENTS_SOLID | CONTENTS_BODY, this );
			hit	   = gameLocal.GetTraceEntity( trace );
			damage = 200;
		}
		if ( Breakable( hit, *this ) ) {
			hit->Damage( this, this, vec3_origin, "damage_beast_melee", damage, INVALID_JOINT );
		}
	}
	for ( int i = 0; i < count; ++i ) {
		idEntity *hit = targets[ i ].GetEntity( );
		if ( !hit || hit == this ) {
			continue;
		}
		if ( !hit->IsType( idActor::Type ) ) {
			if ( smash && Breakable( hit, *this ) && !Roll( 0, 1 ) ) {
				hit->Damage( this, this, vec3_origin, "damage_beast_melee", 100, INVALID_JOINT );
			}
			continue;
		}
		idActor				   &actor	 = *static_cast<idActor *>( hit );
		const float				distance = ( jkx::OutcastActorOrigin( actor ) - point ).LengthSqr( );
		const jkx::beastRange_t range	 = jkx::BeastContactRangeJK3( actor, distance, radius, !wampa, smash, bite );
		if ( range == jkx::beastRange_t::Miss ) {
			continue;
		}
		const bool inner = range == jkx::beastRange_t::Hit;
		if ( wampa ) {
			actor.Damage( this, this, vec3_origin, "damage_beast_melee_sp", slash, INVALID_JOINT );
			if ( backhand ) {
				Toss( actor, 65, 300, true );
			} else if ( actor.health <= 0 ) {
				BeastCut( actor, true, false );
			} else if ( !Roll( 0, 3 ) ) {
				StaffKnockdown( actor, BeastPush( viewAxis[ 0 ].ToYaw( ) ), false, 35, this );
			}
			BeastImpact( spawnArgs, actor, "snd_swipe" );
			continue;
		}
		if ( !smash && !bite ) {
			if ( !SharesPVS( actor ) || ( grab && Hold( actor ) ) ) {
				continue;
			}
			// A normal swing throws without direct damage. FASTKILL never applies to clients.
			BeastImpact( spawnArgs, actor, "snd_swipe" );
			if ( FastKill( actor ) ) {
				actor.Damage( this, this, vec3_origin, "damage_beast_crush", actor.health + 1000, INVALID_JOINT );
			}
			Toss( actor, 250, 100, false );
			continue;
		}
		if ( bite || inner ) {
			if ( !bite ) {
				BeastImpact( spawnArgs, actor, "snd_swipe" );
			}
			const bool kill = FastKill( actor );
			const int  low	= bite ? ( mutant ? 35 : 15 ) : mutant ? 40 : 10;
			actor.Damage( this, this, vec3_origin, kill ? "damage_beast_crush" : "damage_beast_melee_sp",
						  kill ? actor.health + 1000 : Roll( low, low + 15 ), INVALID_JOINT );
			if ( bite ) {
				if ( actor.health <= 0 ) {
					BeastCut( actor, false, false );
				}
				BeastImpact( spawnArgs, actor, "snd_chomp" );
			}
		}
		if ( smash && actor.health > 0 && jkx::BeastStaggerClassJK3( actor.spawnArgs.GetString( "npc_class" ) ) &&
			 ( inner || actor.GetPhysics( )->HasGroundContacts( ) ) ) {
			StaffKnockdown( actor, vec3_origin, false, mutant ? 500 : Roll( 200, 350 ), this );
		}
	}
	// Rancor_Attack measures the player from the hand after the smash resolves.
	if ( smash ) {
		idPlayer *viewer = gameLocal.GetLocalPlayer( );
		if ( viewer ) {
			const float distance = ( jkx::OutcastActorOrigin( *viewer ) - point ).Length( );
			if ( distance < 2 * radius ) {
				viewer->playerView.StartCameraShake( distance / radius, 1000 );
			}
		}
	}
}

void jkxBeast::HandleVictim( idActor &target ) {
	const int  now	 = gameLocal.time;
	const int  end	 = spawnArgs.GetInt( "beastPoseEnd" );
	const bool wampa = Wampa( );
	if ( spawnArgs.FindKey( "clearGrabbed" ) ) {
		if ( jkx::TimerDone2( spawnArgs, "clearGrabbed", now, true ) ) {
			ReleaseVictimJK3( );
		}
		return;
	}
	const bool voluntary = Playing( "BOTH_HOLD_DROP" );
	const bool pain		 = wampa ? !jkx::TimerDone( spawnArgs, "takingPain", now ) : Playing( "BOTH_PAIN2" );
	if ( voluntary || pain || ( wampa && target.health <= 0 ) ) {
		if ( wampa && jkx::WampaWaitToDropJK3SP( voluntary, now > spawnArgs.GetInt( "beastDropAt" ), pain,
												 !jkx::TimerDone( spawnArgs, "sniffCorpse", now ) ) ) {
			return;
		}
		if ( !FastKill( target ) && CanReleaseVictimJK3( ) ) {
			ReleaseVictimJK3( );
			if ( wampa && voluntary ) {
				spawnArgs.SetInt( "attacking", now + 1000 + Roll( 500, 1000 ) * ( 3 - Skill( ) ) );
			}
			return;
		}
		if ( wampa ) {
			return;
		}
	}
	if ( !wampa ) {
		enemy.lastVisibleTime = now;
		if ( jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ) {
			return;
		}
	}
	const int sniff = spawnArgs.GetInt( "beastSniff" );
	if ( !FastKill( target ) && jkx::BeastSniffActiveJK3SP( now, sniff ) ) {
		if ( sniff <= now + 100 && !voluntary ) {
			const int duration = Play( "BOTH_HOLD_DROP" );
			spawnArgs.SetInt( "beastDropAt", now + 500 );
			spawnArgs.SetInt( "attacking", now + duration + ( wampa ? 500 : Roll( 500, 1000 ) * ( 3 - Skill( ) ) ) );
		}
		return;
	}
	if ( !sniff && target.IsType( idPlayer::Type ) ) {
		if ( jkx::TimerDone( spawnArgs, "attacking", now ) ) {
			const int duration = Play( "BOTH_HOLD_SNIFF" );
			spawnArgs.SetInt( "beastSniff", now + duration + Roll( 500, 2000 ) );
		}
		return;
	}
	if ( wampa ) {
		if ( jkx::TimerDone( spawnArgs, "attacking", now ) ) {
			const int duration = Play( "BOTH_HOLD_ATTACK" );
			spawnArgs.SetInt( "grabAttackDamage", now + 1400 );
			spawnArgs.SetInt( "attacking", now + duration + Roll( 3000, 10000 ) );
		} else if ( Playing( "BOTH_HOLD_ATTACK" ) && end > now &&
					jkx::TimerDone2( spawnArgs, "grabAttackDamage", now, true ) ) {
			BeastImpact( spawnArgs, target, "snd_swipehit" );
			target.Damage( this, this, vec3_origin, "damage_beast_melee", Roll( 25, 40 ), INVALID_JOINT );
			if ( target.health <= 0 ) {
				BeastCut( target, true, true );
				spawnArgs.SetInt( "sniffCorpse", now + Roll( 2000, 5000 ) );
			}
			jkx::MonsterPoseJK3( target, "BOTH_HANG_PAIN" );
		} else if ( end <= now && !Playing( "BOTH_HOLD_IDLE" ) ) {
			Play( "BOTH_HOLD_IDLE" );
		}
		return;
	}
	if ( jkx::BeastAttackReadyJK3SP( spawnArgs, now ) && jkx::TimerDone( spawnArgs, "attackDebounce", now ) ) {
		const bool bite		= !FastKill( target ) && target.health > 0 && Roll( 0, 1 );
		const int  duration = Play( bite ? "BOTH_ATTACK1" : "BOTH_ATTACK3" );
		spawnArgs.SetInt( "attack_dmg", now + ( bite ? 450 : 900 ) );
		if ( !bite && target.health > 0 ) {
			jkx::CaptiveScreamJK3SP( target );
			idAnimator *rig	 = target.GetAnimator( );
			const int	fall = rig->GetAnim( "BOTH_FALLDEATH1" );
			if ( fall ) {
				rig->PlayAnim( ANIMCHANNEL_TORSO, fall, now, 0 );
			}
		}
		spawnArgs.SetInt( "attacking", now + duration + int( jk2::RandomFloat( gameLocal.random, 0, 200 ) ) );
	}
}

void jkxBeast::CheckContacts( ) {
	const int  now	= gameLocal.time;
	const int  left = spawnArgs.GetInt( "beastPoseEnd" ) - now;
	const bool grab = Playing( "BOTH_ATTACK2" ) || Playing( "BOTH_ATTACK10" ) || Playing( "BOTH_ATTACK11" );
	if ( !Wampa( ) && ( grab || Playing( "BOTH_ATTACK5" ) ) ) {
		const int side = jkx::RancorSwingJK3( !grab, left );
		if ( side ) {
			const bool catchable = grab && ( left < 1200 || left > 1350 || !Roll( 0, 2 ) );
			Strike( side > 0 ? "*r_hand" : "*l_hand", catchable, false, false );
		}
	}
	if ( Wampa( ) && Playing( "BOTH_HOLD_START" ) ) {
		if ( enemy.ent ) {
			TurnToward( enemy.ent->GetPhysics( )->GetOrigin( ) );
		}
		if ( left < 200 ) {
			idVec3 point;
			idMat3 axis;
			if ( enemy.ent && enemy.ent->health > 0 && enemy.ent->IsType( idActor::Type ) &&
				 jkx::MonsterJointJK3( *this, "*r_hand", point, axis ) ) {
				idActor	   &target	 = *static_cast<idActor *>( enemy.ent.GetEntity( ) );
				const float distance = ( jkx::OutcastActorOrigin( target ) - point ).Length( );
				if ( distance <= 64 && Hold( target ) ) {
					return;
				}
				if ( distance < 128 ) {
					BeastImpact( spawnArgs, target, "snd_swipe" );
					Toss( target, 0, 300, false );
				}
			}
			Play( "BOTH_HOLD_MISS" );
		}
		return;
	}
	const bool first = jkx::TimerDone2( spawnArgs, "attack_dmg", now, true );
	if ( !first ) {
		if ( !jkx::TimerDone2( spawnArgs, "attack_dmg2", now, true ) ||
			 !jkx::BeastSecondContactJK3SP( Wampa( ), [ this ]( const char *pose ) {
				 return Playing( pose );
			 } ) ) {
			return;
		}
	}
	idActor *held = HeldVictimJK3( );
	if ( Wampa( ) ) {
		if ( Playing( "BOTH_ATTACK1" ) || Playing( "BOTH_ATTACK2" ) ) {
			Strike( first ? "*r_hand" : "*l_hand", false, false, false );
			if ( first ) {
				spawnArgs.SetInt( "attack_dmg2", now + 100 );
			}
		} else if ( Playing( "BOTH_ATTACK3" ) ) {
			Strike( "*l_hand", false, false, false, true );
		}
	} else if ( Playing( "BOTH_MELEE1" ) ) {
		Strike( "*l_hand", false, true, false );
	} else if ( Playing( "BOTH_MELEE2" ) ) {
		Strike( "*head_mouth", false, false, true );
		if ( first ) {
			spawnArgs.SetInt( "attack_dmg2", now + 450 );
		}
	} else if ( grab ) {
		Strike( "*r_hand", true, false, false );
	} else if ( held && Playing( "BOTH_ATTACK1" ) ) {
		const bool kill = FastKill( *held );
		held->Damage( this, this, vec3_origin, kill ? "damage_beast_crush" : "damage_beast_melee_sp",
					  kill		  ? held->health + 1000
					  : Mutant( ) ? Roll( 55, 70 )
								  : Roll( 25, 40 ),
					  INVALID_JOINT );
		if ( held->health <= 0 ) {
			if ( jkx::BeastFullCutJK3SP( false, cvarSystem->GetCVarInteger( "g_dismemberment" ) ) ) {
				SeverVictim( *held, jkx::HL_HEAD );
			}
			jkx::MonsterPoseJK3( *held, "BOTH_SWIM_IDLE1" );
		}
		BeastImpact( spawnArgs, *held, "snd_chomp" );
	} else if ( held && Playing( "BOTH_ATTACK3" ) ) {
		if ( !first ) {
			BeastImpact( spawnArgs, *held, "snd_chomp" );
		}
		const bool cut = jkx::RancorSwallowCutJK3SP( first, held->health );
		if ( cut ) {
			SeverVictim( *held, jkx::HL_WAIST );
			held->Damage( this, this, vec3_origin, "damage_beast_crush", held->health + 1000, INVALID_JOINT );
			jkx::MonsterPoseJK3( *held, "BOTH_SWIM_IDLE1" );
		}
		if ( first ) {
			BeastImpact( spawnArgs, *held, "snd_swipe" );
			spawnArgs.SetInt( "attack_dmg2", now + 1350 );
		}
		// Both lethal contacts post EV_JUMP on the victim. CG_EntityEvent
		// resolves *jump1 from that actor's bank, even after the death pose.
		if ( cut ) {
			jkx::PlayAnimationVoice( *held, "snd_jk3frame_0_jump1", 0 );
		}
		if ( !first ) {
			CaptureVictimJK3( *held, "*head_mouth" );
			spawnArgs.SetInt( "clearGrabbed", now + 2600 );
		}
	}
}

void jkxBeast::Breath( ) {
	idVec3 point;
	idMat3 axis;
	if ( !jkx::MonsterJointJK3( *this, "*head_mouth", point, axis ) ) {
		return;
	}
	const int	 damage	   = Roll( 10, 15 );
	const idVec3 direction = -axis[ 2 ];
	trace_t		 trace;
	gameLocal.TraceBounds( this, trace, point, point + direction * 512, idBounds( vec3_origin ).Expand( 4 ),
						   MASK_SHOT_BOUNDINGBOX, this );
	if ( trace.fraction < 1 ) {
		idEntity *hit = gameLocal.GetTraceEntity( trace );
		if ( hit && hit->fl.takedamage && hit->IsType( idActor::Type ) ) {
			hit->Damage( this, this, direction, "damage_beast_breath", damage * 2, INVALID_JOINT );
		}
		gameLocal.RadiusDamage( trace.endpos, this, this, this, this, "damage_beast_splash", damage );
	}
}

void jkxBeast::Attack( const idVec3 &offset, bool charge, float brushRange ) {
	const int now = gameLocal.time;
	if ( !jkx::BeastAttackReadyJK3SP( spawnArgs, now ) ||
		 ( !Wampa( ) && !jkx::TimerDone( spawnArgs, "attackDebounce", now ) ) ) {
		return;
	}
	const bool brush = brushRange >= 0;
	// Rancor_AttackBBrush uses contact distance for attack selection,
	// but the actual center height chooses the reach animation.
	const float distance = brush ? brushRange : offset.Length( );
	const float scale	 = spawnArgs.GetFloat( "beast_scale", "1" );
	const int	band	 = jkx::BeastHeightBandJK3( offset.z, scale );
	const char *pose;
	int			delay;
	bool		leap	 = false;
	bool		breath	 = false;
	bool		debounce = charge;
	if ( Wampa( ) ) {
		if ( !Roll( 0, 3 ) && !charge ) {
			pose  = "BOTH_ATTACK1";
			delay = 750;
		} else if ( charge || ( distance > 270 && distance < 430 && !Roll( 0, 1 ) ) ) {
			pose  = "BOTH_ATTACK2";
			delay = 500;
			leap  = true;
		} else {
			pose  = distance < 100 ? "BOTH_HOLD_START" : "BOTH_ATTACK3";
			delay = 250;
		}
		spawnArgs.Delete( "runfar" );
		spawnArgs.Delete( "runclose" );
		spawnArgs.Delete( "walk" );
	} else if ( charge ) {
		if ( !Roll( 0, 3 ) ) {
			pose  = "BOTH_ATTACK5";
			delay = 1250;
		} else if ( Mutant( ) ) {
			pose   = band == 2 ? "BOTH_ATTACK7" : band == 1 ? "BOTH_ATTACK6" : "BOTH_ATTACK4";
			delay  = 0;
			breath = true;
		} else {
			pose  = "BOTH_MELEE2";
			delay = 1250;
			leap  = true;
		}
	} else if ( !Roll( 0, 1 ) ) {
		pose  = "BOTH_MELEE1";
		delay = 900;
	} else if ( Mutant( ) || distance >= physicsObj.GetBounds( )[ 1 ].x + 128 * scale - 64 ) {
		pose	 = band == 2 ? "BOTH_ATTACK11" : band == 1 ? "BOTH_ATTACK10" : "BOTH_ATTACK2";
		delay	 = 800;
		debounce = true;
	} else {
		// Too close for the low grab. Make space and choose again.
		spawnArgs.SetInt( "beastBackStep", now + 100 );
		return;
	}
	int length = Play( pose );
	if ( Playing( "BOTH_HOLD_START" ) ) {
		length += 200;
		spawnArgs.SetInt( "beastPoseEnd", now + length );
	}
	spawnArgs.SetVector( "lastBeastHand", jkx::OutcastActorOrigin( *this ) );
	if ( leap ) {
		idVec3 velocity = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( ) * ( distance * 1.5f );
		velocity.z		= 150;
		physicsObj.SetLinearVelocity( velocity );
	}
	if ( breath ) {
		spawnArgs.SetInt( "breathAttack", now + length - 500 );
		StartSound( "snd_breath_start", SND_CHANNEL_WEAPON, 0, false, NULL );
		StartSound( "snd_breath_loop", SND_CHANNEL_BODY, 0, false, NULL );
		spawnArgs.SetInt( "breathEffectEnd", now + length - 500 );
		spawnArgs.Delete( "beastBreathFX" );
		BreathEffect( );
	} else {
		spawnArgs.SetInt( "attack_dmg", now + delay );
	}
	// Even a brush grab rolls the player delay. AttackBrush then removes it.
	if ( !Wampa( ) && debounce && enemy.ent && enemy.ent->IsType( idPlayer::Type ) ) {
		spawnArgs.SetInt( "attackDebounce", now + length + Roll( 2000, jkx::RancorDelayMaxJK3SP( Skill( ) ) ) );
	}
	spawnArgs.SetInt( "attacking", now + length + int( jk2::RandomFloat( gameLocal.random, 0, 200 ) ) );
}

bool jkxBeast::AttackBrush( idEntity &obstacle ) {
	const int now = gameLocal.time;
	if ( !jkx::TimerDone( spawnArgs, "blockedEntityIgnore", now ) ) {
		return false;
	}
	spawnArgs.SetInt( "beastObstacle", gameLocal.GetSpawnId( &obstacle ) );
	const idBounds bounds = obstacle.GetPhysics( )->GetAbsBounds( );
	const idVec3   size	  = bounds[ 1 ] - bounds[ 0 ];
	// Follow an authored pivot if the brush moves. Originless brushes use
	// their current world bounds instead.
	idVec3 center = obstacle.spawnArgs.GetVector( "origin" ) == vec3_origin ? bounds.GetCenter( )
																			: obstacle.GetPhysics( )->GetOrigin( );
	const idVec3 offset = center - jkx::OutcastActorOrigin( *this );
	idVec3		 dir	= offset;
	dir.z				= 0;
	const float gap		= dir.Normalize( ) - physicsObj.GetBounds( )[ 1 ].x - ( size.x + size.y ) * 0.25f;
	// Ground steering ignores height, but the strike still uses the original vertical offset.
	center.z = physicsObj.GetOrigin( ).z;
	TurnToward( center );
	float range = 0;
	if ( gap >= 128 * spawnArgs.GetFloat( "beast_scale", "1" ) ) {
		// Irregular obstacles can extend well beyond their estimated width.
		trace_t		 check;
		const idVec3 start = physicsObj.GetOrigin( );
		gameLocal.TraceBounds( this, check, start, start + dir * 64, physicsObj.GetBounds( ), physicsObj.GetClipMask( ),
							   this );
		// Native swept traces have no separate startsolid flag. A position
		// test with the same hull detects penetration without losing flush hits.
		trace_t					 overlap;
		const bool				 solid = gameLocal.TraceBounds( this, overlap, start, start, physicsObj.GetBounds( ),
																physicsObj.GetClipMask( ), this );
		const jkx::rancorProbe_t probe = jkx::RancorProbeJK3SP(
			solid, check.fraction, check.fraction < 1 && gameLocal.GetTraceEntity( check ) == &obstacle );
		if ( probe == jkx::rancorProbe_t::ABANDON ) {
			spawnArgs.Delete( "beastObstacle" );
			return false;
		}
		range = 64 * check.fraction;
		if ( probe == jkx::rancorProbe_t::SEEK ) {
			move.fl.idealRunning = true;
			MoveTo( center, 8 );
			return true;
		}
	}
	Attack( offset, false, range );
	spawnArgs.Delete( "attackDebounce" );
	enemy.lastVisibleTime = now;
	return true;
}

void jkxBeast::Pursue( const idVec3 &offset, bool visible ) {
	const int	 now   = gameLocal.time;
	const idVec3 start = physicsObj.GetOrigin( );
	const idVec3 goal  = enemy.ent->GetPhysics( )->GetOrigin( );
	if ( Wampa( ) ) {
		if ( jkx::TimerDone( spawnArgs, "runfar", now ) && jkx::TimerDone( spawnArgs, "runclose", now ) &&
			 jkx::TimerDone( spawnArgs, "walk", now ) ) {
			const int speed = spawnArgs.GetInt( "run_speed", "200" );
			const int pace	= jkx::WampaPaceJK3( false, visible, offset.Length( ), speed );
			if ( pace == 1 ) {
				spawnArgs.SetInt( "run_speed", 300 );
				spawnArgs.SetInt( "runfar", now + Roll( 4000, 8000 ) );
			} else if ( pace == 2 ) {
				spawnArgs.SetInt( "run_speed", 200 );
				spawnArgs.SetInt( "runclose", now + Roll( 5000, 10000 ) );
			} else if ( pace == 3 ) {
				spawnArgs.SetInt( "run_speed", 200 );
				spawnArgs.SetInt( "walk", now + Roll( 6000, 12000 ) );
			}
		}
		move.fl.idealRunning = jkx::TimerDone( spawnArgs, "walk", now );
		if ( !MoveToEnemy( ) ) {
			MoveTo( goal, 8 );
		}
		return;
	}
	move.fl.idealRunning = true;
	trace_t check;
	gameLocal.TraceBounds( this, check, start, goal, physicsObj.GetBounds( ),
						   physicsObj.GetClipMask( ) | CONTENTS_MONSTERCLIP, this );
	if ( !check.fraction && ( check.c.contents & CONTENTS_MONSTERCLIP ) ) {
		gameLocal.TraceBounds( this, check, start, goal, physicsObj.GetBounds( ),
							   physicsObj.GetClipMask( ) & ~CONTENTS_MONSTERCLIP, this );
	}
	idEntity *hit = check.fraction < 1 ? gameLocal.GetTraceEntity( check ) : NULL;
	const bool infighting = !idStr::Icmp( enemy.ent->spawnArgs.GetString( "npc_class" ), "rancor" );
	if ( !infighting && hit && hit != enemy.ent.GetEntity( ) && hit->IsType( idActor::Type ) &&
		 ValidOpponentSP( hit ) && !Roll( 0, 9 ) && SetEnemy( hit ) ) {
		spawnArgs.Delete( "beastObstacle" );
		spawnArgs.Delete( "beastSniff" );
		spawnArgs.SetInt( "lookForNewEnemy", now + Roll( 2000, 5000 ) );
		return;
	}
	if ( !infighting && Breakable( hit, *this ) && AttackBrush( *hit ) ) {
		return;
	}
	spawnArgs.Delete( "beastObstacle" );
	if ( MoveToEnemy( ) ) {
		return;
	}
	// A rancor can make progress even without an AAS route for its hull.
	if ( check.fraction >= 0.25f || hit == enemy.ent.GetEntity( ) || Breakable( hit, *this ) ) {
		MoveTo( goal, 8 );
	} else if ( SharesPVS( *enemy.ent.GetEntity( ) ) ) {
		const bool close = offset.ToVec2( ).Length( ) <
						   physicsObj.GetBounds( )[ 1 ].x + 128 * spawnArgs.GetFloat( "beast_scale", "1" );
		if ( !close ) {
			MoveTo( goal, 8 );
		}
		if ( !jkx::TimerDone( spawnArgs, "frustrationAttack", now ) ) {
			return;
		}
		Attack( offset, enemy.ent->health > 0 && ( !close || !Roll( 0, 5 ) ) && Roll( 0, 1 ) );
		spawnArgs.SetInt( "frustrationAttack", now + ( close ? Roll( 2000, 5000 ) : Roll( 5000, 15000 ) ) );
	}
}

void jkxBeast::ApplyScriptMoveSpeed( idVec3 &delta ) const {
	if ( aifl.scripted || !CanMove( ) || CinematicOwnsBehavior( ) ) {
		jkxNPC::ApplyScriptMoveSpeed( delta );
		return;
	}
	const bool back = spawnArgs.GetInt( "beastBackStep" ) > gameLocal.time;
	if ( back || move.fl.moving ) {
		idVec3 direction = back ? -viewAxis[ 0 ] : move.seekPos - physicsObj.GetOrigin( );
		direction.z		 = 0;
		direction.Normalize( );
		delta = direction * ( spawnArgs.GetFloat( !back && move.fl.idealRunning ? "run_speed" : "walk_speed" ) *
							  MS2SEC( gameLocal.msec ) );
	}
}

void jkxBeast::Patrol( ) {
	const int now = gameLocal.time;
	if ( jkx::TimerDone( spawnArgs, "idlenoise", now ) ) {
		StartSound( Wampa( ) ? "snd_anger3" : va( "snd_snort%d", Roll( 1, 4 ) ), SND_CHANNEL_VOICE, 0, false, NULL );
		if ( !Wampa( ) ) {
			jkx::AddAlertEvent( *this, jkx::OutcastActorOrigin( *this ), 384, jkx::alertLevel_t::DANGER,
								jkx::alertType_t::SOUND );
		}
		spawnArgs.SetInt( "idlenoise", now + Roll( 2000, 4000 ) );
	}
	if ( combat.fl.ignoreEnemies || !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
		return;
	}
	move.fl.idealRunning = !Wampa( );
	CheckEnemySP( );
	if ( !enemy.ent && Mutant( ) && spawnArgs.GetInt( "beastRoar" ) ) {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player && player->health > 0 ) {
			SetEnemy( player );
		}
	}
	if ( enemy.ent ) {
		spawnArgs.Delete( "beastSniff" );
		Roar( );
		spawnArgs.SetInt( "lookForNewEnemy", now + Roll( 5000, 15000 ) );
	}
}

void jkxBeast::Combat( ) {
	const int  now	 = gameLocal.time;
	const bool wampa = Wampa( );
	if ( jkx::TimerDone( spawnArgs, "angrynoise", now ) ) {
		StartSound( va( "snd_anger%d", Roll( 1, wampa ? 2 : 3 ) ), SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "angrynoise", now + Roll( 5000, 10000 ) );
	} else if ( !wampa ) {
		jkx::AddAlertEvent( *this, jkx::OutcastActorOrigin( *this ), 512, jkx::alertLevel_t::DANGER_GREAT,
							jkx::alertType_t::SOUND );
	}
	const char *kind	   = wampa ? "wampa" : "rancor";
	const bool	infighting = enemy.ent && !idStr::Icmp( enemy.ent->spawnArgs.GetString( "npc_class" ), kind );
	if ( !wampa && !infighting && spawnArgs.FindKey( "beastObstacle" ) ) {
		idEntityPtr<idEntity> obstacle;
		if ( obstacle.SetSpawnId( spawnArgs.GetInt( "beastObstacle" ) ) && AttackBrush( *obstacle.GetEntity( ) ) ) {
			return;
		}
	}
	if ( !infighting && !ValidOpponentSP( GetEnemy( ) ) ) {
		spawnArgs.Delete( "lookForNewEnemy" );
		if ( !enemy.ent ||
			 jkx::BeastLostEnemyJK3( now, enemy.ent->spawnArgs.GetInt( "deathTime" ), Roll( 10000, 15000 ) ) ||
			 ( !wampa && ( spawnArgs.GetInt( "spawnflags" ) & 2 ) ) ) {
			// A mutant returns to the player when no other prey remains.
			idPlayer *player = Mutant( ) ? gameLocal.GetLocalPlayer( ) : NULL;
			const bool changed = player != enemy.ent.GetEntity( );
			if ( !player || player->health <= 0 || !SetEnemy( player ) ) {
				ClearEnemy( true );
				Patrol( );
				return;
			}
			if ( changed ) {
				spawnArgs.Delete( "beastSniff" );
			}
		}
	}
	if ( infighting ) {
		if ( jkx::TimerDone( spawnArgs, wampa ? "wampaInfight" : "rancorInfight", now ) ) {
			CheckEnemySP( );
		}
	} else if ( jkx::TimerDone( spawnArgs, "lookForNewEnemy", now ) ) {
		idEntity  *other   = NearestVisibleEnemy( );
		const bool changed = other && other != enemy.ent.GetEntity( ) && SetEnemy( other );
		if ( changed ) {
			spawnArgs.Delete( "beastSniff" );
		}
		spawnArgs.SetInt( "lookForNewEnemy", now + ( changed ? Roll( 5000, 15000 ) : Roll( 2000, 5000 ) ) );
	}
	if ( !enemy.ent ) {
		return;
	}
	const idVec3 goal	 = enemy.ent->GetPhysics( )->GetOrigin( );
	const idVec3 offset	 = goal - physicsObj.GetOrigin( );
	const bool	 visible = CanSee( enemy.ent, false );
	TurnToward( goal );
	if ( !visible ) {
		if ( wampa && !Roll( 0, 10 ) && Roar( ) ) {
			return;
		}
		Pursue( offset, false );
		if ( !wampa && !move.fl.moving && jkx::TimerDone( spawnArgs, "attacking", now ) &&
			 now > enemy.lastVisibleTime + 5000 && jkx::TimerDone( spawnArgs, "confusionDebounce", now ) &&
			 !Roll( 0, 20 ) ) {
			const int duration = Play( Roll( 0, 1 ) ? "BOTH_GUARD_IDLE1" : "BOTH_GUARD_LOOKAROUND1" );
			spawnArgs.SetInt( "confusionTime", now + duration );
			spawnArgs.SetInt( "confusionDebounce", now + duration + Roll( 4000, 8000 ) );
		}
		return;
	}
	const float scale	 = spawnArgs.GetFloat( "beast_scale", "1" );
	const float distance = offset.Length( );
	const bool	advance	 = distance > physicsObj.GetBounds( )[ 1 ].x + ( wampa ? 48 : 128 * scale );
	const float cone	 = wampa ? 20 : 30;
	const bool charge = advance && enemy.ent->health > 0 && ( !Mutant( ) || enemy.ent->IsType( idActor::Type ) ) &&
						jkx::BeastChargeRangeJK3( wampa, distance, scale ) &&
						idMath::Fabs( idMath::AngleNormalize180( offset.ToYaw( ) - viewAxis[ 0 ].ToYaw( ) ) ) <= cone &&
						idMath::Fabs( idMath::AngleNormalize180( offset.ToPitch( ) ) ) <= cone &&
						!Roll( 0, wampa		  ? 6
								  : Mutant( ) ? 5 - Skill( )
											  : 9 );
	if ( advance && !charge ) {
		Pursue( offset, true );
	} else if ( !wampa || Roll( 0, 15 ) || !Roar( ) ) {
		Attack( offset, charge );
	}
}

stateResult_t jkxBeast::State_Beast( const stateParms_t &parms ) {
	if ( !AcademyBehavior( ) || aifl.scripted || CinematicOwnsBehavior( ) || ForcedMarch( ) ) {
		return State_DefaultCombat( parms );
	}
	const int now = gameLocal.time;
	if ( health <= 0 || IsFrozenSolid( ) || now < spawnArgs.GetInt( "beastThink" ) ) {
		return SRESULT_WAIT;
	}
	move.fl.allowAnimMove = true;
	spawnArgs.SetInt( "beastThink", now + 100 );
	if ( !Wampa( ) ) {
		jkx::AddAlertEvent( *this, jkx::OutcastActorOrigin( *this ), 1024, jkx::alertLevel_t::DANGER_GREAT,
							jkx::alertType_t::SIGHT, false, 50 );
		UpdateRancorObstacle( *this, now );
	}
	if ( !jkx::TimerDone( spawnArgs, "breathAttack", now ) ) {
		Breath( );
		return SRESULT_WAIT;
	}
	// NPC_BSWampa_Default always returns after the grab attempt, including
	// the frame which starts HOLD_END or HOLD_MISS.
	const bool tryingGrab = Wampa( ) && Playing( "BOTH_HOLD_START" );
	CheckContacts( );
	if ( tryingGrab ) {
		return SRESULT_WAIT;
	}
	idActor *held = HeldVictimJK3( );
	if ( held ) {
		HandleVictim( *held );
		return SRESULT_WAIT;
	}
	if ( !jkx::TimerDone( spawnArgs, "rageTime", now ) ) {
		if ( !Wampa( ) ) {
			jkx::AddAlertEvent( *this, jkx::OutcastActorOrigin( *this ), 1024, jkx::alertLevel_t::DANGER_GREAT,
								jkx::alertType_t::SOUND );
		}
		if ( enemy.ent ) {
			TurnToward( enemy.ent->GetPhysics( )->GetOrigin( ) );
		}
		return SRESULT_WAIT;
	}
	if ( !jkx::TimerDone( spawnArgs, "takingPain", now ) || !jkx::TimerDone( spawnArgs, "confusionTime", now ) ) {
		return SRESULT_WAIT;
	}
	// Both SP beasts redirect threatened civilians before attack continuation.
	// Even a Wampa defers to the more frightening Rancor. MP omits this.
	if ( enemy.ent && enemy.ent->IsType( jkxNPC::Type ) ) {
		jkxNPC	   &prey   = *static_cast<jkxNPC *>( enemy.ent.GetEntity( ) );
		const char *kind   = prey.spawnArgs.GetString( "npc_class" );
		idEntity   *danger = prey.GetEnemy( );
		if ( ( !idStr::Icmp( kind, "jawa" ) || !idStr::Icmp( kind, "ugnaught" ) ) && danger != this &&
			 ( !danger || idStr::Icmp( danger->spawnArgs.GetString( "npc_class" ), "rancor" ) ) ) {
			prey.SetEnemy( this );
		}
	}
	if ( !jkx::TimerDone( spawnArgs, "attacking", now ) ) {
		if ( enemy.ent ) {
			const idVec3 goal = enemy.ent->GetPhysics( )->GetOrigin( );
			TurnToward( goal );
			const idVec3 offset = goal - physicsObj.GetOrigin( );
			if ( Wampa( ) && Playing( "BOTH_ATTACK1" ) && offset.Length( ) > physicsObj.GetBounds( )[ 1 ].x + 48 ) {
				Pursue( offset, true );
			}
		}
		return SRESULT_WAIT;
	}
	if ( enemy.ent ) {
		Combat( );
	} else {
		Patrol( );
	}
	if ( now >= spawnArgs.GetInt( "beastPoseEnd" ) ) {
		spawnArgs.Delete( "beastPose" );
		// PM_Footsteps selects gait from runSpeed. The Rancor only walks.
		const bool	running = Wampa( ) && move.fl.idealRunning;
		const bool	fast	= spawnArgs.GetInt( "run_speed" ) == 300;
		const char *gait	= jkx::RancorGaitJK3SP( move.fl.moving, spawnArgs.GetInt( "beastBackStep" ) > now );
		if ( Wampa( ) ) {
			gait = !move.fl.moving ? "idle"
				   : running	   ? ( fast ? "BOTH_RUN1" : "BOTH_RUN2" )
				   : health <= 50  ? "BOTH_WALK2"
								   : "BOTH_WALK1";
		}
		const int anim = animator.GetAnim( gait );
		if ( move.fl.moving && running ) {
			const int prior = animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( );
			if ( prior && prior == animator.GetAnim( fast ? "BOTH_RUN2" : "BOTH_RUN1" ) ) {
				const char *transition = fast ? "BOTH_RUN2TORUN1" : "BOTH_RUN1TORUN2";
				const int	clip	   = animator.GetAnim( transition );
				if ( clip ) {
					animator.PlayAnim( ANIMCHANNEL_ALL, clip, now, 0 );
					spawnArgs.SetInt( "beastPoseEnd", now + animator.AnimLength( clip ) );
					return SRESULT_WAIT;
				}
			}
		}
		if ( anim && animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != anim ) {
			animator.CycleAnim( ANIMCHANNEL_ALL, anim, now, 80 );
		}
	}
	return SRESULT_WAIT;
}

// AI_Rancor starts the mouth effect with the attack. Its repeat clock
// belongs to the effect scheduler, independently of the 100 ms damage tick.
void jkxBeast::BreathEffect( ) {
	if ( !jkx::BoltPulseJK3SP( spawnArgs, "breathEffectEnd", "beastBreathFX", 280 ) ||
		 !*spawnArgs.GetString( "fx_breath" ) ) {
		return;
	}
	idVec3 origin;
	idMat3 axis;
	if ( jkx::MonsterJointJK3( *this, "*head_mouth", origin, axis ) ) {
		PlayEffect( "fx_breath", origin, axis, false );
	}
}

void jkxBeast::Think( ) {
	if ( !breathInitialized ) {
		// FX_Read resets the pulse phase. Do not shift the gameplay deadline.
		jkx::RestoreBoltLoopJK3SP( spawnArgs, "breathEffectEnd", "beastBreathFX" );
		breathInitialized = true;
	}
	if ( spawnArgs.FindKey( "breathAttack" ) && ( health <= 0 || aifl.scripted || CinematicOwnsBehavior( ) ||
												  jkx::TimerDone( spawnArgs, "breathAttack", gameLocal.time ) ) ) {
		jkx::StopBoltLoopJK3SP( spawnArgs, "breathEffectEnd", "beastBreathFX" );
		StopSound( SND_CHANNEL_BODY, false );
		spawnArgs.Delete( "breathAttack" );
	}
	if ( spawnArgs.FindKey( "breathEffectEnd" ) ) {
		BreathEffect( );
	}
	jkxNPC::Think( );
}

bool jkxBeast::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !AcademyBehavior( ) ) {
		return jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	}
	const int  now	 = gameLocal.time;
	const bool wampa = Wampa( );
	const bool held	 = HeldVictimJK3( ) != NULL && !spawnArgs.FindKey( "clearGrabbed" );
	if ( jkx::BeastIgnorePainJK3SP( wampa, spawnArgs, !jkx::TimerDone( spawnArgs, "breathAttack", now ) ) ) {
		return false;
	}
	spawnArgs.Delete( "confusionTime" );
	if ( wampa && held ) {
		spawnArgs.SetInt( "takingPain", now + Play( "BOTH_STAND2TO1" ) );
		spawnArgs.SetInt( "attacking", 0 );
		return true;
	}
	const char *kind = spawnArgs.GetString( "npc_class" );
	const bool	same = attacker && !idStr::Icmp( kind, attacker->spawnArgs.GetString( "npc_class" ) );
	if ( !HeldVictimJK3( ) && attacker && attacker != this && attacker != enemy.ent.GetEntity( ) &&
		 attacker->health > 0 && attacker->IsType( idActor::Type ) && !attacker->fl.notarget &&
		 ( ( attacker->IsType( idPlayer::Type ) && !Roll( 0, 3 ) ) || !enemy.ent || enemy.ent->health <= 0 ||
		   !idStr::Icmp( kind, enemy.ent->spawnArgs.GetString( "npc_class" ) ) ||
		   ( !Roll( 0, 4 ) &&
			 ( attacker->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( ) <
				 ( enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( ) ) ) ) {
		if ( jkx::BeastResetSniffOnPainJK3SP( wampa, SetEnemy( attacker ) ) ) {
			spawnArgs.Delete( "beastSniff" );
		}
		spawnArgs.SetInt( "lookForNewEnemy", now + Roll( 5000, 15000 ) );
		if ( same ) {
			spawnArgs.SetInt( wampa ? "wampaInfight" : "rancorInfight", now + Roll( 2000, 5000 ) );
		}
	}
	if ( ( !same && !( held && !Roll( 0, 4 ) ) && Roll( 0, wampa ? 100 : 200 ) >= damage ) ||
		 !jkx::TimerDone( spawnArgs, "rageTime", now ) || !jkx::TimerDone( spawnArgs, "takingPain", now ) ) {
		return false;
	}
	if ( Roar( ) ) {
		return true;
	}
	const bool locked = wampa ? Playing( "BOTH_ATTACK1" ) || Playing( "BOTH_ATTACK2" ) || Playing( "BOTH_ATTACK3" )
							  : Playing( "BOTH_MELEE1" ) || Playing( "BOTH_MELEE2" ) || Playing( "BOTH_ATTACK2" ) ||
									Playing( "BOTH_ATTACK10" ) || Playing( "BOTH_ATTACK11" );
	// Near death only another beast of the same kind can force a flinch.
	// Raven left the victim-only bite interruption guard disabled.
	if ( !jkx::BeastCanFlinchJK3( health, same ) || ( locked && now < spawnArgs.GetInt( "beastPoseEnd" ) ) ) {
		return false;
	}
	spawnArgs.Delete( "attacking" );
	spawnArgs.Delete( "attack_dmg" );
	spawnArgs.Delete( "attack_dmg2" );
	if ( spawnArgs.FindKey( "lastPathYaw" ) ) {
		move.current_yaw = spawnArgs.GetFloat( "lastPathYaw" );
		move.ideal_yaw	 = move.current_yaw;
		move.turnVel	 = 0;
		viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	}
	const bool second	= jkx::BeastSecondPainJK3SP( wampa, held, wampa ? Roll( 0, 1 ) : 0 );
	const int  duration = Play( second ? "BOTH_PAIN2" : "BOTH_PAIN1" );
	spawnArgs.SetInt( "takingPain", now + duration + Roll( 0, 500 * ( 2 - Skill( ) ) ) );
	if ( wampa ) {
		// TIMER_Set( -level.time ) leaves the key present until the next attack.
		spawnArgs.SetInt( "attacking", 0 );
		spawnArgs.Delete( "runfar" );
		spawnArgs.Delete( "runclose" );
		spawnArgs.Delete( "walk" );
	}
	PlayPainSound( damage );
	return true;
}

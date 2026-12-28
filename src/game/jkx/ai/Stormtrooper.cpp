// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../gamesys/Timer.h"
#include "../../ai/AI_Manager.h"
#include "Stormtrooper.h"
#include "../jk3sp/ai/WaypointPolicy.h"
#include "StormtrooperTactics.h"
#include "AlertEvents.h"
#include "SightGrid.h"
#include "Waypoints.h"
#include "../movement/HullClearance.inl"
#include "../OutcastRandom.h"
#include "../weapon/WeaponFire.h"
#include "../weapon/SaberBlade.h"
#include "../jk3sp/ai/Infantry.h"
#include "../jk3sp/ai/Specialist.h"
#include "../jk3sp/ai/Spotlight.h"
#include "../sp/ai/Marksman.h"
#include "Investigation.inl"

static const idEventDef AI_BobaRespawn( "<bobaRespawn>" );
CLASS_DECLARATION( jkxNPC, jkxStormtrooper )
EVENT( AI_BobaRespawn, jkxStormtrooper::Event_BobaRespawn )
END_CLASS

CLASS_STATES_DECLARATION( jkxStormtrooper )
STATE( "State_Combat", jkxStormtrooper::State_Trooper )
STATE( "SpecialistReaction", jkxStormtrooper::State_Reaction )
STATE( "Torso_Flame", jkxStormtrooper::State_BobaFlame )
STATE( "Torso_Idle", jkxStormtrooper::State_PatrolTorso )
STATE( "Legs_Idle", jkxStormtrooper::State_PatrolLegs )
STATE( "Legs_JetPack", jkxStormtrooper::State_JetPack )
END_CLASS_STATES

bool jkxStormtrooper::OfficerPatrolPose( ) const {
	const char *kind = spawnArgs.GetString( "npc_class" );
	return ( !idStr::Icmp( kind, "imperial" ) || !idStr::Icmp( kind, "impworker" ) ) && !enemy.ent && health > 0 &&
		   !aifl.action && !move.fl.crouching && !cinematic && !gameLocal.inCinematic &&
		   !spawnArgs.GetBool( "force_fire" ) && !spawnArgs.GetBool( "weapon_none" ) &&
		   ( !aifl.scripted || move.goalEntity );
}

// Only idle channels take posture requests. A firing torso returns to the
// held final frame without starting a second descent.
static bool TroopPosture( idAnimator &animator, const idDict &args, int channel ) {
	const int start = args.GetInt( "troopPostureTime" );
	if ( !start ) {
		return false;
	}
	const bool down = args.GetBool( "troopKneel" );
	const int  clip = animator.GetAnim( down ? "BOTH_STAND_TO_KNEEL" : "BOTH_KNEEL_TO_STAND" );
	if ( !clip ) {
		return false;
	}
	const idAnim *anim = animator.GetAnim( clip );
	if ( gameLocal.time - start >= anim->Length( ) ) {
		if ( !down ) {
			return false;
		}
		const int		   last	 = anim->NumFrames( ) - 1;
		const frameBlend_t frame = { 0, last, last, 1.0f, 0.0f };
		animator.SetFrame( channel, clip, frame );
	} else if ( animator.CurrentAnim( channel )->AnimNum( ) != clip ) {
		animator.PlayAnim( channel, clip, start, 0 );
	}
	return true;
}

stateResult_t jkxStormtrooper::State_PatrolTorso( const stateParms_t &parms ) {
	if ( legsAnim.GetStateThread( ).CurrentStateIs( "Legs_JetPack" ) && JetPackPoseJK3( ) &&
		 jkx::ForceJumpingAnim( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) ) ) {
		return SRESULT_WAIT;
	}
	if ( !move.fl.moving && TroopPosture( animator, spawnArgs, ANIMCHANNEL_TORSO ) ) {
		torsoAnim.idleAnim = false;
		return SRESULT_WAIT;
	}
	if ( OfficerPatrolPose( ) && !( move.fl.moving && move.fl.running ) ) {
		const int clip = GetAnim( ANIMCHANNEL_TORSO, "BOTH_STAND4" );
		if ( clip ) {
			if ( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != clip ) {
				PlayCycle( ANIMCHANNEL_TORSO, "BOTH_STAND4", parms.blendFrames );
			}
			return SRESULT_WAIT;
		}
	}
	return State_Torso_Idle( parms );
}

stateResult_t jkxStormtrooper::State_PatrolLegs( const stateParms_t &parms ) {
	if ( !move.fl.moving && TroopPosture( animator, spawnArgs, ANIMCHANNEL_LEGS ) ) {
		legsAnim.idleAnim = false;
		return SRESULT_WAIT;
	}
	if ( OfficerPatrolPose( ) && !move.fl.moving ) {
		const int clip = GetAnim( ANIMCHANNEL_LEGS, "BOTH_STAND4" );
		if ( clip ) {
			move.fl.allowAnimMove = false;
			if ( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != clip ) {
				PlayCycle( ANIMCHANNEL_LEGS, "BOTH_STAND4", parms.blendFrames );
			}
			return SRESULT_WAIT;
		}
	}
	return State_Legs_Idle( parms );
}

// NPC_BSST_Patrol holsters Imperial weapons. G_SetEnemy restores the weapon
// from inventory on acquisition. Scripted disarm and surrender remove it.
static void SaboteurSkin( idEntity &part, const idDeclSkin *cloak );

void jkxStormtrooper::UpdateWeaponPresentation( ) {
	const char *kind = spawnArgs.GetString( "npc_class" );
	if ( health > 0 && !IsHidden( ) && ( !idStr::Icmp( kind, "imperial" ) || !idStr::Icmp( kind, "impworker" ) ) ) {
		if ( spawnArgs.GetBool( "weapon_none" ) ) {
			spawnArgs.Delete( "weaponHolstered" );
		} else if ( ( enemy.ent && enemy.ent->health > 0 ) || spawnArgs.GetBool( "force_fire" ) ) {
			if ( spawnArgs.GetBool( "weaponHolstered" ) ) {
				const char *attack =
					spawnArgs.GetString( "weapon_attack", spawnArgs.FindKey( "def_attack_bryar" ) ? "bryar" : "e11" );
				if ( EnsureWeaponAttachment( attack ) ) {
					spawnArgs.Delete( "weaponHolstered" );
					if ( DebugActions( ) ) {
						gameLocal.Printf( "ST_DRAW actor=%s weapon=%s\n", GetName( ), attack );
					}
				}
			}
		} else if ( !spawnArgs.GetBool( "weaponHolstered" ) ) {
			for ( int i = 0; i < attachments.Num( ); ++i ) {
				idEntity *item = attachments[ i ].ent.GetEntity( );
				if ( item && item->GetBindMaster( ) == this && item->spawnArgs.GetBool( "weapon_attachment" ) &&
					 !item->IsHidden( ) ) {
					item->Hide( );
					spawnArgs.SetBool( "weaponHolstered", true );
					if ( DebugActions( ) ) {
						gameLocal.Printf( "ST_HOLSTER actor=%s attachment=%s\n", GetName( ), item->GetName( ) );
					}
				}
			}
		}
	}
	jkxNPC::UpdateWeaponPresentation( );
	// The rifle may attach after spawn or while already cloaked.
	if ( spawnArgs.GetBool( "saboteurCloaked" ) ) {
		for ( int i = 0; i < attachments.Num( ); ++i ) {
			idEntity *item = attachments[ i ].ent.GetEntity( );
			if ( item && item->GetBindMaster( ) == this && item->spawnArgs.GetBool( "weapon_attachment" ) &&
				 !item->spawnArgs.FindKey( "preCloakSkin" ) ) {
				SaboteurSkin( *item, GetSkin( ) );
			}
		}
	}
}

// Both campaign NPC_ST_Pain paths change posture before the common pain sequence.
bool jkxStormtrooper::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction,
							int location ) {
	if ( AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" ) ) {
		// NPC_Pain runs Fett's extra reaction after generic pain and its targets.
		const bool reacted = jkxNPC::Pain( inflictor, attacker, damage, direction, location );
		if ( health > 0 && !spawnArgs.GetBool( "ignore_pain" ) ) {
			BobaPain( );
		}
		return reacted;
	}
	// NPC_PainFunc assigns generic pain to Tuskens. The separate
	// NPC_Tusken_Pain callback in AI_Tusken.cpp was never registered.
	if ( ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) ||
		 ( AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "tusken" ) ) ) {
		return jkxNPC::Pain( inflictor, attacker, damage, direction, location );
	}
	if ( spawnArgs.GetBool( "saboteurCloaked" ) ) {
		SaboteurCloak( false );
	}
	jkx::TrooperPainPosture( spawnArgs, gameLocal.time );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "ST_PAIN t=%d actor=%s damage=%d stand=%d\n", gameLocal.time, GetName( ), damage,
						  spawnArgs.GetInt( "stand" ) );
	}
	const bool flinched = jkxNPC::Pain( inflictor, attacker, damage, direction, location );
	if ( damage == 0 && health > 0 ) {
		PlayCombatVoice( "pushed" );
	}
	return flinched;
}

// Friendly specialists still acquire enemies through the team-aware NPC scan.
// The trooper patrol's player scan is specific to enemy infantry.
static bool TrooperDispatch( const jkxStormtrooper &actor, bool forcedMarch ) {
	if ( forcedMarch ) {
		return false;
	}
	return actor.team == AITEAM_STROGG || ( !gameLocal.isMultiplayer && actor.GetGameTitle( ) == jkx::GAME_JK3 &&
											( jkx::FlightSpecialistJK3( actor.spawnArgs.GetString( "npc_class" ) ) ||
											  jkx::PreTeamWeaponJK3( jkxWeaponFire::Equipped( actor ) ) ) );
}

bool jkxStormtrooper::CheckActions( ) {
	if ( !TrooperDispatch( *this, ForcedMarch( ) ) || spawnArgs.GetBool( "force_fire" ) ) {
		return jkxNPC::CheckActions( );
	}
	if ( AcademyBehavior( ) && gameLocal.time < spawnArgs.GetInt( "hazardStunUntil" ) ) {
		return false;
	}
	if ( CheckPainActions( ) ) {
		return true;
	}
	// A staff strike starts from the ranged frame command. Keep that command
	// from replacing its own melee clip before StaffTrace reaches contact.
	if ( AcademyBehavior( ) && ( spawnArgs.FindKey( "staff_move" ) || spawnArgs.FindKey( "specialistClip" ) ) ) {
		return false;
	}
	if ( AcademyBehavior( ) || specialistShot ) {
		const char *attack = spawnArgs.GetString( "weapon_attack" );
		if ( attack[ 0 ] && gameLocal.time < spawnArgs.GetInt( va( "weapon_next_%s", attack ) ) ) {
			return false;
		}
	}
	const bool accepted =
		PerformAction( &actionRangedAttack, static_cast<checkAction_t>( &jkxStormtrooper::CheckAction_RangedAttack ),
					   &actionTimerRangedAttack );
	if ( accepted && spawnArgs.GetBool( "troopKneel" ) ) {
		const int clip = animator.GetAnim( "BOTH_KNEELATTACK" );
		if ( clip ) {
			actionAnimNum = clip;
		}
	}
	return accepted;
}

// Boba_FireDecide replaces ATTACK with ALT, unlike ordinary SCF_ALT_FIRE.
// Resolve the mode before NPC_CheckAttackScript consumes the primary bit.
bool jkxStormtrooper::SelectBobaAlternateJK3( ) {
	if ( !BobaReceiver( ) ) {
		return false;
	}
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	if ( weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER || weapon == jkx::weapon_t::WP_DISRUPTOR ) {
		SetAlternateFire( spawnArgs.GetInt( "bobaFireDelay" ) != 0 );
		spawnArgs.Delete( "bobaFireDelay" );
		spawnArgs.Delete( "bobaFireTarget" );
	} else if ( weapon == jkx::weapon_t::WP_BLASTER &&
				jkx::TimerDone( spawnArgs, "nextBlasterAltFireDecide", gameLocal.time ) ) {
		const int  now = gameLocal.time;
		const bool alt = DecisionDelay( 0, spawnArgs.GetInt( "bobaCount" ) * 2 + 3 ) > 2;
		if ( alt != spawnArgs.GetBool( "alt_fire" ) ) {
			SetAlternateFire( alt );
		}
		spawnArgs.SetInt( "nextBlasterAltFireDecide",
						  now + ( alt ? DecisionDelay( 3000, 8000 ) : DecisionDelay( 2000, 5000 ) ) );
	}
	return jkx::BobaAlternateCommandJK3( weapon, spawnArgs.GetBool( "alt_fire" ) );
}

// Raven's NPC_BSST_Attack tests the facing cone before tracing the shot.
// At close range even targets outside the forward cone can be fired on.
bool jkxStormtrooper::CheckAction_RangedAttack( rvAIAction *action, int animNum ) {
	if ( !TrooperDispatch( *this, ForcedMarch( ) ) || action != &actionRangedAttack ) {
		return jkxNPC::CheckAction_RangedAttack( action, animNum );
	}
	if ( !GetEnemy( ) || !GetEnemy( )->IsType( idActor::Type ) ) {
		return CanAimInfantryWeapon( ) && jkxNPC::CheckAction_RangedAttack( action, animNum );
	}
	if ( AcademyBehavior( ) && spawnArgs.GetInt( "jetPackTime" ) &&
		 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ) {
		return RocketFireJK3( *static_cast<idActor *>( GetEnemy( ) ) );
	}
	if ( AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) &&
		 !jkx::RocketShotSafe( jkxWeaponFire::Equipped( *this ), spawnArgs.GetBool( "alt_fire" ),
							   ( enemy.lastKnownPosition - physicsObj.GetOrigin( ) ).LengthSqr( ) ) ) {
		return false;
	}
	if ( specialistShot ) {
		// The specialist has already traced its own lane. Do not apply
		// the ordinary troop cone or squad cover-fire lottery a second time.
		return !spawnArgs.GetBool( "no_ranged_fire" ) && !ProtectedOpponent( GetEnemy( ) ) &&
			   jkx::TimerDone( spawnArgs, "attackDelay", gameLocal.time ) &&
			   gameLocal.time >= spawnArgs.GetInt( "shotTime" );
	}
	if ( BobaReceiver( ) ) {
		// Academy calls Boba_FireDecide even on the obstructed branch
		// of Jedi_Combat. Do not apply a second ST squad shot lottery.
		if ( spawnArgs.GetBool( "no_ranged_fire" ) || ProtectedOpponent( GetEnemy( ) ) ) {
			return false;
		}
		const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
		if ( weapon == jkx::weapon_t::WP_DISRUPTOR || weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER ) {
			const int now	 = gameLocal.time;
			const int target = gameLocal.GetSpawnId( GetEnemy( ) );
			const int delay	 = spawnArgs.GetInt( "bobaFireDelay" );
			if ( delay && target != spawnArgs.GetInt( "bobaFireTarget" ) ) {
				spawnArgs.Delete( "bobaFireDelay" );
				return false;
			}
			if ( delay ) {
				return now >= delay;
			}
			const int wait = DecisionDelay( 1000, weapon == jkx::weapon_t::WP_DISRUPTOR ? 4000 : 2000 );
			spawnArgs.SetInt( "nextAttackDelay", now + wait );
			if ( DecisionDelay( 0, 3 ) == 0 ) {
				spawnArgs.SetInt( "bobaFireDelay", now + DecisionDelay( 1000, 3000 ) );
				spawnArgs.SetInt( "bobaFireTarget", target );
				if ( DebugActions( ) ) {
					gameLocal.Printf( "JK3_BOBA_CHARGE actor=%s t=%d fire=%d\n", GetName( ), now,
									  spawnArgs.GetInt( "bobaFireDelay" ) );
				}
				return false;
			}
		}
		return weapon != jkx::weapon_t::WP_NONE;
	}
	const bool available = InfantryShotAvailable( *static_cast<idActor *>( GetEnemy( ) ) );
	if ( AcademyBehavior( ) && jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_NOGHRI_STICK ) {
		const int deadline = spawnArgs.GetInt( "noghriFireDelay" );
		if ( deadline ) {
			return gameLocal.time >= deadline && available;
		}
		// ST_Attack selects the close strike before PM_Weapon delays its release.
		if ( available &&
			 jkx::NoghriMelee( ( GetEnemy( )->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( ) ) ) {
			spawnArgs.SetInt( "noghriFireDelay", gameLocal.time + DecisionDelay( 1500, 2000 ) );
			spawnArgs.SetInt( "noghriTarget", gameLocal.GetSpawnId( GetEnemy( ) ) );
			return false;
		}
	}
	if ( !AcademyBehavior( ) || idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ||
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_ROCKET_LAUNCHER || spawnArgs.GetBool( "alt_fire" ) ) {
		return available;
	}
	if ( !available ) {
		spawnArgs.Delete( "rocketFireDelay" );
		return false;
	}
	const int now	= gameLocal.time;
	const int delay = spawnArgs.GetInt( "rocketFireDelay" );
	if ( delay ) {
		return now >= delay;
	}
	if ( !jkx::TimerDone( spawnArgs, "nextAttackDelay", now ) ) {
		return false;
	}
	if ( jkx::RocketHoming( true, DecisionDelay( 0, 6 ) ) ) {
		spawnArgs.SetInt( "rocketFireDelay", now + DecisionDelay( 1000, 3000 ) );
		spawnArgs.SetInt( "rocketTarget", gameLocal.GetSpawnId( GetEnemy( ) ) );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_ROCKET actor=%s lock=%d fire=%d\n", GetName( ), now,
							  spawnArgs.GetInt( "rocketFireDelay" ) );
		}
		return false;
	}
	return true;
}

// NPC_ST_InvestigateEvent first tries the alert position itself. Both games
// expand the hull from the waist. The SDK actor origin is at its feet.
bool jkxStormtrooper::InvestigationDestination( const idVec3 &position, idVec3 &goal ) {
	idVec3						   center = position;
	const jkx::investigationHull_t result = jkx::InvestigationHull( *this, center, goal );
	if ( result != jkx::investigationHull_t::Blocked ) {
		return result == jkx::investigationHull_t::Reachable;
	}

	// NPC_CollectCombatPoints skips marked INVESTIGATE and SQUAD points
	// for this query, despite the name of the INVESTIGATE flag.
	float bestDistance = Square( 512.0f );
	bool  found		   = false;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( !point->spawnArgs.GetBool( "combat_point" ) || ( point->spawnArgs.GetInt( "spawnflags" ) & ( 4 | 8 ) ) ) {
			continue;
		}
		const float distance = ( point->GetPhysics( )->GetOrigin( ) - position ).LengthSqr( );
		idVec3		destination;
		int			area;
		int			cost;
		if ( distance < bestDistance && RouteToFreePoint( *point, destination, area, cost ) ) {
			bestDistance = distance;
			goal		 = destination;
			found		 = true;
		}
	}
	return found;
}

static bool SpecialistDanger( const jkxStormtrooper &actor ) {
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( actor );
	if ( gameLocal.isMultiplayer || actor.spawnArgs.GetBool( "weapon_none" ) ||
		 ( actor.GetGameTitle( ) == jkx::GAME_JK3 &&
		   jkx::TroopEligible( weapon, actor.spawnArgs.GetBool( "no_groups" ) ) ) ) {
		return false;
	}
	return ( actor.GetGameTitle( ) == jkx::GAME_JK3 &&
			 jkx::TuskenPatrolJK3( weapon, actor.spawnArgs.GetBool( "alt_fire" ) ) ) ||
		   weapon == jkx::weapon_t::WP_THERMAL || weapon == jkx::weapon_t::WP_MELEE ||
		   ( ( weapon == jkx::weapon_t::WP_DISRUPTOR || weapon == jkx::weapon_t::WP_TUSKEN_RIFLE ) &&
			 actor.spawnArgs.GetBool( "alt_fire" ) );
}

bool jkxStormtrooper::CheckCombatDanger( ) {
	if ( gameLocal.isMultiplayer || !jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) ||
		 gameLocal.time < spawnArgs.GetInt( "dangerCheckTime" ) ) {
		return false;
	}
	spawnArgs.SetInt( "dangerCheckTime", gameLocal.time + 100 );
	return RespondToDanger( jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::DANGER ) );
}

// NPC_CheckForDanger consumes the decision even when NPC_StartFlee finds
// no escape. In particular an armed Outcast soldier may just stand fast.
bool jkxStormtrooper::RespondToDanger( const jkx::alertEvent_t *event ) {
	const jkx::dangerReaction_t action = jkx::CheckForDanger( *this, event );
	if ( action == jkx::dangerReaction_t::Ignore ) {
		return false;
	}
	const int now = gameLocal.time;
	if ( action == jkx::dangerReaction_t::Duck ) {
		spawnArgs.SetInt( "duck", now + 2000 );
		// The solitary attack path never visits the squad posture owner.
		if ( enemy.ent && !move.fl.moving && !move.fl.crouching && !aifl.scripted &&
			 idStr::Icmp( spawnArgs.GetString( "npc_class" ), "assassin_droid" ) ) {
			SetCombatPointCrouch( true );
			spawnArgs.SetBool( "dangerDuck", true );
		}
		return false;
	}
	const bool brief = action == jkx::dangerReaction_t::SHORT_FLEE;
	StartFleeSP( *event, brief ? 1000 : 3000, brief ? 3000 : 6000 );
	return true;
}

void jkxNPC::StartFleeSP( const jkx::alertEvent_t &event, int minimum, int maximum ) {
	const int now = gameLocal.time;
	// A running ICARUS move keeps the actor's destination. A scripted
	// escape takes precedence over both the attacker and the cover search.
	if ( aifl.scripted || spawnArgs.GetInt( "navgoal_riding_goal" ) || ActivateBehaviorSlot( "fleescript" ) ) {
		return;
	}
	idEntityPtr<idEntity> owner;
	owner.SetSpawnId( event.ownerSpawnId );
	idEntity *source = owner.GetEntity( );
	if ( source ) {
		JawaFleeSoundJK3( );
	}
	if ( source && source->IsType( idActor::Type ) && source->health > 0 && IsAllowedTarget( source ) ) {
		SetEnemy( source );
	}
	const jkx::weapon_t weapon	= jkxWeaponFire::Equipped( *this );
	const bool			unarmed = weapon == jkx::weapon_t::WP_NONE;
	const bool			hidden	= jkx::SeekHiddenCover( event.level, unarmed, jk2::CurrentSquadSize( *this ), health );
	ReleaseCombatPoint( );
	const bool covered = MoveToRetreatPoint( false, &event.position, hidden );
	if ( !covered && !AcademyBehavior( ) && !unarmed ) {
		return;
	}
	spawnArgs.Delete( "investigateUntil" );
	spawnArgs.Delete( "investigateWalk" );
	spawnArgs.Delete( "fleeGoalEntity" );
	// Academy can navigate away from danger even while armed. Normal
	// ranged danger instead leaves its ordinary combat behavior active.
	const bool escape = AcademyBehavior( )
							? event.level > jkx::alertLevel_t::DANGER || unarmed || weapon == jkx::weapon_t::WP_MELEE ||
								  weapon == jkx::weapon_t::WP_TUSKEN_STAFF
							: !covered;
	spawnArgs.SetBool( "dangerEscape", escape );
	spawnArgs.SetBool( "fleeOnWaypoints", escape );
	if ( covered ) {
		spawnArgs.SetInt( "fleeGoalEntity", spawnArgs.GetInt( "cp_point" ) );
	} else {
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.SetVector( "investigateGoal", event.position );
		spawnArgs.SetVector( "fleeGoal", AcademyBehavior( ) ? physicsObj.GetOrigin( ) : event.position );
	}
	spawnArgs.SetInt( "attackDelay", now + DecisionDelay( 500, 2500 ) );
	spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::RETREAT ) );
	spawnArgs.SetInt( "flee", now + DecisionDelay( minimum, maximum ) );
	spawnArgs.SetInt( "panic", now + DecisionDelay( 1000, 4000 ) );
	spawnArgs.SetInt( "duck", now );
}

void jkxStormtrooper::InvestigateEvent( const idVec3 &position, int level ) {
	const bool searching =
		spawnArgs.GetInt( "investigateUntil" ) >= gameLocal.time && spawnArgs.FindKey( "investigateUntil" );
	const int  count	 = jkx::InvestigationCount( spawnArgs.GetInt( "investigateCount" ), searching );
	idVec3	   goal		 = position;
	const bool walk		 = level > int( jkx::alertLevel_t::MINOR ) && count > 1 && RangedChaseEnabled( ) &&
						   InvestigationDestination( position, goal );
	spawnArgs.SetInt( "investigateCount", count );
	spawnArgs.SetVector( "investigateGoal", walk ? goal : position );
	spawnArgs.SetInt( "pauseTime", gameLocal.time );
	const int duration =
		level >= int( jkx::alertLevel_t::DANGER ) ? DecisionDelay( 500, 2500 ) : count * ( walk ? 5000 : 1000 );
	spawnArgs.SetInt( "investigateUntil", gameLocal.time + duration );
	spawnArgs.SetBool( "investigateWalk", walk );
	PlayCombatVoice( "suspicious" );
}

bool jkxStormtrooper::UsesDefaultSleep( ) const {
	return team != AITEAM_STROGG;
}

bool jkxStormtrooper::CheckForEnemy( bool useFov, bool force ) {
	if ( team != AITEAM_STROGG ) {
		return jkxNPC::CheckForEnemy( useFov, force );
	}
	if ( DebugActions( ) && gameLocal.time >= spawnArgs.GetInt( "senseReportTime" ) ) {
		spawnArgs.SetInt( "senseReportTime", gameLocal.time + 1000 );
		gameLocal.Printf( "ST_SCAN t=%d actor=%s yaw=%.1f scripted=%d ignore=%d look=%d enemy=%s\n", gameLocal.time,
						  GetName( ), viewAxis[ 0 ].ToYaw( ), int( aifl.scripted ), int( combat.fl.ignoreEnemies ),
						  int( spawnArgs.GetBool( "look_for_enemies", "1" ) ),
						  enemy.ent ? enemy.ent->GetName( ) : "none" );
	}
	if ( combat.fl.ignoreEnemies || aifl.dead ) {
		return false;
	}
	if ( enemy.ent && enemy.ent->health > 0 ) {
		ReconsiderPlayerSP( );
		return true;
	}
	if ( enemy.checkTime && gameLocal.time - enemy.checkTime < 100 ) {
		return false;
	}
	enemy.checkTime		= gameLocal.time;
	const bool sleeping = !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_sleep" );
	const bool investigating = spawnArgs.FindKey( "investigateUntil" ) != NULL;
	const bool confused		 = spawnArgs.GetInt( "mind_trick_until", "-1" ) >= gameLocal.time;
	// Outcast's released investigation (unlike its patrol and later
	// OpenJK) always scans for players and polls new alerts.
	const bool			specialist = !sleeping && !investigating && SpecialistDanger( *this ) && !BobaReceiver( );
	const jkx::weapon_t weapon	   = jkxWeaponFire::Equipped( *this );
	const bool			sniper =
		specialist && ( weapon == jkx::weapon_t::WP_DISRUPTOR ||
						( weapon == jkx::weapon_t::WP_TUSKEN_RIFLE && spawnArgs.GetBool( "alt_fire" ) ) );
	if ( sniper && spawnArgs.GetInt( "sniperCount" ) ) {
		spawnArgs.SetInt( "sniperCount", 0 );
	}
	if ( specialist && confused ) {
		return false;
	}
	const bool outcastSearch = investigating && !AcademyBehavior( );
	if ( !sleeping && !investigating && AcademyBehavior( ) && ( spawnArgs.GetInt( "spawnflags" ) & 2 ) &&
		 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ) {
		return CheckEnemiesInSpotlightJK3( );
	}
	const bool look = spawnArgs.GetBool( "look_for_enemies", "1" ) && ( sleeping || outcastSearch || !confused );
	if ( !sleeping && ( look || outcastSearch ) && CheckPlayerTeamStealth( ) ) {
		return true;
	}
	if ( specialist ) {
		if ( spawnArgs.GetBool( "ignore_alerts" ) ) {
			return false;
		}
		// Specialist patrols look at a disturbance without entering
		// the stormtrooper investigation state or walking up to the sound.
		const jkx::alertEvent_t *alert = jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::SUSPICIOUS );
		if ( !alert || RespondToDanger( alert ) ) {
			return enemy.ent != NULL;
		}
		if ( !AcademyBehavior( ) ) {
			if ( alert->id == spawnArgs.GetInt( "lastAlertID", "-1" ) ) {
				return false;
			}
			spawnArgs.SetInt( "lastAlertID", alert->id );
		}
		if ( alert->level == jkx::alertLevel_t::DISCOVERED ) {
			idEntityPtr<idEntity> owner;
			owner.SetSpawnId( alert->ownerSpawnId );
			idEntity *target = owner.GetEntity( );
			if ( target && target->IsType( idActor::Type ) && target->health >= 0 &&
				 static_cast<idActor *>( target )->team == AITEAM_MARINE && IsAllowedTarget( target ) ) {
				const int bias =
					jkx::SpecialistDelayScale( sniper, idMath::ClampInt( 0, 5, spawnArgs.GetInt( "aim" ) ) );
				return NoticeEnemy( *static_cast<idActor *>( target ), DecisionDelay( bias * 100, bias * 500 ) );
			}
		} else {
			int duration = DecisionDelay( 500, 1000 );
			if ( alert->level == jkx::alertLevel_t::SUSPICIOUS ) {
				duration += DecisionDelay( 500, 2500 );
			}
			spawnArgs.SetVector( "specialistLook", alert->position );
			spawnArgs.SetInt( "specialistLookUntil", gameLocal.time + duration );
		}
		return false;
	}
	if ( !sleeping && !outcastSearch &&
		 ( spawnArgs.GetBool( "ignore_alerts" ) || ( !AcademyBehavior( ) && confused ) ) ) {
		return false;
	}
	const jkx::alertEvent_t *event = jkx::CheckAlertEvents(
		*this, !sleeping && investigating ? spawnArgs.GetInt( "lastAlertID", "-1" ) : -1, jkx::alertLevel_t::MINOR,
		false, sleeping ? jkx::alertSense_t::SOUND : jkx::alertSense_t::BOTH );
	if ( event == NULL ) {
		return false;
	}
	if ( sleeping ) {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( look && event->level == jkx::alertLevel_t::DISCOVERED && player && player->health > 0 ) {
			return SetEnemy( player );
		}
		if ( ActivateBehaviorSlot( "awakescript" ) ) {
			return false;
		}
		// The soldier stirs on the first alert and checks sight only during the shuffle window.
		switch ( jk2::SleepShuffle( gameLocal.time, spawnArgs.GetInt( "shuffleTime", "-1" ),
									spawnArgs.GetInt( "sleepTime", "-1" ) ) ) {
			case jk2::sleepAction_t::STIR:
				spawnArgs.SetInt( "shuffleTime", gameLocal.time + 4000 );
				spawnArgs.SetInt( "sleepTime", gameLocal.time + 2000 );
				break;
			case jk2::sleepAction_t::CHECK_SIGHT:
				spawnArgs.SetInt( "sleepTime", gameLocal.time + 2000 );
				return CheckPlayerTeamStealth( );
			case jk2::sleepAction_t::WAIT:
				break;
		}
		return false;
	}
	if ( ( !investigating || !confused || outcastSearch ) &&
		 ( jkx::PatrolDangerCheck( jkx::GameVariant( GetGameTitle( ), false ), investigating ) ||
		   SpecialistDanger( *this ) ) &&
		 RespondToDanger( event ) ) {
		return enemy.ent != NULL;
	}
	// Outcast filters the remembered ID here as well as the pool index
	// passed to the senses. Academy already remembered it during selection.
	const bool discovered = look && event->level == jkx::alertLevel_t::DISCOVERED;
	if ( !AcademyBehavior( ) && ( investigating || !discovered ) &&
		 event->id == spawnArgs.GetInt( "lastAlertID", "-1" ) ) {
		return false;
	}
	spawnArgs.SetInt( "lastAlertID", event->id );
	if ( discovered || ( !investigating && AcademyBehavior( ) && BobaReceiver( ) ) ) {
		idEntityPtr<idEntity> owner;
		owner.SetSpawnId( event->ownerSpawnId );
		idEntity *entity = owner.GetEntity( );
		if ( !entity || !entity->IsType( idActor::Type ) || !IsAllowedTarget( entity ) || entity->health <= 0 ||
			 entity->fl.notarget || static_cast<idActor *>( entity )->team != AITEAM_MARINE ) {
			return false;
		}
		if ( NoticeEnemy( *static_cast<idActor *>( entity ), DecisionDelay( 500, 2500 ) ) ) {
			if ( event->type == jkx::alertType_t::SOUND ) {
				spawnArgs.SetInt( "roamTime", gameLocal.time + DecisionDelay( 500, 2500 ) );
			}
			return true;
		}
	}
	if ( event->type == jkx::alertType_t::SOUND ||
		 event->addLight + jk2::DirectedLightLevel( event->position ) * 255 >= DecisionDelay( 30, 180 ) ) {
		InvestigateEvent( event->position, static_cast<int>( event->level ) );
		if ( DebugActions( ) ) {
			idEntityPtr<idEntity> owner;
			owner.SetSpawnId( event->ownerSpawnId );
			gameLocal.Printf( "ST_INVESTIGATE t=%d actor=%s owner=%s type=%s level=%d walk=%d enemy=%s\n",
							  gameLocal.time, GetName( ), owner.GetEntity( ) ? owner.GetEntity( )->GetName( ) : "none",
							  event->type == jkx::alertType_t::SOUND ? "sound" : "sight", int( event->level ),
							  int( spawnArgs.GetBool( "investigateWalk" ) ),
							  enemy.ent ? enemy.ent->GetName( ) : "none" );
		}
	}
	return false;
}

bool jkxStormtrooper::GetWatchPoint( idVec3 &point ) {
	if ( jkxNPC::GetWatchPoint( point ) ) {
		return true;
	}
	if ( !enemy.ent && !aifl.scripted && !aifl.dead && gameLocal.time < spawnArgs.GetInt( "specialistLookUntil" ) &&
		 SpecialistDanger( *this ) && !spawnArgs.GetBool( "ignore_alerts" ) &&
		 gameLocal.time > spawnArgs.GetInt( "mind_trick_until", "-1" ) ) {
		point = spawnArgs.GetVector( "specialistLook" );
		return true;
	}
	if ( !enemy.ent && !aifl.scripted && !aifl.dead && !spawnArgs.GetBool( "investigateWalk" ) &&
		 spawnArgs.GetInt( "investigateUntil", "-1" ) >= gameLocal.time ) {
		point = InvestigationLook( );
		return true;
	}
	const int targetId = spawnArgs.GetInt( "suspicionLookTarget" );
	if ( !targetId ) {
		if ( spawnArgs.FindKey( "patrolPitch" ) && CanLookAround( ) ) {
			point = GetEyePosition( ) +
					idAngles( spawnArgs.GetFloat( "patrolPitch" ), move.ideal_yaw, 0 ).ToForward( ) * 256.0f;
			return true;
		}
		return false;
	}
	idEntityPtr<idActor> reference;
	reference.SetSpawnId( targetId );
	const idActor *target = reference.GetEntity( );
	if ( enemy.ent || jkx::TimerDone( spawnArgs, "enemyLastVisible", gameLocal.time ) || !target ||
		 target->health <= 0 || target->IsHidden( ) ) {
		spawnArgs.Delete( "suspicionLookTarget" );
		return false;
	}
	point = target->GetEyePosition( );
	return true;
}

bool jkxStormtrooper::UpdateRunStatus( ) {
	if ( !aifl.scripted && !enemy.ent && spawnArgs.GetBool( "investigateWalk" ) &&
		 spawnArgs.GetInt( "investigateUntil" ) > gameLocal.time ) {
		move.fl.idealRunning = false;
		return move.fl.running;
	}
	return jkxNPC::UpdateRunStatus( );
}

bool jkxStormtrooper::CanLookAround( ) const {
	const char *kind  = spawnArgs.GetString( "npc_class" );
	const char *state = spawnArgs.GetString( "behavior", "bs_default" );
	return !enemy.ent && !aifl.scripted && !aifl.action && !lookTarget && !move.goalEntity && !move.fl.moving &&
		   !cinematic && !gameLocal.inCinematic && !spawnArgs.GetBool( "temporarySearch" ) &&
		   gameLocal.time > spawnArgs.GetInt( "investigateUntil" ) &&
		   jkx::TimerDone( spawnArgs, "enemyLastVisible", gameLocal.time ) && idStr::Icmp( kind, "imperial" ) &&
		   idStr::Icmp( kind, "impworker" ) &&
		   ( !idStr::Icmp( state, "bs_default" ) || !idStr::Icmp( state, "bs_patrol" ) ||
			 !idStr::Icmp( state, "bs_stand_guard" ) || !idStr::Icmp( state, "bs_stand_and_shoot" ) ||
			 !idStr::Icmp( state, "bs_hunt_and_kill" ) );
}

void jkxStormtrooper::UpdatePatrolLook( ) {
	if ( !CanLookAround( ) ) {
		spawnArgs.Delete( "patrolPitch" );
		return;
	}
	if ( gameLocal.time < spawnArgs.GetInt( "patrolLookTime" ) ) {
		return;
	}
	spawnArgs.SetInt( "patrolLookTime", gameLocal.time + 100 );
	// NPC_BSST_Patrol rolls yaw and pitch independently, in this order.
	if ( !jk2::RandomInteger( gameLocal.random, 31 ) ) {
		const int offset = jk2::RandomInteger( gameLocal.random, 181 ) - 90;
		TurnToward( move.current_yaw + offset );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "ST_PATROL_LOOK actor=%s yawOffset=%d\n", GetName( ), offset );
		}
	}
	if ( !jk2::RandomInteger( gameLocal.random, 31 ) ) {
		const int pitch = jk2::RandomInteger( gameLocal.random, 41 ) - 20;
		spawnArgs.SetInt( "patrolPitch", pitch );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "ST_PATROL_LOOK actor=%s pitch=%d\n", GetName( ), pitch );
		}
	}
}

void jkxStormtrooper::Investigate( ) {
	const int deadline = spawnArgs.GetInt( "investigateUntil" );
	const int now	   = gameLocal.time;
	if ( !deadline ) {
		UpdatePatrolLook( );
		return;
	}
	if ( deadline < now ) {
		if ( spawnArgs.GetBool( "investigateWalk" ) && move.moveCommand == MOVE_TO_POSITION ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "investigateUntil" );
		spawnArgs.Delete( "investigateWalk" );
		PlayCombatVoice( "lost" );
		return;
	}
	const idVec3 goal = spawnArgs.GetVector( "investigateGoal" );
	if ( spawnArgs.GetBool( "investigateWalk" ) ) {
		const bool following =
			move.moveCommand == MOVE_TO_POSITION && move.fl.moving && move.moveDest.Compare( goal, 0.01f );
		if ( ( goal - physicsObj.GetOrigin( ) ).LengthSqr( ) > Square( 32.0f ) &&
			 ( following || MoveTo( goal, 16 ) ) ) {
			spawnArgs.SetInt( "pauseTime", now );
			spawnArgs.SetInt( "investigateUntil", now + spawnArgs.GetInt( "investigateCount" ) * 5000 );
			return;
		}
		spawnArgs.Delete( "investigateWalk" );
	}
	TurnToward( InvestigationLook( ) );
}

idVec3 jkxStormtrooper::InvestigationLook( ) {
	return jkx::InvestigationLook( *this );
}

// ST_Commander defaults to asynchronous group AI. One member receives a
// decision per NPC think, even when several members think in this frame.
bool jkxStormtrooper::CheckSurrender( ) {
	return TrySurrender( );
}

#include "../sp/ai/CombatPoint.inl"
#include "../sp/ai/Scout.h"
#include "Squad.h"
#include "../jk3sp/ai/Troop.inl"
#include "../jk3sp/ai/RocketTrooper.inl"
#include "../jk3sp/ai/BobaFett.inl"

// WaitingForOrder and staff falls can bypass ThinkNPC entirely. Relinquish
// specialist animation and hull ownership before the new order binds its pose.
void jkxStormtrooper::OnDeath( ) {
	// player_die calls JET_FlyStop before corpse handling. Native Killed
	// has already installed MOVETYPE_DEAD, so use the pack's own state.
	if ( AcademyBehavior( ) && spawnArgs.GetInt( "jetPackTime" ) ) {
		FlyStopJK3( );
	} else if ( AcademyBehavior( ) && spawnArgs.GetBool( "script_jet" ) ) {
		StopJetLoopsJK3SP( spawnArgs );
		StopSound( SND_CHANNEL_BODY, false );
	}
	jkxNPC::OnDeath( );
}

static void RocketSpotlightJK3SP( jkxStormtrooper &actor, idVec3 forward, renderLight_t &impact, int &handle ) {
	if ( actor.health <= 0 || actor.IsHidden( ) || !gameLocal.InPlayerPVS( &actor ) ) {
		if ( handle != -1 ) {
			gameRenderWorld->FreeLightDef( handle );
			handle = -1;
		}
		return;
	}
	idVec3 eyes;
	jk2::ActorSightPose( actor, eyes, &forward, true );
	const idDecl *cone = declManager->FindType( DECL_EFFECT, "effects/jk3/rockettrooper/light_cone", false );
	if ( cone ) {
		gameLocal.PlayEffect( cone, eyes, forward.ToMat3( ) );
	}
	// CG_Player backs the light away from the traced surface. Clamp only the radius, not the impact point.
	const float distance = actor.spawnArgs.GetFloat( "spotlightDistance" );
	const float radius	 = jkx::RocketSpotlightRadius( distance );
	if ( handle == -1 ) {
		impact									   = renderLight_t( );
		impact.axis								   = mat3_identity;
		impact.pointLight						   = true;
		impact.noShadows						   = true;
		impact.detailLevel						   = DEFAULT_LIGHT_DETAIL_LEVEL;
		impact.shader							   = declManager->FindMaterial( "lights/defaultPointLight" );
		impact.shaderParms[ SHADERPARM_RED ]	   = 1.0f;
		impact.shaderParms[ SHADERPARM_GREEN ]	   = 1.0f;
		impact.shaderParms[ SHADERPARM_BLUE ]	   = 1.0f;
		impact.shaderParms[ SHADERPARM_TIMESCALE ] = 1.0f;
	}
	impact.origin = eyes + forward * ( distance - 5.0f );
	impact.lightRadius.Set( radius, radius, radius );
	if ( handle == -1 ) {
		handle = gameRenderWorld->AddLightDef( &impact );
	} else {
		gameRenderWorld->UpdateLightDef( handle, &impact );
	}
}

void jkxStormtrooper::Think( ) {
	if ( !jetLoopsInitialized && AcademyBehavior( ) ) {
		if ( !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" ) ) {
			gameLocal.world->spawnArgs.SetBool( "bobaActive", true );
		}
		RestoreJetLoopsJK3SP( spawnArgs );
		jetLoopsInitialized = true;
	}
	if ( AcademyBehavior( ) && spawnArgs.GetInt( "flameTime" ) &&
		 ( !BobaReceiver( ) || !enemy.ent || enemy.ent->health <= 0 || spawnArgs.GetBool( "weapon_none" ) ||
		   jkx::TimerDone( spawnArgs, "flameTime", gameLocal.time ) ) ) {
		BobaStopFlameThrower( );
	}
	if ( AcademyBehavior( ) && spawnArgs.GetBool( "duelJumping" ) && physicsObj.HasGroundContacts( ) &&
		 physicsObj.GetLinearVelocity( ).z <= 0.0f ) {
		spawnArgs.Delete( "duelJumping" );
		spawnArgs.Delete( "jumpStartHeight" );
	}
	if ( spawnArgs.FindKey( "specialistClip" ) ) {
		UpdateReaction( );
	}
	if ( spawnArgs.FindKey( "bobaEvadeUntil" ) &&
		 ( !BobaReceiver( ) || gameLocal.time >= spawnArgs.GetInt( "bobaEvadeUntil" ) ) ) {
		spawnArgs.Delete( "bobaEvadeUntil" );
		spawnArgs.Delete( "bobaEvadeDirection" );
	}
	jkxNPC::Think( );
	if ( gameLocal.isNewFrame && AcademyBehavior( ) && ( spawnArgs.GetInt( "spawnflags" ) & 2 ) &&
		 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ) {
		// The native actor already owns, saves and releases a flashlight for this purpose.
		RocketSpotlightJK3SP( *this, viewAxis[ 0 ], flashlight, flashlightHandle );
	}
	if ( AcademyBehavior( ) && health > 0 && !IsHidden( ) && !spawnArgs.GetBool( "icarus_frozen" ) ) {
		UpdateJetLoopsJK3SP( *this, DebugActions( ) );
	}
}

#include "../jk3sp/ai/Mechanical.h"
#include "../jk3sp/ai/Assassin.inl"

void jkxStormtrooper::ThinkNPC( ) {
	if ( AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "assassin_droid" ) && !aifl.scripted &&
		 !CinematicOwnsBehavior( ) && !IsHidden( ) && gameLocal.time >= spawnArgs.GetInt( "bubbleThink" ) ) {
		spawnArgs.SetInt( "bubbleThink", gameLocal.time + 100 );
		BubbleShieldUpdate( *this, enemy.ent, enemy.lastVisibleTime );
	}
	const bool specialist = enemy.ent && health > 0 && !leader && !aifl.scripted && !CinematicOwnsBehavior( ) &&
							!BobaReceiver( ) && SpecialistDanger( *this );
	if ( specialist && move.fl.moving ) {
		spawnArgs.Delete( "duck" );
	}
	const bool hide = specialist && jkx::SpecialistCrouch( spawnArgs.GetBool( "alt_fire" ), move.fl.moving,
														   !jkx::TimerDone( spawnArgs, "duck", gameLocal.time ),
														   !jkx::TimerDone( spawnArgs, "watch", gameLocal.time ) );
	if ( hide && !move.fl.crouching ) {
		SetCombatPointCrouch( true );
		spawnArgs.SetBool( "specialistDuck", true );
	} else if ( !hide && spawnArgs.GetBool( "specialistDuck" ) ) {
		spawnArgs.Delete( "specialistDuck" );
		if ( !spawnArgs.GetBool( "cp_crouched" ) && !spawnArgs.GetBool( "squadDuck" ) &&
			 !spawnArgs.GetBool( "dangerDuck" ) ) {
			SetCombatPointCrouch( false );
		}
	}
	if ( spawnArgs.GetBool( "dangerDuck" ) &&
		 ( !enemy.ent || aifl.scripted || move.fl.moving || jkx::TimerDone( spawnArgs, "duck", gameLocal.time ) ) ) {
		spawnArgs.Delete( "dangerDuck" );
		if ( !spawnArgs.GetBool( "cp_crouched" ) && !spawnArgs.GetBool( "squadDuck" ) ) {
			SetCombatPointCrouch( false );
		}
	}
	if ( spawnArgs.FindKey( "troopFlank" ) &&
		 ( !enemy.ent || enemy.ent->health <= 0 || health <= 0 || aifl.scripted || leader || ForcedMarch( ) ||
		   CinematicOwnsBehavior( ) || IsHidden( ) || spawnArgs.GetBool( "weapon_none" ) ||
		   !jkx::TroopEligible( jkxWeaponFire::Equipped( *this ), spawnArgs.GetBool( "no_groups" ) ) ) ) {
		idVec3 unused;
		TroopFlank( unused, false );
	}
	if ( spawnArgs.GetBool( "troopKneel" ) &&
		 ( !enemy.ent || enemy.ent->health <= 0 || aifl.scripted || leader || ForcedMarch( ) ||
		   CinematicOwnsBehavior( ) || !spawnArgs.GetBool( "no_groups" ) || spawnArgs.GetBool( "weapon_none" ) ) ) {
		spawnArgs.Delete( "troopKneel" );
		spawnArgs.Delete( "troopPostureTime" );
		SetCombatPointCrouch( false );
	}
	if ( spawnArgs.GetInt( "noghriFireDelay" ) &&
		 ( !enemy.ent || health <= 0 || aifl.scripted || CinematicOwnsBehavior( ) ||
		   spawnArgs.GetBool( "force_fire" ) ||
		   spawnArgs.GetInt( "noghriTarget" ) != gameLocal.GetSpawnId( GetEnemy( ) ) ||
		   jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_NOGHRI_STICK ) ) {
		spawnArgs.Delete( "noghriFireDelay" );
		spawnArgs.Delete( "noghriTarget" );
	}
	if ( spawnArgs.GetInt( "bobaFireDelay" ) &&
		 ( !enemy.ent || enemy.ent->health <= 0 || !BobaReceiver( ) || spawnArgs.FindKey( "specialistClip" ) ||
		   spawnArgs.GetInt( "bobaFireTarget" ) != gameLocal.GetSpawnId( GetEnemy( ) ) ) ) {
		spawnArgs.Delete( "bobaFireDelay" );
	}
	if ( spawnArgs.GetInt( "rocketFireDelay" ) &&
		 ( !enemy.ent || !enemy.fl.visible || health <= 0 || aifl.scripted || CinematicOwnsBehavior( ) ||
		   spawnArgs.GetInt( "rocketTarget" ) != gameLocal.GetSpawnId( GetEnemy( ) ) ||
		   jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_ROCKET_LAUNCHER ||
		   ( enemy.lastKnownPosition - physicsObj.GetOrigin( ) ).LengthSqr( ) < 128 * 128 ) ) {
		spawnArgs.Delete( "rocketFireDelay" );
	}
	// WakeUp selects ground movement once. Start the persistent jet after that handoff.
	if ( AcademyBehavior( ) && aifl.awake ) {
		OfficerFlightJK3( );
	}
	const int end = spawnArgs.GetInt( "jetPackTime" );
	bool	  landed = false;
	if ( end && health > 0 ) {
		// PM_CrashLand only reacts to a new floor contact. Q4's
		// idPhysics_Monster::CheckGround clears onGround while flying.
		const idVec3 feet = physicsObj.GetOrigin( );
		trace_t		 floor;
		gameLocal.TraceBounds( this, floor, feet, feet - idVec3( 0, 0, 0.25f ), physicsObj.GetBounds( ),
							   physicsObj.GetClipMask( ), this );
		const bool airborne = floor.fraction >= 1 || floor.c.normal.z < 0.7f;
		if ( airborne != spawnArgs.GetBool( "jetAirborne" ) ) {
			spawnArgs.SetBool( "jetAirborne", airborne );
			if ( !airborne ) {
				const bool boba	   = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" );
				const bool officer = spawnArgs.GetBool( "officerJet" ) || spawnArgs.GetInt( "rank" ) >= jk2::RANK_LT;
				if ( jkx::JetBounceJK3( boba, officer ) ) {
					idVec3 velocity = physicsObj.GetLinearVelocity( );
					velocity.z += 100.0f + 100.0f * gameLocal.random.RandomFloat( );
					physicsObj.SetLinearVelocity( velocity );
				} else {
					landed = true;
				}
			}
		}
	}
	bool	  waypointJet = end && spawnArgs.GetBool( "waypointJet" ) && !enemy.ent;
	if ( waypointJet && ( !move.fl.moving || move.moveCommand != MOVE_TO_POSITION_DIRECT ) ) {
		// NPC_HandleAIFlags keeps a jet pack running between waypoints
		// while the ground is still more than 90% of a 60-unit probe away.
		const idVec3 origin = jkx::OutcastActorOrigin( *this );
		trace_t		 ground;
		gameLocal.TracePoint( this, ground, origin, origin - idVec3( 0, 0, 60 ), physicsObj.GetClipMask( ), this );
		waypointJet = jkx::KeepWaypointJetJK3( physicsObj.OnGround( ), ground.fraction );
	}
	if ( !waypointJet && spawnArgs.FindKey( "waypointJet" ) ) {
		spawnArgs.Delete( "waypointJet" );
	}
	if ( end && AcademyBehavior( ) &&
		 jkx::StopJetJK3SP(
			 end, health <= 0 || leader || aifl.scripted || CinematicOwnsBehavior( ) || ForcedMarch( ) || IsHidden( ),
			 landed, waypointJet, spawnArgs.GetBool( "officerJet" ), enemy.ent && enemy.ent->health > 0 ) ) {
		FlyStopJK3( );
	}
	if ( AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "saboteur" ) ) {
		if ( !spawnArgs.GetBool( "cloakInitialized" ) ) {
			spawnArgs.SetBool( "cloakInitialized", true );
			SaboteurCloak( health > 0 && ( spawnArgs.GetInt( "spawnflags" ) & 16 ) );
		}
		if ( health <= 0 ) {
			SaboteurCloak( false );
		} else if ( enemy.ent && !aifl.scripted && !CinematicOwnsBehavior( ) ) {
			if ( specialist && jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_DISRUPTOR ) {
				if ( move.fl.moving ) {
					SaboteurCloak( false );
				} else if ( !jkx::TimerDone( spawnArgs, "duck", gameLocal.time ) ) {
					SaboteurCloak( true );
				}
			} else if ( spawnArgs.FindKey( "weapon_charge_attack" ) ) {
				SaboteurCloak( false );
			} else if ( spawnArgs.GetInt( "attackDebounceTime" ) < gameLocal.time ) {
				const bool shoot = enemy.fl.visible && !spawnArgs.GetBool( "no_ranged_fire" ) &&
								   InInfantryFiringCone( ) && !EnemyInSaberDuel( ) &&
								   ( !enemy.ent->IsType( idActor::Type ) ||
									 HasRifleShot( *static_cast<idActor *>( GetEnemy( ) ),
												   InfantryMuzzle( spawnArgs.GetString( "weapon_attack" ) ) ) );
				SaboteurCloak( !shoot );
			}
		}
	}
	jkxNPC::ThinkNPC( );
	if ( health > 0 && !IsHidden( ) &&
		 ( spawnArgs.GetInt( "jetPackTime" ) || spawnArgs.GetInt( "jumpJetUntil" ) > gameLocal.time ) ) {
		rvStateThread &legs = legsAnim.GetStateThread( );
		if ( spawnArgs.GetInt( "jetPackTime" ) && !legsAnim.Disabled( ) && !torsoAnim.Disabled( ) &&
			 ( legs.CurrentStateIs( "Legs_Idle" ) || legs.CurrentStateIs( "Legs_Move" ) ||
			   legs.CurrentStateIs( "Legs_MoveThink" ) ) &&
			 JetPackPoseJK3( ) ) {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_JetPack", 0 );
		}
	}
}

void jkxStormtrooper::BeginAmbush( ) {
	SaboteurCloak( true );
	spawnArgs.SetInt( "decloakwait", gameLocal.time + 3000 );
}

// Keep collision, perception and script ownership independent of the cloak skin.
static void SaboteurSkin( idEntity &part, const idDeclSkin *cloak ) {
	if ( cloak ) {
		if ( !part.spawnArgs.FindKey( "preCloakSkin" ) ) {
			const idDeclSkin *skin = part.GetSkin( );
			part.spawnArgs.Set( "preCloakSkin", skin ? skin->GetName( ) : "" );
			part.SetSkin( cloak );
		}
	} else if ( part.spawnArgs.FindKey( "preCloakSkin" ) ) {
		const char *skin = part.spawnArgs.GetString( "preCloakSkin" );
		part.SetSkin( skin[ 0 ] ? declManager->FindSkin( skin, false ) : NULL );
		part.spawnArgs.Delete( "preCloakSkin" );
	}
}

void jkxStormtrooper::DempDecloakJK3( ) {
	if ( AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "saboteur" ) ) {
		SaboteurCloak( false, 3000 + gameLocal.random.RandomInt( 7001 ) );
	}
}

void jkxStormtrooper::SaboteurCloak( bool active, int uncloakTime ) {
	const int  now		 = gameLocal.time;
	const bool wasActive = spawnArgs.GetBool( "saboteurCloaked" );
	const jkx::cloakOrder_t order	  = jkx::SaboteurOrderJK3(
		active && health > 0, spawnArgs.GetBool( "npc_shields", "1" ), wasActive,
		jkx::TimerDone( spawnArgs, "nocloak", now ), health <= 0 || jkx::TimerDone( spawnArgs, "decloakwait", now ) );
	if ( order == jkx::cloakOrder_t::Keep ) {
		return;
	}
	active					= order == jkx::cloakOrder_t::Hide;
	const idDeclSkin *cloak = active ? declManager->FindSkin( "skins/characters/player/invisibility", false ) : NULL;
	if ( active && !cloak ) {
		return;
	}
	SaboteurSkin( *this, cloak );
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *item = attachments[ i ].ent.GetEntity( );
		if ( item && item->GetBindMaster( ) == this && item->spawnArgs.GetBool( "weapon_attachment" ) ) {
			SaboteurSkin( *item, cloak );
		}
	}
	if ( wasActive != active ) {
		spawnArgs.SetBool( "saboteurCloaked", active );
		const char *sound = active ? "snd_cloak" : "snd_decloak";
		StartSound( sound, SND_CHANNEL_ITEM, 0, false, NULL );
		if ( !active ) {
			spawnArgs.SetInt( "nocloak", now + uncloakTime );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_CLOAK actor=%s active=%d t=%d sound=%s\n", GetName( ), active, now,
							  spawnArgs.GetString( sound ) );
		}
	}
}

// Sniper_ResolveBlockedShot and Grenadier_Move collect a clear routed
// point near the shooter first, then try the target's horizontal neighbourhood.
bool jkxStormtrooper::ResolveBlockedShotJK3( bool sniper ) {
	const int now = gameLocal.time;
	const bool chase	 = CanAcceptSquadGoal( );
	const bool otherGoal = ( move.fl.moving && move.moveCommand != MOVE_TO_ENEMY ) ||
						   ( spawnArgs.GetInt( "cp_point" ) && !spawnArgs.GetBool( "cp_arrived" ) );
	const bool relocate = sniper ? jkx::SpecialistRelocate( chase, otherGoal, !jkx::TimerDone( spawnArgs, "duck", now ),
															!jkx::TimerDone( spawnArgs, "roamTime", now ),
															now - spawnArgs.GetInt( "blockedSight" ) )
								 : chase && !otherGoal;
	if ( !relocate || now < spawnArgs.GetInt( "pointRetry" ) ) {
		return false;
	}
	spawnArgs.SetInt( "pointRetry", now + 1000 );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_ROUTE actor=%s sniper=%d origin=%s enemy=%s\n", GetName( ), sniper,
						  physicsObj.GetOrigin( ).ToString( ), enemy.lastKnownPosition.ToString( ) );
	}
	const bool	 nearest  = spawnArgs.GetBool( "cover_nearest" );
	const bool	 academy  = AcademyBehavior( );
	const int	 waypoint = !academy && nearest ? jk2::NearestWaypoint( *this, -1 ) : -1;
	const idVec3 origin = physicsObj.GetOrigin( );
	const idVec3 offset = academy
							  ? InfantryMuzzle( jkxWeaponFire::AttackName( jkxWeaponFire::Equipped( *this ) ) ) - origin
							  : jkx::OutcastActorOrigin( *this ) - origin;
	const float	 range =
		academy ? combat.visRange : spawnArgs.GetFloat( "vis_range", spawnArgs.GetString( "visRange", "1024" ) );
	for ( int pass = 0; pass < ( nearest ? 1 : 2 ); ++pass ) {
		idEntity *best = NULL;
		idVec3	  goal;
		int		  bestArea = 0;
		float	  limit	   = idMath::INFINITY;
		for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
			if ( !point->spawnArgs.GetBool( "combat_point" ) || ( point->spawnArgs.GetInt( "spawnflags" ) & 8 ) ) {
				continue;
			}
			const idVec3 at = point->GetPhysics( )->GetOrigin( );
			const float	 distance =
				pass ? ( at - enemy.lastKnownPosition ).ToVec2( ).LengthSqr( ) : ( at - origin ).LengthSqr( );
			const idVec3 toTarget = at - enemy.lastKnownPosition;
			if ( !jkx::SpecialistPointSP( academy, !sniper, pass != 0, distance, toTarget.LengthSqr( ),
										  toTarget.ToVec2( ).LengthSqr( ), range ) ||
				 gameLocal.GetSpawnId( point ) == spawnArgs.GetInt( "cp_failed" ) ) {
				continue;
			}
			int	   cost = 0;
			int	   area = 0;
			idVec3 dest;
			if ( !RouteToFreePoint( *point, dest, area, cost ) ) {
				if ( DebugActions( ) ) {
					gameLocal.Printf( "JK3_ROUTE actor=%s reject=route goal=%s area=%d\n", GetName( ),
									  point->GetName( ), area );
				}
				continue;
			}
			// Outcast CP_NEAREST ranks the authored route if both endpoints have
			// waypoints. Academy returns the first clear point in distance order.
			const int destination = point->spawnArgs.GetInt( "combat_waypoint", "-1" );
			float	  score		  = distance;
			if ( waypoint >= 0 && destination >= 0 ) {
				const int rank = jk2::WaypointPathCost( waypoint, destination );
				if ( rank >= jk2::InfiniteWaypointCost ) {
					continue;
				}
				score = float( rank );
			}
			if ( score > limit ) {
				continue;
			}
			trace_t lane;
			const idVec3 chest = enemy.lastKnownPosition + GetEnemy( )->GetPhysics( )->GetBounds( ).GetCenter( );
			gameLocal.TracePoint( this, lane, dest + offset, chest, MASK_SHOT_BOUNDINGBOX, this );
			if ( lane.fraction < 1 && gameLocal.GetTraceEntity( lane ) != GetEnemy( ) ) {
				if ( DebugActions( ) ) {
					gameLocal.Printf( "JK3_ROUTE actor=%s reject=lane goal=%s at=%s\n", GetName( ), point->GetName( ),
									  lane.endpos.ToString( ) );
				}
				continue;
			}
			best	 = point;
			goal	 = dest;
			bestArea = area;
			limit	 = score;
		}
		if ( best && StartMove( MOVE_TO_POSITION, goal, bestArea, best, NULL, 8 ) ) {
			if ( !jkx::ReserveCombatPoint( *this, *best, GetEnemy( ) ) ) {
				StopMove( MOVE_STATUS_DEST_UNREACHABLE );
				return false;
			}
			spawnArgs.SetBool( "rangedRelocation", true );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_RELOCATE actor=%s goal=%s sniper=%d area=%d\n", GetName( ), best->GetName( ),
								  sniper, bestArea );
			}
			if ( sniper ) {
				if ( AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "saboteur" ) ) {
					SaboteurCloak( false );
				}
				spawnArgs.Delete( "duck" );
				spawnArgs.SetInt( "attackDelay", now + DecisionDelay( 1000, 3000 ) );
			}
			return true;
		}
	}
	return false;
}

// Sniper_CheckMoveState and Grenadier_CheckMoveState share the same
// non-enemy goals. A retreat owns the facing until it ends, even when
// the actor can see a target behind it.
bool jkxStormtrooper::SpecialistGoalSP( bool sniper, bool visible, float distanceSquared, bool stalled ) {
	const int		  now	= gameLocal.time;
	jk2::squadState_t state = static_cast<jk2::squadState_t>( spawnArgs.GetInt( "squadState" ) );
	if ( state == jk2::squadState_t::RETREAT && jkx::TimerDone( spawnArgs, "flee", now ) ) {
		state = jk2::squadState_t::IDLE;
		spawnArgs.SetInt( "squadState", static_cast<int>( state ) );
	}
	const bool retreat = state == jk2::squadState_t::RETREAT;
	const bool scout   = state == jk2::squadState_t::SCOUT;
	const bool point   = spawnArgs.GetInt( "cp_point" ) != 0;
	const bool arrived = spawnArgs.GetBool( "cp_arrived" );
	const bool current = spawnArgs.GetInt( "cp_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) );
	if ( point && ( !current || ( arrived && jkx::TimerDone( spawnArgs, "roamTime", now ) ) ) ) {
		ReleaseCombatPoint( );
		spawnArgs.Delete( "rangedRelocation" );
		return false;
	}
	if ( !point && spawnArgs.GetBool( "rangedRelocation" ) ) {
		spawnArgs.Delete( "rangedRelocation" );
	}
	const bool scouting = scout && ( move.moveCommand == MOVE_TO_POSITION || spawnArgs.FindKey( "scoutGoal" ) );
	if ( arrived || ( !point && !scouting ) ) {
		if ( retreat && move.moveCommand == MOVE_TO_ENEMY ) {
			StopMove( MOVE_STATUS_DONE );
		}
		return retreat;
	}
	const bool moving = move.moveCommand == MOVE_TO_POSITION;
	const bool failed = move.fl.blocked || ( stalled && now >= spawnArgs.GetInt( "pointRetry" ) ) ||
						move.moveStatus == MOVE_STATUS_DEST_UNREACHABLE;
	if ( failed ) {
		// HoldPosition frees a failed point rather than immediately claiming it again.
		if ( point ) {
			jkx::FailCombatPoint( *this );
		}
		if ( moving ) {
			StopMove( MOVE_STATUS_DEST_UNREACHABLE );
		}
		spawnArgs.Delete( "rangedRelocation" );
		spawnArgs.Delete( "scoutGoal" );
		spawnArgs.Delete( "scoutStopAtLOS" );
		return true;
	}
	const bool reached = moving
							 ? ReachedPos( move.moveDest, MOVE_TO_POSITION, 16 )
							 : move.moveStatus == MOVE_STATUS_DONE &&
								   ( point || ReachedPos( spawnArgs.GetVector( "scoutGoal" ), MOVE_TO_POSITION, 16 ) );
	if ( !jkx::ScoutReachedSP( false, reached, scout && visible, false, distanceSquared ) ) {
		if ( moving ) {
			if ( retreat ) {
				TurnToward( move.moveDest );
			}
			if ( now >= spawnArgs.GetInt( "specialistRoamTick" ) ) {
				spawnArgs.SetInt( "specialistRoamTick", now + 100 );
				spawnArgs.SetInt( "roamTime", now + DecisionDelay( 4000, 8000 ) );
			}
		}
		return moving;
	}
	if ( moving ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( retreat ) {
		if ( sniper && AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "saboteur" ) ) {
			SaboteurCloak( true );
		}
		spawnArgs.SetInt( "duck", now + jkx::SpecialistHide( retreat, spawnArgs.GetInt( "health" ), health ) );
		spawnArgs.SetInt( "hideTime", now + DecisionDelay( 3000, 7000 ) );
		spawnArgs.Delete( "flee" );
	} else if ( state == jk2::squadState_t::TRANSITION ) {
		spawnArgs.SetInt( "hideTime", now + DecisionDelay( 2000, 4000 ) );
	}
	if ( point ) {
		spawnArgs.SetBool( "cp_arrived", true );
	}
	spawnArgs.Delete( "rangedRelocation" );
	spawnArgs.Delete( "scoutGoal" );
	spawnArgs.Delete( "scoutStopAtLOS" );
	spawnArgs.SetInt( "squadState",
					  static_cast<int>( retreat ? jk2::squadState_t::IDLE : jk2::squadState_t::STAND_AND_SHOOT ) );
	const int bias = 6 - idMath::ClampInt( 0, 5, spawnArgs.GetInt( "aim" ) );
	spawnArgs.SetInt( "attackDelay",
					  now + ( sniper ? DecisionDelay( bias * 50, bias * 100 ) : DecisionDelay( 250, 500 ) ) );
	spawnArgs.SetInt( "roamTime", now + DecisionDelay( 1000, 4000 ) );
	return true;
}

// Re-evaluate the equipped weapon each tick, including after disarm and scripted changes.
bool jkxStormtrooper::RangedAttackJK3( ) {
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	const bool			sniper = weapon == jkx::weapon_t::WP_DISRUPTOR || weapon == jkx::weapon_t::WP_TUSKEN_RIFLE;
	if ( spawnArgs.GetBool( "weapon_none" ) ||
		 ( weapon == jkx::weapon_t::WP_TUSKEN_RIFLE && ( !AcademyBehavior( ) || !spawnArgs.GetBool( "alt_fire" ) ) ) ||
		 ( !sniper && weapon != jkx::weapon_t::WP_THERMAL && weapon != jkx::weapon_t::WP_MELEE ) ) {
		return false;
	}
	idEntity		*target = enemy.ent.GetEntity( );
	const idPhysics *other	= target->GetPhysics( );
	const idVec3	 delta	= other->GetOrigin( ) - physicsObj.GetOrigin( );
	const bool		 alt	= spawnArgs.GetBool( "alt_fire" );
	bool			 clear	= false;
	if ( delta.LengthSqr( ) < 128 * 128 && ( ( sniper && alt ) || weapon == jkx::weapon_t::WP_THERMAL ) ) {
		// The sniper tests the enemy's approach. A grenadier tests its own.
		idEntity *from = sniper ? target : this;
		idEntity *to   = sniper ? this : target;
		trace_t	  trace;
		gameLocal.TraceBounds( this, trace, from->GetPhysics( )->GetOrigin( ), to->GetPhysics( )->GetOrigin( ),
							   other->GetBounds( ), other->GetClipMask( ), from );
		clear = trace.fraction == 1.0f || ( trace.fraction > 0 && trace.c.entityNum == to->entityNumber );
	}
	// A solid brush can stop a shot even while Q4 retains the enemy as visible.
	bool clearLOS = enemy.fl.visible;
	if ( clearLOS && target->IsType( idActor::Type ) ) {
		trace_t sight;
		gameLocal.TracePoint( this, sight, GetEyePosition( ), static_cast<idActor *>( target )->GetEyePosition( ),
							  MASK_SHOT_BOUNDINGBOX, this );
		clearLOS = sight.fraction == 1 || gameLocal.GetTraceEntity( sight ) == target;
	}
	if ( DebugActions( ) && gameLocal.time >= spawnArgs.GetInt( "rangedTraceTime" ) ) {
		spawnArgs.SetInt( "rangedTraceTime", gameLocal.time + 1000 );
		gameLocal.Printf( "JK3_RANGED actor=%s t=%d los=%d alt=%d chase=%d hold=%d cp=%d nav=%d move=%d\n", GetName( ),
						  gameLocal.time, clearLOS, alt, RangedChaseEnabled( ), IsHoldingPosition( ),
						  spawnArgs.GetInt( "cp_point" ), spawnArgs.GetInt( "navgoal_riding_goal" ),
						  int( move.moveCommand ) );
	}
	if ( clearLOS ) {
		spawnArgs.Delete( "blockedSight" );
	} else if ( !spawnArgs.FindKey( "blockedSight" ) ) {
		spawnArgs.SetInt( "blockedSight", enemy.fl.visible ? gameLocal.time : enemy.lastVisibleTime );
	}
	const bool activeSaber =
		jkxWeaponFire::Equipped( *target ) == jkx::weapon_t::WP_SABER && target->spawnArgs.GetBool( "saber_active" );
	// Grenadier_Attack only stops pursuit with a clear NPC_ShotEntity result.
	// Keep eye visibility separate so a low obstruction does not erase sight history.
	const bool melee	 = weapon == jkx::weapon_t::WP_MELEE;
	bool clearShot = clearLOS;
	if ( !sniper ) {
		const idAngles facing  = viewAxis[ 0 ].ToAngles( );
		const idAngles towards = delta.ToAngles( );
		clearShot =
			clearLOS && jkx::GrenadierCone( melee, idMath::Fabs( idMath::AngleDelta( facing.yaw, towards.yaw ) ),
											idMath::Fabs( idMath::AngleDelta( facing.pitch, towards.pitch ) ) );
	}
	if ( clearShot && weapon == jkx::weapon_t::WP_THERMAL && target->IsType( idActor::Type ) ) {
		// NPC_ShotEntity raises the hand above the head for a thermal.
		// A ceiling shortens the reach before we test the lane to the chest.
		const idVec3 head  = jk2::ActorHeadSpot( *this );
		const idVec3 reach = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( ) * 8 + idVec3( 0, 0, 24 );
		trace_t		 hand;
		gameLocal.TracePoint( this, hand, head, head + reach, MASK_SHOT_BOUNDINGBOX, this );
		idEntity *hit = NULL;
		HasRifleShot( *static_cast<idActor *>( target ), hand.endpos, &hit );
		const bool hostile = hit && hit->IsType( idActor::Type ) &&
							 static_cast<idActor *>( hit )->team == static_cast<idActor *>( target )->team;
		clearShot = jkx::SpecialistShot( hit == target, hostile, false, false, 0, false );
	}
	const jkx::infantryOrder_t order =
		jkx::RangedOrderJK3( weapon, alt, delta.LengthSqr( ), clear, activeSaber, spawnArgs.GetBool( "owns_thermal" ),
							 true, clearShot, delta.ToVec2( ).LengthSqr( ) );
	if ( order == jkx::infantryOrder_t::Ordinary ) {
		return false;
	}
	TurnToward( enemy.lastKnownPosition );
	if ( order == jkx::infantryOrder_t::Close || order == jkx::infantryOrder_t::Scope ) {
		SetAlternateFire( order == jkx::infantryOrder_t::Scope );
		return true;
	}
	if ( order == jkx::infantryOrder_t::Punch || order == jkx::infantryOrder_t::Throw ) {
		spawnArgs.SetBool( "alt_fire", false );
		// Grenadier_Attack switches even without a separate melee grant and
		// explicitly overrides a previous stand-and-shoot instruction.
		if ( order == jkx::infantryOrder_t::Punch ) {
			spawnArgs.SetBool( "owns_thermal", true );
			spawnArgs.Delete( "no_enemy_chase" );
		}
		ChangeWeaponSP( order == jkx::infantryOrder_t::Punch ? "melee" : "thermal" );
		ClearWeaponPresentation( );
		return true;
	}
	const bool aim = order == jkx::infantryOrder_t::Aim;
	if ( !aim && !clearLOS ) {
		jkx::AdjustAimSP( spawnArgs, -1 );
	} else if ( weapon == jkx::weapon_t::WP_THERMAL && clearShot ) {
		jkx::AdjustAimSP( spawnArgs, order == jkx::infantryOrder_t::Hold ? 2 : 1 );
	}
	// Q4 may keep MOVE_TO_ENEMY live while a dynamic solid stops the hull.
	bool stalled = false;
	if ( !physicsObj.GetSlideMoveEntity( ) || physicsObj.GetSlideMoveEntity( ) == target ) {
		spawnArgs.Delete( "slideCheck" );
	} else if ( gameLocal.time >= spawnArgs.GetInt( "slideCheck" ) ) {
		const idVec3 origin = physicsObj.GetOrigin( );
		stalled =
			spawnArgs.FindKey( "slideCheck" ) && ( origin - spawnArgs.GetVector( "slideOrigin" ) ).LengthSqr( ) < 4;
		spawnArgs.SetVector( "slideOrigin", origin );
		spawnArgs.SetInt( "slideCheck", gameLocal.time + 500 );
	}
	if ( SpecialistGoalSP( aim, clearLOS, delta.LengthSqr( ), stalled ) ) {
		return true;
	}
	if ( aim && AcademyBehavior( ) && !jkx::TimerDone( spawnArgs, "taunting", gameLocal.time ) ) {
		return true;
	}
	if ( aim && !clearLOS && ResolveBlockedShotJK3( true ) ) {
		return true;
	}
	if ( aim && clearLOS && target->IsType( idActor::Type ) ) {
		const int  targetId = gameLocal.GetSpawnId( target );
		const bool changed	= spawnArgs.GetInt( "sniperTarget", "-1" ) != targetId;
		if ( changed || gameLocal.time - spawnArgs.GetInt( "sniperSampleTime" ) > 9900 ) {
			spawnArgs.SetInt( "sniperCount", 0 );
		}
		if ( changed || gameLocal.time >= spawnArgs.GetInt( "sniperSampleTime" ) ) {
			const int steps = jkx::SniperLagSteps( idMath::ClampInt( 0, 5, spawnArgs.GetInt( "aim" ) ),
												   idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) );
			idVec3	  spot	= static_cast<idActor *>( target )->GetEyePosition( );
			spot.z -= 2.0f + 14.0f * gameLocal.random.RandomFloat( );
			for ( int i = steps; i > 0; --i ) {
				const idVec3 position = changed ? spot : spawnArgs.GetVector( va( "enemyLaggedPos%d", i - 1 ) );
				spawnArgs.SetVector( va( "enemyLaggedPos%d", i ), position );
			}
			spawnArgs.SetVector( "enemyLaggedPos0", spot );
			spawnArgs.SetVector( "sniperAim", spawnArgs.GetVector( va( "enemyLaggedPos%d", steps ) ) );
			spawnArgs.SetInt( "sniperTarget", targetId );
			spawnArgs.SetInt( "sniperSampleTime", gameLocal.time + 100 );
		}
	}
	if ( aim ) {
		if ( clearLOS ) {
			spawnArgs.SetInt( "sniperSeen", gameLocal.time );
			spawnArgs.SetVector( "sniperLastSpot", other->GetAbsBounds( ).GetCenter( ) );
			const float range = RangedWeaponDistance( );
			clearShot		  = delta.LengthSqr( ) < range * range;
			if ( clearShot ) {
				// Raven checks the current line of fire, not the lagged point
				// or intentional miss that Sniper_FaceEnemy selects afterwards.
				const idVec3 muzzle = InfantryMuzzle( jkxWeaponFire::AttackName( weapon ) );
				idAngles	 facing = viewAxis[ 0 ].ToAngles( );
				facing.pitch		= ( other->GetAbsBounds( ).GetCenter( ) - muzzle ).ToAngles( ).pitch;
				trace_t lane;
				gameLocal.TracePoint( this, lane, muzzle, muzzle + facing.ToForward( ) * 8192, MASK_SHOT_BOUNDINGBOX,
									  this );
				const idEntity *hit = gameLocal.GetTraceEntity( lane );
				const bool		hostile =
					hit && hit->IsType( idActor::Type ) && target->IsType( idActor::Type ) &&
					static_cast<const idActor *>( hit )->team == static_cast<idActor *>( target )->team;
				clearShot =
					hit && jkx::SpecialistShot( hit == target, hostile, hit->spawnArgs.GetBool( "breakable_glass" ),
												hit->CanTakeDamage( ), hit->health, true );
			}
		}
		if ( !clearShot ) {
			// A blocked lane gets one decision per NPC command, not one
			// taunt and suppression roll for every rendered frame.
			if ( gameLocal.time < spawnArgs.GetInt( "sniperRetry" ) ) {
				return true;
			}
			spawnArgs.SetInt( "sniperRetry", gameLocal.time + 100 );
			if ( weapon == jkx::weapon_t::WP_TUSKEN_RIFLE &&
				 ( clearLOS || gameLocal.time - spawnArgs.GetInt( "blockedSight" ) <= 3000 ) &&
				 DecisionDelay( 0, 100 ) == 0 && TuskenTauntJK3( ) ) {
				return true;
			}
			const jk2::squadState_t state = static_cast<jk2::squadState_t>( spawnArgs.GetInt( "squadState" ) );
			const int				seen  = spawnArgs.GetInt( "sniperSeen" );
			if ( state == jk2::squadState_t::RETREAT || state == jk2::squadState_t::TRANSITION ||
				 state == jk2::squadState_t::SCOUT || physicsObj.GetLinearVelocity( ) != vec3_origin ||
				 spawnArgs.GetInt( "sniperTarget", "-1" ) != gameLocal.GetSpawnId( target ) ||
				 !jkx::SniperSuppress( spawnArgs.GetInt( "aim" ), gameLocal.time, seen ) ||
				 spawnArgs.GetVector( "sniperLastSpot" ) == vec3_origin || DecisionDelay( 0, 1 ) ) {
				return true;
			}
		}
	}
	const bool approach =
		melee && order == jkx::infantryOrder_t::Hold &&
		!jkx::GrenadierStop( delta.LengthSqr( ), physicsObj.GetBounds( )[ 1 ].x + other->GetBounds( )[ 1 ].x );
	if ( order == jkx::infantryOrder_t::Pursue || approach ) {
		if ( !CanAcceptSquadGoal( ) || spawnArgs.GetInt( "cp_point" ) ) {
			if ( move.moveCommand == MOVE_TO_ENEMY ) {
				StopMove( MOVE_STATUS_DONE );
			}
		} else {
			const bool pursuing = move.moveCommand == MOVE_TO_ENEMY;
			const bool failed	= pursuing ? move.fl.blocked || stalled : !MoveToEnemy( );
			if ( failed ) {
				if ( pursuing ) {
					StopMove( MOVE_STATUS_DEST_UNREACHABLE );
				}
				if ( weapon == jkx::weapon_t::WP_THERMAL ) {
					ResolveBlockedShotJK3( false );
				}
			} else if ( AcademyBehavior( ) && move.moveCommand == MOVE_TO_ENEMY ) {
				move.range = physicsObj.GetBounds( )[ 1 ].x * 1.5f;
			}
		}
		if ( !approach ) {
			return true;
		}
	} else if ( move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
	specialistShot = true;
	UpdateAction( );
	specialistShot = false;
	return true;
}

bool jkxStormtrooper::CanMove( ) const {
	// NPC_BSTusken_Patrol stops at a suspicious sound without losing its goal.
	if ( !enemy.ent && !aifl.scripted && !leader && AcademyBehavior( ) &&
		 gameLocal.time < spawnArgs.GetInt( "specialistLookUntil" ) && !spawnArgs.GetBool( "ignore_alerts" ) &&
		 gameLocal.time > spawnArgs.GetInt( "mind_trick_until", "-1" ) &&
		 jkx::TuskenPatrolJK3( jkxWeaponFire::Equipped( *this ), spawnArgs.GetBool( "alt_fire" ) ) ) {
		return false;
	}
	return jkxNPC::CanMove( );
}

bool jkxStormtrooper::TuskenTauntJK3( ) {
	if ( !StartReaction( "BOTH_TUSKENTAUNT1" ) ) {
		return false;
	}
	spawnArgs.SetInt( "taunting", animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) );
	spawnArgs.Delete( "duck" );
	return true;
}

// AI_Tusken.cpp selects a staff strike or rifle butt at close range. The
// command's alternate button is transient, unlike the script's sniper flag.
bool jkxStormtrooper::TuskenAttackJK3( ) {
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	const bool			rifle  = weapon == jkx::weapon_t::WP_TUSKEN_RIFLE;
	if ( !jkx::TuskenPatrolJK3( weapon, spawnArgs.GetBool( "alt_fire" ) ) || spawnArgs.GetBool( "weapon_none" ) ) {
		return false;
	}
	const idPhysics			   *other	  = enemy.ent->GetPhysics( );
	const float					boundsMin = physicsObj.GetBounds( )[ 1 ].x + other->GetBounds( )[ 1 ].x;
	const float					enemyDist = ( other->GetOrigin( ) - physicsObj.GetOrigin( ) ).Length( );
	const int					unseen	  = gameLocal.time - enemy.lastVisibleTime;
	const jkx::infantryAttack_t request =
		jkx::TuskenAttack( rifle, spawnArgs.GetBool( "alt_fire" ), enemyDist, boundsMin, unseen );
	if ( enemy.fl.visible || unseen < 3000 ) {
		TurnToward( enemy.lastKnownPosition );
	}
	if ( spawnArgs.FindKey( "staff_move" ) || !jkx::TimerDone( spawnArgs, "taunting", gameLocal.time ) ) {
		return true;
	}
	// Advance the check even on a failed draw. A per-frame roll here
	// would let taunting crowd out nearly every ranged shot.
	if ( jkx::TuskenTauntDueJK3( unseen, enemyDist, boundsMin, gameLocal.time,
								 spawnArgs.GetInt( "tuskenTauntCheck" ) ) ) {
		spawnArgs.SetInt( "tuskenTauntCheck", gameLocal.time + DecisionDelay( 2000, 6000 ) );
		if ( !DecisionDelay( 0, 3 ) && TuskenTauntJK3( ) ) {
			return true;
		}
	}
	if ( request == jkx::infantryAttack_t::Chase ) {
		if ( RangedChaseEnabled( ) && !IsHoldingPosition( ) ) {
			if ( move.moveCommand == MOVE_TO_ENEMY ? move.fl.blocked : !MoveToEnemy( ) ) {
				jkx::FailCombatPoint( *this );
				StopMove( MOVE_STATUS_DEST_UNREACHABLE );
			} else {
				move.range = boundsMin + 65.0f;
			}
		}
		return true;
	}
	if ( move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
	specialistShot = true;
	UpdateAction( );
	specialistShot = false;
	return true;
}

// The SDK schedules this state after wake-up and after releasing an ICARUS
// action. Scripted navigation has its own state and retains its move goal.
stateResult_t jkxStormtrooper::State_Trooper( const stateParms_t &parms ) {
	if ( spawnArgs.FindKey( "specialistClip" ) ||
		 ( AcademyBehavior( ) && gameLocal.time < spawnArgs.GetInt( "hazardStunUntil" ) ) ) {
		return SRESULT_WAIT;
	}
	if ( !TrooperDispatch( *this, ForcedMarch( ) ) || leader || aifl.scripted ) {
		return State_DefaultCombat( parms );
	}
	if ( !parms.stage ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		return SRESULT_STAGE( 1 );
	}
	if ( spawnArgs.GetBool( "dangerEscape" ) ) {
		if ( !jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) ) {
			UpdateFleeOrder( );
			return SRESULT_WAIT;
		}
		spawnArgs.Delete( "dangerEscape" );
	}
	if ( AcademyBehavior( ) && !ForcedMarch( ) &&
		 ( spawnArgs.FindKey( "waypointJumpBackup" ) || spawnArgs.FindKey( "waypointJumpTime" ) ) &&
		 ( BobaReceiver( ) || !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ) ) {
		// Only a Force jump can turn into an opportunistic flight.
		if ( move.moveType != MOVETYPE_FLY && spawnArgs.FindKey( "waypointJumpTime" ) && !physicsObj.OnGround( ) &&
			 gameLocal.time >= spawnArgs.GetInt( "jumpJetCheck" ) ) {
			spawnArgs.SetInt( "jumpJetCheck", gameLocal.time + 100 );
			if ( !DecisionDelay( 0, 10 ) ) {
				FlyStartJK3( 0 );
			}
		}
		if ( UpdateJumpEdgeJK3( ) ) {
			return SRESULT_WAIT;
		}
	}
	if ( !gameLocal.isMultiplayer && AcademyBehavior( ) && !ForcedMarch( ) && !spawnArgs.GetBool( "force_fire" ) &&
		 ScanTroopTargetJK3( ) ) {
		return SRESULT_WAIT;
	}
	if ( !enemy.ent || enemy.ent->health <= 0 ) {
		if ( enemy.ent ) {
			ClearEnemy( );
		}
		CheckForEnemy( true );
		if ( spawnArgs.FindKey( "gloatEnemy" ) && BobaReceiver( ) ) {
			// Only the grounded Jedi fallback handles a victory. Flight,
			// surrender and special weapon tactics own their own movement.
			if ( enemy.ent || move.moveType == MOVETYPE_FLY || spawnArgs.GetInt( "bobaFlee" ) ||
				 spawnArgs.FindKey( "bobaPerch" ) || !jkx::TimerDone( spawnArgs, "flameTime", gameLocal.time ) ) {
				spawnArgs.Delete( "gloatEnemy" );
			} else if ( DelayedVictoryJK3( ) ) {
				return SRESULT_WAIT;
			}
		}
		if ( spawnArgs.GetBool( "dangerEscape" ) ) {
			return SRESULT_WAIT;
		}
		if ( !enemy.ent ) {
			if ( gameLocal.time < spawnArgs.GetInt( "specialistLookUntil" ) && SpecialistDanger( *this ) &&
				 !spawnArgs.GetBool( "ignore_alerts" ) &&
				 gameLocal.time > spawnArgs.GetInt( "mind_trick_until", "-1" ) ) {
				TurnToward( spawnArgs.GetVector( "specialistLook" ) );
				return SRESULT_WAIT;
			}
			if ( AcademyBehavior( ) &&
				 jkx::TuskenPatrolJK3( jkxWeaponFire::Equipped( *this ), spawnArgs.GetBool( "alt_fire" ) ) ) {
				// Patrol resumes the current goal at a walk after the look expires.
				if ( move.fl.moving && !move.fl.noWalk ) {
					move.fl.idealRunning = false;
				}
				return SRESULT_WAIT;
			}
			Investigate( );
			UpdateAction( );
			return SRESULT_WAIT;
		}
	}
	spawnArgs.Delete( "investigateUntil" );
	spawnArgs.Delete( "investigateWalk" );
	if ( AcademyBehavior( ) && painTime > gameLocal.time &&
		 jkx::TuskenPatrolJK3( jkxWeaponFire::Equipped( *this ), spawnArgs.GetBool( "alt_fire" ) ) ) {
		return SRESULT_WAIT;
	}
	if ( SpecialistDanger( *this ) && CheckCombatDanger( ) ) {
		return SRESULT_WAIT;
	}
	// The attack state also visits NPC_CheckEnemyExt while the target lives.
	ReconsiderPlayerSP( );
	// Raven's NPC_RunBehavior sends eligible SCF_NO_GROUPS actors to the troop
	// controller before ordinary sniper and grenadier selection. Tusken and Noghri
	// weapons bypass that formation check even when the flag is set.
	if ( !gameLocal.isMultiplayer && !ForcedMarch( ) && !spawnArgs.GetBool( "force_fire" ) &&
		 ( ( AcademyBehavior( ) && ( BobaUpdate( ) || RocketTrooperJK3( ) ) ) || RangedAttackJK3( ) ||
		   ( AcademyBehavior( ) && TuskenAttackJK3( ) ) ) ) {
		return SRESULT_WAIT;
	}
	if ( CheckSurrender( ) || UpdateWeaponGoal( ) ) {
		return SRESULT_WAIT;
	}
	if ( spawnArgs.GetBool( "weapon_none" ) && !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_hunt_and_kill" ) ) {
		TurnToward( enemy.lastKnownPosition );
	} else if ( spawnArgs.GetBool( "weapon_none" ) && !spawnArgs.GetInt( "navgoal_riding_goal" ) ) {
		const int surrenderTime = spawnArgs.GetInt( "surrenderTime" );
		if ( surrenderTime > gameLocal.time ) {
			TurnToward( enemy.lastKnownPosition );
			return SRESULT_WAIT;
		}
		if ( jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) ) {
			// Only Academy's NPC_StartFlee checks this before BSET_FLEE.
			// Do not cancel a running escape or a scripted BS_FLEE order.
			if ( AcademyBehavior( ) && spawnArgs.GetBool( "no_flee" ) ) {
				return SRESULT_WAIT;
			}
			if ( ActivateBehaviorSlot( "fleescript" ) ) {
				return SRESULT_WAIT;
			}
			JawaFleeSoundJK3( );
			ReleaseCombatPoint( );
			if ( !MoveToRetreatPoint( ) ) {
				spawnArgs.SetVector( "investigateGoal", enemy.ent->GetPhysics( )->GetOrigin( ) );
				spawnArgs.SetVector( "fleeGoal", enemy.ent->GetPhysics( )->GetOrigin( ) );
				spawnArgs.Delete( "fleeGoalEntity" );
				spawnArgs.SetBool( "fleeOnWaypoints", true );
			} else {
				spawnArgs.Delete( "fleeOnWaypoints" );
			}
			spawnArgs.SetInt( "attackDelay", gameLocal.time + DecisionDelay( 500, 2500 ) );
			spawnArgs.SetInt( "flee", gameLocal.time + DecisionDelay( 5000, 10000 ) );
			spawnArgs.SetInt( "panic", gameLocal.time + DecisionDelay( 1000, 4000 ) );
			spawnArgs.SetInt( "duck", gameLocal.time );
			spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::RETREAT ) );
		}
		if ( spawnArgs.GetBool( "fleeOnWaypoints" ) ) {
			UpdateFleeOrder( );
			return SRESULT_WAIT;
		}
	} else {
		UpdateInfantryCombat( );
		return SRESULT_WAIT;
	}
	UpdateAction( );
	return SRESULT_WAIT;
}

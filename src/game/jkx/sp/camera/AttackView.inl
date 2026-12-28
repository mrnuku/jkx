// Copyright (C) 2026 JKX
#pragma once
#include "AttackView.h"
#include "../weapon/SaberInput.h"
#include "../../jk3/weapon/SaberEquipment.h"

namespace jkx {
static idCVar d_slowmodeath( "d_slowmodeath", "3", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
							 "Campaign special death camera level" );

static attackClockSP_t AttackClockSP( const idAnimBlend &pose ) {
	const int end = pose.GetEndTime( );
	return { pose.Length( ), end > gameLocal.time ? end - gameLocal.time : 0 };
}

static bool GrappleCameraJK3SP( const char *legs ) {
	const char *const poses[] = { "BOTH_PLAYER_PA_1", "BOTH_PLAYER_PA_2", "BOTH_PLAYER_PA_3", "BOTH_PLAYER_PA_3_FLY",
								  "BOTH_KYLE_PA_1",	  "BOTH_KYLE_PA_2",	  "BOTH_KYLE_PA_3" };
	for ( const char *pose : poses ) {
		if ( !idStr::Icmp( legs, pose ) ) {
			return true;
		}
	}
	return false;
}

static jkxNPC *ViewActorSP( idCamera *camera ) {
	if ( gameLocal.isMultiplayer || !camera || !camera->IsType( jkxMouseCamera::Type ) ) {
		return NULL;
	}
	idEntity *target = static_cast<jkxMouseCamera *>( camera )->GetViewEntity( );
	return target && target->IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( target ) : NULL;
}

static float RemoteHeightSP( const jkxNPC &actor ) {
	// Raven uses a fixed eye offset for the small controllable droids.
	const char *kind	 = actor.spawnArgs.GetString( "npc_class" );
	const char *droids[] = { "gonk", "interrogator", "sentry", "probe", "mouse", "r2d2", "r5d2" };
	for ( const char *droid : droids ) {
		if ( !idStr::Icmp( kind, droid ) ) {
			return 4.0f;
		}
	}
	return actor.GetEyePosition( ).z - actor.GetPhysics( )->GetOrigin( ).z - 24.0f;
}

static void AttackViewSP( idPlayer &player, jkxNPC *remote, float &range, float &angle, float &pitchOffset ) {
	const gameTitle_t title = CampaignTitle( player.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( title == TITLE_UNSET || player.health <= 0 || gameLocal.GetLocalPlayer( ) != &player ||
		 player.IsInVehicle( ) || gameLocal.inCinematic || gameLocal.GetCamera( ) ) {
		return;
	}
	if ( remote && ( remote->GetGameTitle( ) != GAME_JK3 || !remote->spawnArgs.GetBool( "playerControlled" ) ) ) {
		return;
	}
	idActor				 &actor		 = remote ? static_cast<idActor &>( *remote ) : static_cast<idActor &>( player );
	idAnimator			 &animator	 = *actor.GetAnimator( );
	const idAnimBlend	 &upper		 = *animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const idAnimBlend	 &lower		 = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char			 *torso		 = upper.AnimFullName( );
	const char			 *legs		 = lower.AnimFullName( );
	const attackClockSP_t torsoClock = AttackClockSP( upper );
	const attackClockSP_t legClock	 = AttackClockSP( lower );
	const attackClockSP_t mixed		 = { torsoClock.length, legClock.remaining };
	saberMoveName_t		  move		 = LS_NONE;
	if ( remote && remote->IsType( jkxJedi::Type ) ) {
		const jkxSaberMoveController &moves = static_cast<jkxJedi *>( remote )->HeldMoves( );
		if ( moves.Committed( ) ) {
			move = moves.Current( );
		}
	} else if ( !remote && player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
		const jkxSaberMoveController &moves = static_cast<jkxWeaponSaber *>( player.weapon )->HeldMoves( );
		if ( moves.Committed( ) ) {
			move = moves.Current( );
		}
	}
	const bool rear = RearCutSP( move ) && !idStr::Icmp( torso, saberMoveData[ move ].anim );
	const bool wall = !idStr::Icmp( torso, "BOTH_WALL_FLIP_BACK1" ) || !idStr::Icmp( torso, "BOTH_WALL_FLIP_BACK2" );
	if ( title == GAME_JK2 ) {
		// G_CheckClampUcmd consumes the rear move even if its pose was interrupted.
		if ( RearCutSP( move ) ? rear : wall ) {
			range += mixed.PullBack( );
		}
		return;
	}
	// Academy samples the upper channel only for this super break.
	if ( !idStr::Icmp( torso, "BOTH_LK_DL_S_T_SB_1_W" ) ) {
		range += torsoClock.PullBack( );
		return;
	}
	if ( !idStr::Icmp( torso, "BOTH_A6_FB" ) || !idStr::Icmp( torso, "BOTH_A6_LR" ) ) {
		// The dual attack angle lock precedes the later LS_DUAL_FB case.
		return;
	}
	if ( !idStr::Icmp( legs, "BOTH_ROLL_STAB" ) ) {
		// A stored offhand mask survives holstering. Only a lit second saber frames the roll.
		if ( actor.spawnArgs.GetBool( "saber_active", "1" ) && actor.spawnArgs.GetInt( "sab_mask2" ) &&
			 SaberDefinition( actor.spawnArgs.GetString( "sab_secondary" ) ) ) {
			range += legClock.PullBack( );
		}
	} else if ( !idStr::Icmp( torso, "BOTH_FORCE_DRAIN_GRAB_START" ) ) {
		angle += mixed.Progress( ) * 90.0f;
	} else if ( !idStr::Icmp( torso, "BOTH_FORCE_DRAIN_GRAB_HOLD" ) ) {
		angle += 90.0f;
	} else if ( !idStr::Icmp( torso, "BOTH_FORCE_DRAIN_GRAB_END" ) ) {
		angle += 90.0f - mixed.Progress( ) * 90.0f;
	} else if ( !idStr::Icmp( legs, "BOTH_FORCE_DRAIN_GRABBED" ) ) {
		// The victim is locked too, but only the attacker gets the orbit.
		return;
	} else if ( GrappleCameraJK3SP( legs ) ) {
		if ( !remote && CircleGrappleJK3SP( d_slowmodeath.GetInteger( ) ) && legClock.remaining > 0 ) {
			range += legClock.PullBack( );
			angle += legClock.Progress( ) * 360.0f;
		}
	} else if ( !idStr::Icmp( legs, "BOTH_GETUP_BROLL_B" ) || !idStr::Icmp( legs, "BOTH_GETUP_FROLL_B" ) ||
				move == LS_DUAL_FB ) {
		range += legClock.PullBack( );
	} else if ( RearCutSP( move ) ) {
		if ( rear ) {
			range += legClock.PullBack( );
		}
	} else if ( wall || !idStr::Icmp( legs, "BOTH_FORCEWALLRUNFLIP_END" ) ||
				!idStr::Icmp( legs, "BOTH_FORCEWALLREBOUND_BACK" ) ) {
		range += legClock.PullBack( );
	} else if ( !remote && !idStr::Icmp( torso, "BOTH_A6_SABERPROTECT" ) ) {
		const float distance = torsoClock.Protect( );
		range += distance;
		pitchOffset += distance * 0.5f;
	}
}
} // namespace jkx

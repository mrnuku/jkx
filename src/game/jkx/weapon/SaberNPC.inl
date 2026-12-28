// Copyright (C) 2026 JKX
#include "../jk3/weapon/SaberNPC.h"
#include "../jk3mp/SaberAttack.h"

// PM_CanBackstab and PM_CheckEnemyPresence deliberately use the first
// player-solid obstruction. A teammate also counts in predicted movement.
bool jkxSaberMoveController::SaberTargetMP( idActor &actor, const idVec3 &direction, bool mirror, bool academy ) {
	const idVec3 origin = jkx::OutcastActorOrigin( actor );
	const idVec3 extent = mirror ? idVec3( 12, 12, 12 ) : idVec3( 15, 15, 8 );
	trace_t		 hit;
	gameLocal.TraceBounds( &actor, hit, origin, origin + direction * ( mirror ? 100.0f : 128.0f ),
						   idBounds( -extent, extent ), MASK_PLAYERSOLID, &actor );
	if ( hit.fraction >= 1.0f || hit.c.entityNum < 0 || hit.c.entityNum >= ENTITYNUM_WORLD ) {
		return false;
	}
	idEntity *target = gameLocal.entities[ hit.c.entityNum ];
	return target && ( target->IsType( idPlayer::Type ) || ( academy && target->IsType( idAI::Type ) ) );
}

saberMoveName_t jkxSaberMoveController::DualAttackNPCJK3SP( idActor &actor, saberMoveName_t move, int rank,
															bool controlled ) {
	// In SP the dual branch in PM_SetSaberMove starts at LS_S_TL2BR,
	// so the ordinary strike and back-attack cases inside it are unreachable.
	if ( !NPCMirrorOpeningJK3SP( move ) || !actor.IsType( jkxNPC::Type ) ) {
		return move;
	}
	if ( !controlled &&
		 rank < jk2::RANK_LT_COMM + jk2::RandomInteger( gameLocal.random, jk2::RANK_CAPTAIN + 3 - jk2::RANK_LT_COMM ) &&
		 !ForceClass( actor, "alora" ) ) {
		return move;
	}
	const bool			  across = move != LS_S_T2B;
	const saberMoveName_t mirror = across ? LS_DUAL_LR : LS_DUAL_FB;
	if ( HiltBlocksAttackJK3( actor, mirror ) ) {
		return move;
	}
	const idVec3 origin = OutcastActorOrigin( actor );
	idEntity	*nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( &actor, idBounds( origin ).Expand( 150.0f ), MASK_ALL, nearby,
														MAX_GENTITIES );
	bool	  positive = false;
	bool	  negative = false;
	for ( int i = 0; i < count; ++i ) {
		if ( !static_cast<jkxNPC &>( actor ).ValidOpponentSP( nearby[ i ] ) ) {
			continue;
		}
		const idVec3 target	   = nearby[ i ]->IsType( idActor::Type )
									 ? OutcastActorOrigin( *static_cast<idActor *>( nearby[ i ] ) )
									 : nearby[ i ]->GetPhysics( )->GetOrigin( );
		idVec3		 direction = target - origin;
		if ( direction.Normalize( ) > 150.0f ) {
			continue;
		}
		const float dot = direction * actor.viewAxis[ across ? 1 : 0 ];
		positive |= dot >= 0.75f;
		negative |= dot <= -0.75f;
		if ( positive && negative ) {
			return mirror;
		}
	}
	return move;
}

static saberMoveName_t NPCMirrorCutJK3MP( idActor &actor, int style, saberMoveName_t move ) {
	if ( style != 6 ) {
		return move;
	}
	const bool special =
		SpecialAttackForVariant( actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
								 gameVariant_t::JK3MP ) ||
		SpecialAttackForVariant( actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ),
								 gameVariant_t::JK3MP );
	const saberMoveName_t mirror = MirrorCutJK3MP( move, style, false, special );
	if ( mirror == LS_NONE || HiltBlocksAttackJK3( actor, mirror ) ) {
		return move;
	}
	const idMat3 yaw	   = idAngles( 0, actor.viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( );
	const idVec3 direction = mirror == LS_DUAL_LR ? -yaw[ 1 ] : yaw[ 0 ];
	return jkxSaberMoveController::SaberTargetMP( actor, direction, true, true ) &&
				   jkxSaberMoveController::SaberTargetMP( actor, -direction, true, true )
			   ? mirror
			   : move;
}

namespace {
struct npcSaberPose_t {
	idActor &actor;

	bool operator( )( int anim, int blend, bool both ) const {
		actor.GetAnimator( )->PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, blend );
		if ( both ) {
			actor.GetAnimator( )->PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, blend );
		}
		return true;
	}
};
}

bool jkxSaberMoveController::AttackNPCJK3MP( idActor &actor, saberMoveName_t move, int style ) {
	if ( gameLocal.isClient || gameLocal.GameVariant( ) != gameVariant_t::JK3MP || !actor.IsType( jkxNPC::Type ) ||
		 actor.health <= 0 || Paired( ) || gameLocal.time < releaseEnd || !actor.spawnArgs.GetBool( "saber_active" ) ) {
		return false;
	}
	const saberMoveName_t next =
		NPCSaberNextJK3MP( current, false, saberMoveData[ current ].chainAttack, saberMoveData[ current ].chainIdle );
	if ( Phase( move ) != PHASE_RECOIL ) {
		if ( !NPCSaberCanAttackJK3MP( style, actor.spawnArgs.GetInt( "saberHolstered" ),
									  actor.spawnArgs.GetBool( "saberInFlight" ) ) ) {
			return false;
		}
		// The AI supplies a directional opener. Only a fresh swing starts
		// there. During a chain PM_WeaponLightsaber uses the requested cut
		// to choose the transition from the previous end quadrant.
		if ( Phase( move ) == PHASE_START || move == LS_A_BACK || move == LS_A_BACK_CR || move == LS_A_BACKSTAB ) {
			move = NPCMirrorCutJK3MP( actor, style, move );
			if ( current != LS_READY ) {
				move = Successor( actor, true, SABER_T, style, NPCSaberIntentJK3MP( move ), true );
			}
		} else if ( !NPCSaberAcceptJK3MP( current, move, false, next ) ) {
			return false;
		}
	}
	const npcSaberPose_t bind		= { actor };
	const bool			 stationary =
		actor.GetPhysics( )->HasGroundContacts( ) && actor.GetPhysics( )->GetLinearVelocity( ).LengthSqr( ) < 1.0f;
	if ( !Play( actor, move, style, stationary, false, Phase( move ) == PHASE_RECOIL ? BLADE_CONTACT : ADVANCE, 0.0f,
				bind ) ) {
		return false;
	}
	actor.spawnArgs.SetInt( "saberMove", current );
	actor.spawnArgs.SetInt( "weaponUntil", endTime );
	return true;
}

void jkxSaberMoveController::UpdateNPCJK3MP( idActor &actor, int style ) {
	if ( gameLocal.isClient || gameLocal.GameVariant( ) != gameVariant_t::JK3MP || !actor.IsType( jkxNPC::Type ) ) {
		return;
	}
	const int  holstered = actor.spawnArgs.GetInt( "saberHolstered" );
	const bool flight	 = actor.spawnArgs.GetBool( "saberInFlight" );
	const bool active = actor.health > 0 && !actor.IsHidden( ) && actor.spawnArgs.GetBool( "saber_active" );
	if ( Paired( ) || actor.spawnArgs.FindKey( "saberLockRelease" ) ) {
		if ( UpdateSaberLock( actor, !active || flight || holstered > 1 ) ) {
			return;
		}
		actor.spawnArgs.Delete( "saberLockRelease" );
	}
	if ( current != LS_READY ) {
		// PM_WeaponLightsaber commits the start to its matching strike. A new
		// pain or defensive animation owns the torso and cancels that chain.
		const bool interrupted = !active || !NPCSaberCanAttackJK3MP( style, holstered, flight ) ||
								 actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) !=
									 actor.GetAnimator( )->GetAnim( Clip( current, style ) );
		if ( interrupted || !Committed( ) ) {
			const saberMoveName_t next = NPCSaberNextJK3MP( current, interrupted, saberMoveData[ current ].chainAttack,
															saberMoveData[ current ].chainIdle );
			if ( next <= LS_READY || !AttackNPCJK3MP( actor, next, style ) ) {
				if ( actor.spawnArgs.GetInt( "weaponUntil" ) == endTime ) {
					actor.spawnArgs.SetInt( "weaponUntil", 0 );
				}
				if ( actor.spawnArgs.GetInt( "saberMove" ) == current ) {
					actor.spawnArgs.SetInt( "saberMove", LS_READY );
				}
				RestoreMove( LS_READY, 0, 0, 0 );
			}
		}
	}
	const bool dual = *actor.spawnArgs.GetString( "saber2" ) && ActorHiltJK3( actor, true );
	for ( int i = 0; i < 16; ++i ) {
		idVec3 base;
		idVec3 tip;
		if ( !active || !NPCHeldBladeJK3MP( i, holstered, flight, dual ) ||
			 !static_cast<jkxNPC &>( actor ).ArenaBladeJK3MP( i, base, tip ) ) {
			if ( histories[ i ].frame >= 0 ) {
				ResetBladeSample( i );
			}
			continue;
		}
		SubmitBlade( actor, base, tip, style, Committed( ), i, false );
	}
}

void jkxSaberMoveController::ResolveNPCJK3MP( ) {
	if ( !arenaNPCBlades.Num( ) ) {
		return;
	}
	for ( int i = arenaNPCBlades.Num( ) - 1; i >= 0; --i ) {
		const heldBlade_t &blade = arenaNPCBlades[ i ];
		idActor			  *actor = blade.actor.GetEntity( );
		if ( !actor || actor->health <= 0 || !actor->spawnArgs.GetBool( "saber_active" ) ||
			 &static_cast<jkxNPC *>( actor )->ArenaSaberMoves( ) != blade.controller ||
			 blade.controller->histories[ blade.index ].frame != gameLocal.framenum ) {
			arenaNPCBlades.RemoveIndex( i );
		}
	}
	arenaNPCBlades.Sort( CompareWielders );
	idList<contactPass_t> passes;
	passes.SetNum( arenaNPCBlades.Num( ) );
	for ( int i = 0; i < arenaNPCBlades.Num( ); ++i ) {
		const heldBlade_t &blade = arenaNPCBlades[ i ];
		contactPass_t	  &pass	 = passes[ i ];
		if ( blade.controller->Paired( ) ) {
			pass.blocked = true;
			continue;
		}
		TraceSaberDamage( blade, pass, false, true );
		CheckBodyParry( blade, pass );
		if ( blade.controller->Paired( ) ) {
			pass.blocked = true;
			continue;
		}
		if ( pass.guard.defender >= 0 ) {
			idActor *guard = heldBlades[ pass.guard.defender ].actor.GetEntity( );
			if ( guard && guard->IsType( jkxMultiplayerPlayer::Type ) ) {
				jkxMultiplayerPlayer &player = *static_cast<jkxMultiplayerPlayer *>( guard );
				player.SaberClash( pass.guard.crossing );
				const saberMoveName_t reaction = pass.bodyParry != LS_NONE ? pass.bodyParry : pass.bladeParry;
				if ( reaction != LS_NONE && player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
					static_cast<jkxWeaponSaber *>( player.weapon )->PlayBladeReaction( reaction );
				}
				pass.blocked = true;
			}
		}
		if ( pass.blocked ) {
			idActor &actor = *blade.actor.GetEntity( );
			ArenaSaberEvent( actor, jk2::SEF_BLOCKED );
			if ( blade.controller->Phase( ) == PHASE_STRIKE ) {
				blade.controller->AttackNPCJK3MP( actor, SaberBounceForAttack( saberMoveData[ blade.move ].startQuad ),
												  blade.style );
			}
		}
		PrepareSaberDamage( blade, pass );
	}
	MergeSaberDamageMP( passes, arenaNPCBlades );
	for ( int i = 0; i < arenaNPCBlades.Num( ); ++i ) {
		if ( !arenaNPCBlades[ i ].controller->Paired( ) ) {
			ApplySaberDamage( arenaNPCBlades[ i ], passes[ i ] );
		}
	}
	arenaNPCBlades.SetNum( 0 );
}

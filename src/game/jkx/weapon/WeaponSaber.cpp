// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../jk3sp/weapon/Combat.h"
#include "../jk3sp/force/SaberPose.h"
#include "../mp/SaberLoadout.h"
#include "../common/gamesys/Animation.h"
#include "../gamesys/Jump.h"
#include "../ai/AlertEvents.h"
#include "../ai/Jedi.h"
#include "../jk3/weapon/SaberEquipment.h"
#include "../mp/SaberSnapshot.h"
#include "SaberWrist.h"
#include "SaberReturn.h"
#include "SaberPulse.h"
#include "HiltAnimation.h"
#include "../movement/Gait.h"
#include "../jk3sp/weapon/SaberControl.inl"
#include "../OutcastRandom.h"
#include "../../Weapon.h"
#include "SaberOffense.h"
#include "JK2CombatPolicy.h"
#include "SaberBlade.h"
#include "../force/Powers.h"
#include "../sp/force/Eligibility.h"
#include "../sp/force/Stats.h"
#include "ForceSpeed.h"
#include "ForcePresentation.h"
#include "WeaponSaber.h"
#include "../jk3sp/weapon/SaberCombat.h"
#include "../sp/StrongMomentum.h"
#include "../sp/PlayerPain.h"
#include "../sp/weapon/Trigger.h"
#include "../sp/weapon/MissileImpact.inl"
#include "BoltProjectile.h"
#include "../sp/weapon/SaberMissile.inl"
#include "../gamesys/Timer.h"
#include "../combat/Pain.h"
#include "WeaponIdentity.h"
#include "../movement/Movement.h"
#include "../jk3sp/Movement.h"
#include "../jk3sp/Grab.h"
#include "../sp/MovementSpeed.h"
#include "../sp/script/ScriptAnimation.h"
#include "../sp/LookEnemy.h"
#include "../sp/Look.h"
#include "../sp/ai/Perception.h"
#include "LooseSaber.h"
#include "../mp/Animation.h"
#include "../mp/Player.h"
#include "SaberPlayback.h"
#include "../mp/SaberVisibility.h"
#include "../jk2mp/SaberAttack.h"
#include "../mp/SaberGuard.h"
#include "../jk3mp/SaberAttack.h"

static idCVar saberStyle( "saberStyle", "2", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
						  "JK2 saber stance: 1 fast, 2 medium, 3 strong", 1, 3 );

static idCVar g_saberMoveSpeed( "g_saberMoveSpeed", "1", CVAR_GAME | CVAR_FLOAT | CVAR_CHEAT,
								"Campaign movement multiplier during saber attacks and spins" );

static idCVar g_saberAutoBlocking( "g_saberAutoBlocking", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE | CVAR_CHEAT,
								   "Automatically block incoming saber attacks and blaster bolts" );

static idCVar g_saberAutoAim( "g_saberAutoAim", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE | CVAR_CHEAT,
							  "Select saber attacks based on the opponent's position" );

// G_ValidateLookEnemy uses horizontal facing and a three-second window for ordinary corpses.
static bool ValidLookCorpse( const idActor &actor, const idVec3 &offset, const idVec3 &forward ) {
	if ( actor.spawnArgs.GetString( "message" )[ 0 ] ) {
		return true;
	}
	const int	deathTime = actor.spawnArgs.GetInt( "deathTime", "-1" );
	idVec3		horizontal( offset.x, offset.y, 0.0f );
	const float distance = horizontal.Normalize( );
	return deathTime >= 0 && gameLocal.time - deathTime <= 3000 && distance <= 16384.0f && horizontal * forward > 0.2f;
}

// G_ChooseLookEnemy ranks visible opponents by distance, facing and combat interest.
static idActor *SaberLookEnemy( idPlayer &player, const idVec3 &origin, const idVec3 &forward ) {
	const float radius = 256.0f;
	idEntity   *nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( &player, idBounds( origin ).Expand( radius ), MASK_ALL, nearby,
														MAX_GENTITIES );
	idActor	 *best	= NULL;
	float	  bestRating = 0.0f;
	idVec3	  eye;
	jk2::ActorSightPose( player, eye, NULL, false );
	for ( int i = 0; i < count; ++i ) {
		idEntity *entity = nearby[ i ];
		if ( !entity->IsType( idAI::Type ) || entity->fl.notarget || entity->IsHidden( ) ) {
			continue;
		}
		idAI &actor = *static_cast<idAI *>( entity );
		if ( actor.team == player.team || !gameLocal.InPlayerPVS( &actor ) ) {
			continue;
		}
		const idVec3 point	   = jkx::OutcastActorOrigin( actor );
		idVec3		 direction = point - origin;
		if ( actor.health <= 0 && ( !jkx::LookAtCorpse( player.GetGameTitle( ) == jkx::GAME_JK3,
														player.usercmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ),
														player.usercmd.flags & UCF_SABER_BLOCK ) ||
									!ValidLookCorpse( actor, direction, forward ) ) ) {
			continue;
		}
		const float	 distance  = direction.Normalize( );
		float		 rating	   = ( 1.0f - distance / radius ) * ( 1.0f + direction * forward );
		if ( actor.health <= 0 ) {
			rating *= actor.spawnArgs.GetString( "message" )[ 0 ] ? 0.5f : 0.1f;
		}
		if ( jkx::HasEquippedSaber( actor ) ) {
			rating *= 2.0f;
		}
		if ( actor.GetEnemy( ) == &player ) {
			rating *= 2.0f;
		} else {
			const int remaining = actor.spawnArgs.GetInt( "blockedSpeechDebounceTime" ) - gameLocal.time;
			if ( remaining > -6000 ) {
				rating *= 1.0f + idMath::ClampFloat( 0.0f, 0.5f, ( remaining + 6000 ) / 20000.0f );
			}
		}
		if ( rating > bestRating &&
			 ( player.CanSeeFrom( eye, point, false ) || player.CanSeeFrom( eye, &actor, false ) ) ) {
			bestRating = rating;
			best	   = &actor;
		}
	}
	return best;
}

static bool KeepLookEnemy( idPlayer &player, idActor &enemy, const idVec3 &origin ) {
	if ( enemy.IsHidden( ) || enemy.fl.notarget || enemy.team == player.team ) {
		return false;
	}
	const idVec3 point	= jkx::OutcastActorOrigin( enemy );
	const idVec3 offset = point - origin;
	const idVec3 forward = idAngles( 0, player.viewAngles.yaw, 0 ).ToForward( );
	if ( enemy.health <= 0 && !ValidLookCorpse( enemy, offset, forward ) ) {
		return false;
	}
	if ( offset.x * offset.x + offset.y * offset.y <= Square( 256.0f ) && idMath::Fabs( offset.z ) <= 384.0f ) {
		return true;
	}
	if ( offset * forward <= 0.0f ) {
		return false;
	}
	idVec3 eye;
	jk2::ActorSightPose( player, eye, NULL, false );
	return player.CanSeeFrom( eye, point, false ) || player.CanSeeFrom( eye, &enemy, false );
}

static int FindLocalInterestPointSP( idPlayer &player );
static idItem *FindLookItem( idPlayer &player, const idVec3 &origin, const idVec3 &forward );

static void UpdatePlayerLookEnemy( idPlayer &player, bool paired, bool backstab ) {
	if ( paired ) {
		player.spawnArgs.Delete( "scriptLookSpawnId" );
		player.spawnArgs.SetInt( "lookTargetClearTime", gameLocal.time + 1000 );
		return;
	}
	if ( player.health <= 0 || gameLocal.time <= player.spawnArgs.GetInt( "lookTargetClearTime" ) ) {
		return;
	}
	idActor *previous = jkx::PlayerLookEnemy( player );
	if ( previous && backstab ) {
		return;
	}
	// Q3_LookTarget passes a zero debounce, so the next eligible player
	// scan replaces its choice. A scripted gaze never changes combat aim.
	player.spawnArgs.Delete( "scriptLookSpawnId" );
	const idVec3 origin	 = jkx::OutcastActorOrigin( player );
	const idVec3 forward = idAngles( 0, player.viewAngles.yaw, 0 ).ToForward( );
	idActor		*next	 = SaberLookEnemy( player, origin, forward );
	if ( !next && previous && KeepLookEnemy( player, *previous, origin ) ) {
		next = previous;
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "SABER_LOOK_RETAIN t=%d enemy=%s\n", gameLocal.time, previous->GetName( ) );
		}
	}
	if ( next ) {
		player.spawnArgs.Delete( "lookInterest" );
		player.spawnArgs.Delete( "lookItem" );
		player.spawnArgs.SetInt( "lookEnemy", gameLocal.GetSpawnId( next ) );
		player.spawnArgs.SetInt( "lookTargetClearTime", gameLocal.time + 1000 );
	} else {
		player.spawnArgs.Delete( "lookEnemy" );
		// ClientThink_real checks points of interest before pickups. The timer
		// debounces a change of target, not a repeat visit to the same point.
		const int point = FindLocalInterestPointSP( player );
		const int prior = player.spawnArgs.GetInt( "lookInterest", "-1" );
		if ( point >= 0 ) {
			player.spawnArgs.Delete( "lookItem" );
			if ( point != prior ) {
				player.spawnArgs.SetInt( "lookInterest", point );
				player.spawnArgs.SetInt( "lookTargetClearTime", gameLocal.time + 1000 );
			}
			return;
		}
		player.spawnArgs.Delete( "lookInterest" );
		// A pickup can attract the head but must never become a combat target.
		idItem	 *item	 = FindLookItem( player, origin, forward );
		const int target = item ? gameLocal.GetSpawnId( item ) : 0;
		if ( previous || prior >= 0 || target != player.spawnArgs.GetInt( "lookItem" ) ) {
			player.spawnArgs.SetInt( "lookItem", target );
			player.spawnArgs.SetInt( "lookTargetClearTime", gameLocal.time + 1000 );
			if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				gameLocal.Printf( "PLAYER_LOOK_ITEM t=%d item=%s\n", gameLocal.time, item ? item->GetName( ) : "none" );
			}
		}
	}
	if ( next != previous && cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "SABER_LOOK t=%d old=%s new=%s\n", gameLocal.time, previous ? previous->GetName( ) : "none",
						  next ? next->GetName( ) : "none" );
	}
}

static bool PlayerSaberOpticsActive( idPlayer &player ) {
	return player.IsZoomed( ) || player.spawnArgs.GetBool( "binoculars_active" ) ||
		   player.spawnArgs.GetBool( "goggles_active" );
}

#include "../movement/Crouch.h"
#include "../sp/weapon/SaberInput.h"
#include "../sp/weapon/SaberResponse.inl"
#include "SaberSuperBreak.h"
#include "../sp/weapon/SaberTarget.inl"

static bool DownForSaberAttack( idActor &actor ) {
	return jkx::DownForCutSP( actor, false );
}

static jkx::saberMoveName_t AimedPlayerCut( idPlayer &player, int style, bool advancing ) {
	if ( player.IsType( jkxMultiplayerPlayer::Type ) ) {
		return jkx::LS_NONE;
	}
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	if ( !g_saberAutoAim.GetBool( ) ) {
		if ( advancing ) {
			return jkx::LS_NONE;
		}
		const jkx::saberMoveName_t cut =
			static_cast<jkx::saberMoveName_t>( jkx::LS_A_TL2BR + jk2::RandomInteger( gameLocal.random, 7 ) );
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "SABER_NEUTRAL t=%d random=%s\n", gameLocal.time, jkx::saberMoveData[ cut ].anim );
		}
		return cut;
	}
	const idVec3		 origin = jkx::OutcastActorOrigin( player );
	const idMat3		 axes	= idAngles( 0, player.viewAngles.yaw, 0 ).ToMat3( );
	idActor				*enemy	= jkx::PlayerLookEnemy( player );
	jkx::saberMoveName_t cut	= jkx::LS_NONE;
	if ( advancing && ( !enemy || jkx::HasEquippedSaber( *enemy ) ) ) {
		return jkx::LS_NONE;
	}
	if ( enemy ) {
		idVec3 eyes;
		jk2::ActorSightPose( *enemy, eyes, NULL, false );
		idVec3			   direction = eyes - origin;
		const float		   eyeHeight = direction.z;
		const float		   distance	 = direction.Normalize( );
		const float		   facing	 = direction * axes[ 0 ];
		const bool		   crouched	 = player.IsCrouching( ) || player.usercmd.upmove < 0;
		if ( jkx::OverheadCutSP(
				 academy, facing, distance, eyeHeight, jkx::DownForCutSP( *enemy, academy ),
				 academy &&
					 jkx::CrouchPoseJK3( enemy->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) ) ) ) {
			cut = jkx::LS_A_T2B;
		} else if ( facing > 0.0f ) {
			jkx::saberMoveName_t centered = jkx::LS_A_T2B;
			if ( style == 1 && crouched && ( !academy || !cvarSystem->GetCVarBool( "g_saberNewControlScheme" ) ) ) {
				const int replacement = academy ? jkx::HiltAttackJK3( player.spawnArgs, "lungeAtkMove" ) : -1;
				if ( replacement != jkx::LS_NONE ) {
					centered = replacement < 0 ? jkx::LS_A_LUNGE : static_cast<jkx::saberMoveName_t>( replacement );
				}
			};
			if ( advancing ) {
				centered = jk2::RandomInteger( gameLocal.random, 2 ) ? jkx::LS_A_TR2BL : jkx::LS_A_TL2BR;
			}
			cut = jkx::FrontalSaberCut( -( direction * axes[ 1 ] ), direction.z, centered );
		} else if ( !advancing && enemy->GetPhysics( )->HasGroundContacts( ) &&
					( !academy || ( player.GetPhysics( )->HasGroundContacts( ) &&
									!jkx::HiltRestrictsMovementJK3( player.spawnArgs, "noBackAttack" ) ) ) ) {
			if ( jkx::FastRearStabSP( style, academy ) ) {
				if ( facing < -0.75f && distance < 128.0f && !crouched ) {
					cut = jkx::LS_A_BACKSTAB;
				}
			} else if ( style > 1 && pm_thirdPerson.GetBool( ) && !PlayerSaberOpticsActive( player ) ) {
				cut = crouched ? jkx::LS_A_BACK_CR : jkx::LS_A_BACK;
			}
		}
	} else if ( idMath::Fabs( idMath::AngleNormalize180( player.viewAngles.pitch ) ) > 30.0f ) {
		cut = jkx::LS_A_T2B;
	}
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "%s t=%d enemy=%s cut=%d\n", advancing ? "SABER_ADVANCE_AIM" : "SABER_NEUTRAL",
						  gameLocal.time, enemy ? enemy->GetName( ) : "none", int( cut ) );
	}
	return cut;
}

// PM_GettingUpFromKnockDown groups these landings with the ordinary
// falls for both standing and crouched recovery.
int jkx::ReleaseFallJK3( const char *clip ) {
	if ( !idStr::Icmp( clip, "BOTH_PLAYER_PA_3_FLY" ) ) {
		return 2;
	}
	if ( !idStr::Icmp( clip, "BOTH_RELEASED" ) ) {
		return 4;
	}
	if ( !idStr::Icmp( clip, "BOTH_LK_DL_ST_T_SB_1_L" ) ) {
		return 5;
	}
	return 0;
}

// The player owns the fall so that losing or switching the saber cannot cancel recovery.
static bool UpdateParryFall( idPlayer &player ) {
	const int held = player.spawnArgs.GetInt( "parryFallPose" );
	if ( !held ) {
		return false;
	}
	idAnimator		  &animator	 = *player.GetAnimator( );
	const idAnimBlend &legs		 = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool		   ownsTorso = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == held;
	const bool		   interrupted =
		!ownsTorso || legs.AnimNum( ) != held || player.health <= 0 || gameLocal.inCinematic || player.IsInVehicle( );
	const bool staff	= player.spawnArgs.GetInt( "staffFallPose" ) == held;
	int		   deadline = legs.GetEndTime( );
	const jkx::gameVariant_t variant  = jkx::GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer );
	const char				*name	  = legs.AnimFullName( );
	const int				 special  = variant == jkx::gameVariant_t::JK3SP ? jkx::ReleaseFallJK3( name ) : 0;
	int						 fall	  = special;
	for ( int i = 1; !fall && i <= 5; ++i ) {
		if ( !idStr::Icmp( name, va( "BOTH_KNOCKDOWN%d", i ) ) ) {
			fall = i;
		}
	}
	const int levitation = player.spawnArgs.GetInt( "force_jump_level" );
	if ( special && !interrupted ) {
		deadline = legs.GetStartTime( ) + jkx::NominalAnimLength( animator, held ) + ( special == 5 ? 250 : 0 );
	}
	if ( !interrupted && variant == jkx::gameVariant_t::JK3SP && !gameLocal.GetCamera( ) &&
		 !player.GetPrivateCameraView( ) && !player.spawnArgs.GetBool( "script_player_locked" ) ) {
		const jkx::knockdownInput_t input = jkx::KnockdownInputJK3( name, fall, special, deadline - gameLocal.time );
		if ( input != jkx::knockdownInput_t::Free ) {
			// Leave native mouse look and the separate ProcessGenericCmd impulse path intact.
			player.usercmd.buttons &= BUTTON_MLOOK;
			player.usercmd.flags &= ~( UCF_SABER_BLOCK | UCF_GESTURE );
			// The grapple and super-break branches already own their full view locks.
			if ( input == jkx::knockdownInput_t::Locked && special != 2 && special != 5 ) {
				player.UpdateDeltaViewAngles( player.viewAngles );
			}
		}
	}
	if ( !interrupted && variant == jkx::gameVariant_t::JK3SP && fall ) {
		// G_MinGetUpTime includes the extra four seconds in both the
		// eligibility window and a staff knockdown's hold. A parry fall
		// has no extra hold. Try the roll before looking for headroom.
		const bool superBreak = special == 5;
		if ( !special && staff ) {
			deadline += 4000;
		}
		const int lead = special ? jkx::ReleaseGetUpLeadJK3( special == 2 ) : 4000 + jkx::StaffGetUpLead( levitation );
		if ( superBreak ) {
			// G_CheckClampUcmd owns facing and input throughout this loss.
			player.UpdateDeltaViewAngles( player.viewAngles );
			player.usercmd.upmove = 0;
		} else if ( gameLocal.time >= deadline - lead ) {
			const char *roll =
				jkx::RollGetupJK3( fall, player.usercmd.forwardmove, player.usercmd.rightmove, levitation );
			const int	recovery = roll ? animator.GetAnim( roll ) : 0;
			const float rate	 = jkx::GetTimeScaleMod( player );
			if ( recovery && player.StartSaberAttackPose( recovery, 0, true, held ) ) {
				player.spawnArgs.Delete( "staffFallPose" );
				player.spawnArgs.SetInt( "parryFallPose", recovery );
				jkx::SetScriptedPlaybackRate( animator, rate, true );
				if ( player.usercmd.forwardmove ) {
					player.StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, false,
											 NULL );
				}
				player.usercmd.forwardmove = 0;
				player.usercmd.rightmove   = 0;
				player.usercmd.upmove	   = 0;
				player.usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
				return true;
			}
			if ( player.usercmd.upmove > 0 ) {
				deadline -= lead;
			}
		}
	} else if ( staff ) {
		deadline += player.usercmd.upmove > 0 ? -jkx::StaffGetUpLead( levitation ) : 4000;
	}
	if ( variant == jkx::gameVariant_t::JK3SP && !idStr::Icmp( name, "BOTH_LOSE_SABER" ) ) {
		deadline += 500;
	}
	if ( interrupted || gameLocal.time >= deadline ) {
		player.spawnArgs.Delete( "staffFallPose" );
		if ( !interrupted && fall ) {
			idPhysics &physics = *player.GetPhysics( );
			idBounds   bounds  = physics.GetBounds( );
			bounds[ 1 ].z	   = idPlayer::MovementHullHeight( false );
			idClipModel standing{ idTraceModel( bounds ) };
			const bool	canStand = !gameLocal.Contents( &player, physics.GetOrigin( ), &standing, physics.GetAxis( ),
														physics.GetClipMask( ), &player );
			const char *clip = jkx::KnockdownRecovery( variant, fall, player.usercmd.upmove < 0, canStand, true,
													   player.usercmd.upmove > 0,
													   player.spawnArgs.GetInt( "force_jump_level" ), []( int count ) {
														   return jk2::RandomInteger( gameLocal.random, count );
													   } );
			const int recovery = animator.GetAnim( clip );
			if ( player.StartSaberAttackPose( recovery, 0, true, held ) ) {
				player.spawnArgs.SetInt( "parryFallPose", recovery );
				if ( !idStr::Icmpn( clip, "BOTH_FORCE_GETUP", 16 ) ) {
					player.StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, false,
											 NULL );
				}
			}
		}
		if ( player.spawnArgs.GetInt( "parryFallPose" ) == held ) {
			if ( ownsTorso ) {
				player.StopSaberAttackPose( held );
			}
			player.spawnArgs.Delete( "parryFallPose" );
			return false;
		}
	}
	player.usercmd.forwardmove = 0;
	player.usercmd.rightmove   = 0;
	if ( player.usercmd.upmove > 0 ) {
		player.usercmd.upmove = 0;
	}
	player.usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	return true;
}

void jkxWeaponSaber::PlayerPainEvent( idPlayer &player, int health ) {
	const int now = gameLocal.time;
	if ( gameLocal.isMultiplayer || player.GetGameTitle( ) == jkx::TITLE_UNSET ||
		 player.spawnArgs.GetInt( "voiceTaskUntil" ) > now ||
		 now < player.spawnArgs.GetInt( "painVoiceUntil", "500" ) ) {
		return;
	}
	// CG_EntityEvent selects *pain100 at low health, *pain25 when nearly unhurt.
	const int tier = jkx::PlayerPainTier( health );
	if ( player.GetGameTitle( ) == jkx::GAME_JK3 ) {
		static const char *const cues[] = { "snd_pain_small", "snd_pain_medium", "snd_pain_large", "snd_pain_huge" };
		player.StartSound( cues[ tier ], SND_CHANNEL_VOICE, 0, false, NULL );
	} else {
		const char *path = va( "sound/jk2/chars/kyle/misc/pain%d.wav", 100 - 25 * tier );
		player.StartSoundShader( declManager->FindSound( path ), SND_CHANNEL_VOICE, 0, false, NULL );
	}
	player.spawnArgs.SetInt( "painVoiceUntil", now + 500 );
}

int jkxWeaponSaber::PlayerPain( idPlayer &player, const char *damageDefName, int damage, int priorDebounce ) {
	const int now = gameLocal.time;
	if ( gameLocal.isMultiplayer || player.GetGameTitle( ) == jkx::TITLE_UNSET || player.IsInVehicle( ) ) {
		return 0;
	}
	const bool academy	= player.GetGameTitle( ) == jkx::GAME_JK3;
	const bool gas		= academy && !idStr::Icmp( damageDefName, "noghri_gas_damage" );
	int		   deadline = priorDebounce;
	if ( now > priorDebounce && !player.godmode && damage > 0 && player.spawnArgs.GetInt( "voiceTaskUntil" ) <= now ) {
		if ( gas ) {
			// Raven's unusually long gas choke lines have their own timer.
			if ( jkx::TimerDone( player.spawnArgs, "gasChokeSound", now ) ) {
				player.spawnArgs.SetInt( "gasChokeSound", now + 1000 + jk2::RandomInteger( gameLocal.random, 1001 ) );
				player.StartSound( "snd_choke", SND_CHANNEL_VOICE, 0, false, NULL );
			}
			deadline = now + 50;
		} else {
			PlayerPainEvent( player, player.health );
		}
	}
	jkxWeaponSaber *saber =
		player.weapon && player.weapon->IsType( Type ) ? static_cast<jkxWeaponSaber *>( player.weapon ) : NULL;
	const bool meleeWeapon =
		saber || jkx::CampaignWeapon( player.GetCurrentWeapon( ), academy ) == jkx::weapon_t::WP_MELEE;
	const bool thirdPerson = pm_thirdPerson.GetBool( ) && !player.IsZoomed( ) &&
							 !player.spawnArgs.GetBool( "binoculars_active" ) &&
							 !player.spawnArgs.GetBool( "goggles_active" );
	const bool melee = !idStr::Icmp( damageDefName, "academy_melee_damage" ) ||
					   !idStr::Icmp( damageDefName, "academy_heavy_melee_damage" ) ||
					   !idStr::Icmp( damageDefName, "damage_stun_baton" ) ||
					   !idStr::Icmp( damageDefName, "damage_baton" );
	const bool crush =
		!idStr::Icmp( damageDefName, "damage_crush" ) || !idStr::Icmp( damageDefName, "damage_moverCrush" ) ||
		!idStr::Icmp( damageDefName, "damage_crushing_tree" ) || !idStr::Icmp( damageDefName, "damage_tower_crush" ) ||
		!idStr::Icmp( damageDefName, "damage_force_grip" );
	const int  nameLength = idStr::Length( damageDefName );
	const bool saberHit	  = !idStr::Icmpn( damageDefName, "damage_saber_", 13 ) ||
							( nameLength > 6 && !idStr::Icmp( damageDefName + nameLength - 6, "_saber" ) );
	// The chance draw precedes the means-of-death filter, including for blaster hits.
	const int roll		= damage > 0 && !melee ? jk2::RandomInteger( gameLocal.random, 11 ) : 0;
	int knockback = 0;
	if ( !gameLocal.inCinematic && !player.spawnArgs.GetBool( "script_player_locked" ) &&
		 !( saber && saber->saberMoves.Paired( ) ) &&
		 jkx::PlayerPainPose( academy, thirdPerson, meleeWeapon, melee, saberHit, crush, damage, roll ) ) {
		idAnimator		  &animator = *player.GetAnimator( );
		const idAnimBlend &torso	= *animator.CurrentAnim( ANIMCHANNEL_TORSO );
		const idAnimBlend &legs		= *animator.CurrentAnim( ANIMCHANNEL_LEGS );
		const char		  *clip		= torso.AnimFullName( );
		const char		  *gait		= legs.AnimFullName( );
		const bool		   momentum = saber && jkx::StrongAttackMomentum( animator, torso, saber->saberMoves.Current( ),
																		  saber->moveStyle, academy );
		if ( !momentum && !jkx::TimedLockedChannelJK3( player, ANIMCHANNEL_TORSO ) &&
			 !jkx::SpecialAttackForVariant( clip,
											jkx::GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer ) ) &&
			 !jkx::SpinningSaberAnim( gait ) && !jk2::InKnockdown( legs, now ) ) {
			const bool running = !idStr::Icmpn( gait, "BOTH_RUN", 8 ) || !idStr::Icmp( gait, "BOTH_WALKTORUN1" );
			const bool both	   = player.GetPhysics( )->HasGroundContacts( ) && !running && !jk2::CrouchPose( gait ) &&
								 !jkx::SpinFlipOrRollPose( gait ) && !jkx::InSpecialJump( gait ) &&
								 !jkx::TimedLockedChannelJK3( player, ANIMCHANNEL_LEGS );
			if ( priorDebounce < now ) {
				// Raven restricts this choice to the two poses that look good holding a saber.
				const int pain = jkx::PickSaberPainAnim( animator );
				if ( player.health < 10 && cvarSystem->GetCVarInteger( "d_slowmodeath" ) > 5 ) {
					player.StartMatrixEffectSP( );
				}
				if ( saber && player.StartSaberAttackPose( pain, 100, both, saber->actorAttack ) ) {
					saber->swing.Cancel( );
					saber->saberMoves.Reset( );
					saber->actorAttack = pain;
					player.spawnArgs.SetInt( "saberPainPose", pain );
					saber->SetState( "Idle", 0 );
					if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
						gameLocal.Printf( "SABER_WOUND t=%d actor=%s damage=%d clip=%s both=%d end=%d\n", now,
										  player.GetName( ), damage, torso.AnimFullName( ), int( both ),
										  torso.GetEndTime( ) );
					}
				} else if ( !saber && pain > 0 ) {
					animator.PlayAnim( ANIMCHANNEL_TORSO, pain, now, 100 );
					if ( both ) {
						animator.PlayAnim( ANIMCHANNEL_LEGS, pain, now, 100 );
					}
				}
			}
			const int hold = Max( 0, torso.GetEndTime( ) - now );
			player.spawnArgs.SetInt( "saberPainUntil", now + hold );
			if ( jkx::PlayerPainLock( academy, both, damage, priorDebounce > now ) ) {
				knockback = hold;
				player.spawnArgs.SetInt( "aimDebounceTime", now + hold );
			}
		}
		deadline = torso.GetEndTime( );
	}
	player.SetPainDebounceTime( !gas && deadline <= now ? now + 700 : deadline );
	return knockback;
}

bool jkxWeaponSaber::PlayParryKnockdown( ) {
	if ( !CanGuardHeldBlade( ) || owner->health <= 0 ) {
		return false;
	}
	idAnimator &animator = *owner->GetAnimator( );
	const char *legs	 = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	return PlayThrowReaction( jk2::CrouchPose( legs ) ? "BOTH_KNOCKDOWN4" : "BOTH_KNOCKDOWN1" );
}

bool jkxWeaponSaber::PlayThrowReaction( const char *clip ) {
	if ( saberMoves.Paired( ) ) {
		owner->StopSaberAttackPose( owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) );
		saberMoves.UpdateSaberLock( *owner, true );
	}
	const int pose = owner->GetAnimator( )->GetAnim( clip );
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "SABER_FALL_REQUEST t=%d actor=%s clip=%s anim=%d\n", gameLocal.time, owner->GetName( ), clip,
						  pose );
	}
	if ( !owner->StartSaberAttackPose( pose, 0, true, actorAttack ) ) {
		return false;
	}
	swing.Cancel( );
	actorAttack = 0;
	saberMoves.Reset( );
	owner->spawnArgs.SetInt( "parryFallPose", pose );
	return true;
}

static bool ClampGrappleInputJK3( idPlayer &player ) {
	if ( player.health <= 0 || gameLocal.inCinematic || gameLocal.GetCamera( ) || player.GetPrivateCameraView( ) ||
		 jkx::GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3SP ) {
		return false;
	}
	const char *legs   = player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const bool	victim = !idStr::Icmp( legs, "BOTH_PLAYER_PA_1" ) || !idStr::Icmp( legs, "BOTH_PLAYER_PA_2" ) ||
						 !idStr::Icmp( legs, "BOTH_PLAYER_PA_3" );
	const bool	flying = !idStr::Icmp( legs, "BOTH_PLAYER_PA_3_FLY" );
	if ( !victim && !flying && idStr::Icmp( legs, "BOTH_KYLE_PA_1" ) && idStr::Icmp( legs, "BOTH_KYLE_PA_2" ) &&
		 idStr::Icmp( legs, "BOTH_KYLE_PA_3" ) ) {
		return false;
	}
	// G_CheckClampUcmd holds both actors' facing. Leave the airborne
	// release to UpdateParryFall so it can observe the quick get-up input.
	player.UpdateDeltaViewAngles( player.viewAngles );
	if ( flying ) {
		return false;
	}
	player.usercmd.forwardmove = 0;
	player.usercmd.rightmove   = 0;
	player.usercmd.upmove	   = 0;
	if ( victim ) {
		// Academy ClientThink also clears the victim's buttons. Q4 sends
		// weapon toggles as impulse edges, which must not replay on release.
		player.usercmd.buttons = 0;
		player.usercmd.flags &= ~UCF_SABER_BLOCK;
		player.oldFlags = ( player.oldFlags & ~UCF_IMPULSE_SEQUENCE ) | ( player.usercmd.flags & UCF_IMPULSE_SEQUENCE );
	}
	return true;
}

void jkxWeaponSaber::AdjustSaberAttackStates( idPlayer &player ) {
	if ( ClampGrappleInputJK3( player ) ) {
		return;
	}
	// G_CheckClampUcmd leaves the view angles free while a heavy wound suppresses movement and buttons.
	if ( player.spawnArgs.GetInt( "aimDebounceTime" ) > gameLocal.time ) {
		player.usercmd.buttons	   = 0;
		player.usercmd.forwardmove = 0;
		player.usercmd.rightmove   = 0;
		player.usercmd.upmove	   = 0;
		player.usercmd.flags &= ~UCF_SABER_BLOCK;
		return;
	}
	const jkxWeaponSaber *equipped = player.weapon && player.weapon->IsType( jkxWeaponSaber::Type )
										 ? static_cast<const jkxWeaponSaber *>( player.weapon )
										 : NULL;
	UpdatePlayerLookEnemy( player, equipped && equipped->saberMoves.Paired( ),
						   equipped && equipped->saberMoves.Current( ) == jkx::LS_A_BACKSTAB );
	if ( UpdateParryFall( player ) ) {
		return;
	}
	if ( player.weapon != NULL && player.weapon->IsType( jkxWeaponSaber::Type ) &&
		 ( player.usercmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) ) {
		jkxWeaponSaber *saber = static_cast<jkxWeaponSaber *>( player.weapon );
		idVec3			base;
		idMat3			axis;
		if ( saber->flight == FLIGHT_HELD && saber->ReadBladeSocket( base, axis ) &&
			 gameLocal.LiquidContentsAtPoint( base, &player ) != 0 &&
			 jkx::SaberLiquidBlocksSP( player, jkx::SaberDefinition( player.spawnArgs.GetString( "sab_primary" ) ) ) ) {
			player.usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		}
	}
	if ( ( player.usercmd.flags & UCF_SABER_BLOCK ) && !g_saberAutoBlocking.GetBool( ) ) {
		player.spawnArgs.SetInt( "saberBlockingTime", gameLocal.time + 100 );
		player.usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	}
	if ( equipped &&
		 jkx::GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3SP ) {
		static_cast<jkxWeaponSaber *>( player.weapon )->AdjustAttackJK3( player );
	}
}

static bool PlayerBlocking( const idPlayer &player ) {
	return g_saberAutoBlocking.GetBool( ) || player.spawnArgs.GetInt( "saberBlockingTime" ) > gameLocal.time;
}

static idCVar saberColor( "saberColor", "default", CVAR_GAME | CVAR_ARCHIVE,
						  "JK2 blade color: default, blue, green, red, orange, yellow, purple" );

static idVec3 PlayerThrowForward( const idPlayer &player ) {
	idAngles aim = player.viewAngles;
	if ( pm_thirdPerson.GetBool( ) ) {
		aim.pitch -= 5.0f;
	}
	return aim.ToForward( );
}

#include "SaberPickup.h"
#include "../sp/Look.inl"
#include "../jk3/weapon/EquippedSaber.inl"
#include "../jk3sp/weapon/Saber.inl"
#include "../jk3sp/weapon/SaberMenu.h"
#include "../jk3sp/weapon/SaberSelection.inl"

void idEntity::Event_SetSaberOrigin( const idVec3 &origin ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	// The supplied point is the hilt pivot, even when the owner is a humanoid.
	if ( IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi *>( this )->DropSaberScriptSP( origin );
	} else if ( IsType( idPlayer::Type ) ) {
		idPlayer &player = *static_cast<idPlayer *>( this );
		if ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
			static_cast<jkxWeaponSaber *>( player.weapon )->DropSaberScriptSP( origin );
		} else if ( !jkxLooseSaber::Relocate( player, origin ) ) {
			// The retail saber entity outlives holstering. Q4 destroys the
			// weapon, so start its loose state directly from the saved profile.
			const int slot = player.SlotForWeapon( "weapon_saber" );
			if ( slot < 0 || !( player.inventory.weapons & ( 1u << slot ) ) ) {
				return;
			}
			jkx::InitSabers( player );
			const idDict *primary = jkx::EquippedSaber( &player );
			if ( !jkx::ValidHilt( primary ) ) {
				return;
			}
			idDict args;
			args.SetVector( "throw_position", origin );
			args.SetVector( "throw_velocity", vec3_zero );
			args.SetBool( "throw_inflight", true );
			args.SetBool( "throw_unlit", true );
			args.SetInt( "throw_started", gameLocal.time );
			args.SetInt( "throw_rank", Max( 1, player.spawnArgs.GetInt( "saber_throw" ) ) );
			args.Set( "throw_hilt_def", va( "jk3_saber_%s", player.spawnArgs.GetString( "sab_primary" ) ) );
			jkx::SetLooseHiltSpin( args, player.spawnArgs.GetAngles( "saberLastFlightAngles" ), 0.0f );
			jkxLooseSaber::Release( player, args, primary->GetString( "hilt" ) );
		}
	}
}

namespace jkx {
const char *PickupSaberColorJK3( const char *name ) {
	static const char *const colors[] = { "red", "orange", "yellow", "green", "blue", "purple" };
	if ( !idStr::Icmp( name, "random" ) ) {
		return colors[ 1 + jk2::RandomInteger( gameLocal.random, 5 ) ];
	}
	for ( const char *color : colors ) {
		if ( !idStr::Icmp( name, color ) ) {
			return color;
		}
	}
	return "blue";
}

void PickupSaberColorsJK3( idDict &args, const idDict &item, const idDict *hilt, int slot ) {
	const char *base  = hilt->GetString( "saberColor", "red" );
	const char *color = PickupSaberColorJK3( base );
	if ( item.FindKey( "saberColor" ) ) {
		color = PickupSaberColorJK3( item.GetString( "saberColor" ) );
	}
	const int count = hilt->GetInt( "numBlades", "1" );
	for ( int blade = 1; blade <= count; ++blade ) {
		const char *key		   = va( "saberColor%d", blade );
		const char *bladeColor = !item.FindKey( "saberColor" ) && hilt->FindKey( key )
									 ? PickupSaberColorJK3( hilt->GetString( key ) )
									 : color;
		args.Set( va( "sab_color%d_%d", slot, blade ), bladeColor );
	}
}

}

#include "../jk3sp/weapon/SaberDrop.inl"

namespace jkx {
static void PickupHiltJK3( idPlayer &actor, const idDict &item, bool hadSaber, const idVec3 &position ) {
	const char *type = item.GetString( "saberType" );
	if ( !idStr::Icmp( type, "player" ) ) {
		InitSabers( actor, true );
		return;
	}
	const idDict *hilt = SaberDefinition( type );
	if ( !ValidHilt( hilt ) ) {
		// Pickup_Weapon already granted the weapon before parsing a named hilt.
		return;
	}
	InitSabers( actor );
	const idDict *primary = EquippedSaber( &actor );
	const bool	  replace = ReplacePrimarySaberJK3( hadSaber, item.GetBool( "saberSolo" ), hilt->GetBool( "twoHanded" ),
													primary && primary->GetBool( "twoHanded" ) );
	if ( g_saberPickuppableDroppedSabers.GetBool( ) && item.GetInt( "count" ) == 1 ) {
		ExchangeSaberJK3( actor, item, position, hadSaber, replace, *hilt );
		return;
	}
	const idStr first = replace ? type : actor.spawnArgs.GetString( "sab_primary" );
	// Raven parses the definition once to choose a hand, then again to equip it.
	// Each parse draws the random .sab color, even with a map override.
	const char *base = hilt->GetString( "saberColor", "red" );
	PickupSaberColorJK3( base );
	if ( !SetSaber( actor, first, replace ? "" : type, !replace ) ) {
		return;
	}
	PickupSaberColorsJK3( actor.spawnArgs, item, hilt, replace ? 1 : 2 );
}

bool PickupSaber( idPlayer &actor, const idDict &item, bool updateHud, const idVec3 &position ) {
	if ( gameLocal.CampaignTitle( ) == TITLE_UNSET || actor.health <= 0 ) {
		return false;
	}
	if ( item.GetBool( "saberDrop" ) && ( !AcademySaber( &actor ) || gameLocal.time < item.GetInt( "saberAvailable" ) ||
										  !ValidHilt( SaberDefinition( item.GetString( "saberType" ) ) ) ) ) {
		return false;
	}
	if ( AcademySaber( &actor ) && g_saberPickuppableDroppedSabers.GetBool( ) && item.GetInt( "count" ) == 1 &&
		 actor.weapon && actor.weapon->IsType( jkxWeaponSaber::Type ) && !CanExchangeSaberJK3( actor ) ) {
		return false;
	}
	const int slot = actor.SlotForWeapon( "weapon_saber" );
	if ( slot < 0 ) {
		return false;
	}
	const bool hadSaber = ( actor.inventory.weapons & ( 1u << slot ) ) != 0;
	if ( !hadSaber && !actor.Give( "weapon", "weapon_saber", false, updateHud ) ) {
		return false;
	}
	if ( AcademySaber( &actor ) && ( !hadSaber || item.FindKey( "saberType" ) ) ) {
		PickupHiltJK3( actor, item, hadSaber, position );
	}
	// Both campaign weapons.dat files specify AMMO_FORCE. The weapon pickup
	// succeeds even at the Force cap and ignores a placed entity's count.
	const int quantity = item.GetBool( "dropped" ) ? item.GetInt( "count" ) : 50;
	if ( quantity > 0 ) {
		actor.Give( "ammo_force", va( "%d", quantity ), false, updateHud );
	}
	return true;
}

static void SaberCommand( const idCmdArgs &cmd ) {
	idPlayer  *actor = gameLocal.GetLocalPlayer( );
	const bool cycle = !idStr::Icmp( cmd.Argv( 0 ), "saberAttackCycle" );
	const bool color = !idStr::Icmp( cmd.Argv( 0 ), "saberColor" );
	if ( !AcademySaber( actor ) ) {
		if ( cycle && actor && !gameLocal.isMultiplayer && actor->GetGameTitle( ) == GAME_JK2 ) {
			if ( actor->weapon && actor->weapon->IsType( jkxWeaponSaber::Type ) ) {
				const int rank = actor->spawnArgs.GetInt( "saber_offense" );
				saberStyle.SetInteger( CycleSaberStyleJK2( saberStyle.GetInteger( ), rank ) );
			}
		} else if ( color && actor && !gameLocal.isMultiplayer && actor->GetGameTitle( ) == GAME_JK2 &&
					cmd.Argc( ) >= 2 ) {
			// Svcmd_SaberColor_f leaves the previous color on an unknown name.
			const char *value = cmd.Argv( 1 );
			if ( idStr::Icmp( value, "random" ) && !idStr::Icmp( value, PickupSaberColorJK3( value ) ) ) {
				saberColor.SetString( value );
			}
		} else if ( color && cmd.Argc( ) == 2 ) {
			saberColor.SetString( cmd.Argv( 1 ) );
		} else if ( color ) {
			gameLocal.Printf( "saberColor %s\n", saberColor.GetString( ) );
		}
		return;
	}
	SaberCommandJK3( cmd, actor, cycle, color );
}
}

void jkxWeaponSaber::RegisterCommands( ) {
	cmdSystem->AddCommand( "dropsaber", jkx::DropSaberCommandJK3, CMD_FL_GAME,
						   "drop an Academy hilt (0 right, 1 left, both by default)" );
	cmdSystem->AddCommand( "saber", jkx::SaberCommand, CMD_FL_GAME, "select Academy hilts" );
	cmdSystem->AddCommand( "saberBlade", jkx::SaberCommand, CMD_FL_GAME, "toggle an Academy blade" );
	cmdSystem->AddCommand( "saberColor", jkx::SaberCommand, CMD_FL_GAME, "select blade color" );
	cmdSystem->AddCommand( "saberAttackCycle", jkx::SaberCommand, CMD_FL_GAME, "cycle saber style or active blades" );
}

idVec3 jkx::SaberNameTint( const char *name ) {
	struct saberColor_t {
		const char *name;
		idVec3		tint;
	};

	static const saberColor_t palette[] = { { "blue", idVec3( 0.20f, 0.50f, 1.0f ) },
											{ "green", idVec3( 0.25f, 1.0f, 0.25f ) },
											{ "red", jkx::SABER_RED_TINT },
											{ "orange", idVec3( 1.0f, 0.40f, 0.09f ) },
											{ "yellow", idVec3( 1.0f, 0.84f, 0.16f ) },
											{ "purple", idVec3( 0.70f, 0.30f, 1.0f ) } };
	const saberColor_t *color = &palette[ 0 ];
	for ( const saberColor_t &candidate : palette ) {
		if ( idStr::Icmp( name, candidate.name ) == 0 ) {
			color = &candidate;
			break;
		}
	}
	return color->tint;
}

static idVec3 SaberTint( const idPlayer &player, int slot = 1, int blade = 1 ) {
	if ( gameLocal.isMultiplayer && player.GetGameTitle( ) == jkx::GAME_JK2 ) {
		// ClientUserinfoChanged publishes color1 for every player, including
		// bots. Never apply the local campaign preference to a remote blade.
		const idDict *info	= gameLocal.GetUserInfo( player.entityNumber );
		const int	  color = info ? info->GetInt( "color1", "4" ) : 4;
		const int	  team	= player.team == TEAM_MARINE ? 0 : player.team == TEAM_STROGG ? 4 : -1;
		return jkx::SaberNameTint(
			jkx::bladeColors[ jkx::SaberColorMP( color, gameLocal.IsTeamGame( ), team, false ) ] );
	}
	const char *name = jkx::EquippedSaber( &player )
						   ? player.spawnArgs.GetString( va( "sab_color%d_%d", slot, blade ), "yellow" )
						   : saberColor.GetString( );
	if ( idStr::Icmp( name, "default" ) == 0 ) {
		name = player.spawnArgs.GetString( "saber_color", "blue" );
	}
	return jkx::SaberNameTint( name );
}

CLASS_DECLARATION( rvWeapon, jkxWeaponSaber )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeaponSaber )
STATE( "Raise", jkxWeaponSaber::State_Raise )
STATE( "Lower", jkxWeaponSaber::State_Lower )
STATE( "Idle", jkxWeaponSaber::State_Idle )
STATE( "Fire", jkxWeaponSaber::State_Fire )
END_CLASS_STATES

jkxWeaponSaber::~jkxWeaponSaber( ) {
	ClearNetworkGuard( );
	ClearThrow( );
	ClearFirstPersonHilt( );
	ClearBlade( false );
	StopSwing( );
}

void jkxWeaponSaber::Spawn( ) {
	if ( owner != NULL && jkxLooseSaber::Take( *owner, spawnArgs ) ) {
		flight = spawnArgs.GetBool( "throw_pulling" ) ? FLIGHT_RETURNING : FLIGHT_DROPPED;
		spawnArgs.Delete( "throw_pulling" );
		owner->spawnArgs.SetBool( "saber_active", false );
	}
	SetState( "Raise", 0 );
}

void jkxWeaponSaber::ReleaseLooseHilt( ) {
	if ( gameLocal.isMultiplayer ) {
		ClearThrow( );
		return;
	}
	if ( flight == FLIGHT_HELD || owner == NULL ) {
		return;
	}
	if ( flight != FLIGHT_DROPPED ) {
		DropHilt( spawnArgs.GetVector( "throw_position" ), spawnArgs.GetVector( "throw_velocity" ) );
	}
	idDict		  flightArgs = spawnArgs;
	const idDict *equipped	 = jkx::EquippedSaber( owner );
	if ( equipped ) {
		flightArgs.Set( "model_world", equipped->GetString( "hilt" ) );
		flightArgs.Set( "throw_hilt_def", va( "jk3_saber_%s", owner->spawnArgs.GetString( "sab_primary" ) ) );
	}
	ClearThrow( );
	jkxLooseSaber::Release( *owner, flightArgs, flightArgs.GetString( "model_world" ) );
}

void jkxWeaponSaber::ClearRemotePresentation( ) {
	ClearReturnPulse( );
	// This is neither a holster nor a catch. Clearing travel or the throw
	// state here would replay ignition or interrupt a saber still in flight.
	jkx::ClearRemoteSaber( *gameRenderWorld, presentation, additionalBlades, offhandHandle, thrownHiltHandle,
						   firstPersonHiltHandle );
	saberMoves.ClearBladeHistory( );
	if ( owner ) {
		jkx::UpdateHeldSaberHum( *owner, viewModel, false );
		jkx::StopFlightSound( owner->spawnArgs );
		owner->spawnArgs.SetBool( "saber_rendered", false );
	}
}

void jkxWeaponSaber::CleanupWeapon( ) {
	ClearNetworkGuard( );
	if ( owner != NULL && owner->health <= 0 && !gameLocal.isMultiplayer ) {
		ReleaseLooseHilt( );
	}
	ClearThrow( );
	ClearFirstPersonHilt( );
	ClearBlade( true );
	StopSwing( );
}

int jkxWeaponSaber::MovementSpeed( idPlayer &actor, bool grounded, bool recovering ) {
	const jkxWeaponSaber	  *saber	= actor.weapon && actor.weapon->IsType( jkxWeaponSaber::Type )
											  ? static_cast<jkxWeaponSaber *>( actor.weapon )
											  : NULL;
	const bool				   academy	= jkx::AcademySaber( &actor );
	const bool				   backward = actor.usercmd.forwardmove < 0;
	const bool				   running	= ( actor.usercmd.buttons & BUTTON_RUN ) != 0;
	const bool				   attack	= saber && ( actor.usercmd.buttons & BUTTON_ATTACK );
	const jkx::saberMoveName_t move		= saber ? saber->saberMoves.Current( ) : jkx::LS_READY;
	const bool				   strike =
		( move >= jkx::LS_A_TL2BR && move <= jkx::LS_A_FLIP_SLASH ) || ( academy && jkx::AcademyAttack( move ) );
	// Raven checks the live spin even when the current weapon has already changed.
	const char *legs	 = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const bool spinning = jkx::SpinningSaberMovement( legs, academy );
	const bool	leaping	 = academy && jkx::LeapingSaberAnim( legs );
	int			speed =
		jkx::ClientAlterSpeed( saber ? saber->MoveStyle( ) : 0, strike, spinning, attack, backward, running, grounded,
							   leaping, g_saberMoveSpeed.GetFloat( ), recovering,
							   academy && jkx::HoldingClient( actor ), cvarSystem->GetCVarInteger( "g_speed" ) );
	if ( academy && saber ) {
		for ( int slot = 1; slot <= 2; ++slot ) {
			const idDict *def = jkx::EquippedSaber( &actor, slot );
			if ( def ) {
				speed = static_cast<int>( speed * def->GetFloat( "moveSpeedScale", "1" ) );
			}
		}
	}
	return speed;
}

static bool PlayerMissileGuardSP( idPlayer &player ) {
	return !( player.usercmd.buttons & BUTTON_ATTACK ) && !player.WeaponDropping( ) && !player.WeaponRaising( ) &&
		   jkx::MissilePoseAllowedSP( player );
}

static bool PlayerDodgingSP( const idPlayer &player ) {
	return player.GetGameTitle( ) == jkx::GAME_JK3 && ( player.usercmd.buttons & BUTTON_USE );
}

static void BeginMissileDebounceSP( idPlayer &player ) {
	const int delay =
		jkx::MissileParryDelaySP( player.GetGameTitle( ) == jkx::GAME_JK3, player.spawnArgs.GetInt( "saber_defense" ) );
	player.spawnArgs.SetInt( "saberDefenseDebounce", gameLocal.time + delay );
}

// Academy MP and OpenJK SP allow the hilt to supply a spin or
// three swing samples. The original SP release has the sword bank
// but no custom sample override.
const char *jkx::ProfileSwingJK3( const idEntity &actor, bool spin ) {
	if ( actor.GetGameTitle( ) != GAME_JK3 || !actor.IsType( idActor::Type ) ) {
		return NULL;
	}
	const idDict *profile =
		SaberDefinition( actor.spawnArgs.GetString( actor.IsType( idPlayer::Type ) ? "sab_primary" : "saber" ) );
	if ( !profile ) {
		return NULL;
	}
	if ( spin ) {
		return profile->FindKey( "spinSound" ) ? profile->GetString( "spinSound" ) : NULL;
	}
	if ( *profile->GetString( "swingSound1" ) ) {
		const char *cue = profile->GetString( va( "swingSound%d", 1 + gameLocal.random.RandomInt( 3 ) ) );
		return *cue ? cue : NULL;
	}
	if ( !gameLocal.isMultiplayer && !idStr::Icmp( profile->GetString( "saberType" ), "SABER_SITH_SWORD" ) ) {
		return va( "sound/jk3/sab_sword_swing%d.wav", 1 + gameLocal.random.RandomInt( 4 ) );
	}
	return NULL;
}

const char *jkx::FrameSaberSoundJK3( const idEntity &actor, const char *shader ) {
	static const char swing[] = "jk3/anim/weapons/saber/saberhup_";
	static const char spin[]  = "jk3/anim/weapons/saber/saberspin";
	if ( !idStr::Icmpn( shader, swing, sizeof( swing ) - 1 ) ) {
		return ProfileSwingJK3( actor, false );
	}
	return !idStr::Icmpn( shader, spin, sizeof( spin ) - 1 ) ? ProfileSwingJK3( actor, true ) : NULL;
}

void jkxWeaponSaber::Think( ) {
	if ( owner ) {
		jkx::InitSabers( *owner );
	}
	// PM_WeaponLightsaber defers a requested style through the attack set.
	const jkxSaberMoveController::phase_t phase = saberMoves.Phase( );
	const bool							  deferred =
		phase == jkxSaberMoveController::PHASE_START || phase == jkxSaberMoveController::PHASE_TRANSITION ||
		phase == jkxSaberMoveController::PHASE_STRIKE || phase == jkxSaberMoveController::PHASE_SPECIAL;
	if ( jkx::AcademySaber( owner ) ) {
		// Deferred input cannot override the stance imposed by an equipped
		// staff, an active pair or a newly forbidden current style.
		const jkx::saberStylesSP_t styles = jkx::PlayerHiltStyles( *owner );
		if ( !deferred || styles.forced || !( styles.allowed & jkx::StyleBitSP( moveStyle ) ) ) {
			moveStyle = jkx::SaberStyleJK3( *owner );
			owner->spawnArgs.SetInt( "sab_style", moveStyle );
		}
	} else if ( !deferred ) {
		moveStyle = owner && owner->IsType( jkxMultiplayerPlayer::Type )
						? static_cast<jkxMultiplayerPlayer *>( owner )->SaberStyle( )
						: saberStyle.GetInteger( );
	}
	handMountReady = UpdateHandMount( );
	if ( flight != FLIGHT_HELD ) {
		UpdateBladeLengths( );
	}
	// A disarm extinguishes the loose blade while the loser's release animation still owns both channels.
	const bool inactiveHeldBlade =
		owner && !owner->spawnArgs.GetBool( "saber_active", "1" ) && ( flight == FLIGHT_HELD || saberMoves.Paired( ) );
	if ( owner && ( owner->spawnArgs.GetInt( "parryFallPose" ) ||
					saberMoves.UpdateSaberLock( *owner, owner->health <= 0 || gameLocal.inCinematic ||
															inactiveHeldBlade || wsfl.lowerWeapon ) ) ) {
		if ( flight == FLIGHT_HELD ) {
			PresentBlade( );
		} else if ( spawnArgs.GetInt( "throw_started" ) < gameLocal.time ) {
			RunThrownSaber( );
		}
		return;
	}
	if ( owner != NULL ) {
		const idPhysics *physics = owner->GetPhysics( );
		if ( physics->HasGroundContacts( ) ) {
			lastGroundTime = gameLocal.time;
		}
		const usercmd_t &cmd = owner->usercmd;
		if ( !cmd.rightmove && !cmd.forwardmove && cmd.upmove <= 0 && physics->GetLinearVelocity( ) == vec3_origin ) {
			lastStationaryTime = gameLocal.time;
		}
	}
	if ( owner && owner->spawnArgs.GetInt( "saberPainPose" ) &&
		 gameLocal.time >= owner->spawnArgs.GetInt( "saberPainUntil" ) ) {
		const int pain = owner->spawnArgs.GetInt( "saberPainPose" );
		owner->spawnArgs.Delete( "saberPainPose" );
		if ( actorAttack == pain ) {
			if ( owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == pain ) {
				owner->StopSaberAttackPose( pain );
			}
			actorAttack = 0;
		}
	}
	if ( ignitionPose != 0 && owner != NULL ) {
		const idAnimBlend *pose = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( pose == NULL || pose->AnimNum( ) != ignitionPose || gameLocal.time >= pose->GetEndTime( ) ) {
			owner->StopSaberAttackPose( ignitionPose );
			ignitionPose = 0;
		}
	}
	if ( owner != NULL && saberMoves.Phase( ) == jkxSaberMoveController::PHASE_GUARD ) {
		const idAnimBlend *pose = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( pose->AnimNum( ) != actorAttack || ( !saberMoves.Committed( ) && !AttackRequested( ) ) ) {
			StopSwing( );
		}
	}
	const bool network = owner && owner->IsType( jkxMultiplayerPlayer::Type );
	if ( network && gameLocal.isNewFrame ) {
		PresentNetworkFlight( );
		if ( gameLocal.isClient && owner->IsLocalClient( ) ) {
			PresentNetworkGuard( );
		} else if ( gameLocal.isClient && flight == FLIGHT_HELD && !inactiveHeldBlade && !wsfl.lowerWeapon ) {
			AdvanceRemoteWindup( );
		}
	}
	rvWeapon::Think( );
	// Both campaigns can start the parry before collision. No reflection
	// roll or sound belongs here, the shot can still miss the blade.
	if ( owner && !gameLocal.isMultiplayer && gameLocal.isNewFrame && owner->GetGameTitle( ) != jkx::TITLE_UNSET &&
		 owner->health > 0 && handMountReady && !inactiveHeldBlade && !saberMoves.Committed( ) && !swing.IsActive( ) &&
		 owner->spawnArgs.GetBool( "saber_active", "1" ) && PlayerBlocking( *owner ) && CanGuardHeldBlade( ) &&
		 PlayerMissileGuardSP( *owner ) ) {
		jkxBoltProjectile *bolt = jkxBoltProjectile::IncomingSP( *owner, owner->viewAngles.yaw );
		if ( bolt ) {
			if ( PlayerDodgingSP( *owner ) ) {
				owner->DodgeMissileJK3( *bolt );
			} else if ( StartMove(
							jkx::MissileBlockSP( *owner, bolt->GetPhysics( )->GetOrigin( ), owner->viewAngles.yaw ),
							jkxSaberMoveController::BOLT_CONTACT ) ) {
				BeginMissileDebounceSP( *owner );
			}
			// Keep an enemy Jedi over a shooter.
			idEntity *shooter = bolt->GetOwner( );
			idActor	 *enemy	  = jkx::PlayerLookEnemy( *owner );
			if ( shooter && shooter->IsType( idActor::Type ) && ( !enemy || !jkx::HasEquippedSaber( *enemy ) ) ) {
				jkx::SetForceLookTarget( *static_cast<idActor *>( shooter ), *owner );
			}
		}
	}
	const idDict *offhand = NULL;
	if ( flight != FLIGHT_HELD ) {
		// Academy CG_Player keeps saber index 1 on the left hand while
		// the primary flies. Only the left hilt can still submit a held cut.
		if ( owner->GetGameTitle( ) == jkx::GAME_JK3 && owner->health > 0 && !owner->spectating && handMountReady &&
			 GetWorldModel( ) && !wsfl.lowerWeapon && status != WP_HOLSTERED && !IsHidden( ) ) {
			offhand = jkx::EquippedSaber( owner, 2 );
		}
		if ( !offhand ) {
			if ( offhandPose || offhandHandle != -1 ) {
				ClearAdditionalBlades( true );
			}
		} else if ( gameLocal.isNewFrame ) {
			PresentAdditionalBlades( FirstPersonView( ) ? owner->entityNumber + 1 : 0 );
		}
		if ( network && gameLocal.isNewFrame ) {
			TraceOffhand( "tick", gameLocal.time );
		}
		if ( !network ) {
			RunThrownSaber( );
		}
		UpdateGuidingPose( );
	} else {
		PresentBlade( );
	}
	if ( owner != NULL && gameLocal.isNewFrame ) {
		const idDict *def  = jkx::EquippedSaber( owner );
		const char	 *loop = def ? def->GetString( "soundLoop" ) : NULL;
		const bool	  alive =
			owner->health > 0 && !owner->spawnArgs.GetBool( "sab_removed" ) && !IsHidden( ) && status != WP_HOLSTERED;
		bool		primary	   = alive && flight == FLIGHT_HELD && bladeExtending;
		const char *secondLoop = NULL;
		if ( def && alive ) {
			const idDict *left		= jkx::EquippedSaber( owner, 2 );
			const char	 *leftLoop	= left ? left->GetString( "soundLoop" ) : "";
			bool		  secondary = false;
			if ( gameLocal.isMultiplayer ) {
				bool visible[ 2 ] = { };
				for ( int i = 0; i < 2; ++i ) {
					const idDict *profile = i ? left : def;
					if ( profile ) {
						const int count = idMath::ClampInt( 1, 8, profile->GetInt( "numBlades", "1" ) );
						for ( int blade = 0; blade < count; ++blade ) {
							visible[ i ] |= arenaTravel[ i ][ blade ].length > 0.0f;
						}
					}
				}
				primary	  = flight == FLIGHT_HELD && visible[ 0 ] && *loop;
				secondary = visible[ 1 ] && *leftLoop && offhandHandle >= 0;
			} else {
				primary	  = primary && owner->spawnArgs.GetInt( "sab_mask1" );
				secondary = left && offhandHandle >= 0 && owner->spawnArgs.GetInt( "sab_mask2" ) &&
							( flight != FLIGHT_HELD || bladeExtending );
			}
			const int mask =
				jkx::SaberHumMaskJK3( gameLocal.isMultiplayer, primary, secondary, !idStr::Icmp( loop, leftLoop ) );
			primary	   = ( mask & 1 ) && *loop;
			secondLoop = mask & 2 ? leftLoop : NULL;
		}
		jkx::UpdateHeldSaberHum( *owner, viewModel, primary, loop, secondLoop );
		if ( ( flight == FLIGHT_OUTBOUND || flight == FLIGHT_RETURNING ) && !spawnArgs.GetBool( "throw_unlit" ) ) {
			jkx::UpdateFlightSound( *owner, spawnArgs.GetVector( "throw_position" ), spawnArgs.GetInt( "throw_rank" ),
									flight == FLIGHT_RETURNING, def );
		} else {
			jkx::StopFlightSound( owner->spawnArgs );
		}
		altHeld = ( owner->usercmd.buttons & BUTTON_ZOOM ) != 0;
	}
}

void jkxWeaponSaber::ExtinguishForMeditation( ) {
	if ( !owner || flight != FLIGHT_HELD || !owner->spawnArgs.GetBool( "saber_active", "1" ) ) {
		return;
	}
	StopSwing( );
	owner->spawnArgs.SetBool( "saber_active", false );
	SetBladeTravel( false, false );
	presentation.ClearTrail( );
}

bool jkxWeaponSaber::ToggleSaber( ) {
	if ( owner == NULL || owner->health <= 0 ||
		 ( gameLocal.isMultiplayer && !owner->IsType( jkxMultiplayerPlayer::Type ) ) || gameLocal.world == NULL ||
		 gameLocal.inCinematic || owner->GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return false;
	}
	if ( gameLocal.isMultiplayer ) {
		static_cast<jkxMultiplayerPlayer *>( owner )->ToggleSaberMP( );
		return true;
	}
	if ( flight == FLIGHT_DROPPED ) {
		return true;
	}
	const bool active = !owner->spawnArgs.GetBool( "saber_active", "1" );
	if ( flight != FLIGHT_HELD ) {
		const idVec3 position = spawnArgs.GetVector( "throw_position" );
		if ( !active && flight == FLIGHT_OUTBOUND ) {
			DropHilt( position, spawnArgs.GetVector( "throw_velocity" ) );
		} else {
			spawnArgs.SetBool( "throw_unlit", !active );
			owner->spawnArgs.SetBool( "saber_active", active );
			SetBladeTravel( active, false, &position );
			if ( !active ) {
				presentation.Clear( );
				ClearExtraPrimary( );
				flightPrevious = false;
			}
		}
		return true;
	}
	return SetSaberActive( active );
}

bool jkxWeaponSaber::SetSaberActive( bool active ) {
	if ( active && gameLocal.isMultiplayer && owner && owner->IsType( jkxMultiplayerPlayer::Type ) &&
		 static_cast<jkxMultiplayerPlayer *>( owner )->GripCrippledJK3MP( ) ) {
		return false;
	}
	if ( !owner || owner->health <= 0 || flight != FLIGHT_HELD ) {
		return false;
	}
	if ( owner->spawnArgs.GetBool( "saber_active", "1" ) == active ) {
		return true;
	}
	owner->spawnArgs.SetBool( "saber_active", active );
	StopSwing( );
	SetBladeTravel( active );
	if ( !active ) {
		presentation.ClearTrail( );
	}
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "JKX_SABER_TOGGLE active=%d\n", int( active ) );
	}
	return true;
}

bool jkxWeaponSaber::InterceptsMelee( const idVec3 &start, const idVec3 &contact, idVec3 &crossing ) {
	idVec3	base;
	idVec3	tip;
	trace_t solid;
	return flight == FLIGHT_HELD && TraceBlade( base, tip, solid ) &&
		   jkx::SaberIntercepts( start, contact, base, tip, jkx::SaberContactTolerance( ), &crossing );
}

bool jkxWeaponSaber::GuardBolt( ) {
	if ( flight != FLIGHT_HELD || owner == NULL || !PlayerBlocking( *owner ) ||
		 !owner->spawnArgs.GetBool( "saber_active", "1" ) || !handMountReady || !IsReady( ) || IsHidden( ) ||
		 wfl.disabled || wsfl.lowerWeapon || CurrentBladeLength( ) < 0.5f || saberMoves.Blocking( ) != jkx::BLK_WIDE ||
		 saberMoves.Committed( ) || swing.IsActive( ) ) {
		return false;
	}
	StartSound( "snd_block", SND_CHANNEL_WEAPON, 0, false, NULL );
	return true;
}

idAI::saberBoltContact_t jkxWeaponSaber::DeflectBolt( idPlayer &player, idEntity *shooter, const trace_t &impact,
													  const idVec3 &incoming, idVec3 &outgoing, bool canReflect ) {
	if ( player.weapon == NULL || !player.weapon->IsType( jkxWeaponSaber::Type ) ) {
		return idAI::saberBoltContact_t::MISS;
	}
	jkxWeaponSaber *saber = static_cast<jkxWeaponSaber *>( player.weapon );
	const bool		active = PlayerMissileGuardSP( player ) && !PlayerDodgingSP( player );
	if ( active && player.TrySaberGuard( incoming, outgoing ) &&
		 saber->StartMove( jkx::MissileBlockSP( player, impact.endpos, player.viewAngles.yaw ),
						   jkxSaberMoveController::BOLT_CONTACT ) ) {
		BeginMissileDebounceSP( player );
	} else {
		if ( impact.c.contents != jkxSaberMoveController::HELD_GUARD_CONTENTS ) {
			return idAI::saberBoltContact_t::MISS;
		}
		outgoing   = player.viewAngles.ToForward( );
		if ( gameLocal.isMultiplayer || player.GetGameTitle( ) == jkx::TITLE_UNSET ) {
			idVec3 source = impact.endpos - jkx::OutcastActorOrigin( player );
			source.Normalize( );
			canReflect = canReflect && outgoing * source > 0.2f;
		}
	}
	if ( impact.c.contents == jkxSaberMoveController::HELD_GUARD_CONTENTS && !gameLocal.isMultiplayer &&
		 player.GetGameTitle( ) != jkx::TITLE_UNSET ) {
		canReflect = canReflect && jkx::InGuardConeSP( player, impact.endpos );
	}
	const int defense	 = player.spawnArgs.GetInt( "saber_defense" );
	int ( *draw )( int ) = []( int bound ) {
		return jk2::RandomInteger( gameLocal.random, bound );
	};
	const bool reflected = canReflect && jkx::ReflectBoltSP( player, draw, defense );
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "PLAYER_BOLT_GUARD t=%d move=%d volume=%d eligible=%d defense=%d reflected=%d\n",
						  gameLocal.time, int( saber->saberMoves.Current( ) ),
						  int( impact.c.contents == jkxSaberMoveController::HELD_GUARD_CONTENTS ), int( canReflect ),
						  defense, int( reflected ) );
	}
	if ( reflected ) {
		outgoing = saber->saberMoves.ReflectedBoltDirection( player, jkx::PlayerLookEnemy( player ), shooter,
															 impact.endpos, incoming, player.viewAngles.ToForward( ),
															 defense, cvarSystem->GetCVarBool( "d_saberBattleLog" ) );
		return idAI::saberBoltContact_t::REFLECT;
	}
	return idAI::saberBoltContact_t::IMPACT;
}

bool jkxWeaponSaber::HoldingGuard( ) const {
	return owner != NULL && PlayerBlocking( *owner );
}

bool jkxWeaponSaber::CanGuardHeldBlade( ) const {
	return owner != NULL && gameLocal.time >= owner->spawnArgs.GetInt( "saberPainUntil" ) &&
		   !owner->spawnArgs.GetInt( "parryFallPose" ) && !owner->noclip && !owner->IsInVehicle( ) &&
		   owner->GetPrivateCameraView( ) == NULL && gameLocal.GetCamera( ) == NULL && !gameLocal.inCinematic &&
		   !owner->GuiActive( ) && owner->CanFire( ) && owner->spawnArgs.GetInt( "saber_defense" ) > 0 &&
		   !owner->spawnArgs.GetBool( "script_player_locked" ) && !owner->spawnArgs.GetBool( "script_unarmed" ) &&
		   !wfl.disabled && !wsfl.lowerWeapon && flight == FLIGHT_HELD && !IsHidden( );
}

bool jkxWeaponSaber::PlayBladeReaction( jkx::saberMoveName_t move ) {
	if ( !StartMove( move, jkxSaberMoveController::BLADE_CONTACT ) ) {
		return false;
	}
	if ( !gameLocal.isClient && owner->IsType( jkxMultiplayerPlayer::Type ) && move >= jkx::LS_PARRY_UP &&
		 move <= jkx::LS_PARRY_LL ) {
		static_cast<jkxMultiplayerPlayer *>( owner )->RecordSaberGuard( int( move ) );
	}
	return true;
}

bool jkxWeaponSaber::PlayGuard( const char *clip, bool broken ) {
	const jkx::saberMoveName_t move = saberMoves.Defense( clip, broken, false );
	return PlayBladeReaction( move );
}

// WP_SaberLaunch also checks zoomMode and the camera for a forced disarm.
static bool PlayerBlocksSaberLaunch( idPlayer &player ) {
	return player.spawnArgs.GetBool( "lock_player_weapons" ) || player.IsInVehicle( ) ||
		   PlayerSaberOpticsActive( player ) || gameLocal.inCinematic || gameLocal.GetCamera( ) != NULL ||
		   player.GetPrivateCameraView( ) != NULL;
}

// Script overrides use spawn keys. Each equipped hilt uses Raven's .sab spelling.
bool jkxWeaponSaber::RestrictsMovement( const idPlayer &player, const char *flag ) {
	if ( jkx::GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3SP ) {
		return false;
	}
	static const char *const keys[][ 2 ] = { { "no_flips", "noFlips" },			  { "no_wall_runs", "noWallRuns" },
											 { "no_wall_flips", "noWallFlips" },  { "no_wall_grab", "noWallGrab" },
											 { "no_cartwheels", "noCartwheels" }, { "no_rolls", "noRolls" } };
	for ( const char *const( &key )[ 2 ] : keys ) {
		if ( !idStr::Icmp( key[ 0 ], flag ) && jkx::HiltRestrictsMovementJK3( player.spawnArgs, key[ 1 ] ) ) {
			return true;
		}
	}
	return player.spawnArgs.GetBool( flag ) || ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) &&
												 player.weapon->spawnArgs.GetBool( flag ) );
}

bool jkxWeaponSaber::UsingForceInFlight( const idPlayer &player ) {
	if ( player.weapon != NULL && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
		const jkxWeaponSaber *saber = static_cast<const jkxWeaponSaber *>( player.weapon );
		if ( saber->flight == FLIGHT_OUTBOUND || saber->flight == FLIGHT_RETURNING ) {
			return true;
		}
	}
	idEntityPtr<idEntity> hilt;
	if ( !hilt.SetSpawnId( player.spawnArgs.GetInt( "looseSaberId" ) ) ) {
		return false;
	}
	const idEntity *loose = hilt.GetEntity( );
	return loose != NULL && loose->IsType( jkxLooseSaber::Type ) && loose->spawnArgs.GetBool( "throw_pulling" );
}

// WP_ForcePowerStart counts a successful launch even when WP_SaberLose initiated it.
static void SpendSaberThrowForce( idPlayer &player, int energy, int rank ) {
	player.spawnArgs.SetInt( "forcePower", energy - ( rank == 3 ? 10 : 20 ) );
	jkx::RecordPower( player, "saber_throw" );
}

static void ActivateFlyingSaberSP( idPlayer &actor, bool catching ) {
	const idDict *profile = jkx::EquippedSaber( &actor );
	if ( actor.GetGameTitle( ) == jkx::GAME_JK3 && profile ) {
		// A thrown single-blade staff keeps just its first blade. Catching
		// a deactivated hilt instead restores the entire primary saber.
		const int mask = actor.spawnArgs.GetBool( "saber_active" ) ? actor.spawnArgs.GetInt( "sab_mask1" ) : 0;
		actor.spawnArgs.SetInt( "sab_mask1",
								jkx::FlightMaskJK3SP( profile->GetInt( "numBlades", "1" ),
													  profile->GetBool( "singleBladeThrowable" ), catching, mask ) );
	}
	actor.spawnArgs.SetBool( "saber_active", true );
}

bool jkxWeaponSaber::LaunchSaber( ) {
	if ( owner == NULL || !( owner->usercmd.buttons & BUTTON_ZOOM ) || altHeld || flight != FLIGHT_HELD ||
		 jkx::TryingKataAttackJK3( *owner ) || owner->health <= 0 || gameLocal.isMultiplayer ||
		 gameLocal.world == NULL || owner->GetGameTitle( ) == jkx::TITLE_UNSET || !handMountReady || !IsReady( ) ||
		 wfl.disabled || IsHidden( ) || jkx::WeaponBlockedSP( *owner ) || !jkx::CanThrowSaber( *owner ) ||
		 PlayerBlocksSaberLaunch( *owner ) || owner->spawnArgs.GetBool( "script_unarmed" ) ||
		 owner->spawnArgs.GetBool( "script_player_locked" ) ) {
		return false;
	}
	if ( jkx::SaberYankedSP( *owner ) ) {
		return false;
	}
	if ( owner->GetGameTitle( ) == jkx::GAME_JK3 && !cvarSystem->GetCVarBool( "g_saberNewControlScheme" ) ) {
		const jkx::saberMoveName_t move = saberMoves.Current( );
		const char				  *clip = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
		if ( ( move >= jkx::LS_DUAL_SPIN_PROTECT && move <= jkx::LS_A3_SPECIAL ) ||
			 !idStr::Icmp( clip, "BOTH_A1_SPECIAL" ) || !idStr::Icmp( clip, "BOTH_A2_SPECIAL" ) ||
			 !idStr::Icmp( clip, "BOTH_A3_SPECIAL" ) ) {
			return false;
		}
	}
	const int rank			= idMath::ClampInt( 0, 3, owner->spawnArgs.GetInt( "saber_throw" ) );
	const int energy		= owner->spawnArgs.GetInt( "forcePower", "100" );
	idVec3	  base;
	if ( rank == 0 || energy < 20 || jkx::ForceStartBlockedSP( *owner, jkx::forceActionSP_t::Throw ) ||
		 !jkx::SaberThrowHand( *owner, base ) || !jkx::ClearSaberLaunch( *owner, base ) ) {
		return false;
	}
	if ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL ) {
		const idAnimBlend &legs = *owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
		if ( actorAttack && legs.AnimNum( ) == actorAttack ) {
			owner->spawnArgs.SetInt( "saberThrowLegEnd", legs.GetEndTime( ) );
		}
	}
	StopSwing( );
	ClearFirstPersonHilt( );
	presentation.ClearTrail( );
	presentation.ClearBladeHalo( );
	presentation.ClearBladeStreak( );
	presentation.ClearBladeLight( );
	if ( ignitionPose != 0 ) {
		owner->StopSaberAttackPose( ignitionPose );
		ignitionPose = 0;
	}
	ActivateFlyingSaberSP( *owner, false );
	owner->spawnArgs.Delete( "saberFlightEnemy" );
	SetBladeTravel( true, false );
	SpendSaberThrowForce( *owner, energy, rank );
	const float range = rank == 1 ? 256.0f : 400.0f;
	spawnArgs.SetFloat( "throw_distance", range );
	spawnArgs.SetInt( "throw_bounces", 300 );
	spawnArgs.SetVector( "throw_position", base );
	idVec3 launchDirection = jkx::ThrownAimPoint( *owner, base, PlayerThrowForward( *owner ), range ) - base;
	launchDirection.Normalize( );
	spawnArgs.SetVector( "throw_forward", launchDirection );
	spawnArgs.SetVector( "throw_velocity", vec3_origin );
	spawnArgs.SetFloat( "throw_yaw", owner->viewAngles.yaw );
	spawnArgs.Delete( "throw_direction" );
	spawnArgs.SetInt( "throw_rank", rank );
	spawnArgs.SetInt( "throw_started", gameLocal.time );
	spawnArgs.SetInt( "throw_drain", gameLocal.time + 100 );
	spawnArgs.SetInt( "throw_blocked_since", 0 );
	spawnArgs.SetBool( "throw_inflight", true );
	owner->spawnArgs.SetBool( "saber_inflight", true );
	flight		   = FLIGHT_OUTBOUND;
	owner->spawnArgs.SetInt( "saberThrownCnt", owner->spawnArgs.GetInt( "saberThrownCnt" ) + 1 );
	flightPrevious = false;
	ClearExtraPrimary( );
	UpdateGuidingPose( );
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "JKX_PLAYER_SABER_THROW rank=%d origin=%s energy=%d remaining=%d\n", rank, base.ToString( 2 ),
						  energy, owner->spawnArgs.GetInt( "forcePower" ) );
	}
	return true;
}

// Outcast PM_ForceAnim protects these torso gestures until their last 300 ms.
static bool ForceGestureOwnsTorso( const idAnimBlend &torso, int now, bool academy ) {
	const int end = torso.GetEndTime( );
	const char *clip = torso.AnimFullName( );
	if ( !idStr::Icmpn( clip, "BOTH_DODGE_", 11 ) && ( academy || idStr::Icmpn( clip, "BOTH_DODGE_HOLD_", 16 ) ) ) {
		return true;
	}
	if ( academy && !idStr::Icmp( clip, "BOTH_LOSE_SABER" ) && ( end < 0 || end > now ) ) {
		return true;
	}
	if ( end >= 0 && end - now < 300 ) {
		return false;
	}
	static const char *const gestures[] = { "BOTH_CHOKE1",
											"BOTH_GESTURE1",
											"BOTH_RESISTPUSH",
											"BOTH_FORCEPUSH",
											"BOTH_FORCEPULL",
											"BOTH_MINDTRICK1",
											"BOTH_MINDTRICK2",
											"BOTH_FORCELIGHTNING",
											"BOTH_FORCELIGHTNING_START",
											"BOTH_FORCELIGHTNING_HOLD",
											"BOTH_FORCELIGHTNING_RELEASE",
											"BOTH_FORCEHEAL_START",
											"BOTH_FORCEHEAL_STOP",
											"BOTH_FORCEHEAL_QUICK",
											"BOTH_FORCEGRIP1",
											"BOTH_FORCEGRIP_HOLD",
											"BOTH_FORCEGRIP_RELEASE" };
	if ( academy ) {
		static const char *const extra[] = { "BOTH_FORCE_RAGE",
											 "BOTH_FORCE_2HANDEDLIGHTNING",
											 "BOTH_FORCE_2HANDEDLIGHTNING_START",
											 "BOTH_FORCE_2HANDEDLIGHTNING_HOLD",
											 "BOTH_FORCE_2HANDEDLIGHTNING_RELEASE",
											 "BOTH_FORCE_DRAIN",
											 "BOTH_FORCE_DRAIN_START",
											 "BOTH_FORCE_DRAIN_HOLD",
											 "BOTH_FORCE_DRAIN_RELEASE",
											 "BOTH_FORCE_ABSORB",
											 "BOTH_FORCE_ABSORB_START",
											 "BOTH_FORCE_ABSORB_END",
											 "BOTH_FORCE_PROTECT",
											 "BOTH_FORCE_PROTECT_FAST" };
		for ( const char *gesture : extra ) {
			if ( !idStr::Icmp( clip, gesture ) ) {
				return true;
			}
		}
	}
	for ( const char *gesture : gestures ) {
		if ( !idStr::Icmp( clip, gesture ) ) {
			return true;
		}
	}
	return false;
}

void jkxWeaponSaber::ReleaseGuidingPose( ) {
	const int guide = owner->GetAnimator( )->GetAnim( "BOTH_SABERPULL" );
	if ( guide && actorAttack == guide ) {
		if ( owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == guide ) {
			owner->StopSaberAttackPose( guide );
		}
		actorAttack = 0;
	}
}

// PM_Weapon permits guiding alongside an active left saber in Academy
// multiplayer only when the torso is idle or following ordinary locomotion.
static bool GuidingTorsoJK3MP( const char *clip ) {
	return !idStr::Icmp( clip, "BOTH_SABERDUAL_STANCE" ) || !idStr::Icmp( clip, "BOTH_SABERPULL" ) ||
		   !idStr::Icmp( clip, "BOTH_STAND1" ) || !idStr::Icmp( clip, "BOTH_SWIM_IDLE1" ) ||
		   !idStr::Icmp( clip, "BOTH_SWIMFORWARD" ) || !idStr::Icmp( clip, "BOTH_SWIMBACKWARD" ) ||
		   jkx::RunningAnim( clip, jkx::gameVariant_t::JK3MP ) || jkx::WalkingAnim( clip, jkx::gameVariant_t::JK3MP ) ||
		   jkx::JumpingAnimJK3MP( clip );
}

void jkxWeaponSaber::UpdateGuidingPose( ) {
	if ( owner == NULL || owner->health <= 0 || gameLocal.inCinematic || flight == FLIGHT_HELD ||
		 saberMoves.Paired( ) || jkx::SaberInBrokenParry( saberMoves.Current( ) ) ) {
		return;
	}
	const int guide = owner->GetAnimator( )->GetAnim( "BOTH_SABERPULL" );
	if ( !guide ) {
		return;
	}
	const idAnimBlend *torso   = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	const bool		   settled = flight == FLIGHT_DROPPED && spawnArgs.GetInt( "throw_settled", "-1" ) >= 0;
	const bool		   academy		= owner->GetGameTitle( ) == jkx::GAME_JK3;
	const bool		   fightingLeft = academy && owner->spawnArgs.GetInt( "sab_mask2" ) &&
									  ( !gameLocal.isMultiplayer || ( owner->usercmd.buttons & BUTTON_ATTACK ) ||
										!GuidingTorsoJK3MP( torso->AnimFullName( ) ) );
	if ( settled || fightingLeft ) {
		ReleaseGuidingPose( );
	} else if ( torso->AnimNum( ) != guide &&
				( gameLocal.isMultiplayer || !ForceGestureOwnsTorso( *torso, gameLocal.time, academy ) ) &&
				owner->StartSaberAttackPose( guide, gameLocal.isMultiplayer && !academy ? 100 : 80 ) ) {
		actorAttack = guide;
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "PLAYER_HILT_GUIDE t=%d torso=%s\n", gameLocal.time,
							  owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
		}
	}
}

bool jkxWeaponSaber::LoseHeldSaber( const idVec3 &velocity, bool dying ) {
	if ( flight != FLIGHT_HELD || owner == NULL || ( owner->health <= 0 && !dying ) || GetWorldModel( ) == NULL ) {
		return false;
	}
	idVec3 hand;
	// Academy WP_SaberLaunch's non-attack launch keeps the actual rank
	// and checks clearance without requiring or spending Force.
	const bool academyDrop =
		jkx::GameVariant( owner->GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3SP;
	if ( !academyDrop ) {
		owner->spawnArgs.SetInt( "saber_throw", 1 );
	}
	const int energy = owner->spawnArgs.GetInt( "forcePower", "100" );
	if ( ( !academyDrop && energy < 20 ) || PlayerBlocksSaberLaunch( *owner ) || !jkx::SaberThrowHand( *owner, hand ) ||
		 !jkx::ClearSaberLaunch( *owner, hand ) || !jkx::InitDisarmAngles( *owner, *GetWorldModel( ) ) ) {
		return false;
	}
	if ( !academyDrop ) {
		SpendSaberThrowForce( *owner, energy, 1 );
	}
	spawnArgs.SetInt( "throw_rank", academyDrop ? owner->spawnArgs.GetInt( "saber_throw" ) : 1 );
	DropHilt( hand, velocity );
	return true;
}

// WP_SetSaberOrigin uses the no-fail non-attack launch. An airborne
// hilt keeps its current momentum and a held one starts at rest.
bool jkxWeaponSaber::DropSaberScriptSP( const idVec3 &position ) {
	if ( gameLocal.isMultiplayer || !owner || owner->GetGameTitle( ) != jkx::GAME_JK3 || !GetWorldModel( ) ) {
		return false;
	}
	const bool held = flight == FLIGHT_HELD;
	if ( held ) {
		jkx::InitDisarmAngles( *owner, *GetWorldModel( ) );
		spawnArgs.SetInt( "throw_rank", Max( 1, owner->spawnArgs.GetInt( "saber_throw" ) ) );
	}
	DropHilt( position, held ? vec3_origin : spawnArgs.GetVector( "throw_velocity" ) );
	return true;
}

void jkxWeaponSaber::KnockAwayThrow( const idEntity &defender ) {
	DropHilt( spawnArgs.GetVector( "throw_position" ), spawnArgs.GetVector( "throw_velocity" ) );
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "PLAYER_HILT_DEFLECT t=%d actor=%s rank=%d lit=0\n", gameLocal.time, defender.GetName( ),
						  spawnArgs.GetInt( "throw_rank" ) );
	}
}

void jkxWeaponSaber::DropHilt( const idVec3 &position, const idVec3 &velocity ) {
	const float spin   = jkx::HiltSpinSpeed( spawnArgs.GetInt( "throw_rank", "1" ) );
	idAngles	angles = jkx::FlyingHiltAngles( flight != FLIGHT_OUTBOUND && !jkx::SpinningReturnSP( *owner ),
												PlayerThrowForward( *owner ), spawnArgs.GetFloat( "throw_yaw" ), spin,
												gameLocal.time - spawnArgs.GetInt( "throw_started" ) );
	if ( flight == FLIGHT_HELD ) {
		angles = owner->spawnArgs.GetAngles( "saberLastFlightAngles" );
	}
	if ( flight == FLIGHT_HELD && cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "PLAYER_DISARM_AXIS t=%d angles=%s\n", gameLocal.time, angles.ToString( 2 ) );
	}
	jkx::SetLooseHiltSpin( spawnArgs, angles,
						   flight == FLIGHT_RETURNING && !jkx::SpinningReturnSP( *owner ) ? 0.0f : spin );
	saberMoves.ClearBladeHistory( );
	flightPrevious = false;
	ClearExtraPrimary( );
	flight		   = FLIGHT_DROPPED;
	owner->spawnArgs.SetBool( "saber_inflight", true );
	owner->spawnArgs.SetBool( "saber_active", false );
	spawnArgs.SetBool( "throw_inflight", true );
	spawnArgs.SetBool( "throw_unlit", true );
	// WP_SaberDrop clears the limited return bounce state before a pull.
	spawnArgs.SetInt( "throw_bounces", 0 );
	owner->spawnArgs.Delete( "saberFlightEnemy" );
	spawnArgs.SetFloat( "throw_distance", 0.0f );
	spawnArgs.SetVector( "throw_position", position );
	spawnArgs.SetVector( "throw_velocity", velocity );
	spawnArgs.SetFloat( "throw_yaw", owner->viewAngles.yaw );
	spawnArgs.SetInt( "throw_started", gameLocal.time );
	spawnArgs.Delete( "throw_settled" );
	presentation.Clear( );
	ClearFirstPersonHilt( );
	SetBladeTravel( false, false, &position );
}

void jkxWeaponSaber::UpdateDroppedHilt( idVec3 &position, const idVec3 &hand ) {
	const int settled = spawnArgs.GetInt( "throw_settled", "-1" );
	if ( settled < 0 ) {
		idVec3 velocity = spawnArgs.GetVector( "throw_velocity" );
		if ( jkx::StepDroppedHilt( *owner, spawnArgs, position, velocity, CurrentBladeLength( ) > 0.0f ) ) {
			spawnArgs.SetInt( "throw_settled", gameLocal.time );
			if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				gameLocal.Printf( "PLAYER_HILT_SETTLE t=%d position=%s\n", gameLocal.time, position.ToString( 2 ) );
			}
		}
		spawnArgs.SetVector( "throw_position", position );
		spawnArgs.SetVector( "throw_velocity", velocity );
	}
	if ( jkx::SaberInBrokenParry( saberMoves.Current( ) ) || jkx::SaberYankedSP( *owner ) ) {
		return;
	}
	if ( jkx::RecoverDroppedSaberSP( gameLocal.time, settled, true ) ) {
		jkx::PlayHiltSound( *owner, position, jkx::SaberCatchSample( *owner ) );
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "PLAYER_HILT_TIMEOUT t=%d settled=%d position=%s\n", gameLocal.time, settled,
							  position.ToString( 2 ) );
		}
		ClearThrow( );
		return;
	}
	if ( owner->usercmd.buttons & BUTTON_ATTACK ) {
		const idClipModel hull( ( idTraceModel( idBounds( vec3_origin ).Expand( 3.0f ) ) ) );
		trace_t			  clearance;
		gameLocal.Translation( owner, clearance, position, hand, &hull, mat3_identity, MASK_SOLID, owner );
		if ( clearance.fraction < 1.0f ||
			 gameLocal.Contents( owner, position, &hull, mat3_identity, MASK_SOLID, owner ) ) {
			if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				gameLocal.Printf( "PLAYER_HILT_PULL_BLOCKED t=%d fraction=%.3f\n", gameLocal.time, clearance.fraction );
			}
			return;
		}
	} else if ( !owner->GetPhysics( )->GetAbsBounds( ).ContainsPoint( position ) ) {
		return;
	}
	flight = FLIGHT_RETURNING;
	jkx::PlayForceCue( *owner, "snd_pull" );
}

void jkxWeaponSaber::ReturnSaber( ) {
	if ( flight == FLIGHT_OUTBOUND && !jkx::SaberInBrokenParry( saberMoves.Current( ) ) ) {
		flight = FLIGHT_RETURNING;
		if ( jkx::LogEnabled( d_weapon, 2 ) ) {
			gameLocal.Printf( "JKX_PLAYER_SABER_RETURN\n" );
		}
	}
}

void jkxWeaponSaber::ClearThrow( ) {
	ClearReturnPulse( );
	if ( flight != FLIGHT_HELD ) {
		ClearExtraPrimary( );
	}
	if ( owner != NULL && flight != FLIGHT_HELD ) {
		jkx::StopFlightSound( owner->spawnArgs );
	}
	if ( flight != FLIGHT_HELD && jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "JKX_PLAYER_SABER_CLEAR flight=%d status=%d lower=%d disabled=%d\n", int( flight ),
						  int( status ), int( wsfl.lowerWeapon ), int( wfl.disabled ) );
	}
	if ( thrownHiltHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( thrownHiltHandle );
		thrownHiltHandle = -1;
	}
	if ( flight != FLIGHT_HELD ) {
		idAnimatedEntity *hilt = GetWorldModel( );
		if ( hilt != NULL ) {
			hilt->Show( );
		}
		if ( owner != NULL ) {
			owner->spawnArgs.SetBool( "saber_inflight", false );
			owner->spawnArgs.Delete( "saberFlightEnemy" );
			if ( actorAttack != 0 ) {
				owner->StopSaberAttackPose( actorAttack );
				actorAttack = 0;
			}
		}
	}
	flight		   = FLIGHT_HELD;
	flightPrevious = false;
	presentation.ClearTrail( );
	spawnArgs.Delete( "throw_inflight" );
	spawnArgs.Delete( "throw_unlit" );
}

idVec3 jkxWeaponSaber::ThrowTarget( int rank, const idVec3 &hand, idActor *&target ) const {
	static const float ranges[] = { 0, 256, 400, 400 };
	target						= NULL;
	const idVec3 position		= spawnArgs.GetVector( "throw_position" );
	if ( rank == 1 ) {
		return position + ranges[ rank ] * spawnArgs.GetVector( "throw_forward" );
	}
	const idVec3 forward = PlayerThrowForward( *owner );
	if ( rank == 3 ) {
		target = jkx::ThrownSaberEnemy( *owner, jkx::PlayerLookEnemy( *owner ), hand, position, false );
		if ( target != NULL ) {
			idVec3 goal = jkx::OutcastActorOrigin( *target );
			goal.z += ( target->GetPhysics( )->GetAbsBounds( )[ 1 ].z - goal.z ) * 0.5f;
			return goal;
		}
	}
	const float range = spawnArgs.GetFloat( "throw_distance" );
	return jkx::ThrownAimPoint( *owner, hand, forward, range );
}

bool jkxWeaponSaber::ReadThrow( idVec3 &position, idVec3 &direction, bool includeReturning ) const {
	if ( flight == FLIGHT_HELD || spawnArgs.GetBool( "throw_unlit" ) ||
		 ( flight == FLIGHT_RETURNING && !includeReturning ) ) {
		return false;
	}
	position  = spawnArgs.GetVector( "throw_position" );
	direction = spawnArgs.GetVector( "throw_direction", spawnArgs.GetString( "throw_forward" ) );
	return true;
}

void jkxWeaponSaber::RunThrownSaber( ) {
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	if ( owner == NULL || owner->health <= 0 || wfl.disabled || gameLocal.inCinematic ||
		 owner->GetPrivateCameraView( ) != NULL ) {
		ClearThrow( );
		presentation.Clear( );
		return;
	}
	idVec3			  hand;
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( hilt == NULL || !jkx::SaberThrowHand( *owner, hand ) ) {
		ClearThrow( );
		return;
	}
	idVec3 position = spawnArgs.GetVector( "throw_position" );
	if ( ( flight == FLIGHT_RETURNING || flight == FLIGHT_DROPPED ) && !jkx::SaberYankedSP( *owner ) &&
		 ( position - hand ).LengthSqr( ) <= Square( 16.0f ) ) {
		trace_t catchTrace;
		bool	startSolid;
		jkx::TraceSaberCatch( *owner, hand, catchTrace, startSolid );
		if ( !startSolid && catchTrace.fraction >= 1.0f && !jkx::SaberInBrokenParry( saberMoves.Current( ) ) ) {
			jkx::PlayHiltSound( *owner, position, jkx::SaberCatchSample( *owner ) );
			ClearThrow( );
			ActivateFlyingSaberSP( *owner, true );
			SetBladeTravel( true, false );
			if ( jkx::LogEnabled( d_weapon, 2 ) ) {
				gameLocal.Printf( "JKX_PLAYER_SABER_CATCH\n" );
			}
		}
		return;
	}
	if ( flight == FLIGHT_DROPPED ) {
		UpdateDroppedHilt( position, hand );
		if ( flight != FLIGHT_HELD ) {
			idVec3 base;
			idMat3 axis;
			PresentFlyingHilt( *hilt, position, jkx::LooseHiltAngles( spawnArgs ), base, axis );
		}
		return;
	}
	const int  rank = spawnArgs.GetInt( "throw_rank", "1" );
	const int  age	= gameLocal.time - spawnArgs.GetInt( "throw_started" );
	const bool held = ( owner->usercmd.buttons & BUTTON_ZOOM ) != 0;
	if ( jkx::RecallFlyingSaberSP( rank, age, held, false, false ) ) {
		ReturnSaber( );
	} else if ( rank == 3 && flight == FLIGHT_OUTBOUND && gameLocal.time >= spawnArgs.GetInt( "throw_drain" ) ) {
		const int energy = owner->spawnArgs.GetInt( "forcePower", "100" );
		if ( energy <= 0 ) {
			ReturnSaber( );
		} else {
			owner->spawnArgs.SetInt( "forcePower", energy - 1 );
			spawnArgs.SetInt( "throw_drain", gameLocal.time + 100 );
		}
	}
	const bool	 returning = flight == FLIGHT_RETURNING;
	idActor		*target	   = NULL;
	float		 command   = spawnArgs.GetFloat( "throw_distance" );
	const idVec3 start	   = position;
	const idVec3 goal	   = returning ? jkx::ThrownAimPoint( *owner, hand, PlayerThrowForward( *owner ), command )
									   : ThrowTarget( rank, hand, target );
	if ( target != NULL ) {
		command = ( jkx::OutcastActorOrigin( *target ) - hand ).Length( );
	}
	idVec3		 direction = goal - position;
	const float	 distance  = direction.Normalize( );
	spawnArgs.SetVector( "throw_direction", direction );
	const float targetMaxX = target != NULL ? target->GetPhysics( )->GetBounds( )[ 1 ].x : 0.0f;
	const float speed	   = jk2::SaberFlightSpeed( rank, returning, distance, target != NULL, targetMaxX );
	spawnArgs.SetVector( "throw_velocity", direction * speed );
	const float step = speed * MS2SEC( gameLocal.msec );

	trace_t trace;
	gameLocal.TraceBounds( owner, trace, position, position + direction * Min( distance, step ),
						   idBounds( vec3_origin ).Expand( 3.0f ),
						   saberMoves.FlyingHiltMask( CurrentBladeLength( ) > 0.0f ), owner );
	position = trace.endpos;
	if ( !spawnArgs.GetBool( "throw_unlit" ) ) {
		jkx::ThrownSaberAlert( *owner, position, AlertBladeLength( ) );
	}
	if ( trace.fraction < 1.0f ) {
		idEntity *hit = gameLocal.GetTraceEntity( trace );
		const bool brush = jkx::HandleHiltImpact( *owner, trace, direction, CurrentBladeLength( ) > 0.0f );
		if ( !brush && jkxJedi::DeflectThrownHilt( hit, position, owner ) ) {
			DropHilt( position, direction * speed );
			idVec3 base;
			idMat3 axis;
			PresentFlyingHilt( *hilt, position, jkx::LooseHiltAngles( spawnArgs ), base, axis );
			if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				gameLocal.Printf( "PLAYER_HILT_IMPACT t=%d target=%s returning=%d\n", gameLocal.time, hit->GetName( ),
								  int( returning ) );
				gameLocal.Printf( "PLAYER_HILT_DEFLECT t=%d actor=%s rank=%d lit=%d\n", gameLocal.time, hit->GetName( ),
								  rank, int( owner->spawnArgs.GetBool( "saber_active" ) ) );
			}
			return;
		}
		if ( brush ) {
			StartSound( "snd_hit", SND_CHANNEL_WEAPON, 0, false, NULL );
		} else {
			ReturnSaber( );
		}
		if ( !brush && hit != NULL && !hit->fl.takedamage && flight == FLIGHT_RETURNING ) {
			int remaining = spawnArgs.GetInt( "throw_bounces", "300" );
			if ( !jkx::BounceReturningHilt( *owner, *hit, trace, hand, returning,
											cvarSystem->GetCVarBool( "d_saberBattleLog" ), position, command,
											remaining ) ) {
				DropHilt( position, direction * speed );
				return;
			}
			spawnArgs.SetInt( "throw_bounces", remaining );
		} else if ( !brush && trace.c.normal.LengthSqr( ) > 0.5f ) {
			position += trace.c.normal * CM_CLIP_EPSILON;
		}
	}
	// WP_SaberThrow samples the hand-to-hilt distance before WP_RunSaber advances the hilt.
	if ( rank == 1 && flight == FLIGHT_OUTBOUND ) {
		const float distanceBeforeStep = ( start - hand ).Length( );
		if ( distanceBeforeStep >= command ) {
			ReturnSaber( );
		}
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "SABER_THROW_RANGE t=%d before=%.6f after=%.6f limit=%.6f returning=%d\n", gameLocal.time,
							  distanceBeforeStep, ( position - hand ).Length( ), command,
							  int( flight == FLIGHT_RETURNING ) );
		}
	}
	if ( flight == FLIGHT_RETURNING ) {
		command = jkx::ReturningHiltDistance( command, hand, start );
	}
	spawnArgs.SetFloat( "throw_distance", command );
	spawnArgs.SetVector( "throw_position", position );
	const idAngles angles =
		jkx::FlyingHiltAngles( returning && !jkx::SpinningReturnSP( *owner ), PlayerThrowForward( *owner ),
							   spawnArgs.GetFloat( "throw_yaw" ), jkx::HiltSpinSpeed( rank ), age );
	PresentThrownBlade( *hilt, position, angles );
}

// Short contacts can expire within the rollback window. Preserve the visual
// response independently of the server's block deadline and the next attack.
void jkxWeaponSaber::QueueNetworkGuard( jkx::saberMoveName_t move, int time ) {
	if ( time > guardContact ) {
		guardContact = time;
		pendingGuard = move;
	}
}

void jkxWeaponSaber::ClearNetworkGuard( ) {
	if ( guardPose && owner && owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == guardPose ) {
		owner->StopSaberAttackPose( guardPose );
	}
	guardPose	 = 0;
	guardEnd	 = 0;
	pendingGuard = jkx::LS_NONE;
}

void jkxWeaponSaber::PresentNetworkGuard( ) {
	if ( !guardPose && pendingGuard == jkx::LS_NONE ) {
		return;
	}
	if ( flight != FLIGHT_HELD || owner->health <= 0 || owner->spectating || wsfl.lowerWeapon ||
		 ( owner->usercmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) ||
		 !owner->spawnArgs.GetBool( "saber_active", "1" ) ||
		 ( guardPose && pendingGuard == jkx::LS_NONE && gameLocal.time >= guardEnd ) ) {
		ClearNetworkGuard( );
		return;
	}
	if ( pendingGuard != jkx::LS_NONE ) {
		const jkx::saberMoveName_t move = pendingGuard;
		pendingGuard					= jkx::LS_NONE;
		if ( actorAttack == 0 && saberMoves.Phase( ) == jkxSaberMoveController::PHASE_NONE ) {
			const int anim = owner->GetAnimator( )->GetAnim( jkxSaberMoveController::Clip( move, moveStyle ) );
			if ( owner->StartSaberAttackPose( anim, jkx::saberMoveData[ move ].blendTime, false, guardPose ) ) {
				guardPose = anim;
				guardEnd  = gameLocal.time + 150;
			}
		}
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_GUARD slot=%d time=%d contact=%d move=%d clip=%s\n", owner->entityNumber,
							  gameLocal.time, guardContact, int( move ),
							  owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
		}
	}
}

void jkxWeaponSaber::TraceOffhand( const char *source, int time ) const {
	if ( flight == FLIGHT_HELD || owner->GetGameTitle( ) != jkx::GAME_JK3 ||
		 !cvarSystem->GetCVarBool( "d_predictionLog" ) || !jkx::EquippedSaber( owner, 2 ) ) {
		return;
	}
	const jkxSaberPresentation *blade = additionalBlades[ 1 ][ 0 ];
	gameLocal.Printf( "JKX_OFFHAND slot=%d phase=%d hilt=%d blade=%d source=%s time=%d\n", owner->entityNumber,
					  int( flight ), offhandHandle >= 0, blade && blade->IsVisible( ), source, time );
}

void jkxWeaponSaber::PresentNetworkFlight( ) {
	jkx::saberFlight_t state = static_cast<jkxMultiplayerPlayer *>( owner )->SaberFlight( );
	// If the first sample after outbound is already caught, interpolate the
	// authoritative return for presentation only. New input takes precedence.
	const int now = Max( gameLocal.time, gameLocal.realClientTime );
	// Remote snapshots can also skip the whole outbound leg. Consume the
	// launch once and sample its actual start and contact on the render clock.
	if ( gameLocal.isClient && !owner->IsLocalClient( ) && state.launchTime && owner->health > 0 &&
		 !owner->spectating && !wsfl.lowerWeapon ) {
		if ( networkLaunchTime != state.launchTime ) {
			networkLaunchTime = state.launchTime;
			if ( state.turnTime > state.launchTime && flight == FLIGHT_HELD ) {
				networkOutbound.Init( now, state.turnTime - state.launchTime, state.launchPosition,
									  state.turnPosition );
			} else {
				networkOutbound.Init( now, 0, state.position, state.position );
			}
		}
		if ( state.turnTime && !networkOutbound.IsDone( now ) ) {
			state.position	= networkOutbound.GetCurrentValue( now );
			state.rank		= state.launchRank;
			state.returning = false;
		}
	}
	if ( gameLocal.isClient && !state.rank && state.turnTime && flight != FLIGHT_HELD && owner->health > 0 &&
		 !owner->spectating && !wsfl.lowerWeapon && !( owner->usercmd.buttons & BUTTON_ATTACK ) ) {
		idVec3 hand;
		if ( flight == FLIGHT_OUTBOUND && state.turnTime != networkTurnTime && jkx::SaberThrowHand( *owner, hand ) ) {
			networkTurnTime = state.turnTime;
			networkReturn.Init( now, state.throwDelay - 300 - state.turnTime, state.turnPosition, hand );
		}
		if ( state.turnTime == networkTurnTime && !networkReturn.IsDone( now ) ) {
			state.position	 = networkReturn.GetCurrentValue( now );
			state.rank		 = spawnArgs.GetInt( "throw_rank" );
			state.returning	 = true;
			state.launchTime = state.turnTime;
		}
	}
	const flight_t next = state.rank ? ( state.returning ? FLIGHT_RETURNING : FLIGHT_OUTBOUND ) : FLIGHT_HELD;
	if ( next != flight && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_HILT slot=%d time=%d phase=%d rank=%d\n", owner->entityNumber, gameLocal.time,
						  int( next ), state.rank );
	}
	if ( next == FLIGHT_HELD ) {
		if ( flight != FLIGHT_HELD ) {
			if ( state.turnTime && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf( "JKX_CATCH slot=%d turn=%d catch=%d\n", owner->entityNumber, state.turnTime,
								  state.throwDelay - 300 );
			}
			ClearThrow( );
		}
		return;
	}
	if ( flight == FLIGHT_HELD ) {
		StopSwing( );
		ClearExtraPrimary( );
		presentation.ClearTrail( );
		owner->spawnArgs.SetBool( "saber_inflight", true );
		spawnArgs.SetBool( "throw_inflight", true );
	}
	flight = next;
	spawnArgs.SetInt( "throw_rank", state.rank );
	spawnArgs.SetVector( "throw_position", state.position );
	spawnArgs.SetVector( "throw_velocity", state.velocity );
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( owner->GetGameTitle( ) == jkx::GAME_JK3 ) {
		const bool lit = owner->spawnArgs.GetBool( "saber_active", "1" );
		spawnArgs.SetBool( "throw_unlit", !lit );
		SetBladeTravel( lit, false, &state.position );
		if ( !lit ) {
			// The replicated missile presents the downed hilt, including its
			// own tumble. Retain the flight for the eventual return.
			ClearReturnPulse( );
			if ( thrownHiltHandle != -1 ) {
				gameRenderWorld->FreeEntityDef( thrownHiltHandle );
				thrownHiltHandle = -1;
			}
			if ( hilt ) {
				hilt->Hide( );
			}
			ClearFirstPersonHilt( );
			ClearExtraPrimary( );
			presentation.Clear( );
			return;
		}
	}
	if ( hilt ) {
		// Keep the authoritative interception volume and spinning hilt together.
		const bool	   align  = state.returning && !static_cast<jkxMultiplayerPlayer *>( owner )->SpinningHiltMP( );
		const idAngles angles = jkx::FlyingHiltAngles( align, PlayerThrowForward( *owner ), state.yaw, 800.0f,
													   gameLocal.time - state.launchTime );
		PresentThrownBlade( *hilt, state.position, angles );
	}
}

static float DisplayBladeLength( const idPlayer &actor, float length ) {
	if ( gameLocal.isMultiplayer && actor.GetGameTitle( ) == jkx::GAME_JK2 ) {
		const idPlayer *viewer = gameLocal.GetLocalPlayer( );
		if ( viewer ) {
			return jkx::DisplayBladeJK2MP( length, viewer->spectating, viewer->entityNumber, viewer->spectator );
		}
	}
	return length;
}

static void CompensateBladeJK3MP( idActor &owner, int index, const idVec3 &base, const idVec3 &tip ) {
	if ( gameLocal.isNewFrame && gameLocal.isMultiplayer && owner.GetGameTitle( ) == jkx::GAME_JK3 &&
		 owner.IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer &>( owner ).CompensateSaberHitMP( index, base, tip );
	}
}

void jkx::PresentExtraFlightBlade( idActor &owner, idAnimatedEntity &hilt, const idDict &profile,
								   const renderEntity_t &model, jkxSaberMoveController &moves,
								   jkxSaberPresentation &effect, int index, float length, const idVec3 &tint,
								   const idVec3 &position, bool returning ) {
	idVec3		offset;
	idMat3		socket;
	const float maximum =
		profile.GetFloat( va( "saberLength%d", index + 1 ), profile.GetString( "saberLength", "32" ) );
	if ( length <= 0.0f || maximum <= 0.0f || !SaberHiltSocket( hilt, profile, offset, socket, index + 1 ) ) {
		effect.Clear( );
		moves.ResetBladeSample( index );
		return;
	}
	// The first bolt anchors the transformed flying model. Sample every
	// other bolt on that model, never on the hidden hand attachment.
	const idVec3 base = model.origin + offset * model.axis;
	const idVec3 end  = base - socket[ 0 ] * model.axis * length;
	CompensateBladeJK3MP( owner, index, base, end );
	trace_t solid;
	gameLocal.TracePoint( &owner, solid, base, end, MASK_SOLID, &owner );
	const float radius = profile.GetFloat( va( "saberRadius%d", index + 1 ), profile.GetString( "saberRadius", "3" ) );
	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	effect.PresentScorch( owner, solid, ( solid.endpos - base ).LengthSqr( ) > 0.0001f, index );
	effect.Present( owner, base, solid.endpos, tint, length / maximum, 0,
					viewer ? gameLocal.GetLocalPlayer( )->GetRenderView( ) : NULL, solid.fraction >= 1.0f,
					gameLocal.isMultiplayer || !returning || SpinningReturnSP( owner ), true, radius / 3.0f, index,
					true );
	if ( !gameLocal.isMultiplayer ) {
		moves.SubmitExtraThrow( owner, position, base, solid.endpos, returning, index );
	}
}

void jkxWeaponSaber::PresentThrownBlade( idAnimatedEntity &hilt, const idVec3 &position, const idAngles &angles ) {
	idVec3 base;
	idMat3 axis;
	if ( !PresentFlyingHilt( hilt, position, angles, base, axis ) || spawnArgs.GetBool( "throw_unlit" ) ) {
		return;
	}
	const float	 length = DisplayBladeLength( *owner, CurrentBladeLength( ) );
	const idVec3 end	= base - axis[ 0 ] * length;
	trace_t		 blade;
	CompensateBladeJK3MP( *owner, 0, base, end );
	gameLocal.TracePoint( owner, blade, base, end, MASK_SOLID, owner );
	const idVec3	  tint	   = SaberTint( *owner );
	presentation.PresentScorch( *owner, blade, ( blade.endpos - base ).LengthSqr( ) > 0.0001f );
	const idDict *profile = jkx::EquippedSaber( owner );
	const float	  maximum = profile ? profile->GetFloat( "saberLength", "32" ) : jkx::SABER_BLADE_LENGTH;
	const float	  radius  = profile ? profile->GetFloat( "saberRadius", "3" ) : 3.0f;
	presentation.Present( *owner, base, blade.endpos, tint, length / maximum, 0, owner->GetRenderView( ),
						  blade.fraction >= 1.0f,
						  gameLocal.isMultiplayer || flight != FLIGHT_RETURNING || jkx::SpinningReturnSP( *owner ),
						  true, radius / 3.0f, 0, true );
	if ( !gameLocal.isMultiplayer &&
		 saberMoves.SubmitThrow( *owner, position, base, blade.endpos, flightOldBase, flightOldTip, flightPrevious,
								 flight == FLIGHT_RETURNING ) ) {
		flightOldBase  = base;
		flightOldTip   = blade.endpos;
		flightPrevious = true;
	}
	const renderEntity_t *model =
		profile && thrownHiltHandle != -1 ? gameRenderWorld->GetRenderEntity( thrownHiltHandle ) : NULL;
	if ( model ) {
		const int count = idMath::ClampInt( 1, 8, profile->GetInt( "numBlades", "1" ) );
		for ( int i = 1; i < count; ++i ) {
			jkxSaberPresentation *&effect = additionalBlades[ 0 ][ i ];
			if ( !effect ) {
				effect = new jkxSaberPresentation;
			}
			const float maxLength =
				profile->GetFloat( va( "saberLength%d", i + 1 ), profile->GetString( "saberLength", "32" ) );
			jkx::PresentExtraFlightBlade( *owner, hilt, *profile, *model, saberMoves, *effect, i,
										  ProfileLength( 1, i + 1, maxLength ), SaberTint( *owner, 1, i + 1 ), position,
										  flight == FLIGHT_RETURNING );
		}
		if ( count > 2 ) {
			jkxSaberPresentation *group[ 8 ] = { &presentation };
			for ( int i = 1; i < count; ++i ) {
				group[ i ] = additionalBlades[ 0 ][ i ];
			}
			jkxSaberPresentation::CombineLights( *owner, 0, group );
		}
	}
}

void jkx::ClearSaberPulse( qhandle_t ( &handles )[ 16 ] ) {
	for ( qhandle_t &handle : handles ) {
		if ( handle != -1 ) {
			gameRenderWorld->FreeEntityDef( handle );
			handle = -1;
		}
	}
}

void jkx::PresentSaberPulse( qhandle_t ( &handles )[ 16 ], const renderEntity_t &model, idPlayer &viewer, bool pulse,
							 const idVec3 *hand, const idMaterial *bubble ) {
	const renderView_t *view  = viewer.GetRenderView( );
	const idMaterial   *shell = declManager->FindMaterial( "jkx/saber/return_shell", false );
	const idMaterial   *glow  = declManager->FindMaterial( "jkx/saber/contact_glow", false );
	if ( !view || !shell || !glow ) {
		ClearSaberPulse( handles );
		return;
	}
	// CG_AddRefEntWithTransportEffect adds the yellow tint over the original
	// hilt, then marks its length and, only while guiding it, the player's hand.
	const float light = jkx::SaberPulseStrength( idMath::Sin( gameLocal.time * 0.003f ) );
	for ( int i = 0; i < 16; ++i ) {
		qhandle_t &handle = handles[ i ];
		if ( i == 15 ? !hand && !bubble : !pulse ) {
			if ( handle != -1 ) {
				gameRenderWorld->FreeEntityDef( handle );
				handle = -1;
			}
			continue;
		}
		renderEntity_t layer = { };
		if ( i == 0 || ( i == 15 && bubble ) ) {
			layer			   = model;
			layer.callback	   = NULL;
			layer.callbackData = NULL;
			layer.customShader = i == 0 ? shell : bubble;
			if ( i == 15 ) {
				layer.weaponDepthHackInViewID = view->viewID;
			}
		} else {
			const float size   = i == 15 ? 8.0f : 5.5f;
			layer.origin	   = i == 15 ? *hand : model.origin + model.axis[ 2 ] * SaberGlowOffset( i );
			layer.axis		   = view->viewaxis;
			layer.bounds	   = idBounds( vec3_origin ).Expand( size );
			layer.hModel	   = renderModelManager->FindModel( "_sprite" );
			layer.customShader = glow;
			layer.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = size;
			layer.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = size;
		}
		// Only the model RGB is packed to bytes. FX sprites use floating alpha.
		const float strength				  = SaberGlowStrength( i, bubble != NULL, light );
		layer.entityNum						  = model.entityNum;
		layer.noShadow						  = true;
		layer.shaderParms[ SHADERPARM_RED ]	  = strength;
		layer.shaderParms[ SHADERPARM_GREEN ] = strength;
		layer.shaderParms[ SHADERPARM_BLUE ]  = 0;
		layer.shaderParms[ SHADERPARM_ALPHA ] = 1;
		if ( handle == -1 ) {
			handle = gameRenderWorld->AddEntityDef( &layer );
		} else {
			gameRenderWorld->UpdateEntityDef( handle, &layer );
		}
	}
}

void jkxWeaponSaber::ClearReturnPulse( ) {
	jkx::ClearSaberPulse( returnPulse );
}

void jkxWeaponSaber::PresentReturnPulse( const renderEntity_t &model ) {
	idPlayer  *viewer = gameLocal.GetLocalPlayer( );
	const bool arena  = gameLocal.isMultiplayer && owner->IsType( jkxMultiplayerPlayer::Type );
	const bool pulse =
		arena ? jkx::SaberPulseMP( flight == FLIGHT_RETURNING,
								   static_cast<jkxMultiplayerPlayer *>( owner )->SpinningHiltMP( ) )
			  : jkx::SaberPulseSP( gameLocal.isMultiplayer, owner == viewer, owner->health, flight == FLIGHT_RETURNING,
								   flight == FLIGHT_DROPPED, spawnArgs.GetBool( "throw_unlit" ) );
	if ( !viewer || ( !pulse && !arena ) ) {
		ClearReturnPulse( );
		return;
	}
	idVec3	   hand;
	const bool guiding = ( arena || jkx::EquippedSaber( owner ) ) && jkx::SaberThrowHand( *owner, hand );
	jkx::PresentSaberPulse( returnPulse, model, *viewer, pulse, guiding ? &hand : NULL, NULL );
}

bool jkxWeaponSaber::PresentFlyingHilt( idAnimatedEntity &hilt, const idVec3 &position, const idAngles &angles,
										idVec3 &base, idMat3 &axis ) {
	const idDict *definition =
		jkx::EquippedSaber( owner ) ? &spawnArgs : gameLocal.FindEntityDefDict( "weapon_saber", false );
	renderEntity_t model;
	if ( definition == NULL || !jkx::SaberFlightModel( hilt, *definition, position, angles, model, base, axis ) ) {
		ClearThrow( );
		return false;
	}
	owner->spawnArgs.SetAngles( "saberLastFlightAngles", angles );
	hilt.Hide( );
	ClearFirstPersonHilt( );
	model.entityNum = owner->entityNumber;
	if ( thrownHiltHandle == -1 ) {
		thrownHiltHandle = gameRenderWorld->AddEntityDef( &model );
	} else {
		gameRenderWorld->UpdateEntityDef( thrownHiltHandle, &model );
	}
	PresentReturnPulse( model );
	return true;
}

void jkxWeaponSaber::InterruptDualJumpAttack( ) {
	if ( !owner || !actorAttack || saberMoves.Current( ) != jkx::LS_JUMPATTACK_DUAL ||
		 owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != actorAttack ||
		 owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != actorAttack ) {
		return;
	}
	// G_FixMins releases both timers only when the jump ends in a forced
	// crouch. Leave a newer attack, damage pose or scripted action alone.
	StopSwing( );
	SetState( "Idle", 0 );
}

void jkxWeaponSaber::InterruptMoveForForceThrow( ) {
	if ( flight != FLIGHT_HELD ) {
		ReleaseGuidingPose( );
		return;
	}
	if ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_NONE ) {
		return;
	}
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "SABER_INTERRUPT actor=%s t=%d move=%d expectedEnd=%d cause=force_throw\n", owner->GetName( ),
						  gameLocal.time, int( saberMoves.Current( ) ), saberMoves.EndTime( ) );
	}
	StopSwing( );
	SetState( "Idle", 0 );
}

// An earlier replay may have advanced the windup before the movement
// command reached this client. Only relinquish our own speculative leg pose.
bool jkxWeaponSaber::RemoteStrikeReleasesLegs( const usercmd_t &cmd ) const {
	return owner && actorAttack &&
		   jkx::SaberLegCommand( gameLocal.time, remoteWindupStart, saberMoves.StartTime( ), remoteFullWindup ) &&
		   ( cmd.forwardmove || cmd.rightmove || cmd.upmove ) &&
		   saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE &&
		   !jkxSaberMoveController::FullBody( saberMoves.Current( ), moveStyle ) &&
		   owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == actorAttack &&
		   owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) == actorAttack;
}

// PM_WeaponLightsaber commits the ordinary cut at windup. No later button
// state is needed for this step. Leave chaining and contact to server snapshots.
void jkxWeaponSaber::AdvanceRemoteWindup( ) {
	if ( !owner || flight != FLIGHT_HELD || !owner->spawnArgs.GetBool( "saber_active", "1" ) || wsfl.lowerWeapon ||
		 saberMoves.Phase( ) != jkxSaberMoveController::PHASE_START || !actorAttack ||
		 owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != actorAttack ) {
		return;
	}
	const bool fullWindup = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) == actorAttack;
	const int start = jkx::SaberStrikeTick( saberMoves.EndTime( ), gameLocal.time, gameLocal.GetMSec( ) );
	if ( !start ) {
		return;
	}
	const int				   windup = saberMoves.StartTime( );
	const jkx::saberMoveName_t next	  = saberMoves.Successor( *owner, false, jkx::SABER_R, moveStyle );
	if ( jkxSaberMoveController::Phase( next ) != jkxSaberMoveController::PHASE_STRIKE || !StartMove( next ) ) {
		return;
	}
	remoteWindupStart  = windup;
	remoteFullWindup   = fullWindup;
	const int duration = saberMoves.EndTime( ) - saberMoves.StartTime( );
	saberMoves.RestoreMove( next, start, start + duration, saberMoves.ChainCount( ) );
	const int channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
	for ( int channel : channels ) {
		idAnimBlend *pose = owner->GetAnimator( )->CurrentAnim( channel );
		if ( pose->AnimNum( ) == actorAttack ) {
			// SetStartTime seeks the clip but leaves the blend clock untouched.
			if ( start < gameLocal.time ) {
				pose->SetWeight( 1.0f, start, jkx::saberMoveData[ next ].blendTime );
			}
			pose->SetStartTime( start );
		}
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_REMOTE_STRIKE slot=%d time=%d move=%d start=%d end=%d clip=%s\n", owner->entityNumber,
						  Max( gameLocal.time, gameLocal.realClientTime ), int( next ), start, start + duration,
						  owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
	}
}

void jkxWeaponSaber::WriteHeldMove( idBitMsgDelta &msg ) const {
	static_assert( jkx::LS_MOVE_MAX <= 256 );
	saberMoves.WriteLock( msg );
	msg.WriteBits( saberMoves.Current( ), 8 );
	msg.WriteBits( moveStyle, jkx::SaberStyleBits( ) );
	msg.WriteLong( saberMoves.StartTime( ) );
	msg.WriteLong( saberMoves.EndTime( ) );
	msg.WriteBits( saberMoves.LockChain( ), 8 );
	const idAnimBlend *legs = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	msg.WriteBits( actorAttack && legs->AnimNum( ) == actorAttack, 1 );
	msg.WriteFloat( owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->GetPlaybackRate( ) );
}

void jkxWeaponSaber::ReadHeldMove( jkxWeaponSaber *saber, const idBitMsgDelta &msg, int snapshotTime, bool rejected ) {
	const jkxSaberMoveController::lockSnapshot_t lock  = jkxSaberMoveController::LockSnapshot( msg );
	const int									 index = msg.ReadBits( 8 );
	const int	style = msg.ReadBits( jkx::SaberStyleBits( ) );
	const int	start = msg.ReadLong( );
	const int	end	  = msg.ReadLong( );
	const int	chain = msg.ReadBits( 8 );
	const bool	both  = msg.ReadBits( 1 ) != 0;
	const float rate  = msg.ReadFloat( );
	const bool									 locked =
		jkxSaberMoveController::ReadLock( lock, chain, saber ? &saber->saberMoves : NULL, saber ? saber->owner : NULL );
	if ( saber && saber->owner && saber->owner->IsLocalClient( ) && index > jkx::LS_READY &&
		 cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_HELD_ACK slot=%d command=%d present=%d move=%d start=%d end=%d local=%d since=%d\n",
						  saber->owner->entityNumber, snapshotTime, Max( gameLocal.time, gameLocal.realClientTime ),
						  index, start, end, saber->saberMoves.Current( ), saber->saberMoves.StartTime( ) );
	}
	if ( locked || !saber || !saber->owner || style == 0 ||
		 !jkx::HeldMoveAllowedMP( index, style, gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) ) {
		return;
	}
	// A confirmed move may have already finished on the presentation
	// clock but still affect the first unacknowledged movement commands.
	if ( saber->owner->IsLocalClient( ) && saber->owner->IsType( jkxMultiplayerPlayer::Type ) &&
		 index > jkx::LS_READY && start >= 0 && end > start ) {
		static_cast<jkxMultiplayerPlayer *>( saber->owner )
			->RecordHeldSpeed( static_cast<jkx::saberMoveName_t>( index ), style, start, end, both );
	}
	if ( saber->remoteWindupStart >= 0 && start == saber->remoteWindupStart && style == saber->moveStyle &&
		 jkxSaberMoveController::Phase( static_cast<jkx::saberMoveName_t>( index ) ) ==
			 jkxSaberMoveController::PHASE_START &&
		 jkx::saberMoveData[ index ].chainAttack == saber->saberMoves.Current( ) ) {
		return;
	}
	const bool remoteChannels =
		saber->remoteWindupStart >= 0 &&
		both != ( saber->actorAttack &&
				  saber->owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) == saber->actorAttack );
	saber->remoteWindupStart = -1;
	if ( jkx::SaberAttackDenied( rejected, index, snapshotTime, saber->attackCommandTime ) ) {
		if ( saber->owner->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( saber->owner )->DiscardSaberAttackMP( saber->attackCommandTime );
		}
		saber->StopSwing( );
		return;
	}
	const bool academy	= gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool recovery = saber->owner->IsLocalClient( ) && saber->moveStyle == style &&
						  jkx::SaberRecoveryCorrection( index, end, saber->saberMoves.Current( ),
														saber->saberMoves.StartTime( ), academy );
	const bool correction =
		saber->owner->IsLocalClient( ) && saber->moveStyle == style &&
		jkx::SaberStrikeCorrection( index, start, saber->saberMoves.Current( ), saber->saberMoves.StartTime( ),
									saber->recoveryStrikeStart, academy );
	if ( saber->owner->IsLocalClient( ) && snapshotTime < saber->saberMoves.StartTime( ) && !recovery && !correction ) {
		return;
	}
	// Weapon animation advances only on new frames. During rollback the snapshot clock
	// can still be inside a recovery the local weapon has already finished.
	// Remote poses instead follow the server timeline, with no owner input to replay.
	const int presentationTime =
		saber->owner->IsLocalClient( ) ? Max( gameLocal.time, gameLocal.realClientTime ) : snapshotTime;
	// A burst of remote snapshots can contain an entire throw before the next
	// local input tick. Bind its world pose here just like the held move below.
	if ( !saber->owner->IsLocalClient( ) && saber->owner->IsType( jkxMultiplayerPlayer::Type ) ) {
		saber->PresentNetworkFlight( );
		// A remote return and catch can both arrive before the next
		// Think. Inspect the retained render handles without resampling
		// the owner's left hand on the snapshot clock.
		saber->TraceOffhand( "snapshot", snapshotTime );
	}
	if ( saber->flight != FLIGHT_HELD ) {
		return;
	}
	if ( correction && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_RECOVERY slot=%d strike=%d local=%d move=%d start=%d end=%d present=%d\n",
						  saber->owner->entityNumber, saber->recoveryStrikeStart, saber->saberMoves.Current( ), index,
						  start, end, presentationTime );
	}
	if ( index <= jkx::LS_READY || end <= presentationTime ) {
		if ( saber->actorAttack ) {
			saber->StopSwing( );
		}
		return;
	}
	const jkx::saberMoveName_t move = static_cast<jkx::saberMoveName_t>( index );
	if ( recovery && start != saber->saberMoves.StartTime( ) && saber->actorAttack ) {
		const int channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
		for ( int channel : channels ) {
			idAnimBlend *pose = saber->owner->GetAnimator( )->CurrentAnim( channel );
			if ( ( both || channel == ANIMCHANNEL_TORSO ) && pose->AnimNum( ) == saber->actorAttack ) {
				pose->SetStartTime( start );
			}
		}
	} else if ( remoteChannels || move != saber->saberMoves.Current( ) || saber->moveStyle != style ||
				start != saber->saberMoves.StartTime( ) ) {
		const int anim = saber->owner->GetAnimator( )->GetAnim( jkxSaberMoveController::Clip( move, style ) );
		if ( !anim || !saber->owner->StartSaberAttackPose( anim, jkx::saberMoveData[ move ].blendTime, both,
														   saber->actorAttack ) ) {
			return;
		}
		saber->actorAttack	 = anim;
		saber->moveStyle	 = style;
		const int channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
		for ( int channel : channels ) {
			if ( both || channel == ANIMCHANNEL_TORSO ) {
				idAnimBlend *pose = saber->owner->GetAnimator( )->CurrentAnim( channel );
				float		 channelRate = rate;
				if ( channel == ANIMCHANNEL_LEGS && saber->owner->IsType( jkxMultiplayerPlayer::Type ) ) {
					const jkxMultiplayerPlayer &arena = static_cast<const jkxMultiplayerPlayer &>( *saber->owner );
					channelRate =
						jkx::SaberLegRateMP( rate, arena.RageActiveMP( ), arena.ForceSpeedActive( snapshotTime ) );
				}
				pose->SetPlaybackRate( gameLocal.time, channelRate );
				if ( !saber->owner->IsLocalClient( ) && start < gameLocal.time ) {
					pose->SetWeight( 1.0f, start, jkx::saberMoveData[ move ].blendTime );
				}
				pose->SetStartTime( start );
			}
		}
		if ( jkx::ButterflyJK3MP( move ) && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			idAnimator *body = saber->owner->GetAnimator( );
			gameLocal.Printf( "JKX_STAFF_AIR slot=%d start=%d legs=%s torso=%s\n", saber->owner->entityNumber, start,
							  body->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ),
							  body->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
		}
	}
	if ( move != saber->saberMoves.Current( ) || start != saber->saberMoves.StartTime( ) ) {
		saber->recoveryStrikeStart = -1;
	}
	saber->saberMoves.RestoreMove( move, start, end, chain );
}

void jkxWeaponSaber::StopSwing( ) {
	remoteWindupStart	= -1;
	attackCommandTime	= -1;
	recoveryStrikeStart = -1;
	if ( owner && owner->spawnArgs.GetInt( "saberPainPose" ) == actorAttack && actorAttack != 0 ) {
		owner->spawnArgs.Delete( "saberPainPose" );
	}
	swing.Cancel( );
	if ( actorAttack != 0 && owner != NULL ) {
		owner->StopSaberAttackPose( actorAttack );
	}
	actorAttack = 0;
	saberMoves.Reset( );
}

void jkxWeaponSaber::StorePlayerStyle( idDict &state ) {
	idPlayer *actor = gameLocal.GetLocalPlayer( );
	// SV_Player_EndOfLevelSave takes ps.saberAnimLevel, not the pending
	// change held through an attack. A full save retains both instead.
	const bool			  travel   = actor && &actor->spawnArgs != &state;
	const jkxWeaponSaber *equipped = travel && actor->weapon && actor->weapon->IsType( jkxWeaponSaber::Type )
										 ? static_cast<const jkxWeaponSaber *>( actor->weapon )
										 : NULL;
	if ( jkx::AcademySaber( actor ) ) {
		jkx::CopySaberState( actor->spawnArgs, state );
		if ( travel ) {
			const int known = jkx::SaberStylesKnown( actor->spawnArgs );
			if ( known ) {
				state.SetInt( "sab_stylesKnown", known );
			}
			if ( equipped ) {
				const int level = equipped->MoveStyle( );
				state.SetInt( "sab_style", level );
				state.SetInt( "sab_singleStyle", level );
			}
		}
		return;
	}
	state.SetInt( "saberAnimLevel", equipped ? equipped->MoveStyle( ) : saberStyle.GetInteger( ) );
}

void jkxWeaponSaber::RestorePlayerStyle( const idDict &state ) {
	idPlayer *actor = gameLocal.GetLocalPlayer( );
	if ( jkx::AcademySaber( actor ) ) {
		jkx::CopySaberState( state, actor->spawnArgs );
		jkx::ReloadSaberData( *actor, &state != &actor->spawnArgs );
		if ( &state != &actor->spawnArgs && state.FindKey( "sab_primary" ) ) {
			idDict	 &args	= actor->spawnArgs;
			const int known = jkx::SaberStylesKnown( args );
			args.SetInt( "sab_stylesKnown", known ? known : ( 1 << 2 ) );
			const int selected = args.GetInt( "sab_style", args.GetString( "sab_singleStyle" ) );
			args.SetInt( "sab_singleStyle",
						 jkx::StyleBitSP( selected ) ? selected : jkx::InitialSingleStyleJK3( 0, known ) );
			args.SetInt( "sab_style", jkx::SaberStyleJK3( *actor ) );
		}
		return;
	}
	int style;
	if ( state.GetInt( "saberAnimLevel", "0", style ) ) {
		// In Outcast offense gates cycling, not the restored preference.
		saberStyle.SetInteger( style ? style : 2 );
	}
}

void jkxWeaponSaber::SaveEquipped( const idPlayer &player, idSaveGame *savefile ) {
	const bool equipped = player.weapon != NULL && player.weapon->IsType( jkxWeaponSaber::Type );
	savefile->WriteBool( equipped );
	if ( equipped ) {
		static_cast<const jkxWeaponSaber *>( player.weapon )->Save( savefile );
	}
}

void jkxWeaponSaber::RestoreEquipped( idPlayer &player, idRestoreGame *savefile ) {
	RestorePlayerStyle( player.spawnArgs );
	bool equipped;
	savefile->ReadBool( equipped );
	if ( !equipped ) {
		return;
	}
	const int slot = player.GetCurrentWeapon( );
	if ( slot < 0 || slot >= MAX_WEAPONS ) {
		savefile->Error( "Invalid saved saber slot %d", slot );
		return;
	}
	player.weaponDef = player.GetWeaponDef( slot );
	if ( player.weaponDef == NULL ||
		 idStr::Icmp( player.weaponDef->dict.GetString( "weaponclass" ), jkxWeaponSaber::Type->classname ) != 0 ) {
		savefile->Error( "Missing equipped saber definition for slot %d", slot );
		return;
	}
	jkxWeaponSaber *saber = static_cast<jkxWeaponSaber *>( jkxWeaponSaber::Type->CreateInstance( ) );
	player.weapon		  = saber;
	saber->Restore( savefile );
	// Init binds the weapon owner later, after the actor and both model entities restore.
	if ( saber->moveStyle > 3 && !jkx::AcademySaber( &player ) ) {
		savefile->Error( "Invalid Outcast saber style" );
	}
}

void jkxWeaponSaber::BindRestoredModels( idPlayer &player ) {
	// Both model entities and the actor animator have now decoded their saved state.
	const weaponStatus_t	 savedStatus = status;
	const weaponStateFlags_s savedInput	 = wsfl;
	const idDict			 flightArgs	 = spawnArgs;
	saberMoves.RestoreLockPose( player );
	Init( &player, player.weaponDef, player.GetCurrentWeapon( ), isStrogg );
	spawnArgs.Copy( flightArgs );
	InitWeaponPresentation( true );
	status = savedStatus;
	wsfl   = savedInput;
	UpdateBladeLengths( true );
}

void jkxWeaponSaber::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( int( flight ) );
	savefile->WriteBool( altHeld );
	savefile->WriteInt( ignitionPose );
	savefile->WriteBool( bladeAudible );
	swing.Save( *savefile );
	savefile->WriteInt( travelStart );
	savefile->WriteInt( travelDuration );
	savefile->WriteFloat( travelLength );
	savefile->WriteBool( bladeExtending );
	saberMoves.Save( savefile );
	savefile->WriteInt( moveStyle );
	savefile->WriteInt( lastGroundTime );
	savefile->WriteInt( lastStationaryTime );
	savefile->WriteInt( actorAttack );
	savefile->WriteInt( status );
	savefile->WriteBool( isStrogg );
	savefile->WriteBool( wsfl.attack );
	savefile->WriteBool( wsfl.raiseWeapon );
	savefile->WriteBool( wsfl.lowerWeapon );
	stateThread.Save( savefile );
	savefile->WriteBool( flightPrevious );
	savefile->WriteVec3( flightOldBase );
	savefile->WriteVec3( flightOldTip );
	savefile->WriteInt( nextContactTime );
	if ( flight != FLIGHT_HELD ) {
		idDict			  flightArgs;
		const idKeyValue *key = NULL;
		while ( ( key = spawnArgs.MatchPrefix( "throw_", key ) ) != NULL ) {
			flightArgs.Set( key->GetKey( ), key->GetValue( ) );
		}
		savefile->WriteDict( &flightArgs );
	}
}

void jkxWeaponSaber::Restore( idRestoreGame *savefile ) {
	int savedFlight;
	savefile->ReadInt( savedFlight );
	savefile->ReadBool( altHeld );
	if ( savedFlight < FLIGHT_HELD || savedFlight > FLIGHT_DROPPED ) {
		savefile->Error( "Invalid saved JKX saber flight state" );
		return;
	}
	flight = static_cast<flight_t>( savedFlight );
	savefile->ReadInt( ignitionPose );
	savefile->ReadBool( bladeAudible );
	swing.Restore( *savefile );
	savefile->ReadInt( travelStart );
	savefile->ReadInt( travelDuration );
	savefile->ReadFloat( travelLength );
	savefile->ReadBool( bladeExtending );
	saberMoves.Restore( savefile );
	savefile->ReadInt( moveStyle );
	savefile->ReadInt( lastGroundTime );
	savefile->ReadInt( lastStationaryTime );
	if ( moveStyle < 1 || moveStyle > 7 || travelDuration < 1 || travelDuration > 1000 ||
		 !( travelLength >= 0 && travelLength <= jkx::SABER_BLADE_LENGTH ) ) {
		savefile->Error( "Invalid saved JKX saber state" );
		return;
	}
	savefile->ReadInt( actorAttack );
	int savedStatus;
	savefile->ReadInt( savedStatus );
	savefile->ReadBool( isStrogg );
	if ( savedStatus < WP_READY || savedStatus > WP_FLASHLIGHT ) {
		savefile->Error( "Invalid saved saber status %d", savedStatus );
		return;
	}
	status = static_cast<weaponStatus_t>( savedStatus );
	bool held;
	savefile->ReadBool( held );
	wsfl.attack = held;
	savefile->ReadBool( held );
	wsfl.raiseWeapon = held;
	savefile->ReadBool( held );
	wsfl.lowerWeapon = held;
	stateThread.Restore( savefile, this );
	savefile->ReadBool( flightPrevious );
	savefile->ReadVec3( flightOldBase );
	savefile->ReadVec3( flightOldTip );
	savefile->ReadInt( nextContactTime );
	if ( flight != FLIGHT_HELD ) {
		savefile->ReadDict( &spawnArgs );
	}
}

void jkxWeaponSaber::UpdateBladeLengths( bool restoring ) {
	if ( !owner || owner->GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	idDict	   &args = owner->spawnArgs;
	const char *pose = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const bool	win	 = !gameLocal.isMultiplayer && gameLocal.msec > 0 && pose && jkx::ForceSuperBreakJK3( pose ) &&
					   !idStr::Icmp( pose + idStr::Length( pose ) - 2, "_W" );
	for ( int i = 0; i < 2; ++i ) {
		const idDict *def	  = jkx::EquippedSaber( owner, i + 1 );
		const bool	  changed = bladeProfile[ i ] != def;
		if ( changed ) {
			if ( bladeProfile[ i ] ) {
				// Two definitions may share the same mesh but use different sockets.
				ClearAdditionalBlades( i != 0 );
			}
			bladeProfile[ i ] = def;
			for ( int j = 0; j < 8; ++j ) {
				arenaTravel[ i ][ j ] = { };
				bladeFinish[ i ][ j ] = 0;
			}
		}
		if ( !def ) {
			continue;
		}
		const bool broken = i == 1 && owner->IsType( jkxMultiplayerPlayer::Type ) &&
							static_cast<jkxMultiplayerPlayer *>( owner )->BrokenLimbsJK3( ) == jkx::ARM_LEFT;
		const bool leftHeld = !gameLocal.isMultiplayer && i == 1 && flight != FLIGHT_HELD;
		const int  mask = ( bladeExtending || leftHeld ) && !broken ? args.GetInt( i ? "sab_mask2" : "sab_mask1" ) : 0;
		const int  count  = idMath::ClampInt( 1, 8, def->GetInt( "numBlades", "1" ) );
		for ( int j = 0; j < count; ++j ) {
			const bool active = ( mask & ( 1 << j ) ) != 0;
			if ( gameLocal.isMultiplayer ) {
				if ( gameLocal.isNewFrame ) {
					const float maximum =
						def->GetFloat( va( "saberLength%d", j + 1 ), def->GetString( "saberLength", "32" ) );
					arenaTravel[ i ][ j ].Advance( active, maximum, gameLocal.time );
				}
				continue;
			}
			// The player dictionary already participates in campaign saves.
			// Only write an anchor on a change of hilt or blade direction.
			int &finish = bladeFinish[ i ][ j ];
			if ( restoring ) {
				finish = args.GetInt( va( "sab_finish%d_%d", i + 1, j + 1 ) );
			}
			const int next = jkx::BladeFinishSP( finish, active, gameLocal.time, win );
			if ( ( changed && !restoring ) || next != finish ) {
				finish = next;
				args.SetInt( va( "sab_finish%d_%d", i + 1, j + 1 ), finish );
			}
		}
	}
}

float jkxWeaponSaber::ProfileLength( int slot, int blade, float maximum ) const {
	if ( gameLocal.isMultiplayer ) {
		return arenaTravel[ slot - 1 ][ blade - 1 ].length;
	}
	return maximum * jkx::BladeProgressSP( bladeFinish[ slot - 1 ][ blade - 1 ], gameLocal.time ) / 1000.0f;
}

float jkxWeaponSaber::AlertBladeLength( float *longest ) const {
	float length = CurrentBladeLength( );
	if ( longest ) {
		const idDict *primary = jkx::EquippedSaber( owner );
		*longest			  = primary ? primary->GetFloat( "saberLength", "32" ) : jkx::SABER_BLADE_LENGTH;
	}
	if ( owner->GetGameTitle( ) == jkx::GAME_JK3 ) {
		// Academy playerState::SaberLength uses the longest live blade,
		// including the hilt left in the other hand during flight.
		for ( int i = 0; i < 2; ++i ) {
			const idDict *def = bladeProfile[ i ];
			if ( !def || def != jkx::EquippedSaber( owner, i + 1 ) ) {
				continue;
			}
			const int count = idMath::ClampInt( 1, 8, def->GetInt( "numBlades", "1" ) );
			for ( int blade = i ? 1 : 2; blade <= count; ++blade ) {
				const float maximum =
					def->GetFloat( va( "saberLength%d", blade ), def->GetString( "saberLength", "32" ) );
				length = Max( length, ProfileLength( i + 1, blade, maximum ) );
				if ( longest ) {
					*longest = Max( *longest, maximum );
				}
			}
		}
	}
	return length;
}

float jkxWeaponSaber::BladeLightFractionSP( ) const {
	// CG_GetPlayerLightLevel compares the longest live and configured blades independently.
	float		maximum;
	const float length = AlertBladeLength( &maximum );
	return length > 0 && maximum > 0 ? length / maximum : 0.f;
}

float jkxWeaponSaber::CurrentBladeLength( ) const {
	const idDict *def = jkx::EquippedSaber( owner );
	if ( def ) {
		return def == bladeProfile[ 0 ] ? ProfileLength( 1, 1, def->GetFloat( "saberLength", "32" ) ) : 0.0f;
	}
	if ( gameLocal.isMultiplayer && owner && owner->GetGameTitle( ) == jkx::GAME_JK2 ) {
		return jkx::BladeLengthJK2MP( bladeExtending, gameLocal.time - travelStart );
	}
	return jkx::SaberBladeLengthAt( travelLength, bladeExtending, gameLocal.time - travelStart, travelDuration );
}

void jkxWeaponSaber::SetBladeTravel( bool extend, bool playPose, const idVec3 *soundOrigin ) {
	if ( extend == bladeExtending ) {
		UpdateBladeLengths( );
		return;
	}
	travelLength =
		jkx::SaberBladeLengthAt( travelLength, bladeExtending, gameLocal.time - travelStart, travelDuration );
	travelStart	   = gameLocal.time;
	// CG_DrawActiveFrame excludes WP_SABER from the ordinary view-weapon path.
	travelDuration = 1000;
	bladeExtending = extend;
	UpdateBladeLengths( );
	if ( gameLocal.isMultiplayer && owner && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_BLADE slot=%d time=%d active=%d\n", owner->entityNumber, gameLocal.time, extend );
	}
	if ( owner != NULL && spawnArgs.GetBool( "saber_player_directional" ) ) {
		if ( ignitionPose != 0 ) {
			owner->StopSaberAttackPose( ignitionPose );
			ignitionPose = 0;
		}
		const bool running = extend && jkx::AcademySaber( owner ) &&
							 jkx::RunningAnim( owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
											   jkx::gameVariant_t::JK3SP );
		if ( playPose && !running ) {
			const char *custom = jkx::PlayerHiltAnimation( *owner, extend ? "drawAnim" : "putawayAnim" );
			const int	pose   = custom ? owner->GetAnimator( )->GetAnim( custom )
										: owner->GetAnimator( )->GetAnim( jkxSaberMoveController::Clip(
											  extend ? jkx::LS_DRAW : jkx::LS_PUTAWAY, moveStyle ) );
			if ( owner->StartSaberAttackPose( pose, 80 ) ) {
				ignitionPose = pose;
			}
		}
	}
	if ( extend ) {
		if ( soundOrigin != NULL ) {
			jkx::PlayHiltSound( *owner, *soundOrigin, spawnArgs.GetString( "snd_on" ) );
		} else {
			StartSound( "snd_on", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
		bladeAudible = true;
	} else {
		if ( soundOrigin != NULL ) {
			jkx::PlayHiltSound( *owner, *soundOrigin, spawnArgs.GetString( "snd_off" ) );
		} else {
			StartSound( "snd_off", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
		bladeAudible = false;
	}
}

void jkxWeaponSaber::ClearBlade( bool playOff ) {
	ClearAdditionalBlades( );
	for ( int i = 0; i < 2; ++i ) {
		if ( bladeProfile[ i ] && !gameLocal.isMultiplayer && owner ) {
			for ( int j = 0; j < 8; ++j ) {
				owner->spawnArgs.Delete( va( "sab_finish%d_%d", i + 1, j + 1 ) );
			}
		}
		bladeProfile[ i ] = NULL;
	}
	if ( owner != NULL ) {
		jkx::UpdateHeldSaberHum( *owner, viewModel, false );
	}
	saberMoves.ClearBladeHistory( );
	bladeExtending = false;
	travelLength   = 0.0f;
	presentation.Clear( );
	if ( bladeAudible && playOff ) {
		StartSound( "snd_off", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	bladeAudible = false;
	if ( ignitionPose != 0 && owner != NULL ) {
		owner->StopSaberAttackPose( ignitionPose );
		ignitionPose = 0;
	}
	if ( owner != NULL ) {
		owner->spawnArgs.SetBool( "saber_rendered", false );
	}
}

void jkxWeaponSaber::ClearFirstPersonHilt( ) {
	if ( firstPersonHiltHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( firstPersonHiltHandle );
		firstPersonHiltHandle = -1;
		presentation.ClearTrail( );
	}
}

bool jkxWeaponSaber::FirstPersonView( ) const {
	bool intermission = false;
	if ( gameLocal.isMultiplayer && gameLocal.mpGame.GetGameState( ) ) {
		const mpGameState_t state = gameLocal.mpGame.GetGameState( )->GetMPGameState( );
		intermission			  = state == GAMEREVIEW || state == NEXTGAME || state == INACTIVE;
	}
	return owner &&
		   jkx::SaberFirstPerson( owner == gameLocal.GetLocalPlayer( ), pm_thirdPerson.GetBool( ), owner->spectating,
								  gameLocal.inCinematic || gameLocal.GetCamera( ) || owner->GetPrivateCameraView( ),
								  owner->IsInVehicle( ), intermission );
}

bool jkxWeaponSaber::PresentFirstPersonHilt( ) {
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( !FirstPersonView( ) || hilt == NULL ) {
		ClearFirstPersonHilt( );
		return false;
	}
	const renderEntity_t &source = *hilt->GetRenderEntity( );
	if ( source.hModel == NULL ) {
		ClearFirstPersonHilt( );
		return false;
	}

	// Outcast's first-person saber follows the animated character hand.
	// Keep that world pose while allowing its hilt in the local camera view.
	renderEntity_t overlay			= source;
	overlay.allowSurfaceInViewID	= owner->entityNumber + 1;
	overlay.suppressSurfaceInViewID = 0;
	overlay.weaponDepthHackInViewID = overlay.allowSurfaceInViewID;
	overlay.noShadow				= true;
	overlay.callback				= NULL;
	overlay.callbackData			= NULL;
	if ( firstPersonHiltHandle == -1 ) {
		presentation.ClearTrail( );
		firstPersonHiltHandle = gameRenderWorld->AddEntityDef( &overlay );
	} else {
		gameRenderWorld->UpdateEntityDef( firstPersonHiltHandle, &overlay );
	}
	return true;
}

void jkxWeaponSaber::ClearExtraPrimary( ) {
	for ( int i = 1; i < 8; ++i ) {
		if ( additionalBlades[ 0 ][ i ] ) {
			additionalBlades[ 0 ][ i ]->Clear( );
		}
		saberMoves.ResetBladeSample( i );
	}
}

void jkxWeaponSaber::ClearAdditionalBlades( bool offhandOnly ) {
	if ( offhandHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( offhandHandle );
		offhandHandle = -1;
	}
	delete offhandPose;
	offhandPose = NULL;
	for ( int i = offhandOnly ? 1 : 0; i < 2; ++i ) {
		for ( int j = 0; j < 8; ++j ) {
			if ( i || j ) {
				saberMoves.ResetBladeSample( i * 8 + j );
			}
			delete additionalBlades[ i ][ j ];
			additionalBlades[ i ][ j ] = NULL;
		}
	}
}

static bool SuperBreakTrailSP( idPlayer &actor ) {
	return !gameLocal.isMultiplayer && actor.GetGameTitle( ) == jkx::GAME_JK3 &&
		   jkx::SaberSuperBreakTrailJK3SP( actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
}

void jkxWeaponSaber::PresentAdditionalBlades( int viewID ) {
	const bool concealed =
		owner->IsType( jkxMultiplayerPlayer::Type ) && static_cast<jkxMultiplayerPlayer *>( owner )->MindTrickHidden( );
	const idDict *primary = jkx::EquippedSaber( owner );
	const idDict *second  = owner->IsInVehicle( ) ? NULL : jkx::EquippedSaber( owner, 2 );
	if ( !primary || ( !second && primary->GetInt( "numBlades", "1" ) == 1 ) ) {
		if ( offhandPose || offhandHandle != -1 || additionalBlades[ 0 ][ 1 ] ) {
			ClearAdditionalBlades( );
		}
		return;
	}
	// A mount can hide the secondary without changing its definition.
	// Keep the primary's additional blade histories uninterrupted.
	if ( !second && ( offhandPose || offhandHandle != -1 ) ) {
		ClearAdditionalBlades( true );
	}
	idVec3 hand;
	idMat3 handAxis;
	if ( second ) {
		const jointHandle_t left = owner->GetAnimator( )->GetJointHandle( "lhang_tag_bone" );
		const bool			attached =
			second->GetBool( "boltToWrist" )
				? jkx::SaberWristPose( *owner, 1, hand, handAxis )
				: left != INVALID_JOINT && owner->GetJointWorldTransform( left, gameLocal.time, hand, handAxis );
		if ( !attached ) {
			ClearAdditionalBlades( true );
			second = NULL;
		}
	}
	if ( second ) {
		if ( !offhandPose ) {
			offhandPose = new idAnimator;
			if ( !offhandPose->SetModel( second->GetString( "hilt" ) ) ) {
				ClearAdditionalBlades( );
				return;
			}
		}
		renderEntity_t model		  = *GetWorldModel( )->GetRenderEntity( );
		model.hModel				  = offhandPose->ModelDef( )->ModelHandle( );
		model.origin				  = hand;
		model.axis					  = handAxis;
		model.callback				  = NULL;
		model.callbackData			  = NULL;
		model.suppressSurfaceInViewID = concealed ? owner->GetRenderEntity( )->suppressSurfaceInViewID : 0;
		model.weaponDepthHackInViewID = viewID;
		offhandPose->GetJoints( &model.numJoints, &model.joints );
		model.bounds = model.hModel->Bounds( &model );
		if ( offhandHandle == -1 ) {
			offhandHandle = gameRenderWorld->AddEntityDef( &model );
		} else {
			gameRenderWorld->UpdateEntityDef( offhandHandle, &model );
		}
	}
	for ( int slot = flight == FLIGHT_HELD ? 1 : 2; slot <= 2; ++slot ) {
		const idDict *def = slot == 1 ? primary : second;
		if ( !def ) {
			continue;
		}
		idAnimator *pose  = slot == 1 ? worldAnimator : offhandPose;
		// Academy deliberately leaves an injured right arm swingable.
		// Suppress the left blade without changing the paired loadout.
		const bool	broken = slot == 2 && owner->IsType( jkxMultiplayerPlayer::Type ) &&
							 static_cast<jkxMultiplayerPlayer *>( owner )->BrokenLimbsJK3( ) == jkx::ARM_LEFT;
		const bool	leftHeld = !gameLocal.isMultiplayer && slot == 2 && flight != FLIGHT_HELD;
		const int	mask	 = broken || ( !bladeExtending && !leftHeld ) || wsfl.lowerWeapon
								   ? 0
								   : owner->spawnArgs.GetInt( slot == 1 ? "sab_mask1" : "sab_mask2" );
		const int	count = idMath::ClampInt( 1, 8, def->GetInt( "numBlades", "1" ) );
		for ( int blade = slot == 1 ? 2 : 1; blade <= count; ++blade ) {
			jkxSaberPresentation *&effect = additionalBlades[ slot - 1 ][ blade - 1 ];
			const jointHandle_t	   joint  = pose->GetJointHandle( def->GetString( va( "blade%d_joint", blade ) ) );
			idVec3				   origin;
			idMat3				   axis;
			const float length	= def->GetFloat( va( "saberLength%d", blade ), def->GetString( "saberLength", "32" ) );
			const float current = ProfileLength( slot, blade, length );
			if ( current <= 0 || joint == INVALID_JOINT ||
				 !idStr::Icmp( def->GetString( "saberType" ), "SABER_SITH_SWORD" ) ||
				 !( slot == 1 ? GetGlobalJointTransform( false, joint, origin, axis )
							  : pose->GetJointTransform( joint, gameLocal.time, origin, axis ) ) ) {
				saberMoves.ResetBladeSample( ( slot - 1 ) * 8 + blade - 1 );
				delete effect;
				effect = NULL;
				continue;
			}
			if ( slot == 2 ) {
				origin = hand + origin * handAxis;
				axis *= handAxis;
			}
			const idVec3 base	= origin + def->GetVector( va( "blade%d_origin", blade ) ) * axis;
			const idMat3 socket = def->GetMatrix( va( "blade%d_axis", blade ) ) * axis;
			const float	 radius = def->GetFloat( va( "saberRadius%d", blade ), def->GetString( "saberRadius", "3" ) );
			trace_t		 solid;
			const int	 index = ( slot - 1 ) * 8 + blade - 1;
			CompensateBladeJK3MP( *owner, index, base, base - socket[ 0 ] * current );
			gameLocal.TracePoint( owner, solid, base, base - socket[ 0 ] * current, MASK_SOLID, owner );
			if ( ( solid.endpos - base ).LengthSqr( ) < 0.0001f ) {
				saberMoves.ResetBladeSample( ( slot - 1 ) * 8 + blade - 1 );
				delete effect;
				effect = NULL;
				continue;
			}
			const bool offhandAttack = slot == 2 && gameLocal.isMultiplayer && owner->GetGameTitle( ) == jkx::GAME_JK3;
			if ( ( flight != FLIGHT_HELD && !offhandAttack ) || !( mask & ( 1 << ( blade - 1 ) ) ) ||
				 current <= 1.0f ) {
				saberMoves.ResetBladeSample( ( slot - 1 ) * 8 + blade - 1 );
			} else {
				const bool attacking =
					saberMoves.Committed( ) && ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE ||
												 saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL );
				saberMoves.SubmitBlade( *owner, base, solid.endpos, moveStyle, attacking, ( slot - 1 ) * 8 + blade - 1,
										solid.fraction < 1.0f && solid.c.entityNum == ENTITYNUM_WORLD );
			}
			if ( concealed ) {
				if ( effect ) {
					effect->Clear( );
				}
				continue;
			}
			if ( !effect ) {
				effect = new jkxSaberPresentation;
				if ( jkx::LogEnabled( d_weapon, 3 ) ) {
					gameLocal.Printf( "SABER_EXTRA slot=%d blade=%d length=%.1f radius=%.1f\n", slot, blade, length,
									  radius );
				}
			}
			if ( gameLocal.isNewFrame ) {
				effect->PresentScorch( *owner, solid, true, index );
			}
			effect->Present( *owner, base, solid.endpos, SaberTint( *owner, slot, blade ), current / length, viewID,
							 owner->GetRenderView( ), solid.fraction >= 1,
							 ( actorAttack != 0 || SuperBreakTrailSP( *owner ) ) && ( mask & ( 1 << ( blade - 1 ) ) ),
							 true, radius / 3.0f, index );
			if ( !viewID ) {
				const idPhysics *physics = GetWorldModel( )->GetPhysics( );
				effect->BindBlade( slot == 1 ? physics->GetOrigin( ) : hand,
								   slot == 1 ? physics->GetAxis( ) : handAxis );
			}
		}
		if ( slot == 2 && count > 2 ) {
			jkxSaberPresentation::CombineLights( *owner, viewID, additionalBlades[ 1 ] );
		}
	}
}

static void PlayMountedSaberPose( idAnimator &rider, int anim, int blend ) {
	// A previous cut can still own the torso and legs during a side change.
	for ( int channel : { ANIMCHANNEL_ALL, ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS } ) {
		rider.PlayAnim( channel, anim, gameLocal.time, blend );
	}
}

// Academy AnimateRiders selects a side change before PM_CheckInVehicleSaberAttackAnim
// can claim a damaging move. Keep the transition outside the strike window.
bool jkxWeaponSaber::RiderAttack( bool animal, const char *pose, bool attack, int rightMove, bool trace ) {
	const bool arena =
		gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && owner && owner->IsType( jkxMultiplayerPlayer::Type );
	if ( !owner || !owner->IsInVehicle( ) || flight != FLIGHT_HELD || owner->health <= 0 ||
		 ( !arena && !jkx::AcademySaber( owner ) ) || !GetWorldModel( ) || saberMoves.Paired( ) ) {
		return false;
	}
	idAnimator		   &rider = *owner->GetAnimator( );
	idAnimatedEntity   *hilt  = GetWorldModel( );
	const jointHandle_t right = rider.GetJointHandle( owner->spawnArgs.GetString( "weapon_joint" ) );
	if ( right == INVALID_JOINT ) {
		return false;
	}
	if ( IsHidden( ) ) {
		Show( );
		owner->spawnArgs.SetBool( "saber_active", true );
		saberMoves.ClearBladeHistory( );
	}
	// A campaign seat runs RiderSwitchJK3SP instead of the on-foot weapon
	// thread. A newly equipped saber would otherwise stay WP_HOLSTERED,
	// and boarding during a drop can leave the old lower request pending.
	// PM_FinishWeaponChange lights the blade without a mounted draw pose.
	if ( !arena && ( status == WP_HOLSTERED || wsfl.lowerWeapon ) ) {
		wsfl.lowerWeapon = false;
		SetReadyState( );
	}
	// VEH_SABERINLEFTHAND selects the SP pose, not the attachment. Raven
	// keeps saber zero on handRBolt even during a left strike. The mounted
	// clips carry that hand across the body and leave the other on the reins.
	bool leftSide = !arena && owner->spawnArgs.GetBool( "riderSaberLeft" );
	int	 change = arena ? 0 : owner->spawnArgs.GetInt( "riderChangeHand" );
	if ( change && gameLocal.time >= change ) {
		leftSide = !leftSide;
		owner->spawnArgs.SetBool( "riderSaberLeft", leftSide );
		owner->spawnArgs.Delete( "riderChangeHand" );
		saberMoves.ClearBladeHistory( );
		change = 0;
	}
	if ( hilt->GetBindJoint( ) != right ) {
		hilt->BindToJoint( owner, right, true );
		saberMoves.ClearBladeHistory( );
		presentation.ClearTrail( );
	}
	handMountReady = UpdateHandMount( );
	if ( arena && gameLocal.isClient && static_cast<jkxMultiplayerPlayer *>( owner )->ReplayRiderSaberJK3MP( ) ) {
		PresentBlade( );
		return true;
	}
	if ( !change && !saberMoves.Committed( ) ) {
		if ( saberMoves.Current( ) != jkx::LS_READY ) {
			saberMoves.Reset( );
		}
		if ( arena ) {
			moveStyle	= static_cast<jkxMultiplayerPlayer *>( owner )->SaberStyle( );
			actorAttack = 0;
		}
		if ( attack && handMountReady && owner->spawnArgs.GetBool( "saber_active", "1" ) &&
			 ( !arena || gameLocal.time >= nextAttackTime ) ) {
			if ( !arena && rightMove && ( rightMove < 0 ) != leftSide ) {
				const char *name = va( "BOTH_V%s_AT%s_S", animal ? "T" : "S", leftSide ? "L_TO_R" : "R_TO_L" );
				const int	clip = rider.GetAnim( name );
				if ( clip ) {
					PlayMountedSaberPose( rider, clip, 100 );
					change = rider.CurrentAnim( ANIMCHANNEL_ALL )->GetEndTime( );
					owner->spawnArgs.SetInt( "riderChangeHand", change );
				}
			} else {
				// PM_VehicleWeaponAnimate strikes directly without moving
				// the hilt. PM_irand_timesync(0,1) truncates to zero (right).
				const bool				   strikeLeft = arena ? rightMove < 0 : leftSide;
				const jkx::saberMoveName_t move =
					animal ? ( strikeLeft ? jkx::LS_TAUNTAUN_ATTACK_LEFT : jkx::LS_TAUNTAUN_ATTACK_RIGHT )
						   : ( strikeLeft ? jkx::LS_SWOOP_ATTACK_LEFT : jkx::LS_SWOOP_ATTACK_RIGHT );
				saberMoves.Play( *owner, move, moveStyle, true, false, jkxSaberMoveController::ADVANCE,
								 CurrentBladeLength( ), [ this, &rider, arena ]( int anim, int blend, bool ) {
									 if ( arena ) {
										 actorAttack = anim;
									 }
									 PlayMountedSaberPose( rider, anim, blend );
									 return true;
								 } );
			}
		}
		if ( !change && !saberMoves.Committed( ) ) {
			// A committed slash or hand switch consumes the crash request, as in AnimateRiders.
			idAnimBlend *current   = rider.CurrentAnim( ANIMCHANNEL_ALL );
			const bool	 landing   = !arena && !animal && !idStr::Icmp( pose, "BOTH_VS_LAND" );
			const bool	 airborne  = !arena && !animal && !idStr::Icmp( pose, "BOTH_VS_AIR" );
			const bool	 looking   = !arena && !animal && !idStr::Icmpn( pose, "BOTH_VS_LOOK", 12 );
			const bool	 turbo	   = !arena && !idStr::Icmp( pose, animal ? "BOTH_VT_TURBO" : "BOTH_VS_TURBO" );
			const bool	 finishing = !animal && current->GetEndTime( ) > gameLocal.time &&
									 !idStr::Icmpn( current->AnimFullName( ), "BOTH_VS_LAND_", 13 );
			// PM_VehicleWeaponAnimate requests the single VT_IDLE_S. As
			// in PM_SetAnim, an absent pose leaves the current channels alone.
			const bool reverse =
				arena && ( !idStr::Cmp( pose, "BOTH_VT_WALK_REV" ) || !idStr::Cmp( pose, "BOTH_VS_REV" ) );
			// AnimateRiders keeps the saber hand during a look, but turbo
			// uses one unsuffixed pose until the delayed holster.
			const char *idle = animal ? "BOTH_VT_IDLE" : looking ? "BOTH_VS_IDLE" : pose;
			const int	clip = rider.GetAnim( reverse || turbo ? pose
											  : arena		   ? ( animal ? "BOTH_VT_IDLE_S" : "BOTH_VS_IDLE_SR" )
															   : va( "%s_S%s", idle, leftSide ? "L" : "R" ) );
			if ( clip && current->AnimNum( ) != clip && ( !finishing || airborne || looking || turbo ) ) {
				rider.ClearAllAnims( gameLocal.time, 0 );
				if ( landing || airborne ) {
					rider.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, landing ? 100 : 800 );
				} else {
					const int blend = reverse ? 600 : arena ? 0 : looking ? 400 : turbo ? 50 : 300;
					rider.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, blend );
				}
			}
		}
	}
	PresentBlade( );
	if ( trace && gameLocal.time / 100 != ( gameLocal.time - gameLocal.GetMSec( ) ) / 100 ) {
		gameLocal.Printf( "riderSaber %d pose=%s left=%d move=%d end=%d length=%.1f tip=%s\n", gameLocal.time,
						  rider.CurrentAnim( ANIMCHANNEL_ALL )->AnimFullName( ), leftSide, int( saberMoves.Current( ) ),
						  saberMoves.EndTime( ), CurrentBladeLength( ), owner->spawnArgs.GetString( "saber_tip" ) );
	}
	return true;
}

void jkxWeaponSaber::EndRiderAttack( ) {
	owner->spawnArgs.Delete( "riderSaberLeft" );
	owner->spawnArgs.Delete( "riderChangeHand" );
	const jointHandle_t right = owner->GetAnimator( )->GetJointHandle( owner->spawnArgs.GetString( "weapon_joint" ) );
	if ( GetWorldModel( ) && right != INVALID_JOINT && GetWorldModel( )->GetBindJoint( ) != right ) {
		GetWorldModel( )->BindToJoint( owner, right, true );
		UpdateHandMount( );
	}
	owner->GetAnimator( )->ClearAllAnims( gameLocal.time, 0 );
	saberMoves.Reset( );
	ClearBlade( false );
	Hide( );
}

// Q4 has already interpolated the bound world model for this render view.
// Leave blade sweeps, attack trails and impact events on the simulation tick.
void jkxWeaponSaber::UpdateHeldPresentation( ) {
	if ( !owner || !pm_thirdPerson.GetBool( ) || !handMountReady || owner->GetModelDefHandle( ) < 0 ||
		 ( flight != FLIGHT_HELD && offhandHandle < 0 ) ) {
		return;
	}
	const renderView_t *view = owner->GetRenderView( );
	if ( !view ) {
		return;
	}
	const renderEntity_t *body = gameRenderWorld->GetRenderEntity( owner->GetModelDefHandle( ) );
	if ( offhandHandle >= 0 && body && body->joints ) {
		const jointHandle_t	  left	 = owner->GetAnimator( )->GetJointHandle( "lhang_tag_bone" );
		const renderEntity_t *second = gameRenderWorld->GetRenderEntity( offhandHandle );
		const idDict		 *profile = jkx::EquippedSaber( owner, 2 );
		if ( second && profile ) {
			renderEntity_t offhand = *second;
			bool		   attached = false;
			if ( profile->GetBool( "boltToWrist" ) ) {
				attached = jkx::SaberWristPose( *owner, 1, offhand.origin, offhand.axis, body );
			} else if ( left >= 0 && left < body->numJoints ) {
				offhand.origin = body->origin + body->joints[ left ].ToVec3( ) * body->axis;
				offhand.axis   = body->joints[ left ].ToMat3( ) * body->axis;
				attached	   = true;
			}
			if ( attached ) {
				gameRenderWorld->UpdateEntityDef( offhandHandle, &offhand );
				for ( jkxSaberPresentation *blade : additionalBlades[ 1 ] ) {
					if ( blade ) {
						blade->UpdateBoundBlade( *owner, offhand, *view );
					}
				}
				if ( g_showPresentationPose.GetBool( ) && profile->GetBool( "boltToWrist" ) && offhandPose &&
					 additionalBlades[ 1 ][ 0 ] && left >= 0 && left < body->numJoints ) {
					const int			  handle = additionalBlades[ 1 ][ 0 ]->BladeHandle( 2 );
					const renderEntity_t *beam	 = handle >= 0 ? gameRenderWorld->GetRenderEntity( handle ) : NULL;
					const renderEntity_t *drawn	 = gameRenderWorld->GetRenderEntity( offhandHandle );
					idVec3				  offset;
					idMat3				  axis;
					if ( drawn && beam && jkx::SaberPoseSocket( *offhandPose, *profile, offset, axis ) ) {
						const idVec3 hand	  = body->origin + body->joints[ left ].ToVec3( ) * body->axis;
						const idVec3 expected = offhand.origin + offset * offhand.axis;
						gameLocal.Printf( "wristFrame %d %d %.4f %.4f %.4f\n", gameLocal.time, owner->usercmd.rightmove,
										  ( drawn->origin - offhand.origin ).Length( ),
										  ( beam->origin - expected ).Length( ), ( drawn->origin - hand ).Length( ) );
					}
				}
			}
		}
	}
	// The thrown hilt hides its bound world model. Only the left hilt
	// follows the interpolated player joints for the duration of a throw.
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( flight != FLIGHT_HELD || !hilt || hilt->IsHidden( ) || hilt->GetBindMaster( ) != owner ||
		 hilt->GetModelDefHandle( ) < 0 ) {
		return;
	}
	const renderEntity_t *model = gameRenderWorld->GetRenderEntity( hilt->GetModelDefHandle( ) );
	if ( !model ) {
		return;
	}
	// A console or snapshot change can precede the next UpdateHandMount.
	// Keep drawing the profile actually bound to this hilt until that tick.
	const char	 *bound	  = hilt->spawnArgs.GetString( "throw_hilt_def" );
	const idDict *profile = *bound ? gameLocal.FindEntityDefDict( bound, false ) : NULL;
	const bool	  wrist	  = profile && profile->GetBool( "boltToWrist" );
	if ( profile && body && body->joints ) {
		// Sample the same interpolated skeleton for either Academy mount.
		// Interpolating a world offset separately drifts as the hand turns.
		renderEntity_t drawn = *model;
		if ( wrist ) {
			if ( !jkx::SaberWristPose( *owner, 0, drawn.origin, drawn.axis, body ) ) {
				return;
			}
		} else {
			const jointHandle_t bind = hilt->GetBindJoint( );
			idVec3				offset;
			idMat3				rotation;
			if ( bind < 0 || bind >= body->numJoints || !spawnArgs.GetVector( "saber_hand_origin", NULL, offset ) ||
				 !spawnArgs.GetMatrix( "saber_hand_axis", NULL, rotation ) ) {
				return;
			}
			const idJointMat &pose	= body->joints[ bind ];
			const idMat3	  basis = pose.ToMat3( ) * body->axis;
			drawn.origin			= body->origin + pose.ToVec3( ) * body->axis + offset * basis;
			drawn.axis				= rotation * basis;
		}
		gameRenderWorld->UpdateEntityDef( hilt->GetModelDefHandle( ), &drawn );
		model = gameRenderWorld->GetRenderEntity( hilt->GetModelDefHandle( ) );
		if ( !model ) {
			return;
		}
	}
	presentation.UpdateBoundBlade( *owner, *model, *view );
	for ( jkxSaberPresentation *blade : additionalBlades[ 0 ] ) {
		if ( blade ) {
			blade->UpdateBoundBlade( *owner, *model, *view );
		}
	}
	// Compare against the drawn hand independently of the bound hilt.
	if ( !g_showPresentationPose.GetBool( ) ) {
		return;
	}
	const jointHandle_t joint = hilt->GetBindJoint( );
	if ( !body || !body->joints || joint < 0 || joint >= body->numJoints ) {
		return;
	}
	idVec3 mount;
	idMat3 mountAxis;
	if ( !spawnArgs.GetVector( "saber_hand_origin", NULL, mount ) ||
		 !spawnArgs.GetMatrix( "saber_hand_axis", NULL, mountAxis ) ) {
		return;
	}
	const idJointMat	 &hand		  = body->joints[ joint ];
	const idMat3		  handAxis	  = hand.ToMat3( ) * body->axis;
	idVec3				  drawnOrigin = body->origin + hand.ToVec3( ) * body->axis + mount * handAxis;
	idMat3				  drawnAxis	  = mountAxis * handAxis;
	if ( wrist && !jkx::SaberWristPose( *owner, 0, drawnOrigin, drawnAxis, body ) ) {
		return;
	}
	const renderEntity_t *beam		  = gameRenderWorld->GetRenderEntity( presentation.BladeHandle( 2 ) );
	idVec3				  socket;
	idMat3				  axis;
	if ( beam && ReadBladeSocket( socket, axis ) ) {
		const idVec3 local =
			( socket - hilt->GetPhysics( )->GetOrigin( ) ) * hilt->GetPhysics( )->GetAxis( ).Transpose( );
		const idVec3 expected = drawnOrigin + local * drawnAxis;
		gameLocal.Printf( "bladeFrame %d %d %d %.4f %.4f %.4f %.4f %.4f\n", Sys_Milliseconds( ), gameLocal.time,
						  owner->usercmd.rightmove, ( model->origin - drawnOrigin ).Length( ),
						  ( beam->origin - expected ).Length( ), beam->origin.x, expected.x, view->vieworg.x );
	}
}

void jkxWeaponSaber::PresentBlade( ) {
	idVec3 base;
	idMat3 socket;
	if ( !spawnArgs.GetBool( "saber_native_presentation" ) || owner == NULL || owner->health <= 0 ||
		 ( gameLocal.isMultiplayer && !owner->IsType( jkxMultiplayerPlayer::Type ) ) || gameLocal.world == NULL ||
		 owner->GetGameTitle( ) == jkx::TITLE_UNSET || status == WP_HOLSTERED || IsHidden( ) ||
		 ( wsfl.lowerWeapon &&
		   !jkx::ShowLoweringBlade( gameLocal.isMultiplayer, owner->WeaponDropping( ), bladeExtending ) ) ||
		 !ReadBladeSocket( base, socket ) ) {
		ClearFirstPersonHilt( );
		ClearBlade( true );
		return;
	}

	const idVec3	  tint			= SaberTint( *owner );
	const idMaterial *gradient		= declManager->FindMaterial( "jkx/saber/blade_gradient", false );
	if ( gradient == NULL || gradient->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearFirstPersonHilt( );
		ClearBlade( true );
		return;
	}
	const bool firstSubmission = !presentation.IsVisible( );
	if ( gameLocal.isNewFrame && flight == FLIGHT_HELD && owner->spawnArgs.GetBool( "saber_active", "1" ) &&
		 gameLocal.LiquidContentsAtPoint( base, owner ) != 0 ) {
		if ( jkx::AcademySaber( owner ) ) {
			jkx::ImmerseSabersJK3SP( *owner );
		} else {
			owner->spawnArgs.SetBool( "saber_active", false );
		}
	}
	SetBladeTravel( owner->spawnArgs.GetBool( "saber_active", "1" ) );
	const float length		= CurrentBladeLength( );
	if ( !gameLocal.isMultiplayer && flight == FLIGHT_HELD ) {
		jkx::LitSaberAlert( *owner, base, AlertBladeLength( ) );
	}
	idVec3		displayBase = base;
	const bool	  firstPerson = PresentFirstPersonHilt( );
	const idDict *config = jkx::EquippedSaber( owner );
	const bool	  active =
		bladeExtending && !wsfl.lowerWeapon && ( !config || ( owner->spawnArgs.GetInt( "sab_mask1" ) & 1 ) );
	if ( config ) {
		PresentAdditionalBlades( firstPerson ? owner->entityNumber + 1 : 0 );
		if ( !idStr::Icmp( config->GetString( "saberType" ), "SABER_SITH_SWORD" ) || ( !active && length <= 0.0f ) ) {
			saberMoves.ResetBladeSample( 0 );
			presentation.Clear( );
			owner->spawnArgs.SetBool( "saber_rendered", false );
			owner->spawnArgs.SetFloat( "saber_length", 0.0f );
			return;
		}
	}
	if ( length <= 0.0f && !bladeExtending ) {
		ClearBlade( false );
		return;
	}
	trace_t solid;
	idVec3	tip;
	if ( length > 0.0f ) {
		CompensateBladeJK3MP( *owner, 0, base, base - socket[ 0 ] * length );
	}
	if ( !TraceBlade( base, tip, solid ) ) {
		presentation.ClearTrail( );
		presentation.ClearBladeHalo( );
		presentation.ClearBladeStreak( );
		return;
	}
	if ( gameLocal.isNewFrame ) {
		presentation.PresentScorch( *owner, solid, active && ( tip - base ).LengthSqr( ) > 0.0001f );
	}
	if ( active && length > 0.0f && gameLocal.isNewFrame ) {
		PresentContact( base, tip, solid,
						saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE ||
							saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL );
	}
	if ( flight == FLIGHT_HELD && active && length > 1.0f ) {
		const bool attack = saberMoves.Committed( ) && ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE ||
														 saberMoves.Phase( ) == jkxSaberMoveController::PHASE_SPECIAL );
		saberMoves.SubmitBlade( *owner, base, tip, moveStyle, attack, 0,
								solid.fraction < 1.0f && solid.c.entityNum == ENTITYNUM_WORLD );
	} else {
		saberMoves.ResetBladeSample( 0 );
	}
	saberMoves.TracePose( *owner, base, tip );
	owner->spawnArgs.SetVector( "saber_base", base );
	owner->spawnArgs.SetVector( "saber_tip", tip );
	owner->spawnArgs.SetFloat( "saber_length", ( tip - base ).Length( ) );
	const float displayLength = DisplayBladeLength( *owner, length );
	if ( displayLength != length ) {
		jkx::TraceHeldBlade( *owner, base, -socket[ 0 ], displayLength, solid );
		tip = solid.endpos;
	}
	if ( firstPerson ) {
		const float exposed = ( tip - base ).Length( );
		base				= displayBase;
		trace_t clearance;
		gameLocal.TracePoint( owner, clearance, owner->firstPersonViewOrigin, base, MASK_SOLID, owner );
		if ( clearance.fraction < 1.0f ) {
			tip = base;
		} else {
			gameLocal.TracePoint( owner, solid, base, base - socket[ 0 ] * exposed, MASK_SOLID, owner );
			tip = solid.endpos;
		}
	}
	const int viewID = firstPerson ? owner->entityNumber + 1 : 0;
	// CG_Player still renders a thrown saber. Conceal only the held
	// presentation after the authoritative hit samples have been submitted.
	const bool concealed =
		owner->IsType( jkxMultiplayerPlayer::Type ) && static_cast<jkxMultiplayerPlayer *>( owner )->MindTrickHidden( );
	if ( concealed || ( tip - base ).LengthSqr( ) < 0.0001f ) {
		// The ignition's first frame is zero length. Keep its sound/timing,
		// and submit only after a nondegenerate segment exists.
		owner->spawnArgs.SetBool( "saber_rendered", false );
		presentation.Clear( );
		return;
	}
	const bool extras = !owner->spectating && !gameLocal.inCinematic && owner->GetPrivateCameraView( ) == NULL;
	// Tie Outcast's gesture trail to actual channel ownership so an
	// interruption also drops the trail without a second timer.
	const bool gesture = !gameLocal.isMultiplayer && owner->GetGameTitle( ) == jkx::GAME_JK2 &&
						 !idStr::Icmp( owner->spawnArgs.GetString( "anim_hold_torso_clip" ), "BOTH_GESTURE1" ) &&
						 !idStr::Icmp( owner->spawnArgs.GetString( "anim_hold_legs_clip" ), "BOTH_GESTURE1" );
	presentation.Present( *owner, base, tip, tint,
						  displayLength /
							  ( config ? config->GetFloat( "saberLength", "32" ) : jkx::SABER_BLADE_LENGTH ),
						  viewID, owner->GetRenderView( ), solid.fraction >= 1.0f,
						  active && ( gesture || SuperBreakTrailSP( *owner ) ||
									  ( saberMoves.Phase( ) != jkxSaberMoveController::PHASE_NONE &&
										saberMoves.Phase( ) != jkxSaberMoveController::PHASE_START ) ),
						  extras, config ? config->GetFloat( "saberRadius", "3" ) / 3.0f : 1.0f );
	if ( config && config->GetInt( "numBlades" ) > 2 ) {
		jkxSaberPresentation *group[ 8 ] = { &presentation };
		for ( int i = 1; i < 8; ++i ) {
			group[ i ] = additionalBlades[ 0 ][ i ];
		}
		jkxSaberPresentation::CombineLights( *owner, viewID, group );
	}
	if ( !firstPerson ) {
		const idPhysics *physics = GetWorldModel( )->GetPhysics( );
		presentation.BindBlade( physics->GetOrigin( ), physics->GetAxis( ) );
	}
	owner->spawnArgs.SetBool( "saber_rendered", true );
	if ( jkx::LogEnabled( d_weapon, 3 ) && firstSubmission ) {
		gameLocal.Printf( "JKX_SABER_PRESENTATION active=1 glow=%d core=%d length=%.4f\n",
						  presentation.BladeHandle( 0 ), presentation.BladeHandle( 2 ),
						  double( ( tip - base ).Length( ) ) );
	}
}

bool jkxWeaponSaber::ReadAttackingBlade( idVec3 &base, idVec3 &tip ) {
	trace_t trace;
	return flight == FLIGHT_HELD && saberMoves.AttackingBlade( ) && TraceBlade( base, tip, trace );
}

bool jkxWeaponSaber::TraceBlade( idVec3 &base, idVec3 &tip, trace_t &trace ) {
	idMat3 axis;
	if ( !ReadBladeSocket( base, axis ) ) {
		return false;
	}
	jkx::TraceHeldBlade( *owner, base, -axis[ 0 ], CurrentBladeLength( ), trace );
	tip = trace.endpos;
	return true;
}


void jkxWeaponSaber::PresentContact( const idVec3 &base, const idVec3 &tip, const trace_t &solid, bool striking ) {
	if ( gameLocal.time < nextContactTime ) {
		return;
	}
	trace_t contact;
	gameLocal.TracePoint( owner, contact, base, tip, MASK_SHOT_RENDERMODEL | CONTENTS_BODY, owner );
	if ( contact.fraction >= 1.0f && solid.fraction >= 1.0f ) {
		return;
	}
	const trace_t &hit = contact.fraction < 1.0f ? contact : solid;
	idEntity	  *hitEntity =
		hit.c.entityNum >= 0 && hit.c.entityNum < ENTITYNUM_WORLD ? gameLocal.entities[ hit.c.entityNum ] : NULL;
	// Architecture has a separate contact history for each presented blade.
	if ( !hitEntity || !hitEntity->fl.takedamage || hitEntity->IsType( idActor::Type ) ) {
		return;
	}
	nextContactTime = gameLocal.time + ( striking ? 95 : 150 );
	if ( !swing.IsActive( ) || contact.fraction >= 1.0f ) {
		jkx::PlaySaberEntitySparks( hit, *hitEntity, tip - base );
	}
	const idSoundShader *sound = declManager->FindSound( "saberhit", false );
	idAnimatedEntity	*hilt  = GetWorldModel( );
	if ( hilt == NULL || sound == NULL || sound->GetState( ) == DS_DEFAULTED ) {
		StartSound( "snd_block", SND_CHANNEL_BODY2, 0, false, NULL );
	} else {
		hilt->StartSoundShader( sound, SND_CHANNEL_BODY2, 0, false, NULL );
	}
}

int jkxWeaponSaber::OffenseRank( ) const {
	if ( owner == NULL || owner->health <= 0 ||
		 ( gameLocal.isMultiplayer && !owner->IsType( jkxMultiplayerPlayer::Type ) ) || gameLocal.world == NULL ||
		 owner->GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return -1;
	}
	return owner->spawnArgs.GetInt( "saber_offense" );
}

bool jkxWeaponSaber::UpdateHandMount( ) {
	if ( !spawnArgs.FindKey( "saber_player_attack" ) ) {
		return true; // The isolated hilt animation fixture uses its SDK mount.
	}
	idAnimatedEntity *hilt = GetWorldModel( );
	idVec3			  handOrigin;
	idMat3			  handAxis;
	if ( hilt == NULL || hilt->GetBindMaster( ) != owner || hilt->GetBindJoint( ) == INVALID_JOINT ||
		 !spawnArgs.GetVector( "saber_hand_origin", NULL, handOrigin ) ||
		 !spawnArgs.GetMatrix( "saber_hand_axis", NULL, handAxis ) ) {
		return false;
	}
	const idDict *def = jkx::EquippedSaber( owner );
	if ( jkx::AcademySaber( owner ) || def ) {
		const bool wrist = def && def->GetBool( "boltToWrist" );
		// Keep Q4's existing bind master. Express the animated cap frame
		// relative to its hand joint, even when the wrist bends.
		if ( wrist ) {
			idVec3 hand;
			idMat3 jointAxis;
			if ( !jkx::SaberWristModelPose( *owner, 0, handOrigin, handAxis ) ||
				 !owner->GetAnimator( )->GetJointTransform( hilt->GetBindJoint( ), gameLocal.time, hand, jointAxis ) ) {
				ClearAdditionalBlades( );
				hilt->Hide( );
				spawnArgs.SetBool( "hiltRemoved", true );
				return false;
			}
			handOrigin = ( handOrigin - hand ) * jointAxis.Transpose( );
			handAxis *= jointAxis.Transpose( );
		}
		if ( jkx::AcademySaber( owner ) && owner->spawnArgs.GetBool( "sab_removed" ) ) {
			ClearAdditionalBlades( );
			hilt->Hide( );
			spawnArgs.SetBool( "hiltRemoved", true );
			return false;
		}
		if ( spawnArgs.GetBool( "hiltRemoved" ) && flight == FLIGHT_HELD && !IsHidden( ) && status != WP_HOLSTERED ) {
			hilt->Show( );
			spawnArgs.Delete( "hiltRemoved" );
		}
	}
	if ( offhandPose ) {
		const idDict *offhand = jkx::EquippedSaber( owner, 2 );
		if ( !offhand || idStr::Icmp( offhandPose->ModelDef( )->GetName( ), offhand->GetString( "hilt" ) ) ) {
			ClearAdditionalBlades( );
		}
	}
	if ( def && ( !worldAnimator->ModelDef( ) ||
				  idStr::Icmp( worldAnimator->ModelDef( )->GetName( ), def->GetString( "hilt" ) ) ||
				  idStr::Icmp( spawnArgs.GetString( "sab_bound" ), owner->spawnArgs.GetString( "sab_primary" ) ) ) ) {
		ClearAdditionalBlades( );
		jkx::UpdateHeldSaberHum( *owner, viewModel, false );
		hilt->SetModel( def->GetString( "hilt" ) );
		hilt->spawnArgs.Set( "throw_hilt_def", va( "jk3_saber_%s", owner->spawnArgs.GetString( "sab_primary" ) ) );
		worldAnimator = hilt->GetAnimator( );
		spawnArgs.Set( "sab_bound", owner->spawnArgs.GetString( "sab_primary" ) );
		spawnArgs.Set( "saber_flash_joint", def->GetString( "blade1_joint" ) );
		spawnArgs.Set( "saber_flash_origin", def->GetString( "blade1_origin" ) );
		spawnArgs.Set( "saber_flash_axis", def->GetString( "blade1_axis" ) );
		const idDict *defaults = gameLocal.FindEntityDefDict( "weapon_saber", false );
		if ( !def->FindKey( "soundOn" ) && defaults ) {
			spawnArgs.Set( "snd_on", defaults->GetString( "snd_on" ) );
			spawnArgs.Set( "snd_off", defaults->GetString( "snd_off" ) );
		} else if ( def->FindKey( "soundOn" ) ) {
			spawnArgs.Set( "snd_on", def->GetString( "soundOn" ) );
			spawnArgs.Set( "snd_off", def->GetString( "soundOff" ) );
		}
		saberMoves.ClearBladeHistory( );
		presentation.ClearTrail( );
	}
	// The retail JK2 hilt's *parent is identity. These are the converted
	// *r_hand coordinates relative to the native joint_attach bone.
	hilt->GetPhysics( )->SetOrigin( handOrigin );
	hilt->GetPhysics( )->SetAxis( handAxis );
	hilt->UpdateVisuals( );
	return true;
}

// Only a released cut or its own uninterrupted return can be reconciled here.
// The replay clock is the original contact tick. Never restart an expired clip.
bool jkxWeaponSaber::ReplayReleasedCut( jkx::saberMoveName_t strike, int start, int style ) {
	if ( flight != FLIGHT_HELD || !bladeExtending || !actorAttack || moveStyle != style || saberMoves.Paired( ) ||
		 owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != actorAttack ) {
		return false;
	}
	const jkx::saberMoveName_t bounce	 = jkx::ReleasedBounceMP( owner->GetGameTitle( ) == jkx::GAME_JK3, strike );
	const jkx::saberMoveName_t current	 = saberMoves.Current( );
	const int				   previous	 = saberMoves.StartTime( );
	const int				   end		 = saberMoves.EndTime( );
	const int				   chain	 = saberMoves.ChainCount( );
	const bool				   returning = current != strike;
	if ( !jkx::SaberReplayOwnsCut( strike, start, current, previous, recoveryStrikeStart, gameLocal.time ) &&
		 !( current == bounce && recoveryStrikeStart == start && start <= gameLocal.time &&
			gameLocal.time < previous ) ) {
		return false;
	}
	const int anim = owner->GetAnimator( )->GetAnim( jkxSaberMoveController::Clip( bounce, style ) );
	if ( !anim || gameLocal.time + owner->GetAnimator( )->AnimLength( anim ) <= gameLocal.realClientTime ||
		 owner->spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time ) {
		return false;
	}
	// A later speculative sample already chose this return. Seek it in
	// place instead of binding a second copy of the same animation.
	if ( current == bounce ) {
		const int channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
		for ( int channel : channels ) {
			idAnimBlend *pose = owner->GetAnimator( )->CurrentAnim( channel );
			if ( pose->AnimNum( ) == actorAttack ) {
				pose->SetStartTime( gameLocal.time );
			}
		}
		saberMoves.RestoreMove( bounce, gameLocal.time, gameLocal.time + ( end - previous ), chain );
		return true;
	}
	if ( returning ) {
		saberMoves.RestoreMove( strike, start, previous, chain );
	}
	if ( !PlayBladeReaction( bounce ) ) {
		saberMoves.RestoreMove( current, previous, end, chain );
		return false;
	}
	return true;
}

// The bound world model is presented on new frames only. Reconstruct the
// socket from the native hand joint at the command tick during resimulation.
bool jkxWeaponSaber::ReadReplayBlade( const idVec3 &modelOrigin, const idMat3 &modelAxis,
									  jkxSaberMoveController::replayBlade_t &sample, int index ) {
	idVec3 base;
	idMat3 axis;
	// A snapshot can change the loadout before UpdateHandMount binds it.
	// Never seed replay with the previous primary hilt's socket.
	if ( ( index < 8 && flight != FLIGHT_HELD ) || wsfl.lowerWeapon || !bladeExtending || !actorAttack ||
		 idStr::Icmp( spawnArgs.GetString( "sab_bound" ), owner->spawnArgs.GetString( "sab_primary" ) ) ||
		 owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != actorAttack ||
		 !ReadBladeSocket( base, axis, &modelOrigin, &modelAxis, index ) ) {
		return false;
	}
	const float length = index ? ProfileLength( index / 8 + 1, index % 8 + 1, 0 ) : CurrentBladeLength( );
	if ( length <= 1.0f ) {
		return false;
	}
	trace_t trace;
	if ( index ) {
		gameLocal.TracePoint( owner, trace, base, base - axis[ 0 ] * length, MASK_SOLID, owner );
	} else {
		jkx::TraceHeldBlade( *owner, base, -axis[ 0 ], length, trace );
	}
	sample.previousBase = sample.base;
	sample.previousTip	= sample.tip;
	sample.base			= base;
	sample.tip			= trace.endpos;
	sample.move			= saberMoves.Current( );
	sample.time			= gameLocal.time;
	return true;
}

bool jkxWeaponSaber::ReadBladeSocket( idVec3 &origin, idMat3 &axis, const idVec3 *modelOrigin, const idMat3 *modelAxis,
									  int index ) {
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( !handMountReady || hilt == NULL || hilt->GetBindMaster( ) != owner ||
		 ( hilt->IsHidden( ) && flight == FLIGHT_HELD ) || worldAnimator == NULL ) {
		return false;
	}
	const int	  slot	  = index / 8;
	const int	  blade	  = index % 8 + 1;
	const idDict *profile = jkx::EquippedSaber( owner, slot + 1 );
	if ( index && ( !profile || profile != bladeProfile[ slot ] ||
					!idStr::Icmp( profile->GetString( "saberType" ), "SABER_SITH_SWORD" ) ) ) {
		return false;
	}
	idAnimator *pose = slot ? offhandPose : worldAnimator;
	if ( !pose ) {
		return false;
	}
	const char *socket =
		index ? profile->GetString( va( "blade%d_joint", blade ) ) : spawnArgs.GetString( "saber_flash_joint" );
	const jointHandle_t joint = pose->GetJointHandle( socket );
	if ( joint == INVALID_JOINT ) {
		return false;
	}
	if ( modelOrigin && modelAxis ) {
		idVec3 hand;
		idMat3 handAxis;
		idVec3 mount;
		idMat3 mountAxis;

		if ( profile && profile->GetBool( "boltToWrist" ) ) {
			if ( !jkx::SaberWristModelPose( *owner, slot, hand, handAxis ) ) {
				return false;
			}
			mount.Zero( );
			mountAxis.Identity( );
		} else if ( slot ) {
			const jointHandle_t left = owner->GetAnimator( )->GetJointHandle( "lhang_tag_bone" );
			if ( left == INVALID_JOINT ||
				 !owner->GetAnimator( )->GetJointTransform( left, gameLocal.time, hand, handAxis ) ) {
				return false;
			}
			mount.Zero( );
			mountAxis.Identity( );
		} else if ( !owner->GetAnimator( )->GetJointTransform( hilt->GetBindJoint( ), gameLocal.time, hand,
															   handAxis ) ||
					!spawnArgs.GetVector( "saber_hand_origin", NULL, mount ) ||
					!spawnArgs.GetMatrix( "saber_hand_axis", NULL, mountAxis ) ) {
			return false;
		}
		if ( !pose->GetJointTransform( joint, gameLocal.time, origin, axis ) ) {
			return false;
		}
		origin = *modelOrigin + ( hand + ( mount + origin * mountAxis ) * handAxis ) * *modelAxis;
		axis   = axis * mountAxis * handAxis * *modelAxis;
	} else if ( !GetGlobalJointTransform( false, joint, origin, axis ) ) {
		return false;
	}
	idVec3 tagOrigin;
	idMat3 tagAxis;
	if ( index ) {
		tagOrigin = profile->GetVector( va( "blade%d_origin", blade ) );
		tagAxis	  = profile->GetMatrix( va( "blade%d_axis", blade ) );
	} else if ( !spawnArgs.GetVector( "saber_flash_origin", NULL, tagOrigin ) ||
				!spawnArgs.GetMatrix( "saber_flash_axis", NULL, tagAxis ) ) {
		return false;
	}
	origin += tagOrigin * axis;
	axis = tagAxis * axis;
	return true;
}

stateResult_t jkxWeaponSaber::State_Raise( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_RISING );
	}
	if ( owner->WeaponRaising( ) ) {
		return parms.stage == 0 ? SRESULT_STAGE( 1 ) : SRESULT_WAIT;
	}
	SetState( "Idle", parms.blendFrames );
	if ( parms.stage == 1 ) {
		// LaunchSaber reads the alternate button directly. Do not let it
		// bypass the return from PM_Weapon on the ready command.
		SetStatus( WP_READY );
		return SRESULT_DONE_WAIT;
	}
	return SRESULT_DONE;
}

stateResult_t jkxWeaponSaber::State_Lower( const stateParms_t &parms ) {
	// The requested slot can change back to this weapon during the drop.
	if ( owner->WeaponRaising( ) ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	if ( parms.stage == 0 ) {
		StopSwing( );
		SetStatus( WP_LOWERING );
	}
	if ( parms.stage == 0 || parms.stage == 2 ) {
		if ( owner->WeaponDropping( ) ) {
			return parms.stage == 0 ? SRESULT_STAGE( 2 ) : SRESULT_WAIT;
		}
		SetStatus( WP_HOLSTERED );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.raiseWeapon ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

static idCVar
	g_saberNewControlScheme( "g_saberNewControlScheme", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							 "Use the focus button and alternate Force costs for Academy campaign saber specials" );

bool jkxWeaponSaber::TryRollStab( bool forward, int remaining, int &power ) {
	if ( !owner || !handMountReady || wfl.disabled || IsHidden( ) || wsfl.lowerWeapon || owner->health <= 0 ||
		 owner->WeaponDropping( ) || owner->WeaponRaising( ) ||
		 owner->GetCurrentWeapon( ) != owner->GetIdealWeapon( ) || saberMoves.Paired( ) || saberMoves.Committed( ) ||
		 gameLocal.time < saberMoves.LockWeaponUntil( ) || owner->spawnArgs.GetBool( "lock_player_weapons" ) ||
		 ( gameLocal.isClient && !owner->IsLocalClient( ) ) ) {
		return false;
	}
	const jkx::gameVariant_t variant = jkx::GameVariant( owner->GetGameTitle( ), gameLocal.isMultiplayer );
	// OpenJK added the hilt veto to both versions. Check both equipped sabers.
	const int cost = jkx::RollStabCost( variant, g_saberNewControlScheme.GetBool( ), forward, remaining,
										( owner->usercmd.buttons & BUTTON_ATTACK ) != 0, flight != FLIGHT_HELD,
										jkx::SaberFlagJK3( *owner, "noRollStab" ), power );
	if ( cost < 0 || !StartMove( jkx::LS_ROLL_STAB, jkxSaberMoveController::JUMP_ATTACK ) ) {
		return false;
	}
	if ( !owner->spawnArgs.GetBool( "saber_active", "1" ) ) {
		if ( gameLocal.isClient && owner->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( owner )->PredictBladeState( );
		}
		owner->spawnArgs.SetBool( "saber_active", true );
		SetBladeTravel( true, false );
	}
	power -= cost;
	SetState( "Fire", 0 );
	return true;
}

stateResult_t jkxWeaponSaber::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		if ( viewAnimator != NULL && viewAnimator->GetAnim( "idle" ) != 0 ) {
			viewAnimator->CycleAnim( ANIMCHANNEL_ALL, viewAnimator->GetAnim( "idle" ), gameLocal.time, 0 );
		}
		if ( worldAnimator != NULL && worldAnimator->GetAnim( "idle" ) != 0 ) {
			worldAnimator->CycleAnim( ANIMCHANNEL_ALL, worldAnimator->GetAnim( "idle" ), gameLocal.time, 0 );
		}
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( flight != FLIGHT_HELD || saberMoves.Paired( ) || gameLocal.time < saberMoves.LockWeaponUntil( ) ||
		 gameLocal.time < owner->spawnArgs.GetInt( "saberPainUntil" ) ) {
		return SRESULT_WAIT;
	}
	if ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_NONE && LaunchSaber( ) ) {
		return SRESULT_WAIT;
	}
	if ( ( gameLocal.isClient && !owner->IsLocalClient( ) ) || !AttackRequested( ) ||
		 !jkx::SaberOffenseSupported( OffenseRank( ), jkx::AcademySaber( owner ) ) || !handMountReady || IsHidden( ) ||
		 wfl.disabled || gameLocal.time < owner->spawnArgs.GetInt( "saber_stagger_until" ) ||
		 ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_GUARD && saberMoves.Committed( ) ) ) {
		return SRESULT_WAIT;
	}
	if ( !owner->spawnArgs.GetBool( "saber_active", "1" ) ) {
		// Outcast ignites during the attack, so its windup owns the torso.
		if ( gameLocal.isClient && owner->IsLocalClient( ) && owner->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( owner )->PredictBladeState( );
		}
		owner->spawnArgs.SetBool( "saber_active", true );
		SetBladeTravel( true, false );
		if ( jkx::LogEnabled( d_weapon, 2 ) ) {
			gameLocal.Printf( "JKX_SABER_ATTACK_IGNITION\n" );
		}
	} else if ( ignitionPose != 0 ) {
		return SRESULT_WAIT;
	}
	SetState( "Fire", 0 );
	return SRESULT_DONE;
}

stateResult_t jkxWeaponSaber::State_Fire( const stateParms_t &parms ) {
	if ( wsfl.lowerWeapon ) {
		StopSwing( );
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( saberMoves.Paired( ) || gameLocal.time < saberMoves.LockWeaponUntil( ) ) {
		return SRESULT_WAIT;
	}
	const jkxSaberMoveController::phase_t phase = saberMoves.Phase( );
	if ( ( phase == jkxSaberMoveController::PHASE_START || phase == jkxSaberMoveController::PHASE_STRIKE ||
		   phase == jkxSaberMoveController::PHASE_TRANSITION || phase == jkxSaberMoveController::PHASE_RETURN ||
		   phase == jkxSaberMoveController::PHASE_SPECIAL ) &&
		 LaunchSaber( ) ) {
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	return AdvanceSaberAttack( );
}

// PM_SaberAttackForMovement checks the current enemy before PM_CheckEnemyInBack.
static const char *PlayerRearAttack( idPlayer &player, int style, bool crouch ) {
	const idVec3   origin		 = jkx::OutcastActorOrigin( player );
	const idVec3   forward		 = idAngles( 0, player.viewAngles.yaw, 0 ).ToForward( );
	const idActor *enemy		 = jkx::PlayerLookEnemy( player );
	const bool	   academy		 = jkx::AcademySaber( &player );
	const bool	   stab			 = jkx::FastRearStabSP( style, academy );
	float		   traceDistance = 128.0f;
	if ( enemy ) {
		const idVec3 offset = jkx::OutcastActorOrigin( *enemy ) - origin;
		const float	 facing = offset * forward;
		if ( facing < 0.0f ) {
			if ( stab ) {
				return facing < -0.75f && offset.LengthSqr( ) < Square( 128.0f ) && !crouch ? "BOTH_A2_STABBACK1"
																							: NULL;
			}
			return crouch ? "BOTH_CROUCHATTACKBACK1" : "BOTH_ATTACK_BACK";
		}
		const float nearDistance = stab ? 128.0f : 200.0f;
		if ( enemy->health > 0 && offset.LengthSqr( ) <= Square( nearDistance ) ) {
			return NULL;
		}
		traceDistance = stab || ( academy && enemy->health <= 0 ) ? 128.0f : 164.0f;
	}
	trace_t trace;
	gameLocal.TracePoint( &player, trace, origin, origin - forward * traceDistance, CONTENTS_SOLID | CONTENTS_BODY,
						  &player );
	if ( trace.fraction >= 1.0f || trace.c.entityNum < 0 || trace.c.entityNum >= ENTITYNUM_WORLD ) {
		return NULL;
	}
	idEntity *hit = gameLocal.entities[ trace.c.entityNum ];
	if ( !hit || !hit->IsType( idAI::Type ) ) {
		return NULL;
	}
	idAI *target = static_cast<idAI *>( hit );
	if ( target->health <= 0 || target->team != TEAM_STROGG || !target->GetPhysics( )->HasGroundContacts( ) ) {
		return NULL;
	}
	player.spawnArgs.SetInt( "lookEnemy", gameLocal.GetSpawnId( target ) );
	if ( style == 2 || ( academy && ( style == 6 || player.spawnArgs.GetInt( "sab_mask2" ) ) ) ) {
		return crouch ? "BOTH_CROUCHATTACKBACK1" : "BOTH_ATTACK_BACK";
	}
	return "BOTH_A2_STABBACK1";
}

bool jkxWeaponSaber::AttackRequested( ) const {
	return wsfl.attack || ( owner && owner->IsType( jkxMultiplayerPlayer::Type ) &&
							static_cast<const jkxMultiplayerPlayer *>( owner )->ForceSaberSpecialMP( ) );
}

bool jkxWeaponSaber::PrepareDualJumpJK3MP( const idPhysics_Player &physics ) {
	const bool staff	   = moveStyle == 7;
	const int  replacement = jkx::HiltAttackJK3( owner->spawnArgs, "jumpAtkFwdMove" );
	const int  requested =
		replacement > jkx::LS_NONE ? replacement : ( staff ? jkx::LS_JUMPATTACK_STAFF_RIGHT : jkx::LS_JUMPATTACK_DUAL );
	if ( flight != FLIGHT_HELD || !handMountReady || wfl.disabled || IsHidden( ) || !IsReady( ) || wsfl.lowerWeapon ||
		 ignitionPose || !owner->spawnArgs.GetBool( "saber_active", "1" ) ||
		 ( !staff && !owner->spawnArgs.GetInt( "sab_mask2" ) ) ||
		 gameLocal.time < owner->spawnArgs.GetInt( "saberPainUntil" ) ||
		 gameLocal.time < owner->spawnArgs.GetInt( "saber_stagger_until" ) ||
		 !jkx::SaberOffenseSupported( OffenseRank( ) ) ||
		 !owner->GetAnimator( )->GetAnim( jkx::saberMoveData[ requested ].anim ) ) {
		return false;
	}
	if ( !physics.HasWalkableSupport( ) ) {
		const idVec3 origin = physics.GetOrigin( );
		trace_t		 ground;
		// PM_GroundDistance includes the 40-unit boundary.
		gameLocal.TraceBounds( owner, ground, origin, origin + physics.GetGravityNormal( ) * 4096.0f,
							   physics.GetBounds( ), MASK_SOLID, owner );
		if ( ground.fraction * 4096.0f > 40.0f ) {
			return false;
		}
	}
	jumpAttackFrame = gameLocal.framenum;
	return true;
}

const char *jkxWeaponSaber::SelectSpecial( int style, idVec3 &velocity ) const {
	velocity.Zero( );
	if ( owner->IsType( jkxMultiplayerPlayer::Type ) ) {
		return static_cast<jkxMultiplayerPlayer *>( owner )->SelectSaberSpecialMP(
			style, jumpAttackFrame == gameLocal.framenum, wsfl.attack, velocity );
	}
	specialPowerSP = 0;
	if ( jkx::AcademySaber( owner ) ) {
		if ( flight != FLIGHT_HELD ) {
			return NULL;
		}
		return jkx::SelectSpecialJK3SP( *owner, style, velocity, specialPowerSP, jumpAttackFrame == gameLocal.framenum,
										saberMoves.Committed( ), wsfl.attack );
	}
	if ( !pm_thirdPerson.GetBool( ) || PlayerSaberOpticsActive( *owner ) || owner->usercmd.rightmove != 0 ) {
		return NULL;
	}
	idVec3 eye;
	idMat3 view;
	owner->GetViewPos( eye, view );
	idVec3 forward = view[ 0 ];
	forward.z	   = 0.0f;
	forward.Normalize( );
	const int  move	  = owner->usercmd.forwardmove;
	const bool crouch = owner->IsCrouching( ) || owner->usercmd.upmove < 0;
	if ( move < 0 ) {
		if ( jkx::AcademySaber( owner ) && jkx::SaberFlagJK3( *owner, "noBackAttack" ) ) {
			return NULL;
		}
		return PlayerRearAttack( *owner, style, crouch );
	}
	if ( move == 0 && ( ( style != 2 && style != 5 ) || !saberMoves.Committed( ) ) ) {
		return NULL;
	}
	const idPhysics *physics = owner->GetPhysics( );
	const bool		 airborneJump = !physics->HasGroundContacts( ) && owner->spawnArgs.GetInt( "takeoff_until" ) > 0;
	const char		*legs	 = owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const bool		 stance	 = !idStr::Icmp( legs, "BOTH_STAND2" ) || !idStr::Icmp( legs, "BOTH_SABERFAST_STANCE" ) ||
							   !idStr::Icmp( legs, "BOTH_SABERSLOW_STANCE" );
	if ( style == 1 && crouch && ( stance || gameLocal.time - lastStationaryTime <= 500 ) ) {
		velocity   = forward * 150.0f;
		velocity.z = 50.0f;
		return "BOTH_LUNGE2_B__T_";
	}
	if ( owner->spawnArgs.GetInt( "force_jump_level" ) < 2 || owner->spawnArgs.GetBool( "lock_player_weapons" ) ||
		 crouch || ( owner->usercmd.upmove <= 0 && !airborneJump ) || gameLocal.time - lastGroundTime > 500 ) {
		return NULL;
	}
	if ( style == 3 && saberMoves.Phase( ) != jkxSaberMoveController::PHASE_NONE && owner->usercmd.upmove > 0 &&
		 gameLocal.time - lastGroundTime <= USERCMD_MSEC && ( stance || gameLocal.time - lastStationaryTime <= 500 ) ) {
		return jkx::StrongJumpAttack( forward, velocity );
	}
	if ( style != 2 && style != 5 ) {
		return NULL;
	}
	// PM_SaberAttackForMovement requires a forward jump pose. PM_CheckJump
	// can also turn an already committed cut into a flip on takeoff.
	if ( !saberMoves.Committed( ) && idStr::Icmp( legs, "BOTH_JUMP1" ) && idStr::Icmp( legs, "BOTH_FORCEJUMP1" ) &&
		 idStr::Icmp( legs, "BOTH_INAIR1" ) && idStr::Icmp( legs, "BOTH_FORCEINAIR1" ) ) {
		return NULL;
	}
	idActor *target = jkx::PlayerLookEnemy( *owner );
	if ( !target || target->health <= 0 || DownForSaberAttack( *target ) ) {
		return NULL;
	}
	const idVec3 targetOrigin = jkx::OutcastActorOrigin( *target );
	idVec3		 direction	  = targetOrigin - jkx::OutcastActorOrigin( *owner );
	if ( direction.LengthSqr( ) >= Square( 100.0f ) ||
		 target->GetPhysics( )->GetAbsBounds( )[ 1 ].z - targetOrigin.z <= 12.0f ) {
		return NULL;
	}
	direction.z = 0.0f;
	direction.Normalize( );
	if ( direction * forward <= 0.3f ) {
		return NULL;
	}
	return jkx::FlipOverAttack( *owner, *target, forward, velocity );
}

bool jkxWeaponSaber::StartSpecial( const char *clip, const idVec3 &velocity, int rank ) {
	const jkx::saberMoveName_t move = saberMoves.Special( clip );
	if ( owner->IsType( jkxMultiplayerPlayer::Type ) && jkx::AerialAttackJK3MP( move ) ) {
		// PM_SetSaberMove sets only the legs for aerials. The torso does
		// not enter a strike, so do not start a damage swing or saber FX.
		static_cast<jkxMultiplayerPlayer *>( owner )->LaunchSaberAttack( move, velocity );
		return true;
	}
	if ( move == jkx::LS_NONE || !StartMove( move, jkxSaberMoveController::JUMP_ATTACK ) ) {
		return false;
	}
	swing.Cancel( );
	if ( owner->IsType( jkxMultiplayerPlayer::Type ) ) {
		// Stationary specials spend their reserve only after the pose was accepted.
		static_cast<jkxMultiplayerPlayer *>( owner )->LaunchSaberAttack( move, velocity );
	}
	if ( jkx::AcademySaber( owner ) ) {
		if ( specialPowerSP > 0 ) {
			const int power = owner->spawnArgs.GetInt( "forcePower", "100" );
			owner->spawnArgs.SetInt( "forcePower", Max( 0, power - specialPowerSP ) );
			if ( specialPowerSP == jkx::SABER_KATA_COST && cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				gameLocal.Printf( "SABER_KATA clip=%s power=%d remaining=%d\n", clip, power, power - specialPowerSP );
			}
			specialPowerSP = 0;
		}
		if ( move == jkx::LS_UPSIDE_DOWN_ATTACK ) {
			owner->spawnArgs.SetBool( "slowMoFall", true );
		} else if ( jkx::StabDownJK3SP( move ) ) {
			idVec3 motion = owner->GetPhysics( )->GetLinearVelocity( );
			motion.z	  = 0.0f;
			owner->GetPhysics( )->SetLinearVelocity( motion );
			owner->usercmd.upmove = 0;
			idActor *victim		  = jkx::PlayerLookEnemy( *owner );
			if ( victim ) {
				victim->spawnArgs.SetInt( "noGetUpStraight", gameLocal.time + 3000 );
			}
		} else if ( jkx::PullMoveJK3SP( move ) ) {
			jkx::BeginPullAttackJK3SP( *owner, saberMoves.EndTime( ) );
		}
	}
	if ( move >= jkx::LS_JUMPATTACK_CART_LEFT && move <= jkx::LS_LEAP_ATTACK ) {
		owner->spawnArgs.Set( "jump_pose", clip );
		owner->spawnArgs.SetInt( "jump_pose_end", saberMoves.EndTime( ) );
	}
	if ( ( move == jkx::LS_BUTTERFLY_LEFT || move == jkx::LS_BUTTERFLY_RIGHT ) &&
		 jkx::GameVariant( owner->GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3SP ) {
		owner->GetPhysics( )->SetLinearVelocity( velocity );
		if ( jumpAttackFrame == gameLocal.framenum && !cvarSystem->GetCVarBool( "g_saberNewControlScheme" ) ) {
			// Only the grounded PM_CheckJump path drains levitation and plays a
			// launch cue before the later G_CheckClampUcmd jump window.
			idDict &args = owner->spawnArgs;
			args.SetInt( "forcePower", jkx::LevitationBalance( args.GetInt( "forcePower", "100" ) ) );
			args.SetBool( "slowMoFall", true );
			const idPhysics &physics = *owner->GetPhysics( );
			args.SetFloat( "jump_start_height", physics.GetOrigin( ) * -physics.GetGravityNormal( ) );
			jkx::PlayForceCue( *owner, "snd_jump" );
		}
	} else if ( velocity.LengthSqr( ) > 0.0f ) {
		const bool network = owner->IsType( jkxMultiplayerPlayer::Type );
		if ( !network ) {
			owner->GetPhysics( )->SetLinearVelocity( velocity );
		}
		if ( network && jkx::ButterflyJK3MP( move ) ) {
			// Staff jump feedback belongs to the later grounded re-launch.
			swing.Begin( rank, gameLocal.time, saberMoves.EndTime( ) - gameLocal.time );
			return true;
		}
		int jumpMsec  = 0;
		int forceMsec = 0;
		// Arena launch voices use the player's predicted EV_JUMP path.
		if ( !network ) {
			owner->StartSoundShader( declManager->FindSound( jkx::SaberJumpSample( *owner ) ), SND_CHANNEL_ANY, 0,
									 false, &jumpMsec );
		}
		if ( move != jkx::LS_A_LUNGE ) {
			if ( !network ) {
				owner->spawnArgs.SetBool( "slowMoFall", true );
				owner->spawnArgs.Delete( "jump_extend" );
			}
			owner->StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, false,
									 &forceMsec );
		}
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "SABER_SPECIAL_TAKEOFF t=%d actor=%s move=%d jump=%d force=%d\n", gameLocal.time,
							  owner->GetName( ), int( move ), jumpMsec, forceMsec );
		}
	}
	swing.Begin( rank, gameLocal.time, saberMoves.EndTime( ) - gameLocal.time, jkx::AcademySaber( owner ) );
	return true;
}

bool jkxWeaponSaber::StartMove( jkx::saberMoveName_t move, jkxSaberMoveController::event_t event ) {
	const usercmd_t &cmd		= owner->usercmd;
	const bool		 stationary =
		cmd.forwardmove == 0 && cmd.rightmove == 0 && cmd.upmove == 0 && owner->GetPhysics( )->HasGroundContacts( ) &&
		!owner->IsCrouching( ) && gameLocal.time >= owner->spawnArgs.GetInt( "roll_until" ) &&
		gameLocal.time >= owner->spawnArgs.GetInt( "takeoff_until" ) &&
		gameLocal.time >= owner->spawnArgs.GetInt( "landing_until" ) &&
		( jkx::GameVariant( owner->GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3MP ||
		  jkx::StationarySaberLegsJK3MP( owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) ) );
	const bool beginAttack = gameLocal.isClient && owner->IsLocalClient( ) &&
							 ( event == jkxSaberMoveController::JUMP_ATTACK ||
							   ( event == jkxSaberMoveController::ADVANCE && saberMoves.Current( ) == jkx::LS_READY ) );
	const int strikeStart =
		gameLocal.isClient && owner->IsLocalClient( ) && saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE
			? saberMoves.StartTime( )
			: -1;
	if ( moveStyle == 6 && jkx::AcademySaber( owner ) ) {
		move = jkx::DualAttackJK3( *owner, move );
	}
	const jkx::saberMoveName_t previousMove = saberMoves.Current( );
	const bool started =
		saberMoves.Play( *owner, move, moveStyle, stationary, false, event,
						 gameLocal.isClient && !owner->IsLocalClient( ) && event == jkxSaberMoveController::ADVANCE
							 ? 0.0f
							 : CurrentBladeLength( ),
						 [ this ]( int anim, int blend, bool fullBody ) {
							 if ( !owner->StartSaberAttackPose( anim, blend, fullBody, actorAttack ) ) {
								 return false;
							 }
							 actorAttack = anim;
							 return true;
						 } );
	if ( started ) {
		// A contact can arrive in Idle. Let the weapon thread retire or
		// counter the reaction just as it would during a committed swing.
		if ( !gameLocal.isMultiplayer &&
			 ( event == jkxSaberMoveController::BLADE_CONTACT || event == jkxSaberMoveController::BOLT_CONTACT ) ) {
			SetState( "Fire", 0 );
		}
		if ( ( gameLocal.isServer || owner->IsLocalClient( ) ) && owner->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( owner )->SaberAttackEvent( previousMove, saberMoves.Current( ) );
		}
		if ( beginAttack ) {
			attackCommandTime = gameLocal.time;
		} else if ( event != jkxSaberMoveController::ADVANCE ) {
			attackCommandTime = -1;
		}
		recoveryStrikeStart = strikeStart;
	}
	return started;
}

stateResult_t jkxWeaponSaber::AdvanceSaberAttack( ) {
	const int rank = OffenseRank( );
	if ( owner->IsType( jkxMultiplayerPlayer::Type ) && owner->GetGameTitle( ) == jkx::GAME_JK3 &&
		 saberMoves.Current( ) == jkx::LS_READY && gameLocal.time < nextAttackTime ) {
		if ( !AttackRequested( ) ) {
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		}
		return SRESULT_WAIT;
	}
	if ( flight == FLIGHT_DROPPED && jkx::SaberInBrokenParry( saberMoves.Current( ) ) && saberMoves.Committed( ) &&
		 owner->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == actorAttack ) {
		return SRESULT_WAIT;
	}
	// An authoritative correction can retire a cut while the local state
	// thread is still in Fire. A released button cannot start a second cut.
	if ( gameLocal.isClient && !AttackRequested( ) && saberMoves.Current( ) == jkx::LS_READY &&
		 owner->IsType( jkxMultiplayerPlayer::Type ) ) {
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	if ( !jkx::SaberOffenseSupported( rank, jkx::AcademySaber( owner ) ) ||
		 !owner->spawnArgs.GetBool( "saber_active", "1" ) || !handMountReady ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	const usercmd_t &cmd			  = owner->usercmd;
	const bool		 directionalInput = cmd.forwardmove != 0 || cmd.rightmove != 0;
	idAnimator *animator = owner->GetAnimator( );
	if ( actorAttack != 0 ) {
		const idAnimBlend *pose = animator->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( pose == NULL || pose->AnimNum( ) != actorAttack ) {
			if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf( "JKX_CUT_LOST now=%d expected=%d actual=%d\n", gameLocal.time, actorAttack,
								  pose ? pose->AnimNum( ) : -1 );
			}
			StopSwing( );
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		}
		if ( saberMoves.Committed( ) &&
			 ( gameLocal.isMultiplayer || !jkx::ClearSaberBlockSP( *owner, saberMoves.Current( ), wsfl.attack ) ) ) {
			if ( owner->IsType( jkxMultiplayerPlayer::Type ) &&
				 static_cast<const jkxMultiplayerPlayer *>( owner )->ForceSaberSpecialMP( ) &&
				 ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_START ||
				   saberMoves.Phase( ) == jkxSaberMoveController::PHASE_RETURN ) ) {
				idVec3		velocity;
				const char *clip = SelectSpecial( moveStyle, velocity );
				if ( clip && StartSpecial( clip, velocity, rank ) ) {
					return SRESULT_WAIT;
				}
			}
			if ( jkx::CanStartJumpAttack( saberMoves.Current( ), gameLocal.time - pose->GetStartTime( ),
										  jkxSaberMoveController::UsesAcademyReturns( *owner ) ) &&
				 moveStyle >= 2 && owner->usercmd.upmove > 0 &&
				 ( owner->IsType( jkxMultiplayerPlayer::Type ) || owner->usercmd.forwardmove >= 0 ) &&
				 !jkx::SpinningSaberAnim( animator->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) ) &&
				 ( jkx::GameVariant( owner->GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK2MP ||
				   !jkx::FlipPoseMP( animator->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), false ).flipping ) ) {
				idVec3		velocity;
				const char *special = SelectSpecial( moveStyle, velocity );
				if ( special != NULL && StartSpecial( special, velocity, rank ) ) {
					return SRESULT_WAIT;
				}
			}

			return SRESULT_WAIT;
		}
	}
	swing.Cancel( );
	const jkxSaberMoveController::phase_t phase = saberMoves.Phase( );
	jkxMultiplayerPlayer				 *arena =
		owner->IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( owner ) : NULL;
	const bool counter =
		!arena && saberMoves.Current( ) >= jkx::LS_PARRY_UP && saberMoves.Current( ) <= jkx::LS_REFLECT_LL;
	const bool chooseAdvance =
		!arena && !counter && cmd.forwardmove > 0 && !cmd.rightmove && wsfl.attack &&
		jumpAttackFrame != gameLocal.framenum && !jkx::TryingKataAttackJK3( *owner ) &&
		!( moveStyle >= 6 && ( owner->IsCrouching( ) || cmd.upmove < 0 ) ) &&
		( saberMoves.Current( ) == jkx::LS_READY || phase == jkxSaberMoveController::PHASE_STRIKE ||
		  phase == jkxSaberMoveController::PHASE_RETURN || phase == jkxSaberMoveController::PHASE_RECOIL ||
		  phase == jkxSaberMoveController::PHASE_GUARD );
	const jkx::saberMoveName_t advance	= chooseAdvance ? AimedPlayerCut( *owner, moveStyle, true ) : jkx::LS_NONE;
	jkx::saberMoveName_t nextMove = jkx::LS_NONE;
	if ( saberMoves.Current( ) == jkx::LS_READY ) {
		saberMoves.Reset( );
		idVec3 velocity;
		const char *clip =
			advance == jkx::LS_NONE || jkx::AcademySaber( owner ) ? SelectSpecial( moveStyle, velocity ) : NULL;
		if ( clip != NULL ) {
			if ( StartSpecial( clip, velocity, rank ) ) {
				return SRESULT_WAIT;
			}
			StopSwing( );
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		} else if ( arena ) {
			const jkx::saberMoveName_t cut = arena->SaberAttackForMovementMP( moveStyle, saberMoves.Current( ) );
			nextMove = saberMoves.Successor( *owner, true, jkx::SABER_R, moveStyle, cut );
			if ( !directionalInput && cvarSystem->GetCVarBool( "d_predictionLog" ) && nextMove >= jkx::LS_S_TL2BR &&
				 nextMove <= jkx::LS_S_T2B ) {
				gameLocal.Printf( "JKX_NEUTRAL slot=%d time=%d command=%d move=%d\n", owner->entityNumber,
								  gameLocal.time, owner->usercmd.gameTime,
								  jkx::LS_A_TL2BR + ( nextMove - jkx::LS_S_TL2BR ) );
			}
		} else {
			jkx::saberQuadrant_t strikeStart =
				jkx::SaberStrikeDirection( owner->usercmd.forwardmove, owner->usercmd.rightmove, jkx::SABER_R );
			if ( !directionalInput || advance != jkx::LS_NONE ) {
				const jkx::saberMoveName_t cut =
					directionalInput ? advance : AimedPlayerCut( *owner, moveStyle, false );
				if ( cut >= jkx::LS_A_TL2BR && cut <= jkx::LS_A_T2B ) {
					strikeStart = jkx::saberMoveData[ cut ].startQuad;
				} else if ( cut != jkx::LS_NONE ) {
					idVec3 motion = vec3_origin;
					if ( cut == jkx::LS_A_LUNGE ) {
						motion	 = idAngles( 0, owner->viewAngles.yaw, 0 ).ToForward( ) * 150.0f;
						motion.z = 50.0f;
					}
					if ( StartSpecial( jkx::saberMoveData[ cut ].anim, motion, rank ) ) {
						return SRESULT_WAIT;
					}
				}
			}
			nextMove = saberMoves.Successor( *owner, true, strikeStart, moveStyle );
		}
	} else {
		const jkx::saberMoveName_t	current = saberMoves.Current( );
		const jkx::saberMoveData_t &data	= jkx::saberMoveData[ current ];
		jkx::saberMoveName_t		intent	= jkx::LS_NONE;
		if ( wsfl.attack && phase != jkxSaberMoveController::PHASE_START &&
			 phase != jkxSaberMoveController::PHASE_TRANSITION ) {
			if ( arena ) {
				intent = arena->SaberAttackForMovementMP( moveStyle, current );
			} else if ( counter ) {
				// Academy checks special input before the direct riposte.
				// Outcast always cuts from the end of the held guard.
				if ( owner->GetGameTitle( ) == jkx::GAME_JK3 ) {
					idVec3		velocity;
					const char *clip = SelectSpecial( moveStyle, velocity );
					if ( clip && StartSpecial( clip, velocity, rank ) ) {
						return SRESULT_WAIT;
					}
				}
				intent = saberMoves.AttackMoveForQuad( data.endQuad );
			} else if ( !directionalInput ) {
				// Neutral input follows the move table, including an authored return.
				intent = data.chainAttack;
			} else if ( advance != jkx::LS_NONE ) {
				intent = advance;
			} else {
				intent = saberMoves.AttackMoveForQuad(
					jkx::SaberStrikeDirection( cmd.forwardmove, cmd.rightmove, data.endQuad ) );
			}
		}
		nextMove =
			saberMoves.Successor( *owner, wsfl.attack, data.endQuad, moveStyle, intent, false, !directionalInput );
		if ( nextMove <= jkx::LS_READY ) {
			StopSwing( );
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		}
	}
	if ( !StartMove( nextMove, counter ? jkxSaberMoveController::PARRY_COUNTER : jkxSaberMoveController::ADVANCE ) ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	const int duration = saberMoves.EndTime( ) - gameLocal.time;
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "JKX_SABER_MOVE %d %s %d\n", int( saberMoves.Phase( ) ),
						  animator->CurrentAnim( ANIMCHANNEL_TORSO )->AnimName( ), duration );
	}
	swing.Begin( rank, gameLocal.time, duration, jkx::AcademySaber( owner ) );
	return SRESULT_WAIT;
}

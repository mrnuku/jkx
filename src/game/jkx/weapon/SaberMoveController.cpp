// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "../../ai/AI_Manager.h"
#include "SaberMoveController.h"
#include "../ai/NPC.h"
#include "../sp/ai/JediCone.h"
#include "SaberTraceSettings.h"
#include "SaberEntry.h"
#include "../jk3sp/Movement.h"
#include "../jk3sp/ai/Mechanical.h"
#include "SaberFlightContact.h"
#include "../../mp/Duel.h"
#include "SaberPlayback.h"
#include "SpecialContact.h"
#include "SaberImpact.h"
#include "SaberDamageCap.h"
#include "SaberMedia.h"
#include "../mp/SaberTrace.h"
#include "../mp/SaberGuard.h"
#include "../mp/SaberPressure.h"
#include "../sp/weapon/SaberResponse.inl"
#include "../sp/weapon/SaberPressure.h"
#include "SaberSuperBreak.h"
#include "../jk3mp/SaberClash.h"
#include "../jk3mp/SaberLock.h"
#include "SpecialContactPolicy.h"
#include "../sp/force/ThrowActor.h"
#include "../jk3sp/weapon/SaberCombat.h"
#include "../sp/script/ScriptAnimation.h"
#include "SaberBlade.h"
#include "../sp/entity/BreakableModel.h"
#include "../jk3/weapon/SaberEquipment.h"
#include "BoltProjectile.h"
#include "../entity/SeveredLimb.h"
#include "../vehicle/Mount.h"
#include "../entity/Weather.h"
#include "SaberOffense.h"
#include "ForceSpeed.h"
#include "SaberModelTrace.h"
#include "HitLocation.h"
#include "WeaponSaber.h"
#include "../ai/Jedi.h"
#include "../jk3sp/weapon/SaberControl.inl"
#include "../ai/GroundDroid.h"
#include "../ai/ImperialProbe.h"
#include "../ai/Interrogator.h"
#include "../ai/Sentry.h"
#include "../entity/Maglock.h"
#include "../OutcastRandom.h"
#include "../jk2mp/SaberContact.h"
#include "../jk3mp/Siege.h"
#include "../common/gamesys/Animation.h"
#include "../jk2mp/SaberAttack.h"
#include "../mp/Player.h"
#include "../mp/DuelContact.h"
#include "../mp/SaberChain.h"

// Decision and playback rules adapted from Outcast SP PM_SetSaberMove,
// PM_SaberKataDone and PM_SpinningSaberAnim (Raven Software / OpenJK).
using namespace jkx;

static idCVar g_fixSaberMoveData( "g_fixSaberMoveData", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL | CVAR_NETWORKSYNC,
								  "Correct lower parry and knockaway animations in Academy multiplayer" );

static idCVar d_saberBattleLog( "d_saberBattleLog", "0", CVAR_GAME | CVAR_BOOL,
								"log actual held saber animation frames and world blade endpoints" );
static idCVar d_saberTracePose( "d_saberTracePose", "0", CVAR_GAME | CVAR_BOOL,
								"include posed joint matrices for offline saber contact comparison" );

// ReplayGuard must use the same blade width and face checks as the server.
static const int saberTraceCheat = CVAR_GAME | CVAR_SERVERINFO | CVAR_SERVERCHEAT;
static idCVar	 d_saberGhoul2Collision( "d_saberGhoul2Collision", "1", saberTraceCheat | CVAR_BOOL,
										 "Test Academy multiplayer saber hits against posed actor surfaces" );
static idCVar	 d_saberAlwaysBoxTrace( "d_saberAlwaysBoxTrace", "0", saberTraceCheat | CVAR_BOOL,
										"Use the full Academy saber box for every stance without posed collision" );
static idCVar	 d_saberBoxTraceSize( "d_saberBoxTraceSize", "0", saberTraceCheat | CVAR_FLOAT,
									  "Extra Academy saber box half-width before surface trace scaling" );
static idCVar	 g_saberBladeFaces( "g_saberBladeFaces", "1", CVAR_GAME | CVAR_SERVERINFO | CVAR_BOOL,
									"Refine direct Academy multiplayer blade collisions against blade faces" );
static idCVar	 sv_fps( "sv_fps", "20", CVAR_GAME | CVAR_FLOAT | CVAR_NETWORKSYNC,
						 "Academy multiplayer held saber prediction frequency, independent of engine tick rate" );

bool jkx::SaberPosedJK3MP( ) {
	return gameLocal.serverInfo.GetBool( d_saberGhoul2Collision.GetName( ), "1" );
}

static bool TraceBladeFacesJK3MP( bool swept ) {
	return gameLocal.GameVariant( ) == gameVariant_t::JK3MP &&
		   SaberBladeFacesJK3MP( swept, gameLocal.serverInfo.GetBool( g_saberBladeFaces.GetName( ), "1" ) );
}

static idCVar g_saberLocking( "g_saberLocking", "1", CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO | CVAR_ARCHIVE,
							  "Allow multiplayer saber locks during duels" );
static idCVar g_saberLockFactor( "g_saberLockFactor", "2", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
								 "Academy multiplayer saber lock chance" );
static idModeCVar g_saberRealisticCombat( "g_saberRealisticCombat", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE, "0",
										  CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_SERVERCHEAT,
										  "Campaign and Academy swept saber damage mode" );
static idCVar	  g_saberDamageCapping( "g_saberDamageCapping", "1", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
										"Limit saber damage against players and saber users in the Academy campaign" );

// WP_SaberDamageTrace adjusts held and thrown passes after selecting their ordinary damage.
static float AdjustSaberDamage( idActor &actor, float damage ) {
	const int mode = g_saberRealisticCombat.GetInteger( );
	if ( mode > 1 ) {
		damage = mode > 2 || damage > 0.1f ? 25.0f : damage;
	} else if ( actor.IsType( idPlayer::Type ) ) {
		const float scale = PlayerForceTimeScale( static_cast<const idPlayer &>( actor ) );
		if ( scale < 1.0f ) {
			damage *= 1.0f - scale;
		}
	}
	return RageDamage( damage, ActiveRank( actor, campaignPower_t::Rage ), RageRecoveryActive( actor ) );
}

// WP_SaberBlockNonRandom and the Outcast LS_PARRY_* animation table.
const char *jkx::MeleeParryClip( idActor &actor, float yaw, const idVec3 &contact, bool broken ) {
	idVec3		 eye;
	const bool	 posed	= jk2::ActorSightPose( actor, eye, NULL, false );
	const idVec3 right	= -idAngles( 0.0f, yaw, 0.0f ).ToMat3( )[ 1 ];
	idVec3		 side	= contact - eye;
	const float	 height = side.z;
	side.z				= 0.0f;
	side.Normalize( );
	const float dot = side * right;
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_PARRY_POINT t=%d actor=%s posed=%d height=%.3f hullHeight=%.3f side=%.4f broken=%d\n",
						  gameLocal.time, actor.GetName( ), int( posed ), height, contact.z - actor.GetEyePosition( ).z,
						  dot, int( broken ) );
	}
	if ( height <= -22.0f ) {
		return dot >= 0.0f ? ( broken ? "BOTH_H1_S1_BL" : "BOTH_P1_S1_BL" )
						   : ( broken ? "BOTH_H1_S1_BR" : "BOTH_P1_S1_BR" );
	}
	const float threshold = height > -5.0f ? 0.3f : 0.1f;
	if ( dot > threshold ) {
		return broken ? "BOTH_H1_S1_TR" : "BOTH_P1_S1_TR";
	}
	if ( dot < -threshold ) {
		return broken ? "BOTH_H1_S1_TL" : "BOTH_P1_S1_TL";
	}
	return broken ? "BOTH_H1_S1_T_" : SABER_PARRY_ANIM;
}


// Player death deletes the equipped weapon. Finish the strike after its Think call has returned.
void idPlayer::Event_SaberHandFinisher( idEntity *victor ) {
	if ( health <= 0 || victor == NULL ) {
		return;
	}
	spawnArgs.SetBool( "saber_hand_finisher", true );
	jkxSeveredLimb::pose_t handPose;
	jkxSeveredLimb::Capture( *this, handPose );
	ApplyDamage( victor, victor, idVec3( 0, 0, 350 ), health + 10, GetAnimator( )->GetJointHandle( "rhand" ) );
	spawnArgs.Delete( "saber_hand_finisher" );
	if ( health <= 0 ) {
		jkxSeveredLimb::Detach( *this, handPose );
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_LOCK_FINISH t=%d victor=%s loser=%s outcome=hand applied=%d hp=%d clip=%s\n",
						  gameLocal.time, victor->GetName( ), GetName( ), int( health <= 0 ), health,
						  GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimName( ) );
	}
}

void jkxSaberMoveController::Reset( ) {
	SetSaberMove( LS_READY );
	startTime = 0;
	endTime	  = 0;
}

void jkxSaberMoveController::SetSaberMove( saberMoveName_t newMove ) {
	current = newMove;
	if ( gameLocal.isMultiplayer ) {
		saberAttackChainCount =
			AttackChainCountMP( saberAttackChainCount, newMove, gameLocal.GameVariant( ) == gameVariant_t::JK3MP );
		return;
	}
	if ( newMove == LS_READY || newMove == LS_A_FLIP_STAB || newMove == LS_A_FLIP_SLASH ) {
		saberAttackChainCount = 0;
	} else if ( newMove >= LS_A_TL2BR && newMove <= LS_A_JUMP_T__B_ ) {
		++saberAttackChainCount;
	}
}

bool jkxSaberMoveController::Committed( ) const {
	return current != LS_READY && gameLocal.time < endTime;
}

bool jkxSaberMoveController::UsesAcademyReturns( const idActor &actor ) {
	return GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP;
}

static bool ProtectedSaberPose( idActor &actor, bool enteringLock ) {
	if ( GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) != gameVariant_t::JK3SP ) {
		return false;
	}
	const idAnimBlend *torso	= actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	const bool		   locked	= LockedAnimationJK3( torso->AnimFullName( ) );
	const int		   deadline = ReadAnimationHold( actor.spawnArgs ).upper;
	const bool timed = deadline ? AnimationHoldActive( gameLocal.time, deadline ) : !torso->IsDone( gameLocal.time );
	return SaberPoseBlockedJK3( locked, timed, enteringLock );
}

static bool HiltBlocksAttackJK3( idActor &actor, saberMoveName_t move ) {
	const char *flag = HiltAttackRestrictionJK3( move, gameLocal.isMultiplayer );
	if ( !flag || actor.GetGameTitle( ) != GAME_JK3 ) {
		return false;
	}
	if ( actor.IsType( idPlayer::Type ) ) {
		return HiltRestrictsMovementJK3( actor.spawnArgs, flag );
	}
	if ( !actor.IsType( jkxNPC::Type ) || !actor.spawnArgs.GetBool( "saber_equipped", "1" ) ) {
		return false;
	}
	const idDict *primary	= SaberDefinition( actor.spawnArgs.GetString( "saber", "reborn" ) );
	const idDict *secondary = SaberDefinition( actor.spawnArgs.GetString( "saber2" ) );
	return ( primary && primary->GetBool( flag ) ) || ( secondary && secondary->GetBool( flag ) );
}

bool jkxSaberMoveController::MayStart( idActor &actor, saberMoveName_t move, event_t event ) const {
	if ( Paired( ) || gameLocal.time < LockWeaponUntil( ) || move <= LS_READY || move >= LS_MOVE_MAX ||
		 ProtectedSaberPose( actor, false ) || HiltBlocksAttackJK3( actor, move ) ) {
		return false;
	}
	if ( !Committed( ) ) {
		return true;
	}
	switch ( event ) {
		case INCOMING_MISSILE:
			return move >= LS_REFLECT_UP && move <= LS_REFLECT_LL;
		case BLADE_CONTACT:
			if ( gameLocal.isMultiplayer && Phase( ) == PHASE_STRIKE &&
				 ( Phase( move ) == PHASE_RETURN || Phase( move ) == PHASE_TRANSITION ) ) {
				return true;
			}
			return Phase( move ) == PHASE_RECOIL || Phase( move ) == PHASE_GUARD;
		case JUMP_ATTACK:
			if ( actor.GetGameTitle( ) == GAME_JK3 ) {
				// PM_CheckClearSaberBlock releases the firing timer before the
				// movement selector gives special input priority over a counter.
				if ( !gameLocal.isMultiplayer && actor.IsType( idPlayer::Type ) &&
					 ( static_cast<idPlayer &>( actor ).usercmd.buttons & BUTTON_ATTACK ) &&
					 ClearSaberBlockSP( actor, current, true ) ) {
					return true;
				}
				// A focus kata can take a start or, in campaign play, a reflection.
				// The selection path has already checked input and power.
				if ( ( Phase( ) == PHASE_START ||
					   ( !gameLocal.isMultiplayer && current >= LS_REFLECT_UP && current <= LS_REFLECT_LL ) ) &&
					 ( ( move >= LS_DUAL_SPIN_PROTECT && move <= LS_A3_SPECIAL ) ||
					   move == HiltAttackJK3( actor.spawnArgs, "kataMove" ) ) ) {
					return true;
				}
				if ( Phase( ) == PHASE_RETURN &&
					 ( ( move >= LS_KICK_F && move <= LS_KICK_L_AIR ) ||
					   ( !gameLocal.isMultiplayer &&
						 ( move == LS_PULL_ATTACK_STAB || move == LS_PULL_ATTACK_SWING ) ) ) ) {
					return true;
				}
			}
			return CanStartJumpAttack( current, gameLocal.time - startTime, UsesAcademyReturns( actor ) ) &&
				   ( move == LS_A_FLIP_SLASH || move == LS_A_FLIP_STAB || move == LS_A_JUMP_T__B_ );
		case PARRY_COUNTER:
			return current >= LS_K1_T_ && current <= ( gameLocal.isMultiplayer ? LS_PARRY_LL : LS_REFLECT_LL ) &&
				   ( Phase( move ) == PHASE_STRIKE || Phase( move ) == PHASE_TRANSITION ||
					 Phase( move ) == PHASE_START );
		case PREDICTED_GUARD:
			return Phase( ) == PHASE_GUARD || Phase( ) == PHASE_RETURN;
		default:
			return false;
	}
}

void jkxSaberMoveController::PlaySwingSound( idActor &actor, saberMoveName_t move, int style ) const {
	const bool academy = actor.GetGameTitle( ) == jkx::GAME_JK3;
	const bool windup  = style == 3 && move >= LS_S_TL2BR && move <= LS_S_T2B;
	const bool attack  = ( move >= LS_A_TL2BR && move <= LS_A_FLIP_SLASH ) ||
						 ( academy && !gameLocal.isMultiplayer && jkx::AcademyAttack( move ) );
	int cue;
	if ( gameLocal.isMultiplayer ) {
		const char *torso = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
		if ( !SaberSwingEventMP( academy, current, move,
								 SpecialAttackForVariant( torso, GameVariant( actor.GetGameTitle( ), true ) ) ) ) {
			return;
		}
		// CG_EntityEvent samples the same eight swings for every arena stance.
		cue = 1 + jk2::RandomInteger( gameLocal.random, 8 );
	} else {
		if ( !windup && ( move == current || !attack ) ) {
			return;
		}
		const int first = jkx::SaberSwingBank( academy, style, !windup && move <= LS_A_T2B );
		cue				= first + jk2::RandomInteger( gameLocal.random, 3 );
	}
	const char *sample = academy ? jkx::ProfileSwingJK3( actor, false ) : NULL;
	if ( !sample ) {
		sample =
			va( academy ? "sound/jk3/weapons/saber/saberhup%d.wav" : "sound/jk2/weapons/saber/saberhup%d.wav", cue );
	}
	int duration = 0;
	if ( actor.StartSoundShader( declManager->FindSound( sample ), SND_CHANNEL_WEAPON, 0, false, &duration ) &&
		 gameLocal.isMultiplayer ) {
		idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, actor.GetSoundEmitter( ) );
		if ( emitter ) {
			const soundShaderParms_t parms = SaberSoundRangeMP( academy );
			emitter->ModifySound( SND_CHANNEL_WEAPON, &parms );
		}
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_SWING_SOUND actor=%s move=%d style=%d cue=%d duration=%d\n", actor.GetName( ),
						  int( move ), style, cue, duration );
	}
}

bool jkx::SaberFleshContact( const idEntity &target, const idMaterial *material ) {
	// Both Raven WP_SaberDamageEffects implementations start with blood
	// for characters and substitute sparks for specific mechanical classes.
	// A native sweep has no material here. A creature's AF is not a skin.
	if ( !gameLocal.isMultiplayer && target.IsType( jkxNPC::Type ) ) {
		return !target.IsType( jkxGroundDroid::Type ) && !target.IsType( jkxImperialProbe::Type ) &&
			   !target.IsType( jkxInterrogator::Type ) && !target.IsType( jkxSentry::Type );
	}
	const char *defaultBleed = idStr::Icmp( target.spawnArgs.GetString( "death_af" ), "jk2_humanoid" ) == 0 ? "1" : "0";
	return target.IsType( idPlayer::Type ) || ( material && material->GetSurfaceType( ) == SURFTYPE_FLESH ) ||
		   target.spawnArgs.GetBool( "bleed", defaultBleed );
}

static idCVar g_saberAnimSpeed( "g_saberAnimSpeed", "1", CVAR_GAME | CVAR_FLOAT | CVAR_CHEAT,
								"Override campaign saber animation speed", 0.01f, 10.0f );

static const idDict *ActorHiltJK3( const idActor &actor, bool secondary ) {
	const char	 *key = actor.IsType( idPlayer::Type ) ? ( secondary ? "sab_secondary" : "sab_primary" )
													   : ( secondary ? "saber2" : "saber" );
	return SaberDefinition( actor.spawnArgs.GetString( key ) );
}

#include "SaberImpact.inl"
#include "SaberMedia.inl"

static const char *EquippedSaberType( const idActor &actor, bool secondary ) {
	const idDict *def = ActorHiltJK3( actor, secondary );
	return def ? def->GetString( "saberType" ) : "";
}

static float HiltAnimationSpeedJK3( const idActor &actor, bool campaign ) {
	// SP replaces both authored multipliers when the cheat is active.
	// Both modes otherwise use equipped hilts, including an unlit offhand.
	if ( campaign && g_saberAnimSpeed.GetFloat( ) != 1.0f ) {
		return g_saberAnimSpeed.GetFloat( );
	}
	const idDict *primary	= ActorHiltJK3( actor, false );
	const idDict *secondary = ActorHiltJK3( actor, true );
	float		  scale		= primary ? primary->GetFloat( "animSpeedScale", "1" ) : 1.0f;
	if ( secondary ) {
		scale *= secondary->GetFloat( "animSpeedScale", "1" );
	}
	return scale;
}

void jkxSaberMoveController::BindPose( idActor &actor, saberMoveName_t move, int style, bool civilian, bool both,
									   event_t event ) {
	static const char *const reasons[] = { "advance",		  "blade_contact", "bolt_contact",	  "jump_attack",
										   "predicted_guard", "parry_counter", "incoming_missile" };
	if ( Committed( ) && d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_REPLACE actor=%s old=%s new=%s end=%d time=%d event=%s\n", actor.GetName( ),
						  saberMoveData[ current ].name, saberMoveData[ move ].name, endTime, gameLocal.time,
						  reasons[ event ] );
	}
	SetSaberMove( move );
	const gameVariant_t variant	  = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	float				animSpeed = 1.0f;
	// Outcast PM_SaberStartTransAnim ends its speed override at
	// BOTH_CROUCHATTACKBACK1, after the last of the original specials.
	if ( variant == gameVariant_t::JK2SP && move >= LS_A_TL2BR && move <= LS_REFLECT_LL ) {
		animSpeed = g_saberAnimSpeed.GetFloat( );
	}
	if ( variant == gameVariant_t::JK3SP ) {
		if ( AcademyAttack( move ) ) {
			++saberAttackChainCount;
		}
		idEntityPtr<idAnimatedEntity> left;
		if ( style == 6 && actor.spawnArgs.GetBool( "scepter" ) ) {
			left.SetSpawnId( actor.spawnArgs.GetInt( "offhandHilt" ) );
		}
		const bool recovering = RageRecoveryActive( actor );
		animSpeed			  = SaberStartTransAnimJK3( move, style, left.GetEntity( ) != NULL, recovering );
		if ( recovering ) {
			civilian = false;
		} else if ( style == 1 && !civilian ) {
			// Raven uses the slower grunt timing for lance and trident
			// until those weapons have their own fast-style animation set.
			const char *type = EquippedSaberType( actor, false );
			civilian		 = !idStr::Icmp( type, "SABER_LANCE" ) || !idStr::Icmp( type, "SABER_TRIDENT" );
		}
	}
	// Both SP animation tables end the grunt slowdown at the last return.
	if ( ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP ) && Phase( move ) == PHASE_RECOIL ) {
		civilian = false;
	}
	idAnimator	&animator = *actor.GetAnimator( );
	idAnimBlend *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	idAnimBlend *legs  = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( variant == gameVariant_t::JK3MP && actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		const int limbs = static_cast<jkxMultiplayerPlayer &>( actor ).BrokenLimbsAtJK3( torso->GetStartTime( ) );
		animSpeed *= InjuredSaberRateJK3MP( move, style, limbs );
	}
	if ( ( variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP ) && HiltTimedMoveJK3( move ) ) {
		animSpeed *= HiltAnimationSpeedJK3( actor, variant == gameVariant_t::JK3SP );
	}
	const jkxMultiplayerPlayer *arena	  = gameLocal.isMultiplayer && actor.IsType( jkxMultiplayerPlayer::Type )
												? static_cast<jkxMultiplayerPlayer *>( &actor )
												: NULL;
	const bool					rage	  = arena && arena->RageActiveMP( );
	const float					editSpeed = animSpeed * Rate( move, style, civilian );
	const float rate = torso->GetPlaybackRate( ) * editSpeed * GetTimeScaleMod( actor ) * ( rage ? 1.7f : 1.0f );
	torso->SetPlaybackRate( gameLocal.time, rate );
	if ( legs->AnimNum( ) == torso->AnimNum( ) && legs->GetStartTime( ) == torso->GetStartTime( ) ) {
		legs->SetPlaybackRate( gameLocal.time,
							   arena ? SaberLegRateMP( rate, rage, arena->ForceSpeedActive( gameLocal.time ) ) : rate );
	}
	startTime = torso->GetStartTime( );
	endTime	  = torso->GetEndTime( );
	if ( arena || variant == gameVariant_t::JK3MP ) {
		const int nominal = NominalAnimLength( animator, torso->AnimNum( ) );
		if ( nominal > 0 ) {
			const int  frame = nominal / torso->Anim( )->MD5Anim( 0 )->NumFrames( );
			const bool holdLess =
				saberMoveData[ move ].flags == AFLAG_ACTIVE || saberMoveData[ move ].flags == AFLAG_WAIT;
			endTime =
				startTime + SaberHoldMP( variant == gameVariant_t::JK3MP, nominal, frame, holdLess, editSpeed, rage );
		}
	} else if ( saberMoveData[ move ].flags == AFLAG_ACTIVE && torso->NumFrames( ) == 1 && rate == 1.0f ) {
		// SP holds even a single source frame for one frameLerp at normal speed.
		const idMD5Anim *clip = torso->Anim( )->MD5Anim( 0 );
		if ( clip && clip->FrameRate( ) > 0 ) {
			endTime = startTime + ( 1000 + clip->FrameRate( ) - 1 ) / clip->FrameRate( );
		}
	}
	// PM_WeaponLightsaber gives a rank-one player 300 ms of weaponTime on an ordinary melee parry.
	// The short parry animation can finish before that weapon timer expires.
	if ( event == BLADE_CONTACT && move >= LS_PARRY_UP && move <= LS_PARRY_LL && actor.IsType( idPlayer::Type ) ) {
		if ( gameLocal.isMultiplayer ) {
			// MP PM_WeaponLightsaber uses SABER_BLOCK_DUR even for one-frame poses.
			endTime = startTime + 150;
		} else if ( actor.spawnArgs.GetInt( "saber_defense" ) == 1 ) {
			endTime = Max( endTime, gameLocal.time + SABER_PARRY_MSEC );
		}
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_BIND actor=%s move=%d clip=%s both=%d blend=%d rate=%.3f start=%d end=%d event=%s\n",
						  actor.GetName( ), int( move ), torso->AnimName( ), int( both ),
						  saberMoveData[ move ].blendTime, torso->GetPlaybackRate( ), startTime, endTime,
						  reasons[ event ] );
	}
}

void jkxSaberMoveController::Save( idSaveGame *out ) const {
	out->WriteInt( current );
	out->WriteInt( saberAttackChainCount );
	out->WriteInt( startTime );
	out->WriteInt( endTime );
	for ( const bladeHistory_t &history : histories ) {
		out->WriteInt( history.frame );
		out->WriteInt( history.time );
		out->WriteVec3( history.base );
		out->WriteVec3( history.tip );
	}
	partner.Save( out );
	out->WriteInt( lockPose );
	out->WriteString( lockClipJK3 );
	out->WriteBool( incrementJK3 );
	out->WriteInt( lockFrame );
	out->WriteInt( lockBlendFrom );
	out->WriteInt( lockBlendStart );
	out->WriteInt( saberLockTime );
	out->WriteInt( nextPress );
	out->WriteBool( pressed );
	out->WriteInt( releaseAnim );
	out->WriteInt( releaseEnd );
	out->WriteInt( weaponReadyAfterLock );
}

void jkxSaberMoveController::Restore( idRestoreGame *in ) {
	int saved;
	in->ReadInt( saved );
	in->ReadInt( saberAttackChainCount );
	in->ReadInt( startTime );
	in->ReadInt( endTime );
	for ( bladeHistory_t &history : histories ) {
		in->ReadInt( history.frame );
		in->ReadInt( history.time );
		in->ReadVec3( history.base );
		in->ReadVec3( history.tip );
	}
	partner.Restore( in );
	int pose;
	in->ReadInt( pose );
	in->ReadString( lockClipJK3 );
	in->ReadBool( incrementJK3 );
	if ( pose < LOCK_NONE || pose > LOCK_CCW ) {
		in->Error( "Invalid saved saber lock" );
		return;
	}
	lockPose = static_cast<saberLockPose_t>( pose );
	in->ReadInt( lockFrame );
	in->ReadInt( lockBlendFrom );
	in->ReadInt( lockBlendStart );
	in->ReadInt( saberLockTime );
	in->ReadInt( nextPress );
	in->ReadBool( pressed );
	in->ReadInt( releaseAnim );
	in->ReadInt( releaseEnd );
	in->ReadInt( weaponReadyAfterLock );
	if ( saved < LS_NONE || saved >= LS_MOVE_MAX || saberAttackChainCount < 0 ) {
		in->Error( "Invalid saved saber move" );
		return;
	}
	current = static_cast<saberMoveName_t>( saved );
}

saberMoveName_t jkxSaberMoveController::AttackMoveForQuad( saberQuadrant_t quad ) {
	for ( int i = LS_A_TL2BR; i <= LS_A_T2B; ++i ) {
		if ( saberMoveData[ i ].startQuad == quad ) {
			return static_cast<saberMoveName_t>( i );
		}
	}
	return LS_NONE;
}

saberMoveName_t jkxSaberMoveController::Start( saberQuadrant_t start ) {
	const saberMoveName_t cut = AttackMoveForQuad( start );
	return cut == LS_NONE ? LS_NONE : static_cast<saberMoveName_t>( LS_S_TL2BR + cut - LS_A_TL2BR );
}

saberMoveName_t jkxSaberMoveController::Chain( saberQuadrant_t from, saberQuadrant_t to ) {
	const saberMoveName_t transition = transitionMove[ from ][ to ];
	return transition != LS_NONE ? transition : AttackMoveForQuad( to );
}

bool jkxSaberMoveController::CanChain( const idActor &actor, int style, saberQuadrant_t from, saberQuadrant_t to,
									   bool namedMoves ) const {
	if ( GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP ) {
		const chainRule_t rule =
			ChainRuleJK3( saberAttackChainCount, actor.spawnArgs.GetInt( "sab_maxChain" ),
						  ActiveRank( actor, campaignPower_t::Rage ) > 0, RageRecoveryActive( actor ) );
		if ( rule != chainRule_t::Style ) {
			return rule == chainRule_t::Continue;
		}
	}
	if ( style == 2 ) {
		return saberAttackChainCount <= 2 + jk2::RandomInteger( gameLocal.random, 4 );
	}
	if ( style == 3 ) {
		// Both Raven PM_SaberKataDone implementations draw a shorter
		// limit without a move pair. Only named cuts can carry momentum.
		if ( !namedMoves ) {
			return saberAttackChainCount <= jk2::RandomInteger( gameLocal.random, 2 );
		}
		if ( saberAttackChainCount > 2 + jk2::RandomInteger( gameLocal.random, 2 ) ) {
			return false;
		}
		return StrongChainMomentum( saberAttackChainCount, SaberChainAngle( from, to ) );
	}
	return true;
}

idStr jkxSaberMoveController::Clip( saberMoveName_t move, int style ) {
	const saberMoveName_t source = SaberClipSource( gameLocal.GameVariant( ), move, g_fixSaberMoveData.GetBool( ) );
	idStr				  clip	 = saberMoveData[ source ].anim;
	if ( style == 6 || style == 7 ) {
		if ( move == LS_READY ) {
			return style == 6 ? "BOTH_SABERDUAL_STANCE" : "BOTH_SABERSTAFF_STANCE";
		}
		if ( move == LS_DRAW || move == LS_PUTAWAY ) {
			return move == LS_DRAW ? va( "BOTH_S1_S%d", style ) : va( "BOTH_S%d_S1", style );
		}
		if ( move >= LS_S_TL2BR && move <= LS_REFLECT_LL ) {
			clip.Replace( "1", style == 6 ? "6" : "7" );
			return clip;
		}
	}
	if ( move == LS_READY ) {
		if ( style == 1 || style == 5 ) {
			return "BOTH_SABERFAST_STANCE";
		}
		if ( style == 3 ) {
			return "BOTH_SABERSLOW_STANCE";
		}
	}
	if ( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || ( move >= LS_S_TL2BR && move <= LS_D1_B_ ) ) {
		clip[ 6 ] = '0' + style;
	}
	return clip;
}

float jkxSaberMoveController::Rate( saberMoveName_t move, int style, bool civilian ) {
	if ( civilian && style == 1 &&
		 ( Phase( move ) == PHASE_START || Phase( move ) == PHASE_STRIKE || Phase( move ) == PHASE_RETURN ||
		   Phase( move ) == PHASE_TRANSITION || ( move >= LS_B1_BR && move <= LS_D1_B_ ) ) ) {
		return FullBody( move, style ) ? 1.0f : 0.75f;
	}
	return SaberTransitionRate( move, style, gameLocal.GameVariant( ) );
}

bool jkxSaberMoveController::FullBody( saberMoveName_t move, int style ) {
	if ( ( move >= LS_A_BACKSTAB && move <= LS_A_FLIP_SLASH ) ||
		 ( move >= LS_JUMPATTACK_CART_LEFT && move < LS_MOVE_MAX ) ) {
		return true;
	}
	switch ( move ) {
		case LS_T1_BR__L:
		case LS_T1_BR_BL:
		case LS_T1__R_BL:
		case LS_T1__L_BR:
		case LS_T1_BL_BR:
		case LS_T1_BL__R:
			return true;
		case LS_T1__R__L:
		case LS_T1_TR_BL:
		case LS_T1_BR_TL:
		case LS_T1_TL_BR:
		case LS_T1__L__R:
		case LS_T1_BL_TR:
			return style == 1 || style == 5;
		default:
			return false;
	}
}

jkxSaberMoveController::phase_t jkxSaberMoveController::Phase( saberMoveName_t move ) {
	if ( move >= LS_S_TL2BR && move <= LS_S_T2B ) {
		return PHASE_START;
	}
	if ( move >= LS_A_TL2BR && move <= LS_A_T2B ) {
		return PHASE_STRIKE;
	}
	if ( ( move >= LS_A_BACKSTAB && move <= LS_A_FLIP_SLASH ) ||
		 ( move >= LS_JUMPATTACK_CART_LEFT && move < LS_MOVE_MAX ) ) {
		return PHASE_SPECIAL;
	}
	if ( move >= LS_T1_BR__R && move <= LS_T1_BL__L ) {
		return PHASE_TRANSITION;
	}
	if ( move >= LS_V1_BR && move <= LS_REFLECT_LL ) {
		return PHASE_GUARD;
	}
	if ( move >= LS_B1_BR && move <= LS_D1_B_ ) {
		return PHASE_RECOIL;
	}
	if ( move >= LS_R_TL2BR && move <= LS_R_T2B ) {
		return PHASE_RETURN;
	}
	return PHASE_NONE;
}

saberMoveName_t jkxSaberMoveController::Special( const char *clip ) {
	for ( int i = LS_A_TL2BR; i < LS_MOVE_MAX; ++i ) {
		if ( i > LS_A_FLIP_SLASH && i < LS_JUMPATTACK_CART_LEFT ) {
			continue;
		}
		if ( idStr::Icmp( saberMoveData[ i ].anim, clip ) == 0 ) {
			return static_cast<saberMoveName_t>( i );
		}
	}
	return LS_NONE;
}

saberMoveName_t jkxSaberMoveController::Successor( const idActor &actor, bool chain, saberQuadrant_t next, int style,
												   saberMoveName_t intent, bool npc, bool neutral ) {
	if ( gameLocal.isMultiplayer ) {
		unsigned  command = gameLocal.time;
		unsigned &seed	  = actor.IsType( jkxMultiplayerPlayer::Type )
								? static_cast<const jkxMultiplayerPlayer &>( actor ).SaberCommandSeedMP( )
								: command;
		return SaberSuccessorMP( actor.GetGameTitle( ) == GAME_JK3, style, saberAttackChainCount, actor.IsInVehicle( ),
								 current, chain, intent, seed );
	}
	const saberMoveData_t &data = saberMoveData[ current ];
	if ( current == LS_READY ) {
		if ( npc && chain && intent == LS_NONE ) {
			return data.chainAttack;
		}
		if ( chain && intent != LS_NONE ) {
			return Phase( intent ) == PHASE_STRIKE ? Start( saberMoveData[ intent ].startQuad ) : intent;
		}
		return chain ? Start( next ) : LS_READY;
	}
	const bool knockaway = current >= LS_K1_T_ && current <= LS_K1_BL;
	const bool bounce	 = current >= LS_B1_BR && current <= LS_D1_BL;
	if ( neutral && chain && ( bounce || knockaway ) ) {
		if ( knockaway && !npc && ( style == 1 || style == 5 ) ) {
			intent = AttackMoveForQuad( data.endQuad );
		}
		// PM_SaberAttackForMovement checks neutral recovery before the
		// independent PM_WeaponLightsaber gate, even for the idle route.
		if ( !CanChain( actor, style, data.endQuad, saberMoveData[ intent ].startQuad ) ) {
			intent = data.chainIdle;
		}
	}
	if ( bounce && chain && intent != LS_NONE && saberMoveData[ intent ].startQuad == data.endQuad ) {
		// Do not immediately repeat the attack the opponent just stopped.
		intent = data.chainAttack;
	}
	if ( intent != LS_NONE ) {
		next = saberMoveData[ intent ].startQuad;
	}
	switch ( Phase( current ) ) {
		case PHASE_START:
		case PHASE_TRANSITION:
			return data.chainAttack;
		case PHASE_STRIKE:
			if ( npc && chain && intent == LS_NONE ) {
				return data.chainAttack;
			}
			if ( chain && ( Phase( intent ) == PHASE_SPECIAL || Phase( intent ) == PHASE_RETURN ) ) {
				return CanChain( actor, style, data.endQuad, next ) ? intent : data.chainIdle;
			}
			if ( chain && next != SABER_B && CanChain( actor, style, data.endQuad, next ) ) {
				// The retail transition selector tests a repeated cut again
				// after the command gate. Keep its independent style draw.
				if ( next == data.startQuad && ( intent == LS_NONE || intent == current ) &&
					 !CanChain( actor, style, data.endQuad, next ) ) {
					return data.chainIdle;
				}
				return Phase( intent ) == PHASE_TRANSITION ? intent : Chain( data.endQuad, next );
			}
			return data.chainIdle;
		case PHASE_RETURN:
			if ( !chain || intent == LS_NONE || !CanChain( actor, style, data.endQuad, next ) ) {
				return data.chainIdle;
			}
			// PM_SaberAnimTransitionAnim uses the completed return's end quadrant.
			return Phase( intent ) == PHASE_STRIKE ? Chain( data.endQuad, next ) : intent;
		case PHASE_RECOIL:
			if ( current == LS_D1_B_ && !chain ) {
				// PM_SaberInBounce excludes the downward deflection on attack release.
				return LS_READY;
			}
			if ( !chain && npc && CanChain( actor, style, data.endQuad, next, false ) ) {
				// Both SP PM_WeaponLightsaber paths count the assumed NPC
				// follow-up here, even when it first plays a transition.
				++saberAttackChainCount;
				return data.chainAttack;
			}
			if ( !chain || !CanChain( actor, style, data.endQuad, next ) ) {
				return data.chainIdle;
			}
			if ( intent != LS_NONE && Phase( intent ) != PHASE_STRIKE ) {
				return intent;
			}
			if ( current >= LS_D1_BR ) {
				return Chain( data.endQuad, next );
			}
			return next == data.endQuad ? data.chainAttack : AttackMoveForQuad( next );
		case PHASE_GUARD:
			if ( chain && current >= LS_PARRY_UP ) {
				if ( !npc && actor.GetGameTitle( ) == GAME_JK2 ) {
					return AttackMoveForQuad( data.endQuad );
				}
				return intent == LS_NONE ? AttackMoveForQuad( data.endQuad ) : intent;
			}
			if ( chain && knockaway ) {
				if ( !CanChain( actor, style, data.endQuad, next ) ) {
					return data.chainIdle;
				}
				return Phase( intent ) == PHASE_STRIKE ? Chain( data.endQuad, next ) : intent;
			}
			return LS_READY;
		case PHASE_SPECIAL:
			return current == LS_A_JUMP_T__B_ ? LS_R_T2B : data.chainIdle;
		default:
			return LS_READY;
	}
}

saberMoveName_t jkxSaberMoveController::Defense( const char *clip, bool broken, bool missile ) {
	const int first = broken ? LS_H1_T_ : ( missile ? LS_REFLECT_UP : LS_PARRY_UP );
	const int last	= broken ? LS_H1_BL : ( missile ? LS_REFLECT_LL : LS_PARRY_LL );
	for ( int i = first; i <= last; ++i ) {
		if ( idStr::Icmp( saberMoveData[ i ].anim, clip ) == 0 ) {
			return static_cast<saberMoveName_t>( i );
		}
	}
	return LS_NONE;
}

saberMoveName_t jkxSaberMoveController::Bounce( ) const {
	return SaberBounceForAttack( saberMoveData[ current ].startQuad );
}

jkxSaberMoveController::phase_t jkxSaberMoveController::Phase( ) const {
	return Phase( current );
}

void jkxSaberMoveController::TracePose( idActor &actor, const idVec3 &base, const idVec3 &tip ) const {
	if ( !d_saberBattleLog.GetBool( ) || !gameLocal.isNewFrame ) {
		return;
	}
	const idAnimBlend *torso = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	const idAnimBlend *legs	 = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	gameLocal.Printf(
		"SABER_POSE t=%d actor=%s move=%d torso=%s frame=%d start=%d end=%d legs=%s frame=%d base=%s tip=%s\n",
		gameLocal.time, actor.GetName( ), int( current ), torso->AnimName( ), torso->GetFrameNumber( gameLocal.time ),
		torso->GetStartTime( ), torso->GetEndTime( ), legs->AnimName( ), legs->GetFrameNumber( gameLocal.time ),
		base.ToString( 2 ), tip.ToString( 2 ) );
}

#include "../sp/weapon/SaberTrace.inl"

namespace {
// WP_SabersCheckLock selects the lock direction from the playing torso, including dual and staff cuts.
jkx::saberMoveName_t LockCutForPose( const char *clip ) {
	if ( idStr::Icmpn( clip, "BOTH_A", 6 ) || clip[ 6 ] < '1' || clip[ 6 ] > '7' ) {
		return jkx::LS_NONE;
	}
	for ( int cut = jkx::LS_A_TL2BR; cut <= jkx::LS_A_T2B; ++cut ) {
		if ( !idStr::Icmp( clip + 7, jkx::saberMoveData[ cut ].anim + 7 ) ) {
			return static_cast<jkx::saberMoveName_t>( cut );
		}
	}
	return jkx::LS_NONE;
}

bool SaberTimeSlowed( ) {
	return cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( ) < 1.0f;
}

struct heldBlade_t {
	bool					returning	= false;
	bool					guardLinked = false;
	int						ageMP		= -1;
	float					maxLengthMP = 0;
	float					radiusMP	= 0;
	bool					hitWall;
	bool					attackMP;
	int						travelMP;
	bool					cinematicSaber;
	bool					sweptMP;
	bool					hasSaberMotion;
	int						index;
	jkxSaberMoveController *controller;
	int						style;
	bool					canGuard;
	bool					activeDefense;
	bool					specialAttack;
	bool					useArc;
	bool					readyNoKill;
	idEntityPtr<idActor> actor;
	idVec3					damageOrigin;
	idVec3				 base;
	idVec3				 tip;
	idVec3				 previousBase;
	idVec3				 previousTip;
	jkx::saberMoveName_t move;
	int					 power;
	int						posePower;
	float				 baseDamage;
	bool				 due;
};

struct victimContact_t {
	bool				  canSeverMP	 = true;
	int					  impulseFlagsMP = 0;
	jointHandle_t		  damageJoint;
	bool				  severable;
	hitLoc_t			  damageLocation;
	const char			 *attackCounter;
	float				  damage;
	idEntityPtr<idEntity> entity;
	idVec3				  point;
	idVec3				  normal;
	idVec3				  direction;
	float				  total;
	float				  location;
	float				  modifier;
	float				  fraction;
};

struct bladeGuard_t {
	idVec3 crossing;
	int	   defender;
	float  fraction;
	idVec3 start;
	idVec3 end;
};

// The collision entity admits a sample ray. The two animated blades decide whether it blocks.
struct guardCandidate_t {
	const heldBlade_t *face = NULL;
	int		 defender;
	idBounds bounds;
	float	 separation;
};

struct contactPass_t {
	bool							  saberFirstMP	= false;
	bool							  flightClashMP = false;
	idEntityPtr<jkxJedi>			  breakableHilt;
	float							  hiltFraction	= 1.0f;
	bool							  resolvedMP	= false;
	int								  disarmedByMP	= -1;
	int								  attackPowerSP = 0;
	int								  guardPowerSP	= 0;
	bool							  superBreakSP	= false;
	bool							  wallHit = false;
	idVec3							  wallPoint;
	saberMoveName_t					  responseMP = LS_NONE;
	bool							  bounce	 = false;
	saberMoveName_t					  bodyParry = LS_NONE;
	saberMoveName_t					  bladeParry = LS_NONE;
	idList<guardCandidate_t>		  candidates;
	bool							  thrown;
	int								  sampleRays;
	int								  actorTests;
	bool							  hiltObstructed;
	bool							  broken;
	idStaticList<victimContact_t, 15> victims;
	bladeGuard_t					  guard;
	bool							  blocked;
};

idList<heldBlade_t> heldBlades;
// NPCs share ray sampling and wound intervals, but have no player prediction or lock state.
idList<heldBlade_t> arenaNPCBlades;
idList<heldBlade_t> thrownBlades;
int					thrownFrame = -1;

// Missile interception uses every live pose, including the frames between damage passes.
struct flightPose_t {
	idEntityPtr<idActor> owner;
	idVec3				 hilt;
	idVec3				 base[ 8 ];
	idVec3				 tip[ 8 ];
	int					 count;
	bool				 returning;
};

idList<flightPose_t> flightPoses;
int					 flightPoseFrame = -1;

int CompareWielders( const heldBlade_t *a, const heldBlade_t *b ) {
	const int order = a->actor.GetEntityNum( ) - b->actor.GetEntityNum( );
	return order ? order : a->index - b->index;
}

void AddSaberDamage( contactPass_t &pass, idEntity &victim, float amount, float fraction, const hitWeight_t &weight,
					 const idVec3 &point, const idVec3 &direction, const idVec3 &normal, bool cut = false ) {
	int i = 0;
	while ( i < pass.victims.Num( ) && pass.victims[ i ].entity.GetEntity( ) != &victim ) {
		++i;
	}
	if ( i == pass.victims.Num( ) ) {
		if ( i == pass.victims.Max( ) ) {
			return;
		}
		victimContact_t &contact = *pass.victims.Alloc( );
		contact.damage			 = -1.0f;
		contact.attackCounter	 = weight.attackCounter;
		contact.total			 = 0.0f;
		contact.location		 = weight.healthFraction;
		contact.damageJoint		 = INVALID_JOINT;
		contact.damageLocation	 = HL_NONE;
		contact.severable		 = false;
		contact.entity			 = &victim;
		contact.point			 = point;
		contact.direction		 = direction;
		contact.normal			 = normal;
		contact.modifier		 = 0.25f * weight.damageQuarters;
	}
	victimContact_t &contact = pass.victims[ i ];
	// Outcast retains the first named damage location independently of the damage cap.
	if ( ( contact.damageLocation == HL_NONE && weight.location != HL_NONE ) || ( !contact.severable && cut ) ) {
		contact.damageJoint		 = weight.damageJoint;
		contact.damageLocation	 = weight.location;
	}
	contact.severable = contact.severable || cut;
	contact.total += amount;
	contact.fraction		   = fraction;
	if ( weight.healthFraction > contact.location ) {
		contact.attackCounter = weight.attackCounter;
		contact.location = weight.healthFraction;
		contact.modifier = 0.25f * weight.damageQuarters;
	}
}

// WP_SaberInitBladeData and SetSaberBoxSize keep physical blade contact separate
// from the decision to play a defensive move. A broken Academy guard only
// leaves the blade groups explicitly marked alwaysBlock in the collision set.
static bool GuardLinked( idActor &actor, const jkxSaberMoveController &moves, int index ) {
	if ( jk2::InKnockdown( *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return false;
	}
	if ( gameLocal.isMultiplayer && actor.GetGameTitle( ) == GAME_JK2 ) {
		return static_cast<jkxMultiplayerPlayer &>( actor ).ForceRank( "saber_offense" ) > 0;
	}
	if ( actor.GetGameTitle( ) == GAME_JK3 ) {
		const char *clip = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
		if ( SaberInBrokenParry( moves.Current( ) ) ||
			 ( clip && ForceSuperBreakJK3( clip ) && !idStr::Icmp( clip + idStr::Length( clip ) - 2, "_L" ) ) ) {
			const idDict *hilt = ActorHiltJK3( actor, index >= 8 );
			return hilt && hilt->GetBool( ImpactGroup2JK3( *hilt, index ) ? "alwaysBlock2" : "alwaysBlock" );
		}
		if ( gameLocal.isMultiplayer ) {
			return true;
		}
	}
	return moves.Blocking( ) != BLK_NO || InCinematicSaberAnim( actor );
}

static void GuardDimensionsMP( heldBlade_t &blade, const idActor &owner ) {
	if ( gameLocal.GameVariant( ) != gameVariant_t::JK3MP ) {
		return;
	}
	const idDict *hilt	= ActorHiltJK3( owner, blade.index >= 8 );
	const int	  which = blade.index % 8 + 1;
	blade.maxLengthMP	= hilt ? hilt->GetFloat( va( "saberLength%d", which ), hilt->GetString( "saberLength", "32" ) )
							   : ( blade.tip - blade.base ).Length( );
	blade.radiusMP =
		hilt ? hilt->GetFloat( va( "saberRadius%d", which ), hilt->GetString( "saberRadius", "3" ) ) : 3.0f;
}

void SweepTriangles( const heldBlade_t &blade, idVec3 ( &faces )[ 2 ][ 3 ] ) {
	// WP_SabersIntersect applies the current blade length to both hilt poses.
	idVec3		previousAxis = blade.previousTip - blade.previousBase;
	idVec3		currentAxis	 = blade.tip - blade.base;
	const float oldLength	 = previousAxis.Length( );
	const float length		 = blade.sweptMP ? blade.maxLengthMP + 16.0f : currentAxis.Length( );
	idVec3		tip			 = blade.tip;
	if ( blade.sweptMP ) {
		// Arena sweeps extend the length of both poses before extrapolating tip travel.
		currentAxis.Normalize( );
		currentAxis *= length;
		tip = blade.base + currentAxis;
	}
	const idVec3 previousTip = oldLength > 0.0f
								   ? blade.previousTip + previousAxis * ( ( length - oldLength ) / oldLength )
								   : blade.previousBase + currentAxis;
	idVec3		 motion		 = blade.base - blade.previousBase;
	motion.Normalize( );
	const idVec3 offset	   = motion * 16.0f;
	idVec3		 tipMotion = tip + offset - previousTip;
	tipMotion.Normalize( );
	for ( int i = 0; i < 2; ++i ) {
		faces[ i ][ 0 ] = blade.previousBase;
		faces[ i ][ 1 ] = previousTip;
	}
	faces[ 0 ][ 2 ] = blade.base + offset;
	faces[ 1 ][ 2 ] = tip + offset + tipMotion * 16.0f;
}

bool HeldGuardsMeet( const heldBlade_t &sweep, const heldBlade_t &other, float separation, int skill, bool realistic ) {
	if ( gameLocal.isMultiplayer ) {
		if ( !sweep.sweptMP ) {
			return true;
		}
	} else if ( separation >= ( 8 + skill ) * 4 ) {
		return false;
	} else if ( !jkx::NeedsGuardSweep( separation, skill, realistic ) ) {
		return true;
	}
	idVec3 a[ 2 ][ 3 ];
	idVec3 b[ 2 ][ 3 ];
	SweepTriangles( sweep, a );
	SweepTriangles( other, b );
	return SweepTrianglesMeet( a[ 0 ], b[ 0 ] ) || SweepTrianglesMeet( a[ 0 ], b[ 1 ] ) ||
		   SweepTrianglesMeet( a[ 1 ], b[ 0 ] ) || SweepTrianglesMeet( a[ 1 ], b[ 1 ] );
}

static idCVar g_friendlySaber( "g_friendlySaber", "0", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE | CVAR_NETWORKSYNC,
							   "Allow idle saber contacts against teammates" );

static bool SaberAllies( const idActor &first, const idActor &second, bool bladeContact = false ) {
	if ( gameLocal.isMultiplayer && ( first.IsType( idPlayer::Type ) || first.IsType( jkxNPC::Type ) ) &&
		 ( second.IsType( idPlayer::Type ) || second.IsType( jkxNPC::Type ) ) ) {
		return first.GetInstance( ) != second.GetInstance( ) || jkx::DuelIsolatedMP( first, second ) ||
			   ( gameLocal.IsTeamGame( ) && first.team == second.team &&
				 ( !bladeContact || !g_friendlySaber.GetBool( ) ) );
	}
	return jkxJedi::AreAllies( first, second );
}

idBounds BladeGuardBounds( const heldBlade_t &other ) {
	const idVec3 center	 = ( other.base + other.tip ) * 0.5f;
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK2MP ) {
		idVec3 axis = other.tip - other.base;
		axis.Normalize( );
		return idBounds( other.base + 20.0f * axis ).Expand( 8.0f );
	}
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
		idVec3 axis = other.tip - other.base;
		axis.Normalize( );
		idBounds bounds( other.base );
		bounds.AddPoint( other.base + other.maxLengthMP * axis );
		return bounds;
	}
	const float	 minimum = DefendingAtClash( other.move ) && other.move != LS_READY ? 32.0f : 16.0f;
	idVec3		 half;
	for ( int axis = 0; axis < 3; ++axis ) {
		half[ axis ] = Max( minimum, idMath::Fabs( other.tip[ axis ] - center[ axis ] ) + 8.0f );
	}
	return idBounds( center - half, center + half );
}

bool GuardHit( const guardCandidate_t &candidate, const idVec3 &start, const idVec3 &direction, float radius,
			   float distance, float &at ) {
	// G_SaberCollide uses the blade faces for direct Academy rays. Trace in
	// blade space so Q4 can test the oriented prism without rebuilding triangles.
	if ( candidate.face ) {
		const heldBlade_t &blade  = *candidate.face;
		const idVec3	   axis	  = blade.tip - blade.base;
		const idMat3	   local  = axis.ToAngles( ).ToMat3( ).Transpose( );
		const idVec3	   origin = local * ( start - blade.base );
		const float		   half	  = 1.5f * blade.radiusMP;
		const idBounds	   prism  = idBounds( idVec3( 0, -half, -half ), idVec3( blade.maxLengthMP, half, half ) )
										.Expand( Max( radius, 1.0f ) );
		if ( prism.ContainsPoint( origin ) ) {
			at = 0.0f;
		} else if ( !prism.RayIntersection( origin, local * direction, at ) ) {
			return false;
		}
		return at >= 0 && at < distance;
	}
	const idBounds guardBounds = candidate.bounds.Expand( radius );
	if ( guardBounds.ContainsPoint( start ) ) {
		at = gameLocal.isMultiplayer ? 0.0f : candidate.separation;
	} else if ( !guardBounds.RayIntersection( start, direction, at ) ) {
		return false;
	}
	return at >= 0 && at < distance;
}

void CollectHeldGuards( const heldBlade_t &sweep, contactPass_t &pass, bool arenaContacts ) {
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	// Server contact passes append the NPC blade indices only during the
	// nearest-hit search. CheckBodyParry consumes them before player pairing.
	const int count = heldBlades.Num( ) + ( arenaContacts ? arenaNPCBlades.Num( ) : 0 );
	for ( int i = 0; i < count; ++i ) {
		const bool		   npc	 = i >= heldBlades.Num( );
		const heldBlade_t &other = npc ? arenaNPCBlades[ i - heldBlades.Num( ) ] : heldBlades[ i ];
		idActor			  *guard = other.actor.GetEntity( );
		if ( npc &&
			 ( !guard || guard->health <= 0 || !guard->spawnArgs.GetBool( "saber_active" ) || guard->IsHidden( ) ) ) {
			continue;
		}
		if ( !guard || guard == sweep.actor.GetEntity( ) || SaberAllies( *guard, *sweep.actor.GetEntity( ), true ) ||
			 !other.guardLinked ) {
			continue;
		}
		idVec3 p;
		idVec3 q;
		SaberClosestPoints( sweep.base, sweep.tip, other.base, other.tip, p, q );
		const float separation = ( p - q ).Length( );
		// The choreographed pair still needs a ray through the tight blade
		// guard. Raven bypasses only the extra blade intersection test.
		if ( !( sweep.cinematicSaber && other.cinematicSaber ) &&
			 !HeldGuardsMeet( sweep, other, separation, skill, g_saberRealisticCombat.GetBool( ) ) ) {
			continue;
		}
		guardCandidate_t &candidate = pass.candidates.Alloc( );
		candidate.defender			= i;
		candidate.face				= TraceBladeFacesJK3MP( sweep.sweptMP ) ? &other : NULL;
		candidate.separation		= separation;
		if ( !gameLocal.isMultiplayer && other.canGuard && other.activeDefense && !other.controller->Committed( ) &&
			 ( guard->IsType( jkxJedi::Type ) || other.controller->Blocking( ) == BLK_WIDE ) ) {
			const float yaw = guard->IsType( idPlayer::Type ) ? static_cast<idPlayer *>( guard )->viewAngles.yaw
															  : guard->viewAxis[ 0 ].ToYaw( );
			candidate.bounds =
				guard->GetPhysics( )->GetAbsBounds( ).Expand( 8.0f ) + idAngles( 0, yaw, 0 ).ToForward( ) * 12.0f;
		} else {
			candidate.bounds = BladeGuardBounds( other );
		}
	}
}

// WP_SaberDamageForTrace gives these wielders a four-unit-wide trace.
float SaberTraceRadius( const idActor &actor, int index = 0 ) {
	if ( gameLocal.isMultiplayer && ( actor.IsType( jkxMultiplayerPlayer::Type ) || actor.IsType( jkxNPC::Type ) ) ) {
		if ( actor.GetGameTitle( ) != GAME_JK3 ) {
			return 0.0f;
		}
		if ( actor.IsType( idPlayer::Type ) ) {
			const idPlayer &player = static_cast<const idPlayer &>( actor );
			if ( !player.weapon || !player.weapon->IsType( jkxWeaponSaber::Type ) ||
				 !static_cast<jkxWeaponSaber *>( player.weapon )->HeldMoves( ).Committed( ) ) {
				return 0.0f;
			}
		} else if ( actor.spawnArgs.GetInt( "weaponUntil" ) <= gameLocal.time ) {
			return 0.0f;
		}
		const bool posed = SaberPosedJK3MP( );
		const bool swept = SaberDamageModeJK3MP( ) != 0;
		if ( posed && swept ) {
			// No per-blade profile lookup in the default fixed-width sweep.
			return SaberWidthJK3MP( 0, 0, posed, swept, 0, false );
		}
		const idDict *hilt = ActorHiltJK3( actor, index >= 8 );
		const float	  radius =
			hilt ? hilt->GetFloat( va( "saberRadius%d", 1 + index % 8 ), hilt->GetString( "saberRadius", "3" ) ) : 3.0f;
		const int style = actor.IsType( jkxMultiplayerPlayer::Type )
							  ? static_cast<const jkxMultiplayerPlayer &>( actor ).SaberStyle( )
							  : actor.spawnArgs.GetInt( "saberAnimLevel", "1" );
		return SaberWidthJK3MP( radius, gameLocal.serverInfo.GetFloat( d_saberBoxTraceSize.GetName( ) ), posed, swept,
								style, gameLocal.serverInfo.GetBool( d_saberAlwaysBoxTrace.GetName( ) ) );
	}
	if ( actor.IsType( idPlayer::Type ) || actor.team == TEAM_MARINE ) {
		return 2.0f;
	}
	const char *type = actor.spawnArgs.GetString( "npc_class", actor.GetEntityDefName( ) );
	if ( !idStr::Icmp( type, "tavion" ) || !idStr::Icmp( type, "desann" ) || !idStr::Icmp( type, "shadowtrooper" ) ) {
		return 2.0f;
	}
	return 0.0f;
}

// Lifetime is one blade sweep. Reuse the posed surface triangles across its radial samples.
struct saberTracePose_t {
	idEntity	  *actor	= NULL;
	idRenderModel *mesh		= NULL;
	idRenderModel *snapshot = NULL;

	~saberTracePose_t( ) {
		delete snapshot;
	}

	bool Bind( idActor &target ) {
		if ( actor == &target ) {
			return snapshot != NULL;
		}
		delete snapshot;
		snapshot					 = NULL;
		actor						 = &target;
		const renderEntity_t &visual = *target.GetRenderEntity( );
		const idRenderModel	 *original = target.GetAnimator( )->ModelHandle( );
		if ( !visual.hModel || !visual.joints || !original ) {
			return false;
		}
		idStr path = original->Name( );
		if ( path.Icmpn( "models/jk2/", 11 ) ) {
			return false;
		}
		path.StripFileExtension( );
		const bool cut = visual.hModel != original;
		if ( cut && ( idStr::Icmpn( visual.hModel->Name( ), path, path.Length( ) ) ||
					  visual.hModel->Name( )[ path.Length( ) ] != '_' ) ) {
			return false;
		}
		path += cut ? "_cut_trace.md5mesh" : "_saber_trace.md5mesh";
		mesh = renderModelManager->CheckModel( path );
		if ( !mesh || mesh->NumJoints( ) != visual.numJoints ) {
			return false;
		}
		renderEntity_t pose = visual;
		if ( cut && !jkxSeveredLimb::MapTraceSurfaces( visual, *mesh, pose.suppressSurfaceMask ) ) {
			return false;
		}
		pose.hModel			= mesh;
		pose.customSkin		= NULL;
		pose.customShader	= NULL;
		snapshot			= mesh->InstantiateDynamicModel( &pose, NULL, NULL );
		return snapshot != NULL;
	}

	int Trace( const renderEntity_t &visual, const idVec3 &start, const idVec3 &end, float radius,
			   saberBodyInterval_t &out, bool logTriangles = false ) const {
		const idMat3	 inverse = visual.axis.Transpose( );
		saberRadiusRay_t ray;
		if ( !ray.Set( ( start - visual.origin ) * inverse, ( end - visual.origin ) * inverse, radius ) ) {
			return 0;
		}
		int			hits			= 0;
		float		last			= 0.0f;
		const char *previousSurface = NULL;
		for ( int i = 0; i < snapshot->NumBaseSurfaces( ) && hits < 16; ++i ) {
			const modelSurface_t &surface = *snapshot->Surface( i );
			const srfTriangles_t *tri	  = surface.geometry;
			const char			 *name	  = mesh->GetHitSurfaceName( surface.id );
			// MD5 appends a reversed copy immediately after a two-sided material.
			if ( !tri || !tri->verts || !name || name == previousSurface ) {
				continue;
			}
			previousSurface = name;
			for ( int j = 0; j + 2 < tri->numIndexes && hits < 16; j += 3 ) {
				const int	  a	 = tri->indexes[ j ];
				const int	  b	 = tri->indexes[ j + 1 ];
				const int	  c	 = tri->indexes[ j + 2 ];
				const idVec3 &v0 = tri->verts[ a ].xyz;
				const idVec3 &v1 = tri->verts[ b ].xyz;
				const idVec3 &v2 = tri->verts[ c ].xyz;
				if ( ray.Outside( v0 ) & ray.Outside( v1 ) & ray.Outside( v2 ) ) {
					continue;
				}
				idVec3		normal;
				const float distance = ray.ContactDistance( v0, v1, v2, normal );
				if ( logTriangles ) {
					gameLocal.Printf( "SABER_TRACE_TRI a=(%s) b=(%s) c=(%s) distance=%.9f\n", v0.ToString( 9 ),
									  v1.ToString( 9 ), v2.ToString( 9 ), distance );
				}
				if ( hits == 0 || distance < out.enter ) {
					out = { distance, ray.length, mesh->NearestJoint( surface.id, a, b, c ),
							name,	  distance,	  normal * visual.axis };
				}
				last = Max( distance, last );
				++hits;
			}
		}
		if ( hits > 1 && last > 0.0f ) {
			out.exit = last;
		}
		return hits > 0 ? 1 : 0;
	}
};

static bool ArenaMaglock( const idEntity &victim ) {
	// Academy's CheckSaberDamage accepts a depleted, still damageable
	// object unless it disintegrated. maglock_die leaves the lock in place.
	return gameLocal.GameVariant( ) == gameVariant_t::JK3MP && victim.IsType( jkxMaglock::Type );
}

static int ScaleNPCBladeJK3MP( const idActor &actor, int damage, int index ) {
	if ( damage <= 1 ) {
		return damage;
	}
	damage				  = SaberAttackDamageJK3MP( damage );
	const idDict *profile = ImpactHiltJK3( actor, index );
	if ( !profile ) {
		return Max( 0, damage );
	}
	const float scale = profile->GetFloat( ImpactGroup2JK3( *profile, index ) ? "damageScale2" : "damageScale", "1" );
	return Max( 0, int( idMath::Ceil( damage * scale ) ) );
}

#include "../mp/SaberTrace.inl"

bool SaberDamageForTrace( const heldBlade_t &sweep, contactPass_t &pass, saberTracePose_t &tracePose,
						  const idVec3 &start, const idVec3 &end, float multiplier, bool extrapolate,
						  const idVec3 &bladeAxis ) {
	idActor	   *owner	  = sweep.actor.GetEntity( );
	idVec3		direction = end - start;
	const float length	  = direction.Normalize( );
	if ( length == 0.0f || owner == NULL ) {
		return false;
	}
	if ( sweep.sweptMP && ( pass.guard.defender >= 0 || ( sweep.baseDamage == 1 && pass.victims.Num( ) ) ) ) {
		return false;
	}
	const float reach = extrapolate ? ( sweep.sweptMP ? 16.0f : length + 16.0f ) : length;
	++pass.sampleRays;
	trace_t		wall;
	const float radius = SaberTraceRadius( *owner, sweep.index );
	if ( radius > 0.0f ) {
		gameLocal.TraceBounds( owner, wall, start, start + direction * reach, idBounds( vec3_origin ).Expand( radius ),
							   MASK_SOLID, owner );
	} else {
		gameLocal.TracePoint( owner, wall, start, start + direction * reach, MASK_SOLID, owner );
	}
	bool		hitWorld = wall.fraction < 1.0f && wall.c.entityNum == ENTITYNUM_WORLD;
	const float distance = reach * wall.fraction;
	if ( distance <= 0.001f ) {
		return hitWorld;
	}
	arenaRay_t ray( sweep, pass, start, direction, length, reach );
	for ( int i = 0; i < pass.candidates.Num( ); ++i ) {
		const guardCandidate_t &candidate = pass.candidates[ i ];
		float					at;
		if ( !GuardHit( candidate, start, direction, radius, distance, at ) ) {
			continue;
		}
		hitWorld = false;
		if ( at / reach >= pass.guard.fraction ) {
			continue;
		}
		pass.guard = { start + direction * at, candidate.defender, at / reach, start, wall.endpos };
	}
	for ( int i = 0; pass.thrown && i < heldBlades.Num( ); ++i ) {
		const heldBlade_t &other = heldBlades[ i ];
		idActor			  *guard = other.actor.GetEntity( );
		if ( guard == NULL || guard == owner || SaberAllies( *guard, *owner ) ) {
			continue;
		}
		idVec3		cross;
		idVec3		nearest;
		const float	 physicalLength = Min( distance, length );
		const idVec3 physicalEnd	= start + direction * physicalLength;
		const float	 local	  = jkx::SaberClosestPoints( start, physicalEnd, other.base, other.tip, cross, nearest );
		const float	 fraction = local * physicalLength / reach;
		if ( ( cross - nearest ).LengthSqr( ) <= 4.0f && fraction < wall.fraction ) {
			hitWorld = false;
			if ( fraction >= pass.guard.fraction ) {
				continue;
			}
			pass.guard = { cross, i, fraction, start, wall.endpos };
		}
	}
	// Trace the separately bound hilt even when the actor's body bounds
	// miss the blade. Commit the nearest contact only after guard clipping.
	if ( !gameLocal.isMultiplayer && owner->GetGameTitle( ) == GAME_JK3 && sweep.baseDamage > 0 ) {
		for ( int i = 0; i < heldBlades.Num( ); ++i ) {
			const heldBlade_t &other  = heldBlades[ i ];
			idActor			  *target = other.actor.GetEntity( );
			if ( other.index != 0 || !target || target == owner || !target->IsType( jkxJedi::Type ) ||
				 SaberAllies( *target, *owner ) ) {
				continue;
			}
			jkxJedi *jedi = static_cast<jkxJedi *>( target );
			float	 fraction;
			if ( jedi->TraceBreakableHilt( start, wall.endpos, radius, fraction ) &&
				 fraction * wall.fraction < pass.hiltFraction ) {
				pass.breakableHilt = jedi;
				pass.hiltFraction  = fraction * wall.fraction;
			}
		}
	}
	idBounds bounds( start );
	bounds.AddPoint( wall.endpos );
	const bool hullOnly = gameLocal.GameVariant( ) == gameVariant_t::JK3MP && !pass.thrown && !SaberPosedJK3MP( );
	idEntity *nearby[ MAX_GENTITIES ];
	const int  count = gameLocal.EntitiesTouchingBounds(
		owner, bounds.Expand( Max( radius, 2.0f ) ),
		CONTENTS_BODY | CONTENTS_RENDERMODEL | CONTENTS_SOLID | CONTENTS_CORPSE, nearby, MAX_GENTITIES );
	if ( d_saberTracePose.GetBool( ) && owner->IsType( idPlayer::Type ) && sweep.baseDamage >= 1.0f ) {
		for ( int i = 0; i < heldBlades.Num( ); ++i ) {
			idActor *target = heldBlades[ i ].actor.GetEntity( );
			if ( !target || target == owner || target->health <= 0 || target->IsHidden( ) || !target->fl.takedamage ) {
				continue;
			}
			int found = 0;
			while ( found < count && nearby[ found ] != target ) {
				++found;
			}
			if ( found == count && tracePose.Bind( *target ) ) {
				saberBodyInterval_t contact;
				const int hit = tracePose.Trace( *target->GetRenderEntity( ), start, wall.endpos, radius, contact );
				gameLocal.Printf( "SABER_BOUNDS_SKIP t=%d target=%s posedHit=%d wall=%.6f\n", gameLocal.time,
								  target->GetName( ), hit, wall.fraction );
			}
		}
	}
	const int		firstVictim = pass.victims.Num( );
	const idEntity *mount = owner->IsInVehicle( ) ? owner->GetVehicleController( ).GetVehicle( ) : NULL;
	for ( int i = 0; i < count; ++i ) {
		idEntity *victim = nearby[ i ];
		// Academy's optional first pass removes CONTENTS_BODY from living
		// clients. Filter only this ray, leaving world physics linked.
		if ( pass.saberFirstMP && ( !( victim->GetPhysics( )->GetContents( ) & CONTENTS_BODY ) ||
									( victim->IsType( idPlayer::Type ) && victim->health > 0 ) ) ) {
			continue;
		}
		if ( victim == owner || victim == mount || victim->IsHidden( ) || !victim->fl.takedamage ) {
			continue;
		}
		if ( victim->health <= 0 && !victim->IsType( jkxNPC::Type ) && !victim->IsType( idPlayer::Type ) &&
			 !ArenaMaglock( *victim ) ) {
			continue;
		}
		// Outcast protects the player from an ally's accidental hit, but allows direct hits on allied NPCs.
		if ( gameLocal.isMultiplayer && victim->IsType( idPlayer::Type ) ) {
			const idPlayer *opponent = static_cast<idPlayer *>( victim );
			if ( opponent->spectating || opponent->GetInstance( ) != owner->GetInstance( ) ||
				 jkx::DuelIsolatedMP( *owner, *opponent ) ||
				 ( gameLocal.IsTeamGame( ) && opponent->team == owner->team &&
				   !gameLocal.serverInfo.GetBool( "si_teamDamage" ) ) ) {
				continue;
			}
		} else if ( victim->IsType( idActor::Type ) && owner->team == static_cast<idActor *>( victim )->team ) {
			if ( owner->team != TEAM_MARINE ||
				 ( victim->IsType( idPlayer::Type ) &&
				   ( !owner->IsType( idAI::Type ) || static_cast<idAI *>( owner )->GetEnemy( ) != victim ) ) ) {
				continue;
			}
		}
		if ( !victim->IsType( idActor::Type ) ) {
			if ( victim->IsType( jkxMaglock::Type ) ) {
				const idPhysics *physics = victim->GetPhysics( );
				const idMat3	 inverse = physics->GetAxis( ).Transpose( );
				const idVec3	 local	 = ( start - physics->GetOrigin( ) ) * inverse;
				float			 entry	 = 0.0f;
				const bool		 startsInside = physics->GetBounds( ).ContainsPoint( local );
				if ( ( startsInside || physics->GetBounds( ).RayIntersection( local, direction * inverse, entry ) ) &&
					 entry >= 0.0f && entry <= distance ) {
					hitWorld			 = false;
					const float fraction = entry / reach;
					const bool	endsInside =
						startsInside && physics->GetBounds( ).ContainsPoint( local + ( direction * inverse ) * reach );
					float amount;
					if ( sweep.sweptMP ) {
						amount = 1;
					} else {
						amount = SaberBoundsDamage( sweep.baseDamage * multiplier, reach, fraction, startsInside,
													endsInside );
					}
					ray.Add( *victim, amount, fraction, HitWeight( HL_NONE ), start + direction * entry, direction,
							 startsInside ? direction : -direction );
				}
			} else if ( victim == gameLocal.GetTraceEntity( wall ) ) {
				const char *model = victim->spawnArgs.GetString( "model" );
				const bool	brush = victim->spawnArgs.GetBool( "bmodel" ) ||
									( model[ 0 ] && !idStr::Icmp( model, victim->GetName( ) ) );
				const float amount =
					SaberBoundsDamage( sweep.baseDamage * multiplier, reach, wall.fraction, false, false, brush );
				ray.Add( *victim, amount, wall.fraction, HitWeight( HL_NONE ), wall.endpos, direction, -direction );
			}
			continue;
		}
		jkx::saberBodyInterval_t spans[ 32 ];
		++pass.actorTests;
		if ( hullOnly ) {
			// G_G2TraceCollide leaves the initial axis-aligned body hit
			// untouched when surface refinement is disabled.
			const idBounds body = victim->GetPhysics( )->GetAbsBounds( ).Expand( radius );
			float		   at	= 0.0f;
			if ( body.ContainsPoint( start ) ||
				 ( body.RayIntersection( start, direction, at ) && at >= 0.0f && at < distance ) ) {
				ray.Add( *victim, sweep.baseDamage, at / reach, HitWeight( HL_NONE ), start + direction * at, direction,
						 -direction );
			}
			continue;
		}
		const int n = radius > 0.0f && tracePose.Bind( *static_cast<idActor *>( victim ) )
						  ? tracePose.Trace( *victim->GetRenderEntity( ), start, wall.endpos, radius, spans[ 0 ],
											 d_saberTracePose.GetBool( ) && d_saberBattleLog.GetBool( ) &&
												 owner->IsType( idPlayer::Type ) && sweep.baseDamage >= 1.0f )
						  : jkx::TraceSaberBody( *victim, start, wall.endpos, spans, 32, NULL, radius );
		if ( d_saberBattleLog.GetBool( ) && owner->IsType( idPlayer::Type ) && sweep.baseDamage >= 1.0f &&
			 victim->GetRenderEntity( ) && victim->GetModelDefHandle( ) >= 0 ) {
			const renderEntity_t &pose		 = *victim->GetRenderEntity( );
			const idVec3		  localStart = ( start - pose.origin ) * pose.axis.Transpose( );
			const idVec3		  localEnd	 = ( wall.endpos - pose.origin ) * pose.axis.Transpose( );
			modelTrace_t		  hit;
			const bool			  front =
				gameRenderWorld->ModelTrace( hit, victim->GetModelDefHandle( ), start, wall.endpos, radius );
			const bool back =
				gameRenderWorld->ModelTrace( hit, victim->GetModelDefHandle( ), wall.endpos, start, radius );
			gameLocal.Printf(
				"SABER_PLAYER_RAY t=%d target=%s localStart=(%s) localEnd=(%s) bounds=%d front=%d back=%d spans=%d\n",
				gameLocal.time, victim->GetName( ), localStart.ToString( 2 ), localEnd.ToString( 2 ),
				int( pose.bounds.LineIntersection( localStart, localEnd ) ), int( front ), int( back ), n );
			if ( d_saberTracePose.GetBool( ) && pose.joints ) {
				gameLocal.Printf( "SABER_TRACE_POSE joints=%d radius=%.6f start=(%s) end=(%s)\n", pose.numJoints,
								  radius, localStart.ToString( 9 ), localEnd.ToString( 9 ) );
				for ( int joint = 0; joint < pose.numJoints; ++joint ) {
					gameLocal.Printf( "SABER_TRACE_JOINT %d %s\n", joint,
									  idStr::FloatArrayToString( pose.joints[ joint ].ToFloatPtr( ), 12, 12 ) );
				}
				if ( tracePose.snapshot && n == 1 ) {
					gameLocal.Printf( "SABER_RADIUS_INTERVAL enter=%.6f exit=%.6f\n", spans[ 0 ].enter,
									  spans[ 0 ].exit );
				}
			}
		}
		float depth = 0.0f;
		if ( !gameLocal.isMultiplayer ) {
			depth = jkx::TraceDepthSP( spans, n );
		} else {
			for ( int j = 0; j < n; ++j ) {
				depth += spans[ j ].exit - spans[ j ].enter;
			}
		}
		if ( depth > 0.0f ) {
			hitWorld			 = false;
			float	   damage	 = sweep.baseDamage * multiplier;
			idActor	  &target	 = *static_cast<idActor *>( victim );
			const bool enemyTeam = ( owner->team == TEAM_MARINE && target.team == TEAM_STROGG ) ||
								   ( owner->team == TEAM_STROGG && target.team == TEAM_MARINE );
			// Raven deliberately raises weak cuts against ordinary hostile troops
			// before multiplying by the distance inside the body.
			if ( damage < 10.0f && enemyTeam && !target.IsType( idPlayer::Type ) && !jkx::HasEquippedSaber( target ) &&
				 idStr::Icmp( target.spawnArgs.GetString( "npc_class", target.GetEntityDefName( ) ), "galak_mech" ) ) {
				damage = 10.0f;
			}
			if ( pass.thrown && d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_FLIGHT_DEPTH t=%d owner=%s victim=%s depth=%.6f rate=%.6f\n", gameLocal.time,
								  owner->GetName( ), target.GetName( ), depth, damage );
			}
			const saberBodyInterval_t &first = spans[ 0 ];
			const idVec3			   surfacePoint = start + direction * first.surfaceDistance;
			const hitWeight_t		   weight		= HumanoidHitWeight( target, first.surface, surfacePoint, true );
			const bool				   cut =
				!gameLocal.isMultiplayer && jkxSeveredLimb::CanSever( target, weight.location, surfacePoint, direction,
																	  bladeAxis, g_saberRealisticCombat.GetBool( ) );
			if ( d_saberBattleLog.GetBool( ) && sweep.baseDamage > 0.0f ) {
				if ( cut ) {
					gameLocal.Printf( "SABER_CUT_CONTACT t=%d victim=%s loc=%d\n", gameLocal.time, victim->GetName( ),
									  int( weight.location ) );
				}
				gameLocal.Printf( "SABER_HIT_LOCATION t=%d victim=%s surface=%s fraction=%.2f quarters=%d crossed=%d "
								  "normal=(%s) sweep=(%s)\n",
								  gameLocal.time, victim->GetName( ), first.surface ? first.surface : "",
								  weight.healthFraction, weight.damageQuarters,
								  int( first.surfaceDistance <= first.exit ), first.normal.ToString( 3 ),
								  direction.ToString( 3 ) );
			}
			const bool	  crossedSurface  = first.surfaceDistance <= first.exit;
			const idVec3 &damageDirection = crossedSurface ? first.normal : direction;
			float		  amount		  = idMath::Ceil( depth * damage );
			if ( !gameLocal.isMultiplayer && amount <= 0.0f ) {
				continue;
			}
			ray.Add( *victim, amount, first.enter / reach, weight, start + direction * first.ContactDistance( ),
					 damageDirection, crossedSurface ? first.normal : -direction, cut );
		}
	}
	if ( !gameLocal.isMultiplayer ) {
		jkx::SortTraceContactsSP( pass.victims, firstVictim );
	}
	hitWorld = ray.Finish( hitWorld );
	if ( hitWorld && !pass.wallHit ) {
		pass.wallHit   = true;
		pass.wallPoint = wall.endpos;
	}
	return hitWorld;
}

idVec3 SaberSweepDirection( const idVec3 &start, const idVec3 &end, float fraction ) {
	const idAngles from = start.ToAngles( );
	return ( from + ( end.ToAngles( ) - from ).Normalize180( ) * fraction ).ToForward( );
}

idVec3 SampleMovingBlade( const heldBlade_t &sweep, contactPass_t &pass, saberTracePose_t &tracePose, idVec3 before,
						  idVec3 after, float oldLength, float length, const idVec3 &oldTip, bool useArc ) {
	bool hitWorld = SaberDamageForTrace( sweep, pass, tracePose, sweep.previousBase, sweep.base, 1.0f, true, after );
	const idVec3 baseDiff = sweep.base - sweep.previousBase;
	idVec3		 baseNew  = sweep.base;
	idVec3		 endNew	  = sweep.tip;
	if ( pass.guard.fraction < 1.0f ) {
		baseNew	  = sweep.previousBase + baseDiff * pass.guard.fraction;
		after	  = SaberSweepDirection( before, after, pass.guard.fraction );
		endNew	  = baseNew + after * length;
	}
	const float	   cosine = before * after;
	const float	   dirInc	= useArc && idMath::Fabs( cosine ) < 0.67f ? 0.33f / ( 1.0f - cosine ) : 1.0f;
	const idAngles from	 = before.ToAngles( );
	const idAngles delta = ( after.ToAngles( ) - from ).Normalize180( );
	idVec3		   previous = sweep.previousBase;
	float		   step		= 8.0f;
	bool		   extrapolate = true;
	for ( float t = dirInc;; t += dirInc ) {
		const float	 fraction = Min( t, 1.0f );
		const idVec3 base	  = sweep.previousBase + ( baseNew - sweep.previousBase ) * fraction;
		idVec3		 axis	  = fraction == 1.0f ? after : ( from + delta * fraction ).ToForward( );
		for ( step = 8.0f; sweep.sweptMP ? step <= length : step < Min( length, oldLength );
			  step += sweep.sweptMP ? 8.0f : 12.0f ) {
			hitWorld = SaberDamageForTrace( sweep, pass, tracePose, previous + before * step, base + axis * step, 1.0f,
											SaberExtrapolateMP( sweep.sweptMP, step, length, extrapolate ), axis ) ||
					   hitWorld;
			if ( pass.guard.fraction < 1.0f ) {
				// Outcast saves this tip before shortening the direction for the next radial sample.
				baseNew	  = sweep.previousBase + baseDiff * pass.guard.fraction;
				endNew	  = baseNew + axis * length;
				axis	  = SaberSweepDirection( before, axis, pass.guard.fraction );
			}
			if ( hitWorld ) {
				break;
			}
		}
		if ( hitWorld || pass.guard.fraction < 1.0f || fraction == 1.0f ) {
			break;
		}
		before	 = axis;
		previous = base;
	}
	if ( sweep.sweptMP ) {
		return endNew;
	}
	const float tipDmgMod =
		!gameLocal.isMultiplayer
			? jkx::TraceTipDamageSP( step, length, oldLength )
			: idMath::ClampFloat( 0.0f, 1.0f, 1.0f - ( step - ( length + oldLength ) * 0.5f ) / 8.0f );
	if ( pass.guard.fraction < 1.0f && d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_SWEEP_INTERCEPT t=%d actor=%s fraction=%.4f tipOffset=%.3f\n", gameLocal.time,
						  sweep.actor.GetEntity( )->GetName( ), pass.guard.fraction, ( sweep.tip - endNew ).Length( ) );
	}
	SaberDamageForTrace( sweep, pass, tracePose, oldTip, endNew, tipDmgMod, false, after );
	return endNew;
}

// WP_SaberDamageTrace checks the previous hilt against living enemy hulls.
static idActor *FindHiltShove( idActor &owner, const idVec3 &oldBase, idVec3 &velocityChange ) {
	const idVec3 origin = OutcastActorOrigin( owner );
	const float	 reach	= ( oldBase - origin ).Length( );
	if ( reach <= 0.0f || owner.health <= 0 || InCinematicSaberAnim( owner ) ||
		 jkxSaberMoveController::IsPaired( &owner ) ) {
		return NULL;
	}
	trace_t trace;
	gameLocal.TracePoint( &owner, trace, origin, oldBase, MASK_SHOT_BOUNDINGBOX, &owner );
	idEntity *entity = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	if ( entity == NULL || !entity->IsType( idActor::Type ) ) {
		return NULL;
	}
	idActor &target = *static_cast<idActor *>( entity );
	if ( target.health <= 0 || target.team == owner.team || InCinematicSaberAnim( target ) ||
		 jkxSaberMoveController::IsPaired( &target ) || target.spawnArgs.GetString( "message" )[ 0 ] ||
		 target.spawnArgs.GetString( "def_security_key" )[ 0 ] ||
		 jk2::InKnockdown( *target.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return NULL;
	}
	if ( target.IsType( idPlayer::Type ) &&
		 idStr::Icmp( owner.spawnArgs.GetString( "npc_class", owner.GetEntityDefName( ) ), "desann" ) != 0 ) {
		if ( d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_HILT_PLAYER_GUARD t=%d owner=%s target=%s fraction=%.4f\n", gameLocal.time,
							  owner.GetName( ), target.GetName( ), trace.fraction );
		}
		return NULL;
	}
	idVec3		direction = trace.endpos - origin;
	const float distance  = direction.Normalize( );
	direction.z			  = 0.0f;
	velocityChange		  = direction * ( 200.0f * ( reach - distance ) / reach );
	return &target;
}

void TraceSaberDamage( const heldBlade_t &sweep, contactPass_t &pass, bool inFlight = false,
					   bool arenaContacts = false ) {
	pass.flightClashMP = false;
	pass.breakableHilt = NULL;
	pass.hiltFraction  = 1.0f;
	pass.wallHit   = sweep.hitWall;
	pass.wallPoint = sweep.tip;
	pass.candidates.Clear( );
	pass.bounce			= false;
	pass.bodyParry		= LS_NONE;
	pass.bladeParry		= LS_NONE;
	pass.thrown			= inFlight;
	pass.sampleRays		= 0;
	pass.actorTests		= 0;
	pass.hiltObstructed = false;
	pass.guard.defender = -1;
	pass.guard.fraction = 1.0f;
	pass.broken			= false;
	pass.blocked		= false;
	if ( !sweep.due || sweep.actor.GetEntity( ) == NULL ) {
		return;
	}
	idVec3		before	  = sweep.previousTip - sweep.previousBase;
	idVec3		after	  = sweep.tip - sweep.base;
	const float oldLength = before.Normalize( );
	const float length	  = after.Normalize( );
	if ( length <= 1.0f || oldLength == 0.0f ) {
		return;
	}
	idActor *owner = sweep.actor.GetEntity( );
	if ( jkx::LostSuperBreakSP( *owner ) ) {
		return;
	}
	trace_t	 clearance;
	// WP_SaberDamageTrace clips individual blade rays. A covered wrist does not cancel the pass.
	if ( !inFlight && d_saberBattleLog.GetBool( ) ) {
		pass.hiltObstructed = jkx::SaberWristObstructed( *owner, sweep.base, clearance );
	}
	if ( !inFlight && ( !sweep.sweptMP || sweep.baseDamage > 1 ) ) {
		CollectHeldGuards( sweep, pass, arenaContacts );
	}
	// Outcast WP_SaberDamageTrace traces the base, then samples moving
	// points along the blade at 8, 20, 32... units, and finally the tip.
	// WP_SaberDamageTrace constructs both tip positions at the current blade length.
	const idVec3 oldTip = sweep.previousBase + before * length;
	saberTracePose_t tracePose;
	if ( !inFlight && gameLocal.GameVariant( ) == gameVariant_t::JK3MP && sweep.hasSaberMotion ) {
		const int interpolate = gameLocal.serverInfo.GetInt( d_saberInterpolate.GetName( ) );
		if ( interpolate ) {
			TraceInterpolatedBladeJK3MP( sweep, pass, tracePose, before, after, interpolate );
			return;
		}
	}
	if ( gameLocal.isMultiplayer && !inFlight && !sweep.sweptMP ) {
		// CheckSaberDamage traces the current blade first. Only a missed
		// attack can interpolate. An idle sample has spent its deadline.
		SaberDamageForTrace( sweep, pass, tracePose, sweep.base, sweep.tip, 1.0f, false, after );
		if ( gameLocal.GameVariant( ) == gameVariant_t::JK2MP && g_saberInterpolate.GetBool( ) &&
			 sweep.hasSaberMotion && sweep.baseDamage > 5 && !pass.victims.Num( ) && pass.guard.defender < 0 ) {
			TraceMissedBladeMP( sweep, pass, tracePose, after );
		}
		return;
	}
	if ( sweep.base.Compare( sweep.previousBase, 0.0001f ) && sweep.tip.Compare( oldTip, 0.0001f ) ) {
		SaberDamageForTrace( sweep, pass, tracePose, sweep.base, sweep.tip, 4.0f, false, after );
		return;
	}
	SampleMovingBlade( sweep, pass, tracePose, before, after, oldLength, length, oldTip, sweep.useArc );
}

static victimContact_t *FirstBodyContact( contactPass_t &pass ) {
	victimContact_t *first = NULL;
	for ( int i = 0; i < pass.victims.Num( ); ++i ) {
		victimContact_t &hit = pass.victims[ i ];
		if ( ( pass.guard.defender < 0 || hit.fraction < pass.guard.fraction ) &&
			 ( !first || hit.fraction < first->fraction ) ) {
			first = &hit;
		}
	}
	return first;
}

static bool UncappedSaberPoseJK3SP( idActor &actor ) {
	const char *pose = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	return pose && ( !idStr::Icmp( pose, "BOTH_STABDOWN" ) || !idStr::Icmp( pose, "BOTH_STABDOWN_STAFF" ) ||
					 !idStr::Icmp( pose, "BOTH_STABDOWN_DUAL" ) ||
					 ( ForceSuperBreakJK3( pose ) && !idStr::Icmp( pose + idStr::Length( pose ) - 2, "_W" ) ) );
}

// JK2MP accepts one trace result. Keep the native posed sweep, but do not
// multiply MP damage by the number or depth of the intersecting samples.
void PrepareSaberDamage( const heldBlade_t &sweep, contactPass_t &pass ) {
	idActor *owner = sweep.actor.GetEntity( );
	if ( owner == NULL || SaberPassiveJK3( *owner, sweep.index ) ) {
		return;
	}
	if ( gameLocal.isMultiplayer && !pass.thrown ) {
		PrepareDuelDamage( *owner, sweep, pass );
		return;
	}
	const bool academy	= !gameLocal.isMultiplayer && owner->GetGameTitle( ) == GAME_JK3;
	const bool finisher = academy && UncappedSaberPoseJK3SP( *owner );
	for ( int i = 0; i < pass.victims.Num( ); ++i ) {
		victimContact_t		  &sample = pass.victims[ i ];
		idEntity			  *victim = sample.entity.GetEntity( );
		sample.damage				  = -1.0f;
		const bool duelPartner = gameLocal.isMultiplayer && victim && victim->IsType( idPlayer::Type ) &&
								 sweep.controller && sweep.controller->PairedWith( *static_cast<idPlayer *>( victim ) );
		if ( victim == NULL ||
			 !SaberDamageBeforeGuard( sample.fraction, pass.guard.fraction, pass.blocked || !gameLocal.isMultiplayer,
									  pass.broken, duelPartner ) ) {
			continue;
		}
		if ( idStr::Icmp( victim->spawnArgs.GetString( "source_class" ), "misc_maglock" ) == 0 ) {
			// WP_SaberApplyDamage checks the lock face even if the sweep touched its protruding bounds.
			const idVec3 &end	= victim->GetPhysics( )->GetOrigin( );
			idVec3		  start = sweep.damageOrigin;
			start.z				= end.z;
			trace_t trace;
			gameLocal.TracePoint( owner, trace, start, end, MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE, owner );
			if ( gameLocal.GetTraceEntity( trace ) != victim ) {
				continue;
			}
		}
		const bool player = victim->IsType( idPlayer::Type );
		const bool armed  = jkx::HasEquippedSaber( *victim );
		float amount = sample.total;
		if ( amount > 0.0f && !finisher ) {
			const bool npc		 = academy && victim->IsType( jkxNPC::Type );
			const bool wampa	 = npc && ForceClass( *victim, "wampa" );
			const bool reborn	 = npc && ForceClass( *victim, "reborn" );
			const bool realistic = g_saberRealisticCombat.GetBool( );
			// A captive can cut free of the Wampa without the normal attack clamps.
			if ( !wampa || static_cast<jkxNPC *>( victim )->HeldVictimJK3( ) != owner ) {
				if ( !realistic && ( armed || reborn || wampa ) ) {
					const float cap = sample.location > 0.0f ? 50.0f * sample.location : 33.0f;
					amount			= Min( amount * sample.modifier, cap * sweep.baseDamage );
				}
				amount = idMath::ClampFloat( armed ? 5.0f : 25.0f, armed && player ? 50.0f : 100.0f, amount );
			}
			if ( academy && !realistic && g_saberDamageCapping.GetBool( ) && ( player || npc ) ) {
				const idEntity &opponent = player ? *owner : *victim;
				const bool		boss	 = ForceClass( opponent, "shadowtrooper" ) ||
										   opponent.spawnArgs.GetBool( "boss_character" ) ||
										   ( player && opponent.spawnArgs.GetBool( "subboss_character" ) );
				amount = SaberDamageCapJK3SP( amount, idMath::ClampInt( 0, 3, g_skill.GetInteger( ) ), player,
											  owner->IsType( jkxNPC::Type ), boss,
											  armed || reborn || ForceClass( *victim, "jedi" ) );
			}
		}
		if ( player && amount > 0.0f && d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_PLAYER_PASS t=%d attacker=%s armed=%d incoming=%.0f\n", gameLocal.time,
							  owner->GetName( ), int( armed ), idMath::Ceil( amount ) );
		}
		sample.damage = amount;
	}
}

// WP_SaberClearDamageForEntNum removes only the parrying victim from this damage pass.
void ClearDamageForEnt( contactPass_t &pass, idActor &attacker, idActor &defender, int index ) {
	if ( g_saberRealisticCombat.GetInteger( ) > 1 ) {
		return;
	}
	for ( int i = 0; i < pass.victims.Num( ); ++i ) {
		const victimContact_t &hit = pass.victims[ i ];
		if ( hit.entity.GetEntity( ) == &defender ) {
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_CLEAR_DAMAGE t=%d attacker=%s victim=%s body=%.4f guard=%.4f total=%.2f\n",
								  gameLocal.time, attacker.GetName( ), defender.GetName( ), hit.fraction,
								  pass.guard.fraction, hit.total );
			}
			SaberParryImpulseJK3( attacker, index, defender, hit.point, hit.total );
			pass.victims.RemoveIndex( i );
			return;
		}
	}
}

static bool SaberBladeEffects( const heldBlade_t &sweep, const idActor &owner ) {
	if ( sweep.index % 8 == 0 ||
		 GameVariant( owner.GetGameTitle( ), gameLocal.isMultiplayer ) != gameVariant_t::JK3SP ) {
		return true;
	}
	const char *type = EquippedSaberType( owner, sweep.index >= 8 );
	return SaberBladeEffectsJK3( sweep.index, !idStr::Icmp( type, "SABER_BROAD" ) ||
												  !idStr::Icmp( type, "SABER_SAI" ) ||
												  !idStr::Icmp( type, "SABER_CLAW" ) );
}

static bool ClashFlashSP( const idActor &owner, int index ) {
	const idDict *profile = SaberMediaProfile( owner, index );
	return !profile || !profile->GetBool( ImpactGroup2JK3( *profile, index ) ? "noClashFlare2" : "noClashFlare" );
}

// CG_SaberDoWeaponHitMarks. Native overlays follow the posed MD5 surface,
// with the mark material itself owning the fade and lifetime.
static void SaberProfileMarkSP( idEntity *target, const char *shader, const idVec3 &point, const idVec3 &direction,
								float minimum, float scale ) {
	if ( !target || !*shader || !target->GetRenderEntity( )->hModel || direction.LengthSqr( ) < 0.0001f ) {
		return;
	}
	const idMaterial *mark = declManager->FindMaterial( shader, false );
	if ( mark && !mark->TestMaterialFlag( MF_DEFAULTED ) ) {
		const float size = jk2::RandomFloat( gameLocal.random, minimum, 3.0f ) * scale;
		target->ProjectOverlay( point, direction.ToNormal( ), size, shader );
	}
}

static void SaberHitMarksSP( idActor &owner, idEntity &victim, int index, const victimContact_t &sample, float scale ) {
	const idDict *profile = SaberMediaProfile( owner, index );
	if ( owner.GetGameTitle( ) != GAME_JK3 || !g_decals.GetBool( ) || !victim.IsType( idActor::Type ) ) {
		return;
	}
	const bool	second = profile && ImpactGroup2JK3( *profile, index );
	const char *shader = profile ? profile->GetString( second ? "g2MarksShader2" : "g2MarksShader" ) : "";
	SaberProfileMarkSP( &victim, *shader ? shader : "gfx/damage/saberglowmark", sample.point, sample.direction, 2.0f,
						scale );
	const char *mark = profile ? profile->GetString( second ? "g2WeaponMarkShader2" : "g2WeaponMarkShader" ) : "";
	if ( *mark ) {
		idAnimatedEntity *hilt = NULL;
		if ( owner.IsType( jkxJedi::Type ) ) {
			hilt = static_cast<jkxJedi &>( owner ).SaberMarkHilt( index );
		} else if ( owner.IsType( idPlayer::Type ) ) {
			rvWeapon *weapon = static_cast<idPlayer &>( owner ).weapon;
			if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
				hilt = static_cast<jkxWeaponSaber *>( weapon )->SaberMarkHilt( index );
			}
		}
		SaberProfileMarkSP( hilt, mark, sample.point, -sample.direction, 1.0f, scale );
	}
}

static void ArenaSaberEvent( idActor &actor, int flag ) {
	if ( gameLocal.isMultiplayer && actor.IsType( jkxNPC::Type ) ) {
		actor.spawnArgs.SetInt( "saberEventFlags", actor.spawnArgs.GetInt( "saberEventFlags" ) | flag );
	}
}

void ApplySaberDamage( const heldBlade_t &sweep, const contactPass_t &pass ) {
	idActor *owner = sweep.actor.GetEntity( );
	if ( !owner ) {
		return;
	}
	if ( pass.breakableHilt.GetEntity( ) && pass.hiltFraction <= pass.guard.fraction ) {
		const idDict *profile = ActorHiltJK3( *owner, sweep.index >= 8 );
		pass.breakableHilt.GetEntity( )->ReplaceBrokenSaber(
			profile && !idStr::Icmp( profile->GetString( "saberType" ), "SABER_SITH_SWORD" ) );
	}
	for ( int i = 0; i < pass.victims.Num( ); ++i ) {
		const victimContact_t &sample = pass.victims[ i ];
		idEntity			  *victim = sample.entity.GetEntity( );
		if ( !victim || sample.damage < 0.0f ) {
			continue;
		}
		const float amount = sample.damage;
		const bool	player = victim->IsType( idPlayer::Type );
		if ( player && sweep.sweptMP && d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_PLAYER_PASS t=%d attacker=%s armed=%d incoming=%d move=%d style=%d trace=%.0f\n",
							  gameLocal.time, owner->GetName( ), int( jkx::HasEquippedSaber( *victim ) ), int( amount ),
							  int( sweep.move ), sweep.style, sweep.baseDamage );
		}
		trace_t hit	 = { };
		hit.c.point	 = sample.point;
		hit.c.normal	   = sample.normal;
		// Raven WP_SaberDamageEffects suppresses extra sparks, never the damage.
		if ( owner->IsType( jkxMultiplayerPlayer::Type ) ) {
			if ( amount > 0 ) {
				const idVec3 normal = owner->GetGameTitle( ) == GAME_JK3 ? -sample.direction : sample.normal;
				static_cast<jkxMultiplayerPlayer *>( owner )->SaberHitMP( *victim, sample.point, normal,
																		  int( amount ) );
			}
		} else if ( !gameLocal.isMultiplayer && !jkx::SuppressSaberEffectsSP( *owner ) &&
					( pass.thrown || SaberBladeEffects( sweep, *owner ) ) ) {
			const char *effect = SaberFleshContact( *victim, NULL ) ? "hitPersonEffect" : "hitOtherEffect";
			if ( !SaberProfileEffect( *owner, sweep.index, effect, sample.point, sample.normal ) ) {
				jkx::PlaySaberEntitySparks( hit, *victim, sample.direction );
			}
		}
		if ( amount <= 0.0f ) {
			continue;
		}
		// WP_SaberApplyDamage flashes at the contact point on damageable scenery.
		if ( !gameLocal.isMultiplayer && !victim->IsType( idActor::Type ) && victim->fl.takedamage &&
			 ClashFlashSP( *owner, sweep.index ) ) {
			jkx::BladeClashEffect( sample.point );
		}
		const bool	mild   = sweep.readyNoKill ||
							 ( sweep.baseDamage <= 1.0f &&
							   ( player || jkx::HasEquippedSaber( *victim ) ||
								 !idStr::Icmp( victim->spawnArgs.GetString( "npc_class", victim->GetEntityDefName( ) ),
											   "galak_mech" ) ) );
		const char *damage = sweep.cinematicSaber || ( mild && !g_saberRealisticCombat.GetBool( ) )
								 ? "damage_saber_contact"
								 : jkx::SaberStyleDamageDef( sweep.power );
		// Native scenery consumes the computed amount only with a scaled damage definition.
		if ( !victim->IsType( idActor::Type ) ) {
			damage = "damage_saber_brush";
		}
		const idDict *def	  = gameLocal.FindEntityDefDict( damage, false );
		const float	  nominal = def == NULL ? 0.0f : def->GetFloat( "damage" );
		if ( nominal <= 0.0f ) {
			continue;
		}
		if ( owner->IsType( idPlayer::Type ) ) {
			owner->spawnArgs.SetInt( sample.attackCounter, owner->spawnArgs.GetInt( sample.attackCounter ) + 1 );
		}
		jkxSeveredLimb::pose_t cutPose;
		const int before = victim->health;
		if ( !gameLocal.isMultiplayer && sample.damageLocation != HL_NONE && victim->IsType( idActor::Type ) ) {
			jkxSeveredLimb::Capture( *static_cast<idActor *>( victim ), cutPose, sample.severable );
		}
		if ( owner->IsType( jkxJedi::Type ) ) {
			jkxJedi *duelist = static_cast<jkxJedi *>( owner );
			duelist->RecordSaberEvent( duelist->GetEnemy( ) == victim ? jk2::SEF_HITENEMY : jk2::SEF_HITOBJECT );
		}
		if ( gameLocal.isMultiplayer && owner->IsType( jkxNPC::Type ) ) {
			ArenaSaberEvent( *owner, static_cast<jkxNPC *>( owner )->GetEnemy( ) == victim ? jk2::SEF_HITENEMY
																						   : jk2::SEF_HITOBJECT );
		}
		const float incoming = SaberIncomingJK3( *owner, sweep.index, amount );
		if ( incoming <= 0 ) {
			continue;
		}
		jkx::saberImpact_t impact( *owner, sweep.index, *victim, sample.impulseFlagsMP );
		const int		   quarters = gameLocal.isMultiplayer ? 4 : HitWeight( sample.damageLocation ).damageQuarters;
		if ( player ) {
			static_cast<idPlayer *>( victim )->DamageAtContact(
				owner, owner, sample.direction, damage, jkx::SaberDamageScale( incoming, nominal, true ), INVALID_JOINT,
				&sample.point, quarters, sample.damageLocation );
		} else {
			if ( !gameLocal.isMultiplayer && victim->GetGameTitle( ) != jkx::TITLE_UNSET &&
				 victim->IsType( jkxNPC::Type ) ) {
				static_cast<jkxNPC *>( victim )->SaberDamage( *owner, sample.direction, damage,
															  jkx::SaberDamageScale( incoming, nominal, false ),
															  sample.damageJoint, sample.damageLocation );
			} else {
				const float healthDamage = idMath::Ceil( incoming * ( 0.25f * quarters ) );
				const float scale		 = jkx::SaberDamageScale( healthDamage, nominal, false );
				if ( !gameLocal.isMultiplayer && victim->GetGameTitle( ) == jkx::GAME_JK3 &&
					 victim->IsType( jkxMount::Type ) ) {
					// WP_SaberApplyDamage supplies a separate inflictor for a thrown saber.
					static_cast<jkxMount *>( victim )->SaberDamageJK3( *owner, sample.direction, damage, scale,
																	   sample.damageJoint, pass.thrown );
				} else {
					victim->Damage( owner, owner, sample.direction, damage, scale, sample.damageJoint );
				}
			}
			if ( d_saberBattleLog.GetBool( ) && victim->IsType( idActor::Type ) ) {
				gameLocal.Printf(
					"SABER_BODY_DAMAGE t=%d victim=%s incoming=%.0f location=%d quarters=%d health=%d->%d\n",
					gameLocal.time, victim->GetName( ), incoming, int( sample.damageLocation ), quarters, before,
					victim->health );
			}
		}
		if ( !gameLocal.isMultiplayer ) {
			SaberHitMarksSP( *owner, *victim, sweep.index, sample, before > 0 && victim->health <= 0 ? 3.0f : 1.0f );
		}
		if ( gameLocal.isMultiplayer && player && sample.canSeverMP && before > 0 && victim->health <= 0 ) {
			const idVec3 motion = sweep.base - sweep.previousBase;
			jkxSeveredLimb::CheckForDismembermentMP( *static_cast<idPlayer *>( victim ), sample.damageLocation,
													 sample.point, before - victim->health,
													 sweep.hasSaberMotion ? &motion : NULL );
		}
		const bool locationReady =
			!gameLocal.isMultiplayer && victim->IsType( idActor::Type ) &&
			jkxSeveredLimb::RecordLocationDamage( *static_cast<idActor *>( victim ), sample.damageLocation,
												  before - victim->health, g_saberRealisticCombat.GetBool( ) );
		if ( locationReady && cutPose.joints.Num( ) && victim->health <= 0 &&
			 SaberCanSeverJK3( *owner, sweep.index ) ) {
			jkxSeveredLimb::Detach( *static_cast<idActor *>( victim ), cutPose, sample.damageLocation, sample.point );
		}
		if ( developer.GetBool( ) && before != victim->health ) {
			gameLocal.Printf(
				"JKX_DUELIST_HIT %s %s %d t=%d damage=%d power=%d point=%s fraction=%.4f total=%.2f move=%d\n",
				owner->GetName( ), victim->GetName( ), victim->health, gameLocal.time, before - victim->health,
				sweep.power, sample.point.ToString( 1 ), sample.fraction, sample.total, sweep.move );
		}
	}
}
}

// WP_RunSaber aims long throws from the posed eyes and close returns from the hand.
idVec3 jkx::ThrownAimPoint( idActor &actor, const idVec3 &hand, const idVec3 &forward, float distance ) {
	idVec3	   origin = hand;
	const bool posed  = distance >= 100.0f && jk2::ActorSightPose( actor, origin, NULL, false );
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_THROW_AIM t=%d actor=%s range=%.3f posed=%d eyeOffset=%.3f handOffset=%.3f\n",
						  gameLocal.time, actor.GetName( ), distance, int( posed ),
						  ( origin - actor.GetEyePosition( ) ).Length( ), ( origin - hand ).Length( ) );
	}
	return origin + forward * distance;
}

bool jkx::SpinningReturnSP( const idActor &owner ) {
	if ( owner.GetGameTitle( ) != GAME_JK3 ) {
		return false;
	}
	const idDict *profile =
		SaberDefinition( owner.spawnArgs.GetString( owner.IsType( idPlayer::Type ) ? "sab_primary" : "saber" ) );
	return profile && profile->GetBool( "returnDamage" );
}

bool jkx::HandleHiltImpact( idActor &owner, const trace_t &trace, const idVec3 &direction, bool lit ) {
	idEntity *target = gameLocal.GetTraceEntity( trace );
	if ( target == NULL || !target->fl.takedamage || target->health <= 0 || !target->spawnArgs.GetBool( "breakable" ) ||
		 !jkx::BreakFlightBrushSP( owner.GetGameTitle( ) == jkx::GAME_JK3, target->spawnArgs.GetInt( "q3_spawnflags" ),
								   jkx::BreakableAttacker( *target, &owner ) ) ) {
		if ( owner.IsType( idPlayer::Type ) ) {
			const jkx::alertLevel_t level = lit ? jkx::alertLevel_t::DISCOVERED : jkx::alertLevel_t::SUSPICIOUS;
			jkx::AddAlertEvent( owner, trace.endpos, 128.0f, level, jkx::alertType_t::SOUND );
			jkx::AddAlertEvent( owner, trace.endpos, 256.0f, level, jkx::alertType_t::SIGHT, false,
								lit ? 50.0f : 0.0f );
		}
		return false;
	}
	const int before = target->health;
	const int amount = before > 50 && !target->spawnArgs.GetBool( "breakable_glass" ) ? 20 : 2 * before;
	target->Damage( &owner, &owner, direction, "damage_saber_brush", amount, INVALID_JOINT );
	jkx::PlaySaberEntitySparks( trace, *target, direction );
	if ( owner.IsType( idPlayer::Type ) ) {
		jkx::AddAlertEvent( owner, trace.endpos, 256.0f, jkx::alertLevel_t::DISCOVERED, jkx::alertType_t::SOUND );
		jkx::AddAlertEvent( owner, trace.endpos, 512.0f, jkx::alertLevel_t::DISCOVERED, jkx::alertType_t::SIGHT, false,
							50.0f );
	}
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "SABER_HILT_BRUSH t=%d owner=%s target=%s damage=%d health=%d before=%d\n", gameLocal.time,
						  owner.GetName( ), target->GetName( ), amount, target->health, before );
	}
	return true;
}

void jkxSaberMoveController::ResetBladeSample( int bladeIndex ) {
	bladeHistory_t &history = histories[ bladeIndex ];
	history.guard.Unlink( );
	history.frame = -1;
	history.time  = -1;
}

void jkxSaberMoveController::ClearBladeHistory( ) {
	for ( int i = 0; i < 16; ++i ) {
		ResetBladeSample( i );
	}
}

bool jkxSaberMoveController::SubmitThrow( idActor &actor, const idVec3 &hilt, const idVec3 &base, const idVec3 &tip,
										  const idVec3 &oldBase, const idVec3 &oldTip, bool previous, bool returning,
										  int index ) {
	if ( gameLocal.isClient || gameLocal.isMultiplayer || !gameLocal.isNewFrame ) {
		return false;
	}
	histories[ index ].guard.Unlink( );
	if ( flightPoseFrame != gameLocal.framenum ) {
		flightPoses.SetNum( 0 );
		flightPoseFrame = gameLocal.framenum;
	}
	// One flying hilt owns one missile query, even when several of
	// its active segments can intercept a missile in the same frame.
	if ( !flightPoses.Num( ) || flightPoses[ flightPoses.Num( ) - 1 ].owner.GetEntity( ) != &actor ) {
		flightPose_t &entry = flightPoses.Alloc( );
		entry.owner			= &actor;
		entry.hilt			= hilt;
		entry.returning		= returning;
		entry.count			= 0;
	}
	flightPose_t &pose = flightPoses[ flightPoses.Num( ) - 1 ];
	if ( pose.count < 8 && !tip.Compare( base, 0.001f ) ) {
		pose.base[ pose.count ]	 = base;
		pose.tip[ pose.count++ ] = tip;
	}
	if ( !previous || histories[ index ].time < 0 ||
		 ( base - oldBase ).LengthSqr( ) > Square( jkx::SABER_MAX_POSE_STEP ) ) {
		histories[ index ].time = gameLocal.time;
		jkx::RecordTraceSP( actor );
		return true;
	}
	if ( !jkx::TraceDueSP( actor, histories[ index ].time ) ) {
		return false;
	}
	if ( thrownFrame != gameLocal.framenum ) {
		thrownBlades.SetNum( 0 );
		thrownFrame = gameLocal.framenum;
	}
	heldBlade_t &blade	= thrownBlades.Alloc( );
	blade.returning		= returning;
	blade.index			= index;
	blade.hitWall		= false;
	blade.attackMP		= false;
	blade.travelMP		= 0;
	jkx::RecordTraceSP( actor );
	blade.sweptMP		= false;
	blade.hasSaberMotion = false;
	blade.controller	= this;
	blade.actor			= &actor;
	blade.damageOrigin	= hilt;
	blade.previousBase	= oldBase;
	blade.previousTip	= oldTip;
	blade.base			= base;
	blade.tip			= tip;
	blade.move			= LS_READY;
	blade.posePower		= 2;
	blade.power			= 2;
	blade.canGuard		= false;
	blade.activeDefense = false;
	blade.specialAttack = false;
	blade.cinematicSaber = false;
	blade.readyNoKill	= false;
	blade.style			= actor.spawnArgs.GetInt( "saber_style", "2" );
	blade.baseDamage =
		returning && !jkx::SpinningReturnSP( actor ) ? 0.1f : ( actor.IsType( idPlayer::Type ) ? 10.0f : 2.5f );
	blade.due			= true;
	blade.useArc = SaberSweepUsesArc( current, actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
									  SaberTimeSlowed( ), UsesAcademyReturns( actor ) );
	blade.baseDamage	= AdjustSaberDamage( actor, blade.baseDamage );
	histories[ index ].time = gameLocal.time;
	return true;
}

void jkxSaberMoveController::SubmitExtraThrow( idActor &actor, const idVec3 &hilt, const idVec3 &base,
											   const idVec3 &tip, bool returning, int index ) {
	// Use the saved per-blade history for additional sockets. The
	// original primary sample remains with the weapon or Jedi.
	bladeHistory_t &history = histories[ index ];
	if ( SubmitThrow( actor, hilt, base, tip, history.base, history.tip, history.time >= 0, returning, index ) ) {
		history.base = base;
		history.tip	 = tip;
	}
}

// Outcast Jedi_FindEnemyInCone uses the actor origins, including for the visibility trace.
static idEntity *FindEnemyInCone( idActor &wielder, const idVec3 &forward, idEntity *fallback, bool logCandidates ) {
	const idVec3	  origin   = jkx::OutcastActorOrigin( wielder );
	const idBounds	  bounds   = idBounds( origin ).Expand( 1024.0f );
	const pvsHandle_t pvs	   = gameLocal.pvs.SetupCurrentPVS( origin );
	idEntity		 *best	   = fallback;
	const bool		  campaign = !gameLocal.isMultiplayer && wielder.GetGameTitle( ) != jkx::TITLE_UNSET;
	idEntity		 *nearby[ MAX_GENTITIES ];
	int				  count = 0;
	if ( campaign ) {
		count = gameLocal.EntitiesTouchingBounds( &wielder, bounds, MASK_ALL, nearby, MAX_GENTITIES );
	} else {
		for ( idActor *actor = aiManager.GetEnemyTeam( static_cast<aiTeam_t>( wielder.team ) ); actor;
			  actor			 = actor->teamNode.Next( ) ) {
			if ( bounds.IntersectsBounds( actor->GetPhysics( )->GetAbsBounds( ) ) ) {
				nearby[ count++ ] = actor;
			}
		}
	}
	const int sought = campaign ? EnemySideSP( wielder ) : 0;
	// Retail leaves bestDist unchanged and accepts each qualifying actor in enumeration order.
	for ( int i = 0; i < count; ++i ) {
		if ( nearby[ i ] == &wielder || !nearby[ i ]->IsType( idActor::Type ) ) {
			continue;
		}
		idActor *actor = static_cast<idActor *>( nearby[ i ] );
		if ( actor->health <= 0 || actor->IsHidden( ) ) {
			continue;
		}
		const idVec3 target	   = jkx::OutcastActorOrigin( *actor );
		idVec3		 direction = target - origin;
		const float	 distance  = direction.Normalize( );
		const float	 dot	   = direction * forward;
		if ( ( campaign ? !jkx::JediConeTargetSP( sought, ActorSideSP( *actor ), dot ) : dot < 0.3f ) ||
			 !gameLocal.pvs.InCurrentPVS( pvs, target ) ) {
			continue;
		}
		trace_t trace;
		gameLocal.TracePoint( &wielder, trace, origin, target, MASK_SHOT_BOUNDINGBOX, &wielder );
		if ( trace.fraction == 1.0f || gameLocal.GetTraceEntity( trace ) == actor ) {
			best = actor;
			if ( logCandidates ) {
				gameLocal.Printf( "SABER_REFLECT_CANDIDATE t=%d actor=%s candidate=%s distance=%.2f\n", gameLocal.time,
								  wielder.name.c_str( ), actor->name.c_str( ), distance );
			}
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return best;
}

static void ApplyReflectionSpread( idActor &wielder, jkx::saberMoveName_t current, idVec3 &direction, float scatter,
								   bool aimed ) {
	direction.Normalize( );
	if ( scatter > 0.0f ) {
		for ( int axis = 0; axis < 3; ++axis ) {
			direction[ axis ] += jk2::RandomFloat( gameLocal.random, -scatter, scatter );
		}
	}
	if ( current > LS_PUTAWAY && ( current < LS_PARRY_UP || current > LS_REFLECT_LL ) ) {
		const bool attack =
			( current >= LS_A_TL2BR && current <= LS_A_FLIP_SLASH ) ||
			SaberInTransitionAny( current, jkxSaberMoveController::UsesAcademyReturns( wielder ) ) ||
			SaberInSpecialAttack( wielder.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
		const float spread = attack ? ( aimed ? 0.2f : 0.3f ) : 0.1f;
		for ( int axis = 0; axis < 3; ++axis ) {
			direction[ axis ] += jk2::RandomFloat( gameLocal.random, -spread, spread );
		}
	}
}

// G_ReflectMissile selects a target before perturbing the unit direction.
idVec3 jkxSaberMoveController::ReflectedBoltDirection( idActor &wielder, idEntity *enemy, idEntity *shooter,
													   const idVec3 &origin, const idVec3 &incoming,
													   const idVec3 &forward, int rank, bool trace ) const {
	return ReflectedMissileDirection( wielder, enemy, shooter, origin, incoming, forward, rank, current, true, false,
									  trace );
}

idVec3 jkxSaberMoveController::ReflectedMissileDirection( idActor &wielder, idEntity *enemy, idEntity *shooter,
														  const idVec3 &origin, const idVec3 &incoming,
														  const idVec3 &forward, int rank, jkx::saberMoveName_t move,
														  bool saber, bool inFlight, bool trace ) {
	int ( *draw )( int ) = []( int bound ) {
		return jk2::RandomInteger( gameLocal.random, bound );
	};
	const bool seek		 = !inFlight && jk2::AimReflectedBolt( draw, rank );
	const bool search	 = seek && ( !enemy || draw( 4 ) == 0 );
	idEntity  *target	 = search ? FindEnemyInCone( wielder, forward, enemy, trace ) : ( seek ? enemy : NULL );
	const bool aimed	 = target != NULL;
	idVec3	   direction = -incoming;
	if ( aimed ) {
		idVec3 head = target->IsType( idActor::Type ) ? static_cast<idActor *>( target )->GetEyePosition( )
													  : target->GetPhysics( )->GetOrigin( );
		head.x += draw( 9 ) - 4;
		head.y += draw( 9 ) - 4;
		head.z += draw( 21 ) - 16;
		direction = head - origin;
	} else if ( inFlight && !shooter ) {
		// A struck hilt has no shooter to aim back at. Raven projects the
		// original travel onto the contact side before adding flight scatter.
		direction = incoming * ( forward * ( jkx::OutcastActorOrigin( wielder ) - origin ) );
	} else if ( shooter ) {
		target	  = shooter;
		direction = ( shooter->IsType( idActor::Type ) ? jkx::OutcastActorOrigin( *static_cast<idActor *>( shooter ) )
													   : shooter->GetPhysics( )->GetOrigin( ) ) -
					origin;
	}
	const float scatter = !saber ? 0.2f : inFlight ? 0.8f : rank <= 1 ? 0.4f : 0.2f;
	ApplyReflectionSpread( wielder, move, direction, aimed ? 0.0f : scatter, aimed );
	if ( direction.Normalize( ) == 0.0f ) {
		direction = -incoming;
	}
	if ( trace ) {
		gameLocal.Printf( "%s_BOLT_REFLECT t=%d actor=%s rank=%d aimed=%d search=%d enemy=%s target=%s dir=%s\n",
						  wielder.IsType( idPlayer::Type ) ? "PLAYER" : "JEDI", gameLocal.time, wielder.GetName( ),
						  rank, int( aimed ), int( search ), enemy ? enemy->GetName( ) : "none",
						  target ? target->GetName( ) : "none", direction.ToString( 4 ) );
	}
	return direction;
}

// Outcast WP_SaberUpdate uses world-aligned boxes for both guard shapes.
bool jkxSaberMoveController::IgnoreRearBolt( const idEntity *wielder, const idEntity &moving ) {
	if ( gameLocal.isMultiplayer || !wielder || !wielder->IsType( idActor::Type ) ||
		 !moving.IsType( jkxBoltProjectile::Type ) ) {
		return false;
	}
	const idActor &actor   = *static_cast<const idActor *>( wielder );
	const idVec3   forward = actor.IsType( idPlayer::Type )
								 ? static_cast<const idPlayer &>( actor ).viewAngles.ToForward( )
								 : actor.viewAxis[ 0 ];
	idVec3		   source  = moving.GetPhysics( )->GetOrigin( ) - OutcastActorOrigin( actor );
	source.Normalize( );
	return forward * source <= 0.2f;
}

void jkxSaberMoveController::UpdateGuardClip( idActor &actor, const idVec3 &base, const idVec3 &tip, bool defending,
											  int bladeIndex ) {
	idClipModel &guardClip = histories[ bladeIndex ].guard;
	if ( !GuardLinked( actor, *this, bladeIndex ) ) {
		guardClip.Unlink( );
		return;
	}
	idVec3	 origin;
	idBounds bounds;
	if ( gameLocal.isMultiplayer ) {
		heldBlade_t blade = { };
		blade.index		  = bladeIndex;
		blade.base		  = base;
		blade.tip		  = tip;
		GuardDimensionsMP( blade, actor );
		bounds = BladeGuardBounds( blade );
		origin = bounds.GetCenter( );
		// A trace model needs nonzero extents even on a perfectly axial blade.
		bounds = bounds.Expand( CM_CLIP_EPSILON ) + ( -origin );
	} else if ( defending && current == LS_READY && Blocking( ) == BLK_WIDE ) {
		const float yaw = actor.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( actor ).viewAngles.yaw
														 : actor.viewAxis.ToAngles( ).yaw;
		origin			= actor.GetPhysics( )->GetOrigin( ) + idAngles( 0, yaw, 0 ).ToForward( ) * 12.0f;
		bounds			= actor.GetPhysics( )->GetBounds( ).Expand( 8.0f );
	} else {
		origin				= ( base + tip ) * 0.5f;
		const bool	inflate = Committed( ) || defending || actor.IsType( jkxJedi::Type );
		const float minimum = inflate ? ( Phase( ) == PHASE_GUARD ? 32.0f : 16.0f ) : 0.0f;
		for ( int axis = 0; axis < 3; ++axis ) {
			const float extent	= Max( minimum, idMath::Fabs( tip[ axis ] - base[ axis ] ) * 0.5f + 8.0f );
			bounds[ 0 ][ axis ] = -extent;
			bounds[ 1 ][ axis ] = extent;
		}
	}
	if ( !guardClip.IsTraceModel( ) || guardClip.GetBounds( ) != bounds ) {
		guardClip.LoadModel( idTraceModel( bounds ), NULL, true );
		guardClip.SetContents( HELD_GUARD_CONTENTS );
	}
	guardClip.Link( &actor, bladeIndex, origin, mat3_identity );
}

static saberMoveName_t AttackBounce( const jkxMultiplayerPlayer &player, saberMoveName_t move ) {
	const usercmd_t		 &cmd  = player.usercmd;
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_BOUNCE_INPUT slot=%d time=%d command=%d forward=%d right=%d\n", player.entityNumber,
						  gameLocal.time, cmd.gameTime, int( cmd.forwardmove ), int( cmd.rightmove ) );
	}
	return AttackBounceMP( gameLocal.GameVariant( ) == gameVariant_t::JK3MP, move, ( cmd.buttons & BUTTON_ATTACK ) != 0,
						   cmd.forwardmove, cmd.rightmove, player.SaberCommandSeedMP( ) );
}

// Only the owner's response is speculative. Use the same posed-body sweep,
// without registering a blocking hull or submitting a damage pass.
static bool BypassBodyParryMP( saberMoveName_t move ) {
	return gameLocal.GameVariant( ) == gameVariant_t::JK3MP
			   ? SaberDamageModeJK3MP( ) || SaberSpecialContactJK3MP( move )
			   : UnblockableCut( move );
}

static bool PredictAttackBounce( jkxMultiplayerPlayer &player, const heldBlade_t &blade ) {
	if ( !blade.due || blade.baseDamage <= 0 ) {
		return false;
	}
	contactPass_t pass;
	TraceSaberDamage( blade, pass );
	const victimContact_t *first = blade.sweptMP && pass.guard.defender >= 0 ? NULL : FirstBodyContact( pass );
	if ( first ) {
		if ( first->entity.GetEntity( ) && ArenaMaglock( *first->entity.GetEntity( ) ) ) {
			// A lock spends the same wound deadline as an unblocked player hit.
			player.RecordSaberWound( saberContact_t::HIT, int( blade.baseDamage ), blade.style,
									 pass.sampleRays == 1 ? first->fraction : 1.0f );
			return true;
		}
		if ( !first->entity.GetEntity( ) || !first->entity.GetEntity( )->IsType( jkxMultiplayerPlayer::Type ) ) {
			return false;
		}
		jkxMultiplayerPlayer *target = static_cast<jkxMultiplayerPlayer *>( first->entity.GetEntity( ) );
		if ( BypassBodyParryMP( blade.move ) ||
			 target->SaberBlockMove( first->point, blade.baseDamage > 5 ? blade.style : 0, false ) == LS_NONE ) {
			player.RecordSaberWound( saberContact_t::HIT, int( blade.baseDamage ), blade.style,
									 pass.sampleRays == 1 ? first->fraction : 1.0f );
			return true;
		}
	} else if ( pass.guard.defender < 0 ) {
		return false;
	}
	player.RecordSaberWound( first ? saberContact_t::BODY_PARRY : saberContact_t::CLASH, int( blade.baseDamage ),
							 blade.style );
	if ( blade.baseDamage <= ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ? 1 : 5 ) ||
		 blade.controller->Phase( ) != jkxSaberMoveController::PHASE_STRIKE || ( !first && blade.style >= 3 ) ) {
		return true;
	}
	const saberMoveName_t bounce = AttackBounce( player, blade.move );
	if ( bounce != LS_NONE ) {
		static_cast<jkxWeaponSaber *>( player.weapon )->PlayBladeReaction( bounce );
	}
	return true;
}

// Replay uses only the submitted, world-clipped rays. The server alone
// evaluates bodies, resolves damage and sends the clash event.
bool jkxSaberMoveController::ReplayGuard( idActor &owner, int index, idActor &defender, int guardIndex,
										  const idVec3 &base, const idVec3 &tip, const idVec3 &previousBase,
										  const idVec3 &previousTip, const replayBlade_t &other, bool continuous,
										  float &distance, float &fraction ) {
	idVec3 crossing;
	idVec3 nearest;
	jkx::SaberClosestPoints( base, tip, other.base, other.tip, crossing, nearest );
	distance			 = ( crossing - nearest ).Length( );
	const int  skill	 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const bool realistic = g_saberRealisticCombat.GetBool( );
	if ( !continuous && gameLocal.GameVariant( ) == gameVariant_t::JK3MP && SaberDamageModeJK3MP( ) ) {
		return false;
	}
	heldBlade_t sweep  = { };
	sweep.base		   = base;
	sweep.tip		   = tip;
	sweep.previousBase = previousBase;
	sweep.previousTip  = previousTip;
	heldBlade_t guard  = { };
	guard.base		   = other.base;
	guard.tip		   = other.tip;
	guard.previousBase = other.previousBase;
	guard.previousTip  = other.previousTip;
	guard.move		   = other.move;
	guard.sweptMP = sweep.sweptMP = gameLocal.GameVariant( ) == gameVariant_t::JK3MP && SaberDamageModeJK3MP( );
	sweep.index					  = index;
	guard.index					  = guardIndex;
	GuardDimensionsMP( sweep, owner );
	guard.maxLengthMP = ( other.tip - other.base ).Length( );
	guard.radiusMP	  = 3.0f;
	GuardDimensionsMP( guard, defender );
	if ( !HeldGuardsMeet( sweep, guard, distance, skill, realistic ) ) {
		return false;
	}
	guardCandidate_t candidate = { };
	candidate.bounds		   = BladeGuardBounds( guard );
	candidate.face			   = TraceBladeFacesJK3MP( sweep.sweptMP ) ? &guard : NULL;
	candidate.separation	   = distance;
	idVec3		direction	   = tip - base;
	const float length		   = direction.Normalize( );
	float		at;
	if ( length <= 1.0f || !GuardHit( candidate, base, direction, SaberTraceRadius( owner, index ), length, at ) ) {
		return false;
	}
	fraction = at / length;
	return true;
}

// Raven WP_SaberDamageTrace tests the hilt outdoors before sampling a
// point on the live blade. Wall-clipped blades can shrink to one unit.
static void SaberRainFizz( const heldBlade_t &blade, const idActor &owner ) {
	if ( !gameLocal.world || !SaberBladeEffects( blade, owner ) ) {
		return;
	}
	const idVec3 span	= blade.tip - blade.base;
	const float	 length = span.Length( );
	if ( length <= 1.0f ) {
		return;
	}
	// The map supplies the rain model. SaberBladeEffects above still
	// uses the wielder's own title and equipment in mixed encounters.
	switch ( gameLocal.GameVariant( ) ) {
		case gameVariant_t::JK2SP:
			if ( !jkxWeather::RainingAtJK2( blade.base ) || jk2::RandomFloat( gameLocal.random, 0, 500 ) >= length ) {
				return;
			}
			break;
		case gameVariant_t::JK3SP: {
			const float chance = jkxWeather::SaberFizzChance( blade.base );
			if ( chance <= 0 || jk2::RandomFloat( gameLocal.random, 0, 1 ) >= chance ) {
				return;
			}
			break;
		}
		default:
			return;
	}
	const idVec3 end = blade.base + span * jk2::RandomFloat( gameLocal.random, 0, 1 );
	if ( *gameLocal.world->spawnArgs.GetString( "fx_saber_fizz" ) ) {
		gameLocal.PlayEffect( gameLocal.world->spawnArgs, "fx_saber_fizz", end, idVec3( 0, 0, 1 ).ToMat3( ) );
	}
}

bool jkxSaberMoveController::LeadHeldBladeJK3MP( idActor &actor, idVec3 &base, idVec3 &tip ) {
	idVec3		velocity = actor.GetPhysics( )->GetLinearVelocity( );
	const float lead	 = SaberLeadJK3MP( velocity.x, velocity.y, velocity.z, sv_fps.GetFloat( ) );
	if ( !lead || !velocity.Normalize( ) ) {
		return false;
	}
	// Advance the combat proxy only. Keep the existing clipping of each
	// visible blade and never project its hilt through a solid obstruction.
	const idVec3 offset = velocity * lead;
	trace_t		 wall;
	gameLocal.TracePoint( &actor, wall, base, base + offset, MASK_SOLID, &actor );
	if ( wall.fraction < 1.0f ) {
		return false;
	}
	base += offset;
	gameLocal.TracePoint( &actor, wall, base, tip + offset, MASK_SOLID, &actor );
	tip = wall.endpos;
	return wall.fraction < 1.0f && wall.c.entityNum == ENTITYNUM_WORLD;
}

void jkxSaberMoveController::SubmitBlade( idActor &actor, const idVec3 &hand, const idVec3 &end, int style,
										  bool attackWindow, int bladeIndex, bool hitWall ) {
	if ( bladeIndex < 0 || bladeIndex >= 16 ) {
		return;
	}
	bladeHistory_t &history = histories[ bladeIndex ];
	const idAnimBlend *pose	   = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	const char		  *clip	   = pose->AnimFullName( );
	// Both Academy modes continue sweeping the winner's weapon during
	// superbreaks. Neither a losing release nor an interrupted pose qualifies.
	const bool releasing = gameLocal.time < releaseEnd;
	const int  breakPower =
		releasing && actor.GetGameTitle( ) == GAME_JK3 && releaseAnim && pose->AnimNum( ) == releaseAnim
			? SaberSuperBreakPowerJK3( clip, gameLocal.time - pose->GetStartTime( ), releaseEnd - gameLocal.time,
									   bladeIndex )
			: -1;
	const bool superBreak = breakPower >= 0;
	if ( Paired( ) || ( releasing && !superBreak ) || actor.health <= 0 ) {
		history.guard.Unlink( );
		return;
	}
	const bool npc = !gameLocal.isClient && gameLocal.GameVariant( ) == gameVariant_t::JK3MP &&
					 actor.GetGameTitle( ) == GAME_JK3 && actor.IsType( jkxNPC::Type );
	if ( ( gameLocal.isClient && !actor.IsType( jkxMultiplayerPlayer::Type ) ) ||
		 ( gameLocal.isMultiplayer && !npc && !actor.IsType( jkxMultiplayerPlayer::Type ) ) || !gameLocal.isNewFrame ||
		 history.frame == gameLocal.framenum ) {
		return;
	}
	idVec3 base = hand;
	idVec3 tip	= end;
	if ( !bladeIndex ) {
		primaryVisualBase = hand;
	}
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
		hitWall = LeadHeldBladeJK3MP( actor, base, tip ) || hitWall;
	}
	// Rotation about the hand can move the tip by two blade lengths in one damage pass.
	// Detect discontinuous translation at the hilt; rotating the blade is the sweep itself.
	const bool continuous = history.frame == gameLocal.framenum - 1 && history.time >= 0 &&
							( base - history.base ).LengthSqr( ) <= Square( jkx::SABER_MAX_POSE_STEP );
	attackWindow = attackWindow || superBreak;
	if ( continuous && attackWindow && !gameLocal.isMultiplayer && gameRenderWorld ) {
		idVec3		sweep  = tip - history.tip;
		const float travel = sweep.Normalize( );
		if ( travel > 1 ) {
			gameRenderWorld->AddWindImpulse( { ( base + tip ) * 0.5f, sweep, 80.0f, Min( 1.0f, travel / 18 ),
											   gameLocal.time, actor.entityNumber * 16 + bladeIndex, WIND_SABER } );
		}
	}
	history.frame		  = gameLocal.framenum;
	heldBlade_t &blade	  = npc ? arenaNPCBlades.Alloc( ) : heldBlades.Alloc( );
	blade.index			  = bladeIndex;
	blade.hitWall		  = hitWall;
	blade.attackMP		  = false;
	blade.travelMP = continuous && gameLocal.time - history.time <= 50 ? int( ( base - history.base ).Length( ) ) : 0;
	blade.controller	  = this;
	blade.style			  = style;
	blade.cinematicSaber  = InCinematicSaberAnim( actor );
	blade.canGuard		  = false;
	blade.activeDefense	  = !blade.cinematicSaber && actor.IsType( jkxJedi::Type );
	if ( actor.IsType( jkxJedi::Type ) ) {
		blade.canGuard = static_cast<jkxJedi &>( actor ).CanGuardHeldBlade( );
	} else if ( actor.IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		blade.canGuard	 = weapon != NULL && weapon->IsType( jkxWeaponSaber::Type ) &&
						   static_cast<jkxWeaponSaber *>( weapon )->CanGuardHeldBlade( );
		blade.activeDefense = blade.canGuard && static_cast<jkxWeaponSaber *>( weapon )->HoldingGuard( );
	}
	if ( !gameLocal.isClient ) {
		UpdateGuardClip( actor, base, tip, blade.activeDefense && blade.canGuard, bladeIndex );
	}
	const bool multiplayer	= npc || actor.IsType( jkxMultiplayerPlayer::Type );
	blade.guardLinked		= GuardLinked( actor, *this, bladeIndex );
	blade.ageMP				= continuous ? gameLocal.time - history.time : -1;
	blade.canGuard			= blade.canGuard && blade.guardLinked && ( multiplayer || Blocking( ) != jkx::BLK_NO );
	blade.actor			  = &actor;
	blade.damageOrigin		= actor.GetPhysics( )->GetOrigin( );
	blade.base			  = base;
	blade.tip			  = tip;
	if ( multiplayer ) {
		GuardDimensionsMP( blade, actor );
	}
	blade.previousBase		   = continuous ? history.base : base;
	blade.hasSaberMotion	   = continuous && gameLocal.time - history.time < 200;
	blade.previousTip		   = continuous ? history.tip : tip;
	blade.move			  = current;
	const bool		   academy = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP;
	blade.specialAttack =
		academy ? superBreak || ( Phase( ) == PHASE_SPECIAL && !idStr::Icmp( clip, Clip( current, style ) ) )
				: SaberInSpecialAttack( clip );
	blade.readyNoKill = blade.cinematicSaber || ( current == LS_READY && !superBreak );
	// JK2MP G_RunFrame calls WP_SaberPositionUpdate for every active client.
	// Keep the previous pose even when CheckSaberDamage is on cooldown.

	blade.sweptMP = multiplayer && gameLocal.GameVariant( ) == gameVariant_t::JK3MP && SaberDamageModeJK3MP( ) != 0;
	blade.due			   = continuous && ( multiplayer || jkx::TraceDueSP( actor, history.time ) );
	blade.posePower		   = academy ? SaberPowerJK3( current, style, gameLocal.time - pose->GetStartTime( ),
													  pose->GetEndTime( ) - gameLocal.time )
									 : PowerLevelForSaberAnim( clip, blade.specialAttack, gameLocal.time,
															   pose->GetStartTime( ), pose->GetEndTime( ) );
	if ( superBreak ) {
		blade.posePower = breakPower;
	}
	if ( academy && ForceClass( actor, "saber_droid" ) ) {
		blade.posePower =
			SaberDroidPower( actor.spawnArgs.GetInt( "droidSwing", "-1" ), gameLocal.time - pose->GetStartTime( ),
							 pose->GetEndTime( ) - gameLocal.time );
		attackWindow = attackWindow && blade.posePower > 0;
	}
	blade.power = blade.posePower;
	if ( actor.IsType( idPlayer::Type ) && actor.spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time ) {
		blade.power = 3;
	}
	blade.power =
		RageAttackPower( blade.power, ActiveRank( actor, campaignPower_t::Rage ), RageRecoveryActive( actor ) );
	const bool slowed		  = SaberTimeSlowed( );
	blade.useArc			  = blade.due && SaberSweepUsesArc( current, clip, slowed, academy );
	const bool matchingPose = blade.specialAttack || !idStr::Icmp( clip, Clip( current, style ) );
	const float poweredDamage = g_saberRealisticCombat.GetBool( )
									? ( blade.power >= 3 ? 10.0f : ( blade.power == 2 ? 5.0f : 2.5f ) )
									: 2.5f * blade.power;
	blade.baseDamage		  = attackWindow && matchingPose && !pose->IsDone( gameLocal.time ) ? poweredDamage : 0.0f;
	if ( SaberInTransitionAny( current, academy ) && Committed( ) ) {
		if ( matchingPose && !pose->IsDone( gameLocal.time ) ) {
			const bool powered = blade.power > 2 || FullBody( current, style ) || slowed ||
								 SaberTransitionJK3( actor, bladeIndex, current );
			blade.baseDamage   = powered ? poweredDamage : 0.1f;
		}
	}
	if ( academy && !g_saberRealisticCombat.GetBool( ) && g_skill.GetInteger( ) > 0 && actor.IsType( idPlayer::Type ) &&
		 blade.baseDamage > 0 &&
		 ( current == LS_ROLL_STAB || current == LS_SPINATTACK_DUAL || current == LS_SPINATTACK ||
		   current == LS_A_LUNGE ) ) {
		blade.baseDamage = 2.5f;
	}
	blade.baseDamage = blade.cinematicSaber ? 0.1f : AdjustSaberDamage( actor, blade.baseDamage );
	if ( academy && d_saberBattleLog.GetBool( ) && blade.due && attackWindow ) {
		gameLocal.Printf( "SABER_BLADE_PASS t=%d actor=%s index=%d style=%d move=%d power=%d damage=%.2f\n",
						  gameLocal.time, actor.GetName( ), bladeIndex, style, int( current ), blade.power,
						  blade.baseDamage );
	}
	if ( multiplayer && ( !gameLocal.isClient || static_cast<idPlayer &>( actor ).IsLocalClient( ) ) ) {
		// In JK2MP the move alone determines attack damage. Academy also
		// requires the live firing window until a block replaces the cut.
		const saberMoveName_t contact =
			gameLocal.GameVariant( ) == gameVariant_t::JK3MP ? SaberContactMoveJK3MP( current, attackWindow ) : current;
		blade.attackMP = superBreak || SaberAttackContactJK3MP( contact );
		if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
			const int remaining = Max( 0, EndTime( ) - gameLocal.time );
			const int elapsed	= NominalAnimLength( *actor.GetAnimator( ), pose->AnimNum( ) ) - remaining;
			blade.posePower		= superBreak ? breakPower : SaberPowerJK3MP( contact, style, elapsed, remaining );
			if ( style == 1 && ( ( contact >= LS_A_TL2BR && contact <= LS_A_T2B ) ||
								 ( contact >= LS_S_TL2BR && contact <= LS_D1_B_ ) ) ) {
				const char *type = EquippedSaberType( actor, bladeIndex >= 8 );
				if ( !idStr::Icmp( type, "SABER_LANCE" ) ) {
					blade.posePower = 4;
				} else if ( !idStr::Icmp( type, "SABER_TRIDENT" ) ) {
					blade.posePower = 3;
				}
			}
			blade.power			= blade.posePower;
			blade.useArc = blade.sweptMP && ( blade.attackMP || SaberTransitionJK3( actor, bladeIndex, contact ) );
		}
		if ( npc ) {
			const int  attack	  = actor.spawnArgs.GetInt( "saberAttackWound" );
			const int  idle		  = actor.spawnArgs.GetInt( "saberIdleWound" );
			const bool transition = SaberTransitionJK3( actor, bladeIndex, contact );
			const bool duel		  = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
			blade.baseDamage =
				blade.sweptMP ? SaberRateJK3MP( contact, SaberDamageModeJK3MP( ), blade.posePower,
												duel || SiegeJK3MP( ), gameLocal.time, attack, idle, transition,
												gameLocal.serverInfo.GetInt( "g_saberRealisticCombat" ) )
							  : ScaleNPCBladeJK3MP( actor,
													SaberTraceDamageJK3MP( contact, style, gameLocal.time, StartTime( ),
																		   EndTime( ), attack, idle, transition ),
													bladeIndex );
		} else {
			blade.baseDamage = blade.due ? static_cast<jkxMultiplayerPlayer &>( actor ).SaberTraceDamage(
											   contact, style, superBreak ? pose->GetStartTime( ) : StartTime( ),
											   superBreak ? releaseEnd : EndTime( ), blade.posePower, base, tip,
											   blade.previousBase, blade.previousTip, bladeIndex, superBreak )
										 : 0;
		}
	}
	bool suppressIdle = false;
	if ( blade.due && !gameLocal.isMultiplayer ) {
		const idDict *profile = SaberMediaProfile( actor, bladeIndex );
		if ( profile && ( ( blade.move == LS_READY && !blade.specialAttack ) || Paired( ) ) &&
			 profile->GetBool( ImpactGroup2JK3( *profile, bladeIndex ) ? "noIdleEffect2" : "noIdleEffect" ) ) {
			suppressIdle = true;
		}
		if ( SaberPassiveJK3( actor, bladeIndex ) ) {
			blade.baseDamage = 0;
		}
		SaberRainFizz( blade, actor );
	}
	if ( !continuous || blade.due ) {
		if ( !multiplayer ) {
			jkx::RecordTraceSP( actor );
		}
		history.base = base;
		history.tip	 = tip;
		history.time = gameLocal.time;
	}
	// Advance history even when an idle blade is silent. The next swing
	// must start at the last sampled pose, not across the whole idle period.
	if ( suppressIdle || ( multiplayer && blade.baseDamage <= 0 ) ) {
		blade.due = false;
	}
}

namespace {
struct reaction_t {
	saberMoveName_t move;
	saberMoveName_t attackerRecoil;
	int				attacker;
	bool			blocksOutgoing;
	bool			carriesThrough;
	bool			broken;
};

// WP_GetSaberDeflectionAngle uses the normalized distance along the blade
// and extrapolates the defender's previous axis by oldDir - newDir.
float DeflectionDot( const heldBlade_t &swing, const heldBlade_t &guard, const bladeGuard_t &hit, idVec3 &direction ) {
	direction.Zero( );
	idVec3 oldAxis = swing.previousTip - swing.previousBase;
	oldAxis.Normalize( );
	idVec3		newAxis = swing.tip - swing.base;
	const float length	= newAxis.Normalize( );
	if ( length <= 0.0f ) {
		return 0.0f;
	}
	const idVec3 base	= swing.previousBase + hit.fraction * ( swing.base - swing.previousBase );
	const float	 along	= ( hit.crossing - base ).Length( ) / length;
	idVec3		 motion = ( swing.base + along * newAxis ) - ( swing.previousBase + along * oldAxis );
	motion.Normalize( );
	idVec3 previous = guard.previousTip - guard.previousBase;
	previous.Normalize( );
	idVec3 current = guard.tip - guard.base;
	current.Normalize( );
	const idVec3 axis = previous + hit.fraction * ( previous - current );
	const float	 dot  = motion * axis;
	direction		  = dot * axis - motion;
	direction.Normalize( );
	return dot;
}

#include "../sp/weapon/SaberGuard.inl"

// WP_SaberDamageTrace also asks WP_SaberCanBlock on a body trace.
static bool RejectLock( const idActor &actor, const idActor &peer, const char *reason, float value = 0.0f ) {
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_LOCK_REJECT t=%d actor=%s peer=%s reason=%s value=%.2f hp=%d,%d\n", gameLocal.time,
						  actor.GetName( ), peer.GetName( ), reason, value, actor.health, peer.health );
	}
	return false;
}

static bool TryContactLock( const heldBlade_t &a, const heldBlade_t &b, bool attackA ) {
	idActor				 *attacker = a.actor.GetEntity( );
	idActor				 *defender = b.actor.GetEntity( );
	idActor				 &first	   = attackA ? *attacker : *defender;
	idActor				 &second   = attackA ? *defender : *attacker;
	const saberMoveName_t firstCut =
		LockCutForPose( first.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
	const saberMoveName_t secondCut =
		LockCutForPose( second.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
	saberMoveName_t lead =
		gameLocal.isMultiplayer ? DuelLockLead( firstCut, secondCut ) : LockLeadCut( firstCut, secondCut );
	bool firstLeads = lead == firstCut;
	if ( gameLocal.isMultiplayer ) {
		if ( lead == LS_NONE ) {
			if ( jk2::RandomInteger( gameLocal.random, 11 ) == 0 ) {
				// LOCK_RANDOM chooses uniformly from the seven attack orientations.
				lead	   = RandomLockCutMP( jk2::RandomInteger( gameLocal.random, 7 ) );
				firstLeads = true;
			}
		} else {
			idActor						 &opponent = firstLeads ? second : first;
			const jkxSaberMoveController &side	   = &opponent == attacker ? *a.controller : *b.controller;
			const bool					  wide =
				opponent.entityNumber == 0 && side.Blocking( ) == BLK_WIDE && side.EndTime( ) <= gameLocal.time;
			saberMoveName_t response = firstLeads ? secondCut : firstCut;
			if ( response == LS_NONE ) {
				const char *pose = opponent.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
				for ( int parry = LS_PARRY_UP; parry <= LS_PARRY_LL; ++parry ) {
					if ( !idStr::Icmp( pose, saberMoveData[ parry ].anim ) ) {
						response = static_cast<saberMoveName_t>( parry );
						break;
					}
				}
			}
			if ( !DuelLockOpponent( lead, response, wide ) ) {
				return false;
			}
			lead = LockDirectionMP( lead, response, wide );
		}
	}
	if ( lead == LS_NONE ) {
		RejectLock( first, second, "no_cut_pose" );
		return false;
	}
	return firstLeads ? jkxSaberMoveController::BeginSaberLock( first, second, lead )
					  : jkxSaberMoveController::BeginSaberLock( second, first, lead );
}

static int LockChanceDraw( int bound ) {
	return 1 + jk2::RandomInteger( gameLocal.random, bound );
}

static bool NPCContactLockJK3MP( const heldBlade_t &swing, const heldBlade_t &guard, bool body, const idVec3 &point ) {
	idActor *attacker = swing.actor.GetEntity( );
	idActor *defender = guard.actor.GetEntity( );
	if ( !attacker || !defender || !g_saberLocking.GetBool( ) || rvDuelGameState::PowerDuel( ) ||
		 swing.controller->Paired( ) || guard.controller->Paired( ) ||
		 !LockTraceJK3MP( swing.baseDamage, false, guard.baseDamage, body, SaberSpecialContactJK3MP( swing.move ),
						  SaberSpecialContactJK3MP( guard.move ) ) ) {
		return false;
	}
	// WP_SabersCheckLock waives the private duel requirement for NPCs
	// but keeps playerTeam isolation even in free-for-all.
	const bool npc	   = attacker->IsType( jkxNPC::Type );
	jkxNPC	  &fighter = static_cast<jkxNPC &>( npc ? *attacker : *defender );
	if ( fighter.SameSideJK3MP( npc ? *defender : *attacker ) ) {
		return false;
	}
	const int offense = attacker->IsType( jkxMultiplayerPlayer::Type )
							? static_cast<jkxMultiplayerPlayer *>( attacker )->ForceRank( "saber_offense" )
							: attacker->spawnArgs.GetInt( "saber_offense" );
	const int defense = defender->IsType( jkxMultiplayerPlayer::Type )
							? static_cast<jkxMultiplayerPlayer *>( defender )->ForceRank( "saber_offense" )
							: defender->spawnArgs.GetInt( "saber_offense" );
	if ( !LockChanceJK3MP( body, offense, defense, idMath::ClampInt( 0, 21, g_saberLockFactor.GetInteger( ) ),
						   LockChanceDraw ) ) {
		return false;
	}
	// G_ClientIdleInWorld explicitly treats NPCs as active.
	if ( defender->IsType( idPlayer::Type ) ) {
		const usercmd_t &cmd = static_cast<idPlayer *>( defender )->usercmd;
		if ( !cmd.forwardmove && !cmd.rightmove && !cmd.upmove && !( cmd.flags & UCF_GESTURE ) &&
			 !( cmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM | BUTTON_FORCE | BUTTON_FORCE_GRIP |
								BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN ) ) ) {
			return false;
		}
	}
	if ( !TryContactLock( swing, guard, true ) ) {
		return false;
	}
	if ( attacker->IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer *>( attacker )->SaberClash( point );
	} else if ( defender->IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer *>( defender )->SaberClash( point );
	} else {
		fighter.SaberClash( point, *static_cast<jkxNPC *>( defender ) );
	}
	return true;
}

// Decide once before either fighter reacts, including the random draws.
void CheckBodyParry( const heldBlade_t &swing, contactPass_t &pass ) {
	// Raven poses a low-damage parry only with surface refinement, to
	// keep blade flares away from the defender's face.
	const bool poseClash =
		gameLocal.GameVariant( ) != gameVariant_t::JK3MP || swing.baseDamage > 1 || SaberPosedJK3MP( );
	if ( pass.guard.defender >= heldBlades.Num( ) ) {
		const heldBlade_t &guard = arenaNPCBlades[ pass.guard.defender - heldBlades.Num( ) ];
		pass.guard.defender		 = -1;
		jkxNPC	*npc			 = static_cast<jkxNPC *>( guard.actor.GetEntity( ) );
		idActor *attacker		 = swing.actor.GetEntity( );
		if ( npc && attacker ) {
			if ( NPCContactLockJK3MP( swing, guard, false, pass.guard.crossing ) ) {
				pass.blocked = true;
				return;
			}
			// A blade can physically intercept a strike while its owner is
			// busy. Only a free guard may turn that contact into a parry.
			pass.blocked = !swing.sweptMP || !pass.victims.Num( );
			pass.bounce	 = SaberRecoil( saberContact_t::CLASH, int( swing.baseDamage ), swing.style );
			if ( poseClash && !guard.attackMP &&
				 npc->JediCanBlockJK3MP( pass.guard.crossing, swing.baseDamage > 5 ? swing.style : 0 ) ) {
				ArenaSaberEvent( *npc, jk2::SEF_PARRIED );
				npc->RecordParryJK3MP( pass.guard.crossing );
			}
			if ( attacker->IsType( jkxMultiplayerPlayer::Type ) ) {
				static_cast<jkxMultiplayerPlayer *>( attacker )->SaberClash( pass.guard.crossing );
			} else if ( attacker->IsType( jkxNPC::Type ) ) {
				static_cast<jkxNPC *>( attacker )->SaberClash( pass.guard.crossing, *npc );
			}
		}
		return;
	}
	if ( swing.baseDamage <= 0 ) {
		return;
	}
	const victimContact_t *first = swing.sweptMP && pass.guard.defender >= 0 ? NULL : FirstBodyContact( pass );
	if ( !first ) {
		// An intercepted blade can still clash when its owner is busy. Only
		// WP_SaberCanBlock can authorize a new defensive animation.
		if ( pass.guard.defender >= 0 ) {
			const heldBlade_t &guard = heldBlades[ pass.guard.defender ];
			idActor			  *actor = guard.actor.GetEntity( );
			if ( swing.actor.GetEntity( )->IsType( jkxNPC::Type ) &&
				 NPCContactLockJK3MP( swing, guard, false, pass.guard.crossing ) ) {
				pass.blocked = true;
				return;
			}
			if ( poseClash && guard.canGuard && actor && actor->IsType( jkxMultiplayerPlayer::Type ) ) {
				pass.bladeParry =
					static_cast<jkxMultiplayerPlayer *>( actor )->SaberBlockMove( pass.guard.crossing, 1, false );
			}
		}
		return;
	}
	// The body won the trace. A blade behind it cannot also cause a clash.
	pass.guard.defender = -1;
	pass.guard.fraction = 1.0f;
	idEntity *victim	= first->entity.GetEntity( );
	if ( BypassBodyParryMP( swing.move ) || !victim ) {
		return;
	}
	if ( victim->IsType( jkxNPC::Type ) ) {
		jkxNPC &npc = *static_cast<jkxNPC *>( victim );
		if ( npc.JediCanBlockJK3MP( first->point, swing.baseDamage > 5 ? swing.style : 0 ) ) {
			for ( int i = 0; i < arenaNPCBlades.Num( ); ++i ) {
				if ( arenaNPCBlades[ i ].actor.GetEntity( ) == &npc ) {
					if ( NPCContactLockJK3MP( swing, arenaNPCBlades[ i ], true, first->point ) ) {
						pass.blocked = true;
						return;
					}
					break;
				}
			}
			ArenaSaberEvent( npc, jk2::SEF_PARRIED );
			npc.RecordParryJK3MP( first->point );
			// A body guard stops this trace without claiming a blade intersection.
			pass.guard.fraction = first->fraction;
			pass.guard.crossing = first->point;
			pass.blocked		= true;
			pass.bounce			= SaberRecoil( saberContact_t::BODY_PARRY, int( swing.baseDamage ), swing.style );
			idActor *attacker	= swing.actor.GetEntity( );
			if ( attacker && attacker->IsType( jkxMultiplayerPlayer::Type ) ) {
				static_cast<jkxMultiplayerPlayer *>( attacker )->SaberClash( first->point );
			} else if ( attacker && attacker->IsType( jkxNPC::Type ) ) {
				static_cast<jkxNPC *>( attacker )->SaberClash( first->point, npc );
			}
		}
		return;
	}
	if ( !victim->IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	jkxMultiplayerPlayer *target = static_cast<jkxMultiplayerPlayer *>( first->entity.GetEntity( ) );
	for ( int j = 0; j < heldBlades.Num( ); ++j ) {
		if ( heldBlades[ j ].actor.GetEntity( ) != target || !heldBlades[ j ].canGuard ) {
			continue;
		}
		const int strength = swing.baseDamage > 5 ? swing.style : 0;
		pass.bodyParry	   = target->SaberBlockMove( first->point, strength, false );
		if ( pass.bodyParry != LS_NONE ) {
			if ( swing.actor.GetEntity( )->IsType( jkxNPC::Type ) &&
				 NPCContactLockJK3MP( swing, heldBlades[ j ], true, first->point ) ) {
				pass.blocked = true;
				return;
			}
			pass.guard.defender = j;
			pass.guard.fraction = first->fraction;
			pass.guard.crossing = first->point;
			pass.guard.start	= swing.base;
			pass.guard.end		= swing.tip;
		}
		return;
	}
}

void DecideGuards( const idList<contactPass_t> &passes, bool reverse, idList<reaction_t> &reactions ) {
	reactions.SetNum( passes.Num( ) );
	for ( int i = 0; i < reactions.Num( ); ++i ) {
		reactions[ i ] = { LS_NONE, LS_NONE, -1, false, false, false };
	}
	for ( int k = 0; k < heldBlades.Num( ); ++k ) {
		const int			 i	  = reverse ? heldBlades.Num( ) - k - 1 : k;
		const contactPass_t &pass = passes[ i ];
		const int			 j	  = pass.guard.defender;
		if ( j < 0 || pass.superBreakSP || heldBlades[ i ].baseDamage <= 0 || !heldBlades[ j ].canGuard ||
			 heldBlades[ i ].cinematicSaber || heldBlades[ j ].cinematicSaber ) {
			continue;
		}
		idActor *attacker = heldBlades[ i ].actor.GetEntity( );
		idActor *defender = heldBlades[ j ].actor.GetEntity( );
		if ( attacker == NULL || defender == NULL ) {
			continue;
		}
		if ( gameLocal.isMultiplayer ) {
			reactions[ i ].blocksOutgoing = true;
			const saberMoveName_t parry	  = pass.bodyParry != LS_NONE ? pass.bodyParry : pass.bladeParry;
			if ( parry != LS_NONE && ( reactions[ j ].attacker < 0 || i < reactions[ j ].attacker ) ) {
				reactions[ j ].move		= parry;
				reactions[ j ].attacker = i;
			}
			continue;
		}
		idVec3 source		= attacker->GetPhysics( )->GetOrigin( ) - defender->GetPhysics( )->GetOrigin( );
		source.z			= 0.0f;
		const idMat3 facing = defender->IsType( idPlayer::Type )
								  ? static_cast<idPlayer *>( defender )->viewAngles.ToMat3( )
								  : defender->viewAxis;
		if ( pass.bodyParry == LS_NONE && ( source.Normalize( ) == 0.0f || source * facing[ 0 ] <= 0.2f ) ) {
			continue;
		}
		const heldBlade_t &guard = heldBlades[ j ];
		const heldBlade_t &swing = heldBlades[ i ];
		if ( pass.bodyParry == LS_NONE && !guard.activeDefense &&
			 !AttackAgainstGuard( swing.move, swing.power, swing.specialAttack, guard.move,
								  jkxSaberMoveController::UsesAcademyReturns( *attacker ) ) ) {
			continue;
		}
		const bool broken =
			guard.activeDefense && ( jkxSaberMoveController::UsesAcademyReturns( *attacker )
										 ? pass.attackPowerSP > 2 && pass.attackPowerSP > pass.guardPowerSP
										 : BreaksOrdinaryGuard( *attacker, *defender ) );
		const bool recoil =
			!broken && jkxSaberMoveController::Phase( heldBlades[ j ].move ) == jkxSaberMoveController::PHASE_STRIKE;
		const char			 *clip = MeleeParryClip( *defender, facing[ 0 ].ToYaw( ), pass.guard.crossing, broken );
		const saberMoveName_t move = pass.bodyParry != LS_NONE ? pass.bodyParry
									 : recoil				   ? heldBlades[ j ].controller->Bounce( )
															   : jkxSaberMoveController::Defense( clip, broken, false );
		if ( move == LS_NONE ||
			 defender->GetAnimator( )->GetAnim( jkxSaberMoveController::Clip( move, heldBlades[ j ].style ) ) == 0 ) {
			continue;
		}
		reactions[ i ].blocksOutgoing = !broken;
		reactions[ i ].carriesThrough = broken;
		if ( reactions[ j ].attacker < 0 || ( broken && !reactions[ j ].broken ) ||
			 ( broken == reactions[ j ].broken && i < reactions[ j ].attacker ) ) {
			reactions[ j ].move		= move;
			reactions[ j ].attacker = i;
			reactions[ j ].broken	= broken;
		}
	}
}
}

namespace {
jkxSaberMoveController *HeldController( idActor *actor ) {
	if ( !actor ) {
		return NULL;
	}
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP && actor->IsType( jkxNPC::Type ) &&
		 actor->spawnArgs.FindKey( "saber" ) ) {
		return &static_cast<jkxNPC *>( actor )->ArenaSaberMoves( );
	}
	if ( actor->IsType( jkxJedi::Type ) ) {
		return &static_cast<jkxJedi *>( actor )->HeldMoves( );
	}
	if ( actor->IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer *>( actor )->weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			return &static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
		}
	}
	return NULL;
}

}

// The arena server links the thrown saber itself, not the interpolated blade
// shown by the client. A returning saber still intercepts missiles.
void jkxSaberMoveController::UpdateFlightGuardMP( idActor &actor, const idVec3 &position, bool active ) {
	jkxSaberMoveController *controller = HeldController( &actor );
	if ( !controller || gameLocal.isClient || !gameLocal.isMultiplayer ) {
		return;
	}
	idClipModel &clip = controller->flightGuard;
	if ( !active || actor.health <= 0 ||
		 ( actor.IsType( idPlayer::Type ) && static_cast<idPlayer &>( actor ).spectating ) ) {
		clip.Unlink( );
		return;
	}
	const bool	   academy = actor.GetGameTitle( ) == GAME_JK3;
	const float	   width   = FlightGuardExtentMP( academy, false );
	const idVec3   extent( width, width, FlightGuardExtentMP( academy, true ) );
	const idBounds bounds( -extent, extent );
	if ( !clip.IsTraceModel( ) || clip.GetBounds( ) != bounds ) {
		clip.LoadModel( idTraceModel( bounds ), NULL, true );
		clip.SetContents( HELD_GUARD_CONTENTS );
	}
	clip.Link( &actor, FLIGHT_GUARD_ID, position, mat3_identity );
}

namespace {
static bool LockBossJK3SP( const idActor &actor ) {
	return actor.IsType( jkxJedi::Type ) &&
		   ( actor.spawnArgs.GetBool( "boss_character" ) ||
			 !idStr::Icmp( actor.spawnArgs.GetString( "npc_class" ), "shadowtrooper" ) );
}

static bool LockOffhandJK3SP( const idActor &actor ) {
	return ActorHiltJK3( actor, true ) && ActiveGuardHiltSP( actor, true );
}

static lockFinisher_t LockFinisherJK3SP( idActor &victor, idActor &loser, int strength, bool pairedStyle,
										 bool superBreak ) {
	if ( 1 + jk2::RandomInteger( gameLocal.random, 2 ) >= victor.spawnArgs.GetInt( "saber_offense" ) ) {
		return LOCK_FINISH_NONE;
	}
	const bool	player = loser.IsType( idPlayer::Type );
	const char *type   = loser.spawnArgs.GetString( "npc_class", loser.GetEntityDefName( ) );
	const bool	master = MasterSaberDefender( loser ) || !idStr::Icmp( type, "kyle" ) || !idStr::Icmp( type, "alora" );
	if ( LockHandChanceJK3SP( pairedStyle, superBreak, player, master, loser.health ) &&
		 jk2::RandomInteger( gameLocal.random, 26 ) < strength && ( !player || loser.health <= 10 ) ) {
		return LOCK_FINISH_HAND;
	}
	// Unlike Outcast, even a healthy opponent or a superbreak loser
	// can lose the hilt. Only this roll gets a second Rage adjustment.
	const idDict *hilt = ActorHiltJK3( loser, false );
	if ( hilt && !hilt->GetBool( "disarmable", "1" ) ) {
		return LOCK_FINISH_NONE;
	}
	const bool twoHanded = hilt && hilt->GetBool( "twoHanded" );
	const int  chance = LockDisarmStrengthJK3SP( strength, GuardDisarmBonusSP( victor, 0 ), twoHanded,
												 LockOffhandJK3SP( loser ), ActiveRank( victor, campaignPower_t::Rage ),
												 RageRecoveryActive( victor ), RageRecoveryActive( loser ) );
	return jk2::RandomInteger( gameLocal.random, 11 ) < chance &&
				   ( !twoHanded || !jk2::RandomInteger( gameLocal.random, 2 ) )
			   ? LOCK_FINISH_DISARM
			   : LOCK_FINISH_NONE;
}

int SaberLockStrength( idActor &actor ) {
	const int	skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const char *type  = actor.spawnArgs.GetString( "npc_class", actor.GetEntityDefName( ) );
	const bool	master =
		actor.IsType( jkxJedi::Type ) && ( !idStr::Icmp( type, "luke" ) || !idStr::Icmp( type, "desann" ) );
	const int  base	   = master ? 5 : actor.spawnArgs.GetInt( "saber_offense" );
	const int  roll	   = jk2::RandomInteger( gameLocal.random, skill + 1 );
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	int		   extra   = 0;
	if ( academy && !master ) {
		if ( actor.IsType( idPlayer::Type ) ) {
			extra = jk2::RandomInteger( gameLocal.random, 2 );
		} else if ( LockBossJK3SP( actor ) || actor.spawnArgs.GetBool( "darkRosh" ) ) {
			extra = jk2::RandomInteger( gameLocal.random, 3 );
		} else if ( actor.spawnArgs.GetBool( "subboss_character" ) ) {
			extra = jk2::RandomInteger( gameLocal.random, 3 ) - 1;
		}
	}
	const idDict *primary	= academy ? ActorHiltJK3( actor, false ) : NULL;
	const idDict *secondary = academy && LockOffhandJK3SP( actor ) ? ActorHiltJK3( actor, true ) : NULL;
	const int	  strength	= LockPressureSP( academy, base, roll, extra, primary ? primary->GetInt( "lockBonus" ) : 0,
											  primary && primary->GetBool( "twoHanded" ), secondary != NULL,
											  secondary ? secondary->GetInt( "lockBonus" ) : 0,
											  ActiveRank( actor, campaignPower_t::Rage ), RageRecoveryActive( actor ) );
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_LOCK_STRENGTH t=%d actor=%s class=%s base=%d strength=%d\n", gameLocal.time,
						  actor.GetName( ), type, base, strength );
	}
	return strength;
}

// PM_SaberLocked rolls exertion only after a press advances the pair without winning.
void PlayLockExertion( idActor &actor ) {
	if ( jk2::RandomInteger( gameLocal.random, 3 ) != 0 ) {
		return;
	}
	const bool player = actor.IsType( idPlayer::Type );
	if ( !player && actor.spawnArgs.GetInt( "voice_next" ) >= gameLocal.time ) {
		return;
	}
	const int	choice = jk2::RandomInteger( gameLocal.random, 4 );
	const char *cue;
	int			variant	 = 0;
	int			duration = 0;
	if ( choice == 0 ) {
		cue = player ? jkx::SaberJumpSample( actor ) : actor.spawnArgs.GetString( "snd_jump" );
		if ( *cue ) {
			actor.StartSoundShader( declManager->FindSound( cue ), SND_CHANNEL_ANY, 0, false, &duration );
		}
	} else {
		variant = 1 + jk2::RandomInteger( gameLocal.random, 3 );
		if ( player ) {
			cue = va( actor.GetGameTitle( ) == jkx::GAME_JK3 ? "sound/jk3/chars/kyle/misc/pushed%d.wav"
															 : "sound/jk2/chars/kyle/misc/pushed%d.wav",
					  variant );
			actor.StartSoundShader( declManager->FindSound( cue ), SND_CHANNEL_VOICE, 0, false, &duration );
		} else {
			static const char *const cues[] = { "snd_anger", "snd_taunt", "snd_gloat" };
			cue								= cues[ choice - 1 ];
			duration = actor.IsType( jkxJedi::Type )
						   ? static_cast<jkxJedi &>( actor ).PlayNumberedVoice( cue, variant, true )
						   : 0;
			actor.spawnArgs.SetInt( "voice_next", gameLocal.time + 3000 );
		}
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_LOCK_EXERT t=%d actor=%s cue=%s variant=%d duration=%d\n", gameLocal.time,
						  actor.GetName( ), cue, variant, duration );
	}
}

int PlaySaberPainVoice( idActor &actor, int value ) {
	int length = 0;
	if ( gameLocal.time >= actor.spawnArgs.GetInt( "painVoiceUntil" ) ) {
		const int				 tier	= Min( value / 25, 3 );
		static const char *const cues[] = { "snd_pain_small", "snd_pain_medium", "snd_pain_large", "snd_pain_huge" };
		if ( actor.IsType( idPlayer::Type ) ) {
			const char *path = va( actor.GetGameTitle( ) == jkx::GAME_JK3 ? "sound/jk3/chars/kyle/misc/pain%d.wav"
																		  : "sound/jk2/chars/kyle/misc/pain%d.wav",
								   100 - 25 * tier );
			actor.StartSoundShader( declManager->FindSound( path ), SND_CHANNEL_VOICE, 0, false, &length );
		} else {
			actor.StartSound( cues[ tier ], SND_CHANNEL_VOICE, 0, false, &length );
		}
		actor.spawnArgs.SetInt( "painVoiceUntil", gameLocal.time + 500 );
	}
	return length;
}

void PlayLockLossVoice( idActor &actor, bool pain, int value ) {
	int length = 0;
	if ( pain ) {
		length = PlaySaberPainVoice( actor, value );
	} else if ( actor.IsType( jkxJedi::Type ) ) {
		// G_AddVoiceEvent accepts NPCs only.
		length = static_cast<jkxJedi &>( actor ).PlayLockPushedVoice( value );
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_LOCK_LOSS_VOICE t=%d actor=%s cue=%s value=%d duration=%d\n", gameLocal.time,
						  actor.GetName( ), pain ? "pain" : "pushed", value, length );
	}
}

void PlayLockReaction( idActor &actor, saberLockPose_t pose ) {
	// Academy rolls the peer's reaction for both directions of travel.
	if ( ( actor.GetGameTitle( ) != GAME_JK3 && pose != LOCK_CW && pose != LOCK_BF1 ) ||
		 jk2::RandomInteger( gameLocal.random, 3 ) != 0 ) {
		return;
	}
	const int				 choice = jk2::RandomInteger( gameLocal.random, 4 );
	static const char *const cues[] = { "pain", "snd_pushed", "snd_choke", "snd_pushfail" };
	const int variant  = ( choice == 1 || choice == 2 ) ? 1 + jk2::RandomInteger( gameLocal.random, 3 ) : 0;
	int		  duration = 0;
	if ( choice == 0 ) {
		const int maximum = actor.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( actor ).inventory.maxHealth
														   : actor.spawnArgs.GetInt( "health", "100" );
		duration		  = PlaySaberPainVoice( actor, actor.health * 100 / Max( 1, maximum ) );
	} else if ( actor.IsType( jkxJedi::Type ) && actor.spawnArgs.GetInt( "voice_next" ) <= gameLocal.time &&
				!static_cast<jkxJedi &>( actor ).IsSpeaking( ) ) {
		duration = static_cast<jkxJedi &>( actor ).PlayNumberedVoice( cues[ choice ], variant );
		actor.spawnArgs.SetInt( "voice_next", gameLocal.time + ( choice == 3 ? 2000 : 500 ) );
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_LOCK_REACTION t=%d actor=%s cue=%s variant=%d duration=%d\n", gameLocal.time,
						  actor.GetName( ), cues[ choice ], variant, duration );
	}
}

float StandingTop( idActor &actor ) {
	const float height = actor.IsType( idPlayer::Type ) ? idPlayer::MovementHullHeight( false )
														: actor.spawnArgs.GetVector( "maxs", "16 16 64" ).z;
	return actor.GetPhysics( )->GetOrigin( ).z + height;
}

// Outcast traces against six axial planes for an entity's movement box.
// CM_PlaneCollision uses the latest entry and earliest exit over all six.
float LockBodyFraction( const idBounds &moving, const idBounds &other, const idVec3 &motion, idVec3 &normal ) {
	const float surfaceClipEpsilon = 0.125f;
	float		enter			   = -1.0f;
	float		leave			   = 1.0f;
	bool		outside			   = false;
	normal.Zero( );
	for ( int axis = 0; axis < 3; ++axis ) {
		for ( int side = 0; side < 2; ++side ) {
			const float start =
				side ? moving[ 0 ][ axis ] - other[ 1 ][ axis ] : other[ 0 ][ axis ] - moving[ 1 ][ axis ];
			const float end = start + ( side ? motion[ axis ] : -motion[ axis ] );
			if ( start > 0.0f ) {
				outside = true;
				if ( end >= surfaceClipEpsilon || end >= start ) {
					return 1.0f;
				}
			}
			if ( start <= 0.0f && end <= 0.0f ) {
				continue;
			}
			if ( start > end ) {
				const float fraction = Max( 0.0f, ( start - surfaceClipEpsilon ) / ( start - end ) );
				if ( fraction > enter ) {
					enter = fraction;
					normal.Zero( );
					normal[ axis ] = side ? 1.0f : -1.0f;
				}
			} else {
				leave = Min( leave, ( start + surfaceClipEpsilon ) / ( start - end ) );
			}
		}
	}
	if ( !outside ) {
		return 0.0f;
	}
	return enter >= 0.0f && enter < leave ? enter : 1.0f;
}

int LockStyleJK3( idActor &actor ) {
	if ( actor.IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			return static_cast<jkxWeaponSaber *>( weapon )->MoveStyle( );
		}
	}
	return actor.spawnArgs.GetInt( "saberAnimLevel", "2" );
}

const char *LockFamilyJK3( int style ) {
	return style == 6 ? "DL" : style == 7 ? "ST" : "S";
}

void AlignLock( idActor &actor, idActor &peer, const idVec3 &direction, float distance, const idAngles &facing ) {
	idPhysics *physics = actor.GetPhysics( );
	const idVec3	  start	  = physics->GetOrigin( );
	const idVec3	  motion  = direction * distance;
	const idBounds	 &bounds  = physics->GetBounds( );
	const idClipModel hull{ idTraceModel( bounds ) };
	trace_t			  trace;
	gameLocal.Translation( &actor, trace, start, start + motion, &hull, mat3_identity, physics->GetClipMask( ), &actor,
						   &peer );
	const idPhysics	  *peerPhysics = peer.GetPhysics( );
	const idClipModel *peerBody	   = peerPhysics->GetClipModel( );
	if ( peerBody && peerBody->IsLinked( ) && peerBody->IsEnabled( ) &&
		 ( peerBody->GetContents( ) & physics->GetClipMask( ) ) ) {
		idVec3		normal;
		const float fraction =
			LockBodyFraction( bounds + start, peerPhysics->GetBounds( ) + peerPhysics->GetOrigin( ), motion, normal );
		if ( fraction < trace.fraction ) {
			trace.fraction	  = fraction;
			trace.endpos	  = start + fraction * motion;
			trace.c.entityNum = peer.entityNumber;
			trace.c.id		  = peerBody->GetId( );
			trace.c.contents  = peerBody->GetContents( );
			trace.c.normal	  = normal;
		}
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		const idEntity *obstruction = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
		gameLocal.Printf( "SABER_LOCK_TRAVEL actor=%s distance=%.3f fraction=%.4f obstruction=%s\n", actor.GetName( ),
						  distance, trace.fraction, obstruction ? obstruction->GetName( ) : "none" );
		if ( obstruction && obstruction->GetPhysics( ) ) {
			const idPhysics *obstacle = obstruction->GetPhysics( );
			gameLocal.Printf( "SABER_LOCK_HULL actor=%s start=%s mins=%s maxs=%s axis=%s\n", actor.GetName( ),
							  physics->GetOrigin( ).ToString( 3 ), physics->GetBounds( )[ 0 ].ToString( 3 ),
							  physics->GetBounds( )[ 1 ].ToString( 3 ), physics->GetAxis( ).ToAngles( ).ToString( 3 ) );
			gameLocal.Printf( "SABER_LOCK_BLOCKER actor=%s origin=%s mins=%s maxs=%s axis=%s\n",
							  obstruction->GetName( ), obstacle->GetOrigin( ).ToString( 3 ),
							  obstacle->GetBounds( )[ 0 ].ToString( 3 ), obstacle->GetBounds( )[ 1 ].ToString( 3 ),
							  obstacle->GetAxis( ).ToAngles( ).ToString( 3 ) );
			gameLocal.Printf( "SABER_LOCK_CONTACT dir=%s id=%d contents=%d normal=%s\n", direction.ToString( 3 ),
							  trace.c.id, trace.c.contents, trace.c.normal.ToString( 3 ) );
		}
	}
	actor.SetOrigin( trace.endpos );
	physics->SetLinearVelocity( vec3_origin );
	if ( actor.IsType( idPlayer::Type ) ) {
		static_cast<idPlayer &>( actor ).SetViewAngles( facing );
	} else {
		actor.SetAngles( idAngles( 0, facing.yaw, 0 ) );
		actor.viewAxis = facing.ToMat3( );
	}
}
}

// Controlled text fixture: submit a stationary segment through two live posed
// models without modifying the combat state or their health.
void jkxSaberMoveController::ProbeVictims( idActor &actor, idActor &first, idActor &second ) {
	const idVec3 a	  = first.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const idVec3 b	  = second.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const idVec3 axis = ( b - a ).ToNormal( );
	idVec3		 shove;
	idActor		*receiver = FindHiltShove( actor, a, shove );
	if ( receiver ) {
		gameLocal.Printf( "SABER_SHOVE_PROBE target=%s velocity=%s\n", receiver->GetName( ), shove.ToString( 3 ) );
	}
	for ( int mode = 0; mode < 6; ++mode ) {
		const idVec3 offset =
			mode == 2
				? idVec3( 0, 0,
						  first.GetPhysics( )->GetBounds( ).Size( ).z + second.GetPhysics( )->GetBounds( ).Size( ).z )
				: vec3_origin;
		heldBlade_t sweep  = { };
		sweep.actor		   = &actor;
		sweep.due		   = true;
		sweep.baseDamage   = mode == 0 ? 0.0f : 2.5f;
		sweep.previousBase = sweep.base = a - axis * 8.0f + offset;
		sweep.previousTip = sweep.tip = b + axis * 8.0f + offset;
		if ( mode == 3 || mode == 4 ) {
			const float oldScale = mode == 3 ? 0.5f : 1.5f;
			sweep.previousTip	 = sweep.base + ( sweep.tip - sweep.base ) * oldScale;
		} else if ( mode == 5 ) {
			sweep.previousBase = sweep.base = a;
			sweep.previousTip = sweep.tip = a + idVec3( 0, 0, 1 );
		}
		contactPass_t pass;
		TraceSaberDamage( sweep, pass );
		int	  hits	= 0;
		float total = 0;
		for ( int i = 0; i < pass.victims.Num( ); ++i ) {
			const victimContact_t &hit = pass.victims[ i ];
			if ( hit.entity.GetEntity( ) != &first && hit.entity.GetEntity( ) != &second ) {
				continue;
			}
			++hits;
			total += hit.total;
			gameLocal.Printf( "SABER_PROBE mode=%d victim=%s fraction=%.4f damage=%.1f\n", mode,
							  hit.entity.GetEntity( )->GetName( ), hit.fraction, hit.total );
		}
		gameLocal.Printf( "SABER_PROBE_TOTAL mode=%d victims=%d damage=%.1f\n", mode, hits, total );
		gameLocal.Printf( "SABER_PROBE_TRACE rays=%d tested=%d hiltBlocked=%d\n", pass.sampleRays, pass.actorTests,
						  int( pass.hiltObstructed ) );
	}
	// Translate a horizontal blade toward a traced floor, then repeat above it.
	const idVec3 up( 0, 0, 1 );
	const idVec3 origin = a + axis.Cross( up ) * 72.0f;
	trace_t		 floor;
	gameLocal.TracePoint( &actor, floor, origin, origin - up * 256.0f, MASK_SOLID, &actor );
	if ( floor.fraction < 1.0f && floor.c.entityNum == ENTITYNUM_WORLD ) {
		const int heights[] = { -4, 4, 17, 52 };
		for ( int height : heights ) {
			heldBlade_t sweep  = { };
			sweep.actor		   = &actor;
			sweep.due		   = true;
			sweep.baseDamage   = 2.5f;
			sweep.base		   = floor.endpos + up * height;
			sweep.previousBase = sweep.base + up * 2.0f;
			sweep.tip		   = sweep.base + axis * 48.0f;
			sweep.previousTip  = sweep.previousBase + axis * 48.0f;
			contactPass_t pass;
			TraceSaberDamage( sweep, pass );
			trace_t exposed;
			jkx::TraceHeldBlade( actor, sweep.base, axis, 48.0f, exposed );
			gameLocal.Printf( "SABER_WORLD_PROBE height=%d rays=%d wristBlocked=%d victims=%d\n", height,
							  pass.sampleRays, int( pass.hiltObstructed ), pass.victims.Num( ) );
			gameLocal.Printf( "SABER_EXPOSED_PROBE height=%d length=%.3f impact=%d\n", height,
							  ( exposed.endpos - sweep.base ).Length( ), int( exposed.fraction < 1.0f ) );
		}
		// Place a guard eight units into an extrapolated 32-unit swipe.
		const idVec3 start = floor.endpos + up * 72.0f;
		const idVec3 forward( 1, 0, 0 );
		const idVec3 across( 0, 1, 0 );

		struct guardProbe_t {
			float length;
			float distanceAlongBlade;
			float heightAboveBlade;
			bool  quarterTurn;
		};

		const guardProbe_t probes[] = {
			{ 48, 0, 0, false }, { 48, 20, 0, false }, { 48, 20, 8, false }, { 6, 0, 0, true }, { 48, 0, 0, true } };
		for ( int i = 0; i < int( sizeof( probes ) / sizeof( probes[ 0 ] ) ); ++i ) {
			const guardProbe_t &probe	= probes[ i ];
			const idVec3	   &endAxis = probe.quarterTurn ? forward : across;
			heldBlade_t			sweep	= { };
			sweep.actor					= &actor;
			sweep.baseDamage			= 2.5f;
			sweep.previousBase			= start;
			sweep.base					= start + forward * 16.0f;
			sweep.previousTip			= start + across * probe.length;
			sweep.tip					= sweep.base + endAxis * probe.length;
			contactPass_t pass			= { };
			pass.guard.fraction			= 1.0f;
			pass.guard.defender			= -1;
			guardCandidate_t &guard		= pass.candidates.Alloc( );
			guard.defender				= 0;
			guard.separation			= 0.0f;
			const idVec3 corner			= start + forward * 8.0f + across * probe.distanceAlongBlade;
			const idVec3 lift			= up * probe.heightAboveBlade;
			guard.bounds = idBounds( corner - across - up + lift, corner + forward + across + up + lift );
			saberTracePose_t tracePose;
			const idVec3 tip = SampleMovingBlade( sweep, pass, tracePose, across, endAxis, probe.length, probe.length,
												  sweep.previousTip, true );
			gameLocal.Printf( "SABER_GUARD_PROBE mode=%d fraction=%.4f tipTravel=%.2f\n", i, pass.guard.fraction,
							  ( tip - sweep.previousTip ) * forward );
		}

		// A stationary defender and two parallel blade segments at known distances.
		heldBlade_t defender  = { };
		defender.previousBase = defender.base = start;
		defender.previousTip = defender.tip = start + across * 48.0f;
		const float gaps[]					= { 6.0f, 6.01f, 9.0f, 10.0f, 35.0f, 36.0f };
		for ( float gap : gaps ) {
			heldBlade_t moving = defender;
			moving.base += forward * gap;
			moving.tip += forward * gap;
			moving.previousBase	 = moving.base;
			moving.previousTip	 = moving.tip;
			const bool ordinary	 = HeldGuardsMeet( moving, defender, gap, 1, false );
			const bool realistic = HeldGuardsMeet( moving, defender, gap, 1, true );
			moving.previousBase	 = start - forward * 2.0f;
			moving.previousTip	 = moving.previousBase + across * 48.0f;
			gameLocal.Printf( "SABER_GUARD_DISTANCE gap=%.2f ordinary=%d realistic=%d crossing=%d\n", gap,
							  int( ordinary ), int( realistic ),
							  int( HeldGuardsMeet( moving, defender, gap, 1, true ) ) );
		}

		// Cross the old hilt plane at 24 units along a blade moving sideways.
		heldBlade_t	 guard	  = { };
		const idVec3 crossing = start + forward * 2.0f + across * 24.0f;
		guard.previousBase = guard.base = crossing - up * 8.0f;
		guard.previousTip = guard.tip = crossing + up * 8.0f;
		const float lengths[]		  = { 8.0f, 32.0f };
		for ( float oldLength : lengths ) {
			for ( float length : lengths ) {
				heldBlade_t moving	= { };
				moving.previousBase = start;
				moving.previousTip	= start + across * oldLength;
				moving.base			= start + forward * 16.0f;
				moving.tip			= moving.base + across * length;
				idVec3 p;
				idVec3 q;
				SaberClosestPoints( moving.base, moving.tip, guard.base, guard.tip, p, q );
				const float gap = ( p - q ).Length( );
				gameLocal.Printf( "SABER_GUARD_LENGTH old=%.0f current=%.0f hit=%d reverse=%d\n", oldLength, length,
								  int( HeldGuardsMeet( moving, guard, gap, 1, true ) ),
								  int( HeldGuardsMeet( guard, moving, gap, 1, true ) ) );
			}
		}

		struct arcProbe_t {
			saberMoveName_t move;
			const char	   *torso;
			bool			slowed;
		};

		const arcProbe_t arcs[] = {
			{ LS_READY, "BOTH_STAND2", false },
			{ LS_A_T2B, "BOTH_STAND2", false },
			{ LS_READY, "BOTH_WALL_RUN_LEFT_STOP", false },
			{ LS_READY, "BOTH_T2_BR_BL", false },
			{ LS_READY, "BOTH_LUNGE2_B__T_", false },
			{ LS_T1_BR__R, "BOTH_T2_BR__R", false },
			{ LS_T1_BR__R, "BOTH_T2_BR__R", true },
			{ LS_READY, "BOTH_ROLL_F", false },
		};
		for ( const arcProbe_t &probe : arcs ) {
			heldBlade_t sweep	= { };
			sweep.actor			= &actor;
			sweep.previousBase	= start;
			sweep.base			= start + up * 2.0f;
			sweep.previousTip	= start + across * 48.0f;
			sweep.tip			= sweep.base + forward * 48.0f;
			contactPass_t pass	= { };
			pass.guard.fraction = 1.0f;
			pass.guard.defender = -1;
			const bool useArc	= SaberSweepUsesArc( probe.move, probe.torso, probe.slowed );
			saberTracePose_t tracePose;
			SampleMovingBlade( sweep, pass, tracePose, across, forward, 48.0f, 48.0f, sweep.previousTip, useArc );
			gameLocal.Printf( "SABER_ARC_PROBE move=%d clip=%s slow=%d rays=%d\n", int( probe.move ), probe.torso,
							  int( probe.slowed ), pass.sampleRays );
		}
	}
}

void jkxSaberMoveController::InvalidateHeldPose( idActor &actor, bool primary, bool secondary ) {
	// Do not cancel a lock, replay a wound or restart an attack when the
	// same player changes models. The remote replay sample is primary only.
	if ( primary && actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer &>( actor ).InvalidateReplayBlade( );
	}
	jkxSaberMoveController *controller = HeldController( &actor );
	if ( controller ) {
		for ( int i = 0; i < 16; ++i ) {
			if ( ResetHeldSample( controller->histories[ i ].frame, i, primary, secondary ) ) {
				controller->ResetBladeSample( i );
			}
		}
	}
}

void jkxSaberMoveController::Discontinuity( idEntity &entity ) {
	if ( !entity.IsType( idActor::Type ) ) {
		return;
	}
	idActor				   &actor	   = static_cast<idActor &>( entity );
	jkxSaberMoveController *controller = HeldController( &actor );
	if ( controller ) {
		controller->UpdateSaberLock( actor, true );
		controller->ClearBladeHistory( );
		controller->flightGuard.Unlink( );
	}
	if ( actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer &>( actor ).InvalidateReplayBlade( );
	}
}

bool jkxSaberMoveController::InKnockaway( idEntity *entity ) {
	const jkxSaberMoveController *controller =
		entity && entity->IsType( idActor::Type ) ? HeldController( static_cast<idActor *>( entity ) ) : NULL;
	return controller && controller->Current( ) >= LS_K1_T_ && controller->Current( ) <= LS_K1_BL;
}

bool jkxSaberMoveController::IsPaired( idEntity *entity ) {
	if ( entity == NULL || !entity->IsType( idActor::Type ) ) {
		return false;
	}
	const jkxSaberMoveController *controller = HeldController( static_cast<idActor *>( entity ) );
	return controller != NULL && controller->Paired( );
}

static bool KyleGrabPair( const idStr &clip ) {
	return clip.Find( "BOTH_KYLE_PA_" ) == 0 || clip.Find( "BOTH_PLAYER_PA_" ) == 0;
}

// ForceThrow releases the caster's half before checking available Force energy.
bool jkxSaberMoveController::AllowForceThrow( idActor &actor, bool pull, int rank ) {
	if ( ProtectedSaberPose( actor, false ) ) {
		return false;
	}
	jkxSaberMoveController *side = HeldController( &actor );
	if ( !side || !side->Paired( ) ) {
		return true;
	}
	if ( !CanPushOutOfLock( KyleGrabPair( side->lockClipJK3 ), pull, rank ) ) {
		return false;
	}
	// A broken link is observed immediately here, rather than waiting
	// for a second actor update to clear its fixed frame.
	idActor				   *other = side->partner.GetEntity( );
	jkxSaberMoveController *peer  = HeldController( other );
	if ( peer && peer->PairedWith( actor ) ) {
		peer->BreakSaberLock( *other, LOCK_STALEMATE, false, false );
	}
	side->BreakSaberLock( actor, LOCK_STALEMATE, false, false );
	return true;
}

const char *jkxSaberMoveController::HeldLockClip( ) const {
	return lockClipJK3.IsEmpty( ) ? LockClip( lockPose ) : lockClipJK3.c_str( );
}

saberLockPose_t jkxSaberMoveController::PlayingLock( idActor &actor ) const {
	const char *name = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	return Paired( ) && !idStr::Icmp( name, HeldLockClip( ) ) ? lockPose : LOCK_NONE;
}

void jkxSaberMoveController::RestoreLockPose( idActor &actor ) {
	// The SDK saves the fixed-frame flag. The controller supplies the saved
	// contest frame before a bound hilt first samples the restored animator.
	if ( RestoreContestFrame( lockPose != LOCK_NONE && PlayingLock( actor ) == lockPose,
							  KyleGrabPair( lockClipJK3 ) ) ) {
		ShowFrame( actor );
	}
}

void jkxSaberMoveController::ShowFrame( idActor &actor ) {
	idAnimator		  &anim	 = *actor.GetAnimator( );
	const int		   clip	 = anim.GetAnim( HeldLockClip( ) );
	const int		   frame = idMath::ClampInt( 0, anim.NumFrames( clip ) - 1, lockFrame );
	// PM_SetAnimFrame blends from the preceding frozen frame for 150 ms.
	const float		   fraction = idMath::ClampFloat( 0.0f, 1.0f, ( gameLocal.time - lockBlendStart ) / 150.0f );
	const int		   from		= fraction < 1.0f ? lockBlendFrom : frame;
	const frameBlend_t pose		= { 0, from, frame, 1.0f - fraction, fraction };
	anim.SetFrame( ANIMCHANNEL_LEGS, clip, pose );
	anim.SetFrame( ANIMCHANNEL_TORSO, clip, pose );
	if ( gameLocal.isServer && gameLocal.isMultiplayer && actor.IsType( jkxNPC::Type ) &&
		 actor.GetGameTitle( ) == jkx::GAME_JK3 ) {
		static_cast<jkxNPC &>( actor ).SetLockPoseJK3MP( clip, lockBlendFrom, frame, lockBlendStart );
	}
	if ( gameLocal.isServer && gameLocal.GameVariant( ) == gameVariant_t::JK3MP && gameLocal.time != lockSampleTime ) {
		idVec3 hand;
		if ( SaberThrowHand( actor, hand ) ) {
			lockMomentum = lockSampleTime >= 0 && gameLocal.time - lockSampleTime < 200 ? hand - lockHand : vec3_origin;
			lockHand	 = hand;
			lockSampleTime = gameLocal.time;
		}
	}
}

static bool DisarmHeldSaber( idActor &loser, const idVec3 &velocity, const char *cause ) {
	if ( loser.IsType( jkxJedi::Type ) ) {
		return static_cast<jkxJedi &>( loser ).LoseHeldSaber( velocity, cause );
	}
	if ( loser.IsType( idPlayer::Type ) ) {
		idPlayer &player = static_cast<idPlayer &>( loser );
		if ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
			return static_cast<jkxWeaponSaber *>( player.weapon )->LoseHeldSaber( velocity );
		}
	}
	return false;
}

// Library names reserve indices before their clips load. Validate the pair
// before alignment and again after a restore or a change of character.
static int GrabAnimation( const idAnimator &animator, const char *name ) {
	const int index = animator.GetAnim( name );
	return animator.GetAnim( index ) ? index : 0;
}

// Academy WP_SabersCheckLock2 uses paired, uninterrupted clips rather than a button contest.
bool jkxSaberMoveController::BeginKyleGrab( idActor &attacker, idActor &victim, bool throwGrab ) {
	idActor				   *actors[] = { &attacker, &victim };
	jkxSaberMoveController *sides[]	 = { HeldController( &attacker ), HeldController( &victim ) };
	const char			   *clips[]	 = { throwGrab ? "BOTH_KYLE_PA_3" : "BOTH_KYLE_PA_1",
										 throwGrab ? "BOTH_PLAYER_PA_3" : "BOTH_PLAYER_PA_1" };
	int						animations[ 2 ];
	if ( gameLocal.isMultiplayer || attacker.GetGameTitle( ) != GAME_JK3 || &attacker == &victim ) {
		return false;
	}
	for ( int i = 0; i < 2; ++i ) {
		animations[ i ] = GrabAnimation( *actors[ i ]->GetAnimator( ), clips[ i ] );
		if ( !animations[ i ] || !sides[ i ] || sides[ i ]->Paired( ) || actors[ i ]->health <= 0 ||
			 actors[ i ]->IsHidden( ) || !actors[ i ]->spawnArgs.GetBool( "saber_active", "1" ) ) {
			return false;
		}
	}
	// Validate the victim's release before either actor is moved. A library
	// slot can exist without a loadable clip on a mixed-title opponent.
	if ( !GrabAnimation( *victim.GetAnimator( ), throwGrab ? "BOTH_PLAYER_PA_3_FLY" : "BOTH_KNOCKDOWN2" ) ) {
		return false;
	}
	for ( int i = 0; i < 2; ++i ) {
		idActor	   &actor = *actors[ i ];
		idActor	   &other = *actors[ 1 - i ];
		idVec3		dir	  = other.GetPhysics( )->GetOrigin( ) - actor.GetPhysics( )->GetOrigin( );
		const float gap	  = dir.Normalize( ) - 46.0f;
		AlignLock( actor, other, dir, i ? gap : gap * 0.5f, idAngles( 0, dir.ToYaw( ), 0 ) );
		jkxSaberMoveController &side = *sides[ i ];
		side.Reset( );
		side.SetSaberMove( LS_NONE );
		side.ClearBladeHistory( );
		side.partner		= &other;
		side.lockPose		= i ? LOCK_BF2 : LOCK_BF1;
		side.lockClipJK3	= clips[ i ];
		side.nextPress		= 0;
		side.lockBlendStart = gameLocal.time;
		idAnimator &anim	= *actor.GetAnimator( );
		side.saberLockTime	= gameLocal.time + anim.AnimLength( animations[ i ] ) + ( i ? 200 : 0 );
		anim.PlayAnim( ANIMCHANNEL_TORSO, animations[ i ], gameLocal.time, 0 );
		anim.PlayAnim( ANIMCHANNEL_LEGS, animations[ i ], gameLocal.time, 0 );
	}
	// WP_SabersCheckLock2 uses the attacker's complete clip for the
	// camera, without the extra 200 ms on the victim's release.
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( viewer && ( viewer == &attacker || viewer == &victim ) && viewer->GetGameTitle( ) == GAME_JK3 &&
		 cvarSystem->GetCVarInteger( "d_slowmodeath" ) > 3 ) {
		const int length = attacker.GetAnimator( )->AnimLength( animations[ 0 ] );
		idRandom  visual( gameLocal.time ^ attacker.entityNumber );
		viewer->StartMatrixEffectSP( length, visual.RandomInt( 2 ) ? -1 : 1, false, false, throwGrab ? 1 : 2 );
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "JEDI_GRAB t=%d actors=%s,%s clips=%s,%s\n", gameLocal.time, attacker.GetName( ),
						  victim.GetName( ), clips[ 0 ], clips[ 1 ] );
	}
	return true;
}

bool jkxSaberMoveController::BeginSaberLock( idActor &a, idActor &b, saberMoveName_t cut ) {
	jkxSaberMoveController *controllers[] = { HeldController( &a ), HeldController( &b ) };
	float					fraction;
	const saberLockPose_t	pose  = LockForCut( cut, fraction );
	const saberLockPose_t	first = gameLocal.isMultiplayer ? LockOrientationMP( cut, pose ) : pose;
	if ( first == LOCK_NONE || ( gameLocal.isMultiplayer ? SaberAllies( a, b ) : a.team == b.team ) ) {
		return RejectLock( a, b, first == LOCK_NONE ? "cut" : "team" );
	}
	if ( !a.GetPhysics( )->HasGroundContacts( ) || !b.GetPhysics( )->HasGroundContacts( ) ) {
		return RejectLock( a, b, "ground", !a.GetPhysics( )->HasGroundContacts( ) ? 0.0f : 1.0f );
	}
	idVec3 direction = b.GetPhysics( )->GetOrigin( ) - a.GetPhysics( )->GetOrigin( );
	if ( idMath::Fabs( direction.z ) > ( gameLocal.isMultiplayer ? 16.0f : 18.0f ) ) {
		return RejectLock( a, b, "height", direction.z );
	}
	const float distanceSquared = direction.LengthSqr( );
	const float distance		= direction.Normalize( );
	if ( !SaberLockDistance( distanceSquared ) ) {
		return RejectLock( a, b, "distance", distance );
	}
	const bool			  academy	  = a.GetGameTitle( ) == GAME_JK3 && b.GetGameTitle( ) == GAME_JK3;
	const int			  styles[]	  = { academy ? LockStyleJK3( a ) : 0, academy ? LockStyleJK3( b ) : 0 };
	const bool			  pairedStyle = styles[ 0 ] >= 6 || styles[ 1 ] >= 6;
	const bool			  top		  = first == LOCK_BF2;
	const bool			  secondPose  = cut == LS_A_TL2BR || cut == LS_A_BL2TR || cut == LS_A_R2L;
	idStr				  clips[ 2 ];
	bool				  increment[ 2 ] = { };
	const float			  ideal = ( pairedStyle ? 46.0f
									: top		? 32.0f
												: 48.0f ) +
								  ( gameLocal.isMultiplayer ? 0.0f
															: a.spawnArgs.GetFloat( "saberLockDistanceOffset" ) +
																  b.spawnArgs.GetFloat( "saberLockDistanceOffset" ) );
	idActor				 *actors[] = { &a, &b };
	const saberLockPose_t poses[]  = { first, LockPair( first ) };
	for ( int i = 0; i < 2; ++i ) {
		idActor		&actor	 = *actors[ i ];
		const idVec3 forward = actor.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( actor ).viewAngles.ToForward( )
															  : actor.viewAxis[ 0 ];
		const idAnimBlend *torso	 = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		const int		   remaining = torso->GetEndTime( ) - gameLocal.time;
		if ( !gameLocal.isMultiplayer && remaining > 300 &&
			 !idStr::Icmp( torso->AnimFullName( ), "BOTH_A2_STABBACK1" ) ) {
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_LOCK_BACKSTAB actor=%s remaining=%d move=%d\n", actor.GetName( ), remaining,
								  controllers[ i ] ? int( controllers[ i ]->current ) : int( LS_NONE ) );
			}
			return false;
		}
		idActor &opponent = *actors[ 1 - i ];
		if ( !controllers[ i ] || controllers[ i ]->Paired( ) || actor.health <= 0 || actor.IsHidden( ) ) {
			return RejectLock( actor, opponent, "unavailable" );
		}
		if ( actor.GetGameTitle( ) == GAME_JK3 ) {
			const idDict *primary	= ActorHiltJK3( actor, false );
			const idDict *secondary = ActorHiltJK3( actor, true );
			if ( !LockHiltsJK3( gameLocal.isMultiplayer,
								!idStr::Icmp( actor.spawnArgs.GetString( "npc_class" ), "saber_droid" ),
								!primary || primary->GetBool( "lockable", "1" ),
								actor.spawnArgs.GetInt( "sab_mask2" ) != 0 ||
									( gameLocal.isMultiplayer && actor.IsType( jkxNPC::Type ) && secondary &&
									  !actor.spawnArgs.GetInt( "saberHolstered" ) ),
								!secondary || secondary->GetBool( "lockable", "1" ) ) ) {
				return RejectLock( actor, opponent, "hilt" );
			}
		}
		if ( ProtectedSaberPose( actor, true ) ) {
			return RejectLock( actor, opponent, "locked_pose" );
		}
		if ( controllers[ i ]->LockWeaponUntil( ) > gameLocal.time ) {
			return RejectLock( actor, opponent, "weapon_time", controllers[ i ]->LockWeaponUntil( ) - gameLocal.time );
		}
		if ( !gameLocal.isMultiplayer && actor.GetPainDebounceTime( ) > gameLocal.time - 1000 ) {
			return RejectLock( actor, opponent, "pain", actor.GetPainDebounceTime( ) + 1000 - gameLocal.time );
		}
		if ( pairedStyle ) {
			const bool alternate = styles[ 0 ] == styles[ 1 ] && ( secondPose != ( i == 1 ) );
			clips[ i ] = va( "BOTH_LK_%s_%s_%c_L_%d", LockFamilyJK3( styles[ i ] ), LockFamilyJK3( styles[ 1 - i ] ),
							 top ? 'T' : 'S', alternate ? 2 : 1 );
			increment[ i ] = IncrementLockJK3( styles[ i ], styles[ 1 - i ], top );
		} else {
			clips[ i ] = LockClip( poses[ i ] );
		}
		if ( !actor.GetAnimator( )->GetAnim( clips[ i ].c_str( ) ) ) {
			return RejectLock( actor, opponent, "missing_clip" );
		}
		if ( gameLocal.isMultiplayer ) {
			// Both arena InFront checks ignore elevation and view pitch.
			idVec3 planar = i ? -direction : direction;
			planar.z	  = 0.0f;
			planar.Normalize( );
			const bool		   player = actor.IsType( jkxMultiplayerPlayer::Type );
			const idAnimBlend *legs	  = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
			const char		  *clip	  = legs->AnimFullName( );
			const bool		   ready =
				player ? static_cast<jkxMultiplayerPlayer &>( actor ).CanLockSaber( )
					   : actor.IsType( jkxNPC::Type ) &&
							 NPCLockReadyJK3MP(
								 actor.spawnArgs.GetBool( "saber_active" ), actor.spawnArgs.GetBool( "saberInFlight" ),
								 actor.spawnArgs.GetInt( "forceHandExtend" ), jk2::CrouchPose( clip ),
								 InSpecialJump( clip ) ||
									 ( SpecialJumpJK3( clip ) && idStr::Icmp( clip, "BOTH_ALORA_FLIP_B" ) ),
								 !legs->IsDone( gameLocal.time ) && !idStr::Icmpn( clip, "BOTH_ROLL_", 10 ) );
			const float yaw = player ? static_cast<idPlayer &>( actor ).viewAngles.yaw : forward.ToYaw( );
			if ( !ready || idAngles( 0, yaw, 0 ).ToForward( ) * planar <= 0.4f ) {
				return RejectLock( actor, opponent, "duel" );
			}
		} else if ( !jk2::ActorInFOV( actor, opponent, forward, 40.0f, 180.0f, d_saberBattleLog.GetBool( ) ) ) {
			return RejectLock( actor, opponent, "facing" );
		}
	}
	float pitch = idMath::ClampFloat( -30.0f, 30.0f, ( StandingTop( a ) - StandingTop( b ) ) * 1.25f );
	if ( gameLocal.isMultiplayer ) {
		// In the arena only yaw is corrected on the initiator.
		pitch = a.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( a ).viewAngles.pitch
										   : a.viewAxis[ 0 ].ToAngles( ).pitch;
	} else if ( a.IsType( idPlayer::Type ) ) {
		pitch = idMath::ClampFloat( pitch - 10.0f, pitch + 10.0f, static_cast<idPlayer &>( a ).viewAngles.pitch );
	} else if ( b.IsType( idPlayer::Type ) ) {
		pitch = -idMath::ClampFloat( -pitch - 10.0f, -pitch + 10.0f, static_cast<idPlayer &>( b ).viewAngles.pitch );
	}
	const int waitUntil =
		gameLocal.isMultiplayer ? gameLocal.time + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) : 0;
	const int firstFrames = a.GetAnimator( )->NumFrames( a.GetAnimator( )->GetAnim( clips[ 0 ] ) );
	for ( int i = 0; i < 2; ++i ) {
		jkxSaberMoveController &controller = *controllers[ i ];
		idActor				   &actor	   = *actors[ i ];
		if ( controller.Committed( ) && d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_REPLACE actor=%s old=%s new=%s end=%d time=%d event=saber_lock\n",
							  actor.GetName( ), saberMoveData[ controller.current ].name, clips[ i ].c_str( ),
							  controller.endTime, gameLocal.time );
		}
		controller.Reset( );
		controller.SetSaberMove( LS_NONE );
		controller.ClearBladeHistory( );
		controller.partner	 = actors[ 1 - i ];
		controller.lockPose	 = poses[ i ];
		controller.lockClipJK3	= pairedStyle ? clips[ i ].c_str( ) : "";
		controller.incrementJK3 = increment[ i ];
		// JK2 SP copies the attacker's frame advance onto the paired clip.
		const int	frames = !academy && !gameLocal.isMultiplayer
								 ? firstFrames
								 : actor.GetAnimator( )->NumFrames( actor.GetAnimator( )->GetAnim( clips[ i ] ) );
		const float start =
			pairedStyle && increment[ i ] == ( i == 1 ) ? ( fraction == 0.85f ? 0.15f : 1.0f - fraction ) : fraction;
		controller.lockFrame = LockEntryFrame( academy, gameLocal.isMultiplayer, i == 1, frames, start );
		if ( gameLocal.isMultiplayer ) {
			controller.weaponReadyAfterLock = waitUntil;
		}
		controller.saberLockHits  = 0;
		controller.lockPairMP = gameLocal.isMultiplayer && pairedStyle
									? PairedPoseJK3MP( Max( 0, styles[ i ] - 5 ), Max( 0, styles[ 1 - i ] - 5 ), top,
													   styles[ 0 ] == styles[ 1 ] && ( secondPose != ( i == 1 ) ) )
									: 0;
		controller.lockSampleTime = -1;
		controller.networkRelease = 0;
		controller.lockBlendFrom  = controller.lockFrame;
		controller.lockBlendStart = gameLocal.time;
		controller.saberLockTime  = gameLocal.time + 10000;
		if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
			actor.spawnArgs.SetInt( "saberLockTime", controller.saberLockTime );
			if ( actor.IsType( jkxNPC::Type ) ) {
				actor.spawnArgs.SetInt( "saberMove", LS_NONE );
				actor.spawnArgs.SetInt( "weaponUntil", waitUntil );
			}
		}
		controller.nextPress = gameLocal.time + 100;
		controller.pressed =
			actor.IsType( idPlayer::Type ) && ( static_cast<idPlayer &>( actor ).usercmd.buttons & BUTTON_ATTACK );
		idVec3		   towardPeer = actors[ 1 - i ]->GetPhysics( )->GetOrigin( ) - actor.GetPhysics( )->GetOrigin( );
		const float	   remaining  = towardPeer.Normalize( );
		// Raven's WP_SabersCheckLock2 splits the initial error in half. The first hull
		// can hit a wall, so the second fighter takes the entire remaining correction.
		const float	   travel	  = i ? remaining - ideal : ( distance - ideal ) * 0.5f;
		const idAngles facing( i ? -pitch : pitch, ( i ? -direction : direction ).ToYaw( ), 0 );
		AlignLock( actor, *actors[ 1 - i ], towardPeer, travel, facing );
		controller.ShowFrame( actor );
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_LOCK_ALIGN t=%d actors=%s,%s ideal=%.3f actual=%.3f pitch=%.3f,%.3f\n", gameLocal.time,
						  a.GetName( ), b.GetName( ), ideal,
						  ( a.GetPhysics( )->GetOrigin( ) - b.GetPhysics( )->GetOrigin( ) ).Length( ), pitch, -pitch );
		gameLocal.Printf( "SABER_LOCK time=%d actors=%s,%s clips=%s,%s frame=%d\n", gameLocal.time, a.GetName( ),
						  b.GetName( ), clips[ 0 ].c_str( ), clips[ 1 ].c_str( ), controllers[ 0 ]->lockFrame );
	}
	return true;
}

static idModeCVar g_saberLockRandomNess( "g_saberLockRandomNess", "2", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE, "2",
										 CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_SERVERCHEAT,
										 "Academy campaign lock frequency or multiplayer extra pressure per tap" );

static int PlayerLockTapJK3MP( const jkxMultiplayerPlayer &player ) {
	const idDict *primary	 = ActorHiltJK3( player, false );
	const idDict *secondary	 = player.spawnArgs.GetInt( "sab_mask2" ) ? ActorHiltJK3( player, true ) : NULL;
	const bool	  recovering = player.ForceGlowStateMP( ).enhancement.rageRecovery > gameLocal.time;
	// Prediction assumes the weaker draw. Only the server consumes RNG.
	const bool weak = recovering && ( gameLocal.isClient || jk2::RandomInteger( gameLocal.random, 2 ) );
	return LockTapJK3MP( player.SaberStyle( ), player.RageActiveMP( ) ? player.ForceRank( "force_rage_level" ) : 0,
						 weak, primary ? primary->GetInt( "lockBonus" ) : 0,
						 secondary ? secondary->GetInt( "lockBonus" ) : 0 );
}

bool jkxSaberMoveController::PushSaberLock( int rank ) {
	const int hits = LockPushHitsMP( rank );
	if ( !gameLocal.isMultiplayer || !Paired( ) || !lockFrame || saberLockTime <= gameLocal.time || !hits ) {
		return false;
	}
	// The impulse replay supplies unacknowledged pressure after every snapshot.
	// The 1500 ms cooldown exceeds the command replay window.
	if ( gameLocal.isClient ) {
		// RunFrame delivers reliable impulses before either player's Think.
		// Only attack button edges depend on which fighter resolves first.
		// Delaying the second fighter's Push by one tick would also delay
		// the predicted break and both animation deadlines.
		lockPushTime = gameLocal.time;
		lockPushHits = hits;
	} else {
		saberLockHits += hits;
	}
	return true;
}

int jkxSaberMoveController::Pressure( idActor &actor, bool &push ) {
	bool attack;
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP && actor.IsType( jkxNPC::Type ) ) {
		attack = static_cast<jkxNPC &>( actor ).JediLockAttackJK3MP( saberLockTime - gameLocal.time );
		if ( attack && !pressed ) {
			const idDict &args	  = actor.spawnArgs;
			const idDict *primary = ActorHiltJK3( actor, false );
			const idDict *second  = args.GetInt( "saberHolstered" ) ? NULL : ActorHiltJK3( actor, true );
			const int	  rage	  = args.GetBool( "force_rage" ) ? args.GetInt( "force_rage_level" ) : 0;
			const bool	  weak =
				args.GetInt( "forceRageRecoveryTime" ) > gameLocal.time && jk2::RandomInteger( gameLocal.random, 2 );
			const int tap =
				LockTapJK3MP( LockStyleJK3( actor ), rage, weak, primary ? primary->GetInt( "lockBonus" ) : 0,
							  second ? second->GetInt( "lockBonus" ) : 0 );
			const int range = SaberLockRangeJK3( g_saberLockRandomNess.GetInteger( ) );
			const int bonus = range ? jk2::RandomInteger( gameLocal.random, range + 1 ) : 0;
			saberLockHits	= BankLockTapJK3MP( saberLockHits, tap, range != 0, bonus );
		}
		pressed = attack;
		return LockPressureJK3MP( saberLockHits, actor.spawnArgs.GetInt( "saber_offense" ) );
	}
	if ( actor.IsType( idPlayer::Type ) ) {
		attack = ( static_cast<idPlayer &>( actor ).usercmd.buttons & BUTTON_ATTACK ) != 0;
		if ( gameLocal.isMultiplayer ) {
			const jkxMultiplayerPlayer &player	= static_cast<const jkxMultiplayerPlayer &>( actor );
			const int					offense = player.ForceRank( "saber_offense" );
			if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
				if ( attack && !pressed ) {
					const int tap	= PlayerLockTapJK3MP( player );
					const int range = SaberLockRangeJK3( g_saberLockRandomNess.GetInteger( ) );
					const int bonus = range ? jk2::RandomInteger( gameLocal.random, range + 1 ) : 0;
					saberLockHits	= BankLockTapJK3MP( saberLockHits, tap, range != 0, bonus );
				}
				pressed = attack;
				return LockPressureJK3MP( saberLockHits, offense );
			}
			return SaberLockPressure( attack, pressed, saberLockHits, offense );
		}
	} else {
		if ( gameLocal.time < nextPress ) {
			return -1;
		}
		nextPress					 = gameLocal.time + 100;
		const int			   seed	 = gameLocal.random.GetSeed( );
		const jk2::lockInput_t input =
			static_cast<jkxJedi &>( actor ).LockInput( saberLockTime - gameLocal.time, pressed );
		if ( d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_LOCK_INPUT t=%d actor=%s held=%d request=%d seed=%d\n", gameLocal.time,
							  actor.GetName( ), int( pressed ), int( input ), seed );
		}
		push   = input == jk2::lockInput_t::PUSH && actor.spawnArgs.GetInt( "pushDebounce" ) <= gameLocal.time;
		attack = input == jk2::lockInput_t::ATTACK;
	}
	const bool tap = attack && !pressed;
	pressed		   = attack;
	return tap ? SaberLockStrength( actor ) : -1;
}

// PM_SaberLockBreak uses SETANIM_FLAG_HOLD on both channels, including the last frame.
static int LockReleaseDuration( const idAnimator &animator, int animation ) {
	const idMD5Anim *clip = animator.GetAnim( animation )->MD5Anim( 0 );
	if ( !clip || clip->FrameRate( ) <= 0 ) {
		return animator.AnimLength( animation );
	}
	const int frameTime = ( 1000 + clip->FrameRate( ) - 1 ) / clip->FrameRate( );
	return clip->NumFrames( ) * frameTime;
}

void jkxSaberMoveController::PlayLockRelease( idActor &actor, const lockRelease_t &release ) {
	idAnimator &anim = *actor.GetAnimator( );
	releaseAnim		 = GrabAnimation( anim, release.clip );
	if ( releaseAnim ) {
		// G_CheckClampUcmd hands the victim to PM_GettingUpFromKnockDown.
		// Only one owner may drive both the fall and the get-up. Leaving the
		// release controller active would put the falling pose back next tick.
		if ( UsesAcademyReturns( actor ) && release.move == LS_NONE ) {
			const bool extraHold = !idStr::Icmp( release.clip, "BOTH_KNOCKDOWN2" );
			const int  fall		 = extraHold ? 2 : ReleaseFallJK3( release.clip );
			bool	   accepted	 = false;
			if ( fall && actor.IsType( idPlayer::Type ) ) {
				idPlayer &player = static_cast<idPlayer &>( actor );
				if ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
					accepted = static_cast<jkxWeaponSaber *>( player.weapon )->PlayThrowReaction( release.clip );
					if ( accepted && extraHold ) {
						// Kyle's first grapple and a staff knockdown have the same
						// extended player hold. The airborne throw does not.
						player.spawnArgs.SetInt( "staffFallPose", releaseAnim );
					}
				}
			} else if ( fall && actor.IsType( jkxJedi::Type ) ) {
				accepted = static_cast<jkxJedi &>( actor ).PlayReleaseFallJK3(
					release.clip, fall, LockReleaseDuration( anim, releaseAnim ) );
			}
			if ( accepted ) {
				releaseAnim = 0;
				releaseEnd	= 0;
				return;
			}
		}
		anim.PlayAnim( ANIMCHANNEL_TORSO, releaseAnim, gameLocal.time, 0 );
		anim.PlayAnim( ANIMCHANNEL_LEGS, releaseAnim, gameLocal.time, 0 );
		releaseEnd = gameLocal.time + LockReleaseDuration( anim, releaseAnim );
		SetSaberMove( release.move );
		if ( release.move != LS_NONE ) {
			startTime = gameLocal.time;
			endTime	  = releaseEnd;
		}
	}
}

void jkxSaberMoveController::BreakSaberLock( idActor &actor, saberLockResult_t result, bool winner, bool animate,
											 lockFinisher_t finisher, bool superBreakSP ) {
	const saberLockPose_t playing  = PlayingLock( actor );
	const idStr			  heldClip = HeldLockClip( );
	const bool			  academy  = !lockClipJK3.IsEmpty( );
	if ( gameLocal.isMultiplayer ) {
		if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
			actor.spawnArgs.Delete( "saberLockTime" );
			if ( actor.IsType( jkxNPC::Type ) ) {
				actor.spawnArgs.Delete( "weaponUntil" );
				actor.spawnArgs.SetInt( "saberMove", LS_READY );
			}
		}
		weaponReadyAfterLock = 0;
		lockPairMP			 = 0;
		networkRelease		 = 0;
		predictedBreak		 = 0;
		pendingLockTaps.Clear( );
	}
	lockClipJK3.Clear( );
	incrementJK3 = false;
	if ( animate && actor.IsType( jkxJedi::Type ) && result != LOCK_STALEMATE && winner &&
		 partner.GetEntity( ) != NULL ) {
		actor.spawnArgs.SetInt( "lock_won_enemy", gameLocal.GetSpawnId( partner.GetEntity( ) ) );
	}
	partner					   = NULL;
	lockPose				   = LOCK_NONE;
	ClearBladeHistory( );
	releaseEnd	= 0;
	releaseDisplayOffset = 0;
	releaseAnim = 0;
	if ( !animate || actor.health <= 0 || actor.IsHidden( ) ) {
		idAnimator &anim = *actor.GetAnimator( );
		const int	held = anim.GetAnim( heldClip );
		for ( int i = 0; i < 2; ++i ) {
			const int channel = i ? ANIMCHANNEL_TORSO : ANIMCHANNEL_LEGS;
			if ( held && anim.CurrentAnim( channel )->AnimNum( ) == held ) {
				anim.Clear( channel, gameLocal.time, 0 );
			}
		}
		return;
	}
	// PM_SaberLockBreak issues EV_JUMP on the initiator and on both sides of a stalemate.
	if ( winner || result == LOCK_STALEMATE ) {
		const char *voice =
			actor.IsType( idPlayer::Type ) ? jkx::SaberJumpSample( actor ) : actor.spawnArgs.GetString( "snd_jump" );
		if ( *voice ) {
			const idSoundShader *sound	  = declManager->FindSound( voice );
			int					 duration = 0;
			if ( sound && actor.StartSoundShader( sound, SND_CHANNEL_ANY, 0, false, &duration ) &&
				 d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_LOCK_VOICE t=%d actor=%s sample=%s duration=%d\n", gameLocal.time,
								  actor.GetName( ), voice, duration );
			}
		}
	}
	idAnimator &anim = *actor.GetAnimator( );

	if ( playing != LOCK_NONE ) {
		if ( academy || superBreakSP ) {
			// Both L_1 and L_2 map to the first result set. Legacy single
			// locks use the same superbreak clips for either winding.
			idStr release =
				academy ? heldClip.Left( heldClip.Length( ) - 3 )
						: idStr( playing == LOCK_BF1 || playing == LOCK_BF2 ? "BOTH_LK_S_S_T_" : "BOTH_LK_S_S_S_" );
			release += superBreakSP ? "SB_1_" : "B_1_";
			release += winner ? "W" : "L";
			PlayLockRelease( actor, { release.c_str( ), LS_NONE } );
			if ( academy && superBreakSP && !winner && releaseAnim ) {
				releaseEnd += 250;
			}
		} else if ( actor.GetGameTitle( ) == GAME_JK3 && playing == LOCK_CCW && winner &&
					finisher != LOCK_FINISH_NONE ) {
			PlayLockRelease( actor, { "BOTH_A1_BR_TL", LS_NONE } );
		} else {
			PlayLockRelease( actor, LockRelease( playing, result, winner, finisher ) );
		}
		if ( releaseAnim && winner && finisher == LOCK_FINISH_HAND ) {
			weaponReadyAfterLock = releaseEnd + 500;
		}
	}
	if ( !winner && result != LOCK_STALEMATE ) {
		actor.SetPainDebounceTime(
			Max( gameLocal.time, releaseAnim ? releaseEnd : anim.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) ) +
			500 );
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_RELEASE t=%d actor=%s result=%d initiator=%d clipEnd=%d painUntil=%d advantage=%d\n",
						  gameLocal.time, actor.GetName( ), int( result ), int( winner ), releaseEnd,
						  actor.GetPainDebounceTime( ), actor.spawnArgs.GetInt( "lock_won_enemy" ) );
	}
}

// Only the server advances a pair. Send animation-relative frames and clip
// identities so a client's local animation indices never enter the protocol.
static const lockRelease_t duelReleases[] = { { "", LS_NONE },
											  { "BOTH_A3_T__B_", LS_A_T2B },
											  { "BOTH_K1_S1_T_", LS_K1_T_ },
											  { "BOTH_CWCIRCLEBREAK", LS_NONE },
											  { "BOTH_CCWCIRCLEBREAK", LS_NONE },
											  { "BOTH_KNOCKDOWN1", LS_NONE },
											  { "BOTH_KNOCKDOWN1", BrokenParryMP( false, LS_H1_BL ) },
											  { "BOTH_KNOCKDOWN1", BrokenParryMP( false, LS_H1_BR ) } };
static_assert( sizeof( duelReleases ) / sizeof( duelReleases[ 0 ] ) == 8 );

// Preview only our own break animation. The paired state, opposing frame,
// displacements and ability to attack again are decided by the server.
bool jkxSaberMoveController::PredictLockPose( idPlayer &player ) {
	idActor *other = partner.GetEntity( );
	if ( !other || !player.IsLocalClient( ) ) {
		return false;
	}
	if ( !gameLocal.isNewFrame ) {
		return predictedBreak != 0;
	}
	const bool attack = ( player.usercmd.buttons & BUTTON_ATTACK ) != 0;
	if ( attack && !pressed ) {
		pendingLockTaps.Append(
			LockTapTime( gameLocal.time, gameLocal.msec, player.entityNumber, other->entityNumber ) );
	}
	pressed			   = attack;
	idAnimator &anim   = *player.GetAnimator( );
	const int	frames = anim.NumFrames( anim.GetAnim( HeldLockClip( ) ) );
	const jkxMultiplayerPlayer &fighter = static_cast<const jkxMultiplayerPlayer &>( player );
	const int					offense = fighter.ForceRank( "saber_offense" );
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
		const bool increment	 = lockClipJK3.IsEmpty( ) ? LockStep( lockPose, 1 ) > 0 : incrementJK3;
		const int  authoritative = lockFrame;
		const int  tap			 = pendingLockTaps.Num( ) ? PlayerLockTapJK3MP( fighter ) : 0;
		lockFrame				 = PredictLockFrameJK3MP(
			increment, frames, authoritative, saberLockHits, offense, tap, pendingLockTaps.Ptr( ),
			pendingLockTaps.Num( ), gameLocal.time, saberLockTime, lockSnapshotTime, gameLocal.msec, lockPushTime,
			lockPushHits, SaberLockRangeJK3( gameLocal.serverInfo.GetInt( "g_saberLockRandomNess", "2" ) ) != 0 );
		ShowFrame( player );
		lockFrame = authoritative;
		return true;
	}
	int start = PredictLockBreak( lockPose, frames, lockFrame, saberLockHits, offense, pendingLockTaps.Ptr( ),
								  pendingLockTaps.Num( ), gameLocal.time, saberLockTime, lockSnapshotTime,
								  gameLocal.msec, lockPushTime, lockPushHits );
	// Expiry uses the resolving actor's orientation on both participants.
	saberLockPose_t release = lockPose;
	if ( !start && gameLocal.time >= saberLockTime ) {
		start = saberLockTime;
		if ( player.entityNumber > other->entityNumber ) {
			release = LockPair( lockPose );
		}
	}
	if ( !start ) {
		predictedBreak = 0;
		return false;
	}
	const int clip = anim.GetAnim( duelReleases[ release ].clip );
	if ( !clip ) {
		return false;
	}
	const int channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
	for ( int channel : channels ) {
		if ( anim.CurrentAnim( channel )->AnimNum( ) != clip ) {
			anim.PlayAnim( channel, clip, gameLocal.time, 0 );
		}
		anim.CurrentAnim( channel )->SetStartTime( start );
	}
	if ( predictedBreak != start && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		const bool seek = predictedBreak && predictedRelease == release;
		gameLocal.Printf( "JKX_BREAK_%s slot=%d release=%d start=%d until=%d torso=%s legs=%s\n",
						  seek ? "SEEK" : "PREVIEW", player.entityNumber, int( release ), start,
						  start + LockReleaseDuration( anim, clip ),
						  anim.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
						  anim.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
	}
	predictedRelease = release;
	predictedBreak = start;
	return true;
}

static const char *DuelClipJK3MP( int group, const char *suffix ) {
	static const char *const families[] = { "S", "DL", "ST" };
	return va( "BOTH_LK_%s_%s_%c_%s", families[ group / 6 ], families[ ( group / 2 ) % 3 ], ( group & 1 ) ? 'T' : 'S',
			   suffix );
}

static lockRelease_t DuelReleaseMP( int result ) {
	if ( result <= 7 ) {
		return duelReleases[ result ];
	}
	if ( result < 12 ) {
		static const lockRelease_t losses[] = { { "BOTH_BF1BREAK", LS_NONE },
												{ "BOTH_KNOCKDOWN4", LS_NONE },
												{ "BOTH_V1_BL_S1", LS_V1_BL },
												{ "BOTH_V1_BR_S1", LS_V1_BR } };
		return losses[ result - 8 ];
	}
	static const char *const endings[] = { "B_1_L", "B_1_W", "SB_1_L", "SB_1_W" };
	return { DuelClipJK3MP( ( result - 12 ) / 4, endings[ result & 3 ] ), LS_NONE };
}

int jkxSaberMoveController::LockChain( ) const {
	// ReadHeldMove ignores the attack chain while a lock owns both channels.
	// Use just that byte for Academy poses, keeping the Outcast payload intact.
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
		if ( Paired( ) ) {
			return lockPairMP | ( incrementJK3 ? 64 : 0 );
		}
		if ( networkRelease > 7 && releaseEnd > gameLocal.time ) {
			return networkRelease;
		}
	}
	return Min( 255, ChainCount( ) );
}

void jkxSaberMoveController::WriteLock( idBitMsgDelta &msg ) const {
	const int release = releaseEnd > gameLocal.time ? networkRelease : 0;
	msg.WriteBits( lockPose, 3 );
	if ( Paired( ) ) {
		msg.WriteLong( partner.GetSpawnId( ) );
		msg.WriteLong( saberLockTime );
		msg.WriteShort( lockFrame );
		msg.WriteBits( idMath::ClampInt( 0, 15, saberLockHits ), 4 );
	} else {
		msg.WriteBits( Min( release, 7 ), 3 );
		if ( release ) {
			msg.WriteLong( releaseEnd );
		}
	}
}

jkxSaberMoveController::lockSnapshot_t jkxSaberMoveController::LockSnapshot( const idBitMsgDelta &msg ) {
	lockSnapshot_t state = { };
	state.pose			 = msg.ReadBits( 3 );
	if ( state.pose ) {
		state.other	   = msg.ReadLong( );
		state.deadline = msg.ReadLong( );
		state.frame	   = msg.ReadShort( );
		state.hits	   = msg.ReadBits( 4 );
	} else {
		state.release = msg.ReadBits( 3 );
		if ( state.release ) {
			state.deadline = msg.ReadLong( );
		}
	}
	return state;
}

bool jkxSaberMoveController::ReadLock( const lockSnapshot_t &state, int chain, jkxSaberMoveController *controller,
									   idPlayer *player ) {
	const bool academy = gameLocal.GameVariant( ) == gameVariant_t::JK3MP;
	const int  pose	   = state.pose;
	if ( pose ) {
		const int other	   = state.other;
		const int deadline = state.deadline;
		const int frame	   = state.frame;
		const int hits	   = state.hits;
		const int code	   = academy ? chain & 63 : 0;
		if ( code > 36 || pose > LOCK_CCW || !controller || !player ) {
			return false;
		}
		const idStr paired = code ? DuelClipJK3MP( ( code - 1 ) / 2, code % 2 ? "L_1" : "L_2" ) : "";
		const char *clip   = code ? paired.c_str( ) : LockClip( static_cast<saberLockPose_t>( pose ) );
		if ( frame < 0 || !player->GetAnimator( )->GetAnim( clip ) ) {
			return false;
		}
		const bool entering		 = controller->lockPose != pose || controller->saberLockTime != deadline ||
								   controller->partner.GetSpawnId( ) != other || controller->lockClipJK3 != paired;
		controller->lockClipJK3	 = paired;
		controller->lockPairMP	 = code;
		controller->incrementJK3 = code && ( chain & 64 );
		if ( entering || controller->lockFrame != frame ) {
			controller->lockBlendFrom  = entering ? frame : controller->lockFrame;
			controller->lockBlendStart = gameLocal.time;
			if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf( "JKX_LOCK slot=%d pose=%d frame=%d deadline=%d\n", player->entityNumber, pose, frame,
								  deadline );
			}
		}
		if ( entering ) {
			controller->lockPushTime = 0;
			controller->pendingLockTaps.Clear( );
			controller->predictedBreak = 0;
			controller->pressed		   = ( player->usercmd.buttons & BUTTON_ATTACK ) != 0;
		}
		while ( controller->pendingLockTaps.Num( ) && controller->pendingLockTaps[ 0 ] <= gameLocal.time ) {
			controller->pendingLockTaps.RemoveIndex( 0 );
		}
		controller->Reset( );
		controller->SetSaberMove( LS_NONE );
		controller->releaseDisplayOffset = 0;
		controller->releaseEnd			 = 0;
		controller->networkRelease = 0;
		controller->partner		   = NULL;
		controller->partner.SetSpawnId( other );
		controller->lockPose	  = static_cast<saberLockPose_t>( pose );
		controller->lockFrame	  = frame;
		controller->saberLockTime = deadline;
		controller->saberLockHits = hits;
		controller->lockSnapshotTime = gameLocal.time;
		controller->lockPushHits	 = 0;
		if ( !controller->predictedBreak ) {
			controller->ShowFrame( *player );
		}
		return true;
	}
	const int release = academy && state.release == 7 && chain >= 8 && chain <= 83 ? chain : state.release;
	const int until	  = state.deadline;
	if ( !controller || !player ) {
		return false;
	}
	const int  preview		   = controller->predictedBreak;
	const bool confirmed	   = preview && release && release == controller->predictedRelease;
	controller->predictedBreak = 0;
	if ( controller->Paired( ) ) {
		controller->BreakSaberLock( *player, LOCK_STALEMATE, false, false );
		controller->Reset( );
	}
	// Snapshot decoding rewinds gameLocal.time. Never replay a break already
	// finished on the presentation clock, or fall through to its held move.
	// Remote breaks follow the snapshot timeline. Only the owner has
	// already simulated commands up to realClientTime.
	const bool remoteBreak = release && !DuelFallMP( release ) && !player->IsLocalClient( );
	if ( release && !remoteBreak && until <= gameLocal.realClientTime ) {
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_BREAK_LATE slot=%d release=%d until=%d snapshot=%d present=%d preview=%d\n",
							  player->entityNumber, release, until, gameLocal.time, gameLocal.realClientTime, preview );
			if ( confirmed ) {
				gameLocal.Printf( "JKX_UNLOCK slot=%d release=%d until=%d\n", player->entityNumber, release, until );
			}
		}
		return true;
	}
	if ( release && until > gameLocal.time ) {
		if ( controller->releaseEnd != until || controller->networkRelease != release ) {
			controller->releaseDisplayOffset = remoteBreak ? Max( 0, gameLocal.realClientTime - gameLocal.time ) : 0;
			if ( confirmed ) {
				controller->releaseAnim = player->GetAnimator( )->GetAnim( DuelReleaseMP( release ).clip );
				controller->SetSaberMove( DuelReleaseMP( release ).move );
			} else {
				controller->PlayLockRelease( *player, DuelReleaseMP( release ) );
			}
			if ( controller->releaseAnim && !DuelFallMP( release ) ) {
				idAnimator &anim	   = *player->GetAnimator( );
				const int	begin =
					until - ReleaseHoldJK3MP( release ) - LockReleaseDuration( anim, controller->releaseAnim );
				controller->startTime  = begin;
				const int displayStart = begin + controller->releaseDisplayOffset;
				anim.CurrentAnim( ANIMCHANNEL_TORSO )->SetStartTime( displayStart );
				anim.CurrentAnim( ANIMCHANNEL_LEGS )->SetStartTime( displayStart );
				if ( remoteBreak && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
					gameLocal.Printf( "JKX_BREAK_REMOTE slot=%d release=%d start=%d until=%d torso=%s legs=%s\n",
									  player->entityNumber, release, begin, until,
									  anim.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
									  anim.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
				}
			}
			controller->networkRelease = release;
			controller->releaseEnd	   = until;
			controller->endTime		   = until;
			if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf( "JKX_UNLOCK slot=%d release=%d until=%d\n", player->entityNumber, release, until );
			}
		}
		return true;
	}
	if ( controller->networkRelease ) {
		controller->networkRelease = 0;
		controller->releaseDisplayOffset = 0;
		controller->releaseEnd			 = 0;
		controller->Reset( );
	}
	return false;
}

void jkxSaberMoveController::ReleaseDuel( idActor &actor, idActor &other, int result, bool shove ) {
	BreakSaberLock( actor, LOCK_STALEMATE, false, false );
	networkRelease = result;
	PlayLockRelease( actor, DuelReleaseMP( result ) );
	if ( releaseAnim ) {
		releaseEnd += ReleaseHoldJK3MP( result );
		endTime = releaseEnd;
	}
	const bool lost = DuelFallMP( result );
	if ( lost && actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer &>( actor ).RememberPusher( &other );
		releaseEnd = static_cast<jkxMultiplayerPlayer &>( actor ).KnockDown( );
		endTime	   = releaseEnd;
	}
	if ( actor.IsType( jkxNPC::Type ) ) {
		actor.spawnArgs.SetInt( "saberLockRelease", releaseEnd );
		actor.spawnArgs.SetInt( "weaponUntil", releaseEnd );
	}
	if ( shove ) {
		idVec3 away = actor.GetPhysics( )->GetOrigin( ) - other.GetPhysics( )->GetOrigin( );
		away.Normalize( );
		away *= lost ? 320.0f : 160.0f;
		away.z = lost ? 100.0f : 150.0f;
		actor.GetPhysics( )->SetLinearVelocity( away );
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_UNLOCK slot=%d release=%d until=%d\n", actor.entityNumber, result, releaseEnd );
	}
}

bool jkxSaberMoveController::UpdateSaberLock( idActor &actor, bool interrupted ) {
	if ( !Paired( ) ) {
		if ( interrupted ) {
			releaseEnd = 0;
		}
		const int displayEnd = releaseEnd ? releaseEnd + releaseDisplayOffset : 0;
		if ( gameLocal.time >= displayEnd || releaseAnim == 0 ) {
			// PM_WeaponLightsaber starts a new attack from ready when the lock cleared saberMove.
			if ( current == LS_NONE || DuelFallMP( networkRelease ) || networkRelease > 7 ) {
				networkRelease = 0;
				Reset( );
			}
			return false;
		}
		idAnimator &anim = *actor.GetAnimator( );
		if ( !anim.GetAnim( releaseAnim ) ) {
			releaseEnd	= 0;
			releaseAnim = 0;
			Reset( );
			return false;
		}
		const int begin = displayEnd - ReleaseHoldJK3MP( networkRelease ) - LockReleaseDuration( anim, releaseAnim );
		for ( int i = 0; i < 2; ++i ) {
			const int channel = i ? ANIMCHANNEL_TORSO : ANIMCHANNEL_LEGS;
			if ( anim.CurrentAnim( channel )->AnimNum( ) != releaseAnim ) {
				anim.PlayAnim( channel, releaseAnim, gameLocal.time, 0 );
				anim.CurrentAnim( channel )->SetStartTime( begin );
			}
		}
		return true;
	}
	if ( gameLocal.isClient && gameLocal.isMultiplayer ) {
		if ( interrupted ) {
			BreakSaberLock( actor, LOCK_STALEMATE, false, false );
			return false;
		}
		if ( !actor.IsType( jkxMultiplayerPlayer::Type ) || !PredictLockPose( static_cast<idPlayer &>( actor ) ) ) {
			ShowFrame( actor );
		}
		return true;
	}
	idActor				   *other  = partner.GetEntity( );
	jkxSaberMoveController *peer   = HeldController( other );
	const bool				linked = peer && peer->Paired( ) && peer->partner.GetEntity( ) == &actor;
	if ( !gameLocal.isMultiplayer && KyleGrabPair( lockClipJK3 ) ) {
		const bool victim	 = lockPose == LOCK_BF2;
		const bool throwGrab = lockClipJK3 == "BOTH_PLAYER_PA_3";
		idAnimator &anim	  = *actor.GetAnimator( );
		const int	clip	  = GrabAnimation( anim, lockClipJK3 );
		if ( interrupted || !linked || actor.health <= 0 || other->health <= 0 || other->IsHidden( ) ||
			 gameLocal.inCinematic || !clip || !GrabAnimation( *other->GetAnimator( ), peer->HeldLockClip( ) ) ) {
			if ( linked ) {
				peer->BreakSaberLock( *other, LOCK_STALEMATE, false, false );
			}
			BreakSaberLock( actor, LOCK_STALEMATE, false, false );
			return false;
		}
		for ( int index = 0; index < 2; ++index ) {
			const int channel = index ? ANIMCHANNEL_TORSO : ANIMCHANNEL_LEGS;
			if ( anim.CurrentAnim( channel )->AnimNum( ) != clip ) {
				anim.PlayAnim( channel, clip, gameLocal.time, 0 );
				anim.CurrentAnim( channel )->SetStartTime( lockBlendStart );
			}
		}
		if ( !victim ) {
			return true;
		}
		// Academy g_active.cpp. Only the victim advances damage, once per authored window.
		const int  remaining = saberLockTime - gameLocal.time;
		const int  beats[]	 = { throwGrab ? 3800 : 3150, throwGrab ? 3100 : 1150, throwGrab ? 1650 : 100 };
		const bool player	 = actor.IsType( idPlayer::Type );
		for ( int i = 0; i < 3; ++i ) {
			if ( remaining > beats[ i ] || remaining <= beats[ i ] - 100 || gameLocal.time < nextPress ) {
				continue;
			}
			// The saved input deadline serves as grappleDamageDebounce during a non-contested pair.
			nextPress		  = gameLocal.time + 150;
			const int low[]	  = { player ? 1 : 3, player ? 3 : 5, player ? 5 : 10 };
			const int high[]  = { player ? 3 : 5, player ? 5 : 8, player ? 8 : 20 };
			const int minimum = throwGrab ? ( i == 2 ? ( player ? 3 : 7 ) : ( player ? 2 : 5 ) ) : low[ i ];
			const int maximum = throwGrab ? ( i == 2 ? ( player ? 6 : 12 ) : ( player ? 5 : 8 ) ) : high[ i ];
			int		  damage  = minimum + gameLocal.random.RandomInt( maximum - minimum + 1 );
			if ( throwGrab || i != 2 ) {
				damage = Min( damage, actor.health - 1 );
			}
			if ( damage > 0 ) {
				actor.Damage( other, other, vec3_zero, "academy_melee_damage", damage, INVALID_JOINT );
			}
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "JEDI_GRAB_BEAT t=%d victim=%s index=%d remaining=%d damage=%d\n", gameLocal.time,
								  actor.GetName( ), i, remaining, damage );
			}
			if ( actor.health <= 0 || !Paired( ) ) {
				return false;
			}
		}
		if ( remaining <= 100 ) {
			idVec3 dir = actor.GetPhysics( )->GetOrigin( ) - other->GetPhysics( )->GetOrigin( );
			dir.Normalize( );
			const int finish = other->GetAnimator( )->GetAnim( peer->HeldLockClip( ) );
			peer->BreakSaberLock( *other, LOCK_STALEMATE, false, false );
			if ( finish && peer->saberLockTime > gameLocal.time ) {
				peer->releaseAnim = finish;
				peer->releaseEnd  = peer->saberLockTime;
			}
			if ( player && UsesAcademyReturns( actor ) ) {
				static_cast<idPlayer &>( actor ).StopSaberAttackPose( clip );
			}
			BreakSaberLock( actor, LOCK_STALEMATE, false, false );
			actor.GetPhysics( )->SetLinearVelocity( dir * 100.0f );
			if ( throwGrab && UsesAcademyReturns( actor ) ) {
				actor.spawnArgs.SetInt( "forcePushTime", gameLocal.time + 500 );
			}
			lockRelease_t release = LockRelease( LOCK_BF2, LOCK_STALEMATE, false );
			release.clip		  = throwGrab ? "BOTH_PLAYER_PA_3_FLY" : "BOTH_KNOCKDOWN2";
			release.move		  = LS_NONE;
			PlayLockRelease( actor, release );
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "JEDI_GRAB_END t=%d victim=%s release=%s\n", gameLocal.time, actor.GetName( ),
								  anim.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
			}
		}
		return true;
	}
	const bool invalidDuel = gameLocal.isMultiplayer && linked &&
							 ( actor.GetInstance( ) != other->GetInstance( ) ||
							   ( actor.IsType( idPlayer::Type ) && static_cast<idPlayer &>( actor ).spectating ) ||
							   ( other->IsType( idPlayer::Type ) && static_cast<idPlayer *>( other )->spectating ) ||
							   DuelIsolatedMP( actor, *other ) );
	if ( interrupted || actor.health <= 0 || actor.IsHidden( ) || !actor.spawnArgs.GetBool( "saber_active", "1" ) ||
		 invalidDuel || !linked || other->health <= 0 || other->IsHidden( ) ||
		 !other->spawnArgs.GetBool( "saber_active", "1" ) ) {
		if ( d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_LOCK_INTERRUPTED t=%d actor=%s requested=%d health=%d linked=%d peerHealth=%d "
							  "peerHidden=%d peerActive=%d\n",
							  gameLocal.time, actor.GetName( ), int( interrupted ), actor.health, int( linked ),
							  other ? other->health : 0, int( other && other->IsHidden( ) ),
							  int( other && other->spawnArgs.GetBool( "saber_active", "1" ) ) );
		}
		if ( linked ) {
			peer->BreakSaberLock( *other, LOCK_STALEMATE, false, false );
		}
		const saberLockPose_t orphanPose = !gameLocal.isMultiplayer && !other && !interrupted && actor.health > 0 &&
												   !actor.IsHidden( ) && lockClipJK3.IsEmpty( )
											   ? PlayingLock( actor )
											   : LOCK_NONE;
		BreakSaberLock( actor, LOCK_STALEMATE, false, false );
		if ( orphanPose != LOCK_NONE ) {
			// PM_SaberLocked calls the win animation directly when saberLockEnemy vanished.
			lockRelease_t release = LockRelease( orphanPose, LOCK_STALEMATE, true );
			if ( orphanPose == LOCK_BF2 ) {
				release.move = LS_A_T2B;
			} else if ( orphanPose == LOCK_BF1 ) {
				release.move = LS_K1_T_;
			}
			PlayLockRelease( actor, release );
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_LOCK_ORPHAN t=%d actor=%s clip=%s move=%d end=%d\n", gameLocal.time,
								  actor.GetName( ), release.clip, int( current ), releaseEnd );
			}
			return releaseAnim != 0;
		}
		return false;
	}
	if ( gameLocal.isMultiplayer ) {
		const idVec3 toward = other->GetPhysics( )->GetOrigin( ) - actor.GetPhysics( )->GetOrigin( );
		if ( actor.IsType( idPlayer::Type ) ) {
			static_cast<idPlayer &>( actor ).SetViewAngles( toward.ToAngles( ) );
		} else {
			actor.SetAngles( idAngles( 0, toward.ToYaw( ), 0 ) );
			actor.viewAxis = toward.ToAngles( ).ToMat3( );
		}
	}
	const bool poseBroken = PlayingLock( actor ) == LOCK_NONE || peer->PlayingLock( *other ) == LOCK_NONE;
	if ( poseBroken && !gameLocal.isNewFrame ) {
		return true;
	}
	if ( ( actor.entityNumber < other->entityNumber || poseBroken ) && gameLocal.isNewFrame ) {
		const int count = actor.GetAnimator( )->NumFrames( actor.GetAnimator( )->GetAnim( HeldLockClip( ) ) );
		if ( d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_LOCK_TICK t=%d actor=%s peer=%s frame=%d end=%d hp=%d,%d\n", gameLocal.time,
							  actor.GetName( ), other->GetName( ), lockFrame, saberLockTime, actor.health,
							  other->health );
		}
		const bool expired =
			gameLocal.isMultiplayer
				? gameLocal.time >= saberLockTime ||
					  !SaberLockDistance(
						  ( actor.GetPhysics( )->GetOrigin( ) - other->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) )
				: gameLocal.time + 500 >= saberLockTime;
		int		   strength = 0;
		bool	   winner	= true;
		bool	   won		= false;
		if ( !expired && !poseBroken ) {
			const int peerCount =
				other->GetAnimator( )->NumFrames( other->GetAnimator( )->GetAnim( peer->HeldLockClip( ) ) );
			const int previousFrame		= lockFrame;
			const int previousPeerFrame = peer->lockFrame;
			for ( int i = 0; i < 2; ++i ) {
				jkxSaberMoveController &side	 = i ? *peer : *this;
				jkxSaberMoveController &opposing = i ? *this : *peer;
				idActor				   &fighter	 = i ? *other : actor;
				idActor				   &opponent = i ? actor : *other;
				bool					push	 = false;
				strength						 = side.Pressure( fighter, push );
				if ( push ) {
					opposing.BreakSaberLock( opponent, LOCK_STALEMATE, false, false );
					side.BreakSaberLock( fighter, LOCK_STALEMATE, false, false );
					const bool cast = static_cast<jkxJedi &>( fighter ).PushLockOpponent( opponent );
					if ( d_saberBattleLog.GetBool( ) ) {
						gameLocal.Printf( "SABER_LOCK_PUSH t=%d actor=%s peer=%s remaining=%d cast=%d\n",
										  gameLocal.time, fighter.GetName( ), opponent.GetName( ),
										  saberLockTime - gameLocal.time, int( cast ) );
					}
					return true;
				}
				won = !side.lockClipJK3.IsEmpty( )
						  ? AdvanceLockJK3( side.incrementJK3, opposing.incrementJK3, strength, i ? peerCount : count,
											i ? count : peerCount, side.lockFrame, opposing.lockFrame )
						  : AdvanceLockFrame( side.lockPose, strength, i ? peerCount : count, i ? count : peerCount,
											  side.lockFrame, opposing.lockFrame );
				if ( strength >= 0 && !won ) {
					if ( lockFrame != previousFrame || peer->lockFrame != previousPeerFrame ) {
						lockBlendFrom		 = previousFrame;
						peer->lockBlendFrom	 = previousPeerFrame;
						lockBlendStart		 = gameLocal.time;
						peer->lockBlendStart = gameLocal.time;
					}
					PlayLockExertion( fighter );
					PlayLockReaction( opponent, opposing.lockPose );
				}
				if ( won ) {
					winner = i == 0;
					break;
				}
			}
		}
		if ( won || expired || poseBroken ) {
			if ( gameLocal.isMultiplayer ) {
				if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
					jkxSaberMoveController &victor	   = winner ? *this : *peer;
					jkxSaberMoveController &loser	   = winner ? *peer : *this;
					const bool				superBreak = SuperBreakJK3MP( won ? strength : 0, victor.saberLockHits );
					// Resolve both clip families before either release clears its paired pose.
					const int selfResult = ReleasePoseJK3MP( lockPairMP, lockPose, winner, superBreak, won );
					const int peerResult =
						ReleasePoseJK3MP( peer->lockPairMP, peer->lockPose, !winner, superBreak, won );
					peer->ReleaseDuel( *other, actor, peerResult, !won );
					ReleaseDuel( actor, *other, selfResult, !won );
					if ( won ) {
						idActor &winningPlayer = winner ? actor : *other;
						idActor &defeated	   = winner ? *other : actor;
						if ( winningPlayer.IsType( jkxNPC::Type ) ) {
							winningPlayer.spawnArgs.SetInt( "lock_won_enemy", gameLocal.GetSpawnId( &defeated ) );
						}
						// ClientThink_real resolves the low-health finisher once, after both
						// sides have left the contest. Replaying a snapshot must never roll it.
						if ( jk2::RandomInteger( gameLocal.random, 41 ) > defeated.health ) {
							idVec3 direction =
								winningPlayer.GetPhysics( )->GetOrigin( ) - defeated.GetPhysics( )->GetOrigin( );
							direction.Normalize( );
							defeated.GetPhysics( )->SetLinearVelocity( vec3_zero );
							defeated.Damage( &winningPlayer, &winningPlayer, direction, "damage_saber_duel_loss", 1.0f,
											 INVALID_JOINT );
							if ( defeated.health <= 0 ) {
								jkxSeveredLimb::CheckForDismembermentMP(
									defeated, jkx::HL_HAND_RT, defeated.GetPhysics( )->GetOrigin( ), 999, NULL, true );
							}
						} else if ( !( defeated.IsType( jkxMultiplayerPlayer::Type ) &&
									   static_cast<jkxMultiplayerPlayer &>( defeated ).KnockedDown( ) ) &&
									loser.lockSampleTime >= 0 && gameLocal.time - loser.lockSampleTime < 200 ) {
							const idDict *primary = ActorHiltJK3( winningPlayer, false );
							const idDict *second  = ( winningPlayer.spawnArgs.GetInt( "sab_mask2" ) ||
													  ( winningPlayer.IsType( jkxNPC::Type ) &&
														!winningPlayer.spawnArgs.GetInt( "saberHolstered" ) ) )
														? ActorHiltJK3( winningPlayer, true )
														: NULL;
							const int	  bonus	  = ( primary ? primary->GetInt( "disarmBonus" ) : 0 ) +
													( second ? second->GetInt( "disarmBonus" ) : 0 );
							if ( jk2::RandomInteger( gameLocal.random, idMath::ClampInt( 1, 32768, 2 + bonus ) ) ) {
								idVec3 momentum = vec3_origin;
								if ( victor.lockSampleTime >= 0 && gameLocal.time - victor.lockSampleTime < 200 ) {
									momentum = victor.lockMomentum;
									if ( momentum == vec3_zero ) {
										momentum = loser.lockMomentum;
										if ( momentum == vec3_zero ) {
											momentum = loser.lockHand - victor.lockHand;
										}
									}
									const float distance = momentum.Normalize( );
									momentum *= Max( distance, 20.0f ) * 6.5f;
								}
								if ( defeated.IsType( jkxNPC::Type ) ) {
									static_cast<jkxNPC &>( defeated )
										.KnockSaberOutJK3MP( loser.lockHand, momentum, true );
								} else {
									static_cast<jkxMultiplayerPlayer &>( defeated )
										.KnockSaberOutJK3MP( loser.lockHand, momentum, true );
								}
							}
						}
					}
					return true;
				}
				const saberLockPose_t release = winner ? lockPose : peer->lockPose;
				peer->ReleaseDuel( *other, actor, won && winner ? DuelLoss( release ) : release, !won || winner );
				ReleaseDuel( actor, *other, won && !winner ? DuelLoss( release ) : release, !won || !winner );
				return true;
			}
			saberLockResult_t result = LOCK_VICTORY;
			if ( poseBroken ) {
				const bool actorHurt = actor.GetPainDebounceTime( ) > gameLocal.time;
				const bool peerHurt	 = other->GetPainDebounceTime( ) > gameLocal.time;
				won					 = actorHurt != peerHurt;
				winner				 = !won || peerHurt;
				result				 = won ? LOCK_VICTORY : actorHurt ? LOCK_DRAW : LOCK_STALEMATE;
			} else if ( !won ) {
				const int a = SaberLockStrength( actor );
				const int b = SaberLockStrength( *other );
				result		= a > 1 && b > 1 && jk2::RandomInteger( gameLocal.random, idMath::Abs( a - b ) + 2 ) == 0
								  ? LOCK_DRAW
								  : LOCK_STALEMATE;
			}
			// On timeout the actor processing PM_SaberLockBreak takes the initiating side of the draw.
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_UNLOCK time=%d actors=%s,%s result=%d frame=%d winner=%s strength=%d\n",
								  gameLocal.time, actor.GetName( ), other->GetName( ), int( result ),
								  winner ? lockFrame : peer->lockFrame,
								  won ? ( winner ? actor.GetName( ) : other->GetName( ) ) : "none", strength );
			}
			idActor		  &victor	= winner ? actor : *other;
			idActor		  &loser	= winner ? *other : actor;
			const bool	   academy	= victor.GetGameTitle( ) == GAME_JK3 && loser.GetGameTitle( ) == GAME_JK3;
			const bool	   boss = LockBossJK3SP( loser ) ||
								  ( loser.IsType( jkxJedi::Type ) && loser.spawnArgs.GetBool( "subboss_character" ) );
			const bool	   superBreak =
				academy &&
				LockSuperBreakJK3SP( won, boss, won && boss ? jk2::RandomInteger( gameLocal.random, 5 ) : 0 );
			lockFinisher_t finisher = LOCK_FINISH_NONE;
			// PM_SaberLockBreak rolls the reaction before the finisher. Native sound
			// playback can consume game RNG, so emit it after the decision.
			const bool react = result != LOCK_STALEMATE;
			const bool pain	 = react && jk2::RandomInteger( gameLocal.random, 2 ) != 0;
			const int  voice = react ? ( pain ? jk2::RandomInteger( gameLocal.random, 76 )
											  : 1 + jk2::RandomInteger( gameLocal.random, 3 ) )
									 : 0;
			if ( won && academy ) {
				finisher = LockFinisherJK3SP( victor, loser, strength, !lockClipJK3.IsEmpty( ), superBreak );
			} else if ( won ) {
				finisher = LockFinisher( winner ? lockPose : peer->lockPose, victor.spawnArgs.GetInt( "saber_offense" ),
										 strength, loser.IsType( idPlayer::Type ), MasterSaberDefender( loser ),
										 loser.health, []( int bound ) {
											 return jk2::RandomInteger( gameLocal.random, bound );
										 } );
			}
			peer->BreakSaberLock( *other, result, !winner, true, finisher, superBreak );
			BreakSaberLock( actor, result, winner, true, finisher, superBreak );
			if ( react ) {
				PlayLockLossVoice( loser, pain, voice );
			}
			if ( finisher == LOCK_FINISH_HAND && loser.IsType( idPlayer::Type ) ) {
				loser.PostEventMS( &EV_Player_SaberHandFinisher, 0, &victor );
				return true;
			}
			if ( finisher != LOCK_FINISH_NONE ) {
				const idVec3 impulse( 0, 0, 350 );
				bool		 applied;
				if ( finisher == LOCK_FINISH_DISARM ) {
					applied = DisarmHeldSaber( loser, impulse, "lock" );
				} else {
					const char *clip	 = "BOTH_RIGHTHANDCHOPPEDOFF";
					const idStr previous = loser.spawnArgs.GetString( "death_anim" );
					const bool	hadDeath = loser.spawnArgs.FindKey( "death_anim" ) != NULL;
					if ( loser.GetAnimator( )->GetAnim( clip ) ) {
						loser.spawnArgs.Set( "death_anim", clip );
					}
					jkxSeveredLimb::pose_t handPose;
					jkxSeveredLimb::Capture( loser, handPose );
					loser.ApplyDamage( &victor, &victor, impulse, loser.health + 10,
									   loser.GetAnimator( )->GetJointHandle( "rhand" ) );
					if ( hadDeath ) {
						loser.spawnArgs.Set( "death_anim", previous );
					} else {
						loser.spawnArgs.Delete( "death_anim" );
					}
					applied = loser.health <= 0;
					if ( applied ) {
						jkxSeveredLimb::Detach( loser, handPose );
					}
				}
				if ( d_saberBattleLog.GetBool( ) ) {
					const int	deathAnim = loser.spawnArgs.GetInt( "death_anim_index" );
					const char *clipName = deathAnim > 0 ? loser.GetAnimator( )->GetAnim( deathAnim )->FullName( ) : "";
					gameLocal.Printf( "SABER_LOCK_FINISH t=%d victor=%s loser=%s outcome=%s applied=%d hp=%d clip=%s\n",
									  gameLocal.time, victor.GetName( ), loser.GetName( ),
									  finisher == LOCK_FINISH_DISARM ? "disarm" : "hand", int( applied ), loser.health,
									  clipName );
				}
			}
			return true;
		}
		peer->ShowFrame( *other );
	}
	ShowFrame( actor );
	return true;
}

// WP_SaberInFlightReflectCheck runs once per update for each lit flying blade.
// Q4 bolts can have zero collision contents, so they must be found among the thinking entities.
static float FlightBladeGapSP( const flightPose_t &pose, const idVec3 &point ) {
	float fraction;
	float gap = idMath::INFINITY;
	for ( int i = 0; i < pose.count; ++i ) {
		gap = Min( gap, point.DistToLineSeg( pose.base[ i ], pose.tip[ i ], fraction ) );
	}
	if ( pose.owner.GetEntity( )->GetGameTitle( ) == GAME_JK3 ) {
		for ( int i = 0; i < heldBlades.Num( ); ++i ) {
			const heldBlade_t &other = heldBlades[ i ];
			if ( other.index && other.actor.GetEntity( ) == pose.owner.GetEntity( ) ) {
				gap = Min( gap, point.DistToLineSeg( other.base, other.tip, fraction ) );
			}
		}
	}
	return gap;
}

static void ResolveFlightMissiles( ) {
	if ( flightPoseFrame != gameLocal.framenum ) {
		return;
	}
	for ( int i = 0; i < flightPoses.Num( ); ++i ) {
		const flightPose_t	   &pose  = flightPoses[ i ];
		idActor				   *owner = pose.owner.GetEntity( );
		jkxSaberMoveController *moves = HeldController( owner );
		if ( !moves || owner->health <= 0 ||
			 ( owner->IsType( jkxJedi::Type ) && owner->spawnArgs.GetBool( "ignore_alerts" ) ) || pose.count == 0 ) {
			continue;
		}
		const idBounds search = idBounds( pose.hilt ).Expand( 180.0f );
		for ( int j = 0; j < flightPoses.Num( ); ++j ) {
			flightPose_t &other	 = flightPoses[ j ];
			idActor		 *caster = other.owner.GetEntity( );
			if ( caster == NULL || caster == owner || caster->health <= 0 || other.returning || other.count == 0 ) {
				continue;
			}
			if ( !search.ContainsPoint( other.hilt ) || FlightBladeGapSP( pose, other.hilt ) > 32.0f ) {
				continue;
			}
			if ( caster->IsType( idPlayer::Type ) ) {
				rvWeapon *weapon = static_cast<idPlayer *>( caster )->weapon;
				if ( weapon == NULL || !weapon->IsType( jkxWeaponSaber::Type ) ) {
					continue;
				}
				static_cast<jkxWeaponSaber *>( weapon )->ReturnSaber( );
			} else {
				caster->spawnArgs.SetBool( "npc_saber_return", true );
			}
			other.returning = true;
			SaberProfileEffect( *owner, 0, "blockEffect", other.hilt,
								( other.tip[ 0 ] - other.base[ 0 ] ).ToNormal( ) );
			if ( ClashFlashSP( *owner, 0 ) || ClashFlashSP( *caster, 0 ) ) {
				jkx::BladeClashEffect( ( pose.hilt + other.hilt ) * 0.5f );
			}
			jkx::PlayHiltSound( *caster, other.hilt, "saber_block" );
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_FLIGHT_INTERCEPT t=%d owner=%s other=%s\n", gameLocal.time, owner->GetName( ),
								  caster->GetName( ) );
			}
		}
		for ( idEntity *ent = gameLocal.activeEntities.Next( ); ent != NULL; ) {
			idEntity *candidate = ent;
			ent					= ent->activeNode.Next( );
			if ( !candidate->IsType( idProjectile::Type ) ) {
				continue;
			}
			idProjectile *missile = static_cast<idProjectile *>( candidate );
			idEntity	 *shooter = missile->GetOwner( );
			if ( shooter == owner || !missile->IsMovingMissile( ) ) {
				continue;
			}
			const idVec3 origin	  = missile->GetPhysics( )->GetOrigin( );
			const float	 distance = ( origin - pose.hilt ).LengthSqr( );
			if ( !search.IntersectsBounds( missile->GetPhysics( )->GetAbsBounds( ) ) ) {
				continue;
			}
			if ( missile->spawnArgs.GetString( "def_splash_damage" )[ 0 ] ) {
				if ( distance < Square( 16.0f ) ) {
					if ( d_saberBattleLog.GetBool( ) ) {
						gameLocal.Printf( "SABER_FLIGHT_DETONATE t=%d owner=%s missile=%s distance=%.2f\n",
										  gameLocal.time, owner->GetName( ), missile->GetName( ),
										  idMath::Sqrt( distance ) );
					}
					missile->Explode( NULL, true );
					if ( owner->health <= 0 ) {
						break;
					}
				}
				continue;
			}
			const float gap = FlightBladeGapSP( pose, origin );
			if ( gap > 32.0f ) {
				continue;
			}
			const idVec3 velocity  = missile->GetPhysics( )->GetLinearVelocity( );
			// Outcast leaves its ownerless fallback axis uninitialized. Retain
			// the incoming reversal there. Academy supplies a random pitch.
			idVec3 forward = origin - jkx::OutcastActorOrigin( *owner );
			if ( owner->GetGameTitle( ) == GAME_JK3 ) {
				idAngles angles = owner->spawnArgs.GetAngles( "saberLastFlightAngles" );
				angles.pitch	= jk2::RandomFloat( gameLocal.random, -90.0f, 90.0f );
				forward			= angles.ToForward( );
			}
			idVec3 direction = jkxSaberMoveController::ReflectedMissileDirection(
				*owner, NULL, shooter, origin, velocity, forward, 0, moves->Current( ), true, true, false );
			if ( direction.Normalize( ) != 0.0f && missile->GetPhysics( )->GetClipModel( ) ) {
				missile->RedirectSaberBolt( *owner, origin, direction, velocity.Length( ) );
				const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/blaster_deflect", false );
				if ( effect ) {
					gameLocal.PlayEffect( effect, origin, direction.ToMat3( ), false, vec3_origin, false, false,
										  EC_IMPACT );
				}
				jkx::PlayHiltSound( *owner, origin,
									va( owner->GetGameTitle( ) == jkx::GAME_JK3
											? "sound/jk3/weapons/blaster/reflect%d.wav"
											: "sound/jk2/weapons/blaster/reflect%d.wav",
										1 + gameLocal.random.RandomInt( 3 ) ) );
				if ( d_saberBattleLog.GetBool( ) ) {
					gameLocal.Printf( "SABER_FLIGHT_REFLECT t=%d owner=%s missile=%s gap=%.2f speed=%.2f after=%.2f\n",
									  gameLocal.time, owner->GetName( ), missile->GetName( ), gap, velocity.Length( ),
									  missile->GetPhysics( )->GetLinearVelocity( ).Length( ) );
				}
			}
		}
	}
	flightPoses.SetNum( 0 );
	flightPoseFrame = -1;
}

static void PresentBladeClashes( const idList<contactPass_t> &passes ) {
	// WP_SaberDamageTrace emits the block effect for each actual firing-blade interception.
	// Two sweeps can describe one impact. Two attackers can independently strike one guard.
	for ( int i = 0; i < passes.Num( ); ++i ) {
		const bladeGuard_t &guard = passes[ i ].guard;
		const int			j	  = guard.defender;
		if ( j < 0 || !heldBlades[ i ].actor.GetEntity( ) || !heldBlades[ j ].actor.GetEntity( ) ||
			 guard.fraction >= 1.0f || heldBlades[ i ].baseDamage <= 0.0f || heldBlades[ i ].controller->Paired( ) ||
			 heldBlades[ j ].controller->Paired( ) ) {
			continue;
		}
		const bool otherStrike = passes[ j ].guard.fraction < 1.0f && heldBlades[ j ].baseDamage > 0.0f;
		if ( !SaberClashForSweep( i, j, passes[ j ].guard.defender, otherStrike ) ) {
			continue;
		}
		idActor *defender = heldBlades[ j ].actor.GetEntity( );
		idActor *attacker = heldBlades[ i ].actor.GetEntity( );
		if ( attacker->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( attacker )->SaberClash( guard.crossing );
		} else {
			const int			 index = heldBlades[ i ].index;
			const idSoundShader *sound = SaberProfileSound( *attacker, index, "blockSound" );
			if ( sound ) {
				attacker->StartSoundShader( sound, SND_CHANNEL_WEAPON, 0, false, NULL );
			} else {
				attacker->StartSound( attacker->IsType( idPlayer::Type ) ? "snd_block" : "snd_saber_block",
									  SND_CHANNEL_WEAPON, 0, false, NULL );
			}
			if ( !SuppressSaberEffectsSP( *attacker ) ) {
				SaberProfileEffect( *attacker, index, "blockEffect", guard.crossing,
									( guard.start - guard.crossing ).ToNormal( ) );
			}
			if ( ClashFlashSP( *attacker, index ) ) {
				BladeClashEffect( guard.crossing );
			}
		}
		if ( d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_CLASH t=%d attacker=%s guard=%s\n", gameLocal.time,
							  heldBlades[ i ].actor.GetEntity( )->GetName( ), defender->GetName( ) );
		}
	}
}

static int SaberBonusMP( const idActor &actor, const char *key ) {
	int bonus = 0;
	for ( int i = 0; i < 2; ++i ) {
		if ( i && !actor.spawnArgs.GetInt( "sab_mask2" ) ) {
			break;
		}
		const idDict *def = ActorHiltJK3( actor, i != 0 );
		if ( def ) {
			const int limit = idMath::ClampInt( 0, 32767, def->GetInt( key ) );
			bonus += jk2::RandomInteger( gameLocal.random, limit + 1 );
		}
	}
	return bonus;
}

static saberMoveName_t BrokenAttackJK3( saberMoveName_t move ) {
	// BG_BrokenParryForAttack assumes the blow drives the blade away from center.
	return static_cast<saberMoveName_t>( LS_V1_BR + saberMoveData[ move ].startQuad );
}

static bool AttackClashJK3MP( const heldBlade_t &swing, const heldBlade_t &guard, contactPass_t &self,
							  contactPass_t &other ) {
	if ( !swing.actor.GetEntity( ) || !guard.actor.GetEntity( ) || !guard.attackMP ||
		 SaberSpecialContactJK3MP( guard.move ) || ( swing.move >= LS_B1_BR && swing.move <= LS_D1_B_ ) ||
		 ( swing.move >= LS_REFLECT_UP && swing.move <= LS_REFLECT_LL ) ) {
		return false;
	}
	jkxMultiplayerPlayer &attacker = *static_cast<jkxMultiplayerPlayer *>( swing.actor.GetEntity( ) );
	idActor				 &defender = *guard.actor.GetEntity( );
	const int			  strength = SaberAttackPowerJK3MP( swing.style, swing.attackMP, swing.travelMP,
															attacker.BrokenLimbsAtJK3( gameLocal.time ) != 0 );
	if ( strength < 3 && !SaberSpecialContactJK3MP( swing.move ) ) {
		return false;
	}
	// The defender always supplies the primary saber to the strength query.
	int defense = SaberDefensePowerJK3MP( guard.move, guard.posePower ) + SaberKataBonusJK3MP( guard.move );
	if ( guard.index >= 8 && guard.style == 1 ) {
		const char *type = EquippedSaberType( defender, false );
		defense			 = !idStr::Icmp( type, "SABER_LANCE" ) ? 4 : !idStr::Icmp( type, "SABER_TRIDENT" ) ? 3 : 1;
	}
	defense += SaberBonusMP( defender, "parryBonus" ) + defender.spawnArgs.GetInt( "saber_offense" );
	int attack = swing.sweptMP ? swing.posePower + SaberKataBonusJK3MP( swing.move ) : swing.style;
	attack += SaberBonusMP( attacker, "breakParryBonus" ) + attacker.spawnArgs.GetInt( "saber_offense" );
	switch ( SaberAdvantageJK3MP( attack, defense ) ) {
		case saberClashJK3MP_t::BREAK_ATTACKER:
			self.responseMP = BrokenAttackJK3( swing.move );
			break;
		case saberClashJK3MP_t::BREAK_DEFENDER:
			other.responseMP = BrokenAttackJK3( guard.move );
			break;
		case saberClashJK3MP_t::BOUNCE_DEFENDER:
			other.bounce = true;
			break;
	}
	return true;
}

#include "../jk3mp/SaberGuard.inl"

static void ResolveWallImpactJK3( const heldBlade_t &blade, const contactPass_t &pass ) {
	idActor *actor = blade.actor.GetEntity( );
	if ( !pass.wallHit || !blade.due || !actor || actor->health <= 0 || pass.guard.defender >= 0 ||
		 blade.controller->Paired( ) || blade.controller->Current( ) != blade.move || blade.cinematicSaber ) {
		return;
	}
	const idDict *hilt = ImpactHiltJK3( *actor, blade.index );
	if ( !WallBounceJK3( blade.move, hilt && hilt->GetBool( "bounceOnWalls" ) ) ) {
		return;
	}
	const saberMoveName_t reaction = gameLocal.isMultiplayer
										 ? BrokenAttackJK3( blade.move )
										 : SaberBounceForAttack( saberMoveData[ blade.move ].startQuad );
	if ( actor->IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi *>( actor )->PlayBladeReaction( reaction, false );
	} else if ( actor->IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer *>( actor )->weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			static_cast<jkxWeaponSaber *>( weapon )->PlayBladeReaction( reaction );
		}
	}
	if ( !gameLocal.isMultiplayer ) {
		SaberWallBounceJK3( *actor, blade.index );
	} else {
		actor->StartSound( actor->IsType( idPlayer::Type ) ? "snd_block" : "snd_saber_block", SND_CHANNEL_WEAPON, 0,
						   false, NULL );
	}
	BladeClashEffect( pass.wallPoint );
	SaberSplashJK3( *actor, blade.index, pass.wallPoint );
}

#include "SaberNPC.inl"

void jkxSaberMoveController::ResolveContacts( ) {
	if ( gameLocal.isClient ) {
		for ( int i = 0; i < heldBlades.Num( ); ++i ) {
			idActor *actor = heldBlades[ i ].actor.GetEntity( );
			if ( actor && actor->IsType( jkxMultiplayerPlayer::Type ) &&
				 static_cast<idPlayer *>( actor )->IsLocalClient( ) &&
				 HeldController( actor ) == heldBlades[ i ].controller ) {
				if ( PredictAttackBounce( *static_cast<jkxMultiplayerPlayer *>( actor ), heldBlades[ i ] ) ) {
					break;
				}
			}
		}
		heldBlades.SetNum( 0 );
		return;
	}
	ResolveFlightMissiles( );
	if ( heldBlades.Num( ) == 0 && arenaNPCBlades.Num( ) == 0 && thrownFrame != gameLocal.framenum ) {
		return;
	}
	for ( int i = heldBlades.Num( ) - 1; i >= 0; --i ) {
		const heldBlade_t &blade = heldBlades[ i ];
		if ( HeldController( blade.actor.GetEntity( ) ) != blade.controller ||
			 blade.controller->histories[ blade.index ].frame != gameLocal.framenum ) {
			heldBlades.RemoveIndex( i );
		}
	}
	heldBlades.Sort( CompareWielders );
	idList<contactPass_t> passes;
	passes.SetNum( heldBlades.Num( ) );
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		TraceSaberDamage( heldBlades[ i ], passes[ i ], false, gameLocal.GameVariant( ) == gameVariant_t::JK3MP );
		if ( gameLocal.isMultiplayer ) {
			CheckBodyParry( heldBlades[ i ], passes[ i ] );
		} else if ( passes[ i ].guard.defender >= 0 ) {
			PrepareGuardSP( heldBlades[ i ], heldBlades[ passes[ i ].guard.defender ], passes[ i ] );
		}
		const heldBlade_t	&blade = heldBlades[ i ];
		const contactPass_t &pass  = passes[ i ];
		if ( !gameLocal.isMultiplayer && blade.due && ( blade.tip - blade.base ).LengthSqr( ) > 1.0f ) {
			idVec3	 change;
			idActor *receiver = FindHiltShove( *blade.actor.GetEntity( ), blade.previousBase, change );
			if ( receiver ) {
				receiver->GetPhysics( )->SetLinearVelocity( receiver->GetPhysics( )->GetLinearVelocity( ) + change );
				if ( receiver->IsType( jkxNPC::Type ) ) {
					receiver->spawnArgs.SetInt( "saberShoveUntil", gameLocal.time + 200 );
				} else if ( receiver->IsType( idPlayer::Type ) ) {
					static_cast<idPhysics_Player *>( static_cast<idPlayer *>( receiver )->GetPlayerPhysics( ) )
						->SetKnockBack( 200, true );
				}
				if ( d_saberBattleLog.GetBool( ) ) {
					gameLocal.Printf( "SABER_HILT_SHOVE t=%d owner=%s target=%s velocityDelta=%s\n", gameLocal.time,
									  blade.actor.GetEntity( )->GetName( ), receiver->GetName( ),
									  change.ToString( 3 ) );
				}
			}
		}
		if ( d_saberBattleLog.GetBool( ) && pass.guard.defender >= 0 ) {
			for ( int j = 0; j < pass.candidates.Num( ); ++j ) {
				const guardCandidate_t &guard = pass.candidates[ j ];
				if ( guard.defender == pass.guard.defender ) {
					gameLocal.Printf(
						"SABER_INTERCEPT t=%d attacker=%s guard=%s separation=%.3f fraction=%.4f sweptOnly=%d\n",
						gameLocal.time, blade.actor.GetEntity( )->GetName( ),
						heldBlades[ guard.defender ].actor.GetEntity( )->GetName( ), guard.separation,
						pass.guard.fraction,
						int( jkx::NeedsGuardSweep( guard.separation, idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ),
												   g_saberRealisticCombat.GetBool( ) ) ) );
					break;
				}
			}
		}
		if ( d_saberBattleLog.GetBool( ) && blade.due && blade.actor.GetEntity( ) ) {
			if ( !blade.actor.GetEntity( )->IsType( idPlayer::Type ) ) {
				gameLocal.Printf( "SABER_NPC_SWEEP t=%d actor=%s move=%d power=%d\n", gameLocal.time,
								  blade.actor.GetEntity( )->GetName( ), int( blade.move ), blade.power );
				continue;
			}
			gameLocal.Printf( "SABER_PLAYER_SWEEP t=%d move=%d power=%d baseDamage=%.2f hiltBlocked=%d rays=%d "
							  "actorTests=%d victims=%d guard=%d\n",
							  gameLocal.time, int( blade.move ), blade.power, blade.baseDamage,
							  int( pass.hiltObstructed ), pass.sampleRays, pass.actorTests, pass.victims.Num( ),
							  int( pass.guard.defender >= 0 ) );
		}
	}
	idList<reaction_t> reactions;
	DecideGuards( passes, false, reactions );
	if ( d_saberBattleLog.GetBool( ) && heldBlades.Num( ) > 1 ) {
		idList<reaction_t> reversed;
		DecideGuards( passes, true, reversed );
		for ( int j = 0; j < reactions.Num( ); ++j ) {
			const reaction_t &a = reactions[ j ];
			const reaction_t &b = reversed[ j ];
			if ( a.move != b.move || a.attacker != b.attacker || a.broken != b.broken ||
				 a.blocksOutgoing != b.blocksOutgoing || a.carriesThrough != b.carriesThrough ) {
				gameLocal.Error( "Reversed held saber exchange disagreed at tick %d", gameLocal.framenum );
			}
		}
	}
	const bool duel		  = gameLocal.gameType == GAME_TOURNEY || gameLocal.gameType == GAME_DUEL;
	const bool academyArena = gameLocal.GameVariant( ) == gameVariant_t::JK3MP;
	// Power Duel never locks. It would leave the lone fighter exposed.
	const bool allowLocks =
		!gameLocal.isMultiplayer || ( g_saberLocking.GetBool( ) && !( academyArena && rvDuelGameState::PowerDuel( ) ) );
	for ( int i = 0; allowLocks && i < heldBlades.Num( ); ++i ) {
		const int j = passes[ i ].guard.defender;
		if ( j < 0 ) {
			continue;
		}
		const bool reciprocal = j < i && passes[ j ].guard.defender == i;
		if ( academyArena ) {
			if ( !LockTraceJK3MP( heldBlades[ i ].baseDamage, reciprocal, heldBlades[ j ].baseDamage,
								  passes[ i ].bodyParry != LS_NONE, SaberSpecialContactJK3MP( heldBlades[ i ].move ),
								  SaberSpecialContactJK3MP( heldBlades[ j ].move ) ) ) {
				continue;
			}
		} else if ( gameLocal.isMultiplayer ) {
			if ( !SaberLockTrace( heldBlades[ i ].baseDamage, reciprocal, heldBlades[ j ].baseDamage ) ) {
				continue;
			}
		} else if ( heldBlades[ i ].baseDamage <= 0.0f || ( reciprocal && heldBlades[ j ].baseDamage > 0.0f ) ) {
			continue;
		}
		const heldBlade_t &a	   = heldBlades[ i ];
		const heldBlade_t &b	   = heldBlades[ j ];
		idActor *attacker = a.actor.GetEntity( );
		idActor *defender = b.actor.GetEntity( );
		if ( passes[ i ].superBreakSP || !attacker || !defender || a.cinematicSaber || b.cinematicSaber ||
			 a.controller->Paired( ) || b.controller->Paired( ) ) {
			continue;
		}
		if ( gameLocal.isMultiplayer ) {
			const bool mutual = jkx::DuelOpponentMP( *attacker ) == defender->entityNumber &&
								jkx::DuelOpponentMP( *defender ) == attacker->entityNumber;
			if ( !SaberLockMode( duel, mutual ) ) {
				continue;
			}
		}
		const bool attackA = AttackingAtClash( a.move, a.power, a.specialAttack, UsesAcademyReturns( *attacker ) );
		const bool attackB = AttackingAtClash( b.move, b.posePower, b.specialAttack, UsesAcademyReturns( *defender ) );
		if ( !attackA && !attackB ) {
			continue;
		}
		const int powerA   = gameLocal.isMultiplayer
								 ? ClashPower( a.power, a.specialAttack, MasterSaberDefender( *defender ) )
								 : passes[ i ].attackPowerSP;
		const int powerB   = gameLocal.isMultiplayer ? b.posePower : passes[ i ].guardPowerSP;
		const int offenseA = attacker->IsType( jkxMultiplayerPlayer::Type )
								 ? static_cast<jkxMultiplayerPlayer *>( attacker )->ForceRank( "saber_offense" )
								 : attacker->spawnArgs.GetInt( "saber_offense" );
		const int offenseB = defender->IsType( jkxMultiplayerPlayer::Type )
								 ? static_cast<jkxMultiplayerPlayer *>( defender )->ForceRank( "saber_offense" )
								 : defender->spawnArgs.GetInt( "saber_offense" );
		bool	  eligible = false;
		if ( gameLocal.isMultiplayer ) {
			const bool bodyParry = passes[ i ].bodyParry != LS_NONE;
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_LOCK_TRACE t=%d body=%d offense=%d,%d reciprocal=%d\n", gameLocal.time,
								  int( bodyParry ), offenseA, offenseB, int( reciprocal ) );
			}
			eligible = academyArena ? LockChanceJK3MP( bodyParry, offenseA, offenseB,
													   idMath::ClampInt( 0, 21, g_saberLockFactor.GetInteger( ) ),
													   LockChanceDraw )
									: SaberLockChance( bodyParry, offenseA, offenseB, LockChanceDraw );
			if ( eligible && academyArena && defender->IsType( idPlayer::Type ) ) {
				// G_ClientIdleInWorld checks the defender's command, not velocity.
				const usercmd_t &cmd = static_cast<idPlayer *>( defender )->usercmd;
				eligible = cmd.forwardmove || cmd.rightmove || cmd.upmove || ( cmd.flags & UCF_GESTURE ) ||
						   ( cmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM | BUTTON_FORCE | BUTTON_FORCE_GRIP |
											 BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN ) );
			}
		} else if ( attackA && attackB ) {
			const bool academy = UsesAcademyReturns( *attacker );
			if ( academy && jk2::RandomInteger( gameLocal.random,
												SaberLockRangeJK3( g_saberLockRandomNess.GetInteger( ) ) + 1 ) ) {
				continue;
			}
			eligible = powerA == b.posePower || ( powerA > 2 && b.posePower > 2 ) ||
					   ( powerA < 3 && powerB < 3 && offenseB > 2 &&
						 jk2::RandomInteger( gameLocal.random, academy ? 4 : 3 ) ) ||
					   ( powerA < 2 && powerB < 3 && offenseB > 1 &&
						 jk2::RandomInteger( gameLocal.random, academy ? 3 : 2 ) ) ||
					   ( powerB < 3 && powerA < 3 && offenseA > 2 && !jk2::RandomInteger( gameLocal.random, 2 ) ) ||
					   ( powerB < 2 && powerA < 3 && offenseA > 1 && !jk2::RandomInteger( gameLocal.random, 2 ) );
		} else {

			const heldBlade_t &guard   = attackA ? b : a;
			const int		   defense = guard.actor.GetEntity( )->spawnArgs.GetInt( "saber_defense", "0" );
			const bool		   activeDefense =
				guard.activeDefense && ( guard.actor.GetEntity( )->IsType( jkxJedi::Type ) || guard.canGuard );
			const int bound =
				UsesAcademyReturns( *attacker ) ? GuardLockBoundJK3( g_saberLockRandomNess.GetInteger( ) ) : 3;
			eligible = GuardLockEligible(
				guard.move, attackA ? powerA : powerB, defense, attackA, activeDefense,
				[]( int bound ) {
					return jk2::RandomInteger( gameLocal.random, bound );
				},
				bound );
		}
		if ( d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf(
				"SABER_LOCK_CHANCE t=%d trace=%s other=%s attack=%d,%d power=%d,%d effective=%d eligible=%d\n",
				gameLocal.time, attacker->GetName( ), defender->GetName( ), int( attackA ), int( attackB ), a.power,
				b.posePower, powerA, int( eligible ) );
		}
		if ( !eligible ) {
			continue;
		}
		const bool locked = TryContactLock( a, b, attackA );
		if ( locked ) {
			if ( attacker->IsType( jkxMultiplayerPlayer::Type ) ) {
				static_cast<jkxMultiplayerPlayer *>( attacker )->SaberClash( passes[ i ].guard.crossing );
			} else if ( ClashFlashSP( *attacker, heldBlades[ i ].index ) ) {
				BladeClashEffect( passes[ i ].guard.crossing );
			}
		}
	}
	// Commit the arena decision before an ordinary parry can replace either pose.
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
		for ( int i = 0; i < passes.Num( ); ++i ) {
			contactPass_t &pass = passes[ i ];
			const int	   j	= pass.guard.defender;
			if ( j < 0 || pass.bodyParry != LS_NONE || heldBlades[ i ].baseDamage <= 1 ||
				 heldBlades[ i ].controller->Paired( ) || heldBlades[ j ].controller->Paired( ) ) {
				continue;
			}
			if ( j < i && passes[ j ].guard.defender == i && heldBlades[ j ].baseDamage > 1 ) {
				pass.resolvedMP = true;
				continue;
			}
			contactPass_t &opposing = passes[ j ];
			pass.resolvedMP			= GuardClashJK3MP( heldBlades[ i ], heldBlades[ j ], pass, opposing );
			if ( SaberInBrokenParryMP( true, pass.responseMP ) && pass.disarmedByMP < 0 ) {
				pass.disarmedByMP = j;
			}
			if ( SaberInBrokenParryMP( true, opposing.responseMP ) && opposing.disarmedByMP < 0 ) {
				opposing.disarmedByMP = i;
			}
		}
	}
	// WP_SaberApplyDamage tests knockaway after lock eligibility, on an actual blade interception.
	for ( int j = 0; j < reactions.Num( ); ++j ) {
		reaction_t &reaction = reactions[ j ];
		const int	i		 = reaction.attacker;
		if ( i < 0 || reaction.broken || reaction.move < LS_PARRY_UP || reaction.move > LS_PARRY_LL ) {
			continue;
		}
		const heldBlade_t &guard = heldBlades[ j ];
		const heldBlade_t &swing = heldBlades[ i ];
		if ( guard.controller->Paired( ) || swing.controller->Paired( ) ) {
			continue;
		}
		if ( gameLocal.isMultiplayer ) {
			continue;
		}
		ResolveGuardSP( swing, guard, passes[ i ], reaction, reactions[ i ] );
	}
	for ( int j = 0; j < reactions.Num( ); ++j ) {
		passes[ j ].blocked = passes[ j ].blocked || reactions[ j ].blocksOutgoing;
		passes[ j ].broken	= reactions[ j ].carriesThrough;
	}
	for ( int j = 0; j < reactions.Num( ); ++j ) {
		const reaction_t &reaction = reactions[ j ];
		const int		  i		   = reaction.attacker;
		if ( i < 0 || passes[ j ].responseMP != LS_NONE || heldBlades[ j ].controller->Paired( ) ||
			 heldBlades[ i ].controller->Paired( ) ) {
			continue;
		}
		idActor	  *defender = heldBlades[ j ].actor.GetEntity( );
		idActor *attacker = heldBlades[ i ].actor.GetEntity( );
		jkxJedi				 *jedi		= defender->IsType( jkxJedi::Type ) ? static_cast<jkxJedi *>( defender ) : NULL;
		const heldBlade_t	 &swing		= heldBlades[ i ];
		const saberMoveName_t guardMove = heldBlades[ j ].move;
		const bool			  disarm		= CanDropHeldSaber( gameLocal.isMultiplayer ) && reaction.broken &&
											  BrokenDisarmSP( swing, *attacker, *defender, guardMove );
		const bool ordinaryParry = reaction.move >= LS_PARRY_UP && reaction.move <= LS_PARRY_LL;
		const bool fall			 = !gameLocal.isMultiplayer && ( reaction.broken || ordinaryParry ) &&
								   AttackAgainstGuard( swing.move, swing.power, swing.specialAttack, guardMove,
													   UsesAcademyReturns( *attacker ) ) &&
								   ParryKnockdown( swing.style, reaction.broken, disarm, guardMove,
												   []( int count ) {
											  return jk2::RandomInteger( gameLocal.random, count );
												   } ) &&
								   jkx::ParryFallSP( *defender ) &&
								   ( jedi ? jedi->PlayParryKnockdown( )
										  : static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( defender )->weapon )
												->PlayParryKnockdown( ) );
		if ( fall && !jedi ) {
			PlaySaberPainVoice( *defender, defender->health );
		}
		if ( fall && d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "DUEL_PARRY_FALL t=%d actor=%s attacker=%s guard=%d style=%d broken=%d disarm=%d\n",
							  gameLocal.time, defender->GetName( ), attacker->GetName( ), int( guardMove ), swing.style,
							  int( reaction.broken ), int( disarm ) );
		}
		saberMoveName_t responseMove = reaction.move;
		if ( !fall && reaction.broken &&
			 AttackAgainstGuard( swing.move, swing.power, swing.specialAttack, guardMove,
								 UsesAcademyReturns( *attacker ) ) ) {
			responseMove = BrokenParryForParry( guardMove, []( int count ) {
				return jk2::RandomInteger( gameLocal.random, count );
			} );
		}
		const bool played =
			fall || ( jedi ? jedi->PlayBladeReaction( responseMove, reaction.broken )
						   : static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( defender )->weapon )
								 ->PlayBladeReaction( responseMove ) );
		if ( !played && ( gameLocal.isMultiplayer || reaction.attackerRecoil == LS_NONE ) ) {
			passes[ i ].blocked = false;
			continue;
		}
		const bool knockaway = reaction.move >= LS_K1_T_ && reaction.move <= LS_K1_BL;
		if ( ( !swing.sweptMP || passes[ i ].bodyParry != LS_NONE ) && !reaction.broken &&
			 ( ordinaryParry || knockaway || swing.power < 3 ) ) {
			ClearDamageForEnt( passes[ i ], *attacker, *defender, swing.index );
		}
		if ( disarm ) {
			idVec3 eye;
			idMat3 view;
			attacker->GetViewPos( eye, view );
			const saberMoveData_t &cut = saberMoveData[ heldBlades[ i ].move ];
			const idVec3 velocity = CutDisarmVelocity( cut.startQuad, cut.endQuad, view[ 0 ], -view[ 1 ], view[ 2 ] );
			const bool			   released = DisarmHeldSaber( *defender, velocity, "broken-guard" );
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf(
					"DUEL_BROKEN_GUARD_DISARM t=%d attacker=%s cut=%d defender=%s reaction=%d released=%d\n",
					gameLocal.time, attacker->GetName( ), int( heldBlades[ i ].move ), defender->GetName( ),
					int( responseMove ), int( released ) );
			}
		}
		if ( reaction.attackerRecoil != LS_NONE ) {
			const bool bound =
				attacker->IsType( jkxJedi::Type )
					? static_cast<jkxJedi *>( attacker )->PlayBladeReaction( reaction.attackerRecoil, true )
					: static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( attacker )->weapon )
						  ->PlayBladeReaction( reaction.attackerRecoil );
			if ( ( bound || !gameLocal.isMultiplayer ) && knockaway && CanDropHeldSaber( gameLocal.isMultiplayer ) &&
				 KnockDisarmSP( swing, *attacker, *defender ) ) {
				// PM_VelocityForBlockedMove uses the defender's view-relative impact quadrant.
				idVec3 eye;
				idMat3 view;
				defender->GetViewPos( eye, view );
				const int side	 = -BlockedDisarmSideSP( reaction.move );
				const int height = BlockedDisarmHeightSP( reaction.move );
				DisarmHeldSaber( *attacker, 250.0f * ( 2.0f * view[ 0 ] + side * view[ 1 ] + height * view[ 2 ] ),
								 "knockaway" );
			}
			if ( knockaway && d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "DUEL_KNOCKAWAY t=%d defender=%s move=%d attacker=%s cut=%d recoil=%d bound=%d\n",
								  gameLocal.time, defender->GetName( ), int( reaction.move ), attacker->GetName( ),
								  int( heldBlades[ i ].move ), int( reaction.attackerRecoil ), int( bound ) );
			}
			if ( !reaction.broken && !knockaway && d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "DUEL_DEFLECTION t=%d actor=%s cut=%d recoil=%d bound=%d\n", gameLocal.time,
								  attacker->GetName( ), int( heldBlades[ i ].move ), int( reaction.attackerRecoil ),
								  int( bound ) );
			}
		}
		if ( !reaction.broken && !gameLocal.isMultiplayer ) {
			attacker->spawnArgs.SetInt( "saber_stagger_until", gameLocal.time + SABER_STAGGER_MSEC );
			if ( attacker->IsType( jkxJedi::Type ) ) {
				static_cast<jkxJedi *>( attacker )->RecordSaberEvent( jk2::SEF_BLOCKED );
			}
		}
	}
	if ( gameLocal.GameVariant( ) != gameVariant_t::JK3MP ) {
		PresentBladeClashes( passes );
	}
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		if ( heldBlades[ i ].controller->Paired( ) ) {
			passes[ i ].blocked = true;
			passes[ i ].broken	= false;
		}
		ResolveWallImpactJK3( heldBlades[ i ], passes[ i ] );
		PrepareSaberDamage( heldBlades[ i ], passes[ i ] );
		}
	if ( gameLocal.isMultiplayer ) {
		MergeSaberDamageMP( passes );
		// CheckSaberDamage does not require WP_SaberCanBlock to play a pose.
		// Commit incoming wounds after both outgoing traces, then bind once.
		for ( int i = 0; i < heldBlades.Num( ); ++i ) {
			const heldBlade_t &swing = heldBlades[ i ];
			const int		   j	 = passes[ i ].guard.defender;
			if ( j < 0 || swing.baseDamage <= ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ? 1 : 5 ) ||
				 swing.controller->Paired( ) || heldBlades[ j ].controller->Paired( ) ) {
				continue;
			}
			const bool body	  = passes[ i ].bodyParry != LS_NONE;
			const int  damage = int( swing.baseDamage );
			if ( passes[ i ].resolvedMP ) {
				continue;
			}
			if ( SaberRecoil( body ? saberContact_t::BODY_PARRY : saberContact_t::CLASH, damage, swing.style ) ) {
				passes[ i ].bounce = true;
			}
			idActor *other = heldBlades[ j ].actor.GetEntity( );
			if ( !body && other && other->IsType( jkxMultiplayerPlayer::Type ) &&
				 static_cast<jkxMultiplayerPlayer *>( other )->AcceptSaberClash( damage, swing.style ) ) {
				passes[ j ].bounce = true;
			}
		}
		for ( int i = 0; i < heldBlades.Num( ); ++i ) {
			const heldBlade_t &blade = heldBlades[ i ];
			idActor			  *actor = blade.actor.GetEntity( );
			const saberMoveName_t response = passes[ i ].responseMP;
			if ( ( response == LS_NONE && ( !passes[ i ].bounce || Phase( blade.move ) != PHASE_STRIKE ) ) || !actor ||
				 blade.controller->Current( ) != blade.move || !actor->IsType( jkxMultiplayerPlayer::Type ) ) {
				continue;
			}
			idPlayer *player = static_cast<idPlayer *>( actor );
			if ( !player->weapon || !player->weapon->IsType( jkxWeaponSaber::Type ) ) {
				continue;
			}
			const int winner = passes[ i ].disarmedByMP;
			if ( winner >= 0 && heldBlades[ winner ].actor.GetEntity( ) ) {
				BrokenDisarmJK3MP( blade, heldBlades[ winner ] );
			}
			const saberMoveName_t bounce =
				response != LS_NONE ? response
									: AttackBounce( *static_cast<jkxMultiplayerPlayer *>( player ), blade.move );
			if ( bounce != LS_NONE ) {
				static_cast<jkxWeaponSaber *>( player->weapon )->PlayBladeReaction( bounce );
			}
		}
	}
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		ApplySaberDamage( heldBlades[ i ], passes[ i ] );
	}
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
		PresentBladeClashes( passes );
	}
	if ( thrownFrame == gameLocal.framenum ) {
		thrownBlades.Sort( CompareWielders );
		idEntityPtr<idActor> swatted;
		for ( int i = 0; i < thrownBlades.Num( ); ++i ) {
			const heldBlade_t &blade = thrownBlades[ i ];
			idActor			  *owner = blade.actor.GetEntity( );
			if ( owner == NULL || owner == swatted.GetEntity( ) || owner->health <= 0 ||
				 HeldController( owner ) != blade.controller ) {
				continue;
			}
			contactPass_t pass;
			TraceSaberDamage( blade, pass, true );
			idEntity *deflector = NULL;
			idVec3	  contact	= vec3_origin;
			float	  fraction	= 1.0f;
			idActor	 *guard		= pass.guard.defender < 0 ? NULL : heldBlades[ pass.guard.defender ].actor.GetEntity( );
			const bool academy	 = owner->GetGameTitle( ) == GAME_JK3;
			if ( jkxJedi::KnocksAwayFlyingBlade( guard, academy ) ) {
				deflector = guard;
				fraction  = pass.guard.fraction;
				contact	  = pass.guard.crossing;
			}
			for ( int j = 0; j < pass.victims.Num( ); ++j ) {
				const victimContact_t &hit = pass.victims[ j ];
				if ( hit.fraction <= fraction && jkxJedi::KnocksAwayFlyingBlade( hit.entity.GetEntity( ), academy ) ) {
					fraction  = hit.fraction;
					contact	  = hit.point;
					deflector = hit.entity.GetEntity( );
				}
			}
			if ( !blade.returning && guard != NULL && guard != deflector && pass.guard.fraction <= fraction ) {
				// The defender can swat a thrown saber out of the air during
				// an attack, even when that attack precludes a normal parry.
				const heldBlade_t &other	 = heldBlades[ pass.guard.defender ];
				const char		  *pose		 = guard->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
				const bool		   attacking = Phase( other.move ) == PHASE_STRIKE || other.specialAttack ||
											   SaberInSpecialAttack( pose ) || SpinningSaberAnim( pose );
				const int		   limit = FlightSwatLimitSP( attacking, other.posePower,
															  academy ? GuardDisarmBonusSP( *guard, other.index ) : 0 );
				const bool		   boss =
					academy ? guard->IsType( jkxNPC::Type ) && guard->spawnArgs.GetBool( "boss_character" )
							: !idStr::Icmp( guard->spawnArgs.GetString( "npc_class", guard->GetEntityDefName( ) ),
											"tavion" );
				const bool swat = !jk2::RandomInteger( gameLocal.random, Max( 1, limit + 1 ) ) || boss;
				if ( swat || !jk2::RandomInteger( gameLocal.random, 3 ) ) {
					const bool	 player = owner->IsType( idPlayer::Type );
					idDict		&args = player ? static_cast<idPlayer *>( owner )->weapon->spawnArgs : owner->spawnArgs;
					const char	*key  = player ? "throw_velocity" : "saberFlightVelocity";
					const idVec3 velocity = args.GetVector( key );
					const idVec3 forward  = ( blade.damageOrigin - other.base ).ToNormal( );
					const idVec3 direction =
						ReflectedMissileDirection( *owner, NULL, NULL, blade.damageOrigin, velocity, forward, 0,
												   blade.controller->Current( ), true, true, false );
					args.SetVector( key, direction * velocity.Length( ) );
				}
				pass.blocked = true;
				deflector	 = NULL;
				if ( swat ) {
					deflector = guard;
					fraction  = pass.guard.fraction;
					contact	  = pass.guard.crossing;
				} else {
					jkx::TryBladeParry( *guard, *owner, pass.guard.start, pass.guard.crossing );
					if ( owner->IsType( idPlayer::Type ) ) {
						static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( owner )->weapon )->ReturnSaber( );
					} else {
						owner->spawnArgs.SetBool( "npc_saber_return", true );
					}
				}
			}
			if ( deflector != NULL ) {
				// Blades are grouped by owner. A swat dislodges the entire hilt.
				swatted = owner;
				jkxJedi::PresentHiltDeflection( *deflector, contact );
				if ( owner->IsType( idPlayer::Type ) ) {
					static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( owner )->weapon )
						->KnockAwayThrow( *deflector );
				} else {
					static_cast<jkxJedi *>( owner )->KnockAwayThrow( *deflector );
				}
				pass.blocked		= true;
				pass.guard.fraction = fraction;
				for ( int j = pass.victims.Num( ) - 1; j >= 0; --j ) {
					if ( pass.victims[ j ].entity.GetEntity( ) == deflector ) {
						pass.victims.RemoveIndex( j );
					}
				}
			}
			PrepareSaberDamage( blade, pass );
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "%s t=%d baseDamage=%.2f victims=%d blocked=%d actor=%s\n",
								  owner->IsType( idPlayer::Type ) ? "SABER_PLAYER_FLIGHT" : "SABER_NPC_FLIGHT",
								  gameLocal.time, blade.baseDamage, pass.victims.Num( ), int( pass.blocked ),
								  owner->GetName( ) );
			}
			ApplySaberDamage( blade, pass );
		}
		thrownBlades.SetNum( 0 );
		thrownFrame = -1;
	}
	ResolveNPCJK3MP( );
	heldBlades.SetNum( 0 );
}

#include "SpecialContact.inl"

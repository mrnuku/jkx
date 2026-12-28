// Copyright (C) 2026 JKX
#include "NPCSpawn.h"
#include "Recovery.h"
#include "../Siege.h"
#include "../../ai/Motor.inl"
#include "../entity/ScreenShake.h"
#include "ActorState.h"
#include "Reaction.h"
#include "../../movement/Crouch.h"
#include "Creature.h"
#include "Specialist.h"
#include "JediSpecial.h"
#include "../../mp/Damage.h"
#include "../../mp/Pose.h"
#include "../../jk3/weapon/SaberEquipment.h"
#include "../../weapon/SaberOffense.h"
#include "../../ai/JediAggression.h"
#include "../../ai/JediRoam.h"
#include "../../movement/HullClearance.inl"
#include "../../common/gamesys/Animation.h"

static idCVar			g_npcspskill( "g_npcspskill", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
									  "Academy multiplayer NPC difficulty", 0, 2 );
static const idEventDef EV_NPCBeginJK3MP( "<npcBeginJK3MP>" );

bool jkxNPC::AddVoiceEventJK3MP( const char *key, int variant, int debounce, bool response ) {
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 || !key || idStr::Icmpn( key, "snd_", 4 ) ) {
		return false;
	}
	const char *cue	   = key + 4;
	const bool	alert  = AlertVoice( cue );
	const bool	combat = alert || !idStr::Icmp( cue, "anger" ) || !idStr::Icmp( cue, "victory" ) ||
						 !idStr::Icmp( cue, "chase" ) || !idStr::Icmp( cue, "cover" ) ||
						 !idStr::Icmp( cue, "detected" ) || !idStr::Icmp( cue, "lost" ) ||
						 !idStr::Icmp( cue, "outflank" ) || !idStr::Icmp( cue, "escaping" );
	const int	now	   = gameLocal.time;
	if ( !jkx::AllowSpeech( health > 0 && !aifl.dead, spawnArgs.GetInt( "blockedSpeechDebounceTime" ) > now,
							jkx::NPCSpeechPendingJK3MP( spawnArgs.GetInt( "voiceTaskToken" ),
														spawnArgs.GetInt( "voiceTaskUntil" ), now ),
							combat, alert, spawnArgs.GetBool( "no_combat_talk" ), spawnArgs.GetBool( "no_alert_talk" ),
							response ) ) {
		return false;
	}
	// G_SpeechEvent posts an event. Missing character samples do not
	// cancel the server's debounce or let another line through early.
	const bool duelAlias = !idStr::Icmp( cue, "anger" ) || !idStr::Icmp( cue, "victory" ) ||
						   !idStr::Icmp( cue, "taunt" ) || !idStr::Icmp( cue, "deflect" ) ||
						   !idStr::Icmp( cue, "gloat" );
	const bool plain =
		!idStr::Icmp( cue, "ffwarn" ) || !idStr::Icmp( cue, "ffturn" ) || !idStr::Icmp( cue, "pushfail" );
	const idStr sample = plain ? key : va( "%s%d", key, variant );
	if ( jkx::NPCVoiceBankJK3( gameLocal.gameType == GAME_DUEL, duelAlias, false ) && *spawnArgs.GetString( sample ) ) {
		StartSound( sample, SND_CHANNEL_VOICE, SSF_IS_VO, true, NULL );
	}
	spawnArgs.SetInt( "blockedSpeechDebounceTime", now + jkx::SpeechDelay( debounce ) );
	return true;
}

void jkxNPC::PlayResponseJK3MP( const char *soundKey, int variant ) {
	if ( !idStr::Icmp( soundKey, "snd_chatter" ) ) {
		// Droid chatter is a direct sound, not a debounced speech event.
		const idStr key = va( "snd_chatter%d", variant );
		if ( *spawnArgs.GetString( key ) ) {
			StartSound( key, SND_CHANNEL_ANY, 0, true, NULL );
		}
	} else {
		AddVoiceEventJK3MP( soundKey, variant, 3000, true );
	}
}

jkxSaberMoveController &jkxNPC::ArenaSaberMoves( ) {
	// Each controller owns sixteen blade histories and collision models.
	// Only allocate those for arena actors that actually carry a saber.
	if ( !arenaSaberMoves.get( ) ) {
		arenaSaberMoves.reset( new jkxSaberMoveController );
		arenaSaberMoves->Reset( );
	}
	return *arenaSaberMoves;
}

static const idDict *ArenaHiltDefinition( const idDict &args, int slot );

bool jkxNPC::SaberActiveJK3MP( bool automatic, bool active, bool forceOn ) {
	if ( !gameLocal.isServer ||
		 jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3MP || health <= 0 ||
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER ) {
		return false;
	}
	const int now = gameLocal.time;
	const bool gripped = spawnArgs.GetInt( "force_grip_until" ) > now;
	if ( automatic && active ) {
		const jkx::ignitionJK3MP_t ignition =
			jkx::SaberIgnitionJK3MP( forceOn, spawnArgs.GetInt( "forceHandExtend" ) == jkx::handExtendJediTauntJK3MP,
									 spawnArgs.GetInt( "forceHandExtendTime" ) - now, gripped );
		if ( ignition == jkx::ignitionJK3MP_t::Reject ) {
			return false;
		}
		if ( ignition == jkx::ignitionJK3MP_t::CancelTaunt ) {
			spawnArgs.Delete( "forceHandExtend" );
			spawnArgs.Delete( "forceHandExtendTime" );
		}
	}
	const bool swinging = arenaSaberMoves.get( ) &&
						  ( arenaSaberMoves->Paired( ) || arenaSaberMoves->LockWeaponUntil( ) > now ||
							( arenaSaberMoves->Current( ) != jkx::LS_READY && arenaSaberMoves->EndTime( ) > now ) );
	const bool busy		= spawnArgs.GetInt( "saberLockTime" ) >= now || spawnArgs.GetInt( "duelTime" ) >= now ||
						  spawnArgs.GetInt( "forceHandExtend" ) || spawnArgs.GetInt( "weaponUntil" ) > now || swinging;
	const bool lit		= spawnArgs.GetBool( "saber_active" ) && spawnArgs.GetInt( "saberHolstered" ) != 1;
	if ( !automatic ) {
		if ( !lit && gripped ) {
			return false;
		}
		if ( !jkx::ScriptSaberToggleJK3MP( active, lit, spawnArgs.GetInt( "saberHolstered" ) == 1 ) ) {
			return false;
		}
		// Cmd_ToggleSaber_f knocks down a thrown saber before checking
		// the ordinary hand, weapon and duel timers.
		if ( jediFlightJK3MP.rank ) {
			return DeflectHiltJK3MP( *this );
		}
	}
	if ( !jkx::RequestSaberJK3MP( automatic, active, lit,
								  spawnArgs.GetBool( "saberInFlight" ) || spawnArgs.GetBool( "saber_inflight" ), busy,
								  gripped, forceOn ) ) {
		return false;
	}
	spawnArgs.SetBool( "saber_active", !lit );
	spawnArgs.Delete( "saberHolstered" );
	ServerSendInstanceEvent( lit ? EVENT_SABER_OFF : EVENT_SABER_ON, NULL, false, -1 );
	if ( lit && !automatic ) {
		spawnArgs.SetInt( "weaponUntil", now + 400 );
	}
	// A second hilt must not replace the first emitter on the same actor.
	for ( int slot = 0; slot < 2; ++slot ) {
		const idDict *hilt = ArenaHiltDefinition( spawnArgs, slot );
		const char	 *cue  = hilt ? hilt->GetString( lit ? "soundOff" : "soundOn" ) : "";
		if ( !slot && !*cue ) {
			cue = spawnArgs.GetString( lit ? "snd_saber_off" : "snd_saber_on", lit ? "saber_off" : "saber_on" );
		}
		if ( *cue ) {
			StartSoundShader( declManager->FindSound( cue ),
							  automatic && !forceOn && !slot ? SND_CHANNEL_WEAPON : SND_CHANNEL_ANY, 0, true, NULL );
		}
	}
	return true;
}

static int JediRandomJK3MP( int bound ) {
	return jk2::RandomInteger( gameLocal.random, bound );
}

void jkxNPC::RateNewEnemyJK3MP( const idEntity &target ) {
	const jkx::weapon_t weapon	 = jkxWeaponFire::Equipped( target );
	const float			distance = ( jkx::ArenaSenseOrigin( target ) - jkx::ArenaSenseOrigin( *this ) ).LengthSqr( );
	const int			rating =
		jkx::JediRateNewEnemy( health, spawnArgs.GetInt( "aggression", "3" ), weapon == jkx::weapon_t::WP_SABER,
							   weapon == jkx::weapon_t::WP_BLASTER, distance );
	const bool friendly = jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player;
	const bool desann	= !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "desann" );
	spawnArgs.SetInt( "aggression", jkx::JediClampAggression( rating, friendly, desann ) );
	spawnArgs.SetInt( "chatter", gameLocal.time + 4000 + JediRandomJK3MP( 3001 ) );
}

void jkxNPC::JediErosionJK3MP( int amount ) {
	if ( GetEnemy( ) && amount == -1 ) {
		return;
	}
	const bool desann	  = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "desann" );
	int		   aggression = spawnArgs.GetInt( "aggression", "3" );
	if ( jkx::JediRefreshRoam( spawnArgs, gameLocal.time, JediRandomJK3MP ) ) {
		const bool friendly = jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player;
		aggression			= jkx::JediClampAggression( aggression + amount, friendly, desann );
		spawnArgs.SetInt( "aggression", aggression );
	}
	// Saber shutdown is checked even while the roam timer is running.
	if ( jkx::JediDeactivateAfterErosion( aggression, desann ) ) {
		SaberActiveJK3MP( true, false );
	}
}

void jkxNPC::StopForRemovalJK3MP( ) {
	// Q3_RemoveEnt replaces the think function with G_FreeEntity. Keep
	// the NPC visible and collidable until the delayed free, but neither
	// run combat nor let a blocked NPC_Begin retry start its spawn script.
	CancelEvents( &EV_NPCBeginJK3MP );
	firstThinkJK3MP = -1;
}

void jkxNPC::SpawnJK3MP( ) {
	// idAI::SpawnNetworkReplica already owns the client's model and clip.
	// Only the server creates the NPC's command state, never a player slot.
	if ( gameLocal.isClient ) {
		jkx::PrecacheNPCWeapons( spawnArgs, jkx::gameVariant_t::JK3MP );
		return;
	}
	if ( spawnArgs.FindKey( "npc_spawn_angles" ) ) {
		SetScriptAngles( spawnArgs.GetAngles( "npc_spawn_angles" ) );
	}
	// NPC_DefaultScriptFlags starts ordinary NPCs looking and chasing.
	spawnArgs.SetBool( "chaseEnemies", true );
	spawnArgs.SetBool( "look_for_enemies", true );
	combat.fl.ignoreEnemies = false;
	Hide( );
	firstThinkJK3MP = -1;
	PostEventMS( &EV_NPCBeginJK3MP, jkx::NPC_BEGIN_MS );
}

bool jkxNPC::SpotWouldTelefragJK3MP( ) {
	idEntity *touching[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( this, GetPhysics( )->GetAbsBounds( ), MASK_MONSTERSOLID,
														touching, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity		  *hit	= touching[ i ];
		const idClipModel *clip = hit->GetPhysics( )->GetClipModel( );
		const bool owner = ( spawnArgs.GetInt( "seekerOwnerId" ) &&
							 spawnArgs.GetInt( "seekerOwnerId" ) == gameLocal.GetSpawnId( hit ) ) ||
						   ( clip && clip->GetOwner( ) == this ) || GetPhysics( )->GetClipModel( )->GetOwner( ) == hit;
		if ( jkx::NPCTelefragJK3MP( hit == this, hit->IsType( idPlayer::Type ) || hit->IsType( jkxNPC::Type ),
									( hit->GetPhysics( )->GetContents( ) & MASK_MONSTERSOLID ) != 0, owner ) ) {
			return true;
		}
	}
	return false;
}

void jkxNPC::Event_BeginJK3MP( ) {
	const int					  flags	 = spawnArgs.GetInt( "spawnflags" );
	const int					  wait	 = spawnArgs.GetInt( "npc_wait_ms", "500" );
	const jkx::npcSpawnDecision_t result = jkx::NPCBeginJK3MP(
		flags, !( flags & 64 ) && !spawnArgs.GetInt( "vehicleDroidOwner" ) && SpotWouldTelefragJK3MP( ), wait );
	if ( result == jkx::npcSpawnDecision_t::Fail ) {
		PostEventMS( &EV_Remove, 100 );
		ActivateNamedTargets( spawnArgs.GetString( "source_target3" ), GetName( ), this );
		return;
	}
	if ( result == jkx::npcSpawnDecision_t::Retry ) {
		PostEventMS( &EV_NPCBeginJK3MP, Max( wait, 1 ) );
		return;
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "rodian" ) ) {
		// Spawn scripts may still override the sniper's initial accuracy.
		const int skill = g_npcspskill.GetInteger( );
		spawnArgs.SetInt( "aim", skill ? skill + 1 + jk2::RandomInteger( gameLocal.random, 2 ) : 1 );
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "rodian2" ) ) {
		const int skill = g_npcspskill.GetInteger( );
		move.turnRate	= spawnArgs.GetFloat( "turn_rate", "90" ) * ( skill == 0 ? 0.75f : skill == 2 ? 1.5f : 1.0f );
		spawnArgs.SetFloat( "turn_rate", move.turnRate );
	}
	const char *kind   = spawnArgs.GetString( "npc_class" );
	// NPC_Begin leaves the passive droids untargetable after the hidden spawn phase.
	if ( jkx::ArenaGroundDroid( kind ) || !idStr::Icmp( kind, "protocol" ) ) {
		fl.notarget = true;
	}
	const bool	reborn = !idStr::Icmp( kind, "reborn" ) || !idStr::Icmp( kind, "shadowtrooper" );
	const bool	jedi   = reborn || !idStr::Icmp( kind, "jedi" );
	if ( reborn ) {
		move.turnRate = jkx::RebornYawSpeedJK3MP( spawnArgs.GetFloat( "turn_rate", "90" ), g_npcspskill.GetInteger( ) );
		spawnArgs.SetFloat( "turn_rate", move.turnRate );
	}
	const bool rancor = !idStr::Icmp( kind, "rancor" );
	const bool mark1  = !idStr::Icmp( kind, "mark1" );
	const bool walker = !idStr::Icmp( kind, "atst" );
	fl.noknockback	  = rancor || mark1 || walker || !idStr::Icmp( kind, "wampa" );
	if ( walker ) {
		spawnArgs.SetBool( "sentry_shielded", true );
	}
	if ( jkx::IsMarkJK3MP( *this ) ) {
		MarkSurfacesJK3MP( 0 );
		spawnArgs.SetBool( "sentry_shielded", mark1 );
	}
	health = jkx::NPCInitialHealthJK3MP( spawnArgs.GetInt( "npc_map_health" ), spawnArgs.GetInt( "npc_profile_health" ),
										 g_npcspskill.GetInteger( ), jedi, rancor );
	spawnArgs.SetInt( "max_health", health );
	spawnArgs.SetInt( "npcItemTick", gameLocal.time + 1000 );
	const bool seeker = !idStr::Icmp( kind, "seeker" );
	if ( jkx::SiegeJK3MP( ) && idStr::Icmp( kind, "vehicle" ) && !( seeker && spawnArgs.GetInt( "seekerOwnerId" ) ) ) {
		const jkx::npcTeamMP_t foe = jkx::ArenaNPCSide( *this, true );
		spawnArgs.SetInt( "npc_session_team", foe == jkx::npcTeamMP_t::Player  ? 1
											  : foe == jkx::npcTeamMP_t::Enemy ? 2
																			   : 0 );
	}
	if ( seeker ) {
		spawnArgs.SetInt( "count", 30 );
		spawnArgs.SetBool( "custom_gravity", true );
		SetMoveType( MOVETYPE_FLY );
	} else if ( ( !idStr::Icmp( kind, "probe" ) || !idStr::Icmp( kind, "remote" ) || IsType( jkxSentry::Type ) ||
				  IsType( jkxInterrogator::Type ) ) &&
				jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Enemy ) {
		SetMoveType( MOVETYPE_FLY );
	}
	if ( spawnArgs.GetInt( "showhealth" ) ) {
		spawnArgs.SetInt( "maxhealth", health );
		SendReticleJK3MP( -1 );
	}
	spawnArgs.SetInt( "respawnTime", gameLocal.time );
	jkx::InitNPCLoadout( *this, jkx::gameVariant_t::JK3MP );
	// NPC_Begin calls ChangeWeapon after loadout. Clearing SCF_ALT_FIRE
	// at point blank changes the shot but does not refresh its burst table.
	spawnArgs.SetBool( "burstAlternate", spawnArgs.GetBool( "alt_fire" ) );
	spawnArgs.SetInt( "burstSkill", g_npcspskill.GetInteger( ) );
	spawnArgs.Delete( "shotTime" );
	spawnArgs.Delete( "burstCount" );
	spawnArgs.Delete( "attackHold" );
	if ( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER ) {
		ArenaSaberMoves( );
		JediEquipmentStyleJK3MP( );
		jkx::JediClearTimers( spawnArgs, jkx::gameVariant_t::JK3MP, gameLocal.time );
	}
	// NPC_Begin binds NPC_PainFunc once after weapon selection. A later
	// disarm must not change the original saber exception.
	if ( !idStr::Icmp( kind, "minemonster" ) || !idStr::Icmp( kind, "howler" ) ) {
		spawnArgs.SetBool( "creaturePain", jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER );
	}
	spawnArgs.SetBool( "trooperPain",
					   jkx::TrooperPainJK3MP( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER,
											  !idStr::Icmp( kind, "stormtrooper" ),
											  !idStr::Icmp( kind, "swamptrooper" ) ) );
	jkx::PrecacheNPCWeapons( spawnArgs, jkx::gameVariant_t::JK3MP );
	if ( !spawnArgs.FindKey( "target_gravity" ) && !spawnArgs.GetBool( "custom_gravity" ) ) {
		GetPhysics( )->SetGravity( gameLocal.GetGravity( ) );
	}
	Show( );
	const jkx::npcTeamMP_t side = jkx::ArenaNPCSide( *this );
	if ( side == jkx::npcTeamMP_t::Enemy && !idStr::Icmp( kind, "shadowtrooper" ) ) {
		JediCloakJK3MP( true );
	}
	const bool ally =
		side == jkx::npcTeamMP_t::Player && ( !idStr::Icmp( kind, "jedi" ) || !idStr::Icmp( kind, "luke" ) );
	const bool foe = side == jkx::npcTeamMP_t::Enemy &&
					 ( reborn || !idStr::Icmp( kind, "tavion" ) || !idStr::Icmp( kind, "desann" ) );
	if ( ( flags & 16 ) && ( ally || foe ) ) {
		spawnArgs.SetBool( "ignore_alerts", true );
		SetNoClipOrder( true );
	}
	if ( flags & 64 ) {
		GetPhysics( )->SetContents( 0 );
		GetPhysics( )->SetClipMask( MASK_MONSTERSOLID & ~CONTENTS_BODY );
	}
	if ( jkx::CheckSpawnFloor( true, false, flags ) ) {
		idVec3 feet = GetPhysics( )->GetOrigin( );
		jkx::CheckInSolid( *this, feet, 24.0f, GetPhysics( )->GetBounds( ), GetPhysics( )->GetClipMask( ), true );
		SetOrigin( feet );
	}
	// NPC_SetMiscDefaultData applies the spawn flag once. BSET_SPAWN
	// runs after floor correction and can replace this initial state.
	if ( jkx::ArenaOrderJK3MP( false, flags, false ) == jkx::arenaOrder_t::Cinematic ) {
		ActivateOrderJK3MP( "bs_cinematic" );
	}
	ActivateBehaviorSlot( "spawnscript" );
	if ( EventIsPosted( &EV_Remove ) ) {
		return;
	}
	firstThinkJK3MP = gameLocal.time + jkx::NPC_BEGIN_MS + gameLocal.random.RandomInt( 101 );
	BecomeActive( TH_THINK );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_NPC_BEGIN entity=%d type=%s team=%d hp=%d firstThink=%d\n", entityNumber,
						  spawnArgs.GetString( "npc_type" ), team, health, firstThinkJK3MP );
	}
}

namespace jkx {

static void DroidEffectJK3MP( jkxNPC &actor, const char *key ) {
	const char	 *name = actor.spawnArgs.GetString( key );
	const idDecl *fx   = *name ? declManager->FindType( DECL_EFFECT, name, false ) : NULL;
	if ( fx ) {
		gameLocal.PlayEffect( fx, OutcastActorOrigin( actor ), idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin, true,
							  false, EC_IMPACT );
	}
}

static int PlayClipJK3MP( idAnimator &animator, const char *name ) {
	const int clip = animator.GetAnim( name );
	if ( !clip ) {
		return 0;
	}
	animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	return animator.AnimLength( clip );
}

static bool SpeciesJK3MP( const idEntity *entity, const char *kind ) {
	return entity && entity->IsType( jkxNPC::Type ) && !idStr::Icmp( entity->spawnArgs.GetString( "npc_class" ), kind );
}

static void PushVoiceJK3MP( jkxNPC &actor, int damage, bool jedi ) {
	// NPC_ST_Pain treats zero damage as a push, even if NPC_Pain ignored the attacker.
	if ( !damage && actor.health > 0 && ( jedi || actor.spawnArgs.GetBool( "trooperPain" ) ) ) {
		actor.AddVoiceEventJK3MP( "snd_pushed", 1 + jk2::RandomInteger( gameLocal.random, 3 ), 2000 );
	}
}

} // namespace jkx

bool jkxNPC::PainJK3MP( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( gameLocal.isClient || aifl.dead || health <= 0 ) {
		return false;
	}
	const int		   now		= gameLocal.time;
	const char		  *kind		= spawnArgs.GetString( "npc_class" );
	const idAnimBlend *current	= animator.CurrentAnim( ANIMCHANNEL_ALL );
	const char		  *pose		= current && current->GetEndTime( ) > now ? current->AnimFullName( ) : "";
	idEntity		  *opponent = GetEnemy( );
	if ( jkx::IsMarkJK3MP( *this ) ) {
		MarkPainJK3MP( inflictor, damage, dir, location );
		return true;
	}
	if ( arenaSaberMoves.get( ) ) {
		JediPainJK3MP( attacker );
	}
	if ( spawnArgs.GetBool( "creaturePain" ) ) {
		const bool mine = !idStr::Icmp( kind, "minemonster" );
		if ( mine ) {
			PlayPainSound( damage );
		}
		const int hold = jkx::CreaturePainJK3MP( mine, damage );
		if ( !hold ) {
			return false;
		}
		// MineMonster_Pain removes "attacking1_dmg" and "attacking2_dmg".
		// Those names do not cancel the actual attack1_dmg/attack2_dmg timers.
		spawnArgs.Delete( "attacking" );
		spawnArgs.SetInt( "takingPain", now + hold );
		spawnArgs.SetBool( "creatureWaiting", true );
		// NPC_MoveToGoal saved the last route even during a combat slide.
		// Restore its facing for the flinch without replacing the next aim.
		move.current_yaw = idMath::AngleNormalize180( spawnArgs.GetFloat( "lastPathYaw" ) );
		viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
		return jkx::PlayClipJK3MP( animator, "BOTH_PAIN1" ) > 0;
	}
	if ( jkx::ArenaBeast( kind ) ) {
		const bool rancor	  = !idStr::Icmp( kind, "rancor" );
		const bool infighting = jkx::SpeciesJK3MP( attacker, kind );
		// The grab/eat state is the beast's victim, not the spawner's count.
		idActor *held = rancor ? HeldVictimJK3( ) : NULL;
		if ( !held && attacker && attacker != opponent && !attacker->fl.notarget &&
			 attacker->IsType( idActor::Type ) ) {
			const bool	 replace = ( !attacker->entityNumber && !jk2::RandomInteger( gameLocal.random, 4 ) ) ||
								   !opponent || !opponent->health || jkx::SpeciesJK3MP( opponent, kind );
			const idVec3 here	 = jkx::OutcastActorOrigin( *this );
			if ( ( replace || jkx::RetaliateJK3MP( rancor, blockedMovesJK3MP,
												   ( jkx::ArenaSenseOrigin( *attacker ) - here ).LengthSqr( ) <
													   ( jkx::ArenaSenseOrigin( *opponent ) - here ).LengthSqr( ),
												   rancor ? 0 : jk2::RandomInteger( gameLocal.random, 5 ) ) ) &&
				 SetEnemy( attacker ) ) {
				lookForNewEnemyJK3MP = now + 5000 + jk2::RandomInteger( gameLocal.random, 10001 );
				if ( infighting ) {
					spawnArgs.SetInt( "infightUntil", now + 2000 + jk2::RandomInteger( gameLocal.random, 3001 ) );
				}
			}
		}
		// Neither monster falls through to NPC_Pain, even on a missed flinch.
		const bool hand = held && !spawnArgs.FindKey( "clearGrabbed" );
		const bool roaring = rancor ? !idStr::Icmp( pose, "BOTH_STAND1TO2" )
									: !idStr::Icmp( pose, "BOTH_GESTURE1" ) || !idStr::Icmp( pose, "BOTH_GESTURE2" );
		if ( ( !infighting && !( hand && !jk2::RandomInteger( gameLocal.random, 5 ) ) &&
			   jk2::RandomInteger( gameLocal.random, rancor ? 201 : 101 ) >= damage ) ||
			 !jkx::TimerDone( spawnArgs, "takingPain", now ) || roaring ) {
			return false;
		}
		if ( BeastRoarJK3MP( rancor ) ) {
			return true;
		}
		const bool attacking =
			!idStr::Icmp( pose, "BOTH_ATTACK2" ) ||
			( rancor ? !idStr::Icmp( pose, "BOTH_MELEE1" ) || !idStr::Icmp( pose, "BOTH_MELEE2" )
					 : !idStr::Icmp( pose, "BOTH_ATTACK1" ) || !idStr::Icmp( pose, "BOTH_ATTACK3" ) );
		if ( !jkx::BeastFlinchJK3MP( infighting, health, attacking ) ) {
			return false;
		}
		// A flinch faces the last route even when the attack had turned toward prey.
		move.current_yaw = idMath::AngleNormalize180( spawnArgs.GetFloat( "lastPathYaw" ) );
		viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
		spawnArgs.SetBool( "beastWaiting", true );
		if ( move.moveCommand == MOVE_TO_ENEMY ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "attacking" );
		const char *name =
			( rancor ? !hand : jk2::RandomInteger( gameLocal.random, 2 ) != 0 ) ? "BOTH_PAIN1" : "BOTH_PAIN2";
		const int duration = jkx::PlayClipJK3MP( animator, name );
		spawnArgs.SetInt( "takingPain", now + duration + jk2::RandomInteger( gameLocal.random, 501 ) );
		if ( !rancor ) {
			spawnArgs.Delete( "wampaGaitUntil" );
		}
		return duration > 0;
	}

	if ( spawnArgs.GetBool( "trooperPain" ) ) {
		if ( spawnArgs.GetBool( "infantryDuck" ) ) {
			SetCombatPointCrouch( false );
			spawnArgs.Delete( "infantryDuck" );
		}
		jkx::TrooperPainPosture( spawnArgs, now );
	}
	const int	skill	= g_npcspskill.GetInteger( );
	const int	maximum = spawnArgs.GetInt( "max_health" );
	const float chance	= jk2::NPCPainChance( jk2::painSource_t::ORDINARY, false, false, false, !opponent, 0, skill,
											  health, maximum, damage );
	const char *def		= painDamageName && *painDamageName ? painDamageName
						  : inflictor						? inflictor->spawnArgs.GetString( "def_damage" )
															: "";
	bool		flinch	= false;
	const bool	demp	= !idStr::Icmp( def, "demp2_damage" ) || !idStr::Icmp( def, "demp2_pulse_damage" );
	if ( demp && spawnArgs.GetBool( "cloaked" ) ) {
		JediCloakJK3MP( false );
	}
	bool		shock	= false;
	if ( !idStr::Icmp( kind, "remote" ) || !idStr::Icmp( kind, "probe" ) ) {
		// Primary fire arrives on the projectile. A pulse can reuse its damage definition on the shooter.
		const bool pulse = demp && ( !idStr::Icmp( def, "demp2_pulse_damage" ) || !inflictor ||
									 !inflictor->IsType( idProjectile::Type ) );
		AirbornePainJK3MP( attacker, !idStr::Icmp( kind, "remote" ), damage, pulse );
	} else if ( !idStr::Icmp( kind, "mouse" ) ) {
		spawnArgs.SetBool( "look_for_enemies", false );
		spawnArgs.SetBool( "backingUp", !demp );
		spawnArgs.SetBool( "spinning", demp );
		shock = demp;
	} else if ( jkx::ArenaAstromech( kind ) ) {
		// Both astromechs can lose the dome in codemp. Only SP protects R2.
		const bool spinning = spawnArgs.GetBool( "headOff" ) || spawnArgs.GetInt( "roam" ) >= now;
		switch ( jkx::DroidPain( demp, !demp && jk2::RandomFloat( gameLocal.random, 0.0f, 1.0f ) < chance, health,
								 spawnArgs.GetInt( "spawnflags" ), spinning,
								 spawnArgs.GetInt( "vehicleDroidOwner" ) != 0 ) ) {
			case jkx::droidPain_t::Head:
				shock = true;
				DroidHeadOffJK3MP( );
				ServerSendInstanceEvent( EVENT_DROID_HEAD_OFF, NULL, false, -1 );
				spawnArgs.SetInt( "droidsmoketotal", now + 5000 );
				spawnArgs.SetInt( "droidspark", now + 100 );
				jkx::DroidEffectJK3MP( *this, "fx_r5_chunks" );
				jkx::DroidEffectJK3MP( *this, "fx_r5_head" );
				break;
			case jkx::droidPain_t::Spin:
				flinch = jkx::PlayClipJK3MP( animator,
											 !idStr::Icmp( pose, "BOTH_STAND2" ) ? "BOTH_PAIN1" : "BOTH_PAIN2" ) > 0;
				spawnArgs.SetInt( "roam", now + 1000 + jk2::RandomInteger( gameLocal.random, 1001 ) );
				break;
			case jkx::droidPain_t::None:
				break;
		}
	}

	if ( shock ) {
		spawnArgs.SetInt( "shockedUntil", jkx::DroidShockDeadline( now ) );
		SendBodyPowerJK3MP( -1 );
	}

	// NPC_Droid_Pain runs the generic response even after a head loss.
	if ( !attacker || attacker == this ) {
		jkx::PushVoiceJK3MP( *this, damage, arenaSaberMoves.get( ) != NULL );
		JediDropJK3MP( true );
		return flinch;
	}
	const jkx::npcTeamMP_t side = jkx::ArenaNPCSide( *this );
	const bool			   friendly =
		side != jkx::npcTeamMP_t::Free && attacker->IsType( idActor::Type ) && side == jkx::ArenaNPCSide( *attacker );
	idEntity *theirEnemy = NULL;
	if ( friendly && attacker->IsType( idAI::Type ) ) {
		theirEnemy = static_cast<idAI *>( attacker )->GetEnemy( );
	} else if ( friendly && attacker->IsType( idPlayer::Type ) ) {
		idEntityPtr<idEntity> previous;
		if ( previous.SetSpawnId( attacker->spawnArgs.GetInt( "opponentSpawnId" ) ) ) {
			theirEnemy = previous.GetEntity( );
		}
	}
	const jkx::friendlyPain_t response =
		jkx::FriendlyPainJK3MP( friendly, attacker == opponent || theirEnemy == this, opponent || theirEnemy,
								attacker->entityNumber == 0, spawnArgs.GetInt( "charmUntil" ) != 0 );
	const bool normal = response == jkx::friendlyPain_t::Normal;
	if ( response == jkx::friendlyPain_t::Accident ) {
		// Still run pain or flee instructions for a stray hit. This early
		// path never fires paintarget or changes the victim's enemy.
		if ( health > maximum / 3 || !ActivateBehaviorSlot( "fleescript" ) ) {
			ActivateBehaviorSlot( "actor_pain_function" );
		}
	}
	if ( normal ? !spawnArgs.GetBool( "ignore_pain" ) : response != jkx::friendlyPain_t::Charmed ) {
		if ( normal ) {
			spawnArgs.Delete( "mind_trick_until" );
			spawnArgs.Delete( "mind_trick_owner" );
		}
		const bool			warn   = !normal && damage != -1 && jk2::RandomInteger( gameLocal.random, 2 );
		const bool saber = jkxWeaponFire::Equipped( *attacker ) == jkx::weapon_t::WP_SABER;
		const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
		// The baton has its own MOD. Only punches and kicks bypass debounce.
		const bool	melee	= !idStr::Icmp( def, "academy_melee_damage" ) ||
							  !idStr::Icmp( def, "academy_heavy_melee_damage" ) || !idStr::Icmp( def, "damage_kick" ) ||
							  !idStr::Icmp( def, "damage_kick_flip_mp" );
		const bool	crush	= !idStr::Icmp( def, "damage_crush" ) || !idStr::Icmp( def, "damage_moverCrush" );
		const bool	thermal = weapon == jkx::weapon_t::WP_THERMAL && spawnArgs.GetInt( "weaponUntil" ) > now;
		const float generic = jk2::NPCPainChance( melee ? jk2::painSource_t::MELEE : jk2::painSource_t::ORDINARY,
												  saber || crush || ( !melee && !idStr::Icmp( kind, "protocol" ) ),
												  side == jkx::npcTeamMP_t::Player && !attacker->entityNumber,
												  !idStr::Icmp( kind, "desann" ), !opponent, spawnArgs.GetInt( "rank" ),
												  skill, health, maximum, damage );
		if ( jkx::ChoosePainJK3MP( thermal, melee, now, painTime, damage ) &&
			 jk2::RandomFloat( gameLocal.random, 0.0f, 1.0f ) < generic ) {
			const idAnimBlend &legs			 = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
			const char		  *lower		 = legs.AnimFullName( );
			const bool		   wheel		 = jkx::CartwheelPainPose( lower );
			const bool		   protectedMove = jkx::ProtectPainPoseJK3MP(
				jk2::InKnockdown( legs, now ), jkx::SpinFlipOrRollPose( lower ), wheel,
				jkx::SpecialAttackForVariant( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
											  jkx::gameVariant_t::JK3MP ) );
			int anim = 0;
			if ( spawnArgs.GetInt( "force_grip_until" ) >= now ) {
				AddVoiceEventJK3MP( "snd_choke", 1 + jk2::RandomInteger( gameLocal.random, 3 ), 0 );
			} else {
				if ( !protectedMove ) {
					if ( melee || weapon == jkx::weapon_t::WP_SABER ) {
						anim = jkx::PickSaberPainAnim( animator );
					}
					if ( !anim ) {
						// G_PickPainAnim is disabled in codemp. Use the full named bank.
						anim = jkx::RandomPainAnim( animator, 1, 18 );
					}
					if ( arenaSaberMoves.get( ) ) {
						spawnArgs.SetInt( "saberAnimLevel", 1 );
						arenaSaberMoves->Reset( );
					}
					if ( anim ) {
						const bool legsOnly = wheel || jkx::CrouchPoseJK3( lower, true );
						animator.PlayAnim( legsOnly ? ANIMCHANNEL_LEGS : ANIMCHANNEL_ALL, anim, now, 0 );
						flinch = true;
					}
				}
				if ( warn ) {
					AddVoiceEventJK3MP( "snd_ffwarn", 1, 2000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
				} else if ( spawnArgs.GetInt( "voiceTaskUntil" ) <= now ) {
					PlayPainSound( damage );
				}
			}
			// A protected or choked actor has no selected clip. Never index
			// the animation library with Raven's -1 sentinel.
			painTime = now + ( anim ? jkx::NominalAnimLength( animator, anim ) : 0 );
			SetPainDebounceTime( painTime );
			spawnArgs.Delete( "weaponUntil" );
		}
		if ( normal && attacker->IsType( idActor::Type ) ) {
			// NPC_CheckAttacker deliberately ignores locked enemies in MP.
			// Its final skill roll still applies only to client slot zero.
			const bool duel = jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER && jkx::SaberDamageMP( def );
			const jkx::painTarget_t result =
				jkx::PainTarget( false, attacker->fl.notarget, attacker == opponent, opponent && opponent->health > 0,
								 duel, attacker->entityNumber == 0 );
			if ( result == jkx::painTarget_t::Acquire ) {
				if ( opponent ) {
					ClearEnemy( );
				}
				SetEnemy( attacker );
			} else if ( result == jkx::painTarget_t::RememberOnPlayer &&
						jkx::RememberPain( skill, jk2::RandomFloat( gameLocal.random, 0.0f, 1.0f ) ) ) {
				attacker->spawnArgs.SetInt( "opponentSpawnId", gameLocal.GetSpawnId( this ) );
			}
		}
	}
	if ( normal ) {
		ActivatePainBehavior( attacker );
	}
	jkx::PushVoiceJK3MP( *this, damage, arenaSaberMoves.get( ) != NULL );
	JediDropJK3MP( true );
	return flinch;
}

int jkxNPC::MindTrickJK3MP( idPlayer &caster, int rank ) {
	if ( !gameLocal.isServer || rank < 1 || rank > 3 || spawnArgs.GetBool( "no_force" ) ) {
		return -1;
	}
	// ForceTelepathyCheckDirectNPCTarget excludes specific classes. In
	// particular ranged infantry still intercept the direct trace.
	static const char *const excluded[] = { "galakmech", "atst",	 "probe",	 "gonk",  "r2d2",
											"r5d2",		 "mark1",	 "mark2",	 "mouse", "seeker",
											"remote",	 "protocol", "bobafett", "rancor" };
	for ( const char *kind : excluded ) {
		if ( jkx::SpeciesJK3MP( this, kind ) ) {
			return -1;
		}
	}
	const jkx::weapon_t				held = jkxWeaponFire::Equipped( *this );
	const jkx::trickReactionJK3MP_t reaction =
		jkx::TrickReactionJK3MP( held == jkx::weapon_t::WP_SABER || jkx::SpeciesJK3MP( this, "reborn" ),
								 spawnArgs.GetBool( "no_mind_trick" ), held != jkx::weapon_t::WP_NONE, rank );
	const jkx::npcTeamMP_t side		  = jkx::ArenaNPCSide( *this );
	const jkx::npcTeamMP_t playerSide = jkx::ArenaNPCSide( caster );
	const bool			   hostile	  = side != ( gameLocal.IsTeamGame( ) ? playerSide : jkx::npcTeamMP_t::Free );
	int cost = jkx::TrickCostJK3MP( hostile, side == playerSide, health > 0 && !spawnArgs.GetBool( "no_response" ) );
	if ( ActivateMindTrick( ) ) {
		cost = jkx::TrickCostJK3MP( true, false, false );
	} else if ( hostile ) {
		if ( reaction == jkx::trickReactionJK3MP_t::Resist ) {
			// WP_ForceMindTrick charges the caster, but Jedi and even
			// blaster Reborn keep their target and allegiance.
			if ( health > 0 ) {
				const bool	boss = jkx::SpeciesJK3MP( this, "desann" ) || jkx::SpeciesJK3MP( this, "tavion" );
				const char *cue	 = jkx::JediResistanceCue( boss, JediRandomJK3MP );
				AddVoiceEventJK3MP( cue, 1 + JediRandomJK3MP( 3 ), 2000 );
			}
		} else if ( reaction == jkx::trickReactionJK3MP_t::Charm ) {
			// Raven assigns a leader but does not force a follow order.
			spawnArgs.Set( "charmPreviousSide", spawnArgs.GetString( "npc_team" ) );
			spawnArgs.Set( "charmPreviousEnemy", spawnArgs.GetString( "npc_enemy_team" ) );
			spawnArgs.SetInt( "charmPreviousOwner", spawnArgs.GetInt( "teamowner" ) );
			Charm( caster, 15000 );
			const bool red = caster.team == TEAM_MARINE;
			const bool teams = gameLocal.IsTeamGame( );
			spawnArgs.Set( "npc_team", !teams ? "neutral" : red ? "enemy" : "player" );
			spawnArgs.Set( "npc_enemy_team", !teams ? "neutral" : red ? "player" : "enemy" );
			spawnArgs.SetInt( "teamowner", !teams ? 3 : red ? 1 : 2 );
			SendReticleJK3MP( -1 );
		} else if ( reaction == jkx::trickReactionJK3MP_t::Confuse ) {
			const bool gaze	 = lookTarget.GetEntity( ) && !lookTarget.GetEntity( )->entityNumber;
			const bool alert = jkx::ConfusionVoiceJK3MP(
				GetEnemy( ) != NULL, spawnArgs.GetInt( "enemyLastVisible", "-1" ), gaze, gameLocal.time );
			const int draw = health > 0 && alert ? jk2::RandomInteger( gameLocal.random, 2 ) : 0;
			const int cue =
				jkx::ConfusionCue( health > 0, alert, spawnArgs.GetInt( "investigateUntil" ) > gameLocal.time, draw );
			if ( cue ) {
				spawnArgs.SetInt( "blockedSpeechDebounceTime", 0 );
				AddVoiceEventJK3MP( "snd_confuse", cue, 2000 );
			}
			spawnArgs.SetInt( "mind_trick_until", gameLocal.time + rank * 5000 );
			spawnArgs.SetInt( "mind_trick_owner", gameLocal.GetSpawnId( &caster ) );
			spawnArgs.SetInt( "enemyLastVisible", gameLocal.time );
			spawnArgs.Delete( "investigateCount" );
			ClearEnemy( );
		}
	} else if ( !hostile && side == playerSide && health > 0 && !spawnArgs.GetBool( "no_response" ) ) {
		UseResponse( &caster, false );
	}
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/jk2/force_touch", false );
	if ( effect ) {
		gameLocal.PlayEffect( effect, GetEyePosition( ), viewAxis, false, vec3_origin, true, false, EC_IMPACT );
	}
	return cost;
}

void jkxNPC::DroidHeadOffJK3MP( ) {
	HideDroidHead( );
}

void jkxNPC::ApplyDroidPoseJK3MP( ) {
	if ( IsType( jkxInterrogator::Type ) ) {
		static_cast<jkxInterrogator *>( this )->ApplyToolsJK3MP( );
		return;
	}
	const jointHandle_t skull = animator.GetJointHandle( "cranium" );
	if ( skull != INVALID_JOINT ) {
		animator.SetJointAxis( skull, JOINTMOD_LOCAL, idAngles( 0, 0, droidYaw ).ToMat3( ) );
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "r2d2" ) ) {
		const jointHandle_t eye = animator.GetJointHandle( "f_eye" );
		if ( eye != INVALID_JOINT ) {
			animator.SetJointAxis( eye, JOINTMOD_LOCAL, droidEye.ToMat3( ) );
		}
	}
}

#include "../Disintegration.h"
#include "../../ai/ActorFeedback.h"

void jkxNPC::DamageShockJK3MP( bool demp, bool missile ) {
	const int now	= gameLocal.time;
	const int prior = spawnArgs.GetInt( "shockedUntil" );
	int		  until = prior;
	if ( demp && spawnArgs.GetBool( "cloaked" ) ) {
		JediCloakJK3MP( false );
	}
	if ( demp && prior < now ) {
		until = now + 300 + gameLocal.random.RandomInt( 501 );
	}
	until = jkx::DroidShockJK3MP( now, until, missile && jkx::ArenaGroundDroid( spawnArgs.GetString( "npc_class" ) ) );
	if ( until != prior ) {
		spawnArgs.SetInt( "shockedUntil", until );
		SendBodyPowerJK3MP( -1 );
	}
}

void jkxNPC::BatonShockJK3MP( ) {
	if ( gameLocal.isServer ) {
		spawnArgs.SetInt( "shockedUntil", gameLocal.time + 700 );
		ServerSendInstanceEvent( EVENT_BATON_SHOCK, NULL, false, -1 );
	}
}

void jkxNPC::SendDisintegration( const idVec3 &point ) {
	jkx::SendDisintegrationJK3MP( *this, EVENT_DISINTEGRATE, point );
}

bool jkxNPC::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_BEAST_LIMB && GetGameTitle( ) == jkx::GAME_JK3 ) {
		return ReceiveBeastLimbJK3MP( msg );
	}
	if ( event == EVENT_RETICLE && GetGameTitle( ) == jkx::GAME_JK3 ) {
		return ReceiveReticleJK3MP( time, msg );
	}
	if ( event == EVENT_STARTSOUNDSHADER && gameLocal.isClient && GetGameTitle( ) == jkx::GAME_JK3 &&
		 msg.GetRemainingReadBits( ) == 40 && msg.GetData( )[ msg.GetSize( ) - 1 ] == SND_CHANNEL_BODY2 ) {
		const char *motor = spawnArgs.GetString( "snd_motor", spawnArgs.GetString( "snd_probe_hover" ) );
		if ( *motor ) {
			idBitMsg	  copy	= msg;
			const idDecl *sound = idGameLocal::ReadDecl( copy, DECL_SOUND );
			if ( sound && sound == declManager->FindSound( motor, false ) ) {
				// Ordered stops supersede a delayed loop. An acknowledged PVS
				// entry can also race the initial broadcast, so don't rewind it.
				const idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, GetSoundEmitter( ) );
				if ( !fl.networkStale && !aifl.dead &&
					 ( !emitter || !emitter->CurrentlyPlaying( SND_CHANNEL_BODY2 ) ) ) {
					StartSoundShader( static_cast<const idSoundShader *>( sound ), SND_CHANNEL_BODY2, 0, false, NULL );
				}
				return true;
			}
		}
	}
	if ( event == EVENT_BODY_POWER && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( gameLocal.isClient && msg.GetRemainingReadBits( ) == 40 ) {
			const int effect = msg.ReadByte( );
			const int until	 = msg.ReadLong( );
			if ( effect <= 2 && until >= 0 ) {
				spawnArgs.SetBool( "force_rage", effect == 1 );
				JediDestroyerLoopJK3MP( effect == 1 );
				spawnArgs.SetBool( "force_protect", effect == 2 );
				if ( until > gameLocal.time ) {
					spawnArgs.SetInt( "shockedUntil", until );
				}
			}
		}
		return true;
	}
	if ( event == EVENT_NPC_SHIELD_HIT && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( gameLocal.isClient && !fl.networkStale && health > 0 && msg.GetRemainingReadBits( ) == 16 ) {
			const int index = msg.ReadByte( );
			shieldShell.ReceiveMP( index, msg.ReadByte( ) );
		}
		return true;
	}
	if ( event == EVENT_BATON_SHOCK && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( gameLocal.isClient && msg.GetRemainingReadBits( ) == 0 && time + 700 > gameLocal.time ) {
			spawnArgs.SetInt( "shockedUntil", time + 700 );
		}
		return true;
	}
	if ( event == EVENT_VEHICLE_DROID && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( gameLocal.isClient && msg.GetRemainingReadBits( ) == 32 ) {
			spawnArgs.SetInt( "vehicleDroidOwner", msg.ReadLong( ) );
			UpdateVisuals( );
		}
		return true;
	}
	if ( event == EVENT_DISINTEGRATE && GetGameTitle( ) == jkx::GAME_JK3 ) {
		jkx::ReceiveDisintegrationJK3MP( *this, time, msg );
		return true;
	}
	if ( event == EVENT_RANCOR_SHAKE && GetGameTitle( ) == jkx::GAME_JK3 ) {
		jkxScreenShake::Receive( *this, msg );
		return true;
	}
	if ( event == EVENT_SABER_LOCK_POSE && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( msg.GetRemainingReadBits( ) == 80 ) {
			const int clip	= msg.ReadShort( );
			const int from	= msg.ReadShort( );
			const int frame = msg.ReadShort( );
			const int start = msg.ReadLong( );
			if ( clip > 0 && clip < animator.NumAnims( ) && from >= 0 && frame >= 0 &&
				 Max( from, frame ) < animator.NumFrames( clip ) && start >= lockStartJK3MP && start <= time ) {
				SetLockPoseJK3MP( clip, from, frame, start );
			}
		}
		return true;
	}
	if ( event == EVENT_SABER_CLASH && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( msg.GetRemainingReadBits( ) == 96 ) {
			idVec3 point;
			for ( int i = 0; i < 3; ++i ) {
				point[ i ] = msg.ReadFloat( );
				if ( FLOAT_IS_NAN( point[ i ] ) || FLOAT_IS_INF( point[ i ] ) ) {
					return true;
				}
			}
			PresentClashJK3MP( point, time );
		}
		return true;
	}
	if ( ( event == EVENT_CLOAK_ON || event == EVENT_CLOAK_OFF ) && GetGameTitle( ) == jkx::GAME_JK3 ) {
		spawnArgs.SetBool( "cloaked", event == EVENT_CLOAK_ON );
		fl.notarget = event == EVENT_CLOAK_ON;
		return true;
	}
	if ( event == EVENT_HILT_FLIGHT && GetGameTitle( ) == jkx::GAME_JK3 ) {
		return ReceiveJediFlightJK3MP( time, msg );
	}
	if ( ( event == EVENT_SABER_ON || event == EVENT_SABER_OFF ) && GetGameTitle( ) == jkx::GAME_JK3 ) {
		spawnArgs.SetBool( "saber_active", event == EVENT_SABER_ON );
		spawnArgs.Delete( "saberHolstered" );
		return true;
	}
	if ( event == EVENT_MARK_SURFACES && jkx::IsMarkJK3MP( *this ) ) {
		if ( gameLocal.isClient && msg.GetRemainingReadBits( ) >= 8 ) {
			MarkSurfacesJK3MP( msg.ReadByte( ) );
		}
		return true;
	}
	if ( event == EVENT_DROID_POSE && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( gameLocal.isClient &&
			 ( IsType( jkxInterrogator::Type ) || jkx::ArenaAstromech( spawnArgs.GetString( "npc_class" ) ) ) &&
			 jkx::AcceptDroidPoseJK3MP( time, droidPoseTime, msg.GetRemainingReadBits( ),
										spawnArgs.GetBool( "headOff" ) ) ) {
			droidPoseTime = time;
			droidYaw	  = SHORT2ANGLE( msg.ReadUShort( ) );
			for ( int i = 0; i < 3; ++i ) {
				droidEye[ i ] = SHORT2ANGLE( msg.ReadUShort( ) );
			}
			ApplyDroidPoseJK3MP( );
		}
		return true;
	}
	if ( event == EVENT_DROID_HEAD_OFF && GetGameTitle( ) == jkx::GAME_JK3 &&
		 jkx::ArenaAstromech( spawnArgs.GetString( "npc_class" ) ) ) {
		DroidHeadOffJK3MP( );
		return true;
	}
	if ( event != EVENT_DROID_LOOK || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return idAI::ClientReceiveEvent( event, time, msg );
	}
	if ( time >= actorLookMessage && msg.GetRemainingReadBits( ) == 32 ) {
		actorLookMessage = time;
		actorLookSpawn	 = msg.ReadLong( );
	}
	return true;
}

void jkxNPC::ClientPredictionThink( ) {
	if ( gameLocal.isClient && gameLocal.isNewFrame && GetGameTitle( ) == jkx::GAME_JK3 ) {
		ActorLookJK3MP( );
		UpdateFace( );
	}
	idAI::ClientPredictionThink( );
	if ( gameLocal.isClient && gameLocal.isNewFrame && GetGameTitle( ) == jkx::GAME_JK3 ) {
		PresentCloakJK3MP( );
		PresentHiltsJK3MP( );
	}
}

void jkxNPC::ActorLookJK3MP( ) {
	const int  now	   = gameLocal.time;
	const bool visible = health > 0 && !IsHidden( ) && !af.IsActive( );
	// G_G2NPCAngles turns both astromech craniums. R2's independently
	// randomized f_eye is a separate bone from this target-driven yaw.
	const bool droid   = jkx::ArenaAstromech( spawnArgs.GetString( "npc_class" ) );
	if ( droid && ( gameLocal.isClient || spawnArgs.GetBool( "headOff" ) ) ) {
		// The lens and cranium are server bone overrides. Unlike a humanoid
		// look target their angles remain valid even outside the target PVS.
		return;
	}
	idEntity *target = NULL;
	if ( gameLocal.isServer ) {
		// Check after this command's enemy acquisition, before publishing
		// the target. An expired or competing greeting yields immediately.
		if ( lookTarget || spawnArgs.FindKey( "temporaryLookId" ) ) {
			CheckLookTarget( );
		}
		if ( visible ) {
			target = lookTarget ? lookTarget.GetEntity( ) : GetEnemy( );
		}
		if ( target && !droid ) {
			// WP_SaberStartMissileBlockCheck copies the explicit NPC gaze
			// even without a saber. Its early weapon and posture gates still apply.
			const idDict *saber = jkx::SaberDefinition( spawnArgs.GetString( "saber" ) );
			if ( spawnArgs.GetInt( "weaponUntil" ) > now || ( saber && !saber->GetBool( "activeBlocking", "1" ) ) ||
				 jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), now ) ) {
				target = NULL;
			}
		}
	} else if ( visible && actorLookSpawn && now - actorLookMessage < 1000 ) {
		idEntityPtr<idEntity> look;
		look.SetSpawnId( actorLookSpawn );
		target = look.GetEntity( );
	}
	if ( target && ( target->GetInstance( ) != GetInstance( ) || target->fl.networkStale ) ) {
		target = NULL;
	}
	if ( !droid && !target && !actorLookUntil && !actorLookSpawn ) {
		return;
	}
	const jointHandle_t joint = animator.GetJointHandle( "cranium" );
	const jointHandle_t chest = droid ? INVALID_JOINT : animator.GetJointHandle( "thoracic" );
	const jointHandle_t neck  = droid ? INVALID_JOINT : animator.GetJointHandle( "cervical" );
	// Match the humanoid rig, not a model path. The wampa also has all
	// three neck-chain joints but lacks the humanoid Motion bolt.
	const bool humanoid = !droid && joint != INVALID_JOINT && chest != INVALID_JOINT && neck != INVALID_JOINT &&
						  animator.GetJointHandle( "Motion" ) != INVALID_JOINT && !IsInVehicle( );
	if ( !droid && !humanoid ) {
		target = NULL;
	}
	if ( gameLocal.isServer && !droid ) {
		const int next = target ? gameLocal.GetSpawnId( target ) : 0;
		if ( jkx::SendDroidLookJK3MP( actorLookSpawn, next, now - actorLookMessage ) ) {
			actorLookSpawn	 = next;
			actorLookMessage = now;
			SendActorLookJK3MP( -1 );
		}
	}
	if ( !droid ) {
		if ( !target && !actorLookUntil ) {
			return;
		}
		// CG_G2PlayerAngles levels the gaze before subtracting view angles.
		// Arena AI replicates yaw alone, so there is no pitch to counter.
		float desired = 0.0f;
		if ( target ) {
			const idVec3 delta = target->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
			desired			   = idMath::AngleNormalize180( delta.ToYaw( ) - move.current_yaw );
			actorLookUntil	   = now + 1000;
		}
		const bool smoothing		  = visible && humanoid && actorLookUntil > now;
		actorHeadYaw				  = jkx::LookAngleJK3MP( actorHeadYaw, desired, 70.0f, smoothing );
		const jkx::lookYawJK3MP_t yaw = jkx::LookYawJK3MP( actorHeadYaw, 0.0f );
		if ( smoothing ) {
			animator.SetJointAxis( chest, JOINTMOD_LOCAL, idAngles( 0, 0, yaw.chest ).ToMat3( ) );
			animator.SetJointAxis( neck, JOINTMOD_LOCAL, idAngles( 0, 0, yaw.neck ).ToMat3( ) );
			animator.SetJointAxis( joint, JOINTMOD_LOCAL, idAngles( 0, 0, yaw.head ).ToMat3( ) );
		} else {
			actorLookUntil				 = 0;
			const jointHandle_t joints[] = { chest, neck, joint };
			for ( jointHandle_t handle : joints ) {
				if ( handle != INVALID_JOINT ) {
					animator.ClearJoint( handle );
				}
			}
		}
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) && ( !smoothing || now >= actorLookStep ) ) {
			actorLookStep = now + 250;
			gameLocal.Printf( "JKX_NPC_LOOK role=%s entity=%d time=%d target=%d desired=%.2f chest=%.2f neck=%.2f "
							  "head=%.2f active=%d\n",
							  gameLocal.isClient ? "replica" : "server", entityNumber, now,
							  target ? target->entityNumber : -1, desired, yaw.chest, yaw.neck, yaw.head,
							  int( smoothing ) );
		}
		return;
	}
	if ( now < actorLookStep ) {
		return;
	}
	actorLookStep = now + 50;
	if ( joint == INVALID_JOINT ) {
		return;
	}
	float desired = move.current_yaw;
	if ( target ) {
		const idVec3 eye = target->IsType( idActor::Type ) ? static_cast<idActor *>( target )->GetEyePosition( )
														   : target->GetPhysics( )->GetOrigin( );
		// G_CheckLookTarget first subtracts the eye angles. The separate
		// cranium correction below subtracts the body yaw after smoothing.
		desired		   = idMath::AngleNormalize180( ( eye - GetEyePosition( ) ).ToYaw( ) - move.current_yaw );
		actorLookUntil = now + 1000;
	}
	const bool smoothing = visible && actorLookUntil > now;
	actorHeadYaw		 = jkx::DroidHeadYawJK3MP( actorHeadYaw, idMath::AngleNormalize180( desired ), smoothing );
	const float yaw		 = smoothing ? actorHeadYaw - move.current_yaw : 0.0f;
	if ( !smoothing ) {
		actorLookUntil = 0;
	}
	if ( ANGLE2SHORT( droidYaw ) != ANGLE2SHORT( yaw ) ) {
		droidYaw = yaw;
		ApplyDroidPoseJK3MP( );
		SendDroidPoseJK3MP( -1 );
	}
}

namespace jkx {

static void DroidTurnJK3MP( idAnimator &rig, float yaw ) {
	const int anim = rig.GetAnim( DroidTurn( yaw ) );
	if ( anim && rig.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != anim ) {
		rig.PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
	}
}

static void DroidPatrolNoiseJK3MP( jkxNPC &actor, bool passenger ) {
	const int now = gameLocal.time;
	if ( !DroidNoiseDueJK3MP( now, actor.spawnArgs.GetInt( "patrolNoise", "-1" ), passenger, ResponseRandom ) ) {
		return;
	}
	// Droid_Patrol always talks on a live route when the timer expires.
	// The separate 1-in-21 G_DroidSounds draw belongs to vehicle passengers.
	const char *kind   = actor.spawnArgs.GetString( "npc_class" );
	const int	count  = DroidChatterCount( !idStr::Icmp( kind, "r5d2" ), !idStr::Icmp( kind, "gonk" ) );
	const int	sample = 1 + jk2::RandomInteger( gameLocal.random, count );
	actor.StartSound( va( "snd_chatter%d", sample ), SND_CHANNEL_ANY, 0, true, NULL );
	actor.spawnArgs.SetInt( "patrolNoise", now + 2000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
}

} // namespace jkx

namespace jkx {

static specialistMP_t ArenaSpecialist( const jkxNPC &actor, bool forcedMarch ) {
	const char	  *kind = actor.spawnArgs.GetString( "npc_class" );
	specialistMP_t role = specialistMP_t::Default;
	if ( !idStr::Icmp( kind, "rancor" ) ) {
		role = specialistMP_t::Rancor;
	} else if ( !idStr::Icmp( kind, "wampa" ) ) {
		role = specialistMP_t::Wampa;
	} else if ( !idStr::Icmp( kind, "bobafett" ) ) {
		role = specialistMP_t::Fett;
	} else if ( !idStr::Icmp( kind, "howler" ) || !idStr::Icmp( kind, "minemonster" ) ) {
		role = specialistMP_t::Creature;
	} else if ( ArenaGroundDroid( kind ) ) {
		role = specialistMP_t::Droid;
	} else if ( !idStr::Icmp( kind, "mark1" ) || !idStr::Icmp( kind, "mark2" ) ) {
		// OpenJK enables these enemy behavior sets. The original codemp
		// dispatcher asserted and returned before calling either one.
		role = specialistMP_t::Mark;
	} else if ( !idStr::Icmp( kind, "remote" ) ) {
		role = specialistMP_t::Remote;
	} else if ( !idStr::Icmp( kind, "probe" ) ) {
		role = specialistMP_t::Probe;
	} else if ( !idStr::Icmp( kind, "seeker" ) ) {
		role = specialistMP_t::Seeker;
	} else if ( actor.IsType( jkxSentry::Type ) && IsProbeOrder( actor.spawnArgs.GetString( "behavior" ) ) ) {
		role = specialistMP_t::Sentry;
	} else if ( actor.IsType( jkxInterrogator::Type ) && IsProbeOrder( actor.spawnArgs.GetString( "behavior" ) ) ) {
		role = specialistMP_t::Interrogator;
	} else if ( !idStr::Icmp( kind, "atst" ) ) {
		role = specialistMP_t::Walker;
	} else if ( !idStr::Icmp( kind, "galakmech" ) ) {
		role = specialistMP_t::Disabled;
	}
	const npcTeamMP_t side = ArenaNPCSide( actor );
	return SpecialistJK3MP( role, jkxWeaponFire::Equipped( actor ), forcedMarch, side == npcTeamMP_t::Enemy,
							side == npcTeamMP_t::Neutral );
}

} // namespace jkx

void jkxNPC::ReleaseVehicleDroidJK3MP( bool vulnerableOnly ) {
	aifl.undying = false;
	if ( !vulnerableOnly ) {
		// Retain the explicit zero for clients returning to this instance.
		spawnArgs.SetInt( "vehicleDroidOwner", 0 );
		GetPhysics( )->GetClipModel( )->SetOwner( NULL );
		SendVehicleDroidJK3MP( -1 );
		UpdateVisuals( );
	}
}

bool jkxNPC::SetGrapplePoseMP( const char *clip, int extraTime ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ||
		 GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || IsHidden( ) || firstThinkJK3MP < 0 ) {
		return false;
	}
	const int anim	   = animator.GetAnim( clip );
	const int duration = jkx::NominalAnimLength( animator, anim );
	if ( !duration ) {
		return false;
	}
	if ( arenaSaberMoves.get( ) ) {
		if ( arenaSaberMoves->Paired( ) ) {
			arenaSaberMoves->UpdateSaberLock( *this, true );
		}
		arenaSaberMoves->ClearBladeHistory( );
		arenaSaberMoves->RestoreMove( jkx::LS_READY, 0, 0, 0 );
		SaberActiveJK3MP( true, false );
	}
	grappleAnimJK3MP  = anim;
	grappleStartJK3MP = gameLocal.time;
	RestoreGrappleMP( duration + extraTime );
	return true;
}

void jkxNPC::RestoreGrappleMP( int remaining ) {
	grappleUntilJK3MP = remaining > 0 ? gameLocal.time + remaining : 0;
	spawnArgs.SetInt( "weaponUntil", grappleUntilJK3MP );
	if ( !grappleUntilJK3MP || health <= 0 ) {
		return;
	}
	// G_GrabSomeMofos restores the victim's pose after its own pain
	// reaction. Keep the original frame for native AI snapshots as well.
	animator.Clear( ANIMCHANNEL_TORSO, gameLocal.time, 0 );
	animator.Clear( ANIMCHANNEL_LEGS, gameLocal.time, 0 );
	animator.PlayAnim( ANIMCHANNEL_ALL, grappleAnimJK3MP, gameLocal.time, 0 );
	animator.CurrentAnim( ANIMCHANNEL_ALL )->SetStartTime( grappleStartJK3MP );
}

bool jkxNPC::GrappleChannelsMP( ) {
	return health > 0 && !IsHidden( ) && gameLocal.time < grappleUntilJK3MP &&
		   animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) == grappleAnimJK3MP &&
		   !animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) &&
		   !animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( );
}

void jkxNPC::FaceGrapplerMP( const idAngles &angles ) {
	// Facing a partner temporarily must not consume a script turn or clear
	// the target the NPC will resume tracking after release.
	move.current_yaw = idMath::AngleNormalize180( angles.yaw );
	move.turnVel	 = 0;
	lookAng.pitch	 = idMath::AngleNormalize180( angles.pitch );
	viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	UpdateVisuals( );
}

void jkxNPC::UpdateFlightGuardJK3MP( ) {
	const bool flying = jediFlightJK3MP.rank != 0;
	JediFlightUpdateJK3MP( );
	if ( flying || jediFlightJK3MP.rank ) {
		jkxSaberMoveController::UpdateFlightGuardMP( *this, jediFlightJK3MP.position,
													 jediFlightJK3MP.rank && !jediRetrieveAfter &&
														 spawnArgs.GetBool( "saber_active" ) );
	}
}

static void UpdateGaitRateJK3MP( idAnimator &rig, const idDict &args ) {
	const bool rage	 = args.GetBool( "force_rage" );
	const bool speed = args.GetBool( "force_speed" );
	for ( int channel : { ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO } ) {
		const idAnimBlend *pose = rig.CurrentAnim( channel );
		// One-shots already have an owner (e.g. a saber move or ICARUS
		// hold). Never feed a presentation multiplier back into travel.
		if ( !pose->Anim( ) || pose->GetCycleCount( ) >= 0 || pose->Anim( )->TotalMovementDelta( ) != vec3_zero ) {
			continue;
		}
		const float rate = jkx::GaitRateJK3MP( pose->AnimFullName( ), channel == ANIMCHANNEL_TORSO, rage, speed );
		jkx::SetBodyPlaybackRate( rig, channel, pose->AnimNum( ), rate );
	}
}

void jkxNPC::ThinkJK3MP( ) {
	if ( gameLocal.isClient || firstThinkJK3MP < 0 ) {
		return;
	}
	for ( const char *key : { "boonUntil", "ysalamiriUntil" } ) {
		const int until = spawnArgs.GetInt( key );
		if ( until && !jkx::ItemActiveJK3MP( until, gameLocal.time ) ) {
			spawnArgs.Delete( key );
		}
	}
	// ClientTimerActions runs on the client's second boundary, independent
	// of the pickup time. Only excess health and armor decay.
	const int tick = spawnArgs.GetInt( "npcItemTick" );
	if ( health > 0 && tick > 0 && tick <= gameLocal.time ) {
		const int elapsed = 1 + ( gameLocal.time - tick ) / 1000;
		spawnArgs.SetInt( "npcItemTick", tick + elapsed * 1000 );
		const int maximum = spawnArgs.GetInt( "max_health" );
		const int armor	  = spawnArgs.GetInt( "npc_shield" );
		if ( health > maximum ) {
			health = Max( maximum, health - elapsed );
		}
		if ( armor > maximum ) {
			spawnArgs.SetInt( "npc_shield", Max( maximum, armor - elapsed ) );
		}
	}
	// A switch can happen between two AI decisions. Only the spawn ID
	// and copied blade endpoints survive the observed command.
	idActor *observed = jediBladeOwnerJK3MP.GetEntity( );
	if ( observed &&
		 ( observed != GetEnemy( ) || observed->health <= 0 || observed->IsHidden( ) ||
		   observed->GetInstance( ) != GetInstance( ) || !observed->spawnArgs.GetBool( "saber_active", "1" ) ||
		   jkxWeaponFire::Equipped( *observed ) != jkx::weapon_t::WP_SABER ) ) {
		jediBladeOwnerJK3MP = NULL;
	}
	if ( health <= 0 && spawnArgs.GetBool( "destroyerLoop" ) ) {
		JediDestroyerLoopJK3MP( false );
		spawnArgs.SetBool( "force_rage", false );
		SendBodyPowerJK3MP( -1 );
	}
	if ( health <= 0 && jkx::IsMarkJK3MP( *this ) ) {
		MarkDyingJK3MP( );
	}
	if ( health > 0 && spawnArgs.GetInt( "vehicleDroidOwner" ) ) {
		idEntityPtr<jkxMount> ship;
		ship.SetSpawnId( spawnArgs.GetInt( "vehicleDroidOwner" ) );
		idVec3	 origin;
		idAngles angles;
		if ( ship.GetEntity( ) && ship->GetInstance( ) == GetInstance( ) &&
			 ship->DroidPoseJK3MP( false, origin, angles ) ) {
			GetPhysics( )->GetClipModel( )->SetOwner( ship.GetEntity( ) );
			SetOrigin( origin );
			SetScriptAngles( angles );
			// NPC_Think keeps passenger chatter on FRAMETIME / 2 even
			// though a seated droid skips its normal behavior set.
			if ( gameLocal.time >= firstThinkJK3MP && gameLocal.time >= nextSenseJK3MP &&
				 jkx::ArenaGroundDroid( spawnArgs.GetString( "npc_class" ) ) ) {
				nextSenseJK3MP = gameLocal.time + jkx::NPC_BEGIN_MS / 2;
				jkx::DroidPatrolNoiseJK3MP( *this, true );
			}
			const int seated = animator.GetAnim( "BOTH_STAND2" );
			if ( seated && animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != seated ) {
				animator.PlayAnim( ANIMCHANNEL_ALL, seated, gameLocal.time, 0 );
			}
			ActorLookJK3MP( );
			UpdateAnimation( );
			Present( );
			return;
		}
		ReleaseVehicleDroidJK3MP( false );
	}
	if ( gameLocal.time < firstThinkJK3MP ) {
		RunPhysics( );
		Present( );
		return;
	}
	if ( arenaSaberMoves.get( ) ) {
		JediPowerUpdateJK3MP( );
	}
	if ( grappleUntilJK3MP ) {
		if ( spawnArgs.FindKey( "jkPairOwner" ) ) {
			jkx::HoldGrappleVictimMP( *this );
		}
		if ( GrappleChannelsMP( ) ) {
			// Suppress the local AI command and root motion while preserving
			// the pair's facing and the replicated all-channel animation.
			physicsObj.SetDelta( vec3_origin );
			RunPhysics( );
			UpdateAnimation( );
			Present( );
			if ( jediFlightJK3MP.rank ) {
				// Stop the wielder's input, not a hilt already in flight.
				jediAttackJK3MP	   = false;
				jediAltAttackJK3MP = false;
				UpdateFlightGuardJK3MP( );
				SaberActiveJK3MP( true, false );
			}
			PresentHiltsJK3MP( );
			return;
		}
		grappleUntilJK3MP = 0;
	}
	// NPC_Think owns AI commands independently of the local player. The
	// native AI loop supplies movement, pose changes and death processing.
	bool dodging = spawnArgs.GetInt( "forceHandExtend" ) == jkx::handExtendDodgeJK3MP;
	if ( dodging && gameLocal.time > spawnArgs.GetInt( "forceHandExtendTime" ) ) {
		// WP_ForcePowersUpdate hands the expired pose to PM_Weapon.
		// The saber skips the weapon raise animation but pays its delay.
		spawnArgs.Delete( "forceHandExtend" );
		spawnArgs.Delete( "forceHandExtendTime" );
		spawnArgs.Delete( "dodgeUntil" );
		spawnArgs.SetInt( "weaponUntil", gameLocal.time + 250 );
		dodging = false;
	}
	const bool down	  = UpdateKnockdownJK3MP( );
	const bool locked = JediLockedJK3MP( );
	if ( locked && health > 0 ) {
		if ( move.fl.moving ) {
			StopMove( MOVE_STATUS_DONE );
		}
		jediCommandJK3MP   = false;
		jediRetreatJK3MP   = false;
		jediAttackJK3MP	   = false;
		jediAltAttackJK3MP = false;
		jediForwardJK3MP   = 0;
		jediRightJK3MP	   = 0;
		jediUpJK3MP		   = 0;
	}
	if ( !dodging && !down && !locked && !aifl.dead && health > 0 && !IsHidden( ) &&
		 !spawnArgs.GetInt( "destroyerUntil" ) && gameLocal.time >= nextSenseJK3MP ) {
		// The server checks an existing NPC deadline before selecting its
		// behavior. Neither the spawner's BSET copy nor SET_DELAYSCRIPTTIME
		// schedules one in Academy MP.
		if ( gameLocal.isServer && ConsumeDelayedBehavior( spawnArgs ) ) {
			ActivateBehaviorSlot( "delayed_function" );
		}
		const jkx::specialistMP_t role = jkx::ArenaSpecialist( *this, ForcedMarch( ) );
		jediFocusJK3MP				   = NULL;
		jediAttackJK3MP				   = false;
		jediAltAttackJK3MP			   = false;
		jediCounterJK3MP			   = jkx::LS_NONE;
		jediParriedJK3MP			   = jkx::LS_NONE;
		if ( spawnArgs.GetInt( "forceHandExtend" ) == jkx::handExtendJediTauntJK3MP &&
			 spawnArgs.GetInt( "forceHandExtendTime" ) <= gameLocal.time ) {
			spawnArgs.Delete( "forceHandExtend" );
			spawnArgs.Delete( "forceHandExtendTime" );
		}
		jediRetreatJK3MP = false;
		jediCommandJK3MP = false;
		jediMacroJK3MP	 = false;
		jediForwardJK3MP = 0;
		jediRightJK3MP	 = 0;
		jediUpJK3MP		 = 0;
		jediChargeJK3MP	 = 0;
		if ( jediDuckJK3MP && jkx::TimerDone( spawnArgs, "duck", gameLocal.time ) ) {
			SetCombatPointCrouch( false );
			jediDuckJK3MP = false;
		}
		nextSenseJK3MP =
			gameLocal.time + jkx::BehaviorIntervalJK3MP( role, g_npcspskill.GetInteger( ), spawnArgs.GetInt( "rank" ) );
		const bool classFirst = jkx::PreMarchClassJK3MP( role );
		if ( role == jkx::specialistMP_t::Default && GetEnemy( ) && !aifl.scripted && !ForcedMarch( ) &&
			 !WaitingForOrder( ) && !spawnArgs.GetBool( "locked_enemy" ) ) {
			TrackPursuit( );
		}
		const bool waiting	  = WaitingForOrder( );
		if ( waiting || aifl.scripted || ForcedMarch( ) ) {
			// A replacement move owns its goal, even if the old item survives.
			spawnArgs.Delete( "weaponGoalJK3MP" );
			spawnArgs.Delete( "fleeUnarmed" );
			spawnArgs.Delete( "fleeDanger" );
		}
		if ( spawnArgs.GetBool( "infantryDuck" ) && ( !GetEnemy( ) || aifl.scripted || ForcedMarch( ) || waiting ||
													  jkx::TimerDone( spawnArgs, "duck", gameLocal.time ) ) ) {
			SetCombatPointCrouch( false );
			spawnArgs.Delete( "infantryDuck" );
		}
		if ( ( waiting || aifl.scripted || ForcedMarch( ) || spawnArgs.GetBool( "no_groups" ) || !GetEnemy( ) ) &&
			 ( spawnArgs.GetInt( "cp_point" ) || spawnArgs.GetBool( "infantryScout" ) ) &&
			 ( waiting || aifl.scripted || ForcedMarch( ) || jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) ) ) {
			ReleaseCombatPoint( );
			spawnArgs.Delete( "infantryScout" );
			spawnArgs.Delete( "trackLastSpot" );
			jkx::SetSquadStateJK3MP( *this, 0 );
		}
		// NPC_BSDefault tests armed observers even while holding a nav goal.
		// The ordinary wait state bypasses PerceptionJK3MP entirely.
		marchHeld = ForcedMarch( ) && move.goalEntity && !SomeoneLookingJK3MP( );
		if ( marchHeld ) {
			move.lastMoveTime = gameLocal.time;
		}
		const bool mouse = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mouse" );
		if ( mouse ) {
			// Droid_Run consumes BACKINGUP immediately. Keep its command only until the next decision.
			spawnArgs.Delete( "mouseBackCommand" );
			spawnArgs.Delete( "mouseSpinCommand" );
			if ( !waiting && role == jkx::specialistMP_t::Droid &&
				 jkx::ArenaDroidOrder( *this ) == jkx::droidOrder_t::Run ) {
				if ( spawnArgs.GetBool( "backingUp" ) ) {
					spawnArgs.SetBool( "mouseBackCommand", true );
				} else if ( spawnArgs.GetBool( "spinning" ) ) {
					spawnArgs.SetBool( "mouseSpinCommand", true );
				}
				spawnArgs.Delete( "backingUp" );
				spawnArgs.Delete( "spinning" );
			}
		}
		const jkx::droidOrder_t droid =
			waiting || role != jkx::specialistMP_t::Droid ? jkx::droidOrder_t::Other : jkx::ArenaDroidOrder( *this );
		const char *droidClass = spawnArgs.GetString( "npc_class" );
		if ( jkx::DroidEyeMoves( true, !idStr::Icmp( droidClass, "gonk" ), !idStr::Icmp( droidClass, "r5d2" ),
								 droid == jkx::droidOrder_t::Patrol,
								 droid == jkx::droidOrder_t::Run || droid == jkx::droidOrder_t::BackUp ) &&
			 jkx::TimerDone( spawnArgs, "eyeDelay", gameLocal.time ) ) {
			MoveDroidEye( );
			if ( !idStr::Icmp( droidClass, "r2d2" ) ) {
				SendDroidPoseJK3MP( -1 );
			}
		}
		if ( jkx::ArenaAstromech( spawnArgs.GetString( "npc_class" ) ) &&
			 ( droid == jkx::droidOrder_t::Headless || droid == jkx::droidOrder_t::Spin ||
			   droid == jkx::droidOrder_t::Patrol ) ) {
			jkx::DroidTurnJK3MP( animator, idMath::AngleDelta( move.current_yaw, move.ideal_yaw ) );
		}
		const bool follow = !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_follow_leader" );
		const bool allied =
			role == jkx::specialistMP_t::Default && jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player;
		const bool idleFollow =
			allied && UsesDefaultBehavior( ) &&
			jkx::FollowDefaultJK3MP( GetLeader( ) != NULL, GetEnemy( ) != NULL, move.goalEntity.GetEntity( ) != NULL,
									 move.goalEntity.GetEntity( ) == GetLeader( ), aifl.scripted );
		const bool emplaced =
			!aifl.scripted && !CinematicOrder( ) && spawnArgs.GetInt( "emplaced" ) && EmplacedBehaviorJK3MP( );
		if ( emplaced ) {
			// The gun owns this command before class, equipment and team dispatch.
		} else if ( !aifl.scripted && !CinematicOrder( ) && role == jkx::specialistMP_t::Default &&
					jkx::JediDestroyerJK3MP(
						jkx::ForceClass( *this, "reborn" ), jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_MELEE,
						!idStr::Icmp( spawnArgs.GetString( "npc_type" ), "cultist_destroyer" ) ) ) {
			JediDestroyerJK3MP( );
		} else if ( !aifl.scripted && role == jkx::specialistMP_t::Seeker &&
					jkx::IsProbeOrder( spawnArgs.GetString( "behavior" ) ) ) {
			// NPC_BehaviorSet_Seeker delegates follow and other explicit orders to Default.
			SeekerThink( );
		} else if ( !aifl.scripted && role == jkx::specialistMP_t::Sentry ) {
			static_cast<jkxSentry *>( this )->BehaviorJK3MP( );
		} else if ( !aifl.scripted && role == jkx::specialistMP_t::Interrogator ) {
			static_cast<jkxInterrogator *>( this )->BehaviorJK3MP( );
		} else if ( !aifl.scripted && ( role == jkx::specialistMP_t::Remote ||
										( role == jkx::specialistMP_t::Probe &&
										  jkx::IsProbeOrder( spawnArgs.GetString( "behavior" ) ) ) ) ) {
			AirborneBehaviorJK3MP( role == jkx::specialistMP_t::Remote );
		} else if ( waiting && !spawnArgs.FindKey( "searchHome" ) ) {
			RunBehaviorJK3MP( waiting );
		} else if ( role == jkx::specialistMP_t::Default && !aifl.scripted && !ForcedMarch( ) &&
					( ( spawnArgs.GetBool( "fleeUnarmed" ) && UpdateRetreatJK3MP( ) ) ||
					  ( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_NONE && RecoverWeaponJK3MP( ) ) ) ) {
			// A disarmed soldier owns this command until it escapes, surrenders or finds a weapon.
		} else if ( role != jkx::specialistMP_t::Jedi && role != jkx::specialistMP_t::Disabled &&
					role != jkx::specialistMP_t::Wampa && !ForcedMarch( ) && ( follow || idleFollow ) ) {
			// Class-specific behavior sets delegate explicit follow to Default.
			// The ordinary allied fallback can also follow without a script order.
			FollowLeaderJK3MP( GetLeader( ), false );
		} else if ( droid == jkx::droidOrder_t::Headless ) {
			const int now = gameLocal.time;
			if ( now <= spawnArgs.GetInt( "droidsmoketotal" ) && spawnArgs.GetInt( "smoke" ) < now ) {
				spawnArgs.SetInt( "smoke", now + 100 );
				jkx::DroidEffectJK3MP( *this, "fx_r5_smoke" );
			}
			if ( spawnArgs.GetInt( "droidspark" ) < now ) {
				spawnArgs.SetInt( "droidspark", now + 100 + jk2::RandomInteger( gameLocal.random, 401 ) );
				jkx::DroidEffectJK3MP( *this, "fx_r5_spark" );
			}
			spawnArgs.SetInt( "droidForward", jk2::RandomInteger( gameLocal.random, 129 ) - 64 );
			if ( spawnArgs.GetInt( "roam" ) < now ) {
				spawnArgs.SetInt( "roam", now + 250 + jk2::RandomInteger( gameLocal.random, 751 ) );
				move.ideal_yaw = float( jk2::RandomInteger( gameLocal.random, 361 ) );
			}
		} else if ( droid == jkx::droidOrder_t::Spin ) {
			// Mouse shock sets no roam timer. Its spin ends without a turn on the first update.
			if ( !mouse ) {
				move.ideal_yaw = idMath::AngleNormalize360( move.ideal_yaw + 40.0f );
			}
		} else if ( droid == jkx::droidOrder_t::BackUp ) {
			move.ideal_yaw = idMath::AngleNormalize360( move.ideal_yaw + 5.0f );
		} else if ( droid == jkx::droidOrder_t::Patrol || droid == jkx::droidOrder_t::Run ) {
			UpdateGoalJK3MP( );
			if ( move.goalEntity && droid == jkx::droidOrder_t::Patrol ) {
				jkx::DroidPatrolNoiseJK3MP( *this, false );
			}
		} else if ( !RunBehaviorJK3MP( waiting ) && role != jkx::specialistMP_t::Disabled ) {
			// OpenJK enables NPC_BehaviorSet_ATST for the same four orders
			// as Mark2. NPC_WeaponsForTeam deliberately grants no guns.
			if ( role == jkx::specialistMP_t::Walker && !aifl.scripted &&
				 jkx::MarkOrder( true, spawnArgs.GetString( "behavior" ) ) ) {
				const jkx::walkerOrderMP_t order =
					jkx::WalkerOrderJK3MP( GetEnemy( ) != NULL, spawnArgs.GetBool( "look_for_enemies", "1" ),
										   spawnArgs.GetBool( "chaseEnemies", "1" ) );
				if ( order == jkx::walkerOrderMP_t::Idle || order == jkx::walkerOrderMP_t::Patrol ) {
					if ( order == jkx::walkerOrderMP_t::Idle || !InfantryPatrolJK3MP( ) ) {
						IdleJK3MP( );
					}
				} else if ( !CheckEnemyJK3MP( false ) ) {
					ClearEnemy( );
				} else {
					TurnToward( jkx::ArenaSenseOrigin( *GetEnemy( ) ) );
					if ( order == jkx::walkerOrderMP_t::Hunt ) {
						MoveToEnemy( );
					} else if ( move.moveCommand == MOVE_TO_ENEMY ) {
						StopMove( MOVE_STATUS_DONE );
					}
				}
			} else if ( role == jkx::specialistMP_t::Mark &&
						jkx::MarkOrder( !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark2" ),
										spawnArgs.GetString( "behavior" ) ) ) {
				MarkBehaviorJK3MP( );
			} else if ( role == jkx::specialistMP_t::Rancor || role == jkx::specialistMP_t::Wampa ) {
				BeastBehaviorJK3MP( role == jkx::specialistMP_t::Rancor );
			} else if ( role == jkx::specialistMP_t::Fett ) {
				BobaBehaviorJK3MP( );
			} else if ( role == jkx::specialistMP_t::Jedi ) {
				JediMissileJK3MP( );
				JediBehaviorJK3MP( );
				if ( GetEnemy( ) && jkx::ProtectedTargetJK3MP( *this, *GetEnemy( ) ) ) {
					jediAttackJK3MP	   = false;
					jediAltAttackJK3MP = false;
				}
				if ( jediAttackJK3MP ) {
					CheckAttackScript( );
				}
			} else if ( !( role == jkx::specialistMP_t::Creature && CreatureBehaviorJK3MP( ) ) &&
						!( role == jkx::specialistMP_t::Default && InfantryBehaviorJK3MP( ) ) ) {
				PerceptionJK3MP( );
				UpdateGoalJK3MP( );
			}
		}
		// NPC_RunBehavior calls NPC_CheckCharmed after the default team
		// branch. Wampa, Jedi, forced march and enemy/neutral dispatch
		// return earlier and must not gain a new expiry path.
		const bool checkCharm = emplaced || ( !classFirst && !ForcedMarch( ) && !CinematicOrder( ) &&
											  role == jkx::specialistMP_t::Default &&
											  jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player );
		if ( jkx::CharmExpiredJK3MP( spawnArgs.GetInt( "charmUntil" ), gameLocal.time, checkCharm ) ) {
			spawnArgs.Set( "npc_team", spawnArgs.GetString( "charmPreviousSide" ) );
			spawnArgs.Set( "npc_enemy_team", spawnArgs.GetString( "charmPreviousEnemy" ) );
			spawnArgs.SetInt( "teamowner", spawnArgs.GetInt( "charmPreviousOwner" ) );
			SendReticleJK3MP( -1 );
			spawnArgs.Delete( "charmPreviousSide" );
			spawnArgs.Delete( "charmPreviousEnemy" );
			spawnArgs.Delete( "charmPreviousOwner" );
			RestoreCharm( );
		}
	}
	if ( health > 0 && spawnArgs.GetInt( "destroyerUntil" ) ) {
		JediDestroyerFinishJK3MP( );
		return;
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) && gameLocal.time >= spawnArgs.GetInt( "npcTraceThink" ) ) {
		spawnArgs.SetInt( "npcTraceThink", gameLocal.time + 250 );
		gameLocal.Printf( "JKX_NPC_AI role=%s entity=%d time=%d\n", gameLocal.isClient ? "client" : "server",
						  entityNumber, gameLocal.time );
	}
	const char *motorClass = spawnArgs.GetString( "npc_class" );
	const bool	probe	   = !idStr::Icmp( motorClass, "probe" );
	if ( spawnArgs.FindKey( "snd_motor" ) && !idStr::Icmp( motorClass, "mark2" ) ) {
		// Mark II has its own combat orders, but the same controlled movement
		// test. A blocked pursuit still drives the motor.
		const bool active = health > 0 && !down && !locked && !IsHidden( );
		jkx::UpdateMotorLoop( *this, jkx::MovingLoop( active, move.fl.moving, false, false ) );
	} else if ( spawnArgs.FindKey( "snd_motor" ) && jkx::ArenaGroundDroid( motorClass ) ) {
		const bool				active = health > 0 && !down && !locked && !IsHidden( ) && !WaitingForOrder( ) &&
										 spawnArgs.GetInt( "takingPain" ) < gameLocal.time;
		const jkx::droidOrder_t order  = jkx::ArenaDroidOrder( *this );
		const int				forward =
			jkx::DroidForwardJK3MP( order, move.goalEntity.GetEntity( ) != NULL, spawnArgs.GetInt( "droidForward" ) );
		const bool navigating =
			order != jkx::droidOrder_t::Spin && order != jkx::droidOrder_t::Headless && move.fl.moving;
		jkx::UpdateMotorLoop( *this, jkx::MovingLoop( active, forward || navigating, false, false ) );
	}
	if ( arenaSaberMoves.get( ) && !dodging && !down && !locked && !jediRetrieveAfter && !aifl.dead && health > 0 &&
		 !IsHidden( ) ) {
		JediWeaponCommandJK3MP( );
		JediWallRunJK3MP( );
	}
	const bool	 thrown	  = ( down || throwUntilJK3MP > gameLocal.time ) && health > 0 && !IsHidden( );
	const bool	 commanded = probe && !thrown && !locked && move.fl.moving &&
							 ( !spawnArgs.GetBool( "probe_drop" ) || spawnArgs.GetBool( "look_for_enemies", "1" ) );
	const idVec3 previous = physicsObj.GetOrigin( );
	if ( thrown ) {
		ThrowMoveJK3MP( );
	} else {
		idAI::Think( );
	}
	if ( probe ) {
		// G_CheckMovingLoopingSounds applies to the class even on orders
		// that bypass probe flight AI. Keep the command from before motion
		// and sample drift after either native or specialist movement.
		const bool moving = jkx::MovingLoop( health > 0 && !IsHidden( ), commanded, FlyingCreature( ),
											 physicsObj.GetLinearVelocity( ).LengthSqr( ) > 0 );
		jkx::UpdateMotorLoop( *this, moving, "probe_motor", "snd_probe_hover" );
	}
	// G_TouchTriggers also runs on a stationary command. Moving AI
	// already touches trigger brushes in the SDK movement path.
	if ( ( thrown || previous == physicsObj.GetOrigin( ) ) && health > 0 && !aifl.dead && !IsHidden( ) &&
		 !spawnArgs.FindKey( "noClipPreviousMoveType" ) ) {
		TouchTriggers( idTrigger_Hurt::Type );
	}
	if ( !aifl.dead && health > 0 && !IsHidden( ) && !spawnArgs.FindKey( "noClipPreviousMoveType" ) ) {
		TouchWeaponsJK3MP( );
	}
	if ( arenaSaberMoves.get( ) ) {
		if ( !down && !dodging ) {
			arenaSaberMoves->UpdateNPCJK3MP( *this, spawnArgs.GetInt( "saberAnimLevel" ) );
		}
		if ( health > 0 && !locked && !IsInVehicle( ) ) {
			UpdateGaitRateJK3MP( animator, spawnArgs );
		}
		UpdateFlightGuardJK3MP( );
		// NPC_ExecuteBState strips both buttons from last_ucmd unless
		// the script requested a held attack. Never repeat a tap.
		if ( spawnArgs.GetInt( "attackHoldTime" ) <= gameLocal.time ) {
			jediAttackJK3MP	   = false;
			jediAltAttackJK3MP = false;
		}
	}
	ActorLookJK3MP( );
	PresentCloakJK3MP( );
	PresentHiltsJK3MP( );
}

// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Target.h"
#include "../../ai/AI_Manager.h"
#include "NPC.h"
#include "Goal.h"
#include "Flight.h"
#include "EnemyContact.h"
#include "Gaze.h"
#include "../sp/Dialogue.h"
#include "../sp/CustomSound.h"
#include "../entity/SpeakerPolicy.h"
#include "../entity/SeveredLimb.h"
#include "../sp/Speech.inl"
#include "../sp/ai/Patrol.h"
#include "../sp/SplitAnimation.h"
#include "../movement/HullClearance.h"
#include "../entity/BinaryMover.h"
#include "../sp/Inventory.h"
#include "../sp/NPCInventory.h"
#include "../sp/Look.h"
#include "../sp/ai/Perception.h"
#include "../sp/ai/Reinforcements.h"
#include "../sp/ai/Sight.h"
#include "../entity/HealthPickup.h"
#include "../sp/weapon/ArsenalPickup.h"
#include "../sp/ItemData.h"
#include "../entity/PeriodicMover.h"
#include "../entity/TriggerPolicy.h"
#include "../sp/Door.h"
#include "../gamesys/Timer.h"
#include "../../Projectile.h"
#include "../sp/gamesys/ShieldContact.h"
#include "../sp/ShieldImpact.h"
#include "../jk3mp/ai/Timers.h"
#include "../jk3mp/ai/Specialist.h"
#include "../jk3sp/entity/AcidRain.h"
#include "../jk3sp/WindPose.h"
#include "../sp/ai/Howler.h"
#include "../jk3sp/ai/Beast.h"
#include "../jk3sp/ai/Spawn.h"
#include "../jk3sp/ai/Specialist.h"
#include "Stormtrooper.h"
#include "GroundDroid.h"
#include "Seeker.h"
#include "DroidDeath.h"
#include "Motor.inl"
#include "DroidPose.h"
#include "../gamesys/ActorPose.h"
#include "Capture.h"
#include "Mark.h"
#include "MarkCombat.h"
#include "MarkPolicy.h"
#include "../sp/ai/GalakMech.h"
#include "../sp/ai/Gonk.h"
#include "MouseDroid.h"
#include "ImperialProbe.h"
#include "Interrogator.h"
#include "Sentry.h"
#include "../sp/ClassDamage.h"
#include "../sp/DeathDrops.h"
#include "../sp/script/Equipment.h"
#include "../sp/NPCFire.h"
#include "../sp/force/PullDisarm.h"
#include "../sp/force/Jump.h"
#include "../jk3sp/Movement.h"
#include "../script/MoveTask.h"
#include "../sp/force/ThrowActor.h"
#include "../jk3sp/force/HeldPowerRequest.h"
#include "../jk3sp/force/ScriptThrow.h"
#include "../sp/ai/ForceCounter.h"
#include "../force/Powers.h"
#include "../force/ThrowImpulse.h"
#include "../jk3sp/force/ThrowDefense.h"
#include "../sp/script/ForceOrders.h"
#include "../sp/script/ActorPolicy.h"
#include "../sp/script/TargetName.h"
#include "../sp/script/Orders.h"
#include "../script/Movement.h"
#include "../sp/Lean.h"
#include "../sp/script/ScriptAnimation.h"
#include "../jk3mp/script/ScriptPlayback.h"
#include "../vehicle/Mount.h"
#include "../sp/vehicle/Emplaced.h"
#include "../jk3sp/vehicle/Movement.h"
#include "../sp/ai/Companion.h"
#include "../sp/ai/Follow.h"
#include "../common/ai/UseResponse.h"
#include "Reaction.h"
#include "../sp/ai/Reaction.h"
#include "../sp/ai/CeilingTurret.h"
#include "Jedi.h"
#include "../weapon/WeaponSaber.h"
#include "../weapon/SaberSweep.h"
#include "../weapon/WeaponFire.h"
#include "../weapon/ForcePresentation.h"
#include "../weapon/ForceSpeed.h"
#include "AlertEvents.h"
#include "StormtrooperTactics.h"
#include "SightGrid.h"
#include "../weapon/SaberBlade.h"
#include "../weapon/SpecialContact.h"
#include "../weapon/SaberOffense.h"
#include "Waypoints.h"
#include "Squad.h"
#include "../jk3mp/ai/Group.h"
#include "CombatPoint.inl"
#include "Victory.h"
#include "SquadTactics.h"
#include "../script/Behavior.h"
#include "../OutcastRandom.h"
#include "../sp/combat/LedgeDive.inl"
#include "../combat/Pain.inl"

static const idEventDef AI_CheckRemoval( "<checkRemoval>" );

// These numeric slots are the ICARUS-to-SDK event interface.
using jkx::behaviorOrders;
using jkx::NumBehaviorOrders;

// NPC_ExecuteBState consumes an absolute deadline once. The behavior
// itself stays bound and may have been replaced since the deadline was set.
static bool ConsumeDelayedBehavior( idDict &args ) {
	const int deadline = args.GetInt( "delayScriptTime" );
	if ( !deadline || deadline > gameLocal.time ) {
		return false;
	}
	args.Delete( "delayScriptTime" );
	return true;
}

// NPC_AddVoiceEvent suppresses EV_GIVEUP1 through EV_SUSPICIOUS5, independently of combat chatter.
static bool AlertVoice( const char *cue ) {
	return !idStr::Icmp( cue, "giveup" ) || !idStr::Icmp( cue, "look" ) || !idStr::Icmp( cue, "sight" ) ||
		   !idStr::Icmp( cue, "sound" ) || !idStr::Icmp( cue, "suspicious" );
}

static const idSoundShader *AddressedVoiceJK3SP( const idDict &voice, const char *family, int variant ) {
	const char *name = voice.GetString( va( "%s%d_f", family, variant ) );
	return *name ? declManager->FindSound( name, false ) : NULL;
}

int jkxNPC::PlayNumberedVoice( const char *key, int variant, bool interrupt ) {
	if ( !gameLocal.isMultiplayer &&
		 jkx::SkipSpeechSP( GetGameTitle( ) == jkx::GAME_JK3, gameLocal.inCinematic,
							gameLocal.skipCinematic || gameLocal.IsCinematicSkipRunning( ) ) ) {
		return 0;
	}
	if ( spawnArgs.GetBool( "no_alert_talk" ) && key && !idStr::Icmpn( key, "snd_", 4 ) && AlertVoice( key + 4 ) ) {
		return 0;
	}
	const char *name = spawnArgs.GetString( key );
	if ( !*name || ( !interrupt && IsSpeaking( ) ) ) {
		return 0;
	}
	const idSoundShader *shader = declManager->FindSound( name, gameLocal.isMultiplayer );
	int					 count	= shader ? shader->GetNumSounds( ) : 0;
	if ( !count ) {
		return 0;
	}
	int	 sample	  = -1;
	int	 first	  = -1;
	bool numbered = false;
	for ( int i = 0; i < count; ++i ) {
		idStr path = shader->GetSound( i );
		path.StripFileExtension( );
		const char suffix = path.Length( ) ? path[ path.Length( ) - 1 ] : 0;
		if ( suffix >= '1' && suffix <= '9' ) {
			numbered = true;
		}
		if ( suffix == '1' ) {
			first = i;
		}
		if ( suffix == '0' + variant ) {
			sample = i;
			break;
		}
	}
	const idSoundShader *replacement = NULL;
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) != jkx::TITLE_UNSET && !idStr::Icmpn( key, "snd_", 4 ) ) {
		const bool	  academy = GetGameTitle( ) == jkx::GAME_JK3;
		const bool	  female  = academy && cvarSystem->GetCVarString( "sex" )[ 0 ] == 'f';
		const char	 *profile = spawnArgs.GetString( "voice_profile" );
		const idDict *bank =
			female && *profile ? gameLocal.FindEntityDefDict( va( "voice_%s", profile ), false ) : NULL;
		const idSoundShader *addressed = bank ? AddressedVoiceJK3SP( *bank, key + 4, variant ) : NULL;
		const idSoundShader *fallback =
			bank && !addressed && sample < 0 && variant != 1 ? AddressedVoiceJK3SP( *bank, key + 4, 1 ) : NULL;
		// Separate unnumbered taunts can share a shader with taunt1..3.
		// They are never a substitute for an EV_TAUNT line. Preserve single
		// aliases such as pushfail and the converted Outcast fall sample.
		switch ( jkx::CustomVoiceSP( academy, female, sample >= 0, addressed != NULL, first >= 0, fallback != NULL ) ) {
			case jkx::voiceSampleSP_t::FEMALE:
			case jkx::voiceSampleSP_t::FIRST_FEMALE:
				replacement = addressed ? addressed : fallback;
				sample		= 0;
				count		= 1;
				break;
			case jkx::voiceSampleSP_t::FIRST:
				sample = first;
				break;
			case jkx::voiceSampleSP_t::MISSING:
				if ( numbered || !idStr::Icmp( key, "snd_taunt" ) ) {
					return 0;
				}
				break;
			case jkx::voiceSampleSP_t::NUMBERED:
				break;
		}
	}
	if ( sample < 0 ) {
		sample = 0;
	}
	const float previous = refSound.diversity;
	refSound.diversity	 = ( sample + 0.5f ) / count;
	int length			 = 0;
	if ( replacement ) {
		StartSoundShader( replacement, SND_CHANNEL_VOICE, SSF_IS_VO, false, &length );
	} else {
		StartSound( key, SND_CHANNEL_VOICE, SSF_IS_VO, gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3,
					&length );
	}
	refSound.diversity = previous;
	if ( length > 0 ) {
		spawnArgs.SetInt( "voice_count", spawnArgs.GetInt( "voice_count" ) + 1 );
	}
	return length;
}

bool jkxNPC::ActivateMindTrick( ) {
	return ActivateBehaviorSlot( "mindtrick_function" );
}

void jkxNPC::Confuse( idPlayer &caster ) {
	// NPC_PlayConfusionSound distinguishes an alert guard from someone
	// merely investigating. Either way reset awareness after choosing the line.
	const bool alert		 = GetEnemy( ) || !jkx::TimerDone( spawnArgs, "enemyLastVisible", gameLocal.time ) ||
							   lookTarget.GetEntity( ) == &caster;
	const bool investigating = spawnArgs.GetInt( "investigateUntil" ) > gameLocal.time;
	const int  draw			 = health > 0 && alert ? jk2::RandomInteger( gameLocal.random, 2 ) : 0;
	const int  cue			 = jkx::ConfusionCue( health > 0, alert, investigating, draw );
	if ( cue ) {
		// Clear ordinary chatter first. A pending ICARUS voice still owns
		// its channel, and rejecting the line must not start a new debounce.
		spawnArgs.SetInt( "blockedSpeechDebounceTime", 0 );
		if ( !aifl.dead && spawnArgs.GetInt( "voiceTaskUntil" ) <= gameLocal.time ) {
			PlayNumberedVoice( "snd_confuse", cue, true );
			spawnArgs.SetInt( "blockedSpeechDebounceTime", gameLocal.time + 2000 );
		}
	}
	if ( investigating && spawnArgs.GetBool( "investigateWalk" ) && move.moveCommand == MOVE_TO_POSITION &&
		 !aifl.scripted ) {
		StopMove( MOVE_STATUS_DONE );
	}
	spawnArgs.SetInt( "enemyLastVisible", gameLocal.time );
	spawnArgs.Delete( "investigateCount" );
	spawnArgs.Delete( "investigateUntil" );
	spawnArgs.Delete( "investigateWalk" );
	ClearEnemy( );
}

void jkxNPC::RespondToMindTrick( idPlayer &caster ) {
	UseResponse( &caster, false );
}

static jkx::responseClass_t ResponseClass( const jkxNPC &actor ) {
	using speaker_t = jkx::responseClass_t;
	if ( actor.IsType( jkxMouseDroid::Type ) ) {
		return speaker_t::Mouse;
	}
	if ( actor.IsType( jkxGonk::Type ) ) {
		return speaker_t::Gonk;
	}

	struct responseClassName_t {
		const char *name;
		speaker_t	speaker;
	};

	static const responseClassName_t names[] = { { "jan", speaker_t::Jan },		{ "lando", speaker_t::Lando },
												 { "luke", speaker_t::Luke },	{ "jedi", speaker_t::Jedi },
												 { "kyle", speaker_t::Kyle },	{ "prisoner", speaker_t::Prisoner },
												 { "rebel", speaker_t::Rebel }, { "bespin_cop", speaker_t::BespinCop },
												 { "r2d2", speaker_t::R2D2 },	{ "r5d2", speaker_t::R5D2 },
												 { "mouse", speaker_t::Mouse }, { "gonk", speaker_t::Gonk },
												 { "jawa", speaker_t::Jawa } };
	const char *kind = actor.spawnArgs.GetString( "npc_class", actor.spawnArgs.GetString( "voice_profile" ) );
	for ( const responseClassName_t &entry : names ) {
		if ( !idStr::Icmp( kind, entry.name ) ) {
			return entry.speaker;
		}
	}
	return speaker_t::Other;
}

static int ResponseRandom( int bound ) {
	return jk2::RandomInteger( gameLocal.random, bound );
}

// Academy also sends non-saber Reborn here. Retain the OpenJK Outcast
// correction for ordinary Jedi whose voice sets lack the original CONFUSE lines.
void jkxNPC::ResistMindTrick( ) {
	if ( health <= 0 || spawnArgs.GetBool( "no_mind_trick" ) ) {
		return;
	}
	const bool	boss  = jkx::ForceClass( *this, "tavion" ) || jkx::ForceClass( *this, "desann" ) ||
						( AcademyBehavior( ) && jkx::ForceClass( *this, "alora" ) );
	const char *key	  = jkx::JediResistanceCue( boss, ResponseRandom );
	const int	event = 1 + ResponseRandom( 3 );
	if ( gameLocal.time < spawnArgs.GetInt( "voice_next" ) || IsSpeaking( ) ||
		 gameLocal.time < spawnArgs.GetInt( "blockedSpeechDebounceTime" ) ||
		 gameLocal.time < spawnArgs.GetInt( "voiceTaskUntil" ) ) {
		return;
	}
	const int length = PlayNumberedVoice( key, event );
	spawnArgs.SetInt( "voice_next", gameLocal.time + 2000 );
	spawnArgs.SetInt( "blockedSpeechDebounceTime", gameLocal.time + 2000 );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_MIND_RESIST t=%d actor=%s cue=%s event=%d sound=%d\n", gameLocal.time, GetName( ), key,
						  event, length );
	}
}

void jkxNPC::CheckLookTarget( ) {
	idEntity *target	= lookTarget.GetEntity( );
	const int temporary = spawnArgs.GetInt( "temporaryLookId" );
	if ( temporary && ( !target || gameLocal.GetSpawnId( target ) != temporary ) ) {
		spawnArgs.Delete( "temporaryLookId" );
		spawnArgs.Delete( "temporaryLookUntil" );
	}
	// NPC_CheckLookTarget allows non-actors to remain scripted in combat.
	// An actor gaze yields to the enemy even when a script requested it.
	if ( !jkx::ReleaseLook( gameLocal.time, spawnArgs.GetInt( "temporaryLookUntil" ), target != NULL,
							target && target->IsType( idActor::Type ),
							enemy.ent && enemy.ent.GetEntity( ) != target ) ) {
		return;
	}
	if ( target ) {
		Event_LookAt( NULL );
	}
	if ( focusType == AIFOCUS_TARGET ) {
		SetFocus( AIFOCUS_NONE, 0 );
	}
	if ( temporary ) {
		spawnArgs.Delete( "temporaryLookId" );
		spawnArgs.Delete( "temporaryLookUntil" );
	}
}

void jkxNPC::Respond( idPlayer &user ) {
	// NPC_TempLookTarget leaves an existing valid gaze alone.
	const bool held = GetGameTitle( ) == jkx::GAME_JK3 && jkx::CapturedJK3( *this );
	if ( !held ) {
		CheckLookTarget( );
	}
	// NPC_TempLookTarget still consumes the response coin toss during
	// capture, but only the monster may change the victim's gaze.
	if ( !ResponseRandom( 2 ) && !held && !lookTarget && !GetEnemy( ) ) {
		Event_LookAt( &user );
		spawnArgs.SetInt( "temporaryLookId", gameLocal.GetSpawnId( &user ) );
		spawnArgs.SetInt( "temporaryLookUntil", gameLocal.time + 1000 + ResponseRandom( 2001 ) );
	}
	const bool				   academy	= GetGameTitle( ) == jkx::GAME_JK3;
	const bool				   firstCop = !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "bespincop" );
	const jkx::responseClass_t speaker	= ResponseClass( *this );
	const bool alertJedi = !academy && speaker == jkx::responseClass_t::Jedi && !combat.fl.ignoreEnemies &&
						   spawnArgs.GetBool( "look_for_enemies", "1" ) && EnemySideSP( *this ) == AITEAM_STROGG;
	const jkx::responseCue_t cue = jkx::ResponseCue( speaker, academy, GetEnemy( ) != NULL, firstCop, ResponseRandom,
													 alertJedi, gameLocal.isMultiplayer );
	if ( !cue.key ) {
		return;
	}
	if ( gameLocal.isMultiplayer ) {
		PlayResponseJK3MP( cue.key, cue.variant );
		return;
	}
	if ( !idStr::Icmp( cue.key, "snd_chatter" ) ) {
		const bool jawa = speaker == jkx::responseClass_t::Jawa;
		if ( jawa ) {
			spawnArgs.SetInt( "blockedSpeechDebounceTime", gameLocal.time + 2000 );
		}
		const char *name = spawnArgs.GetString( cue.key );
		if ( !*name ) {
			return;
		}
		const int count = declManager->FindSound( name )->GetNumSounds( );
		if ( count < cue.variant ) {
			return;
		}
		// The droid banks follow source order, including Gonk's zero-based converted filenames.
		const float previous = refSound.diversity;
		refSound.diversity	 = ( cue.variant - 0.5f ) / count;
		const bool started	 = StartSound( cue.key, jawa ? SND_CHANNEL_VOICE : SND_CHANNEL_ANY, 0, false, NULL );
		refSound.diversity	 = previous;
		if ( started && speaker == jkx::responseClass_t::Gonk && DebugActions( ) ) {
			gameLocal.Printf( "GONK_USE_RESPONSE actor=%s\n", GetName( ) );
		}
		return;
	}
	// NPC_Respond deliberately borrows combat lines even with NO_COMBAT_TALK.
	// NO_ALERT_TALK still blocks the give-up through suspicious event range.
	if ( spawnArgs.GetInt( "voiceTaskUntil" ) > gameLocal.time ||
		 ( spawnArgs.GetBool( "no_alert_talk" ) && AlertVoice( cue.key + 4 ) ) ) {
		return;
	}
	spawnArgs.SetInt( "blockedSpeechDebounceTime", gameLocal.time + 3000 );
	if ( academy && !idStr::Icmp( cue.key, "snd_chase" ) ) {
		// G_SpeechEvent falls back to anger if there is no CS_EXTRA chase.
		// A similarly named Jedi jchase line belongs to a different event.
		const char *name = spawnArgs.GetString( cue.key );
		if ( !*name || !declManager->FindSound( name )->GetNumSounds( ) ||
			 idStr::FindText( declManager->FindSound( name )->GetSound( 0 ), "jchase", false ) >= 0 ) {
			PlayNumberedVoice( "snd_anger", 1 + ResponseRandom( 3 ) );
			return;
		}
	}
	PlayNumberedVoice( cue.key, cue.variant );
}

void jkxNPC::Charm( idPlayer &caster, int duration ) {
	spawnArgs.Delete( "mind_trick_owner" );
	spawnArgs.Delete( "mind_trick_until" );
	spawnArgs.SetInt( "charmPreviousTeam", team );
	spawnArgs.SetInt( "charmUntil", gameLocal.time + duration );
	ClearEnemy( );
	aiManager.RemoveTeammate( this );
	team = caster.team;
	aiManager.AddTeammate( this );
	SetLeader( &caster );
}

void jkxNPC::RestoreCharm( ) {
	if ( !spawnArgs.FindKey( "charmUntil" ) ) {
		return;
	}
	ClearEnemy( );
	aiManager.RemoveTeammate( this );
	team = spawnArgs.GetInt( "charmPreviousTeam" );
	aiManager.AddTeammate( this );
	SetLeader( NULL );
	if ( health > 0 && gameLocal.time >= spawnArgs.GetInt( "blockedSpeechDebounceTime" ) ) {
		// NPC_CheckCharmed voices the return to the original team.
		PlayNumberedVoice( "snd_confuse", 1 + ResponseRandom( 3 ) );
		spawnArgs.SetInt( "blockedSpeechDebounceTime", gameLocal.time + 2000 );
	}
	spawnArgs.Delete( "charmUntil" );
	spawnArgs.Delete( "charmPreviousTeam" );
	spawnArgs.Delete( "charmPreviousLeader" );
}

static void ClearNPCTimers( jkxNPC &actor ) {
	// Only release names used by this behavior set. In particular, "running"
	// and "walking" are timers on Howlers but can be controls on other actors.
	static const char *const common[] = { "AcidPainDebounce",
										  "aimDebounce",
										  "attackDelay",
										  "duck",
										  "stand",
										  "flee",
										  "panic",
										  "enemyLastVisible",
										  "interrogating",
										  "roamTime",
										  "stick",
										  "hideTime",
										  "NoAnimFireDelay",
										  "watch",
										  "nextWeaponSearch",
										  "findNewEscapePointDebounce" };
	jkx::TimerClear( actor.spawnArgs, common );
	if ( actor.IsType( jkxJedi::Type ) ) {
		static const char *const jedi[] = {
			"allyJediDelay",  "chatter",		"draining",			 "forceJumpChasing", "gloatTime",
			"gripping",		  "holdLightning",	"jumpChaseDebounce", "moveback",		 "movecenter",
			"moveforward",	  "moveleft",		"movenone",			 "moveright",		 "noRetreat",
			"noStrafe",		  "noturn",			"parryReCalcTime",	 "parryTime",		 "saberLevelDebounce",
			"specialEvasion", "strafeLeft",		"strafeRight",		 "taunting",		 "walking",
			"watchTime",	  "saberDuckUntil", "grabEnemyDebounce", "rechargeDebounce", "healRoshDebounce" };
		jkx::TimerClear( actor.spawnArgs, jedi );
	} else if ( actor.IsType( jkxStormtrooper::Type ) ) {
		static const char *const infantry[] = { "nextAttackDelay",	  "nocloak",
												"decloakwait",		  "shuffleTime",
												"sleepTime",		  "taunting",
												"Trooper_SmackAway",  "backoffTime",
												"heightChange",		  "jetRecharge",
												"jumpChaseDebounce",  "Boba_NoSniperTime",
												"Boba_TacticsSelect", "PickNewSniperPoint",
												"flameTime",		  "nextBlasterAltFireDecide",
												"nextFlameDelay" };
		jkx::TimerClear( actor.spawnArgs, infantry );
	} else if ( actor.IsType( jkxHowler::Type ) ) {
		static const char *const howler[] = { "aggressionDecay", "attacking",  "jumpBackupDebounce",
											  "retreating",		 "running",	   "speaking",
											  "standing",		 "takingPain", "walking" };
		jkx::TimerClear( actor.spawnArgs, howler );
	} else if ( actor.IsType( jkxImperialProbe::Type ) ) {
		actor.spawnArgs.Delete( "angerNoise" );
		actor.spawnArgs.Delete( "probe_chatter_at" );
	} else if ( actor.IsType( jkxGroundDroid::Type ) ) {
		actor.spawnArgs.Delete( "patrolNoise" );
	}
}

void jkxNPC::SaberDamage( idActor &owner, const idVec3 &direction, const char *damageDef, float scale, int location,
						  jkx::hitLoc_t region ) {
	// Most blade contacts identify a surface without a joint. Carry the
	// region through virtual Damage so armor and protection run first.
	// player_die remembers the weapon and squad before the death drop and group removal.
	const bool checkView =
		health > 0 && &owner == gameLocal.GetLocalPlayer( ) && cvarSystem->GetCVarInteger( "d_slowmodeath" ) != 0;
	const bool saber	   = checkView && spawnArgs.GetBool( "saber_equipped", IsType( jkxJedi::Type ) ? "1" : "0" );
	const bool lastInGroup = checkView && jk2::CurrentSquadSize( *this ) == 1;
	const int previous = saberDamageRegion;
	saberDamageRegion  = region;
	Damage( &owner, &owner, direction, damageDef, scale, location );
	saberDamageRegion = previous;
	if ( checkView && health <= 0 ) {
		static_cast<idPlayer &>( owner ).SaberKillViewSP( *this, saber, lastInGroup );
	}
}

int jkxNPC::SaberDamageQuarters( ) const {
	return saberDamageRegion < 0 ? -1 : jkx::HitWeight( SaberDamageRegion( ) ).damageQuarters;
}

int jkxNPC::ClassDamage( int damage, const idDict &definition, const char *damageDefName ) const {
	if ( IsType( jkxMark::Type ) ) {
		// Neither Mark is in Academy's earlier sevenfold DEMP list.
		return jkx::MarkDamage( damage, !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark2" ),
								definition.GetBool( "demp" ), !idStr::Icmpn( damageDefName, "damage_saber_", 13 ) );
	}
	if ( definition.GetBool( "demp" ) ) {
		if ( AcademyBehavior( ) && jkx::ForceClass( *this, "assassin_droid" ) ) {
			return damage * 7;
		}
		return jkx::DroidDamage( GetGameTitle( ), damage, IsType( jkxGroundDroid::Type ),
								 IsType( jkxImperialProbe::Type ) || IsType( jkxInterrogator::Type ),
								 IsType( jkxSentry::Type ) );
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "hazard_trooper" ) ) {
		// Academy protects hazard troopers from acid rain and lava as well as saber strikes.
		// Boba's flamethrower uses MOD_LAVA as well.
		const bool corrosive = !idStr::Icmp( damageDefName, "damage_openq4_slime" ) ||
							   !idStr::Icmp( damageDefName, "damage_openq4_lava" ) ||
							   !idStr::Icmp( damageDefName, "damage_boba_flame" );
		bool saber = !idStr::Icmp( damageDefName, "damage_saber_contact" );
		for ( int style = 1; !saber && style <= 3; ++style ) {
			saber = !idStr::Icmp( damageDefName, jkx::SaberStyleDamageDef( style ) );
		}
		return jkx::HazardDamageJK3( damage, saber, corrosive,
									 definition.GetBool( "noGod" ) || definition.GetBool( "noProtection" ) );
	}
	return damage;
}

bool jkxNPC::ReceivesAlliedHit( const idEntity *attacker ) const {
	return team == TEAM_MARINE && attacker && attacker->IsType( idActor::Type ) &&
		   static_cast<const idActor *>( attacker )->team == team;
}

void jkxNPC::AlliedSplashDamage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction,
								 const char *damageDef, float scale, int location ) {
	// Only the radius dispatcher knows whether this hit was direct or splash.
	const bool previous = alliedSplash;
	alliedSplash		= true;
	Damage( inflictor, attacker, direction, damageDef, scale, location );
	alliedSplash = previous;
}

void jkxNPC::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	shieldShell.Clear( );
	if ( AcademyBehavior( ) && spawnArgs.GetBool( "bubbleShield" ) ) {
		bubbleShell.Free( );
		spawnArgs.SetBool( "bubbleShield", false );
		spawnArgs.SetInt( "npc_shield", 0 );
	}
	if ( gameLocal.isServer && spawnArgs.GetInt( "vehicleDroidOwner" ) ) {
		ReleaseVehicleDroidJK3MP( false );
	}
	if ( spawnArgs.FindKey( "monsterVictim" ) ) {
		ReleaseVictimJK3( );
	}
	idVec3 pilotVelocity = vec3_origin;
	if ( !gameLocal.isMultiplayer && !aifl.dead && IsInVehicle( ) &&
		 vehicleController.GetVehicle( )->IsType( jkxMount::Type ) ) {
		static_cast<jkxMount *>( vehicleController.GetVehicle( ) )->PilotKilledJK3SP( *this );
		if ( !IsInVehicle( ) && spawnArgs.GetInt( "noRagTime" ) == -1 ) {
			pilotVelocity = physicsObj.GetLinearVelocity( );
		}
	}
	if ( IsInVehicle( ) && ( vehicleController.GetVehicle( )->IsType( jkxMount::Type ) ||
							 vehicleController.GetVehicle( )->IsType( jkxEmplaced::Type ) ) ) {
		ExitVehicle( true );
	}
	// Both player_die implementations run friendly-fire death in addition
	// to the regular death script. G_Damage sets SCF_FFDEATH only below zero.
	const bool friendlyDeath = !gameLocal.isMultiplayer && health < 0 && attacker == gameLocal.GetLocalPlayer( ) &&
							   ReceivesAlliedHit( attacker );
	RestoreCharm( );
	const bool firstDeath = !aifl.dead;
	if ( firstDeath ) {
		if ( gameLocal.isMultiplayer ) {
			if ( grappleUntilJK3MP ) {
				spawnArgs.Delete( "jkPairOwner" );
				grappleUntilJK3MP = 0;
			}
			if ( gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 && attacker &&
				 attacker->IsType( jkxNPC::Type ) ) {
				static_cast<jkxNPC *>( attacker )->JediKillJK3MP( *this );
			}
			if ( gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 && arenaSaberMoves.get( ) ) {
				if ( arenaSaberMoves->Paired( ) ) {
					arenaSaberMoves->UpdateSaberLock( *this, true );
				}
				if ( jediFlightJK3MP.rank ) {
					jkxSaberMoveController::UpdateFlightGuardMP( *this, jediFlightJK3MP.position, false );
					JediFlightUpdateJK3MP( );
				}
				JediCloakJK3MP( false );
				JediDropJK3MP( true );
				JediPowerStopJK3MP( "grip" );
			}
			if ( GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" ) ) {
				BobaFlyStopJK3MP( );
			}
			if ( gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 ) {
				ReleaseCombatPoint( );
				jkx::SquadMemberKilledJK3MP( *this );
			}
			jkx::DeathAlert( *this, attacker );
		} else {
			jk2::SquadMemberKilled( *this );
		}
		// player_die replaces the old opponent with the killer before
		// CorpsePhysics tests whom the dead actor can alert.
		if ( attacker ) {
			spawnArgs.SetInt( "corpseAlertEnemy", gameLocal.GetSpawnId( attacker ) );
		} else {
			spawnArgs.Delete( "corpseAlertEnemy" );
		}
		if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 && attacker && attacker == gameLocal.GetLocalPlayer( ) &&
			 team != static_cast<idPlayer *>( attacker )->team ) {
			attacker->spawnArgs.SetInt( "enemiesKilled", attacker->spawnArgs.GetInt( "enemiesKilled" ) + 1 );
		}
		spawnArgs.SetInt( "deathTime", gameLocal.time );
	}
	idAI::Killed( inflictor, attacker, damage, dir, location );
	if ( firstDeath && friendlyDeath ) {
		ActivateBehaviorSlot( "ffdeath_function" );
	}
	if ( pilotVelocity != vec3_origin ) {
		// Native death clips zero velocity. A thrown pilot keeps the ejection impulse.
		physicsObj.SetLinearVelocity( pilotVelocity );
	}
	if ( firstDeath && gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 && gameLocal.isMultiplayer ) {
		const char *target = spawnArgs.GetString( "source_target" );
		if ( *target ) {
			idEntityPtr<jkxNPC> self( this );
			ActivateNamedTargets( target, GetName( ), attacker );
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
		jkx::UpdateMotorLoop( *this, false );
		jkx::UpdateMotorLoop( *this, false, "probe_motor", "snd_probe_hover" );
		// player_die runs the death targets before releasing the timer list.
		jkx::TimerClear( spawnArgs, jkx::arenaTimersJK3MP );
		// player_die sends DeathFX once, after target activation and timer
		// cleanup. Broadcast the server's origin before the corpse moves.
		if ( jkx::IsMarkJK3MP( *this ) ) {
			MarkDeathJK3MP( );
		} else if ( IsType( jkxSentry::Type ) ) {
			static_cast<jkxSentry *>( this )->DeathJK3MP( );
		} else if ( IsType( jkxInterrogator::Type ) ) {
			static_cast<jkxInterrogator *>( this )->DeathJK3MP( );
		} else if ( !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "seeker" ) ) {
			jkx::SeekerDeath( spawnArgs, jkx::OutcastActorOrigin( *this ) );
		} else if ( *spawnArgs.GetString( "fx_droid_death" ) ) {
			const bool gonk	 = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "gonk" );
			idVec3	   point = jkx::OutcastActorOrigin( *this );
			const char *kind  = spawnArgs.GetString( "npc_class" );
			if ( !idStr::Icmp( kind, "probe" ) ) {
				point.z += jkx::ProbeDeathOffset( );
			} else if ( idStr::Icmp( kind, "remote" ) ) {
				point.z += !idStr::Icmp( kind, "mouse" ) ? jkx::MouseDeathOffset( ) : jkx::DroidDeathOffset( gonk );
			}
			// DeathFX orders the Gonk's randomized cue before the burst.
			// The mouse and astromechs play their sound afterwards.
			const bool sound = *spawnArgs.GetString( "snd_droid_death" ) != '\0';
			if ( gonk && sound ) {
				StartSound( "snd_droid_death", SND_CHANNEL_ANY, 0, true, NULL );
			}
			gameLocal.PlayEffect( spawnArgs, "fx_droid_death", point, idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin,
								  true );
			if ( !gonk && sound ) {
				StartSound( "snd_droid_death", SND_CHANNEL_ANY, 0, true, NULL );
			}
		}
		return;
	}
	if ( firstDeath && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		// player_die releases timers after death behavior. Let OnDeath finish
		// its own interruptions before removing the old combat deadlines.
		ClearNPCTimers( *this );
		if ( !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "seeker" ) ) {
			jkx::SeekerDeath( spawnArgs, jkx::OutcastActorOrigin( *this ) );
		}
		// Both games use ordinary NPC behavior for protocol droids but DeathFX
		// puts their explosion at the same height as the astromechs.
		if ( !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "protocol" ) &&
			 *spawnArgs.GetString( "fx_droid_death" ) ) {
			idVec3 point = jkx::OutcastActorOrigin( *this );
			point.z += jkx::DroidDeathOffset( false );
			gameLocal.PlayEffect( spawnArgs, "fx_droid_death", point, idVec3( 0, 0, 1 ).ToMat3( ) );
			StartSound( "snd_droid_death", SND_CHANNEL_ANY, 0, false, NULL );
		}
	}
}

int jkx::NPCAmmoCount( const idDict &args, weapon_t weapon ) {
	const char *key = NPCAmmo( weapon ).key;
	return key ? args.GetInt( key ) : -1;
}

void jkx::SetNPCAmmo( idDict &args, weapon_t weapon, int amount ) {
	const char *key = NPCAmmo( weapon ).key;
	if ( key ) {
		if ( amount > 0 ) {
			args.Delete( va( "balance_%s", key ) );
		}
		args.SetInt( key, amount );
	}
}

#include "NPCLoadout.inl"

// Jedi_Jump ranks shot velocities using 500 ms straight chords through TR_GRAVITY.
// If every chord is blocked both games select the final shotVel.
int jkxNPC::PreferredChaseArc( const idVec3 &origin, const idVec3 &landing, idEntity *goal, float actorGravity,
							   float worldGravity ) {
	const idVec3 delta	  = landing - origin;
	const float	 distance = delta.Length( );
	idPhysics	*physics  = GetPhysics( );
	const int	 solid	  = physics->GetClipMask( ) & ~CONTENTS_MONSTERCLIP;
	const int	 count	  = sizeof( chaseSpeeds ) / sizeof( chaseSpeeds[ 0 ] );
	for ( int i = 0; i < count - 1; ++i ) {
		const float duration = distance / chaseSpeeds[ i ];
		const int	arrival	 = SEC2MS( duration );
		if ( arrival <= 0 ) {
			continue;
		}
		idVec3 velocity = delta / duration;
		velocity.z += duration * 0.5f * actorGravity;
		idVec3 previous = origin;
		for ( int elapsed = 500;; elapsed += 500 ) {
			const int	 sample = Min( elapsed, arrival );
			const float	 time	= MS2SEC( sample );
			const idVec3 point	= origin + velocity * time - idVec3( 0, 0, 0.5f * worldGravity * time * time );
			const int	 mask	= point.z < previous.z ? solid : solid | CONTENTS_MONSTERCLIP;
			trace_t		 hit;
			if ( jk2::TraceMovementHull( *this, hit, previous, point, physics->GetBounds( ), mask ) ) {
				break;
			}
			if ( hit.fraction < 1.0f ) {
				if ( ( goal && gameLocal.GetTraceEntity( hit ) == goal ) ||
					 ( !( hit.c.contents & CONTENTS_MONSTERCLIP ) && hit.c.normal.z > 0.7f &&
					   ( hit.endpos - landing ).LengthSqr( ) < 4096.0f ) ) {
					return i;
				}
				break;
			}
			if ( sample == arrival ) {
				if ( gameLocal.TraceBounds( this, hit, point, point - idVec3( 0, 0, 128 ), physics->GetBounds( ), solid,
											this ) ) {
					return i;
				}
				break;
			}
			previous = point;
		}
	}
	return count - 1;
}

#include "EnemySearch.h"
#include "../jk3mp/ai/Perception.inl"
#include "../jk3mp/ai/Group.inl"
#include "Steering.inl"
#include "../jk3mp/ai/Gait.h"
#include "../jk3mp/ai/Steering.inl"
#include "Locomotion.inl"
#include "../jk3mp/ai/JediAttack.h"
#include "../jk3mp/ai/Behavior.inl"
#include "../jk3mp/ai/Mark.inl"
#include "ProbeFlight.h"
#include "../jk3mp/ai/NPC.inl"
#include "../jk3mp/ai/Airborne.inl"
#include "Seeker.inl"
#include "../jk3mp/ai/Throw.inl"
#include "../jk3mp/ai/Investigation.inl"
#include "../jk3mp/ai/Squad.inl"
#include "../jk3mp/ai/Recovery.inl"
#include "../jk3mp/ai/Retreat.inl"
#include "../jk3mp/ai/Infantry.inl"
#include "../jk3mp/ai/OrderFire.inl"
#include "../jk3mp/ai/Sniper.inl"
#include "../jk3mp/ai/Grenadier.inl"
#include "../jk3mp/ai/Replica.inl"
#include "../jk3mp/SaberNPC.h"
#include "../jk3mp/ai/JediHilt.inl"
#include "../jk3mp/ai/JediFlightDamage.inl"
#include "../jk3mp/ai/Creature.inl"
#include "../jk3mp/ai/Beast.inl"
#include "../jk3mp/ai/BobaFett.inl"
#include "../jk3mp/ai/Jedi.inl"
#include "../jk3mp/ai/JediFollow.inl"
#include "../jk3mp/ai/JediSpecial.inl"
#include "../jk3mp/ai/JediMotion.inl"
#include "../jk3mp/ai/JediDefense.inl"
#include "../jk3mp/ai/JediAttack.inl"
#include "../jk3mp/ai/JediForce.inl"
#include "../jk3mp/ai/JediPower.inl"
#include "Capture.inl"
#include "../jk3mp/ai/Capture.inl"
#include "../jk3sp/ai/Capture.inl"
#include "../jk3/ai/Capture.inl"

jkxNPC::~jkxNPC( ) {
	shieldShell.Clear( );
	bubbleShell.Free( );
	if ( spawnArgs.FindKey( "monsterVictim" ) ) {
		ReleaseVictimJK3( false );
	}
	if ( spawnArgs.FindKey( "monsterHolder" ) ) {
		jkx::ForgetCaptureJK3( *this );
	}
}

#include "Facing.inl"

void jkxNPC::Spawn( ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == jkx::gameVariant_t::JK3MP ) {
		if ( spawnArgs.FindKey( "actor_player_usable" ) ) {
			fl.usable = spawnArgs.GetBool( "actor_player_usable" );
		}
		SpawnJK3MP( );
		return;
	}
	if ( variant == jkx::gameVariant_t::JK2SP || variant == jkx::gameVariant_t::JK3SP ) {
		if ( variant == jkx::gameVariant_t::JK3SP && spawnArgs.FindKey( "customRGBA" ) ) {
			const jkx::studentPalette_t *palette = jkx::StudentPaletteJK3SP( spawnArgs.GetString( "customRGBA" ) );
			if ( palette ) {
				const jkx::studentColor_t &color = palette->colors[ gameLocal.random.RandomInt( palette->count ) ];
				SetColor( color.r / 255.0f, color.g / 255.0f, color.b / 255.0f );
			}
		}
		// SP_NPC_spawner supplies a fallback before the NPC profile can override it.
		if ( variant == jkx::gameVariant_t::JK2SP && !spawnArgs.FindKey( "fullName" ) ) {
			const char *name = spawnArgs.GetString( "npc_map_fullname" );
			spawnArgs.Set( "fullName", *name ? name : "Humanoid Lifeform" );
		}
		jkx::InitNPCLoadout( *this, variant );
		if ( !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "seeker" ) ) {
			// Keep the Seeker's camera-entry check active during Q4's cinematic freeze.
			cinematic = true;
			spawnArgs.SetInt( "count", 30 );
			spawnArgs.SetBool( "custom_gravity", true );
			SetMoveType( MOVETYPE_FLY );
		}
		if ( variant == jkx::gameVariant_t::JK3SP && jkx::ForceClass( *this, "assassin_droid" ) ) {
			// NPC_SetMiscDefaultData starts the droid charged. The first
			// behavior tick decides when to expose the shield.
			spawnArgs.SetInt( "npc_shield", 250 );
			if ( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_BLASTER ) {
				spawnArgs.SetBool( "alt_fire", true );
			}
			fl.noknockback = true;
		}
		jkx::PrecacheNPCWeapons( spawnArgs, variant );
		// idActor has already attached the default E-11 before NPC_SetWeapons
		// chooses a Rodian's disruptor, a Weequay's bowcaster or a flag override.
		const jkx::weapon_t equipped = jkxWeaponFire::Equipped( *this );
		const bool outcastLoadout	 = variant == jkx::gameVariant_t::JK2SP && spawnArgs.FindKey( "def_attack_e11" ) &&
									   equipped != jkx::weapon_t::WP_BLASTER;
		if ( outcastLoadout && ( equipped == jkx::weapon_t::WP_NONE || equipped == jkx::weapon_t::WP_MELEE ) ) {
			// A Gran boxer keeps its melee inventory without a visible rifle.
			RemoveGunAttachments( );
		} else if ( ( outcastLoadout || spawnArgs.GetBool( "reinforcement_extra" ) ) &&
					equipped != jkx::weapon_t::WP_NONE ) {
			EnsureWeaponAttachment( jkxWeaponFire::AttackName( equipped ) );
		}
		if ( variant == jkx::gameVariant_t::JK3SP && equipped == jkx::weapon_t::WP_BLASTER_PISTOL ) {
			MountPistolsJK3( );
		}
	}
	spawnArgs.SetInt( "respawnTime", gameLocal.time );
	if ( AcademyBehavior( ) ) {
		jkx::ClassSetDontFleeJK3( spawnArgs, team == TEAM_MARINE );
		const int	distanceCull = gameLocal.world && gameLocal.CampaignTitle( ) == jkx::GAME_JK3
									   ? gameLocal.world->spawnArgs.GetInt( "distanceCull" )
									   : 0;
		const float range		 = spawnArgs.GetFloat( "vis_range", spawnArgs.GetString( "visRange", "1024" ) );
		combat.visRange			 = jkx::InitialVisrangeJK3( range, distanceCull );
		spawnArgs.SetFloat( "vis_range", combat.visRange );
		spawnArgs.SetFloat( "visRange", combat.visRange );
	}
	if ( AcademyBehavior( ) && !spawnArgs.FindKey( "pilot" ) ) {
		const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
		if ( weapon == jkx::weapon_t::WP_BLASTER || weapon == jkx::weapon_t::WP_BLASTER_PISTOL ||
			 weapon == jkx::weapon_t::WP_BOWCASTER || weapon == jkx::weapon_t::WP_REPEATER ||
			 weapon == jkx::weapon_t::WP_FLECHETTE ) {
			spawnArgs.SetBool( "pilot", true );
		}
	}
	// Actors can be visible before their first AI or cinematic command. Seed the
	// split channels so those commands can replace either half independently.
	const idDeclModelDef *model = animator.ModelDef( );
	const int			  idle	= animator.GetAnim( "idle" );
	if ( model && idle && !animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) ) {
		const frameBlend_t firstFrame = { 0, 0, 0, 1.0f, 0 };
		const int		   channels[] = { ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO };
		for ( int channel : channels ) {
			if ( model->NumJointsOnChannel( channel ) && !animator.CurrentAnim( channel )->AnimNum( ) ) {
				animator.SetFrame( channel, idle, firstFrame );
			}
		}
		animator.CreateFrame( gameLocal.time, true );
	}
	SetNoClipOrder( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_noclip" ) );
	if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_remove" ) ) {
		PostEventMS( &AI_CheckRemoval, 0 );
	}
	if ( variant == jkx::gameVariant_t::JK2SP || variant == jkx::gameVariant_t::JK3SP ) {
		MatchPlayerWeaponSP( true );
	}
}

void jkxNPC::Event_PostSpawn( ) {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		// Neither campaign skill nor the local listen player owns this actor.
		return;
	}
	idAI::Event_PostSpawn( );
	InitAllyBehavior( );
	// Direct map actors reach this event after the map has spawned all
	// original hulls. Triggered actors leave the slots on their spawner.
	if ( !gameLocal.isMultiplayer && health > 0 && !IsHidden( ) && spawnArgs.GetInt( "reinforcement_count" ) > 0 &&
		 spawnArgs.GetInt( "q3_source_entity" ) > 0 && !spawnArgs.GetBool( "reinforcement_extra" ) ) {
		jkx::SpawnReinforcements( *this, *this );
	}
}

void jkxNPC::InitAllyBehavior( ) {
	// NPC_SetMiscDefaultData leaves seekers on their own behavior and assigns other player allies a leader.
	const char *npcClass = spawnArgs.GetString( "npc_class" );
	const bool	academy	 = AcademyBehavior( );
	// A TEAM_FREE player double can share the native marine team without
	// inheriting the playable character as its leader.
	if ( team != TEAM_MARINE || ( academy && ActorSideSP( *this ) != AITEAM_MARINE ) ||
		 !idStr::Icmp( npcClass, "seeker" ) ) {
		return;
	}
	const int SFB_CINEMATIC = 32;
	if ( ( spawnArgs.GetInt( "spawnflags" ) & SFB_CINEMATIC ) ||
		 !idStr::Icmp( npcClass, academy ? "player" : "kyle" ) || ( academy && !idStr::Icmp( npcClass, "vehicle" ) ) ||
		 ( cinematic && spawnArgs.GetBool( "passive" ) ) ) {
		if ( !spawnArgs.FindKey( "behavior" ) ) {
			spawnArgs.Set( "behavior", "bs_cinematic" );
		}
		return;
	}
	if ( !leader ) {
		const char *assigned;
		if ( !spawnArgs.GetString( "leader", "", &assigned ) ) {
			SetLeader( gameLocal.GetLocalPlayer( ) );
		} else if ( *assigned ) {
			SetLeader( gameLocal.FindEntity( assigned ) );
		}
	}
	if ( leader && !spawnArgs.FindKey( "behavior" ) ) {
		spawnArgs.Set( "behavior", "bs_follow_leader" );
		combat.tacticalMaskAvailable |= AITACTICAL_MOVE_FOLLOW_BIT;
	}
}

void jkxNPC::SetNoClipOrder( bool enabled ) {
	if ( enabled == ( spawnArgs.FindKey( "noClipPreviousMoveType" ) != NULL ) ) {
		return;
	}
	spawnArgs.Delete( "noClipCompletedGoal" );
	if ( enabled ) {
		WakeUp( );
		spawnArgs.SetInt( "noClipPreviousMoveType", static_cast<int>( move.moveType ) );
		if ( move.goalEntity && move.fl.moving ) {
			spawnArgs.SetInt( "noClipGoal", gameLocal.GetSpawnId( move.goalEntity ) );
		}
		StopMove( MOVE_STATUS_DONE );
		SetMoveType( MOVETYPE_CUSTOM );
	} else {
		SetMoveType( static_cast<moveType_t>( spawnArgs.GetInt( "noClipPreviousMoveType" ) ) );
		spawnArgs.Delete( "noClipPreviousMoveType" );
		spawnArgs.Delete( "noClipGoal" );
		physicsObj.SetOrigin( physicsObj.GetOrigin( ) + idVec3( 0, 0, 0.125f ) );
		ClearPathAfterRelocation( );
	}
	physicsObj.SetLinearVelocity( vec3_origin );
}

void jkxNPC::CustomMove( ) {
	if ( !spawnArgs.FindKey( "noClipPreviousMoveType" ) ) {
		idAI::CustomMove( );
		return;
	}
	idEntityPtr<idEntity> goal;
	goal.SetSpawnId( spawnArgs.GetInt( "noClipGoal" ) );
	if ( !goal.GetEntity( ) || ReachedGoal( *goal.GetEntity( ) ) ) {
		if ( goal.GetEntity( ) ) {
			// NPC_BSNoClip calls UpdateGoal. A moving target must not
			// restart a completed order when it later leaves the volume.
			spawnArgs.SetInt( "noClipCompletedGoal", goal.GetSpawnId( ) );
			spawnArgs.Delete( "noClipGoal" );
			if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
				activeGoalJK3MP = jkx::ClearGoal( *this );
				if ( activeGoalJK3MP ) {
					spawnArgs.SetInt( "noClipGoal", activeGoalJK3MP.GetSpawnId( ) );
				}
			} else {
				spawnArgs.SetInt( "goalTime", gameLocal.time );
			}
		}
		physicsObj.SetLinearVelocity( vec3_origin );
		return;
	}
	const float	 dt		   = MS2SEC( gameLocal.msec );
	const idVec3 start	   = physicsObj.GetOrigin( );
	idVec3		 direction = goal.GetEntity( )->GetPhysics( )->GetOrigin( ) - start;
	const float	 distance  = direction.Normalize( );
	if ( distance <= VECTOR_EPSILON ) {
		physicsObj.SetLinearVelocity( vec3_origin );
		return;
	}
	TurnToward( direction.ToYaw( ) );
	Turn( );
	// NPC_BSNoClip projects the direction onto yaw axes and floors each command byte.
	const idMat3 axes	 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	float		 forward = idMath::Floor( ( direction * axes[ 0 ] ) * 127.0f );
	float		 right	 = idMath::Floor( -( direction * axes[ 1 ] ) * 127.0f );
	const float	 up		 = idMath::Floor( direction.z * 127.0f );
	const bool	 arena	 = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3;
	const bool	 walk	 = move.fl.noRun;
	if ( arena && walk ) {
		const int limit = int( jkx::GaitSpeed( spawnArgs, false ) );
		forward			= jkx::JediWalkAxisJK3MP( int( forward ), limit );
		right			= jkx::JediWalkAxisJK3MP( int( right ), limit );
	}
	idVec3		wish	   = axes[ 0 ] * forward - axes[ 1 ] * right + idVec3( 0, 0, up );
	const float horizontal = wish.ToVec2( ).Length( );
	const float length	   = wish.Normalize( );
	const float axis	   = Max( idMath::Fabs( forward ), idMath::Fabs( right ) );
	const float speed	   = jkx::GaitSpeed( spawnArgs, arena || !walk );
	const float desired =
		arena ? jkx::NoclipSpeedJK3MP( jkx::RunSpeedJK3MP( spawnArgs.GetString( "npc_class" ), int( speed ) ), axis,
									   horizontal, length )
			  : speed * Max( idMath::Fabs( up ), axis ) / 127.0f;
	// PM_NoclipMove applies stop friction before projecting acceleration onto the wish direction.
	idVec3		velocity = physicsObj.GetLinearVelocity( );
	const float current	 = velocity.Length( );
	if ( current < 1.0f ) {
		velocity.Zero( );
	} else {
		velocity *= Max( 0.0f, current - Max( current, 100.0f ) * 9.0f * dt ) / current;
	}
	const float acceleration = jkx::NoclipAcceleration( arena );
	velocity += wish * idMath::ClampFloat( 0.0f, acceleration * dt * desired, desired - velocity * wish );
	physicsObj.SetLinearVelocity( velocity );
	physicsObj.SetOrigin( start + dt * velocity );
}

bool jkxNPC::CinematicOrder( ) const {
	return !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_cinematic" );
}

// NPC_BSCinematic sets movement before its watch target overrides the facing.
bool jkxNPC::DirectionalTurnToward( const idVec3 &position ) {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !WaitingForOrder( ) && !ForcedMarch( ) &&
		 jkx::ArenaGroundDroid( spawnArgs.GetString( "npc_class" ) ) ) {
		const jkx::droidOrder_t order = jkx::ArenaDroidOrder( *this );
		if ( order == jkx::droidOrder_t::Spin || order == jkx::droidOrder_t::Headless ||
			 order == jkx::droidOrder_t::BackUp ) {
			return TurnToward( move.ideal_yaw );
		}
		const bool patrol = order == jkx::droidOrder_t::Patrol;
		if ( move.goalEntity && ( patrol || ( order == jkx::droidOrder_t::Run && !move.fl.blocked ) ) ) {
			const bool	mouse	= !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mouse" );
			const float yaw		= ( position - physicsObj.GetOrigin( ) ).ToYaw( );
			move.idealDirection = MOVEDIR_FORWARD;
			return TurnToward( yaw +
							   jkx::DroidWeave( patrol, mouse ? 25.0f : 0.0f ) * idMath::Sin( gameLocal.time * 0.5f ) );
		}
	}
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && move.moveCommand == MOVE_TO_ENEMY &&
		 enemy.ent ) {
		// Combat movement keeps the opponent in front while steering independently around obstructions.
		move.idealDirection = jediRetreatJK3MP ? MOVEDIR_BACKWARD : MOVEDIR_FORWARD;
		idVec3 point;
		if ( JediWatchPointJK3MP( point ) ) {
			return TurnToward( point );
		}
		return TurnToward( enemy.lastKnownPosition );
	}
	if ( combat.tacticalCurrent == AITACTICAL_MOVE_FOLLOW && move.moveCommand == MOVE_OUT_OF_RANGE && leader &&
		 move.goalEntity == leader && !aifl.scripted ) {
		move.idealDirection = MOVEDIR_BACKWARD;
		return TurnToward( leader->GetPhysics( )->GetOrigin( ) );
	}
	// NPC_MoveToGoal sets forwardmove and the route yaw before NPC_BSFlee negates that yaw.
	if ( !aifl.scripted && spawnArgs.GetBool( "fleeReverseYaw" ) ) {
		const float pathYaw = ( position - physicsObj.GetOrigin( ) ).ToYaw( );
		move.idealDirection = MOVEDIR_FORWARD;
		return TurnToward( -pathYaw );
	}
	idVec3 watch;
	if ( !CinematicOrder( ) || !GetWatchPoint( watch ) ) {
		return idAI::DirectionalTurnToward( position );
	}
	const idVec3 travel		= position - physicsObj.GetOrigin( );
	const float	 facing		= ( watch - GetEyePosition( ) ).ToYaw( );
	const float	 difference = idMath::AngleNormalize180( facing - travel.ToYaw( ) );
	if ( idMath::Fabs( difference ) <= 45.0f ) {
		move.idealDirection = MOVEDIR_FORWARD;
	} else if ( idMath::Fabs( difference ) >= 135.0f ) {
		move.idealDirection = MOVEDIR_BACKWARD;
	} else {
		move.idealDirection = difference < 0 ? MOVEDIR_LEFT : MOVEDIR_RIGHT;
	}
	return TurnToward( facing );
}

void jkxNPC::ApplyScriptMoveSpeed( idVec3 &delta ) const {
	if ( marchHeld ) {
		delta.Zero( );
		return;
	}
	idAI::ApplyScriptMoveSpeed( delta );
	// STEER::Evade moves independently of view yaw. Turning a running clip
	// toward the goal first can take the actor directly into the threat.
	const bool backing = combat.tacticalCurrent == AITACTICAL_MOVE_FOLLOW && leader && move.goalEntity == leader;
	const bool evading = move.moveCommand == MOVE_OUT_OF_RANGE && enemy.ent &&
						 move.goalEntity == enemy.ent.GetEntity( ) && FleeingJK3( );
	if ( move.moveCommand == MOVE_OUT_OF_RANGE && !aifl.scripted && ( backing || evading ) ) {
		const idVec3 &gravity  = physicsObj.GetGravityNormal( );
		const idVec3  vertical = gravity * ( delta * gravity );
		idVec3		  away	   = move.moveDest - physicsObj.GetOrigin( );
		away -= gravity * ( away * gravity );
		away.Normalize( );
		delta = vertical + away * ( delta - vertical ).Length( );
		return;
	}
	// NPC_BSFollowLeader uses NPC_SlideMoveToGoal: view yaw can track an
	// opponent while the legs carry the actor along the avoidance path.
	// Reassigning a leader during temporary stand guard also starts a follow
	// move. Keep its root motion on the path while the actor turns around.
	const bool escort	= move.moveCommand == MOVE_TO_ENTITY && move.goalEntity == leader && !aifl.scripted &&
						  ( FollowingLeader( ) || DefaultLeaderIdle( ) );
	const bool watching = CinematicOrder( ) && aifl.scripted && spawnArgs.GetInt( "watch_target_id" );
	// Infantry can keep aiming at an enemy while moving to a squad combat point.
	const bool movingToCover =
		!aifl.scripted && enemy.ent && move.goalEntity && move.goalEntity->spawnArgs.GetBool( "combat_point" );
	const bool recovering = !aifl.scripted && move.moveCommand == MOVE_TO_ENTITY && move.goalEntity &&
							move.goalEntity.GetSpawnId( ) == spawnArgs.GetInt( "weaponPickupGoal" );
	const bool escaping = move.moveCommand == MOVE_TO_POSITION && FleeingJK3( );
	if ( !move.fl.moving || ( !escort && !watching && !movingToCover && !recovering && !escaping ) ) {
		return;
	}
	const idVec3 &gravity  = physicsObj.GetGravityNormal( );
	const idVec3  vertical = gravity * ( delta * gravity );
	idVec3		  travel   = move.seekPos - physicsObj.GetOrigin( );
	travel -= gravity * ( travel * gravity );
	if ( travel.Normalize( ) > VECTOR_EPSILON ) {
		delta = vertical + travel * ( delta - vertical ).Length( );
	}
}

bool jkxNPC::AdvanceFightOrder( ) const {
	return !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_advance_fight" );
}

bool jkxNPC::WaitingForOrder( ) const {
	const char *state = spawnArgs.GetString( "behavior" );
	return spawnArgs.GetBool( "temporarySearch" ) || AdvanceFightOrder( ) || !idStr::Icmp( state, "bs_flee" ) ||
		   !idStr::Icmp( state, "bs_search" ) || !idStr::Icmp( state, "bs_wander" ) ||
		   !idStr::Icmp( state, "bs_jump" ) || ( ForcedMarch( ) && !leader ) || CinematicOrder( ) ||
		   !idStr::Icmp( state, "bs_wait" ) || !idStr::Icmp( state, "bs_remove" ) ||
		   !idStr::Icmp( state, "bs_noclip" ) || ( !idStr::Icmp( state, "bs_sleep" ) && UsesDefaultSleep( ) );
}

// Academy's SCF_SAFE_REMOVE borrows NPC_BSRemove's test without switching
// behavior. A subsequent order must leave the actor's removal check alive.
static bool CheckRemovalOrder( const jkxNPC &actor ) {
	return !idStr::Icmp( actor.spawnArgs.GetString( "behavior" ), "bs_remove" ) ||
		   ( !gameLocal.isMultiplayer && actor.GetGameTitle( ) == jkx::GAME_JK3 &&
			 actor.spawnArgs.GetBool( "script_safe_remove" ) );
}

// NPC_BSRemove tests the player origin, even if a cinematic camera is active.
// An event continues checking when the actor leaves the active PVS and sleeps.
void jkxNPC::Event_CheckRemoval( ) {
	if ( health <= 0 || !CheckRemovalOrder( *this ) ) {
		return;
	}
	// Academy MP NPC_BSRemove deliberately probes g_entities[0], even on
	// dedicated servers. An empty client slot has a cleared origin.
	const bool		arena  = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3;
	const idEntity *player = arena ? gameLocal.entities[ 0 ] : gameLocal.GetLocalPlayer( );
	if ( arena || player ) {
		const pvsHandle_t pvs =
			gameLocal.pvs.SetupCurrentPVS( player ? player->GetPhysics( )->GetOrigin( ) : vec3_origin );
		const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, physicsObj.GetOrigin( ) );
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( !visible ) {
			const char *target = spawnArgs.GetString( "source_target3" );
			if ( *target ) {
				idEntityPtr<idEntity> self( this );
				ActivateNamedTargets( target, GetName( ), this );
				if ( !self.GetEntity( ) ) {
					return;
				}
			}
			Hide( );
			physicsObj.SetContents( 0 );
			fl.takedamage = false;
			health		  = 0;
			spawnArgs.Delete( "source_targetname" );
			PostEventMS( &EV_Remove, 100 );
			return;
		}
	}
	PostEventMS( &AI_CheckRemoval, 100 );
}

bool jkxNPC::UnderPlayerCrosshair( idPlayer &player ) const {
	// CG_ScanForCrosshairEntity uses the controlled muzzle. Recompute the
	// same first hit on the server, independent of HUD redraw frequency.
	rvVehicle	*vehicle = player.GetVehicleController( ).GetVehicle( );
	jkxEmplaced *gun  = vehicle && vehicle->IsType( jkxEmplaced::Type ) ? static_cast<jkxEmplaced *>( vehicle ) : NULL;
	jkxMount	*ride = vehicle && vehicle->IsType( jkxMount::Type ) ? static_cast<jkxMount *>( vehicle ) : NULL;
	idVec3 origin;
	idVec3 direction;
	const bool	 shot = gun	   ? gun->GetNominalShotRay( origin, direction )
						: ride ? ride->GetNominalShotRay( origin, direction )
							   : player.weapon && player.weapon->GetNominalShotRay( origin, direction );
	if ( !shot ) {
		return false;
	}
	trace_t hit;
	const bool seated = gun || ride;
	gameLocal.GetEntityClipWorld( &player )->Translation(
		hit, origin, origin + direction * 4096.0f, NULL, mat3_identity,
		seated ? MASK_SHOT_BOUNDINGBOX : MASK_SHOT_RENDERMODEL, seated ? static_cast<idEntity *>( vehicle ) : &player,
		seated ? &player : NULL );
	return hit.fraction > 0 && hit.fraction < 1.0f && gameLocal.GetTraceEntity( hit ) == this;
}

bool jkxNPC::ForcedMarch( ) const {
	if ( aifl.dead || health <= 0 || !spawnArgs.GetBool( "forced_march" ) || CinematicOrder( ) ) {
		return false;
	}
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		return weapon != jkx::weapon_t::WP_SABER && !jkx::PreMarchClassJK3MP( jkx::ArenaSpecialist( *this, false ) );
	}
	return weapon != jkx::weapon_t::WP_SABER &&
		   !( AcademyBehavior( ) && jkx::PreMarchClassJK3( spawnArgs.GetString( "npc_class" ), weapon ) );
}

bool jkxNPC::CanMove( ) const {
	return !marchHeld && gameLocal.time >= spawnArgs.GetInt( "damageMoveUntil" ) && idAI::CanMove( );
}

bool jkxNPC::UpdateRunStatus( ) {
	if ( DirectGaitJK3MP( ) ) {
		// The command already selected walk or run. The native fallback
		// would force walk when there is no navigation destination.
		return move.fl.idealRunning != move.fl.running;
	}
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.FindKey( "searchHome" ) ) {
		move.fl.idealRunning = false;
		return move.fl.running;
	}
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !WaitingForOrder( ) && !ForcedMarch( ) &&
		 jkx::ArenaGroundDroid( spawnArgs.GetString( "npc_class" ) ) ) {
		const jkx::droidOrder_t order = jkx::ArenaDroidOrder( *this );
		if ( order == jkx::droidOrder_t::Patrol || order == jkx::droidOrder_t::Run ||
			 order == jkx::droidOrder_t::BackUp ) {
			move.fl.idealRunning = order != jkx::droidOrder_t::Patrol;
			return move.fl.idealRunning != move.fl.running;
		}
	}
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && move.moveCommand == MOVE_TO_ENEMY &&
		 enemy.ent && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "wampa" ) ) {
		if ( spawnArgs.GetInt( "wampaGaitUntil" ) < gameLocal.time ) {
			const float distance =
				( jkx::ArenaSenseOrigin( *enemy.ent.GetEntity( ) ) - jkx::OutcastActorOrigin( *this ) ).Length( );
			const jkx::wampaGait_t gait =
				jkx::WampaGaitJK3MP( IsEnemyVisible( ), distance, spawnArgs.GetInt( "run_speed", "300" ) );
			if ( gait != jkx::wampaGait_t::Keep ) {
				const bool allFours = gait == jkx::wampaGait_t::Far;
				const bool walk		= gait == jkx::wampaGait_t::Walk;
				const int  delay	= allFours ? 2000 : walk ? 4000 : 3000;
				spawnArgs.SetInt( "run_speed", allFours ? 300 : 180 );
				spawnArgs.SetInt( "wampaGaitUntil", gameLocal.time + delay + gameLocal.random.RandomInt( 2001 ) );
				spawnArgs.SetBool( "wampaWalk", walk );
			} else {
				spawnArgs.SetBool( "wampaWalk", false );
			}
		}
		move.fl.idealRunning = !spawnArgs.GetBool( "wampaWalk" );
		return move.fl.idealRunning != move.fl.running;
	}
	const bool fleeing = !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_flee" ) ||
						 ( spawnArgs.GetBool( "weapon_none" ) && spawnArgs.GetBool( "fleeOnWaypoints" ) && enemy.ent &&
						   !jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) );
	if ( fleeing && !aifl.scripted && move.fl.moving && CanMove( ) ) {
		move.fl.idealRunning = true;
		return !move.fl.running;
	}
	if ( !gameLocal.isMultiplayer && !aifl.scripted && !enemy.ent && !move.fl.noWalk &&
		 !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_patrol" ) ) {
		move.fl.idealRunning = false;
		return move.fl.running;
	}
	if ( ForcedMarch( ) && move.goalEntity && move.goalEntity != enemy.ent && !move.fl.noWalk ) {
		move.fl.idealRunning = false;
		return move.fl.running;
	}
	return idAI::UpdateRunStatus( );
}

stateResult_t jkxNPC::State_Legs_MarchHold( const stateParms_t &parms ) {
	if ( !marchHeld || !ForcedMarch( ) ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		return SRESULT_DONE_WAIT;
	}
	if ( !parms.stage ) {
		move.fl.allowAnimMove = false;
		PlayCycle( ANIMCHANNEL_LEGS, GetIdleAnimName( ), parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	return SRESULT_WAIT;
}

stateResult_t jkxNPC::State_Torso_ForcedMarch( const stateParms_t &parms ) {
	if ( !ForcedMarch( ) ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		return SRESULT_DONE_WAIT;
	}
	if ( !parms.stage ) {
		PlayAnim( ANIMCHANNEL_TORSO, "TORSO_SURRENDER_START", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	return SRESULT_WAIT;
}

// NPC_BSJump aims at an apex above the higher endpoint, including
// its horizontal correction for unequal elevations.
static idVec3 ScriptJumpVelocity( const idVec3 &start, const idVec3 &goal, float gravity ) {
	const idVec3 &high		= start.z >= goal.z ? start : goal;
	const idVec3 &low		= start.z >= goal.z ? goal : start;
	idVec3		  direction = low - high;
	direction.z				= 0;
	const float span		= direction.Normalize( );
	const float rise		= 100.0f;
	const float correction	= idMath::Sqrt( rise + high.z - low.z ) - idMath::Sqrt( rise );
	idVec3		apex		= high + direction * ( ( span - correction ) * 0.5f );
	apex.z += rise;
	const float time	 = idMath::Sqrt( 2.0f * ( apex.z - start.z ) / gravity );
	idVec3		velocity = ( apex - start ) / time;
	velocity.z			 = gravity * time;
	return velocity;
}

#include "../jk3sp/ai/WaypointJump.inl"

stateResult_t jkxNPC::State_HeldPose( const stateParms_t &parms ) {
	return SRESULT_WAIT;
}

static bool ScriptNavTag( const idEntity &goal ) {
	return goal.spawnArgs.FindKey( "navgoal_name" ) ||
		   ( !gameLocal.isMultiplayer && goal.spawnArgs.GetBool( "ref_tag" ) );
}

void jkxNPC::JumpClip( const char *clip, bool both ) {
	if ( gameLocal.isMultiplayer && !HasAnim( ANIMCHANNEL_LEGS, clip ) ) {
		return;
	}
	SetAnimState( ANIMCHANNEL_LEGS, "JumpAnim", 0 );
	PlayAnim( ANIMCHANNEL_LEGS, clip, 0 );
	if ( both ) {
		SetAnimState( ANIMCHANNEL_TORSO, "JumpAnim", 0 );
		PlayAnim( ANIMCHANNEL_TORSO, clip, 0 );
	}
}

void jkxNPC::ClearJumpOrder( ) {
	if ( legsAnim.GetStateThread( ).CurrentStateIs( "JumpAnim" ) ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
	}
	if ( torsoAnim.GetStateThread( ).CurrentStateIs( "JumpAnim" ) ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
	}
	if ( spawnArgs.FindKey( "jumpPreviousNoKnockback" ) ) {
		fl.noknockback = spawnArgs.GetBool( "jumpPreviousNoKnockback" );
		spawnArgs.Delete( "jumpPreviousNoKnockback" );
	}
	spawnArgs.Delete( "jumpPhase" );
	spawnArgs.Delete( "jumpGoal" );
}

void jkxNPC::UpdateJumpOrder( ) {
	idEntityPtr<idEntity> marker;
	marker.SetSpawnId( spawnArgs.GetInt( "jumpGoal" ) );
	idEntity *goal = marker.GetEntity( );
	if ( !goal ) {
		ClearJumpOrder( );
		return;
	}

	enum jumpPhase_t {
		FACING,
		CROUCHING,
		AIRBORNE,
		LANDING
	};

	const int	 phase		 = spawnArgs.GetInt( "jumpPhase" );
	const idVec3 destination = goal->GetPhysics( )->GetOrigin( );
	if ( phase == FACING || phase == CROUCHING ) {
		TurnToward( destination );
	}
	switch ( phase ) {
		case FACING:
			// Raven's NPC_BSJump only waits on yaw. A raised goal changes pitch but must not delay the crouch.
			if ( idMath::AngleNormalize180( move.current_yaw - move.ideal_yaw ) < 0.01f ) {
				JumpClip( "BOTH_CROUCH1", false );
				spawnArgs.SetInt( "jumpPhase", CROUCHING );
			}
			break;
		case CROUCHING:
			// A nonhuman rig without the requested pose does not acquire
			// a legs timer. Do not wait on an unrelated looping idle.
			if ( ( AnimDone( ANIMCHANNEL_LEGS, 0 ) ||
				   ( gameLocal.isMultiplayer && !HasAnim( ANIMCHANNEL_LEGS, "BOTH_CROUCH1" ) ) ) &&
				 physicsObj.GetGravity( ).LengthSqr( ) > 0.0f ) {
				if ( !AcademyBehavior( ) ) {
					spawnArgs.SetBool( "jumpPreviousNoKnockback", fl.noknockback );
					fl.noknockback = true;
				}
				physicsObj.SetLinearVelocity(
					ScriptJumpVelocity( physicsObj.GetOrigin( ), destination, physicsObj.GetGravity( ).Length( ) ) );
				spawnArgs.SetInt( "jumpPhase", AIRBORNE );
			}
			break;
		case AIRBORNE:
			if ( physicsObj.OnGround( ) && physicsObj.GetLinearVelocity( ).z <= 0.0f ) {
				physicsObj.SetLinearVelocity( vec3_zero );
				JumpClip( "BOTH_LAND1", true );
				spawnArgs.SetInt( "jumpPhase", LANDING );
			} else if ( AnimDone( ANIMCHANNEL_LEGS, 0 ) ) {
				JumpClip( "BOTH_INAIR1", true );
			}
			break;
		case LANDING:
			if ( AnimDone( ANIMCHANNEL_LEGS, 0 ) ||
				 ( gameLocal.isMultiplayer && !HasAnim( ANIMCHANNEL_LEGS, "BOTH_LAND1" ) ) ) {
				if ( jkx::RetryJumpSP( AcademyBehavior( ), ScriptNavTag( *goal ), ReachedGoal( *goal ) ) ) {
					spawnArgs.SetInt( "jumpPhase", FACING );
					break;
				}
				ClearJumpOrder( );
				// NPC_BSJump clears the flag on landing. Outcast and
				// Academy MP also set it during launch.
				fl.noknockback = false;
				if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
					activeGoalJK3MP = jkx::ClearGoal( *this );
				} else {
					spawnArgs.SetInt( "goalTime", gameLocal.time );
				}
				spawnArgs.SetInt( "jumpCompletedGoal", gameLocal.GetSpawnId( goal ) );
			}
			break;
	}
}

void jkxNPC::BeginControl( ) {
	spawnArgs.SetBool( "playerControlled", true );
	CancelScriptedShots( );
	CancelWeaponCharge( );
	StopMove( MOVE_STATUS_DONE );
	renderEntity.suppressSurfaceInViewID = entityNumber + 1;
	UpdateVisuals( );
}

void jkxNPC::EndControl( ) {
	CancelWeaponCharge( );
	if ( spawnArgs.GetBool( "controlledCrouch" ) ) {
		spawnArgs.Delete( "controlledCrouch" );
		SetCombatPointCrouch( spawnArgs.GetBool( "script_crouched" ) );
	}
	if ( AcademyBehavior( ) ) {
		UpdateGaitStallJK3SP( spawnArgs, physicsObj, false );
	}
	if ( IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi *>( this )->ClearControlledTaunt( );
	}
	if ( AcademyBehavior( ) && !jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time ).upper &&
		 !idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_WIND" ) ) {
		animator.Clear( ANIMCHANNEL_TORSO, gameLocal.time, 100 );
	}
	spawnArgs.Delete( "playerControlled" );
	spawnArgs.Delete( "controlledUse" );
	spawnArgs.Delete( "controlledAim" );
	spawnArgs.Delete( "controlledJumpHeld" );
	spawnArgs.Delete( "controlledJumpStart" );
	spawnArgs.Delete( "controlledJumpExtend" );
	physicsObj.SetDelta( vec3_origin );
	move.ideal_yaw						 = move.current_yaw;
	renderEntity.suppressSurfaceInViewID = 0;
	UpdateVisuals( );
}

static void SetCampaignGaitRate( jkxNPC &actor, idAnimator &rig, const idPhysics_Monster &physics, bool academy,
								 bool walking, bool crouched, int channel = ANIMCHANNEL_LEGS );

void jkxNPC::ControlCommand( const idAngles &angles, const usercmd_t &cmd, bool timed ) {
	const bool use = ( cmd.buttons & BUTTON_USE ) != 0;
	if ( use != spawnArgs.GetBool( "controlledUse" ) ) {
		spawnArgs.SetBool( "controlledUse", use );
	}
	move.current_yaw	   = angles.yaw;
	viewAxis			   = idAngles( 0, angles.yaw, 0 ).ToMat3( );
	const bool	 academy   = AcademyBehavior( );
	const bool	 flying	   = move.moveType == MOVETYPE_FLY;
	const bool	 grounded  = !flying && physicsObj.OnGround( );
	const int	 forward = jkx::NpcCommandAxisSP( academy, cmd.forwardmove, spawnArgs.GetInt( "forced_forwardmove" ) );
	const int	 right	 = jkx::NpcCommandAxisSP( academy, cmd.rightmove, spawnArgs.GetInt( "forced_rightmove" ) );
	const int	 peak	 = Max( idMath::Abs( cmd.upmove ), Max( idMath::Abs( forward ), idMath::Abs( right ) ) );
	const float	 total	 = idMath::Sqrt( forward * forward + right * right + cmd.upmove * cmd.upmove );
	const bool	 running   = ( cmd.buttons & BUTTON_RUN ) != 0;
	const float	 speed	   = jkx::GaitSpeed( spawnArgs, running );
	const bool	 humanoid  = animator.GetJointHandle( "lower_lumbar" ) != INVALID_JOINT;
	const bool	 knockdown = jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time );
	if ( grounded && humanoid && !knockdown ) {
		// ClientThink transfers upmove as well. Leave an existing AI crouch
		// alone and let the native hull check postpone a blocked stand.
		if ( cmd.upmove < 0 && !move.fl.crouching && CrouchClip( false ) && CrouchClip( true, forward < 0 ) ) {
			spawnArgs.SetBool( "controlledCrouch", true );
			SetCombatPointCrouch( true );
		} else if ( cmd.upmove >= 0 && spawnArgs.GetBool( "controlledCrouch" ) ) {
			SetCombatPointCrouch( spawnArgs.GetBool( "script_crouched" ) );
			if ( !spawnArgs.GetBool( "crouch_pending_stand" ) ) {
				spawnArgs.Delete( "controlledCrouch" );
			}
		}
	}
	const bool	 crouched  = grounded && move.fl.crouching && !knockdown;
	const float	 baseSpeed = jkx::ControlledSpeedSP( academy, speed, forward < 0, !running, grounded );
	const float	 scale	   = jkx::NpcCommandScaleSP( baseSpeed, peak, total );
	const idVec3 direction = viewAxis[ 0 ] * forward - viewAxis[ 1 ] * right;
	idVec3		 command   = direction * scale;
	// PM_AirMove discards PM_CmdScale's result. Keep the existing native
	// jump impulse independent of upmove, including its launch frame.
	if ( !flying && ( !grounded || jkx::JumpHeldSP( cmd.upmove, false ) ) ) {
		if ( HasForcedMoveSP( ) ) {
			command = DirectCommandSP( forward, right, speed, !running );
		} else {
			command = direction / 127.0f;
			command.Truncate( 1.0f );
			command *= speed;
		}
	}
	if ( crouched ) {
		command.Truncate( baseSpeed * 0.5f );
	}
	if ( flying ) {
		// In both campaigns NPC_Begin sets custom zero gravity on flying
		// droids. UseFlyMove keeps the native gravity vector for orientation.
		const char					   *kind = spawnArgs.GetString( "npc_class" );
		const bool						jet = !idStr::Icmp( kind, "bobafett" ) || !idStr::Icmp( kind, "rockettrooper" );
		const jkx::controlledFlightSP_t mode	 = jkx::ControlledFlightSP( AcademyBehavior( ), timed, jet );
		const float						seconds	 = MS2SEC( gameLocal.msec );
		idVec3							velocity = physicsObj.GetLinearVelocity( );
		if ( velocity.LengthSqr( ) < 1 ) {
			velocity.x = velocity.y = 0;
		} else {
			idVec3		point	 = physicsObj.GetOrigin( );
			const float bottom	 = point.z + physicsObj.GetBounds( )[ 0 ].z;
			const int	height	 = int( GetEyePosition( ).z - bottom );
			const int	sample[] = { 1, height / 2, height };
			int			water	 = 0;
			for ( int offset : sample ) {
				point.z = bottom + offset;
				if ( !( gameLocal.Contents( this, point, NULL, mat3_identity, MASK_WATER, this ) & MASK_WATER ) ) {
					break;
				}
				++water;
			}
			velocity *= jkx::FlightDragSP( mode, water, seconds );
		}
		if ( peak && speed > 0 ) {
			// PM_FlyMove includes upmove in command normalization even when
			// the pilot can only climb by pitching the view.
			const idMat3 axis = angles.ToMat3( );
			idVec3		 wish = ( axis[ 0 ] * forward - axis[ 1 ] * right ) * scale;
			if ( mode == jkx::controlledFlightSP_t::LOW_GRAVITY ) {
				wish *= 0.5f;
			}
			wish.z += jkx::FlightUpSP( mode, cmd.upmove, scale );
			const float length = wish.Normalize( );
			velocity += wish * jkx::FlightAccelerationSP( mode, velocity * wish, length, seconds );
		}
		physicsObj.UseFlyMove( true );
		physicsObj.SetDelta( vec3_origin );
		physicsObj.SetLinearVelocity( velocity );
	} else {
		physicsObj.SetDelta( command * MS2SEC( gameLocal.msec ) );
	}
	// PmoveSingle clears only the animation command after a stall. Keep
	// submitting motion so a moving obstruction can release the actor.
	const bool	stalled	 = academy && UpdateGaitStallJK3SP( spawnArgs, physicsObj, !flying && humanoid );
	const bool	moving	 = !stalled && command.LengthSqr( ) != 0;
	const char *clip	 = !moving ? "idle" : ( running ? "run" : "walk" );
	const char *duckClip = humanoid && crouched ? CrouchClip( moving, forward < 0 ) : NULL;
	if ( duckClip ) {
		clip = duckClip;
	} else if ( humanoid && moving ) {
		// Direct control bypasses State_Legs_Move. PM_Footsteps still
		// chooses backward and lit-saber clips from the effective command.
		if ( forward < 0 ) {
			const char *back = running ? "BOTH_RUNBACK1" : "BOTH_WALKBACK1";
			if ( animator.GetAnim( back ) ) {
				clip = back;
			}
		}
		if ( IsType( jkxJedi::Type ) ) {
			clip = static_cast<jkxJedi *>( this )->SaberGait( clip );
		}
	}
	const int		   anim	  = animator.GetAnim( clip );
	const bool	held = spawnArgs.FindKey( "controlledTaunt" ) && GetGameTitle( ) == jkx::GAME_JK2;
	const bool		   paused = WeaponPausedSP( );
	const idAnimBlend &legs	  = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool		   throwing =
		legs.GetEndTime( ) > gameLocal.time && !idStr::Icmp( legs.AnimFullName( ), "BOTH_THERMAL_THROW" );
	// ClientThink transfers upmove as well as direction. Only the scripted
	// droid camera consumes jump to return to the player. Keep one launch
	// per press and let the native monster physics resolve the flight.
	const bool	 jump	 = jkx::JumpHeldSP( cmd.upmove, false );
	const bool	 allowed = !flying && !paused && !held && !gameLocal.inCinematic && !knockdown && !crouched &&
						   !jkx::CantJumpSP( spawnArgs.GetString( "npc_class", GetEntityDefName( ) ) ) &&
						   physicsObj.GetGravity( ).LengthSqr( ) > 0.0f;
	const idVec3 up		 = -physicsObj.GetGravityNormal( );
	const int	 rank	 = spawnArgs.GetInt( "force_jump_level" );
	if ( jump && !spawnArgs.GetBool( "controlledJumpHeld" ) && allowed && physicsObj.HasGroundContacts( ) ) {
		physicsObj.SetLinearVelocity( command + up * jkx::normalJumpVelocity );
		if ( rank > 0 ) {
			spawnArgs.SetFloat( "controlledJumpStart", physicsObj.GetOrigin( ) * up );
			spawnArgs.SetBool( "controlledJumpExtend", true );
		}
	} else if ( spawnArgs.FindKey( "controlledJumpStart" ) ) {
		const idVec3 velocity = physicsObj.GetLinearVelocity( );
		const float	 ascent	  = velocity * up;
		if ( !allowed || rank <= 0 || ascent <= 0 || physicsObj.OnGround( ) ) {
			spawnArgs.Delete( "controlledJumpStart" );
			spawnArgs.Delete( "controlledJumpExtend" );
		} else {
			const char *pose = legs.AnimFullName( );
			if ( !jump || spawnArgs.GetBool( "trigger_pushed" ) || jkx::InSpecialJump( pose ) ||
				 ( AcademyBehavior( ) && jkx::SpecialJumpJK3( pose ) ) ) {
				spawnArgs.Delete( "controlledJumpExtend" );
			}
			// WP_ForcePowerDrain never debits an NPC. Releasing jump
			// ends extension, but PM_AirMove still checks the height cap.
			const float start = spawnArgs.GetFloat( "controlledJumpStart" );
			const float next  = jkx::ControlledAscentSP(
				rank, start, physicsObj.GetOrigin( ) * up - start, ascent, MS2SEC( gameLocal.msec ),
				spawnArgs.GetBool( "controlledJumpExtend" ), spawnArgs.GetInt( "forcePower", "100" ) );
			if ( next != ascent ) {
				physicsObj.SetLinearVelocity( velocity + up * ( next - ascent ) );
			}
		}
	}
	if ( jump != spawnArgs.GetBool( "controlledJumpHeld" ) ) {
		spawnArgs.SetBool( "controlledJumpHeld", jump );
	}
	if ( !paused && !throwing && !held && anim ) {
		if ( legs.AnimNum( ) != anim ) {
			const int blend = GaitBlendTime( ANIMCHANNEL_LEGS, animator.GetAnim( anim ), 100 );
			if ( duckClip && !moving && idStr::Cmp( duckClip, "crouch_idle" ) ) {
				animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, blend );
			} else {
				animator.CycleAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, blend );
			}
			jkx::AlignSplitSP( *this, animator, ANIMCHANNEL_LEGS );
		}
		if ( moving && humanoid && legs.AnimNum( ) == anim && !animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) ) {
			if ( academy && grounded && !knockdown && !jump ) {
				jkx::QuietGaitAlertJK3SP( *this, crouched, running, forward < 0 );
			}
			SetCampaignGaitRate( *this, animator, physicsObj, academy, !running, duckClip != NULL );
		}
	}
	if ( IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi *>( this )->ControlledSaber( cmd );
	} else if ( !paused ) {
		ControlWeapon( angles, cmd );
	}
	// G_ControlledByPlayer admits an NPC only while the player is actually
	// directing it. Ordinary AI does not take this torso branch.
	if ( AcademyBehavior( ) && spawnArgs.GetBool( "playerControlled" ) &&
		 !jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time ).upper ) {
		const jkx::weapon_t heldWeapon = jkxWeaponFire::Equipped( *this );
		jkxJedi			   *jedi	   = IsType( jkxJedi::Type ) ? static_cast<jkxJedi *>( this ) : NULL;
		const bool			saber	   = heldWeapon == jkx::weapon_t::WP_SABER;
		const bool wind	   = heldWeapon != jkx::weapon_t::WP_NONE && !spawnArgs.GetBool( "forced_march" ) &&
							 !spawnArgs.FindKey( "controlledTaunt" ) && !spawnArgs.FindKey( "weapon_charge_attack" ) &&
							 jkx::WindWeaponReady( saber, jedi && jedi->HeldMoves( ).Current( ) == jkx::LS_READY,
												   jedi && jedi->SaberInFlight( ), gameLocal.time - lastAttackTime ) &&
							 jkx::TorsoAgainstWindTest( *this, angles );
		const bool playing = !idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_WIND" );
		if ( wind && !playing ) {
			animator.PlayAnim( ANIMCHANNEL_TORSO, animator.GetAnim( "BOTH_WIND" ), gameLocal.time, 400 );
		} else if ( playing && !wind ) {
			animator.Clear( ANIMCHANNEL_TORSO, gameLocal.time, 100 );
		}
	}
	UpdateVisuals( );
}

void jkxNPC::ShieldHit( int absorbed, const idVec3 &direction, int location, idEntity *inflictor,
						const idDict &damageDef ) {
	if ( gameLocal.isMultiplayer ) {
		static_assert( EVENT_NPC_SHIELD_HIT < 256 );
		shieldShell.SendMP( *this, EVENT_NPC_SHIELD_HIT, direction, absorbed, NULL );
		return;
	}
	// G_Damage tests the actor's class, not whether the actor is a rider.
	// Vehicle bodies have their own feedback and never enter CheckArmorNPC.
	const jkx::shieldImpactSP_t impact =
		jkx::ShieldImpactSP( GetGameTitle( ) == jkx::GAME_JK3, absorbed > 0, spawnArgs.GetInt( "npc_shield" ) );
	if ( impact == jkx::shieldImpactSP_t::Clear ) {
		shieldShell.Clear( );
	} else if ( impact == jkx::shieldImpactSP_t::Hit ) {
		const idVec3 point =
			jk2::ShieldContactPoint( *this, *GetPhysics( ), inflictor, damageDef, NULL, location, direction );
		shieldShell.AddHitSP( *this, point, location );
	}
}

void jkxNPC::Hide( ) {
	shieldShell.Free( );
	bubbleShell.Free( );
	for ( auto &blade : scriptBlades ) {
		blade.reset( );
	}
	idAI::Hide( );
	// A hidden actor can stop thinking before the next motor update.
	if ( !gameLocal.isMultiplayer && !jkx::MotorAudibleSP( GetGameTitle( ) == jkx::GAME_JK3, IsHidden( ) ) ) {
		jkx::UpdateHoverSP( *this, 0, NULL );
		jkx::UpdateMotorLoop( *this, false );
		jkx::UpdateMotorLoop( *this, false, "probe_motor", "snd_probe_hover" );
	}
}

#include "../jk3sp/ai/AssassinShield.inl"

void jkxNPC::PresentShield( ) {
	if ( gameLocal.isMultiplayer ) {
		shieldShell.PresentMP( *this, 0, false );
	} else {
		shieldShell.PresentSP( *this );
		if ( bubbleShell.shieldHandle >= 0 || ( AcademyBehavior( ) && spawnArgs.GetBool( "bubbleShield" ) ) ) {
			PresentAssassinShieldJK3( *this, bubbleShell );
		}
	}
}

void jkxNPC::Present( ) {
	if ( gameLocal.isMultiplayer && gameLocal.isNewFrame && spawnArgs.GetInt( "vehicleDroidOwner" ) && health > 0 &&
		 !fl.networkStale && !IsHidden( ) && gameLocal.GetLocalPlayer( ) ) {
		idEntityPtr<jkxMount> ship;
		ship.SetSpawnId( spawnArgs.GetInt( "vehicleDroidOwner" ) );
		idVec3	 origin;
		idAngles angles;
		if ( ship.GetEntity( ) && !ship->fl.networkStale && !ship->IsHidden( ) &&
			 ship->GetInstance( ) == GetInstance( ) && ship->DroidPoseJK3MP( true, origin, angles ) ) {
			// Override only this submission. The next frame may have neither
			// an owner nor a shield if the ship left the client's PVS.
			const idVec3	  oldOrigin	   = renderEntity.origin;
			const idMat3	  oldAxis	   = renderEntity.axis;
			const idMaterial *oldShader	   = renderEntity.overlayShader;
			const float		  oldAlpha	   = renderEntity.shaderParms[ 11 ];
			renderEntity.origin			   = origin;
			renderEntity.axis			   = angles.ToMat3( );
			const idMaterial *shield	   = ship->ShieldMaterialJK3MP( );
			renderEntity.overlayShader	   = shield;
			renderEntity.shaderParms[ 11 ] = shield ? ship->ShieldAlphaJK3MP( ) : 0.0f;
			BecomeActive( TH_UPDATEVISUALS );
			idAI::Present( );
			PresentShield( );
			renderEntity.origin			   = oldOrigin;
			renderEntity.axis			   = oldAxis;
			renderEntity.overlayShader	   = oldShader;
			renderEntity.shaderParms[ 11 ] = oldAlpha;
			return;
		}
	}
	idAI::Present( );
	PresentShield( );
	if ( AcademyBehavior( ) && !IsType( jkxJedi::Type ) && gameLocal.isNewFrame &&
		 ( spawnArgs.FindKey( "scriptBladeMask" ) || scriptBlades[ 0 ].get( ) || scriptBlades[ 1 ].get( ) ) ) {
		PresentScriptBladesJK3( );
	}
}

#include "../jk3sp/vehicle/Pilot.inl"
#include "../sp/Knockback.inl"

bool jkxNPC::CanReceiveGrapple( ) {
	return !jkx::InOnGroundAnim( *this ) &&
		   !jkx::LockedAnimationJK3( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) ) &&
		   !jkx::LockedAnimationJK3( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
}
#include "../combat/Death.inl"

bool jkxNPC::CanThrowActorSP( idActor &caster, idActor &receiver, bool pull, int rank ) {
	const bool player = receiver.IsType( idPlayer::Type );
	if ( &caster == &receiver || gameLocal.isMultiplayer || caster.GetGameTitle( ) == jkx::TITLE_UNSET ||
		 receiver.GetGameTitle( ) == jkx::TITLE_UNSET || receiver.health <= 0 ||
		 ( !player && !receiver.IsType( jkxNPC::Type ) ) || receiver.IsHidden( ) || receiver.IsBound( ) ||
		 receiver.spawnArgs.GetBool( "force_immune" ) || receiver.spawnArgs.GetBool( "no_force" ) ) {
		return false;
	}
	const bool academy = caster.GetGameTitle( ) == jkx::GAME_JK3;
	const bool mark1	= jkx::ForceClass( receiver, "mark1" );
	const bool heavy	= jkx::ForceClass( receiver, "galakmech" ) || jkx::ForceClass( receiver, "galak_mech" ) ||
						  jkx::ForceClass( receiver, "atst" );
	const bool creature = jkx::ForceClass( receiver, "rancor" ) || jkx::ForceClass( receiver, "wampa" ) ||
						  jkx::ForceClass( receiver, "sand_creature" );
	if ( !jkx::ThrowClassAllowedSP( academy, pull, rank, mark1, heavy, creature ) ) {
		return false;
	}
	if ( receiver.spawnArgs.GetBool( "emplaced" ) ||
		 ( receiver.IsInVehicle( ) && receiver.GetVehicleController( ).GetVehicle( )->IsType( jkxEmplaced::Type ) ) ) {
		return false;
	}
	// In combat the cone must not pick up a teammate by accident.
	if ( !mark1 && receiver.team == caster.team ) {
		idEntity *enemy = NULL;
		if ( caster.IsType( idPlayer::Type ) ) {
			enemy = PlayerOpponent( static_cast<idPlayer &>( caster ) );
		} else if ( caster.IsType( jkxNPC::Type ) ) {
			enemy = static_cast<jkxNPC &>( caster ).GetEnemy( );
		}
		if ( enemy && enemy != &receiver ) {
			return false;
		}
	}
	return true;
}

static jkx::throwResponseSP_t ThrowResponse( idActor &caster, idActor &receiver ) {
	const idDict &args = receiver.spawnArgs;
	const bool	  key  = *args.GetString( "message" ) || *args.GetString( "def_security_key" );
	return receiver.IsType( idPlayer::Type )
			   ? jkx::throwResponseSP_t::Shove
			   : jkx::ThrowResponseSP( jkx::AcademyForce( caster ), args.GetInt( "jumpPhase" ) == 2, key,
									   receiver.fl.noknockback );
}

bool jkxNPC::CanPullWeapon( idActor &caster, idActor &receiver, int rank ) {
	if ( !CanThrowActorSP( caster, receiver, true, rank ) ||
		 ThrowResponse( caster, receiver ) != jkx::throwResponseSP_t::Shove ) {
		return false;
	}
	const bool	 academy		= jkx::AcademyForce( caster );
	const bool	 player			= receiver.IsType( idPlayer::Type );
	const char	*kind			= receiver.spawnArgs.GetString( "npc_class", receiver.GetEntityDefName( ) );
	const bool	 protectedClass = !idStr::Icmp( kind, "rockettrooper" ) || !idStr::Icmp( kind, "vehicle" ) ||
								  !idStr::Icmp( kind, "bobafett" ) || !idStr::Icmp( kind, "tusken" ) ||
								  !idStr::Icmp( kind, "hazard_trooper" ) || !idStr::Icmp( kind, "assassin_droid" );
	const float	 yaw	= player ? static_cast<idPlayer &>( receiver ).viewAngles.yaw : receiver.viewAxis[ 0 ].ToYaw( );
	const idVec3 offset = jkx::OutcastActorOrigin( caster ) - jkx::OutcastActorOrigin( receiver );
	const float	 facing = idAngles( 0, yaw, 0 ).ToForward( ) * offset;
	return jkx::PullDisarmsSP( jkxWeaponFire::Equipped( receiver ), rank, facing, academy,
							   !player && receiver.spawnArgs.GetBool( "no_flee" ), protectedClass );
}

// WP_ForceKnockdown has its own direction and strength rules, but uses the
// same held channels and recovery owners as G_Knockdown.
void jkxNPC::ThrowKnockdown( idActor &caster, idActor &receiver, bool pull, bool strong ) {
	if ( receiver.IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi &>( receiver ).ForceKnockdown( caster, pull, strong, false );
		return;
	}
	idAnimator		  &rig	   = *receiver.GetAnimator( );
	const bool		   academy = jkx::AcademyForce( receiver );
	const idAnimBlend &legs	   = *rig.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( receiver.health <= 0 || ( academy && ( jkx::ForceClass( receiver, "rockettrooper" ) ||
												jkx::LockedAnimationJK3( legs.AnimFullName( ) ) ) ) ) {
		return;
	}
	idPlayer	   *player = receiver.IsType( idPlayer::Type ) ? static_cast<idPlayer *>( &receiver ) : NULL;
	jkxWeaponSaber *saber  = player && player->weapon && player->weapon->IsType( jkxWeaponSaber::Type )
								 ? static_cast<jkxWeaponSaber *>( player->weapon )
								 : NULL;
	const idVec3	direction =
		( jkx::OutcastActorOrigin( caster ) - jkx::OutcastActorOrigin( receiver ) ) * ( pull ? 1.0f : -1.0f );
	if ( player ) {
		if ( player->IsInVehicle( ) || gameLocal.inCinematic ) {
			return;
		}
		if ( saber && saber->HeldMoves( ).Paired( ) ) {
			if ( !academy || !saber->HeldMoves( ).PairedWith( caster ) ) {
				return;
			}
			saber->HeldMoves( ).UpdateSaberLock( *player, true );
		}
		jkxWeaponSaber::PlayerPainEvent( *player,
										 int( player->health * 100.0f / Max( 1, player->inventory.maxHealth ) ) );
	} else {
		receiver.Pain( &caster, &caster, 0, direction, INVALID_JOINT );
		if ( academy && receiver.IsType( jkxStormtrooper::Type ) &&
			 static_cast<jkxStormtrooper &>( receiver ).BobaStopKnockdown( direction, true ) ) {
			return;
		}
	}
	jkx::KnockdownLedgeDive( receiver, direction );
	if ( jkx::SpinFlipOrRollPose( legs.AnimFullName( ) ) || jk2::InKnockdown( legs, gameLocal.time ) ) {
		return;
	}
	strong				  = strong || ( jkx::ForceClass( caster, "desann" ) && !jkx::ForceClass( receiver, "luke" ) );
	const float targetYaw = player ? player->viewAngles.yaw : receiver.viewAxis[ 0 ].ToYaw( );
	const float casterYaw = caster.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( caster ).viewAngles.yaw
															: caster.viewAxis[ 0 ].ToYaw( );
	const int	fall	  = jkx::CounterFallPoseSP( jk2::CrouchPose( legs.AnimFullName( ) ), pull,
													idMath::Cos( DEG2RAD( targetYaw - casterYaw ) ), strong );
	if ( player ) {
		// A skilled player (or any player on easy) flinches at a weak shove.
		const bool pain = !strong && ( player->spawnArgs.GetInt( pull ? "force_pull_level" : "force_push_level" ) > 1 ||
									   g_skill.GetInteger( ) == 0 );
		const int  anim = pain ? ( saber ? jkx::PickSaberPainAnim( rig )
										 : jkx::RandomPainAnim( rig, 1, jkx::LastPainPose( player->GetGameTitle( ) ) ) )
							   : rig.GetAnim( va( "BOTH_KNOCKDOWN%d", fall ) );
		if ( !anim ) {
			return;
		}
		if ( saber ) {
			if ( !saber->PlayThrowReaction( rig.GetAnim( anim )->FullName( ) ) ) {
				return;
			}
		} else {
			if ( !player->StartSaberAttackPose( anim, 0, true ) ) {
				return;
			}
			player->spawnArgs.SetInt( "parryFallPose", anim );
		}
		if ( !pain && academy ) {
			player->spawnArgs.SetInt( "staffFallPose", anim );
		}
	} else if ( !static_cast<jkxNPC &>( receiver ).BeginFall( fall, true ) ) {
		return;
	}
	if ( caster.IsType( jkxNPC::Type ) && static_cast<jkxNPC &>( caster ).GetEnemy( ) == &receiver ) {
		static_cast<jkxNPC &>( caster ).PlayNumberedVoice( "snd_gloat", 1 + jk2::RandomInteger( gameLocal.random, 3 ) );
		caster.spawnArgs.SetInt( "voice_next", gameLocal.time + 3000 );
	}
}

// ForceThrow adds a minimum upward launch to G_Throw on eligible actors.
void jkxNPC::ApplyThrowVelocity( idActor &caster, idActor &receiver, bool pull, int rank ) {
	const bool academy = jkx::AcademyForce( receiver );
	if ( academy && receiver.IsType( jkxStormtrooper::Type ) && jkx::ForceClass( receiver, "hazard_trooper" ) ) {
		static_cast<jkxStormtrooper &>( receiver ).ReceiveForceThrow( caster, pull, rank );
		return;
	}
	const jkx::throwResponseSP_t response = ThrowResponse( caster, receiver );
	if ( response == jkx::throwResponseSP_t::Effect ) {
		receiver.spawnArgs.SetInt( "forcePushTime", gameLocal.time + 600 );
		return;
	}
	if ( response == jkx::throwResponseSP_t::Knockdown ) {
		ThrowKnockdown( caster, receiver, pull, false );
		return;
	}
	if ( pull && caster.IsType( jkxJedi::Type ) && !jkx::InOnGroundAnim( receiver ) &&
		 static_cast<jkxJedi &>( caster ).TakeSaberJK3( receiver, rank ) ) {
		return;
	}
	idVec3		direction = jkx::OutcastActorOrigin( receiver ) - jkx::OutcastActorOrigin( caster );
	if ( pull && CanPullWeapon( caster, receiver, rank ) ) {
		const jkx::weapon_t weapon = jkxWeaponFire::Equipped( receiver );
		idEntity		   *item   = jkx::TossClientItems( receiver, NULL, jkx::HL_NONE, "" );
		// WP_DropWeapon removes the held weapon even when TossClientItems
		// has no world pickup for it (e.g. Academy's blaster pistol).
		if ( receiver.IsType( idPlayer::Type ) ) {
			static_cast<idPlayer &>( receiver ).DisarmSP( );
		} else {
			jkxNPC &npc = static_cast<jkxNPC &>( receiver );
			npc.Disarm( );
			npc.ForceTacticalUpdate( );
		}
		idVec3 launch = direction * -3.0f;
		launch.z	  = jkx::PullWeaponLiftSP( -direction.z );
		if ( item ) {
			item->GetPhysics( )->SetLinearVelocity( launch );
			item->spawnArgs.SetInt( "forcePushTime", gameLocal.time + 600 );
		}
		if ( jkx::LogEnabled( d_force, 2 ) ) {
			gameLocal.Printf( "JKX_PULL_DISARM actor=%s weapon=%s rank=%d dropped=%d velocity=%s\n",
							  receiver.GetName( ), jkxWeaponFire::AttackName( weapon ), rank, int( item != NULL ),
							  launch.ToString( 2 ) );
		}
	}
	const float distance  = direction.Normalize( );
	// Only these counter paths pass the original attack rank through.
	const int	absorb = receiver.IsType( idPlayer::Type ) || receiver.IsType( jkxJedi::Type )
							 ? jkx::ActiveRank( receiver, jkx::campaignPower_t::Absorb )
							 : 0;
	// Academy treats assassin droids as having absorbed the entire attack.
	const bool	assassin = academy && jkx::ForceClass( receiver, "assassin_droid" );
	const float strength =
		jkx::AbsorbedThrowStrengthJK3( jk2::JediThrowStrength( pull, rank, distance ), rank, assassin ? rank : absorb );
	if ( pull ) {
		direction = -direction;
	}
	idPhysics  &physics	 = *receiver.GetPhysics( );
	const bool	grounded = physics.HasGroundContacts( );
	const float scale =
		jkx::ThrowSpeedSP( g_knockback.GetFloat( ), strength, receiver.spawnArgs.GetFloat( "physicsBounce" ) );
	idVec3 impulse = direction * scale;
	if ( g_gravity.GetFloat( ) > 0.0f ) {
		impulse.x *= 0.8f;
		impulse.y *= 0.8f;
		impulse.z *= jkx::ThrowVerticalScaleSP( academy, grounded, true );
	}
	const idVec3 previous = physics.GetLinearVelocity( );
	idVec3		 velocity = previous + impulse;
	if ( jkx::ThrowLiftSP( academy, grounded ) ) {
		velocity.z = Max( velocity.z, strength );
	}
	physics.SetLinearVelocity( velocity );
	receiver.spawnArgs.SetInt( "forcePuller", gameLocal.GetSpawnId( &caster ) );
	const int  hold	  = jkx::ThrowHoldSP( strength );
	const bool player = receiver.IsType( idPlayer::Type );
	if ( player ) {
		static_cast<idPhysics_Player *>( static_cast<idPlayer &>( receiver ).GetPlayerPhysics( ) )
			->SetKnockBack( hold );
	} else if ( receiver.spawnArgs.GetInt( "dodgeMoveUntil" ) <= gameLocal.time ) {
		receiver.spawnArgs.SetInt( "dodgeMoveUntil", gameLocal.time + hold );
	}
	const int defense = receiver.spawnArgs.GetInt( pull ? "force_pull_level" : "force_push_level" );
	ThrowKnockdown( caster, receiver, pull, jkx::StrongThrowSP( player, pull, rank, defense, strength ) );
	receiver.spawnArgs.SetInt( "forcePushTime", gameLocal.time + 600 );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_THROW_VELOCITY t=%d actor=%s pull=%d rank=%d distance=%.3f strength=%.3f before=%s "
						  "impulse=%s after=%s\n",
						  gameLocal.time, receiver.GetName( ), int( pull ), rank, distance, strength,
						  previous.ToString( 3 ), impulse.ToString( 3 ),
						  receiver.GetPhysics( )->GetLinearVelocity( ).ToString( 3 ) );
	}
}

#include "../jk3sp/force/ScriptThrow.inl"

#include "../sp/ai/Fall.inl"

void jkxNPC::BSEmplaced( ) {
	jkxEmplaced				&gun  = *static_cast<jkxEmplaced *>( vehicleController.GetVehicle( ) );
	const rvVehiclePosition *seat = gun.GetPosition( 0 );
	idAngles				 facing =
		seat->fl.inputValid ? seat->mInputAngles : gun.spawnArgs.GetAngles( "emplaced_start_aim", "0 0 0" );
	usercmd_t cmd = { };
	if ( IsFrozenSolid( ) || painTime > gameLocal.time || ai_disableAttacks.GetBool( ) ) {
		vehicleController.SetInput( cmd, facing );
		return;
	}
	// NPC_BSEmplaced checks authored fire before enemy selection. The gun
	// still owns the shot interval and consumes at most one round.
	const bool forced = spawnArgs.GetBool( "force_fire" );
	if ( enemy.ent && enemy.ent->health <= 0 ) {
		ClearEnemy( true );
	}
	if ( !enemy.ent && !CinematicOwnsBehavior( ) ) {
		CheckForEnemy( false, false );
	}
	bool	 clear	 = false;
	idAngles desired = spawnArgs.GetAngles( "emplaced_desired", facing.ToString( 8 ) );
	if ( !enemy.ent ) {
		if ( !jk2::RandomInteger( gameLocal.random, 31 ) ) {
			desired.yaw = viewAxis[ 0 ].ToYaw( ) + jk2::RandomInteger( gameLocal.random, 181 ) - 90;
		}
		if ( !jk2::RandomInteger( gameLocal.random, 31 ) ) {
			desired.pitch = jk2::RandomInteger( gameLocal.random, 41 ) - 20;
		}
	} else if ( CanSee( enemy.ent, false ) ) {
		idVec3 muzzle;
		idVec3 ray;
		if ( gun.GetNominalShotRay( muzzle, ray ) ) {
			const idVec3 spot = enemy.ent->GetPhysics( )->GetAbsBounds( ).GetCenter( );
			desired			  = ( spot - muzzle ).ToAngles( );
			trace_t hit;
			gameLocal.Translation( this, hit, muzzle, spot, NULL, mat3_identity, MASK_SHOT_BOUNDINGBOX, this, &gun );
			idEntity *blocker = hit.fraction < 1.0f ? gameLocal.entities[ hit.c.entityNum ] : NULL;
			// Raven permits a shot through damageable glass and minor breakables.
			clear = !blocker || blocker == enemy.ent.GetEntity( ) || blocker->fl.takedamage;
			if ( clear ) {
				enemy.lastKnownPosition = enemy.ent->GetPhysics( )->GetOrigin( );
			}
		}
	}
	spawnArgs.SetAngles( "emplaced_desired", desired );
	const float step = ( 60.0f + 3.0f * spawnArgs.GetFloat( "yawSpeed", "90" ) ) * MS2SEC( gameLocal.GetMSec( ) );
	facing.yaw += idMath::ClampFloat( -step, step, idMath::AngleDelta( desired.yaw, facing.yaw ) );
	facing.pitch += idMath::ClampFloat( -step, step, idMath::AngleDelta( desired.pitch, facing.pitch ) );
	facing.pitch =
		gun.EWeb( ) ? idMath::ClampFloat( -15, 10, facing.pitch ) : idMath::ClampFloat( -35, 30, facing.pitch );
	if ( forced || ( clear && !spawnArgs.GetBool( "no_ranged_fire" ) && !EnemyInSaberDuel( ) ) ) {
		cmd.buttons = BUTTON_ATTACK;
	}
	vehicleController.SetInput( cmd, facing );
}

void jkxNPC::ThinkMatchPaused( int deltaMsec ) {
	idAI::ThinkMatchPaused( deltaMsec );
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		mpMatchShiftOptionalDeadline( actorLookUntil, deltaMsec );
		mpMatchShiftOptionalDeadline( actorLookStep, deltaMsec );
		if ( actorLookMessage >= 0 ) {
			mpMatchShiftTimeOrigin( actorLookMessage, deltaMsec );
		}
		jediFlightJK3MP.ShiftFlightTime( deltaMsec );
		if ( jediFlightJK3MP.rank ) {
			mpMatchShiftTimeOrigin( jediFlightSyncTime, deltaMsec );
		}
		const int shock = spawnArgs.GetInt( "shockedUntil" );
		if ( shock > 0 ) {
			spawnArgs.SetInt( "shockedUntil", mpMatchAddMillisecondsClamped( shock, deltaMsec ) );
		}
	}
	if ( gameLocal.isServer && gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		mpMatchShiftTimeOrigin( firstThinkJK3MP, deltaMsec );
		mpMatchShiftOptionalDeadline( nextSenseJK3MP, deltaMsec );
		if ( grappleUntilJK3MP ) {
			mpMatchShiftTimeOrigin( grappleStartJK3MP, deltaMsec );
			mpMatchShiftOptionalDeadline( grappleUntilJK3MP, deltaMsec );
		}
		mpMatchShiftOptionalDeadline( jediRetrieveAfter, deltaMsec );
		mpMatchShiftOptionalDeadline( jediFlightWound, deltaMsec );
		jkx::ShiftNPCTimersJK3MP( spawnArgs, deltaMsec );
		const int delayed = spawnArgs.GetInt( "delayScriptTime" );
		if ( delayed > 0 ) {
			spawnArgs.SetInt( "delayScriptTime", mpMatchAddMillisecondsClamped( delayed, deltaMsec ) );
		}
		const int greeting = spawnArgs.GetInt( "greetingDebounceTime" );
		if ( greeting > 0 ) {
			spawnArgs.SetInt( "greetingDebounceTime", mpMatchAddMillisecondsClamped( greeting, deltaMsec ) );
		}
	}
}

void jkxNPC::Think( ) {
	if ( !gameLocal.isMultiplayer && spawnArgs.GetBool( "roff_active" ) ) {
		// NPC_ExecuteBState uses NPC_ApplyRoff instead of ClientThink.
		// Advance the skeleton without adding locomotion to the scripted pose.
		if ( !aifl.dead ) {
			physicsObj.SetDelta( vec3_origin );
			UpdateRoff( );
			UpdateAnimation( );
			Present( );
			return;
		}
		CancelRoff( spawnArgs.GetInt( "roff_scope" ) );
	}
	if ( !gameLocal.isClient && spawnArgs.GetBool( "icarus_frozen" ) ) {
		// NPC_Think keeps NPC_UpdateAngles and a neutral ClientThink.
		// Retain the movement goal for thaw and let native physics run.
		if ( UpdateAngles( ) ) {
			viewAxis = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
		}
		if ( HasForcedMoveSP( ) && move.moveType == MOVETYPE_FLY ) {
			ApplyFlightInputSP( );
		}
		physicsObj.SetDelta( HasForcedMoveSP( ) && move.moveType == MOVETYPE_ANIM
								 ? DirectCommandSP( 0, 0, jkx::GaitSpeed( spawnArgs, true ), false ) *
									   MS2SEC( gameLocal.msec )
								 : vec3_origin );
		idAnimatedEntity::Think( );
		return;
	}
	// NPC_ExecuteBState promotes the fallback only once the current order
	// returns to BS_DEFAULT. Setting the fallback never interrupts an order.
	if ( AcademyBehavior( ) && !aifl.dead && spawnArgs.FindKey( "defaultBehavior" ) &&
		 !idStr::Icmp( spawnArgs.GetString( "behavior", "bs_default" ), "bs_default" ) ) {
		const int order = spawnArgs.GetInt( "defaultBehavior" );
		if ( order > 1 && order < NumBehaviorOrders ) {
			SetBehaviorOrder( order );
		}
	}
	// Revalidate the gun after a dismount or a save made with an empty
	// emplacement selected. Squad contacts can outlive the original sighting.
	if ( enemy.ent && enemy.ent->IsType( jkxEmplaced::Type ) && !ControlledEnemySP( *this, enemy.ent, true ) ) {
		ClearEnemy( );
	}
	if ( !gameLocal.isClient && health > 0 &&
		 jkx::VictoryReady( spawnArgs.GetInt( "greetingDebounceTime" ), gameLocal.time ) ) {
		spawnArgs.Delete( "greetingDebounceTime" );
		const int variant  = 1 + ResponseRandom( 3 );
		const int debounce = 2000 + ResponseRandom( 2001 );
		if ( gameLocal.isMultiplayer ) {
			AddVoiceEventJK3MP( "snd_victory", variant, debounce );
		} else if ( jkx::AllowSpeech( !aifl.dead, spawnArgs.GetInt( "blockedSpeechDebounceTime" ) > gameLocal.time,
									  spawnArgs.GetInt( "voiceTaskUntil" ) > gameLocal.time, true, false,
									  spawnArgs.GetBool( "no_combat_talk" ), false, false ) ) {
			PlayNumberedVoice( "snd_victory", variant, true );
			spawnArgs.SetInt( "blockedSpeechDebounceTime", gameLocal.time + debounce );
		}
	}
	if ( !gameLocal.isMultiplayer && health > 0 && ConsumeDelayedBehavior( spawnArgs ) ) {
		ActivateBehaviorSlot( "delayed_function" );
	}
	if ( AcademyBehavior( ) && spawnArgs.FindKey( "wristHilts" ) ) {
		UpdateWristHiltsJK3( );
	}
	if ( spawnArgs.FindKey( "monsterHolder" ) ) {
		if ( jkx::CapturedJK3( *this ) ) {
			UpdateAnimation( );
			Present( );
			return;
		}
		jkx::ClearCaptureJK3( *this );
	}
	if ( spawnArgs.FindKey( "monsterVictim" ) ) {
		UpdateVictimJK3( );
	}
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( spawnArgs.FindKey( "anim_hold_until" ) ) {
			const jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time );
			if ( health <= 0 || hold.Done( ) ) {
				jkx::ClearScriptAnimationJK3MP( spawnArgs );
			} else {
				jkx::WriteAnimationHold( spawnArgs, hold );
			}
		}
		const int previousSense = nextSenseJK3MP;
		ThinkJK3MP( );
		if ( gameLocal.isServer ) {
			if ( nextSenseJK3MP != previousSense ) {
				touchedByJK3MP = NULL;
			}
			if ( touchedGoalJK3MP.GetEntity( ) != move.goalEntity.GetEntity( ) ) {
				touchedGoalJK3MP = NULL;
			}
			// EV_Touch reaches the stationary actor. A moving NPC can also
			// hit a player, another actor or a solid goal under its own power.
			idEntity *hit = physicsObj.GetSlideMoveEntity( );
			if ( hit && !aifl.dead && !IsHidden( ) ) {
				OnTouch( hit, NULL );
			}
		}
		return;
	}
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) != jkx::TITLE_UNSET && health > 0 && !aifl.dead ) {
		MatchPlayerWeaponSP( );
		// Academy rolls once per decision, not once for every shot check.
		if ( AcademyBehavior( ) && GetEnemy( ) && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "tusken" ) &&
			 ActorSideSP( *this ) == -1 && !GetEnemy( )->spawnArgs.GetBool( "no_npc_shots" ) &&
			 gameLocal.time >= spawnArgs.GetInt( "tuskenMercyTime" ) ) {
			spawnArgs.SetInt( "tuskenMercy", DecisionDelay( 0, 4 ) );
			spawnArgs.SetInt( "tuskenMercyTime", gameLocal.time + 100 );
		}
	}
	if ( spawnArgs.FindKey( "hiddenDist" ) ) {
		spawnArgs.Delete( "hiddenDist" );
		spawnArgs.Delete( "hiddenDir" );
	}
	CheckLookTarget( );
	// ClientThink applies world effects after the movement owner returns,
	// including mounted and script-controlled NPCs.
	struct acidExposure_t {
		jkxNPC &actor;

		~acidExposure_t( ) {
			if ( actor.AcademyBehavior( ) && !actor.IsHidden( ) &&
				 !actor.spawnArgs.FindKey( "noClipPreviousMoveType" ) ) {
				jkx::CheckAcidRain( actor );
			}
		}
	} exposure = { *this };

	if ( AcademyBehavior( ) && !gameLocal.isMultiplayer ) {
		if ( spawnArgs.FindKey( "jkPairOwner" ) && jkx::HoldGrappleVictimJK3( *this ) ) {
			idAnimatedEntity::Think( );
			return;
		}
		if ( health > 0 ) {
			jkx::UpdateKickJK3( *this );
		}
	}
	if ( health > 0 && IsInVehicle( ) && vehicleController.GetVehicle( )->IsType( jkxEmplaced::Type ) ) {
		BSEmplaced( );
		idAnimatedEntity::Think( );
		return;
	}
	if ( !gameLocal.isMultiplayer && health > 0 && spawnArgs.GetBool( "falling_to_death" ) ) {
		// The committed fall suspends behavior selection until impact.
		idAI::Think( );
		return;
	}
	// Keep each request set through the cast so the victim can distinguish
	// forced knockdown from an ordinary counter. Push precedes Pull.
	if ( AcademyBehavior( ) ) {
		jkx::CheckForcedThrowsJK3( spawnArgs, [ this ]( bool pull ) {
			ScriptThrowJK3( pull, false );
		} );
	}
	if ( spawnArgs.FindKey( "pullAttackOwner" ) ) {
		idEntityPtr<idEntity> ref;
		ref.SetSpawnId( spawnArgs.GetInt( "pullAttackOwner" ) );
		idEntity   *source = ref.GetEntity( );
		const char *pose   = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
		const bool	away   = !idStr::Icmp( pose, "BOTH_PULLED_INAIR_B" );
		if ( source && source->IsType( idPlayer::Type ) && source->health > 0 && health > 0 &&
			 ( away || !idStr::Icmp( pose, "BOTH_PULLED_INAIR_F" ) ) && !gameLocal.inCinematic &&
			 gameLocal.time < spawnArgs.GetInt( "pullAttackUntil" ) &&
			 source->spawnArgs.GetInt( "pullAttackTarget" ) == gameLocal.GetSpawnId( this ) ) {
			const idAnimBlend &attack = *source->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
			const bool		   stab	  = !idStr::Icmp( attack.AnimFullName( ), "BOTH_PULL_IMPALE_STAB" );
			if ( stab || !idStr::Icmp( attack.AnimFullName( ), "BOTH_PULL_IMPALE_SWING" ) ) {
				// G_PullAttack recomputes distance every command against the
				// full time to the sweet spot, not the remaining approach time.
				const idVec3 here	  = GetPhysics( )->GetOrigin( );
				const idVec3 toPlayer = source->GetPhysics( )->GetOrigin( ) - here;
				const float	 offset	  = source->GetPhysics( )->GetBounds( )[ 1 ].x * 1.5f + 16.0f;
				const idVec3 delta	  = toPlayer + static_cast<idPlayer *>( source )->viewAngles.ToForward( ) * offset;
				const float	 duration =
					Max( 0.25f, float( attack.GetEndTime( ) - attack.GetStartTime( ) - ( stab ? 1250 : 1350 ) ) );
				StopMove( MOVE_STATUS_DONE );
				move.current_yaw = idMath::AngleNormalize180( toPlayer.ToYaw( ) + ( away ? 180.0f : 0.0f ) );
				move.ideal_yaw	 = move.current_yaw;
				viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
				GetPhysics( )->SetLinearVelocity( delta * ( 1000.0f / duration ) );
				spawnArgs.SetInt( "forcePushTime", gameLocal.time + 100 );
				idAnimatedEntity::Think( );
				TouchTriggersLerped( here );
				return;
			}
		}
		spawnArgs.Delete( "pullAttackOwner" );
		spawnArgs.Delete( "pullAttackUntil" );
	}
	if ( spawnArgs.FindKey( "throwPilotUntil" ) && PilotThrown( ) ) {
		return;
	}
	const idVec3 triggerOrigin = GetPhysics( )->GetOrigin( );
	if ( spawnArgs.FindKey( "staffFall" ) && UpdateStaffFall( ) ) {
		idAnimatedEntity::Think( );
		TouchTriggersLerped( triggerOrigin );
		return;
	}
	if ( spawnArgs.FindKey( "staff_move" ) ) {
		StaffTrace( );
	}
	if ( health > 0 && spawnArgs.GetBool( "playerControlled" ) ) {
		idAnimatedEntity::Think( );
		// Direct control skips idAI::Think and the patrol holster logic.
		jkxNPC::UpdateWeaponPresentation( );
		TouchTriggersLerped( triggerOrigin );
		return;
	}
	if ( AcademyBehavior( ) && health > 0 && !aifl.dead && !aifl.scripted && !CinematicOwnsBehavior( ) &&
		 !IsFrozenSolid( ) && ( thinkFlags & TH_THINK ) && PilotMasterUpdate( ) ) {
		return;
	}
	// Academy checks door triggers even while cinematic actors hold their marks.
	// Q4 movement calls TouchTriggers only when the actor changes position.
	if ( gameLocal.inCinematic && cinematic && GetGameTitle( ) == jkx::GAME_JK3 && health > 0 && !IsHidden( ) &&
		 spawnArgs.GetBool( "passive" ) && move.moveCommand == MOVE_NONE ) {
		TouchTriggers( idDoor::Type );
	}
	if ( spawnArgs.FindKey( "charmUntil" ) && gameLocal.time > spawnArgs.GetInt( "charmUntil" ) ) {
		RestoreCharm( );
	}
	if ( !gameLocal.isMultiplayer &&
		 ( spawnArgs.FindKey( "charmUntil" ) || spawnArgs.FindKey( "scriptStanceSuspended" ) ) ) {
		// NPC_ApplyScriptFlags ignores walking and crouching while a
		// charmed NPC is moving. Leave both orders set for the next stop.
		const bool suspend = jkx::SuspendStanceSP( spawnArgs.GetInt( "charmUntil" ) > gameLocal.time, move.fl.moving );
		if ( suspend != spawnArgs.GetBool( "scriptStanceSuspended" ) ) {
			if ( suspend ) {
				spawnArgs.SetBool( "scriptStanceSuspended", true );
			} else {
				spawnArgs.Delete( "scriptStanceSuspended" );
			}
			if ( spawnArgs.GetBool( "script_walking" ) ) {
				move.fl.noRun = !suspend && !move.fl.noWalk;
			}
			if ( spawnArgs.GetBool( "script_crouched" ) && CrouchClip( false ) && CrouchClip( true ) ) {
				SetCombatPointCrouch( !suspend );
			}
		}
	}
	if ( enemy.ent && health > 0 && !aifl.scripted && !CinematicOwnsBehavior( ) && !gameLocal.isMultiplayer &&
		 !spawnArgs.GetBool( "locked_enemy" ) ) {
		TrackPursuit( );
	}
	marchHeld = false;
	if ( CanRecoverWeapon( ) ) {
		TouchDroppedWeapons( );
	}
	// UpdateGoal runs even while an inserted behavior owns the script thread.
	// Latch contact here so a moving target cannot undo it before the join.
	if ( !gameLocal.isMultiplayer && aifl.scripted && move.goalEntity && spawnArgs.GetBool( "navgoal_combat" ) ) {
		idEntity  &goal		 = *move.goalEntity.GetEntity( );
		const bool submitted = spawnArgs.GetInt( "navgoal_owner_id" ) == gameLocal.GetSpawnId( &goal );
		const bool named	 = AcademyBehavior( ) && !ScriptNavTag( goal );
		if ( ( submitted || named ) && ReachedGoal( goal ) ) {
			if ( submitted ) {
				spawnArgs.SetBool( "navgoal_arrived", true );
				if ( DebugActions( ) ) {
					gameLocal.Printf( "NPC_NAV_REACHED actor=%s goal=%s\n", GetName( ),
									  spawnArgs.GetString( "navgoal_task" ) );
				}
			}
			ClearMoveGoalSP( );
		} else if ( submitted && AcademyBehavior( ) && move.moveCommand == MOVE_TO_ENTITY &&
					move.moveType == MOVETYPE_ANIM &&
					( goal.spawnArgs.GetInt( "navgoal_half_width" ) == 16 || goal.spawnArgs.GetBool( "ref_tag" ) ) &&
					( move.moveDest - physicsObj.GetOrigin( ) ).ToVec2( ).LengthSqr( ) <= Square( 16.0f ) &&
					!NavGoalOverlapsAt( physicsObj, goal, move.moveDest ) ) {
			// AAS can push a tag away from the wall far enough to miss a narrow
			// SET_WIDTH hull. Finish on foot only where STEER::Reached can succeed.
			idVec3 landing;
			if ( DirectNavGoalDestination( goal, landing ) && NavGoalOverlapsAt( physicsObj, goal, landing ) ) {
				const idVec3 lastOrigin = move.lastMoveOrigin;
				const int	 lastTime	= move.lastMoveTime;
				StartMove( MOVE_TO_POSITION_DIRECT, landing, 0, &goal, NULL, move.range );
				move.lastMoveOrigin = lastOrigin;
				move.lastMoveTime	= lastTime;
			}
		}
	}
	if ( ForcedMarch( ) ) {
		if ( move.goalEntity && ( move.goalEntity != leader || aifl.scripted || enemy.ent ) ) {
			idPlayer *player = gameLocal.GetLocalPlayer( );
			marchHeld		 = !player || !UnderPlayerCrosshair( *player );
			if ( marchHeld ) {
				// A deliberate halt keeps its ICARUS goal pending across the SDK stall timeout.
				move.lastMoveTime = gameLocal.time;
			}
		}
		if ( marchHeld && !legsAnim.GetStateThread( ).CurrentStateIs( "Legs_MarchHold" ) ) {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_MarchHold", 4 );
		}
		if ( !aifl.action && !spawnArgs.GetBool( "force_fire" ) &&
			 !torsoAnim.GetStateThread( ).CurrentStateIs( "Torso_ForcedMarch" ) &&
			 HasAnim( ANIMCHANNEL_TORSO, "TORSO_SURRENDER_START" ) ) {
			SetAnimState( ANIMCHANNEL_TORSO, "Torso_ForcedMarch", 4 );
		}
	}
	if ( !aifl.dead && health > 0 && !aifl.scripted && ( !CinematicOwnsBehavior( ) || CinematicOrder( ) ) &&
		 WaitingForOrder( ) ) {
		// NPC_BSWait only updates facing. Keep native animation and physics running.
		if ( !( aifl.action && ( AdvanceFightOrder( ) || CinematicOrder( ) || ForcedMarch( ) ) ) &&
			 !stateThread.CurrentStateIs( "State_WaitOrder" ) ) {
			StopMove( MOVE_STATUS_DONE );
			SetState( "State_WaitOrder" );
		}
		idAI::Think( );
		return;
	}
	if ( team != AITEAM_MARINE ) {
		ThinkNPC( );
		return;
	}
	const idAngles before( lookAng.pitch, move.current_yaw, 0 );
	ThinkNPC( );
	jkx::RecordSightTurn( *this, before, idAngles( lookAng.pitch, move.current_yaw, 0 ) );
}

bool jkxNPC::DoDormantTests( ) {
	if ( health > 0 && !IsHidden( ) && !aifl.scripted && !CinematicOwnsBehavior( ) &&
		 spawnArgs.FindKey( "searchHome" ) &&
		 ( spawnArgs.GetBool( "temporarySearch" ) ||
		   !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_search" ) ) ) {
		return false;
	}
	return idAI::DoDormantTests( );
}

bool jkxNPC::AcademyBehavior( ) const {
	return jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3SP;
}

const char *jkxNPC::CrouchClip( bool moving, bool backward ) {
	const char *clip = moving ? ( backward ? "crouch_walk_backwards" : "crouch_walk" ) : "crouch_idle";
	const bool	academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( ( academy || GetGameTitle( ) == jkx::GAME_JK2 ) &&
		 animator.GetJointHandle( "lower_lumbar" ) != INVALID_JOINT &&
		 jkx::UseCrouchLibrary( academy, gameLocal.isMultiplayer, IsType( jkxJedi::Type ),
								!academy && HasAnim( ANIMCHANNEL_LEGS, clip ) ) ) {
		clip = jkx::HumanoidCrouchClip( gameLocal.isMultiplayer, moving, backward );
	}
	return HasAnim( ANIMCHANNEL_LEGS, clip ) ? clip : NULL;
}

const char *jkxNPC::ForwardGaitAlias( const char *clip ) {
	if ( !idStr::Cmp( clip, "walk" ) || !idStr::Cmp( clip, "BOTH_WALK1" ) || !idStr::Cmp( clip, "BOTH_WALK2" ) ||
		 !idStr::Cmp( clip, "BOTH_WALK_DUAL" ) || !idStr::Cmp( clip, "BOTH_WALK_STAFF" ) ) {
		return "walk";
	}
	if ( !idStr::Cmp( clip, "run" ) || !idStr::Cmp( clip, "BOTH_RUN1" ) || !idStr::Cmp( clip, "BOTH_RUN2" ) ||
		 !idStr::Cmp( clip, "BOTH_RUN_DUAL" ) || !idStr::Cmp( clip, "BOTH_RUN_STAFF" ) ) {
		return "run";
	}
	return NULL;
}

int jkxNPC::GaitBlendTime( int channel, const idAnim *next, int requested ) {
	if ( requested <= 0 || !next || ( gameLocal.isMultiplayer && GetGameTitle( ) != jkx::GAME_JK3 ) ||
		 GetGameTitle( ) == jkx::TITLE_UNSET || ( channel != ANIMCHANNEL_LEGS && channel != ANIMCHANNEL_TORSO ) ) {
		return requested;
	}
	const char *from	 = animator.CurrentAnim( channel )->AnimFullName( );
	const char *to		 = next->FullName( );
	const bool	reverse	 = !gameLocal.isMultiplayer && AcademyBehavior( ) && next->IsAuthoredReverse( ) &&
						   jkx::BackwardSaberGaitJK3SP( to );
	const bool	leaving	 = ForwardGaitAlias( from ) != NULL;
	const bool	entering = ForwardGaitAlias( to ) != NULL;
	const bool	fromIdle = !idStr::Cmp( from, "idle" ) || !idStr::Cmpn( from, "BOTH_STAND", 10 );
	const bool	toIdle	 = !idStr::Cmp( to, "idle" ) || !idStr::Cmpn( to, "BOTH_STAND", 10 );
	// Both SP PM_SetAnim defaults are in milliseconds. Preserve explicit
	// cuts and combat, cinematic and pain transitions.
	if ( reverse || ( entering && ( fromIdle || leaving ) ) || ( leaving && toIdle ) ) {
		if ( gameLocal.isMultiplayer ) {
			return jkx::BodyBlendMP( from, to, true, gameLocal.isServer, cvarSystem->GetCVarBool( "cg_animBlend" ) );
		}
		return jkx::CampaignGaitBlend( AcademyBehavior( ), next->IsAuthoredReverse( ), requested );
	}
	return requested;
}

// Academy PM_SetAnimFinal scales the visible stride, never the navigation command.
static idCVar g_noFootSlide( "g_noFootSlide", "1", CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT,
							 "Scale Academy campaign NPC gait playback to movement speed" );

void jkxNPC::UpdateGait( idVec3 &delta ) {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		UpdateGaitJK3MP( delta );
		if ( arenaSaberMoves.get( ) && health > 0 && !aifl.scripted && ( jediCommandJK3MP || move.fl.moving ) ) {
			const bool	backward = jediForwardJK3MP < 0 && move.fl.idealRunning && physicsObj.OnGround( );
			const float scale	 = jkx::JediSpeedScaleJK3MP(
				backward, spawnArgs.GetBool( "force_grip" ), spawnArgs.GetBool( "force_speed" ),
				spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time, spawnArgs.GetBool( "force_rage" ),
				spawnArgs.GetInt( "forceRageRecoveryTime" ) > gameLocal.time );
			delta.x *= scale;
			delta.y *= scale;
		}
		return;
	}
	const bool academy = AcademyBehavior( );
	const bool jedi	   = IsType( jkxJedi::Type );
	const idAnimBlend *body	   = animator.CurrentAnim( ANIMCHANNEL_ALL );
	if ( academy && body->AnimNum( ) ) {
		// PM_SetAnimFinal also calibrates rigs without a separate lumbar
		// channel. Their travel is supplied by the beast or mine command,
		// independently of the animated origin and foot-event clock.
		if ( health > 0 && move.fl.allowAnimMove && !aifl.scripted && !CinematicOwnsBehavior( ) &&
			 ( move.fl.moving || spawnArgs.GetInt( "beastBackStep" ) > gameLocal.time ) && body->GetCycleCount( ) < 0 &&
			 body->Anim( ) && body->Anim( )->TotalMovementDelta( ) == vec3_zero &&
			 ( jkx::ForceClass( *this, "rancor" ) || jkx::ForceClass( *this, "minemonster" ) ) ) {
			const char *clip	= body->AnimFullName( );
			const bool	walking = jkx::WalkingAnim( clip, jkx::gameVariant_t::JK3SP );
			if ( walking || jkx::RunningAnim( clip, jkx::gameVariant_t::JK3SP ) ) {
				SetCampaignGaitRate( *this, animator, physicsObj, true, walking, false, ANIMCHANNEL_ALL );
			}
		}
		return;
	}
	if ( ( !academy && ( !jedi || gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) ) ||
		 !move.fl.allowAnimMove || !move.fl.moving || health <= 0 || body->AnimNum( ) ||
		 animator.GetJointHandle( "lower_lumbar" ) == INVALID_JOINT ) {
		return;
	}
	idAnimBlend	 *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const idAnim *gait = legs->Anim( );
	if ( !gait ) {
		return;
	}
	const char *clip	 = legs->AnimFullName( );
	const char *alias	 = ForwardGaitAlias( clip );
	const auto	variant	 = jkx::GameVariant( GetGameTitle( ), false );
	const bool	walking	 = alias ? !idStr::Cmp( alias, "walk" ) : jkx::WalkingAnim( clip, variant );
	const bool	crouched = !idStr::Cmp( clip, "BOTH_CROUCH1WALK" ) || !idStr::Cmp( clip, "BOTH_CROUCH1WALKBACK" );
	if ( alias ) {
		const idAnim *travel = jedi ? animator.GetAnim( animator.GetAnim( alias ) ) : gait;
		if ( !travel || travel->Length( ) <= 0 || travel->TotalMovementDelta( ).x <= 0.0f ) {
			return;
		}
		// The converter authors linear travel in units per cycle. Keep the movement
		// clock independent of the visible stride, including at a blocked wall.
		delta = travel->TotalMovementDelta( ) * ( float( gameLocal.msec ) / travel->Length( ) );
	} else if ( !( walking || crouched || jkx::RunningAnim( clip, variant ) ) || legs->GetEndTime( ) >= 0 ||
				gait->TotalMovementDelta( ) != vec3_zero ) {
		// Only in-place loops can change rate without feeding it back into travel.
		return;
	}

	SetCampaignGaitRate( *this, animator, physicsObj, academy, walking, crouched );
}

static void SetCampaignGaitRate( jkxNPC &actor, idAnimator &rig, const idPhysics_Monster &physics, bool academy,
								 bool walking, bool crouched, int channel ) {
	idAnimBlend	 *legs		   = rig.CurrentAnim( channel );
	const idAnim *gait		   = legs->Anim( );
	const float	  timeScaleMod = jkx::GetTimeScaleMod( actor );
	float		  rate		   = gait->GetPlaybackRate( ) * rig.PlaybackRateScale( ) * timeScaleMod;
	// PM_SetAnimFinal excludes negative frameLerp. The converter already
	// reversed the frames, so the MD5 rate alone loses this distinction.
	if ( academy && g_noFootSlide.GetInteger( ) && !gait->IsAuthoredReverse( ) ) {
		// PM_SetAnimFinal excludes rigs without calibrated foot-travel speeds.
		static const char *const excluded[] = { "howler",	"wampa", "gonk", "mouse", "probe",
												"protocol", "r2d2",	 "r5d2", "seeker" };
		for ( const char *kind : excluded ) {
			if ( jkx::ForceClass( actor, kind ) ) {
				return;
			}
		}
		const int	style = actor.IsType( jkxJedi::Type ) ? static_cast<jkxJedi &>( actor ).LocomotionStyle( ) : 0;
		const float moveSpeedOfAnim = jkx::GaitSpeedOfAnimJK3SP( crouched, jkx::ForceClass( actor, "hazard_trooper" ),
																 jkx::ForceClass( actor, "rancor" ), walking, style );
		// PmoveSingle measures actual displacement. Sample the last completed
		// Q4 physics step here, before submitting the next movement request.
		const float resultSpeed = ResultSpeedSP( physics );
		const float baseSpeed	= gait->MD5Anim( 0 )->FrameRate( ) / 20.0f;
		rate					= jkx::GaitRateJK3SP( baseSpeed, timeScaleMod, resultSpeed, moveSpeedOfAnim );
	}
	idAnimBlend *torso = rig.CurrentAnim( ANIMCHANNEL_TORSO );
	if ( channel == ANIMCHANNEL_LEGS &&
		 jkx::SharesGaitRate( torso->AnimNum( ) == legs->AnimNum( ), torso->GetEndTime( ) < 0,
							  torso->GetStartTime( ) == legs->GetStartTime( ),
							  torso->AnimTime( gameLocal.time ) == legs->AnimTime( gameLocal.time ) ) ) {
		torso->SetPlaybackRate( gameLocal.time, rate );
	}
	legs->SetPlaybackRate( gameLocal.time, rate );
}

// In Academy losing the leader ends the follow order. Outcast keeps
// the authored state underneath the temporary stand-guard behavior.
void jkxNPC::FollowLeaderUpdateLeaderJK3( ) {
	const bool following = !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_follow_leader" );
	if ( !jkx::ReleaseLeaderJK3( following, leader.GetEntity( ) != NULL, leader ? leader->health : 0 ) ) {
		return;
	}
	if ( leader && move.goalEntity == leader ) {
		StopMove( MOVE_STATUS_DONE );
	}
	SetLeader( NULL );
	spawnArgs.Set( "behavior", "bs_default" );
	StandGuardWithoutLeader( );
}

void jkxNPC::StandGuardWithoutLeader( ) {
	spawnArgs.SetBool( "temporaryStandGuard", true );
	if ( !enemy.ent && !combat.fl.ignoreEnemies && jkx::GuardScan( gameLocal.random.RandomFloat( ) ) ) {
		const int				 side	= EnemySideSP( *this );
		const jkx::guardSearch_t search = jkx::GuardSearch( side == -1, side == AITEAM_NEUTRAL, side == AITEAM_MARINE );
		if ( search != jkx::guardSearch_t::None ) {
			if ( idEntity *opponent = NearestVisibleEnemy( false, search == jkx::guardSearch_t::PlayerFirst ) ) {
				SetEnemy( opponent );
			}
		}
	}
	// Damage can supply an opponent before the guard gets a scan.
	if ( enemy.ent ) {
		spawnArgs.Delete( "temporaryStandGuard" );
		if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_stand_guard" ) ) {
			spawnArgs.Set( "behavior", "bs_stand_and_shoot" );
		}
	}
}

void jkxNPC::UpdatePatrolOrder( ) {
	// NPC_BSST_Attack returns allied infantry to the walking patrol on
	// losing the opponent. Leave an existing movement goal in charge.
	if ( jkx::PatrolDue( gameLocal.time, spawnArgs.GetInt( "enemyCheckDebounceTime" ) ) ) {
		spawnArgs.SetInt( "enemyCheckDebounceTime",
						  jkx::PatrolDeadline( gameLocal.time, spawnArgs.GetFloat( "vigilance", "0.1" ) ) );
		idEntity *target = !enemy.ent && !combat.fl.ignoreEnemies ? NearestVisibleEnemy( ) : NULL;
		if ( enemy.ent || ( target && SetEnemy( target ) ) ) {
			spawnArgs.Set( "behavior", "bs_hunt_and_kill" );
			return;
		}
	}
	spawnArgs.Delete( "investigateSoundDebounceTime" );
	if ( move.fl.moving && !move.fl.noWalk ) {
		move.fl.idealRunning = false;
	}
}

bool jkxNPC::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) {
	if ( health > 0 && !gameLocal.isClient && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "seeker" ) &&
		 ( !gameLocal.isMultiplayer || GetGameTitle( ) == jkx::GAME_JK3 ) ) {
		SeekerPain( );
		if ( health <= 0 ) {
			return false;
		}
	}
	return idAI::Pain( inflictor, attacker, damage, direction, location );
}

bool jkxNPC::SeekerMoveSP( ) {
	if ( idStr::Icmp( spawnArgs.GetString( "npc_class" ), "seeker" ) || health <= 0 || IsHidden( ) || aifl.scripted ||
		 !jkx::SeekerOrderSP( AcademyBehavior( ), spawnArgs.GetString( "behavior" ) ) || CinematicOwnsBehavior( ) ||
		 !CanMove( ) || move.moveCommand == MOVE_SLIDE_TO_POSITION || move.fl.moving ) {
		return false;
	}
	physicsObj.SetLinearVelocity( physicsObj.GetLinearVelocity( ) + move.addVelocity );
	move.addVelocity.Zero( );
	return true;
}

void jkxNPC::ThinkNPC( ) {
	if ( !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "seeker" ) && !aifl.scripted && !aifl.dead &&
		 jkx::SeekerOrderSP( AcademyBehavior( ), spawnArgs.GetString( "behavior" ), spawnArgs.GetBool( "passive" ) ) &&
		 !IsFrozenSolid( ) && ( thinkFlags & TH_THINK ) ) {
		SeekerThink( );
		idAI::Think( );
		return;
	}
	const bool canDecide = team == AITEAM_MARINE && !aifl.scripted && !aifl.dead && !CinematicOwnsBehavior( ) &&
						   !IsFrozenSolid( ) && ( thinkFlags & TH_THINK );
	if ( canDecide && AcademyBehavior( ) && !spawnArgs.GetBool( "temporarySearch" ) ) {
		FollowLeaderUpdateLeaderJK3( );
	} else if ( canDecide && !leader && !enemy.ent &&
				!idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_follow_leader" ) &&
				!spawnArgs.GetBool( "temporaryStandGuard" ) && !spawnArgs.GetBool( "temporarySearch" ) ) {
		StandGuardWithoutLeader( );
	}
	// Both SP versions of NPC_BSDefault validate the current enemy even
	// when acquisition is disabled. SVF_IGNORE_ENEMIES clears that enemy
	// in NPC_CheckEnemy, independently of the animation timers.
	if ( canDecide && !gameLocal.isMultiplayer && combat.fl.ignoreEnemies && enemy.ent && UsesDefaultBehavior( ) ) {
		ClearEnemy( );
	}
	if ( canDecide && UsesDefaultBehavior( ) && !leader && !ForcedMarch( ) && enemy.ent &&
		 ( enemy.ent->health <= 0 || enemy.ent->fl.notarget ) &&
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_NONE ) {
		ClearEnemy( enemy.ent->health <= 0 );
		if ( !spawnArgs.GetBool( "temporarySearch" ) && !enemy.ent && !CheckEnemySP( ) ) {
			spawnArgs.Set( "behavior", "bs_patrol" );
		}
	}
	if ( canDecide && !spawnArgs.GetBool( "temporarySearch" ) &&
		 !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_patrol" ) ) {
		UpdatePatrolOrder( );
	} else if ( canDecide && ( FollowingLeader( ) || DefaultLeaderIdle( ) ) ) {
		if ( !AcademyBehavior( ) || !FollowLeaderBlocked( ) ) {
			FollowLeaderUpdateEnemy( );
		}
	} else if ( canDecide && UsesDefaultBehavior( ) &&
				jkx::DefaultScanDue( gameLocal.time, enemy.checkTime, enemy.ent.GetEntity( ) != NULL,
									 combat.fl.ignoreEnemies ) ) {
		CheckForEnemy( true, false );
	}
	UpdateFollowerAim( );
	idAI::Think( );
	if ( AcademyBehavior( ) ) {
		UpdateBlockedNavigationJK3( );
	} else if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 && !aifl.dead &&
				*spawnArgs.GetString( "blocked_function" ) ) {
		// JK2 NPC_Blocked offers an actor obstruction to BSET_BLOCKED before speech.
		idEntity *blocker = move.fl.blocked ? move.obstacle.GetEntity( ) : NULL;
		const int contact = blocker && blocker->IsType( idActor::Type ) ? gameLocal.GetSpawnId( blocker ) : 0;
		if ( !contact ) {
			spawnArgs.Delete( "scriptBlockedBy" );
		} else if ( contact != spawnArgs.GetInt( "scriptBlockedBy" ) &&
					gameLocal.time >= spawnArgs.GetInt( "blockedSpeechDebounceTime" ) ) {
			spawnArgs.SetInt( "scriptBlockedBy", contact );
			ActivateBehaviorSlot( "blocked_function" );
		}
	}
}

void jkxNPC::FollowLeaderUpdateEnemy( ) {
	const idEntity *opponent = enemy.ent;
	if ( opponent && ( opponent->health <= 0 || opponent->fl.notarget ) ) {
		ClearEnemy( opponent->health <= 0 );
		if ( spawnArgs.GetInt( "enemyCheckDebounceTime" ) > gameLocal.time + 1000 ) {
			spawnArgs.SetInt( "enemyCheckDebounceTime",
							  gameLocal.time + 1000 + jk2::RandomInteger( gameLocal.random, 1001 ) );
		}
	} else if ( gameLocal.time - enemy.checkTime >= 100 &&
				( !opponent || ( gameLocal.time > spawnArgs.GetInt( "enemyCheckDebounceTime" ) &&
								 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_NONE ) ) ) {
		CheckForEnemy( true, opponent != NULL );
	}
}

const idEventDef		AI_HoldAnim( "jkxHoldAnim", NULL, 'd' );
const idEventDef		AI_HoldUpperAnim( "jkxHoldUpperAnim", NULL, 'd' );
const idEventDef		AI_PlayUpperAnim( "jkxPlayUpperAnim", "s", 'd' );
const idEventDef		AI_PlayLowerAnim( "jkxPlayLowerAnim", "s", 'd' );
static const idEventDef AI_ScepterBeam( "jkxScepterBeam" );
extern const idEventDef AI_AnimFirePrimary( "jkxAnimFirePrimary" );
extern const idEventDef AI_AnimFireAlternate( "jkxAnimFireAlternate" );
const idEventDef		AI_PlayBodyAnim( "playBodyAnim", "s", 'd' );
const idEventDef		AI_LookTarget( "jkxLookTarget", "s", 'd' );
const idEventDef		AI_SetNamedEnemy( "setNamedEnemy", "s", 'd' );
const idEventDef		AI_ViewTarget( "jkxViewTarget", "s", 'd' );
static const idEventDef AI_CaptureGoal( "setCaptureGoal", "s", 'd' );
static const idEventDef AI_WatchTarget( "jkxWatchTarget", "s", 'd' );
static const idEventDef AI_SetNamedLeader( "setNamedLeader", "s", 'd' );

extern const idEventDef AI_ScriptedE11Shot;
extern const idEventDef AI_CombatE11Shot;
extern const idEventDef AI_WeaponChargeFire;
extern const idEventDef AI_MeleeContact;

CLASS_DECLARATION( idAI, jkxNPC )
EVENT( EV_NPCBeginJK3MP, jkxNPC::Event_BeginJK3MP )
EVENT( EV_Activate, jkxNPC::Event_UseNPC )
EVENT( AI_CheckRemoval, jkxNPC::Event_CheckRemoval )
EVENT( AI_Attack, jkxNPC::Event_Attack )
EVENT( AI_ScriptedE11Shot, jkxNPC::Event_ScriptedE11Shot )
EVENT( AI_CombatE11Shot, jkxNPC::Event_CombatE11Shot )
EVENT( AI_WeaponChargeFire, jkxNPC::Event_WeaponChargeFire )
EVENT( AI_MeleeContact, jkxNPC::Event_MeleeContact )
EVENT( AI_StartNavGoal, jkxNPC::Event_StartNavGoal )
EVENT( AI_SetActor, jkxNPC::Event_SetActor )
EVENT( AI_LookTarget, jkxNPC::Event_LookTarget )
EVENT( AI_SetNamedEnemy, jkxNPC::Event_SetNamedEnemy )
EVENT( EV_StartNamedRoff, jkxNPC::Event_StartPropRoff )
EVENT( AI_FacingDone, jkxNPC::Event_FacingDone )
EVENT( AI_ViewTarget, jkxNPC::Event_ViewTarget )
EVENT( AI_CaptureGoal, jkxNPC::Event_CaptureGoal )
EVENT( AI_WatchTarget, jkxNPC::Event_WatchTarget )
EVENT( AI_SetNamedLeader, jkxNPC::Event_SetNamedLeader )
EVENT( AI_ScepterBeam, jkxNPC::Event_ScepterBeam )
EVENT( AI_AnimFirePrimary, jkxNPC::Event_AnimFirePrimary )
EVENT( AI_AnimFireAlternate, jkxNPC::Event_AnimFireAlternate )
EVENT( AI_PlayBodyAnim, jkxNPC::Event_PlayBodyAnim )
EVENT( AI_PlayUpperAnim, jkxNPC::Event_PlayUpperAnim )
EVENT( AI_PlayLowerAnim, jkxNPC::Event_PlayLowerAnim )
EVENT( AI_HoldAnim, jkxNPC::Event_HoldAnim )
EVENT( AI_HoldUpperAnim, jkxNPC::Event_HoldUpperAnim )
EVENT( AI_NavGoalStatus, jkxNPC::Event_NavGoalStatus )
END_CLASS

static idCVar g_AIsurrender( "g_AIsurrender", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
							 "Allow isolated NPCs to surrender" );

static bool SurrenderFOV( idActor &observer, idActor &subject, float yaw ) {
	idVec3 eyes;
	idMat3 axis;
	observer.GetViewPos( eyes, axis );
	return jk2::ActorInFOV( observer, subject, axis[ 0 ], yaw, 30.0f );
}

bool jkxNPC::TrySurrender( ) {
	const bool	academy	 = AcademyBehavior( );
	const char *kind	 = spawnArgs.GetString( "npc_class" );
	const bool	civilian = !idStr::Icmp( kind, "jawa" ) || !idStr::Icmp( kind, "ugnaught" );
	if ( !jkx::SurrenderEnabled( g_AIsurrender.GetBool( ), academy, civilian ) || aifl.action ||
		 !physicsObj.HasGroundContacts( ) || spawnArgs.GetInt( "navgoal_riding_goal" ) || !enemy.ent ||
		 !enemy.ent->IsType( idActor::Type ) || jk2::CurrentSquadSize( *this ) != 1 ||
		 jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return false;
	}
	idActor	  &other	   = *static_cast<idActor *>( enemy.ent.GetEntity( ) );
	idPlayer  *player	   = gameLocal.GetLocalPlayer( );
	const bool playerEnemy = &other == player;
	if ( !player ||
		 ( playerEnemy ? player->spawnArgs.GetInt( "opponentSpawnId" ) != gameLocal.GetSpawnId( this )
					   : ( !other.IsType( idAI::Type ) || static_cast<idAI &>( other ).GetEnemy( ) != this ) ) ) {
		return false;
	}
	const jkx::weapon_t threat	 = jkxWeaponFire::Equipped( other );
	const char		   *opponent = other.spawnArgs.GetString( "npc_class" );
	const bool			beast	 = !idStr::Icmp( opponent, "rancor" ) || !idStr::Icmp( opponent, "wampa" );
	if ( ( academy && !beast && threat == jkx::weapon_t::WP_MELEE ) || threat == jkx::weapon_t::WP_NONE ||
		 other.health <= 20 || other.GetPainDebounceTime( ) >= gameLocal.time - 3000 ||
		 other.spawnArgs.GetInt( "saberDefenseDebounce" ) >= gameLocal.time - 1000 ) {
		return false;
	}
	const bool			targeted = UnderPlayerCrosshair( *player );
	const jkx::weapon_t weapon	 = jkxWeaponFire::Equipped( *this );
	// NPC.cpp dispatches grenadiers and scoped disruptor users before surrender.
	if ( ( academy && ( weapon == jkx::weapon_t::WP_CONCUSSION || weapon == jkx::weapon_t::WP_MELEE ) ) ||
		 weapon == jkx::weapon_t::WP_THERMAL ||
		 ( weapon == jkx::weapon_t::WP_DISRUPTOR && UsesAlternateFire( "disruptor" ) ) ) {
		return false;
	}
	const float playerDistance = ( physicsObj.GetOrigin( ) - player->GetPhysics( )->GetOrigin( ) ).LengthSqr( );
	const bool	playerInPVS	   = SharesPVS( *player );
	if ( !jk2::CanYieldWeapon( weapon, health, spawnArgs.GetInt( "health" ),
							   targeted && GetPainDebounceTime( ) > gameLocal.time, SurrenderFOV( *this, *player, 60 ),
							   playerDistance, playerInPVS ) ) {
		return false;
	}
	const float distance = ( physicsObj.GetOrigin( ) - other.GetPhysics( )->GetOrigin( ) ).LengthSqr( );
	return jk2::SurrenderToOpponent( 1, weapon != jkx::weapon_t::WP_NONE, playerEnemy, jkx::HasActiveSaber( other ),
									 jk2::CurrentSquadSize( other ), targeted, threat == jkx::weapon_t::WP_SABER,
									 SurrenderFOV( other, *this, playerEnemy ? 60.0f : 30.0f ), distance,
									 playerEnemy ? playerInPVS : SharesPVS( other ) ) &&
		   Surrender( );
}

bool jkxNPC::CanSurrenderJK3( ) const {
	static const char *const excluded[] = {
		"atst",			 "claw",		  "desann",			"fish",			  "flier2", "galak",		"glider",
		"gonk",			 "howler",		  "rancor",			"sand_creature",  "wampa",	"interrogator", "jan",
		"jedi",			 "kyle",		  "lando",			"lizard",		  "luke",	"mark1",		"mark2",
		"galakmech",	 "minemonster",	  "monmotha",		"morgankatarn",	  "mouse",	"murjj",		"probe",
		"protocol",		 "r2d2",		  "r5d2",			"reborn",		  "reelo",	"remote",		"seeker",
		"sentry",		 "shadowtrooper", "swamp",			"tavion",		  "alora",	"tusken",		"bobafett",
		"rockettrooper", "saber_droid",	  "assassin_droid", "hazard_trooper", "player", "vehicle" };
	const char *kind = spawnArgs.GetString( "npc_class" );
	for ( const char *name : excluded ) {
		if ( !idStr::Icmp( kind, name ) ) {
			return false;
		}
	}
	return jkx::SurrenderRoleJK3( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER,
								  spawnArgs.GetBool( "boss_character" ), spawnArgs.GetBool( "subboss_character" ),
								  spawnArgs.GetBool( "rosh_dark" ), spawnArgs.GetBool( "heal_rosh" ) );
}

bool jkxNPC::CheckSurrender( ) {
	return AcademyBehavior( ) && spawnArgs.GetBool( "weapon_none" ) && TrySurrender( );
}

void jkxNPC::JawaFleeSoundJK3( ) {
	if ( gameLocal.isMultiplayer || !AcademyBehavior( ) || !jkx::ForceClass( *this, "jawa" ) ) {
		return;
	}
	// NPC_StartFlee and a successful replacement escape point each
	// draw once, even during the two-second voice cooldown.
	const int now = gameLocal.time;
	if ( !jkx::JawaFleeCueJK3( jk2::RandomInteger( gameLocal.random, 4 ), now,
							   spawnArgs.GetInt( "blockedSpeechDebounceTime" ),
							   spawnArgs.GetInt( "voiceTaskUntil" ) ) ) {
		return;
	}
	if ( *spawnArgs.GetString( "snd_jawa_flee" ) ) {
		StartSound( "snd_jawa_flee", SND_CHANNEL_VOICE, 0, false, NULL );
	}
	spawnArgs.SetInt( "blockedSpeechDebounceTime", now + 2000 );
}

void jkxNPC::UpdateFleeOrder( ) {
	if ( gameLocal.time < spawnArgs.GetInt( "nextFleeThink" ) ) {
		return;
	}
	spawnArgs.SetInt( "nextFleeThink", gameLocal.time + 100 );
	if ( AcademyBehavior( ) ) {
		UpdateFleeJK3( );
		return;
	}
	if ( DebugActions( ) && spawnArgs.GetBool( "fleeReverseYaw" ) ) {
		gameLocal.Printf( "NPC_FLEE_FACING actor=%s path=%.1f desired=%.1f actual=%.1f\n", GetName( ),
						  ( move.seekPos - physicsObj.GetOrigin( ) ).ToYaw( ), move.ideal_yaw, move.current_yaw );
	}
	spawnArgs.Delete( "fleeReverseYaw" );
	const int node = jk2::NearestWaypoint( *this, spawnArgs.GetInt( "fleeWaypoint", "-1" ) );
	spawnArgs.SetInt( "fleeWaypoint", node );
	const int  edge = jk2::FleeWaypointEdge( node, physicsObj.GetOrigin( ), spawnArgs.GetVector( "investigateGoal" ) );
	idVec3	   goal;
	const bool reverse = !jk2::WaypointPosition( edge, goal );
	if ( reverse ) {
		idEntityPtr<idEntity> previous;
		previous.SetSpawnId( spawnArgs.GetInt( "fleeGoalEntity" ) );
		goal = previous.GetEntity( ) ? previous.GetEntity( )->GetPhysics( )->GetOrigin( )
									 : spawnArgs.GetVector( "fleeGoal" );
	} else {
		spawnArgs.Delete( "fleeGoalEntity" );
		spawnArgs.SetVector( "fleeGoal", goal );
	}
	const bool moving = MoveTo( goal );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "NPC_FLEE actor=%s node=%d edge=%d moving=%d\n", GetName( ), node, edge, moving );
	}
	if ( spawnArgs.GetBool( "weapon_none" ) && ( !moving || reverse ) ) {
		Surrender( );
		return;
	}
	if ( !moving ) {
		// Retail drives forward even if navigation fails. Keep native hull collision active.
		const idVec3 origin		 = physicsObj.GetOrigin( );
		const idVec3 destination = reverse ? origin + ( origin - goal ) : goal;
		StartMove( MOVE_TO_POSITION_DIRECT, destination, 0, NULL, NULL, 0 );
		TurnToward( destination );
	} else if ( reverse && move.fl.moving ) {
		spawnArgs.SetBool( "fleeReverseYaw", true );
	}
}

bool jkxNPC::Surrender( ) {
	const bool academy = AcademyBehavior( );
	if ( academy && !CanSurrenderJK3( ) ) {
		return false;
	}
	if ( aifl.action || !physicsObj.HasGroundContacts( ) || !GetAnim( ANIMCHANNEL_TORSO, "TORSO_SURRENDER_START" ) ||
		 jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return false;
	}
	if ( !spawnArgs.GetBool( "weapon_none" ) ) {
		const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
		// NPC_Surrender calls WP_DropWeapon without an override velocity.
		if ( weapon != jkx::weapon_t::WP_NONE && weapon != jkx::weapon_t::WP_MELEE &&
			 weapon != jkx::weapon_t::WP_SABER ) {
			jkx::TossClientItems( *this, NULL, jkx::HL_NONE, "" );
			Disarm( );
		}
		spawnArgs.Delete( "e11_drop" );
		spawnArgs.Delete( "def_dropsItemE11" );
	}
	if ( spawnArgs.GetInt( "surrenderTime" ) < gameLocal.time - 5000 ) {
		PlayCombatVoice( "pushed" );
	}
	StopMove( MOVE_STATUS_DONE );
	if ( !academy || gameLocal.time >= spawnArgs.GetInt( "surrenderTime" ) ) {
		spawnArgs.SetInt( "surrenderTime", gameLocal.time + 1000 + ( academy ? DecisionDelay( 3000, 8000 ) : 0 ) );
	}
	if ( !torsoAnim.GetStateThread( ).CurrentStateIs( "Torso_Surrender" ) ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Surrender", 0 );
	}
	TurnToward( enemy.lastKnownPosition );
	return true;
}

// NPC_Surrender holds the last torso frame for the rest of its one-second timer.
stateResult_t jkxNPC::State_Torso_Surrender( const stateParms_t &parms ) {
	if ( !parms.stage ) {
		const int clip = GetAnim( ANIMCHANNEL_TORSO, "TORSO_SURRENDER_START" );
		torsoAnim.PlayAnim( clip );
		return SRESULT_STAGE( 1 );
	}
	if ( gameLocal.time < spawnArgs.GetInt( "surrenderTime" ) && enemy.ent && health > 0 && !aifl.scripted &&
		 spawnArgs.GetBool( "weapon_none" ) ) {
		return SRESULT_WAIT;
	}
	SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
	return SRESULT_DONE_WAIT;
}

CLASS_STATES_DECLARATION( jkxNPC )
STATE( "GuardPose", jkxNPC::State_HeldPose )
STATE( "Legs_Pain", jkxNPC::State_Legs_Pain )
STATE( "JumpAnim", jkxNPC::State_HeldPose )
STATE( "StaffFall", jkxNPC::State_HeldPose )
STATE( "StaffAnim", jkxNPC::State_HeldPose )
STATE( "Legs_MarchHold", jkxNPC::State_Legs_MarchHold )
STATE( "Torso_ForcedMarch", jkxNPC::State_Torso_ForcedMarch )
STATE( "State_Combat", jkxNPC::State_DefaultCombat )
STATE( "State_WaitOrder", jkxNPC::State_WaitOrder )
STATE( "State_PilotApproach", jkxNPC::State_PilotApproach )
STATE( "Torso_Surrender", jkxNPC::State_Torso_Surrender )
END_CLASS_STATES

// NPC_BSCivilian_Default precedes the default behavior switch. The
// escape is temporary but remains active while the civilian has no weapon.
bool jkxNPC::CivilianDefaultJK3( ) {
	if ( !AcademyBehavior( ) || ActorSideSP( *this ) != AITEAM_NEUTRAL ||
		 ( !jkx::ForceClass( *this, "jawa" ) && !jkx::ForceClass( *this, "ugnaught" ) ) || aifl.scripted ||
		 ForcedMarch( ) || CinematicOwnsBehavior( ) ) {
		return false;
	}
	if ( move.fl.moving && !idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), "BOTH_COWER1" ) ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 0 );
		animator.Clear( ANIMCHANNEL_LEGS, gameLocal.time, 0 );
	}
	if ( !enemy.ent || enemy.ent->health <= 0 || jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_NONE ) {
		if ( spawnArgs.FindKey( "civilianFlee" ) ) {
			spawnArgs.Delete( "civilianFlee" );
			ReleaseCombatPoint( );
		}
		return false;
	}
	const int	now		 = gameLocal.time;
	const char *behavior = spawnArgs.GetString( "behavior" );
	const bool	hunt	 = !idStr::Icmp( behavior, "bs_hunt_and_kill" );
	const bool	pending	 = spawnArgs.GetInt( "navgoal_riding_goal" ) != 0;
	if ( now < spawnArgs.GetInt( "nextCivilianThink" ) ) {
		return ( !hunt && !pending ) || spawnArgs.GetInt( "surrenderTime" ) > now;
	}
	spawnArgs.SetInt( "nextCivilianThink", now + 100 );
	if ( TrySurrender( ) || spawnArgs.GetInt( "surrenderTime" ) > now ) {
		return true;
	}
	if ( hunt || pending ) {
		return false;
	}
	EnsureOrderLocomotion( );
	const bool			  fleeing = spawnArgs.GetBool( "civilianFlee" ) || !idStr::Icmp( behavior, "bs_flee" );
	idEntityPtr<idEntity> goal;
	goal.SetSpawnId( spawnArgs.GetInt( "fleeGoalEntity" ) );
	// With no cover, NPC_StartFlee supplies a zero-radius move goal so
	// the next tick can still evade and search for another escape point.
	const bool hasGoal = goal.GetEntity( ) || spawnArgs.GetBool( "fleeOnWaypoints" );
	const bool reached = fleeing && hasGoal && !UpdateWeaponGoal( ) && UpdateFleeJK3( );
	if ( !enemy.ent ||
		 !jkx::CivilianRestartJK3(
			 fleeing, hasGoal, reached,
			 ( enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( ) ) ||
		 spawnArgs.GetBool( "no_flee" ) || ActivateBehaviorSlot( "fleescript" ) ) {
		return true;
	}
	JawaFleeSoundJK3( );
	ReleaseCombatPoint( );
	const idVec3 danger = enemy.ent->GetPhysics( )->GetOrigin( );
	const bool	 cover	= MoveToRetreatPoint( false, &danger, true );
	spawnArgs.SetBool( "civilianFlee", true );
	spawnArgs.SetBool( "fleeOnWaypoints", !cover );
	spawnArgs.SetInt( "fleeGoalEntity", cover ? spawnArgs.GetInt( "cp_point" ) : 0 );
	spawnArgs.SetVector( "investigateGoal", danger );
	spawnArgs.SetInt( "attackDelay", now + DecisionDelay( 500, 2500 ) );
	spawnArgs.SetInt( "flee", now + DecisionDelay( 5000, 10000 ) );
	spawnArgs.SetInt( "panic", now + DecisionDelay( 1000, 4000 ) );
	spawnArgs.SetInt( "duck", now );
	spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::RETREAT ) );
	return true;
}

stateResult_t jkxNPC::State_DefaultCombat( const stateParms_t &parms ) {
	if ( parms.stage && CivilianDefaultJK3( ) ) {
		return SRESULT_WAIT;
	}
	if ( parms.stage && AcademyBehavior( ) && UsesDefaultBehavior( ) && !aifl.scripted && !ForcedMarch( ) &&
		 !CinematicOwnsBehavior( ) && spawnArgs.GetBool( "weapon_none" ) && CheckSurrender( ) ) {
		return SRESULT_WAIT;
	}
	if ( parms.stage &&
		 ( spawnArgs.GetBool( "temporaryStandGuard" ) ||
		   idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_follow_leader" ) ) &&
		 UpdateWeaponGoal( ) ) {
		return SRESULT_WAIT;
	}
	if ( parms.stage && team == AITEAM_MARINE && UsesDefaultBehavior( ) && !aifl.scripted &&
		 !CinematicOwnsBehavior( ) && !ForcedMarch( ) && enemy.ent && enemy.ent->health > 0 &&
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_NONE ) {
		if ( leader && move.goalEntity == leader ) {
			StopMove( MOVE_STATUS_DONE );
		}
		UpdateInfantryCombat( );
		return SRESULT_WAIT;
	}
	return idAI::State_Combat( parms );
}

stateResult_t jkxNPC::State_WaitOrder( const stateParms_t &parms ) {
	if ( !WaitingForOrder( ) ) {
		SetState( "State_Combat" );
		return SRESULT_DONE_WAIT;
	}
	if ( CivilianDefaultJK3( ) ) {
		return SRESULT_WAIT;
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_flee" ) ) {
		if ( AcademyBehavior( ) ) {
			EnsureOrderLocomotion( );
		}
		if ( !CheckSurrender( ) && !UpdateWeaponGoal( ) ) {
			UpdateFleeOrder( );
		}
	} else if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_jump" ) ) {
		UpdateJumpOrder( );
	} else if ( spawnArgs.GetBool( "temporarySearch" ) ||
				!idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_search" ) ||
				!idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_wander" ) ) {
		UpdateWaypointOrder( );
	} else if ( AdvanceFightOrder( ) ) {
		// Academy server orders run on NPC command ticks, not native state polls.
		if ( !gameLocal.isMultiplayer ) {
			UpdateAdvanceFight( );
		}
	} else if ( CinematicOrder( ) || ForcedMarch( ) ) {
		UpdateCinematicFire( );
	} else if ( !gameLocal.isMultiplayer && !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_sleep" ) &&
				gameLocal.time >= spawnArgs.GetInt( "sleepCheckTime" ) ) {
		const bool saber  = jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER;
		const bool senior = IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( this )->Rank( ) > jk2::RANK_LT_JG;
		spawnArgs.SetInt( "sleepCheckTime",
						  gameLocal.time + jkx::SleepInterval( saber, g_skill.GetInteger( ), senior ) );
		// Generic sleepers only watch for sight events. Stormtrooper sleep
		// owns its separate sound and shuffle decisions.
		if ( jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::MINOR, false, jkx::alertSense_t::SIGHT ) ) {
			ActivateBehaviorSlot( "awakescript" );
		}
	}
	return SRESULT_WAIT;
}

void jkxNPC::PlayGuardPose( const char *clip ) {
	// Retail still waits if this skeleton lacks the randomly selected clip.
	move.fl.allowAnimMove	  = false;
	move.fl.allowPrevAnimMove = false;
	if ( HasAnim( ANIMCHANNEL_LEGS, clip ) && HasAnim( ANIMCHANNEL_TORSO, clip ) ) {
		SetAnimState( ANIMCHANNEL_LEGS, "GuardPose", 4 );
		SetAnimState( ANIMCHANNEL_TORSO, "GuardPose", 4 );
		PlayAnim( ANIMCHANNEL_LEGS, clip, 4 );
		PlayAnim( ANIMCHANNEL_TORSO, clip, 4 );
	} else {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
	}
}

void jkxNPC::ReleaseGuardPose( ) {
	if ( legsAnim.GetStateThread( ).CurrentStateIs( "GuardPose" ) ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
	}
	if ( torsoAnim.GetStateThread( ).CurrentStateIs( "GuardPose" ) ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
	}
}

void jkxNPC::EndSearch( const char *next ) {
	if ( !spawnArgs.GetBool( "temporarySearch" ) ) {
		spawnArgs.Set( "behavior", next );
	}
	ClearWaypointOrder( );
	ForceTacticalUpdate( );
}

// Academy NPC_behavior.cpp uses NAV nodes and STEER. Keep the actor's
// deadlines and choices, using native walk areas and reachabilities.
#include "../jk3sp/ai/WaypointGraph.inl"
#include "../sp/ai/Route.inl"

bool jkxNPC::CanFlyEdgeJK3( ) const {
	if ( !AcademyBehavior( ) ) {
		return false;
	}
	// NPC_SetMiscDefaultData grants flying links by class. A jetpack
	// trooper can choose one before launch, unlike a grounded walker.
	if ( IsType( jkxImperialProbe::Type ) || IsType( jkxSentry::Type ) ) {
		return true;
	}
	const char		 *kind		= spawnArgs.GetString( "npc_class" );
	const char *const classes[] = { "probe",  "remote",	   "seeker",   "sentry",
									"glider", "impworker", "bobafett", "rockettrooper" };
	for ( const char *name : classes ) {
		if ( !idStr::Icmp( kind, name ) ) {
			return true;
		}
	}
	return false;
}

int jkxNPC::SearchNodeJK3( int previous, const idVec3 &feet ) {
	const int handle = jkx::NearestWaypointJK3( *this, previous, feet, CanFlyEdgeJK3( ) );
	if ( handle >= 0 ) {
		return handle;
	}
	const int area = aas ? PointReachableAreaNum( feet ) : 0;
	return area > 0 ? area : -1;
}

int jkxNPC::SearchNode( int previous ) {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		return jkx::SearchNodeJK3MP( *this );
	}
	if ( !AcademyBehavior( ) ) {
		return jk2::NearestWaypoint( *this, previous );
	}
	return SearchNodeJK3( previous, physicsObj.GetOrigin( ) );
}

bool jkxNPC::FlyingCreature( ) const {
	return jkx::FlyingCreature( gameLocal.isMultiplayer, move.moveType == MOVETYPE_FLY, move.fl.noGravity,
								physicsObj.GetGravity( ).z, g_gravity.GetFloat( ) );
}

bool jkxNPC::SearchPosition( int node, idVec3 &position ) const {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		return jkx::SearchPositionJK3MP( *this, node, position );
	}
	if ( !AcademyBehavior( ) ) {
		return jk2::WaypointPosition( node, position );
	}
	if ( jkx::WaypointEntityJK3( node ) >= 0 ) {
		const int index = jkx::NodeIndexJK3( node );
		if ( index < 0 ) {
			return false;
		}
		const jkx::wayNodeJK3_t &marker = jkx::wayNodes[ index ];
		position						= marker.floating || FlyingCreature( ) ? marker.point : marker.feet;
		return true;
	}
	if ( !aas || !aas->GetFile( ) || node <= 0 || node >= aas->GetFile( )->GetNumAreas( ) ) {
		return false;
	}
	position = aas->AreaCenter( node );
	return true;
}

int jkxNPC::SearchNeighbor( int node, const idVec3 *danger ) {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		return jkx::SearchNeighborJK3MP( *this, node );
	}
	if ( !AcademyBehavior( ) ) {
		return jk2::RandomWaypointEdge( node );
	}
	idVec3 origin;
	if ( !SearchPosition( node, origin ) ) {
		return -1;
	}
	idList<int>		 choices;
	int				 farthest = -1;
	float			 best	  = -1.0f;
	const idVec3	 actorOrigin	 = physicsObj.GetOrigin( );
	const float		 currentDistance = danger ? ( actorOrigin - *danger ).LengthSqr( ) : 0.0f;
	if ( danger && ( origin - actorOrigin ).LengthSqr( ) > Square( 300.0f ) &&
		 ( origin - *danger ).LengthSqr( ) > currentDistance ) {
		farthest = node;
		best	 = ( origin - *danger ).LengthSqr( );
	}
	const int index = jkx::NodeIndexJK3( node );
	if ( index >= 0 ) {
		const jkx::wayNodeJK3_t &source = jkx::wayNodes[ index ];
		const bool				 canFly	 = CanFlyEdgeJK3( );
		const bool				 canJump = CanJumpEdgeJK3( );
		for ( int i = 0; i < source.edges.Num( ); ++i ) {
			const jkx::wayEdgeJK3_t &edge		 = source.edges[ i ];
			const jkx::wayNodeJK3_t &destination = jkx::wayNodes[ edge.to ];
			idVec3					 point;
			if ( !jkx::WaypointEdgeAllowedJK3( source.floating, destination.floating, edge.jump, canFly, canJump ) ||
				 !SearchPosition( destination.handle, point ) ) {
				continue;
			}
			if ( !edge.jump && !source.floating && !destination.floating && move.moveType != MOVETYPE_FLY ) {
				const int start = aas ? PointReachableAreaNum( actorOrigin ) : 0;
				const int end	= aas ? PointReachableAreaNum( point ) : 0;
				aasPath_t path;
				if ( !start || !end || !PathToGoal( path, start, actorOrigin, end, point ) ) {
					continue;
				}
			}
			if ( !danger ) {
				choices.Append( destination.handle );
			} else if ( jkx::EscapeNodeJK3( currentDistance, ( point - *danger ).LengthSqr( ), best ) ) {
				best	 = ( point - *danger ).LengthSqr( );
				farthest = destination.handle;
			}
		}
		return choices.Num( ) ? choices[ DecisionDelay( 0, choices.Num( ) - 1 ) ] : farthest;
	}
	const aasArea_t &area = aas->GetFile( )->GetArea( node );
	for ( const idReachability *reach = area.reach; reach; reach = reach->next ) {
		const int next = reach->toAreaNum;
		idVec3	  point;
		if ( next == node || ( reach->travelType & TFL_INVALID ) || !( reach->travelType & GetTravelFlags( ) ) ||
			 !SearchPosition( next, point ) || ( aas->AreaTravelFlags( next ) & TFL_INVALID ) ) {
			continue;
		}
		if ( !danger ) {
			choices.AddUnique( next );
		} else if ( jkx::EscapeNodeJK3( currentDistance, ( point - *danger ).LengthSqr( ), best ) ) {
			best	 = ( point - *danger ).LengthSqr( );
			farthest = next;
		}
	}
	return choices.Num( ) ? choices[ DecisionDelay( 0, choices.Num( ) - 1 ) ] : farthest;
}

bool jkxNPC::MoveToBranchJK3( int from, int to, const idVec3 &position, float radius ) {
	const bool jump		   = jkx::JumpLinkJK3( from, to );
	const int  source	   = jkx::NodeIndexJK3( from );
	const int  destination = jkx::NodeIndexJK3( to );
	const bool fromAir	   = source >= 0 && jkx::wayNodes[ source ].floating;
	const bool toAir	   = destination >= 0 && jkx::wayNodes[ destination ].floating;
	if ( !jkx::WaypointEdgeAllowedJK3( fromAir, toAir, jump, CanFlyEdgeJK3( ), CanJumpEdgeJK3( ) ) ) {
		return false;
	}
	bool accepted;
	if ( jump ) {
		accepted = TryJumpEdgeJK3( position );
	} else if ( toAir || ( fromAir && move.moveType == MOVETYPE_FLY ) ) {
		// Keep the airborne endpoint. AAS ground projection loses its altitude.
		trace_t trace;
		if ( gameLocal.TraceBounds( this, trace, physicsObj.GetOrigin( ), position, physicsObj.GetBounds( ),
									physicsObj.GetClipMask( ), this ) ) {
			return false;
		}
		if ( move.moveType != MOVETYPE_FLY &&
			 ( !IsType( jkxStormtrooper::Type ) || !static_cast<jkxStormtrooper *>( this )->FlyStartJK3( 0 ) ) ) {
			return false;
		}
		accepted = StartMove( MOVE_TO_POSITION_DIRECT, position, 0, NULL, NULL, radius > 0 ? radius : 8.0f );
		if ( accepted && spawnArgs.GetInt( "jetPackTime" ) ) {
			spawnArgs.SetBool( "waypointJet", true );
		}
	} else {
		accepted = MoveTo( position, radius );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_NAV_BRANCH actor=%s from=%d to=%d jump=%d accepted=%d\n", GetName( ), from, to, jump,
						  accepted );
	}
	return accepted;
}

#include "../jk3sp/ai/Navigation.inl"


void jkxNPC::UpdateWaypointOrder( ) {
	if ( gameLocal.time < spawnArgs.GetInt( "nextSearchThink" ) ) {
		return;
	}
	spawnArgs.SetInt( "nextSearchThink", gameLocal.time + 100 );
	const bool temporary = spawnArgs.GetBool( "temporarySearch" );
	const bool search	 = temporary || !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_search" );
	const bool academy	 = AcademyBehavior( );
	const bool scan =
		academy ? spawnArgs.GetBool( "look_for_enemies", "1" ) && EnemySideSP( *this ) != AITEAM_NEUTRAL : search;
	const bool arena = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3;
	if ( academy && search ) {
		// Academy polls danger here but leaves the response to the next behavior.
		jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::DANGER, false );
	}
	if ( scan && ( arena ? CheckClassicEnemyJK3MP( ) : ( enemy.ent || CheckForEnemy( true, false ) ) ) ) {
		EndSearch( academy ? "bs_default" : "bs_hunt_and_kill" );
		if ( arena && search && jkx::SearchFiresJK3MP( temporary, false ) ) {
			RunAndShootJK3MP( );
		} else if ( !arena && search && jkx::SearchFiresSP( temporary, academy, false ) ) {
			RunAndShootSP( );
		}
		return;
	}
	if ( academy && UpdateJumpEdgeJK3( ) ) {
		return;
	}
	if ( academy && !search ) {
		UpdateWanderJK3( );
		return;
	}
	const int home = spawnArgs.GetInt( "searchHome", "-1" );
	const int goal = spawnArgs.GetInt( "searchGoal", "-1" );
	idVec3	  position;
	if ( !SearchPosition( goal, position ) ) {
		EndSearch( "bs_stand_guard" );
		return;
	}
	const int deadline = spawnArgs.GetInt( "searchUntil" );
	if ( deadline == 0 ) {
		const idVec3 distance = position - physicsObj.GetOrigin( );
		if ( !jkx::ReachedSearchGoal( search, distance.ToVec2( ).LengthSqr( ), distance.z ) ) {
			if ( !move.fl.moving ) {
				EnsureOrderLocomotion( );
				if ( academy ) {
					const int from = spawnArgs.GetInt( "searchFrom", "-1" );
					if ( !MoveToBranchJK3( from, goal, position, 16.0f ) && from >= 0 ) {
						spawnArgs.SetInt( "searchGoal", from );
						spawnArgs.Delete( "searchFrom" );
					}
				} else {
					const float radius = search ? 16.0f : 1.0f;
					if ( !MoveTo( position, radius ) && arena ) {
						// Marker-only arenas have no AAS. GetMovePos still routes
						// MOVE_TO_POSITION through the per-instance Raven graph.
						StartMove( MOVE_TO_POSITION, position, 0, NULL, NULL, radius );
					}
				}
			}
			return;
		}
		StopMove( MOVE_STATUS_DONE );
		const int current = SearchNode( goal );
		if ( search && current < 0 ) {
			EndSearch( "bs_stand_guard" );
			if ( arena && jkx::SearchFiresJK3MP( temporary, true ) ) {
				RunAndShootJK3MP( );
			} else if ( !arena && jkx::SearchFiresSP( temporary, academy, true ) ) {
				RunAndShootSP( );
			}
			return;
		}
		if ( search && current == home && spawnArgs.GetBool( "searchHomePending" ) ) {
			spawnArgs.SetBool( "searchHomePending", false );
			if ( !arena && ActivateBehaviorSlot( "lostenemyscript" ) ) {
				return;
			}
		}
		const char *clip = jk2::RandomInteger( gameLocal.random, 2 ) ? "BOTH_GUARD_IDLE1" : "BOTH_GUARD_LOOKAROUND1";
		PlayGuardPose( clip );
		const int hold = 3000 + jk2::RandomInteger( gameLocal.random, 7001 );
		spawnArgs.SetInt( "searchUntil", gameLocal.time + hold );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "NPC_WAYPOINT_WAIT actor=%s node=%d hold=%d clip=%s\n", GetName( ), goal, hold, clip );
		}
		return;
	}
	if ( gameLocal.time < deadline ) {
		if ( !jk2::RandomInteger( gameLocal.random, 31 ) ) {
			idVec3 branch;
			if ( SearchPosition( SearchNeighbor( goal ), branch ) ) {
				TurnToward( ( branch - position ).ToYaw( ) +
							jk2::RandomInteger( gameLocal.random, 32768 ) * ( 90.0f / 32768.0f ) - 45.0f );
			}
		}
		return;
	}
	const int current = SearchNode( goal );
	if ( current < 0 ) {
		return;
	}
	// Raven's BS_SEARCH checks the branches immediately around home. Return there after
	// each excursion so a search cannot drift across the map like BS_WANDER.
	const int next = search && current != home ? home : SearchNeighbor( current );
	if ( academy ) {
		spawnArgs.SetInt( "searchFrom", current );
	}
	spawnArgs.SetInt( "searchGoal", next >= 0 ? next : goal );
	spawnArgs.Delete( "searchUntil" );
	ReleaseGuardPose( );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "NPC_WAYPOINT_BRANCH actor=%s from=%d to=%d home=%d\n", GetName( ), current, next, home );
	}
}

void jkxNPC::BindVoiceProfile( ) {
	const char *profile = spawnArgs.GetString( "voice_profile" );
	if ( profile[ 0 ] == '\0' || gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	const idDict *voice = gameLocal.FindEntityDefDict( va( "voice_%s", profile ), false );
	if ( voice == NULL ) {
		gameLocal.Warning( "JKX: unknown NPC voice profile '%s' on '%s'", profile, GetName( ) );
		return;
	}

	struct binding_t {
		const char *cue;
		const char *key;
	};

	static const binding_t bindings[] = { { "pain100", "snd_pain_small" },
										  { "pain75", "snd_pain_medium" },
										  { "pain50", "snd_pain_large" },
										  { "pain25", "snd_pain_huge" },
										  { "death", "snd_profile_death" },
										  { "battle", "snd_battle" },
										  { "anger", "snd_anger" },
										  { "falling", "snd_falling" },
										  { "chase", "snd_chase" },
										  { "cover", "snd_cover" },
										  { "lost", "snd_lost" },
										  { "suspicious", "snd_suspicious" },
										  { "taunt", "snd_taunt" },
										  { "combat", "snd_combat" },
										  { "deflect", "snd_deflect" },
										  { "victory", "snd_victory" },
										  { "gloat", "snd_gloat" },
										  { "pushed", "snd_pushed" },
										  { "confuse", "snd_confuse" },
										  { "jump", "snd_jump" },
										  { "land", "snd_land" },
										  { "ffturn", "snd_ffturn" },
										  { "ffwarn", "snd_ffwarn" },
										  { "choke", "snd_choke" },
										  { "outflank", "snd_outflank" },
										  { "sound", "snd_sound" },
										  { "gasp", "snd_gasp" },
										  { "pushfail", "snd_pushfail" },
										  { "detected", "snd_detected" },
										  { "jdetected", "snd_jdetected" },
										  { "sight", "snd_sight" },
										  { "giveup", "snd_giveup" },
										  { "escaping", "snd_escaping" },
										  { "look", "snd_look" },
										  { "ooh-tee-nee", "snd_jawa_flee" } };
	for ( const binding_t &binding : bindings ) {
		// A duelist's sndjedi bank is authoritative, even if it has no
		// deflect samples. The generic profile may belong to another title.
		if ( AcademyBehavior( ) && !idStr::Icmp( binding.key, "snd_deflect" ) && spawnArgs.FindKey( binding.key ) ) {
			continue;
		}
		const char *sound = voice->GetString( binding.cue );
		if ( sound[ 0 ] != '\0' ) {
			spawnArgs.Set( binding.key, sound );
		}
	}
	// CharacterSound groups Academy jdetected samples under "battle".
	if ( AcademyBehavior( ) && !spawnArgs.FindKey( "snd_jdetected" ) && voice->FindKey( "battle" ) ) {
		spawnArgs.Set( "snd_jdetected", voice->GetString( "battle" ) );
	}
	spawnArgs.SetInt( "voice_debounce_min", voice->GetInt( "debounce_min", "10000" ) );
	spawnArgs.SetInt( "voice_debounce_max", voice->GetInt( "debounce_max", "15000" ) );
	spawnArgs.SetInt( "voice_team_debounce", voice->GetInt( "team_debounce", "4000" ) );
	spawnArgs.Set( "voice_combat_chatter", voice->GetString( "combat_chatter" ) );
	spawnArgs.SetBool( "voice_ready", true );
}

void jkxNPC::PlayCombatVoice( const char *cue ) {
	if ( spawnArgs.GetBool( "no_alert_talk" ) && AlertVoice( cue ) ) {
		return;
	}
	if ( !spawnArgs.GetBool( "voice_ready" ) || aifl.dead || health <= 0 || IsHidden( ) || combat.fl.noChatter ||
		 spawnArgs.GetBool( "no_combat_talk" ) || cinematic || gameLocal.inCinematic ||
		 gameLocal.GetCamera( ) != NULL || gameLocal.world == NULL || team < 0 || team > 31 || IsSpeaking( ) ||
		 gameLocal.time < spawnArgs.GetInt( "voice_next" ) ) {
		return;
	}
	const idStr key = idStr( "snd_" ) + cue;
	if ( spawnArgs.GetString( key.c_str( ) )[ 0 ] == '\0' ) {
		return;
	}
	// Raven's G_AddVoiceEvent notes that separate speaker timers let a whole squad
	// talk at once. Reserve the team channel only once playback succeeds.
	const idStr teamKey = va( "voice_team%d_next", team );
	if ( gameLocal.time < gameLocal.world->spawnArgs.GetInt( teamKey.c_str( ) ) ) {
		return;
	}
	const int			  emitterIndex = GetSoundEmitter( );
	const idSoundEmitter *emitter =
		emitterIndex > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, emitterIndex ) : NULL;
	if ( emitter != NULL && emitter->CurrentlyPlaying( SND_CHANNEL_VOICE ) ) {
		return;
	}
	int length = 0;
	if ( StartSound( key.c_str( ), SND_CHANNEL_VOICE, SSF_IS_VO, false, &length ) && length > 0 ) {
		const int minimum = Max( 1000, spawnArgs.GetInt( "voice_debounce_min", "10000" ) );
		const int maximum = Max( minimum, spawnArgs.GetInt( "voice_debounce_max", "15000" ) );
		spawnArgs.SetInt( "voice_next",
						  gameLocal.time + minimum + gameLocal.random.RandomInt( maximum - minimum + 1 ) );
		gameLocal.world->spawnArgs.SetInt(
			teamKey.c_str( ), gameLocal.time + Max( spawnArgs.GetInt( "voice_team_debounce", "4000" ), length ) );
		spawnArgs.SetInt( "voice_count", spawnArgs.GetInt( "voice_count" ) + 1 );
		if ( jkx::LogEnabled( d_ai, 2 ) ) {
			gameLocal.Printf( "JKX_COMBAT_VOICE %s %s %s %d\n", GetName( ), cue, spawnArgs.GetString( key.c_str( ) ),
							  length );
		}
	}
}

void jkxNPC::HideDroidHead( ) {
	spawnArgs.SetBool( "headOff", true );
	if ( !renderEntity.hModel ) {
		return;
	}
	// G2 TURN_OFF also stops traversal into head_eye. The flattened MD5
	// surfaces share a material with the torso, so mask by source name.
	for ( int i = 0; i < 32; ++i ) {
		const char *surface = renderEntity.hModel->GetHitSurfaceName( i );
		if ( surface && ( !idStr::Icmp( surface, "head" ) || !idStr::Icmp( surface, "head_eye" ) ) ) {
			renderEntity.suppressSurfaceMask |= 1u << i;
		}
	}
	UpdateVisuals( );
}

void jkxNPC::MoveDroidEye( ) {
	// R2D2_PartsMove accumulates the first component only. Map POSTMULT
	// POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z onto the converted local joint.
	const float pitch = spawnArgs.GetFloat( "eyePitch" ) + DecisionDelay( -20, 20 );
	const float yaw	  = DecisionDelay( -20, 20 );
	const float roll  = DecisionDelay( -20, 20 );
	spawnArgs.SetFloat( "eyePitch", pitch );
	spawnArgs.SetInt( "eyeDelay", gameLocal.time + DecisionDelay( 100, 1000 ) );
	if ( !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "r2d2" ) ) {
		const jointHandle_t eye = animator.GetJointHandle( "f_eye" );
		if ( eye != INVALID_JOINT ) {
			droidEye.Set( pitch, roll, yaw );
			animator.SetJointAxis( eye, JOINTMOD_LOCAL, droidEye.ToMat3( ) );
		}
	}
}

void jkxNPC::DroidLookSP( jointHandle_t skull ) {
	const int	 now	  = gameLocal.time;
	const float	 facing	  = viewAxis[ 0 ].ToYaw( );
	const idVec3 velocity = physicsObj.GetLinearVelocity( );
	const bool	 moving	  = physicsObj.HasGroundContacts( ) && ( velocity.x || velocity.y );
	const float	 prior =
		spawnArgs.FindKey( "droidLegYaw" ) ? idMath::AngleDelta( spawnArgs.GetFloat( "droidLegYaw" ), facing ) : 0;
	const float swing = jkx::LegTurnSP( prior, moving ? idMath::AngleDelta( velocity.ToYaw( ), facing ) : 0, moving,
										( velocity * viewAxis[ 0 ] ) < 0, 1 );
	const float legs  = idMath::AngleNormalize180( facing + swing );
	spawnArgs.SetFloat( "droidLegYaw", legs );
	const jointHandle_t root = animator.GetJointHandle( "model_root" );
	if ( root != INVALID_JOINT ) {
		animator.SetJointAxis( root, JOINTMOD_WORLD, idAngles( 0, swing, 0 ).ToMat3( ) );
	}

	// CG_CheckLookTarget first makes the gaze relative to the eyes.
	// CG_G2PlayerAngles separately subtracts the leg yaw before the
	// debounce lerp and once more to counter the rotating chassis.
	idEntity *target  = lookTarget.GetEntity( );
	float	  desired = facing;
	if ( target ) {
		const idVec3 point = target->IsType( idActor::Type ) ? static_cast<idActor *>( target )->GetEyePosition( )
															 : target->GetPhysics( )->GetOrigin( );
		desired			   = idMath::AngleDelta( ( point - GetEyePosition( ) ).ToYaw( ), facing );
		spawnArgs.SetInt( "droidLookUntil", now + 1000 );
	}
	const bool	smoothing = spawnArgs.GetInt( "droidLookUntil" ) > now;
	const float head	  = jkx::DroidHeadYawSP( spawnArgs.GetFloat( "droidLookYaw" ),
												 smoothing ? idMath::AngleDelta( desired, legs ) : desired, smoothing );
	spawnArgs.SetFloat( "droidLookYaw", head );
	animator.SetJointAxis( skull, JOINTMOD_LOCAL, idAngles( 0, 0, head - legs ).ToMat3( ) );
}

void jkxNPC::UpdateFace( ) {
	const bool dead = aifl.dead || health <= 0;
	UpdateHeadAnimation( dead );
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || IsHidden( ) ||
		 ( AcademyBehavior( ) && spawnArgs.GetBool( "script_no_angles" ) ) ) {
		return;
	}
	// A speaking humanoid retains its ordinary gaze. Do not write to the
	// torso or replace scripted full-body playback to produce the nod.
	const jointHandle_t joint = animator.GetJointHandle( "cranium" );
	const char		   *kind  = spawnArgs.GetString( "npc_class" );
	if ( !dead && joint != INVALID_JOINT && !spawnArgs.GetBool( "headOff" ) &&
		 ( !idStr::Icmp( kind, "r2d2" ) || !idStr::Icmp( kind, "r5d2" ) || !idStr::Icmp( kind, "probe" ) ) ) {
		DroidLookSP( joint );
		return;
	}
	if ( joint == INVALID_JOINT || animator.GetJointHandle( "cervical" ) == INVALID_JOINT ) {
		return;
	}
	idAngles bob = ang_zero;
	if ( !dead && jkx::AddHeadBobSP( *this, bob ) ) {
		animator.SetJointAxis( joint, JOINTMOD_LOCAL,
							   idAngles( bob.pitch * 0.4f, bob.roll * 0.6f, bob.yaw * 0.6f ).ToMat3( ) );
		spawnArgs.SetBool( "headBobActive", true );
	} else if ( spawnArgs.GetBool( "headBobActive" ) ) {
		animator.ClearJoint( joint );
		spawnArgs.Delete( "headBobActive" );
	}
}

bool jkxNPC::IsHoldingPosition( ) const {
	if ( aifl.scripted || leader || !spawnArgs.GetBool( "hold_disable_enemy_proximity" ) ) {
		return false;
	}
	if ( team != AITEAM_MARINE || gameLocal.isMultiplayer ) {
		return true;
	}
	// NPC_BSDefault has no movement request without a goal, leader or
	// opponent. Leave discovery to its visual scan and alert checks. Once
	// it has an enemy, the ordinary combat and chase flags apply.
	return !enemy.ent && !move.fl.moving && !move.goalEntity && UsesDefaultBehavior( );
}

bool jkxNPC::CinematicOwnsBehavior( ) const {
	// A placed Outcast actor can keep thinking in cutscenes and later receive ordinary combat orders.
	return gameLocal.inCinematic || CinematicOrder( ) || ( cinematic && spawnArgs.GetBool( "passive" ) );
}

bool jkxNPC::FollowerHuntsEnemy( ) const {
	if ( !AcademyBehavior( ) || !FollowingLeader( ) || aifl.scripted || !enemy.ent || enemy.ent->health <= 0 ||
		 ForcedMarch( ) || CinematicOwnsBehavior( ) ) {
		return false;
	}
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	return jkx::FollowLeaderAttackJK3( weapon != jkx::weapon_t::WP_NONE, weapon == jkx::weapon_t::WP_SABER,
									   spawnArgs.GetBool( "heal_rosh" ),
									   spawnArgs.GetBool( "temporaryFollow" ) ) == jkx::followerCombat_t::HUNT;
}

bool jkxNPC::FollowerHoldsFire( ) const {
	return AcademyBehavior( ) && FollowingLeader( ) && !aifl.scripted && !spawnArgs.GetBool( "force_fire" ) &&
		   ( spawnArgs.GetBool( "heal_rosh" ) || !jkx::TimerDone( spawnArgs, "attackDelay", gameLocal.time ) );
}

bool jkxNPC::LeaderOwnsMovement( ) const {
	return leader && !FollowerHuntsEnemy( ) &&
		   !( team == AITEAM_MARINE && UsesDefaultBehavior( ) && enemy.ent && enemy.ent->health > 0 &&
			  !ForcedMarch( ) );
}

static idVec3 WatchHeadPoint( jkxNPC &observer, idEntity &target ) {
	// Both SPOT_HEAD and SPOT_HEAD_LEAN center humanoid NPC eyes on the hull in Outcast.
	const idVec3 head = target.IsType( idActor::Type ) ? jk2::ActorHeadSpot( static_cast<idActor &>( target ) )
													   : target.GetPhysics( )->GetOrigin( );
	return observer.GetEyePosition( ) + ( head - jk2::ActorHeadSpot( observer ) );
}

bool jkxNPC::GetWatchPoint( idVec3 &point ) {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 &&
		 ( jkx::SpecialistWatchPointJK3MP( *this, point ) || JediWatchPointJK3MP( point ) ||
		   InvestigationLookJK3MP( point ) ) ) {
		return true;
	}
	idVec3 direction;
	if ( GetFollowerAim( direction ) ) {
		point = GetEyePosition( ) + direction * 128.0f;
		return true;
	}
	// NPC_BSFollowLeader aims at an enemy only when the follower has a weapon.
	if ( ( FollowingLeader( ) || DefaultLeaderIdle( ) ) && !aifl.scripted && !CinematicOwnsBehavior( ) && health > 0 &&
		 ( !enemy.ent || jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_NONE ) ) {
		point = WatchHeadPoint( *this, *leader.GetEntity( ) );
		return true;
	}
	// The authored cinematic behavior uses the watch target for facing. In
	// ordinary combat the target stays assigned while native aim takes priority.
	if ( aifl.dead || ( !CinematicOrder( ) && ( !cinematic || !spawnArgs.GetBool( "passive" ) ) ) ) {
		return false;
	}
	const int spawnId = spawnArgs.GetInt( "watch_target_id" );
	if ( spawnId == 0 ) {
		return false;
	}
	idEntityPtr<idEntity> reference;
	if ( !reference.SetSpawnId( spawnId ) ) {
		spawnArgs.Delete( "watch_target_id" );
		return false;
	}
	idEntity *target = reference.GetEntity( );
	if ( target == NULL || target->IsHidden( ) ) {
		return false;
	}
	point = WatchHeadPoint( *this, *target );
	return true;
}

// Both emplaced_gun_use and eweb_use transfer non-NPC enemy status
// to the mount while occupied. Always resolve the live seat after a load.
idEntity *ControlledEnemySP( const idActor &observer, idEntity *candidate, bool validate ) {
	if ( gameLocal.isMultiplayer || observer.GetGameTitle( ) == jkx::TITLE_UNSET || !candidate ||
		 !candidate->IsType( jkxEmplaced::Type ) ) {
		return candidate;
	}
	jkxEmplaced &gun	= *static_cast<jkxEmplaced *>( candidate );
	idActor		*driver = gun.GetNumPositions( ) ? gun.GetPosition( 0 )->GetDriver( ) : NULL;
	return driver && jkx::ControlledTurretSP( validate, gun.health, gun.fl.notarget,
											  ActorSideSP( observer ) == ActorSideSP( *driver ) )
			   ? driver
			   : NULL;
}

static bool StealthEnemySP( jkxNPC &observer, idActor &actor, bool academy );

idEntity *jkxNPC::NearestVisibleEnemy( bool actorsOnly, bool findPlayersFirst ) {
	idEntity		 *nearest  = NULL;
	float			  distance = idMath::INFINITY;
	const bool		  useFov   = idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_stand_and_shoot" ) != 0 &&
								 idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_hunt_and_kill" ) != 0;
	const float		  maxDistance = jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER
										? combat.visRange
										: Min( combat.visRange, RangedWeaponDistance( ) );
	const int		  previous = spawnArgs.GetInt( "lastEnemy", "-1" );
	const pvsHandle_t pvs	   = gameLocal.pvs.SetupCurrentPVS( GetPVSAreas( ), GetNumPVSAreas( ) );
	if ( gameLocal.time > spawnArgs.GetInt( "mind_trick_until" ) ) {
		// NPC_PickEnemy visits live entities. The SDK's team list begins at WakeUp,
		// so it omits visible actors that are still waiting for activation.
		for ( idEntity *candidate = gameLocal.spawnedEntities.Next( ); candidate;
			  candidate			  = candidate->spawnNode.Next( ) ) {
			idEntity *target = ControlledEnemySP( *this, candidate, true );
			if ( !target || target == this || target->health <= 0 || target->fl.notarget || target->IsHidden( ) ||
				 gameLocal.GetSpawnId( target ) == previous || !IsAllowedTarget( target ) ) {
				continue;
			}
			const int sought = EnemySideSP( *this );
			if ( target->IsType( idActor::Type ) ) {
				idActor	  &actor = *static_cast<idActor *>( target );
				const bool valid =
					AcademyBehavior( ) ? StealthEnemySP( *this, actor, true ) : ActorSideSP( actor ) == sought;
				if ( !valid || ( ActorSideSP( *this ) == AITEAM_MARINE && sought == AITEAM_MARINE &&
								 !target->IsType( idPlayer::Type ) ) ) {
					continue;
				}
			} else if ( actorsOnly || !target->IsType( jkxCeilingTurret::Type ) ||
						static_cast<jkxCeilingTurret *>( target )->ProtectedTeam( ) != sought ) {
				continue;
			}
			idVec3		diff   = physicsObj.GetOrigin( ) - target->GetPhysics( )->GetOrigin( );
			const float range  = diff.LengthSqr( );
			const float radius = target->spawnArgs.GetFloat( "hiddenDist" );
			if ( radius > 0 && target->IsType( idActor::Type ) ) {
				const idVec3 direction = target->spawnArgs.GetVector( "hiddenDir" );
				diff.Normalize( );
				if ( jkx::HiddenFromSearchSP( radius, range, direction.LengthSqr( ) != 0, direction * diff ) ) {
					continue;
				}
			}
			// The SDK spawn list need not begin with the player. A first-pass
			// client must still pass all the ordinary range and visibility checks.
			const bool priority = findPlayersFirst && target->entityNumber == 0;
			if ( ( !priority && ( range > distance || ( range == distance && nearest &&
														target->entityNumber >= nearest->entityNumber ) ) ) ||
				 range > Square( maxDistance ) ||
				 !gameLocal.pvs.InCurrentPVS( pvs, target->GetPVSAreas( ), target->GetNumPVSAreas( ) ) ||
				 !( !gameLocal.isMultiplayer && target->IsType( idActor::Type )
						? TargetVisibleSP( *static_cast<idActor *>( target ), useFov )
						: CanSee( target, useFov ) ) ) {
				continue;
			}
			nearest	 = target;
			distance = range;
			if ( priority ) {
				break;
			}
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return nearest;
}

void jkxNPC::RecordPlayerOpponent( idEntity *attacker, idEntity &victim, const char *damageDef ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || ( attacker != player && &victim != player ) || !attacker || gameLocal.isMultiplayer ||
		 !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	const bool incoming = &victim == player;
	idEntity  *other	= incoming ? attacker : &victim;
	int		   otherTeam;
	if ( other->IsType( idActor::Type ) ) {
		otherTeam = static_cast<idActor *>( other )->team;
	} else if ( other->IsType( jkxCeilingTurret::Type ) ) {
		otherTeam = static_cast<jkxCeilingTurret *>( other )->ProtectedTeam( );
	} else {
		return;
	}
	if ( other == player || ( !incoming && other->IsType( jkxNPC::Type ) && other->spawnArgs.GetInt( "deathTime" ) ) ) {
		return;
	}
	idEntity *previous = PlayerOpponent( *player );
	const bool previousSaber = previous && previous->IsType( jkxNPC::Type ) &&
							   jkxWeaponFire::Equipped( *static_cast<jkxNPC *>( previous ) ) == jkx::weapon_t::WP_SABER;
	const bool attackerSaber =
		incoming ? other->IsType( jkxNPC::Type ) &&
					   jkxWeaponFire::Equipped( *static_cast<jkxNPC *>( other ) ) == jkx::weapon_t::WP_SABER
				 : player->weapon && player->weapon->IsType( jkxWeaponSaber::Type );
	bool saberHit = false;
	for ( int style = 1; damageDef && style <= 3 && !saberHit; ++style ) {
		saberHit = !idStr::Icmp( damageDef, jkx::SaberStyleDamageDef( style ) );
	}
	if ( !jkx::RememberContact( incoming, previousSaber, attackerSaber, saberHit ) ) {
		return;
	}
	// G_Damage still turns the player's head for a friendly hit. Only a
	// deliberate attack by that ally should replace the remembered enemy.
	const int identity = gameLocal.GetSpawnId( other );
	if ( otherTeam != player->team ||
		 ( incoming && other->IsType( idAI::Type ) && static_cast<idAI *>( other )->GetEnemy( ) == player ) ) {
		player->spawnArgs.SetInt( "opponentSpawnId", identity );
	}
	player->spawnArgs.SetInt( "opponentLookSpawnId", identity );
	player->spawnArgs.SetInt( "opponentLookUntil", gameLocal.time + 1000 );
}

idEntity *jkxNPC::PlayerOpponent( const idPlayer &player ) {
	idEntityPtr<idEntity> target;
	target.SetSpawnId( player.spawnArgs.GetInt( "opponentSpawnId" ) );
	return target.GetEntity( );
}

idEntity *jkxNPC::LeaderOpponent( bool actorsOnly ) const {
	if ( !leader ) {
		return NULL;
	}
	idEntity *assigned = NULL;
	if ( leader->IsType( idAI::Type ) ) {
		assigned = static_cast<idAI *>( leader.GetEntity( ) )->GetEnemy( );
	} else if ( leader->IsType( idPlayer::Type ) ) {
		assigned = PlayerOpponent( *static_cast<idPlayer *>( leader.GetEntity( ) ) );
	}
	return HostileEnemy( assigned, actorsOnly );
}

// TEAM_FREE is a distinct Raven allegiance, even on a creature that
// needs a hostile SDK team for native navigation and combat.
static int ProfileSideSP( const char *name, int fallback ) {
	if ( !idStr::Icmpn( name, "team_", 5 ) ) {
		name += 5;
	}
	if ( !idStr::Icmp( name, "free" ) ) {
		return -1;
	}
	if ( !idStr::Icmp( name, "neutral" ) ) {
		return AITEAM_NEUTRAL;
	}
	if ( !idStr::Icmp( name, "player" ) ) {
		return AITEAM_MARINE;
	}
	return !idStr::Icmp( name, "enemy" ) ? AITEAM_STROGG : fallback;
}

int ActorSideSP( const idActor &actor ) {
	return actor.spawnArgs.FindKey( "charmUntil" )
			   ? actor.team
			   : ProfileSideSP( actor.spawnArgs.GetString( "npc_team" ), actor.team );
}

int EnemySideSP( const idActor &actor ) {
	const int fallback = actor.team == AITEAM_MARINE ? AITEAM_STROGG : AITEAM_MARINE;
	if ( actor.spawnArgs.FindKey( "script_enemy_team" ) ) {
		return actor.spawnArgs.GetInt( "script_enemy_team" );
	}
	return actor.spawnArgs.FindKey( "charmUntil" )
			   ? fallback
			   : ProfileSideSP( actor.spawnArgs.GetString( "npc_enemy_team" ), fallback );
}

void jkxNPC::Event_UseNPC( idEntity *activator ) {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( gameLocal.isServer ) {
			UseNPC( activator );
		}
		return;
	}
	// Map and ICARUS activations still own the native wake, tether and
	// callback path. Direct player use passes through UseNPC instead.
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) != jkx::TITLE_UNSET && !aifl.dead && health > 0 &&
		 IsType( jkxJedi::Type ) && spawnArgs.FindKey( "ambushMoveType" ) ) {
		static_cast<jkxJedi *>( this )->AmbushSP( );
	}
	Activate( activator );
}

void jkxNPC::UseNPC( idEntity *activator ) {
	if ( health <= 0 || aifl.dead ) {
		return;
	}
	// Neither friendly mind trick nor the unflagged TryUse reply activates
	// an ambush. An actual NPC_Use drops the actor before running BSET_USE.
	if ( !gameLocal.isMultiplayer && IsType( jkxJedi::Type ) && spawnArgs.FindKey( "ambushMoveType" ) ) {
		static_cast<jkxJedi *>( this )->AmbushSP( );
	}
	const bool scripted = *spawnArgs.GetString( "actor_use_function" ) != '\0';
	if ( scripted || ( !GetEnemy( ) && activator && activator->IsType( idPlayer::Type ) ) ) {
		UseResponse( activator, scripted );
	}
}

void jkxNPC::UseResponse( idEntity *user, bool useWhenDone ) {
	const bool arena = gameLocal.isMultiplayer;
	if ( health <= 0 || aifl.dead || ( arena && ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 ) ) ) {
		return;
	}
	// OpenJK corrects the MP release's slot-zero check to all clients.
	idPlayer  *player	 = user && user->IsType( idPlayer::Type ) ? static_cast<idPlayer *>( user ) : NULL;
	const bool playerUse = player && ( arena || player == gameLocal.GetLocalPlayer( ) );
	bool	   friendly	 = false;
	bool	   talking	 = false;
	if ( arena ) {
		const jkx::npcTeamMP_t side = jkx::ArenaNPCSide( *this );
		friendly = playerUse && ( side == jkx::npcTeamMP_t::Neutral || side == jkx::ArenaNPCSide( *player ) );
	} else {
		const int side				  = ActorSideSP( *this );
		friendly					  = playerUse && ( side == AITEAM_NEUTRAL || side == ActorSideSP( *player ) );
		const int			  index	  = GetSoundEmitter( );
		const idSoundEmitter *emitter = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
		talking						  = IsSpeaking( ) || ( emitter && emitter->CurrentlyPlaying( SND_CHANNEL_VOICE ) );
	}
	const bool blocked = gameLocal.time < spawnArgs.GetInt( "blockedSpeechDebounceTime" );
	switch ( jkx::NPCUseResponse( playerUse, friendly, useWhenDone, blocked, talking ) ) {
		case jkx::useResponse_t::Script:
			if ( arena ) {
				ActivateBehaviorSlot( "actor_use_function" );
			} else if ( *spawnArgs.GetString( "actor_use_function" ) ) {
				Activate( user );
			}
			break;
		case jkx::useResponse_t::Respond:
			if ( !spawnArgs.GetBool( "no_response" ) ) {
				Respond( *player );
			}
			break;
		default:
			break;
	}
}

void jkxNPC::OnTouch( idEntity *other, trace_t *trace ) {
	if ( !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 ) {
		idAI::OnTouch( other, trace );
		return;
	}
	if ( !gameLocal.isServer || !other || health <= 0 || aifl.dead ) {
		return;
	}
	if ( move.goalEntity.GetEntity( ) == other ) {
		touchedGoalJK3MP = other;
	}
	if ( !other->IsType( idActor::Type ) ) {
		return;
	}
	if ( other->health > 0 ) {
		touchedByJK3MP = other;
	}
	// Contact uses the explicit enemy team, independent of sight checks.
	// Current arena species do not install temporary behavior overrides.
	const jkx::npcTeamMP_t sought = jkx::ArenaNPCSide( *this, true );
	if ( jkx::TouchEnemyJK3MP(
			 other->fl.notarget, sought != jkx::npcTeamMP_t::Free, jkx::ArenaNPCSide( *other ) == sought,
			 !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_hunt_and_kill" ), false, GetEnemy( ) == other ) ) {
		SetEnemy( other );
	}
}

static bool StealthEnemySP( jkxNPC &observer, idActor &actor, bool academy ) {
	const int side	= ActorSideSP( observer );
	const int other = ActorSideSP( actor );
	if ( academy && other == -1 && actor.IsType( idPlayer::Type ) ) {
		return true;
	}
	if ( side == other ) {
		return false;
	}
	const int sought = EnemySideSP( observer );
	if ( other == sought || !academy ) {
		return other == sought;
	}
	const char *kind = actor.spawnArgs.GetString( "npc_class" );
	if ( sought == -1 && idStr::Icmp( kind, observer.spawnArgs.GetString( "npc_class" ) ) ) {
		return true;
	}
	idEntity *victim = actor.IsType( idAI::Type ) ? static_cast<idAI &>( actor ).GetEnemy( ) : NULL;
	if ( !victim ) {
		return false;
	}
	if ( !idStr::Icmp( kind, "rancor" ) || !idStr::Icmp( kind, "wampa" ) ) {
		return true;
	}
	if ( other != -1 || EnemySideSP( actor ) != -1 || !victim->IsType( idActor::Type ) ) {
		return false;
	}
	// Academy allies intervene against rampaging creatures to protect
	// neutral victims as well as their own team.
	const int attacked = ActorSideSP( *static_cast<idActor *>( victim ) );
	return attacked == side || ( attacked != AITEAM_STROGG && side == AITEAM_MARINE );
}

#include "EnemySearch.inl"

idEntity *jkxNPC::HostileEnemy( idEntity *candidate, bool actorsOnly ) const {
	if ( !candidate || candidate == this || candidate->health <= 0 || candidate->fl.notarget ||
		 !IsAllowedTarget( candidate ) ) {
		return NULL;
	}
	int targetTeam;
	if ( candidate->IsType( idActor::Type ) ) {
		targetTeam = static_cast<idActor *>( candidate )->team;
	} else if ( !actorsOnly && candidate->IsType( jkxCeilingTurret::Type ) ) {
		targetTeam = static_cast<jkxCeilingTurret *>( candidate )->ProtectedTeam( );
	} else {
		return NULL;
	}
	int enemyTeam;
	if ( spawnArgs.GetInt( "script_enemy_team", "-1", enemyTeam ) ) {
		if ( candidate->IsType( idActor::Type ) && !gameLocal.isMultiplayer ) {
			targetTeam = ActorSideSP( *static_cast<idActor *>( candidate ) );
		}
		return targetTeam == enemyTeam ? candidate : NULL;
	}
	if ( ( team == AITEAM_MARINE && targetTeam == AITEAM_STROGG ) ||
		 ( team == AITEAM_STROGG && targetTeam == AITEAM_MARINE ) ) {
		return candidate;
	}
	return NULL;
}

float jkxNPC::FollowDistance( ) const {
	return jkx::LeaderDistance( AcademyBehavior( ), spawnArgs.GetFloat( "follow_distance" ) );
}

bool jkxNPC::FollowLeaderBlocked( ) {
	if ( aifl.scripted || CinematicOwnsBehavior( ) || ForcedMarch( ) || !physicsObj.HasGroundContacts( ) ) {
		return true;
	}
	const char *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	return !idStr::Icmp( legs, "BOTH_ATTACK1" ) || !idStr::Icmp( legs, "BOTH_ATTACK2" ) ||
		   !idStr::Icmp( legs, "BOTH_ATTACK3" ) || !idStr::Icmp( legs, "BOTH_MELEE1" ) ||
		   !idStr::Icmp( legs, "BOTH_MELEE2" );
}

float jkxNPC::FollowBackupDistance( float followDistance ) {
	if ( !AcademyBehavior( ) ) {
		return idAI::FollowBackupDistance( followDistance );
	}
	return jkx::FollowBackupJK3( leader && leader->GetPhysics( )->HasGroundContacts( ), FollowLeaderBlocked( ) );
}

bool jkxNPC::RunToLeader( float followDistance ) {
	if ( !AcademyBehavior( ) ) {
		return idAI::RunToLeader( followDistance );
	}
	// STEER::Persue projects the moving leader and slows inside four follow radii.
	// Use that desired speed for the Q4 gait choice. AAS retains the actual goal.
	if ( move.moveCommand == MOVE_OUT_OF_RANGE ) {
		return false;
	}
	idVec3 offset	 = leader->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
	idVec3 direction = leader->GetPhysics( )->GetLinearVelocity( );
	if ( direction.Normalize( ) > 0.0f ) {
		offset += direction * ( offset.Length( ) + 5.0f );
	}
	const float desired = jkx::GaitSpeed( spawnArgs, true ) * Min( 1.0f, offset.Length( ) / ( followDistance * 4.0f ) );
	return desired >= jkx::GaitSpeed( spawnArgs, false ) + 5.0f;
}

bool jkxNPC::ProbeGroundMove( const idVec3 &probe, const idEntity *goal, const idEntity *contactGoal,
							  idVec3 &destination, float &travel, const char *&result, bool reset, int clip ) {
	const idPhysics *physics = GetPhysics( );
	const idVec3	 origin	 = physics->GetOrigin( );
	const float		 step	 = 18.0f;
	idBounds		 hull	 = physics->GetBounds( );
	hull[ 0 ].z += step;
	// BOTCLIP becomes aassolid at import. Use that extra mask only on
	// the horizontal probe, never as landing support.
	const int solid = physics->GetClipMask( ) & ~clip;
	trace_t	  across;
	if ( jk2::TraceMovementHull( *this, across, origin, probe, hull, solid | clip ) && reset ) {
		// NPC_MoveDirClear still checks the proposed footing when the
		// final command starts inside a clip brush.
		across.fraction = 1.0f;
		across.endpos	= probe;
	}
	travel	   = across.fraction;
	result	   = "wall";
	bool clear = false;
	if ( across.fraction < 0.6f ) {
		const idEntity *hit = gameLocal.GetTraceEntity( across );
		clear				= hit != NULL && ( hit == contactGoal || hit == goal );
		destination			= probe;
		if ( clear ) {
			result = "goal";
		}
	} else {
		const float	 lowerGoal = goal ? Min( 0.0f, goal->GetPhysics( )->GetOrigin( ).z - origin.z ) : 0.0f;
		const idVec3 bottom	   = across.endpos + idVec3( 0, 0, lowerGoal - 4.0f * step - 1.0f );
		trace_t		 floor;
		const bool	 overlap = jk2::TraceMovementHull( *this, floor, across.endpos, bottom, hull, solid );
		clear				 = overlap || floor.fraction < 1.0f;
		result		= clear ? "support" : "drop";
		destination = across.endpos;
		if ( !overlap && clear && floor.fraction > 0.0f ) {
			destination.z = floor.endpos.z + step;
		}
	}
	return clear;
}

bool jkxNPC::BackAwayFromLeader( float followDistance ) {
	return leader && Evade( *leader );
}

// Academy STEER::Evade requests local separation from either a leader or a threat.
bool jkxNPC::Evade( idEntity &other ) {
	const idVec3 origin = physicsObj.GetOrigin( );
	idVec3		 away	= origin - other.GetPhysics( )->GetOrigin( );
	away.z				= 0.0f;
	if ( away.Normalize( ) == 0.0f ) {
		return false;
	}
	idVec3		destination;
	float		travel;
	const char *result;
	// NPC_MoveDirClear probes half a full movement command in the requested direction.
	if ( !ProbeGroundMove( origin + away * ( 127.0f * 0.5f ), NULL, NULL, destination, travel, result ) ) {
		return false;
	}
	const int area = PointReachableAreaNum( destination );
	return area && StartMove( MOVE_OUT_OF_RANGE, destination, area, &other, NULL, 1.0f );
}

bool jkxNPC::SharesPVS( idEntity &other ) {
	const pvsHandle_t pvs	 = gameLocal.pvs.SetupCurrentPVS( GetPVSAreas( ), GetNumPVSAreas( ) );
	const bool		  shared = gameLocal.pvs.InCurrentPVS( pvs, other.GetPVSAreas( ), other.GetNumPVSAreas( ) );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return shared;
}

// NPC_CheckVisibility(CHECK_PVS | CHECK_360 | CHECK_SHOOT), used by NPC_BSFollowLeader.
static idEntity *TraceFollowLine( jkxNPC &actor, trace_t &trace, const idVec3 &start, const idVec3 &end, int mask,
								  bool throughGlass ) {
	gameLocal.TracePoint( &actor, trace, start, end, mask, &actor );
	idEntity *hit = gameLocal.GetTraceEntity( trace );
	if ( throughGlass && hit && hit->health <= 100 && hit->spawnArgs.GetInt( "count" ) == 1 &&
		 !idStr::Icmp( hit->spawnArgs.GetString( "source_class" ), "func_breakable" ) ) {
		const idVec3 entry = trace.endpos;
		gameLocal.TracePoint( &actor, trace, entry, end, mask, hit );
		hit = gameLocal.GetTraceEntity( trace );
	}
	return hit;
}

static jointHandle_t SightBinding( idAnimator &animator, idVec3 &offset, idVec3 &forward ) {
	const idRenderModel *model = animator.ModelHandle( );
	const idDict *binding	   = model ? gameLocal.FindEntityDefDict( va( "sight/%s", model->Name( ) ), false ) : NULL;
	if ( !binding || !binding->GetVector( "offset", NULL, offset ) ||
		 !binding->GetVector( "forward", NULL, forward ) ) {
		return INVALID_JOINT;
	}
	return animator.GetJointHandle( binding->GetString( "joint" ) );
}

static bool SampleSightPose( idActor &actor, jointHandle_t sightJoint, const idVec3 &sightOffset,
							 const idVec3 &sightForward, idVec3 &eyes, idVec3 *forward, bool centerOnHull ) {
	idVec3 origin;
	idMat3 axis;
	if ( sightJoint == INVALID_JOINT || !actor.GetJointWorldTransform( sightJoint, gameLocal.time, origin, axis ) ) {
		return false;
	}
	// CalcEntitySpot retains the animated height and centers an NPC's head on its hull.
	eyes = origin + sightOffset * axis;
	if ( centerOnHull ) {
		const idVec3 up	  = -actor.GetPhysics( )->GetGravityNormal( );
		const idVec3 feet = actor.GetPhysics( )->GetOrigin( );
		eyes			  = feet + up * ( ( eyes - feet ) * up );
	}
	if ( forward ) {
		const idVec3   direction = sightForward * axis;
		const idAngles angles	 = direction.ToAngles( );
		if ( angles.pitch != 0.0f || angles.yaw != 0.0f ) {
			*forward = direction;
		}
	}
	return true;
}

bool jkxNPC::ReadSightPose( idVec3 &eyes, idVec3 *forward, bool centerOnHull ) {
	const idRenderModel *model = animator.ModelHandle( );
	if ( model != sightModel ) {
		sightModel = model;
		sightJoint = SightBinding( animator, sightOffset, sightForward );
	}
	return SampleSightPose( *this, sightJoint, sightOffset, sightForward, eyes, forward, centerOnHull );
}

idVec3 jk2::ActorHeadSpot( idActor &actor ) {
	idVec3 point = actor.GetEyePosition( );
	if ( actor.IsType( jkxNPC::Type ) ) {
		if ( static_cast<jkxNPC &>( actor ).ReadSightPose( point, NULL ) &&
			 !idStr::Icmp( actor.spawnArgs.GetString( "npc_class" ), "atst" ) ) {
			// CalcEntitySpot raises only the animated walker eye, never its hull fallback.
			point -= actor.GetPhysics( )->GetGravityNormal( ) * 28.0f;
		}
	}
	return point;
}

static void ActorSightPoints( idActor &target, idVec3 ( &spots )[ 3 ] ) {
	const idPhysics *body = target.GetPhysics( );
	const idVec3	 feet = body->GetOrigin( );
	const idVec3	 up	  = -body->GetGravityNormal( );
	// Outcast humanoid origins are 24 units above the standing hull bottom.
	spots[ 0 ] = feet + up * 24.0f;
	spots[ 1 ] = jk2::ActorHeadSpot( target );
	spots[ 2 ] = feet + up * 12.0f;
}

bool jk2::ActorSightPose( idActor &actor, idVec3 &eyes, idVec3 *forward, bool centerOnHull ) {
	eyes = actor.GetEyePosition( );
	if ( actor.IsType( jkxNPC::Type ) ) {
		return static_cast<jkxNPC &>( actor ).ReadSightPose( eyes, forward, centerOnHull );
	}
	if ( actor.IsType( idPlayer::Type ) ) {
		idVec3				offset;
		idVec3				axis;
		const jointHandle_t joint = SightBinding( *actor.GetAnimator( ), offset, axis );
		return SampleSightPose( actor, joint, offset, axis, eyes, forward, false );
	}
	return false;
}

bool jk2::ActorInFOV( idActor &observer, idActor &target, const idVec3 &forward, float horizontal, float vertical,
					  bool trace ) {
	idVec3 spots[ 3 ];
	ActorSightPoints( target, spots );
	idVec3	   eyes;
	idVec3	   direction = forward;
	const bool animated	 = ActorSightPose( observer, eyes, &direction, true );
	if ( trace ) {
		const idStr eyePosition = eyes.ToString( 4 );
		gameLocal.Printf( "FOLLOW_EYES actor=%s animated=%d origin=(%s) direction=(%s) feet=(%s) head=(%s) legs=(%s)\n",
						  observer.GetName( ), int( animated ), eyePosition.c_str( ), direction.ToString( 6 ),
						  spots[ 0 ].ToString( 4 ), spots[ 1 ].ToString( 4 ), spots[ 2 ].ToString( 4 ) );
	}
	const idAngles facing = direction.ToAngles( );
	for ( const idVec3 &point : spots ) {
		const idAngles aim = ( point - eyes ).ToAngles( );
		if ( idMath::Fabs( idMath::AngleDelta( aim.yaw, facing.yaw ) ) <= horizontal &&
			 idMath::Fabs( idMath::AngleDelta( aim.pitch, facing.pitch ) ) <= vertical ) {
			return true;
		}
	}
	return false;
}

static float HorizontalSightSP( const idDict &args ) {
	return args.FindKey( "hfov" ) ? args.GetFloat( "hfov" ) : args.GetFloat( "fov", "180" ) * 0.5f;
}

// NPC_TargetVisible and NPC_CheckEnemyStealth test a three-spot field of
// view separately from the opaque trace. Seeing the legs alone is not LOS.
// G_ClearLOS can pass through three panes. CTroop scans a single
// position, while the ordinary entity test tries both chest and head.
bool jkxNPC::SightLineSP( const idVec3 &eyes, const idVec3 &point, const idEntity &target ) {
	return jkx::ClearSightSegmentSP( *this, eyes, point, target );
}

bool jkxNPC::TargetVisibleSP( idActor &target, bool useFov ) {
	if ( useFov && !jk2::ActorInFOV( *this, target, viewAxis[ 0 ], HorizontalSightSP( spawnArgs ),
									 spawnArgs.GetFloat( "vfov", "60" ) ) ) {
		return false;
	}
	idVec3 spots[ 3 ];
	ActorSightPoints( target, spots );
	const idVec3 eyes = jk2::ActorHeadSpot( *this );
	return SightLineSP( eyes, spots[ 0 ], target ) || SightLineSP( eyes, spots[ 1 ], target );
}

bool jkxNPC::ReconsiderPlayerSP( ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( gameLocal.isMultiplayer || !player || !enemy.ent || enemy.ent == player || enemy.ent->health <= 0 ||
		 aifl.dead || aifl.scripted || combat.fl.ignoreEnemies || CinematicOwnsBehavior( ) ||
		 spawnArgs.GetInt( "mind_trick_until" ) > gameLocal.time || player->health <= 0 || player->fl.notarget ) {
		return false;
	}
	const char *kind = spawnArgs.GetString( "npc_class" );
	const bool	monster =
		!idStr::Icmp( kind, "rancor" ) || !idStr::Icmp( kind, "wampa" ) || !idStr::Icmp( kind, "sand_creature" );
	const bool	 seeksPlayer = EnemySideSP( *this ) == AITEAM_MARINE;
	const idVec3 origin		 = physicsObj.GetOrigin( );
	// NPC_CheckPlayerDistance deliberately only tests FOV, not occlusion
	// or visual range, when trading an existing opponent for the player.
	if ( !jkx::ReconsiderPlayerSP( AcademyBehavior( ), monster, spawnArgs.GetBool( "locked_enemy" ), seeksPlayer,
								   ( enemy.ent->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( ),
								   ( player->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( ) ) ||
		 !jk2::ActorInFOV( *this, *player, viewAxis[ 0 ], HorizontalSightSP( spawnArgs ),
						   spawnArgs.GetFloat( "vfov", "60" ) ) ) {
		return false;
	}
	return SetEnemy( player );
}

bool jkxNPC::CheckLeaderVisibility( idActor &guide ) {
	if ( guide.IsHidden( ) || !SharesPVS( guide ) ) {
		return false;
	}
	idVec3 spots[ 3 ];
	ActorSightPoints( guide, spots );
	const idVec3 eyes = jk2::ActorHeadSpot( *this );
	trace_t		 trace;
	bool		 visible = false;
	for ( int i = 0; i < 3; ++i ) {
		const idEntity *hit = TraceFollowLine( *this, trace, eyes, spots[ i ], MASK_OPAQUE, true );
		if ( trace.fraction == 1.0f || hit == &guide ) {
			visible = true;
			break;
		}
	}
	if ( !visible ) {
		return false;
	}
	idVec3 muzzle;
	idMat3 axis;
	if ( !GetAttachedMuzzle( spawnArgs.GetString( "weapon_attack", "e11" ), muzzle, axis ) ) {
		muzzle = GetEyePosition( );
	}
	return CanShootAt( guide, muzzle );
}

bool jkxNPC::CanShootAt( idActor &target, const idVec3 &muzzle ) {
	const idPhysics *body	= target.GetPhysics( );
	const idVec3	 origin = body->GetOrigin( ) - body->GetGravityNormal( ) * 24.0f;
	trace_t			 trace;
	idEntity		*hit = TraceFollowLine( *this, trace, muzzle, origin, MASK_SHOT_BOUNDINGBOX, true );
	if ( hit == &target || ( trace.fraction == 0.0f && pusher == &target ) ) {
		return true;
	}
	const idVec3 head = jk2::ActorHeadSpot( target );
	idEntity	*bodyHit = hit;
	hit = TraceFollowLine( *this, trace, muzzle, head, MASK_SHOT_BOUNDINGBOX, false );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "FOLLOW_LANE t=%d actor=%s target=%s bodyHit=%s headHit=%s remaining=%.2f\n", gameLocal.time,
						  GetName( ), target.GetName( ), bodyHit ? bodyHit->GetName( ) : "none",
						  hit ? hit->GetName( ) : "none", ( head - trace.endpos ).Length( ) );
	}
	if ( hit == &target || ( head - trace.endpos ).Length( ) < gameLocal.random.RandomFloat( ) * 32.0f ) {
		return true;
	}
	return hit && hit->IsType( idActor::Type ) && ( hit->health <= 0 || static_cast<idActor *>( hit )->team != team );
}

bool jkxNPC::LeaderVisibleForFollow( ) {
	if ( !leader ) {
		return false;
	}
	const int id = gameLocal.GetSpawnId( leader );
	if ( followSightFrame != gameLocal.framenum || followSightLeader != id ) {
		followSightFrame  = gameLocal.framenum;
		followSightLeader = id;
		followSightClear  = CheckLeaderVisibility( *leader.GetEntity( ) );
	}
	return followSightClear;
}

bool jkxNPC::ShouldCloseOnLeader( float distance, float followDistance ) {
	if ( AcademyBehavior( ) ) {
		const bool grounded = leader->GetPhysics( )->HasGroundContacts( );
		const bool blocked	= FollowLeaderBlocked( );
		const bool close	= jkx::CloseOnLeaderJK3( distance, followDistance, grounded, blocked );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "NPC_FOLLOW t=%d actor=%s leader=%s distance=%.1f radius=%.1f grounded=%d blocked=%d "
							  "close=%d goal=%s speed=%.1f\n",
							  gameLocal.time, GetName( ), leader->GetName( ), distance, followDistance, int( grounded ),
							  int( blocked ), int( close ), move.goalEntity ? move.goalEntity->GetName( ) : "none",
							  physicsObj.GetLinearVelocity( ).Length( ) );
		}
		return close;
	}
	const idVec3 separation = leader->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
	const float	 horizontalSquared = separation.ToVec2( ).LengthSqr( );
	if ( jkx::WithinBackupRangeJK2( horizontalSquared, followDistance ) ) {
		return false;
	}
	return distance > followDistance * 0.83f || !LeaderVisibleForFollow( );
}

bool jkxNPC::FollowingLeader( ) const {
	return leader && !spawnArgs.GetBool( "temporaryStandGuard" ) &&
		   !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_follow_leader" );
}

bool jkxNPC::UsesDefaultBehavior( ) const {
	if ( spawnArgs.GetBool( "temporarySearch" ) ) {
		return false;
	}
	const char *state = spawnArgs.GetString( "behavior", "bs_default" );
	if ( spawnArgs.GetBool( "temporaryStandGuard" ) || !idStr::Icmp( state, "bs_default" ) ) {
		return true;
	}
	// NPC_BehaviorSet_Default falls through to BS_DEFAULT for HuntAndKill and StandGuard.
	for ( int i = 2; i < NumBehaviorOrders; ++i ) {
		if ( !idStr::Icmp( state, behaviorOrders[ i ] ) ) {
			return false;
		}
	}
	return true;
}

bool jkxNPC::DefaultLeaderIdle( ) const {
	return leader && !enemy.ent && !aifl.scripted && !spawnArgs.GetBool( "temporarySearch" ) &&
		   ( move.goalEntity == leader || ( !move.goalEntity && !move.fl.moving ) ) && UsesDefaultBehavior( );
}

int jkxNPC::FilterTactical( int availableTactical ) {
	// BS_DEFAULT yields to infantry combat on contact. Explicit BS_FOLLOW_LEADER
	// keeps moving relative to the leader while engaging the opponent.
	if ( enemy.ent && leader && ( !FollowingLeader( ) || FollowerHuntsEnemy( ) ) && !aifl.scripted ) {
		availableTactical &= ~AITACTICAL_MOVE_FOLLOW_BIT;
	}
	return idAI::FilterTactical( availableTactical );
}

idEntity *jkxNPC::AlertOpponent( bool following ) {
	if ( spawnArgs.GetBool( "ignore_alerts" ) || !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
		return NULL;
	}
	const jkx::alertEvent_t *event = following
										 ? jkx::CheckAlertEvents( *this )
										 : jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::DISCOVERED, true );
	if ( !event || ( following && event->level < jkx::alertLevel_t::SUSPICIOUS ) ) {
		return NULL;
	}
	const jkx::alertResponse_t response =
		jkx::CompanionAlert( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), following,
							 event->id == spawnArgs.GetInt( "lastAlertID", "-1" ) );
	if ( response == jkx::alertResponse_t::SKIP_REPEAT ) {
		return NULL;
	}
	if ( response == jkx::alertResponse_t::REMEMBER ) {
		spawnArgs.SetInt( "lastAlertID", event->id );
	}
	idEntityPtr<idEntity> owner;
	owner.SetSpawnId( event->ownerSpawnId );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "NPC_ALERT_CHECK actor=%s following=%d id=%d owner=%s\n", GetName( ), int( following ),
						  event->id, owner ? owner->GetName( ) : "none" );
	}
	return HostileEnemy( owner.GetEntity( ), true );
}

int jkxNPC::DecisionDelay( int minimum, int maximum ) {
	return minimum + jk2::RandomInteger( gameLocal.random, maximum - minimum + 1 );
}

bool jkxNPC::NoticeEnemy( idActor &target, int delay ) {
	if ( !SetEnemy( &target ) ) {
		return false;
	}
	spawnArgs.SetInt( "enemyLastSeenTime", gameLocal.time );
	spawnArgs.SetInt( "attackDelay", gameLocal.time + delay );
	spawnArgs.Delete( "investigateUntil" );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "ST_NOTICE t=%d actor=%s target=%s attackDelay=%d\n", gameLocal.time, GetName( ),
						  target.GetName( ), delay );
	}
	return true;
}

// NPC_CheckEnemyStealth (Outcast SP). Distance alone only wakes an observer
// inside the immediate notice radius. Partial sightings start a timed look.
bool jkxNPC::CheckEnemyStealth( idActor &target ) {
	const idVec3 targetOrigin = target.GetPhysics( )->GetOrigin( );
	const float	 distance	  = ( targetOrigin - physicsObj.GetOrigin( ) ).Length( );
	if ( enemy.ent ) {
		return true;
	}
	if ( target.fl.notarget || target.health <= 0 ) {
		return false;
	}
	const bool flying = target.IsType( jkxJedi::Type ) ? static_cast<jkxJedi &>( target ).SaberInFlight( )
													   : target.spawnArgs.GetBool( "saber_inflight" );
	const bool blade  = jkx::HasActiveSaber( target ) && !flying;
	const bool look	  = spawnArgs.GetBool( "look_for_enemies", "1" );
	if ( jkx::CloseNoticeSP( AcademyBehavior( ), target.IsCrouching( ), blade, look, distance ) ) {
		return NoticeEnemy( target, DecisionDelay( 500, 2500 ) );
	}
	// Academy uses the NPC's actual visual range, even below MAX_VIEW_DIST.
	const float visRange =
		AcademyBehavior( )
			? combat.visRange
			: Max( 1024.0f, spawnArgs.GetFloat( "vis_range", spawnArgs.GetString( "visRange", "1024" ) ) );
	if ( visRange <= 0.0f || distance > visRange ) {
		return false;
	}
	idVec3 top			   = targetOrigin;
	top.z				   = target.GetPhysics( )->GetAbsBounds( )[ 1 ].z - 4;
	if ( !TargetVisibleSP( target, true ) ) {
		return false;
	}
	if ( !idStr::Icmp( target.spawnArgs.GetString( "npc_class" ), "atst" ) ) {
		return NoticeEnemy( target, DecisionDelay( 500, 2500 ) );
	}
	idVec3 eyes;
	idVec3 direction = viewAxis[ 0 ];
	jk2::ActorSightPose( *this, eyes, &direction, true );
	const idAngles bearing = ( top - eyes ).ToAngles( );
	const idAngles facing  = direction.ToAngles( );
	const float	   hfov	   = HorizontalSightSP( spawnArgs );
	const float	   vfov	   = spawnArgs.GetFloat( "vfov", "60" );
	const float	   yaw	   = idMath::Fabs( idMath::AngleNormalize180( bearing.yaw - facing.yaw ) );
	const float	   pitch   = idMath::Fabs( idMath::AngleNormalize180( bearing.pitch - facing.pitch ) );
	if ( hfov <= 0 || vfov <= 0 ) {
		return false;
	}
	// CG_GetPlayerLightLevel samples lerpOrigin. The SDK origin is at the feet;
	// Outcast places DEFAULT_MINS_2 twenty-four units below that sample.
	const idVec3 gridOrigin		= targetOrigin - target.GetPhysics( )->GetGravityNormal( ) * 24.0f;
	const float	 light			= jk2::DirectedLightLevel( gridOrigin ) + ( blade ? 200.0f / 255.0f : 0.0f );
	const int	 contents		= gameLocal.clip[ 0 ]->PointContents( top );
	const bool	 swamp			= !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "swamptrooper" );
	const float	 visibilityLoss = jk2::TrooperVisibilityLoss(
		swamp, ( contents & CONTENTS_WATER ) != 0,
		( contents & CONTENTS_WATER ) && ( gameLocal.clip[ 0 ]->PointContents( eyes ) & CONTENTS_WATER ),
		( contents & CONTENTS_FOG ) != 0 );
	const bool crouching =
		target.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( target ).usercmd.upmove < 0 : target.IsCrouching( );
	const jk2::notice_t notice =
		jk2::RateTrooperSight( distance / visRange, Max( 0.0f, 1 - yaw / hfov ), Max( 0.0f, 1 - pitch / vfov ), light,
							   target.GetPhysics( )->GetLinearVelocity( ).Length( ) / 250.0f, jkx::SightTurn( target ),
							   visibilityLoss, crouching, swamp, look );
	if ( notice == jk2::notice_t::REALIZED ) {
		return NoticeEnemy( target, DecisionDelay( 500, 2500 ) );
	}
	if ( notice == jk2::notice_t::CAUTIOUS && !spawnArgs.GetBool( "ignore_alerts" ) ) {
		const int deadline = spawnArgs.GetInt( "enemyLastVisible" );
		if ( jkx::TimerDone( spawnArgs, "enemyLastVisible", gameLocal.time ) ) {
			spawnArgs.SetInt( "enemyLastVisible", gameLocal.time + DecisionDelay( 4500, 8500 ) );
			// NPC_TempLookTarget leaves a script-owned gaze in place.
			if ( !lookTarget ) {
				spawnArgs.SetInt( "suspicionLookTarget", gameLocal.GetSpawnId( &target ) );
				if ( DebugActions( ) ) {
					gameLocal.Printf( "ST_CAUTION t=%d actor=%s target=%s until=%d\n", gameLocal.time, GetName( ),
									  target.GetName( ), spawnArgs.GetInt( "enemyLastVisible" ) );
				}
			}
			PlayCombatVoice( "suspicious" );
		} else if ( look && deadline <= gameLocal.time + 500 ) {
			if ( spawnArgs.GetInt( "rank" ) < jk2::RANK_LT && !jk2::RandomInteger( gameLocal.random, 3 ) ) {
				const int duration = DecisionDelay( 2000, 4000 );
				spawnArgs.SetInt( "interrogating", gameLocal.time + duration );
				spawnArgs.SetInt( "stand", gameLocal.time + duration );
				return NoticeEnemy( target, duration );
			}
			const int delay = DecisionDelay( 500, 2500 );
			spawnArgs.SetInt( "stand", gameLocal.time + DecisionDelay( 500, 2500 ) );
			return NoticeEnemy( target, delay );
		}
	}
	return false;
}

#include "../jk3sp/ai/Spotlight.inl"

bool jkxNPC::CheckPlayerTeamStealth( ) {
	// NPC_CheckPlayerTeamStealth visits every active slot in entity order.
	// A scripted actor still waiting for WakeUp is absent from the SDK list.
	for ( int i = 0; i < gameLocal.num_entities; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		// Both NPC_CheckPlayerTeamStealth loops require a client. Q4's
		// stationary gun inherits idActor, but only its operator is a client.
		if ( !entity || entity == this || entity->health <= 0 || entity->fl.notarget || entity->IsHidden( ) ||
			 ( !gameLocal.isMultiplayer && entity->IsType( jkxEmplaced::Type ) ) || !entity->IsType( idActor::Type ) ||
			 entity->GetInstance( ) != GetInstance( ) || !IsAllowedTarget( entity ) ) {
			continue;
		}
		idActor &actor = *static_cast<idActor *>( entity );
		if ( StealthEnemySP( *this, actor, AcademyBehavior( ) ) && CheckEnemyStealth( actor ) ) {
			return true;
		}
	}
	return false;
}

bool jkxNPC::CheckForEnemy( bool useFov, bool force ) {
	const char *behavior = spawnArgs.GetString( "behavior" );
	const bool	classic =
		!gameLocal.isMultiplayer &&
		( spawnArgs.GetBool( "temporarySearch" ) || !idStr::Icmp( behavior, "bs_search" ) ||
		  !idStr::Icmp( behavior, "bs_hunt_and_kill" ) || !idStr::Icmp( behavior, "bs_advance_fight" ) ||
		  !idStr::Icmp( behavior, "bs_stand_and_shoot" ) ||
		  ( AcademyBehavior( ) && !idStr::Icmp( behavior, "bs_wander" ) ) );
	if ( ( team != AITEAM_MARINE && !classic ) || aifl.scripted || CinematicOwnsBehavior( ) ) {
		return idAI::CheckForEnemy( useFov, force );
	}
	if ( combat.fl.ignoreEnemies || aifl.dead ) {
		return false;
	}
	bool following		 = FollowingLeader( );
	enemy.checkTime		 = gameLocal.time;
	if ( enemy.ent ) {
		const float distance = ( enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( );
		if ( !force || spawnArgs.GetBool( "locked_enemy" ) ||
			 ( following && gameLocal.time <= spawnArgs.GetInt( "enemyCheckDebounceTime" ) ) ||
			 !jkx::SearchForReplacement( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER, distance,
										 RangedWeaponDistance( ) ) ) {
			return true;
		}
		// NPC_CheckEnemy keeps a distant opponent when the visible scan finds no replacement.
		idEntity *replacement = NearestVisibleEnemy( );
		if ( replacement ) {
			SetEnemy( replacement );
		}
		return true;
	}
	idEntity *opponent = NULL;
	if ( classic ) {
		opponent = EnemySideSP( *this ) != AITEAM_NEUTRAL ? NearestVisibleEnemy( ) : NULL;
		return opponent && SetEnemy( opponent );
	}
	if ( ( following || spawnArgs.GetBool( "look_for_enemies", "1" ) ) &&
		 !( following && AcademyBehavior( ) && spawnArgs.GetInt( "mind_trick_until" ) > gameLocal.time ) ) {
		opponent = NearestVisibleEnemy( );
	}
	bool fromAlert = false;
	if ( !opponent ) {
		opponent  = AlertOpponent( following );
		fromAlert = opponent != NULL;
	}
	if ( !opponent && !following && DefaultLeaderIdle( ) ) {
		// BS_DEFAULT delegates to BS_FOLLOW_LEADER after its own scan and alert checks.
		following = true;
		if ( !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
			opponent = NearestVisibleEnemy( );
		}
		if ( !opponent ) {
			opponent  = AlertOpponent( true );
			fromAlert = opponent != NULL;
		}
	}
	if ( !opponent && following ) {
		opponent = LeaderOpponent( );
	}
	if ( !opponent || !SetEnemy( opponent ) ) {
		return false;
	}
	if ( following ) {
		spawnArgs.SetInt( "enemyCheckDebounceTime",
						  gameLocal.time + 3000 + jk2::RandomInteger( gameLocal.random, 7001 ) );
		if ( AcademyBehavior( ) ) {
			enemy.lastVisibleTime = gameLocal.time;
		}
		if ( fromAlert ) {
			spawnArgs.SetInt( "attackDelay", gameLocal.time + 500 + jk2::RandomInteger( gameLocal.random, 501 ) );
		}
	}
	return true;
}

bool jkxNPC::RangedChaseEnabled( ) const {
	return !spawnArgs.GetBool( "no_enemy_chase" ) && gameLocal.world != NULL &&
		   gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET;
}

void jkxNPC::Event_HoldAnim( ) {
	idThread::ReturnInt( jkx::AssignAnimationTaskSP( spawnArgs, HoldAnimation( false ), true, true, true ) );
}

void jkxNPC::Event_HoldUpperAnim( ) {
	idThread::ReturnInt( jkx::AssignAnimationTaskSP( spawnArgs, HoldAnimation( true ), true, false, true ) );
}

static bool ScriptedCorpsePose( const idAnim *clip ) {
	// Raven's BOTH_DEAD poses are single frames. Never use a death transition
	// or a moving BOTH_DEADFLOP as a replacement for the held corpse.
	return clip && clip->NumFrames( ) == 1 && !idStr::Icmpn( clip->FullName( ), "BOTH_DEAD", 9 );
}

bool jkxNPC::HoldAnimation( bool upperOnly ) {
	const idDeclModelDef *model		  = animator.ModelDef( );
	if ( aifl.dead && !upperOnly && model && !gameLocal.isMultiplayer && spawnArgs.GetBool( "authored_kill" ) ) {
		// FinishAuthoredDeath already holds the last frame on the full body.
		return ScriptedCorpsePose( model->GetAnim( spawnArgs.GetInt( "death_anim_index" ) ) );
	}
	const idAnimBlend	 *animation	  = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const int			  torsoJoints = model != NULL ? model->NumJointsOnChannel( ANIMCHANNEL_TORSO ) : 0;
	const int			  legJoints	  = model != NULL ? model->NumJointsOnChannel( ANIMCHANNEL_LEGS ) : 0;
	const int			  headJoints  = model != NULL ? model->NumJointsOnChannel( ANIMCHANNEL_HEAD ) : 0;
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 model == NULL || aifl.dead || torsoJoints <= 0 ||
		 torsoJoints + legJoints + headJoints != animator.NumJoints( ) || animation == NULL ||
		 animation->AnimNum( ) <= 0 || animation->NumFrames( ) <= 0 || ( upperOnly && legJoints <= 0 ) ) {
		gameLocal.Warning( "JKX_ANIMATION_HOLD_UNAVAILABLE on '%s'", GetName( ) );
		return false;
	}

	if ( aifl.scripted && ( torsoAnim.GetStateThread( ).CurrentStateIs( "Torso_ScriptedAnim" ) ||
							spawnArgs.GetBool( "navgoal_combat" ) ) ) {
		return SetAnimHoldTime( true, !upperOnly, -1 );
	}
	if ( !upperOnly && !ScriptedBegin( false ) ) {
		return false;
	}
	const int		   animNum	 = animation->AnimNum( );
	const int		   lastFrame = animation->NumFrames( ) - 1;
	const frameBlend_t frame	 = { 0, lastFrame, lastFrame, 1.0f, 0.0f };
	if ( upperOnly ) {
		// Keep the leg animation state and main movement state out of an upper-channel hold.
		torsoAnim.GetStateThread( ).Clear( );
		animator.SetFrame( ANIMCHANNEL_TORSO, animNum, frame );
		return true;
	}
	// A hold issued while the clip is playing extends its final pose, without seeking ahead.
	if ( animation->IsDone( gameLocal.time ) ) {
		animator.SetFrame( ANIMCHANNEL_TORSO, animNum, frame );
	}
	SetAnimState( ANIMCHANNEL_LEGS, "Wait_Frame" );
	SetAnimState( ANIMCHANNEL_TORSO, "Torso_ScriptedAnim" );
	DisableAnimState( ANIMCHANNEL_LEGS );
	SetState( "Wait_ScriptedDone" );
	PostState( "State_ScriptedStop" );
	return SetAnimHoldTime( true, true, -1 );
}

bool jkxNPC::SetAnimHoldTime( bool torso, bool legs, int duration ) {
	if ( aifl.dead || !animator.ModelDef( ) ) {
		return false;
	}
	const bool active = aifl.scripted && torsoAnim.GetStateThread( ).CurrentStateIs( "Torso_ScriptedAnim" );
	if ( aifl.scripted && spawnArgs.GetBool( "navgoal_combat" ) ) {
		// Q3_SetAnimHoldTime updates the requested timers independently of
		// TID_MOVE_NAV. ScriptedBegin would cancel the route here.
		const bool hasLegs = animator.ModelDef( )->NumJointsOnChannel( ANIMCHANNEL_LEGS ) > 0;
		if ( legs && !torso && !hasLegs ) {
			return false;
		}
		if ( !duration && AcademyBehavior( ) ) {
			if ( torso ) {
				jkx::ReleaseScriptLock( animator, ANIMCHANNEL_TORSO );
			}
			if ( legs && hasLegs ) {
				jkx::ReleaseScriptLock( animator, ANIMCHANNEL_LEGS );
			}
		}
		const jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs )
											  .Set( gameLocal.time, duration, torso, legs && hasLegs )
											  .Pending( gameLocal.time );
		jkx::WriteAnimationHold( spawnArgs, hold );
		if ( hold.Done( ) && active ) {
			SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		} else if ( !hold.Done( ) && !active ) {
			SetAnimState( ANIMCHANNEL_TORSO, "Torso_ScriptedAnim" );
			torsoAnim.idleAnim = false;
		}
		return true;
	}
	if ( !active && !duration ) {
		if ( legs && !torso ) {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		}
		return true;
	}
	const bool hasLegs = animator.ModelDef( )->NumJointsOnChannel( ANIMCHANNEL_LEGS ) > 0;
	if ( !torso && !hasLegs ) {
		return false;
	}
	if ( !active ) {
		// A hold cannot take over an unrelated NAVGOAL or another scripted action.
		if ( aifl.scripted || !ScriptedBegin( false ) ) {
			return false;
		}
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_ScriptedAnim" );
		SetState( "Wait_ScriptedDone" );
		PostState( "State_ScriptedStop" );
	}
	jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs );
	if ( active && hold.Done( ) ) {
		// Setting one timer leaves the other part of the running clip untouched.
		hold.upper = animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( );
		if ( hasLegs && legsAnim.Disabled( ) && !spawnArgs.GetBool( "anim_hold_upper" ) ) {
			hold.lower = animator.CurrentAnim( ANIMCHANNEL_LEGS )->GetEndTime( );
		}
	}
	hold = hold.Set( gameLocal.time, duration, torso, legs && hasLegs ).Pending( gameLocal.time );
	if ( AcademyBehavior( ) && duration == 0 ) {
		if ( torso ) {
			jkx::ReleaseScriptLock( animator, ANIMCHANNEL_TORSO );
		}
		if ( legs && hasLegs ) {
			jkx::ReleaseScriptLock( animator, ANIMCHANNEL_LEGS );
		}
	}
	if ( hold.Done( ) ) {
		ScriptedStop( );
		ScriptedEnd( );
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		SetState( "State_Combat" );
		ForceTacticalUpdate( );
		return true;
	}
	jkx::WriteAnimationHold( spawnArgs, hold );
	if ( legs && hasLegs ) {
		if ( hold.lower ) {
			legsAnim.Disable( );
		} else {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		}
	}
	if ( torso && !hold.upper ) {
		torsoAnim.CycleAnim( GetAnim( ANIMCHANNEL_TORSO, GetIdleAnimName( ) ) );
	}
	return true;
}

bool jkxNPC::UpdateAnimationHold( ) {
	const jkx::animationHold_t hold	   = jkx::ReadAnimationHold( spawnArgs );
	const jkx::animationHold_t pending = hold.Pending( gameLocal.time );
	// A following SET_ANIM_HOLDTIME_BOTH can freeze the completed one-shot.
	// Do not substitute idle between the natural end and the script waking.
	const bool naturalEnd = hold.upper > 0 && hold.upper == hold.lower &&
							hold.upper == animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( );
	if ( aifl.scripted && AcademyBehavior( ) && hold.lower && !pending.lower ) {
		jkx::ReleaseScriptLock( animator, ANIMCHANNEL_LEGS );
	}
	if ( !aifl.scripted || pending.Done( ) ) {
		spawnArgs.Delete( "anim_hold_until" );
		spawnArgs.Delete( "anim_hold_legs_until" );
		spawnArgs.Delete( "anim_hold_upper" );
		if ( aifl.scripted && !naturalEnd ) {
			if ( hold.upper ) {
				torsoAnim.CycleAnim( GetAnim( ANIMCHANNEL_TORSO, GetIdleAnimName( ) ) );
			}
			if ( hold.lower ) {
				SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
			}
		}
		return false;
	}
	if ( pending.upper != hold.upper || pending.lower != hold.lower ) {
		jkx::WriteAnimationHold( spawnArgs, pending );
		if ( !pending.upper ) {
			torsoAnim.CycleAnim( GetAnim( ANIMCHANNEL_TORSO, GetIdleAnimName( ) ) );
		} else {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		}
	}
	// Upper and lower may be unrelated clips with different final frames.
	const int channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
	for ( int channel : channels ) {
		// The native gait supplies root motion until arrival. Freezing its
		// last frame would strand a moving actor with an infinite leg timer.
		if ( channel == ANIMCHANNEL_LEGS && spawnArgs.GetBool( "navgoal_combat" ) && !move.fl.done ) {
			continue;
		}
		if ( !( channel == ANIMCHANNEL_TORSO ? pending.upper : pending.lower ) ) {
			continue;
		}
		const idAnimBlend *animation = animator.CurrentAnim( channel );
		if ( animation->AnimNum( ) && animation->NumFrames( ) && animation->IsDone( gameLocal.time ) ) {
			const int		   last	 = animation->NumFrames( ) - 1;
			const frameBlend_t frame = { 0, last, last, 1.0f, 0.0f };
			animator.SetFrame( channel, animation->AnimNum( ), frame );
		}
	}
	return true;
}

void jkxNPC::Event_ScepterBeam( ) {
	if ( !AcademyBehavior( ) || !cinematic || !spawnArgs.FindKey( "scepter_clip" ) ) {
		return;
	}
	const int clip = animator.GetAnim( spawnArgs.GetString( "scepter_clip" ) );
	if ( !clip || animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != clip ) {
		return;
	}
	// CG_PlayerAnimEventDo bolts the loop to the cinematic staff, independently
	// of the script's sound and the autonomous Jedi's damaging beam.
	const idEventDef *stop = idEventDef::FindEvent( "stopEffect" );
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *staff = attachments[ i ].ent.GetEntity( );
		if ( !staff || !staff->spawnArgs.FindKey( "fx_scepterBeam" ) || !staff->GetAnimator( ) ) {
			continue;
		}
		const idDict	   &args	 = staff->spawnArgs;
		const jointHandle_t flash	 = staff->GetAnimator( )->GetJointHandle( args.GetString( "flash_joint" ) );
		const int			duration = args.GetInt( "scepter_duration" );
		if ( !stop || flash == INVALID_JOINT || duration <= 0 ) {
			gameLocal.Warning( "Invalid cinematic scepter binding on %s", GetName( ) );
			return;
		}
		// BOTH clips can dispatch a frame command on both synchronized channels.
		if ( !staff->EventIsPosted( stop ) &&
			 staff->PlayEffect( "fx_scepterBeam", flash, args.GetVector( "flash_origin" ),
								args.GetMatrix( "flash_axis" ), true ) ) {
			staff->PostEventMS( stop, duration, "fx_scepterBeam" );
			if ( jkx::LogEnabled( d_weapon, 2 ) ) {
				gameLocal.Printf( "JKX_SCEPTER_BEAM actor=%s duration=%d time=%d\n", GetName( ), duration,
								  gameLocal.time );
			}
		}
		return;
	}
}

void jkxNPC::Event_PlayBodyAnim( const char *clip ) {
	idThread::ReturnInt( PlayAnimation( clip, false ) );
}

void jkxNPC::Event_PlayUpperAnim( const char *clip ) {
	idThread::ReturnInt( PlayAnimation( clip, true ) );
}

void jkxNPC::Event_PlayLowerAnim( const char *clip ) {
	idThread::ReturnInt( PlayLowerAnimation( clip ) );
}

bool jkxNPC::PlayLowerAnimation( const char *clip ) {
	if ( gameLocal.isMultiplayer ) {
		return jkx::PlayScriptJK3MP( *this, clip, false, true, spawnArgs.GetBool( "force_rage" ),
									 spawnArgs.GetBool( "force_speed" ) );
	}
	if ( gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET || aifl.dead || !animator.ModelDef( ) ||
		 !animator.ModelDef( )->NumJointsOnChannel( ANIMCHANNEL_LEGS ) ) {
		return false;
	}
	const int animation = GetAnim( ANIMCHANNEL_LEGS, clip );
	if ( !animation || !animator.GetAnim( animation ) || animator.AnimLength( animation ) <= 0 ) {
		gameLocal.Warning( "JKX_ANIMATION_UNAVAILABLE on '%s' (legs '%s')", GetName( ), clip );
		return false;
	}
	if ( AcademyBehavior( ) && !jkx::ScriptMayReplaceJK3( health > 0, *animator.CurrentAnim( ANIMCHANNEL_LEGS ),
														  jkx::ReadAnimationHold( spawnArgs ).lower, clip ) ) {
		return false;
	}
	const float timeScaleMod = jkx::GetTimeScaleMod( *this );
	if ( !SetAnimHoldTime( false, true, animator.AnimLength( animation ) ) ) {
		return false;
	}
	animator.PlayAnim( ANIMCHANNEL_LEGS, animation, gameLocal.time, 0 );
	if ( timeScaleMod != 1.0f ) {
		jkx::SetBodyPlaybackRate( animator, ANIMCHANNEL_LEGS, animation, timeScaleMod );
		jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs );
		hold.lower				  = animator.CurrentAnim( ANIMCHANNEL_LEGS )->GetEndTime( );
		jkx::WriteAnimationHold( spawnArgs, hold );
	}
	return jkx::AssignAnimationTaskSP( spawnArgs, true, false, true, false );
}

bool jkxNPC::PlayAnimation( const char *clip, bool upperOnly ) {
	if ( gameLocal.isMultiplayer ) {
		return jkx::PlayScriptJK3MP( *this, clip, true, !upperOnly, spawnArgs.GetBool( "force_rage" ),
									 spawnArgs.GetBool( "force_speed" ) );
	}
	const idDeclModelDef *model = animator.ModelDef( );
	if ( aifl.dead && !upperOnly && model && spawnArgs.GetBool( "authored_kill" ) && !af.IsActive( ) ) {
		// Q3_Kill can be followed immediately by SET_ANIM_BOTH. State_Killed
		// clears the live channels next tick, so give the pose to its owner
		// without starting another death or returning the corpse to AI control.
		const int pose = model->GetSpecificAnim( clip );
		if ( ScriptedCorpsePose( model->GetAnim( pose ) ) ) {
			spawnArgs.SetInt( "death_anim_index", pose );
			const frameBlend_t frame = { 0, 0, 0, 1.0f, 0.0f };
			animator.SetFrame( ANIMCHANNEL_ALL, pose, frame );
			return true;
		}
	}
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 model == NULL || GetAnim( ANIMCHANNEL_TORSO, clip ) == 0 ) {
		gameLocal.Warning( "JKX_ANIMATION_UNAVAILABLE on '%s' (clip '%s')", GetName( ), clip );
		return false;
	}
	const int  torsoJoints = model->NumJointsOnChannel( ANIMCHANNEL_TORSO );
	const int  legJoints   = model->NumJointsOnChannel( ANIMCHANNEL_LEGS );
	const int  headJoints  = model->NumJointsOnChannel( ANIMCHANNEL_HEAD );
	const bool valid	   = torsoJoints > 0 && torsoJoints + legJoints + headJoints == animator.NumJoints( ) &&
							 ( !upperOnly || legJoints > 0 );
	if ( !valid ) {
		gameLocal.Warning( "JKX_ANIMATION_CHANNEL_INVALID on '%s' (clip '%s')", GetName( ), clip );
		return false;
	}
	const jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time );
	if ( AcademyBehavior( ) ) {
		// Check before ScriptedBegin can release a paired actor or clear its timers.
		const bool torso =
			jkx::ScriptMayReplaceJK3( health > 0, *animator.CurrentAnim( ANIMCHANNEL_TORSO ), hold.upper, clip );
		if ( !torso ) {
			return !upperOnly && !jkxSaberMoveController::IsPaired( this ) && PlayLowerAnimation( clip );
		}
		if ( !upperOnly && legJoints ) {
			upperOnly =
				!jkx::ScriptMayReplaceJK3( health > 0, *animator.CurrentAnim( ANIMCHANNEL_LEGS ), hold.lower, clip );
		}
	}
	const float timeScaleMod = jkx::GetTimeScaleMod( *this );
	if ( upperOnly && aifl.scripted && spawnArgs.GetBool( "navgoal_combat" ) ) {
		// ScriptedAnim starts a new movement state. SET_ANIM_UPPER during a
		// NAVGOAL changes only the torso, leaving the route and gait intact.
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_ScriptedAnim" );
		torsoAnim.idleAnim = false;
		animator.PlayAnim( ANIMCHANNEL_TORSO, GetAnim( ANIMCHANNEL_TORSO, clip ), gameLocal.time, 0 );
	} else {
		// Finishing an ordinary SET_ANIM must return control to the actor.
		// A following NAVGOAL may already be in reach and never start a move
		// whose completion would otherwise restart tactical thinking.
		// ScriptedBegin clears the SDK route. Preserve the independent
		// TID_MOVE_NAV for a later join after an inserted body animation.
		if ( aifl.scripted && !move.fl.done && move.goalEntity && spawnArgs.GetBool( "navgoal_combat" ) &&
			 spawnArgs.GetInt( "navgoal_owner_id" ) == gameLocal.GetSpawnId( move.goalEntity.GetEntity( ) ) ) {
			spawnArgs.SetBool( "navgoal_resume", true );
		}
		ScriptedAnim( clip, 0, false, !CinematicOwnsBehavior( ), upperOnly );
	}
	if ( aifl.scripted ) {
		jkx::SetScriptedPlaybackRate( animator, timeScaleMod, !upperOnly && legJoints > 0 );
		// BOTH joins the two channel timers, never an unrelated navigation or
		// voice task. An upper replacement preserves a pending lower timer.
		const int upper = animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( );
		const int lower = upperOnly ? hold.lower : ( legJoints ? upper : 0 );
		jkx::WriteAnimationHold( spawnArgs, { upper, lower } );
	}
	return jkx::AssignAnimationTaskSP( spawnArgs, aifl.scripted, true, !upperOnly && legJoints > 0, false );
}

static idEntity *FindGazeTargetSP( const char *target, bool look ) {
	// Academy falls back to script_targetname and finally NPC_targetname.
	// An earlier alias must never preempt a later real targetname.
	const bool academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	const char *const keys[] = { "source_targetname", "source_script_targetname", "NPC_targetname" };
	const int		  passes = academy && look ? 3 : 1;
	for ( int pass = 0; *target && pass < passes; ++pass ) {
		for ( int slot = 0; slot < ENTITYNUM_MAX_NORMAL; ++slot ) {
			idEntity *candidate = gameLocal.entities[ slot ];
			if ( !candidate ) {
				continue;
			}
			const char *name =
				pass ? candidate->spawnArgs.GetString( keys[ pass ] ) : jkx::ScriptTargetName( *candidate );
			if ( !idStr::Icmp( name, target ) ) {
				return candidate;
			}
		}
	}
	return NULL;
}

static idEntity *FindActorTarget( const char *target ) {
	const char *playerName	= gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ? "player" : "kyle";
	idEntity   *destination = idStr::Icmp( target, playerName ) == 0 ? gameLocal.GetLocalPlayer( ) : NULL;
	for ( int i = 0; destination == NULL && i < ENTITYNUM_MAX_NORMAL && target[ 0 ] != '\0'; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity != NULL &&
			 ( idStr::Icmp( target, entity->spawnArgs.GetString( "source_targetname" ) ) == 0 ||
			   idStr::Icmp( target, entity->spawnArgs.GetString( "source_script_targetname" ) ) == 0 ) ) {
			destination = entity;
		}
	}
	return destination;
}

void jkxNPC::Event_LookTarget( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		idThread::ReturnInt( 0 );
		return;
	}

	if ( idStr::Icmp( target, "null" ) == 0 || idStr::Icmp( target, "none" ) == 0 ) {
		spawnArgs.Delete( "temporaryLookId" );
		spawnArgs.Delete( "temporaryLookUntil" );
		spawnArgs.Delete( "suspicionLookTarget" );
		Event_LookAt( NULL );
		if ( focusType == AIFOCUS_TARGET ) {
			SetFocus( AIFOCUS_NONE, 0 );
		}
		idThread::ReturnInt( 1 );
		return;
	}

	idEntity *destination = FindGazeTargetSP( target, true );
	if ( destination == NULL || destination == this ) {
		gameLocal.Warning( "JKX_LOOK_TARGET_INVALID on '%s' (target '%s')", GetName( ), target );
		idThread::ReturnInt( 0 );
		return;
	}
	spawnArgs.Delete( "temporaryLookId" );
	spawnArgs.Delete( "temporaryLookUntil" );
	spawnArgs.Delete( "suspicionLookTarget" );
	Event_LookAt( destination );
	idThread::ReturnInt( 1 );
}

void jkxNPC::Event_CaptureGoal( const char *target ) {
	// Q3_SetCaptureGoal uses G_Find(targetname), which selects the first live slot.
	// Converted navigation markers carry that same name in navgoal_name.
	if ( *target ) {
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *goal = gameLocal.entities[ i ];
			if ( goal && ( !gameLocal.isMultiplayer || goal->GetInstance( ) == GetInstance( ) ) &&
				 ( !idStr::Icmp( target, goal->spawnArgs.GetString( "source_targetname" ) ) ||
				   !idStr::Icmp( target, goal->spawnArgs.GetString( "navgoal_name" ) ) ) ) {
				spawnArgs.SetInt( "captureGoal", gameLocal.GetSpawnId( goal ) );
				spawnArgs.SetInt( "goalTime", gameLocal.time + 100000 );
				idThread::ReturnInt( 1 );
				return;
			}
		}
	}
	gameLocal.Warning( "Could not find capture goal '%s' for %s", target, GetName( ) );
	idThread::ReturnInt( 0 );
}

void jkxNPC::Event_WatchTarget( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( idStr::Icmp( target, "null" ) == 0 || idStr::Icmp( target, "none" ) == 0 ) {
		spawnArgs.Delete( "watch_target_id" );
		idThread::ReturnInt( 1 );
		return;
	}
	idEntity *destination = FindActorTarget( target );
	if ( destination == NULL || destination == this ) {
		gameLocal.Warning( "JKX_WATCH_TARGET_INVALID on '%s' (target '%s')", GetName( ), target );
		idThread::ReturnInt( 0 );
		return;
	}
	spawnArgs.SetInt( "watch_target_id", gameLocal.GetSpawnId( destination ) );
	idThread::ReturnInt( 1 );
}

static void AssignFacingTaskSP( idDict &args ) {
	// DYAW, DPITCH and VIEWTARGET replace the receiver's TID_ANGLE_FACE,
	// even when the next command is issued by the same script thread.
	const int serial = args.GetInt( "face_serial" );
	args.SetInt( "face_serial", serial <= 0 || serial >= 16777215 ? 1 : serial + 1 );
	args.SetInt( "face_thread", idThread::CurrentThreadNum( ) );
}

void jkxNPC::Event_FacingDone( ) {
	if ( !gameLocal.isMultiplayer && !aifl.dead && health > 0 && spawnArgs.GetInt( "face_thread" ) ) {
		// A stationary scripted actor can skip idAI::Turn. UpdateAngles
		// owns the command deadline, so polling never consumes two turns.
		if ( UpdateAngles( ) ) {
			viewAxis = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
			if ( spawnArgs.GetInt( "face_thread" ) ) {
				idThread::ReturnInt( 0 );
				return;
			}
		}
	}
	idThread::ReturnInt( 1 );
}

void jkxNPC::Event_ViewTarget( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		idThread::ReturnInt( 0 );
		return;
	}
	idEntity *destination = FindGazeTargetSP( target, false );
	if ( destination == NULL || destination == this ) {
		gameLocal.Warning( "JKX_VIEW_TARGET_INVALID on '%s' (target '%s')", GetName( ), target );
		// Academy's Q3_SetViewTarget warns on a missing name (including
		// "NULL"). Q3_Set still schedules TID_ANGLE_FACE on the unchanged
		// angles, so let the generated script run its normal facing wait.
		const bool accepted = !destination && AcademyBehavior( );
		if ( accepted ) {
			AssignFacingTaskSP( spawnArgs );
		}
		idThread::ReturnInt( accepted );
		return;
	}
	const bool skipping = gameLocal.skipCinematic || gameLocal.IsCinematicSkipRunning( );
	idVec3	   point	= destination->GetPhysics( )->GetOrigin( );
	if ( !skipping && destination->IsType( idActor::GetClassType( ) ) ) {
		point = static_cast<idActor *>( destination )->GetEyePosition( );
		if ( destination->IsType( jkxNPC::Type ) ) {
			static_cast<jkxNPC *>( destination )->ReadSightPose( point, NULL, false );
		}
	}
	idVec3 direction;
	physicsObj.GetGravityAxis( ).ProjectVector( point - GetEyePosition( ), direction );
	const int serial = spawnArgs.GetInt( "face_serial" );
	if ( Square( direction.x ) + Square( direction.y ) > 0.0f ) {
		Event_SetActor( "SET_DYAW", direction.ToYaw( ) );
	}
	spawnArgs.Delete( "view_aim_point" );
	if ( !skipping && direction.LengthSqr( ) > 0.0f ) {
		Event_SetActor( "SET_DPITCH", direction.ToAngles( ).pitch );
		spawnArgs.SetVector( "view_aim_point", point );
	}
	if ( spawnArgs.GetInt( "face_serial" ) == serial ) {
		// Coincident targets still replace the previous facing request.
		AssignFacingTaskSP( spawnArgs );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "VIEW_TARGET actor=%s target=%s skipping=%d direction=(%s) elevation=%.2f\n", GetName( ),
						  target, int( skipping ), direction.ToString( 3 ), spawnArgs.GetFloat( "view_pitch" ) );
	}
	idThread::ReturnInt( 1 );
}

void jkxNPC::Event_SetNamedLeader( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		idThread::ReturnInt( 0 );
		return;
	}
	idEntity *destination = FindActorTarget( target );
	if ( destination == NULL || destination == this || !destination->IsType( idActor::Type ) ) {
		gameLocal.Warning( "JKX_LEADER_INVALID on '%s' (target '%s')", GetName( ), target );
		idThread::ReturnInt( 0 );
		return;
	}
	SetLeader( destination );
	idThread::ReturnInt( 1 );
}

void jkxNPC::Event_SetNamedEnemy( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( idStr::Icmp( target, "null" ) == 0 || idStr::Icmp( target, "none" ) == 0 ) {
		// Academy G_ClearEnemy refuses to release a valid locked
		// opponent. Both titles allow a subsequent explicit replacement.
		const bool locked = spawnArgs.GetBool( "locked_enemy" );
		if ( !jkx::KeepScriptEnemySP( AcademyBehavior( ), locked, locked && ValidOpponentSP( GetEnemy( ) ) ) ) {
			ClearEnemy( );
			// G_ClearEnemy itself does not consume SVF_LOCKEDENEMY.
			if ( locked ) {
				spawnArgs.SetBool( "locked_enemy", true );
			}
		}
		idThread::ReturnInt( 1 );
		return;
	}
	// Q3_SetEnemy searches targetname only. A damageable object can be an
	// authored enemy too. Failure leaves the previous enemy intact and
	// completes the script order, so the following SETs still run.
	idEntity *destination = ControlledEnemySP( *this, jkx::FindScriptTargetSP( *this, target ), true );
	if ( !destination || destination == this || destination->fl.notarget || !SetEnemy( destination, true ) ) {
		gameLocal.Warning( "JKX_ENEMY_INVALID on '%s' (target '%s')", GetName( ), target );
		idThread::ReturnInt( 1 );
		return;
	}
	spawnArgs.SetInt( "script_enemy", gameLocal.GetSpawnId( destination ) );
	ForceTacticalUpdate( );
	idThread::ReturnInt( 1 );
}

bool jkxNPC::SetActorWidth( float halfWidth ) {
	if ( GetPhysics( ) != &physicsObj || !( halfWidth >= 1.0f && halfWidth <= 128.0f ) ) {
		return false;
	}
	halfWidth		  = float( int( halfWidth ) );
	idClipModel *clip = physicsObj.GetClipModel( );
	if ( clip == NULL || !clip->IsTraceModel( ) ) {
		return false;
	}
	const idBounds oldBounds = clip->GetBounds( );
	idBounds	   bounds	 = oldBounds;
	bounds[ 0 ].x			 = -halfWidth;
	bounds[ 0 ].y			 = -halfWidth;
	bounds[ 1 ].x			 = halfWidth;
	bounds[ 1 ].y			 = halfWidth;
	const bool box			 = clip->GetTraceModel( )->type == TRM_BOX;
	if ( box && bounds == oldBounds ) {
		return true;
	}
	const idTraceModel shape( bounds );
	// Q3_SetWidth changes the horizontal extents synchronously. Unlike
	// SET_SOLID it neither tests occupancy nor schedules a retry.
	const bool linked = clip->IsLinked( );
	// Replace only the movement hull shape. Preserve origin, height, contents,
	// owner, enabled/link state and the SDK's separate combat hit models.
	clip->Unlink( );
	clip->LoadModel( shape, NULL );
	if ( linked ) {
		clip->Link( );
	}
	return true;
}

void jkxNPC::ClearWaypointOrder( ) {
	ClearJumpEdgeJK3( );
	spawnArgs.Delete( "searchFrom" );
	if ( !spawnArgs.FindKey( "searchHome" ) ) {
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	ReleaseGuardPose( );
	spawnArgs.Delete( "temporarySearch" );
	spawnArgs.Delete( "searchHome" );
	if ( spawnArgs.FindKey( "wanderWalk" ) ) {
		move.fl.noRun = spawnArgs.GetBool( "wanderPreviousNoRun" );
		spawnArgs.Delete( "wanderWalk" );
		spawnArgs.Delete( "wanderPreviousNoRun" );
	}
	spawnArgs.Delete( "searchGoal" );
	spawnArgs.Delete( "searchUntil" );
	spawnArgs.Delete( "searchHomePending" );
	spawnArgs.Delete( "nextSearchThink" );
}

void jkxNPC::SearchStart( int home ) {
	spawnArgs.Delete( "searchFrom" );
	spawnArgs.SetInt( "searchHome", home );
	spawnArgs.SetInt( "searchGoal", home );
	spawnArgs.SetBool( "searchHomePending", true );
	spawnArgs.Delete( "searchUntil" );
	spawnArgs.Delete( "nextSearchThink" );
}

void jkxNPC::SetBehaviorOrder( int order ) {
	// Q3_SetBState can take over the current goal. Neither jumping nor
	// noclip should keep issuing the old path's ground movement commands.
	int arenaGoal = 0;
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && ( order == 5 || order == 8 ) ) {
		arenaGoal = move.goalEntity && move.fl.moving
						? gameLocal.GetSpawnId( move.goalEntity )
						: spawnArgs.GetInt( "jumpGoal", spawnArgs.GetString( "noClipGoal", "0" ) );
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_flee" ) && order != 11 ) {
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.Delete( "fleeGoalEntity" );
		spawnArgs.Delete( "fleeGoal" );
		spawnArgs.Delete( "fleeReverseYaw" );
		if ( AcademyBehavior( ) ) {
			ReleaseCombatPoint( );
			spawnArgs.Delete( "findNewEscapePointDebounce" );
		}
	}
	if ( order == 11 ) {
		idEntityPtr<idEntity> capture;
		capture.SetSpawnId( spawnArgs.GetInt( "captureGoal" ) );
		if ( move.goalEntity ) {
			spawnArgs.SetInt( "fleeGoalEntity", gameLocal.GetSpawnId( move.goalEntity ) );
		} else if ( capture.GetEntity( ) ) {
			spawnArgs.SetInt( "fleeGoalEntity", gameLocal.GetSpawnId( capture.GetEntity( ) ) );
		}
	}
	const bool waypointOrder = order == 9 || order == 10;
	int		   home			 = -1;
	if ( waypointOrder ) {
		home = SearchNode( spawnArgs.GetInt( "searchGoal", "-1" ) );
		if ( home < 0 ) {
			gameLocal.Warning( "%s could not find a reachable waypoint for %s", GetName( ), behaviorOrders[ order ] );
			return;
		}
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_jump" ) ) {
		ClearJumpOrder( );
		spawnArgs.Delete( "jumpCompletedGoal" );
	}
	if ( order == 8 && move.goalEntity && move.fl.moving ) {
		spawnArgs.SetInt( "jumpGoal", gameLocal.GetSpawnId( move.goalEntity ) );
		if ( aifl.scripted ) {
			ScriptedStop( );
			ScriptedEnd( );
		}
	}
	ClearWaypointOrder( );
	if ( waypointOrder ) {
		SearchStart( home );
	}
	if ( order == 12 ) {
		// Q3_SetBState replaces TID_BSTATE even when the new order is
		// also BS_ADVANCE_FIGHT. A delayed WAIT owns only its original use.
		const int serial = spawnArgs.GetInt( "advanceFightSerial" );
		spawnArgs.SetInt( "advanceFightSerial", serial <= 0 || serial >= 16777215 ? 1 : serial + 1 );
		spawnArgs.SetBool( "advanceFightPending", true );
	} else {
		spawnArgs.Delete( "advanceFightPending" );
	}
	spawnArgs.Delete( "temporaryStandGuard" );
	SetNoClipOrder( order == 5 );
	if ( arenaGoal ) {
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.SetInt( order == 5 ? "noClipGoal" : "jumpGoal", arenaGoal );
	}
	// Run an Academy companion's movement while Q4 suspends unrelated
	// actors during a camera shot. Only release the flag this order acquired.
	if ( AcademyBehavior( ) ) {
		if ( order == 7 && !cinematic ) {
			spawnArgs.SetBool( "scriptCinematicUpdate", true );
			cinematic = true;
		} else if ( order != 7 && spawnArgs.GetBool( "scriptCinematicUpdate" ) ) {
			spawnArgs.Delete( "scriptCinematicUpdate" );
			cinematic = false;
		}
	}
	spawnArgs.Delete( "sleepCheckTime" );
	spawnArgs.Set( "behavior", behaviorOrders[ order ] );
	CancelEvents( &AI_CheckRemoval );
	if ( CheckRemovalOrder( *this ) ) {
		PostEventMS( &AI_CheckRemoval, 0 );
	}
	if ( order == 1 || order == 2 ) {
		if ( order == 2 ) {
			combat.tacticalMaskAvailable |= AITACTICAL_MOVE_FOLLOW_BIT;
			if ( aifl.scripted ) {
				// ICARUS follow mode takes over the actor from the previous sequence.
				// Release held animation frames as well as the old movement state.
				ScriptedStop( );
				ScriptedEnd( );
				spawnArgs.Delete( "anim_hold_until" );
				SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
				SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
				SetState( "State_Combat" );
			}
		}
		spawnArgs.SetBool( "passive", false );
		WakeUp( );
		ForceTacticalUpdate( );
	} else {
		WakeUp( );
	}
}

jk2::painSource_t jkxNPC::ClassifyPainSource( const char *damageDef ) {
	if ( !idStr::Icmp( damageDef, "damage_stun_baton" ) || !idStr::Icmp( damageDef, "damage_baton" ) ) {
		return jk2::painSource_t::MELEE;
	} else if ( !idStr::Icmp( damageDef, "damage_force_lightning" ) ) {
		return jk2::painSource_t::ELECTROCUTION;
	} else if ( !idStr::Icmp( damageDef, "damage_force_grip" ) || !idStr::Icmp( damageDef, "damage_moverCrush" ) ||
				!idStr::Icmp( damageDef, "damage_crush" ) || !idStr::Icmp( damageDef, "damage_tower_crush" ) ) {
		return jk2::painSource_t::CRUSH;
	}
	return jk2::painSource_t::ORDINARY;
}

static idEntity *PainAttackerSP( const jkxNPC &victim, idEntity *attacker ) {
	return ControlledEnemySP( victim, attacker, false );
}

bool jkxNPC::AllowPainSP( idEntity *attacker, int damage ) {
	// The probe rolls its own pain chance before delegating to idAI.
	if ( IsType( jkxImperialProbe::Type ) ) {
		return true;
	}
	attacker = PainAttackerSP( *this, attacker );
	if ( !attacker || attacker == this || aifl.dead || health <= 0 || damage == -1 ||
		 spawnArgs.GetBool( "ignore_pain" ) ) {
		return false;
	}
	const char		 *name	  = painDamageName ? painDamageName : "";
	jk2::painSource_t source  = ClassifyPainSource( name );
	const bool		  academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( academy && ( !idStr::Icmp( name, "academy_melee_damage" ) ||
					  !idStr::Icmp( name, "academy_heavy_melee_damage" ) || !idStr::Icmp( name, "damage_kick" ) ) ) {
		source = jk2::painSource_t::MELEE;
	}
	const bool bypass = source == jk2::painSource_t::MELEE || source == jk2::painSource_t::ELECTROCUTION;
	if ( ( !bypass && gameLocal.time < GetPainDebounceTime( ) ) ||
		 !idStr::Icmp( spawnArgs.GetString( "weapon_charge_attack" ), "thermal" ) ) {
		return false;
	}

	float chance;
	if ( IsType( jkxGalakMech::Type ) ) {
		if ( static_cast<jkxGalakMech *>( this )->ShieldActive( ) ) {
			return false;
		}
		chance = jkx::GalakFlinchChanceSP( health, damage );
	} else {
		static const char *const ranks[] = { "civilian", "crewman", "ensign",	 "ltjg",
											 "lt",		 "ltcomm",	"commander", "captain" };
		int						 rank	 = jk2::RANK_CIVILIAN;
		for ( int i = jk2::RANK_CREWMAN; i <= jk2::RANK_CAPTAIN; ++i ) {
			if ( !idStr::Icmp( ranks[ i ], spawnArgs.GetString( "npc_rank" ) ) ) {
				rank = i;
				break;
			}
		}
		const bool	player	= attacker == gameLocal.GetLocalPlayer( );
		const bool	saber	= jkx::HasEquippedSaber( *attacker );
		const bool	strong	= saber || source == jk2::painSource_t::ELECTROCUTION || source == jk2::painSource_t::CRUSH;
		const bool	duel	= player && strong && jkx::HasEquippedSaber( *this );
		const int	maximum = spawnArgs.GetInt( "max_health", spawnArgs.GetString( "health" ) );
		const float ordinary = jk2::NPCPainChance( source, saber, false, false, !GetEnemy( ), rank,
												   g_skill.GetInteger( ), health, maximum, damage );
		chance = jkx::FlinchChanceSP( ordinary, academy, player && team == TEAM_MARINE, duel,
									  jkx::ForceClass( *this, "desann" ),
									  source == jk2::painSource_t::ORDINARY && jkx::ForceClass( *this, "protocol" ),
									  !idStr::Icmp( name, "noghri_gas_damage" ), rank, jk2::RANK_CAPTAIN );
	}
	// The same roll gates the voice and the animation before enemy selection.
	if ( jk2::RandomFloat( gameLocal.random, 0.0f, 1.0f ) >= chance ) {
		return false;
	}
	if ( bypass ) {
		SetPainDebounceTime( 0 );
	}
	return true;
}

void jkxNPC::CheckPainAttackerSP( idEntity *attacker ) {
	attacker = PainAttackerSP( *this, attacker );
	if ( !attacker || attacker == this || aifl.dead || health <= 0 ) {
		return;
	}
	idPlayer *player  = gameLocal.GetLocalPlayer( );
	idEntity *current = GetEnemy( );
	if ( attacker->IsType( idActor::Type ) && ActorSideSP( *this ) != -1 &&
		 ActorSideSP( *this ) == ActorSideSP( *static_cast<idActor *>( attacker ) ) &&
		 !attacker->spawnArgs.GetBool( "playerControlled" ) && current != attacker ) {
		idEntity *theirEnemy = attacker == player				? PlayerOpponent( *player )
							   : attacker->IsType( idAI::Type ) ? static_cast<idAI *>( attacker )->GetEnemy( )
																: NULL;
		if ( theirEnemy != this ) {
			return;
		}
	}
	// A hit cancels confusion even if it cannot change the enemy.
	// Timed allegiance changes have their own distinct charm clock.
	spawnArgs.Delete( "mind_trick_until" );
	spawnArgs.Delete( "mind_trick_owner" );
	const bool duel = saberDamageRegion >= 0 && jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER;
	const jkx::painTarget_t choice =
		jkx::PainTarget( spawnArgs.GetBool( "locked_enemy" ), attacker->fl.notarget, attacker == current,
						 current && current->health > 0, duel, attacker == player );
	if ( choice == jkx::painTarget_t::Acquire ) {
		if ( current ) {
			ClearEnemy( );
		}
		SetEnemy( attacker );
	} else if ( choice == jkx::painTarget_t::RememberOnPlayer &&
				jkx::RememberPain( g_skill.GetInteger( ), jk2::RandomFloat( gameLocal.random, 0.0f, 1.0f ) ) ) {
		// Both releases assign other->enemy = NPC, not NPC->enemy = other.
		player->spawnArgs.SetInt( "opponentSpawnId", gameLocal.GetSpawnId( this ) );
	}
}

void jkxNPC::ActivatePainBehavior( idEntity *attacker ) {
	attacker = PainAttackerSP( *this, attacker );
	if ( !attacker || attacker == this ) {
		return;
	}
	// Raven's NPC_Pain lets a low-health flee script replace the pain script.
	// The pain target still fires in either case.
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( health > spawnArgs.GetInt( "max_health" ) / 3 || !ActivateBehaviorSlot( "fleescript" ) ) {
			ActivateBehaviorSlot( "actor_pain_function" );
		}
	} else if ( health > spawnArgs.GetInt( "health" ) / 3 || !ActivateBehaviorSlot( "fleescript" ) ) {
		idAI::ActivatePainBehavior( attacker );
	}
	const char *target = spawnArgs.GetString( "paintarget" );
	if ( target[ 0 ] ) {
		ActivateNamedTargets( target, GetName( ), attacker );
	}
}

bool jkxNPC::ActivateBehaviorOrderSP( const char *name ) {
	const int order = jkx::BehaviorOrderIndex( name, GetGameTitle( ) == jkx::GAME_JK3, false );
	if ( !order ) {
		return false;
	}
	SetBehaviorOrder( order );
	return true;
}

bool jkxNPC::ActivateBehaviorSlot( const char *key ) {
	const char *name = spawnArgs.GetString( key );
	if ( !*name ) {
		return false;
	}
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		if ( ActivateOrderJK3MP( name ) ) {
			return true;
		}
	} else if ( !gameLocal.isMultiplayer && ActivateBehaviorOrderSP( name ) ) {
		return true;
	}
	const function_t *function = FindTargetScript( name, *this );
	if ( !function ) {
		return false;
	}
	RunTargetScript( function, this, name, *this );
	return true;
}

void jkxNPC::CheckVictoryScript( idEntity *attacker, idActor &victim ) {
	if ( gameLocal.isClient || !attacker || victim.GetGameTitle( ) == jkx::TITLE_UNSET ||
		 !jkx::VictoryOwner( gameLocal.isMultiplayer, victim.GetGameTitle( ) == jkx::GAME_JK3,
							 attacker->IsType( idPlayer::Type ) || attacker->IsType( jkxNPC::Type ) ) ) {
		return;
	}
	if ( !attacker->IsType( jkxNPC::Type ) ) {
		const idStr name = attacker->spawnArgs.GetString( "victory_function" );
		if ( !name.IsEmpty( ) ) {
			const function_t *function = FindTargetScript( name, *attacker );
			if ( function ) {
				RunTargetScript( function, attacker, name, *attacker );
			}
		}
		return;
	}
	jkxNPC &self = *static_cast<jkxNPC *>( attacker );
	if ( self.ActivateBehaviorSlot( "victory_function" ) ) {
		return;
	}
	// Saber users taunt inside their own AI. Galak has a separate gloat sequence.
	if ( jkxWeaponFire::Equipped( self ) == jkx::weapon_t::WP_SABER || self.IsType( jkxGalakMech::Type ) ) {
		self.spawnArgs.SetInt( "blockedSpeechDebounceTime", 0 );
		self.spawnArgs.SetInt( "voice_next", 0 );
		if ( self.IsType( jkxGalakMech::Type ) ) {
			jkxGalakMech::RecordOpponentDeath( attacker, victim );
		}
		return;
	}
	jkxNPC	 *speaker = &self;
	jkxNPC	 *leader  = gameLocal.isMultiplayer ? NULL : jk2::CurrentCommander( self );
	const int rank	  = self.spawnArgs.GetInt( "rank" );
	if ( leader && leader->spawnArgs.GetInt( "rank" ) > rank &&
		 jkx::VictoryCommander( rank, leader->spawnArgs.GetInt( "rank" ), ResponseRandom( 3 ) ) ) {
		speaker = leader;
	}
	// Wait for the death scream. A second kill replaces the pending speech.
	speaker->spawnArgs.SetInt( "greetingDebounceTime", gameLocal.time + 2000 + ResponseRandom( 3001 ) );
}

void jkxNPC::CheckAttackScript( ) {
	// NPC_ExecuteBState checks the live primary button once per decision.
	// The saved command, delayed animation frames and individual pellets
	// must not repeat the callback. SCF_ALT_FIRE retains the primary bit.
	if ( !*spawnArgs.GetString( "attack_function" ) || gameLocal.isClient || health <= 0 ||
		 spawnArgs.GetBool( "playerControlled" ) || GetGameTitle( ) == jkx::TITLE_UNSET ||
		 ( gameLocal.isMultiplayer && GetGameTitle( ) != jkx::GAME_JK3 ) ||
		 spawnArgs.GetInt( "attackScriptTime", "-1" ) == gameLocal.time ) {
		return;
	}
	spawnArgs.SetInt( "attackScriptTime", gameLocal.time );
	ActivateBehaviorSlot( "attack_function" );
}

bool jkxNPC::UsesDefaultSleep( ) const {
	return true;
}

int jkxNPC::ScriptGaitFlags( ) const {
	const bool walking	= spawnArgs.GetBool( "script_walking", move.fl.noRun ? "1" : "0" );
	const bool crouched = spawnArgs.GetBool( "script_crouched", move.fl.crouching ? "1" : "0" );
	return ( crouched ? 1 : 0 ) | ( walking ? 2 : 0 ) | ( move.fl.noWalk ? 32 : 0 );
}

void jkxNPC::SetScriptAngles( const idAngles &angles ) {
	// COPYORIGIN sets the view directly, even when an enemy owns the ordinary turn request.
	spawnArgs.Delete( "face_thread" );
	spawnArgs.Delete( "face_pitch_command" );
	move.current_yaw = idMath::AngleNormalize180( angles.yaw );
	move.ideal_yaw	 = move.current_yaw;
	move.turnVel	 = 0;
	lookAng.pitch	 = idMath::AngleNormalize180( angles.pitch );
	viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	spawnArgs.Delete( "view_aim_point" );
	spawnArgs.SetFloat( "view_pitch", -lookAng.pitch );
	UpdateVisuals( );
}

bool jkxNPC::SetScriptActorValue( const char *field, float value ) {
	const bool arena = gameLocal.isMultiplayer;
	if ( !gameLocal.world || GetGameTitle( ) == jkx::TITLE_UNSET ||
		 ( arena && ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ||
					  GetGameTitle( ) != jkx::GAME_JK3 ) ) ||
		 !( value >= -2147483648.0f && value < 2147483648.0f ) ) {
		return false;
	}
	if ( jkx::SetScriptVelocity( *this, field, value ) ) {
		return true;
	}
	const int amount = int( value );
	if ( !arena && ( !idStr::Icmp( field, "SET_FORWARDMOVE" ) || !idStr::Icmp( field, "SET_RIGHTMOVE" ) ) ) {
		const bool forward = !idStr::Icmp( field, "SET_FORWARDMOVE" );
		spawnArgs.SetInt( forward ? "forced_forwardmove" : "forced_rightmove", jkx::ScriptCommandByte( amount ) );
		return true;
	}
	if ( !idStr::Icmp( field, "SET_GRAVITY" ) ) {
		// A custom value equal to the current world value still opts out of later changes.
		spawnArgs.SetBool( "custom_gravity", true );
		spawnArgs.SetInt( "target_gravity", amount );
		GetPhysics( )->SetGravity( idVec3( 0, 0, -float( amount ) ) );
		return true;
	}
	if ( !idStr::Icmp( field, "SET_FRICTION" ) ) {
		if ( !arena ) {
			spawnArgs.SetInt( "target_friction", amount );
		}
		return true;
	}
	const bool armor = !idStr::Icmp( field, "SET_ARMOR" );
	if ( !armor && idStr::Icmp( field, "SET_HEALTH" ) ) {
		return false;
	}
	const int maximum = spawnArgs.GetInt( "max_health", spawnArgs.GetString( "health" ) );
	const int points  = jkx::ScriptVital( amount, maximum, arena, armor );
	if ( armor ) {
		spawnArgs.SetInt( "npc_shield", points );
	} else if ( arena && amount <= 0 ) {
		// Academy MP invokes player_die directly, bypassing normal protection and pain.
		spawnArgs.SetBool( "actor_invincible", false );
		health = -999;
		if ( !aifl.dead ) {
			Killed( this, this, 100000, vec3_origin, INVALID_JOINT );
		}
	} else {
		// Academy warns about a dead receiver but still allows the write.
		if ( !arena && GetGameTitle( ) == jkx::GAME_JK3 && health <= 0 ) {
			gameLocal.Warning( "Q3_SetHealth: setting health on dead NPC '%s'", GetName( ) );
		}
		// SP writes health directly. In particular zero is not a scripted damage event.
		health = points;
		if ( !arena && health > maximum ) {
			spawnArgs.SetInt( "max_health", health );
			spawnArgs.SetInt( "health", health );
		}
	}
	return true;
}

void jkxNPC::Event_SetActor( const char *field, float value ) {
	if ( gameLocal.isMultiplayer && jkx::ScriptHoldTaskJK3MP( *this, field ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !idStr::Icmp( field, "SET_FORWARDMOVE" ) || !idStr::Icmp( field, "SET_RIGHTMOVE" ) ||
		 !idStr::Icmp( field, "SET_XVELOCITY" ) || !idStr::Icmp( field, "SET_YVELOCITY" ) ||
		 !idStr::Icmp( field, "SET_ZVELOCITY" ) || !idStr::Icmp( field, "SET_HEALTH" ) ||
		 !idStr::Icmp( field, "SET_ARMOR" ) || !idStr::Icmp( field, "SET_GRAVITY" ) ||
		 !idStr::Icmp( field, "SET_FRICTION" ) ) {
		idThread::ReturnInt( SetScriptActorValue( field, value ) );
		return;
	}
	if ( gameLocal.isServer && gameLocal.isMultiplayer && gameLocal.world && GetGameTitle( ) == jkx::GAME_JK3 &&
		 !aifl.dead && !idStr::Icmp( field, "SET_SABERACTIVE" ) && ( value == 0.0f || value == 1.0f ) ) {
		idThread::ReturnInt( SaberActiveJK3MP( false, value != 0.0f ) );
		return;
	}
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) != jkx::TITLE_UNSET && !idStr::Icmp( field, "SET_WEAPON" ) ) {
		// Q3_SetWeapon overrides matching even when the requested weapon cannot be equipped.
		spawnArgs.SetBool( "matchPlayerWeapon", false );
	}
	if ( !gameLocal.isMultiplayer && aifl.dead && spawnArgs.GetBool( "authored_kill" ) &&
		 !idStr::Icmp( field, "SET_IGNOREENEMIES" ) && ( value == 0.0f || value == 1.0f ) ) {
		// The common dead scripts finish by setting this flag after KILL.
		combat.fl.ignoreEnemies = value != 0.0f;
		idThread::ReturnInt( 1 );
		return;
	}
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( SetScriptFace( field, value ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !idStr::Icmp( field, "SET_ENEMY_TEAM" ) || !idStr::Icmp( field, "SET_PLAYER_TEAM" ) ) {
		Event_SetActorUnsupported( field, value );
		return;
	}
	const char *rankKey = jkx::ForceRankSP( field, value, AcademyBehavior( ), true );
	if ( rankKey ) {
		jkx::WriteForceRankSP( spawnArgs, field, rankKey, int( value ) );
	} else if ( AcademyBehavior( ) && !idStr::Icmp( field, "SET_FORCE_PUSH_FAKE" ) ) {
		ScriptThrowJK3( false, true );
	} else if ( AcademyBehavior( ) && !idStr::Icmp( field, "SET_FORCE_HEAL" ) && ( value == 0 || value == 1 ) ) {
		if ( value ) {
			spawnArgs.SetBool( "script_force_heal", true );
		} else {
			spawnArgs.Delete( "script_force_heal" );
		}
	} else if ( AcademyBehavior( ) && !idStr::Icmp( field, "SET_DISMEMBER_LIMB" ) && value == jkx::HL_ARM_LT ) {
		// Q3_DismemberLimb forces the cut at the left elbow without
		// rolling for location damage. The normal limb rules still apply.
		const jointHandle_t elbow = animator.GetJointHandle( "lradius" );
		idVec3				point;
		idMat3				axis;
		if ( elbow != INVALID_JOINT && GetJointWorldTransform( elbow, gameLocal.time, point, axis ) ) {
			jkxSeveredLimb::pose_t pose;
			jkxSeveredLimb::Capture( *this, pose );
			jkxSeveredLimb::Detach( *this, pose, jkx::HL_ARM_LT, point );
		}
	} else if ( AcademyBehavior( ) &&
				( !idStr::Icmpn( field, "SET_SABER1BLADE", 15 ) || !idStr::Icmpn( field, "SET_SABER2BLADE", 15 ) ) ) {
		const bool active = !idStr::Icmp( field + 15, "ON" );
		if ( ( !active && idStr::Icmp( field + 15, "OFF" ) ) ||
			 !( value >= 0 && value < 8 && value == int( value ) ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		// Q3_SetSaberBladeActive switches to an owned saber but never grants one.
		if ( !spawnArgs.GetBool( "saber_equipped", IsType( jkxJedi::Type ) ? "1" : "0" ) &&
			 ( !( spawnArgs.GetInt( "npc_weapons" ) & jkx::NPCWeaponBit( jkx::weapon_t::WP_SABER ) ) ||
			   !SetScriptWeaponSP( 100 + int( jkx::weapon_t::WP_SABER ) ) ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const int index = ( field[ 9 ] == '2' ? 8 : 0 ) + int( value );
		idThread::ReturnInt( SetScriptBladeJK3( index, active ) );
		return;
	} else if ( AcademyBehavior( ) && ( jkx::SetThrowRequestJK3( spawnArgs, field, value ) ||
										jkx::SetHeldPowerRequestJK3( spawnArgs, field, value ) ) ) {
		idThread::ReturnInt( 1 );
		return;
	} else if ( AcademyBehavior( ) && !idStr::Icmp( field, "SET_SABER2" ) && value == 0 ) {
		RemoveScriptOffhandJK3( );
		idThread::ReturnInt( 1 );
		return;
	} else if ( idStr::Icmp( field, "SET_SABERACTIVE" ) == 0 && ( value == 0.0f || value == 1.0f ) ) {
		if ( IsType( jkxJedi::Type ) ) {
			idThread::ReturnInt( static_cast<jkxJedi *>( this )->SetSaberActive( value != 0.0f ) );
			return;
		}
		if ( value != 0.0f ) {
			idThread::ReturnInt( 0 );
			return;
		}
		// In the Academy opening this follows WP_NONE on a cinematic actor.
		spawnArgs.SetBool( "saber_active", false );
	} else if ( idStr::Icmp( field, "SET_NO_IMPACT_DAMAGE" ) == 0 ) {
		spawnArgs.SetBool( "no_impact_damage", value != 0 );
		if ( value != 0 ) {
			spawnArgs.Delete( "falling_to_death" );
		}
	} else if ( !idStr::Icmp( field, "SET_NO_PVS_CULL" ) || !idStr::Icmp( field, "SET_RENDER_CULL_RADIUS" ) ) {
		Event_SetActorUnsupported( field, value );
		return;
	} else if ( idStr::Icmp( field, "SET_WIDTH" ) == 0 ) {
		idThread::ReturnInt( SetActorWidth( value ) ? 1 : 0 );
		return;
	} else if ( idStr::Icmp( field, "SET_WALKSPEED" ) == 0 || idStr::Icmp( field, "SET_RUNSPEED" ) == 0 ) {
		if ( !( value >= 0.0f && value <= 2000.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const bool running = idStr::Icmp( field, "SET_RUNSPEED" ) == 0;
		// The zero-to-one assignment in Q3_SetWalkSpeed and Q3_SetRunSpeed
		// is overwritten by the unconditional final assignment in both games.
		spawnArgs.SetInt( running ? "script_run_speed" : "script_walk_speed", int( value ) );
	} else if ( !idStr::Icmp( field, "SET_YAWSPEED" ) ) {
		if ( !( value >= 0 && value <= 360000 ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.SetFloat( "turn_rate", value );
		spawnArgs.SetFloat( "yawSpeed", value );
		move.turnRate = value;
	} else if ( idStr::Icmp( field, "SET_ALT_FIRE" ) == 0 ) {
		if ( value != 0.0f && value != 1.0f ) {
			idThread::ReturnInt( 0 );
			return;
		}
		SetAlternateFire( value != 0.0f );
	} else if ( idStr::Icmp( field, "SET_AIM" ) == 0 ) {
		// An ignored aim order must not abort the remaining script.
		const int aim = jkx::ScriptAimSP( value );
		if ( aim ) {
			spawnArgs.SetInt( "aim", aim );
			spawnArgs.SetFloat( "attack_accuracy", 2.0f * float( 6 - aim ) );
		}
	} else if ( idStr::Icmp( field, "SET_LOCKYAW_OFF" ) == 0 && value == 0.0f ) {
		spawnArgs.SetBool( "yaw_locked", false );
	} else if ( idStr::Icmp( field, "SET_LOCKYAW" ) == 0 ||
				( idStr::Icmp( field, "SET_LOCKYAW_AUTO" ) == 0 && value == 0.0f ) ) {
		if ( !( value >= -360000.0f && value <= 360000.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const float yaw = idStr::Icmp( field, "SET_LOCKYAW_AUTO" ) == 0 ? move.current_yaw : value;
		spawnArgs.SetFloat( "lock_yaw", idMath::AngleNormalize180( yaw ) );
		spawnArgs.SetBool( "yaw_locked", true );
		Turn( );
	} else if ( idStr::Icmp( field, "SET_DPITCH" ) == 0 ) {
		if ( !( value >= -360000.0f && value <= 360000.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const float pitch =
			jkx::ScriptDesiredPitch( idMath::AngleNormalize180( value ), spawnArgs.GetInt( "headPitchRangeUp", "45" ),
									 spawnArgs.GetInt( "headPitchRangeDown", "45" ) );
		spawnArgs.Delete( "view_aim_point" );
		// The SDK's focus elevation is positive up. Outcast's desired pitch is positive down.
		spawnArgs.SetFloat( "view_pitch", -pitch );
		spawnArgs.SetFloat( "face_pitch_command", lookAng.pitch );
		AssignFacingTaskSP( spawnArgs );
	} else if ( idStr::Icmp( field, "SET_DYAW" ) == 0 ) {
		if ( !( value >= -360000.0f && value <= 360000.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.Delete( "view_aim_point" );
		AssignFacingTaskSP( spawnArgs );
		if ( GetEnemy( ) == NULL ) {
			if ( spawnArgs.GetBool( "yaw_locked" ) ) {
				spawnArgs.SetFloat( "lock_yaw", idMath::AngleNormalize180( value ) );
				Turn( );
			} else {
				TurnToward( value );
			}
		}
	} else if ( idStr::Icmp( field, "SET_FOLLOWDIST" ) == 0 ) {
		if ( !( value >= 0.0f && value <= 65536.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		// Q3_GetFloat must see an authored zero. The follower chooses its
		// title's default distance only when it consumes the order.
		spawnArgs.SetFloat( "follow_distance", value );
		ForceTacticalUpdate( );
	} else if ( value == -1 && !idStr::Icmp( field, "SET_BEHAVIOR_STATE" ) ) {
		// In both SP Q3_SetBState implementations an internal-only state
		// misses BSTable. Keep the current behavior, but release noclip.
		SetNoClipOrder( false );
	} else if ( !idStr::Icmp( field, "SET_BEHAVIOR_STATE" ) ||
				( AcademyBehavior( ) && !idStr::Icmp( field, "SET_DEFAULT_BSTATE" ) ) ) {
		if ( !( value >= 1 && value < NumBehaviorOrders && value == int( value ) ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const bool fallback = !idStr::Icmp( field, "SET_DEFAULT_BSTATE" );
		if ( fallback && value > 1 ) {
			spawnArgs.SetInt( "defaultBehavior", int( value ) );
		} else if ( AcademyBehavior( ) && value == 1 ) {
			spawnArgs.Delete( "defaultBehavior" );
		}
		if ( !fallback ) {
			SetBehaviorOrder( int( value ) );
		}
	} else if ( idStr::Icmp( field, "SET_LEADER" ) == 0 && value == 0.0f ) {
		// Release only the old escort movement. A pending ICARUS navgoal
		// still belongs to the script, even when it targets the leader.
		if ( leader && move.goalEntity == leader && !aifl.scripted ) {
			StopMove( MOVE_STATUS_DONE );
		}
		if ( team == AITEAM_MARINE ) {
			spawnArgs.SetBool( "hold_disable_enemy_proximity", true );
		}
		SetLeader( NULL );
	} else if ( !idStr::Icmp( field, "SET_WEAPON" ) ) {
		idThread::ReturnInt( value >= -1 && value <= 100 + int( jkx::weapon_t::WP_BOT_LASER ) &&
							 value == int( value ) && SetScriptWeaponSP( int( value ) ) );
		return;
	} else if ( !idStr::Icmp( field, "SET_ITEM" ) ) {
		const int	order	= value >= 0 && value < 5 && value == int( value ) ? int( value ) : -1;
		const char *counter = jkx::ScriptItemCounterSP( order );
		if ( counter ) {
			const int count = spawnArgs.GetInt( counter );
			const int limit = jkx::ScriptItemLimitSP( order );
			spawnArgs.SetInt( counter, limit == 1 ? 1 : count < limit ? count + 1 : count );
		}
		idThread::ReturnInt( counter != NULL );
		return;
	} else if ( idStr::Icmp( field, "SET_AGGRESSION" ) == 0 ) {
		if ( value >= 1 && value < 6 && jkx::ScriptAggression( int( value ) ) ) {
			spawnArgs.SetInt( "aggression", int( value ) );
		}
	} else if ( !idStr::Icmp( field, "SET_SHOT_SPACING" ) && value >= -600000 && value <= 600000 ) {
		// Q3_SetShotSpacing disables burst mode until the next ChangeWeapon.
		spawnArgs.SetInt( "burstSpacing", int( value ) );
		spawnArgs.Delete( "burstCount" );
		spawnArgs.Delete( "authored_e11_next" );
		CancelEvents( &AI_ScriptedE11Shot );
		CancelEvents( &AI_CombatE11Shot );
	} else if ( !idStr::Icmp( field, "SET_LEAN" ) && ( value == -1 || value == 0 || value == 1 ) ) {
		spawnArgs.SetInt( "script_lean", int( value ) );
	} else if ( idStr::Icmp( field, "SET_SHOOTDIST" ) == 0 ) {
		if ( FLOAT_IS_NAN( value ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.SetFloat( "shootDistance", value );
	} else if ( idStr::Icmp( field, "SET_VISRANGE" ) == 0 || idStr::Icmp( field, "SET_EARSHOT" ) == 0 ) {
		if ( !( value >= 0.0f && value <= 65536.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		if ( idStr::Icmp( field, "SET_VISRANGE" ) == 0 ) {
			combat.visRange = value;
			spawnArgs.SetFloat( "vis_range", value );
			spawnArgs.SetFloat( "visRange", value );
		} else {
			combat.earRange = value;
			spawnArgs.SetFloat( "earRange", value );
			spawnArgs.SetFloat( "earshot", value );
		}
	} else if ( !idStr::Icmp( field, "SET_VIGILANCE" ) ) {
		if ( !( value >= 0 && value <= 65536 ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.SetFloat( "vigilance", value );
	} else if ( !idStr::Icmp( field, "SET_HFOV" ) || !idStr::Icmp( field, "SET_VFOV" ) ) {
		if ( !( value >= 0 && value <= 360 ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		if ( !idStr::Icmp( field, "SET_HFOV" ) ) {
			// Raven's field is a half angle. The SDK caches the cosine of half its full FOV.
			spawnArgs.SetInt( "hfov", int( value ) );
			spawnArgs.SetInt( "fov", 2 * int( value ) );
			SetFOV( 2 * int( value ), spawnArgs.GetFloat( "fovClose", "200" ) );
		} else {
			spawnArgs.SetInt( "vfov", int( value ) );
		}
	} else if ( !idStr::Icmp( field, "SET_ANIM_HOLDTIME_LOWER" ) || !idStr::Icmp( field, "SET_ANIM_HOLDTIME_UPPER" ) ||
				!idStr::Icmp( field, "SET_ANIM_HOLDTIME_BOTH" ) ) {
		const bool torso = idStr::Icmp( field, "SET_ANIM_HOLDTIME_LOWER" ) != 0;
		const bool legs	 = idStr::Icmp( field, "SET_ANIM_HOLDTIME_UPPER" ) != 0;
		if ( !( value >= 0.0f && value <= ( AcademyBehavior( ) ? 1000000.0f : 600000.0f ) ) && value != -1.0f ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const bool accepted = SetAnimHoldTime( torso, legs, int( value ) );
		idThread::ReturnInt( jkx::AssignAnimationTaskSP( spawnArgs, accepted, torso, legs, int( value ) != 0 ) );
		return;
	} else {
		if ( value != 0.0f && value != 1.0f ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const bool enabled = value == 1.0f;
		if ( idStr::Icmp( field, "SET_RUNNING" ) == 0 ) {
			const bool walking = ( ScriptGaitFlags( ) & 2 ) != 0;
			spawnArgs.SetBool( "script_walking", walking );
			move.fl.noWalk = enabled;
			move.fl.noRun  = !spawnArgs.GetBool( "scriptStanceSuspended" ) && jkx::ScriptWalkSP( walking, enabled );
		} else if ( idStr::Icmp( field, "SET_WALKING" ) == 0 ) {
			spawnArgs.SetBool( "script_walking", enabled );
			move.fl.noRun =
				!spawnArgs.GetBool( "scriptStanceSuspended" ) && jkx::ScriptWalkSP( enabled, move.fl.noWalk );
		} else if ( AcademyBehavior( ) && !idStr::Icmp( field, "SET_SHIELDS" ) ) {
			// Q3_SetShields changes permission only. The next cloak request
			// observes it, including the normal decloak timer.
			spawnArgs.SetBool( "npc_shields", enabled );
		} else if ( AcademyBehavior( ) && !idStr::Icmp( field, "SET_CLOAK" ) && IsType( jkxStormtrooper::Type ) &&
					!idStr::Icmp( spawnArgs.GetString( "npc_class" ), "saboteur" ) ) {
			static_cast<jkxStormtrooper *>( this )->SaboteurCloak( enabled );
		} else if ( idStr::Icmp( field, "SET_NO_GROUPS" ) == 0 ) {
			spawnArgs.SetBool( "no_groups", enabled );
		} else if ( idStr::Icmp( field, "SET_GREET_ALLIES" ) == 0 ) {
			// Both games expose this AI flag, but neither runs the old greeting scan.
			spawnArgs.SetBool( "greet_allies", enabled );
		} else if ( idStr::Icmp( field, "SET_NO_RESPONSE" ) == 0 ) {
			spawnArgs.SetBool( "no_response", enabled );
		} else if ( idStr::Icmp( field, "SET_LOOK_FOR_ENEMIES" ) == 0 ) {
			spawnArgs.SetBool( "look_for_enemies", enabled );
			combat.fl.aware = enabled;
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_IGNOREENEMIES" ) == 0 ) {
			combat.fl.ignoreEnemies = enabled;
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_CROUCHED" ) == 0 ) {
			spawnArgs.SetBool( "script_crouched", enabled );
			if ( enabled && ( !CrouchClip( false ) || !CrouchClip( true ) ) ) {
				gameLocal.Warning( "JKX_CROUCH_ANIMATION_UNAVAILABLE on '%s'", GetName( ) );
				idThread::ReturnInt( 1 );
				return;
			}
			// An explicit script command owns the pose independently of a combat point.
			spawnArgs.Delete( "saberDuckUntil" );
			spawnArgs.Delete( "cp_crouched" );
			SetCombatPointCrouch( enabled && !spawnArgs.GetBool( "scriptStanceSuspended" ) );
		} else if ( idStr::Icmp( field, "SET_CHASE_ENEMIES" ) == 0 ) {
			spawnArgs.SetBool( "no_enemy_chase", !enabled );
			if ( !enabled && move.moveCommand == MOVE_TO_ENEMY ) {
				StopMove( MOVE_STATUS_DONE );
			}
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_FIRE_WEAPON" ) == 0 ) {
			spawnArgs.SetBool( "force_fire", enabled );
			if ( !enabled ) {
				CancelScriptedShots( );
				if ( spawnArgs.GetBool( "weapon_charge_forced" ) ) {
					CancelWeaponCharge( );
				}
			}
		} else if ( AcademyBehavior( ) && idStr::Icmp( field, "SET_FIRE_WEAPON_NO_ANIM" ) == 0 ) {
			spawnArgs.SetBool( "fire_weapon_no_anim", enabled );
		} else if ( AcademyBehavior( ) && !idStr::Icmp( field, "SET_SAFE_REMOVE" ) ) {
			spawnArgs.SetBool( "script_safe_remove", enabled );
			if ( CheckRemovalOrder( *this ) && !EventIsPosted( &AI_CheckRemoval ) ) {
				PostEventMS( &AI_CheckRemoval, 0 );
			}
		} else if ( AcademyBehavior( ) && !idStr::Icmp( field, "SET_BOBA_JET_PACK" ) ) {
			// Q3_SetBobaJetPack only drives the paired jets and sound.
			// Flight, gravity and recharge are still owned by JET_FlyStart.
			if ( idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" ) ) {
				gameLocal.Warning( "SET_BOBA_JET_PACK: '%s' is not Boba Fett", GetName( ) );
			} else {
				spawnArgs.SetBool( "script_jet", enabled );
				spawnArgs.Delete( "next_jet1" );
				spawnArgs.Delete( "next_jet2" );
				if ( enabled ) {
					StartSound( "snd_takeoff", SND_CHANNEL_ITEM, 0, false, NULL );
					StartSound( "snd_jet", SND_CHANNEL_BODY, 0, false, NULL );
				} else {
					StopSound( SND_CHANNEL_BODY, false );
					StartSound( "snd_land", SND_CHANNEL_ITEM, 0, false, NULL );
				}
			}
		} else if ( !idStr::Icmp( field, "SET_FACE_MOVEDIR" ) || !idStr::Icmp( field, "SET_FACE_MOVE_DIR" ) ) {
			spawnArgs.SetBool( "face_move_direction", enabled );
		} else if ( idStr::Icmp( field, "SET_USE_SUBTITLES" ) == 0 ) {
			spawnArgs.SetInt( "use_subtitles", enabled ? jkx::USE_SUBTITLES : 0 );
		} else if ( idStr::Icmp( field, "SET_DONTSHOOT" ) == 0 ) {
			spawnArgs.SetBool( "no_npc_shots", enabled );
		} else if ( idStr::Icmp( field, "SET_DONTFIRE" ) == 0 ) {
			spawnArgs.SetBool( "no_ranged_fire", enabled );
			if ( jkx::SuppressChargeSP( enabled, spawnArgs.GetBool( "weapon_charge_forced" ) ) ) {
				CancelWeaponCharge( );
			}
		} else if ( idStr::Icmp( field, "SET_LOCKED_ENEMY" ) == 0 ) {
			spawnArgs.SetBool( "locked_enemy", enabled );
		} else if ( idStr::Icmp( field, "SET_NOTARGET" ) == 0 ) {
			fl.notarget = enabled;
		} else if ( idStr::Icmp( field, "SET_USE_CP_NEAREST" ) == 0 ) {
			ReleaseCombatPoint( );
			spawnArgs.SetBool( "cover_nearest", enabled );
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_FORCED_MARCH" ) == 0 ) {
			spawnArgs.SetBool( "forced_march", enabled );
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_DONT_FLEE" ) == 0 ) {
			spawnArgs.SetBool( "no_flee", enabled );
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_IGNOREALERTS" ) == 0 ) {
			spawnArgs.SetBool( "ignore_alerts", enabled );
		} else if ( idStr::Icmp( field, "SET_IGNOREPAIN" ) == 0 ) {
			spawnArgs.SetBool( "ignore_pain", enabled );
		} else if ( idStr::Icmp( field, "SET_NO_FALLTODEATH" ) == 0 ) {
			spawnArgs.SetBool( "no_fall_to_death", enabled );
		} else if ( idStr::Icmp( field, "SET_NO_KNOCKBACK" ) == 0 ) {
			Event_SetScriptActorValue( field, value );
			return;
		} else if ( idStr::Icmp( field, "SET_UNDYING" ) == 0 ) {
			spawnArgs.SetBool( "script_undying", enabled );
		} else if ( idStr::Icmp( field, "SET_INVINCIBLE" ) == 0 ) {
			spawnArgs.SetBool( "actor_invincible", enabled );
		} else if ( idStr::Icmp( field, "SET_PLAYER_USABLE" ) == 0 ) {
			fl.usable = enabled;
			spawnArgs.SetBool( "actor_player_usable", enabled );
		} else if ( idStr::Icmp( field, "SET_NO_ACROBATICS" ) == 0 ) {
			spawnArgs.SetBool( "no_acrobatics", enabled );
		} else if ( idStr::Icmp( field, "SET_NOAVOID" ) == 0 ) {
			move.fl.ignoreObstacles = enabled;
		} else if ( idStr::Icmp( field, "SET_NO_FORCE" ) == 0 ) {
			spawnArgs.SetBool( "force_immune", enabled );
		} else if ( idStr::Icmp( field, "SET_NO_MINDTRICK" ) == 0 ) {
			spawnArgs.SetBool( "no_mind_trick", enabled );
			if ( enabled ) {
				// Q3_SetNoMindTrick ends confusion, leaving charm's separate
				// allegiance deadline intact. Drop only the matching caster link.
				idEntityPtr<idEntity> caster;
				if ( caster.SetSpawnId( spawnArgs.GetInt( "mind_trick_owner" ) ) && caster.GetEntity( ) &&
					 caster.GetEntity( )->spawnArgs.GetInt( "mind_trick_target" ) == gameLocal.GetSpawnId( this ) ) {
					caster.GetEntity( )->spawnArgs.Delete( "mind_trick_target" );
				}
				spawnArgs.Delete( "mind_trick_owner" );
				spawnArgs.Delete( "mind_trick_until" );
			}
		} else if ( idStr::Icmp( field, "SET_MORELIGHT" ) == 0 ) {
			spawnArgs.SetBool( "script_more_light", enabled );
			if ( spawnArgs.GetBool( "actor_fill_material" ) ) {
				// Raven adds 96 ambient units instead of 32. The opt-in MD5
				// material uses the normalized difference as a diffuse fill.
				SetShaderParm( 10, enabled ? 64.0f / 255.0f : 0.0f );
			}
		} else if ( idStr::Icmp( field, "SET_NO_ALERT_TALK" ) == 0 ) {
			spawnArgs.SetBool( "no_alert_talk", enabled );
		} else if ( idStr::Icmp( field, "SET_NO_COMBAT_TALK" ) == 0 ) {
			combat.fl.noChatter = enabled;
			spawnArgs.SetBool( "no_combat_talk", enabled );
		} else {
			gameLocal.Warning( "JKX_ACTOR_SET_UNSUPPORTED %s: '%s'", GetName( ), field );
			idThread::ReturnInt( 0 );
			return;
		}
	}
	idThread::ReturnInt( 1 );
}

idEntity *jkxNPC::FindNavGoal( idEntity &owner, const char *goalName ) {
	if ( goalName[ 0 ] == '\0' || gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return NULL;
	}
	// Both Q3_SetNavGoal implementations call TAG_GetOrigin2(NULL, name)
	// before G_Find(targetname). Owner-specific ref_tags are not visible here.
	if ( idEntity *tag = idThread::FindTag( goalName ) ) {
		return tag;
	}
	// Keep native markers without Raven waypoint bounds addressable too.
	idEntity *named = NULL;
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity != NULL; entity = entity->spawnNode.Next( ) ) {
		if ( idStr::Icmp( entity->spawnArgs.GetString( "navgoal_name" ), goalName ) == 0 ) {
			return entity;
		}
		if ( !named && !idStr::Icmp( entity->spawnArgs.GetString( "source_targetname" ), goalName ) ) {
			named = entity;
		}
	}
	if ( owner.IsType( jkxNPC::Type ) ) {
		return named;
	}
	return !idStr::Icmp( owner.spawnArgs.GetString( "source_targetname" ), goalName ) ? &owner : NULL;
}

bool jkxNPC::ReachedGoal( const idEntity &goal ) const {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && move.goalEntity.GetEntity( ) == &goal &&
		 ( touchedGoalJK3MP.GetEntity( ) == &goal || physicsObj.GetGroundEntity( ) == &goal ||
		   physicsObj.GetSlideMoveEntity( ) == &goal ) ) {
		return true;
	}
	// Moving goals are actors rather than fixed TAG_Add points. Keep
	// their live radius and allow an arrival inside the actor bounds.
	if ( !goal.spawnArgs.GetInt( "navgoal_half_width" ) && AcademyBehavior( ) ) {
		const float radius = goal.spawnArgs.GetFloat( "navgoal_radius" );
		if ( radius > 0.0f ) {
			const idVec3 &target = goal.GetPhysics( )->GetOrigin( );
			const idVec3  center = physicsObj.GetOrigin( ) - physicsObj.GetGravityNormal( ) * 24.0f;
			return physicsObj.GetAbsBounds( ).ContainsPoint( target ) ||
				   ( target - center ).LengthSqr( ) < Square( radius );
		}
	}
	if ( !gameLocal.isMultiplayer && !goal.spawnArgs.GetInt( "navgoal_half_width" ) && !ScriptNavTag( goal ) &&
		 goal.spawnArgs.FindKey( "source_targetname" ) ) {
		// NPC_Touch records both clients and solid objects, whose centers
		// can remain out of reach even while their hulls are in contact.
		if ( physicsObj.GetSlideMoveEntity( ) == &goal || physicsObj.GetGroundEntity( ) == &goal ) {
			return true;
		}
		const idPhysics &body = *goal.GetPhysics( );
		// Q3_SetNavGoal uses the sum of the square roots of both diameters.
		const float radius = idMath::Sqrt( 2.0f * Max( 0.0f, physicsObj.GetBounds( )[ 1 ].x ) ) +
							 idMath::Sqrt( 2.0f * Max( 0.0f, body.GetBounds( )[ 1 ].x ) );
		idVec3		target = body.GetOrigin( );
		if ( goal.IsType( idActor::Type ) ) {
			target -= body.GetGravityNormal( ) * 24.0f;
		}
		if ( AcademyBehavior( ) ) {
			const idVec3 center = physicsObj.GetOrigin( ) - physicsObj.GetGravityNormal( ) * 24.0f;
			return physicsObj.GetAbsBounds( ).ContainsPoint( target ) ||
				   ( target - center ).LengthSqr( ) < Square( radius );
		}
		return physicsObj.GetAbsBounds( ).IntersectsBounds( idBounds( target ).Expand( float( int( radius ) ) ) );
	}
	return NavGoalOverlapsAt( physicsObj, goal, physicsObj.GetOrigin( ) );
}

bool jkxNPC::NavGoalOverlapsAt( const idPhysics &physics, const idEntity &goal, const idVec3 &origin ) {
	const idVec3			&point	  = goal.GetPhysics( )->GetOrigin( );
	// ref_tag registers a plain radius of 16 with TAG_Add in both games.
	// Only waypoint_navgoal substitutes the default radius of 12.
	const bool				 refTag	  = !gameLocal.isMultiplayer && goal.spawnArgs.GetBool( "ref_tag" );
	const int				 width	  = refTag ? 16 : goal.spawnArgs.GetInt( "navgoal_half_width" );
	const float				 authored = goal.spawnArgs.GetFloat( "navgoal_radius" );
	const jkx::gameVariant_t variant = jkx::GameVariant( physics.GetSelf( )->GetGameTitle( ), gameLocal.isMultiplayer );
	const bool				 academy = variant == jkx::gameVariant_t::JK3SP;
	const int				 radius	  = refTag ? 16 : jkx::NavigationGoalRadius( width, authored );
	if ( variant == jkx::gameVariant_t::JK3MP && authored > 0.0f && ( !width || width == 16 ) &&
		 physics.GetSelf( )->IsType( jkxNPC::Type ) ) {
		// MCG's NAV_HitNavGoal uses distance near walls where a hull trace
		// cannot reach the center. Only grounded movers get step tolerance.
		const jkxNPC *actor = static_cast<const jkxNPC *>( physics.GetSelf( ) );
		idVec3		  delta = point - ( origin - physics.GetGravityNormal( ) * 24.0f );
		delta.z				= jkx::NavigationHeightJK3MP( actor->FlyingCreature( ), delta.z );
		return jkx::NavigationGoalDistance( variant, delta.LengthSqr( ), int( authored ) );
	}
	if ( width == 16 && ( academy || authored != 0.0f ) ) {
		// NAV_HitNavGoal uses distance for manually sized goals against
		// walls. The pinned Outcast source uses the full origin difference.
		const idVec3 center = origin - physics.GetGravityNormal( ) * 24.0f;
		if ( jkx::NavigationGoalDistance( variant, ( point - center ).LengthSqr( ), radius ) ) {
			return true;
		}
		// Academy STEER::Reached also accepts the point inside the actor.
		return academy && physics.GetAbsBounds( ).Translate( origin - physics.GetOrigin( ) ).ContainsPoint( point );
	}
	if ( !width && authored > 0.0f ) {
		return ( point - origin ).LengthSqr( ) <= Square( authored );
	}
	const idBounds bounds	   = idBounds( point ).Expand( float( radius ) );
	const idBounds actorBounds = physics.GetAbsBounds( ).Translate( origin - physics.GetOrigin( ) );
	return actorBounds.IntersectsBounds( bounds );
}

bool jkxNPC::NavGoalOverlapDestination( const idEntity &goal, idVec3 &destination, int &destinationArea ) const {
	const idClipModel *clip = physicsObj.GetClipModel( );
	if ( aas == NULL || clip == NULL || move.moveType == MOVETYPE_FLY ||
		 physicsObj.GetGravityNormal( ) != idVec3( 0.0f, 0.0f, -1.0f ) ) {
		return false;
	}
	const idVec3 &start		= physicsObj.GetOrigin( );
	const int	  startArea = PointReachableAreaNum( start );
	if ( startArea == 0 ) {
		return false;
	}

	// Only try nearby floors, preserving the original marker as the task's completion volume.
	const idVec3 &marker = goal.GetPhysics( )->GetOrigin( );
	for ( int ring = 0; ring <= 32; ring += 4 ) {
		for ( int x = -ring; x <= ring; x += 4 ) {
			for ( int y = -ring; y <= ring; y += 4 ) {
				if ( idMath::Abs( x ) != ring && idMath::Abs( y ) != ring ) {
					continue;
				}
				const idVec3 probe = marker + idVec3( x, y, 1.0f );
				trace_t		 floor;
				gameLocal.TracePoint( this, floor, probe, probe - idVec3( 0.0f, 0.0f, 64.0f ),
									  MASK_MONSTERSOLID & ~CONTENTS_BODY, this );
				if ( floor.fraction >= 1.0f || floor.c.normal.z < 0.7f ) {
					continue;
				}
				const idVec3 candidate = floor.endpos + idVec3( 0.0f, 0.0f, 0.25f );
				if ( !NavGoalOverlapsAt( physicsObj, goal, candidate ) ) {
					continue;
				}
				const int area = aas->PointAreaNum( candidate );
				if ( area == 0 || area != PointReachableAreaNum( candidate ) ||
					 gameLocal.Contents( this, candidate, clip, physicsObj.GetAxis( ), MASK_MONSTERSOLID, this ) !=
						 0 ) {
					continue;
				}
				aasPath_t path;
				if ( PathToGoal( path, startArea, start, area, candidate ) ) {
					destination		= candidate;
					destinationArea = area;
					return true;
				}
			}
		}
	}
	return false;
}

static const idDoor *VerticalLift( const idEntity *entity ) {
	if ( entity == NULL || !entity->IsType( idDoor::Type ) || !entity->spawnArgs.GetBool( "unpadded_travel" ) ||
		 entity->spawnArgs.GetFloat( "movedir" ) != -2.0f ) {
		return NULL;
	}
	return static_cast<const idDoor *>( entity );
}

static bool IsMovingLift( const idDoor *lift ) {
	if ( lift == NULL ) {
		return false;
	}
	const moverState_t state = lift->GetMoverState( );
	return state != MOVER_POS1 && state != MOVER_POS2;
}

// A scripted NPC must reach the authored touch trigger before this door opens.
static bool DoorHasApproachTrigger( const idAI &actor, const idDoor &door, const idBounds &approachBounds ) {
	// Academy navigation checks MOVER_GOODIE before committing to a route.
	// Only the player receives supply keys from pickups and corpse touches.
	if ( jkx::CampaignTitle( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::GAME_JK3 &&
		 *door.spawnArgs.GetString( "supply_inventory_name" ) && !door.spawnArgs.GetBool( "supply_opened" ) ) {
		return false;
	}
	const char *target = door.spawnArgs.GetString( "source_targetname" );
	if ( !*target ) {
		return door.HasDoorTrigger( );
	}
	idEntity *triggers[ 32 ];
	const int count = gameLocal.EntitiesTouchingBounds( &actor, approachBounds, CONTENTS_TRIGGER, triggers, 32 );
	for ( int i = 0; i < count; ++i ) {
		const idEntity *trigger = triggers[ i ];
		const idDict   &args	= trigger->spawnArgs;
		if ( ( !args.GetBool( "npc_touch" ) && !args.GetBool( "actor_touch" ) ) || args.GetBool( "inactive" ) ||
			 args.GetBool( "require_use" ) ||
			 ( idStr::Icmp( args.GetString( "source_target" ), target ) &&
			   idStr::Icmp( jkx::DoorTriggerTarget2( args ), target ) ) ) {
			continue;
		}
		if ( jkx::TriggerActorSP( *trigger, actor ) ) {
			return true;
		}
	}
	return false;
}

bool jkxNPC::DirectNavGoalDestination( const idEntity &goal, idVec3 &destination ) const {
	const idVec3 &start	   = physicsObj.GetOrigin( );
	const idVec3 &marker   = goal.GetPhysics( )->GetOrigin( );
	const float	  step	   = physicsObj.GetMaxStepHeight( );
	const float	  distance = ( marker.ToVec2( ) - start.ToVec2( ) ).Length( );
	if ( distance > 384.0f || step <= 0.0f || idMath::Fabs( marker.z - start.z ) > 64.0f ||
		 physicsObj.GetGravityNormal( ) != idVec3( 0.0f, 0.0f, -1.0f ) ) {
		return false;
	}
	trace_t		 fromFloor;
	trace_t		 toFloor;
	const idVec3 rise( 0.0f, 0.0f, step );
	gameLocal.TracePoint( this, fromFloor, start + rise, start - rise, MASK_MONSTERSOLID, this );
	gameLocal.TracePoint( this, toFloor, marker + rise, marker - idVec3( 0.0f, 0.0f, 64.0f ), MASK_MONSTERSOLID,
						  ScriptNavTag( goal ) ? this : &goal );
	if ( fromFloor.fraction == 1.0f || toFloor.fraction == 1.0f ||
		 idMath::Fabs( toFloor.endpos.z - fromFloor.endpos.z ) > step ) {
		return false;
	}
	const idDoor *fromLift = VerticalLift( gameLocal.GetTraceEntity( fromFloor ) );
	const idDoor *toLift   = VerticalLift( gameLocal.GetTraceEntity( toFloor ) );
	// An AAS seam can separate adjacent walkable floors, including lift landings.
	if ( IsMovingLift( fromLift ) || IsMovingLift( toLift ) ) {
		return false;
	}
	destination = toFloor.endpos;
	destination.z += 0.25f;
	trace_t sweep;
	gameLocal.Translation( this, sweep, start + rise, destination + rise, physicsObj.GetClipModel( ),
						   physicsObj.GetAxis( ), MASK_MONSTERSOLID, this );
	idVec3 supportEnd = destination;
	if ( sweep.fraction < 1.0f && gameLocal.GetTraceEntity( sweep ) == &goal ) {
		supportEnd = sweep.endpos - rise;
	} else if ( sweep.fraction < 1.0f ) {
		idEntity *blocker = gameLocal.GetTraceEntity( sweep );
		if ( blocker == NULL || !blocker->IsType( idDoor::Type ) ) {
			return false;
		}
		idDoor		  &door		= *static_cast<idDoor *>( blocker );
		const idVec3   contact	= sweep.endpos - rise;
		const idBounds approach = physicsObj.GetAbsBounds( ).Translate( contact - start );
		idDoor		  &master	= jkx::DoorMaster( door );
		if ( VerticalLift( &door ) != NULL ||
			 !jkx::EntIsUnlockedDoor( master, master.GetGameTitle( ) == jkx::GAME_JK3 ) ||
			 !DoorHasApproachTrigger( *this, master, approach ) ) {
			return false;
		}
		supportEnd = contact;
	}
	// Validate footing up to the door. Once it opens, the next poll checks beyond it.
	const int samples = 1 + int( ( supportEnd - start ).ToVec2( ).Length( ) / 8.0f );
	for ( int i = 1; i <= samples; ++i ) {
		const idVec3 point = start + ( supportEnd - start ) * ( float( i ) / samples );
		trace_t		 support;
		gameLocal.TracePoint( this, support, point + rise, point - rise, MASK_MONSTERSOLID, this );
		if ( support.fraction == 1.0f || support.c.normal.z < 0.7f ) {
			return false;
		}
	}
	return true;
}

static bool IsNavPlatform( const idEntity *entity ) {
	if ( !entity ) {
		return false;
	}
	if ( VerticalLift( entity ) ) {
		return true;
	}
	return entity->IsType( idMover::Type ) && entity->spawnArgs.GetBool( "scripted_mover" );
}

bool jkxNPC::MovingWithUpperAnim( ) const {
	// Torso_ScriptedAnim services both timers, including a lower-only hold.
	return aifl.scripted && spawnArgs.GetBool( "navgoal_combat" ) && !jkx::ReadAnimationHold( spawnArgs ).Done( );
}

bool jkxNPC::BeginNavGoal( bool endWithIdle ) {
	const jkx::animationHold_t hold		 = jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time );
	const bool				   keepHold =
		aifl.scripted && !hold.Done( ) && torsoAnim.GetStateThread( ).CurrentStateIs( "Torso_ScriptedAnim" );
	if ( !ScriptedBegin( endWithIdle ) ) {
		return false;
	}
	spawnArgs.SetBool( "navgoal_combat", true );
	if ( keepHold ) {
		jkx::WriteAnimationHold( spawnArgs, hold );
		torsoAnim.idleAnim = false;
	}
	return true;
}

void jkxNPC::Event_StartNavGoal( const char *goalName ) {
	const bool cancel = !idStr::Icmp( goalName, "null" );
	idEntity  *goal	  = cancel ? NULL : FindNavGoal( *this, goalName );
	if ( aifl.dead || gameLocal.isMultiplayer || !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ||
		 ( !goal && !cancel ) ) {
		gameLocal.Warning( "JKX_NAVGOAL_INVALID %s: '%s'", GetName( ), goalName );
		idThread::ReturnInt( -1 );
		return;
	}
	// Q3_TaskIDSet completes the previous navigation task. Keep the
	// current name for translated joins, including a join after a save.
	jkx::AssignMoveTask( spawnArgs );
	spawnArgs.SetInt( "navgoal_owner_id", goal ? gameLocal.GetSpawnId( goal ) : 0 );
	spawnArgs.Delete( "navgoal_arrived" );
	spawnArgs.Delete( "navgoal_resume" );
	spawnArgs.Set( "navgoal_task", goalName );
	spawnArgs.Delete( "navgoal_riding_goal" );
	spawnArgs.Delete( "navgoal_platform" );
	spawnArgs.Delete( "navgoal_landing_retry" );
	spawnArgs.Delete( "navgoal_riding_until" );
	spawnArgs.Delete( "noClipCompletedGoal" );
	if ( cancel ) {
		if ( spawnArgs.FindKey( "jumpGoal" ) ) {
			ClearJumpOrder( );
		}
		spawnArgs.Delete( "jumpCompletedGoal" );
		spawnArgs.Delete( "noClipGoal" );
		if ( !aifl.scripted || spawnArgs.GetBool( "navgoal_combat" ) ) {
			// Let State_ScriptedStop resume tactics after any independent
			// upper-body task. Clearing the goal never cancels that task.
			StopMove( MOVE_STATUS_DONE );
			ForceTacticalUpdate( );
		}
		idThread::ReturnInt( 1 );
		return;
	}
	const bool wait = jkx::WaitForNavGoalSP( AcademyBehavior( ), ScriptNavTag( *goal ) );
	if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_jump" ) ) {
		ClearJumpOrder( );
		spawnArgs.Delete( "jumpCompletedGoal" );
		spawnArgs.SetInt( "jumpGoal", gameLocal.GetSpawnId( goal ) );
		idThread::ReturnInt( wait ? 0 : 1 );
		return;
	}
	if ( spawnArgs.FindKey( "noClipPreviousMoveType" ) ) {
		spawnArgs.SetInt( "noClipGoal", gameLocal.GetSpawnId( goal ) );
		idThread::ReturnInt( !wait || goal == this || ReachedGoal( *goal ) ? 1 : 0 );
		return;
	}
	// A new goal supersedes the old order even when no travel is required.
	if ( goal == this || ReachedGoal( *goal ) ) {
		StopMove( MOVE_STATUS_DONE );
		idThread::ReturnInt( 1 );
		return;
	}
	// The platform itself is dynamic and has no baked AAS. Keep the
	// task pending until a safe step onto the static landing is available.
	idEntity *ground = physicsObj.GetGroundEntity( );
	if ( DebugActions( ) ) {
		idVec3 destination;
		gameLocal.Printf( "NPC_NAV_START t=%d actor=%s goal=%s start=(%s) ground=%s direct=%d\n", gameLocal.time,
						  GetName( ), goalName, physicsObj.GetOrigin( ).ToString( ),
						  ground ? ground->GetName( ) : "none", int( DirectNavGoalDestination( *goal, destination ) ) );
	}
	if ( wait && IsNavPlatform( ground ) ) {
		idVec3 landing;
		if ( DirectNavGoalDestination( *goal, landing ) && BeginNavGoal( true ) ) {
			if ( StartMove( MOVE_TO_POSITION_DIRECT, landing, 0, goal, NULL, 1.0f ) ) {
				if ( !MovingWithUpperAnim( ) ) {
					SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
				}
				SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
				SetState( "State_ScriptedMove" );
				PostState( "State_ScriptedStop" );
				idThread::ReturnInt( 0 );
				return;
			}
		}
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.SetInt( "navgoal_riding_goal", gameLocal.GetSpawnId( goal ) );
		spawnArgs.SetInt( "navgoal_platform", gameLocal.GetSpawnId( ground ) );
		spawnArgs.SetInt( "navgoal_riding_until", gameLocal.time + SEC2MS( ai_scriptedMoveTimeout.GetFloat( ) ) );
		idThread::ReturnInt( 0 );
		return;
	}
	// Ground actors can retry a blocked direct or waypoint route in
	// State_ScriptedMove, even when this map has no baked AAS.
	if ( !aas && move.moveType != MOVETYPE_ANIM ) {
		idVec3 next;
		if ( !DirectNavGoalDestination( *goal, next ) &&
			 !jkx::WaypointRoute( *this, physicsObj.GetOrigin( ), goal->GetPhysics( )->GetOrigin( ), next ) ) {
			gameLocal.Warning( "JKX_NAVGOAL_NO_ROUTE %s: '%s'", GetName( ), goalName );
			idThread::ReturnInt( -1 );
			return;
		}
	}
	// Use native movement and let the authored volume determine arrival.
	ScriptedMove( goal, 1.0f, true, true );
	if ( wait ) {
		Event_NavGoalStatus( goalName );
	} else {
		idThread::ReturnInt( 1 );
	}
}

void jkxNPC::Event_NavGoalStatus( const char *goalName ) {
	if ( !aifl.dead && idStr::Icmp( spawnArgs.GetString( "navgoal_task", goalName ), goalName ) ) {
		// A replaced waiter must not stop or retry the new move.
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !aifl.dead && spawnArgs.GetBool( "navgoal_arrived" ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	// Preserve the receiver chosen at dispatch across a rename, deletion
	// or inserted script. Only older saves need a fresh lookup by name.
	idEntityPtr<idEntity> submitted;
	submitted.SetSpawnId( spawnArgs.GetInt( "navgoal_owner_id" ) );
	idEntity *goal = spawnArgs.FindKey( "navgoal_owner_id" ) ? submitted.GetEntity( ) : FindNavGoal( *this, goalName );
	if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_jump" ) ) {
		if ( !goal || aifl.dead ) {
			idThread::ReturnInt( -1 );
		} else if ( gameLocal.GetSpawnId( goal ) == spawnArgs.GetInt( "jumpCompletedGoal" ) ) {
			idThread::ReturnInt( 1 );
		} else {
			idThread::ReturnInt( gameLocal.GetSpawnId( goal ) == spawnArgs.GetInt( "jumpGoal" ) ? 0 : -1 );
		}
		return;
	}
	if ( spawnArgs.FindKey( "noClipPreviousMoveType" ) ) {
		if ( goal && !aifl.dead && gameLocal.GetSpawnId( goal ) == spawnArgs.GetInt( "noClipCompletedGoal" ) ) {
			idThread::ReturnInt( 1 );
		} else if ( !goal || aifl.dead || gameLocal.GetSpawnId( goal ) != spawnArgs.GetInt( "noClipGoal" ) ) {
			idThread::ReturnInt( -1 );
		} else {
			idThread::ReturnInt( ReachedGoal( *goal ) ? 1 : 0 );
		}
		return;
	}
	const int ridingGoal = spawnArgs.GetInt( "navgoal_riding_goal" );
	if ( ridingGoal != 0 && goal != NULL && gameLocal.GetSpawnId( goal ) == ridingGoal ) {
		idEntityPtr<idEntity> platform;
		platform.SetSpawnId( spawnArgs.GetInt( "navgoal_platform" ) );
		const idEntity *mover		= platform.GetEntity( );
		const int		deadline	= spawnArgs.GetInt( "navgoal_riding_until" );
		const bool		landingMove = move.moveCommand == MOVE_TO_POSITION_DIRECT && move.fl.moving;
		const bool onPlatform = mover != NULL && mover->GetPhysics( )->GetAbsBounds( ).Expand( 4.0f ).ContainsPoint(
													 physicsObj.GetOrigin( ) );
		if ( !aifl.dead && ( onPlatform || landingMove ) &&
			 ( ai_scriptedMoveTimeout.GetFloat( ) <= 0.0f || gameLocal.time < deadline ) ) {
			if ( !landingMove && mover->GetPhysics( )->GetLinearEndTime( ) <= gameLocal.time &&
				 spawnArgs.GetInt( "navgoal_landing_retry" ) <= gameLocal.time ) {
				spawnArgs.SetInt( "navgoal_landing_retry", gameLocal.time + 250 );
				idVec3 goalPoint = goal->GetPhysics( )->GetOrigin( );
				goal->GetFloorPos( 64.0f, goalPoint );
				const int	 goalArea = PointReachableAreaNum( goalPoint );
				const idVec3 start	  = physicsObj.GetOrigin( );
				const idVec3 rise	  = -physicsObj.GetGravityNormal( ) * physicsObj.GetMaxStepHeight( );
				// Search in rings for a nearby landing that actually leads to the goal.
				for ( int radius = 24; radius <= 256 && !move.fl.moving; radius += 8 ) {
					for ( int direction = 0; direction < 16 && !move.fl.moving; ++direction ) {
						const idVec3 probe = start + idAngles( 0.0f, direction * 22.5f, 0.0f ).ToForward( ) * radius;
						trace_t		 floor;
						gameLocal.TracePoint( this, floor, probe + rise, probe - rise,
											  MASK_MONSTERSOLID & ~CONTENTS_BODY, this );
						if ( floor.fraction >= 1.0f || floor.c.normal.z < 0.7f ||
							 floor.c.entityNum != ENTITYNUM_WORLD ) {
							continue;
						}
						const idVec3 landing = floor.endpos + idVec3( 0.0f, 0.0f, 0.25f );
						const int	 area	 = aas ? aas->PointAreaNum( landing ) : 0;
						aasPath_t	 path;
						if ( !PathToGoal( path, area, landing, goalArea, goalPoint ) ) {
							continue;
						}
						trace_t sweep;
						gameLocal.Translation( this, sweep, start + rise, landing + rise, physicsObj.GetClipModel( ),
											   physicsObj.GetAxis( ), MASK_MONSTERSOLID, this );
						if ( sweep.fraction < 1.0f ) {
							continue;
						}
						// Check that the hull can walk there without crossing a gap.
						bool supported = true;
						for ( int step = 8; step < radius; step += 8 ) {
							const idVec3 point = start + ( landing - start ) * ( float( step ) / radius );
							trace_t		 support;
							gameLocal.TracePoint( this, support, point + rise, point - rise,
												  MASK_MONSTERSOLID & ~CONTENTS_BODY, this );
							if ( support.fraction >= 1.0f || support.c.normal.z < 0.7f ) {
								supported = false;
								break;
							}
						}
						if ( supported ) {
							const int retryTime	 = spawnArgs.GetInt( "navgoal_landing_retry" );
							const int platformId = platform.GetSpawnId( );
							ScriptedBegin( true );
							spawnArgs.SetInt( "navgoal_riding_goal", ridingGoal );
							spawnArgs.SetInt( "navgoal_platform", platformId );
							spawnArgs.SetInt( "navgoal_riding_until", deadline );
							spawnArgs.SetInt( "navgoal_landing_retry", retryTime );
							StartMove( MOVE_TO_POSITION_DIRECT, landing, 0, NULL, NULL, 4.0f );
							SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
							SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
							SetState( "State_ScriptedMove" );
						}
					}
				}
			}
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.Delete( "navgoal_riding_goal" );
		spawnArgs.Delete( "navgoal_platform" );
		spawnArgs.Delete( "navgoal_landing_retry" );
		spawnArgs.Delete( "navgoal_riding_until" );
		if ( !aifl.dead && !ReachedGoal( *goal ) ) {
			ScriptedMove( goal, 1.0f, true, true );
		}
	}
	if ( goal != NULL && !aifl.dead ) {
		if ( goal == this ) {
			idThread::ReturnInt( 1 );
			return;
		}
		if ( ReachedGoal( *goal ) ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "NPC_NAV_REACHED actor=%s goal=%s\n", GetName( ), goalName );
			}
			spawnArgs.SetBool( "navgoal_arrived", true );
			if ( aifl.scripted && move.goalEntity.GetEntity( ) == goal ) {
				ClearMoveGoalSP( );
			}
			idThread::ReturnInt( 1 );
			return;
		}
		if ( spawnArgs.GetBool( "navgoal_resume" ) ) {
			if ( aifl.scripted ) {
				idThread::ReturnInt( 0 );
				return;
			}
			spawnArgs.Delete( "navgoal_resume" );
			ScriptedMove( goal, 1.0f, true, true );
		}
		if ( aifl.scripted && !move.fl.done && move.goalEntity.GetEntity( ) == goal ) {
			idVec3 destination;
			if ( move.moveCommand != MOVE_TO_POSITION_DIRECT || DirectNavGoalDestination( *goal, destination ) ) {
				idThread::ReturnInt( 0 );
				return;
			}
			// A temporary obstacle can interrupt the direct leg. Preserve
			// the SDK watchdog while State_ScriptedMove retries the route.
			const idVec3 lastOrigin = move.lastMoveOrigin;
			const int	 lastTime	= move.lastMoveTime;
			const float	 range		= move.range;
			StopMove( MOVE_STATUS_WAITING );
			move.lastMoveOrigin = lastOrigin;
			move.lastMoveTime	= lastTime;
			move.goalEntity		= goal;
			move.range			= range;
			move.fl.done		= false;
			idThread::ReturnInt( 0 );
			return;
		}
	}
	gameLocal.Warning( "JKX_NAVGOAL_UNREACHED %s: '%s'", GetName( ), goalName );
	idThread::ReturnInt( -1 );
}

bool jkxNPC::StartFallbackMove( idEntity &goal, float minDist ) {
	idVec3 destination;
	int	   destinationArea;
	if ( NavGoalOverlapDestination( goal, destination, destinationArea ) ) {
		return StartMove( MOVE_TO_POSITION, destination, destinationArea, &goal, NULL, minDist );
	} else if ( DirectNavGoalDestination( goal, destination ) ) {
		return StartMove( MOVE_TO_POSITION_DIRECT, destination, 0, &goal, NULL, minDist );
	}
	return false;
}

// PM_InKnockDown includes timed get-ups. The five falling poses count even after the timer expires.
// PM_CrouchAnim in Outcast SP.
bool jk2::CrouchPose( const char *clip ) {
	static const char *const poses[] = { "BOTH_SIT1",
										 "BOTH_SIT2",
										 "BOTH_SIT3",
										 "BOTH_SIT2TO3",
										 "BOTH_SIT3TO1",
										 "BOTH_SIT3TO2",
										 "BOTH_SIT4TO5",
										 "BOTH_SIT4TO6",
										 "BOTH_SIT5TO4",
										 "BOTH_SIT5TO6",
										 "BOTH_SIT6TO4",
										 "BOTH_SIT6TO5",
										 "BOTH_SIT7",
										 "BOTH_CROUCH1",
										 "BOTH_CROUCH1IDLE",
										 "BOTH_CROUCH1WALK",
										 "BOTH_CROUCH1WALKBACK",
										 "BOTH_CROUCH2IDLE",
										 "BOTH_CROUCH2TOSTAND1",
										 "BOTH_CROUCH3",
										 "BOTH_KNEES1",
										 "LEGS_CRLEAN_LEFT1",
										 "LEGS_CRLEAN_RIGHT1",
										 "BOTH_CROUCHATTACKBACK1" };
	for ( const char *name : poses ) {
		if ( !idStr::Icmp( name, clip ) ) {
			return true;
		}
	}
	return false;
}

bool jk2::InKnockdown( const idAnimBlend &legs, int now ) {
	const char				*clip	 = legs.AnimFullName( );
	static const char *const falls[] = {
		"BOTH_KNOCKDOWN1", "BOTH_KNOCKDOWN2", "BOTH_KNOCKDOWN3", "BOTH_KNOCKDOWN4", "BOTH_KNOCKDOWN5",
	};
	for ( const char *name : falls ) {
		if ( !idStr::Icmp( clip, name ) ) {
			return true;
		}
	}
	if ( legs.GetEndTime( ) > now ) {
		static const char *const getups[] = {
			"BOTH_GETUP1",		   "BOTH_GETUP2",		   "BOTH_GETUP3",		   "BOTH_GETUP4",
			"BOTH_GETUP5",		   "BOTH_GETUP_CROUCH_F1", "BOTH_GETUP_CROUCH_B1", "BOTH_FORCE_GETUP_F1",
			"BOTH_FORCE_GETUP_F2", "BOTH_FORCE_GETUP_B1",  "BOTH_FORCE_GETUP_B2",  "BOTH_FORCE_GETUP_B3",
			"BOTH_FORCE_GETUP_B4", "BOTH_FORCE_GETUP_B5",  "BOTH_FORCE_GETUP_B6",
		};
		for ( const char *name : getups ) {
			if ( !idStr::Icmp( clip, name ) ) {
				return true;
			}
		}
	}
	return false;
}

void jkxNPC::ChangeWeaponSP( const char *attackName ) {
	// ChangeWeapon resets even when a script reissues the same weapon.
	// Ammo stays in the shared ammoIndex pool and is read on the next shot.
	// A burst queued before a switch must not resume on switching back.
	CancelWeaponCharge( );
	CancelScriptedShots( );
	CancelEvents( &AI_CombatE11Shot );
	spawnArgs.Delete( "authored_e11_next" );
	spawnArgs.Delete( "shotTime" );
	spawnArgs.Delete( "burstCount" );
	spawnArgs.Delete( "burstSpacing" );
	if ( attackName ) {
		spawnArgs.Set( "weapon_attack", attackName );
	}
}

bool jkxNPC::EquipBlaster( bool pistol ) {
	const char *attachmentDef =
		pistol ? spawnArgs.GetString( "pistol_attachment" )
			   : spawnArgs.GetString( "blaster_attachment", spawnArgs.GetString( "def_attach_e11", "e11_held" ) );
	const idDict *weaponDef = gameLocal.FindEntityDefDict( attachmentDef, false );
	if ( weaponDef == NULL || !weaponDef->GetBool( "weapon_attachment" ) ||
		 animator.GetJointHandle( weaponDef->GetString( "joint" ) ) == INVALID_JOINT ||
		 gameLocal.FindEntityDefDict( spawnArgs.GetString( pistol ? "def_attack_bryar" : "def_attack_e11" ), false ) ==
			 NULL ||
		 actionRangedAttack.fl.disabled || actionRangedAttack.anims.Num( ) == 0 ) {
		gameLocal.Warning( "JKX_BLASTER_UNAVAILABLE on '%s'", GetName( ) );
		return false;
	}
	idEntity *held = NULL;
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *attachment = attachments[ i ].ent.GetEntity( );
		if ( attachment != NULL && attachment->GetBindMaster( ) == this && !attachment->EventIsPosted( &EV_Remove ) &&
			 idStr::Icmp( attachment->GetEntityDefName( ), attachmentDef ) == 0 ) {
			held = attachment;
			break;
		}
	}
	if ( !held ) {
		idDict args;
		args.Set( "classname", attachmentDef );
		args.SetBool( "no_touch", true );
		args.SetBool( "dropToFloor", false );
		idEntity *attachment = NULL;
		if ( !gameLocal.SpawnEntityDef( args, &attachment ) || attachment == NULL ) {
			return false;
		}
		Attach( attachment );
		held = attachment;
	}
	ReleasePickupSaber( );
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *other = attachments[ i ].ent.GetEntity( );
		if ( other && other != held && other->GetBindMaster( ) == this &&
			 other->spawnArgs.GetBool( "weapon_attachment" ) ) {
			other->Hide( );
		}
	}
	held->Show( );
	if ( pistol ) {
		// The Academy pistol shares a Bryar projectile but has its own cost
		// and cadence. Existing campaign declarations name the shared bolt.
		held->spawnArgs.Set( "muzzle_attack", "blaster_pistol" );
		if ( !spawnArgs.FindKey( "def_attack_blaster_pistol" ) ) {
			spawnArgs.Set( "def_attack_blaster_pistol", spawnArgs.GetString( "def_attack_bryar" ) );
		}
	}
	ChangeWeaponSP( pistol ? "blaster_pistol" : "e11" );
	spawnArgs.SetBool( "weapon_none", false );
	ForceTacticalUpdate( );
	return true;
}

bool jkxNPC::CanRecoverWeapon( ) const {
	if ( !jkx::CanPickUpWeapons( spawnArgs.GetString( "npc_class" ), AcademyBehavior( ) ) ) {
		return false;
	}
	return health > 0 && !aifl.dead && spawnArgs.GetBool( "weapon_none" ) &&
		   spawnArgs.GetBool( "can_pickup_weapons", "1" ) && enemy.ent && enemy.ent->health > 0 &&
		   GetPainDebounceTime( ) < gameLocal.time && spawnArgs.GetInt( "surrenderTime" ) < gameLocal.time &&
		   !ForcedMarch( );
}

// The Q4 collision manager tests initial overlap on a stationary trace.
bool jk2::TraceMovementHull( idAI &actor, trace_t &trace, const idVec3 &start, const idVec3 &end, const idBounds &hull,
							 int mask ) {
	if ( gameLocal.TraceBounds( &actor, trace, start, start, hull, mask, &actor ) ) {
		return true;
	}
	gameLocal.TraceBounds( &actor, trace, start, end, hull, mask, &actor );
	return false;
}

static bool EligibleDrop( const idItem &item ) {
	const int droppedAt = item.spawnArgs.GetInt( "npcDropTime", "-1" );
	idEntityPtr<idEntity> owner;
	owner.SetSpawnId( item.spawnArgs.GetInt( "dropOwner" ) );
	const bool fromPlayer = owner.GetEntity( ) && owner.GetEntity( )->IsType( idPlayer::Type );
	return droppedAt >= 0 && jkx::CanRecoverDrop( gameLocal.time - droppedAt, fromPlayer );
}

static jkx::weapon_t PickupWeapon( const idItem &item, bool academy ) {
	const arsenalPickupPolicy_t *policy		= ArsenalPickupPolicy( item.spawnArgs.GetInt( "arsenal_slot" ) );
	const char					*definition = policy ? policy->weapon : item.spawnArgs.GetString( "inv_weapon" );
	const jkx::weapon_t			 weapon		= jkxWeaponFire::FromDefinition( definition );
	if ( academy && ( weapon == jkx::weapon_t::WP_BLASTER_PISTOL || weapon == jkx::weapon_t::WP_CONCUSSION ) ) {
		return weapon;
	}
	if ( weapon != jkx::weapon_t::WP_STUN_BATON &&
		 ( weapon < jkx::weapon_t::WP_BRYAR_PISTOL || weapon > jkx::weapon_t::WP_ROCKET_LAUNCHER ) ) {
		return jkx::weapon_t::WP_NONE;
	}
	return weapon;
}

static jkx::weapon_t RecoverableWeapon( const idItem &item, bool academy ) {
	return EligibleDrop( item ) && item.CanPickUp( ) ? PickupWeapon( item, academy ) : jkx::weapon_t::WP_NONE;
}

// Sleep and scripted wait can release an actor before State_Combat starts its channels.
void jkxNPC::EnsureOrderLocomotion( ) {
	if ( legsAnim.GetStateThread( ).IsIdle( ) ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
	}
	if ( torsoAnim.GetStateThread( ).IsIdle( ) ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
	}
}

bool jkxNPC::UpdateWeaponGoal( ) {
	const bool academy = AcademyBehavior( );
	const bool fleeing = FleeingJK3( );
	const int pending = spawnArgs.GetInt( "weaponPickupGoal" );
	if ( pending ) {
		idEntityPtr<idItem> item;
		item.SetSpawnId( pending );
		if ( item.GetEntity( ) && move.goalEntity == item.GetEntity( ) && move.fl.moving &&
			 RecoverableWeapon( *item.GetEntity( ), AcademyBehavior( ) ) != jkx::weapon_t::WP_NONE &&
			 CanRecoverWeapon( ) ) {
			return true;
		}
		if ( !aifl.scripted && move.goalEntity.GetSpawnId( ) == pending ) {
			ClearMoveGoalSP( );
		}
		spawnArgs.Delete( "weaponPickupGoal" );
	}
	if ( !CanRecoverWeapon( ) || aifl.scripted || IsHoldingPosition( ) ||
		 ( !fleeing && ( move.fl.moving || move.goalEntity ) ) || spawnArgs.GetInt( "navgoal_riding_goal" ) ||
		 !jkx::TimerDone( spawnArgs, "panic", gameLocal.time ) ||
		 ( fleeing ? !jkx::TimerDone( spawnArgs, "nextWeaponSearch", gameLocal.time )
				   : gameLocal.time < spawnArgs.GetInt( "nextWeaponSearch" ) ) ) {
		return false;
	}
	if ( fleeing ) {
		if ( CanSee( enemy.ent, false ) ) {
			enemy.lastVisibleTime = gameLocal.time;
		}
		if ( !jkx::WeaponSearchJK3( jkx::FleeThreatRecentJK3( gameLocal.time, enemy.lastVisibleTime ),
									!idStr::Icmp( spawnArgs.GetString( "npc_class" ), "prisoner" ),
									spawnArgs.GetInt( "rank" ), jk2::RANK_CIVILIAN ) ) {
			return false;
		}
	}
	const int retry = fleeing ? DecisionDelay( 1000, 5000 ) : 100;
	spawnArgs.SetInt( "nextWeaponSearch", gameLocal.time + retry );
	const idVec3	  origin  = physicsObj.GetOrigin( );
	const int		  ownArea = aas ? PointReachableAreaNum( origin ) : 0;
	const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( GetPVSAreas( ), GetNumPVSAreas( ) );
	idItem			 *nearest = NULL;
	float			  best	  = idMath::INFINITY;
	bool			  direct  = false;
	idVec3			  destination;
	for ( idEntity *candidate = gameLocal.spawnedEntities.Next( ); candidate;
		  candidate			  = candidate->spawnNode.Next( ) ) {
		if ( !candidate->IsType( idItem::Type ) ) {
			continue;
		}
		idItem &item = *static_cast<idItem *>( candidate );
		if ( RecoverableWeapon( item, AcademyBehavior( ) ) == jkx::weapon_t::WP_NONE ) {
			continue;
		}
		const idVec3 position = item.GetPhysics( )->GetOrigin( );
		const float	 distance = ( position - origin ).LengthSqr( );
		if ( distance > best || ( nearest && distance == best && item.entityNumber >= nearest->entityNumber ) ||
			 !gameLocal.pvs.InCurrentPVS( pvs, position ) ) {
			continue;
		}
		idVec3 floor = position;
		item.GetFloorPos( 64.0f, floor );
		const int  area = aas ? PointReachableAreaNum( floor ) : 0;
		aasPath_t  path;
		const bool routed = ownArea && area && PathToGoal( path, ownArea, origin, area, floor );
		if ( academy && !routed ) {
			continue;
		}
		if ( !routed ) {
			// NAV_ClearPathToPoint raises the bottom of a walking actor's hull by STEPSIZE.
			idBounds hull = physicsObj.GetBounds( );
			hull[ 0 ].z	  = Min( hull[ 0 ].z + 18.0f, hull[ 1 ].z );
			trace_t trace;
			if ( jk2::TraceMovementHull( *this, trace, origin, position, hull, MASK_MONSTERSOLID ) ||
				 trace.fraction < 1.0f ) {
				continue;
			}
		}
		best		= distance;
		nearest		= &item;
		direct		= !routed;
		destination = floor;
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( !nearest ) {
		return false;
	}
	if ( fleeing ) {
		const idVec3 danger = enemy.ent->GetPhysics( )->GetOrigin( );
		const float	 avoid	= 50.0f + physicsObj.GetBounds( )[ 1 ].x + enemy.ent->GetPhysics( )->GetBounds( )[ 1 ].x;
		if ( ( destination - danger ).LengthSqr( ) < Square( avoid ) ||
			 !SafePathExistsJK3( PointReachableAreaNum( destination ), destination, danger, 150.0f ) ) {
			return false;
		}
	}
	const float range	 = fleeing ? 30.0f : nearest->GetPhysics( )->GetBounds( )[ 1 ].x * 0.75f;
	const bool	accepted = direct ? StartMove( MOVE_TO_POSITION_DIRECT, destination, 0, nearest, NULL, range )
								  : MoveToEntity( nearest, range );
	if ( !accepted || !move.fl.moving ) {
		return false;
	}
	if ( fleeing ) {
		ReleaseCombatPoint( );
		spawnArgs.Delete( "fleeGoalEntity" );
		spawnArgs.SetInt( "nextWeaponSearch", gameLocal.time + jkx::WeaponRetryJK3( retry, true ) );
	}
	if ( academy ) {
		EnsureOrderLocomotion( );
	}
	spawnArgs.SetInt( "goalTime", gameLocal.time );
	spawnArgs.SetInt( "weaponPickupGoal", gameLocal.GetSpawnId( nearest ) );
	spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::TRANSITION ) );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "NPC_SEEK_WEAPON actor=%s item=%s distance=%.1f direct=%d\n", GetName( ), nearest->GetName( ),
						  idMath::Sqrt( best ), direct );
	}
	return true;
}

bool jkxNPC::Collide( const trace_t &collision, const idVec3 &velocity ) {
	idEntity *other = gameLocal.GetTraceEntity( collision );
	if ( gameLocal.isMultiplayer || !other ||
		 ( !other->IsType( jkxBinaryMover::Type ) && !other->IsType( jkxPeriodicMover::Type ) ) ) {
		return idAI::Collide( collision, velocity );
	}
	// ClientImpacts dispatches each touched mover only once in the movement
	// step. Ground and step traces can independently report the same brush.
	if ( moverTouchFrame != gameLocal.framenum ) {
		moverTouchFrame = gameLocal.framenum;
		moverTouches.Clear( );
	}
	const int spawnId = gameLocal.GetSpawnId( other );
	if ( moverTouches.Num( ) < moverTouches.Max( ) && moverTouches.FindIndex( spawnId ) < 0 ) {
		moverTouches.Append( spawnId );
		trace_t touch = collision;
		other->ProcessEvent( &EV_Touch, this, &touch );
	}
	return false;
}

bool jkxNPC::EquipPickupWeapon( jkx::weapon_t weapon ) {
	const char *attack = jkxWeaponFire::AttackName( weapon );
	if ( weapon == jkx::weapon_t::WP_BLASTER ) {
		if ( !EquipBlaster( ) ) {
			return false;
		}
	} else {
		if ( actionRangedAttack.fl.disabled || !actionRangedAttack.anims.Num( ) || !EnsureWeaponAttachment( attack ) ) {
			return false;
		}
		ChangeWeaponSP( attack );
		spawnArgs.SetBool( "weapon_none", false );
		ForceTacticalUpdate( );
	}
	spawnArgs.Delete( "e11_drop" );
	spawnArgs.Delete( "def_dropsItemE11" );
	return true;
}

// The converted carry items use the same inv_* identities as the player
// inventory. Keep separate stacks on the receiving actor, not the local client.
static const char *NPCHoldableCounter( const idItem &pickup ) {
	const idDict &item = pickup.spawnArgs;
	if ( item.GetInt( "inv_health" ) > 0 ) {
		return NULL;
	}
	const char *source =
		item.GetString( "source_classname", item.GetString( "source_class", item.GetString( "classname" ) ) );
	const jkx::gameVariant_t variant = jkx::GameVariant( pickup.GetGameTitle( ), gameLocal.isMultiplayer );
	const idDict			*record	 = jkx::FindItemSP( variant, source );
	if ( record && !idStr::Icmp( record->GetString( "source_type" ), "IT_HOLDABLE" ) ) {
		const idDict *first = jkx::FindItemForInventorySP( variant, record->GetString( "source_tag" ) );
		if ( first ) {
			source = first->GetString( "source_classname" );
		}
	}
	return jkx::HoldableCounterSP( item, source );
}

static jkx::weapon_t NPCAmmoPickup( const idItem &item, bool &ammoOnly, int &quantity ) {
	const idDict				&args		= item.spawnArgs;
	const jkx::gameVariant_t	 variant	= jkx::GameVariant( item.GetGameTitle( ), gameLocal.isMultiplayer );
	const arsenalPickupPolicy_t *policy		= ArsenalPickupPolicy( args.GetInt( "arsenal_slot" ) );
	const char					*definition = policy ? policy->weapon : args.GetString( "inv_weapon" );
	jkx::weapon_t				 weapon		= jkxWeaponFire::FromDefinition( definition );
	ammoOnly								= policy ? args.GetBool( "arsenal_ammo_only" ) : !*definition;
	if ( !ammoOnly ) {
		const idDict *data = jkx::FindItemForWeaponSP( variant, weapon );
		if ( data ) {
			quantity = data->GetInt( "source_count" );
			return weapon;
		}
		quantity = weapon == jkx::weapon_t::WP_BRYAR_PISTOL || weapon == jkx::weapon_t::WP_BLASTER_PISTOL ||
						   weapon == jkx::weapon_t::WP_BLASTER
					   ? 10
					   : 50;
		return weapon;
	}
	if ( policy ) {
		const idDict *data = jkx::FindItemForAmmoSP( variant, jkx::NPCAmmo( weapon ).key );
		quantity		   = data ? data->GetInt( "source_count" ) : ( policy->slot == 9 ? 4 : 3 );
		return weapon;
	}
	static constexpr jkx::weapon_t pools[] = { jkx::weapon_t::WP_BLASTER,  jkx::weapon_t::WP_DISRUPTOR,
											   jkx::weapon_t::WP_REPEATER, jkx::weapon_t::WP_ROCKET_LAUNCHER,
											   jkx::weapon_t::WP_THERMAL,  jkx::weapon_t::WP_TRIP_MINE,
											   jkx::weapon_t::WP_DET_PACK };
	for ( jkx::weapon_t pool : pools ) {
		const char *key = va( "inv_%s", jkx::NPCAmmo( pool ).key );
		if ( args.FindKey( key ) ) {
			quantity = args.GetInt( key );
			return pool;
		}
	}
	return jkx::weapon_t::WP_NONE;
}

bool jkxNPC::GiveForceAmmoSP( int quantity, int count ) {
	const char *kind = spawnArgs.GetString( "npc_class" );
	const bool	jetpack =
		AcademyBehavior( ) && ( !idStr::Icmp( kind, "bobafett" ) || !idStr::Icmp( kind, "rockettrooper" ) );
	// NPC_Begin gives jetpack troops Levitation. Ordinary NPCs have no
	// initial pool, but can still receive crystals through Touch_Item.
	const int energy  = spawnArgs.GetInt( "forcePower", IsType( jkxJedi::Type ) || jetpack ? "100" : "0" );
	const int maximum = jkxWeaponFire::AmmoMaximumSP( *this, "ammo_force", 100 );
	const int gain	  = jkx::ForceCrystalGain( energy, quantity, count, maximum );
	if ( !gain ) {
		return false;
	}
	spawnArgs.SetInt( "forcePower", energy + gain );
	return true;
}

bool jkxNPC::PickupTargetItem( idItem &item, int flags ) {
	if ( item.spawnArgs.GetBool( "saberDrop" ) &&
		 ( !AcademyBehavior( ) || gameLocal.time < item.spawnArgs.GetInt( "saberAvailable" ) ) ) {
		return false;
	}
	const bool academy = AcademyBehavior( );
	const bool dropped = EligibleDrop( item ) && CanRecoverWeapon( );
	const bool goal	   = move.goalEntity == &item;
	if ( !jkx::TargetGiveNPCSP( GetGameTitle( ), flags, team == TEAM_MARINE, dropped, goal ) ) {
		return false;
	}
	const int amount = item.spawnArgs.GetInt( "inv_health" );
	const int	battery		  = item.spawnArgs.GetInt( "battery_pickup" );
	const int	armorQuantity = item.spawnArgs.GetInt( "inv_armor" );
	const char *key	   = jkx::SecurityKeyName( item.spawnArgs );
	const bool	goodie		  = jkx::GoodieKey( item.spawnArgs );
	const char *counter		  = goodie ? "goodie_key_count" : NPCHoldableCounter( item );
	if ( item.spawnArgs.FindKey( "holocron_power" ) ) {
		if ( !jkx::PickupHolocronSP( *this, item.spawnArgs ) ) {
			return false;
		}
	} else if ( counter ) {
		const int count = spawnArgs.GetInt( counter );
		if ( !jkx::CanTakeHoldableNPCSP( count, goodie, item.spawnArgs.FindKey( "corpse_key" ) != NULL ) ) {
			return false;
		}
		// Pickup_Holdable adds one per pickup regardless of the entity's count.
		spawnArgs.SetInt( counter, count + 1 );
	} else if ( *key && !item.spawnArgs.FindKey( "corpse_key" ) ) {
		// Pickup_Holdable consumes the loose item and fires its targets
		// even when all five security key slots are occupied.
		jkx::SecurityKeyGive( *this, key );
	} else if ( battery > 0 ) {
		// Pickup_Battery discards any charge left in a loose pickup.
		// The separate Gonk transfer keeps its unused reserve.
		const int charge = spawnArgs.GetInt( "battery_charge" );
		const int count	 = item.spawnArgs.GetInt( "count" );
		const int gain	 = jkx::BatteryTransfer( charge, jkx::BatteryPickupQuantity( battery, count ) );
		if ( !gain ) {
			return false;
		}
		spawnArgs.SetInt( "battery_charge", charge + gain );
	} else if ( item.spawnArgs.FindKey( "inv_ammo_emplaced" ) ) {
		const int maximum = jkxWeaponFire::AmmoMaximumSP( *this, "ammo_emplaced", 999 );
		const int count	  = jkx::PickupQuantitySP( true, false, item.spawnArgs.GetInt( "inv_ammo_emplaced" ),
												   item.spawnArgs.GetInt( "count" ) );
		const int after	  = jkx::AmmoAfterPickupSP( spawnArgs.GetInt( "ammo_emplaced" ), maximum, count, false );
		if ( after < 0 ) {
			return false;
		}
		const int reserve = spawnArgs.GetInt( "ammo_emplaced" );
		spawnArgs.SetInt( "ammo_emplaced", jkx::GrantAmmo( spawnArgs, "ammo_emplaced", reserve, count, after ) );
	} else if ( item.spawnArgs.FindKey( "inv_ammo_force" ) ) {
		if ( !GiveForceAmmoSP( item.spawnArgs.GetInt( "inv_ammo_force" ), item.spawnArgs.GetInt( "count" ) ) ) {
			return false;
		}
	} else if ( !idStr::Icmp( item.spawnArgs.GetString( "inv_weapon" ), "weapon_saber" ) ) {
		PickupSaberSP( item.spawnArgs );
	} else if ( armorQuantity > 0 ) {
		if ( IsType( jkxGalakMech::Type ) ) {
			if ( !static_cast<jkxGalakMech *>( this )->PickupArmor( armorQuantity ) ) {
				return false;
			}
		} else {
			const char *kind = spawnArgs.GetString( "npc_class" );
			if ( !idStr::Icmp( kind, "galakmech" ) || !idStr::Icmp( kind, "galak_mech" ) ||
				 ( academy && ( !idStr::Icmp( kind, "assassin_droid" ) || !idStr::Icmp( kind, "vehicle" ) ) ) ) {
				return false;
			}
			const int armor = spawnArgs.GetInt( "npc_shield" );
			const int added = jkx::ArmorPickupAmount( armor, spawnArgs.GetInt( "health" ), armorQuantity );
			if ( !added ) {
				return false;
			}
			spawnArgs.SetInt( "npc_shield", armor + added );
		}
	} else if ( amount > 0 ) {
		const int  maximum = spawnArgs.GetInt( "health" );
		const bool rage	   = gameLocal.time < spawnArgs.GetInt( "force_rage_until" );
		if ( !jkx::LookAtHealth( academy, rage, health, maximum ) ) {
			return false;
		}
		const int count = item.spawnArgs.GetInt( "count" );
		health += jkx::HealthPickupAmount( health, maximum, amount, count );
	} else {
		bool				ammoOnly  = false;
		int					quantity  = 0;
		const jkx::weapon_t weapon	  = NPCAmmoPickup( item, ammoOnly, quantity );
		const bool			explosive = jkx::AmmoGrantsWeapon( weapon );
		if ( weapon == jkx::weapon_t::WP_NONE ||
			 ( !ammoOnly && !explosive && PickupWeapon( item, academy ) != weapon ) ) {
			return false;
		}
		const int  bit	   = jkx::NPCWeaponBit( weapon );
		const int  weapons = spawnArgs.GetInt( "npc_weapons" );
		const bool owned   = ( weapons & bit ) != 0 || jkxWeaponFire::Equipped( *this ) == weapon;
		const int  reserve = Max( 0, jkx::NPCAmmoCount( spawnArgs, weapon ) );
		const jkx::npcAmmo_t pool	 = jkx::NPCAmmo( weapon );
		const int			 maximum = jkxWeaponFire::AmmoMaximumSP( *this, pool.key, pool.maximum );
		const int after = jkx::NPCAmmoAfterPickup( weapon, owned, ammoOnly, jkx::DroppedItemSP( item.spawnArgs ),
												   reserve, quantity, item.spawnArgs.GetInt( "count" ), maximum );
		if ( after < 0 ) {
			return false;
		}
		// Pickup_Weapon changes an unarmed NPC's gun. A second weapon or
		// loose explosive ammo grants ownership without changing the pose.
		if ( !ammoOnly && spawnArgs.GetBool( "weapon_none" ) ) {
			if ( !EquipPickupWeapon( weapon ) ) {
				return false;
			}
			const int until = gameLocal.time + 1000 + jk2::RandomInteger( gameLocal.random, 2001 );
			spawnArgs.SetInt( "duck", until );
			spawnArgs.SetInt( "roamTime", until );
			spawnArgs.SetInt( "stick", until );
			spawnArgs.SetInt( "verifyCP", until );
			spawnArgs.SetInt( "attackDelay", gameLocal.time + 600 );
		}
		if ( !ammoOnly || explosive ) {
			spawnArgs.SetInt( "npc_weapons", weapons | bit );
		}
		const int requested = jkx::PickupQuantitySP( ammoOnly, jkx::DroppedItemSP( item.spawnArgs ), quantity,
													 item.spawnArgs.GetInt( "count" ) );
		jkx::SetNPCAmmo( spawnArgs, weapon, jkx::GrantAmmo( spawnArgs, pool.key, reserve, requested, after ) );
	}
	if ( dropped && DebugActions( ) && *item.spawnArgs.GetString( "inv_weapon" ) ) {
		gameLocal.Printf( "NPC_RECOVER_WEAPON actor=%s item=%s age=%d\n", GetName( ), item.GetName( ),
						  gameLocal.time - item.spawnArgs.GetInt( "npcDropTime" ) );
	}
	if ( dropped && goal && !aifl.scripted ) {
		ClearMoveGoalSP( );
		spawnArgs.Delete( "weaponPickupGoal" );
		spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::STAND_AND_SHOOT ) );
		if ( academy ) {
			spawnArgs.SetInt( "flee", gameLocal.time - 1 );
		}
	}
	item.pickedUp = true;
	item.StartSound( "snd_acquire", SND_CHANNEL_ITEM, 0, false, NULL );
	const char *target = item.spawnArgs.GetString( "pickup_target", item.spawnArgs.GetString( "source_target" ) );
	if ( *target ) {
		item.ActivateNamedTargets( target, item.GetName( ), this );
	}
	return true;
}

// Touch_Item and Use_Target_Give share admission and grants. Only a
// successful physical pickup removes the item from the world here.
void jkx::TouchCampaignItemSP( idEntity &actor, idItem &item ) {
	if ( !actor.IsType( jkxNPC::Type ) || item.pickedUp || !item.CanPickUp( ) ) {
		return;
	}
	jkxNPC	 &npc	= static_cast<jkxNPC &>( actor );
	const int flags = item.spawnArgs.GetInt( "spawnflags", item.spawnArgs.GetString( "source_spawnflags", "0" ) );
	if ( !CanGiveItemSP( npc, item, flags ) ) {
		return;
	}
	idEntityPtr<idItem> pickup( &item );
	if ( npc.PickupTargetItem( item, flags ) && pickup.GetEntity( ) ) {
		item.Hide( );
		item.PostEventMS( &EV_Remove, 0 );
	}
}

void jkxNPC::TouchDroppedWeapons( ) {
	idClipModel *contacts[ MAX_GENTITIES ];
	const int count = gameLocal.ClipModelsTouchingBounds( this, physicsObj.GetAbsBounds( ), CONTENTS_TRIGGER, contacts,
														  MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *entity = contacts[ i ]->GetEntity( );
		if ( !entity || !entity->IsType( idItem::Type ) ) {
			continue;
		}
		idItem	 &item		= *static_cast<idItem *>( entity );
		const jkx::weapon_t weapon	  = RecoverableWeapon( item, AcademyBehavior( ) );
		if ( weapon == jkx::weapon_t::WP_NONE || !physicsObj.ClipContents( contacts[ i ] ) ) {
			continue;
		}

		idEntityPtr<idItem> pickup( &item );
		jkx::TouchCampaignItemSP( *this, item );
		if ( !pickup.GetEntity( ) || item.pickedUp ) {
			return;
		}
	}
}

void jkxNPC::Disarm( ) {
	if ( !spawnArgs.GetBool( "weapon_none" ) ) {
		const int bit = jkx::NPCWeaponBit( jkxWeaponFire::Equipped( *this ) );
		ReleasePickupSaber( );
		// Forget ownership, not the ammo pool. Otherwise a full reserve
		// rejects recovery of the lost gun as a redundant pickup.
		spawnArgs.SetInt( "npc_weapons", spawnArgs.GetInt( "npc_weapons" ) & ~bit );
		ChangeWeaponSP( NULL );
		spawnArgs.Delete( "e11_drop" );
		spawnArgs.Delete( "def_dropsItemE11" );
		spawnArgs.SetBool( "weapon_none", true );
		RemoveGunAttachments( );
	}
}

void jkxNPC::RemoveGunAttachments( ) {
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *attachment = attachments[ i ].ent.GetEntity( );
		if ( attachment != NULL && attachment->GetBindMaster( ) == this &&
			 attachment->spawnArgs.GetBool( "weapon_attachment" ) ) {
			attachment->Hide( );
			attachment->PostEventMS( &EV_Remove, 0 );
		}
	}
}

// Outcast PM_WalkMove retains horizontal momentum and uses air acceleration during PMF_TIME_NOFRICTION.
bool jkxNPC::ApplySaberShoveDelta( idVec3 &delta, float speedScale ) {
	if ( spawnArgs.GetInt( "saberShoveUntil" ) <= gameLocal.time || !physicsObj.OnGround( ) ||
		 GetPhysics( ) != &physicsObj || aifl.scripted || health <= 0 || gameLocal.msec <= 0 ) {
		return false;
	}
	const float	  dt	   = MS2SEC( gameLocal.msec );
	const idVec3 &gravity  = physicsObj.GetGravityNormal( );
	const idVec3  vertical = gravity * ( delta * gravity );
	idVec3		  wish	   = delta - vertical;
	const float	  desired  = wish.Normalize( ) * speedScale / dt;
	idVec3		  velocity = physicsObj.GetLinearVelocity( );
	velocity -= gravity * ( velocity * gravity );
	if ( velocity.LengthSqr( ) < 1.0f ) {
		velocity.Zero( );
	}
	const float add = desired - velocity * wish;
	if ( add > 0.0f ) {
		velocity += wish * Min( add, 4.0f * dt * desired );
	}
	delta = vertical + velocity * dt;
	if ( DebugActions( ) ) {
		gameLocal.Printf( "SABER_SHOVE_STEP t=%d actor=%s until=%d desired=%.3f velocity=%s delta=%s\n", gameLocal.time,
						  GetName( ), spawnArgs.GetInt( "saberShoveUntil" ), desired, velocity.ToString( 3 ),
						  delta.ToString( 4 ) );
	}
	return true;
}

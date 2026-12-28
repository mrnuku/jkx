// Copyright (C) 2026 JKX
#include "EnemyContact.h"
#include "AlertEvents.h"

bool jkxNPC::CanAssignEnemy( const idEntity &candidate ) const {
	const bool ally = candidate.IsType( idActor::Type ) && static_cast<const idActor &>( candidate ).team == team;
	return &candidate != this && jkx::AcceptEnemy( gameLocal.time, spawnArgs.GetInt( "mind_trick_until" ),
												   spawnArgs.GetInt( "charmUntil" ), ally );
}

bool jkxNPC::TeamEnemy( ) const {
	const char *side = spawnArgs.GetString( "npc_team" );
	if ( team == AITEAM_NEUTRAL || !idStr::Icmp( side, "free" ) || !idStr::Icmp( side, "team_free" ) ||
		 !idStr::Icmp( side, "npcteam_free" ) || spawnArgs.GetBool( "no_groups" ) ) {
		return false;
	}
	// G_TeamEnemy starts at entity one, even in the arena. Only an
	// existing hostile contact suppresses the first observer's call.
	for ( int i = 1; i < gameLocal.num_entities; ++i ) {
		idEntity *member = gameLocal.entities[ i ];
		if ( !member || member == this || member->health <= 0 || !member->IsType( idAI::Type ) ||
			 member->GetInstance( ) != GetInstance( ) ) {
			continue;
		}
		idAI *actor = static_cast<idAI *>( member );
		if ( actor->team != team ) {
			continue;
		}
		idEntity *target = actor->GetEnemy( );
		if ( target && ( !target->IsType( idActor::Type ) || static_cast<idActor *>( target )->team != team ) ) {
			return true;
		}
	}
	return false;
}

void jkxNPC::FirstContactDelay( const idEntity &target ) {
	using W				   = jkx::weapon_t;
	const W		  weapon   = jkxWeaponFire::Equipped( *this );
	const bool	  arena	   = gameLocal.isMultiplayer;
	idVec3		  position = target.GetPhysics( )->GetOrigin( );
	if ( arena && target.IsType( idActor::Type ) ) {
		// Codemp's r.currentOrigin is above the feet by the hull offset.
		position.z += target.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
	}
	if ( AcademyBehavior( ) && leader && leader->IsType( idPlayer::Type ) && weapon == W::WP_SABER &&
		 !( target.IsType( jkxNPC::Type ) &&
			jkxWeaponFire::Equipped( static_cast<const jkxNPC &>( target ) ) == W::WP_SABER ) ) {
		spawnArgs.SetInt( "allyJediDelay",
						  gameLocal.time + jkx::AllyJediDelay( ( position - physicsObj.GetOrigin( ) ).Length( ) ) );
		return;
	}
	const int  skill = arena ? cvarSystem->GetCVarInteger( "g_npcspskill" ) : g_skill.GetInteger( );
	const bool ally	 = team == AITEAM_MARINE;
	// G_AttackDelay intentionally points from the target back to the
	// observer. Facing away adds up to four seconds before the first shot.
	idVec3 dir = ( arena ? jk2::ActorHeadSpot( *this ) : GetEyePosition( ) ) - position;
	dir.Normalize( );
	int delay =
		( ally ? skill : 4 - skill ) * 500 + idMath::Ftoi( idMath::Floor( ( viewAxis[ 0 ] * dir + 1.0f ) * 2000.0f ) );
	const idStr kind = spawnArgs.GetString( "npc_class" );
	if ( kind == "imperial" ) {
		delay += DecisionDelay( 500, 1500 );
	} else if ( kind == "stormtrooper" ) {
		delay -= spawnArgs.GetInt( "rank" ) >= 4 ? DecisionDelay( 500, 1500 ) : DecisionDelay( 0, 1000 );
	} else if ( kind == "swamptrooper" || kind == "galakmech" || kind == "atst" ) {
		delay -= DecisionDelay( 1000, 2000 );
	} else if ( kind == "impworker" ) {
		delay += DecisionDelay( 1000, 2500 );
	} else if ( kind == "trandoshan" || kind == "jan" || kind == "lando" || kind == "prisoner" || kind == "rebel" ) {
		delay -= DecisionDelay( 500, 1500 );
	} else if ( kind == "reelo" || kind == "ugnaught" || kind == "jawa" || kind == "minemonster" || kind == "murjj" ||
				kind == "interrogator" || kind == "probe" || kind == "mark1" || kind == "mark2" || kind == "sentry" ||
				kind == "remote" || kind == "seeker" ) {
		return;
	}
	const bool alt = spawnArgs.GetBool( "alt_fire" );
	if ( weapon == W::WP_NONE || weapon == W::WP_SABER || weapon == W::WP_DISRUPTOR || weapon == W::WP_THERMAL ||
		 weapon == W::WP_BOT_LASER || weapon == ( arena ? W::WP_STUN_BATON : W::WP_MELEE ) ) {
		return;
	}
	if ( weapon == W::WP_BLASTER ) {
		delay += ( alt ? 1 : -1 ) * DecisionDelay( 0, 500 );
	} else if ( weapon == W::WP_BOWCASTER || ( weapon == W::WP_REPEATER && !alt ) || weapon == W::WP_NOGHRI_STICK ) {
		delay += DecisionDelay( 0, 500 );
	} else if ( weapon == W::WP_FLECHETTE || weapon == W::WP_ROCKET_LAUNCHER ||
				( !arena && weapon == W::WP_CONCUSSION ) ) {
		delay += DecisionDelay( 500, 1500 );
	} else if ( !arena && weapon == W::WP_BLASTER_PISTOL ) {
		delay -= DecisionDelay( 500, 1500 );
	}
	delay = Min( delay, ally ? 2000 : 4000 + ( 2 - skill ) * 3000 );
	spawnArgs.SetInt( "attackDelay", gameLocal.time + delay );
	spawnArgs.SetInt( "roamTime", gameLocal.time + Min( delay, 4000 ) - DecisionDelay( 500, 1500 ) );
}

void jkxNPC::EnemyAcquired( idEntity &target, bool first, bool scripted ) {
	// Replacement keeps the current reaction clocks. Publish the new
	// enemy before recruiting teammates so they cannot alert us again.
	if ( !first ) {
		return;
	}
	const int	now		 = gameLocal.time;
	const bool	arena	 = gameLocal.isMultiplayer;
	if ( arena && gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 && health > 0 &&
		 jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER ) {
		SaberActiveJK3MP( true, true, true );
	}
	const bool	academy	 = AcademyBehavior( );
	const char *kind	 = spawnArgs.GetString( "npc_class" );
	const bool	kyle	 = academy && !idStr::Icmp( kind, "kyle" ) && leader && leader->IsType( idPlayer::Type );
	idActor	   *opponent = target.IsType( idActor::Type ) ? static_cast<idActor *>( &target ) : NULL;
	if ( opponent && opponent->team != team &&
		 ( !kyle || jkx::TimerDone( spawnArgs, "kyleAngerSoundDebounce", now ) ) &&
		 jkx::AngerVoice( scripted, TeamEnemy( ), spawnArgs.GetInt( "forcePushTime" ) >= now, arena,
						  academy && !idStr::Icmp( kind, "bobafett" ) ) ) {
		const char *cue = academy && DecisionDelay( 0, 1 ) ? "chase" : "anger";
		if ( kyle ) {
			spawnArgs.SetInt( "kyleAngerSoundDebounce", now + DecisionDelay( 4000, 8000 ) );
		}
		if ( arena ) {
			AddVoiceEventJK3MP( "snd_anger", 1 + jk2::RandomInteger( gameLocal.random, 3 ), 2000 );
		} else {
			PlayCombatVoice( *spawnArgs.GetString( va( "snd_%s", cue ) ) ? cue : "battle" );
		}
	}
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	using W					   = jkx::weapon_t;
	if ( weapon == W::WP_BLASTER || weapon == W::WP_REPEATER || weapon == W::WP_BOWCASTER || weapon == W::WP_THERMAL ||
		 ( !arena && weapon == W::WP_BLASTER_PISTOL ) ) {
		const int  skill	= arena ? cvarSystem->GetCVarInteger( "g_npcspskill" ) : g_skill.GetInteger( );
		const bool worker	= !idStr::Icmp( kind, "impworker" );
		const bool green	= !idStr::Icmp( kind, "stormtrooper" ) && spawnArgs.GetInt( "rank" ) <= 1;
		const int  minError = team == AITEAM_MARINE ? skill : ( worker ? 15 : green ? 5 : 3 ) * ( 3 - skill );
		const int  maxError = team == AITEAM_MARINE ? 5 * skill : ( worker ? 30 : green ? 15 : 12 ) * ( 3 - skill );
		const int  aim		= spawnArgs.GetInt( "aim", "3" );
		spawnArgs.SetInt( "currentAim", DecisionDelay( aim - maxError, aim - minError ) );
		spawnArgs.SetInt( "aimDebounce", now + ( 3 - skill ) * 100 + DecisionDelay( 500, 1500 ) );
	}
	const char *type = spawnArgs.GetString( "npc_type" );
	if ( opponent &&
		 jkx::AngerAlert( spawnArgs.GetBool( "no_groups" ), !jkx::TimerDone( spawnArgs, "interrogating", now ),
						  spawnArgs.GetInt( "force_grip_until" ) > now,
						  !idStr::Icmp( type, "desperado" ) || !idStr::Icmp( type, "paladin" ) ) ) {
		jkx::AlertTeam( *this, *opponent, 512.0f, 256.0f );
	}
	FirstContactDelay( target );
}

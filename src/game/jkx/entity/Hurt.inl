// Copyright (C) 2026 JKX
void idTrigger_Hurt::HurtTouchSP( idEntity &other ) {
	const int	flags  = spawnArgs.GetInt( "spawnflags" );
	const bool	player = other.IsType( idPlayer::Type );
	const int	now	   = gameLocal.time;
	const float wait   = spawnArgs.GetFloat( "wait" ) * 1000.0f;
	if ( spawnArgs.GetBool( "hurt_retired" ) || ( ( flags & 2 ) && !player ) ||
		 !jkx::HurtReadySP( flags, now, nextTime, wait, player, spawnArgs.GetInt( "hurt_aim" ) ) ) {
		return;
	}
	const char *target = spawnArgs.GetString( "npc_targetname" );
	if ( target[ 0 ] && idStr::Icmp( target, other.spawnArgs.GetString( "source_script_targetname" ) ) ) {
		return;
	}
	if ( !( flags & 4 ) && spawnArgs.GetString( "snd_hurt" )[ 0 ] ) {
		other.StartSoundShader( declManager->FindSound( spawnArgs.GetString( "snd_hurt" ) ), SND_CHANNEL_ANY, 0, false,
								NULL );
	}

	const int damage	= spawnArgs.GetInt( "dmg" );
	int		  actualDmg = damage ? damage : 5;
	if ( delay > 0 ) {
		// trigger_hurt_reset has no visible effect until someone next touches the brush.
		const int elapsed  = now >= spawnArgs.GetInt( "hurt_reset" ) ? 0 : spawnArgs.GetInt( "hurt_elapsed" );
		const int duration = int( delay ) * 1000;
		actualDmg		   = jkx::HurtDamageSP( actualDmg, elapsed, duration );
		spawnArgs.SetInt( "hurt_elapsed", elapsed + jkx::HURT_FRAME );
		spawnArgs.SetInt( "hurt_reset", now + 2 * jkx::HURT_FRAME );
	}
	if ( wait < 0 ) {
		spawnArgs.SetBool( "hurt_retired", true );
	}
	if ( !actualDmg ) {
		return;
	}
	nextTime = now;
	if ( player ) {
		spawnArgs.SetInt( "hurt_aim", now );
	}
	const bool electrical = ( flags & 64 ) && other.IsType( idActor::Type );
	if ( electrical ) {
		other.spawnArgs.SetInt( "shockedUntil", now + 1000 );
	}
	const bool falling = ( flags & 32 ) != 0;
	if ( falling && GetGameTitle( ) == jkx::GAME_JK3 && other.IsType( jkxStormtrooper::Type ) ) {
		const char *type = other.spawnArgs.GetString( "npc_class" );
		if ( !idStr::Icmp( type, "bobafett" ) || !idStr::Icmp( type, "rockettrooper" ) ) {
			// Raven spares both jetpack classes even when the pack cannot start.
			static_cast<jkxStormtrooper &>( other ).FlyStartJK3( 0 );
			return;
		}
	}
	const char			 *key = falling ? ( flags & 8 ? "def_fall_unprotected" : "def_fall" )
										: ( flags & 8 ? "def_damage_unprotected" : "def_damage" );
	idEntityPtr<idEntity> touched( &other );
	other.Damage( this, this, vec3_origin, spawnArgs.GetString( key ), float( actualDmg ), INVALID_JOINT );
	// Damage can remove the touched entity entirely.
	if ( !touched.GetEntity( ) || other.health > 0 ) {
		return;
	}
	if ( electrical ) {
		other.spawnArgs.SetInt( "shockedUntil", now + 10000 );
	}
	if ( falling && player && !other.spawnArgs.GetBool( "hurt_falling" ) ) {
		idPlayer &victim = static_cast<idPlayer &>( other );
		const int count	 = spawnArgs.GetInt( "count" );
		if ( count > 0 ) {
			victim.playerView.Fade( colorBlack, count );
		}
		if ( ( flags & 16 ) && victim.GetRenderView( ) ) {
			victim.spawnArgs.SetVector( "hurt_camera", victim.GetRenderView( )->vieworg );
		}
		victim.spawnArgs.SetBool( "hurt_falling", true );
		victim.spawnArgs.SetBool( "slowMoFall", true );
		const bool	female = !idStr::Icmp( victim.spawnArgs.GetString( "sex" ), "f" );
		const char *voice  = spawnArgs.GetString( "snd_falling" );
		if ( female ) {
			voice = spawnArgs.GetString( "snd_falling_female", voice );
		}
		if ( voice[ 0 ] ) {
			victim.StartSoundShader( declManager->FindSound( voice ), SND_CHANNEL_VOICE, SSF_IS_VO, false, NULL );
		}
	}
}

void idTrigger_Hurt::HurtTouchMP( idEntity &other ) {
	const bool			  academy = GetGameTitle( ) == jkx::GAME_JK3;
	jkxMultiplayerPlayer *player =
		other.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( &other ) : NULL;
	if ( !idStr::Icmp( spawnArgs.GetString( "source_class" ), "trigger_space" ) ) {
		if ( player && academy ) {
			player->SpaceTouch( *this );
		} else if ( academy && other.IsType( jkxMount::Type ) ) {
			jkxMount &mount = static_cast<jkxMount &>( other );
			for ( int i = 0; i < mount.GetNumPositions( ); ++i ) {
				idActor *driver = mount.GetPosition( i )->GetDriver( );
				if ( driver && driver->IsType( jkxMultiplayerPlayer::Type ) ) {
					jkxMultiplayerPlayer &rider = *static_cast<jkxMultiplayerPlayer *>( driver );
					if ( rider.CurrentMountJK3MP( ) == &mount ) {
						rider.SpaceTouch( *this );
					}
				}
			}
		}
		return;
	}
	if ( gameLocal.time < nextTime || !other.CanTakeDamage( ) ) {
		return;
	}
	const bool vehicle = academy && other.IsType( jkxMount::Type );
	const bool npc	   = academy && ( vehicle || other.IsType( jkxNPC::Type ) );
	if ( npc && other.health <= 0 ) {
		return;
	}
	if ( academy && ( player || vehicle ) ) {
		// Siege tests the authored vehicle owner, independent of the pilot.
		const int side = vehicle ? other.spawnArgs.GetInt( "teamowner" ) : player->team == TEAM_MARINE ? 1 : 2;
		if ( !jkx::HurtSiegePlayer( jkx::SiegeJK3MP( ), spawnArgs.GetString( "source_team" )[ 0 ] != 0,
									spawnArgs.GetInt( "source_team" ), side ) ) {
			return;
		}
	}
	const int flags	 = spawnArgs.GetInt( "spawnflags" );
	const int damage = spawnArgs.GetInt( "dmg" );
	const jkx::hurtFall_t fall	 = jkx::HurtFallMP( damage, player != NULL, academy, npc );
	if ( fall == jkx::hurtFall_t::Player ) {
		player->StartFallingToDeath( );
		return;
	}
	if ( fall == jkx::hurtFall_t::NPC ) {
		// No fade or shared cooldown. NPCs, including occupied vehicles,
		// take self-inflicted MOD_FALLING immediately via their own death code.
		other.Damage( &other, &other, idVec3( 0, 1, 0 ), "damage_fall", jkx::HURT_NPC_FALL_JK3MP, INVALID_JOINT );
		return;
	}
	nextTime = gameLocal.time + jkx::HurtIntervalMP( flags, damage );
	// Academy retains the noise index but disables the sound in hurt_touch.
	if ( jkx::HurtSoundMP( academy, flags, damage ) && spawnArgs.GetString( "snd_hurt" )[ 0 ] ) {
		other.StartSoundShader( declManager->FindSound( spawnArgs.GetString( "snd_hurt" ) ), SND_CHANNEL_ANY, 0, true,
								NULL );
	}
	idEntityPtr<idEntity> owner;
	owner.SetSpawnId( spawnArgs.GetInt( "hurt_activator" ) );
	idEntity *attacker = owner.GetEntity( ) ? owner.GetEntity( ) : this;
	// Both MP games OR DAMAGE_NO_PROTECTION back in even with flag 8 clear.
	const int actualDmg = fall == jkx::hurtFall_t::Object ? 99999 : damage ? damage : 5;
	other.Damage( attacker, attacker, vec3_origin, spawnArgs.GetString( "def_damage_unprotected" ), float( actualDmg ),
				  INVALID_JOINT );
}

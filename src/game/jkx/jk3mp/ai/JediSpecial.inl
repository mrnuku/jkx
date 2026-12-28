// Copyright (C) 2026 JKX
void jkxNPC::JediPainJK3MP( idEntity *attacker ) {
	const bool saber  = attacker && jkxWeaponFire::Equipped( *attacker ) == jkx::weapon_t::WP_SABER;
	const bool desann = jkx::ForceClass( *this, "desann" );
	int		   change = 1;
	if ( saber ) {
		spawnArgs.SetInt( "parryTime", -1 );
		const bool master = desann || !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "Yoda" );
		const int  delay  = jk2::JediPainDefenseDelay( master, spawnArgs.GetInt( "rank" ), g_npcspskill.GetInteger( ) );
		spawnArgs.SetInt( "saberDefenseDebounce", gameLocal.time + delay );
		if ( !JediRandomJK3MP( 4 ) ) {
			JediAdjustStyleJK3MP( 1 + JediRandomJK3MP( 3 ) );
			JediEquipmentStyleJK3MP( );
		}
		change = JediRandomJK3MP( 2 ) ? 0 : -1;
	}
	if ( change ) {
		const bool ally = jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player;
		spawnArgs.SetInt( "aggression",
						  jkx::JediClampAggression( spawnArgs.GetInt( "aggression", "3" ) + change, ally, desann ) );
	}
	spawnArgs.SetInt( "enemyCheckDebounceTime", 0 );
	JediPowerStopJK3MP( "grip" );
}

void jkxNPC::JediCloakJK3MP( bool active ) {
	// Even a repeated check restores FL_NOTARGET after external flag changes.
	if ( active || spawnArgs.GetBool( "cloaked" ) || jkx::ForceClass( *this, "shadowtrooper" ) ) {
		fl.notarget = active;
	}
	if ( spawnArgs.GetBool( "cloaked" ) == active ) {
		return;
	}
	spawnArgs.SetBool( "cloaked", active );
	ServerSendInstanceEvent( active ? EVENT_CLOAK_ON : EVENT_CLOAK_OFF, NULL, false, -1 );
	StartSound( active ? "snd_cloak" : "snd_decloak", SND_CHANNEL_ITEM, 0, true, NULL );
}

void jkxNPC::PresentCloakJK3MP( ) {
	if ( !spawnArgs.GetBool( "cloaked" ) && !jediCloakSkin ) {
		return;
	}
	idPlayer  *viewer = gameLocal.GetLocalPlayer( );
	const bool reveal =
		viewer && viewer->IsType( jkxMultiplayerPlayer::Type ) && gameLocal.time > 0 &&
		static_cast<jkxMultiplayerPlayer *>( viewer )->ForceGlowStateMP( ).seeingUntil >= gameLocal.time;
	if ( !viewer || reveal || aifl.dead || !spawnArgs.GetBool( "cloaked" ) ) {
		if ( jediCloakSkin && renderEntity.customSkin == jediCloakSkin ) {
			SetSkin( jediOriginalSkin );
		}
		jediCloakSkin = NULL;
		return;
	}
	if ( !jediCloakSkin ) {
		jediCloakSkin = declManager->FindSkin( "jk3/cloak", false );
	}
	if ( jediCloakSkin && renderEntity.customSkin != jediCloakSkin ) {
		jediOriginalSkin = renderEntity.customSkin;
		SetSkin( jediCloakSkin );
	}
}

void jkxNPC::JediDropJK3MP( bool pain ) {
	if ( !arenaSaberMoves.get( ) || !( spawnArgs.GetInt( "spawnflags" ) & 16 ) ||
		 !spawnArgs.FindKey( "noClipPreviousMoveType" ) ) {
		return;
	}
	SetNoClipOrder( false );
	if ( health <= 0 ) {
		return;
	}
	if ( pain ) {
		// NPC_Pain may already have replaced either or both cling channels.
		const int drop	= animator.GetAnim( "BOTH_CEILING_DROP" );
		const int cling = animator.GetAnim( "BOTH_CEILING_CLING" );
		if ( drop && cling ) {
			const int full		 = animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( );
			const int channels[] = { ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO };
			for ( int channel : channels ) {
				const int current = animator.CurrentAnim( channel )->AnimNum( );
				if ( ( current ? current : full ) == cling ) {
					animator.PlayAnim( channel, drop, gameLocal.time, 0 );
				}
			}
		}
	} else {
		const int duration = jkx::PlayClipJK3MP( animator, "BOTH_CEILING_DROP" );
		spawnArgs.SetInt( "weaponUntil", gameLocal.time + duration );
		SaberActiveJK3MP( true, true );
		JediCloakJK3MP( false );
		AddVoiceEventJK3MP( "snd_anger", 1 + JediRandomJK3MP( 3 ), 1000 );
	}
}

bool jkxNPC::JediAmbushJK3MP( ) {
	if ( !( spawnArgs.GetInt( "spawnflags" ) & 16 ) || !spawnArgs.FindKey( "noClipPreviousMoveType" ) ) {
		return false;
	}
	if ( GetEnemy( ) ) {
		JediDropJK3MP( false );
		return false;
	}
	const int clip = animator.GetAnim( "BOTH_CEILING_CLING" );
	if ( clip && animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ) {
		animator.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	}
	if ( !spawnArgs.GetBool( "look_for_enemies" ) ) {
		return true;
	}
	const bool cloak = spawnArgs.GetBool( "cloaked" );
	// NPC_SomeoneLookingAtMe is global. Any armed observer exposes
	// an uncloaked ambusher to the first valid enemy in slot order.
	const bool exposed = !cloak && SomeoneLookingJK3MP( );
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *player = gameLocal.GetClientByNum( i );
		if ( !player || !ValidEnemyJK3MP( *player, false ) ) {
			continue;
		}
		if ( !exposed ) {
			const idVec3 delta = jkx::OutcastActorOrigin( *this ) - jkx::OutcastActorOrigin( *player );
			if ( !SharesPVS( *player ) ||
				 !jkx::JediAmbushRange( delta.z, delta.ToVec2( ).LengthSqr( ),
										jk2::ActorInFOV( *this, *player, viewAxis[ 0 ], cloak ? 30 : 45, 90 ) ) ||
				 !JediSightJK3MP( *this, *player ) ) {
				continue;
			}
		}
		if ( SetEnemy( player ) ) {
			spawnArgs.SetInt( "enemyLastSeenTime", gameLocal.time );
			spawnArgs.SetInt( "attackDelay", gameLocal.time + 500 + JediRandomJK3MP( 2001 ) );
			JediDropJK3MP( false );
			return true;
		}
	}
	// A danger alert can break the ambush even when no player was seen.
	const jkx::alertEvent_t *event = jkx::CheckAlertEvents( *this );
	idEntityPtr<idEntity>	 owner;
	if ( event && event->level >= jkx::alertLevel_t::DANGER && owner.SetSpawnId( event->ownerSpawnId ) && owner &&
		 owner->IsType( idActor::Type ) && owner->GetInstance( ) == GetInstance( ) &&
		 jkx::JediAmbushDangerJK3MP( owner.GetEntity( ) == this,
									 jkx::ArenaNPCSide( *owner.GetEntity( ) ) == jkx::ArenaNPCSide( *this ) ) ) {
		// G_SetEnemy asserts against self. The alert still starts the drop and delay.
		if ( owner.GetEntity( ) != this && !owner->fl.notarget &&
			 spawnArgs.GetInt( "mind_trick_until" ) <= gameLocal.time ) {
			SetEnemy( owner.GetEntity( ) );
		}
		spawnArgs.SetInt( "enemyLastSeenTime", gameLocal.time );
		spawnArgs.SetInt( "attackDelay", gameLocal.time + 500 + JediRandomJK3MP( 2001 ) );
		JediDropJK3MP( false );
	}
	return true;
}

void jkxNPC::JediKillJK3MP( idActor &victim ) {
	// player_die sets the victim's enemy to the killer. Preserve that
	// relationship across native enemy cleanup without a raw entity slot.
	if ( health > 0 && GetEnemy( ) == &victim && GetGameTitle( ) == jkx::GAME_JK3 &&
		 jkx::ArenaNPCSide( *this ) != jkx::npcTeamMP_t::Player &&
		 ( arenaSaberMoves.get( ) || jkx::ForceClass( *this, "bobafett" ) ) ) {
		jediVictimJK3MP = &victim;
		spawnArgs.SetInt( "enemyCheckDebounceTime", 0 );
	}
}

bool jkxNPC::JediVictoryJK3MP( bool fett ) {
	idActor *victim = jediVictimJK3MP.GetEntity( );
	if ( !victim || victim->health > 0 || victim->GetInstance( ) != GetInstance( ) ||
		 ( GetEnemy( ) && GetEnemy( ) != victim ) || jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player ) {
		jediVictimJK3MP = NULL;
		return false;
	}
	const int	 now   = gameLocal.time;
	const idVec3 delta = GetEyePosition( ) - jkx::OutcastActorOrigin( *victim );
	const bool	 walk =
		jkx::JediVictoryWalkJK3MP( spawnArgs.GetBool( "chaseEnemies", "1" ), delta.ToVec2( ).LengthSqr( ) );
	if ( fett ) {
		int					   walkTime = spawnArgs.GetInt( "walkDebounceTime" );
		int					   deadline = spawnArgs.GetInt( "gloatTime", "-1" );
		const jkx::gloatStep_t step		= jkx::JediApproachVictoryJK3( now, walkTime, deadline, walk );
		spawnArgs.SetInt( "walkDebounceTime", walkTime );
		spawnArgs.SetInt( "gloatTime", deadline );
		if ( step == jkx::gloatStep_t::Speak ) {
			AddVoiceEventJK3MP( "snd_victory", 1 + JediRandomJK3MP( 3 ), 3000 );
			gameLocal.world->spawnArgs.SetInt(
				va( "jediSpeechDebounceTime%d_%d", GetInstance( ), int( jkx::ArenaNPCSide( *this ) ) ), now + 3000 );
		}
	} else {
		if ( !jkx::TimerDone( spawnArgs, "parryTime", now ) ) {
			spawnArgs.SetInt( "parryTime", -1 );
			spawnArgs.SetInt( "saberDefenseDebounce", now + 500 );
		}
		spawnArgs.Delete( "saberBlocked" );
		const bool flying = jediFlightJK3MP.rank != 0;
		const bool lit	  = spawnArgs.GetBool( "saber_active" ) && !spawnArgs.GetInt( "saberHolstered" );
		// In codemp erosion requires flight, yet the nested voice test
		// requires it to have ended. Deactivation does not recall a hilt.
		if ( lit && flying ) {
			JediErosionJK3MP( -3 );
			spawnArgs.SetInt( "gloatTime", now + 10000 );
		}
		if ( !lit && !flying && jkx::TimerDone( spawnArgs, "gloatTime", now ) ) {
			jediVictimJK3MP = NULL;
			return false;
		}
		if ( !walk && health < spawnArgs.GetInt( "max_health" ) && !spawnArgs.GetBool( "force_heal" ) ) {
			JediPowerStartJK3MP( "heal" );
		}
	}
	if ( walk && ( !fett || !jkx::TimerDone( spawnArgs, "gloatTime", now ) ) ) {
		MoveTo( victim->GetPhysics( )->GetOrigin( ), 64 );
		move.fl.idealRunning = false;
	} else if ( move.moveCommand == MOVE_TO_ENEMY || move.moveCommand == MOVE_TO_POSITION ) {
		StopMove( MOVE_STATUS_DONE );
	}
	jediFocusJK3MP = victim;
	TurnToward( victim->GetPhysics( )->GetOrigin( ) );
	// NPC_BSJedi_Default can still retarget while approaching a corpse.
	if ( spawnArgs.GetInt( "mind_trick_until" ) < now ) {
		idEntity *other = PickEnemyJK3MP( );
		if ( other && SetEnemy( other ) ) {
			previousEnemyJK3MP = victim;
			jediVictimJK3MP	   = NULL;
			jediFocusJK3MP	   = other;
		}
	}
	spawnArgs.SetInt( "enemyCheckDebounceTime", now + 1000 + JediRandomJK3MP( 2001 ) );
	return true;
}

// OpenJK adds a melee-only behavior before forced march. The temporary
// rage is a body effect, not a player Force cast with an upkeep timer.
void jkxNPC::JediDestroyerJK3MP( ) {
	idEntity *target = GetEnemy( );
	if ( !target || target->health <= 0 || target->IsHidden( ) || target->GetInstance( ) != GetInstance( ) ) {
		if ( target ) {
			ClearEnemy( false );
		}
		JediPatrolJK3MP( );
		return;
	}
	if ( !spawnArgs.GetInt( "charmUntil" ) && !spawnArgs.GetBool( "force_rage" ) ) {
		spawnArgs.SetBool( "force_rage", true );
		SendBodyPowerJK3MP( -1 );
		JediDestroyerLoopJK3MP( true );
	}
	if ( GetPainDebounceTime( ) <= gameLocal.time && CheckClassicEnemyJK3MP( ) && GetEnemy( ) ) {
		JediPursueJK3MP( *GetEnemy( ), true );
	}
}

void jkxNPC::JediDestroyerLoopJK3MP( bool active ) {
	if ( active == spawnArgs.GetBool( "destroyerLoop" ) ||
		 idStr::Icmp( spawnArgs.GetString( "npc_type" ), "cultist_destroyer" ) ) {
		return;
	}
	// The body-power event also reaches initial observers. Start the loop
	// locally on each peer so a late join does not restart everyone else.
	if ( active ) {
		StartSound( "snd_destroyer_loop", SND_CHANNEL_BODY2, 0, false, NULL );
	} else {
		StopSound( SND_CHANNEL_BODY2, false );
	}
	spawnArgs.SetBool( "destroyerLoop", active );
}

void jkxNPC::JediDestroyerAttackJK3MP( int reach ) {
	if ( !jkx::JediArmDestroyerJK3MP( reach ) ) {
		return;
	}
	// OpenJK holds BOTH_FORCE_RAGE until its torso timer expires. The
	// windup survives target loss and cannot be interrupted by damage.
	const int anim = animator.GetAnim( "BOTH_FORCE_RAGE" );
	if ( !anim ) {
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	animator.Clear( ANIMCHANNEL_TORSO, gameLocal.time, 0 );
	animator.Clear( ANIMCHANNEL_LEGS, gameLocal.time, 0 );
	animator.PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
	const int until = gameLocal.time + animator.AnimLength( anim );
	fl.takedamage	= false;
	SetPainDebounceTime( until );
	spawnArgs.SetInt( "destroyerUntil", until );
	if ( !spawnArgs.GetBool( "force_rage" ) ) {
		spawnArgs.SetBool( "force_rage", true );
		SendBodyPowerJK3MP( -1 );
	}
}

void jkxNPC::JediDestroyerFinishJK3MP( ) {
	const int now	= gameLocal.time;
	const int until = spawnArgs.GetInt( "destroyerUntil" );
	if ( until < 0 ) {
		return;
	}
	if ( now >= nextSenseJK3MP ) {
		nextSenseJK3MP = now + jkx::NPC_BEGIN_MS;
		if ( jkx::JediExplodeJK3MP( until, now ) ) {
			// WP_Explode deliberately drops team protection and damage
			// reception before applying splash, then fires linked targets.
			spawnArgs.SetInt( "destroyerUntil", -1 );
			spawnArgs.Set( "npc_team", "team_free" );
			spawnArgs.SetBool( "force_rage", false );
			JediDestroyerLoopJK3MP( false );
			SendBodyPowerJK3MP( -1 );
			gameLocal.RadiusDamage( jkx::OutcastActorOrigin( *this ), this, this, NULL, NULL,
									spawnArgs.GetString( "def_destroyer_damage" ) );
			// WP_Explode checks the current target after splash. SET_TARGET can
			// replace or clear the NPC's inherited link before detonation.
			const char *target = spawnArgs.GetString( "source_target" );
			if ( *target ) {
				idEntityPtr<idEntity> self( this );
				ActivateNamedTargets( target, GetName( ), this );
				if ( !self.GetEntity( ) ) {
					return;
				}
			}
			PostEventMS( &EV_Remove, 50 );
			return;
		}
		if ( GetEnemy( ) ) {
			TurnToward( jkx::ArenaSenseOrigin( *GetEnemy( ) ) );
		}
	}
	Turn( );
	physicsObj.SetDelta( vec3_origin );
	RunPhysics( );
	UpdateAnimation( );
	Present( );
}

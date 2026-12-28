// Copyright (C) 2026 JKX
const jk2ForceBinding_t &jkx::ForceBinding( int power ) {
	using fp = forceLoadout_t;
	if ( power == fp::Heal ) {
		return JK2_FORCE_BINDINGS[ 0 ];
	}
	if ( power >= fp::Speed && power <= fp::Lightning ) {
		return JK2_FORCE_BINDINGS[ power - 1 ];
	}
	// The two team commands occupy the middle of the MP index range.
	static const jk2ForceBinding_t extra[] = { { "rage", "force_rage_level", rageImpulse, 0 },
											   { "protect", "force_protect_level", protectImpulse, 0 },
											   { "absorb", "force_absorb_level", absorbImpulse, 0 },
											   { "healother", "force_team_heal_level", teamHealImpulse, 0 },
											   { "forcepowerother", "force_team_force_level", teamForceImpulse, 0 },
											   { "drain", "force_drain_level", -1, BUTTON_FORCE_DRAIN },
											   { "sight", "force_sight_level", seeingImpulse, 0 } };
	static_assert( sizeof( extra ) / sizeof( extra[ 0 ] ) == fp::See - fp::Rage + 1 );
	if ( power >= fp::Rage && power <= fp::See ) {
		return extra[ power - fp::Rage ];
	}
	assert( power == fp::Levitation );
	return JK2_FORCE_BINDINGS[ JK2_SELECTABLE_FORCE_COUNT ];
}

int jkx::SelectedForceMP( const char *name ) {
	for ( int power : forceOrder::arena ) {
		if ( !idStr::Icmp( name, ForceBinding( power ).name ) ) {
			return power;
		}
	}
	return -1;
}

const char *jkx::SelectedForcePower( const idPlayer &player ) {
	if ( gameLocal.CampaignTitle( ) == TITLE_UNSET ) {
		return selectedForcePower.GetString( );
	}

	// Explicit console edits take precedence over a restored campaign selection.
	const char *selection = selectedForcePower.IsModified( )
								? selectedForcePower.GetString( )
								: player.spawnArgs.GetString( "force_selection", selectedForcePower.GetString( ) );
	if ( CampaignBinding( player, selection ) >= 0 ) {
		return selection;
	}

	// Raven's CG_GameStateReceived starts on index FP_HEAL (zero) in showPowers.
	// Academy puts Absorb there. Never rewrite a different title's archived binding.
	return AcademyForce( player ) ? "absorb" : "heal";
}

void jkx::StoreCampaignSelectors( idPlayer &player ) {
	// Raven's CG_WriteTheEvilCGHackStuff saves FPSL and IVSL, not the HUD timers.
	// Use the saved player dictionary, not the loadout copied to the next level.
	if ( selectedForcePower.IsModified( ) || !player.spawnArgs.FindKey( "force_selection" ) ) {
		player.spawnArgs.Set( "force_selection", SelectedForcePower( player ) );
	}
	player.spawnArgs.SetInt( "inventory_selection", player.classicSelector.item );
}

void jkx::RestoreCampaignSelectors( idPlayer &player ) {
	if ( IsJK2ForceWorld( ) ) {
		player.RestoreForceSP( );
	}
	if ( CampaignBinding( player, player.spawnArgs.GetString( "force_selection" ) ) < 0 ) {
		player.spawnArgs.Delete( "force_selection" );
	}
	selectedForcePower.ClearModified( );
	const int item				= player.spawnArgs.GetInt( "inventory_selection" );
	player.classicSelector.item = item >= 0 && item < CLASSIC_SP_ITEM_COUNT ? item : 0;
}

void idPlayer::CycleJK2ForceSelection( bool reverse ) {
	const jkx::gameVariant_t	variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const jkx::forceOrder_t		order	= jkx::ForceOrder( variant );
	const jkxMultiplayerPlayer *arena	= NULL;
	if ( gameLocal.isMultiplayer ) {
		if ( !IsType( jkxMultiplayerPlayer::Type ) || spectating || health <= 0 ) {
			return;
		}
		arena = static_cast<const jkxMultiplayerPlayer *>( this );
	} else if ( !IsJK2ForceWorld( ) || gameLocal.inCinematic ) {
		return;
	}
	if ( arena && jkx::CycleInventoryForForce( variant, ( usercmd.buttons & BUTTON_USE ) != 0, true ) ) {
		jkxClassicHud::CycleInvenJK3MP( *this, reverse ? "invprev" : "invnext" );
		return;
	}
	if ( !arena ) {
		// SetForcePowerTime gives a visible selector 130 ms to swap out.
		// Only replace its presentation. The weapon still owns its switch timer.
		const int selected =
			jkx::WeaponStripTimeSP( gameLocal.time, Max( weaponSwitchTime, classicSelector.spawnWeaponTime ),
									classicSelector.itemEndTime, classicSelector.forceEndTime );
		const int weaponEnd = selected > 0 ? selected - WEAPON_SWITCH_DELAY + CLASSIC_SELECTOR_HOLD_TIME : 0;
		classicSelector.forceEndTime =
			jkx::SelectionTimeSP( gameLocal.time, classicSelector.itemEndTime, weaponEnd ) + CLASSIC_SELECTOR_HOLD_TIME;
		classicSelector.itemEndTime = 0;
	}
	const char *current = jkx::SelectedForcePower( *this );
	int			index	= reverse ? 0 : order.count - 1;
	for ( int i = 0; i < order.count; ++i ) {
		if ( !idStr::Icmp( current, jkx::ForceBinding( order.powers[ i ] ).name ) ) {
			index = i;
			break;
		}
	}
	for ( int i = 0; i < order.count; ++i ) {
		index							 = ( index + ( reverse ? order.count - 1 : 1 ) ) % order.count;
		const jk2ForceBinding_t &binding = jkx::ForceBinding( order.powers[ index ] );
		const int level = arena ? arena->ForceRank( binding.powerLevelKey ) : spawnArgs.GetInt( binding.powerLevelKey );
		if ( level <= 0 ) {
			continue;
		}
		if ( arena ) {
			selectedForcePower.SetString( binding.name );
		} else {
			spawnArgs.Set( "force_selection", binding.name );
			selectedForcePower.ClearModified( );
		}
		if ( arena ) {
			classicSelector.forceEndTime = gameLocal.time + CLASSIC_SELECTOR_HOLD_TIME;
		} else if ( variant == jkx::gameVariant_t::JK2SP ) {
			const idDict *assets = gameLocal.FindEntityDefDict( "force_assets", false );
			if ( assets && *assets->GetString( "snd_select" ) ) {
				soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, assets->GetString( "snd_select" ) );
			}
		}
		return;
	}
	if ( arena && jkx::CycleInventoryForForce( variant, false, false ) ) {
		jkxClassicHud::CycleInvenJK3MP( *this, reverse ? "invprev" : "invnext" );
	}
}

void idPlayer::UseGivenForceSP( int number ) {
	if ( !IsJK2ForceWorld( ) ) {
		return;
	}
	const int power = jkx::GivenForcePowerSP( number, jkx::AcademyForce( *this ) );
	if ( power < 0 ) {
		return;
	}
	const jk2ForceBinding_t &binding = jkx::ForceBinding( power );
	if ( binding.heldButton ) {
		// GENCMD_FORCE_* requests one invocation, not a latched console channel.
		forceGivenButton = binding.heldButton;
	} else {
		UseJK2ForceBinding( binding.name );
	}
}

#include "../sp/force/Telepathy.h"

void idPlayer::TriggerJK2ForceBinding( int selected ) {
	if ( selected >= firstAcademyBinding ) {
		if ( CanUseJK2Force( this ) ) {
			jkx::ForcePowerStartJK3( *this, jkx::campaignPower_t( selected - firstAcademyBinding ) );
		}
		return;
	}
	const jk2ForceBinding_t &binding = JK2_FORCE_BINDINGS[ selected ];
	if ( binding.impulse == JK2_MIND_TRICK_IMPULSE && privateCameraView &&
		 privateCameraView->spawnArgs.GetInt( "controlledTime" ) > gameLocal.time &&
		 spawnArgs.GetInt( "force_mindtrick_level" ) > 3 ) {
		ClearRemoteMouse( );
		return;
	}
	if ( !CanUseJK2Force( this ) || spawnArgs.GetInt( binding.powerLevelKey ) <= 0 ) {
		return;
	}
	if ( binding.impulse >= 0 ) {
		PerformImpulse( binding.impulse );
	} else if ( binding.heldButton == 0 ) {
		forceJumpRequested = true;
	}
}

void idPlayer::UseJK2ForceBinding( const char *name ) {
	if ( !IsJK2ForceWorld( ) ) {
		return;
	}
	const char *power	 = *name ? name : jkx::SelectedForcePower( *this );
	const int	selected = CampaignBinding( *this, power );
	if ( selected < 0 ) {
		gameLocal.Warning( "JKX: unknown Force power '%s'", power );
		return;
	}
	if ( selected == firstAcademyBinding + int( jkx::campaignPower_t::Drain ) ) {
		if ( CanUseJK2Force( this ) && spawnArgs.GetInt( "force_drain_level" ) > 0 ) {
			spawnArgs.Set( "force_console_channel", "drain" );
			forceConsoleBinding = selected;
		}
		return;
	}
	if ( selected >= firstAcademyBinding ) {
		TriggerJK2ForceBinding( selected );
		return;
	}
	const jk2ForceBinding_t &binding = JK2_FORCE_BINDINGS[ selected ];
	if ( binding.heldButton != 0 ) {
		if ( CanUseJK2Force( this ) && spawnArgs.GetInt( binding.powerLevelKey ) > 0 ) {
			forceConsoleBinding = selected;
			spawnArgs.Set( "force_console_channel", binding.name );
		}
		return;
	}
	TriggerJK2ForceBinding( selected );
}

void idPlayer::ReleaseJK2ForceBinding( ) {
	spawnArgs.Delete( "force_console_channel" );
	forceConsoleBinding = -1;
	forceGivenButton	= 0;
	forceJumpRequested	= false;
}

void idPlayer::UpdateJK2ForceBinding( ) {
	if ( jkx::AcademyForce( *this ) ) {
		jkx::CheckForcedThrowsJK3( spawnArgs, [ this ]( bool pull ) {
			ForceThrow( this, pull );
		} );
	}
	if ( !CanUseJK2Force( this ) ) {
		ReleaseJK2ForceBinding( );
		return;
	}
	const bool academy	= jkx::AcademyForce( *this );
	const bool down		= ( usercmd.buttons & BUTTON_FORCE ) != 0;
	const int  channels = BUTTON_FORCE_GRIP | BUTTON_FORCE_LIGHTNING | ( academy ? BUTTON_FORCE_DRAIN : 0 );
	if ( down || ( usercmd.buttons & channels ) ) {
		spawnArgs.Delete( "force_console_channel" );
		forceConsoleBinding = -1;
	}

	// PM_CheckForceUseButton samples the current selection on every command.
	// A direct channel and selected use can coexist. Only Academy's instant
	// powers require a release, even when selection changes during a hold.
	const int selected = down ? CampaignBinding( *this, jkx::SelectedForcePower( *this ) ) : forceConsoleBinding;
	usercmd.buttons |= forceGivenButton;
	forceGivenButton = 0;
	if ( selected == firstAcademyBinding + int( jkx::campaignPower_t::Drain ) ) {
		usercmd.buttons |= BUTTON_FORCE_DRAIN;
	} else if ( selected >= 0 && selected < firstAcademyBinding && JK2_FORCE_BINDINGS[ selected ].heldButton ) {
		usercmd.buttons |= JK2_FORCE_BINDINGS[ selected ].heldButton;
	} else if ( selected >= 0 && down && jkx::CampaignForceTap( academy, ( oldButtons & BUTTON_FORCE ) != 0 ) ) {
		TriggerJK2ForceBinding( selected );
	}
	// WP_CheckForcedPowers applies Lightning after Grip without cancelling its pending request.
	const bool forcedLightning = academy && spawnArgs.GetBool( "script_force_lightning" );
	if ( forcedLightning || ( academy && spawnArgs.GetBool( "script_force_grip" ) ) ) {
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM | BUTTON_FORCE | BUTTON_FORCE_DRAIN |
							  BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_GRIP );
		usercmd.buttons |= forcedLightning ? BUTTON_FORCE_LIGHTNING : BUTTON_FORCE_GRIP;
	}
	if ( gameLocal.time < spawnArgs.GetInt( "force_weapon_until" ) || spawnArgs.GetInt( "force_grip_target" ) != 0 ) {
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	}
	if ( forceJumpRequested ) {
		forceJumpRequested = false;
		usercmd.upmove	   = 127;
	}
}

static bool HealBusySP( idPlayer &player ) {
	const bool weaponTime = player.WeaponDropping( ) || player.WeaponRaising( ) ||
							player.spawnArgs.GetInt( "force_weapon_until" ) > gameLocal.time ||
							( player.weapon && player.weapon->GetNextAttackTime( ) > gameLocal.time ) ||
							( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) &&
							  static_cast<jkxWeaponSaber *>( player.weapon )->HeldMoves( ).Committed( ) );
	return jkx::HealBusySP( jkx::AcademyForce( player ), player.GetCurrentWeapon( ) >= 0, weaponTime,
							player.GetPainDebounceTime( ), gameLocal.time );
}

void idPlayer::ForceHeal( ) {
	if ( !CanUseJK2Force( this ) || jkxSaberMoveController::IsPaired( this ) ) {
		return;
	}
	const int energy = CampaignForcePower( *this );
	if ( !jkx::ForceStartBlockedSP( *this ) && spawnArgs.GetInt( "force_heal_level" ) > 0 &&
		 spawnArgs.GetInt( "force_heal_remaining" ) == 0 && health < inventory.maxHealth &&
		 energy >= JK2_FORCE_HEAL_MIN_ENERGY && !HealBusySP( *this ) ) {
		// Raven ForceHeal makes the first rank a meditation. Extinguish the
		// saber before the pose so an unfinished saber move cannot play through it.
		if ( spawnArgs.GetInt( "force_heal_level" ) == 1 ) {
			if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
				static_cast<jkxWeaponSaber *>( weapon )->ExtinguishForMeditation( );
			}
			StartJK2ForceGesture( *this, "BOTH_FORCEHEAL_START", 0 );
		}
		jkx::RecordPower( *this, "heal" );
		jkx::PlayForceCue( *this, "snd_heal" );
		const int amount = ForceHealAmount( *this );
		spawnArgs.SetInt( "force_heal_remaining", JK2_FORCE_HEAL_MAX_POINTS * amount );
	}
}

#include "../jk3sp/weapon/MissileDodge.inl"

void idPlayer::ForceSpeed( int duration ) {
	if ( !CanUseJK2Force( this ) ) {
		return;
	}
	const int until = spawnArgs.GetInt( "force_speed_until" );
	if ( jkx::CancelSpeed( jkx::GameVariant( GetGameTitle( ), false ), gameLocal.time, until,
						   spawnArgs.GetInt( "force_deactivate" ) ) ) {
		spawnArgs.SetInt( "force_speed_until", 0 );
		return;
	}
	const int rank	 = spawnArgs.GetInt( "force_speed_level" );
	const int energy = CampaignForcePower( *this );
	if ( rank > 0 && !jkx::SpeedActive( gameLocal.time, until ) && !jkxSaberMoveController::IsPaired( this ) &&
		 jkx::ForceAvailableSP( energy, JK2_FORCE_SPEED_COST ) &&
		 !jkx::ForceStartBlockedSP( *this, jkx::forceActionSP_t::Speed ) ) {
		SpendForcePower( spawnArgs, energy - JK2_FORCE_SPEED_COST );
		const float scale = jkx::ForceSpeedScale( rank );
		if ( jkx::AcademyForce( *this ) ) {
			if ( rank > 2 ) {
				spawnArgs.SetInt( "force_speed_started", gameLocal.time );
			}
			jkx::DebounceForceDeactivateTime( *this, gameLocal.time );
		}
		const int time = duration > 0 ? duration : idMath::FtoiFast( JK2_FORCE_SPEED_DURATION * scale );
		spawnArgs.SetInt( "force_speed_until", gameLocal.time + time );
		jkx::RecordPower( *this, "speed" );
		jkx::PlayForceCue( *this, "snd_speed" );
	}
}

void idPlayer::UpdateJK2ForceHeal( ) {
	const int remaining = spawnArgs.GetInt( "force_heal_remaining" );
	if ( remaining <= 0 ) {
		return;
	}
	const int  rank				   = spawnArgs.GetInt( "force_heal_level" );
	const int				energy				= CampaignForcePower( *this );
	const bool interruptedByCombat = ( usercmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) != 0 || HealBusySP( *this );
	const bool moving			   = usercmd.forwardmove != 0 || usercmd.rightmove != 0 || usercmd.upmove > 0;
	const jkx::healStepSP_t step =
		jkx::HealStepSP( rank, interruptedByCombat, moving, gameLocal.time, spawnArgs.GetInt( "force_heal_next" ),
						 energy >= JK2_FORCE_HEAL_PER_POINT );
	if ( !CanUseJK2Force( this ) || health >= inventory.maxHealth || step == jkx::healStepSP_t::Stop ) {
		spawnArgs.SetInt( "force_heal_remaining", 0 );
		return;
	}
	if ( step == jkx::healStepSP_t::Heal ) {
		const int amount = ForceHealAmount( *this );
		const int healed = Min( amount, Min( remaining, inventory.maxHealth - health ) );
		health += healed;
		spawnArgs.SetInt( "force_heal_remaining", remaining - healed );
		spawnArgs.SetInt( "force_heal_next", gameLocal.time + jkx::HealIntervalSP( rank ) );
		SpendForcePower( spawnArgs, energy - JK2_FORCE_HEAL_PER_POINT );
	}
}

static idEntity *GripTargetSP( idPlayer &player, const idVec3 &eye, const idVec3 &forward ) {
	idActor *enemy = jkx::PlayerLookEnemy( player );
	trace_t	 trace;
	if ( enemy && !enemy->IsHidden( ) ) {
		const idVec3 point = enemy->GetPhysics( )->GetOrigin( ) - enemy->GetPhysics( )->GetGravityNormal( ) * 24.0f;
		const float	 distanceSquared =
			( enemy->GetPhysics( )->GetOrigin( ) - player.GetPhysics( )->GetOrigin( ) ).LengthSqr( );
		if ( jkx::GripEnemySP( jkx::AcademyForce( player ), jkx::ForceFacingSP( point - eye, player.viewAngles ),
							   distanceSquared, jkx::GripKeyCarrier( *enemy ), player.fl.noknockback ) ) {
			const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( eye );
			const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, point );
			gameLocal.pvs.FreeCurrentPVS( pvs );
			if ( visible ) {
				gameLocal.TracePoint( &player, trace, eye, point, MASK_SHOT_BOUNDINGBOX, &player );
				if ( trace.fraction == 1.0f || gameLocal.GetTraceEntity( trace ) == enemy ) {
					return enemy;
				}
			}
		}
	}
	const idVec3 hand = jkx::GripJoint( player, "lhand" );
	gameLocal.TracePoint( &player, trace, hand, hand + forward * JK2_FORCE_GRIP_RANGE, MASK_SHOT_BOUNDINGBOX, &player );
	idEntity *hit = trace.fraction > 0.0f && trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	if ( hit && hit->IsType( jkxMount::Type ) && jkx::AcademyForce( player ) ) {
		jkxMount &mount = *static_cast<jkxMount *>( hit );
		idActor	 *pilot = jkx::GripPilotSP( player, mount );
		if ( mount.spawnArgs.GetBool( "trace_vehicle" ) ) {
			idActor *driver = mount.GetNumPositions( ) ? mount.GetPosition( 0 )->GetDriver( ) : NULL;
			gameLocal.Printf( "gripPilot %s driver %s visible=%d\n", mount.GetName( ),
							  driver ? driver->GetName( ) : "none", int( pilot != NULL ) );
		}
		return pilot;
	}
	return hit;
}

static bool GripTargetAI( const idEntity *target ) {
	return target && target->IsType( idAI::Type ) &&
		   ( target->IsType( jkxNPC::Type ) || target->spawnArgs.GetBool( "force_grippable" ) );
}

static bool CanGripJK2Actor( const idPlayer *player, const idEntity *target ) {
	return GripTargetAI( target ) && jkx::GripVictimSP( *player, *target );
}

void idPlayer::RestoreForceSP( ) {
	// The engine has restored the spawn generations and every actor's
	// dictionary. Validate the existing cast without tracing for a new target,
	// charging its activation cost again, or replaying an input pulse.
	const bool allowed	= CanUseJK2Force( this );
	forceGivenButton	= 0;
	forceJumpRequested	= false;
	forceConsoleBinding = -1;
	if ( spawnArgs.FindKey( "force_console_channel" ) ) {
		const int  selected = CampaignBinding( *this, spawnArgs.GetString( "force_console_channel" ) );
		const bool drain	= selected == firstAcademyBinding + int( jkx::campaignPower_t::Drain );
		const bool held = selected >= 0 && selected < firstAcademyBinding && JK2_FORCE_BINDINGS[ selected ].heldButton;
		const int  rank = drain	 ? spawnArgs.GetInt( "force_drain_level" )
						  : held ? spawnArgs.GetInt( JK2_FORCE_BINDINGS[ selected ].powerLevelKey )
								 : 0;
		if ( jkx::RestoreForceHoldSP( held, drain, jkx::AcademyForce( *this ), rank, allowed ) ) {
			forceConsoleBinding = selected;
		} else {
			spawnArgs.Delete( "force_console_channel" );
		}
	}
	const int owner = gameLocal.GetSpawnId( this );
	const int grip	= spawnArgs.GetInt( "force_grip_target" );
	if ( grip ) {
		idEntityPtr<idEntity> ref;
		ref.SetSpawnId( grip );
		const idEntity *target = ref.GetEntity( );
		if ( !allowed ||
			 !jkx::RestoreForceLinkSP( CanGripJK2Actor( this, target ),
									   target ? target->spawnArgs.GetInt( "force_grip_owner" ) : 0, owner ) ) {
			StopJK2ForceGrip( );
			if ( forceConsoleBinding == CampaignBinding( *this, "grip" ) ) {
				ReleaseJK2ForceBinding( );
			}
		}
	}
	const int trick = spawnArgs.GetInt( "mind_trick_target" );
	if ( trick ) {
		idEntityPtr<idEntity> ref;
		ref.SetSpawnId( trick );
		const idEntity *target = ref.GetEntity( );
		if ( !jkx::RestoreForceLinkSP( target != NULL, target ? target->spawnArgs.GetInt( "mind_trick_owner" ) : 0,
									   owner ) ||
			 target->spawnArgs.GetInt( "mind_trick_until" ) <= gameLocal.time ) {
			spawnArgs.Delete( "mind_trick_target" );
		}
	}
	const int drainTarget = spawnArgs.GetInt( "force_drain_target" );
	if ( drainTarget && jkx::AcademyForce( *this ) ) {
		idEntityPtr<idEntity> ref;
		ref.SetSpawnId( drainTarget );
		if ( !allowed || !jkx::Drainable( *this, ref.GetEntity( ) ) ) {
			jkx::ForcePowerStopJK3( *this, jkx::campaignPower_t::Drain );
			if ( forceConsoleBinding == firstAcademyBinding + int( jkx::campaignPower_t::Drain ) ) {
				ReleaseJK2ForceBinding( );
			}
		}
	}
}

void idPlayer::StopJK2ForceGrip( ) {
	const int targetSpawnId = spawnArgs.GetInt( "force_grip_target" );
	if ( targetSpawnId == 0 ) {
		return;
	}
	spawnArgs.SetInt( "force_grip_target", 0 );
	idEntityPtr<idEntity> reference;
	reference.SetSpawnId( targetSpawnId );
	idEntity *target = reference.GetEntity( );
	if ( target != NULL && target->spawnArgs.GetInt( "force_grip_owner" ) == gameLocal.GetSpawnId( this ) ) {
		jkx::ReleaseGripHold( *target, spawnArgs.GetInt( "force_grip_level" ) );
	}
}

void idPlayer::UpdateJK2ForceGrip( ) {
	const bool held	   = ( usercmd.buttons & BUTTON_FORCE_GRIP ) != 0;
	const int powerLevel = idMath::ClampInt( 0, 3, spawnArgs.GetInt( "force_grip_level" ) );
	if ( ( !held && powerLevel > 1 ) || powerLevel == 0 || !CanUseJK2Force( this ) ) {
		StopJK2ForceGrip( );
		return;
	}
	const int	 ownerId	   = gameLocal.GetSpawnId( this );
	const idVec3 eye		   = GetEyePosition( );
	const idVec3 forward	   = viewAngles.ToForward( );
	const int	 targetSpawnId = spawnArgs.GetInt( "force_grip_target" );
	if ( targetSpawnId != 0 && ( CampaignForcePower( *this ) < 1 ||
								 ( powerLevel == 1 && gameLocal.time > spawnArgs.GetInt( "force_grip_end" ) ) ) ) {
		StopJK2ForceGrip( );
		return;
	}
	// WP_ForcePowersUpdate samples the held button each command. A miss
	// still starts weaponTime, then a later command can try again.
	const int	weaponUntil = spawnArgs.GetInt( "force_weapon_until" );
	const float scale		= jkx::SpeedActive( gameLocal.time, spawnArgs.GetInt( "force_speed_until" ) )
								  ? jkx::PlayerForceTimeScale( *this )
								  : 1.0f;
	const int gripTime = jkx::GripWeaponTimeSP( scale );
	int			energy		= CampaignForcePower( *this );
	idEntity *target = NULL;
	if ( targetSpawnId != 0 ) {
		idEntityPtr<idEntity> reference;
		reference.SetSpawnId( targetSpawnId );
		target = reference.GetEntity( );
		if ( !CanGripJK2Actor( this, target ) || target->spawnArgs.GetInt( "force_grip_owner" ) != ownerId ||
			 ( powerLevel == 1 && !target->GetPhysics( )->HasGroundContacts( ) ) ) {
			StopJK2ForceGrip( );
			return;
		}
		if ( powerLevel > 1 && !IsZoomed( ) && !spawnArgs.GetInt( "leanofs" ) ) {
			spawnArgs.SetInt( "force_weapon_until", gameLocal.time + gripTime );
		}
	} else {
		if ( !jkx::TryGripSP( held, gameLocal.time, weaponUntil ) || IsZoomed( ) || spawnArgs.GetInt( "leanofs" ) ||
			 energy < jk2::GRIP_MIN_ENERGY || jkxSaberMoveController::IsPaired( this ) ||
			 jkx::ForceStartBlockedSP( *this, jkx::forceActionSP_t::Grip ) ) {
			return;
		}
		StartJK2ForceGesture( *this, "BOTH_FORCEGRIP_HOLD", gripTime );
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		target = GripTargetSP( *this, eye, forward );
		if ( !GripTargetAI( target ) || !jkx::CanStartGripSP( *this, *static_cast<idActor *>( target ) ) ||
			 target->spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time ||
			 ( target->spawnArgs.GetBool( "duelJumping" ) && target->spawnArgs.GetFloat( "jumpStartHeight" ) != 0 ) ) {
			return;
		}
		// Named Jedi can counter the attempt before the team and Absorb checks.
		if ( target->IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( target )->RepelGrip( *this, powerLevel ) ) {
			return;
		}
		// Avoid accidentally choking an ally during combat. Raven permits
		// a deliberate grip without an enemy or against the enemy itself.
		const idActor *enemy = jkx::PlayerLookEnemy( *this );
		if ( enemy && enemy != target && static_cast<idActor *>( target )->team == team ) {
			return;
		}
		if ( jkx::GrabConversionJK3( *this, *target, powerLevel ) >= 0 ||
			 ( powerLevel == 1 && !target->GetPhysics( )->HasGroundContacts( ) ) ) {
			return;
		}
		if ( jkx::AcademyForce( *this ) && !jkx::EjectGripPilotSP( *static_cast<idActor *>( target ) ) ) {
			return;
		}
		jkx::StopForceDefenses( *this );
		spawnArgs.SetInt( "force_grip_target", gameLocal.GetSpawnId( target ) );
		spawnArgs.SetInt( "force_grip_end", powerLevel == 1 ? gameLocal.time + 5000 : 0 );
		spawnArgs.SetInt( "force_grip_tick", gameLocal.time + jk2::GripFirstDelay( powerLevel ) );
		jkx::StartGripHold( *this, *static_cast<idActor *>( target ) );
		energy -= JK2_FORCE_GRIP_START_COST;
		spawnArgs.SetInt( "forcePower", energy );
		jkx::RecordPower( *this, "grip" );
		jkx::PlayForceCue( *this, "snd_grip" );
	}
	if ( jkx::JetEscapeJK3( *this, *target, false, spawnArgs.GetInt( "force_grip_tick" ) ) ||
		 ( target->IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( target )->BreakGrip( *this ) ) ) {
		StopJK2ForceGrip( );
		return;
	}
	const int residual = jkx::GrabConversionJK3( *this, *target, powerLevel );
	if ( residual == 0 || !jkx::UpdateGripHold( *this, *static_cast<idActor *>( target ), powerLevel, viewAngles ) ) {
		StopJK2ForceGrip( );
		return;
	}
	if ( gameLocal.time > spawnArgs.GetInt( "force_grip_tick" ) ) {
		const int damage = jkx::GripDamageSP( jk2::GripDamage( powerLevel ), residual );
		if ( damage > 0 ) {
			// Availability tests one point. The final squeeze may spend the
			// remaining one or two points, then the next command stops Grip.
			jkx::ForcePowerDrain( *this, JK2_FORCE_GRIP_TICK_COST );
			idEntityPtr<idEntity> damaged( target );
			static_cast<idActor *>( target )->SetPainDebounceTime( 0 );
			target->Damage( this, this, forward, "damage_force_grip", damage, INVALID_JOINT );
			target = damaged.GetEntity( );
			if ( target == NULL || target->health <= 0 ) {
				StopJK2ForceGrip( );
				return;
			}
			static_cast<idActor *>( target )->SetPainDebounceTime( gameLocal.time + 2000 );
		}
		spawnArgs.SetInt( "force_grip_tick",
						  gameLocal.time + jk2::GripTickDelay( gameLocal.random, powerLevel, false ) );
	}
	target->spawnArgs.SetInt( "force_grip_until", gameLocal.time + JK2_FORCE_GRIP_HOLD_MSEC );
	usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
}

void idPlayer::ClearJK2MindTrick( ) {
	const int targetSpawnId = spawnArgs.GetInt( "mind_trick_target" );
	if ( targetSpawnId == 0 ) {
		return;
	}
	spawnArgs.SetInt( "mind_trick_target", 0 );
	idEntityPtr<idEntity> reference;
	reference.SetSpawnId( targetSpawnId );
	idEntity *target = reference.GetEntity( );
	if ( target != NULL && target->spawnArgs.GetInt( "mind_trick_owner" ) == gameLocal.GetSpawnId( this ) ) {
		target->spawnArgs.SetInt( "mind_trick_owner", 0 );
		target->spawnArgs.SetInt( "mind_trick_until", 0 );
	}
}

// WP_ForceTelepathy consults the SP pilot registry before converting an armed enemy.
static bool PilotAnyVehiclesRegistered( ) {
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent->IsType( jkxMount::Type ) && ent->health > 0 && !static_cast<jkxMount *>( ent )->HasDrivers( ) &&
			 !idStr::Icmp( ent->spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
			return true;
		}
	}
	return false;
}

static bool TelepathyTargetSP( idEntity &target, bool academy ) {
	if ( !target.IsType( jkxNPC::Type ) ) {
		return target.IsType( idAI::Type ) && target.spawnArgs.GetBool( "mind_trickable" ) &&
			   ( !academy || target.health > 0 );
	}
	// The telepathy list differs from Grip. In particular Sentry is not excluded.
	const char *machines[] = { "galakmech", "atst",	 "probe", "gonk",	"r2d2",	  "r5d2",
							   "mark1",		"mark2", "mouse", "seeker", "remote", "protocol" };
	for ( const char *name : machines ) {
		if ( jkx::ForceClass( target, name ) ) {
			return false;
		}
	}
	const bool machine = target.IsType( jkxGroundDroid::Type ) || target.IsType( jkxImperialProbe::Type ) ||
						 target.IsType( jkxGalakMech::Type );
	const bool mutant =
		jkx::ForceClass( target, "rancor" ) &&
		( target.spawnArgs.GetInt( "source_spawnflags", target.spawnArgs.GetString( "spawnflags" ) ) & 1 );
	const bool excluded = mutant || jkx::ForceClass( target, "assassin_droid" ) ||
						  jkx::ForceClass( target, "saber_droid" ) || jkx::ForceClass( target, "bobafett" );
	return jkx::MindTrickActorSP( academy, target.health, machine, excluded );
}

void idPlayer::ForceTelepathy( ) {
	const int powerLevel = idMath::ClampInt( 0, 4, spawnArgs.GetInt( "force_mindtrick_level" ) );
	const int energy	 = CampaignForcePower( *this );
	if ( powerLevel == 0 || energy < JK2_MIND_TRICK_COST || !CanUseJK2Force( this ) ||
		 jkx::ForceStartBlockedSP( *this, jkx::forceActionSP_t::MindTrick ) ||
		 spawnArgs.GetInt( "force_grip_target" ) != 0 ) {
		return;
	}
	int weaponUntil = Max( spawnArgs.GetInt( "force_weapon_until" ), weapon ? weapon->GetNextAttackTime( ) : 0 );
	if ( WeaponDropping( ) || WeaponRaising( ) ) {
		weaponUntil = Max( weaponUntil, weaponSwitch.deadline );
	}
	if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
		weaponUntil = Max( weaponUntil, static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).EndTime( ) );
	}
	if ( weaponUntil - gameLocal.time >= 800 || jkxSaberMoveController::IsPaired( this ) ) {
		return;
	}
	const idVec3 eye = GetEyePosition( );
	trace_t		 trace;
	const int	 mask = MASK_OPAQUE | CONTENTS_SLIME | CONTENTS_LAVA | CONTENTS_BODY;
	gameLocal.TracePoint( this, trace, eye, eye + viewAngles.ToForward( ) * 2048.0f, mask, this );
	const bool debug = !idStr::Cmp( ai_debugActions.GetString( ), "*" );
	if ( trace.fraction >= 1.0f ) {
		if ( debug ) {
			gameLocal.Printf( "FORCE_TOUCH_SKIP miss\n" );
		}
		return;
	}
	idEntity *target = gameLocal.GetTraceEntity( trace );
	if ( !target || trace.fraction <= 0.0f || target->spawnArgs.GetBool( "force_immune" ) ||
		 target->spawnArgs.GetBool( "no_force" ) ) {
		return;
	}
	idVec3		touchPoint	   = trace.endpos;
	idVec3		touchDirection = trace.c.normal;
	bool		playTouch	   = false;
	int			cost		   = JK2_MIND_TRICK_COST;
	const char *gesture		   = "BOTH_MINDTRICK1";
	const bool	academy		   = jkx::AcademyForce( *this );
	const int	duration	   = jkx::MindTrickDurationSP( academy, powerLevel );
	if ( academy && powerLevel <= 3 && target->IsType( jkxMount::Type ) && target->health > 0 &&
		 !target->spawnArgs.GetBool( "no_mind_trick" ) &&
		 !idStr::Icmp( target->spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
		target->spawnArgs.SetInt( "mind_trick_until", gameLocal.time + duration );
		target->spawnArgs.SetInt( "mind_trick_owner", gameLocal.GetSpawnId( this ) );
		spawnArgs.SetInt( "mind_trick_target", gameLocal.GetSpawnId( target ) );
		playTouch = true;
	} else if ( TelepathyTargetSP( *target, academy ) ) {
		idAI *actor = static_cast<idAI *>( target );
		jkxNPC *npc	  = actor->IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( actor ) : NULL;
		if ( actor->IsHidden( ) ) {
			return;
		}
		if ( npc && npc->ActivateMindTrick( ) ) {
			// BSET_MINDTRICK takes precedence even for allies and immune actors.
		} else if ( actor->team == team ) {
			cost = actor->health <= 0 || actor->spawnArgs.GetBool( "no_response" ) ? 0 : 1;
			if ( cost && npc ) {
				npc->RespondToMindTrick( *this );
			}
		} else {
			const jkx::weapon_t held	= jkxWeaponFire::Equipped( *actor );
			const bool			armed	= held != jkx::weapon_t::WP_NONE;
			const bool			noCharm = jkx::ForceClass( *actor, "tusken" ) || jkx::ForceClass( *actor, "noghri" );
			const bool vehicles = academy && powerLevel == 3 && armed && !noCharm && PilotAnyVehiclesRegistered( );
			const jkx::trickEnemy_t action = jkx::MindTrickEnemySP(
				academy, powerLevel, actor->spawnArgs.GetBool( "no_mind_trick" ), held == jkx::weapon_t::WP_SABER,
				jkx::ForceClass( *actor, "reborn" ), armed, noCharm, vehicles );
			if ( action == jkx::trickEnemy_t::Control && npc ) {
				if ( !BeginRemoteView( npc, duration ) ) {
					return;
				}
			} else if ( action == jkx::trickEnemy_t::Resist ) {
				if ( npc ) {
					npc->ResistMindTrick( );
				}
			} else if ( action == jkx::trickEnemy_t::Charm && npc ) {
				cost = 50;
				if ( energy < cost ) {
					return;
				}
				if ( armed ) {
					npc->Charm( *this, duration );
				}
			} else if ( action != jkx::trickEnemy_t::Blocked ) {
				actor->spawnArgs.SetInt( "mind_trick_owner", gameLocal.GetSpawnId( this ) );
				actor->spawnArgs.SetInt( "mind_trick_until", gameLocal.time + duration );
				spawnArgs.SetInt( "mind_trick_target", gameLocal.GetSpawnId( actor ) );
				if ( npc ) {
					npc->Confuse( *this );
				} else {
					actor->ClearEnemy( );
				}
			}
		}
		touchDirection = actor->viewAxis[ 0 ];
		jk2::ActorSightPose( *actor, touchPoint, &touchDirection, false );
		playTouch = true;
	} else {
		gesture = "BOTH_MINDTRICK2";
		if ( powerLevel > 1 && trace.fraction * 2048.0f > 64.0f ) {
			playTouch = true;
			jkx::AddAlertEvent( *this, trace.endpos, 512.0f, jkx::alertLevel_t::SUSPICIOUS, jkx::alertType_t::SOUND,
								true );
			jkx::AddAlertEvent( *this, trace.endpos, 512.0f, jkx::alertLevel_t::SUSPICIOUS, jkx::alertType_t::SIGHT,
								false, 50.0f );
		} else {
			if ( debug && powerLevel > 1 ) {
				gameLocal.Printf( "FORCE_TOUCH_SKIP close\n" );
			}
			cost = 0;
		}
	}
	if ( cost > 0 ) {
		jkx::RecordPower( *this, "mindtrick" );
		SpendForcePower( spawnArgs, energy - cost );
	}
	const float scale = jkx::SpeedActive( gameLocal.time, spawnArgs.GetInt( "force_speed_until" ) )
							? jkx::PlayerForceTimeScale( *this )
							: 1.0f;
	StartJK2ForceGesture( *this, gesture, jkx::GripWeaponTimeSP( scale ) );
	if ( playTouch ) {
		rvClientEffect *effect =
			gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, "effects/jk2/force_touch", false ), touchPoint,
								  touchDirection.ToMat3( ) );
		if ( debug && effect ) {
			gameLocal.Printf( "FORCE_TOUCH target=%s origin=%s direction=%s\n", target->GetName( ),
							  touchPoint.ToString( 2 ), touchDirection.ToString( 2 ) );
		}
	}
}

void idPlayer::UpdateJK2ForceLightning( ) {
	const bool held	   = ( usercmd.buttons & BUTTON_FORCE_LIGHTNING ) != 0;
	int		   lightningEndTime = spawnArgs.GetInt( "force_lightning_until" );
	if ( !held && !lightningEndTime ) {
		return;
	}
	const int now		 = gameLocal.time;
	const int powerLevel = idMath::ClampInt( 0, 3, spawnArgs.GetInt( "force_lightning_level" ) );
	const int energy	 = CampaignForcePower( *this );
	if ( powerLevel == 0 || !CanUseJK2Force( this ) || spawnArgs.GetInt( "force_grip_target" ) != 0 || energy < 1 ||
		 ( lightningEndTime && now > lightningEndTime ) ) {
		if ( lightningEndTime ) {
			spawnArgs.SetInt( "force_lightning_until", 0 );
			spawnArgs.SetInt( "lightningDebounce", now + jkx::LightningCooldownSP( powerLevel ) );
		}
		return;
	}
	if ( !lightningEndTime ) {
		if ( !jkx::LightningReadySP( powerLevel, now, spawnArgs.GetInt( "lightningDebounce" ), energy ) ||
			 spawnArgs.GetInt( "leanofs" ) || IsZoomed( ) || spawnArgs.GetBool( "binoculars_active" ) ||
			 spawnArgs.GetBool( "goggles_active" ) || jkxSaberMoveController::IsPaired( this ) ||
			 jkx::ForceStartBlockedSP( *this, jkx::forceActionSP_t::Lightning ) ) {
			return;
		}
		if ( powerLevel == 1 ) {
			const int duration = jkx::NominalAnimLength( animator, animator.GetAnim( "BOTH_FORCELIGHTNING" ) );
			if ( duration <= 0 ) {
				return;
			}
			lightningEndTime = now + duration;
		}
		jkx::InterruptForceSaberSP( *this );
		jkx::StopForceDefenses( *this );
		jkx::ForcePowerDrain( *this, jkx::lightningStartCostSP );
		jkx::RecordPower( *this, "lightning" );
		jkx::PlayForceCue( *this, "snd_lightning" );
	}
	spawnArgs.SetInt( "force_lightning_until", jkx::LightningDeadlineSP( powerLevel, now, held, lightningEndTime ) );
	usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	// ForceLightningAnim selects the pose before damage in Raven. The native
	// animator runs later, so use the same weapon decision on held commands.
	bool twoHanded = jkx::LightningPoseTwoHandedSP( *this );
	if ( held && powerLevel > 1 ) {
		const bool armed =
			currentWeapon >= 0 && weaponEnabled && !hiddenWeapon && weapon && !spawnArgs.GetBool( "script_unarmed" );
		const char *name = armed ? spawnArgs.GetString( va( "def_weapon%d", currentWeapon ) ) : "";
		twoHanded =
			jkx::TwoHandedLightningSP( jkx::AcademyForce( *this ), powerLevel,
									   jkx::ForceLightningCheck2Handed( armed, !idStr::Cmp( name, "weapon_melee" ),
																		!idStr::Cmp( name, "weapon_saber" ),
																		spawnArgs.GetBool( "saber_active", "1" ) ) );
	}
	if ( !IsZoomed( ) && !spawnArgs.GetBool( "binoculars_active" ) && !spawnArgs.GetBool( "goggles_active" ) ) {
		const idVec3 forward = viewAngles.ToForward( );
		if ( powerLevel < 3 ) {
			jkx::ShootNarrowLightning( *this, forward );
		} else {
			jkx::ShootWideLightning( *this, forward, twoHanded );
		}
	}
	jkx::ForcePowerDrain( *this, jkx::LightningPulseCostSP( twoHanded ) );
}

void idPlayer::FreeJK2ForceLightning( ) {
	jkx::ClearForceArc( jk2ForceLightningHandle );
}

void idPlayer::PresentJK2ForceLightning( ) {
	if ( !IsJK2ForceWorld( ) || !CanUseJK2Force( this ) ||
		 gameLocal.time >= spawnArgs.GetInt( "force_lightning_until" ) ) {
		FreeJK2ForceLightning( );
		return;
	}
	jkx::PresentPlayerArc( jk2ForceLightningHandle, *this, spawnArgs.GetInt( "force_lightning_level" ) );
}

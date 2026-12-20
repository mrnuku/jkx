// Included by the multiplayer player. All inventory changes are authoritative.
namespace jkx {
bool TryHealJK3MP( idPlayer &actor, idEntity &target, int maxHealth, idEntity *linked ) {
	if ( !gameLocal.isServer || !actor.IsType( jkxMultiplayerPlayer::Type ) || actor.health <= 0 || actor.spectating ||
		 actor.GetInstance( ) != target.GetInstance( ) ||
		 !RepairableJK3MP( SiegeJK3MP( ), actor.spawnArgs.GetInt( "siege_class_index", "-1" ), target.health,
						   maxHealth ) ) {
		return false;
	}
	const char *needed = target.spawnArgs.GetString( "healingclass" );
	if ( !*needed || idStr::Icmp( needed, actor.spawnArgs.GetString( "siege_class" ) ) ) {
		return false;
	}
	const int now = gameLocal.time;
	if ( target.spawnArgs.GetInt( "healingDebounce" ) < now ) {
		target.health += SupplyAmountJK3MP( target.health, maxHealth, 10 );
		target.spawnArgs.SetInt( "healingDebounce", now + target.spawnArgs.GetInt( "healingrate" ) );
		if ( linked && linked->GetInstance( ) == target.GetInstance( ) ) {
			linked->health = target.health;
		}
		const char *sound = target.spawnArgs.GetString( "snd_healing" );
		if ( *sound ) {
			// A brush model's origin can be far from the contact. Raven
			// plays that repair sound on the technician instead.
			idEntity &speaker = target.IsType( jkxSiegeBrush::Type ) ? static_cast<idEntity &>( actor ) : target;
			speaker.StartSoundShader( declManager->FindSound( sound, false ), SND_CHANNEL_ANY, 0, true, NULL );
		}
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_REPAIR slot=%d target=%d time=%d health=%d max=%d\n", actor.entityNumber,
							  target.entityNumber, now, target.health, maxHealth );
		}
	}
	// Keep the torso busy on every use, including a debounced attempt.
	static_cast<jkxMultiplayerPlayer &>( actor ).HoldUseButtonJK3MP( true );
	return true;
}
}

void jkxMultiplayerPlayer::UpdateDispenserSoundJK3MP( ) {
	// G_SetClientSound prioritizes a healing loop over ammunition.
	const int next = jkx::DispenserLoopJK3MP( gameLocal.time, isMedHealed, isMedSupplied );
	if ( medLoop == next ) {
		return;
	}
	if ( medLoop ) {
		StopSound( SND_CHANNEL_AMBIENT, true );
	}
	medLoop = next;
	if ( next && gameLocal.world ) {
		const char *sound = gameLocal.world->spawnArgs.GetString( next == 1 ? "snd_med_healed" : "snd_med_supplied" );
		if ( *sound ) {
			StartSoundShader( declManager->FindSound( sound, false ), SND_CHANNEL_AMBIENT, 0, true, NULL );
		}
	}
}

void jkxMultiplayerPlayer::TossAmmoJK3MP( ) {
	const int now = gameLocal.time;
	// TryUse allows an existing use pose to continue. ItemUse_UseDisp
	// still requires a free weapon and hand before starting a new toss.
	const bool busy = buttonHold.Active( predicted.life, now ) || repairHold.Active( predicted.life, now ) ||
					  SaberBusy( ) || ( weapon && !weapon->IsReady( ) );
	if ( !gameLocal.isServer || !gameLocal.world ||
		 !jkx::TossReadyJK3MP( now, tossableItemDebounce, busy, predicted.hand != jkx::handExtend_t::None,
							   hasAmmoDispenser ) ) {
		return;
	}
	// Trace the standing hull horizontally from ps.origin even when
	// crouched or looking up. The actual pack leaves from eye height.
	const idVec3   feet = GetPhysics( )->GetOrigin( );
	const idVec3   end	= feet + idAngles( 0, viewAngles.yaw, 0 ).ToForward( ) * 64;
	const idBounds hull( idVec3( -15, -15, 0 ), idVec3( 15, 15, 64 ) );
	trace_t		   trace;
	const int	   mask = GetPhysics( )->GetClipMask( );
	gameLocal.TraceBounds( this, trace, feet, feet, hull, mask, this );
	if ( trace.fraction < 1 ) {
		return;
	}
	gameLocal.TraceBounds( this, trace, feet, end, hull, mask, this );
	if ( trace.fraction < 1 ) {
		return;
	}
	const char	 *definition = gameLocal.world->spawnArgs.GetString( "def_ammo_all" );
	const idDict *args		 = *definition ? gameLocal.FindEntityDefDict( definition, false ) : NULL;
	if ( !args || idStr::Icmp( args->GetString( "spawnclass" ), "jkxAmmoSupply" ) ) {
		return;
	}
	idVec3 velocity = viewAngles.ToForward( ) * 128;
	velocity.z		= 16;
	idDict launch;
	launch.SetInt( "instance", GetInstance( ) );
	launch.SetInt( "supplier", entityNumber );
	launch.SetVector( "origin", CommandEyePosition( ) );
	launch.SetVector( "supply_velocity", velocity );
	if ( gameLocal.SpawnEntityDef( definition, &launch ) ) {
		tossableItemDebounce = now + jkx::TOSS_DEBOUNCE_TIME;
		// ItemUse_UseDisp emits EV_LOCALTIMER only after spawning the pack.
		// A listen host already owns the deadline. Send only to the thrower.
		ammoTimerLife = predicted.life;
		if ( gameLocal.GetLocalPlayer( ) != this && !botManager.IsBot( entityNumber ) ) {
			byte	 buffer[ 32 ];
			idBitMsg msg;
			msg.Init( buffer, sizeof( buffer ) );
			msg.BeginWriting( );
			msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
			msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
			msg.WriteByte( EVENT_AMMO_TIMER );
			msg.WriteLong( now );
			msg.WriteBits( 4, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
			msg.WriteByteAlign( );
			msg.WriteLong( ammoTimerLife );
			networkSystem->ServerSendReliableMessage( entityNumber, msg );
		}
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_AMMO_TOSS slot=%d time=%d next=%d\n", entityNumber, now, tossableItemDebounce );
		}
	}
}

bool jkxMultiplayerPlayer::UseDispenserOnJK3MP( jkxMultiplayerPlayer &target ) {
	if ( &target == this || target.spectating || target.health <= 0 || !OnSameTeam( *this, target ) ) {
		return false;
	}
	const int				   now	= gameLocal.time;
	const int				   gain = jkx::SupplyAmountJK3MP( target.health, target.inventory.maxHealth, 4 );
	const jkx::dispenserAmmo_t ammo =
		jkx::DispenserAmmoJK3MP( target.OperatingGun( ) ? -1 : target.GetCurrentWeapon( ) );
	const int  current = ammo.maximum ? target.WeaponReserve( ammo.slot ) : -1;
	const bool supply  = current >= 0 && current < ammo.maximum;
	if ( !gain && !supply ) {
		return false;
	}
	if ( gain ) {
		target.health += gain;
		target.isMedHealed = now + 500;
	}
	if ( supply ) {
		// The supplier owns the cadence, even across a change of recipient.
		// The recipient's loop is refreshed on every eligible use.
		if ( medSupplyDebounce < now ) {
			target.SetWeaponReserve( ammo.slot, current + jkx::SupplyAmountJK3MP( current, ammo.maximum, ammo.cost ) );
			medSupplyDebounce = now + ammo.interval;
		}
		target.isMedSupplied = now + 500;
	}
	target.UpdateDispenserSoundJK3MP( );
	HoldUseButtonJK3MP( false, true );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_DISPENSE slot=%d target=%d time=%d health=%d ammo=%d next=%d loop=%d\n", entityNumber,
						  target.entityNumber, now, target.health, supply ? target.WeaponReserve( ammo.slot ) : current,
						  medSupplyDebounce, target.medLoop );
	}
	return true;
}

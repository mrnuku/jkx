#include "SaberHilt.h"
#include "HiltStyles.inl"
#include "SaberActivation.h"

// Academy SP equipment. The player owns the saved selection independently of weapon switches.
namespace jkx {
static idCVar g_fighting_style( "g_fighting_style", "2", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
								"Academy starting single style", 1, 3 );
static idCVar g_saber( "g_saber", "single_1", CVAR_GAME | CVAR_ARCHIVE, "Academy primary hilt" );
static idCVar g_saber2( "g_saber2", "", CVAR_GAME | CVAR_ARCHIVE, "Academy secondary hilt" );
static idCVar g_saber_color( "g_saber_color", "yellow", CVAR_GAME | CVAR_ARCHIVE, "Academy primary color" );
static idCVar g_saber2_color( "g_saber2_color", "yellow", CVAR_GAME | CVAR_ARCHIVE, "Academy secondary color" );

static idCVar g_saberDarkSideSaberColor( "g_saberDarkSideSaberColor", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
										 "Use red blades after falling to the dark side" );

static bool AcademySaber( const idPlayer *player ) {
	return player && GameVariant( player->GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP;
}

static const idDict *EquippedSaber( const idPlayer *player, int slot = 1 ) {
	if ( !player || ( !AcademySaber( player ) && !player->spawnArgs.FindKey( "mp_sabers" ) ) ) {
		return NULL;
	}
	return SaberDefinition( player->spawnArgs.GetString( slot == 1 ? "sab_primary" : "sab_secondary" ) );
}

static int SaberStylesKnown( const idDict &args ) {
	return args.GetInt( "sab_stylesKnown" ) | args.GetInt( "saberStylesKnown" );
}

static bool DarkSaberColor( const idPlayer &actor ) {
	return DarkSaberColorSP( actor.spawnArgs.GetInt( "obj_alignment" ), g_saberDarkSideSaberColor.GetBool( ) );
}

static void LearnHiltStyle( idDict &args, const idDict &def ) {
	// Retain the release's style bits. singleBladeStyle is an override,
	// not a bitmask (OpenJK ORs the unshifted ordinal into knowledge).
	args.SetInt( "sab_stylesKnown", SaberStylesKnown( args ) | HiltStylesLearnedJK3( &def ) );
}

static void RemoveHiltStyle( idDict &args ) {
	const int current = args.GetInt( "sab_style", args.GetString( "sab_singleStyle", "2" ) );
	if ( current == 6 || current == 7 ) {
		args.SetInt( "sab_singleStyle", RemoveHiltStyleSP( current, SaberStylesKnown( args ) ) );
	}
}

// G_ReloadSaberData reparses each name independently with setColors=false.
// The definition supplies the current sockets and chain cap. Preserve a
// partially ignited staff and its per-blade colors across a full save.
static void ReloadSaberData( idPlayer &actor, bool travel ) {
	idDict	  &args = actor.spawnArgs;
	const bool dark = travel && DarkSaberColor( actor );
	for ( int slot = 1; slot <= 2; ++slot ) {
		const idDict *def = EquippedSaber( &actor, slot );
		if ( !ValidHilt( def ) ) {
			continue;
		}
		LearnHiltStyle( args, *def );
		if ( slot == 1 ) {
			args.SetInt( "sab_maxChain", def->GetInt( "maxChain" ) );
		}
		const int	count = def->GetInt( "numBlades", "1" );
		const char *mask  = slot == 1 ? "sab_mask1" : "sab_mask2";
		args.SetInt( mask, ReloadBladeMaskSP( args.GetInt( mask, "-1" ), count ) );
		for ( int i = 1; i <= 8; ++i ) {
			const char *key = va( "sab_color%d_%d", slot, i );
			if ( i > count ) {
				args.Delete( key );
			} else if ( dark || !args.FindKey( key ) ) {
				args.Set( key, "red" );
			}
		}
	}
}

static bool SetSaber( idPlayer &actor, const char *first, const char *second, bool retainPrimary = false,
					  bool fromCVars = false ) {
	const idDict *primary = SaberDefinition( first );
	if ( !ValidHilt( primary ) ) {
		gameLocal.Printf( "Saber selection rejected [%s] [%s]\n", first, second );
		return false;
	}
	const idDict *secondary = NULL;
	if ( TryOffhandSP( *second != 0, primary->GetBool( "twoHanded" ) ) ) {
		secondary = SaberDefinition( second );
		if ( !ValidHilt( secondary ) ) {
			gameLocal.Printf( "Saber selection rejected [%s] [%s]\n", first, second );
			return false;
		}
	}
	idDict &args = actor.spawnArgs;
	if ( !args.FindKey( "sab_singleStyle" ) ) {
		args.SetInt( "sab_singleStyle", g_fighting_style.GetInteger( ) );
		args.SetInt( "sab_stylesKnown", LearnHiltStyleSP( SaberStylesKnown( args ), g_fighting_style.GetInteger( ) ) );
	}
	LearnHiltStyle( args, *primary );
	if ( secondary ) {
		LearnHiltStyle( args, *secondary );
		if ( secondary->GetBool( "twoHanded" ) ) {
			secondary = NULL;
		}
	}
	const bool	dark  = fromCVars && DarkSaberColor( actor );
	const char *color = fromCVars && !dark ? PickupSaberColorJK3( g_saber_color.GetString( ) ) : "red";
	const char *otherColor =
		secondary && fromCVars && !dark ? PickupSaberColorJK3( g_saber2_color.GetString( ) ) : "red";
	if ( !secondary ) {
		RemoveHiltStyle( args );
	}
	BindSabersJK3( actor, primary, secondary, first, secondary ? second : "", color, otherColor, retainPrimary );
	args.Delete( "sab_removed" );
	return true;
}

static void InitSabers( idPlayer &actor, bool fromPickup = false ) {
	if ( !AcademySaber( &actor ) || ( !fromPickup && actor.spawnArgs.FindKey( "sab_primary" ) ) ) {
		return;
	}
	const char *first = g_saber.GetString( );
	if ( !*first || !idStr::Icmp( first, "none" ) || !idStr::Icmp( first, "NULL" ) ) {
		first = actor.spawnArgs.GetString( "sab_primary" );
	}
	// WP_SaberSetDefaults supplies a 32-unit red Reborn hilt on a
	// failed parse. The campaign color override still applies below.
	const idStr selection = ValidHilt( SaberDefinition( first ) ) ? first : "reborn";
	const char *second = g_saber2.GetString( );
	if ( !idStr::Icmp( second, "none" ) || !idStr::Icmp( second, "NULL" ) ) {
		second = "";
	} else if ( *second && !ValidHilt( SaberDefinition( second ) ) ) {
		second = "reborn";
	}
	if ( !SetSaber( actor, selection, second, false, true ) && !actor.spawnArgs.FindKey( "sab_primary" ) ) {
		actor.spawnArgs.Set( "sab_primary", "" );
	}
}

static saberStylesSP_t PlayerHiltStyles( const idPlayer &actor ) {
	const idDict &args	 = actor.spawnArgs;
	const bool	  active = args.GetBool( "saber_active", "1" );
	return HiltStylesSP( EquippedSaber( &actor ), EquippedSaber( &actor, 2 ), active ? args.GetInt( "sab_mask1" ) : 0,
						 active && args.GetInt( "sab_mask2" ) );
}

int SaberStyleJK3( const idPlayer &actor ) {
	const idDict &args = actor.spawnArgs;
	const int	  pending	= args.GetInt( "sab_singleStyle" );
	const int	  requested = StyleBitSP( pending ) ? pending : InitialSingleStyleJK3( 0, SaberStylesKnown( args ) );
	return SelectStyleSP( PlayerHiltStyles( actor ), requested, args.GetInt( "sab_style" ) );
}

static bool TryingKataAttackJK3( const idPlayer &actor ) {
	const int both = BUTTON_ATTACK | BUTTON_ZOOM;
	return GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP &&
		   ( actor.usercmd.buttons & both ) == both;
}

static bool SaberFlagJK3( idPlayer &actor, const char *key ) {
	for ( int slot = 1; slot <= 2; ++slot ) {
		const idDict *def = EquippedSaber( &actor, slot );
		if ( def && def->GetBool( key ) ) {
			return true;
		}
	}
	return false;
}

// PM_SetSaberMove checks opposite directions within the same 150-unit neighborhood.
static saberMoveName_t DualAttackJK3( idPlayer &actor, saberMoveName_t move ) {
	const bool across = move == LS_A_R2L || move == LS_S_R2L || move == LS_A_L2R || move == LS_S_L2R;
	const bool along  = move == LS_A_T2B || move == LS_S_T2B || move == LS_A_BACK || move == LS_A_BACK_CR;
	if ( ( !across && !along ) || SaberFlagJK3( actor, "noMirrorAttacks" ) ) {
		return move;
	}
	const idVec3 origin = actor.GetPhysics( )->GetOrigin( );
	const idVec3 axis	= idAngles( 0, actor.viewAngles.yaw, 0 ).ToMat3( )[ across ? 1 : 0 ];
	idEntity	*nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( &actor, idBounds( origin ).Expand( 150.0f ), MASK_ALL, nearby,
														MAX_GENTITIES );
	bool	  positive = false;
	bool	  negative = false;
	for ( int i = 0; i < count; ++i ) {
		idEntity *entity = nearby[ i ];
		if ( !entity->IsType( idAI::Type ) || entity->fl.notarget || entity->IsHidden( ) || entity->health <= 0 ||
			 static_cast<idAI *>( entity )->team == actor.team ) {
			continue;
		}
		idVec3 direction = entity->GetPhysics( )->GetOrigin( ) - origin;
		if ( direction.Normalize( ) > 150.0f ) {
			continue;
		}
		const float dot = direction * axis;
		positive |= dot >= 0.75f;
		negative |= dot <= -0.75f;
		if ( positive && negative ) {
			if ( across ) {
				actor.usercmd.rightmove = 0;
				return LS_DUAL_LR;
			}
			actor.usercmd.forwardmove = 0;
			return LS_DUAL_FB;
		}
	}
	return move;
}

static saberMoveName_t SpecialAttackJK3( idPlayer &actor, int style ) {
	const usercmd_t &cmd	   = actor.usercmd;
	const idDict	&args	   = actor.spawnArgs;
	const bool		 grounded  = actor.GetPhysics( )->HasGroundContacts( );
	const idDict	*primary   = EquippedSaber( &actor );
	const bool		 secondary = ( *args.GetString( "sab_secondary" ) && !args.GetInt( "sab_mask2" ) ) ||
								 ( primary && primary->GetInt( "numBlades" ) > 1 && args.GetInt( "sab_mask1" ) == 1 );
	if ( TryingKataAttackJK3( actor ) && CanDoKataJK3( grounded, secondary, cmd.forwardmove, cmd.rightmove, cmd.upmove,
													   args.GetInt( "forcePower", "100" ) ) ) {
		return KataJK3( style );
	}
	if ( grounded && cmd.forwardmove > 0 && !cmd.rightmove && !TryingKataAttackJK3( actor ) ) {
		idActor *enemy = PlayerLookEnemy( actor );
		if ( enemy && enemy->health > 0 && enemy->GetPhysics( )->HasGroundContacts( ) &&
			 !idStr::Icmpn( enemy->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), "BOTH_KNOCKDOWN",
							14 ) &&
			 !SaberFlagJK3( actor, "noStabDown" ) ) {
			idVec3		direction = OutcastActorOrigin( *enemy ) - OutcastActorOrigin( actor );
			const float height	  = direction.z;
			direction.z			  = 0.0f;
			const float distance  = direction.Normalize( ) - actor.GetPhysics( )->GetBounds( )[ 1 ].x -
									enemy->GetPhysics( )->GetBounds( )[ 1 ].x;
			if ( distance <= 164.0f && height <= 20.0f &&
				 direction * idAngles( 0, actor.viewAngles.yaw, 0 ).ToForward( ) > 0.65f ) {
				return style == 6 ? LS_STABDOWN_DUAL : style == 7 ? LS_STABDOWN_STAFF : LS_STABDOWN;
			}
		}
	}
	if ( grounded && cmd.forwardmove > 0 && !cmd.rightmove && ( actor.IsCrouching( ) || cmd.upmove < 0 ) ) {
		if ( style == 6 ) {
			return LS_SPINATTACK_DUAL;
		}
		if ( style == 7 ) {
			return LS_SPINATTACK;
		}
	}
	return LS_NONE;
}

static void CopySaberState( const idDict &from, idDict &to ) {
	if ( &from == &to ) {
		return;
	}
	const idKeyValue *entry = NULL;
	while ( ( entry = from.MatchPrefix( "sab_", entry ) ) != NULL ) {
		to.Set( entry->GetKey( ), entry->GetValue( ) );
	}
}

static bool CanThrowSaber( const idPlayer &actor ) {
	const idDict *def = EquippedSaber( &actor );
	if ( def && !( actor.spawnArgs.GetInt( "sab_mask1" ) & 1 ) ) {
		return false;
	}
	return !def || def->GetBool( "throwable", "1" ) ||
		   ( actor.spawnArgs.GetInt( "sab_mask1" ) == 1 && def->GetBool( "singleBladeThrowable" ) );
}

static void ImmerseSabersJK3SP( idPlayer &actor ) {
	idDict		 &args		= actor.spawnArgs;
	const idDict *primary	= EquippedSaber( &actor );
	const idDict *secondary = EquippedSaber( &actor, 2 );
	// WP_SaberDamageTrace tests both hilts at the common muzzle point,
	// but the water exemption belongs to each individual saber definition.
	const saberCycleSP_t lit = ImmersedSabersJK3SP( args.GetInt( "sab_mask1" ), args.GetInt( "sab_mask2" ),
													primary && primary->GetBool( "onInWater" ),
													secondary && secondary->GetBool( "onInWater" ) );
	if ( !lit.primary && !lit.offhand ) {
		// Global retraction preserves the selected blades for re-ignition.
		args.SetBool( "saber_active", false );
	} else {
		args.SetInt( "sab_mask1", lit.primary );
		args.SetInt( "sab_mask2", lit.offhand );
	}
}

static int ManualBladesJK3( const idDict &def ) {
	int mask = 0;
	for ( int i = 0; i < def.GetInt( "numBlades", "1" ); ++i ) {
		if ( ManualBladeOffJK3( def, i ) ) {
			mask |= 1 << i;
		}
	}
	return mask;
}

static void SaberCommandJK3( const idCmdArgs &cmd, idPlayer *actor, bool cycle, bool color ) {
	InitSabers( *actor );
	idDict		 &args	  = actor->spawnArgs;
	const idDict *primary = EquippedSaber( actor );
	if ( !idStr::Icmp( cmd.Argv( 0 ), "saber" ) ) {
		if ( cmd.Argc( ) > 1 && idStr::Icmp( cmd.Argv( 1 ), "?" ) ) {
			const char *second = cmd.Argv( 2 );
			if ( !idStr::Icmp( second, "none" ) || !idStr::Icmp( second, "remove" ) ) {
				second = "";
			}
			const char *first  = cmd.Argv( 1 );
			const bool	remove = !idStr::Icmp( first, "none" ) || !idStr::Icmp( first, "remove" );
			if ( remove ) {
				RemoveHiltStyle( args );
				jkxSaberMoveController::InvalidateHeldPose( *actor, true, true );
				args.Set( "sab_primary", "" );
				args.Set( "sab_secondary", "" );
				args.SetInt( "sab_mask1", 0 );
				args.SetInt( "sab_mask2", 0 );
				args.SetInt( "sab_maxChain", 0 );
				args.SetBool( "sab_removed", true );
				for ( int i = 1; i <= 8; ++i ) {
					args.Delete( va( "sab_color1_%d", i ) );
					args.Delete( va( "sab_color2_%d", i ) );
				}
			} else {
				if ( !SetSaber( *actor, first, second ) ) {
					return;
				}
				// Unlike startup, WP_SetSaber takes colors from the definition.
				const idDict defaults;
				PickupSaberColorsJK3( args, defaults, EquippedSaber( actor ), 1 );
				const idDict *offhand = EquippedSaber( actor, 2 );
				if ( offhand ) {
					PickupSaberColorsJK3( args, defaults, offhand, 2 );
				}
			}
			g_saber.SetString( first );
			g_saber2.SetString( args.GetString( "sab_secondary" ) );
		}
	} else if ( cycle && primary ) {
		if ( !actor->weapon || !actor->weapon->IsType( jkxWeaponSaber::Type ) ) {
			actor->SelectRetailWeapon( 1, false );
			return;
		}
		jkxWeaponSaber &weapon = *static_cast<jkxWeaponSaber *>( actor->weapon );
		const idDict   *second = EquippedSaber( actor, 2 );
		const int		manual = ManualBladesJK3( second ? *second : *primary );
		const int		all	   = ( 1 << primary->GetInt( "numBlades", "1" ) ) - 1;
		if ( manual && ( second || all > 1 ) ) {
			const bool	   flight	  = !weapon.HeldForLightning( );
			const bool	   lit		  = args.GetBool( "saber_active", "1" );
			const int	   firstMask  = lit ? args.GetInt( "sab_mask1" ) : 0;
			const int	   secondMask = lit ? args.GetInt( "sab_mask2" ) : 0;
			saberCycleSP_t next		  = { firstMask, secondMask };
			if ( second ) {
				next = DualCycleJK3SP( firstMask, secondMask, all, ( 1 << second->GetInt( "numBlades", "1" ) ) - 1,
									   ManualBladesJK3( *primary ), manual, flight );
			} else {
				next.primary = StaffCycleJK3SP( firstMask, all, manual, flight );
			}
			if ( next.primary != firstMask || next.offhand != secondMask ) {
				args.SetInt( "sab_mask1", next.primary );
				args.SetInt( "sab_mask2", next.offhand );
				if ( !lit ) {
					weapon.SetSaberActive( true );
				}
				if ( ( firstMask & ~next.primary ) || ( secondMask & ~next.offhand ) ) {
					actor->StartSoundShader( declManager->FindSound( primary->GetString( "soundOff" ) ),
											 SND_CHANNEL_WEAPON, 0, false, NULL );
				}
			}
		} else {
			const int next =
				CycleStyleSP( PlayerHiltStyles( *actor ), SaberStyleJK3( *actor ), SaberStylesKnown( args ) );
			args.SetInt( "sab_singleStyle", next );
		}
	} else {
		const int	  slot = atoi( cmd.Argv( 1 ) );
		const idDict *def  = EquippedSaber( actor, slot );
		if ( slot < 1 || slot > 2 || !def ) {
			return;
		}
		const int count = def->GetInt( "numBlades", "1" );
		if ( color ) {
			if ( cmd.Argc( ) < 3 ) {
				return;
			}
			for ( int i = 2; i < cmd.Argc( ) && i < count + 2; ++i ) {
				args.Set( va( "sab_color%d_%d", slot, i - 1 ), PickupSaberColorJK3( cmd.Argv( i ) ) );
			}
			( slot == 1 ? g_saber_color : g_saber2_color ).SetString( cmd.Argv( 2 ) );
		} else {
			const int blade = atoi( cmd.Argv( 2 ) );
			if ( blade < 1 || blade > count ) {
				return;
			}
			const int	bit	   = 1 << ( blade - 1 );
			const char *key	   = slot == 1 ? "sab_mask1" : "sab_mask2";
			const int	mask   = args.GetInt( key );
			const bool	enable = cmd.Argc( ) == 3 ? !( mask & bit ) : atoi( cmd.Argv( 3 ) ) != 0;
			args.SetInt( key, enable ? mask | bit : mask & ~bit );
		}
	}
	gameLocal.Printf( "Academy saber [%s] [%s] blades=%d/%d style=%d colors=%s/%s/%s\n",
					  args.GetString( "sab_primary" ), args.GetString( "sab_secondary" ), args.GetInt( "sab_mask1" ),
					  args.GetInt( "sab_mask2" ), SaberStyleJK3( *actor ), args.GetString( "sab_color1_1" ),
					  args.GetString( "sab_color1_2" ), args.GetString( "sab_color2_1" ) );
}
}

bool jkxWeaponSaber::CanRollFromSoulCal( idPlayer &player ) {
	if ( !player.weapon || !player.weapon->IsType( jkxWeaponSaber::Type ) ) {
		return false;
	}
	const jkxWeaponSaber &saber = *static_cast<jkxWeaponSaber *>( player.weapon );
	const idAnimBlend	 &legs	= *player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	return saber.saberMoves.Current( ) == jkx::LS_STAFF_SOULCAL && saber.actorAttack &&
		   saber.actorAttack == legs.AnimNum( ) &&
		   saber.actorAttack == player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) &&
		   !idStr::Icmp( legs.AnimFullName( ), "BOTH_A7_SOULCAL" ) &&
		   jkx::CanRollFromSoulCal( legs.GetEndTime( ) - gameLocal.time );
}

// PM_CheckJumpForwardAttackMove reserves the command. G_CheckClampUcmd launches on the animation clock.
void jkxWeaponSaber::AdjustAttackJK3( idPlayer &actor ) {
	if ( actor.health <= 0 || gameLocal.inCinematic || gameLocal.GetCamera( ) ||
		 actor.spawnArgs.GetBool( "script_player_locked" ) || flight != FLIGHT_HELD || saberMoves.Paired( ) ||
		 !handMountReady || wfl.disabled || IsHidden( ) ) {
		return;
	}
	usercmd_t &cmd		= actor.usercmd;
	const int  roll		= actor.spawnArgs.GetInt( "roll_until" ) - gameLocal.time;
	if ( roll > 0 ) {
		int power = actor.spawnArgs.GetInt( "forcePower", "100" );
		if ( TryRollStab( actor.spawnArgs.GetInt( "roll_direction" ) == 0, roll, power ) ) {
			actor.spawnArgs.Delete( "roll_until" );
			actor.spawnArgs.SetInt( "forcePower", power );
		} else {
			return;
		}
	}
	if ( RollStabActive( ) ) {
		cmd.forwardmove = 0;
		cmd.rightmove	= 0;
		cmd.upmove		= -127;
		return;
	}
	idPhysics *physics	= actor.GetPhysics( );
	const idPhysics_Player &body	 = *static_cast<idPhysics_Player *>( actor.GetPlayerPhysics( ) );
	const bool				grounded = body.HasWalkableSupport( );
	const int				rank	 = actor.spawnArgs.GetInt( "force_jump_level" );
	// PM_CheckJump reserves a grounded rank-three staff butterfly before the ordinary jump.
	if ( saberMoves.Current( ) == jkx::LS_READY && moveStyle == 7 && grounded && rank >= 3 &&
		 jkx::TryingCartwheelJK3( rank, cmd.rightmove, cmd.buttons & BUTTON_ATTACK, true, cmd.upmove, false, 0 ) &&
		 !actor.spawnArgs.GetBool( "jump_button_held" ) && !actor.spawnArgs.GetBool( "lock_player_weapons" ) &&
		 gameLocal.time >= actor.spawnArgs.GetInt( "force_rage_recovery" ) && pm_thirdPerson.GetBool( ) &&
		 !PlayerSaberOpticsActive( actor ) && body.GetWaterLevel( ) < WATERLEVEL_WAIST ) {
		jumpAttackFrame = gameLocal.framenum;
		cmd.upmove		= 0;
		return;
	}
	if ( saberMoves.Current( ) == jkx::LS_READY && ( moveStyle == 6 || moveStyle == 7 ) &&
		 ( cmd.buttons & BUTTON_ATTACK ) && !( cmd.buttons & BUTTON_ZOOM ) && cmd.forwardmove > 0 && !cmd.rightmove &&
		 actor.spawnArgs.GetInt( "force_jump_level" ) >= 2 && !actor.spawnArgs.GetBool( "lock_player_weapons" ) &&
		 gameLocal.time >= actor.spawnArgs.GetInt( "force_rage_recovery" ) && pm_thirdPerson.GetBool( ) &&
		 !PlayerSaberOpticsActive( actor ) &&
		 ( grounded ? cmd.upmove > 0
					: gameLocal.time - actor.spawnArgs.GetInt( "last_ground", "-1000" ) <= 50 &&
						  actor.spawnArgs.GetInt( "takeoff_until" ) > gameLocal.time ) ) {
		jumpAttackFrame = gameLocal.framenum;
		cmd.upmove		= 0;
		return;
	}
	if ( !saberMoves.Committed( ) || saberMoves.Phase( ) != jkxSaberMoveController::PHASE_SPECIAL ||
		 actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != actorAttack ) {
		return;
	}
	// G_CheckClampUcmd forces a crouch near the end of the kata, leaving
	// the direction to the player. A blocked roll still finishes the kata.
	if ( CanRollFromSoulCal( actor ) ) {
		cmd.upmove = -127;
		return;
	}
	const int					elapsed	  = gameLocal.time - saberMoves.StartTime( );
	const int					remaining = saberMoves.EndTime( ) - gameLocal.time;
	const jkx::saberMotionJK3_t motion	  = jkx::AttackMotionJK3( saberMoves.Current( ), elapsed, remaining );
	if ( motion.forward < 0 ) {
		return;
	}
	cmd.forwardmove = motion.forward;
	cmd.rightmove	= 0;
	cmd.upmove		= 0;
	// Grounded travel uphill may have positive vertical velocity.
	if ( grounded && motion.jump ) {
		idVec3 velocity = physics->GetLinearVelocity( );
		velocity.z		= 250.0f;
		physics->SetLinearVelocity( velocity );
		actor.spawnArgs.SetFloat( "jump_start_height", physics->GetOrigin( ) * -physics->GetGravityNormal( ) );
		actor.spawnArgs.SetBool( "slowMoFall", true );
		actor.StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, false, NULL );
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "SABER_JUMP_WINDOW move=%d elapsed=%d remaining=%d vz=%.0f\n",
							  int( saberMoves.Current( ) ), elapsed, remaining, velocity.z );
		}
	}
}

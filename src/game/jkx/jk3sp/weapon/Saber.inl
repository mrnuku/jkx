// Copyright (C) 2026 JKX
#include "SaberHilt.h"
#include "HiltStyles.inl"
#include "SaberActivation.h"
#include "Kick.h"

static const char *PlayerRearAttack( idPlayer &player, int style, bool crouch );
#include "../../sp/script/ScriptAnimation.h"
#include "../../sp/script/Equipment.h"
#include "../../ai/NPC.h"

// Academy SP equipment. The player owns the saved selection independently of weapon switches.
namespace jkx {
static idCVar g_fighting_style( "g_fighting_style", "2", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
								"Academy starting single style", 1, 3 );
// G_InitCvars protects the two hilt and color selections from cvar_restart.
static constexpr int hiltFlags = CVAR_GAME | CVAR_ARCHIVE | CVAR_NORESET;
static idCVar g_saber( "g_saber", "single_1", hiltFlags, "Academy primary hilt" );
static idCVar g_saber2( "g_saber2", "", hiltFlags, "Academy secondary hilt" );
static idCVar g_saber_color( "g_saber_color", "yellow", hiltFlags, "Academy primary color" );
static idCVar g_saber2_color( "g_saber2_color", "yellow", hiltFlags, "Academy secondary color" );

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

bool SetScriptSaberJK3( idActor &actor, int slot, const char *name ) {
	const bool player = actor.IsType( idPlayer::Type );
	if ( gameLocal.isMultiplayer || actor.GetGameTitle( ) != GAME_JK3 || ( slot != 1 && slot != 2 ) ||
		 ( !player && !actor.IsType( jkxNPC::Type ) ) ) {
		return false;
	}
	const bool	  clear = !idStr::Icmp( name, "none" ) || !idStr::Icmp( name, "remove" );
	const idDict *def	= clear ? NULL : SaberDefinition( name );
	if ( !clear && !ValidHilt( def ) ) {
		gameLocal.Warning( "ICARUS: missing Academy saber '%s' on %s", name, actor.GetName( ) );
		return false;
	}
	idDict &args = actor.spawnArgs;
	if ( player ) {
		InitSabers( static_cast<idPlayer &>( actor ) );
	}
	// WP_SetSaber teaches the requested style even if a two-handed
	// replacement must then be removed from the left hand.
	if ( def ) {
		const char *known = player ? "sab_stylesKnown" : "saberStylesKnown";
		args.SetInt( known, args.GetInt( known ) | HiltStylesLearnedJK3( def ) );
	}
	const bool remove  = clear || ( slot == 2 && def->GetBool( "twoHanded" ) );
	const bool primary = slot == 1;
	jkxSaberMoveController::InvalidateHeldPose( actor, primary, !primary || remove );
	const char *key = player ? primary ? "sab_primary" : "sab_secondary" : primary ? "saber" : "saber2";
	if ( !remove || player ) {
		args.Set( key, remove ? "" : name );
	} else {
		args.Delete( key );
	}
	for ( int i = 1; i <= 8; ++i ) {
		args.Delete( va( "sab_color%d_%d", slot, i ) );
		args.Delete( va( "sab_finish%d_%d", slot, i ) );
	}
	if ( !remove ) {
		const idDict defaults;
		PickupSaberColorsJK3( args, defaults, def, slot );
	}
	if ( !player ) {
		static_cast<jkxNPC &>( actor ).RefreshScriptSaberJK3( slot, remove );
		return true;
	}
	idPlayer &owner = static_cast<idPlayer &>( actor );
	args.SetInt( primary ? "sab_mask1" : "sab_mask2", remove ? 0 : ( 1 << def->GetInt( "numBlades", "1" ) ) - 1 );
	if ( primary ) {
		args.SetInt( "sab_maxChain", remove ? 0 : def->GetInt( "maxChain" ) );
		args.SetBool( "sab_removed", remove );
	}
	if ( remove ) {
		jkxWeaponSaber::RemoveScriptOffhandJK3( owner );
	} else {
		if ( owner.weapon && owner.weapon->IsType( jkxWeaponSaber::Type ) ) {
			static_cast<jkxWeaponSaber *>( owner.weapon )->SetSaberActive( true );
		}
		args.SetBool( "saber_active", true );
		args.SetInt( "sab_style", SaberStyleJK3( owner ) );
	}
	return true;
}

static bool TryingKataAttackJK3( const idPlayer &actor ) {
	if ( !AcademySaber( &actor ) || !( actor.usercmd.buttons & BUTTON_ATTACK ) ) {
		return false;
	}
	return cvarSystem->GetCVarBool( "g_saberNewControlScheme" ) ? ( actor.usercmd.flags & UCF_FORCE_FOCUS ) != 0
																: ( actor.usercmd.buttons & BUTTON_ZOOM ) != 0;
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

static bool SecondaryStyleJK3SP( idPlayer &actor, int style ) {
	const idDict *primary = EquippedSaber( &actor );
	return SecondarySaberJK3SP( EquippedSaber( &actor, 2 ) != NULL, actor.spawnArgs.GetInt( "sab_mask2" ) != 0,
								primary ? primary->GetInt( "numBlades" ) : 1,
								primary ? HiltStyleJK3( primary->GetString( "singleBladeStyle" ) ) : 0,
								HiltStylesForbiddenJK3( primary ), style );
}

static bool SpecialReserveJK3SP( idPlayer &actor, int cost ) {
	if ( cost > actor.spawnArgs.GetInt( "forcePower", "100" ) ) {
		actor.classicSelector.forceFlashTime = gameLocal.time + 1000;
		return false;
	}
	return true;
}

static saberMoveName_t EquipmentKataJK3SP( idPlayer &actor, int style ) {
	const usercmd_t &cmd = actor.usercmd;
	if ( !TryingKataAttackJK3( actor ) ||
		 !CanDoKataJK3( actor.GetPhysics( )->HasGroundContacts( ), SecondaryStyleJK3SP( actor, style ), cmd.forwardmove,
						cmd.rightmove, cmd.upmove, SABER_KATA_COST ) ||
		 !SpecialReserveJK3SP( actor, SABER_KATA_COST ) ) {
		return LS_NONE;
	}
	const int move = HiltAttackJK3( actor.spawnArgs, "kataMove" );
	return move < 0 ? KataJK3( style ) : static_cast<saberMoveName_t>( move );
}

static saberMoveName_t SpecialAttackJK3( idPlayer &actor, int style, int &cost ) {
	const usercmd_t		 &cmd  = actor.usercmd;
	const saberMoveName_t kata = EquipmentKataJK3SP( actor, style );
	if ( kata != LS_NONE ) {
		cost = SABER_KATA_COST;
		return kata;
	}
	const idAnimBlend &legs = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	if ( ( cmd.buttons & BUTTON_ATTACK ) && style >= 1 && style <= 3 && cvarSystem->GetCVarBool( "g_debugMelee" ) &&
		 ( !idStr::Icmp( legs.AnimFullName( ), "BOTH_FLIP_HOLD7" ) ||
		   ( InvertedPoseJK3SP( legs.AnimFullName( ) ) &&
			 InvertedWindowJK3SP( gameLocal.time - legs.GetStartTime( ),
								  legs.GetEndTime( ) - legs.GetStartTime( ) ) ) ) ) {
		return LS_UPSIDE_DOWN_ATTACK;
	}
	if ( cmd.forwardmove <= 0 || cmd.rightmove || TryingKataAttackJK3( actor ) || SecondaryStyleJK3SP( actor, style ) ||
		 SaberFlagJK3( actor, "noStabDown" ) ) {
		return LS_NONE;
	}
	// The player can turn the first 50 ms of a real takeoff into a finisher.
	if ( !actor.GetPhysics( )->HasGroundContacts( ) &&
		 ( actor.spawnArgs.GetInt( "takeoff_until" ) <= gameLocal.time ||
		   gameLocal.time - actor.spawnArgs.GetInt( "last_ground", "-1000" ) > 50 ) ) {
		return LS_NONE;
	}
	idActor *enemy = PlayerLookEnemy( actor );
	if ( !enemy || enemy->health <= 0 || !DownForCutSP( *enemy, true ) ) {
		return LS_NONE;
	}
	const char *pose = enemy->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	if ( !idStr::Icmpn( pose, "BOTH_FORCE_GETUP", 16 ) ||
		 ( !idStr::Icmpn( pose, "BOTH_GETUP", 10 ) && idStr::FindText( pose, "ROLL", false ) < 0 ) ) {
		return LS_NONE;
	}
	idVec3		direction = OutcastActorOrigin( *enemy ) - OutcastActorOrigin( actor );
	const float height	  = direction.z;
	direction.z			  = 0.0f;
	const float distance =
		direction.Normalize( ) - actor.GetPhysics( )->GetBounds( )[ 1 ].x - enemy->GetPhysics( )->GetBounds( )[ 1 ].x;
	if ( distance <= 164.0f && height <= 20.0f &&
		 direction * idAngles( 0, actor.viewAngles.yaw, 0 ).ToForward( ) > 0.65f ) {
		return style == 6 ? LS_STABDOWN_DUAL : style == 7 ? LS_STABDOWN_STAFF : LS_STABDOWN;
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
	if ( AcademySaber( &actor ) && SaberStyleJK3( actor ) == 7 ) {
		return false;
	}
	if ( def && !( actor.spawnArgs.GetInt( "sab_mask1" ) & 1 ) ) {
		return false;
	}
	return !def || ThrowableProfileJK3SP( def->GetBool( "throwable", "1" ), def->GetBool( "singleBladeThrowable" ),
										  def->GetInt( "numBlades", "1" ), actor.spawnArgs.GetInt( "sab_mask1" ),
										  EquippedSaber( &actor, 2 ) != NULL );
}

#include "Special.inl"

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

void jkxWeaponSaber::RemoveScriptOffhandJK3( idPlayer &actor ) {
	// The order changes this actor's equipment, not the profile selection.
	jkx::InitSabers( actor );
	idDict &args = actor.spawnArgs;
	jkx::RemoveHiltStyle( args );
	args.Set( "sab_secondary", "" );
	args.SetInt( "sab_mask2", 0 );
	for ( int i = 1; i <= 8; ++i ) {
		args.Delete( va( "sab_color2_%d", i ) );
		args.Delete( va( "sab_finish2_%d", i ) );
	}
	args.SetInt( "sab_style", jkx::SaberStyleJK3( actor ) );
	if ( actor.weapon && actor.weapon->IsType( jkxWeaponSaber::Type ) ) {
		static_cast<jkxWeaponSaber *>( actor.weapon )->ClearAdditionalBlades( true );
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
	const bool				focus	  = jkx::FocusSchemeJK3SP( );
	const bool				held	  = jkx::FocusHeldJK3SP( cmd );
	const bool				attacking = ( cmd.buttons & BUTTON_ATTACK ) != 0;
	const bool				ready	  = saberMoves.Current( ) == jkx::LS_READY;
	const bool				returning = saberMoves.Phase( ) == jkxSaberMoveController::PHASE_RETURN;
	const bool reflect = saberMoves.Current( ) >= jkx::LS_REFLECT_UP && saberMoves.Current( ) <= jkx::LS_REFLECT_LL;
	const bool usable =
		!wsfl.lowerWeapon && !actor.WeaponDropping( ) && !actor.WeaponRaising( ) &&
		actor.GetCurrentWeapon( ) == actor.GetIdealWeapon( ) && !actor.spawnArgs.GetBool( "lock_player_weapons" ) &&
		( !jkx::WeaponBlockedSP( actor ) || actor.spawnArgs.GetInt( "pullAttackReady" ) > gameLocal.time ) &&
		!actor.spawnArgs.GetBool( "script_unarmed" ) && gameLocal.time >= saberMoves.LockWeaponUntil( );
	if ( usable && ( reflect || ( !focus && saberMoves.Phase( ) == jkxSaberMoveController::PHASE_START ) ) ) {
		const jkx::saberMoveName_t kata = jkx::EquipmentKataJK3SP( actor, moveStyle );
		if ( kata != jkx::LS_NONE ) {
			specialPowerSP = jkx::SABER_KATA_COST;
			if ( StartSpecial( jkx::saberMoveData[ kata ].anim, vec3_origin, OffenseRank( ) ) ) {
				SetState( "Fire", 0 );
				return;
			}
			specialPowerSP = 0;
		}
	}
	if ( usable && ( ready || returning || reflect ) && attacking ) {
		const jkx::saberMoveName_t pull = jkx::PullAttackJK3SP( actor, moveStyle );
		const int				   cost = jkx::SpecialCostJK3SP( focus, false );
		if ( pull != jkx::LS_NONE && jkx::SpecialReserveJK3SP( actor, cost ) ) {
			specialPowerSP = cost;
			if ( StartSpecial( jkx::saberMoveData[ pull ].anim, vec3_origin, OffenseRank( ) ) ) {
				SetState( "Fire", 0 );
				return;
			}
			specialPowerSP = 0;
		}
	}
	// A non-throwable hilt spends the alternate edge on a kick. A return
	// permits a held edge, but only with explicit directional input.
	if ( usable && ( ready || ( returning && !attacking && ( cmd.forwardmove || cmd.rightmove ) ) ) &&
		 ( cmd.buttons & BUTTON_ZOOM ) && ( !altHeld || returning ) && actor.spawnArgs.GetBool( "saber_active", "1" ) &&
		 !jkx::CanThrowSaber( actor ) && !jkx::SaberFlagJK3( actor, "noKicks" ) &&
		 jkx::EquipmentKataJK3SP( actor, moveStyle ) == jkx::LS_NONE ) {
		const idAnimBlend &legs = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
		if ( !jkx::FlippingJK3SP( legs.AnimFullName( ) ) || legs.GetEndTime( ) - gameLocal.time <= 250 ) {
			const jkx::saberMoveName_t kick = jkx::SelectKickJK3SP( actor, jkx::PlayerLookEnemy( actor ) );
			specialPowerSP					= 0;
			if ( kick != jkx::LS_NONE &&
				 StartSpecial( jkx::saberMoveData[ kick ].anim, vec3_origin, OffenseRank( ) ) ) {
				actor.AutoKickViewJK3SP( kick );
				SetState( "Fire", 0 );
				if ( cmd.rightmove ) {
					cmd.rightmove = 0;
				} else {
					cmd.forwardmove = 0;
				}
			}
			cmd.buttons &= ~BUTTON_ATTACK;
			return;
		}
	}
	if ( usable && ready && grounded && attacking && !actor.spawnArgs.GetBool( "jump_button_held" ) &&
		 !jkx::SecondaryStyleJK3SP( actor, moveStyle ) &&
		 gameLocal.time > actor.spawnArgs.GetInt( "force_rage_recovery" ) && pm_thirdPerson.GetBool( ) &&
		 !PlayerSaberOpticsActive( actor ) && body.GetWaterLevel( ) < WATERLEVEL_WAIST ) {
		// Reserve only a supported launch. An explicitly cancelled override
		// must leave the ordinary jump command for the movement owner.
		const bool lateral =
			cmd.rightmove && moveStyle == 7 && rank >= 3 && ( focus ? held : cmd.upmove > 0 ) &&
			jkx::HiltAttackJK3( actor.spawnArgs, cmd.rightmove > 0 ? "jumpAtkRightMove" : "jumpAtkLeftMove" ) !=
				jkx::LS_NONE;
		const bool backward = !cmd.rightmove && cmd.forwardmove < 0 && cmd.upmove > 0 && moveStyle == 7 && rank > 1 &&
							  !( focus && held ) &&
							  jkx::HiltAttackJK3( actor.spawnArgs, "jumpAtkBackMove" ) != jkx::LS_NONE;
		const bool forward	= !cmd.rightmove && cmd.forwardmove > 0 &&
							  ( moveStyle >= 6 || moveStyle == 3 || moveStyle == 4 ) && rank > 1 &&
							  ( focus ? held : cmd.upmove > 0 ) &&
							  jkx::HiltAttackJK3( actor.spawnArgs, "jumpAtkFwdMove" ) != jkx::LS_NONE;
		if ( ( lateral || forward || backward ) && jkx::EquipmentKataJK3SP( actor, moveStyle ) == jkx::LS_NONE &&
			 jkx::SpecialReserveJK3SP( actor, backward ? 0 : jkx::SpecialCostJK3SP( focus, false, lateral ) ) ) {
			jumpAttackFrame = gameLocal.framenum;
			cmd.upmove		= 0;
			return;
		}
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
	if ( saberMoves.Current( ) == jkx::LS_A_BACKFLIP_ATK ) {
		cmd.forwardmove = cmd.rightmove = cmd.upmove = 0;
		if ( grounded && jkx::BackflipLaunchJK3SP( elapsed, remaining ) ) {
			idVec3 velocity = idAngles( 0, actor.viewAngles.yaw, 0 ).ToForward( ) * -100.0f;
			velocity.z		= 180.0f;
			physics->SetLinearVelocity( velocity );
			actor.spawnArgs.SetFloat( "jump_start_height", physics->GetOrigin( ) * -physics->GetGravityNormal( ) );
			actor.spawnArgs.SetBool( "slowMoFall", true );
			jkx::PlayForceCue( actor, "snd_jump" );
		}
		return;
	}
	if ( jkx::PullMoveJK3SP( saberMoves.Current( ) ) ) {
		cmd.forwardmove = cmd.rightmove = cmd.upmove = 0;
		return;
	}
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

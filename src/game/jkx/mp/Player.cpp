// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../mp/Modifiers.h"
#include "Jump.h"
#include "../gamesys/DamageView.h"
#include "ArenaSound.h"
#include "hud/Lagometer.h"
#include "ai/BotHearing.h"
#include "ai/Bot.h"
#include "../../Weapon.h"
#include "../../ai/AI.h"
#include "../ai/NPC.h"
#include "../ai/JediTactics.h"
#include "../common/gamesys/Animation.h"
#include "../entity/ItemMotion.h"
#include "../entity/Push.h"
#include "../entity/Teleporter.h"
#include "../entity/HealthPickup.h"
#include "../entity/SeveredLimb.h"
#include "../entity/Burn.h"
#include "../entity/Usable.h"
#include "../entity/UsablePolicy.h"
#include "../gamesys/Footstep.h"
#include "../gamesys/Idle.h"
#include "../movement/Gait.h"
#include "../jk3mp/script/ScriptPlayback.h"
#include "../entity/Placement.h"
#include "../movement/Slope.h"
#include "../movement/Impact.h"
#include "../common/entity/ObjectTrajectory.h"
#include "ObjectContact.h"
#include "../gamesys/ForceBindings.h"
#include "../gamesys/ForceInput.h"
#include "../force/Lightning.h"
#include "../force/Door.h"
#include "../weapon/WeaponSaber.h"
#include "../weapon/SpecialContact.h"
#include "../jk3/weapon/SaberEquipment.h"
#include "SaberSnapshot.h"
#include "../weapon/SaberImpact.h"
#include "../weapon/HiltAnimation.h"
#include "../weapon/SaberForce.h"
#include "../weapon/SaberBlade.h"
#include "../common/gamesys/WorldSound.h"
#include "../weapon/SaberClash.h"
#include "../weapon/SaberMedia.h"
#include "SaberFeedback.h"
#include "../hud/ClassicHud.h"
#include "hud/ClassicHud.h"
#include "hud/CenterPrint.h"
#include "../weapon/SaberSweep.h"
#include "../weapon/ForcePresentation.h"
#include "../weapon/ForceSpeed.h"
#include "../ai/ActorShock.h"
#include "../ai/PortableSentry.h"
#include "SiegeBrush.h"
#include "../weapon/Weapon.h"
#include "../weapon/WeaponBryar.h"
#include "../weapon/WeaponMelee.h"
#include "../weapon/DeployedCharge.h"
#include "Deployment.h"
#include "DeadSaber.h"
#include "SaberActivation.h"
#include "../jk3mp/ai/ActorState.h"
#include "DeadSaberPolicy.h"
#include "../combat/HitLocation.h"
#include "Throw.h"
#include "../entity/BinaryMover.h"
#include "MissileImpact.h"
#include "../weapon/SaberMissile.h"
#include "../jk3mp/SaberMissile.h"
#include "../jk3mp/Concussion.h"
#include "../weapon/ThermalProjectile.h"
#include "Player.h"
#include "WeaponPair.h"
#include "../ai/AlertEvents.h"
#include "DuelContact.h"
#include "vehicle/ArenaEmplaced.h"
#include "../jk3mp/ActionCamera.h"
#include "../vehicle/Mount.h"
#include "../vehicle/Boarding.h"
#include "../jk3mp/vehicle/RiderWeapon.h"
#include "../jk3mp/RiderPose.h"
#include "vehicle/EmplacedPolicy.h"
#include "PosedTrace.h"
#include "SiegeBrush.h"
#include "../jk3mp/Dispenser.h"
#include "../jk3mp/ai/ArenaTurret.h"
#include "../jk3mp/vehicle/EWeb.h"
#include "Corpse.h"
#include "DamageContact.h"
#include "DuelSession.h"
#include "ThrownContact.h"
#include "Damage.h"
#include "PlayerDefinition.h"
#include "../../../framework/ForceTemplate.h"
#include "ForceLoadout.h"
#include "ForceMenu.h"
#include "SpecialForce.h"
#include "ArenaSpecial.h"
#include "Seeing.h"
#include "TeamForce.h"
#include "SpecificPower.h"
#include "Taunt.h"
#include "Pickup.h"
#include "ItemEligibility.h"
#include "../jk3mp/JediMerc.h"
#include "../jk3mp/Siege.h"
#include "../jk3mp/SiegeItem.h"
#include "Charge.h"
#include "Roll.h"
#include "ZeroGravity.h"
#include "../jk3mp/Knockdown.h"
#include "../jk3mp/Wall.h"
#include "../movement/Wall.h"
#include "MovementSpeed.h"
#include "../weapon/SaberOffense.h"
#include "../weapon/SaberTraceSettings.h"
#include "../jk2mp/ForcePowers.h"
#include "HeldForce.h"
#include "../jk2mp/SeekerDrone.h"
#include "../jk2mp/PortableShield.h"
#include "../jk2mp/SaberAttack.h"
#include "SaberGuard.h"
#include "SaberFacing.h"
#include "../jk3mp/SaberAttack.h"
#include "../weapon/ArsenalPickupPolicy.h"

// Replicate the match setting with Q4's existing server info. Clients
// must use the server's value for replay, never their local g_speed.
static idModeCVar g_debugMelee( "g_debugMelee", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT, "0",
								CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO, "Enable Academy melee kicks and grapples" );
static idCVar g_speed( "g_speed", "250", CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO,
					   "Base on-foot speed in units per second", 0, 32767 );
static idCVar g_dmflags( "dmflags", "0", CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE,
						 "Multiplayer rule flags (8 disables falling damage)" );

static idCVar g_forceRegenTime( "g_forceRegenTime", "200", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE | CVAR_SERVERINFO,
								"Multiplayer Force regeneration interval in milliseconds", 1, 60000 );

static idCVar g_spawnInvulnerability( "g_spawnInvulnerability", "3000", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
									  "Player damage immunity after spawning in multiplayer, in milliseconds" );

static idCVar g_armBreakage( "g_armBreakage", "0", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
							 "Allow arm injuries in Academy multiplayer" );
static idCVar d_saberSPStyleDamage( "d_saberSPStyleDamage", "1",
									CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_CHEAT | CVAR_SERVERCHEAT,
									"Academy saber damage (0 timed, 1 swept, 2 swept with idle contact)", 0, 2 );
static idCVar cg_thirdPersonSpecialCam( "cg_thirdPersonSpecialCam", "0", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
										"Follow the primary blade during Academy multiplayer saber specials" );
static idCVar cg_oldPainSounds( "cg_oldPainSounds", "0", CVAR_GAME | CVAR_BOOL,
								"Use local health changes for Academy multiplayer pain sounds" );
static idCVar cg_jumpSounds( "cg_jumpSounds", "0", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE | CVAR_NOCHEAT,
							 "Play Academy multiplayer jump voices during saber attacks" );
static idCVar g_saberDmgVelocityScale( "g_saberDmgVelocityScale", "0", CVAR_GAME | CVAR_FLOAT | CVAR_ARCHIVE,
									   "Scale saber hit velocity in Academy multiplayer" );
static idCVar g_saberDamageScale( "g_saberDamageScale", "1", CVAR_GAME | CVAR_FLOAT | CVAR_ARCHIVE | CVAR_SERVERINFO,
								  "Academy multiplayer saber attack damage multiplier" );
static idCVar g_saberDmgDelay_Idle( "g_saberDmgDelay_Idle", "350",
									CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE | CVAR_SERVERINFO,
									"Academy multiplayer idle saber contact delay in milliseconds" );
static idCVar g_saberDmgDelay_Wound( "g_saberDmgDelay_Wound", "0",
									 CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE | CVAR_SERVERINFO,
									 "Academy multiplayer blade clash delay in milliseconds" );

static idCVar g_ff_objectives( "g_ff_objectives", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT | CVAR_NORESET,
							   "Allow interaction with friendly Siege objectives" );

static idCVar g_weaponDisable( "g_weaponDisable", "0",
							   CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_MAPLATCH,
							   "Multiplayer disabled weapon mask" );

static idCVar g_duelWeaponDisable( "g_duelWeaponDisable", "1",
								   CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_MAPLATCH,
								   "Multiplayer duel disabled weapon mask" );

static idCVar g_noSpecMove( "g_noSpecMove", "0", CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO,
							"Lock free spectator movement in Jedi Academy multiplayer" );

static int ArenaWeaponMask( ) {
	const bool duel = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
	return duel ? gameLocal.serverInfo.GetInt( "g_duelWeaponDisable", "1" )
				: gameLocal.serverInfo.GetInt( "g_weaponDisable" );
}

const jkx::arenaItemDef_t *jkx::FindItemMP( const char *classname, bool academy ) {
	for ( const jkx::arenaItemDef_t &item : jkx::arenaItems ) {
		if ( item.index[ academy ] && !idStr::Icmp( classname, item.classname ) ) {
			return &item;
		}
	}
	return NULL;
}

bool jkx::InhibitArenaPickup( const char *name ) {
	const gameVariant_t variant = gameLocal.GameVariant( );
	const bool			academy = variant == gameVariant_t::JK3MP;
	if ( !academy && variant != gameVariant_t::JK2MP ) {
		return false;
	}
	const int	disabled = ArenaWeaponMask( );
	const arenaItemDef_t *item	   = FindItemMP( name, academy );
	if ( !item ) {
		return false;
	}
	if ( item->type == arenaItemType_t::WEAPON ) {
		const int slot = item->slot[ academy ];
		return slot < 0 ? ( disabled & ( 1 << item->tag[ academy ] ) ) != 0
						: ArenaWeaponDisabled( disabled, slot, academy );
	}
	const bool duel = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
	if ( InhibitArenaItemForMode( *item, academy, duel, academy && SiegeJK3MP( ),
								  gameLocal.serverInfo.GetInt( "g_forcePowerDisable" ) != 0 ) ) {
		return true;
	}
	return HasSetSaberOnly( disabled, academy ) &&
		   ( item->type == arenaItemType_t::AMMO || item == FindItemByTagMP( arenaItemType_t::HOLDABLE, 1, academy ) ||
			 item == FindItemByTagMP( arenaItemType_t::HOLDABLE, 2, academy ) ||
			 item == FindItemByTagMP( arenaItemType_t::HOLDABLE, 6, academy ) );
}

static idCVar d_predictionForceRank( "d_predictionForceRank", "0",
									 CVAR_GAME | CVAR_INTEGER | CVAR_CHEAT | CVAR_SERVERINFO,
									 "Override JK2MP Force ranks for loopback prediction checks", 0, 3 );

static idCVar d_predictionLog( "d_predictionLog", "0", CVAR_GAME | CVAR_BOOL, "Trace JKX multiplayer prediction" );

static idCVar
	d_rejectFirstForceImpulse( "d_rejectFirstForceImpulse", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
							   "Reject the first reliable Force request per life on a prediction test server" );

static idCVar d_rejectFirstInput(
	"d_rejectFirstInput", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
	"Reject initial jump and attack holds and a first sentry impulse on the JKX prediction test server" );

#include "Character.inl"
#include "../jk3mp/Telepathy.h"
#include "../jk3mp/SiegeLoadout.inl"
#include "../jk3mp/SiegeStats.inl"
#include "ForceLoadout.inl"
#include "../jk3mp/ForceLoadout.inl"
#include "../jk3mp/SaberLoadout.inl"
#include "SpecialForce.inl"

static bool ArenaSpawnMP( jkx::gameVariant_t variant );

static bool JediVsMercJK3MP( ) {
	return gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && ArenaSpawnMP( gameLocal.GameVariant( ) ) &&
		   !jkx::SiegeJK3MP( ) &&
		   jkx::JediMercEnabledJK3MP(
			   gameLocal.serverInfo.GetBool( "g_jediVmerc" ), jkx::HolocronMP( ) || jkx::JediMasterMP( ),
			   jkx::HasSetSaberOnly( ArenaWeaponMask( ), true ), gameLocal.serverInfo.GetInt( "g_forcePowerDisable" ) );
}

// The HUD also counts free jump. ClientSpawn classifies only purchased ranks.
static bool JediLoadoutJK3MP( const idDict &args ) {
	for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
		if ( jkx::CountsAsForcePowerJK3MP( i, args.GetInt( forceKeysMP[ i ] ) ) ) {
			return true;
		}
	}
	return false;
}

#include "../jk3mp/SiegeAmmo.h"

// Q4 already transmits the blaster and rocket inventory slots.
static const char *const reserves[] = { "ammo_powercell", "ammo_metal_bolts", "ammo_thermal", "ammo_tripmine",
										"ammo_detpack" };
static constexpr int	 reserveCount = sizeof( reserves ) / sizeof( reserves[ 0 ] );
static_assert( reserveCount == 5 );

static const idEventDef EV_FallingToDeath( "<fallingToDeath>", NULL );

CLASS_DECLARATION( idPlayer, jkxMultiplayerPlayer )
EVENT( EV_FallingToDeath, jkxMultiplayerPlayer::Event_FallingToDeath )
END_CLASS

#include "Hazard.inl"

void jkx::predictionState_t::Write( idBitMsgDelta &msg ) const {
	msg.WriteLong( life );
	msg.WriteBits( flight.rank, 2 );
	msg.WriteLong( flight.throwDelay );
	// Keep the two trajectory keys through catch recovery. A short throw can
	// finish between two successive snapshots on a remote peer.
	const bool recent = flight.rank || flight.throwDelay > gameLocal.time;
	msg.WriteLong( recent ? flight.turnTime : 0 );
	if ( recent && flight.turnTime ) {
		msg.WriteBits( flight.launchRank, 2 );
		for ( int i = 0; i < 3; i++ ) {
			msg.WriteFloat( flight.launchPosition[ i ] );
		}
		for ( int i = 0; i < 3; i++ ) {
			msg.WriteFloat( flight.turnPosition[ i ] );
		}
	}
	if ( flight.rank || ( recent && flight.turnTime ) ) {
		msg.WriteLong( flight.launchTime );
		msg.WriteFloat( flight.yaw );
	}
	if ( flight.rank ) {
		msg.WriteBits( flight.returning, 1 );
		msg.WriteLong( flight.steerTime );
		for ( int i = 0; i < 3; i++ ) {
			msg.WriteFloat( flight.position[ i ] );
			msg.WriteFloat( flight.velocity[ i ] );
		}
	}
	msg.WriteBits( forcePower, 7 );
	msg.WriteLong( forceRegenTime );
	msg.WriteLong( jumpDrainTime );
	msg.WriteFloat( jumpStart );
	msg.WriteBits( jumping, 1 );
	msg.WriteBits( levitating, 1 );
	msg.WriteBits( rejected.jump, 1 );
	msg.WriteBits( rejected.attack, 1 );
	msg.WriteBits( jumpHeld, 1 );
	msg.WriteBits( int( jumpMove ), 5 );
	if ( jumpMove != jumpMove_t::None ) {
		msg.WriteLong( jumpMoveTime );
		msg.WriteBits( jumpLegsOnly, 1 );
	}
	msg.WriteLong( speedUntil );
	msg.WriteLong( speedCancelTime );
	msg.WriteFloat( speedScale );
	msg.WriteLong( handUntil );
	// Retain the two existing delta fields, including their separate change bits.
	msg.WriteBits( int( hand ) & 7, 3 );
	msg.WriteBits( int( hand ) >> 3, 1 );
	msg.WriteLong( throwReady );
	msg.WriteLong( lightningUntil );
	msg.WriteLong( lightningReady );
	msg.WriteLong( electrifyTime );
	msg.WriteLong( gripUntil );
	msg.WriteLong( gripReady );
	msg.WriteLong( gripDamageTime );
	msg.WriteLong( gripTarget );
	msg.WriteLong( grippedUntil );
	msg.WriteBits( lifted, 1 );
	msg.WriteLong( trickTargets );
	msg.WriteLong( trickCancelTime );
	msg.WriteLong( trickUntil );
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
		msg.WriteLong( seeingUntil );
	}
	msg.WriteLong( impulseSequence );
	msg.WriteBits( medpac, 1 );
	msg.WriteBits( binoculars, 1 );
	msg.WriteBits( usingBinoculars, 1 );
	msg.WriteBits( sentry, 1 );
	msg.WriteBits( sentryDeployed, 1 );
	msg.WriteBits( style.saberAnimLevel, SaberStyleBits( ) );
	msg.WriteBits( style.saberCycleQueue, SaberStyleBits( ) );
	msg.WriteBits( scope.active, 1 );
	msg.WriteBits( scope.locked, 1 );
	msg.WriteBits( scope.held, 1 );
	msg.WriteLong( scope.lockTime );
	msg.WriteLong( scope.stopTime );
}

void jkx::predictionState_t::Read( const idBitMsgDelta &msg ) {
	const int previousLife = life;
	life			= msg.ReadLong( );
	flight			  = saberFlight_t( );
	flight.rank		  = msg.ReadBits( 2 );
	flight.throwDelay = msg.ReadLong( );
	flight.turnTime	  = msg.ReadLong( );
	if ( flight.turnTime ) {
		flight.launchRank = msg.ReadBits( 2 );
		for ( int i = 0; i < 3; i++ ) {
			flight.launchPosition[ i ] = msg.ReadFloat( );
		}
		for ( int i = 0; i < 3; i++ ) {
			flight.turnPosition[ i ] = msg.ReadFloat( );
		}
	}
	if ( flight.rank || flight.turnTime ) {
		flight.launchTime = msg.ReadLong( );
		flight.yaw		  = msg.ReadFloat( );
	}
	if ( flight.rank ) {
		flight.returning = msg.ReadBits( 1 ) != 0;
		flight.steerTime = msg.ReadLong( );
		for ( int i = 0; i < 3; i++ ) {
			flight.position[ i ] = msg.ReadFloat( );
			flight.velocity[ i ] = msg.ReadFloat( );
		}
	}
	forcePower		= msg.ReadBits( 7 );
	forceRegenTime	= msg.ReadLong( );
	jumpDrainTime	= msg.ReadLong( );
	jumpStart		= msg.ReadFloat( );
	jumping			= msg.ReadBits( 1 ) != 0;
	levitating		= msg.ReadBits( 1 ) != 0;
	rejected.jump	= msg.ReadBits( 1 ) != 0;
	rejected.RestoreAttack( msg.ReadBits( 1 ) != 0, life != previousLife );
	jumpHeld		= msg.ReadBits( 1 ) != 0;
	jumpMove		= static_cast<jumpMove_t>( msg.ReadBits( 5 ) );
	if ( jumpMove != jumpMove_t::None ) {
		jumpMoveTime = msg.ReadLong( );
		jumpLegsOnly = msg.ReadBits( 1 ) != 0;
		// Consume the optional fields before discarding unknown identities.
		const jumpMove_t last =
			gameLocal.GameVariant( ) == gameVariant_t::JK3MP ? jumpMove_t::AerialRight : jumpMove_t::RollRight;
		if ( jumpMove > last ) {
			jumpMove = jumpMove_t::None;
		}
	}
	speedUntil		= msg.ReadLong( );
	speedCancelTime = msg.ReadLong( );
	speedScale		= msg.ReadFloat( );
	handUntil			  = msg.ReadLong( );
	const int gesture	  = msg.ReadBits( 3 );
	hand				  = static_cast<handExtend_t>( gesture | ( msg.ReadBits( 1 ) << 3 ) );
	throwReady			  = msg.ReadLong( );
	lightningUntil	= msg.ReadLong( );
	lightningReady	= msg.ReadLong( );
	electrifyTime		  = msg.ReadLong( );
	gripUntil		= msg.ReadLong( );
	gripReady		= msg.ReadLong( );
	gripDamageTime	= msg.ReadLong( );
	gripTarget			  = msg.ReadLong( );
	grippedUntil		  = msg.ReadLong( );
	lifted				  = msg.ReadBits( 1 ) != 0;
	trickTargets		  = msg.ReadLong( );
	trickCancelTime		  = msg.ReadLong( );
	trickUntil		= msg.ReadLong( );
	seeingUntil			  = gameLocal.GameVariant( ) == gameVariant_t::JK3MP ? msg.ReadLong( ) : 0;
	impulseSequence		  = msg.ReadLong( );
	medpac				  = msg.ReadBits( 1 ) != 0;
	binoculars			  = msg.ReadBits( 1 ) != 0;
	usingBinoculars		  = msg.ReadBits( 1 ) != 0;
	sentry				  = msg.ReadBits( 1 ) != 0;
	sentryDeployed		  = msg.ReadBits( 1 ) != 0;
	style.saberAnimLevel  = msg.ReadBits( SaberStyleBits( ) );
	style.saberCycleQueue = msg.ReadBits( SaberStyleBits( ) );
	scope.active	= msg.ReadBits( 1 ) != 0;
	scope.locked	= msg.ReadBits( 1 ) != 0;
	scope.held		= msg.ReadBits( 1 ) != 0;
	scope.lockTime	= msg.ReadLong( );
	scope.stopTime	= msg.ReadLong( );
}

jkxMultiplayerPlayer::~jkxMultiplayerPlayer( ) {
	ClearVisualDeathJK3MP( );
	if ( masterMusic.level < 10 ) {
		soundSystem->FadeSoundClasses( SOUNDWORLD_GAME, SOUND_CLASS_MUSICAL, 0.0f, 0.0f );
	}
	ReleaseObjectiveJK3MP( false );
	jkx::ClearForceGlows( sightHandles );
	delete shieldLines;
	ClearTeamPowerMP( );
	ClearShieldHitMP( );
	ClearSpeedTrail( );
	ClearGearMP( );
	ReconcilePickupsMP( true );
	jkx::ClearForceArc( lightningLight );
}

void jkxMultiplayerPlayer::Restart( ) {
	// LocalMapRestart keeps the player slot but removes its map's deployments.
	deferredLoad = { };
	queuedModel	 = false;
	StopHackingJK3MP( );
	delete shieldLines;
	shieldLines = NULL;
	idPlayer::Restart( );
}

jkxSiegeItem *jkxMultiplayerPlayer::HoldingObjectiveJK3MP( ) const {
	jkxSiegeItem *item = holdingObjectiveItem.GetEntity( );
	return item && item->GetInstance( ) == GetInstance( ) ? item : NULL;
}

void jkxMultiplayerPlayer::SetObjectiveJK3MP( jkxSiegeItem *item ) {
	if ( gameLocal.isServer ) {
		holdingObjectiveItem = item;
	}
}

void jkxMultiplayerPlayer::ReleaseObjectiveJK3MP( bool death ) {
	snapshotForceLimit = false;
	if ( !gameLocal.isServer ) {
		return;
	}
	jkxSiegeItem *item = holdingObjectiveItem.GetEntity( );
	if ( item ) {
		const int spawnId = holdingObjectiveItem.GetSpawnId( );
		item->Release( death );
		// Target callbacks may have installed a different item.
		if ( holdingObjectiveItem.GetSpawnId( ) != spawnId ) {
			return;
		}
	}
	holdingObjectiveItem = NULL;
}

bool jkxMultiplayerPlayer::ForceLimitedJK3MP( ) const {
	if ( gameLocal.isClient ) {
		return snapshotForceLimit;
	}
	const jkxSiegeItem *item = HoldingObjectiveJK3MP( );
	return item && item->spawnArgs.GetBool( "forcelimit" );
}

void jkxMultiplayerPlayer::ClearLightning( ) {
	jkx::ClearForceArc( lightningLight );
	if ( lightningPresented && d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_ARC_STOP slot=%d time=%d light=%d\n", entityNumber, gameLocal.time, lightningLight );
	}
	lightningPresented = false;
	lightningFrame	   = -1;
}

static constexpr int sightThirdPersonView = MAX_GENTITIES + 1;
static idCVar		 cg_auraShell( "cg_auraShell", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
								   "show Force Sight shells in multiplayer" );

static void SubmitSightActorMP( idActor &target, int instance, const renderView_t &view, int area, bool throughWalls,
								jkx::auraMP_t tint, idList<qhandle_t> &sightHandles, int &count ) {
	if ( !jkx::SightActorMP( target.fl.networkStale, target.GetInstance( ), instance, target.IsHidden( ),
							 target.GetRenderEntity( )->hModel != NULL ) ) {
		return;
	}
	renderEntity_t image;
	jkx::SightImage( image, &target, view, area, view.viewID, throughWalls );
	const bool blue						  = tint == jkx::auraMP_t::Blue;
	const bool yellow					  = tint == jkx::auraMP_t::Yellow;
	image.shaderParms[ SHADERPARM_RED ]	  = ( yellow || tint == jkx::auraMP_t::Red ? 255 : blue ? 75 : 50 ) / 255.0f;
	image.shaderParms[ SHADERPARM_GREEN ] = ( yellow || tint == jkx::auraMP_t::Green ? 255 : blue ? 75 : 50 ) / 255.0f;
	image.shaderParms[ SHADERPARM_BLUE ]  = ( yellow ? 0 : blue ? 255 : 50 ) / 255.0f;
	image.shaderParms[ SHADERPARM_ALPHA ] = 1.0f;
	jkx::SubmitSight( image, sightHandles, count );
	if ( d_predictionLog.GetBool( ) && target.IsType( jkxNPC::Type ) && gameLocal.framenum % 30 == 0 ) {
		gameLocal.Printf( "JKX_SIGHT_NPC slot=%d model=%s through=%d yellow=%d\n", target.entityNumber,
						  image.hModel->Name( ), int( throughWalls ), int( yellow ) );
	}
}

// Keep the projections on the local slot so a change of followed player
// replaces the previous subject list before we draw the next view.
void jkxMultiplayerPlayer::PresentSightMP( idPlayer &viewPlayer ) {
	// CG_Special runs per scene, independently of Sight and the viewed player's life.
	if ( !shieldLines ) {
		shieldLines = new jkxShieldLinesMP;
	}
	shieldLines->Draw( viewPlayer.GetInstance( ) );
	if ( !viewPlayer.IsType( jkxMultiplayerPlayer::Type ) || viewPlayer.spectating || viewPlayer.health <= 0 ) {
		jkx::ClearForceGlows( sightHandles );
		return;
	}
	jkxMultiplayerPlayer &viewer = static_cast<jkxMultiplayerPlayer &>( viewPlayer );
	const int			  until	 = viewer.ForceGlowStateMP( ).seeingUntil;
	const bool			  sight	 = cg_auraShell.GetBool( ) && until && until >= viewer.ForceGlowTimeMP( );
	// Outcast's Master silhouette is independent of Sight and its cvar.
	// Academy retains this block only as a comment.
	const bool master = GetGameTitle( ) == jkx::GAME_JK2 && jkx::JediMasterMP( );
	if ( ( !sight && !master ) || !viewer.GetRenderView( ) ) {
		jkx::ClearForceGlows( sightHandles );
		return;
	}
	renderView_t &view = *viewer.GetRenderView( );
	if ( !view.viewID ) {
		// Zero disables view-specific depth. A third-person Sight view needs
		// its own ID outside the entity range to keep the viewed body visible.
		view.viewID = sightThirdPersonView;
	}
	const int area = gameRenderWorld->PointInArea( view.vieworg );
	// CG_Player gives rank one the aura but keeps the depth test.
	const bool throughWalls = jkx::SightDepthMP( viewer.ForceRank( "force_sight_level" ) );
	const bool siege		= jkx::SiegeJK3MP( );
	int		   count		= 0;
	const int  instance		= viewer.GetInstance( );
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *target = gameLocal.GetClientByNum( i );
		if ( !target || target == &viewer || target->spectating ) {
			continue;
		}
		if ( master && target->IsType( jkxMultiplayerPlayer::Type ) &&
			 static_cast<jkxMultiplayerPlayer *>( target )->IsJediMasterMP( ) &&
			 jkx::SightActorMP( target->fl.networkStale, target->GetInstance( ), instance, target->IsHidden( ),
								target->GetRenderEntity( )->hModel != NULL ) ) {
			renderEntity_t image;
			jkx::SightImage( image, target, view, area, view.viewID, true );
			image.overlayShader = NULL;
			image.customShader	= declManager->FindMaterial( "jk2/body/master", false );
			if ( image.customShader ) {
				image.shaderParms[ SHADERPARM_RED ]	  = 100.f / 255;
				image.shaderParms[ SHADERPARM_GREEN ] = 100.f / 255;
				image.shaderParms[ SHADERPARM_BLUE ]  = 1;
				image.shaderParms[ SHADERPARM_ALPHA ] = 1;
				jkx::SubmitSight( image, sightHandles, count );
			}
		}
		if ( !sight ) {
			continue;
		}
		const jkx::auraMP_t tint = jkx::SightAuraMP( gameLocal.IsTeamGame( ), siege, target->team == TEAM_MARINE,
													 target->team == TEAM_STROGG, target->team == viewer.team );
		SubmitSightActorMP( *target, instance, view, area, throughWalls, tint, sightHandles, count );
	}
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		// Academy CG_G2Animated sends NPCs through CG_Player with TEAM_FREE.
		// The objective's teamowner colors its health bar, never its Sight shell.
		const jkx::auraMP_t tint = jkx::SightAuraMP( gameLocal.IsTeamGame( ), siege, false, false, false );
		for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
			if ( ent->IsType( jkxNPC::Type ) && ent->GetGameTitle( ) == jkx::GAME_JK3 ) {
				SubmitSightActorMP( *static_cast<jkxNPC *>( ent ), instance, view, area, throughWalls, tint,
									sightHandles, count );
			}
		}
	}
	jkx::ClearForceGlows( sightHandles, count );
}

void jkxMultiplayerPlayer::PresentShock( ) {
	if ( !gameLocal.isNewFrame || shockFrame == gameLocal.framenum || !gameLocal.GetLocalPlayer( ) ) {
		return;
	}
	shockFrame = gameLocal.framenum;
	if ( !gameLocal.isClient && predicted.electrifyTime > gameLocal.time ) {
		shockDeadline = predicted.electrifyTime;
	}
	if ( !shockDeadline ) {
		return;
	}
	// Keep frame flicker and crackle out of the replay and gameplay random streams.
	idRandom   random( gameLocal.framenum ^ ( entityNumber << 8 ) ^ predicted.life );
	const bool active = !spectating && !IsHidden( ) && shockDeadline > gameLocal.time;
	const bool drawn  = jkx::PresentActorShock( *this, active ? shockDeadline : 0, random );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_ELECTRIC slot=%d life=%d frame=%d time=%d until=%d active=%d drawn=%d\n", entityNumber,
						  predicted.life, gameLocal.framenum, gameLocal.time, predicted.electrifyTime, int( active ),
						  int( drawn ) );
	}
	// Hidden replicas can reappear without a new electrifyTime snapshot.
	if ( spectating || shockDeadline <= gameLocal.time ) {
		shockDeadline = 0;
	}
}

#include "ArenaGear.inl"
#include "ShieldHit.inl"
#include "DrainFX.inl"

void jkxMultiplayerPlayer::ClearVisualDeathJK3MP( ) {
	if ( visualDeath ) {
		if ( gameRenderWorld && modelDefHandle >= 0 && renderEntity.hModel ) {
			gameRenderWorld->UpdateEntityDef( modelDefHandle, &renderEntity );
		}
		delete visualDeath;
		visualDeath = NULL;
	}
}

void jkxMultiplayerPlayer::Present( ) {
	// A weapon replacement can show its separate world model between
	// snapshots. EF_NODRAW still applies to the whole player on that frame.
	if ( GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.GetBool( "script_hidden" ) ) {
		if ( !IsHidden( ) ) {
			Hide( );
		} else if ( weapon && weapon->GetWorldModel( ) && !weapon->GetWorldModel( )->IsHidden( ) ) {
			weapon->HideWorldModel( );
		}
	}
	PresentForceRankMP( );
	FlushSaberFeedbackMP( );
	jkx::PresentSpeedLoop( *this, health > 0 && !spectating && !IsHidden( ) && ForceSpeedActive( gameLocal.time ) );
	PresentEnhancementMP( );
	PresentDrainMP( );
	PresentShock( );
	idPlayer::Present( );
	if ( !pfl.dead || health > 0 || spectating || IsHidden( ) || IsActiveAF( ) || predicted.life != deathPose.life ||
		 !deathPose.consumed || disintegratedLife == predicted.life ||
		 ( visualDeath && visualDeath->life != predicted.life ) ) {
		ClearVisualDeathJK3MP( );
	} else if ( GetGameTitle( ) == jkx::GAME_JK3 && gameLocal.isNewFrame ) {
		const idPlayer *viewer = gameLocal.GetLocalPlayer( );
		if ( viewer && viewer->GetInstance( ) == GetInstance( ) && !fl.networkStale &&
			 cvarSystem->GetCVarInteger( "broadsword" ) ) {
			if ( !visualDeath ) {
				visualDeath = new jkxVisualDeath( predicted.life );
			}
			visualDeath->Present( *this, deathPose.time );
		} else {
			ClearVisualDeathJK3MP( );
		}
	}
	PresentTeamPowerMP( );
	PresentShieldHitMP( );
	PresentGearMP( );
	if ( !gameLocal.isNewFrame || lightningFrame == gameLocal.framenum ) {
		return;
	}
	if ( !jkx::ForcePoseActiveMP( predicted.lightningUntil, GestureTime( ) ) || health <= 0 || spectating ||
		 IsHidden( ) || !gameLocal.GetLocalPlayer( ) ) {
		ClearLightning( );
		return;
	}
	lightningFrame = gameLocal.framenum;
	const int rank = ForceRank( "force_lightning_level" );
	if ( !lightningPresented ) {
		lightningPresented = true;
		const bool cue	   = jkx::PlayForceCue( *this, "snd_lightning" );
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_ARC_START slot=%d life=%d time=%d rank=%d cue=%d\n", entityNumber, predicted.life,
							  gameLocal.time, rank, int( cue ) );
		}
	}
	const int arcs = jkx::PresentPlayerArc( lightningLight, *this, rank );
	if ( arcs && d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_ARC slot=%d time=%d arcs=%d light=%d\n", entityNumber, gameLocal.time, arcs,
						  lightningLight );
	}
}

// The network entity definition identifies the same character on peers.
void jkxMultiplayerPlayer::Spawn( ) {
	const char *name = GetEntityDefName( );
	if ( !name || idStr::Icmpn( name, "player_bot_", 11 ) ) {
		return;
	}
	const idDict *voice = gameLocal.FindEntityDefDict( va( "voice_%s", name ), false );
	if ( !voice ) {
		gameLocal.Warning( "No multiplayer voice for %s", name );
		return;
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_BOT_BODY slot=%d def=%s model=%s voice=%s\n", entityNumber, name,
						  spawnArgs.GetString( "model" ), voice->GetString( "snd_death" ) );
	}
	RegisterPlayerVoiceMP( spawnArgs, *voice );
}

// The accepted shot drives a short attack and then a longer ready pose.
// Neither belongs to the next life, even if it starts on the same weapon.
static void ClearBodyShot( idDict &args ) {
	args.Delete( "body_shot_time" );
	args.Delete( "body_shot_weapon" );
	args.Delete( "body_pose_shot" );
}

// Server-only handoff between player entities. No pointers or predicted inputs
// cross a map load. A dropped client loses its entry before the slot can be reused.
static jkx::saberSession_t saberSessions[ MAX_CLIENTS ];
static jkx::duelSession_t  duelSessions[ MAX_CLIENTS ];
static unsigned int		   sessionGeneration[ MAX_CLIENTS ];
static idStr			   sessionProfile[ MAX_CLIENTS ];

int jkx::SessionRulesMP( ) {
	return SessionRulesMP( rvDuelGameState::PowerDuel( ), gameLocal.mpGame.ObjectiveRoundMP( ), HolocronMP( ),
						   JediMasterMP( ), CaptureYsalamiriMP( ) );
}

jkx::saberSession_t jkx::SessionIdentityMP( int slot ) {
	if ( slot < 0 || slot >= MAX_CLIENTS || !gameLocal.isServer || !gameLocal.isMultiplayer ||
		 gameLocal.mpGame.IsManagedMatch( ) ) {
		return { };
	}
	const gameVariant_t variant = gameLocal.GameVariant( );
	if ( variant != gameVariant_t::JK2MP && variant != gameVariant_t::JK3MP ) {
		return { };
	}
	return { cvarSystem->GetCVarInteger( "net_serverRunId" ),
			 variant,
			 gameLocal.gameType,
			 SessionRulesMP( ),
			 0,
			 botManager.IsBot( slot ),
			 sessionGeneration[ slot ] };
}

jkx::saberSession_t jkx::SavedSessionIdentityMP( int slot ) {
	return slot >= 0 && slot < MAX_CLIENTS ? saberSessions[ slot ] : saberSession_t( );
}

#include "FollowSession.inl"

struct teamSessionMP_t {
	jkx::saberSession_t identity;
	int					side   = TEAM_NONE;
	bool				leader = false;
};

static teamSessionMP_t teamSessions[ MAX_CLIENTS ];

void jkxMultiplayerPlayer::SaveDuelSession( int slot ) {
	SaveFollowMP( slot );
	if ( slot < 0 || slot >= MAX_CLIENTS || !gameLocal.isServer || gameLocal.gameType != GAME_DUEL ||
		 !gameLocal.mpGame.IsInGame( slot ) || !gameLocal.mpGame.GetGameState( ) ||
		 gameLocal.mpGame.IsManagedMatch( ) || saberSessions[ slot ].gameType != GAME_DUEL ||
		 duelSessions[ slot ].pending ) {
		return;
	}
	const idEntity *entity = gameLocal.entities[ slot ];
	if ( !entity || !entity->IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	const rvDuelGameState	   *duel   = static_cast<const rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
	const jkxMultiplayerPlayer *player = static_cast<const jkxMultiplayerPlayer *>( entity );
	duelSessions[ slot ]			   = { saberSessions[ slot ], gameLocal.mpGame.GetWins( slot ), player->duelLosses,
										   duel->GetDuelTeam( slot ), true };
	if ( !rvDuelGameState::PowerDuel( ) && !player->wantSpectate ) {
		duelSessions[ slot ].seat	  = duel->GetContender( 0 ) == slot ? 0 : duel->GetContender( 1 ) == slot ? 1 : -1;
		duelSessions[ slot ].position = duel->GetQueuePosition( slot );
	}
}

void jkxMultiplayerPlayer::RestoreDuelSession( int slot ) {
	if ( slot < 0 || slot >= MAX_CLIENTS ) {
		return;
	}
	RestoreFollowMP( slot );
	const jkx::saberSession_t current	  = jkx::SessionIdentityMP( slot );
	teamSessionMP_t			 &teamSession = teamSessions[ slot ];
	if ( teamSession.side != TEAM_NONE ) {
		idPlayer *member = slot < gameLocal.numClients ? gameLocal.GetClientByNum( slot ) : NULL;
		if ( member && !member->wantSpectate && member->team == teamSession.side && gameLocal.IsTeamGame( ) &&
			 teamSession.identity.Matches( current ) ) {
			member->spawnArgs.SetInt( "leaderTeam", teamSession.side );
			member->spawnArgs.SetBool( "teamLeader", teamSession.leader );
			if ( teamSession.leader != gameLocal.userInfo[ slot ].GetBool( "teamLeader" ) ) {
				cmdSystem->BufferCommandText( CMD_EXEC_APPEND, va( "updateUI %d\n", slot ) );
			}
		}
		teamSession = teamSessionMP_t( );
	}
	if ( !duelSessions[ slot ].pending ) {
		return;
	}
	jkx::duelSession_t &saved  = duelSessions[ slot ];
	const bool			same   = saved.Take( current );
	idEntity		   *entity = gameLocal.entities[ slot ];
	if ( !entity || !entity->IsType( jkxMultiplayerPlayer::Type ) || gameLocal.mpGame.IsManagedMatch( ) ) {
		return;
	}
	jkxMultiplayerPlayer *player = static_cast<jkxMultiplayerPlayer *>( entity );
	if ( !same || gameLocal.gameType != GAME_DUEL ) {
		player->duelLosses = 0;
		return;
	}
	gameLocal.mpGame.SetPlayerWin( player, saved.wins );
	player->duelLosses = saved.losses;
	if ( gameLocal.mpGame.GetGameState( ) ) {
		rvDuelGameState *duel = static_cast<rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
		duel->RestoreDuelTeam( slot, saved.role );
		if ( !player->wantSpectate ) {
			duel->RestoreQueueMP( slot, saved.seat, saved.position );
		}
	}
}

void jkxMultiplayerPlayer::SetSaberSession( int slot, const idEntity *previous ) {
	if ( slot < 0 || slot >= MAX_CLIENTS ) {
		return;
	}
	teamSessions[ slot ] = teamSessionMP_t( );
	if ( !previous || !previous->IsType( jkxMultiplayerPlayer::Type ) ) {
		// Native map re-entry still has the outgoing player. A genuine drop or
		// an empty slot invalidates references held by other spectators too.
		ClearFollowMP( slot );
		++sessionGeneration[ slot ];
		sessionProfile[ slot ].Clear( );
		saberSessions[ slot ] = jkx::saberSession_t( );
		duelSessions[ slot ]  = jkx::duelSession_t( );
		return;
	}
	SaveDuelSession( slot );
	const jkxMultiplayerPlayer *player = static_cast<const jkxMultiplayerPlayer *>( previous );
	if ( gameLocal.IsTeamGame( ) && !player->wantSpectate && !gameLocal.mpGame.IsManagedMatch( ) &&
		 gameLocal.mpGame.IsInGame( slot ) ) {
		teamSessions[ slot ] = { saberSessions[ slot ], player->team, player->spawnArgs.GetBool( "teamLeader" ) };
	}
	saberSessions[ slot ].saberLevel = player->SaberStyle( );
}

// PmoveSingle clears PMF_RESPAWNED on release, not when a weapon
// change masks the command. Q4's holdable uses are reliable impulses,
// not the held world-use button. Jump itself never keeps this latch set.
static bool PrimaryHeldMP( const idPlayer &actor ) {
	const int slot = actor.IsFakeClient( ) ? MAX_CLIENTS : actor.entityNumber;
	return gameLocal.usercmds && ( gameLocal.usercmds[ slot ].buttons & BUTTON_ATTACK ) != 0;
}

jkx::bodyOwnerRag_t jkxMultiplayerPlayer::OutgoingRagJK3MP( ) const {
	if ( !visualDeath || !visualDeath->Active( ) || visualDeath->life != predicted.life ||
		 predicted.life != deathPose.life || !deathPose.consumed || !pfl.dead || health > 0 || spectating ||
		 fl.networkStale || IsHidden( ) || !animator.ModelDef( ) || disintegratedLife == predicted.life ) {
		return { };
	}
	return { gameLocal.GetSpawnId( this ),
			 predicted.life,
			 GetInstance( ),
			 animator.ModelDef( )->Index( ),
			 deathPose.number,
			 deathPose.time,
			 gameLocal.time,
			 visualDeath->reference };
}

bool jkxMultiplayerPlayer::BodyOwnerRaggingJK3MP( int instance, int model, int pose, int copy, int ownerSpawn,
												  int ownerLife, idList<idJointMat> &sample,
												  const char *&reference ) const {
	if ( fl.networkStale || instance != GetInstance( ) ) {
		return false;
	}
	const int spawn = gameLocal.GetSpawnId( this );
	if ( outgoingRag.Matches( spawn, predicted.life, spectating, instance, model, pose, copy, ownerSpawn, ownerLife,
							  false ) ) {
		reference = outgoingRag.reference;
		sample	  = outgoingFigure;
		return sample.Num( ) > 0;
	}
	// The body can become relevant before the owner's respawn arrives.
	if ( !OutgoingRagJK3MP( ).Matches( spawn, predicted.life, spectating, instance, model, pose, copy, ownerSpawn,
									   ownerLife, true ) ) {
		return false;
	}
	reference = visualDeath->reference;
	visualDeath->Capture( sample );
	return sample.Num( ) > 0;
}

void jkxMultiplayerPlayer::MaintainBodyQueue( ) {
	if ( !gameLocal.isServer || noCorpse || !pfl.dead || spectating || health > 0 ) {
		return;
	}
	// Copy the outgoing life before the player's model, limbs and
	// animation state are restored for respawn or spectating.
	noCorpse	= true;
	outgoingRag = OutgoingRagJK3MP( );
	if ( outgoingRag.life ) {
		visualDeath->Capture( outgoingFigure );
	}
	const bool		   selected = predicted.life == deathPose.life && deathPose.consumed;
	const int  limb		= predicted.life == limbEvent.life && limbEvent.consumed ? int( limbEvent.region ) : 0;
	const int		   pose		= selected ? deathPose.number : 1;
	const int		   anim		= DeathAnimation( pose );
	const idAnimBlend *source	= animator.CurrentAnim( ANIMCHANNEL_ALL );
	const int frame = selected && anim && source->AnimNum( ) == anim ? source->GetFrameNumber( gameLocal.time ) : 0;
	const int start =
		anim ? jkx::BodyPoseStartMP( gameLocal.time, frame, animator.NumFrames( anim ), animator.AnimLength( anim ) )
			 : gameLocal.time;
	jkxCorpse::CopyToBodyQue( *this, pose, start, limb, predicted.life );
}

// Outcast has no rank snapshot. Keep the server-approved allocation in
// the existing reliable userinfo dictionary, separate from the next request.
static idCVar ui_forceActive( "ui_forceActive", "", CVAR_GAME | CVAR_USERINFO | CVAR_ROM,
							  "Outcast multiplayer server allocation for the current life" );
static idCVar g_useWhileThrowing( "g_useWhileThrowing", "1", CVAR_GAME | CVAR_SERVERINFO | CVAR_BOOL,
								  "Allow Academy Force Push and Pull while a saber is in flight" );

void jkxMultiplayerPlayer::PublishForceLoadoutJK2( ) {
	if ( !gameLocal.isServer || IsFakeClient( ) ) {
		return;
	}
	activeForceJK2.Clear( );
	if ( !spectating ) {
		activeForceJK2 = va( "%d:%d:%d-%d-", gameLocal.GetSpawnId( this ), predicted.life,
							 spawnArgs.GetInt( "force_rank" ), spawnArgs.GetInt( "force_side" ) );
		for ( const char *key : forceKeysMP ) {
			activeForceJK2 += char( '0' + spawnArgs.GetInt( key ) );
		}
	}
	// Queue the broadcast only from spawn. updateUI itself calls UserInfoChanged.
	cmdSystem->BufferCommandText( CMD_EXEC_APPEND, va( "updateUI %d\n", entityNumber ) );
}

bool jkxMultiplayerPlayer::RestoreForceLoadoutJK2( const idDict &info ) {
	if ( !gameLocal.isClient || spectating || !predicted.life ) {
		return false;
	}
	const idStr prefix = va( "%d:%d:", gameLocal.GetSpawnId( this ), predicted.life );
	const char *active = info.GetString( "ui_forceActive" );
	if ( idStr::Cmpn( active, prefix, prefix.Length( ) ) ) {
		return false;
	}
	const char *levels = active + prefix.Length( );
	if ( idStr::Length( levels ) != 22 || !jkx::ValidForceTemplate( levels, 22 ) ) {
		return false;
	}
	// Do not reapply a newer mastery limit or disable mask to frozen ranks.
	spawnArgs.SetInt( "force_rank", levels[ 0 ] - '0' );
	spawnArgs.SetInt( "force_side", levels[ 2 ] - '0' );
	if ( jkx::HolocronMP( ) || jkx::JediMasterMP( ) ) {
		// The life marker carries spawn ranks only. Never undo a pickup by
		// applying a late userinfo update over a newer world snapshot.
		ApplySpecialForceMP( );
		return true;
	}
	for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
		spawnArgs.SetInt( forceKeysMP[ i ], levels[ 4 + i ] - '0' );
	}
	return true;
}

bool jkxMultiplayerPlayer::ForceUserInfoChangedMP( idDict &info ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	const bool				 academy = variant == jkx::gameVariant_t::JK3MP;
	if ( !academy && variant != jkx::gameVariant_t::JK2MP ) {
		return false;
	}
	const bool	fixture = !academy && gameLocal.world && gameLocal.world->spawnArgs.GetBool( "predictionArsenal" );
	if ( academy && gameLocal.isServer && spawnArgs.GetInt( "mp_sabers" ) && !spectating ) {
		jkx::ConfigureSabersJK3MP( *this, info, predicted.style, false );
	}
	const char *request = info.GetString( "forcepowers", jkx::defaultForcePowers );
	// Cmd_ForceChanged_f lets spectators preview new ranks immediately.
	// A playing client's pending request is read only in SpawnToPoint.
	if ( request != lastForceRequest ) {
		lastForceRequest = request;
		if ( spectating && !fixture && !jkx::SiegeJK3MP( ) ) {
			InitForcePowersMP( *this, academy );
		}
	}
	if ( !academy && !fixture && gameLocal.isClient ) {
		RestoreForceLoadoutJK2( info );
	}
	// Never accept a client-supplied life marker, even on an unrelated edit.
	if ( gameLocal.isServer && activeForceJK2 != info.GetString( "ui_forceActive" ) ) {
		info.Set( "ui_forceActive", activeForceJK2 );
		return true;
	}
	return false;
}

static bool ArenaSpawnMP( jkx::gameVariant_t variant ) {
	return ( variant == jkx::gameVariant_t::JK3MP || variant == jkx::gameVariant_t::JK2MP ) &&
		   ( gameLocal.gameType == GAME_DM || gameLocal.gameType == GAME_TDM || gameLocal.gameType == GAME_DUEL ||
			 gameLocal.gameType == GAME_CTF ) &&
		   gameLocal.world && !gameLocal.world->spawnArgs.GetBool( "predictionArsenal" );
}

void jkxMultiplayerPlayer::CheckForceTeamJK3MP( ) {
	if ( !gameLocal.IsTeamGame( ) || !JediVsMercJK3MP( ) || gameLocal.mpGame.IsManagedMatch( ) ||
		 gameLocal.mpGame.IsArenaCampaignMatch( ) || ( team != TEAM_MARINE && team != TEAM_STROGG ) || wantSpectate ) {
		return;
	}
	// ClientSpawn anchors the Force side to the first playing slot, including
	// ourselves. Only an incoming Force user can be moved by this rule.
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *first = gameLocal.GetClientByNum( i );
		if ( first == this ) {
			return;
		}
		if ( !first || first->spectating || first->GetInstance( ) != GetInstance( ) ||
			 ( first->team != TEAM_MARINE && first->team != TEAM_STROGG ) ) {
			continue;
		}
		const int side = jkx::ForceTeamJK3MP( first->team, JediLoadoutJK3MP( first->spawnArgs ) );
		if ( side != team ) {
			int						  maxRank;
			const jkx::forceLoadout_t powers = SpawnPowersMP( *this, true, maxRank );
			for ( int power = 0; power < jkx::forceLoadout_t::Count; ++power ) {
				if ( jkx::CountsAsForcePowerJK3MP( power, powers.level[ power ] ) ) {
					GetUserInfo( )->Set( "ui_team", gameLocal.mpGame.teamNames[ side ] );
					cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "updateUI %d\n", entityNumber ) );
					break;
				}
			}
		}
		return;
	}
}

// Both ClientSpawn paths grant armor before G_KillBox and ClientThink.
// A pickup or damage on the first frame must survive the spawn.
bool jkxMultiplayerPlayer::ApplySpawnVitalsMP( ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	if ( !gameLocal.isServer || spectating || !ArenaSpawnMP( variant ) ) {
		return false;
	}
	const bool academy = variant == jkx::gameVariant_t::JK3MP;
	const bool duel	   = gameLocal.gameType == GAME_DUEL;
	const bool siege   = academy && jkx::SiegeJK3MP( ) && spawnArgs.GetInt( "siege_class_index", "-1" ) >= 0;
	if ( academy && duel ) {
		inventory.maxHealth = jkx::DuelSpawnHealth( entityNumber );
		// UserInfoChanged reads this cap again during play, including on ready changes.
		spawnArgs.SetInt( "maxhealth", inventory.maxHealth );
	} else if ( siege ) {
		// Fake clients skip RestorePersistantInfo, so apply the class caps here too.
		inventory.maxHealth = spawnArgs.GetInt( "maxhealth", "100" );
		inventory.maxarmor	= spawnArgs.GetInt( "maxarmor" );
	}
	jkx::spawnVitalsMP_t vitals = jkx::SpawnVitalsMP( variant, inventory.maxHealth, duel );
	if ( siege ) {
		vitals = jkx::SiegeSpawnVitalsJK3MP( vitals, spawnArgs.GetInt( "siege_start_health" ),
											 spawnArgs.GetInt( "siege_start_armor" ) );
	}
	health			= vitals.health;
	inventory.armor = vitals.armor;
	if ( health > inventory.maxHealth ) {
		nextHealthPulse = gameLocal.time + 1000;
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "%s slot=%d life=%d health=%d max=%d armor=%d decay=%d\n",
						  academy && duel ? "JKX_DUEL_LOADOUT" : "JKX_ARENA_VITALS", entityNumber, predicted.life,
						  health, inventory.maxHealth, inventory.armor,
						  health > inventory.maxHealth ? nextHealthPulse - gameLocal.time : 0 );
	}
	return true;
}

// Native actor emitters follow UpdateSound and the matching listener ID
// centers the local player's channels. Clear them on snapshot retirement
// even outside a new frame, when entity StopSound would skip the request.
static void ClearSoundTrackersMP( jkxMultiplayerPlayer &player ) {
	const int		index	= player.GetSoundEmitter( );
	idSoundEmitter *emitter = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
	if ( emitter ) {
		for ( int tracker = 1; tracker <= 5; ++tracker ) {
			emitter->StopSound( SND_CHANNEL_CUSTOM + tracker );
		}
	}
}

void jkxMultiplayerPlayer::SpawnToPoint( const idVec3 &origin, const idAngles &angles ) {
	if ( gameLocal.isServer && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
		 spawnArgs.GetInt( "iModelScale" ) ) {
		SetScriptScaleJK3MP( 0 );
	}
	ClearSoundTrackersMP( *this );
	jumpSoundTracked = false;
	jkx::ResetBotHearingMP( entityNumber );
	if ( gameLocal.isServer && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ) {
		spawnArgs.SetBool( "voiceRetorted", false );
		spawnArgs.SetInt( "voiceRewardUntil", 0 );
		spawnArgs.SetInt( "voiceCarnageUntil", 0 );
		spawnArgs.SetInt( "voiceVictim", -1 );
		spawnArgs.SetBool( "voiceBaton", false );
	}
	respawnItemHeld = false;
	EndPrivateDuelMP( false );
	duelDeathFrame = -1;
	if ( !gameLocal.isClient ) {
		pendingSaberFeedback.Clear( );
		saberHitSequence = 0;
	}
	saberVictimSpawn = 0;
	LeaveEmplaced( );
	if ( gameLocal.isServer && spawnArgs.GetString( "siege_class" )[ 0 ] ) {
		ClearSiegeClass( );
	} else {
		ReleaseObjectiveJK3MP( false );
		jkxEWeb::Reset( *this );
		LostEWeb( );
	}
	ApplyCloakJK3MP( false, false );
	gunHidWeapon = false;
	emplacedTime = 0;
	MaintainBodyQueue( );
	ClearVisualDeathJK3MP( );
	noCorpse									 = false;
	renderEntity.shaderParms[ SHADERPARM_ALPHA ] = 1.0f;
	useDelay = 0;
	hasDispenser								 = false;
	hasHealthDispenser							 = false;
	hasAmmoDispenser							 = false;
	tossableItemDebounce						 = 0;
	ammoTimerLife								 = 0;
	medSupplyDebounce							 = 0;
	isMedHealed									 = 0;
	isMedSupplied								 = 0;
	if ( medLoop ) {
		UpdateDispenserSoundJK3MP( );
	}
	StopHackingJK3MP( );
	repairHold									 = { };
	buttonHold									 = { };
	buttonSent									 = 0;
	buttonSentUntil								 = 0;
	CancelEvents( &EV_FallingToDeath );
	otherKiller				= NULL;
	otherKillerTime			= 0;
	otherKillerDebounceTime = 0;
	spaceVolume				= NULL;
	spaceLife				= 0;
	impactSoundDebounceTime = 0;
	radarLockSoundDebounceTime = 0;
	fallLife				= 0;
	ClearBodyShot( spawnArgs );
	weaponLanding	   = { };
	stepCycle  = 0;
	directionHistory = jkx::movementDirHistory_t( );
	snapshotSaberSpeed = { };
	stepMotion = NULL;
	jumpPose = jkx::jumpPoseMP_t( );
	spawnArgs.Delete( "roll_until" );
	localSpeedJump = jkx::speedJumpJK2MP_t( );
	if ( !gameLocal.isClient ) {
		speedJump = jkx::speedJumpJK2MP_t( );
	}
	predictedBolts.Clear( );
	viewRecoil		  = { };
	concussionCommand = -1;
	ClearForceGlow( );
	ClearTeamPowerMP( );
	ClearShieldHitMP( );
	ClearSpeedTrail( );
	ClearGearMP( );
	teamPowerReady[ 0 ]	   = 0;
	teamPowerReady[ 1 ]	   = 0;
	forceButtonNeedRelease = false;
	if ( shockDeadline ) {
		shockDeadline = gameLocal.time;
	}
	ClearLightning( );
	lastClashTime			  = -1;
	hasDetPackPlanted		  = false;
	detPackCommandTime		  = 0;
	rejectedJump			  = false;
	rejectedShot			  = false;
	gripOwner				  = NULL;
	gripMoveTime			  = 0;
	gripSoundTime			  = 0;
	gripStarted				  = 0;
	gripSqueezed			  = false;
	// The session retains its committed stance across lives, never a pending input.
	int saberLevel = predicted.life ? predicted.style.saberAnimLevel : 0;
	if ( gameLocal.isServer && entityNumber >= 0 && entityNumber < MAX_CLIENTS ) {
		if ( botManager.IsBot( entityNumber ) ) {
			// A bot's display alias is not its roster identity. OnSpawnPlayer
			// may select another profile if the previous one is unavailable.
			const char *profile = gameLocal.userInfo[ entityNumber ].GetString( "bot_profile" );
			if ( sessionProfile[ entityNumber ].Icmp( profile ) ) {
				++sessionGeneration[ entityNumber ];
				sessionProfile[ entityNumber ] = profile;
			}
		}
		const jkx::saberSession_t current = jkx::SessionIdentityMP( entityNumber );
		if ( current.variant == jkx::gameVariant_t::NONE ) {
			saberSessions[ entityNumber ] = { };
		} else {
			saberLevel = saberSessions[ entityNumber ].Begin( current, saberLevel );
		}
	}
	// Raven ClientSpawn increments the spawn count so a client can distinguish a new
	// life in the same slot. Keep that identity across the reset of command state.
	RestoreClientModelMP( *this );
	const int nextLife		  = predicted.life + 1;
	acceptedJumps			  = { };
	jumpListener			  = { };
	painEvent				  = { };
	damageFeedback			  = { };
	localHealthLoss			  = 0;
	localSounds				  = { };
	if ( gameLocal.isServer ) {
		armDamage = { };
		armInjury = { };
	}
	ReleaseDownedSaber( );
	predicted				  = jkx::predictionState_t( );
	forcePowerSoundDebounce	  = 0;
	drainFrame				  = -1;
	predicted.life			  = nextLife;
	if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		jkx::ClearScriptAnimationJK3MP( spawnArgs );
		if ( !gameLocal.isClient ) {
			scriptPose = { };
		}
	}
	weaponHand				  = { };
	idlePose				  = jkx::idlePoseJK3MP_t( );
	idleHealth				  = 0;
	idleTime				  = 0;
	idleViewAngles.Zero( );
	predicted.sentryDeployed  = deployedSentry.GetEntity( ) != NULL;
	spawnArgs.SetBool( "binoculars_active", false );
	localSequence			  = 0;
	genericCommand			  = { };
	nextGestureRequest		  = 0;
	dangerTime				  = 0;
	invulnerableTimer		  = 0;
	wasHidden				  = false;
	trickFade.time			  = 0;
	if ( gameLocal.isServer || predictedKickMP || grappleLife < nextLife ) {
		grappleUntil = 0;
	}
	predictedKickMP			  = false;
	if ( gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		jkx::ResetSpecialContactJK3( *this );
	}
	pendingTraces.Clear( );
	replayTime				  = -1;
	saberIdleWound			  = 0;
	saberAttackWound		  = 0;
	saberBlockTime			  = 0;
	const idDict *definition =
		gameLocal.FindEntityDefDict( jkx::MultiplayerPlayerDefinition( gameLocal.GameVariant( ) ), false );
	if ( definition ) {
		for ( const char *key : reserves ) {
			spawnArgs.SetInt( key, definition->GetInt( key ) );
		}
	}
	weaponChargeSubtractTime = 0;
	bladeCommandTime		 = 0;
	bladeImpulseSequence	 = 0;
	loggedSaberStyle		 = 0;
	predictedTurnTime		 = 0;
	guardTime				 = 0;
	guardMove				 = 0;
	seeker					 = false;
	portableShield			 = false;
	droneUntil				 = 0;
	selectedHoldable			= 0;
	pickupIndexMP				= 0;
	pickupLifeMP				= -1;
	itemRequestFrame			= -1;
	itemTap						= false;
	itemHeld					= false;
	itemAwaitRelease			= true;
	itemPressFrame				= -1;
	selectionSerial				= 0;
	classicSelector.item		= 0;
	classicSelector.itemEndTime = 0;
	ClearTimedPowerupsMP( );
	holocronBits					 = 0;
	acquiredHolocron				 = -1;
	holocronTouch					 = { };
	isJediMaster					 = false;
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	const bool				 academy = variant == jkx::gameVariant_t::JK3MP;
	const bool predictionArsenal	 = gameLocal.world && gameLocal.world->spawnArgs.GetBool( "predictionArsenal" );
	if ( predictionArsenal && definition ) {
		// Academy's regular definition only grants starting weapons. Resolve
		// fixture reserves from this title before RestoreInventory runs.
		const char *prefix = "prediction_";
		for ( const idKeyValue *entry = definition->MatchPrefix( prefix ); entry;
			  entry					  = definition->MatchPrefix( prefix, entry ) ) {
			spawnArgs.Set( entry->GetKey( ).c_str( ) + idStr::Length( prefix ), entry->GetValue( ) );
		}
	}
	const bool arena		= ArenaSpawnMP( variant );
	const bool arenaLoadout = arena && ( gameLocal.gameType == GAME_DM || academy );
	// The station also fills the unmounted AMMO_EMPLACED pool. Like the
	// other ps.ammo entries it must not carry into a new life.
	if ( gameLocal.isServer ) {
		spawnArgs.SetInt( "ammo_emplaced", 0 );
		jkx::ClearAmmoBalances( spawnArgs );
		// Both ClientSpawn paths leave AMMO_FORCE empty. RestoreInventory
		// skips unnamed pools, so clear this one before the first Think.
		if ( ForceAmmoMP( ) >= 0 ) {
			inventory.ammo[ jkx::forceAmmoPoolMP ] = 0;
		}
	}
	const jkx::siegeLoadout_t siege = arena && academy ? jkx::SiegeLoadoutJK3MP( *this ) : jkx::siegeLoadout_t( );
	if ( academy ) {
		InitForcePowersMP( *this, true );
		predicted.style.saberAnimLevel = jkx::SpawnSabersJK3MP( *this, saberLevel );
	} else if ( variant == jkx::gameVariant_t::JK2MP && !predictionArsenal ) {
		InitForcePowersMP( *this, false );
		PublishForceLoadoutJK2( );
	}
	if ( siege.slot ) {
		const int					mask   = siege.map->GetInt( siege.key + "holdables" );
		const jkx::siegeHoldables_t grants = jkx::SiegeHoldables( mask );
		seeker							   = grants.seeker;
		portableShield					   = grants.shield;
		predicted.medpac				   = grants.medpac;
		predicted.medpacBig				   = grants.medpacBig;
		predicted.cloak.carried			   = grants.cloak;
		predicted.jetpack.carried		   = grants.jetpack;
		predicted.binoculars			   = grants.binoculars;
		predicted.sentry				   = grants.sentry;
		spawnArgs.SetBool( "has_eweb", grants.eweb );
		hasDispenser = jkx::HasDispenserJK3MP( mask );
		hasAmmoDispenser   = grants.ammoDispenser;
		hasHealthDispenser = grants.healthDispenser;
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf(
				"JKX_SIEGE_CLASS slot=%d life=%d side=%d class=%d index=%d maxarmor=%d holdables=%d eweb=%d\n",
				entityNumber, predicted.life, siege.side, siege.slot, spawnArgs.GetInt( "siege_class_index" ),
				spawnArgs.GetInt( "maxarmor" ), mask, int( grants.eweb ) );
		}
	}
	if ( arenaLoadout ) {
		const bool saber = ForceRank( "saber_offense" ) != 0;
		const int  melee = saber ? 2 : 12;
		const bool bryar = jkx::JediMasterMP( ) || jkx::StartWithBryar( variant, ArenaWeaponMask( ) );
		spawnArgs.SetInt( "weapon_bits", ( 1 << melee ) | int( bryar ) );
		spawnArgs.SetInt( "current_weapon", jkx::SpawnWeaponSlot( variant, saber, bryar ) );
		spawnArgs.Set( "weapon", "" );
		spawnArgs.SetInt( "ammo_blaster", 100 );
		spawnArgs.SetInt( "ammo_rocketlauncher", 0 );
		spawnArgs.SetInt( "max_ammo_rocketlauncher", 25 );
		for ( const char *key : reserves ) {
			spawnArgs.SetInt( key, 0 );
		}
		if ( academy && JediVsMercJK3MP( ) ) {
			const bool jedi = JediLoadoutJK3MP( spawnArgs );
			spawnArgs.SetInt( "weapon_bits", jedi ? ( 1 << 2 ) : jkx::MercWeaponsJK3MP( ArenaWeaponMask( ) ) );
			spawnArgs.SetInt( "current_weapon", jedi ? 2 : 0 );
			if ( !jedi ) {
				spawnArgs.SetInt( "ammo_powercell", 300 );
			}
		}
		if ( siege.slot ) {
			// ClientSpawn replaces the ordinary kit before the first movement frame.
			jkx::GrantSiegeWeapons( spawnArgs, siege );
		}
	}
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ) {
		// Read the actual loadout after the bot profile has supplied its ranks.
		predicted.style =
			jkx::SpawnSaberStyleJK2MP( saberLevel, spawnArgs.GetInt( "saber_offense" ), predictionArsenal );
	}
	// SpawnToPoint runs the first Think before returning.
	predicted.rejected.RestoreAttack( gameLocal.isServer && !spectating && PrimaryHeldMP( *this ), true );
	idPlayer::SpawnToPoint( origin, angles );
	// ClientSpawn arms protection after its first client frame, so neither
	// the spawn killbox nor a previous life's last attack can consume it.
	if ( gameLocal.isServer && !spectating && g_spawnInvulnerability.GetInteger( ) > 0 ) {
		invulnerableTimer =
			gameLocal.time + Min( g_spawnInvulnerability.GetInteger( ), idMath::INT_MAX - Max( gameLocal.time, 0 ) );
	}
	if ( arenaLoadout && gameLocal.isServer && !spectating ) {
		if ( gameLocal.gameType == GAME_CTF ) {
			useInitialSpawns = false;
		}
		inventory.weapons = spawnArgs.GetInt( "weapon_bits" );
		SetWeaponReserve( 1, siege.slot ? spawnArgs.GetInt( "ammo_blaster" ) : 100 );
		SetWeaponReserve( 8, siege.slot ? spawnArgs.GetInt( "ammo_rocketlauncher" ) : 0 );
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_FFA_START slot=%d life=%d weapons=%d ammo=%d style=%d\n", entityNumber,
							  predicted.life, inventory.weapons, WeaponReserve( 1 ), SaberStyle( ) );
		}
	}
	if ( gameLocal.isServer && academy && GetGameTitle( ) == jkx::GAME_JK3 ) {
		// Academy ClientSpawn replaces the sequencer after the first client
		// frame. Respawning keeps the native entity and its spawn ID, so the
		// previous life's callbacks would otherwise survive until disconnect.
		idThread::FreeActorCallbacks( this );
	}
}

int jkxMultiplayerPlayer::DeathAnimation( int pose ) const {
	const idDeclModelDef *model = animator.ModelDef( );
	const int anim = model && jkx::DeathPoseName( pose ) ? model->GetSpecificAnim( jkx::DeathPoseName( pose ) ) : 0;
	return jkx::NominalAnimLength( animator, anim ) > 0 ? anim : 0;
}

bool jkxMultiplayerPlayer::UsesLocalPainMP( ) const {
	return jkx::LocalPainMP( GetGameTitle( ) == jkx::GAME_JK3, cg_oldPainSounds.GetBool( ),
							 entityNumber == gameLocal.localClientNum );
}

bool jkxMultiplayerPlayer::Pain( idEntity *, idEntity *, int, const idVec3 &, int ) {
	// Client and authority both reach the native pain handler. Neither
	// should start a second voice or interrupt a saber move on a wound.
	return false;
}

void jkxMultiplayerPlayer::PainEventMP( int remaining ) {
	const idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local || local->GetInstance( ) != GetInstance( ) || remaining <= 0 || health <= 0 || spectating ||
		 !painEvent.Accept( gameLocal.time ) ) {
		return;
	}
	// CG_PainEvent selects by remaining health. The converted voice keys
	// keep Q4's names but map to Raven's pain25 through pain100 in order.
	const int	band = jkx::PainBandMP( remaining );
	const char *cue	 = band == 25	? "snd_pain_small"
					   : band == 50 ? "snd_pain_medium"
					   : band == 75 ? "snd_pain_large"
									: "snd_pain_huge";
	StartSound( cue, SND_CHANNEL_VOICE, 0, false, NULL );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_PAIN slot=%d life=%d time=%d health=%d band=%d direction=%d voice=%s\n", entityNumber,
						  predicted.life, gameLocal.time, remaining, band, int( painEvent.direction ),
						  spawnArgs.GetString( cue ) );
	}
}

void jkxMultiplayerPlayer::RecordPainMP( int damage, int armorSave, const char *damageDefName,
										 const idVec3 &direction ) {
	if ( !gameLocal.isServer || health <= 0 || spectating || ( damage <= 0 && armorSave <= 0 ) ) {
		return;
	}
	// Falling and drowning already play their own cues.
	const bool quiet = !idStr::Icmp( damageDefName, "damage_openq4_drown" ) ||
					   !idStr::Icmp( damageDefName, "damage_noair" ) || !idStr::Icmp( damageDefName, "damage_fall" ) ||
					   !idStr::Icmp( damageDefName, "damage_hardfall" ) ||
					   !idStr::Icmp( damageDefName, "damage_softfall" );
	damageFeedback.Add( damage, armorSave, gameLocal.time, quiet );
	const bool	   centered = quiet || direction == vec3_origin;
	const idAngles hit		= direction.ToAngles( );
	const bool	   academy	= GetGameTitle( ) == jkx::GAME_JK3;
	damageYawMP				= centered ? 255 : jkx::DamageAngle( hit.yaw, true, academy );
	damagePitchMP			= centered ? 255 : jkx::DamageAngle( hit.pitch, true, academy );
	if ( gameLocal.isListenServer && UsesLocalPainMP( ) ) {
		localHealthLoss += damage;
	}
}

static bool PlayingForLocalSoundsMP( const idPlayer &player ) {
	const mpGameState_t state =
		gameLocal.mpGame.GetGameState( ) ? gameLocal.mpGame.GetGameState( )->GetMPGameState( ) : INACTIVE;
	return !player.spectating && !player.wantSpectate && state != GAMEREVIEW && state != NEXTGAME && state != INACTIVE;
}

void jkxMultiplayerPlayer::DamageFeedbackMP( ) {
	if ( !gameLocal.isServer ) {
		return;
	}
	const bool compare = gameLocal.isListenServer && UsesLocalPainMP( ) &&
						 localSounds.Transition( team, PlayingForLocalSoundsMP( *this ), false );
	if ( health <= 0 || spectating || pfl.dead ) {
		localHealthLoss = 0;
		return;
	}
	if ( compare && localHealthLoss > 3 ) {
		PainEventMP( health );
	}
	localHealthLoss = 0;
	const int count = damageFeedback.count;
	const int type	= damageFeedback.DamageType( );
	if ( !damageFeedback.Feedback( gameLocal.time, GetGameTitle( ) == jkx::GAME_JK3, godmode ) ) {
		return;
	}
	SendPainEventMP( health );
	SendViewDamageMP( count, type );
	// CG_LastAttacker requires a damage event in this client's view.
	// The attacker-head timeout is disabled in both Raven clients.
	attackerSeenMP = true;
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *viewer = gameLocal.GetClientByNum( i );
		if ( viewer && viewer->spectating && viewer->spectator == entityNumber &&
			 viewer->GetInstance( ) == GetInstance( ) && viewer->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( viewer )->attackerSeenMP = true;
		}
	}
}

void jkxMultiplayerPlayer::UpdateAttackerMP( ) {
	if ( !attackerSeenMP || botManager.IsBot( entityNumber ) ) {
		return;
	}
	// SpectatorClientEndFrame copies the followed playerstate. Free spectators
	// have no such view. Never broadcast PERS_ATTACKER to unrelated clients.
	const int			  slot	 = spectating ? spectator : entityNumber;
	const idPlayer		 *view	 = slot >= 0 && slot < gameLocal.numClients ? gameLocal.GetClientByNum( slot ) : NULL;
	const bool			  active = view && !view->spectating && view->GetInstance( ) == GetInstance( );
	const int			  viewId = active ? gameLocal.GetSpawnId( view ) : -1;
	const int			  source = active ? view->spawnArgs.GetInt( "arenaAttacker", "-1" ) : -1;
	idEntityPtr<idPlayer> ref;
	const int			  attacker =
		ref.SetSpawnId( source ) && ref.GetEntity( ) && ref->GetInstance( ) == GetInstance( ) ? source : -1;
	if ( attackerViewMP == viewId && attackerIdMP == attacker ) {
		return;
	}
	attackerViewMP = viewId;
	attackerIdMP   = attacker;
	if ( gameLocal.GetLocalPlayer( ) == this ) {
		return;
	}
	byte	 buffer[ 24 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_VIEW_ATTACKER );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 8, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	msg.WriteLong( viewId );
	msg.WriteLong( attacker );
	networkSystem->ServerSendReliableMessageNoDemo( entityNumber, msg );
}

// Optional engine notification immediately before ServerWriteSnapshot.
// Neither a high ping nor a gap in sequence numbers proves a rate delay.
extern "C"
#if defined( _WIN32 )
	__declspec( dllexport )
#else
	__attribute__( ( visibility( "default" ), used ) )
#endif
	void openQ4_SnapshotRateDelayed( int clientNum, int sequence ) {
	if ( !gameLocal.isServer || clientNum < 0 || clientNum >= gameLocal.numClients ) {
		return;
	}
	const idPlayer *player = gameLocal.GetClientByNum( clientNum );
	if ( player && player->IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<const jkxMultiplayerPlayer *>( player )->QueueRateDelayMP( sequence );
	}
}

void jkxMultiplayerPlayer::QueueRateDelayMP( int sequence ) const {
	// SNAPFLAG_RATE_DELAYED belongs to the receiving connection even in
	// follow mode. Bypass spectator fanout and append after gameplay events.
	byte	 buffer[ 10 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_SNAPSHOT_RATE_DELAY );
	msg.WriteLong( sequence );
	gameLocal.QueueUnreliableMessage( entityNumber, msg );
}

void jkxMultiplayerPlayer::SendViewDamageMP( int count, int type ) {
	// Unlike the audible pain event, damage feedback belongs only to
	// the damaged view and its followers. Health deltas miss shield hits.
	byte	 buffer[ 18 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_VIEW_DAMAGE );
	msg.WriteLong( predicted.life );
	msg.WriteLong( health );
	msg.WriteByte( count );
	msg.WriteByte( type );
	msg.WriteByte( damageYawMP );
	msg.WriteByte( damagePitchMP );
	gameLocal.SendUnreliableMessage( msg, entityNumber );
	if ( gameLocal.isListenServer ) {
		const idPlayer *viewer = gameLocal.GetLocalPlayer( );
		if ( viewer == this || ( viewer && viewer->spectating && viewer->spectator == entityNumber ) ) {
			playerView.DamageFeedback( count, health, type, damageYawMP, damagePitchMP, gameLocal.time );
		}
	}
}

void jkxMultiplayerPlayer::SendPainEventMP( int remaining ) {
	byte	 buffer[ 5 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( predicted.life );
	msg.WriteByte( Min( remaining, 255 ) );
	ServerSendInstanceEvent( EVENT_PAIN_MP, &msg, false, -1 );
	if ( gameLocal.isListenServer && !UsesLocalPainMP( ) ) {
		PainEventMP( remaining );
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_PAIN_SENT slot=%d life=%d time=%d health=%d direction=%d\n", entityNumber,
						  predicted.life, gameLocal.time, remaining, int( damageFeedback.twitch.direction ) );
	}
}

void jkxMultiplayerPlayer::RecordArmDamageJK3( jkx::hitLoc_t region, int damage ) {
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || spectating || pfl.dead ||
		 BrokenLimbsJK3( ) ) {
		return;
	}
	// G_BreakArm excludes staff stance. MP players use the humanoid rig.
	const int arm = armDamage.Record( region, damage, g_armBreakage.GetBool( ), SaberStyle( ) == 7 );
	if ( !arm || !armInjury.Receive( predicted.life, predicted.life, arm, gameLocal.time, gameLocal.time ) ) {
		return;
	}
	// Only the live break emits pain and the body impact. Late joiners
	// restore the disabled arm without replaying either cue.
	StartSound( "snd_pain_small", SND_CHANNEL_VOICE, 0, true, NULL );
	const idSoundShader *fall = declManager->FindSound( "jk3/anim/player/bodyfall_human", false );
	if ( fall ) {
		StartSoundShader( fall, SND_CHANNEL_ANY, 0, true, NULL );
	}
	if ( arm == jkx::ARM_LEFT && weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
		 spawnArgs.GetBool( "saber_active", "1" ) && spawnArgs.GetInt( "sab_mask2" ) ) {
		const idDict *offhand = jkx::SaberDefinition( spawnArgs.GetString( "sab_secondary" ) );
		if ( offhand && offhand->GetString( "soundOff" )[ 0 ] ) {
			jkx::PlayHiltSound( *this, GetEyePosition( ), offhand->GetString( "soundOff" ) );
		}
	}
	byte	 buffer[ 9 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( armInjury.life );
	msg.WriteByte( armInjury.brokenLimbs );
	msg.WriteLong( armInjury.start );
	ServerSendInstanceEvent( EVENT_ARM_INJURY, &msg, false, -1 );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_ARM slot=%d life=%d side=%d time=%d\n", entityNumber, predicted.life, arm,
						  gameLocal.time );
	}
}

#include "Equipment.inl"

bool jkxMultiplayerPlayer::WriteInitialArmJK3( idBitMsg &msg ) const {
	if ( !BrokenLimbsJK3( ) ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_ARM_INJURY );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 9, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	msg.WriteLong( armInjury.life );
	msg.WriteByte( armInjury.brokenLimbs );
	msg.WriteLong( armInjury.start );
	return true;
}

const char *jkxMultiplayerPlayer::ArmPainJK3( int &start ) const {
	const int arm = BrokenLimbsJK3( );
	if ( !arm ) {
		return NULL;
	}
	const char *clip	= arm == jkx::ARM_LEFT ? "BOTH_PAIN2" : "BOTH_PAIN3";
	const int	elapsed = GestureTime( ) - armInjury.start;
	start				= gameLocal.time - elapsed;
	return elapsed >= 0 && elapsed < jkx::NominalAnimLength( animator, animator.GetAnim( clip ) ) ? clip : NULL;
}

static constexpr int limbMessageSize = 4 + 1 + 6 * 4;
static_assert( limbMessageSize <= MAX_EVENT_PARAM_SIZE );
static constexpr int limbBodySize = 4 + 1;
static_assert( limbBodySize + jkx::limbFlight_t::initialBytes <= MAX_EVENT_PARAM_SIZE );

void jkxMultiplayerPlayer::WriteLimbMP( idBitMsg &msg ) const {
	msg.WriteLong( limbEvent.life );
	msg.WriteByte( limbEvent.region );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( limbPoint[ i ] );
		msg.WriteFloat( limbVelocity[ i ] );
	}
}

const jkx::limbFlight_t *jkxMultiplayerPlayer::ActiveLimbJK2MP( ) const {
	if ( !jkx::LimbOwnerJK2MP( spectating, pfl.dead, health, predicted.life, limbEvent.life, limbEvent.consumed ) ) {
		return NULL;
	}
	const jkxSeveredLimb *part = serverLimb.GetEntity( );
	if ( !part || part->GetInstance( ) != GetInstance( ) ||
		 !jkx::LimbInitialVisibleJK2MP( part->FlightJK2MP( ).expire, gameLocal.time ) ) {
		return NULL;
	}
	return &part->FlightJK2MP( );
}

void jkxMultiplayerPlayer::ClearInstanceLimbsJK2MP( idEventQueue &queue ) {
	// InstanceClear removes client models but preserves the player slots.
	// Drop old deliveries before accepting another baseline for the same life.
	for ( int i = 0; i < MAX_CLIENTS; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || !entity->IsType( jkxMultiplayerPlayer::Type ) ||
			 static_cast<jkxMultiplayerPlayer *>( entity )->GetGameTitle( ) != jkx::GAME_JK2 ) {
			continue;
		}
		jkxMultiplayerPlayer *actor	  = static_cast<jkxMultiplayerPlayer *>( entity );
		const int			  spawnId = gameLocal.GetSpawnId( actor );
		queue.Discard( spawnId, EVENT_SEVER_LIMB );
		queue.Discard( spawnId, EVENT_INITIAL_LIMB_JK2 );
		actor->limbEvent   = { };
		actor->initialLimb = false;
	}
}

#include "Grapple.inl"
#include "../jk3mp/script/PlayerAnimation.inl"

void jkxMultiplayerPlayer::SendInstanceStateMP( idPlayer &viewer ) {
	// Initial connections get their baseline after all peer spawn messages.
	if ( !gameLocal.mpGame.IsInGame( viewer.entityNumber ) ) {
		return;
	}
	idEntity::SendScriptLoopsJK3MP( viewer.entityNumber );
	byte	 buffer[ MAX_EVENT_PARAM_SIZE + 16 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	for ( int i = 0; i < MAX_CLIENTS; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || entity == &viewer || entity->GetInstance( ) != viewer.GetInstance( ) ||
			 !entity->IsType( jkxMultiplayerPlayer::Type ) ) {
			continue;
		}
		jkxMultiplayerPlayer *actor = static_cast<jkxMultiplayerPlayer *>( entity );
		if ( !( gameLocal.isListenServer && &viewer == gameLocal.GetLocalPlayer( ) ) &&
			 actor->WriteInitialScriptAnimationJK3MP( msg ) ) {
			networkSystem->ServerSendReliableMessage( viewer.entityNumber, msg );
		}
		if ( !( gameLocal.isListenServer && &viewer == gameLocal.GetLocalPlayer( ) ) &&
			 actor->WriteInitialEnhancementMP( msg ) ) {
			networkSystem->ServerSendReliableMessage( viewer.entityNumber, msg );
		}
		if ( !( gameLocal.isListenServer && &viewer == gameLocal.GetLocalPlayer( ) ) &&
			 actor->WriteInitialDrainMP( msg ) ) {
			networkSystem->ServerSendReliableMessage( viewer.entityNumber, msg );
		}
		if ( !( gameLocal.isListenServer && &viewer == gameLocal.GetLocalPlayer( ) ) &&
			 actor->WriteInitialGrappleMP( msg ) ) {
			networkSystem->ServerSendReliableMessage( viewer.entityNumber, msg );
		}
		if ( actor->GetGameTitle( ) != jkx::GAME_JK2 ) {
			continue;
		}
		if ( gameLocal.isListenServer && &viewer == gameLocal.GetLocalPlayer( ) ) {
			const jkx::limbFlight_t *flight = actor->ActiveLimbJK2MP( );
			if ( flight ) {
				jkxSeveredLimb::Reattach( *actor );
				jkxSeveredLimb::DetachMP( *actor, actor->limbEvent.region, flight->worldOrigin, flight->worldVelocity,
										  true, flight );
			}
		} else if ( actor->WriteInitialLimbMP( msg ) ) {
			networkSystem->ServerSendReliableMessage( viewer.entityNumber, msg );
		}
	}
}

bool jkxMultiplayerPlayer::WriteInitialLimbMP( idBitMsg &msg ) const {
	// A viewer who saw the cut keeps it. A new viewer needs an actual
	// G2_MODEL_PART in the snapshot before duplicating the owner's mesh.
	const bool				 outcast = GetGameTitle( ) == jkx::GAME_JK2;
	const jkx::limbFlight_t *flight	 = outcast ? ActiveLimbJK2MP( ) : NULL;
	if ( outcast
			 ? !flight
			 : ( spectating || health > 0 || !pfl.dead || predicted.life != limbEvent.life || !limbEvent.consumed ) ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	const int size = limbBodySize + jkx::limbFlight_t::initialBytes;
	msg.WriteByte( outcast ? EVENT_INITIAL_LIMB_JK2 : EVENT_SEVER_LIMB );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( outcast ? size : limbMessageSize, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	if ( outcast ) {
		msg.WriteLong( limbEvent.life );
		msg.WriteByte( limbEvent.region );
		flight->WriteInitialJK2( msg );
	} else {
		WriteLimbMP( msg );
	}
	return true;
}

void jkxMultiplayerPlayer::PresentLimbMP( ) {
	// cg_ents waits until the recipient has actually seen the corpse.
	if ( spectating || !limbEvent.Consume( predicted.life, pfl.dead && health <= 0 ) ) {
		return;
	}
	if ( gameLocal.isClient || gameLocal.isListenServer ) {
		const jkx::limbFlight_t *resume =
			initialLimb && jkx::LimbInitialVisibleJK2MP( initialFlight.expire, gameLocal.time ) ? &initialFlight : NULL;
		if ( initialLimb ) {
			jkxSeveredLimb::Reattach( *this );
		}
		jkxSeveredLimb::DetachMP( *this, limbEvent.region, limbPoint, limbVelocity, initialLimb, resume );
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_LIMB slot=%d life=%d region=%d point=%s velocity=%s shown=%d\n", entityNumber,
						  predicted.life, int( limbEvent.region ), limbPoint.ToString( 3 ), limbVelocity.ToString( 3 ),
						  int( spawnArgs.FindKey( "limbOriginalMask" ) != NULL ) );
	}
}

void jkxMultiplayerPlayer::SeverLimbMP( jkx::hitLoc_t region, const idVec3 &point, const idVec3 &direction ) {
	if ( !gameLocal.isServer || spectating || health > 0 ||
		 !limbEvent.Queue( predicted.life, predicted.life, region ) ) {
		return;
	}
	if ( GetGameTitle( ) == jkx::GAME_JK2 ) {
		serverLimb = jkxSeveredLimb::LaunchJK2MP( *this, region, point, direction, LimbSeedMP( ) );
	}
	limbPoint	 = point;
	limbVelocity = direction;
	byte	 buffer[ limbMessageSize ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	WriteLimbMP( msg );
	ServerSendInstanceEvent( EVENT_SEVER_LIMB, &msg, false, -1 );
	PresentLimbMP( );
}

bool jkxMultiplayerPlayer::WriteInitialDeathPose( idBitMsg &msg ) {
	if ( spectating || health > 0 || !pfl.dead || IsActiveAF( ) || spawnArgs.GetBool( "saber_hand_finisher" ) ||
		 predicted.life != deathPose.life || !deathPose.consumed ) {
		return false;
	}
	const int anim = DeathAnimation( deathPose.number );
	if ( !anim || animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != anim ) {
		return false;
	}
	// The live pose event is not retained. Date this envelope now
	// so it cannot discard newer events in Q4's chronological queue.
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_INITIAL_DEATH_POSE );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 9, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	msg.WriteLong( deathPose.life );
	msg.WriteByte( deathPose.number );
	msg.WriteLong( deathPose.time );
	return true;
}

void jkxMultiplayerPlayer::PresentDeathPose( ) {
	const int pose = deathPose.Consume( predicted.life, pfl.dead && health <= 0 );
	if ( !pose || spectating || IsActiveAF( ) || spawnArgs.GetBool( "saber_hand_finisher" ) ) {
		return;
	}
	const int anim = DeathAnimation( pose );
	if ( !anim ) {
		return;
	}
	animator.ClearAllAnims( gameLocal.time, 0 );
	animator.PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
	animator.CurrentAnim( ANIMCHANNEL_ALL )->SetStartTime( Min( gameLocal.time, deathPose.time ) );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_DEATH_POSE slot=%d life=%d pose=%d time=%d\n", entityNumber, predicted.life, pose,
						  deathPose.time );
	}
}

void jkxMultiplayerPlayer::StopActivePowersMP( ) {
	StopHackingJK3MP( );
	itemRequestFrame	   = -1;
	itemTap				   = false;
	itemHeld			   = false;
	itemAwaitRelease	   = true;
	itemPressFrame		   = -1;
	forceButtonNeedRelease = false;
	ApplyCloakJK3MP( false, false );
	predicted.jetpack.active = false;
	if ( medLoop ) {
		isMedHealed	  = 0;
		isMedSupplied = 0;
		UpdateDispenserSoundJK3MP( );
	}
	ReleaseDownedSaber( );
	predicted.flight	 = jkx::saberFlight_t( );
	predicted.jumpStart	 = -24.0f;
	predicted.jumping	 = false;
	predicted.levitating = false;
	if ( predicted.gripUntil ) {
		StopGrip( 3000 );
	}
	predicted.lifted		 = false;
	predicted.grippedUntil	 = 0;
	gripOwner				 = NULL;
	if ( gameLocal.isServer && jumpSoundTracked ) {
		StopSound( SND_CHANNEL_CUSTOM + jkx::jumpTrackerMP, true );
		jumpSoundTracked = false;
	}
	predicted.jumpMove		 = jkx::jumpMove_t::None;
	predicted.lightningUntil = 0;
	predicted.jumpCharge	 = 0.0f;
	predicted.jumpAddTime	 = 0;
	StopDrain( );
	SendDrainMP( );
	predicted.trickUntil	 = 0;
	predicted.trickTargets	 = 0;
	predicted.hand			 = jkx::handExtend_t::None;
	predicted.handUntil		 = 0;
	predicted.throwReady	 = 0;
	ClearEnhancementMP( );
	SendEnhancementMP( );
	predicted.speedUntil	 = 0;
}

bool jkxMultiplayerPlayer::WriteInitialBodyDie( idBitMsg &msg ) const {
	if ( spectating || !pfl.dead || !disintegratedLife || disintegratedLife != predicted.life ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_BODY_DIE );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 8, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	msg.WriteLong( disintegratedLife );
	msg.WriteLong( disintegratedTime );
	return true;
}

bool jkxMultiplayerPlayer::WriteInitialDisintegrationMP( idBitMsg &msg ) const {
	// WriteInitialBodyDie has already sent this life's authoritative timer.
	if ( !jkx::ReplayBurnMP( gameLocal.time - disintegratedTime, IsHidden( ), disintegratedLife, impactLife ) ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_DISINTEGRATE );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 16, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	msg.WriteLong( impactLife );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( impactPoint[ i ] );
	}
	return true;
}

void jkxMultiplayerPlayer::SendDisintegration( const idVec3 &point ) {
	if ( !gameLocal.isServer || !disintegratedLife || disintegratedLife != predicted.life ) {
		return;
	}
	impactLife	= disintegratedLife;
	impactPoint = point;
	byte	 buffer[ 16 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( impactLife );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( point[ i ] );
	}
	ServerSendInstanceEvent( EVENT_DISINTEGRATE, &msg, false, -1 );
}

void jkxMultiplayerPlayer::PresentBodyDie( ) {
	if ( !disintegratedLife || disintegratedLife != predicted.life || !pfl.dead || spectating ) {
		return;
	}
	const int elapsed = Max( gameLocal.time - disintegratedTime, 0 );
	SetShaderParm( SHADERPARM_TIME_OF_DEATH, MS2SEC( disintegratedTime ) );
	SetShaderParm( SHADERPARM_ALPHA, Max( 0.0f, 1.0f - elapsed * 0.001f ) );
	if ( jkx::BurnExpired( true, elapsed ) && !IsHidden( ) ) {
		Hide( );
	} else if ( impactLife == predicted.life && !IsHidden( ) ) {
		StartDisintegration( impactPoint, disintegratedTime );
	}
}

void jkxMultiplayerPlayer::ReleaseDetPacks( bool switchingSides ) {
	if ( gameLocal.isClient ) {
		return;
	}
	// Q4's no-damage team switch bypasses Killed. OpenJK treats only
	// Siege side changes as MOD_TEAM_CHANGE. Spectating is a suicide.
	switch ( jkx::DetPackExitMP( HasDetPackPlanted( ), spectating, health, switchingSides, jkx::SiegeJK3MP( ) ) ) {
		case jkx::packExit_t::REMOVE:
			PredictDetPack( false );
			jkxDeployedCharge::RemoveDetPacks( *this );
			break;
		case jkx::packExit_t::PRIME:
			jkxDeployedCharge::DetonateDetPacks( this );
			break;
		case jkx::packExit_t::KEEP:
			break;
	}
}

void jkxMultiplayerPlayer::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir,
								   int location ) {
	LeaveEmplaced( );
	const bool wasDead = pfl.dead;
	if ( !wasDead && gameLocal.isServer ) {
		duelDeathFrame = gameLocal.framenum;
		const bool thrown = GetGameTitle( ) == jkx::GAME_JK3 ? HasThrownSaberJK3MP( ) : predicted.flight.rank != 0;
		jkxCorpse::CaptureWeaponMP( *this, thrown );
	}
	// A new life's reliable pose can precede the snapshot of this death.
	if ( grappleLife <= predicted.life ) {
		grappleUntil = 0;
	}
	if ( !wasDead && gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		// player_die updates the item immediately, before an instant respawn
		// can make its next think see a live carrier again.
		ReleaseObjectiveJK3MP( true );
		jkx::ResetSpecialContactJK3( *this );
	}
	// player_die credits a recent pusher on a lethal fall. The impact
	// itself remains world damage, without team or attacker modifiers.
	if ( landingDamage && !wasDead ) {
		if ( idActor *pusher = RecentPusherMP( ) ) {
			attacker = pusher;
		}
	}
	// Both releases query the victim's position even when the killing
	// blow came from outside the no-drop volume. Test before the SDK
	// hands off the weapon and the carried flag.
	if ( !wasDead && gameLocal.isServer && jkx::NoDrop( *this, jkx::OutcastActorOrigin( *this ) ) ) {
		noCorpse = true;
	}
	if ( !wasDead && gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 && attacker &&
		 attacker->IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC *>( attacker )->JediKillJK3MP( *this );
	}
	idPlayer::Killed( inflictor, attacker, damage, dir, location );
	// WP_DisruptorAltFire dissolves a live victim killed by a full charge.
	// Only subsequent corpse hits must pass BodyDie's cooldown.
	const bool sniperKill = !wasDead && pfl.dead && sniperDamage;
	if ( gameLocal.isServer &&
		 ( sniperKill || ( wasDead && jkx::BodyDie( health, true, gameLocal.time - minRespawnTime ) ) ) &&
		 predicted.life != disintegratedLife ) {
		if ( sniperKill ) {
			GetPhysics( )->SetContents( 0 );
			GetPhysics( )->SetLinearVelocity( vec3_origin );
		}
		static_assert( EVENT_BODY_DIE < 256 && MAX_EVENT_PARAM_SIZE >= 8 );
		noCorpse		  = true;
		disintegratedLife = predicted.life;
		disintegratedTime = gameLocal.time;
		byte	 buffer[ 8 ];
		idBitMsg msg;
		msg.Init( buffer, sizeof( buffer ) );
		msg.BeginWriting( );
		msg.WriteLong( disintegratedLife );
		msg.WriteLong( disintegratedTime );
		ServerSendInstanceEvent( EVENT_BODY_DIE, &msg, false, -1 );
		if ( wasDead ) {
			// BodyDie uses the player's own origin rather than the killing ray.
			SendDisintegration( jkx::OutcastActorOrigin( *this ) );
		}
	}
	if ( wasDead || !pfl.dead ) {
		return;
	}
	respawnItemHeld = false;
	jkx::DeathAlert( *this, attacker );
	noCorpse = noCorpse || ( inflictor && inflictor->spawnArgs.GetBool( "nodrop" ) );
	health	 = Max( health, jkx::gibHealthMP + 1 );
	// player_die cancels zoom and removes temporary powers. A death
	// between movement commands must not publish the previous active hand.
	InterruptSaberThrow( false, false );
	StopActivePowersMP( );
	predicted.scope			  = { };
	predicted.usingBinoculars = false;
	ClearTimedPowerupsMP( );
	ClearLightning( );
	// Both releases prime planted charges on owner death. A pack that
	// already received the remote signal keeps its original deadline.
	if ( gameLocal.isServer ) {
		const int packs = jkxDeployedCharge::DetonateDetPacks( this );
		if ( packs && d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_DETPACK_DEATH slot=%d life=%d count=%d planted=%d\n", entityNumber, predicted.life,
							  packs, int( jkxDeployedCharge::HasDetPacks( this, "weapon_detpack" ) ) );
		}
	}
	if ( armInjury.life == predicted.life ) {
		armInjury.brokenLimbs = jkx::ARM_INTACT;
	}
	if ( gameLocal.isClient ) {
		PresentDeathPose( );
	}
	PresentLimbMP( );
	if ( spectating || IsActiveAF( ) || spawnArgs.GetBool( "saber_hand_finisher" ) ) {
		return;
	}
	// Share the server's selected death with both the live peers and late joiners.
	// A second draw here would also shift every subsequent combat decision.
	const int pose = SelectedDeathPose( ) ? SelectedDeathPose( ) : 1;
	if ( !gameLocal.isServer || !DeathAnimation( pose ) ) {
		return;
	}
	byte	 buffer[ 5 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( predicted.life );
	msg.WriteByte( pose );
	ServerSendInstanceEvent( EVENT_DEATH_POSE, &msg, false, -1 );
	deathPose.Queue( predicted.life, predicted.life, pose, gameLocal.time );
	PresentDeathPose( );
}

static int NetworkChargeStart( const rvWeapon *weapon ) {
	if ( weapon && weapon->IsType( jkxWeapon::Type ) ) {
		return static_cast<const jkxWeapon *>( weapon )->NetworkChargeStart( );
	}
	return weapon ? weapon->ChargeStart( ) : -1;
}

// One resolved held sweep per attacker and tick. Instance events carry the
// server spawn id and timestamp, independently of rollback and pose snapshots.
#include "SaberFeedback.inl"

void jkxMultiplayerPlayer::SaberClash( const idVec3 &point ) {
	if ( gameLocal.isClient || !gameLocal.isNewFrame ) {
		return;
	}
	byte	 buffer[ 16 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( predicted.life );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( point[ i ] );
	}
	ServerSendInstanceEvent( EVENT_SABER_CLASH, &msg, false, -1 );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_CLASH_SENT slot=%d life=%d contact=%d point=%s\n", entityNumber, predicted.life,
						  gameLocal.time, point.ToString( 2 ) );
	}
	PlaySaberFeedbackMP( { point, idVec3( 0, 1, 0 ), predicted.life, gameLocal.time, 0, -1, 0, false } );
}

#include "../jk3mp/Idle.inl"
#include "../jk3mp/DuelTeam.inl"
static idCVar g_allowDuelSuicide( "g_allowDuelSuicide", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE,
								  "Allow suicide during Academy multiplayer duels" );
static idCVar g_privateDuel( "g_privateDuel", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE | CVAR_SERVERINFO,
							 "Allow private saber challenges outside team and duel modes" );

static void BeginDuelNoticeMP( idPlayer &actor ) {
	if ( &actor == gameLocal.GetLocalPlayer( ) && jkxClassicHud::MultiplayerActive( ) ) {
		const bool	academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		const char *text = jkxClassicMatchHud::LocalizedTokenMP( jkx::TokenSectionMP( academy, true ), "BEGIN_DUEL" );
		jkxClassicMatchHud::CenterPrint( actor, text ? text : common->GetLocalizedString( "#str_989892" ), 120 );
	}
}

#include "PrivateDuel.inl"

bool jkxMultiplayerPlayer::AllowKillCommandMP( ) const {
	const mpGameState_t state =
		gameLocal.mpGame.GetGameState( ) ? gameLocal.mpGame.GetGameState( )->GetMPGameState( ) : INACTIVE;
	if ( spectating || wantSpectate || health <= 0 || state == GAMEREVIEW || state == NEXTGAME ) {
		return false;
	}
	if ( gameLocal.gameType != GAME_DUEL && gameLocal.gameType != GAME_TOURNEY ) {
		return true;
	}
	int playing = 0;
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *player = gameLocal.GetClientByNum( i );
		if ( player && player->GetInstance( ) == GetInstance( ) && !player->spectating &&
			 gameLocal.mpGame.CanPlay( player ) ) {
			++playing;
		}
	}
	if ( jkx::AllowDuelSuicideMP( GetGameTitle( ) == jkx::GAME_JK3, g_allowDuelSuicide.GetBool( ),
								  state == GAMEON || state == SUDDENDEATH, playing ) ) {
		return true;
	}
	gameLocal.ServerSendChatMessage( entityNumber, "server", "#str_989898" );
	return false;
}

void jkxMultiplayerPlayer::PrivateDuelCommand( ) {
	if ( !gameLocal.isClient ) {
		EngageDuelMP( );
		return;
	}
	// Only intent crosses the network. The server traces the current aim.
	byte	 data[ 1 ];
	idBitMsg msg;
	msg.Init( data, sizeof( data ) );
	msg.BeginWriting( );
	msg.WriteByte( 0 );
	ClientSendRequestEvent( EVENT_PRIVATE_DUEL, &msg );
}

void jkxMultiplayerPlayer::PresentDuelMP( ) const {
	const int opponent	= spawnArgs.GetInt( "privateDuelOpponent" );
	const int challenge = spawnArgs.GetInt( "privateDuelChallenge" );
	const int until		= spawnArgs.GetInt( "privateDuelUntil" );
	const int result	= spawnArgs.GetInt( "privateDuelResult" );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKXDUEL actor=%d opponent=%d challenge=%d until=%d result=%d\n", entityNumber, opponent,
						  challenge, until, result );
	}
	const idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local ) {
		return;
	}
	const char *label = NULL;
	if ( challenge == local->entityNumber + 1 ) {
		label = "#str_989890";
	} else if ( this == local ) {
		if ( opponent ) {
			label = until ? "#str_989891" : "#str_989892";
		} else if ( result ) {
			label = result == 1 ? "#str_989893" : result == 2 ? "#str_989894" : "#str_989895";
		}
	}
	if ( label ) {
		gameLocal.mpGame.AddChatLine( "%s", common->GetLocalizedString( label ) );
	}
}

static constexpr int duelBytes = 11;

void jkxMultiplayerPlayer::WriteDuelMP( idBitMsg &msg ) const {
	msg.WriteByte( spawnArgs.GetInt( "privateDuelOpponent" ) );
	msg.WriteByte( spawnArgs.GetInt( "privateDuelChallenge" ) );
	msg.WriteLong( spawnArgs.GetInt( "privateDuelUntil" ) );
	msg.WriteLong( spawnArgs.GetInt( "privateDuelGestureUntil" ) );
	msg.WriteByte( spawnArgs.GetInt( "privateDuelResult" ) );
}

bool jkxMultiplayerPlayer::WriteInitialDuelMP( idBitMsg &msg ) const {
	if ( !spawnArgs.GetInt( "privateDuelOpponent" ) && !spawnArgs.GetInt( "privateDuelChallenge" ) ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_PRIVATE_DUEL );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( duelBytes, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	WriteDuelMP( msg );
	return true;
}

void jkxMultiplayerPlayer::SendPrivateDuelMP( ) const {
	byte	 data[ duelBytes ];
	idBitMsg msg;
	msg.Init( data, sizeof( data ) );
	msg.BeginWriting( );
	WriteDuelMP( msg );
	ServerSendInstanceEvent( EVENT_PRIVATE_DUEL, &msg, false, -1 );
	PresentDuelMP( );
}

#include "../jk2mp/ForceRegen.h"
#include "../jk3mp/ForceRegen.h"
#include "Pose.inl"

void jkxMultiplayerPlayer::JumpCueMP( int commandTime ) {
	// Movement remains predicted. A voice cannot be taken back after a
	// denied launch, so remote clients wait for the accepted command.
	if ( !gameLocal.isServer || !gameLocal.isNewFrame || !acceptedJumps.Accept( gameLocal.time, commandTime ) ) {
		return;
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_JUMP_ACCEPT slot=%d life=%d tick=%d command=%d\n", entityNumber, predicted.life,
						  gameLocal.time, commandTime );
	}
	if ( jkx::JumpVoiceMP( GetGameTitle( ) == jkx::GAME_JK3, cg_jumpSounds.GetBool( ) ) ) {
		StartSound( "snd_jump", SND_CHANNEL_VOICE, 0, false, NULL );
	}
}

bool jkxMultiplayerPlayer::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_SHIELD_HIT ) {
		if ( gameLocal.isClient && msg.GetRemainingReadBits( ) == 48 && msg.ReadLong( ) == predicted.life ) {
			const int index = msg.ReadByte( );
			ReceiveShieldHitMP( index, msg.ReadByte( ) );
		}
		return true;
	}
	if ( event == EVENT_SCRIPT_ANIMATION ) {
		if ( gameLocal.isClient && GetGameTitle( ) == jkx::GAME_JK3 &&
			 msg.GetRemainingReadBits( ) == 8 * scriptAnimationBytes ) {
			jkx::scriptPoseJK3MP_t next = { };
			next.life					= msg.ReadLong( );
			for ( jkx::scriptChannelJK3MP_t &channel : next.channels ) {
				channel.animation = msg.ReadLong( );
				channel.start	  = msg.ReadLong( );
				channel.end		  = msg.ReadLong( );
			}
			if ( !msg.IsReadOverflowed( ) && next.Accept( predicted.life, scriptPose.life, time ) ) {
				scriptPose = next;
			}
		}
		return true;
	}
	if ( event == EVENT_GRAPPLE ) {
		if ( gameLocal.isClient && GetGameTitle( ) == jkx::GAME_JK3 && msg.GetRemainingReadBits( ) == 104 ) {
			const int life	= msg.ReadLong( );
			const int start = msg.ReadLong( );
			const int end	= msg.ReadLong( );
			const int pose	= msg.ReadByte( );
			if ( !msg.IsReadOverflowed( ) && life >= predicted.life && life >= grappleLife && start >= 0 &&
				 end >= start && end - start <= 30000 && pose < grappleClipCountMP &&
				 ( life > grappleLife || predictedKickMP || start >= grappleStart ) ) {
				predictedKickMP = false;
				grappleLife		= life;
				grappleStart	= start;
				grappleUntil	= end;
				grapplePose		= pose;
			}
		}
		return true;
	}
	if ( event == EVENT_PRIVATE_DUEL ) {
		if ( !msg.IsReadOverflowed( ) && msg.GetRemainingReadBits( ) == duelBytes * 8 ) {
			const int previous = spawnArgs.GetInt( "privateDuelOpponent" );
			const int until	   = spawnArgs.GetInt( "privateDuelUntil" );
			spawnArgs.SetInt( "privateDuelOpponent", msg.ReadByte( ) );
			spawnArgs.SetInt( "privateDuelChallenge", msg.ReadByte( ) );
			spawnArgs.SetInt( "privateDuelUntil", msg.ReadLong( ) );
			spawnArgs.SetInt( "privateDuelGestureUntil", msg.ReadLong( ) );
			spawnArgs.SetInt( "privateDuelResult", msg.ReadByte( ) );
			// EV_PRIVATE_DUEL 2 is a transition. A join snapshot already
			// in the fight must not restart the announcement.
			if ( jkx::DuelStartNoticeMP( previous, spawnArgs.GetInt( "privateDuelOpponent" ), until,
										 spawnArgs.GetInt( "privateDuelUntil" ) ) ) {
				BeginDuelNoticeMP( *this );
			}
			PresentDuelMP( );
		}
		return true;
	}
	if ( event == EVENT_ITEM_FAILURE ) {
		if ( gameLocal.isClient && IsLocalClient( ) && health > 0 && !spectating && msg.GetRemainingReadBits( ) == 40 &&
			 msg.ReadLong( ) == predicted.life ) {
			const int reason = msg.ReadByte( );
			if ( reason < 4 && itemFailureEvent.Admit( predicted.life, predicted.life, time, reason ) ) {
				ItemFailureMP( static_cast<jkx::itemFailureMP_t>( reason ) );
			}
		}
		return true;
	}
	if ( event == EVENT_AMMO_TIMER ) {
		if ( gameLocal.isClient && IsLocalClient( ) && GetGameTitle( ) == jkx::GAME_JK3 &&
			 msg.GetRemainingReadBits( ) == 32 ) {
			const int life = msg.ReadLong( );
			if ( life > 0 && life >= predicted.life && life >= ammoTimerLife && time >= 0 &&
				 time <= idMath::INT_MAX - jkx::TOSS_DEBOUNCE_TIME ) {
				const int deadline = time + jkx::TOSS_DEBOUNCE_TIME;
				if ( deadline > gameLocal.time && ( life != ammoTimerLife || deadline > tossableItemDebounce ) ) {
					ammoTimerLife		 = life;
					tossableItemDebounce = deadline;
				}
			}
		}
		return true;
	}
	if ( event == EVENT_TEAM_POWER ) {
		ReceiveTeamPowerMP( msg );
		return true;
	}
	if ( event == EVENT_ENHANCEMENT ) {
		ReceiveEnhancementMP( msg, time );
		return true;
	}
	if ( event == EVENT_DRAIN ) {
		ReceiveDrainMP( msg, time );
		return true;
	}
	if ( event == EVENT_EQUIPMENT ) {
		ReceiveEquipmentMP( msg, time );
		return true;
	}
	if ( event == EVENT_HAZARD ) {
		if ( msg.GetRemainingReadBits( ) == 72 ) {
			const int life	= msg.ReadLong( );
			const int state = msg.ReadByte( );
			const int value = msg.ReadLong( );
			if ( life >= predicted.life && life > 0 ) {
				if ( state == HAZARD_FALL && fallEvent.Admit( predicted.life, life, time, value ) ) {
					fallTime   = value;
					fallLife   = life;
					fallOrigin = jkx::OutcastActorOrigin( *this );
				} else if ( state == HAZARD_SPACE && GetGameTitle( ) == jkx::GAME_JK3 &&
							spaceEvent.Admit( predicted.life, life, time, value ) ) {
					spaceLife	= life;
					spaceVolume = NULL;
					if ( value ) {
						spaceVolume.SetSpawnId( value );
					}
				}
			}
		}
		return true;
	}
	if ( event == EVENT_BUTTON_HOLD || event == EVENT_REPAIR_HOLD ) {
		if ( GetGameTitle( ) == jkx::GAME_JK3 && msg.GetRemainingReadBits( ) == 48 ) {
			const int life = msg.ReadLong( );
			jkx::buttonHoldJK3MP_t &hold = event == EVENT_BUTTON_HOLD ? buttonHold : repairHold;
			hold.Receive( predicted.life, life, time, msg.ReadShort( ) );
		}
		return true;
	}
	if ( event == EVENT_SNAPSHOT_RATE_DELAY ) {
		if ( gameLocal.isClient && gameLocal.GetLocalPlayer( ) == this && msg.GetRemainingReadBits( ) == 32 ) {
			jkx::LagometerMP( ).Delayed( msg.ReadLong( ) );
		}
		return true;
	}
	if ( event == EVENT_VIEW_ATTACKER ) {
		if ( gameLocal.isClient && gameLocal.GetLocalPlayer( ) == this && msg.GetRemainingReadBits( ) == 64 ) {
			attackerViewMP = msg.ReadLong( );
			attackerIdMP   = msg.ReadLong( );
		}
		return true;
	}
	if ( event == EVENT_VIEW_DAMAGE ) {
		const idPlayer *viewer = gameLocal.GetLocalPlayer( );
		if ( gameLocal.isClient && msg.GetRemainingReadBits( ) == 96 && msg.ReadLong( ) == predicted.life &&
			 ( viewer == this || ( viewer && viewer->spectating && viewer->spectator == entityNumber ) ) ) {
			const int remaining = msg.ReadLong( );
			const int count		= msg.ReadByte( );
			const int type		= msg.ReadByte( );
			const int yaw		= msg.ReadByte( );
			const int pitch		= msg.ReadByte( );
			if ( remaining > 0 && count > 0 && type <= 2 ) {
				playerView.DamageFeedback( count, remaining, type, yaw, pitch, time );
			}
		}
		return true;
	}
	if ( event == EVENT_PAIN_MP ) {
		if ( msg.GetRemainingReadBits( ) == 40 && msg.ReadLong( ) == predicted.life && !UsesLocalPainMP( ) &&
			 painEvent.Changed( time ) ) {
			PainEventMP( msg.ReadByte( ) );
		}
		return true;
	}
	if ( event == EVENT_ARM_INJURY ) {
		if ( GetGameTitle( ) == jkx::GAME_JK3 && msg.GetRemainingReadBits( ) == 72 ) {
			const int life	= msg.ReadLong( );
			const int limbs = msg.ReadByte( );
			const int start = msg.ReadLong( );
			armInjury.Receive( predicted.life, life, limbs, start, time );
		}
		return true;
	}
	if ( event == EVENT_LOOK_TARGET ) {
		if ( GetGameTitle( ) == jkx::GAME_JK3 && msg.GetRemainingReadBits( ) == 96 ) {
			// This can precede either actor's first snapshot. Resolve only
			// once both lifetimes and the target's slot generation match.
			const int life		 = msg.ReadLong( );
			const int spawn		 = msg.ReadLong( );
			const int targetLife = msg.ReadLong( );
			if ( life >= predicted.life && life >= lookTarget.life ) {
				lookTarget = { life, spawn, targetLife };
			}
		}
		return true;
	}
	if ( event == EVENT_LOAD_DEFERRED ) {
		if ( msg.GetRemainingReadBits( ) == 0 ) {
			LoadDeferredPlayers( );
		}
		return true;
	}
	if ( event == EVENT_SPEED_JUMP ) {
		if ( GetGameTitle( ) == jkx::GAME_JK2 && msg.GetRemainingReadBits( ) == 72 ) {
			const int			  life	= msg.ReadLong( );
			const int			  start = msg.ReadLong( );
			const jkx::jumpMove_t move	= static_cast<jkx::jumpMove_t>( msg.ReadByte( ) );
			if ( start >= 0 && start <= time && move > jkx::jumpMove_t::None && move <= jkx::jumpMove_t::RollRight &&
				 speedJump.Admit( previousSpeedJump, predicted.life, life, start, move ) ) {
				if ( d_predictionLog.GetBool( ) ) {
					gameLocal.Printf( "JKX_SPEED_JUMP slot=%d life=%d start=%d request=%s\n", entityNumber, life, start,
									  jkx::JumpClip( move ) );
				}
			}
		}
		return true;
	}
	if ( event == EVENT_IDLE_POSE ) {
		const int bits = msg.GetRemainingReadBits( );
		if ( GetGameTitle( ) == jkx::GAME_JK3 && ( bits == 40 || bits == 72 ) ) {
			const int life = msg.ReadLong( );
			const int pose = msg.ReadByte( );
			if ( bits == 72 ) {
				idlePose.Initial( predicted.life, life, pose, time, msg.ReadLong( ) );
			} else {
				idlePose.Queue( predicted.life, life, pose, time );
			}
		}
		return true;
	}
	if ( event == EVENT_DISINTEGRATE ) {
		if ( msg.GetRemainingReadBits( ) == 128 && gameLocal.isClient ) {
			const int life = msg.ReadLong( );
			if ( life >= predicted.life && life > impactLife ) {
				impactLife = life;
				for ( int i = 0; i < 3; ++i ) {
					impactPoint[ i ] = msg.ReadFloat( );
				}
			}
		}
		return true;
	}
	if ( event == EVENT_BODY_DIE ) {
		if ( msg.GetRemainingReadBits( ) == 64 ) {
			const int life	= msg.ReadLong( );
			const int began = msg.ReadLong( );
			if ( life >= predicted.life && life > disintegratedLife && began <= time ) {
				disintegratedLife = life;
				disintegratedTime = began;
			}
		}
		return true;
	}
	if ( event == EVENT_INITIAL_LIMB_JK2 ) {
		const int bits = msg.GetRemainingReadBits( );
		if ( GetGameTitle( ) != jkx::GAME_JK2 || !jkx::LimbInitialSizeJK2MP( bits, jkx::limbFlight_t::initialBytes ) ) {
			return true;
		}
		const int		  life	 = msg.ReadLong( );
		const int		  region = msg.ReadByte( );
		jkx::limbFlight_t flight;
		if ( !flight.ReadInitialJK2( msg, time ) ) {
			return true;
		}
		// Validate before consuming this life. A reliable event can arrive
		// before the snapshot that makes the victim dead on this client.
		if ( limbEvent.Queue( predicted.life, life, region ) ) {
			initialLimb	  = true;
			initialFlight = flight;
			limbPoint	  = flight.worldOrigin;
			limbVelocity  = flight.worldVelocity;
			PresentLimbMP( );
		}
		return true;
	}
	if ( event == EVENT_SEVER_LIMB ) {
		if ( msg.GetRemainingReadBits( ) == limbMessageSize * 8 ) {
			const int life = msg.ReadLong( );
			if ( limbEvent.Queue( predicted.life, life, msg.ReadByte( ) ) ) {
				initialLimb = false;
				for ( int i = 0; i < 3; ++i ) {
					limbPoint[ i ]	  = msg.ReadFloat( );
					limbVelocity[ i ] = msg.ReadFloat( );
				}
				PresentLimbMP( );
			}
		}
		return true;
	}
	if ( event == EVENT_INITIAL_DEATH_POSE ) {
		if ( msg.GetRemainingReadBits( ) == 72 ) {
			const int life = msg.ReadLong( );
			const int pose = msg.ReadByte( );
			deathPose.Initial( predicted.life, life, pose, time, msg.ReadLong( ) );
			PresentDeathPose( );
		}
		return true;
	}
	if ( event == EVENT_DEATH_POSE ) {
		if ( msg.GetRemainingReadBits( ) == 40 ) {
			const int life = msg.ReadLong( );
			deathPose.Queue( predicted.life, life, msg.ReadByte( ), time );
			PresentDeathPose( );
		}
		return true;
	}
	if ( event == EVENT_SENTRY_EXPLOSION ) {
		if ( msg.GetRemainingReadBits( ) == 128 ) {
			const int spawnId = msg.ReadLong( );
			idVec3	  origin;
			for ( int i = 0; i < 3; ++i ) {
				origin[ i ] = msg.ReadFloat( );
			}
			SentryExplosion( spawnId, origin );
		}
		return true;
	}
	if ( event != EVENT_SABER_CLASH && event != EVENT_SABER_HIT ) {
		return idPlayer::ClientReceiveEvent( event, time, msg );
	}
	const bool clash = event == EVENT_SABER_CLASH;
	if ( msg.GetRemainingReadBits( ) != ( clash ? 128 : 304 ) ) {
		return true;
	}
	saberFeedback_t hit = { };
	hit.time			= time;
	hit.life			= msg.ReadLong( );
	hit.victimSpawn		= clash ? 0 : msg.ReadLong( );
	hit.sequence		= clash ? 0 : msg.ReadLong( );
	hit.normal.Set( 0, 1, 0 );
	for ( int i = 0; i < 3; ++i ) {
		hit.point[ i ] = msg.ReadFloat( );
		if ( !clash ) {
			hit.normal[ i ] = msg.ReadFloat( );
		}
	}
	hit.tier  = clash ? -1 : msg.ReadByte( );
	hit.flare = !clash && msg.ReadByte( ) != 0;
	if ( !msg.IsReadOverflowed( ) && ( hit.tier <= 3 || hit.tier == 16 ) ) {
		QueueSaberFeedbackMP( hit );
	}
	return true;
}

void jkxMultiplayerPlayer::WriteToSnapshot( idBitMsgDelta &msg ) const {
	idPlayer::WriteToSnapshot( msg );
	const bool siege	  = jkx::SiegeJK3MP( );
	const int  siegeOwner = siege ? jkx::ActiveSiegeOwnerJK3MP( *this ) : 0;
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		if ( gameLocal.gameType == GAME_DUEL ) {
			msg.WriteBits( duelLosses, ASYNC_PLAYER_WINS_BITS );
			if ( rvDuelGameState::PowerDuel( ) ) {
				msg.WriteBits( spawnArgs.GetInt( "maxhealth", "100" ), 10 );
				const rvDuelGameState *duel = static_cast<const rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
				msg.WriteBits( int( duel->GetDuelTeam( entityNumber ) ), 2 );
			}
		}
		WriteForceLoadoutJK3( spawnArgs, msg,
							  jkx::SiegeAlignmentBitJK3MP( siegeOwner, spawnArgs.GetInt( "force_side" ),
														   siegeOwner && ForceLimitedJK3MP( ) ) );
		msg.WriteBits( spawnArgs.GetInt( "mp_sabers", "1" ), 14 );
		msg.WriteBits( jkx::SecondBladeActive( spawnArgs ), 1 );
	}
	if ( jkx::HolocronMP( ) ) {
		msg.WriteBits( holocronBits, jkx::forceLoadout_t::Count );
		msg.WriteBits( acquiredHolocron + 1, 5 );
	} else if ( jkx::JediMasterMP( ) ) {
		msg.WriteBits( isJediMaster, 1 );
	}
	predicted.Write( msg );
	msg.WriteLong( saberIdleWound );
	msg.WriteLong( saberAttackWound );
	msg.WriteLong( saberBlockTime );
	msg.WriteLong( guardTime );
	if ( guardTime ) {
		msg.WriteBits( guardMove, 8 );
	}
	msg.WriteLong( gameLocal.time );
	// A repeated command advances the server clock without acknowledging new fire input.
	msg.WriteLong( gameLocal.time - usercmd.duplicateCount * common->GetUserCmdMSec( ) );
	int amounts[ reserveCount ];
	for ( int i = 0; i < reserveCount; ++i ) {
		amounts[ i ] = spawnArgs.GetInt( reserves[ i ] );
	}
	if ( siege ) {
		jkx::PackSiegeReservesJK3MP( amounts, siegeOwner, spawnArgs.GetBool( "siege_double_ammo" ) );
	}
	for ( int amount : amounts ) {
		msg.WriteBits( amount, 9 );
	}
	msg.WriteBits( GetCurrentWeapon( ) + 1, 6 );
	msg.WriteLong( weapon ? weapon->GetNextAttackTime( ) : 0 );
	msg.WriteBits( jkxDeployedCharge::HasDetPacks( this, "weapon_detpack" ), 1 );
	if ( jkxWeapon::ReplicatesShot( GetCurrentWeapon( ) ) ) {
		const jkxWeapon *gun =
			weapon && weapon->IsType( jkxWeapon::Type ) ? static_cast<const jkxWeapon *>( weapon ) : NULL;
		// A dry switch also writes nextAttackTime but must never emit a shot.
		msg.WriteBits( gun && gun->ShotCooldown( ), 1 );
		msg.WriteBits( gun && gun->AlternateShot( ), 1 );
	}
	if ( GetCurrentWeapon( ) == 12 && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		msg.WriteBits( weapon && weapon->IsType( jkxWeaponMelee::Type )
						   ? static_cast<const jkxWeaponMelee *>( weapon )->ActivePunch( )
						   : 0,
					   2 );
	}
	msg.WriteLong( NetworkChargeStart( weapon ) );
	msg.WriteLong( weaponChargeSubtractTime );
	msg.WriteBits( spawnArgs.GetBool( "saber_active", "1" ), 1 );
	const bool held = weapon && weapon->IsType( jkxWeaponSaber::Type );
	msg.WriteBits( held, 1 );
	if ( held ) {
		static_cast<jkxWeaponSaber *>( weapon )->WriteHeldMove( msg );
	}
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		int		   contents;
		const bool assigned = spawnArgs.GetInt( "script_contents", "0", contents );
		msg.WriteBits( jkx::ScriptHullJK3MP( assigned, contents, CONTENTS_BODY, spawnArgs.GetBool( "script_hidden" ) ),
					   3 );
	}
	for ( const jkx::jumpTakeoffMP_t &event : acceptedJumps.events ) {
		msg.WriteLong( event.tick );
		msg.WriteLong( event.command );
	}
}

void jkxMultiplayerPlayer::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	// The SDK may restore a new model before we read the JKX life marker.
	const jkx::bodyOwnerRag_t outgoing = OutgoingRagJK3MP( );
	if ( outgoing.life ) {
		// ReadFromSnapshot can destroy the old rig. Only commit the sample
		// on transition, so a later death cannot change the prior copy.
		visualDeath->Capture( pendingFigure );
	}
	const bool wasSpectating  = spectating;
	triggerPrediction		 = { };
	const bool previousMaster = isJediMaster;
	const int previousHealth = health;
	const int previousView	 = spectator;
	idPlayer::ReadFromSnapshot( msg );
	const int life = predicted.life;
	const int previousShock = predicted.electrifyTime;
	const int previousSequence = predicted.impulseSequence;
	int		  alignment		   = 0;
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		duelLosses = gameLocal.gameType == GAME_DUEL ? msg.ReadBits( ASYNC_PLAYER_WINS_BITS ) : 0;
		if ( rvDuelGameState::PowerDuel( ) ) {
			inventory.maxHealth = idMath::ClampInt( 1, 999, msg.ReadBits( 10 ) );
			spawnArgs.SetInt( "maxhealth", inventory.maxHealth );
			replicatedDuelTeam = static_cast<jkx::duelTeam_t>( msg.ReadBits( 2 ) );
		}
		alignment = ReadForceLoadoutJK3( *this, msg );
		jkx::ReadSabersJK3MP( *this, msg );
	}
	const int previousHolocrons = holocronBits;
	if ( jkx::HolocronMP( ) ) {
		holocronBits	 = msg.ReadBits( jkx::forceLoadout_t::Count );
		acquiredHolocron = msg.ReadBits( 5 ) - 1;
	} else if ( jkx::JediMasterMP( ) ) {
		isJediMaster = msg.ReadBits( 1 ) != 0;
	}
	predicted.Read( msg );
	const bool newLife = life != predicted.life;
	if ( newLife || ( !wasSpectating && spectating ) ) {
		hacking		= { };
		outgoingRag = outgoing;
		if ( outgoing.life ) {
			outgoingFigure.Swap( pendingFigure );
		}
	}
	const bool viewChanged = spectator != previousView;
	// Only confirmed ownership edges produce a cue. Rejoining, changing
	// spectator target and replaying commands must not replay the stinger.
	if ( !newLife && !viewChanged && gameLocal.isClient && !spectating && previousMaster != isJediMaster &&
		 ( isJediMaster ? health > 0 : previousHealth > 0 && health <= 0 ) ) {
		MasterCueMP( isJediMaster );
	}
	if ( newLife || viewChanged ) {
		// CG_TransitionPlayerState rebases the old sample on a follow cut.
		// A snapshot can skip death, so the native respawn alone is insufficient.
		ResetPresentationViewState( );
		classicSelector = { };
		if ( newLife && !spectating ) {
			classicSelector.spawnWeaponTime = gameLocal.time + WEAPON_SWITCH_DELAY;
		}
	}
	const bool compareSounds =
		UsesLocalPainMP( ) && localSounds.Transition( team, PlayingForLocalSoundsMP( *this ), newLife || viewChanged );
	// Userinfo can arrive before or after this life transition. Predict
	// from current settings until its authoritative ranks arrive.
	if ( life != predicted.life && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP && gameLocal.world &&
		 !gameLocal.world->spawnArgs.GetBool( "predictionArsenal" ) ) {
		const idDict *info = GetUserInfo( );
		if ( !info || !RestoreForceLoadoutJK2( *info ) ) {
			InitForcePowersMP( *this, false );
		}
	}
	if ( jkx::HolocronMP( ) || jkx::JediMasterMP( ) ) {
		ApplySpecialForceMP( );
		if ( life != predicted.life || ( holocronBits & ~previousHolocrons ) ) {
			SelectHolocronMP( acquiredHolocron );
		}
	}
	RestoreEquipmentMP( );
	if ( life != predicted.life ) {
		lastClashTime	 = -1;
		saberHitSequence = 0;
		saberVictimSpawn = 0;
		// A snapshot can skip the entire death between two living players.
		ResetWeaponSwitch( );
		ClearForceGlow( );
		trickFade.time		   = 0;
		wasHidden			   = false;
		forceButtonNeedRelease = false;
		RestoreClientModelMP( *this );
		if ( !IsLocalClient( ) && weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			static_cast<jkxWeaponSaber *>( weapon )->ClearRemotePresentation( );
		}
		renderEntity.shaderParms[ SHADERPARM_ALPHA ] = 1.0f;
		painEvent = { };
	} else if ( compareSounds && previousHealth - health > 3 ) {
		PainEventMP( health );
	}
	if ( life != predicted.life || spectating || health > 0 ) {
		respawnItemHeld = false;
	}
	if ( life != predicted.life || health <= 0 || spectating ) {
		directionHistory = jkx::movementDirHistory_t( );
		weaponHand		 = { };
		itemHeld			   = false;
		itemAwaitRelease	   = true;
		itemTap				   = false;
		itemPressFrame		   = -1;
		forceButtonNeedRelease = false;
	} else if ( IsLocalClient( ) ) {
		// ClientPrediction increments framenum before the first replayed move.
		// Restore the latch leaving the last acknowledged move, never the one
		// from the speculative end of the command stream.
		const rollGait_t &ack  = rollGaits[ gameLocal.framenum % 256 ];
		forceButtonNeedRelease = OwnsCommandMP( ack, gameLocal.framenum ) && ack.needRelease;
		weaponHand.Reconcile( predicted.impulseSequence, predicted.handUntil, WeaponHandActive( ), gameLocal.framenum );
	}
	const int direction = directionHistory.Restore( gameLocal.framenum );
	if ( direction != spawnArgs.GetInt( "movementDir" ) ) {
		spawnArgs.SetInt( "movementDir", direction );
	}
	// Replay will re-admit unacknowledged input. The reliable marker is
	// independent of this guess and can arrive before its snapshot.
	localSpeedJump = jkx::speedJumpJK2MP_t( );
	if ( life != predicted.life || health <= 0 || spectating || predicted.rejected.jump ) {
		stepMotion = NULL;
		jumpPose = jkx::jumpPoseMP_t( );
	}
	if ( life != predicted.life || health <= 0 || spectating || ( IsLocalClient( ) && predicted.rejected.attack ) ) {
		ClearBodyShot( spawnArgs );
		weaponLanding = { };
	}
	if ( d_predictionLog.GetBool( ) && life != predicted.life ) {
		idStr levels;
		for ( const char *key : forceKeysMP ) {
			levels += char( '0' + spawnArgs.GetInt( key ) );
		}
		gameLocal.Printf( "JKX_LOADOUT_ACK slot=%d side=%d powers=%s\n", entityNumber, spawnArgs.GetInt( "force_side" ),
						  levels.c_str( ) );
	}
	if ( d_predictionLog.GetBool( ) && predicted.impulseSequence != previousSequence ) {
		gameLocal.Printf( "JKX_ITEM_ACK slot=%d life=%d seq=%d medpac=%d hp=%d binoculars=%d active=%d\n", entityNumber,
						  predicted.life, predicted.impulseSequence, int( predicted.medpac ), health,
						  int( predicted.binoculars ), int( predicted.usingBinoculars ) );
		gameLocal.Printf( "JKX_HOLDABLE_ACK slot=%d seq=%d sentry=%d deployed=%d\n", entityNumber,
						  predicted.impulseSequence, int( predicted.sentry ), int( predicted.sentryDeployed ) );
	}
	if ( d_predictionLog.GetBool( ) && ( predicted.rejected.jump || predicted.rejected.attack ) ) {
		gameLocal.Printf( "JKX_VETO slot=%d life=%d frame=%d jump=%d attack=%d\n", entityNumber, predicted.life,
						  gameLocal.framenum, predicted.rejected.jump, predicted.rejected.attack );
	}
	snapshotIdleWound		= msg.ReadLong( );
	snapshotAttackWound		= msg.ReadLong( );
	snapshotBlockTime		= msg.ReadLong( );
	const int previousGuard = guardTime;
	guardTime				= msg.ReadLong( );
	guardMove				= guardTime ? msg.ReadBits( 8 ) : 0;
	const int snapshotTime = msg.ReadLong( );
	RestoreDrainMP( snapshotTime );
	RestoreEnhancementMP( snapshotTime );
	if ( pfl.dead && health <= 0 ) {
		PresentDeathPose( );
		PresentLimbMP( );
	}
	if ( d_predictionLog.GetBool( ) && !IsLocalClient( ) && cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		const idVec3 &position = GetPhysics( )->GetOrigin( );
		const idVec3 &velocity = GetPhysics( )->GetLinearVelocity( );
		gameLocal.Printf(
			"JKX_REMOTE_MOTION slot=%d life=%d snapshot=%d present=%d x=%.2f y=%.2f vx=%.2f vy=%.2f yaw=%.1f\n",
			entityNumber, predicted.life, snapshotTime, Max( gameLocal.time, gameLocal.realClientTime ), position.x,
			position.y, velocity.x, velocity.y, viewAngles.yaw );
	}
	// Anchor each server extension once, even for the local victim replaying commands.
	if ( life != predicted.life || predicted.electrifyTime != previousShock ) {
		if ( predicted.electrifyTime > snapshotTime ) {
			shockDeadline = gameLocal.realClientTime + ( predicted.electrifyTime - snapshotTime );
		} else if ( shockDeadline ) {
			shockDeadline = gameLocal.time;
		}
	}
	if ( life != predicted.life || health <= 0 || spectating || !IsLocalClient( ) ) {
		spawnArgs.SetBool( "binoculars_active", false );
		pendingTraces.Clear( );
		replayTime = -1;
	}
	// Raven CG_PredictPlayerState skips commands already covered by the snapshot.
	// Apply the same cutoff to blade samples or a confirmed hit can recoil twice.
	while ( pendingTraces.Num( ) && pendingTraces[ 0 ].time <= snapshotTime ) {
		pendingTraces.RemoveIndex( 0 );
	}
	ReplaySaberWounds( );
	gestureSnapshotTime		= snapshotTime;
	gestureReceivedTime		= gameLocal.realClientTime;
	processedCommandTime   = msg.ReadLong( );
	const bool resetRecoil	= life != predicted.life || health <= 0 || spectating || !IsLocalClient( );
	viewRecoil.Reconcile( processedCommandTime, resetRecoil, predicted.rejected.attack );
	if ( resetRecoil || concussionCommand <= snapshotTime ) {
		concussionCommand = -1;
	}
	// The native snapshot restores weapon bits before command replay.
	// A repeated touch without a new snapshot cannot refill a fired round.
	for ( int i = 0; i < pickupContacts.Num( ); ++i ) {
		pickupContacts[ i ].state.weaponApplied = false;
	}
	if ( life != predicted.life || snapshotTime >= predictedTurnTime ) {
		predictedTurnTime = 0;
	}
	if ( life != predicted.life ) {
		ClearShieldHitMP( );
		ClearSpeedTrail( );
		ClearGearMP( );
		ClearSoundTrackersMP( *this );
		if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
			jkx::ClearScriptAnimationJK3MP( spawnArgs );
		}
		ClearLightning( );
		inventory.ammoPredictTime = 0;
		bladeCommandTime		  = 0;
		bladeImpulseSequence	  = 0;
		loggedSaberStyle		  = 0;
	}
	int amounts[ reserveCount ];
	for ( int &amount : amounts ) {
		amount = msg.ReadBits( 9 );
	}
	// A predicted pickup defers reserve changes only. The accepted class
	// and its stance belong to this snapshot even for an unacknowledged shot.
	snapshotForceLimit = false;
	if ( jkx::SiegeJK3MP( ) ) {
		bool	  doubled = false;
		const int owner	  = jkx::UnpackSiegeReservesJK3MP( amounts, doubled );
		if ( predicted.life != life || owner != jkx::ActiveSiegeOwnerJK3MP( *this ) ) {
			ResetSiegeStatsJK3MP( );
		}
		// Even a rejected class must not turn its forcelimit bit into
		// dark alignment. Class identity and the bit share one snapshot.
		jkx::RestoreSiegeOwnerJK3MP( *this, owner, doubled, owner ? 0 : alignment );
		snapshotForceLimit = jkx::SiegeForceLimitJK3MP( jkx::ActiveSiegeOwnerJK3MP( *this ), alignment );
	}
	if ( AcceptAmmoSnapshot( ) ) {
		for ( int i = 0; i < reserveCount; ++i ) {
			spawnArgs.SetInt( reserves[ i ], amounts[ i ] );
		}
	}
	const int slot	   = msg.ReadBits( 6 ) - 1;
	if ( jkx::SiegeJK3MP( ) ) {
		siegeSnapshotWeapon = slot;
	}
	// PM_BeginWeaponChange drops zoom. The weapon thread advances outside replay, so
	// an older snapshot for the outgoing weapon cannot reopen its optics.
	if ( IsLocalClient( ) && predicted.usingBinoculars && slot != GetCurrentWeapon( ) ) {
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_OPTICS_SWITCH slot=%d snapshotWeapon=%d localWeapon=%d\n", entityNumber, slot,
							  GetCurrentWeapon( ) );
		}
		predicted.usingBinoculars = false;
	}
	const int deadline = msg.ReadLong( );
	const bool planted	= msg.ReadBits( 1 ) != 0;
	if ( life != predicted.life ) {
		detPackCommandTime = 0;
	}
	const bool acceptDetPack = !IsLocalClient( ) || processedCommandTime >= detPackCommandTime;
	if ( acceptDetPack ) {
		hasDetPackPlanted = planted;
	}
	const bool shotCooldown	 = jkxWeapon::ReplicatesShot( slot ) && msg.ReadBits( 1 ) != 0;
	const bool alternateShot = jkxWeapon::ReplicatesShot( slot ) && msg.ReadBits( 1 ) != 0;
	const int  punch = slot == 12 && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ? msg.ReadBits( 2 ) : 0;
	const int chargeStart = msg.ReadLong( );
	const int subtractTime = msg.ReadLong( );
	const bool active		= msg.ReadBits( 1 ) != 0;
	// The native weapon state thread runs only on new frames. A snapshot before ignition
	// cannot replay that event and must not extinguish the blade under the predicted cut.
	if ( !IsLocalClient( ) || health <= 0 || spectating ||
		 ( processedCommandTime >= bladeCommandTime && predicted.impulseSequence >= bladeImpulseSequence ) ) {
		spawnArgs.SetBool( "saber_active", active );
	} else if ( d_predictionLog.GetBool( ) && active != spawnArgs.GetBool( "saber_active", "1" ) ) {
		gameLocal.Printf( "JKX_BLADE_PENDING slot=%d command=%d predicted=%d received=%d\n", entityNumber,
						  processedCommandTime, bladeCommandTime, active );
	}
	snapshotSaberSpeed = { };
	if ( msg.ReadBits( 1 ) ) {
		jkxWeaponSaber *saber =
			weapon && weapon->IsType( jkxWeaponSaber::Type ) ? static_cast<jkxWeaponSaber *>( weapon ) : NULL;
		jkxWeaponSaber::ReadHeldMove( saber, msg, IsLocalClient( ) ? processedCommandTime : snapshotTime,
									  IsLocalClient( ) && predicted.rejected.attack );
		if ( slot != GetCurrentWeapon( ) || health <= 0 || spectating ) {
			snapshotSaberSpeed = { };
		}
		if ( saber && IsLocalClient( ) && life == predicted.life && guardTime > previousGuard &&
			 snapshotTime - guardTime < 500 && guardMove >= jkx::LS_PARRY_UP && guardMove <= jkx::LS_REFLECT_LL ) {
			saber->QueueNetworkGuard( static_cast<jkx::saberMoveName_t>( guardMove ), guardTime );
		}
		// The first unacknowledged tick needs the other end of its sweep.
		// Keep only the remote geometry, never an acknowledged contact.
		if ( saber && !IsLocalClient( ) && active && life == predicted.life && health > 0 && !spectating &&
			 gameLocal.time == snapshotTime && saber->HeldMoves( ).Committed( ) ) {
			SampleReplayBladesMP( );
		}
		if ( saber && !IsLocalClient( ) && d_predictionLog.GetBool( ) && saber->HeldMoves( ).Committed( ) ) {
			gameLocal.Printf( "JKX_REMOTE slot=%d move=%d end=%d style=%d clip=%s\n", entityNumber,
							  saber->HeldMoves( ).Current( ), saber->HeldMoves( ).EndTime( ), saber->MoveStyle( ),
							  GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
		}
	}
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		const int  hull	  = msg.ReadBits( 3 );
		const bool hidden = ( hull & 4 ) != 0;
		if ( hidden && !IsHidden( ) ) {
			Hide( );
		} else if ( !hidden && spawnArgs.GetBool( "script_hidden" ) && !spectating && health > 0 ) {
			Show( );
		}
		if ( hidden != spawnArgs.GetBool( "script_hidden" ) ) {
			spawnArgs.SetBool( "script_hidden", hidden );
		}
		// Remote actors also need the accepted mask before local traces.
		if ( hull & 3 ) {
			const int contents = jkx::ScriptContentsJK3MP( hull, CONTENTS_BODY, CONTENTS_CORPSE );
			spawnArgs.SetInt( "script_contents", contents );
			if ( jkx::UseScriptContents( gameLocal.GameVariant( ), true, noclip, spectating, health ) ) {
				GetPhysics( )->SetContents( contents );
			}
		} else {
			spawnArgs.Delete( "script_contents" );
		}
	}
	jkx::jumpHistoryMP_t history;
	for ( jkx::jumpTakeoffMP_t &event : history.events ) {
		event.tick	  = msg.ReadLong( );
		event.command = msg.ReadLong( );
	}
	if ( gameLocal.isClient && !msg.IsReadOverflowed( ) ) {
		const idPlayer *listener = gameLocal.GetLocalPlayer( );
		const bool audible = listener && listener->GetInstance( ) == GetInstance( ) && !fl.networkStale && !newLife &&
							 !viewChanged && health > 0 && !spectating && !pfl.dead &&
							 jkx::JumpVoiceMP( GetGameTitle( ) == jkx::GAME_JK3, cg_jumpSounds.GetBool( ) );
		const int  starts =
			jkx::SnapshotJumpMP( jumpListener, history, predicted.life, GetInstance( ), snapshotTime, audible );
		if ( starts && d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_JUMP_VOICE slot=%d life=%d snapshot=%d starts=%d\n", entityNumber, predicted.life,
							  snapshotTime, starts );
		}
		for ( int i = 0; i < starts; ++i ) {
			StartSound( "snd_jump", SND_CHANNEL_VOICE, 0, false, NULL );
		}
	}
	if ( !IsLocalClient( ) && weapon ) {
		const int remote =
			jkx::RemoteChargeMP( chargeStart, slot, GetCurrentWeapon( ), life == predicted.life, health, spectating );
		if ( weapon->IsType( jkxWeaponBryar::Type ) ) {
			static_cast<jkxWeaponBryar *>( weapon )->ReceiveCharge( remote );
		} else if ( weapon->IsType( jkxWeapon::Type ) ) {
			static_cast<jkxWeapon *>( weapon )->ReceiveCharge( remote );
		}
	}
	if ( weapon && GetCurrentWeapon( ) == slot && AcceptAmmoSnapshot( ) && ( slot != 11 || acceptDetPack ) ) {
		if ( d_predictionLog.GetBool( ) && IsLocalClient( ) && slot == 1 && deadline != weapon->GetNextAttackTime( ) ) {
			gameLocal.Printf( "JKX_DEADLINE frame=%d snapshot=%d command=%d predicted=%d from=%d to=%d\n",
							  gameLocal.framenum, snapshotTime, processedCommandTime, inventory.ammoPredictTime,
							  weapon->GetNextAttackTime( ), deadline );
		}
		weapon->nextAttackTime = deadline;
		if ( punch && deadline > snapshotTime && weapon->IsType( jkxWeaponMelee::Type ) ) {
			static_cast<jkxWeaponMelee *>( weapon )->ReceivePunch( punch, deadline );
		}
		if ( !IsLocalClient( ) && shotCooldown && deadline > snapshotTime && weapon->IsType( jkxWeapon::Type ) ) {
			static_cast<jkxWeapon *>( weapon )->ReceiveShot( deadline, alternateShot );
		}
		// Never resurrect a released trigger from a late snapshot. Only correct a live hold.
		if ( IsLocalClient( ) && life == predicted.life ) {
			if ( NetworkChargeStart( weapon ) <= processedCommandTime ) {
				weaponChargeSubtractTime = subtractTime;
			}
			if ( weapon->IsType( jkxWeapon::Type ) ) {
				static_cast<jkxWeapon *>( weapon )->ReconcileCharge( chargeStart, processedCommandTime );
			} else if ( weapon->IsType( jkxWeaponBryar::Type ) ) {
				static_cast<jkxWeaponBryar *>( weapon )->ReconcileCharge( chargeStart, processedCommandTime );
			}
		}
	}
	if ( life != predicted.life ) {
		genericCommand	   = { };
		nextGestureRequest = 0;
	}
	if ( life != predicted.life || localSequence < predicted.impulseSequence ) {
		localSequence = predicted.impulseSequence;
	}
}

bool jkxMultiplayerPlayer::ScopeZoom( usercmd_t &cmd, bool enabled, idInterpolate<float> &viewFov ) {
	if ( CurrentMountJK3MP( ) ) {
		return false;
	}
	jkx::disruptorScope_t &scope = predicted.scope;
	const bool			   switching = WeaponDropping( ) || WeaponRaising( );
	if ( !gameLocal.isClient || IsLocalClient( ) ) {
		if ( switching || GetCurrentWeapon( ) != GetIdealWeapon( ) || !weapon ||
			 !jkx::BinocularWeaponAllowed( weapon->IsType( jkxWeaponSaber::Type ),
										   gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) ||
			 health <= 0 || spectating || IsInVehicle( ) || jkx::KnockedDown( predicted.hand ) ) {
			predicted.usingBinoculars = false;
		}
	}
	const bool academy	 = GetGameTitle( ) == jkx::GAME_JK3;
	const bool disruptor = enabled && !switching && !predicted.usingBinoculars && !jkx::KnockedDown( predicted.hand ) &&
						   health > 0 && !spectating && weapon && weapon->spawnArgs.GetBool( "disruptor" );
	scopeSlow			 = jkx::DisruptorSlowMP( academy, disruptor && scope.active, scope.lockTime, gameLocal.time );
	if ( !gameLocal.isClient || IsLocalClient( ) ) {
		const bool active = scope.active;
		const bool locked = scope.locked;
		bool	   charging = disruptor && NetworkChargeStart( weapon ) >= 0;
		if ( gameLocal.isClient ) {
			scopeCharge_t &charge = scopeCharges[ gameLocal.framenum % 256 ];
			if ( gameLocal.isNewFrame ) {
				charge.life	 = predicted.life;
				charge.frame = charging ? gameLocal.framenum : -1;
				charge.arena = GetInstance( );
			} else {
				// Changing arenas can precede respawn. Never let a charge
				// from the previous arena suppress this command's movement.
				charging = disruptor && jkx::ForceCommandMatchesMP( gameLocal.framenum, predicted.life, GetInstance( ),
																	charge.frame, charge.life, charge.arena );
			}
		}
		const bool					  horizontal = cmd.forwardmove || cmd.rightmove;
		const jkx::disruptorCommand_t input =
			jkx::DisruptorCommandMP( academy, disruptor && active, charging, horizontal, cmd.upmove );
		const bool moving = horizontal || cmd.upmove > 0;
		if ( input.stop ) {
			cmd.forwardmove = 0;
			cmd.rightmove	= 0;
		}
		if ( input.clearUp ) {
			cmd.upmove = 0;
		}
		if ( charging && moving && ( !gameLocal.isClient || gameLocal.isNewFrame ) ) {
			if ( input.cancel && weapon->IsType( jkxWeapon::Type ) ) {
				// Academy cancels the scoped charge with another EV_WEAPON_CHARGE.
				jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Other );
				static_cast<jkxWeapon *>( weapon )->ReconcileCharge( -1, gameLocal.time );
				weapon->nextAttackTime = jkx::DisruptorRecoveryMP( gameLocal.time, gameLocal.GetMSec( ) );
				if ( gameLocal.isClient ) {
					inventory.ammoPredictTime = gameLocal.time;
				}
			}
			if ( d_predictionLog.GetBool( ) ) {
				gameLocal.Printf(
					"JKX_SCOPE_INPUT slot=%d frame=%d forward=%d right=%d up=%d cancel=%d slow=%d recovery=%d\n",
					entityNumber, gameLocal.framenum, int( cmd.forwardmove ), int( cmd.rightmove ), int( cmd.upmove ),
					input.cancel, scopeSlow,
					input.cancel ? weapon->GetNextAttackTime( ) - gameLocal.time + gameLocal.GetMSec( ) : 0 );
			}
		}
		scope.Update( gameLocal.time, disruptor, weapon && gameLocal.time >= weapon->GetNextAttackTime( ) && !charging,
					  ( cmd.buttons & BUTTON_ZOOM ) != 0, input.unzoom );
		if ( active != scope.active && health > 0 && !spectating ) {
			jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Other );
		}
		// PM_AdjustAttackStates still records EF_ALT_FIRING while raising.
		// Holding alt through a swap does not create a fresh zoom press.
		if ( switching && health > 0 && !spectating ) {
			scope.held = ( cmd.buttons & BUTTON_ZOOM ) != 0;
		}
		if ( d_predictionLog.GetBool( ) && ( active != scope.active || locked != scope.locked ) &&
			 ( !gameLocal.isClient || gameLocal.isNewFrame ) ) {
			gameLocal.Printf( "JKX_SCOPE slot=%d time=%d active=%d locked=%d\n", entityNumber, gameLocal.time,
							  scope.active, scope.locked );
		}
	}
	// Replay the decision on every command but change the native zoom GUI only on presentation frames.
	if ( gameLocal.isClient && !gameLocal.isNewFrame ) {
		return IsZoomed( );
	}
	if ( IsLocalClient( ) ) {
		PresentBinoculars( viewFov );
	}
	if ( IsLocalClient( ) && scope.active != IsZoomed( ) && weapon && weaponViewModel &&
		 weapon->spawnArgs.GetBool( "disruptor" ) && !weapon->GetZoomGui( ) ) {
		// Native zoom events supply their own sound only for weapons with a zoom GUI.
		weaponViewModel->StartSound( scope.active ? "snd_zoomin" : "snd_zoomout", SND_CHANNEL_ANY, 0, false, NULL );
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_SCOPE_FEEDBACK slot=%d life=%d frame=%d active=%d\n", entityNumber, predicted.life,
							  gameLocal.framenum, scope.active );
		}
	}
	spawnArgs.SetBool( "disruptor_zoom", scope.active );
	if ( scope.active ) {
		const int elapsed = ( scope.locked ? scope.stopTime : gameLocal.time ) - scope.lockTime + 50;
		spawnArgs.SetFloat( "optics_fov", idMath::ClampFloat( 3.0f, 50.0f, 50.0f - elapsed * 0.035f ) );
	}
	return scope.active;
}

bool jkxMultiplayerPlayer::HoldCharge( int start ) {
	if ( gameLocal.isClient && ( !IsLocalClient( ) || !gameLocal.isNewFrame ) ) {
		return true;
	}
	const bool				academy = GetGameTitle( ) == jkx::GAME_JK3;
	const jkx::chargeRule_t rule	= jkx::ChargeRule( jkx::ArenaWeapon( GetCurrentWeapon( ), academy ), academy );
	const int				ammo = weapon->AmmoAvailable( );
	int						cost;
	if ( !rule.Hold( gameLocal.time, start, ammo, weaponChargeSubtractTime, cost ) ) {
		return false;
	}
	if ( cost > 0 ) {
		int			maximum;
		const char *reserve = weapon->ReserveKey( maximum );
		if ( reserve ) {
			spawnArgs.SetInt( reserve, ammo - cost );
		} else {
			weapon->UseAmmo( cost );
		}
		if ( gameLocal.isClient ) {
			inventory.ammoPredictTime = gameLocal.time;
		}
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_DRAIN slot=%d weapon=%d time=%d cost=%d remaining=%d\n", entityNumber,
							  GetCurrentWeapon( ), gameLocal.time, cost, weapon->AmmoAvailable( ) );
		}
	}
	return true;
}

// PM_CheckJump requests HOLD, not HOLDLESS. Its legs timer includes
// the last pose interval, even once the rendered clip has stopped.
static int JumpMoveLengthMP( const idAnimator &animator, jkx::jumpMove_t move ) {
	const idDeclModelDef *model = animator.ModelDef( );
	const char			 *clip	= jkx::JumpClip( move );
	if ( !clip || !model ) {
		return 0;
	}
	return jkx::NominalAnimLength( animator, model->GetSpecificAnim( clip ) );
}

int jkxMultiplayerPlayer::JumpLegDuration( int nominal ) const {
	const bool accelerated =
		GetGameTitle( ) == jkx::GAME_JK2 &&
		( speedJump.Matches( predicted.life, predicted.jumpMoveTime, predicted.jumpMove ) ||
		  previousSpeedJump.Matches( predicted.life, predicted.jumpMoveTime, predicted.jumpMove ) ||
		  localSpeedJump.Matches( predicted.life, predicted.jumpMoveTime, predicted.jumpMove ) );
	return jkx::JumpLegHoldMP( nominal, accelerated );
}

bool jkxMultiplayerPlayer::KeepSpeedJumpTorso( const char *clip ) {
	// Speed only shortens the leg timer. Keep an existing full-body
	// torso through its original interval, never reacquire it from a shot.
	if ( GetGameTitle( ) != jkx::GAME_JK2 || jumpPose.legsOnly || jumpPose.move == jkx::jumpMove_t::None ||
		 jumpPose.move != predicted.jumpMove || jumpPose.start != predicted.jumpMoveTime ||
		 gameLocal.time < jumpPose.until || !clip || !jkx::JumpClip( jumpPose.move ) ||
		 idStr::Icmp( clip, jkx::JumpClip( jumpPose.move ) ) ) {
		return false;
	}
	const int nominal = JumpMoveLengthMP( animator, jumpPose.move );
	return JumpLegDuration( nominal ) < nominal && gameLocal.time - jumpPose.start < nominal;
}

static void WriteSpeedJump( idBitMsg &msg, const jkx::speedJumpJK2MP_t &jump ) {
	msg.WriteLong( jump.life );
	msg.WriteLong( jump.start );
	msg.WriteByte( static_cast<int>( jump.move ) );
}

bool jkxMultiplayerPlayer::WriteInitialSpeedJumpJK2( idBitMsg &msg ) {
	if ( GetGameTitle( ) != jkx::GAME_JK2 || health <= 0 || spectating ||
		 !speedJump.Matches( predicted.life, predicted.jumpMoveTime, predicted.jumpMove ) ||
		 gameLocal.time - speedJump.start >= JumpMoveLengthMP( animator, speedJump.move ) ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_SPEED_JUMP );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 9, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	WriteSpeedJump( msg, speedJump );
	return true;
}

void jkxMultiplayerPlayer::StartJumpMove( jkx::jumpMove_t move ) {
	predicted.jumpMove	   = move;
	predicted.jumpMoveTime = gameLocal.time;
	const bool weaponBusy  = weapon && ( !weapon->IsReady( ) || weapon->GetNextAttackTime( ) > gameLocal.time );
	predicted.jumpLegsOnly = jkx::JumpLegsOnlyMP( move, weaponBusy, predicted.handUntil > gameLocal.time );
	if ( GetGameTitle( ) == jkx::GAME_JK2 && move != jkx::jumpMove_t::None &&
		 jkx::SpeedActive( gameLocal.time, predicted.speedUntil ) ) {
		const jkx::speedJumpJK2MP_t admission{ predicted.life, predicted.jumpMoveTime, move };
		if ( gameLocal.isClient ) {
			localSpeedJump = admission;
		} else {
			speedJump = admission;
			byte	 buffer[ 9 ];
			idBitMsg msg;
			msg.Init( buffer, sizeof( buffer ) );
			msg.BeginWriting( );
			WriteSpeedJump( msg, speedJump );
			ServerSendInstanceEvent( EVENT_SPEED_JUMP, &msg, false, -1 );
		}
	}
	if ( gameLocal.isNewFrame && d_predictionLog.GetBool( ) && jkx::JumpClip( move ) ) {
		gameLocal.Printf( "JKX_AIR_HOLD slot=%d request=%s msec=%d\n", entityNumber, jkx::JumpClip( move ),
						  JumpLegDuration( JumpMoveLengthMP( *GetAnimator( ), move ) ) );
	}
}

bool jkxMultiplayerPlayer::DoSlowFall( ) {
	if ( predicted.jumpMove != jkx::jumpMove_t::WallRunLeft && predicted.jumpMove != jkx::jumpMove_t::WallRunRight ) {
		return false;
	}
	const int duration = JumpMoveLengthMP( *GetAnimator( ), predicted.jumpMove );
	return duration > 0 && JumpLegDuration( duration ) - ( gameLocal.time - predicted.jumpMoveTime ) > 500;
}

static bool SpecialJumpAttackMP( rvWeapon *weapon, bool academy ) {
	if ( !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ) {
		return false;
	}
	const jkx::saberMoveName_t move = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Current( );
	return academy ? jkx::SaberInSpecialJK3MP( move ) : move >= jkx::LS_A_BACKSTAB && move <= jkx::LS_A_FLIP_SLASH;
}

const char *jkxMultiplayerPlayer::JumpPose( int &start, bool &legsOnly ) {
	if ( health <= 0 || spectating || noclip || predicted.rejected.jump || jkx::KnockedDown( predicted.hand ) ||
		 legsAnim.Disabled( ) ) {
		jumpPose = jkx::jumpPoseMP_t( );
		return NULL;
	}
	if ( predicted.jetpack.active ) {
		jumpPose = jkx::jumpPoseMP_t( );
		start	 = predicted.jetpack.started;
		legsOnly = true;
		return jkx::JetpackPoseJK3MP( usercmd.forwardmove, usercmd.rightmove );
	}
	if ( jkx::InRollMP( predicted.jumpMove ) && gameLocal.time < spawnArgs.GetInt( "roll_until" ) ) {
		jumpPose	   = jkx::jumpPoseMP_t( );
		jumpPose.move  = predicted.jumpMove;
		jumpPose.start = predicted.jumpMoveTime;
		jumpPose.until = spawnArgs.GetInt( "roll_until" );
		start		   = jumpPose.start;
		legsOnly	   = false;
		if ( GetGameTitle( ) == jkx::GAME_JK3 && predicted.jumpLegsOnly ) {
			return jkx::RollGetupClipMP( jumpPose.move, true );
		}
		return jkx::JumpClip( jumpPose.move );
	}
	const idPhysics_Player &physics = *static_cast<idPhysics_Player *>( GetPlayerPhysics( ) );
	if ( physics.HasWalkableSupport( ) ) {
		if ( physics.GetGravity( ) == vec3_origin && predicted.jumpMove == jkx::jumpMove_t::ForceForward ) {
			// A horizontal push can keep contact with the floor throughout
			// the legs hold. It never entered an ordinary jump or landing.
			jumpPose		  = jkx::jumpPoseMP_t( );
			const int elapsed = gameLocal.time - predicted.jumpMoveTime;
			if ( elapsed < 0 || elapsed >= JumpLegDuration( JumpMoveLengthMP( animator, predicted.jumpMove ) ) ) {
				return NULL;
			}
			start	 = predicted.jumpMoveTime;
			legsOnly = true;
			return jkx::JumpClip( predicted.jumpMove );
		}
		if ( jumpPose.airborne ) {
			weaponLanding.time = gameLocal.time;
		}
		const bool	academy = GetGameTitle( ) == jkx::GAME_JK3;
		const char *current = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
		jkx::landingMP_t kick	 = jkx::landingMP_t::None;
		if ( academy && jumpPose.airborne ) {
			// PM_CrashLand uses the kick that actually owns the legs. A separate
			// torso action can continue while the lower body absorbs the landing.
			for ( int i = 10; i < grappleClipCountMP; ++i ) {
				if ( !idStr::Icmp( current, grappleClipsMP[ i ] ) ) {
					kick = jkx::KickLandingJK3MP( i - 10 );
					break;
				}
			}
		}
		if ( kick != jkx::landingMP_t::None ) {
			const bool both = !idStr::Icmp( current, animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
			const int  anim = animator.GetAnim( jkx::LandingClipMP( kick ) );
			if ( !anim || !jumpPose.BeginLanding( gameLocal.time, kick, jkx::NominalAnimLength( animator, anim ), both,
												  SpecialJumpAttackMP( weapon, true ) ) ) {
				jumpPose = jkx::jumpPoseMP_t( );
				return NULL;
			}
		} else if ( jumpPose.landing != jkx::landingMP_t::None ) {
			if ( gameLocal.time < jumpPose.start || gameLocal.time >= jumpPose.until ||
				 idStr::Icmp( current, jkx::LandingClipMP( jumpPose.landing ) ) ) {
				jumpPose = jkx::jumpPoseMP_t( );
				return NULL;
			}
		} else if ( jumpPose.Active( gameLocal.time ) && jkx::SpecialJumpMP( jumpPose.move, academy ) ) {
			// Only retain a pose which actually owned the legs before touchdown.
			if ( idStr::Icmp( current, jkx::JumpClip( jumpPose.move ) ) || !jumpPose.Land( gameLocal.time, academy ) ) {
				jumpPose = jkx::jumpPoseMP_t( );
				return NULL;
			}
		} else if ( jumpPose.airborne ) {
			const bool			   special	= SpecialJumpAttackMP( weapon, academy );
			const bool			   force	= academy && jumpPose.move >= jkx::jumpMove_t::ForceForward &&
											  jumpPose.move <= jkx::jumpMove_t::ForceLeft &&
											  !idStr::Icmp( current, jkx::JumpClip( jumpPose.move ) );
			const jkx::landingMP_t landing	= jkx::LandingMP( academy, force ? jumpPose.move : jkx::jumpMove_t::None,
															  jumpPose.inAirAnim, jumpPose.backwards, special );
			const char			  *clip		= jkx::LandingClipMP( landing );
			const int			   duration = clip ? jkx::NominalAnimLength( animator, animator.GetAnim( clip ) ) : 0;
			if ( !jumpPose.BeginLanding( gameLocal.time, landing, duration, force, special ) ) {
				jumpPose = jkx::jumpPoseMP_t( );
				return NULL;
			}
		} else {
			return NULL;
		}
		if ( jumpPose.landing != jkx::landingMP_t::None ) {
			start	 = jumpPose.start;
			legsOnly = jumpPose.legsOnly;
			return jkx::LandingClipMP( jumpPose.landing );
		}
	} else {
		bool clearBelow = false;
		// PM_GroundTraceMissed probes until there is a real drop, so an
		// ordinary stair descent never manufactures a landing hold.
		if ( !jumpPose.airborne || !jumpPose.inAirAnim ) {
			trace_t floor;
			physics.ClipTranslation( floor, physics.GetGravityNormal( ) * 64.0f, NULL );
			clearBelow = floor.fraction >= 1.0f;
		}
		const int duration = JumpMoveLengthMP( *GetAnimator( ), predicted.jumpMove );
		jumpPose.Airborne( predicted.jumpMove, predicted.jumpMoveTime, JumpLegDuration( duration ),
						   predicted.jumpLegsOnly, clearBelow, predicted.jumping && usercmd.forwardmove < 0 );
		if ( predicted.levitating && !predicted.jumping && jumpPose.move >= jkx::jumpMove_t::ForceForward &&
			 jumpPose.move <= jkx::jumpMove_t::ForceLeft && jumpPose.Active( gameLocal.time ) ) {
			static const char *const air[] = { "BOTH_FORCEINAIR1", "BOTH_FORCEINAIRBACK1", "BOTH_FORCEINAIRRIGHT1",
											   "BOTH_FORCEINAIRLEFT1" };
			start						   = jumpPose.start;
			legsOnly					   = jumpPose.legsOnly;
			return air[ int( jumpPose.move ) - int( jkx::jumpMove_t::ForceForward ) ];
		}
		if ( jumpPose.airLandStart || !jumpPose.Active( gameLocal.time ) ) {
			const char *clip = jkx::AirLandClipMP( jumpPose.move );
			if ( !clip ) {
				return NULL;
			}
			const char *current = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
			if ( jumpPose.airLandStart ) {
				if ( gameLocal.time < jumpPose.airLandStart || !jumpPose.Active( gameLocal.time ) ||
					 idStr::Icmp( current, clip ) ) {
					return NULL;
				}
			} else {
				const idVec3 up		   = -physics.GetGravityNormal( );
				const bool	 held	   = predicted.jumping && predicted.levitating && predicted.jumpHeld &&
										 !physics.OnLadder( ) && physics.GetWaterLevel( ) < WATERLEVEL_WAIST &&
										 !FallingToDeath( );
				const bool	 extending = jkx::ExtendingJumpMP(
					ForceRank( "force_jump_level" ), physics.GetOrigin( ) * up - predicted.jumpStart,
					physics.GetLinearVelocity( ) * up, held, predicted.forcePower );
				const bool ownsLegs = !idStr::Icmp( current, jkx::JumpClip( jumpPose.move ) ) &&
									  !SpecialJumpAttackMP( weapon, GetGameTitle( ) == jkx::GAME_JK3 );
				const bool busy = weapon && ( !weapon->IsReady( ) || weapon->GetNextAttackTime( ) > gameLocal.time );
				const bool speed =
					GetGameTitle( ) == jkx::GAME_JK2 && jkx::SpeedActive( gameLocal.time, predicted.speedUntil );
				const int hold =
					jkx::JumpLegHoldMP( jkx::NominalAnimLength( animator, animator.GetAnim( clip ) ), speed );
				if ( !jumpPose.BeginAirLand( gameLocal.time, hold, extending, ownsLegs, busy ) ) {
					return NULL;
				}
			}
			start	 = jumpPose.airLandStart;
			legsOnly = jumpPose.legsOnly;
			return clip;
		}
	}
	start	 = jumpPose.start;
	legsOnly = jumpPose.legsOnly;
	return jkx::JumpClip( jumpPose.move );
}

// Q4 measures the hull from the feet. Raven traces from the waist to 24 units above it.
static trace_t WallTrace( idPlayer &actor, const idVec3 &feet, const idVec3 &delta, int mask ) {
	// Both g_client.c playerMins and PM_AdjustAngleForWallRun use a 15-unit half width.
	const idBounds hull( idVec3( -15, -15, 24 ), idVec3( 15, 15, 48 ) );
	trace_t		   trace;
	gameLocal.TraceBounds( &actor, trace, feet, feet + delta, hull, mask, &actor );
	return trace;
}

#include "../jk3mp/Wall.inl"

int jkxMultiplayerPlayer::KnockDown( int duration ) {
	predicted.hand		= jkx::handExtend_t::Knockdown;
	predicted.handUntil = gameLocal.time + duration;
	return predicted.handUntil;
}

// PM_CheckJump predicts the flip. Only ClientThink_real applies the contact.
void jkxMultiplayerPlayer::ForceKickFlip( jkxMultiplayerPlayer &target, const idVec3 &velocity ) {
	if ( &target == this || !target.fl.takedamage || target.health <= 0 || target.spectating ||
		 jkx::DuelIsolatedMP( *this, target ) || target.GetInstance( ) != GetInstance( ) ||
		 ( gameLocal.IsTeamGame( ) && target.team == team && !gameLocal.serverInfo.GetBool( "si_teamDamage" ) ) ) {
		return;
	}
	idVec3	  oppDir   = -velocity;
	const float speed	 = oppDir.Normalize( );
	const int	strength = jkx::KickFlipDamage( speed );
	// ClientThink_real uses the kicker's player-state origin, not the victim's.
	jkx::DamageAtContactMP( target, this, this, oppDir, "damage_kick_flip_mp", strength, INVALID_JOINT,
							jkx::OutcastActorOrigin( *this ) );
	const bool pushTarget = target.health > 0 && !( jkx::KnockedDown( target.predicted.hand ) &&
													target.predicted.handUntil > gameLocal.time );
	const bool knockdown  = pushTarget && jkx::KickFlipKnockdown( 1 + gameLocal.random.RandomInt( 10 ) );
	// ClientThink_real plays the impact even on a lethal hit or a downed target.
	const int punch = 1 + gameLocal.random.RandomInt( 4 );
	target.StartSound( va( "snd_kick%d", punch ), SND_CHANNEL_ANY, 0, true, NULL );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_KICK_SOUND target=%d time=%d punch=%d\n", target.entityNumber, gameLocal.time, punch );
	}
	if ( !pushTarget ) {
		return;
	}
	if ( knockdown ) {
		target.KnockDown( );
	}
	idVec3 push = oppDir * ( strength * 40 );
	push.z		= 200;
	target.GetPhysics( )->SetLinearVelocity( push );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_KICK slot=%d target=%d time=%d strength=%d hp=%d knockdown=%d vz=%.1f speed=%.6f\n",
						  entityNumber, target.entityNumber, gameLocal.time, strength, target.health, knockdown, push.z,
						  speed );
	}
}

void jkxMultiplayerPlayer::CheckGroundJump( idPhysics_Player &physics, const idVec3 &origin, const usercmd_t &cmd ) {
	using jkx::jumpMove_t;
	if ( ( gameLocal.isClient && !IsLocalClient( ) ) || health <= 0 || spectating || noclip ||
		 jkx::KnockedDown( predicted.hand ) || jkx::InRollMP( predicted.jumpMove ) ) {
		return;
	}
	predicted.jumpMove = jumpMove_t::None;
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	// Only Outcast checks the forward wall on the initial ground jump.
	// Academy requires another press in the air with a walkable floor below.
	if ( !ForceUse( ).CanUseFPNow( jkx::forceLoadout_t::Levitation ) ||
		 ( academy && cmd.forwardmove > 0 && !cmd.rightmove ) ) {
		return;
	}
	if ( !weapon || ( !weapon->IsType( jkxWeaponSaber::Type ) && !( academy && GetCurrentWeapon( ) == 12 ) ) ||
		 physics.GetWaterLevel( ) >= WATERLEVEL_WAIST ) {
		return;
	}
	const jumpMove_t move = jkx::GroundJump( ForceRank( "force_jump_level" ), cmd.forwardmove, cmd.rightmove,
											 ( cmd.buttons & BUTTON_ATTACK ) != 0 );
	if ( move == jumpMove_t::None ) {
		return;
	}
	const idMat3 yaw	= idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
	const bool	 back	= move == jumpMove_t::Backflip || move == jumpMove_t::WallFlipBack;
	const idVec3 toward	 = back ? yaw[ 0 ] : cmd.rightmove > 0 ? -yaw[ 1 ] : yaw[ 1 ];
	int			 contact = ENTITYNUM_NONE;
	const bool	 run	 = move == jumpMove_t::WallRunLeft || move == jumpMove_t::WallRunRight;
	if ( academy && weapon->IsType( jkxWeaponSaber::Type ) &&
		 jkx::HiltRestrictsMovementJK3( spawnArgs, run							  ? "noWallRuns"
												   : move == jumpMove_t::Backflip ? "noFlips"
																				  : "noWallFlips" ) ) {
		return;
	}
	if ( move != jumpMove_t::Backflip ) {
		// Academy's initial probe ignores playerclip and bodies. Sustaining
		// a run still uses MASK_PLAYERSOLID in both games.
		const trace_t trace = WallTrace( *this, origin, toward * 16, academy ? MASK_SOLID : MASK_PLAYERSOLID );
		if ( trace.fraction >= 1 || !jkx::WallJumpContactMP( academy, run, trace.c.entityNum < MAX_CLIENTS,
															 trace.c.normal * -toward, trace.c.normal.z ) ) {
			return;
		}
		contact = trace.c.entityNum;
	}
	idVec3		velocity = run ? physics.GetLinearVelocity( ) : -toward * 150;
	const float push	 = move == jumpMove_t::Backflip ? jkx::normalJumpVelocity : 590.0f / ( run ? 2.0f : 2.25f );
	velocity.z			 = push + 128;
	physics.SetLinearVelocity( velocity );
	predicted.levitating = true;
	StartJumpMove( move );
	if ( gameLocal.isServer ) {
		StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, true, NULL );
	}
	if ( gameLocal.isServer && !run && contact >= 0 && contact < MAX_CLIENTS ) {
		idPlayer *target = gameLocal.GetClientByNum( contact );
		if ( target && target->IsType( jkxMultiplayerPlayer::Type ) ) {
			const bool kick =
				jkx::KickFlipContact( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), move );
			if ( kick ) {
				forceKickFlip = static_cast<jkxMultiplayerPlayer *>( target );
			}
			if ( d_predictionLog.GetBool( ) ) {
				gameLocal.Printf( "JKX_FLIP_CONTACT slot=%d target=%d time=%d kick=%d launch=%.6f\n", entityNumber,
								  contact, gameLocal.time, int( kick ), velocity.Length( ) );
			}
		}
	}
}

void jkxMultiplayerPlayer::AdjustAngleForWallRun( idPhysics_Player &physics, usercmd_t &cmd, bool pressed ) {
	using jkx::jumpMove_t;
	const bool right = predicted.jumpMove == jumpMove_t::WallRunRight;
	if ( !right && predicted.jumpMove != jumpMove_t::WallRunLeft ) {
		return;
	}
	const int	 elapsed   = gameLocal.time - predicted.jumpMoveTime;
	const int	 duration  = JumpMoveLengthMP( *GetAnimator( ), predicted.jumpMove );
	if ( duration <= 0 ) {
		return;
	}
	// PM_CheckJump compares the actual legs timer to the original clip
	// length minus 400, even when Speed shortened the timer at takeoff.
	const int	 remaining = JumpLegDuration( duration ) - elapsed;
	const idVec3 side	   = idAngles( 0, viewAngles.yaw, 0 ).ToMat3( )[ 1 ] * ( right ? -1.0f : 1.0f );
	const idVec3 velocity  = physics.GetLinearVelocity( );
	if ( pressed && jkx::CanDismount( duration - remaining, remaining ) &&
		 WallTrace( *this, physics.GetOrigin( ), side * 16, CONTENTS_SOLID | CONTENTS_BODY ).fraction < 1 ) {
		physics.SetLinearVelocity( idVec3( velocity.x * 0.5f, velocity.y * 0.5f, velocity.z ) - side * 150 );
		StartJumpMove( right ? jumpMove_t::DismountRight : jumpMove_t::DismountLeft );
		cmd.upmove = 0;
		return;
	}
	if ( remaining <= 500 ) {
		return;
	}
	const trace_t wall = WallTrace( *this, physics.GetOrigin( ), side * 128, MASK_PLAYERSOLID );
	const bool	  academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( wall.fraction >= 1 || ( academy && !jkx::WallRunSurfaceJK3( wall.c.normal.z ) ) ) {
		StartJumpMove( right ? jumpMove_t::StopRight : jumpMove_t::StopLeft );
		return;
	}
	idAngles facing = viewAngles;
	facing.yaw			 = wall.c.normal.ToYaw( ) + ( right ? -90 : 90 );
	const idVec3 tangent = idAngles( 0, facing.yaw, 0 ).ToForward( );
	if ( academy ) {
		const trace_t block = WallTrace( *this, physics.GetOrigin( ), tangent * 32, MASK_PLAYERSOLID );
		if ( jkx::WallRunBlockedJK3( block.fraction, block.fraction < 1 ? block.c.normal * tangent : 0 ) ) {
			StartJumpMove( right ? jumpMove_t::StopRight : jumpMove_t::StopLeft );
			return;
		}
	}
	// Academy probes along the new facing but pushes along the incoming heading.
	const idVec3 forward = academy ? idAngles( 0, viewAngles.yaw, 0 ).ToForward( ) : tangent;
	SetViewAngles( facing );
	idVec3 along	  = forward * jkx::WallRunSpeed( cmd.forwardmove ) + side * 128;
	along.z			  = velocity.z;
	physics.SetLinearVelocity( along );
	cmd.rightmove	= right ? 127 : -127;
	cmd.forwardmove = 0;
	if ( cmd.upmove < 0 ) {
		cmd.upmove = 0;
	}
}

static void ThrownHiltImpact( jkxMultiplayerPlayer &owner, idAnimatedEntity &hilt, const jkx::saberFlight_t &flight,
							  int touched ) {
	if ( touched < 0 || touched >= ENTITYNUM_WORLD ) {
		return;
	}
	idEntity *other = gameLocal.entities[ touched ];
	if ( !other || other == &owner || other->GetInstance( ) != owner.GetInstance( ) ) {
		return;
	}
	idVec3		direction = flight.velocity;
	const float speed	  = direction.Normalize( );
	idVec3		toward	  = other->IsType( idActor::Type ) ? jkx::OutcastActorOrigin( *static_cast<idActor *>( other ) )
														   : other->GetPhysics( )->GetOrigin( );
	if ( toward == vec3_origin ) {
		toward = direction;
	} else {
		toward -= flight.position;
		toward.Normalize( );
	}
	const idVec3 top  = other->GetPhysics( )->GetAbsBounds( )[ 1 ];
	const bool water  = ( gameLocal.Contents( &owner, top, NULL, mat3_identity, MASK_WATER, other ) & MASK_WATER ) != 0;
	const jkx::gameVariant_t variant = jkx::GameVariant( owner.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( !other->fl.takedamage ) {
		const float force = jkx::SaberObjectForce( variant, speed, direction * toward, water, touched );
		if ( force > 0.0f ) {
			jkx::ObjectKnockbackMP( *other, toward, force, -gameLocal.GetGravity( ).z );
			if ( other->IsType( idPlayer::Type ) ) {
				// SetKnockBack preserves a movement timer already in progress.
				idPhysics *body = static_cast<idPlayer *>( other )->GetPlayerPhysics( );
				static_cast<idPhysics_Player *>( body )->SetKnockBack( idMath::ClampInt( 50, 200, int( force * 2 ) ) );
			}
		}
		return;
	}
	const int damage = jkx::SaberObjectImpact( variant, speed, direction * toward, water, touched );
	if ( damage ) {
		// DoImpact attributes MOD_CRUSH to the object itself, independent
		// of the thrower's attack wound, saber parry and blade damage.
		other->Damage( &hilt, &hilt, direction, "damage_hilt_crush_mp", damage, INVALID_JOINT );
	}
}

static bool PartialSaberJK3MP( const idDict &args, const idDict *primary ) {
	return ( ( primary && primary->GetInt( "numBlades", "1" ) > 1 ) || *args.GetString( "sab_secondary" ) ) &&
		   !( args.GetInt( "sab_mask1" ) & 2 ) && !args.GetInt( "sab_mask2" );
}

bool jkxMultiplayerPlayer::SpinningHiltMP( ) {
	const jkx::saberFlight_t &flight = predicted.flight;
	if ( !flight.rank || !spawnArgs.GetBool( "saber_active", "1" ) ) {
		return false;
	}
	if ( !flight.returning ) {
		return true;
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		const idDict *primary = jkx::SaberDefinition( spawnArgs.GetString( "sab_primary" ) );
		return jkx::SaberSpinMP( true, true, 0, primary && primary->GetBool( "returnDamage" ),
								 PartialSaberJK3MP( spawnArgs, primary ) );
	}
	idVec3 hand;
	return jkx::SaberThrowHand( *this, hand ) &&
		   jkx::SaberSpinMP( false, true, ( flight.position - hand ).Length( ), false, false );
}

static void FlightHiltSoundJK3MP( idPlayer &actor, idEntity &part, bool activate ) {
	const char *key = activate ? "soundOn" : "soundOff";
	for ( int i = 0; i < 2; ++i ) {
		const idDict *def = jkx::SaberDefinition( actor.spawnArgs.GetString( i ? "sab_secondary" : "sab_primary" ) );
		if ( def && *def->GetString( key ) ) {
			( i ? actor : part )
				.StartSoundShader( declManager->FindSound( def->GetString( key ) ), SND_CHANNEL_BODY, 0, true, NULL );
		}
	}
}

bool jkxMultiplayerPlayer::SmashThrownSaberJK3MP( idActor &attacker, int damage, bool extraDefense ) {
	return jkx::SmashHiltJK3MP( damage, extraDefense ) && DeflectHiltJK3MP( attacker );
}

bool jkxMultiplayerPlayer::DeflectHiltJK3MP( idActor &defender ) {
	jkx::saberFlight_t &flight = predicted.flight;
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 || !flight.rank ||
		 !spawnArgs.GetBool( "saber_active", "1" ) || !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ||
		 static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Paired( ) ) {
		return false;
	}
	const int	   now		= gameLocal.time;
	const idAngles angles	= jkx::FlyingHiltAngles( !SpinningHiltMP( ), viewAngles.ToForward( ), flight.yaw, 800.0f,
													 now - flight.launchTime );
	idVec3		   velocity = flight.velocity;
	if ( defender.IsType( jkxNPC::Type ) ) {
		idVec3 eye;
		idMat3 axis;
		defender.GetViewPos( eye, axis );
		velocity = axis[ 0 ] * 200.0f;
	} else if ( &defender != this && defender.IsType( idPlayer::Type ) ) {
		velocity = static_cast<idPlayer &>( defender ).viewAngles.ToForward( ) * 200.0f;
	}
	jkxDeadSaber *part = jkxDeadSaber::MakeDeadSaber( *this, flight.position, velocity, angles, true );
	if ( !part ) {
		return false;
	}
	downedSaber		 = part;
	retrieveAfter	 = now + jkx::SABER_RETRIEVE_DELAY;
	flight.velocity	 = velocity;
	flight.returning = false;
	flight.turnTime	 = 0;
	spawnArgs.SetBool( "saber_active", false );
	jkxSaberMoveController::UpdateFlightGuardMP( *this, flight.position, false );
	FlightHiltSoundJK3MP( *this, *part, false );
	return true;
}

// saberKnockOutOfHand uses the current stored base, avoiding a second
// skeleton reconstruction. The caller supplies the blade sampled this frame.
bool jkxMultiplayerPlayer::KnockSaberOutJK3MP( const idVec3 &base, const idVec3 &velocity, bool duelLoss ) {
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || spectating || !weapon ||
		 !weapon->IsType( jkxWeaponSaber::Type ) ) {
		return false;
	}
	const jkxSaberMoveController &moves	  = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
	const idDict				 *primary = jkx::SaberDefinition( spawnArgs.GetString( "sab_primary" ) );
	const int					  now	  = gameLocal.time;
	if ( !jkx::SaberDisarmMP( predicted.flight.rank != 0, moves.Paired( ),
							  primary && primary->GetBool( "disarmable", "1" ), moves.LockWeaponUntil( ), now,
							  duelLoss ) ) {
		return false;
	}
	downedSaber = jkxDeadSaber::MakeDeadSaber( *this, base, velocity, idAngles( 0, viewAngles.yaw, 0 ), true );
	if ( !downedSaber.GetEntity( ) ) {
		return false;
	}
	// A disarm requires no throw rank or payment. The existing downed
	// hilt owns physics until an attack or the automatic retrieval.
	jkx::saberFlight_t &flight = predicted.flight;
	flight					   = jkx::saberFlight_t( );
	flight.rank				   = Max( 1, ForceRank( "saber_throw" ) );
	flight.launchRank		   = flight.rank;
	flight.launchTime		   = now;
	flight.launchPosition	   = base;
	flight.position			   = base;
	flight.velocity			   = velocity;
	flight.yaw				   = viewAngles.yaw;
	retrieveAfter			   = now + jkx::SABER_RETRIEVE_DELAY;
	spawnArgs.SetBool( "saber_active", false );
	FlightHiltSoundJK3MP( *this, *downedSaber.GetEntity( ), false );
	return true;
}

void jkxMultiplayerPlayer::ReleaseDownedSaber( ) {
	jkxSaberMoveController::UpdateFlightGuardMP( *this, predicted.flight.position, false );
	if ( idEntity *part = downedSaber.GetEntity( ) ) {
		part->BecomeInactive( TH_THINK );
		part->GetPhysics( )->SetContents( 0 );
		part->Hide( );
		part->PostEventMS( &EV_Remove, 0 );
		downedSaber = NULL;
	}
	retrieveAfter = 0;
}

void jkxMultiplayerPlayer::InterruptSaberThrow( bool disconnected, bool spectator ) {
	if ( disconnected || spectator ) {
		EndPrivateDuelMP( false );
	}
	jkx::saberFlight_t &flight = predicted.flight;
	if ( !flight.rank ) {
		return;
	}
	jkx::deadSaberAction_t action = jkx::DeadSaberActionMP(
		GetGameTitle( ) == jkx::GAME_JK3, flight.rank != 0, disconnected, pfl.dead || health <= 0, spectator,
		ForceRank( "saber_offense" ) > 0, ForceRank( "saber_throw" ) > 0 );
	if ( retrieveAfter ||
		 ( gameLocal.isClient && GetGameTitle( ) == jkx::GAME_JK3 && !spawnArgs.GetBool( "saber_active", "1" ) ) ) {
		// DownedSaberThink tests offense, not the throw rank. Disconnect
		// leaves a discarded hilt, but a living owner losing offense does not.
		// Clients know the unlit flight, only the server owns the retrieval deadline.
		if ( disconnected || spectator || pfl.dead || health <= 0 ) {
			action = jkx::deadSaberAction_t::Drop;
		} else if ( ForceRank( "saber_offense" ) <= 0 ) {
			action = jkx::deadSaberAction_t::Clear;
		} else {
			return;
		}
		ReleaseDownedSaber( );
	}
	if ( action == jkx::deadSaberAction_t::Keep ) {
		return;
	}
	if ( action == jkx::deadSaberAction_t::Return ) {
		if ( !flight.returning ) {
			flight.BeginReturn( gameLocal.time );
		}
		return;
	}
	if ( action == jkx::deadSaberAction_t::Drop && gameLocal.isServer && gameLocal.GameState( ) == GAMESTATE_ACTIVE ) {
		// Freeze the hilt at the same spin or return pose as PresentNetworkFlight.
		idAngles aim = viewAngles;
		if ( pm_thirdPerson.GetBool( ) ) {
			aim.pitch -= 5.0f;
		}
		const idAngles angles = jkx::FlyingHiltAngles( flight.returning && !SpinningHiltMP( ), aim.ToForward( ),
													   flight.yaw, 800.0f, gameLocal.time - flight.launchTime );
		jkxDeadSaber::MakeDeadSaber( *this, flight.position, flight.velocity, angles );
	}
	// Clearing the outbound and turn samples also prevents a late snapshot
	// from drawing the previous throw alongside its detached hilt.
	jkxSaberMoveController::UpdateFlightGuardMP( *this, flight.position, false );
	flight			  = jkx::saberFlight_t( );
	flight.throwDelay = gameLocal.time + 500;
	predictedTurnTime = 0;
}

// JK2MP saberFirstThrown and saberBackToOwner. The owned hilt is snapshot state,
// never a client-spawned projectile. Returning blades pass through scenery.
void jkxMultiplayerPlayer::RunSaberThrow( const usercmd_t &cmd ) {
	jkx::saberFlight_t &flight = predicted.flight;
	const bool			academy = GetGameTitle( ) == jkx::GAME_JK3;
	const int			now	   = gameLocal.time;
	const bool			held   = ( cmd.buttons & BUTTON_ZOOM ) != 0;
	if ( flight.rank ) {
		InterruptSaberThrow( false, false );
		if ( !flight.rank ) {
			return;
		}
	}
	if ( !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ) {
		ReleaseDownedSaber( );
		flight = jkx::saberFlight_t( );
		return;
	}
	if ( flight.rank && academy && !spawnArgs.GetBool( "saber_active", "1" ) ) {
		// The separate missile owns collision and presentation until the
		// server starts the ordinary returning leg. Never deal throw damage here.
		if ( gameLocal.isClient ) {
			return;
		}
		if ( jkxDeadSaber *part = static_cast<jkxDeadSaber *>( downedSaber.GetEntity( ) ) ) {
			flight.position = part->GetPhysics( )->GetOrigin( );
			flight.velocity = part->Velocity( );
			if ( !jkx::RetrieveSaberJK3MP( now, retrieveAfter, ( cmd.buttons & BUTTON_ATTACK ) != 0 ) ) {
				return;
			}
		}
		ReleaseDownedSaber( );
		spawnArgs.SetBool( "saber_active", true );
		flight.launchTime = now;
		flight.BeginReturn( now );
		StartSoundShader( declManager->FindSound( "jkx/jk2/force/pull" ), SND_CHANNEL_BODY, 0, true, NULL );
		FlightHiltSoundJK3MP( *this, *this, true );
		return;
	}
	if ( !flight.rank && ( !held || !CanStartForcePower( jkx::forceLoadout_t::SaberThrow ) || SaberBusy( ) ||
						   !weapon->IsReady( ) || WeaponHandActive( ) || weaponHand.pending || WeaponDropping( ) ||
						   WeaponRaising( ) || !spawnArgs.GetBool( "saber_active", "1" ) ) ) {
		return;
	}
	idVec3 hand;
	if ( !jkx::SaberThrowHand( *this, hand ) ) {
		return;
	}
	const bool	 log	 = d_predictionLog.GetBool( ) && gameLocal.isNewFrame;
	const idVec3 forward = viewAngles.ToForward( );
	if ( !flight.rank ) {
		if ( academy ) {
			const idDict *primary = jkx::SaberDefinition( spawnArgs.GetString( "sab_primary" ) );
			if ( !jkx::ThrowableJK3MP( SaberStyle( ), !primary || primary->GetBool( "throwable", "1" ),
									   primary && primary->GetBool( "singleBladeThrowable" ),
									   primary ? primary->GetInt( "numBlades", "1" ) : 1,
									   PartialSaberJK3MP( spawnArgs, primary ) ) ) {
				return;
			}
			// A blocked first throw leaves the alternate button available
			// for a kata later in PM_WeaponLightsaber.
			const idVec3 origin = jkx::OutcastActorOrigin( *this );
			const idVec3 extent( 3, 3, 3 );
			trace_t		 hit;
			gameLocal.TraceBounds( this, hit, origin, origin + forward * 80.0f, idBounds( -extent, extent ),
								   MASK_PLAYERSOLID, this );
			if ( hit.fraction < 1.0f ) {
				return;
			}
		}
		if ( !flight.Launch( now, ForceRank( "saber_throw" ), predicted.forcePower ) ) {
			return;
		}
		BreakSpawnProtection( );
		flight.turnTime = 0;
		flight.launchPosition = hand;
		flight.launchRank	  = flight.rank;
		flight.position = hand;
		flight.velocity = forward * 400.0f;
		flight.yaw		= viewAngles.yaw;
		if ( log ) {
			gameLocal.Printf( "JKX_THROW slot=%d time=%d launch rank=%d energy=%d\n", entityNumber, now, flight.rank,
							  predicted.forcePower );
		}
		return;
	}
	const int elapsed = now - flight.launchTime;
	// Flight is replicated immediately, but the first damage and movement
	// callback uses the accumulated trajectory at FRAMETIME.
	if ( !flight.returning && elapsed < 100 ) {
		return;
	}
	// Enlightenment can expire after launch. A zero rank still needs
	// Academy's slow returning leg, while rank zero in snapshots means idle.
	flight.rank			 = Max( 1, ForceRank( "saber_throw" ) );
	const float distance = ( flight.position - hand ).Length( );
	if ( !flight.returning &&
		 flight.ShouldReturn( now, ( flight.position - jkx::OutcastActorOrigin( *this ) ).Length( ), held ) ) {
		flight.BeginReturn( gameLocal.time );
	}
	if ( flight.returning && flight.turnTime == now ) {
		// saberFirstThrown goes to runMin after scheduling the return.
		// This last outbound radius pass still uses the full slice radius.
		if ( gameLocal.isServer && now >= saberAttackWound ) {
			CheckThrownSaberDamage( ENTITYNUM_NONE, distance );
		}
		return;
	}
	if ( flight.Catch( now, distance ) ) {
		if ( academy && gameLocal.isServer ) {
			StartSoundShader( declManager->FindSound( "jk3/anim/weapons/saber/saber_catch" ), SND_CHANNEL_ANY, 0, true,
							  NULL );
		}
		if ( log ) {
			gameLocal.Printf( "JKX_THROW slot=%d time=%d catch delay=%d\n", entityNumber, now, flight.throwDelay );
		}
		return;
	}
	const int  speed = flight.SteeringSpeed( now, ( cmd.buttons & BUTTON_ATTACK ) != 0, academy, distance );
	const bool canHit =
		now >= saberAttackWound && ( !gameLocal.isClient || ( !flight.returning && now > predictedTurnTime ) );
	const int	 step = !flight.returning && elapsed - gameLocal.GetMSec( ) < 100 ? elapsed : gameLocal.GetMSec( );
	const idVec3 end  = flight.position + flight.velocity * MS2SEC( step );
	if ( !flight.returning ) {
		// Replay a known turn on its original command. A remote actor's
		// current hull belongs to a later snapshot.
		if ( gameLocal.isClient && now == predictedTurnTime ) {
			flight.position = predictedTurnPosition;
			flight.BeginReturn( now );
			return;
		}
		const int	   mask = gameLocal.isClient && now < predictedTurnTime
								  ? MASK_SOLID
								  : MASK_PLAYERSOLID | jkxSaberMoveController::HELD_GUARD_CONTENTS;
		const idBounds broad( idVec3( -24, -24, -8 ), idVec3( 24, 24, 8 ) );
		if ( speed ) {
			// saberMoveBack advances the previous trajectory before steering.
			// Only Academy enables THROWN_SABER_COMP's 32-unit lookahead.
			if ( academy ) {
				trace_t compensation;
				idVec3	direction = flight.velocity;
				direction.Normalize( );
				gameLocal.TraceBounds( this, compensation, flight.position, end + direction * 32.0f, broad,
									   mask == MASK_SOLID ? mask : MASK_PLAYERSOLID, this );
				if ( compensation.fraction < 1 ) {
					if ( canHit ) {
						CheckThrownSaberDamage( compensation.c.entityNum, distance );
					}
					if ( !flight.returning && spawnArgs.GetBool( "saber_active", "1" ) ) {
						flight.BeginReturn( now );
					}
					return;
				}
			}
			flight.position = end;
		}
		if ( canHit ) {
			CheckThrownSaberDamage( ENTITYNUM_NONE, distance );
			if ( flight.returning || !spawnArgs.GetBool( "saber_active", "1" ) ) {
				return;
			}
		}
		if ( !speed ) {
			trace_t		   trace;
			const idBounds hull = academy ? idBounds( vec3_origin ).Expand( 3.0f ) : broad;
			gameLocal.TraceBounds( this, trace, flight.position, end, hull, mask, this );
			flight.position = trace.endpos;
			if ( trace.fraction < 1 ) {
				if ( !academy && gameLocal.isServer && weapon->GetWorldModel( ) &&
					 !( trace.c.contents & jkxSaberMoveController::HELD_GUARD_CONTENTS ) ) {
					ThrownHiltImpact( *this, *weapon->GetWorldModel( ), flight, trace.c.entityNum );
				}
				if ( canHit ) {
					CheckThrownSaberDamage( trace.c.entityNum, distance );
				}
				if ( !flight.returning && spawnArgs.GetBool( "saber_active", "1" ) ) {
					flight.BeginReturn( now );
				}
			} else if ( !academy && flight.velocity != vec3_origin ) {
				// Outcast's outbound hilt is TR_LINEAR. G_RunObject applies
				// zero-G drag on clear travel only, after the old segment.
				flight.velocity *= jkx::ObjectFriction( -gameLocal.GetGravity( ).z );
			}
		}
	} else {
		// Re-aim ticks first evaluate the old trajectory. On other ticks
		// saberBackToOwner slices at the previous origin before moving.
		if ( speed ) {
			flight.position = end;
		}
		if ( canHit ) {
			CheckThrownSaberDamage( ENTITYNUM_NONE, distance );
			if ( !spawnArgs.GetBool( "saber_active", "1" ) ) {
				return;
			}
		}
		if ( !speed ) {
			flight.position = end;
		}
	}
	if ( speed ) {
		idVec3 target = hand;
		if ( !flight.returning ) {
			trace_t		 aim;
			const idVec3 eye = CommandEyePosition( );
			gameLocal.TracePoint( this, aim, eye, eye + forward * 4096.0f,
								  flight.rank == 3 ? MASK_PLAYERSOLID : MASK_SOLID, this );
			target = aim.endpos;
		}
		flight.velocity = target - flight.position;
		flight.velocity.Normalize( );
		flight.velocity *= speed;
		if ( log ) {
			gameLocal.Printf( "JKX_THROW slot=%d time=%d steer speed=%d returning=%d distance=%.1f\n", entityNumber,
							  now, speed, flight.returning, distance );
		}
	}
}

// WP_SaberCanBlock consumes attackStr 8 (Outcast) or 999 (Academy)
// for thrown blades before consulting ordinary swing strength.
jkx::saberMoveName_t jkxMultiplayerPlayer::SaberBlockMove( const idVec3 &point, int strength, bool thrown,
														   bool missile ) {
	if ( !weapon || !weapon->IsType( jkxWeaponSaber::Type ) || !weapon->IsReady( ) || WeaponRaising( ) ||
		 !spawnArgs.GetBool( "saber_active", "1" ) || ( usercmd.buttons & BUTTON_ATTACK ) || predicted.flight.rank ||
		 WeaponHandActive( ) ) {
		return jkx::LS_NONE;
	}
	const bool					  academy = GetGameTitle( ) == jkx::GAME_JK3;
	jkxWeaponSaber				 &saber	  = *static_cast<jkxWeaponSaber *>( weapon );
	const jkxSaberMoveController &moves	  = saber.HeldMoves( );
	if ( saberBlockTime >= gameLocal.time || !saber.CanGuardHeldBlade( ) || moves.Paired( ) ||
		 !jkx::SaberGuardPoseMP( academy, moves.Current( ), moves.Blocking( ) != jkx::BLK_NO, SaberStyle( ) ) ) {
		return jkx::LS_NONE;
	}
	const int defense = ForceRank( "saber_defense" );
	if ( missile || thrown ) {
		strength = 0;
	}
	// Academy comments out Outcast's strength roll. The client never
	// speculates a random success against a strong Outcast attack.
	if ( !academy ) {
		if ( gameLocal.isClient && ( strength >= 3 || ( strength == 2 && defense < 3 ) ) ) {
			return jkx::LS_NONE;
		}
		if ( !gameLocal.isClient && !jkx::SaberDefenseCheck( strength, defense, []( int count ) {
				 return gameLocal.random.RandomInt( count ) + 1;
			 } ) ) {
			return jkx::LS_NONE;
		}
	}
	const idMat3 yaw	= idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
	idVec3		 offset = point - jkx::OutcastActorOrigin( *this );
	offset.z			= 0;
	offset.Normalize( );
	if ( !jkx::SaberBlockFacing( defense, offset * yaw[ 0 ], thrown, academy, strength,
								 !academy || jkx::SaberPosedJK3MP( ) ) ) {
		return jkx::LS_NONE;
	}
	return SaberBlockQuadrant( point );
}

jkx::saberMoveName_t jkxMultiplayerPlayer::SaberBlockQuadrant( const idVec3 &point ) const {
	const idMat3 yaw	= idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
	const idVec3 eye	= CommandEyePosition( );
	idVec3		 offset = point - eye;
	offset.z			= 0;
	offset.Normalize( );
	return jkx::SaberParryQuadrant( true, point.z - eye.z, offset * -yaw[ 1 ] );
}

bool jkxMultiplayerPlayer::BlockDeadSaber( const idVec3 &point, idVec3 &delta ) {
	// MakeDeadSaber assigns the hilt entity as owner, never a client
	// opponent. Its normal missile pass ends before saber deflection.
	if ( jkx::DuelOpponentMP( *this ) >= 0 ) {
		return false;
	}
	idVec3						   outgoing;
	idVec3						   incoming = delta;
	float						   speed	= incoming.Normalize( );
	const idAI::saberBoltContact_t contact	= MissileDefenseMP( point, false, NULL, incoming, outgoing, speed );
	// A loose hilt has no idProjectile impact to emit the block cue.
	if ( contact != idAI::saberBoltContact_t::MISS ) {
		SaberClash( point );
	}
	if ( contact != idAI::saberBoltContact_t::REFLECT ) {
		return false;
	}
	delta = outgoing * speed;
	return true;
}

#include "../jk3mp/SaberMissile.inl"

void jkxMultiplayerPlayer::PlayMissileParry( jkx::saberMoveName_t parry ) {
	const jkx::saberMoveName_t move = jkx::MissileBlockForBlock( parry );
	if ( static_cast<jkxWeaponSaber *>( weapon )->PlayBladeReaction( move ) ) {
		RecordSaberGuard( int( move ) );
	}
}

bool jkxMultiplayerPlayer::BlockDisruptor( const idVec3 &point ) {
	// WP_DisruptorMainFire and AltFire both test the unmodified rank.
	// The beam stops here. It cannot reflect back like a missile.
	if ( gameLocal.isClient || health <= 0 || spectating || ForceRank( "saber_defense" ) < 3 ) {
		return false;
	}
	const jkx::saberMoveName_t parry = SaberBlockMove( point, 0, false, true );
	if ( parry == jkx::LS_NONE ) {
		return false;
	}
	PlayMissileParry( parry );
	SaberClash( point );
	return true;
}

idAI::saberBoltContact_t jkxMultiplayerPlayer::BlockMissileMP( idEntity *shooter, const trace_t &impact,
															   const idVec3 &incoming, idVec3 &outgoing,
															   float &boltSpeed ) {
	const bool blade = impact.c.contents == jkxSaberMoveController::HELD_GUARD_CONTENTS;
	return MissileDefenseMP( impact.endpos, blade, shooter, incoming, outgoing, boltSpeed );
}

#include "../jk3mp/SaberMissileImpact.h"

namespace jkx {
static idAI::saberBoltContact_t ReturnMissileMP( idActor &defender, const idVec3 &forward, missileGuardMP_t response,
												 const idVec3 &point, idEntity *shooter, const idVec3 &incoming,
												 idVec3 &outgoing, float &boltSpeed ) {
	if ( response == jkx::missileGuardMP_t::Absorb ) {
		return idAI::saberBoltContact_t::IMPACT;
	}
	idVec3 bounceDir = forward;
	float  spread	 = 1.0f;
	boltSpeed = jkx::SaberReturnSpeedMP( boltSpeed, response == jkx::missileGuardMP_t::Reflect, shooter == &defender );
	if ( response == jkx::missileGuardMP_t::Reflect ) {
		if ( shooter == &defender ) {
			// A shot returning to its owner gets pushed away, not aimed at its shooter.
			bounceDir = incoming * ( forward * ( point - jkx::OutcastActorOrigin( defender ) ) );
		} else if ( shooter ) {
			const idVec3 source = shooter->IsType( idActor::Type )
									  ? jkx::OutcastActorOrigin( *static_cast<idActor *>( shooter ) )
									  : shooter->GetPhysics( )->GetOrigin( );
			bounceDir			= source - point;
		} else {
			// A loose WP_SABER never aims back at its former owner.
			bounceDir = incoming * ( forward * ( jkx::OutcastActorOrigin( defender ) - point ) );
		}
		bounceDir.Normalize( );
		spread = 0.2f;
	}
	for ( int i = 0; i < 3; ++i ) {
		bounceDir[ i ] += gameLocal.random.CRandomFloat( ) * spread;
	}
	bounceDir.Normalize( );
	outgoing = bounceDir;
	return idAI::saberBoltContact_t::REFLECT;
}

idAI::saberBoltContact_t BlockMissileJK3MP( jkxNPC &actor, idEntity *shooter, const idVec3 &point,
											const idVec3 &incoming, idVec3 &outgoing, float &boltSpeed ) {
	// The scan anticipates a missile. Only the server's actual contact can turn it back.
	if ( !actor.JediCanBlockJK3MP( point, 0 ) ) {
		return idAI::saberBoltContact_t::MISS;
	}
	const int rank = DeadSaberDefenseMP( actor.spawnArgs.GetInt( "saber_defense" ),
										 actor.GetPhysics( )->GetLinearVelocity( ).z, actor.JediForwardJK3MP( ) );
	const missileGuardMP_t response = MissileGuardMP( false, true, rank );
	if ( response == missileGuardMP_t::Miss ) {
		return idAI::saberBoltContact_t::MISS;
	}
	actor.spawnArgs.SetInt( "saberEventFlags", actor.spawnArgs.GetInt( "saberEventFlags" ) | jk2::SEF_DEFLECTED );
	actor.spawnArgs.SetInt( "saberBlockTime", rank == 3 ? 0 : SaberBlockUntil( gameLocal.time, rank ) );
	idVec3 eye;
	idMat3 view;
	actor.GetViewPos( eye, view );
	return ReturnMissileMP( actor, view[ 0 ], response, point, shooter, incoming, outgoing, boltSpeed );
}
} // namespace jkx

idAI::saberBoltContact_t jkxMultiplayerPlayer::MissileDefenseMP( const idVec3 &point, bool blade, idEntity *shooter,
																 const idVec3 &incoming, idVec3 &outgoing,
																 float &boltSpeed ) {
	if ( gameLocal.isClient || health <= 0 || spectating || !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ) {
		return idAI::saberBoltContact_t::MISS;
	}
	jkx::saberMoveName_t	   parry   = jkx::LS_NONE;
	const bool				   academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool				   busy	   = academy && blade && ( SaberBusy( ) || WeaponDropping( ) || WeaponRaising( ) );
	const jkx::missilePoseMP_t pose	   = jkx::MissileBladePoseMP( academy, blade, busy );
	if ( pose == jkx::missilePoseMP_t::Quadrant ) {
		// Academy uses WP_SaberBlockNonRandom directly for a blade hit.
		parry = SaberBlockQuadrant( point );
	} else if ( pose == jkx::missilePoseMP_t::Check ) {
		parry = SaberBlockMove( point, 0, false, true );
	}
	const int rank = jkx::DeadSaberDefenseMP( ForceRank( "saber_defense" ), GetPhysics( )->GetLinearVelocity( ).z,
											  usercmd.forwardmove );
	const jkx::missileGuardMP_t response = jkx::MissileGuardMP( blade, parry != jkx::LS_NONE, rank );
	if ( response == jkx::missileGuardMP_t::Miss ) {
		return idAI::saberBoltContact_t::MISS;
	}
	if ( parry != jkx::LS_NONE ) {
		PlayMissileParry( parry );
	}
	saberBlockTime = rank == 3 ? 0 : jkx::SaberBlockUntil( gameLocal.time, rank );
	return jkx::ReturnMissileMP( *this, viewAngles.ToForward( ), response, point, shooter, incoming, outgoing,
								 boltSpeed );
}

bool jkxMultiplayerPlayer::BlockThrownSaber( const idVec3 &point ) {
	const jkx::saberMoveName_t move = SaberBlockMove( point, 0, true );
	if ( move == jkx::LS_NONE ) {
		return false;
	}
	if ( static_cast<jkxWeaponSaber *>( weapon )->PlayBladeReaction( move ) ) {
		RecordSaberGuard( int( move ) );
	}
	// The guard decided contact before the animation was requested.
	SaberClash( point );
	return true;
}

void jkxMultiplayerPlayer::CheckThrownSaberDamage( int touched, float distance ) {
	jkx::saberFlight_t &flight	= predicted.flight;
	const bool			academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool			spinning =
		academy ? SpinningHiltMP( ) : jkx::SaberSpinMP( false, flight.returning, distance, false, false );
	const idDict		  *primary = academy ? jkx::SaberDefinition( spawnArgs.GetString( "sab_primary" ) ) : NULL;
	jkx::thrownContactMP_t contact;
	if ( !jkx::ThrownContactMP( *this, flight, touched, spinning, primary, contact ) ) {
		return;
	}
	if ( gameLocal.isClient ) {
		predictedTurnTime	  = gameLocal.time;
		predictedTurnPosition = flight.position;
		flight.BeginReturn( gameLocal.time );
		return;
	}
	if ( contact.guard && academy ) {
		const int rank = ForceRank( "saber_throw" );
		const int roll = contact.defense == rank ? jk2::RandomInteger( gameLocal.random, 10 ) + 1 : 0;
		if ( jkx::ThrownKnockdownJK3MP( contact.defense, rank, roll ) && DeflectHiltJK3MP( *contact.guard ) ) {
			return;
		}
	}
	saberAttackWound = gameLocal.time + 500;
	if ( !flight.returning ) {
		flight.BeginReturn( gameLocal.time );
	}
}

void jkxMultiplayerPlayer::RejectFirstInput( const usercmd_t &cmd ) {
	if ( cmd.upmove >= 10 && !rejectedJump ) {
		rejectedJump			= true;
		predicted.rejected.jump = true;
		gameLocal.Printf( "JKX_DENY slot=%d life=%d frame=%d action=jump\n", entityNumber, predicted.life,
						  gameLocal.framenum );
	}
	if ( ( cmd.buttons & BUTTON_ATTACK ) && !rejectedShot ) {
		rejectedShot			  = true;
		predicted.rejected.fromSpawn = false;
		predicted.rejected.attack = true;
		gameLocal.Printf( "JKX_DENY slot=%d life=%d frame=%d action=attack\n", entityNumber, predicted.life,
						  gameLocal.framenum );
	}
}

void jkxMultiplayerPlayer::WriteHackingJK3MP( idBitMsgDelta &msg ) const {
	int until, duration;
	HackingIntervalJK3MP( until, duration );
	msg.WriteLong( until );
	msg.WriteBits( duration, 16 );
}

void jkxMultiplayerPlayer::ReadHackingJK3MP( const idBitMsgDelta &msg ) {
	hacking.until	 = msg.ReadLong( );
	hacking.duration = msg.ReadBits( 16 );
	if ( msg.IsReadOverflowed( ) ) {
		hacking = { };
	}
}

bool jkxMultiplayerPlayer::HackingIntervalJK3MP( int &until, int &duration ) const {
	until = duration = 0;
	if ( GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || spectating || !hacking.Active( gameLocal.time ) ) {
		return false;
	}
	if ( gameLocal.isServer && ( !hackingTarget.GetEntity( ) || hackingTarget->GetInstance( ) != GetInstance( ) ) ) {
		return false;
	}
	until	 = hacking.until;
	duration = hacking.duration;
	return true;
}

void jkxMultiplayerPlayer::StopHackingJK3MP( ) {
	hackingTarget = NULL;
	hacking		  = { };
	spawnArgs.Delete( "isHacking" );
}

bool jkxMultiplayerPlayer::UseTriggerJK3MP( idEntity &trigger, int duration ) {
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 ||
		 !trigger.GetPhysics( )->GetAbsBounds( ).ContainsPoint( jkx::OutcastActorOrigin( *this ) ) ) {
		return false;
	}
	if ( hackingTarget.GetEntity( ) != &trigger ) {
		hackingTarget = &trigger;
		hackingAngles = viewAngles;
		hacking.duration = jkx::HackDurationJK3MP( duration );
		hacking.until	 = mpMatchAddMillisecondsClamped( gameLocal.time, hacking.duration );
		spawnArgs.SetBool( "isHacking", true );
		return false;
	}
	if ( !jkx::HackCompleteJK3MP( hacking.until, gameLocal.time ) ) {
		return false;
	}
	StopHackingJK3MP( );
	return true;
}

void jkxMultiplayerPlayer::UpdateHackingJK3MP( bool use ) {
	if ( !gameLocal.isServer || !spawnArgs.GetBool( "isHacking" ) ) {
		return;
	}
	idEntity  *target = hackingTarget.GetEntity( );
	const bool live	  = target && target->GetInstance( ) == GetInstance( ) && health > 0 && !spectating;
	const bool inside =
		live && target->GetPhysics( )->GetAbsBounds( ).ContainsPoint( jkx::OutcastActorOrigin( *this ) );
	// G_RunFrame refreshes the console pose even on the final release.
	const int  now	   = gameLocal.time;
	const bool holding = buttonHold.console && buttonHold.Active( predicted.life, now );
	const int  length  = jkx::ButtonHoldTimeJK3MP(
		holding, holding ? 0 : jkx::NominalAnimLength( animator, animator.GetAnim( "BOTH_CONSOLE1" ) ) );
	if ( length > 0 && health > 0 && !spectating ) {
		buttonHold = { predicted.life, now + length, true };
	}
	// Raven subtracts the angles directly, including across the yaw seam.
	const idAngles delta = viewAngles - hackingAngles;
	const idVec3   difference( delta.pitch, delta.yaw, delta.roll );
	if ( !jkx::KeepHackingJK3MP( use, live, inside, difference.LengthSqr( ) ) ) {
		StopHackingJK3MP( );
	}
}

bool jkxMultiplayerPlayer::UseButtonReadyJK3MP( ) {
	const char *pose	= animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const bool	holding = buttonHold.Active( predicted.life, gameLocal.time ) ||
						  repairHold.Active( predicted.life, gameLocal.time ) ||
						  !idStr::Icmp( pose, "BOTH_BUTTON_HOLD" ) || !idStr::Icmp( pose, "BOTH_CONSOLE1" );
	// IsReady also tests first-person model visibility. Server use follows
	// gameplay deadlines even when the owner has no visible view model.
	const bool changing = weapon && ( GetCurrentWeapon( ) != GetIdealWeapon( ) || weapon->IsLowering( ) );
	const bool ready	= jkx::UseWeaponReadyJK3MP( holding, SaberBusy( ), changing, weapon && weapon->IsReloading( ) );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_USE_GATE slot=%d time=%d ready=%d holding=%d weaponReady=%d handUntil=%d\n",
						  entityNumber, gameLocal.time, int( ready ), int( holding ),
						  int( !weapon || weapon->IsReady( ) ), predicted.handUntil );
	}
	return health > 0 && !spectating && !jkx::KnockedDown( predicted.hand ) && !DodgingMP( ) &&
		   predicted.handUntil <= gameLocal.time && !predicted.gripUntil && !predicted.lightningUntil &&
		   !predicted.drainUntil && ready;
}

void jkxMultiplayerPlayer::SendButtonHoldJK3MP( bool repair ) {
	const int now = gameLocal.time;
	const jkx::buttonHoldJK3MP_t &hold = repair ? repairHold : buttonHold;
	if ( !gameLocal.isServer || !hold.Active( predicted.life, now ) ||
		 ( !repair && ( buttonSentUntil == hold.until || ( buttonSentUntil > now && now - buttonSent < 100 ) ) ) ) {
		return;
	}
	// A USE_BUTTON trigger can refresh every physics tick. Send the latest
	// deadline at the ordinary use cadence, including the final extension.
	static_assert( EVENT_REPAIR_HOLD < 256 && MAX_EVENT_PARAM_SIZE >= 6 );
	byte	 buffer[ 6 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( hold.life );
	msg.WriteShort( hold.console ? now - hold.until : hold.until - now );
	ServerSendInstanceEvent( repair ? EVENT_REPAIR_HOLD : EVENT_BUTTON_HOLD, &msg, false, -1 );
	if ( !repair ) {
		buttonSent		= now;
		buttonSentUntil = hold.until;
	}
}

void jkxMultiplayerPlayer::HoldUseButtonJK3MP( bool repair, bool dispensing ) {
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || spectating ) {
		return;
	}
	const int	now		= gameLocal.time;
	const char *pose	= animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const bool	console = !dispensing && ( !idStr::Icmp( pose, "BOTH_CONSOLE1" ) ||
										   ( buttonHold.console && buttonHold.Active( predicted.life, now ) ) );
	const bool	holding = console || !idStr::Icmp( pose, "BOTH_BUTTON_HOLD" ) ||
						  ( buttonHold.Active( predicted.life, now ) && ( !dispensing || !buttonHold.console ) ) ||
						  ( repairHold.Active( predicted.life, now ) && ( !dispensing || !repairHold.console ) );
	const int length = jkx::ButtonHoldTimeJK3MP(
		holding, holding ? 0 : jkx::NominalAnimLength( animator, animator.GetAnim( "BOTH_BUTTON_HOLD" ) ) );
	if ( length <= 0 ) {
		return;
	}
	// TryHeal extends torsoTimer during the receiver's debounce, without
	// assigning weaponTime. A dispenser or ordinary activation locks both.
	jkx::buttonHoldJK3MP_t &hold = repair ? repairHold : buttonHold;
	hold						 = { predicted.life, now + length, console };
	if ( !repair ) {
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	}
	SendButtonHoldJK3MP( repair );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_USE_HOLD slot=%d life=%d time=%d until=%d console=%d\n", entityNumber, predicted.life,
						  now, hold.until, int( console ) );
	}
}

void jkxMultiplayerPlayer::BatonShockMP( int duration ) {
	predicted.electrifyTime = gameLocal.time + duration;
}

#include "../jk3mp/Cloak.inl"

void jkxMultiplayerPlayer::DempShockJK3MP( ) {
	if ( predicted.jetpack.active ) {
		predicted.jetpack.active = false;
		predicted.jetpack.toggle = gameLocal.time + 3000 + gameLocal.random.RandomInt( 7001 );
	}
	// WP_DEMP2_AltRadiusDamage leaves an existing electrical reaction alone.
	if ( predicted.electrifyTime < gameLocal.time ) {
		predicted.electrifyTime = gameLocal.time + 300 + gameLocal.random.RandomInt( 501 );
	}
}

void jkxMultiplayerPlayer::EmplacedSightMP( const renderView_t &view, idVec3 &start, idVec3 &direction ) const {
	const bool	 thirdPerson = view.viewID == 0 || view.viewID == sightThirdPersonView;
	const idMat3 aim		 = thirdPerson ? viewAngles.ToMat3( ) : view.viewaxis;
	idAngles	 angles		 = aim.ToAngles( );
	angles.pitch			 = jkx::EmplacedPitchMP( angles.pitch );
	direction				 = angles.ToForward( );
	// The sight sits between the two barrels even as the shots alternate.
	start = emplaced.GetEntity( )->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 46 );
}

bool jkxMultiplayerPlayer::CrosshairRayJK3MP( const renderView_t &view, idVec3 &start, idVec3 &direction,
											  const idEntity *&ignore ) const {
	jkxEWeb *web = jkxEWeb::Current( *this );
	if ( web ) {
		if ( !web->Muzzle( start, direction ) ) {
			return false;
		}
		// CG_CalcEWebMuzzlePoint starts just inside the barrel like the shot.
		start -= direction * 16;
		ignore = web;
		return true;
	}
	if ( UsingEmplaced( ) ) {
		ignore = emplaced.GetEntity( );
		EmplacedSightMP( view, start, direction );
		return true;
	}
	const bool	 thirdPerson		  = view.viewID == 0 || view.viewID == sightThirdPersonView;
	const idMat3 aim				  = thirdPerson ? viewAngles.ToMat3( ) : view.viewaxis;
	ignore							  = this;
	const jkx::shooterMuzzle_t muzzle = jkx::SightMuzzleJK3MP( jkx::ArenaWeapon( GetCurrentWeapon( ), true ) );
	start							  = thirdPerson ? GetEyePosition( ) : view.vieworg;
	start += aim[ 0 ] * muzzle.forward - aim[ 1 ] * muzzle.right;
	start.z += muzzle.up;
	direction = aim[ 0 ];
	return true;
}

static void DrawStatusTint( float red, float green, float blue, float alpha ) {
	if ( alpha <= 0.0f ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor4( red, green, blue, alpha );
	renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 1, 1,
								  declManager->FindMaterial( "_white" ) );
	renderSystem->SetColor4( 1, 1, 1, 1 );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

void jkx::viewTint_t::Draw( int now, bool thirdPerson, bool raging, bool recovering, bool absorbing, bool protecting,
							bool carrying ) {
	if ( now < time ) {
		*this = viewTint_t( );
	}
	time = now;
	float		red;
	const float alpha = Rage( now, thirdPerson, raging, recovering, red );
	const float grey  = red < 0.7f ? 0.2f : 0.0f;
	DrawStatusTint( red, grey, grey, alpha );
	DrawStatusTint( 0, 0, 0.7f, absorb.Update( now, absorbing, thirdPerson ) * 0.5f );
	DrawStatusTint( 0, 0.7f, 0, protect.Update( now, protecting, thirdPerson ) * 0.5f );
	DrawStatusTint( 0.7f, 0.7f, 0, ysalamiri.Update( now, carrying, thirdPerson ) * 0.5f );
}

bool jkxMultiplayerPlayer::HasYsalamiri( ) const {
	const bool red	= PowerUpActive( POWERUP_CTF_MARINEFLAG );
	const bool blue = PowerUpActive( POWERUP_CTF_STROGGFLAG );
	return jkx::YsalamiriMP( HasTimedYsalamiriMP( ), ( red || blue ) && jkx::CaptureYsalamiriMP( ), red, blue );
}

void jkxMultiplayerPlayer::DrawScreenTintsMP( bool thirdPerson ) {
	if ( spectating || tintLife != predicted.life ) {
		screenTints = jkx::viewTint_t( );
		tintLife	= predicted.life;
	}
	const mpGameState_t state =
		gameLocal.mpGame.GetGameState( ) ? gameLocal.mpGame.GetGameState( )->GetMPGameState( ) : INACTIVE;
	if ( spectating || !g_showHud.GetBool( ) || disableHud || state == GAMEREVIEW || state == NEXTGAME ) {
		return;
	}
	const int					now	  = gameLocal.time;
	const jkx::enhancementMP_t &power = predicted.enhancement;
	screenTints.Draw( now, thirdPerson, RageActiveMP( ), power.rageRecovery > now,
					  power.absorbUntil > 0 && power.absorbUntil >= now,
					  power.protectUntil > 0 && power.protectUntil >= now, HasYsalamiri( ) );
}

bool jkxMultiplayerPlayer::OperatingGun( ) const {
	return UsingEmplaced( ) || jkxEWeb::Active( *this );
}

void jkxMultiplayerPlayer::EmplacedViewJK3MP( idAngles &angles ) const {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || !UsingEmplaced( ) ) {
		return;
	}
	// CG_EmplacedView restricts yaw only. Pitch is limited at the muzzle,
	// and the E-Web's full 360 degree constraint leaves its view free.
	// Command owns the corresponding prediction and forced-angle correction.
	angles.yaw = emplaced.GetEntity( )->Aim( angles ).yaw;
}

bool jkxMultiplayerPlayer::CombatCameraMP( ) const {
	return health > 0 && !spectating &&
		   jkx::CombatCameraMP( GetGameTitle( ) == jkx::GAME_JK3, KnockedDown( ), FallingToDeath( ),
								GetCurrentWeapon( ) == 12, GrappleUntilMP( ) && grapplePose < 6 );
}

bool jkxMultiplayerPlayer::ActionCameraJK3MP( renderView_t &view, float range, bool continuing ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || !cg_thirdPersonSpecialCam.GetBool( ) || health <= 0 || spectating ||
		 IsInVehicle( ) || OperatingGun( ) || !SpecialJumpAttackMP( weapon, true ) ) {
		return false;
	}
	const int now = gameLocal.time;
	idVec3	  base;
	const int sampled = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).PrimaryBladeBase( base );
	if ( !jkx::ActionSampleJK3MP( now, sampled ) ) {
		return false;
	}
	const idVec3 origin	   = jkx::OutcastActorOrigin( *this );
	idVec3		 direction = base - origin;
	if ( !direction.Normalize( ) ) {
		return false;
	}
	// Seed from the ordinary third-person offset. Repeated predictions
	// of one command must not advance the camera multiple times.
	if ( actionCameraLife != predicted.life || !jkx::ActionSampleJK3MP( now, actionCameraTime ) ) {
		if ( continuing ) {
			return false;
		}
		actionCameraOrigin = view.vieworg;
		actionCameraLife   = predicted.life;
		actionCameraTime   = -1;
	}
	trace_t trace;
	if ( actionCameraTime != now ) {
		gameLocal.TracePoint( this, trace, origin, origin + direction * ( range * 2.0f ), MASK_SOLID, this );
		const idVec3 delta = trace.endpos - actionCameraOrigin;
		actionCameraOrigin +=
			delta * jkx::ActionBlendJK3MP( delta.LengthSqr( ), cvarSystem->GetCVarFloat( "timescale" ) );
		actionCameraTime = now;
	}
	// The smoothed point can lie behind a corner even when the goal is clear.
	gameLocal.TracePoint( this, trace, origin, actionCameraOrigin, MASK_SOLID, this );
	direction = origin - trace.endpos;
	if ( direction.LengthSqr( ) > 0.0f ) {
		view.vieworg  = trace.endpos;
		view.viewaxis = direction.ToAngles( ).ToMat3( );
		return true;
	}
	return false;
}

const char *jkxMultiplayerPlayer::EWebLegs( ) const {
	return jkxEWeb::Legs( *this );
}

bool jkxMultiplayerPlayer::SuppressHandWeapon( ) {
	// TryUse boards after movement. The entry tic can still reach UpdateWeapon.
	if ( CurrentMountJK3MP( ) ) {
		return true;
	}
	if ( OperatingGun( ) ) {
		if ( weapon && !weapon->IsHidden( ) ) {
			weapon->Hide( );
			gunHidWeapon = true;
		}
		return true;
	}
	if ( gunHidWeapon ) {
		if ( weapon && !spectating && !IsInVehicle( ) && health > 0 ) {
			weapon->Show( );
		}
		gunHidWeapon = false;
	}
	return false;
}

void jkxMultiplayerPlayer::LostEWeb( ) {
	spawnArgs.Delete( "has_eweb" );
	if ( gameLocal.isServer && selectedHoldable == 10 ) {
		// EWebDie clears the selected E-Web before BG_CycleInven.
		CycleAfterUseMP( 0 );
	}
}

bool jkxMultiplayerPlayer::UsingEmplaced( ) const {
	const jkxArenaEmplaced *gun = emplaced.GetEntity( );
	return gun && gun->OccupiedBy( *this );
}

void jkxMultiplayerPlayer::LeaveEmplaced( ) {
	jkxArenaEmplaced *gun = emplaced.GetEntity( );
	if ( gun && gun->OccupiedBy( *this ) ) {
		gun->Release( );
	}
	emplaced = NULL;
}

void jkxMultiplayerPlayer::EmplacedCommand( idPhysics_Player &physics, usercmd_t &cmd ) {
	const bool academy		  = GetGameTitle( ) == jkx::GAME_JK3;
	float	   groundDistance = 0;
	if ( academy && !physics.HasWalkableSupport( ) ) {
		trace_t		 trace;
		const idVec3 origin = physics.GetOrigin( );
		gameLocal.TraceBounds( this, trace, origin, origin - idVec3( 0, 0, 4096 ), physics.GetBounds( ), MASK_SOLID,
							   this );
		groundDistance = ( trace.endpos - origin ).Length( );
	}
	if ( jkx::EmplacedExitMP( academy, cmd.forwardmove, groundDistance ) ) {
		// Pmove drops emplacedIndex for the remaining commands in this
		// replay. The next installed snapshot can restore a rejected exit.
		LeaveEmplaced( );
		return;
	}
	cmd.forwardmove = 0;
	cmd.rightmove	= 0;
	cmd.upmove		= 0;
	emplaced.GetEntity( )->Command( *this, cmd );
	cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
}

#include "../jk3mp/Dispenser.inl"

jkxMount *jkxMultiplayerPlayer::CurrentMountJK3MP( ) const {
	if ( !IsInVehicle( ) || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return NULL;
	}
	rvVehicle *vehicle = vehicleController.GetVehicle( );
	return vehicle && vehicle->IsType( jkxMount::Type ) ? static_cast<jkxMount *>( vehicle ) : NULL;
}

bool jkxMultiplayerPlayer::CanBoardJK3MP( const jkxMount &mount ) const {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ||
		 GetGameTitle( ) != jkx::GAME_JK3 || mount.GetGameTitle( ) != jkx::GAME_JK3 ||
		 GetInstance( ) != mount.GetInstance( ) || health <= 0 || spectating || noclip || FallingToDeath( ) ||
		 IsInVehicle( ) || OperatingGun( ) || predicted.jetpack.active || predicted.usingBinoculars ||
		 predicted.scope.active || gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ) {
		return false;
	}
	// TryUse applies the vehicle's team restriction even outside Siege.
	const int side = mount.spawnArgs.GetInt( "teamuser", mount.spawnArgs.GetString( "alliedTeam", "0" ) );
	return !gameLocal.IsTeamGame( ) || !side || ( side == 1 && team == TEAM_MARINE ) ||
		   ( side == 2 && team == TEAM_STROGG );
}

static void EjectForceRiderJK3MP( jkxMultiplayerPlayer &target, bool grip, int rank, float distance ) {
	if ( !gameLocal.isServer || !jkx::EjectRiderJK3MP( grip, rank, distance, target.KnockedDown( ) ) ) {
		return;
	}
	const jkxMount *mount = target.CurrentMountJK3MP( );
	if ( !mount || !mount->OwnsSeatMP( target ) ) {
		return;
	}
	const char *type = mount->spawnArgs.GetString( "veh_type" );
	if ( !idStr::Icmp( type, "VH_SPEEDER" ) || !idStr::Icmp( type, "VH_ANIMAL" ) ) {
		// A blocked exit does not cancel the successful cast.
		target.ExitVehicle( false );
	}
}

bool jkxMultiplayerPlayer::RiderHullJK3MP( idEntity *mount, idClipModel &body, const idVec3 &position ) {
	const bool riding =
		mount && mount->IsType( jkxMount::Type ) && health > 0 && !spectating && GetGameTitle( ) == jkx::GAME_JK3;
	const char *type	= riding ? mount->spawnArgs.GetString( "veh_type" ) : "";
	const bool	exposed = riding && ( !idStr::Icmp( type, "VH_SPEEDER" ) || !idStr::Icmp( type, "VH_ANIMAL" ) );
	if ( !exposed && !riderHull ) {
		return riding;
	}
	// Native binding bypasses CheckDuck. Keep the standing hull available
	// for each seat test even when the previous one disabled collision.
	const float	   radius = exposed ? 16.0f : 15.0f;
	const idBounds bounds( idVec3( -radius, -radius, 0 ), idVec3( radius, radius, MovementHullHeight( false ) ) );
	if ( body.GetBounds( ) != bounds ) {
		body.LoadModel( idTraceModel( bounds ), NULL );
	}
	bool blocked = false;
	if ( exposed ) {
		trace_t trace;
		gameLocal.Translation( this, trace, position, position, &body, mat3_identity, MASK_PLAYERSOLID, mount, this );
		blocked = trace.fraction < 1.0f;
	}
	riderHull		= exposed;
	riderSolidUntil = jkx::RiderSolidDeadlineJK3MP( exposed, blocked, gameLocal.time, riderSolidUntil );
	if ( riderSolidUntil ) {
		if ( body.GetContents( ) ) {
			riderContents = body.GetContents( );
			body.SetContents( 0 );
		}
	} else if ( riderContents ) {
		if ( !body.GetContents( ) && health > 0 && !spectating ) {
			body.SetContents( riderContents );
		}
		riderContents = 0;
	}
	return riding;
}

bool jkxMultiplayerPlayer::RiderSeatJK3MP( ) const {
	const jkxMount *mount = CurrentMountJK3MP( );
	if ( !mount || !mount->OwnsSeatMP( *this ) || mount->health <= 0 || FallingToDeath( ) ||
		 mount->GetNumPositions( ) != 1 || !mount->GetPosition( 0 )->fl.driverVisible ||
		 mount->GetPosition( 0 )->GetDriver( ) != this ||
		 gameLocal.time < mount->spawnArgs.GetInt( "boardingUntil" ) ) {
		return false;
	}
	const char *type = mount->spawnArgs.GetString( "veh_type" );
	return !idStr::Icmp( type, "VH_SPEEDER" ) || !idStr::Icmp( type, "VH_ANIMAL" );
}

bool jkxMultiplayerPlayer::SpeederGunJK3MP( ) const {
	// G_CheapWeaponFire only excludes the primary gun on a speeder.
	return GetCurrentWeapon( ) == 12 || ( GetCurrentWeapon( ) == 2 && !spawnArgs.GetBool( "saber_active", "1" ) );
}

void jkxMultiplayerPlayer::LinkWeaponsJK3MP( ) {
	jkxMount *mount = CurrentMountJK3MP( );
	if ( !mount || !mount->OwnsSeatMP( *this ) || mount->health <= 0 || FallingToDeath( ) ||
		 !jkx::ItemButtonEdgeMP( itemHeld, jkx::linkWeaponsJK3MP ) ) {
		return;
	}
	if ( gameLocal.isServer && gameLocal.time >= mount->spawnArgs.GetInt( "boardingUntil" ) ) {
		mount->ToggleWeaponsJK3MP( );
	}
}

bool jkxMultiplayerPlayer::ReplayRiderSaberJK3MP( ) {
	jkxMount *mount = CurrentMountJK3MP( );
	return mount && !IsLocalClient( ) && mount->ReplayRiderStrikeJK3MP( *GetAnimator( ), true );
}

bool jkxMultiplayerPlayer::RiderWeaponJK3MP( jkxMount &mount, bool animal, const char *pose, const usercmd_t &input ) {
	if ( !RiderSeatJK3MP( ) || CurrentMountJK3MP( ) != &mount || !weapon ) {
		return false;
	}
	if ( gameLocal.isClient && !gameLocal.isNewFrame ) {
		return true;
	}
	const int  slot	  = GetCurrentWeapon( );
	const bool active = slot == 2 && spawnArgs.GetBool( "saber_active", "1" );
	if ( !active && mount.spawnArgs.GetBool( "riderSaber" ) ) {
		if ( weapon->IsType( jkxWeaponSaber::Type ) ) {
			static_cast<jkxWeaponSaber *>( weapon )->EndRiderAttack( );
		}
		mount.spawnArgs.Delete( "riderSaber" );
	}
	if ( WeaponDropping( ) || WeaponRaising( ) ) {
		return false;
	}
	const bool alternate = ( input.buttons & BUTTON_ZOOM ) != 0;
	const bool attack = ( !gameLocal.isClient || IsLocalClient( ) ) && mount.IsShootingEnabled( ) &&
						GetCurrentWeapon( ) == GetIdealWeapon( ) && !WeaponJustRaised( ) && WeaponIsEnabled( ) &&
						!gameLocal.inCinematic && !itemHeld && !WeaponHandActive( ) && !weaponHand.pending &&
						itemPressFrame != gameLocal.framenum &&
						( !gameLocal.mpGame.GetGameState( ) || !gameLocal.mpGame.GetGameState( )->WeaponsLocked( ) ) &&
						( ( input.buttons & BUTTON_ATTACK ) || ( slot == 1 && alternate ) );
	if ( active && weapon->IsType( jkxWeaponSaber::Type ) ) {
		if ( static_cast<jkxWeaponSaber *>( weapon )->RiderAttack( animal, pose, attack, input.rightmove,
																   mount.spawnArgs.GetBool( "trace_vehicle" ) ) ) {
			mount.spawnArgs.SetBool( "riderSaber", true );
			if ( gameLocal.isServer && attack ) {
				mount.RecordRiderStrikeJK3MP( *GetAnimator( )->CurrentAnim( ANIMCHANNEL_ALL ),
											  jkx::RiderStrikeJK3MP( true, input.rightmove ) );
			}
			return true;
		}
	}
	if ( slot != 1 ) {
		return false;
	}
	// FireWeapon keeps pilot pitch but offsets vehicle yaw for a broadside.
	// Both fire modes use the current command even if the last pose persists.
	if ( !spawnArgs.GetBool( "script_hidden" ) ) {
		weapon->ShowWorldModel( );
	}
	const idAngles aim( viewAngles.pitch, jkx::RiderYawJK3MP( mount.GetAxis( )[ 0 ].ToYaw( ), input.rightmove ), 0.0f );
	const bool	   fired   = weapon->RiderBlasterJK3( aim.ToForward( ), attack, alternate );
	idAnimator	  &rider   = *GetAnimator( );
	if ( gameLocal.isClient && !IsLocalClient( ) && mount.ReplayRiderStrikeJK3MP( rider, false ) ) {
		return true;
	}
	idAnimBlend	  *current = rider.CurrentAnim( ANIMCHANNEL_ALL );
	const char	  *prefix  = animal ? "BOTH_VT_" : "BOTH_VS_";
	const int	   strike  = jkx::RiderStrikeJK3MP( false, input.rightmove );
	const bool	   reverse = mount.Speed( ) < 0;
	const char *name = fired ? jkx::RiderStrikeNameJK3MP( animal, strike ) : reverse ? pose : va( "%sIDLE_G", prefix );
	const int	   clip	   = rider.GetAnim( name );
	if ( clip && fired ) {
		rider.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 200 );
		mount.RecordRiderStrikeJK3MP( *rider.CurrentAnim( ANIMCHANNEL_ALL ), strike );
	} else if ( clip && current->AnimNum( ) != clip && current->GetEndTime( ) <= gameLocal.time ) {
		rider.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, reverse ? 600 : 0 );
	}
	return true;
}

void jkxMultiplayerPlayer::MountCommandJK3MP( jkxMount &mount, usercmd_t &cmd ) {
	if ( vehicleController.GetPosition( ) > 0 ) {
		cmd.forwardmove = 0;
		cmd.rightmove	= 0;
		cmd.upmove		= 0;
		cmd.buttons &= BUTTON_USE;
	} else if ( gameLocal.isNewFrame && gameLocal.GetLocalPlayer( ) == this ) {
		// ClientPredictionThink dispatches local impulses before this branch.
		// A listen host bypasses EvaluateControls for the entire ride.
		if ( gameLocal.isServer && ( ( cmd.flags ^ oldFlags ) & UCF_IMPULSE_SEQUENCE ) &&
			 ( cmd.impulse <= IMPULSE_12 || cmd.impulse == IMPULSE_14 || cmd.impulse == IMPULSE_15 ) ) {
			PerformImpulse( cmd.impulse );
		}
		oldFlags = cmd.flags;
		const bool pressed =
			jkx::ItemButtonDownMP( itemAwaitRelease, itemTap || ( cmd.flags & UCF_USE_ITEM ), PrimaryHeldMP( *this ) );
		itemTap = false;
		if ( pressed != itemHeld ) {
			PerformImpulse( pressed ? jkx::linkWeaponsJK3MP : jkx::releaseItemImpulse );
		}
	}
	// FighterNPC consumes lift, brakes and boost before the seat clears
	// jump. UpdateRider only uses jump and roll to eject exposed riders.
	const bool fighter = mount.Fighter( );
	const int  up	   = cmd.upmove;
	if ( !fighter ) {
		cmd.upmove = 0;
	}
	const bool use = jkx::UseReadyMP( gameLocal.time, useDelay, ( cmd.buttons & BUTTON_USE ) != 0 );
	cmd.buttons &= ~BUTTON_USE;
	if ( !gameLocal.isServer ) {
		return;
	}
	if ( use ) {
		useDelay = gameLocal.time + 100;
	}
	if ( gameLocal.time < mount.spawnArgs.GetInt( "boardingUntil" ) || mount.health <= 0 || health <= 0 || spectating ||
		 FallingToDeath( ) || mount.GetInstance( ) != GetInstance( ) ) {
		return;
	}
	// TryUse can release any vehicle. Walkers and fighters require Use.
	const bool walker = !idStr::Icmp( mount.spawnArgs.GetString( "veh_type" ), "VH_WALKER" );
	if ( !use && ( !up || walker || fighter ) ) {
		return;
	}
	const idVec3 velocity = mount.GetPhysics( )->GetLinearVelocity( );
	const bool			   flying	= mount.spawnArgs.GetBool( "vehFlying" );
	const bool			   roll		= !use && up < 0;
	const jkx::ejectSide_t side		= jkx::EjectRollJK3MP( cmd.forwardmove, cmd.rightmove );
	if ( roll ) {
		spawnArgs.SetInt( "ejectSide", int( side ) );
	}
	const bool leftSeat = ExitVehicle( false ) && !IsInVehicle( );
	spawnArgs.Delete( "ejectSide" );
	if ( !leftSeat ) {
		return;
	}
	if ( !use && up > 0 ) {
		idVec3 launch = velocity * 0.5f;
		launch.z += jkx::normalJumpVelocity;
		GetPhysics( )->SetLinearVelocity( launch );
		predicted.jumpHeld = true;
		predicted.jumpStart			= GetPhysics( )->GetOrigin( ) * -GetPhysics( )->GetGravityNormal( );
		const int			  index = GetSoundEmitter( );
		const idSoundEmitter *voice = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
		if ( !voice || !voice->CurrentlyPlaying( SND_CHANNEL_VOICE ) ) {
			StartSound( "snd_jump", SND_CHANNEL_VOICE, 0, true, NULL );
		}
	} else if ( roll && !flying ) {
		// UpdateRider rolls only after a successful exit. Its sideways
		// preference differs from PM_TryRoll on diagonal commands.
		GetPhysics( )->SetLinearVelocity( velocity * 0.25f );
		const jkx::jumpMove_t move	   = side == jkx::ejectSide_t::Left	   ? jkx::jumpMove_t::RollLeft
										 : side == jkx::ejectSide_t::Right ? jkx::jumpMove_t::RollRight
										 : side == jkx::ejectSide_t::Front ? jkx::jumpMove_t::RollForward
																		   : jkx::jumpMove_t::RollBack;
		const int			  duration = JumpMoveLengthMP( animator, move );
		if ( duration > 0 ) {
			StartJumpMove( move );
			predicted.jumpLegsOnly = false;
			predicted.jumping	   = false;
			predicted.levitating   = false;
			spawnArgs.SetInt( "roll_direction", int( move ) - int( jkx::jumpMove_t::RollForward ) );
			spawnArgs.SetInt( "roll_until", gameLocal.time + JumpLegDuration( duration ) );
			usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		}
	}
}

void jkxMultiplayerPlayer::TryUse( const usercmd_t &cmd ) {
	const int now = gameLocal.time;
	if ( !gameLocal.isServer || !jkx::UseReadyMP( now, useDelay, ( cmd.buttons & BUTTON_USE ) != 0 ) ) {
		return;
	}
	useDelay		   = now + 100;
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool siege   = academy && jkx::SiegeJK3MP( );
	if ( siege ) {
		const mpGameState_t state =
			gameLocal.mpGame.GetGameState( ) ? gameLocal.mpGame.GetGameState( )->GetMPGameState( ) : INACTIVE;
		if ( state != GAMEON && state != SUDDENDEATH ) {
			return;
		}
	}
	if ( OperatingGun( ) || ( academy && ( IsInVehicle( ) || !UseButtonReadyJK3MP( ) ) ) ) {
		return;
	}
	// A running pack owns Use even when a target is in range.
	if ( academy && predicted.jetpack.active ) {
		predicted.jetpack.Toggle( now, predicted.grippedUntil >= now, FallingToDeath( ) );
		return;
	}
	trace_t		 trace;
	const idVec3 eye  = CommandEyePosition( );
	const int	 mask = MASK_OPAQUE | MASK_SHOT_BOUNDINGBOX | CONTENTS_ITEMCLIP | CONTENTS_CORPSE;
	gameLocal.TracePoint( this, trace, eye, eye + viewAngles.ToForward( ) * 64.0f, mask, this );
	const int number = trace.fraction < 1.0f ? trace.c.entityNum : ENTITYNUM_NONE;
	idEntity *target =
		number >= ( academy ? 0 : 1 ) && number < ENTITYNUM_MAX_NORMAL ? gameLocal.entities[ number ] : NULL;
	if ( target && target->GetInstance( ) != GetInstance( ) ) {
		target = NULL;
	}
	// TryUse consumes an unzoomed vehicle attempt even when boarding fails.
	// Looking through the scope or binoculars leaves the repair path open.
	if ( academy && target && target->IsType( jkxMount::Type ) &&
		 jkx::UseToBoardJK3MP( predicted.scope.active, predicted.usingBinoculars ) ) {
		jkxMount &mount = *static_cast<jkxMount *>( target );
		if ( CanBoardJK3MP( mount ) ) {
			EnterVehicle( &mount );
		}
		return;
	}
	if ( academy && hasDispenser && target && target->IsType( jkxMultiplayerPlayer::Type ) &&
		 UseDispenserOnJK3MP( *static_cast<jkxMultiplayerPlayer *>( target ) ) ) {
		return;
	}
	const int  side = team == TEAM_MARINE ? 1 : 2;
	const bool valid =
		target &&
		jkx::CanUseBrushMP( academy && target->IsType( jkxUsable::Type ), target->IsHidden( ),
							target->spawnArgs.GetBool( "use_disabled" ) ) &&
		target->RespondsTo( EV_Activate ) &&
		jkx::ValidUseTargetMP( academy, target->fl.usable, target->IsUseInactive( ), siege,
							   target->spawnArgs.GetInt( "alliedTeam" ), side, g_ff_objectives.GetBool( ) );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_USE slot=%d time=%d target=%d valid=%d eye=(%s) aim=(%s) end=(%s)\n", entityNumber, now,
						  number, int( valid ), eye.ToString( 2 ), viewAngles.ToString( 2 ),
						  trace.endpos.ToString( 2 ) );
	}
	if ( valid ) {
		if ( academy ) {
			HoldUseButtonJK3MP( );
		}
		target->ProcessEvent( &EV_Activate, this );
		return;
	}
	// TryHeal follows ordinary use. It tests the class name, not alliedTeam
	// or the brush's player-usable bit.
	if ( siege && target ) {
		bool healed = false;
		if ( ( target->IsType( jkxSiegeBrush::Type ) || target->IsType( jkxSiegeItem::Type ) ) &&
			 target->spawnArgs.GetInt( "showhealth" ) ) {
			healed = jkx::TryHealJK3MP( *this, *target, target->spawnArgs.GetInt( "health" ) );
		} else if ( target->IsType( jkxMount::Type ) && target->spawnArgs.GetInt( "showhealth" ) ) {
			healed = jkx::TryHealJK3MP( *this, *target, static_cast<jkxMount *>( target )->MaxHealth( ) );
		} else if ( target->IsType( jkxArenaTurret::Type ) ) {
			healed = static_cast<jkxArenaTurret *>( target )->TryHeal( *this );
		} else if ( target->IsType( jkxArenaEmplaced::Type ) ) {
			healed = static_cast<jkxArenaEmplaced *>( target )->TryHeal( *this );
		}
		if ( healed ) {
			return;
		}
	}
	// Starting a pack via Use requires open air and no targeted interaction.
	if ( academy && predicted.jetpack.carried &&
		 !static_cast<idPhysics_Player *>( GetPlayerPhysics( ) )->HasWalkableSupport( ) ) {
		predicted.jetpack.Toggle( now, predicted.grippedUntil >= now, FallingToDeath( ) );
		return;
	}
	if ( academy && hasAmmoDispenser ) {
		TossAmmoJK3MP( );
	}
}

static bool SpinningSaberMP( const char *clip, bool academy );
static bool SaberAttackMP( jkx::saberMoveName_t move, bool academy );

// An instance change can precede respawn. Bind every cached movement
// decision to the same arena as the Force selection on this command.
bool jkxMultiplayerPlayer::OwnsCommandMP( const rollGait_t &sample, int frame ) const {
	return jkx::ForceCommandMatchesMP( frame, predicted.life, GetInstance( ), sample.frame, sample.life, sample.arena );
}

// PM_LegsSlopeBackTransition clears velocity even on a tick which
// holds the same pose. Replay the original decision, not the current
// animator, and respect corrected ground contact after a snapshot.
void jkxMultiplayerPlayer::StopOnSlopeReturn( idPhysics_Player &physics, bool returning ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || ( gameLocal.isClient && !IsLocalClient( ) ) || health <= 0 || spectating ||
		 noclip || predicted.lifted || jkx::KnockedDown( predicted.hand ) || jkx::InRollMP( predicted.jumpMove ) ) {
		return;
	}
	rollGait_t &gait = rollGaits[ gameLocal.framenum % 256 ];
	if ( !OwnsCommandMP( gait, gameLocal.framenum ) ) {
		return;
	}
	if ( !gameLocal.isClient || gameLocal.isNewFrame ) {
		gait.slopeStop = returning;
	}
	if ( gait.slopeStop && jkx::SlopeTransitionMP( usercmd.forwardmove || usercmd.rightmove,
												   physics.GetLinearVelocity( ).ToVec2( ).LengthSqr( ),
												   physics.HasWalkableSupport( ), physics.IsCrouching( ) ) ) {
		physics.SetLinearVelocity( vec3_origin );
	}
}

bool jkxMultiplayerPlayer::PushOffMP( idPhysics_Player &physics, usercmd_t &cmd, bool grounded, bool held ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool blocked = health <= 0 || spectating || noclip || gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ||
						 ( gameLocal.isClient && !IsLocalClient( ) ) || FallingToDeath( ) || OperatingGun( ) ||
						 predicted.rejected.jump || predicted.rejected.SpawnHeld( PrimaryHeldMP( *this ) ) ||
						 predicted.lifted || jkx::KnockedDown( predicted.hand ) ||
						 ( jkx::InRollMP( predicted.jumpMove ) && gameLocal.time < spawnArgs.GetInt( "roll_until" ) );
	const jkx::pushOffMP_t action = jkx::PushOffCommandMP( academy, grounded, cmd.upmove, held, blocked );
	if ( action == jkx::pushOffMP_t::Reject ) {
		return false;
	}
	// Clear upmove so command scaling does not reduce running speed.
	cmd.upmove = 0;
	if ( action == jkx::pushOffMP_t::ClearUp ) {
		return false;
	}
	const idVec3 forward = viewAngles.ToForward( );
	trace_t		 trace;
	physics.ClipTranslation( trace, forward * -8.0f, NULL );
	const float speed = jkx::PushOffSpeedMP( trace.fraction );
	if ( speed > 0.0f ) {
		physics.SetLinearVelocity( physics.GetLinearVelocity( ) + forward * speed );
		StartJumpMove( jkx::jumpMove_t::ForceForward );
		predicted.jumpLegsOnly = true;
	}
	// Airborne pushes do not latch the jump button or issue EV_JUMP.
	return grounded;
}

// WP_ForcePowersUpdate is independent of PMove. A manned weapon or
// involuntary movement alone does not stop the reserve clock.
void jkxMultiplayerPlayer::RegenerateForceMP( bool special, int prePower ) {
	if ( !jkx::SpeedActive( gameLocal.time, predicted.speedUntil ) ) {
		predicted.speedUntil = 0;
	}
	// Both WP_ForcePowersUpdate paths allow regeneration during solo
	// Drain. Only a paid ray or arc advances its regeneration deadline.
	const bool blocked = predicted.enhancement.Active( ) || predicted.levitating ||
						 jkx::TrickActiveMP( predicted.trickUntil, gameLocal.time ) || predicted.seeingUntil ||
						 predicted.speedUntil || predicted.flight.rank || predicted.gripUntil ||
						 predicted.lightningUntil;
	const int  base	   = gameLocal.serverInfo.GetInt( "g_forceRegenTime", "200" );
	const bool unlimited = jkx::HolocronMP( ) && !gameLocal.serverInfo.GetInt( "g_maxHolocronCarry" );
	const int  pulse	 = unlimited ? jkx::HolocronPulseMP( holocronBits ) : isJediMaster ? 4 : 1;
	const bool boon		 = !unlimited && HasForceBoon( );
	if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		const bool lone =
			rvDuelGameState::PowerDuel( ) &&
			static_cast<rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) )->GetContender( 0 ) == entityNumber;
		const int interval = jkx::ForceRegenIntervalJK3MP(
			base, lone, gameLocal.mpGame.GetWins( entityNumber ), gameLocal.serverInfo.GetInt( "duel_fraglimit", "10" ),
			jkx::SiegeJK3MP( ) && spawnArgs.GetBool( "siege_fast_regen" ), ForceLimitedJK3MP( ) );
		const int gained = jkx::RegenerateForceJK3MP( gameLocal.time, interval, blocked || special, boon,
													  predicted.forceRegenTime, predicted.forcePower, pulse );
		if ( gained && gameLocal.isNewFrame && d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_REGEN slot=%d time=%d interval=%d next=%d energy=%d gain=%d\n", entityNumber,
							  gameLocal.time, interval, predicted.forceRegenTime, predicted.forcePower, gained );
		}
	} else {
		jkx::RegenerateForceJK2MP( gameLocal.time, base, blocked, boon, predicted.forceRegenTime, predicted.forcePower,
								   pulse );
	}
	predicted.forcePower = jkx::ForceBoonReserveMP( prePower, predicted.forcePower );
}

void jkxMultiplayerPlayer::BeginMove( idPhysics_Player &physics, usercmd_t &cmd ) {
	commandRandom.Begin( cmd.gameTime );
	UpdateHackingJK3MP( ( cmd.buttons & BUTTON_USE ) != 0 );
	UpdatePrivateDuelMP( );
	if ( jkx::DuelCountdownMP( spawnArgs.GetInt( "privateDuelUntil" ), gameLocal.time ) ) {
		if ( spawnArgs.GetInt( "privateDuelOpponent" ) ) {
			cmd.forwardmove = 0;
			cmd.rightmove	= 0;
			cmd.upmove		= 0;
		}
		if ( !spawnArgs.GetBool( "saber_active", "1" ) ) {
			cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		}
	}
	stepSupported = physics.HasWalkableSupport( );
	stepVelocity  = physics.GetLinearVelocity( ) * -physics.GetGravityNormal( );
	stepWater	  = physics.GetWaterLevel( );
	if ( stepSupported && ( !gameLocal.isClient || IsLocalClient( ) ) ) {
		// Pmove clears the previous takeoff at its initial ground trace,
		// after the previous frame's landing used it for damage.
		predicted.jumpStart = -24.0f;
	}
	if ( !gameLocal.isClient || ( IsLocalClient( ) && gameLocal.isNewFrame ) ) {
		rollGait_t &gait = rollGaits[ gameLocal.framenum % 256 ];
		gait.launchTime		= -1;
		gait.itemPress		= { };
		gait.forceSelection = -1;
		gait.arena			= GetInstance( );
		gait.frame			= gameLocal.framenum;
		gait.commandTime	= cmd.gameTime;
		gait.life		 = predicted.life;
		gait.slopeStop	 = false;
		const char *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
		// Preserve the current legs and saber decision on command replay.
		const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
		const jkx::flipPoseMP_t	 pose	 = jkx::FlipPoseMP( legs, variant == jkx::gameVariant_t::JK3MP );
		gait.directFlip					 = pose.direct;
		gait.allowRebound				 = pose.allowRebound;
		gait.jumpBlocked				 = pose.special || jkx::SpecialAttackForVariant( legs, variant );
		gait.forwardAir	 = !idStr::Icmp( legs, "BOTH_JUMP1" ) || !idStr::Icmp( legs, "BOTH_INAIR1" );
		gait.running					 = jkx::RunningAnim( legs, variant );
		gait.rolling	   = !idStr::Icmpn( legs, "BOTH_ROLL_", 10 );
		const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
		gait.busy = SpinningSaberMP( legs, academy ) ||
					jkx::SpecialAttackForVariant( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
												  jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) );
		gait.starting	   = false;
		gait.paired		   = false;
		gait.soulCal	   = 0;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			const jkxSaberMoveController &moves = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
			gait.paired							= moves.Paired( ) || moves.LockWeaponUntil( ) > gameLocal.time;
			if ( moves.StartTime( ) <= gameLocal.time && gameLocal.time < moves.EndTime( ) ) {
				const jkx::saberMoveName_t move = moves.Current( );
				gait.jumpBlocked =
					gait.jumpBlocked || ( academy ? jkx::SaberInSpecialJK3MP( move )
												  : move >= jkx::LS_A_BACKSTAB && move <= jkx::LS_A_FLIP_SLASH );
				gait.starting					= move >= jkx::LS_S_TL2BR && move <= jkx::LS_S_T2B;
				gait.busy						= gait.busy || SaberAttackMP( move, academy );
				if ( move == jkx::LS_STAFF_SOULCAL ) {
					gait.soulCal = moves.EndTime( ) - gameLocal.time;
				}
			}
		}
	}
	// A neutralized move can return before RunHeldPowers even on replay.
	if ( !gameLocal.isClient || IsLocalClient( ) ) {
		rollGait_t &sample = rollGaits[ gameLocal.framenum % 256 ];
		sample.needRelease = false;
		sample.jumpCharge  = 0.0f;
		sample.jumpAddTime = 0;
	}
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	bool	   special = false;
	forceKickFlip	   = NULL;
	if ( academy ) {
		if ( predicted.grippedUntil >= gameLocal.time || FallingToDeath( ) ) {
			predicted.jetpack.active = false;
		}
		predicted.jetpack.Update( gameLocal.time, cmd.upmove > 0, health > 0 && !spectating && !noclip );
		UpdateCloakJK3MP( );
	}
	if ( health <= 0 || spectating || noclip || gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ) {
		if ( health <= 0 && predicted.style.saberCycleQueue && ( !gameLocal.isClient || IsLocalClient( ) ) ) {
			const mpGameState_t state =
				gameLocal.mpGame.GetGameState( ) ? gameLocal.mpGame.GetGameState( )->GetMPGameState( ) : INACTIVE;
			predicted.style.UpdateAfterDeath( spectating,
											  state == INACTIVE || state == GAMEREVIEW || state == NEXTGAME );
		}
		if ( academy ) {
			predicted.forceRegenTime = gameLocal.time;
		}
		StopActivePowersMP( );
		return;
	}
	grappleForward = cmd.forwardmove;
	if ( GrappleUntilMP( ) ) {
		cmd.forwardmove = 0;
		cmd.rightmove	= 0;
		cmd.upmove		= 0;
		cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	}
	if ( academy ) {
		UpdateSpace( physics );
	}
	StopIneligibleForceMP( );
	UpdateMindTrickEnts( );
	const int prePower = HasForceBoon( ) ? predicted.forcePower : 0;
	UpdateEnhancementMP( );
	if ( GripCrippledJK3MP( ) ) {
		// Academy keeps the blade off throughout the lingering cripple,
		// retrying the toggle after a busy hand or weapon has recovered.
		cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		if ( !gameLocal.isClient && weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
			 spawnArgs.GetBool( "saber_active", "1" ) && !WeaponHandActive( ) && !SaberBusy( ) && !WeaponDropping( ) &&
			 !WeaponRaising( ) && !jkxSaberMoveController::IsPaired( this ) ) {
			if ( weapon->GetNextAttackTime( ) <= gameLocal.time &&
				 static_cast<jkxWeaponSaber *>( weapon )->SetSaberActive( false ) ) {
				weapon->nextAttackTime = gameLocal.time + 400;
			}
		}
	}
	if ( !gameLocal.isClient && jkx::GripSoundDueMP( predicted.grippedUntil, gameLocal.time, gripSoundTime ) ) {
		StartSoundShader( declManager->FindSound( "jkx/jk2/force/grip" ), SND_CHANNEL_BODY, 0, true, NULL );
	}
	if ( FallingToDeath( ) ) {
		// Pmove consumes a neutral command until this life ends.
		forceButtonNeedRelease	  = false;
		cmd.forwardmove			  = 0;
		cmd.rightmove			  = 0;
		cmd.upmove				  = 0;
		cmd.buttons				  = 0;
		usercmd.buttons			  = 0;
		predicted.scope			  = { };
		predicted.usingBinoculars = false;
		return;
	}
	// Outcast traces before Pmove. Academy deliberately waits until after it.
	if ( !academy ) {
		TryUse( cmd );
	} else if ( buttonHold.Active( predicted.life, gameLocal.time ) ) {
		cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		SendButtonHoldJK3MP( );
	}
	const float gravity = physics.GetGravity( ).Length( );
	physics.SetMaxJumpHeight( gravity > 0 ? jkx::normalJumpVelocity * jkx::normalJumpVelocity / ( 2 * gravity )
										  : 0.0f );
	physics.SetMaxStepHeight( 18.0f );
	const bool held = predicted.rejected.attack && predicted.rejected.SpawnHeld( PrimaryHeldMP( *this ) );
	if ( !gameLocal.isClient && !held && d_rejectFirstInput.GetBool( ) && d_predictionLog.GetBool( ) &&
		 cvarSystem->GetCVarBool( "net_allowCheats" ) ) {
		RejectFirstInput( cmd );
	}
	predicted.rejected.Update( cmd.upmove >= 10, held || ( cmd.buttons & BUTTON_ATTACK ) != 0 );
	if ( predicted.rejected.jump || ( held && cmd.upmove > 0 ) ) {
		cmd.upmove	   = 0;
		usercmd.upmove = 0;
	}
	if ( predicted.rejected.attack ) {
		// In both games PM_WeaponLightsaber handles throws before
		// checking the latch. Ordinary PM_Weapon gates both attacks.
		const int blocked = held && ( !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ) ? BUTTON_ATTACK | BUTTON_ZOOM
																						   : BUTTON_ATTACK;
		cmd.buttons &= ~blocked;
		usercmd.buttons &= ~blocked;
		if ( held && gameLocal.isNewFrame && d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_SPAWN_PRESS slot=%d life=%d frame=%d up=%d attack=%d\n", entityNumber,
							  predicted.life, gameLocal.framenum, int( cmd.upmove ),
							  int( cmd.buttons & BUTTON_ATTACK ) );
		}
	}
	if ( gameLocal.isClient && !IsLocalClient( ) ) {
		return;
	}
	if ( UsingEmplaced( ) ) {
		// Academy forbids casts at an emplaced weapon. Outcast keeps
		// processing the Force buttons independently of turret movement.
		RunHeldPowers( cmd );
		RegenerateForceMP( false, 0 );
		EmplacedCommand( physics, cmd );
		return;
	}
	if ( academy && jkxEWeb::Active( *this ) ) {
		RunHeldPowers( cmd );
		RegenerateForceMP( false, 0 );
		jkxEWeb::Command( *this, cmd );
		return;
	}
	if ( !jkx::GetupThrowMP( academy, predicted.hand ) ) {
		predicted.enhancement.getupPush = false;
	}
	if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
		const jkxSaberMoveController &moves = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
		// Held animation can advance beyond a replayed command. Reuse the
		// speed sample's acknowledged move or the same unacknowledged input.
		jkx::saberMoveName_t move	   = moves.Current( );
		int					 moveStart = moves.StartTime( );
		int					 moveEnd   = moves.EndTime( );
		if ( gameLocal.isClient && !gameLocal.isNewFrame ) {
			const rollGait_t		 &gait	   = rollGaits[ gameLocal.framenum % 256 ];
			const bool				  same	   = OwnsCommandMP( gait, gameLocal.framenum );
			const jkx::saberSpeedMP_t heldMove = jkx::ReplaySaberSpeedMP(
				gameLocal.time, processedCommandTime, predicted.rejected.attack, same, snapshotSaberSpeed, gait.saber );
			move	  = heldMove.move;
			moveStart = heldMove.start;
			moveEnd	  = heldMove.end;
		}
		special = academy && jkx::SaberInSpecialJK3MP( move );
		// PM_WeaponLightsaber cannot ignite from attack during holster recovery.
		// Leave attack intact while disowned: it requests retrieval.
		if ( !predicted.flight.rank && !spawnArgs.GetBool( "saber_active", "1" ) &&
			 weapon->GetNextAttackTime( ) > gameLocal.time ) {
			cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
			usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		}
		if ( moves.Paired( ) || moves.LockWeaponUntil( ) > gameLocal.time ) {
			// BG_CanUseFPNow leaves Push available during a saber lock.
			RunHeldPowers( cmd );
			RegenerateForceMP( special, 0 );
			cmd.forwardmove = 0;
			cmd.rightmove	= 0;
			cmd.upmove		= 0;
			return;
		}
		if ( academy && move == jkx::LS_ROLL_STAB ) {
			special = moveStart <= gameLocal.time && gameLocal.time < moveEnd;
			if ( special ) {
				cmd.forwardmove = 0;
				cmd.rightmove	= 0;
				cmd.upmove		= 0;
			}
		}
		bool attackHop = false;
		if ( academy && move == jkx::LS_JUMPATTACK_DUAL ) {
			const int elapsed	= gameLocal.time - moveStart;
			const int remaining = moveEnd - gameLocal.time;
			// A predicted pose can be ahead of the command being replayed.
			special = elapsed > 0 && remaining > 0;
			if ( special ) {
				const jkx::saberMotionJK3_t motion = jkx::DualJumpMotion( elapsed, remaining );
				cmd.forwardmove					   = motion.forward;
				cmd.rightmove					   = 0;
				cmd.upmove						   = 0;
				const idEntity *ground			   = physics.GetGroundEntity( );
				if ( motion.jump && physics.HasWalkableSupport( ) && ( !ground || !ground->IsType( idPlayer::Type ) ) &&
					 CanSaberJump( ) ) {
					idVec3 velocity = physics.GetLinearVelocity( );
					velocity.z		= 250.0f;
					// This is an animation-timed hop. Its cost was paid once
					// on entry, before either takeoff window opened.
					physics.SetLinearVelocity( velocity );
					predicted.jumpStart	 = physics.GetOrigin( ).z;
					predicted.jumping	 = false;
					predicted.levitating = false;
					predicted.jumpMove	 = jkx::jumpMove_t::None;
					attackHop			 = true;
				}
			}
		}
		if ( academy && ( jkx::ButterflyJK3MP( move ) || jkx::KataAttackJK3MP( move ) || jkx::StaffJumpMP( move ) ) &&
			 moveStart < gameLocal.time && moveEnd > gameLocal.time && !jkx::KnockedDown( predicted.hand ) &&
			 !predicted.lifted ) {
			const int remaining = moveEnd - gameLocal.time;
			int		  lift		= 0;
			if ( jkx::ButterflyJK3MP( move ) ) {
				const jkx::butterflyMotion_t motion = jkx::ButterflyMotionJK3MP( move, remaining );
				cmd.forwardmove						= 0;
				cmd.rightmove						= motion.right;
				cmd.upmove							= 0;
				lift								= motion.lift;
			} else if ( jkx::StaffJumpMP( move ) ) {
				cmd.forwardmove = remaining >= 100 && gameLocal.time - moveStart >= 250 ? 127 : 0;
				cmd.rightmove	= 0;
				cmd.upmove		= 0;
				lift			= remaining >= 1700 && remaining < 1800 ? 250 : 0;
			} else {
				const jkx::kataMotionMP_t motion = jkx::KataMotionJK3MP( move, remaining, cmd.forwardmove );
				cmd.forwardmove					 = motion.forward;
				cmd.rightmove					 = 0;
				cmd.upmove						 = motion.up;
				lift							 = motion.lift;
			}
			if ( lift && physics.HasWalkableSupport( ) ) {
				idVec3 velocity = physics.GetLinearVelocity( );
				velocity.z		= lift;
				physics.SetLinearVelocity( velocity );
				predicted.jumpStart = physics.GetOrigin( ).z;
				attackHop			= true;
			}
		}
		int forward = 0;
		if ( academy && moveStart < gameLocal.time && moveEnd > gameLocal.time ) {
			const int remaining = moveEnd - gameLocal.time;
			if ( jkx::KickMP( move ) || jkx::StabDownMP( move ) || move == jkx::LS_SPINATTACK ||
				 move == jkx::LS_SPINATTACK_DUAL || move == jkx::LS_A_BACKFLIP_ATK ) {
				cmd.forwardmove = jkx::StabDownMP( move ) && remaining >= 800 ? 64 : 0;
				cmd.rightmove	= 0;
				cmd.upmove		= 0;
				if ( move == jkx::LS_A_BACKFLIP_ATK && remaining > 800 && gameLocal.time - moveStart >= 400 &&
					 physics.HasWalkableSupport( ) ) {
					idVec3 velocity = idAngles( 0, viewAngles.yaw, 0 ).ToForward( ) * -100.0f;
					velocity.z		= 300.0f;
					physics.SetLinearVelocity( velocity );
					predicted.jumpStart = physics.GetOrigin( ).z;
					attackHop			= true;
				}
			}
		}
		// Academy emits EV_JUMP on each takeoff, including both dual jumps.
		// Replay can revisit the same command without a second voice cue.
		if ( attackHop ) {
			JumpCueMP( cmd.gameTime );
		}
		if ( jkx::SpecialSaberInput( move, moveStart, moveEnd, gameLocal.time, forward, academy ) ) {
			cmd.forwardmove = forward;
			cmd.rightmove	= 0;
			cmd.upmove		= 0;
			if ( gameLocal.isNewFrame && d_predictionLog.GetBool( ) ) {
				gameLocal.Printf( "JKX_SPECIAL_INPUT slot=%d time=%d move=%d forward=%d right=%d up=%d\n", entityNumber,
								  gameLocal.time, int( move ), int( cmd.forwardmove ), int( cmd.rightmove ),
								  int( cmd.upmove ) );
			}
		}
	}
	if ( academy ) {
		if ( jkx::HolocronMP( ) && !( holocronBits & ( 1 << jkx::forceLoadout_t::SaberOffense ) ) ) {
			// OpenJK resets a borrowed stance when the offense holocron is lost.
			const int paired = jkx::PairedStyleJK3MP( spawnArgs );
			predicted.style.Select( paired ? paired : 2, false );
		}
		if ( !gameLocal.isClient || !jkx::SiegeJK3MP( ) ) {
			jkx::CheckSaberStyleJK3MP( spawnArgs, predicted.style );
		}
	} else {
		// WP_ForcePowersUpdate limits Outcast's committed style again
		// when temporary offense from Enlightenment wears off.
		const int offense = ForceRank( "saber_offense" );
		if ( offense > 0 && predicted.style.saberAnimLevel > offense ) {
			predicted.style.saberAnimLevel = offense;
		}
	}
	if ( predicted.style.saberCycleQueue && !SaberBusy( ) ) {
		predicted.style.Update( false );
	}
	if ( !academy && jkx::KnockedDown( predicted.hand ) ) {
		const jkx::handExtend_t previous = predicted.hand;
		const int rise = jkx::UpdateKnockdown( predicted.hand, predicted.handUntil, gameLocal.time, cmd.upmove,
											   ForceRank( "force_jump_level" ) );
		if ( rise ) {
			idVec3 velocity = physics.GetLinearVelocity( );
			velocity.z		= rise;
			physics.SetLinearVelocity( velocity );
		}
		if ( jkx::KnockedDown( predicted.hand ) && ( cmd.buttons & BUTTON_ATTACK ) && d_predictionLog.GetBool( ) &&
			 gameLocal.isNewFrame ) {
			gameLocal.Printf( "JKX_GETUP_BLOCK slot=%d time=%d\n", entityNumber, gameLocal.time );
		}
		if ( previous != predicted.hand && d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
			gameLocal.Printf( "JKX_GETUP slot=%d time=%d until=%d rise=%d\n", entityNumber, gameLocal.time,
							  predicted.handUntil, rise );
		}
	}
	if ( academy && ( jkx::KnockedDown( predicted.hand ) || predicted.lifted ) &&
		 jkx::InVerticalWallMoveMP( predicted.jumpMove ) ) {
		predicted.jumpMove = jkx::jumpMove_t::None;
		jumpPose		   = jkx::jumpPoseMP_t( );
	}
	if ( jkx::KnockedDown( predicted.hand ) ) {
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		cmd.forwardmove = 0;
		cmd.rightmove	= 0;
		cmd.upmove		= 0;
	}
	// A held key belongs to the local player. Do not retry on prediction
	// replay or issue requests for a followed player or a server bot.
	if ( entityNumber == gameLocal.localClientNum && GetGameTitle( ) == jkx::GAME_JK2 &&
		 jkx::HeldGestureJK2MP( ( cmd.flags & UCF_GESTURE ) != 0, gameLocal.isNewFrame, gameLocal.time,
								predicted.handUntil, nextGestureRequest ) ) {
		nextGestureRequest = gameLocal.time + RELIABLE_FLOOD_EMOTE_DELAY;
		RequestTaunt( jkx::TAUNT_TAUNT );
	}
	UpdateTaunt( cmd );
	chargedLaunch	   = false;
	RunHeldPowers( cmd );
	if ( chargedLaunch ) {
		cmd.upmove = 0;
	}
	if ( predicted.lifted ) {
		// A client replays the replicated lift bit. On the server the caster
		// owns the live pair, separately from the victim's one-second sound tail.
		idActor	 *caster = gripOwner.GetEntity( );
		const int held	 = !caster ? 0
						   : caster->IsType( jkxMultiplayerPlayer::Type )
							   ? static_cast<jkxMultiplayerPlayer *>( caster )->predicted.gripTarget
							   : caster->spawnArgs.GetInt( "gripTarget" );
		if ( !gameLocal.isClient && ( !caster || held != gameLocal.GetSpawnId( this ) ) ) {
			predicted.lifted = false;
		} else {
			// PM_FLOAT uses collision-aware flight without player acceleration.
			// Only the physics movement mode changes. Keep the player hull and mask.
			physics.SetMovementType( PM_SPECTATOR );
			cmd.forwardmove		 = 0;
			cmd.rightmove		 = 0;
			cmd.upmove			 = 0;
			predicted.levitating = false;
			predicted.jumping	 = false;
			RegenerateForceMP( special, prePower );
			return;
		}
	}
	if ( predicted.levitating && physics.GetOrigin( ) * -physics.GetGravityNormal( ) < predicted.jumpStart ) {
		predicted.levitating = false;
		predicted.jumping	 = false;
	}
	RegenerateForceMP( special, prePower );
	RunSaberThrow( cmd );
	jkxSaberMoveController::UpdateFlightGuardMP( *this, predicted.flight.position,
												 predicted.flight.rank && spawnArgs.GetBool( "saber_active", "1" ) );
	if ( academy && weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
		jkxWeaponSaber				 &saber	 = *static_cast<jkxWeaponSaber *>( weapon );
		const jkxSaberMoveController &moves	 = saber.HeldMoves( );
		if ( gameLocal.isServer && health > 0 && !spectating && !predicted.flight.rank && !moves.Paired( ) ) {
			const idDict *primary = jkx::SaberDefinition( spawnArgs.GetString( "sab_primary" ) );
			if ( jkx::MissilePoseJK3MP(
					 ( !primary || primary->GetBool( "blocking", "1" ) ) && saberBlockTime <= gameLocal.time,
					 spawnArgs.GetBool( "saber_active", "1" ), SaberBusy( ) || WeaponDropping( ) || WeaponRaising( ),
					 WeaponHandActive( ),
					 ( cmd.buttons & BUTTON_ATTACK ) != 0 || jkx::SaberAttackContactJK3MP( moves.Current( ) ),
					 jkx::SpecialAttackForVariant( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
												   jkx::gameVariant_t::JK3MP ),
					 jkx::SaberInTransitionAny( moves.Current( ), true ) ) ) {
				if ( idProjectile *incoming = jkx::IncomingMissileJK3MP( *this, viewAngles.yaw ) ) {
					PlayMissileParry( SaberBlockQuadrant( incoming->GetPhysics( )->GetOrigin( ) ) );
				}
			}
		}
		const rollGait_t			 &sample = rollGaits[ gameLocal.framenum % 256 ];
		const bool replay = !gameLocal.isNewFrame && OwnsCommandMP( sample, gameLocal.framenum ) &&
							sample.launchTime == gameLocal.time && sample.launchTime > processedCommandTime &&
							!predicted.rejected.attack && !predicted.rejected.jump &&
							sample.launchMove == jkx::LS_JUMPATTACK_DUAL;
		// PM_SaberDualJumpAttackMove defers takeoff to the animation. Suppress
		// native jump input only when the forward attack can take the command.
		const bool busy = weapon->GetNextAttackTime( ) > gameLocal.time || GetCurrentWeapon( ) != GetIdealWeapon( ) ||
						  predicted.handUntil > gameLocal.time || predicted.gripUntil || predicted.lightningUntil ||
						  predicted.drainUntil;
		const bool request =
			gameLocal.isNewFrame &&
			jkx::DualJumpAttackJK3MP( SaberStyle( ), moves.Current( ), cmd.forwardmove, cmd.rightmove,
									  ( cmd.buttons & BUTTON_ATTACK ) != 0, cmd.upmove > 0 || predicted.jumpHeld,
									  physics.GetLinearVelocity( ).z, busy, predicted.forcePower );
		const int  replacement = request ? jkx::HiltAttackJK3( spawnArgs, "jumpAtkFwdMove" ) : -1;
		const bool prepared	   = request && CanSaberJump( ) && predicted.enhancement.rageRecovery < gameLocal.time &&
								 replacement != jkx::LS_NONE && replacement != jkx::LS_A_T2B &&
								 saber.PrepareDualJumpJK3MP( physics );
		if ( replay || ( prepared && SaberStyle( ) == 6 && replacement < 0 ) ) {
			cmd.upmove = 0;
		}
	}
	// The second press shares the entry restrictions. A running wall
	// adjustment and an automatic release don't require another press.
	const bool pressed =
		cmd.upmove >= 10 && !predicted.jumpHeld && physics.GetWaterLevel( ) < WATERLEVEL_WAIST && weapon &&
		( weapon->IsType( jkxWeaponSaber::Type ) || ( academy && GetCurrentWeapon( ) == 12 ) ) &&
		ForceRank( "force_jump_level" ) > 0 && ForceUse( ).CanUseFPNow( jkx::forceLoadout_t::Levitation );
	predicted.jumpHeld = cmd.upmove >= 10;
	if ( academy && predicted.jetpack.active ) {
		// PM_CheckJump suppresses ground jumps and Levitation during thrust.
		predicted.jumping	 = false;
		predicted.levitating = false;
		predicted.jumpMove	 = jkx::jumpMove_t::None;
		return;
	}
	if ( gravity == 0.0f ) {
		// CheckJump and AirMove own the directional push after command processing.
		return;
	}
	if ( jkx::KnockedDown( predicted.hand ) || jkx::InRollMP( predicted.jumpMove ) || held ) {
		return;
	}
	const int	 rank = ForceRank( "force_jump_level" );
	const idVec3 up	  = -physics.GetGravityNormal( );
	// Wall adjustment precedes PM_CheckJump, while a fresh wall launch
	// follows its periodic drain. Each charge uses the velocity at that point.
	const bool adjusting = academy && jkx::InVerticalWallMoveMP( predicted.jumpMove );
	const bool adjusted	 = adjusting && UpdateWallJK3MP( physics, cmd, pressed );
	if ( predicted.levitating ) {
		jkx::DrainJump( rank, physics.GetLinearVelocity( ) * up, gameLocal.time, predicted.forcePower,
						predicted.jumpDrainTime );
	}
	if ( chargedLaunch ) {
		return;
	}
	if ( adjusted || ( academy && !adjusting && UpdateWallJK3MP( physics, cmd, pressed ) ) ) {
		return;
	}
	if ( predicted.levitating && ( !predicted.jumping || predicted.jumpMove >= jkx::jumpMove_t::Backflip ) ) {
		AdjustAngleForWallRun( physics, cmd, pressed );
		return;
	}
	if ( !predicted.jumping || physics.OnLadder( ) || physics.GetWaterLevel( ) >= WATERLEVEL_WAIST ) {
		return;
	}
	const rollGait_t &gait	   = rollGaits[ gameLocal.framenum % 256 ];
	const bool		  sampled  = OwnsCommandMP( gait, gameLocal.framenum );
	const bool	 allowed  = jkx::JumpAscentMP( predicted.levitating, predicted.jumpCharge, sampled && gait.jumpBlocked,
											   ForceUse( ).CanUseFPNow( jkx::forceLoadout_t::Levitation ) );
	const float	 height	  = physics.GetOrigin( ) * up - predicted.jumpStart;
	const idVec3 velocity = physics.GetLinearVelocity( );
	const float	 speed	  = velocity * up;
	const bool	 rising	  = predicted.levitating;
	const float next = jkx::ForceJumpVelocity( rank, height, speed, allowed && cmd.upmove >= 10, predicted.forcePower,
											   predicted.levitating );
	if ( !rising && predicted.levitating ) {
		if ( gameLocal.isServer ) {
			StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, true, NULL );
		}
		idVec3 forward;
		idVec3 right;
		idAngles( 0, viewAngles.yaw, 0 ).ToVectors( &forward, &right, NULL );
		const float forwardSpeed = velocity * forward;
		const float rightSpeed	 = velocity * right;
		const bool	lateral		 = idMath::Fabs( rightSpeed ) > idMath::Fabs( forwardSpeed ) * 1.5f;
		const bool	noFlips = GetGameTitle( ) == jkx::GAME_JK3 && weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
							  jkx::HiltRestrictsMovementJK3( spawnArgs, "noFlips" );
		const jkx::jumpMove_t nextMove =
			jkx::JumpForDirection( rank, cmd.forwardmove, cmd.rightmove, lateral, lateral ? rightSpeed : forwardSpeed,
								   noFlips || ( sampled && gait.directFlip ) );
		if ( nextMove != jkx::jumpMove_t::None ) {
			StartJumpMove( nextMove );
		}
	}
	if ( next != speed ) {
		physics.SetLinearVelocity( velocity + up * ( next - speed ) );
	}
	if ( cmd.upmove < 10 || speed <= 0 || height < 0 ) {
		predicted.jumping = false;
	}
}

#include "SaberSpecial.inl"

bool jkxMultiplayerPlayer::CanSaberJump( ) const {
	return !predicted.jetpack.active && predicted.jumpMove == jkx::jumpMove_t::None &&
		   !jkx::KnockedDown( predicted.hand ) && !predicted.flight.rank && !predicted.lifted && health > 0 &&
		   !spectating;
}

static bool SaberTargetMP( idPlayer &actor, const idVec3 &direction, bool mirror, bool academy ) {
	return jkxSaberMoveController::SaberTargetMP( actor, direction, mirror, academy );
}

jkx::saberMoveName_t jkxMultiplayerPlayer::SaberAttackForMovementMP( int style, jkx::saberMoveName_t current,
																	 jkx::saberMoveName_t requested ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool rear	   = usercmd.forwardmove < 0 && !usercmd.rightmove;
	const bool special = academy && ( rear || style == 6 ) &&
						 jkx::SpecialAttackForVariant( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
													   jkx::gameVariant_t::JK3MP );
	if ( requested == jkx::LS_NONE ) {
		if ( usercmd.rightmove || usercmd.forwardmove ) {
			// A missed rear sweep falls back to the same overhead as forward.
			requested = jkxSaberMoveController::AttackMoveForQuad(
				jkx::SaberStrikeDirection( usercmd.forwardmove, usercmd.rightmove, jkx::SABER_R ) );
			if ( rear && !special &&
				 SaberTargetMP( *this, -idAngles( 0, viewAngles.yaw, 0 ).ToForward( ), false, academy ) ) {
				requested = jkx::RearSaberAttack( style, IsCrouching( ) || usercmd.upmove < 0, true );
			}
		} else if ( current == jkx::LS_READY && academy ) {
			// Academy's fixed overhead can be mirrored here. Outcast draws
			// its opener only after the kata check in SaberSuccessorMP.
			requested = jkx::LS_A_T2B;
		}
	}
	if ( !academy || style != 6 ) {
		return requested;
	}
	const jkx::saberMoveName_t mirror = jkx::MirrorCutJK3MP(
		requested, style, jkx::HiltRestrictsMovementJK3( spawnArgs, "noMirrorAttacks" ),
		special || jkx::SpecialAttackForVariant( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ),
												 jkx::gameVariant_t::JK3MP ) );
	if ( mirror == jkx::LS_NONE ) {
		return requested;
	}
	const idMat3 axes	   = idAngles( 0, viewAngles.yaw, viewAngles.roll ).ToMat3( );
	const idVec3 direction = mirror == jkx::LS_DUAL_LR ? -axes[ 1 ] : axes[ 0 ];
	return SaberTargetMP( *this, direction, true, true ) && SaberTargetMP( *this, -direction, true, true ) ? mirror
																										   : requested;
}

jkx::saberMoveName_t jkxMultiplayerPlayer::CartwheelAttackJK3MP( int style ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || !CanSaberJump( ) || !usercmd.rightmove || predicted.rejected.attack ||
		 predicted.rejected.jump || predicted.handUntil > gameLocal.time ||
		 ( gameLocal.isClient && !IsLocalClient( ) ) ) {
		return jkx::LS_NONE;
	}
	const idPhysics_Player &physics = *static_cast<idPhysics_Player *>( GetPlayerPhysics( ) );
	return jkx::CartwheelAttackJK3MP( style, jkx::PairedStyleJK3MP( spawnArgs ), usercmd.rightmove,
									  ( usercmd.buttons & BUTTON_ATTACK ) != 0,
									  usercmd.upmove > 0 || predicted.jumpHeld, physics.GetLinearVelocity( ).z,
									  GroundDistanceMP( ), predicted.forcePower );
}

void jkxMultiplayerPlayer::LaunchSaberAttack( jkx::saberMoveName_t move, const idVec3 &velocity ) {
	idPhysics *physics = GetPhysics( );
	// PM_SaberAttackForMovement spends the lateral attack cost and pushes
	// sideways before testing noCartwheels. Staff butterflies bypass it.
	const bool restricted =
		jkx::AerialAttackJK3MP( move ) && jkx::HiltRestrictsMovementJK3( spawnArgs, "noCartwheels" );
	idVec3 launch = velocity;
	if ( restricted ) {
		launch.z = physics->GetLinearVelocity( ).z;
	}
	predicted.forcePower = Max( 0, predicted.forcePower - saberSpecialCost );
	if ( launch != vec3_origin ) {
		physics->SetLinearVelocity( launch );
		if ( jkx::SaberLaunchVoiceMP( move, GetGameTitle( ) == jkx::GAME_JK3, restricted ) ) {
			JumpCueMP( usercmd.gameTime );
		}
	}
	// Raven's MP PM_SaberJumpAttackMove records takeoff height so returning to
	// the same height costs no fall damage. A ground lunge keeps the old reference.
	if ( launch != vec3_origin && move != jkx::LS_A_LUNGE && move != jkx::LS_A_BACKFLIP_ATK && !restricted ) {
		predicted.jumpStart	 = physics->GetOrigin( ) * -physics->GetGravityNormal( );
		predicted.jumping	 = false;
		predicted.levitating = false;
		predicted.jumpMove	 = jkx::jumpMove_t::None;
	}
	if ( jkx::CartwheelJK3MP( move ) ) {
		if ( jkx::AerialAttackJK3MP( move ) && !restricted ) {
			StartJumpMove( move == jkx::LS_JUMPATTACK_ARIAL_RIGHT ? jkx::jumpMove_t::AerialRight
																  : jkx::jumpMove_t::AerialLeft );
			predicted.jumpLegsOnly = true;
			// Aerials own only the legs, so there is no held saber move
			// to block the same press during rollback. Restore weaponTime
			// with the launch after a pre-attack snapshot rewinds it.
			weapon->nextAttackTime = Max( weapon->GetNextAttackTime( ), gameLocal.time + 100 );
		}
		if ( gameLocal.isNewFrame && d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_CARTWHEEL slot=%d time=%d clip=%s power=%d lateral=%.1f lift=%.1f\n", entityNumber,
							  gameLocal.time, jkx::saberMoveData[ move ].anim, predicted.forcePower,
							  velocity.ToVec2( ).Length( ), velocity.z );
		}
	}
	if ( gameLocal.isNewFrame ) {
		rollGait_t &sample	  = rollGaits[ gameLocal.framenum % 256 ];
		sample.launchTime	  = gameLocal.time;
		sample.launchCost	  = saberSpecialCost;
		sample.launchMove	  = move;
		sample.launchVelocity = velocity;
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_SABER_LAUNCH slot=%d time=%d move=%d velocity=%.1f,%.1f,%.1f\n", entityNumber,
							  gameLocal.time, int( move ), velocity.x, velocity.y, velocity.z );
		}
	}
}

bool jkxMultiplayerPlayer::ClientStale( ) {
	outgoingRag = { };
	outgoingFigure.Clear( );
	pendingFigure.Clear( );
	ClearVisualDeathJK3MP( );
	ClearSoundTrackersMP( *this );
	actionCameraTime = -1;
	tintLife		 = -1;
	pendingSaberFeedback.Clear( );
	saberVictimSpawn = 0;
	itemHeld		 = false;
	itemAwaitRelease = true;
	itemTap			 = false;
	itemPressFrame	 = -1;
	ClearForceGlow( );
	ClearTeamPowerMP( );
	ClearShieldHitMP( );
	ClearSpeedTrail( );
	ClearGearMP( );
	ReconcilePickupsMP( true );
	stepMotion = NULL;
	// Only the player leaving the snapshot retires its world effects. The
	// view weapon may become stale independently while its owner is visible.
	if ( !IsLocalClient( ) ) {
		// Drop the light without replaying the cue if the same cast is still active on re-entry.
		jkx::ClearForceArc( lightningLight );
		if ( weapon && weapon->IsType( jkxWeaponBryar::Type ) ) {
			static_cast<jkxWeaponBryar *>( weapon )->ReceiveCharge( -1 );
		} else if ( weapon && weapon->IsType( jkxWeapon::Type ) ) {
			static_cast<jkxWeapon *>( weapon )->ReceiveCharge( -1 );
		}
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			static_cast<jkxWeaponSaber *>( weapon )->ClearRemotePresentation( );
		}
	}
	return idPlayer::ClientStale( );
}

void jkxMultiplayerPlayer::RecoverFootstep( ) {
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const idAnimBlend *full = animator.CurrentAnim( ANIMCHANNEL_ALL );
	const idAnim	  *clip = legs->Anim( );
	if ( health <= 0 || spectating || IsHidden( ) || gameLocal.inCinematic || !clip || !clip->HasFrameCommands( ) ||
		 !clip->UsesAuthoredLoop( ) || legs->GetFinalWeight( ) <= 0.0f ||
		 ( full->AnimNum( ) && full->GetWeight( gameLocal.time ) >= 1.0f ) ) {
		stepMotion = NULL;
		return;
	}
	const idMD5Anim *motion = clip->MD5Anim( 0 );
	const int		 frame	= legs->GetFrameNumber( gameLocal.time ) - 1;
	// A correction can skip entire prediction ticks. ServiceAnims already
	// checked previousTime..time. Recover only the missing leg contact on the
	// same cycle, never an old torso sound, script callback or weapon event.
	if ( motion && stepMotion == motion && stepStart == legs->GetStartTime( ) && stepTime < gameLocal.previousTime &&
		 gameLocal.time - stepTime < clip->Length( ) && frame != stepFrame &&
		 spawnArgs.GetInt( "last_step_time", "-1" ) != gameLocal.time ) {
		const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
		if ( !academy && jkx::MissedLoopStepJK2MP( stepFrame, frame ) &&
			 clip->FindFrameForFrameCommand( FC_FOOTSTEP, NULL ) >= 0 ) {
			ProcessEvent( &EV_Footstep );
		} else {
			const jkx::frameCommandOwner_t steps = { false, false, false, true };
			const int					   end	 = frame > stepFrame ? frame : clip->NumFrames( );
			for ( int key = stepFrame + 1; key < end; ++key ) {
				if ( jkx::CrossedStepMP( academy, stepFrame, frame, key ) ) {
					clip->CallFrameCommands( this, key - 1, key, steps );
					if ( spawnArgs.GetInt( "last_step_time", "-1" ) == gameLocal.time ) {
						break;
					}
				}
			}
		}
	}
	stepMotion = motion;
	stepStart  = legs->GetStartTime( );
	stepFrame  = frame;
	stepTime   = gameLocal.time;
}

void jkxMultiplayerPlayer::PredictTriggerTouchesMP( ) {
	const idPhysics_Player &physics	 = *static_cast<idPhysics_Player *>( GetPlayerPhysics( ) );
	const bool				ownMove	 = IsLocalClient( ) && !noclip && !gameLocal.IsServerDemoPlaying( ) &&
									   ( spectating ? spectator == entityNumber : !IsHidden( ) );
	const int				movement = physics.GetMovementType( );
	// Grip float is a collision-aware spectator move. Academy jetpack
	// movement runs inside PM_NORMAL, after the freeze and death gates.
	const bool					  floating = movement == PM_SPECTATOR && ( physics.GetContents( ) & CONTENTS_BODY );
	const jkx::triggerTouchesMP_t touches =
		jkx::PredictTriggerMP( ownMove, health, spectating, movement == PM_NORMAL, floating );
	if ( touches.items ) {
		TouchTriggers( &idItem::GetClassType( ) );
	}
	if ( touches.push ) {
		TouchTriggers( &jkxPush::GetClassType( ) );
	}
	if ( touches.teleport && TouchTriggers( &jkxTeleporter::GetClassType( ) ) ) {
		triggerPrediction.hyperspace = true;
	}
}

void jkxMultiplayerPlayer::ConcussionImpulseJK3MP( ) {
	idPhysics_Player &physics = *static_cast<idPhysics_Player *>( GetPlayerPhysics( ) );
	physics.SetLinearVelocity( physics.GetLinearVelocity( ) - viewAngles.ToForward( ) * 200.0f );
	physics.ConcussionRecoilJK3MP( jkx::ConcussionRecoilTimeJK3MP( IsCrouching( ) ) );
	if ( gameLocal.isClient && gameLocal.isNewFrame ) {
		concussionCommand = gameLocal.time;
	}
}

void jkxMultiplayerPlayer::ClientPredictionThink( ) {
	ResolveMountMP( );
	// Replicas bind from snapshots instead of calling EnterVehicle and
	// ExitVehicle. Restore the hand model on the first on-foot weapon tick.
	if ( gameLocal.isNewFrame && CurrentMountJK3MP( ) && weapon && !gunHidWeapon ) {
		weapon->Hide( );
		gunHidWeapon = true;
	}
	triggerPrediction.BeginMove( gameLocal.isLastPredictFrame );
	if ( pickupContacts.Num( ) ) {
		ReconcilePickupsMP( !IsLocalClient( ) || health <= 0 || spectating );
	}
	if ( gameLocal.isNewFrame && health > 0 && !spectating && !IsActiveAF( ) && !fl.networkStale ) {
		// Each visible client consumes its own change. A stale actor or a
		// replayed command must not clear a pending update for another slot.
		if ( requestedModelTeam != team || forcedModelRequest.Icmp( ForcedPlayerModelMP( ) ) ) {
			SetupGameModelMP( false, true );
		} else if ( deferredModel && ( queuedModel || !cg_deferPlayers.GetBool( ) || IsSpectatedClient( ) ||
									   entityNumber == gameLocal.GetDemoFollowClient( ) ) ) {
			SetupGameModelMP( false, true );
		}
	}
	if ( gameLocal.isNewFrame && IsLocalClient( ) ) {
		predictedBolts.Update( *this );
	}
	if ( !gameLocal.isNewFrame && !IsLocalClient( ) && health > 0 && !spectating && legsAnim.Disabled( ) &&
		 gameLocal.usercmds && weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
		 static_cast<jkxWeaponSaber *>( weapon )->RemoteStrikeReleasesLegs( gameLocal.usercmds[ entityNumber ] ) ) {
		legsAnim.Enable( 2 );
	}
	idPlayer::ClientPredictionThink( );
	if ( jkx::ReplayConcussionJK3MP( concussionCommand, gestureSnapshotTime, gameLocal.time, gameLocal.isNewFrame ) &&
		 IsLocalClient( ) && health > 0 && !spectating && !predicted.rejected.attack &&
		 GetGameTitle( ) == jkx::GAME_JK3 && jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_CONCUSSION ) {
		ConcussionImpulseJK3MP( );
	}
	if ( gameLocal.isNewFrame ) {
		RecoverFootstep( );
	}
	// Bind on the replayed transition tick so the outgoing windup and
	// incoming cut share the same animation blend clock.
	if ( !gameLocal.isNewFrame && !IsLocalClient( ) && health > 0 && !spectating && weapon &&
		 weapon->IsType( jkxWeaponSaber::Type ) ) {
		static_cast<jkxWeaponSaber *>( weapon )->AdvanceRemoteWindup( );
		idPlayer *local = gameLocal.GetLocalPlayer( );
		if ( local && local->IsType( jkxMultiplayerPlayer::Type ) && local->GetInstance( ) == GetInstance( ) &&
			 ( !gameLocal.IsTeamGame( ) || local->team != team ) ) {
			static_cast<jkxMultiplayerPlayer *>( local )->ReplayBladeContact( *this );
		}
	}
}

// A corrected, earlier clash invalidates the later speculative deadlines.
int jkx::SaberDamageModeJK3MP( ) {
	return gameLocal.serverInfo.GetInt( "d_saberSPStyleDamage", "1" );
}

int jkx::SaberAttackDamageJK3MP( int damage ) {
	return SaberAttackDamageJK3MP( damage, gameLocal.serverInfo.GetFloat( "g_saberDamageScale", "1" ) );
}

void jkx::RecordSaberWoundJK3MP( int time, saberContact_t contact, int &idleWound, int &attackWound ) {
	RecordSaberWoundJK3MP( time, contact, idleWound, attackWound, SaberDamageModeJK3MP( ),
						   gameLocal.serverInfo.GetInt( "g_saberDmgDelay_Idle", "350" ),
						   gameLocal.serverInfo.GetInt( "g_saberDmgDelay_Wound", "0" ) );
}

float jkxMultiplayerPlayer::TraceProfileJK3( jkx::saberMoveName_t move, int index, bool &transition ) const {
	const idDict *hilt = jkx::SaberDefinition( spawnArgs.GetString( index >= 8 ? "sab_secondary" : "sab_primary" ) );
	if ( !hilt ) {
		return 1.0f;
	}
	const bool group2 = jkx::SecondBladeStyleJK3( index % 8, hilt->GetInt( "bladeStyle2Start" ) );
	transition =
		jkx::SaberInTransitionAny( move, true ) && hilt->GetBool( group2 ? "transitionDamage2" : "transitionDamage" );
	return hilt->GetFloat( group2 ? "damageScale2" : "damageScale", "1" );
}

static int ScaleBladeDamageJK3MP( int damage, float scale, int limbs, bool master ) {
	if ( damage <= 1 ) {
		return damage;
	}
	const int scaled = int( idMath::Ceil( jkx::SaberAttackDamageJK3MP( damage ) * scale ) );
	// CheckSaberDamage checks the idle threshold before either multiplier.
	const int adjusted = limbs ? jkx::InjuredSaberDamageJK3MP( Max( scaled, 2 ), limbs ) : Max( 0, scaled );
	// Academy checks the idle threshold again after hilt and broken-arm scaling.
	return jkx::MasterBladeDamageMP( adjusted, true, master );
}

int jkxMultiplayerPlayer::ScaleSaberTraceMP( int raw, int bladeIndex ) const {
	bool transition = false;
	return ScaleBladeDamageJK3MP( raw, TraceProfileJK3( jkx::LS_NONE, bladeIndex, transition ),
								  BrokenLimbsAtJK3( gameLocal.time ), IsJediMasterMP( ) );
}

float jkxMultiplayerPlayer::SaberTraceJK3( jkx::saberMoveName_t move, int style, int time, int start, int end,
										   int power, float scale, bool transition, bool superBreak ) const {
	const int mode = jkx::SaberDamageModeJK3MP( );
	if ( mode ) {
		const bool duel = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
		return jkx::SaberRateJK3MP( move, mode, power, duel || jkx::SiegeJK3MP( ), time, saberAttackWound,
									saberIdleWound, transition || superBreak,
									gameLocal.serverInfo.GetInt( "g_saberRealisticCombat" ) );
	}
	return ScaleBladeDamageJK3MP( jkx::SaberTraceDamageJK3MP( move, style, time, start, end, saberAttackWound,
															  saberIdleWound, transition || superBreak ),
								  scale, BrokenLimbsAtJK3( time ), IsJediMasterMP( ) );
}

int jkxMultiplayerPlayer::SaberCommandTimeMP( ) const {
	return weapon && weapon->IsType( jkxWeaponSaber::Type )
			   ? static_cast<jkxWeaponSaber *>( weapon )->AttackCommandTime( )
			   : -1;
}

void jkxMultiplayerPlayer::DiscardSaberAttackMP( int command ) {
	for ( int i = pendingTraces.Num( ) - 1; i >= 0; --i ) {
		if ( jkx::DiscardRecoilMP( pendingTraces[ i ].attackCommand, command ) ) {
			pendingTraces.RemoveIndex( i );
		}
	}
	ReplaySaberWounds( );
}

void jkxMultiplayerPlayer::ReplaySaberWounds( ) {
	saberIdleWound	 = snapshotIdleWound;
	saberAttackWound = snapshotAttackWound;
	saberBlockTime	 = snapshotBlockTime;
	for ( int i = 0; i < pendingTraces.Num( ); ++i ) {
		// A newly acknowledged wound can suppress an originally damaging ray.
		bladeCommand_t &command = pendingTraces[ i ];
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
			command.replayDamage =
				int( SaberTraceJK3( command.move, command.style, command.time, command.strikeStart, command.strikeEnd,
									command.power, command.profileScale, command.transition, command.superBreak ) );
			if ( command.replayDamage ) {
				jkx::RecordSaberWoundJK3MP( command.time, command.contact, saberIdleWound, saberAttackWound );
				if ( jkx::SaberRecoil( command.contact, command.replayDamage, command.style ) ) {
					saberBlockTime = jkx::SaberBlockUntil( command.time, ForceRank( "saber_defense" ) );
				}
			}
			continue;
		}
		command.replayDamage = jkx::MasterBladeDamageMP(
			command.Replay( saberIdleWound, saberAttackWound, saberBlockTime, ForceRank( "saber_defense" ) ), false,
			IsJediMasterMP( ) );
	}
}

// A newer snapshot can change an opponent's approach during an unacknowledged
// cut. Compare the original owner's world-space ray with the replayed hand.
// Never replay damage, target reactions, lock rolls or clash presentation.
void jkxMultiplayerPlayer::SampleReplayBladesMP( ) {
	jkxWeaponSaber &saber		= *static_cast<jkxWeaponSaber *>( weapon );
	const idMat3	modelAxis	= viewAxis * GetPhysics( )->GetAxis( );
	const idVec3	modelOrigin = GetPhysics( )->GetOrigin( ) + modelOffset * modelAxis;
	const int mask = GetGameTitle( ) == jkx::GAME_JK3
						 ? jkx::ReplayMaskJK3MP( spawnArgs.GetInt( "sab_mask1", "1" ), spawnArgs.GetInt( "sab_mask2" ),
												 BrokenLimbsJK3( ) == jkx::ARM_LEFT, IsInVehicle( ) )
						 : 1;
	// Never form a triangle between different emitters or across a missing pose.
	const int previous =
		jkx::SaberSweepContinuous( replayTime, gestureSnapshotTime, gameLocal.time, gameLocal.GetMSec( ) ) ? replayMask
																										   : 0;
	replayMask	= 0;
	replaySwept = 0;
	replayTime	= gameLocal.time;
	for ( int i = 0; ( mask >> i ) != 0; ++i ) {
		jkxSaberMoveController::replayBlade_t &sample = replayBlades[ i ];
		if ( !( mask & ( 1 << i ) ) || !saber.ReadReplayBlade( modelOrigin, modelAxis, sample, i ) ) {
			continue;
		}
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
			// ReadReplayBlade has already retained the previous projected ray.
			jkxSaberMoveController::LeadHeldBladeJK3MP( *this, sample.base, sample.tip );
		}
		replayMask |= 1 << i;
		if ( ( previous & ( 1 << i ) ) &&
			 ( sample.base - sample.previousBase ).LengthSqr( ) <= Square( jkx::SABER_MAX_POSE_STEP ) ) {
			replaySwept |= 1 << i;
		}
	}
}

void jkxMultiplayerPlayer::ReplayBladeContact( jkxMultiplayerPlayer &remote ) {
	if ( jkx::DuelIsolatedMP( *this, remote ) ) {
		return;
	}
	if ( !weapon || !weapon->IsType( jkxWeaponSaber::Type ) || health <= 0 || spectating ||
		 !spawnArgs.GetBool( "saber_active", "1" ) || !remote.spawnArgs.GetBool( "saber_active", "1" ) ) {
		return;
	}
	jkxWeaponSaber				 &other = *static_cast<jkxWeaponSaber *>( remote.weapon );
	const jkxSaberMoveController &moves = other.HeldMoves( );
	if ( moves.Phase( ) != jkxSaberMoveController::PHASE_STRIKE || gameLocal.time < moves.StartTime( ) ||
		 gameLocal.time >= moves.EndTime( ) || moves.Blocking( ) == jkx::BLK_NO ) {
		return;
	}
	// Check local strikes in submission order against the whole remote pose.
	int first = pendingTraces.Num( );
	while ( first > 0 && pendingTraces[ first - 1 ].time >= gameLocal.time ) {
		--first;
	}
	if ( first == pendingTraces.Num( ) || pendingTraces[ first ].time != gameLocal.time ) {
		return;
	}
	remote.SampleReplayBladesMP( );
	for ( int i = first; i < pendingTraces.Num( ) && pendingTraces[ i ].time == gameLocal.time; ++i ) {
		bladeCommand_t &command = pendingTraces[ i ];
		if ( !jkx::ReleasedTraceMP( GetGameTitle( ) == jkx::GAME_JK3, command.releasedCut, command.replayDamage,
									command.style ) ||
			 ( command.contact != jkx::saberContact_t::MISS && command.contact != jkx::saberContact_t::HIT ) ||
			 command.move < jkx::LS_A_TL2BR || command.move > jkx::LS_A_T2B ) {
			continue;
		}
		float fraction = 1.0f;
		float distance = 0.0f;
		bool  contact  = false;
		for ( int index = 0; ( remote.replayMask >> index ) != 0; ++index ) {
			if ( !( remote.replayMask & ( 1 << index ) ) ) {
				continue;
			}
			const jkxSaberMoveController::replayBlade_t &sample = remote.replayBlades[ index ];
			const bool									 continuous =
				( remote.replaySwept & ( 1 << index ) ) &&
				( command.base - command.previousBase ).LengthSqr( ) <= Square( jkx::SABER_MAX_POSE_STEP );
			float	   gap;
			float	   hit	 = 1.0f;
			const bool found = jkxSaberMoveController::ReplayGuard( *this, command.bladeIndex, remote, index,
																	command.base, command.tip, command.previousBase,
																	command.previousTip, sample, continuous, gap, hit );
			if ( d_predictionLog.GetBool( ) && cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				if ( continuous && sample.time - gameLocal.GetMSec( ) == remote.gestureSnapshotTime ) {
					gameLocal.Printf( "JKX_SWEEP_SEED slot=%d tick=%d snapshot=%d contact=%d distance=%.2f\n",
									  entityNumber, sample.time, remote.gestureSnapshotTime, int( found ), gap );
				}
				gameLocal.Printf( "JKX_REPLAY_GAP slot=%d tick=%d present=%d distance=%.2f base=%s tip=%s\n",
								  entityNumber, gameLocal.time, gameLocal.realClientTime, gap,
								  sample.base.ToString( 2 ), sample.tip.ToString( 2 ) );
			}
			if ( found && ( sample.tip - sample.base ).LengthSqr( ) > 1.0f && ( !contact || hit < fraction ) ) {
				contact	 = true;
				fraction = hit;
				distance = gap;
			}
		}
		jkxWeaponSaber &saber = *static_cast<jkxWeaponSaber *>( weapon );
		const bool		seek =
			saber.HeldMoves( ).Current( ) == jkx::ReleasedBounceMP( GetGameTitle( ) == jkx::GAME_JK3, command.move );
		if ( !contact || !jkx::SaberReplayIntercept( command.contact, command.bodyFraction, fraction ) ||
			 !saber.ReplayReleasedCut( command.move, command.strikeStart, command.style ) ) {
			continue;
		}
		if ( command.contact == jkx::saberContact_t::HIT && d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_REPLAY_INTERCEPT slot=%d tick=%d guard=%.4f body=%.4f\n", entityNumber,
							  gameLocal.time, fraction, command.bodyFraction );
		}
		command.contact = jkx::saberContact_t::CLASH;
		for ( int j = i + 1; j < pendingTraces.Num( ); ++j ) {
			bladeCommand_t &later = pendingTraces[ j ];
			if ( later.strikeStart == command.strikeStart && later.contact == jkx::saberContact_t::CLASH ) {
				later.contact = jkx::saberContact_t::MISS;
			}
		}
		ReplaySaberWounds( );
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_REPLAY_%s slot=%d tick=%d present=%d distance=%.2f\n", seek ? "RETIME" : "CLASH",
							  entityNumber, gameLocal.time, gameLocal.realClientTime, distance );
		}
		return;
	}
}

float jkxMultiplayerPlayer::LandingDelta( const idPhysics_Player &physics, const idVec3 &origin ) const {
	// PM_GroundTrace only calls PM_CrashLand when the ground entity
	// changes from NONE. Use the pre-move water depth until PM_SetWaterLevel.
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( stepSupported || !physics.HasWalkableSupport( ) || stepWater == WATERLEVEL_HEAD ||
		 ( academy && IsInVehicle( ) ) ) {
		return 0.0f;
	}
	// The sound threshold uses Raven's impact delta before Force protection.
	// Q4 still owns collision and velocity.
	const float dist = ( physics.GetOrigin( ) - origin ) * -physics.GetGravityNormal( );
	const float acc	 = -physics.GetGravity( ).Length( );
	const float a	 = acc / 2.0f;
	const float b	 = stepVelocity;
	const float c	 = -dist;
	const float den	 = b * b - 4.0f * a * c;
	if ( den < 0.0f || a == 0.0f ) {
		return 0.0f;
	}
	const float t		 = ( -b - idMath::Sqrt( den ) ) / ( 2.0f * a );
	const float velocity = stepVelocity + t * acc;
	return velocity * velocity * 0.0001f;
}

void jkxMultiplayerPlayer::CrashLandStep( const idPhysics_Player &physics, float delta ) {
	if ( delta <= 0.0f ) {
		return;
	}
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	// Multiplayer CheckGround takes the material from the first contact.
	const idMaterial *material = physics.GetNumContacts( ) ? physics.GetContact( 0 ).material : NULL;
	const int		  flags	   = material ? material->GetSurfaceFlags( ) : 0;
	if ( !jkx::LandingStepMP( stepCycle, delta, physics.IsCrouching( ), stepWater == WATERLEVEL_FEET,
							  stepWater == WATERLEVEL_WAIST, ( flags & SURF_NODAMAGE ) != 0 ) ) {
		return;
	}
	// Outcast suppresses the event. Academy sends EV_FOOTSTEP with
	// material zero, which CG_EntityEvent resolves to a stone walk.
	if ( !academy && ( flags & SURF_NOSTEPS ) ) {
		return;
	}
	jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Step );
	const char *cue =
		academy ? va( "jk3/steps/%s", jkx::GroundStepJK3( ( flags & SURF_NOSTEPS ) ? NULL : material, false ) )
				: jkx::BootStepJK2MP( spawnArgs, material );
	const bool played = StartSoundShader( declManager->FindSound( cue, false ), SND_CHANNEL_BODY, 0, true, NULL );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_LAND_STEP slot=%d tick=%d delta=%.3f water=%d cue=%s played=%d\n", entityNumber,
						  gameLocal.time, delta, int( stepWater ), cue, int( played ) );
	}
}

int jkxMultiplayerPlayer::CrashLandEventMP( const idPhysics_Player &physics, float delta, bool rolled ) {
	if ( delta <= 0 || spectating || noclip || FallingToDeath( ) || gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ) {
		return 0;
	}
	const idMaterial *surface = physics.GetNumContacts( ) ? physics.GetContact( 0 ).material : NULL;
	if ( surface && ( surface->GetSurfaceFlags( ) & SURF_NODAMAGE ) ) {
		return 0;
	}
	const int severity =
		jkx::JumpLandingMP( delta, physics.IsCrouching( ), stepWater == WATERLEVEL_FEET, stepWater == WATERLEVEL_WAIST,
							rolled, predicted.jumpStart, physics.GetOrigin( ).z, ForceRank( "force_jump_level" ) );
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	// The owner can replay the view offset. Only the authority broadcasts
	// the fall or roll sounds, even when fall damage is disabled.
	if ( !gameLocal.isServer || !severity ) {
		return severity;
	}
	if ( !rolled ) {
		jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Other );
	}
	const float scale = rvMPModifiers::FallDamageScale( );
	const int	damage = jkx::JumpDamageMP( severity, academy, jkx::ProneMP( predicted.hand ),
											academy && jkx::SiegeJK3MP( ), g_dmflags.GetInteger( ) );
	if ( damage > 0 && scale > 0 && health > 0 && !pfl.noFallingDamage ) {
		SetPainDebounceTime( gameLocal.time + 200 );
		landingDamage = true;
		Damage( NULL, NULL, vec3_origin, "damage_fall", damage * scale, INVALID_JOINT );
		landingDamage = false;
	}
	const jkx::fallCueMP_t cue	 = jkx::FallCueMP( severity, health <= 0, academy && jkx::ProneMP( predicted.hand ) );
	const char			  *sound = academy ? "jk3/anim/player/fallsplat" : "jk2/movement/fallsplat";
	if ( cue == jkx::fallCueMP_t::Land ) {
		sound = academy ? "jk3/anim/player/land1" : "jk2/movement/land1";
	} else if ( cue == jkx::fallCueMP_t::Object ) {
		sound = academy ? "jk3/anim/movers/objects/objecthit" : "jk2/movement/objecthit";
	} else if ( cue == jkx::fallCueMP_t::VoiceSplat ) {
		StartSound( "snd_land", SND_CHANNEL_VOICE, 0, true, NULL );
		SetPainDebounceTime( gameLocal.time + 200 );
	}
	StartSoundShader( declManager->FindSound( sound, false ), SND_CHANNEL_ANY, 0, true, NULL );
	return severity;
}

void jkxMultiplayerPlayer::EndMove( idPhysics_Player &physics, const idVec3 &origin, const usercmd_t &cmd,
									int &fallSeverity ) {
	if ( gameLocal.isServer ) {
		if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
			usercmd_t contact = cmd;
			if ( GrappleUntilMP( ) && grapplePose == 0 ) {
				contact.forwardmove = grappleForward;
			}
			jkx::UpdateSpecialContactJK3( *this, contact );
		}
		int *const timers[] = { &lightUntil, &darkUntil, &boonUntil, &ysalamiriUntil };
		for ( int *timer : timers ) {
			if ( *timer < gameLocal.time ) {
				*timer = 0;
			}
		}
	}
	SendEquipmentMP( );
	SendEnhancementMP( );
	SendDrainMP( );
	if ( medLoop ) {
		UpdateDispenserSoundJK3MP( );
	}
	if ( spaceGravity ) {
		physics.SetGravity( previousGravity );
		spaceGravity = false;
	}
	if ( gameLocal.isServer && otherKillerTime > gameLocal.time ) {
		// ClientThink_real checks the previous ground state before Pmove.
		// Keep push credit through impact and 100 ms of ground debounce.
		if ( !stepSupported ) {
			otherKillerDebounceTime = Max( gameLocal.time + 100, otherKillerDebounceTime );
		} else if ( gameLocal.time > otherKillerDebounceTime ) {
			otherKillerTime = 0;
		}
	}
	if ( gameLocal.isClient && health > 0 && !spectating ) {
		directionHistory.Record( gameLocal.framenum, spawnArgs.GetInt( "movementDir" ) );
	}
	const float delta  = LandingDelta( physics, origin );
	if ( gameLocal.isServer && delta > 0.0f && health > 0 && !spectating && !noclip &&
		 !gameLocal.mpGame.ArenaCampaignLocksPlayers( ) &&
		 jkx::CrashLandEffect( GetGameTitle( ), stepWater != WATERLEVEL_NONE, stepVelocity ) ) {
		jkx::PlayCrashLandEffect( physics );
	}
	const bool	rolled = ( !gameLocal.isClient || IsLocalClient( ) ) && TryRoll( physics, cmd, delta );
	if ( physics.HasJumped( ) ) {
		jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Step );
	}
	if ( physics.HasSteppedUp( ) && physics.GetStepUp( ) > 2.0f ) {
		jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Step );
	}
	fallSeverity	   = CrashLandEventMP( physics, delta, rolled );
	if ( gameLocal.isServer && ( GetGameTitle( ) == jkx::GAME_JK2 || GetGameTitle( ) == jkx::GAME_JK3 ) ) {
		if ( health <= 0 || spectating || noclip || gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ) {
			stepCycle = 0;
		} else {
			if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
				TryUse( cmd );
			}
			if ( rolled ) {
				stepCycle = 0;
				jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Step );
				StartSound( "snd_jump", SND_CHANNEL_VOICE, 0, true, NULL );
				const char *cue =
					GetGameTitle( ) == jkx::GAME_JK3 ? "jk3/anim/player/roll1" : "jk2/anim/0/player/roll1_0_0";
				StartSoundShader( declManager->FindSound( cue, false ), SND_CHANNEL_BODY, 0, true, NULL );
			} else {
				CrashLandStep( physics, delta );
			}
			const waterLevel_t water  = physics.GetWaterLevel( );
			const bool		   moving = cmd.forwardmove || cmd.rightmove;
			// PM_Footsteps updates hearing at every bob crossing, including
			// dry ground. Only shallow water emits a predictable splash.
			bool	   crossed;
			const bool splash = jkx::SplashMP( stepCycle, gameLocal.GetMSec( ), physics.HasWalkableSupport( ), moving,
											   moving ? 0.0f : physics.GetLinearVelocity( ).ToVec2( ).Length( ),
											   physics.IsCrouching( ), ( cmd.buttons & BUTTON_RUN ) != 0,
											   water == WATERLEVEL_FEET || water == WATERLEVEL_WAIST, &crossed );
			if ( crossed ) {
				jkx::BotFootstepMP( entityNumber, cmd.gameTime );
			}
			if ( splash ) {
				jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Other );
				// One native server event reaches the listen host and remote
				// clients. Replaying a usercmd cannot duplicate the splash.
				const char *cue = GetGameTitle( ) == jkx::GAME_JK3 ? "jk3/steps/water_run" : "footstep_splash";
				StartSoundShader( declManager->FindSound( cue, false ), SND_CHANNEL_BODY, 0, true, NULL );
			}
			// PM_WaterEvents can emit two events on a single deep plunge.
			if ( ( stepWater == WATERLEVEL_NONE ) != ( water == WATERLEVEL_NONE ) ) {
				jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Other );
			}
			if ( ( stepWater == WATERLEVEL_HEAD ) != ( water == WATERLEVEL_HEAD ) ) {
				jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Other );
			}
		}
	}

	if ( gameLocal.isClient && IsLocalClient( ) && d_predictionLog.GetBool( ) && gameLocal.usercmds &&
		 cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		for ( int i = 0; i < gameLocal.numClients; ++i ) {
			const usercmd_t &input = gameLocal.usercmds[ i ];
			if ( i != entityNumber && !input.duplicateCount &&
				 ( input.buttons & BUTTON_ATTACK || input.forwardmove || input.rightmove ) ) {
				gameLocal.Printf( "JKX_RELAY slot=%d command=%d tick=%d present=%d attack=%d forward=%d right=%d\n", i,
								  input.gameTime, gameLocal.time, Max( gameLocal.time, gameLocal.realClientTime ),
								  int( ( input.buttons & BUTTON_ATTACK ) != 0 ), int( input.forwardmove ),
								  int( input.rightmove ) );
			}
		}
	}
	if ( gameLocal.isClient && !IsLocalClient( ) ) {
		if ( !gameLocal.isNewFrame && d_predictionLog.GetBool( ) && cvarSystem->GetCVarBool( "d_saberBattleLog" ) &&
			 weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			const jkxSaberMoveController &moves = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
			if ( moves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE && gameLocal.time >= moves.StartTime( ) &&
				 gameLocal.time < moves.EndTime( ) ) {
				gameLocal.Printf( "JKX_REPLAY_MOTION slot=%d life=%d tick=%d present=%d snapshot=%d x=%.2f y=%.2f "
								  "forward=%d move=%d\n",
								  entityNumber, predicted.life, gameLocal.time, gameLocal.realClientTime,
								  gestureSnapshotTime, physics.GetOrigin( ).x, physics.GetOrigin( ).y,
								  int( usercmd.forwardmove ), moves.Current( ) );
			}
		}
		return;
	}
	jkxMultiplayerPlayer *target = forceKickFlip.GetEntity( );
	forceKickFlip				 = NULL;
	if ( physics.HasJumped( ) && health > 0 && !spectating && !noclip ) {
		const bool academy	= GetGameTitle( ) == jkx::GAME_JK3;
		predicted.jumpStart = jkx::ForceJumpZStartMP( academy, origin * -physics.GetGravityNormal( ) );
		predicted.jumping	= true;
		if ( physics.GetGravity( ) != vec3_origin ) {
			if ( academy ) {
				CheckGroundJump( physics, origin, usercmd );
			} else if ( gameLocal.isServer && target ) {
				ForceKickFlip( *target, physics.GetLinearVelocity( ) );
			}
		}
	} else if ( physics.HasWalkableSupport( ) ) {
		const bool pushing = physics.GetGravity( ) == vec3_origin &&
							 predicted.jumpMove == jkx::jumpMove_t::ForceForward &&
							 gameLocal.time - predicted.jumpMoveTime <
								 JumpLegDuration( JumpMoveLengthMP( animator, predicted.jumpMove ) );
		if ( !pushing && !jkx::InRollMP( predicted.jumpMove ) ) {
			predicted.jumpMove = jkx::jumpMove_t::None;
		}
		predicted.jumping	 = false;
		predicted.levitating = false;
	}
	// Weapon playback is new-frame only. Replay the accepted command's
	// expense and impulse once after physics, without tracing a moved target.
	const rollGait_t &sample = rollGaits[ gameLocal.framenum % 256 ];
	if ( gameLocal.isClient && IsLocalClient( ) && !gameLocal.isNewFrame &&
		 OwnsCommandMP( sample, gameLocal.framenum ) && sample.launchTime == gameLocal.time &&
		 processedCommandTime < sample.launchTime && !predicted.rejected.attack && !predicted.rejected.jump &&
		 health > 0 && !spectating && predicted.forcePower >= sample.launchCost && weapon &&
		 weapon->IsType( jkxWeaponSaber::Type ) ) {
		saberSpecialCost = sample.launchCost;
		LaunchSaberAttack( sample.launchMove, sample.launchVelocity );
	}
	if ( d_predictionLog.GetBool( ) ) {
		// Record the first visible frame regardless of whether replay, a snapshot or a
		// new command supplied the effective level.
		if ( gameLocal.isNewFrame && loggedSaberStyle != SaberStyle( ) ) {
			if ( loggedSaberStyle ) {
				gameLocal.Printf( "JKX_STYLE_APPLY slot=%d time=%d style=%d\n", entityNumber, gameLocal.time,
								  SaberStyle( ) );
			} else {
				gameLocal.Printf( "JKX_STYLE_SPAWN slot=%d life=%d style=%d queue=%d\n", entityNumber, predicted.life,
								  SaberStyle( ), predicted.style.saberCycleQueue );
			}
			loggedSaberStyle = SaberStyle( );
		}
		if ( weapon && gameLocal.isNewFrame ) {
			if ( weapon->IsType( jkxWeaponSaber::Type ) &&
				 static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Current( ) > jkx::LS_READY ) {
				const jkxSaberMoveController &moves = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
				gameLocal.Printf( "JKX_CUT slot=%d frame=%d move=%d start=%d end=%d phase=%d style=%d clip=%s\n",
								  entityNumber, gameLocal.framenum, moves.Current( ), moves.StartTime( ),
								  moves.EndTime( ), moves.Phase( ),
								  static_cast<jkxWeaponSaber *>( weapon )->MoveStyle( ),
								  GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
			}
		}
		if ( weapon && gameLocal.isNewFrame && GetCurrentWeapon( ) == 1 ) {
			gameLocal.Printf( "JKX_RESERVE slot=%d life=%d frame=%d ammo=%d deadline=%d\n", entityNumber,
							  predicted.life, gameLocal.framenum, weapon->AmmoAvailable( ),
							  weapon->GetNextAttackTime( ) );
		}
		if ( weapon && gameLocal.isNewFrame && ( usercmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) ) {
			gameLocal.Printf( "JKX_TRIGGER slot=%d frame=%d weapon=%d ammo=%d deadline=%d charge=%d\n", entityNumber,
							  gameLocal.framenum, GetCurrentWeapon( ), weapon->AmmoAvailable( ),
							  weapon->GetNextAttackTime( ), NetworkChargeStart( weapon ) );
		}
		if ( gameLocal.isNewFrame && ( predicted.lifted || usercmd.upmove < 0 ) ) {
			// GetViewHeight is the posture target, before Q4 smooths the camera.
			gameLocal.Printf( "JKX_POSTURE slot=%d life=%d frame=%d up=%d lifted=%d top=%.0f eye=%.0f\n", entityNumber,
							  predicted.life, gameLocal.framenum, usercmd.upmove, predicted.lifted,
							  physics.GetBounds( )[ 1 ].z, GetViewHeight( ) );
		}
		gameLocal.Printf( "JKX_MOVE client=%d life=%d frame=%d replay=%d up=%d z=%.2f jump=%d force=%d energy=%d "
						  "speed=%d x=%.1f y=%.1f yaw=%.1f hp=%d moveCap=%.2f\n",
						  entityNumber, predicted.life, gameLocal.framenum, !gameLocal.isNewFrame, usercmd.upmove,
						  physics.GetOrigin( ).z, predicted.jumping, predicted.levitating, predicted.forcePower,
						  predicted.speedUntil, physics.GetOrigin( ).x, physics.GetOrigin( ).y, viewAngles.yaw, health,
						  physics.GetMoveSpeed( ) );
	}
}

idVec3 jkxMultiplayerPlayer::CommandEyePosition( ) const {
	// idPlayer::GetEyePosition includes the smoothed render origin on the client.
	// A replayed command must use the current physics tick on both peers.
	return GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetGravityNormal( ) * EyeHeight( );
}

jkx::damageFlagsMP_t jkx::DamageFlagsMP( const idDict &damageDef, const idEntity *inflictor ) {
	const char *name = damageDef.GetString( "classname" );
	// G_MissileImpact requests half absorption for direct hits. The
	// rocket shares a damageDef with its splash, sent only after Explode.
	const bool rocket = !idStr::Icmp( name, "rocket_damage" ) && inflictor && inflictor->IsType( idProjectile::Type ) &&
						static_cast<const idProjectile *>( inflictor )->IsMovingMissile( );
	const bool halfAbsorb = rocket || !idStr::Icmp( name, "damage_baton" ) ||
							!idStr::Icmp( name, "damage_stun_baton" ) || !idStr::Icmp( name, "bowcaster_damage" ) ||
							!idStr::Icmp( name, "flechette_pellet_damage" );
	const bool demp		  = !idStr::Icmp( name, "demp2_damage" ) || !idStr::Icmp( name, "demp2_pulse_damage" );
	// Neither MP game actually passes DAMAGE_HALF_ARMOR_REDUCTION on sniper hits.
	return { halfAbsorb, false, demp };
}

bool jkx::SaberDamageMP( const char *name ) {
	return !idStr::Icmp( name, "damage_saber_1" ) || !idStr::Icmp( name, "damage_saber_2" ) ||
		   !idStr::Icmp( name, "damage_saber_3" ) || !idStr::Icmp( name, "damage_saber_contact" ) ||
		   !idStr::Icmp( name, "damage_saber_duel_loss" );
}

jkx::damageImpulseMP_t jkx::DamageImpulseMP( bool academy, int damage, const idDict &damageDef ) {
	const char *name = damageDef.GetString( "classname" );
	// Grip and falling supply a null direction in both games. The sniper
	// and baton explicitly suppress knockback, as does concussion alt fire.
	const bool noKnockback = damageDef.GetBool( "noKnockback" ) || !idStr::Icmp( name, "damage_force_grip" ) ||
							 !idStr::Icmp( name, "damage_fall" ) || !idStr::Icmp( name, "damage_baton" ) ||
							 !idStr::Icmp( name, "damage_stun_baton" ) ||
							 !idStr::Icmp( name, "disruptor_alt_damage" ) ||
							 ( academy && !idStr::Icmp( name, "concussion_alt_damage" ) );
	return DamageImpulseMP( academy, damage, noKnockback, SaberDamageMP( name ), g_saberDmgVelocityScale.GetFloat( ) );
}

int jkx::SiegeDamageMP( int damage, const idDict &damageDef, bool saber ) {
	const char		 *name		   = damageDef.GetString( "classname" );
	const char *const explosives[] = { "repeater_alt_damage",  "demp2_pulse_damage", "flechette_grenade_damage",
									   "rocket_damage",		   "thermal_direct",	 "thermal_damage",
									   "damage_arena_thermal", "tripmine_damage",	 "detpack_damage" };
	for ( const char *explosive : explosives ) {
		if ( !idStr::Icmp( name, explosive ) ) {
			return SiegeDamageMP( damage, saber, true, false );
		}
	}
	return SiegeDamageMP( damage, saber, false, SaberDamageMP( name ) );
}

bool jkxMultiplayerPlayer::CanTakeDamage( const idEntity *attacker, const idDict &damageDef ) const {
	if ( damageDef.GetBool( "telefrag" ) || damageDef.GetBool( "noProtection" ) ) {
		return true;
	}
	const bool otherPlayer = attacker && attacker != this && attacker->IsType( idPlayer::Type );
	const bool friendly	   = otherPlayer && !gameLocal.serverInfo.GetBool( "si_teamDamage" ) &&
							 !damageDef.GetBool( "noTeam" ) &&
							 OnSameTeam( *this, *static_cast<const idPlayer *>( attacker ) );
	return jkx::PlayerDamageAllowedMP( gameLocal.time, invulnerableTimer, otherPlayer, friendly,
									   godmode && !damageDef.GetBool( "noGod" ) );
}

void jkxMultiplayerPlayer::BreakSpawnProtection( ) {
	if ( gameLocal.isServer ) {
		invulnerableTimer = 0;
		dangerTime		  = gameLocal.time;
	}
}

// Power Duel has partners even though Q4 runs it as a non-team tournament.
bool jkxMultiplayerPlayer::OnSameTeam( const idPlayer &actor, const idPlayer &target ) {
	if ( rvDuelGameState::PowerDuel( ) && gameLocal.mpGame.GetGameState( ) ) {
		const rvDuelGameState *duel = static_cast<const rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
		return duel->PairedDuelists( actor.entityNumber, target.entityNumber );
	}
	return gameLocal.IsTeamGame( ) && actor.team == target.team;
}

static bool GripTeammateBlocked( const idPlayer &actor, const idPlayer &target ) {
	return jkxMultiplayerPlayer::OnSameTeam( actor, target ) && !gameLocal.serverInfo.GetBool( "si_teamDamage" );
}

void jkxMultiplayerPlayer::TraceForceAim( trace_t &trace, float range, int mask ) {
	const idVec3 eye = CommandEyePosition( );
	gameLocal.TracePoint( this, trace, eye, eye + viewAngles.ToForward( ) * range, mask, this );
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_AIM slot=%d time=%d eye=%s hit=%d end=%s fraction=%.3f\n", entityNumber, gameLocal.time,
						  eye.ToString( 2 ), trace.c.entityNum, trace.endpos.ToString( 2 ), trace.fraction );
	}
}

idPlayer *jkxMultiplayerPlayer::AimedPlayer( float range, int mask ) {
	trace_t trace;
	TraceForceAim( trace, range, mask );
	if ( trace.fraction >= 1 || trace.c.entityNum < 0 || trace.c.entityNum >= MAX_CLIENTS ) {
		return NULL;
	}
	idPlayer *target = gameLocal.GetClientByNum( trace.c.entityNum );
	if ( !target || target == this || target->health <= 0 || target->spectating ||
		 target->GetInstance( ) != GetInstance( ) ) {
		return NULL;
	}
	return target;
}

bool jkxMultiplayerPlayer::AdmitGenericCommand( int command ) {
	if ( CurrentMountJK3MP( ) && ( command != IMPULSE_2 || !RiderSeatJK3MP( ) ) ) {
		return false;
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 && !genericCommand.Admit( command, gameLocal.time ) ) {
		return false;
	}
	return !itemHeld || !jkx::GenericItemMP( command );
}

void jkxMultiplayerPlayer::ScriptSaberJK3MP( bool active ) {
	const bool lit	   = spawnArgs.GetBool( "saber_active", "1" );
	const bool partial = lit && jkx::PairedStyleJK3MP( spawnArgs ) && !jkx::SecondBladeActive( spawnArgs );
	if ( jkx::ScriptSaberToggleJK3MP( active, lit, partial ) ) {
		ToggleSaberMP( );
	}
}

// Count every saber selection on both peers, even if they disagree about the equipped slot.
// Reliable selection can arrive after newer movement commands. Only the weapon plays the toggle.
void jkxMultiplayerPlayer::ToggleSaberMP( ) {
	if ( !weapon || !weapon->IsType( jkxWeaponSaber::Type ) || spectating || health <= 0 ) {
		return;
	}
	const bool				 academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool				 active	 = spawnArgs.GetBool( "saber_active", "1" );
	const int				 paired	 = academy ? jkx::PairedStyleJK3MP( spawnArgs ) : 0;
	const bool				 partial = paired && !jkx::SecondBladeActive( spawnArgs );
	jkx::saberFlight_t		&flight	 = predicted.flight;
	const int				 now	 = gameLocal.time;
	const jkx::saberSwitch_t action =
		jkx::SaberSwitchMP( academy, active, partial, GripCrippledJK3MP( ), flight.rank != 0, WeaponHandActive( ),
							SaberBusy( ) || WeaponDropping( ) || WeaponRaising( ),
							jkxSaberMoveController::IsPaired( this ) ||
								static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).LockWeaponUntil( ) >= now,
							spawnArgs.GetInt( "privateDuelUntil" ), now );
	if ( action == jkx::saberSwitch_t::Reject ) {
		return;
	}
	if ( action == jkx::saberSwitch_t::KnockDown ) {
		DeflectHiltJK3MP( *this );
		return;
	}
	if ( gameLocal.isClient && IsLocalClient( ) ) {
		PredictBladeState( );
	}
	if ( !static_cast<jkxWeaponSaber *>( weapon )->SetSaberActive( !active ) ) {
		return;
	}
	if ( active ) {
		weapon->nextAttackTime = now + 400;
	}
	if ( paired == 6 && gameLocal.isServer ) {
		const idDict *second = jkx::SaberDefinition( spawnArgs.GetString( "sab_secondary" ) );
		const char	 *sound	 = second ? second->GetString( active ? "soundOff" : "soundOn" ) : NULL;
		if ( sound && sound[ 0 ] ) {
			StartSoundShader( declManager->FindSound( sound ), SND_CHANNEL_ANY, 0, true, NULL );
		}
	}
	if ( partial ) {
		jkx::RestorePairedStyleJK3MP( *this, predicted.style );
	}
}

bool jkxMultiplayerPlayer::AcknowledgeSaberSelection( ) {
	if ( gameLocal.isClient ) {
		// PerformImpulse already excluded replay while admitting one-shot console input.
		if ( IsLocalClient( ) ) {
			bladeImpulseSequence = ++localSequence;
		}
	} else {
		predicted.impulseSequence++;
	}
	if ( CurrentMountJK3MP( ) && !RiderSeatJK3MP( ) ) {
		return false;
	}
	if ( !predicted.flight.rank && jkx::DuelCountdownMP( spawnArgs.GetInt( "privateDuelUntil" ), gameLocal.time ) ) {
		return false;
	}
	// An ordinary equipment change is not GENCMD_SABERSWITCH.
	return GetCurrentWeapon( ) != 2 || GetIdealWeapon( ) != 2 || !weapon || AdmitGenericCommand( 2 );
}

// Q4 transmits impulses as reliable events, outside the usercmd delta.
// Replay the local decision only. Never send another reliable event during replay.
void jkxMultiplayerPlayer::PredictImpulse( int impulse ) {
	if ( gameLocal.isClient ) {
		if ( !IsLocalClient( ) || !gameLocal.isNewFrame ) {
			return;
		}
		impulse_t &pending = impulses[ gameLocal.framenum % 256 ];
		pending.life	   = predicted.life;
		pending.frame	   = gameLocal.framenum;
		pending.arena	   = GetInstance( );
		pending.value	   = impulse;
		pending.sequence   = ++localSequence;
		pending.admitted   = AdmitGenericCommand( impulse );
		if ( !pending.admitted ) {
			return;
		}
	} else {
		predicted.impulseSequence++;
		if ( !AdmitGenericCommand( impulse ) ) {
			return;
		}
		// Fault injection after acknowledgement exercises normal snapshot correction and replay.
		if ( impulse != jkx::useEWebImpulse && impulse < jkx::saberAttackCycleImpulse &&
			 predicted.impulseSequence == 1 && d_rejectFirstForceImpulse.GetBool( ) && d_predictionLog.GetBool( ) &&
			 cvarSystem->GetCVarBool( "net_allowCheats" ) ) {
			gameLocal.Printf( "JKX_REJECT slot=%d life=%d frame=%d impulse=%d energy=%d\n", entityNumber,
							  predicted.life, gameLocal.framenum, impulse, predicted.forcePower );
			return;
		}
	}
	// GENCMD_USE_* also emits EV_USE_ITEMn. Unlike PM_Weapon it leaves
	// the old selection in place when CG_UseItem cycles the inventory.
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const int  start   = jkx::SelectedHoldableMP( academy, selectedHoldable );
	int		   used	   = 0;
	if ( gameLocal.isServer && jkx::GenericItemMP( impulse ) ) {
		for ( int tag = 1; tag <= 6; ++tag ) {
			if ( jkx::ConsumesHoldableMP( tag ) && jkx::HoldableCommandMP( academy, tag ) == impulse &&
				 HasHoldableMP( tag ) ) {
				used = tag;
				break;
			}
		}
	}
	const int prior = predicted.handUntil;
	ApplyImpulseCommand( impulse );
	if ( used && !HasHoldableMP( used ) ) {
		CycleAfterUseMP( start );
	}
	if ( gameLocal.isClient && predicted.handUntil > prior ) {
		weaponHand.sequence = localSequence;
		weaponHand.selectedFrame = -1;
		weaponHand.start	= gameLocal.time;
	}
}

static bool SpinningSaberMP( const char *clip, bool academy ) {
	return jkx::SpinningSaberMovement( clip, academy );
}

static bool SaberAttackMP( jkx::saberMoveName_t move, bool academy ) {
	return ( move >= jkx::LS_A_TL2BR && move <= jkx::LS_A_FLIP_SLASH ) ||
		   ( academy && jkx::SaberInSpecialJK3MP( move ) );
}

void jkxMultiplayerPlayer::SaberAttackEvent( jkx::saberMoveName_t previous, jkx::saberMoveName_t current ) {
	// PM_SetSaberMove emits EV_SABER_ATTACK only after the torso accepted a
	// new attack. Academy excludes individual kicks but not kick combinations.
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( previous == current ) {
		return;
	}
	if ( SaberAttackMP( current, academy ) ||
		 jkx::SpecialAttackForVariant( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
									   jkx::GameVariant( GetGameTitle( ), true ) ) ) {
		const bool kick = academy && ( ( current >= jkx::LS_KICK_F && current <= jkx::LS_KICK_L ) ||
									   ( current >= jkx::LS_KICK_F_AIR && current <= jkx::LS_KICK_L_AIR ) );
		if ( gameLocal.isServer && !kick ) {
			jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Attack );
			BreakSpawnProtection( );
		}
		const int arm = academy ? BrokenLimbsAtJK3( gameLocal.time ) : jkx::ARM_INTACT;
		if ( arm ) {
			const int pain = jkx::SaberPainDrawJK3MP( SaberCommandSeedMP( ), ( arm & jkx::ARM_RIGHT ) != 0 );
			if ( pain && gameLocal.isServer ) {
				SendPainEventMP( pain );
			}
		}
	}
}

static jkx::saberSpeedMP_t SaberSpeedMP( jkx::saberMoveName_t move, int start, int end, const char *legs,
										 bool academy ) {
	return { start,
			 end,
			 SaberAttackMP( move, academy ),
			 legs && SpinningSaberMP( legs, academy ),
			 move >= jkx::LS_T1_BR__R && move <= jkx::LS_T1_BL__L,
			 move };
}

void jkxMultiplayerPlayer::RecordHeldSpeed( jkx::saberMoveName_t move, int style, int start, int end, bool both ) {
	const idStr legs   = both ? jkxSaberMoveController::Clip( move, style ) : idStr( );
	snapshotSaberSpeed = SaberSpeedMP( move, start, end, legs.c_str( ), GetGameTitle( ) == jkx::GAME_JK3 );
}

void jkxMultiplayerPlayer::ResetSpeedSmashJK2MP( const idVec3 &velocity ) {
	if ( ( !gameLocal.isClient || IsLocalClient( ) ) && jkx::ResetSpeedSmashJK2MP( velocity.x, velocity.y ) ) {
		predicted.speedScale = 1.0f;
	}
}

void jkxMultiplayerPlayer::AdjustClientSpeed( float &speed, float &crouchSpeed ) {
	if ( DodgingMP( ) ) {
		speed		= 0;
		crouchSpeed = 0;
		return;
	}
	if ( spectating || health <= 0 || noclip || IsInVehicle( ) ) {
		spawnArgs.Delete( "roll_until" );
		if ( jkx::InRollMP( predicted.jumpMove ) ) {
			predicted.jumpMove = jkx::jumpMove_t::None;
		}
		return;
	}
	if ( gameLocal.isClient && IsLocalClient( ) && !gameLocal.isNewFrame ) {
		const impulse_t &pending = impulses[ gameLocal.framenum % 256 ];
		// The receipt clock is independent of rewound player snapshots.
		const bool same = jkx::ForceCommandMatchesMP( gameLocal.framenum, predicted.life, GetInstance( ), pending.frame,
													  pending.life, pending.arena );
		if ( jkx::ReplayImpulseMP( pending.admitted, same, pending.sequence, predicted.impulseSequence ) ) {
			ApplyImpulseCommand( pending.value );
		}
	}
	const bool				academy	 = GetGameTitle( ) == jkx::GAME_JK3;
	const bool				backward = usercmd.forwardmove < 0;
	const bool				running	 = ( usercmd.buttons & BUTTON_RUN ) != 0;
	const idPhysics_Player &physics	 = *static_cast<idPhysics_Player *>( GetPlayerPhysics( ) );
	const bool				grounded = physics.HasWalkableSupport( );
	const bool				siege	 = academy && jkx::SiegeJK3MP( ) && jkx::ActiveSiegeOwnerJK3MP( *this );
	const int				base	 = jkx::BaseSpeedMP( gameLocal.serverInfo.GetInt( "g_speed", "250" ), siege,
														 siege ? spawnArgs.GetFloat( "siege_class_speed", "1" ) : 1.0f,
														 spawnArgs.GetInt( "privateDuelOpponent" ),
														 spawnArgs.GetInt( "privateDuelUntil" ), gameLocal.time );
	jkx::speedMP_t			movement{ academy, base };
	// Academy can recover into a roll immediately. Read the original
	// command before UpdateRoll replaces it and BeginMove locks input.
	if ( academy && jkx::KnockedDown( predicted.hand ) && !gameLocal.mpGame.ArenaCampaignLocksPlayers( ) &&
		 ( !gameLocal.isClient || IsLocalClient( ) ) && gameLocal.time > predicted.handUntil ) {
		const jkx::handExtend_t previous  = predicted.hand;
		const jkx::jumpMove_t	direction = jkx::SpecialRollGetupMP( usercmd.forwardmove, usercmd.rightmove );
		const char			   *clip	  = jkx::RollGetupClipMP( direction, true );
		const bool				rolled	  = jkx::ProneMP( previous ) && clip && animator.GetAnim( clip );
		const int				rise =
			jkx::UpdateKnockdownJK3MP( predicted.hand, predicted.handUntil, gameLocal.time, usercmd.upmove, rolled );
		if ( rolled ) {
			// G_SpecialRollGetup clears the hand directly, without WEAPONREADY.
			if ( gameLocal.isNewFrame ) {
				weaponHand = { };
			}
			predicted.jumpMove	   = direction;
			predicted.jumpMoveTime = gameLocal.time;
			predicted.jumpLegsOnly = true;
			predicted.jumping	   = false;
			predicted.levitating   = false;
			stepCycle			   = 0;
		}
		if ( rise ) {
			idVec3 velocity = physics.GetLinearVelocity( );
			velocity.z		= rise;
			GetPlayerPhysics( )->SetLinearVelocity( velocity );
		}
		if ( gameLocal.isServer && ( rolled || rise ) ) {
			StartSound( "snd_jump", SND_CHANNEL_VOICE, 0, true, NULL );
		} else if ( gameLocal.isServer && predicted.hand == jkx::handExtend_t::ForceGetup ) {
			StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, true, NULL );
		}
		if ( previous != predicted.hand && d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
			gameLocal.Printf( "JKX_GETUP slot=%d time=%d until=%d rise=%d roll=%s\n", entityNumber, gameLocal.time,
							  predicted.handUntil, rise, rolled ? clip : "-" );
		}
	}
	if ( jkx::KnockedDown( predicted.hand ) ) {
		movement.speed = 0.0f;
	}
	float scale = 1.0f;
	if ( jkx::SpeedActive( gameLocal.time, predicted.speedUntil ) ) {
		if ( academy ) {
			scale = 1.7f;
		} else {
			const int rank = idMath::ClampInt( 0, 3, ForceRank( "force_speed_level" ) );
			scale		   = idMath::ClampFloat( 1.2f, 1.0f + rank * 0.25f, predicted.speedScale );
			if ( !gameLocal.isClient || IsLocalClient( ) ) {
				predicted.speedScale = scale + 0.005f;
			}
		}
	}
	movement.Force( backward && running && grounded, predicted.gripUntil > gameLocal.time, scale, scopeSlow,
					predicted.grippedUntil > gameLocal.time,
					predicted.enhancement.rageUntil >= gameLocal.time && predicted.enhancement.rageUntil != 0,
					predicted.enhancement.rageRecovery > gameLocal.time );
	const bool	replay = gameLocal.isClient && IsLocalClient( ) && !gameLocal.isNewFrame;
	rollGait_t &gait   = rollGaits[ gameLocal.framenum % 256 ];
	if ( !replay ) {
		gait.saber = { };
	}
	if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
		jkx::saberSpeedMP_t held;
		if ( replay ) {
			const bool sameCommand = OwnsCommandMP( gait, gameLocal.framenum );
			held = jkx::ReplaySaberSpeedMP( gameLocal.time, processedCommandTime, predicted.rejected.attack,
											sameCommand, snapshotSaberSpeed, gait.saber );
		} else {
			const jkxSaberMoveController &moves = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
			if ( moves.StartTime( ) <= gameLocal.time && gameLocal.time < moves.EndTime( ) ) {
				const char *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
				held	   = SaberSpeedMP( moves.Current( ), moves.StartTime( ), moves.EndTime( ), legs, academy );
				gait.saber = held;
			}
		}
		if ( held.Active( gameLocal.time ) ) {
			movement.Saber( SaberStyle( ), backward, held.attack, held.spinning, held.transition );
		}
	} else {
		snapshotSaberSpeed = { };
	}
	const bool rolling = !predicted.jetpack.active && UpdateRoll( movement );
	// BG_AdjustClientSpeed applies both equipped hilt multipliers last,
	// even to the roll override. Replay starts from the original base.
	if ( academy ) {
		static const char *const keys[] = { "sab_primary", "sab_secondary" };
		for ( const char *key : keys ) {
			const idDict *def = jkx::SaberDefinition( spawnArgs.GetString( key ) );
			if ( def ) {
				movement.Scale( def->GetFloat( "moveSpeedScale", "1" ) );
			}
		}
	}
	if ( rolling ) {
		// PM_WalkMove excludes active rolls from the lowered hull speed cap.
		speed		= movement.speed;
		crouchSpeed = movement.speed;
		return;
	}
	speed		= running ? movement.speed : movement.speed * ( 64.0f / 127.0f );
	crouchSpeed = movement.speed * 0.5f;
}

bool jkxMultiplayerPlayer::MustKeepSaberJK2MP( ) const {
	const rollGait_t &gait = rollGaits[ gameLocal.framenum % 256 ];
	return GetGameTitle( ) == jkx::GAME_JK2 &&
		   jkx::KeepSaberJK2MP( predicted.jumpMove, OwnsCommandMP( gait, gameLocal.framenum ) && gait.rolling );
}

bool jkxMultiplayerPlayer::UpdateRoll( jkx::speedMP_t &movement ) {
	const jkx::jumpMove_t move = predicted.jumpMove;
	if ( !jkx::InRollMP( move ) ) {
		if ( spawnArgs.FindKey( "roll_until" ) ) {
			spawnArgs.Delete( "roll_until" );
		}
		return false;
	}
	const int elapsed	= gameLocal.time - predicted.jumpMoveTime;
	const char *getup	  = movement.academy ? jkx::RollGetupClipMP( move, predicted.jumpLegsOnly ) : NULL;
	const int	duration  = getup ? jkx::NominalAnimLength( animator, animator.GetAnim( getup ) )
								  : JumpLegDuration( JumpMoveLengthMP( animator, move ) );
	const int	remaining = duration - elapsed;
	if ( remaining <= 0 || elapsed < 0 || jkx::KnockedDown( predicted.hand ) || predicted.lifted ) {
		predicted.jumpMove = jkx::jumpMove_t::None;
		spawnArgs.Delete( "roll_until" );
		jumpPose = jkx::jumpPoseMP_t( );
		return false;
	}
	if ( movement.academy && !getup && move == jkx::jumpMove_t::RollForward && remaining <= 250 &&
		 ( usercmd.buttons & BUTTON_ATTACK ) && weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
		 !predicted.flight.rank && !predicted.rejected.attack && !WeaponHandActive( ) && !spectating &&
		 !FallingToDeath( ) ) {
		jkxWeaponSaber				 &saber = *static_cast<jkxWeaponSaber *>( weapon );
		const jkxSaberMoveController &moves = saber.HeldMoves( );
		// As for the dual jump, replay the debit from the accepted pose.
		// Never restart the weapon thread or repeat ignition on command replay.
		const bool replay  = gameLocal.isClient && IsLocalClient( ) && !gameLocal.isNewFrame;
		const bool started = replay ? moves.Current( ) == jkx::LS_ROLL_STAB && moves.StartTime( ) == gameLocal.time
									: saber.TryRollStab( true, remaining, predicted.forcePower );
		if ( started ) {
			if ( replay ) {
				predicted.forcePower = Max( 0, predicted.forcePower - jkx::saberAltAttackPowerFB );
			}
			predicted.jumpMove = jkx::jumpMove_t::None;
			spawnArgs.Delete( "roll_until" );
			jumpPose = jkx::jumpPoseMP_t( );
			usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
			return false;
		}
	}
	const int deadline = gameLocal.time + remaining;
	if ( deadline != spawnArgs.GetInt( "roll_until" ) ) {
		spawnArgs.SetInt( "roll_until", deadline );
		spawnArgs.SetInt( "roll_direction", int( move ) - int( jkx::jumpMove_t::RollForward ) );
	}
	const jkx::rollCommandMP_t cmd = getup ? jkx::RollGetupCommandMP( getup, remaining, duration, movement.speed )
										   : jkx::CmdForRollMP( movement.academy, move, remaining, movement.speed );
	if ( cmd.force ) {
		usercmd.forwardmove = cmd.forward;
		usercmd.rightmove	= cmd.right;
		usercmd.upmove		= 0;
		movement.speed		= cmd.speed;
	}
	usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	return true;
}

bool jkxMultiplayerPlayer::TryRoll( const idPhysics_Player &physics, const usercmd_t &cmd, float delta ) {
	if ( cmd.upmove >= 0 || ( !cmd.forwardmove && !cmd.rightmove ) || !physics.IsCrouching( ) ||
		 !physics.HasWalkableSupport( ) || health <= 0 || spectating || noclip || IsInVehicle( ) ||
		 gameLocal.mpGame.ArenaCampaignLocksPlayers( ) || jkx::InRollMP( predicted.jumpMove ) ||
		 jkx::KnockedDown( predicted.hand ) || predicted.lifted ) {
		return false;
	}
	const bool		academy = GetGameTitle( ) == jkx::GAME_JK3;
	jkxWeaponSaber *saber =
		weapon && weapon->IsType( jkxWeaponSaber::Type ) ? static_cast<jkxWeaponSaber *>( weapon ) : NULL;
	const rollGait_t &gait = rollGaits[ gameLocal.framenum % 256 ];
	if ( !OwnsCommandMP( gait, gameLocal.framenum ) || gait.rolling || gait.paired || FallingToDeath( ) ||
		 ( academy && saber && jkx::HiltRestrictsMovementJK3( spawnArgs, "noRolls" ) ) ||
		 !jkx::RollAllowedMP( academy, entityNumber, saber != NULL, GetCurrentWeapon( ) == 12, gait.busy, gait.starting,
							  gait.soulCal ) ) {
		return false;
	}
	if ( stepSupported ) {
		if ( !( academy && gait.soulCal > 250 && gait.soulCal < 700 ) && !gait.running ) {
			return false;
		}
	} else if ( jkx::RollImpactMP( delta, stepWater == WATERLEVEL_FEET, stepWater == WATERLEVEL_WAIST ) < 2.0f ||
				( academy && predicted.hand != jkx::handExtend_t::None ) ) {
		return false;
	}
	const jkx::jumpMove_t direction = jkx::RollForDirectionMP( cmd.forwardmove, cmd.rightmove );
	const int			  duration	= JumpMoveLengthMP( animator, direction );
	if ( duration <= 0 ) {
		return false;
	}
	// PM_TryRoll traces a step above the feet against solid architecture only.
	// Unlike SP, neither MP title requires support at the destination.
	idBounds hull = physics.GetBounds( );
	hull[ 1 ].z	  = hull[ 0 ].z + MovementHullHeight( true );
	hull[ 0 ].z += 18.0f;
	const idMat3 axis		  = idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
	const idVec3 directions[] = { axis[ 0 ], -axis[ 0 ], axis[ 1 ], -axis[ 1 ] };
	const int	 index		  = int( direction ) - int( jkx::jumpMove_t::RollForward );
	const idVec3 end		  = physics.GetOrigin( ) + directions[ index ] * 64.0f;
	trace_t		 trace;
	gameLocal.TraceBounds( this, trace, physics.GetOrigin( ), end, hull, CONTENTS_SOLID, this );
	if ( trace.fraction < 1.0f ) {
		return false;
	}
	if ( saber && gameLocal.isNewFrame && saber->HeldMoves( ).Current( ) > jkx::LS_READY ) {
		saber->StopSwing( );
	}
	StartJumpMove( direction );
	predicted.jumpLegsOnly = false;
	predicted.jumping	   = false;
	predicted.levitating   = false;
	spawnArgs.SetInt( "roll_direction", index );
	spawnArgs.SetInt( "roll_until", gameLocal.time + JumpLegDuration( duration ) );
	usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	if ( gameLocal.isNewFrame && d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_ROLL slot=%d time=%d landing=%d direction=%d duration=%d\n", entityNumber,
						  gameLocal.time, int( !stepSupported ), index, JumpLegDuration( duration ) );
	}
	return true;
}

bool jkxMultiplayerPlayer::SaberBusy( ) const {
	if ( buttonHold.Active( predicted.life, gameLocal.time ) ) {
		return true;
	}
	if ( !weapon ) {
		return false;
	}
	if ( predicted.flight.rank || weapon->GetNextAttackTime( ) > gameLocal.time ) {
		return true;
	}
	// EndTime can expire before the next phase is bound on the same tick.
	return weapon->IsType( jkxWeaponSaber::Type ) &&
		   static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Phase( ) != jkxSaberMoveController::PHASE_NONE;
}

bool jkxMultiplayerPlayer::PickupSentry( ) {
	if ( gameLocal.isClient || !jkx::CanCarryHoldableMP( health, spectating, predicted.sentry ) ) {
		return false;
	}
	predicted.sentry = true;
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_SENTRY_PICKUP slot=%d life=%d time=%d active=%d\n", entityNumber, predicted.life,
						  gameLocal.time, int( predicted.sentryDeployed ) );
	}
	return true;
}

// The sentry is removed on the damage frame. Deliver its world-space event on the
// persistent owner so delayed clients can still play it after the entity slot is reused.
void jkxMultiplayerPlayer::SentryExplosion( int spawnId, const idVec3 &origin ) {
	if ( spawnId == lastSentryExplosion ) {
		return;
	}
	lastSentryExplosion = spawnId;
	const idDict *args	= gameLocal.FindEntityDefDict( "pas_mp", false );
	if ( !args ) {
		return;
	}
	const idVec3	up( 0, 0, 1 );
	rvClientEffect *effect = gameLocal.PlayEffect( *args, "fx_explode", origin, up.ToMat3( ) );
	jkx::SoundAtSpot( origin, declManager->FindSound( args->GetString( "snd_explode" ) ) );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_SENTRY_EXPLOSION spawn=%d effect=%d origin=%s\n", spawnId, int( effect != NULL ),
						  origin.ToString( 2 ) );
	}
}

void jkxMultiplayerPlayer::SentryRemoved( idEntity *sentry ) {
	if ( deployedSentry.GetEntity( ) == sentry ) {
		deployedSentry			 = NULL;
		predicted.sentryDeployed = false;
	}
}

void jkxMultiplayerPlayer::SendSentryExplosion( idEntity *sentry ) {
	const int	 spawnId = gameLocal.GetSpawnId( sentry );
	const idVec3 origin	 = sentry->GetPhysics( )->GetOrigin( );
	byte		 buffer[ 16 ];
	idBitMsg	 msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( spawnId );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( origin[ i ] );
	}
	ServerSendInstanceEvent( EVENT_SENTRY_EXPLOSION, &msg, false, -1 );
	const idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && local->GetInstance( ) == GetInstance( ) ) {
		SentryExplosion( spawnId, origin );
	}
}

#include "ItemButton.inl"

void jkxMultiplayerPlayer::UseSentry( ) {
	idVec3 origin;
	bool   accepted =
		jkx::CanUseSentry( predicted.sentry, predicted.sentryDeployed, !spectating && health > 0, IsInVehicle( ) ) &&
		jkxPortableSentry::CheckPlacement( *this, origin );
	if ( !accepted && gameLocal.isServer && predicted.sentry && !spectating && health > 0 && !IsInVehicle( ) ) {
		ItemFailureMP( predicted.sentryDeployed ? jkx::itemFailureMP_t::Sentry : jkx::itemFailureMP_t::SentryRoom );
	}
	if ( accepted && !gameLocal.isClient && predicted.impulseSequence == 1 && d_rejectFirstInput.GetBool( ) &&
		 d_predictionLog.GetBool( ) && cvarSystem->GetCVarBool( "net_allowCheats" ) ) {
		gameLocal.Printf( "JKX_SENTRY_REJECT slot=%d life=%d\n", entityNumber, predicted.life );
		accepted = false;
	}
	if ( accepted && !gameLocal.isClient ) {
		deployedSentry = jkxPortableSentry::PlaceMP( *this, origin );
		accepted	   = deployedSentry.GetEntity( ) != NULL;
	}
	if ( accepted ) {
		predicted.sentry		 = false;
		predicted.sentryDeployed = true;
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_SENTRY_USE slot=%d accepted=%d carried=%d active=%d\n", entityNumber, int( accepted ),
						  int( predicted.sentry ), int( predicted.sentryDeployed ) );
	}
}

bool jkxMultiplayerPlayer::PickupBinoculars( ) {
	if ( gameLocal.isClient || !jkx::CanCarryHoldableMP( health, spectating, predicted.binoculars ) ) {
		return false;
	}
	predicted.binoculars = true;
	return true;
}

void jkxMultiplayerPlayer::UseBinoculars( ) {
	// Raven's ItemUse_Binoculars checks readiness so a second use cannot
	// restore zoom mid-switch. Academy keeps this guard even with a saber.
	const bool ready = health > 0 && !spectating && !IsInVehicle( ) && weapon && weapon->IsReady( ) &&
					   GetCurrentWeapon( ) == GetIdealWeapon( ) && gameLocal.time >= weapon->GetNextAttackTime( ) &&
					   NetworkChargeStart( weapon ) < 0;
	if ( jkx::CanUseBinoculars( predicted.binoculars, ready, weapon && weapon->IsType( jkxWeaponSaber::Type ),
								predicted.scope.active, gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) ) {
		predicted.usingBinoculars = !predicted.usingBinoculars;
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_BINOCULARS slot=%d weapon=%d carried=%d active=%d\n", entityNumber, GetCurrentWeapon( ),
						  int( predicted.binoculars ), int( predicted.usingBinoculars ) );
	}
}

void jkxMultiplayerPlayer::PresentBinoculars( idInterpolate<float> &viewFov ) {
	const bool active = predicted.usingBinoculars;
	if ( active != spawnArgs.GetBool( "binoculars_active" ) ) {
		if ( active ) {
			const float start = idMath::ClampFloat( 40.0f, 80.0f, DefaultFov( ) );
			viewFov.Init( gameLocal.time, ( start - 40.0f ) / 0.075f, start, 40.0f );
		} else {
			viewFov.Init( gameLocal.time, 100.0f, 40.0f, DefaultFov( ) );
		}
		spawnArgs.SetBool( "binoculars_active", active );
		StartSound( active ? "snd_binoculars_start" : "snd_binoculars_end", SND_CHANNEL_ITEM, 0, false, NULL );
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_OPTICS slot=%d active=%d\n", entityNumber, int( active ) );
		}
	}
	if ( active ) {
		const float fov = viewFov.GetCurrentValue( gameLocal.time );
		if ( d_predictionLog.GetBool( ) && fov == 40.0f && spawnArgs.GetFloat( "optics_fov" ) != fov ) {
			gameLocal.Printf( "JKX_OPTICS_FOV slot=%d fov=%.1f\n", entityNumber, fov );
		}
		spawnArgs.SetFloat( "optics_fov", fov );
	}
}

bool jkxMultiplayerPlayer::PickupMedPack( ) {
	if ( gameLocal.isClient || !jkx::CanCarryHoldableMP( health, spectating, predicted.medpac ) ) {
		return false;
	}
	predicted.medpac = true;
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_MEDPAC_PICKUP slot=%d life=%d\n", entityNumber, predicted.life );
	}
	return true;
}

void jkxMultiplayerPlayer::UseMedPack( bool large ) {
	bool	 &carried = large ? predicted.medpacBig : predicted.medpac;
	const int amount  = spectating || IsInVehicle( )
							? 0
							: jkx::MedPackHeal( carried, health, inventory.maxHealth,
												gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, large );
	if ( amount ) {
		carried = false;
		if ( !gameLocal.isClient ) {
			health += amount;
			ItemCueMP( "medpac" );
		}
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_MEDPAC slot=%d life=%d time=%d amount=%d carried=%d hp=%d\n", entityNumber,
						  predicted.life, gameLocal.time, amount, int( carried ), health );
	}
}

static bool ShieldUsableMP( idPlayer &player ) {
	const idVec3 origin	 = player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	idVec3		 forward = player.viewAngles.ToForward( );
	// Preserve the shorter horizontal reach when looking up or down.
	forward.z				= 0;
	const float		   size = jkx::ShieldHullMP( true );
	const idBounds	   bounds( idVec3( -size, -size, 0 ), idVec3( size, size, size ) );
	const idTraceModel hull( bounds );
	const idClipModel  clip( hull );
	trace_t			   trace;
	gameLocal.TraceBounds( &player, trace, origin, origin + forward * 64, bounds, MASK_SHOT_BOUNDINGBOX, &player );
	// Q4 sweeps do not report startsolid. Only the start of the second
	// trace matters for admission, so check that volume directly.
	return jkx::ShieldClearMP(
		trace.fraction,
		gameLocal.Contents( &player, origin, &clip, mat3_identity, MASK_SHOT_BOUNDINGBOX, &player ) != 0,
		gameLocal.Contents( &player, trace.endpos, &clip, mat3_identity, MASK_SOLID, &player ) != 0 );
}

void jkxMultiplayerPlayer::ApplyImpulseCommand( int impulse ) {
	if ( jkx::GenericItemMP( impulse ) && predicted.rejected.SpawnHeld( PrimaryHeldMP( *this ) ) ) {
		return;
	}
	if ( jkx::AcademyEquipmentImpulse( impulse ) ) {
		if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || health <= 0 || spectating || IsInVehicle( ) ) {
			return;
		}
		if ( impulse == jkx::useBactaBigImpulse ) {
			UseMedPack( true );
		} else if ( gameLocal.isServer &&
					( impulse == jkx::useCloakImpulse || impulse == jkx::useSelectedCloakImpulse ) &&
					predicted.cloak.Admit( gameLocal.time, impulse == jkx::useSelectedCloakImpulse ) ) {
			ApplyCloakJK3MP( !predicted.cloak.active, true );
		}
		// G_ItemUsable rejects jetpack and dispenser tags via BG_IsItemSelectable
		// after the generic command debounce. TryUse owns flight and supply.
		return;
	}
	if ( impulse == jkx::useEWebImpulse ) {
		if ( gameLocal.isServer && spawnArgs.GetBool( "has_eweb" ) && !noclip &&
			 !gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ) {
			jkxEWeb::Use( *this );
		}
		return;
	}
	if ( impulse == jkx::useShieldImpulse ) {
		if ( gameLocal.isServer && portableShield && !spectating && health > 0 && !IsInVehicle( ) ) {
			if ( !ShieldUsableMP( *this ) ) {
				ItemFailureMP( jkx::itemFailureMP_t::ShieldRoom );
				return;
			}
			// Both generic commands consume the item on admission, independently
			// of the smaller placement trace in ItemUse_Shield.
			jkxPortableShield::Place( *this );
			portableShield = false;
			if ( d_predictionLog.GetBool( ) ) {
				gameLocal.Printf( "JKX_SHIELD_USE slot=%d time=%d\n", entityNumber, gameLocal.time );
			}
		}
		return;
	}
	if ( impulse == jkx::useSeekerImpulse ) {
		if ( gameLocal.isServer && seeker && SeekerActive( ) && !spectating && health > 0 && !IsInVehicle( ) ) {
			ItemFailureMP( jkx::itemFailureMP_t::Seeker );
			return;
		}
		if ( gameLocal.isServer && seeker && !SeekerActive( ) && !spectating && health > 0 && !IsInVehicle( ) &&
			 jkxSeekerDrone::Deploy( *this, droneUntil ) ) {
			seeker = false;
			ItemCueMP( "seeker" );
			if ( d_predictionLog.GetBool( ) ) {
				gameLocal.Printf( "JKX_SEEKER_USE slot=%d time=%d\n", entityNumber, gameLocal.time );
			}
		}
		return;
	}
	if ( impulse == jkx::useSentryImpulse ) {
		UseSentry( );
		return;
	}
	if ( impulse == jkx::useBinocularsImpulse ) {
		UseBinoculars( );
		return;
	}
	if ( impulse == jkx::useBactaImpulse ) {
		UseMedPack( );
		return;
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_IMPULSE slot=%d time=%d impulse=%d energy=%d canThrow=%d ready=%d\n", entityNumber,
						  gameLocal.time, impulse, predicted.forcePower, CanThrow( ), predicted.throwReady );
	}
	if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
		 static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Paired( ) ) {
		if ( impulse == 54 && health > 0 && !spectating && !noclip && !gameLocal.mpGame.ArenaCampaignLocksPlayers( ) &&
			 CanThrow( ) ) {
			const int rank = ForceRank( "force_push_level" );
			if ( static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).PushSaberLock( rank ) ) {
				if ( gameLocal.isServer ) {
					StartSoundShader( declManager->FindSound( "jkx/jk2/force/push" ), SND_CHANNEL_BODY, 0, true, NULL );
				}
				predicted.forcePower -= 20;
				predicted.throwReady = gameLocal.time + 1500;
				predicted.enhancement.pullEffect = false;
				if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
					gameLocal.Printf( "JKX_LOCK_PUSH slot=%d time=%d hits=%d energy=%d ready=%d\n", entityNumber,
									  gameLocal.time, rank * 2, predicted.forcePower, predicted.throwReady );
				}
			}
		}
		return;
	}
	if ( impulse != jkx::saberAttackCycleImpulse ) {
		ApplyForceImpulse( impulse );
		return;
	}
	if ( spectating || health <= 0 ) {
		return;
	}
	const int  offense = idMath::ClampInt( 0, 3, ForceRank( "saber_offense" ) );
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	if ( academy ) {
		// OpenJK rejects off-weapon and intermission commands. Only the
		// server knows the admitted Siege class, so use its snapshot for
		// both the pending stance and the blade mask in this mode.
		const mpGameState_t state =
			gameLocal.mpGame.GetGameState( ) ? gameLocal.mpGame.GetGameState( )->GetMPGameState( ) : INACTIVE;
		if ( !weapon || !weapon->IsType( jkxWeaponSaber::Type ) || state == GAMEREVIEW || state == NEXTGAME ||
			 ( gameLocal.isClient && jkx::SiegeJK3MP( ) ) ) {
			return;
		}
		jkx::CycleSaberJK3MP( *this, predicted.style, offense, SaberBusy( ), predicted.flight.rank != 0 );
	} else {
		predicted.style.Cycle( offense, SaberBusy( ) );
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_STYLE slot=%d time=%d style=%d queue=%d\n", entityNumber, gameLocal.time, SaberStyle( ),
						  predicted.style.saberCycleQueue );
	}
}

#include "TeamForce.inl"

// Both titles select every eligible teammate before computing the per-player share.
void jkxMultiplayerPlayer::ForceTeamPower( bool heal, bool selected ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( !selected && academy && !AdmitGenericCommand( heal ? jkx::teamHealImpulse : jkx::teamForceImpulse ) ) {
		return;
	}
	if ( gameLocal.isClient || !gameLocal.IsTeamGame( ) || health <= 0 || spectating || noclip ||
		 gameLocal.mpGame.ArenaCampaignLocksPlayers( ) || IsInVehicle( ) ) {
		return;
	}
	if ( !CanStartForcePower( heal ? jkx::forceLoadout_t::TeamHeal : jkx::forceLoadout_t::TeamForce ) ) {
		return;
	}
	const int rank = ForceRank( heal ? "force_team_heal_level" : "force_team_force_level" );
	int		 &deadline = teamPowerReady[ heal ? 0 : 1 ];
	if ( !jkx::CanUseTeamPower( rank, predicted.forcePower, gameLocal.time, deadline, academy ) ) {
		return;
	}
	const idVec3									  origin = jkx::OutcastActorOrigin( *this );
	const int										  radius = jkx::TeamPowerRadius( rank );
	const pvsHandle_t								  pvs	 = gameLocal.pvs.SetupCurrentPVS( origin );
	idStaticList<jkxMultiplayerPlayer *, MAX_CLIENTS> recipients;
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *other = gameLocal.GetClientByNum( i );
		if ( !other || other == this || !other->IsType( jkxMultiplayerPlayer::Type ) || other->team != team ||
			 other->GetInstance( ) != GetInstance( ) || other->spectating ) {
			continue;
		}
		jkxMultiplayerPlayer *target = static_cast<jkxMultiplayerPlayer *>( other );
		if ( !jkx::TeamPowerRecipient( heal, target->health, target->inventory.maxHealth,
									   target->predicted.forcePower ) ||
			 !ForcePowerUsableOn( *target, heal ? jkx::forceLoadout_t::TeamHeal : jkx::forceLoadout_t::TeamForce ) ) {
			continue;
		}
		const idVec3 position = jkx::OutcastActorOrigin( *target );
		if ( ( position - origin ).LengthSqr( ) <= Square( radius ) && gameLocal.pvs.InCurrentPVS( pvs, position ) ) {
			recipients.Append( target );
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	// Raven ForceTeamHeal defers the drain until at least one teammate
	// can benefit. Collect the whole group first because its size sets the award.
	const int amount = jkx::TeamPowerAmount( recipients.Num( ) );
	if ( !amount ) {
		return;
	}
	predicted.forcePower -= jkx::TeamPowerCost( rank );
	deadline					= jkx::TeamPowerDeadline( academy, gameLocal.time );
	unsigned int recipientsMask = 0;
	for ( int i = 0; i < recipients.Num( ); ++i ) {
		jkxMultiplayerPlayer &target   = *recipients[ i ];
		int					 &resource = heal ? target.health : target.predicted.forcePower;
		const int			  before   = resource;
		resource					   = Min( heal ? target.inventory.maxHealth : 100, before + amount );
		recipientsMask |= 1u << target.entityNumber;
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf(
				"JKX_TEAM_POWER slot=%d target=%d heal=%d time=%d energy=%d before=%d after=%d count=%d\n",
				entityNumber, target.entityNumber, int( heal ), gameLocal.time, predicted.forcePower, before, resource,
				recipients.Num( ) );
		}
	}
	SendTeamPowerMP( heal, recipientsMask );
}

void jkxMultiplayerPlayer::ApplyForceImpulse( int impulse ) {
	if ( spectating || health <= 0 || noclip || gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ||
		 ( impulse == 58 && ( DodgingMP( ) || predicted.handUntil > gameLocal.time || predicted.gripUntil ||
							  predicted.lightningUntil || predicted.drainUntil ) ) ) {
		return;
	}
	const int now	 = gameLocal.time;
	int		 &energy = predicted.forcePower;
	switch ( impulse ) {
		case 54:
		case 55: {
			const bool pull = impulse == 55;
			const int  rank = ForceRank( pull ? "force_pull_level" : "force_push_level" );
			if ( rank < 1 || rank > 3 || !CanThrow( pull ) ) {
				return;
			}
			ForceThrow( rank, pull );
			break;
		}
		case 56:
			if ( ( !ForceSpeedActive( now ) &&
				   ( ForceLimitedJK3MP( ) || !CanStartForcePower( jkx::forceLoadout_t::Speed ) ) ) ||
				 !jkx::ForceSpeed( ForceRank( "force_speed_level" ), now, energy, predicted.speedUntil,
								   predicted.speedCancelTime, predicted.speedScale, gameLocal.GameVariant( ) ) ) {
				return;
			}
			if ( gameLocal.isServer && predicted.speedUntil ) {
				jkx::BotForceSoundMP( entityNumber );
				StartSound( "snd_speed", SND_CHANNEL_BODY, 0, true, NULL );
			}
			predicted.trickCancelTime = predicted.speedCancelTime;
			break;
		case 57: {
			if ( !CanStartForcePower( jkx::forceLoadout_t::Heal ) ) {
				return;
			}
			const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
			const int  amount =
				jkx::ForceHeal( academy, ForceRank( "force_heal_level" ), health, inventory.maxHealth, energy );
			if ( !amount ) {
				return;
			}
			if ( !gameLocal.isClient ) {
				health += amount;
				jkx::BotForceSoundMP( entityNumber );
				StartSound( "snd_heal", SND_CHANNEL_ITEM, 0, true, NULL );
			}
			break;
		}
		case jkx::rageImpulse:
			ToggleEnhancementMP( jkx::forceLoadout_t::Rage );
			break;
		case jkx::protectImpulse:
			ToggleEnhancementMP( jkx::forceLoadout_t::Protect );
			break;
		case jkx::absorbImpulse:
			ToggleEnhancementMP( jkx::forceLoadout_t::Absorb );
			break;
		case jkx::seeingImpulse:
			ToggleEnhancementMP( jkx::forceLoadout_t::See );
			break;
		case 58:
			if ( jkx::TrickActiveMP( predicted.trickUntil, now ) ||
				 CanStartForcePower( jkx::forceLoadout_t::Telepathy ) ) {
				ForceTelepathy( ForceRank( "force_mindtrick_level" ) );
			}
			return;
		default:
			return;
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_CAST slot=%d life=%d frame=%d replay=%d impulse=%d energy=%d\n", entityNumber,
						  predicted.life, gameLocal.framenum, !gameLocal.isNewFrame, impulse, energy );
	}
}

// Resolve from the current voice rather than caching optional cues
// across model changes. The accepted event broadcasts one shader to
// every listener. Replayed commands never roll another voice.
static const idSoundShader *DuelTauntSoundJK3( const char *ordinary, jkx::taunt_t taunt ) {
	idStr voice = ordinary;
	voice.StripFilename( );
	const bool first = taunt != jkx::TAUNT_GLOAT && gameLocal.random.RandomInt( 2 );
	for ( int attempt = 0;; ++attempt ) {
		const char *bank = jkx::DuelTauntBankJK3( taunt, first, attempt );
		if ( !bank ) {
			return NULL;
		}
		const char			*shader = va( "%s/%s%d", voice.c_str( ), bank, 1 + gameLocal.random.RandomInt( 3 ) );
		const idSoundShader *sound	= declManager->FindSound( shader, false );
		if ( sound ) {
			return sound;
		}
	}
}

void jkxMultiplayerPlayer::RequestTaunt( jkx::taunt_t taunt ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool duel	   = gameLocal.gameType == GAME_DUEL;
	const int  command = jkx::genericCommandJK3MP_t::Gesture( int( taunt ) );
	if ( gameLocal.isClient ) {
		if ( !IsLocalClient( ) || !jkx::AdmitTauntMP( academy, taunt, duel, false, false ) ) {
			return;
		}
		// Record the intervening command locally. Only the server plays
		// the gesture, so always send the request for its own clock check.
		AdmitGenericCommand( command );
		byte	 buffer[ 1 ];
		idBitMsg msg;
		msg.Init( buffer, sizeof( buffer ) );
		msg.BeginWriting( );
		if ( taunt == jkx::TAUNT_TAUNT ) {
			msg.WriteByte( PE_TAUNT );
			ClientSendRequestEvent( EVENT_EMOTE, &msg );
		} else {
			msg.WriteByte( int( taunt ) );
			ClientSendRequestEvent( EVENT_DUEL_TAUNT, &msg );
		}
		return;
	}
	if ( !AdmitGenericCommand( command ) ) {
		return;
	}
	const int  now	  = gameLocal.time;
	const bool moving = usercmd.forwardmove || usercmd.rightmove || usercmd.upmove;
	const bool busy = health <= 0 || spectating || noclip || gameLocal.mpGame.ArenaCampaignLocksPlayers( ) || !weapon ||
					  !weapon->IsReady( ) || GetIdealWeapon( ) != GetCurrentWeapon( ) || DodgingMP( ) ||
					  predicted.handUntil > now || jkx::KnockedDown( predicted.hand ) || predicted.gripUntil ||
					  predicted.lightningUntil || predicted.drainUntil || jumpPose.until > now || SaberBusy( ) ||
					  jkxSaberMoveController::IsPaired( this );
	if ( !jkx::AdmitTauntMP( academy, taunt, duel, moving, busy ) ) {
		return;
	}
	const bool			   saber  = weapon->IsType( jkxWeaponSaber::Type );
	const jkx::tauntAnim_t pose =
		jkx::PlayerHiltGesture( *this, taunt, saber, jkx::TauntAnimMP( academy, taunt, saber, SaberStyle( ) ) );
	const int			   anim	  = pose.clip ? animator.GetAnim( pose.clip ) : 0;
	const int			   length = jkx::NominalAnimLength( animator, anim );
	if ( length <= 0 ) {
		return;
	}
	if ( saber && pose.blades ) {
		if ( pose.blades > 0 && jkx::PairedStyleJK3MP( spawnArgs ) ) {
			jkx::RestorePairedStyleJK3MP( *this, predicted.style );
		}
		static_cast<jkxWeaponSaber *>( weapon )->SetSaberActive( pose.blades > 0 );
	}
	// G_SetTauntAnim changes blade state before checking the ground. Even
	// in the air a vocal gesture still produces EV_TAUNT.
	if ( !academy || static_cast<idPhysics_Player *>( GetPlayerPhysics( ) )->HasWalkableSupport( ) ) {
		predicted.hand		= jkx::TauntHandMP( taunt );
		predicted.handUntil = now + ( academy ? length : 1000 );
		if ( !academy ) {
			// Outcast PM_Animate queues EV_TAUNT on the player. Academy's
			// generic gesture sends an external event instead.
			jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Other );
			weapon->nextAttackTime = now + 100;
		}
	}
	if ( taunt != jkx::TAUNT_BOW && taunt != jkx::TAUNT_MEDITATE && spawnArgs.FindKey( "snd_taunt" ) ) {
		const idSoundShader *sound =
			academy && duel ? DuelTauntSoundJK3( spawnArgs.GetString( "snd_taunt" ), taunt ) : NULL;
		if ( sound ) {
			StartSoundShader( sound, SND_CHANNEL_VOICE, 0, true, NULL );
		} else {
			StartSound( "snd_taunt", SND_CHANNEL_VOICE, 0, true, NULL );
		}
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_TAUNT slot=%d time=%d clip=%s until=%d\n", entityNumber, now, pose.clip,
						  predicted.handUntil );
	}
}

bool jkxMultiplayerPlayer::FullBodyTaunt( const char *clip ) {
	if ( clip && clip == GrapplePoseMP( ) ) {
		return true;
	}
	if ( clip && !idStr::Cmp( clip, "BOTH_MEDITATE_END" ) ) {
		return true;
	}
	const idPhysics_Player &physics = *static_cast<idPhysics_Player *>( GetPlayerPhysics( ) );
	return clip && GetGameTitle( ) == jkx::GAME_JK3 && jkx::TauntNumberMP( predicted.hand ) >= 0 &&
		   idStr::Cmp( clip, "BOTH_ENGAGETAUNT" ) && physics.HasWalkableSupport( ) &&
		   physics.GetLinearVelocity( ) == vec3_origin;
}

void jkxMultiplayerPlayer::UpdateTaunt( usercmd_t &cmd ) {
	if ( predicted.hand == jkx::handExtend_t::Taunt &&
		 predicted.handUntil == spawnArgs.GetInt( "privateDuelGestureUntil" ) ) {
		return;
	}
	const int  now	   = gameLocal.time;
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( !academy || predicted.handUntil <= now ) {
		return;
	}
	const int interrupt =
		BUTTON_ATTACK | BUTTON_ZOOM | BUTTON_FORCE | BUTTON_FORCE_GRIP | BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN;
	if ( !jkx::MeditationExitMP( academy, predicted.hand, predicted.handUntil, now ) ) {
		const char *clip = ForceHandPose( );
		if ( jkx::TauntNumberMP( predicted.hand ) < 0 || !FullBodyTaunt( clip ) ) {
			return;
		}
		// Raven PmoveSingle allows attacks, powers and jump/duck to interrupt.
		// Forward or sideways movement alone must not slide the pose.
		if ( cmd.upmove || ( cmd.buttons & interrupt ) ) {
			const int duration = !idStr::Icmp( clip, "BOTH_MEDITATE" )
									 ? jkx::NominalAnimLength( animator, animator.GetAnim( "BOTH_MEDITATE_END" ) )
									 : 0;
			jkx::InterruptTauntMP( predicted.hand, predicted.handUntil, now, duration );
			if ( gameLocal.isNewFrame ) {
				weaponHand = { };
			}
			if ( !predicted.handUntil ) {
				return;
			}
		} else if ( !idStr::Icmp( clip, "BOTH_MEDITATE" ) ) {
			predicted.handUntil = now + 100;
		}
	}
	// BOTH_MEDITATE_END cannot itself be interrupted. Keep the native
	// scoreboard, chat and other interface inputs independent of the hold.
	cmd.forwardmove = 0;
	cmd.rightmove	= 0;
	cmd.upmove		= 0;
	cmd.buttons &= ~interrupt;
	usercmd.buttons &= ~interrupt;
}

int jkxMultiplayerPlayer::GestureTime( ) const {
	// Incoming gestures first become visible at snapshot delivery. Follow the
	// observed actor clock for presentation only, including a local counter.
	return gameLocal.isClient && ( int( predicted.hand ) >= 8 || !IsLocalClient( ) )
			   ? gestureSnapshotTime + Max( 0, gameLocal.realClientTime - gestureReceivedTime )
			   : gameLocal.time;
}

const char *jkxMultiplayerPlayer::ForceHandPose( ) const {
	if ( const char *grapple = GrapplePoseMP( ) ) {
		return grapple;
	}
	if ( const char *dodge = DodgePoseMP( ) ) {
		return dodge;
	}
	const int now = GestureTime( );
	if ( jkx::ForcePoseActiveMP( predicted.drainUntil, now ) ) {
		return "BOTH_FORCEGRIP_HOLD";
	}
	const bool grip = jkx::ForcePoseActiveMP( predicted.gripUntil, now );
	if ( jkx::ForcePoseActiveMP( predicted.lightningUntil, now ) || grip ) {
		const bool				 academy = GetGameTitle( ) == jkx::GAME_JK3;
		const jkx::forceHoldMP_t hold =
			jkx::ForceHoldMP( academy, grip, GetCurrentWeapon( ) == 12, ForceRank( "force_lightning_level" ) );
		if ( hold == jkx::forceHoldMP_t::Grip ) {
			return "BOTH_FORCEGRIP_HOLD";
		}
		return hold == jkx::forceHoldMP_t::TwoHandedLightning ? "BOTH_FORCE_2HANDEDLIGHTNING_HOLD"
															  : "BOTH_FORCELIGHTNING_HOLD";
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 && jkx::ProneMP( predicted.hand ) ) {
		return "BOTH_KNOCKDOWN1";
	}
	if ( !jkx::ForcePoseActiveMP( predicted.handUntil, now ) && !jkx::KnockedDown( predicted.hand ) ) {
		if ( GetGameTitle( ) == jkx::GAME_JK3 && health > 0 && !spectating ) {
			if ( buttonHold.Active( predicted.life, now ) ) {
				return buttonHold.console ? "BOTH_CONSOLE1" : "BOTH_BUTTON_HOLD";
			}
			if ( repairHold.Active( predicted.life, now ) ) {
				return repairHold.console ? "BOTH_CONSOLE1" : "BOTH_BUTTON_HOLD";
			}
		}
		return NULL;
	}
	if ( jkx::MeditationExitMP( GetGameTitle( ) == jkx::GAME_JK3, predicted.hand, predicted.handUntil, now ) ) {
		return "BOTH_MEDITATE_END";
	}
	const int taunt = jkx::TauntNumberMP( predicted.hand );
	if ( taunt >= 0 ) {
		if ( predicted.hand == jkx::handExtend_t::Taunt &&
			 predicted.handUntil == spawnArgs.GetInt( "privateDuelGestureUntil" ) ) {
			return "BOTH_ENGAGETAUNT";
		}
		const jkx::taunt_t action = static_cast<jkx::taunt_t>( taunt );
		const bool		   saber  = weapon && weapon->IsType( jkxWeaponSaber::Type );
		return jkx::PlayerHiltGesture(
				   *this, action, saber,
				   jkx::TauntAnimMP( GetGameTitle( ) == jkx::GAME_JK3, action, saber, SaberStyle( ) ) )
			.clip;
	}
	switch ( predicted.hand ) {
		case jkx::handExtend_t::CounterPull:
		case jkx::handExtend_t::Pull:
			return "BOTH_FORCEPULL";
		case jkx::handExtend_t::CounterPush:
		case jkx::handExtend_t::Push:
			return "BOTH_FORCEPUSH";
		case jkx::handExtend_t::Choke:
			return "BOTH_CHOKE3";
		case jkx::handExtend_t::Getup:
			return "BOTH_GETUP1";
		case jkx::handExtend_t::QuickGetup:
			return "BOTH_FORCE_GETUP_B3";
		case jkx::handExtend_t::ForceGetup:
			return "BOTH_FORCE_GETUP_B1";
		case jkx::handExtend_t::QuickKnockdown:
		case jkx::handExtend_t::Knockdown:
			return "BOTH_KNOCKDOWN1";
		default:
			return NULL;
	}
}

bool jkxMultiplayerPlayer::GetupPushJK3MP( ) const {
	return predicted.enhancement.getupPush && jkx::GetupThrowMP( GetGameTitle( ) == jkx::GAME_JK3, predicted.hand );
}

bool jkxMultiplayerPlayer::CanThrow( bool pull, bool counter ) const {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool getup   = !counter && jkx::GetupThrowMP( academy, predicted.hand );
	if ( !jkx::ThrowWithSaberMP( academy, counter, predicted.flight.rank != 0,
								 gameLocal.serverInfo.GetBool( "g_useWhileThrowing", "1" ) ) ) {
		return false;
	}
	return CanStartForcePower( pull ? jkx::forceLoadout_t::Pull : jkx::forceLoadout_t::Push ) && !WeaponDropping( ) &&
		   !WeaponRaising( ) && predicted.forcePower >= 20 && predicted.throwReady <= gameLocal.time &&
		   ( !WeaponHandActive( ) || getup ) && ( !weapon || weapon->GetNextAttackTime( ) <= gameLocal.time );
}

void jkxMultiplayerPlayer::StartThrowGesture( bool pull, bool counter ) {
	// PW_PULL outlives the hand animation, including a counter or a get-up.
	predicted.enhancement.pullEffect = pull && GetGameTitle( ) == jkx::GAME_JK3;
	if ( gameLocal.isServer ) {
		StartSoundShader( declManager->FindSound( pull ? "jkx/jk2/force/pull" : "jkx/jk2/force/push" ),
						  SND_CHANNEL_BODY, 0, true, NULL );
	}
	if ( !counter && jkx::GetupThrowMP( GetGameTitle( ) == jkx::GAME_JK3, predicted.hand ) ) {
		// Academy preserves the get-up legs. Only Push takes the torso.
		predicted.enhancement.getupPush = !pull;
		predicted.throwReady			= jkx::GetupThrowReadyJK3MP( pull, gameLocal.time, predicted.handUntil );
		return;
	}
	const bool siegeSaber = !counter && pull && GetCurrentWeapon( ) == 2 && jkx::SiegeJK3MP( );
	predicted.hand		 = pull ? jkx::handExtend_t::Pull : jkx::handExtend_t::Push;
	predicted.handUntil	  = gameLocal.time + jkx::ThrowDuration( pull, siegeSaber );
	predicted.throwReady  = predicted.handUntil + ( !counter && !pull && GetGameTitle( ) == jkx::GAME_JK3 ? 100 : 200 );
}

static idVec3 ReflectDirectionMP( const idVec3 &point, const idVec3 &incoming, const idVec3 &forward,
								  const idVec3 &caster, idEntity *shooter, bool own ) {
	idVec3 dir;
	if ( shooter && !own ) {
		const idVec3 source = shooter->IsType( idActor::Type )
								  ? jkx::OutcastActorOrigin( *static_cast<idActor *>( shooter ) )
								  : shooter->GetPhysics( )->GetOrigin( );
		dir					= source - point;
	} else {
		dir = incoming * ( forward * ( own ? point - caster : caster - point ) );
	}
	dir.Normalize( );
	for ( int i = 0; i < 3; ++i ) {
		dir[ i ] += gameLocal.random.CRandomFloat( ) * 0.2f;
	}
	dir.Normalize( );
	return dir;
}

void jkx::deadSaberMotion_t::Push( const idVec3 &caster, const idVec3 &forward ) {
	if ( !stationary ) {
		// WP_SABER keeps its owner and angular trajectory.
		delta		   = ReflectDirectionMP( origin, delta, forward, caster, NULL, false ) * delta.Length( );
		base		   = origin;
		trajectoryTime = gameLocal.time;
	}
}

static bool ThrowVisibleMP( idPlayer &actor, idEntity &other, const idVec3 &origin, const idVec3 &eye,
							const idVec3 &forward, bool academy, pvsHandle_t pvs, bool brush ) {
	const idBounds &bounds = other.GetPhysics( )->GetAbsBounds( );
	const idVec3	center = bounds.GetCenter( );
	idVec3			dir	   = center - origin;
	dir.Normalize( );
	const float distance = bounds.ShortestDistance( origin );
	const float dot		 = dir * forward;
	if ( !jkx::ThrowReachMP( distance, dot, true, academy, false ) ||
		 ( !brush && !gameLocal.pvs.InCurrentPVS( pvs, center ) ) ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( &actor, trace, origin, center, MASK_SHOT_BOUNDINGBOX, &actor );
	const bool waistClear = trace.fraction == 1 || trace.c.entityNum == other.entityNumber;
	if ( !waistClear && academy ) {
		gameLocal.TracePoint( &actor, trace, eye, center, MASK_SHOT_BOUNDINGBOX, &actor );
	}
	return jkx::ThrowReachMP( distance, dot, waistClear, academy,
							  trace.fraction == 1 || trace.c.entityNum == other.entityNumber );
}

static bool ThrowArcMP( idEntity &other, int rank, const idVec3 &eye, const idAngles &angles ) {
	if ( rank == 1 ) {
		return true;
	}
	const float	 halfArc = rank == 2 ? 30 : 90;
	const idVec3 waist	 = other.GetPhysics( )->GetOrigin( ) - other.GetPhysics( )->GetGravityNormal( ) * 24;
	idAngles	 delta	 = ( waist - eye ).ToAngles( ) - angles;
	delta.Normalize180( );
	return idMath::Fabs( delta.pitch ) <= halfArc && idMath::Fabs( delta.yaw ) <= halfArc;
}

void jkxMultiplayerPlayer::ForceThrow( int rank, bool pull ) {
	jkx::BotForceSoundMP( entityNumber );
	predicted.forcePower -= 20;
	StartThrowGesture( pull, false );
	if ( gameLocal.isClient ) {
		return;
	}
	const bool		  academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool		  check	  = jkx::CheckThrowTargetMP( academy, rank );
	const int		  power	 = pull ? jkx::forceLoadout_t::Pull : jkx::forceLoadout_t::Push;
	const idVec3	  origin = GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetGravityNormal( ) * 24;
	const idVec3	  eye	  = CommandEyePosition( );
	const idVec3	  forward = viewAngles.ToForward( );
	idEntity		 *aimed	  = NULL;
	if ( rank == 1 ) {
		trace_t trace;
		gameLocal.TracePoint( this, trace, eye, eye + forward * 512, MASK_PLAYERSOLID, this );
		aimed = gameLocal.GetTraceEntity( trace );
		if ( trace.fraction == 1 || !aimed ||
			 ( check && aimed->IsType( jkxMultiplayerPlayer::Type ) &&
			   !ForcePowerUsableOn( *static_cast<jkxMultiplayerPlayer *>( aimed ), power ) ) ) {
			return;
		}
	}
	const pvsHandle_t pvs	 = gameLocal.pvs.SetupCurrentPVS( origin );
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *other = gameLocal.GetClientByNum( i );
		if ( !other || other == this || !other->IsType( jkxMultiplayerPlayer::Type ) || other->spectating ||
			 other->health <= 0 || other->GetInstance( ) != GetInstance( ) || OnSameTeam( *this, *other ) ||
			 ( rank == 1 && other != aimed ) ||
			 ( rank > 1 && check && !ForcePowerUsableOn( *static_cast<jkxMultiplayerPlayer *>( other ), power ) ) ) {
			continue;
		}
		if ( !ThrowArcMP( *other, rank, eye, viewAngles ) ) {
			continue;
		}
		if ( ThrowVisibleMP( *this, *other, origin, eye, forward, academy, pvs, false ) ) {
			ApplyThrow( *static_cast<jkxMultiplayerPlayer *>( other ), rank, pull );
		}
	}
	// Native point projectiles need not carry solid contents. Collect brush
	// uses first so callbacks cannot invalidate the active entity walk.
	idList<idEntityPtr<idEntity>> brushes;
	idList<idEntityPtr<jkxNPC>>	  disarms;
	for ( idEntity *other = gameLocal.spawnedEntities.Next( ); other; other = other->spawnNode.Next( ) ) {
		if ( ( aimed && aimed != other ) || other->GetInstance( ) != GetInstance( ) || other->IsHidden( ) ) {
			continue;
		}
		if ( other->IsType( idProjectile::Type ) ) {
			idProjectile &missile = *static_cast<idProjectile *>( other );
			if ( jkx::PushMissileMP( pull, missile.IsMovingMissile( ), other->IsType( jkxDeployedCharge::Type ) ) &&
				 ThrowVisibleMP( *this, missile, origin, eye, forward, academy, pvs, false ) ) {
				idEntity	*shooter  = missile.GetOwner( );
				const idVec3 velocity = missile.GetPhysics( )->GetLinearVelocity( );
				const idVec3 dir = ReflectDirectionMP( missile.GetPhysics( )->GetOrigin( ), velocity, forward, origin,
													   shooter, shooter == this );
				missile.RedirectForceMissile( *this, dir,
											  jkx::ReflectedSpeedMP( velocity.Length( ), shooter == this ) );
			}
		} else if ( academy && pull && other->IsType( jkxNPC::Type ) && other->health > 0 && !jkx::SiegeJK3MP( ) &&
					jkx::DuelOpponentMP( *this ) < 0 && ThrowArcMP( *other, rank, eye, viewAngles ) &&
					ThrowVisibleMP( *this, *other, origin, eye, forward, academy, pvs, false ) ) {
			disarms.Alloc( ) = static_cast<jkxNPC *>( other );
		} else if ( !pull && other->IsType( jkxDeadSaber::Type ) ) {
			if ( ThrowVisibleMP( *this, *other, origin, eye, forward, academy, pvs, false ) ) {
				static_cast<jkxDeadSaber *>( other )->Push( origin, forward );
			}
		} else if ( academy ) {
			const bool button = other->IsType( jkxBinaryMover::Type ) && !other->IsUseInactive( ) &&
								!idStr::Icmp( other->spawnArgs.GetString( "source_classname" ), "func_button" ) &&
								jkx::PushButtonJK3MP( pull, other->spawnArgs.GetInt( "source_spawnflags" ) );
			if ( ( button || jkx::ForceStatic( *other, pull ) ) &&
				 ThrowVisibleMP( *this, *other, origin, eye, forward, academy, pvs, true ) ) {
				brushes.Alloc( ) = other;
			}
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	// LaunchItem inserts a new entity. Finish gathering candidates first.
	for ( int i = 0; i < disarms.Num( ); ++i ) {
		if ( disarms[ i ].GetEntity( ) ) {
			disarms[ i ]->PullWeaponJK3MP( *this, rank );
		}
	}
	jkx::ForceDoor( *this, origin, eye, forward, 1024.0f, 0.6f, pull, rank );
	for ( int i = 0; i < brushes.Num( ); ++i ) {
		idEntity *other = brushes[ i ].GetEntity( );
		if ( !other || other->IsUseInactive( ) ) {
			continue;
		}
		if ( other->IsType( jkxBinaryMover::Type ) ) {
			jkxBinaryMover &button = *static_cast<jkxBinaryMover *>( other );
			if ( button.GetMoverState( ) == MOVER_POS1 ) {
				button.Use_BinaryMover( this );
			}
		} else {
			other->ProcessEvent( &EV_Activate, this );
		}
	}
	BreakSpawnProtection( );
	// A surviving grip will refresh this marker on its next update.
	if ( predicted.grippedUntil > gameLocal.time ) {
		predicted.grippedUntil = 0;
	}
}

static bool BoundArenaWeapon( const idDict &args, int slot, bool academy ) {
	// Raven's weaponData always has the selected ordinal. Native cycling
	// and pickup grants must agree on which bindings can be equipped.
	const jkx::weapon_t type = jkx::ArenaWeapon( slot, academy );
	const char		   *name = args.GetString( va( "def_weapon%d", slot ) );
	if ( type == jkx::weapon_t::WP_NONE || jkxWeaponFire::FromDefinition( name ) != type ) {
		return false;
	}
	const idDeclEntityDef *definition = gameLocal.FindEntityDef( name, false );
	return definition && definition->GetState( ) != DS_DEFAULTED;
}

bool jkxMultiplayerPlayer::CanSelectArenaWeapon( int slot ) const {
	if ( jkx::JediMasterMP( ) && ( slot == 2 ) != isJediMaster ) {
		return false;
	}
	if ( slot != 2 && spawnArgs.GetInt( "privateDuelOpponent" ) ) {
		return false;
	}
	const bool			academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const jkx::weapon_t type	= jkx::ArenaWeapon( slot, academy );
	if ( type == jkx::weapon_t::WP_NONE || !( inventory.weapons & ( 1 << slot ) ) || spectating || OperatingGun( ) ||
		 !BoundArenaWeapon( spawnArgs, slot, academy ) ) {
		return false;
	}
	// CG_WeaponSelectable accepts either fire mode. The shared blaster
	// supply pays for Outcast's pistol, while Academy's pistol is free.
	const int ammo = WeaponReserve( slot );
	return jkx::WeaponSelectable( type, ammo, HasDetPackPlanted( ), academy );
}

int jkxMultiplayerPlayer::CycleArenaWeapon( int selected, bool next ) const {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	for ( int i = 0; i < ( academy ? 16 : 13 ); ++i ) {
		selected = jkx::ArenaCycleStep( selected, next, academy );
		if ( selected < 0 || CanSelectArenaWeapon( selected ) ) {
			return selected;
		}
	}
	return -1;
}

int jkxMultiplayerPlayer::ArenaExplosive( int current, int requested, bool wrapped ) const {
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	for ( int i = 0; i < 3; ++i ) {
		const int slot = jkx::ArenaExplosiveCandidate( academy, current, requested, i, wrapped );
		if ( slot < 0 || CanSelectArenaWeapon( slot ) ) {
			return slot;
		}
	}
	return -1;
}

int jkxMultiplayerPlayer::RetailArenaWeapon( int current, int number, bool clean ) const {
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	if ( spectating || OperatingGun( ) || ( clean && !academy ) ) {
		return -1;
	}
	if ( number == 1 && current == 2 ) {
		// CG_Weapon_f routes a repeated saber command through sv_saberswitch.
		return SaberBusy( ) ? -1 : -2;
	}
	const int slot = jkx::ArenaSelection( academy, clean, number, ( inventory.weapons & ( 1 << 2 ) ) != 0 );
	if ( slot >= 9 && slot <= 11 ) {
		return ArenaExplosive( current, slot, !academy && number == 13 );
	}
	return CanSelectArenaWeapon( slot ) ? slot : -1;
}

int jkxMultiplayerPlayer::ForceAmmoMP( ) const {
	static_assert( jkx::forceAmmoPoolMP < MAX_AMMO );
	// A replacement ammo_types may already own this slot. Compare the
	// numeric values just as GetAmmoIndexForName does, including "012".
	const idDict *types = gameLocal.FindEntityDefDict( "ammo_types", false );
	if ( !types ) {
		return -1;
	}
	for ( int i = 0; i < types->GetNumKeyVals( ); ++i ) {
		if ( atoi( types->GetKeyVal( i )->GetValue( ) ) == jkx::forceAmmoPoolMP ) {
			return -1;
		}
	}
	return Max( 0, inventory.ammo[ jkx::forceAmmoPoolMP ] );
}

// Only blaster and rocket weapon reserves live in the SDK inventory.
// The other weapons use HoldCharge keys and the JKX snapshot extension.
int jkxMultiplayerPlayer::WeaponReserve( int slot ) const {
	slot = jkx::ArenaAmmoSlot( slot );
	if ( slot == 1 || slot == 8 ) {
		return inventory.ammo[ inventory.AmmoIndexForAmmoClass( slot == 1 ? "ammo_blaster" : "ammo_rocketlauncher" ) ];
	}
	const arsenalPickupPolicy_t *policy = ArsenalPickupPolicy( slot );
	return policy && *policy->ammoKey ? spawnArgs.GetInt( policy->ammoKey ) : 0;
}

void jkxMultiplayerPlayer::SetWeaponReserve( int slot, int amount ) {
	slot = jkx::ArenaAmmoSlot( slot );
	if ( slot == 1 || slot == 8 ) {
		inventory.ammo[ inventory.AmmoIndexForAmmoClass( slot == 1 ? "ammo_blaster" : "ammo_rocketlauncher" ) ] =
			amount;
	} else {
		const arsenalPickupPolicy_t *policy = ArsenalPickupPolicy( slot );
		if ( policy && *policy->ammoKey ) {
			spawnArgs.SetInt( policy->ammoKey, amount );
		}
	}
}

#include "DeathDrops.inl"

void jkxMultiplayerPlayer::ClearTimedPowerupsMP( ) {
	lightUntil	   = 0;
	darkUntil	   = 0;
	boonUntil	   = 0;
	ysalamiriUntil = 0;
}

void jkxMultiplayerPlayer::RemovePowerups( ) {
	if ( !gameLocal.isServer ) {
		return;
	}
	// Both MP Use_target_remove_powerups handlers return one carried flag
	// before clearing the powerup array. Clearing first would strand the flag.
	const bool	 boon	  = HasForceBoon( );
	int			 returned = -1;
	rvGameState *state	  = gameLocal.mpGame.GetGameState( );
	if ( gameLocal.IsFlagGameType( ) && state && state->IsType( rvCTFGameState::GetClassType( ) ) ) {
		const int flags[] = { POWERUP_CTF_MARINEFLAG, POWERUP_CTF_STROGGFLAG, POWERUP_CTF_ONEFLAG };
		for ( int flag : flags ) {
			if ( PowerUpActive( flag ) ) {
				rvItemCTFFlag::ResetFlag( flag );
				returned = flag;
				break;
			}
		}
	}
	// Force timers are tracked alongside native powerups. Holdables, Force ranks
	// and sustained Force actions have separate owners in both titles.
	ClearTimedPowerupsMP( );
	ApplyCloakJK3MP( false, true );
	ClearPowerUps( );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_REMOVE_POWERUPS slot=%d time=%d flag=%d boon=%d active=%d powerups=%d\n", entityNumber,
						  gameLocal.time, returned, int( boon ), int( HasForceBoon( ) ), inventory.powerups );
	}
}

void jkxMultiplayerPlayer::TossClientWeapon( const idVec3 &velocity ) {
	// Mounted guns replace ps.weapon in Raven. The native mount hides
	// the carried weapon instead, so never disarm that underlying slot.
	if ( !gameLocal.isServer || isJediMaster || health <= 0 || spectating || OperatingGun( ) || CurrentMountJK3MP( ) ) {
		return;
	}
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const int slot = GetCurrentWeapon( );
	if ( !jkx::TossQuantity( slot, academy ) || !( inventory.weapons & ( 1 << slot ) ) ) {
		return;
	}
	const int reserve = WeaponReserve( slot );
	const int count	  = jkx::TossCount( slot, reserve, jkx::SiegeJK3MP( ), academy );
	if ( count <= 0 ) {
		return;
	}
	const char *pickup = spawnArgs.GetString( va( "def_toss%d", slot ) );
	if ( !pickup[ 0 ] ) {
		return;
	}
	idEntity *item = LaunchItem( *this, pickup, slot, count, velocity, true );
	if ( !item ) {
		return;
	}
	SetWeaponReserve( slot, reserve - count );
	if ( jkx::RemoveOnToss( slot, reserve - count, academy ) ) {
		inventory.weapons &= ~( 1 << slot );
		if ( weapon ) {
			// A disarm replaces the weapon. Ending input alone would release
			// a charged shot while the native replacement is being selected.
			if ( weapon->IsType( jkxWeapon::Type ) ) {
				static_cast<jkxWeapon *>( weapon )->ReconcileCharge( -1, gameLocal.time );
			} else if ( weapon->IsType( jkxWeaponBryar::Type ) ) {
				static_cast<jkxWeaponBryar *>( weapon )->ReconcileCharge( -1, gameLocal.time );
			}
			weapon->EndAttack( );
		}
		if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
			const int first = jkx::FirstWeaponJK3MP( inventory.weapons );
			if ( first >= 0 ) {
				SelectWeapon( first, false );
				// CG_EntityEvent flashes Force on a saber and leaves it equipped.
				// Otherwise CG_OutOfAmmoChange skips the newly selected weapon.
				if ( first != 2 ) {
					const char *name = spawnArgs.GetString( va( "def_weapon%d", first ) );
					jkxWeaponFire::OutOfAmmoChange( *this, jkxWeaponFire::FromDefinition( name ) );
				}
			}
		} else {
			jkxWeaponFire::OutOfAmmoChange( *this, jkxWeaponFire::Equipped( *this ) );
		}
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_DISARM slot=%d weapon=%d count=%d reserve=%d owned=%d item=%d time=%d\n", entityNumber,
						  slot, count, WeaponReserve( slot ), ( inventory.weapons >> slot ) & 1, item->entityNumber,
						  gameLocal.time );
	}
}

int jkxMultiplayerPlayer::ArenaItemSlot( const idStr &item, bool academy ) {
	const jkx::arenaItemDef_t *definition = jkx::FindItemMP( item, academy );
	return definition ? definition->slot[ academy ] : -1;
}

static idCVar cg_predictItems( "cg_predictItems", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO | CVAR_BOOL,
							   "Predict local multiplayer item pickups" );

bool jkxMultiplayerPlayer::CanGrabArenaItem( const idDict &args, const jkx::arenaItemDef_t &definition ) const {
	if ( ( isJediMaster &&
		   ( definition.type == jkx::arenaItemType_t::WEAPON || definition.type == jkx::arenaItemType_t::AMMO ) ) ||
		 ( jkx::JediMasterMP( ) && definition.type == jkx::arenaItemType_t::WEAPON &&
		   definition.slot[ GetGameTitle( ) == jkx::GAME_JK3 ] == 2 ) ) {
		return false;
	}
	if ( health <= 0 || spectating || jkx::DuelOpponentMP( *this ) >= 0 ||
		 jkx::ExcludeArenaItem( gameLocal.IsTeamGame( ), args.GetInt( "notfree" ), args.GetInt( "notteam" ) ) ) {
		return false;
	}
	const bool	academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( academy && JediVsMercJK3MP( ) &&
		 !jkx::JediMercPickupJK3MP( JediLoadoutJK3MP( spawnArgs ), definition.type, definition.tag[ 1 ] ) ) {
		return false;
	}
	const idStr item	= definition.classname;
	switch ( definition.type ) {
		case jkx::arenaItemType_t::HEALTH:
			return !predicted.enhancement.rageUntil &&
				   health < jkx::ArenaHealthLimit( inventory.maxHealth, definition.quantity );
		case jkx::arenaItemType_t::ARMOR:
			return jkx::ArenaArmorGain( academy, inventory.armor, inventory.maxHealth, definition ) != 0;
		case jkx::arenaItemType_t::POWERUP:
			return jkx::CanGrabPowerupMP( definition.tag[ academy ], HasTimedYsalamiriMP( ),
										  spawnArgs.GetInt( "force_side" ), gameLocal.isServer );
		case jkx::arenaItemType_t::HOLDABLE:
			if ( item == "item_medpac" ) {
				return !predicted.medpac;
			}
			if ( item == "item_medpac_big" ) {
				return academy && !predicted.medpacBig;
			}
			if ( item == "item_jetpack" ) {
				return academy && !predicted.jetpack.carried;
			}
			if ( item == "item_cloak" ) {
				return academy && !predicted.cloak.carried;
			}
			if ( item == "item_healthdisp" ) {
				return academy && !hasHealthDispenser;
			}
			if ( item == "item_ammodisp" ) {
				return academy && !hasAmmoDispenser;
			}
			if ( item == "item_binoculars" ) {
				return !predicted.binoculars;
			}
			if ( item == "item_sentry_gun" ) {
				return !predicted.sentry;
			}
			if ( item == "item_eweb_holdable" ) {
				return academy && !spawnArgs.GetBool( "has_eweb" );
			}
			return ( item == "item_shield" && !portableShield ) || ( item == "item_seeker" && !seeker );
		case jkx::arenaItemType_t::TEAM:
			return false;
		case jkx::arenaItemType_t::AMMO:
			if ( item == "ammo_force" ) {
				return jkx::CanGrabForceAmmoMP( ForceAmmoMP( ) );
			}
			if ( academy && item == "ammo_all" ) {
				return true;
			}
			break;
		case jkx::arenaItemType_t::WEAPON:
			break;
	}
	const int  slot		  = definition.slot[ academy ];
	const bool weaponItem = definition.type == jkx::arenaItemType_t::WEAPON;
	if ( slot < 0 ||
		 ( ( weaponItem || ( slot >= 9 && slot <= 11 ) ) && !BoundArenaWeapon( spawnArgs, slot, academy ) ) ) {
		return false;
	}
	const int  maximum = jkx::ArenaAmmoLimit( slot, 0 );
	const int  current = WeaponReserve( slot );
	const bool owned   = ( inventory.weapons & ( 1 << slot ) ) != 0;
	return weaponItem ? jkx::CanGrabArenaWeapon( academy, slot, owned && !args.GetBool( "dropped" ), current, maximum )
					  : current < maximum;
}

bool jkxMultiplayerPlayer::CanGrabTossMP( const idDict &args ) const {
	if ( isJediMaster || ( jkx::JediMasterMP( ) && args.GetInt( "tossSlot" ) == 2 ) ) {
		return false;
	}
	// A moveable item's physics snapshot does not contain Raven's previous
	// owner or regrab deadline. A client cannot distinguish a death drop
	// from its own recent disarm, so wait for the server pickup in that case.
	if ( gameLocal.isClient && ( !args.FindKey( "tossOwner" ) || !args.FindKey( "tossUntil" ) ) ) {
		return false;
	}
	const int  slot	   = args.GetInt( "tossSlot" );
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	// BG_CanItemBeGrabbed checks the Jedi loadout before EF_DROPPEDWEAPON.
	// Dropping a gun bypasses weapon stay, not the class restriction.
	if ( academy && JediVsMercJK3MP( ) &&
		 !jkx::JediMercPickupJK3MP( JediLoadoutJK3MP( spawnArgs ), jkx::arenaItemType_t::WEAPON,
									jkx::ArenaWeaponTag( slot, true ) ) ) {
		return false;
	}
	return health > 0 && !spectating && jkx::DuelOpponentMP( *this ) < 0 && jkx::TossQuantity( slot, academy ) &&
		   BoundArenaWeapon( spawnArgs, slot, academy ) &&
		   jkx::CanGrabToss( args.GetInt( "tossOwner" ), gameLocal.GetSpawnId( this ), args.GetInt( "tossUntil" ),
							 gameLocal.time ) &&
		   jkx::CanGrabDroppedWeapon( academy, slot, WeaponReserve( slot ), jkx::ArenaAmmoLimit( slot, 0 ) );
}

#include "ItemPrediction.inl"

bool jkxMultiplayerPlayer::PickupArenaItem( const idDict &args ) {
	if ( !gameLocal.isServer ) {
		return false;
	}
	const bool				   academy	  = GetGameTitle( ) == jkx::GAME_JK3;
	const jkx::arenaItemDef_t *definition = jkx::FindItemMP( args.GetString( "arena_item" ), academy );
	if ( !definition || !CanGrabArenaItem( args, *definition ) ) {
		return false;
	}
	const idStr item  = definition->classname;
	const int	count	= args.GetInt( "count" );
	const bool	siege	= academy && jkx::SiegeJK3MP( );
	const bool	doubled = siege && spawnArgs.GetBool( "siege_double_ammo" );
	if ( item == "ammo_all" && academy ) {
		constexpr int slots[] = { 1, 3, 5, 8, 11, 9, 10 };
		for ( int slot : slots ) {
			const int  current = WeaponReserve( slot );
			const bool owned   = ( inventory.weapons & ( 1 << slot ) ) != 0;
			const int  gain	   = jkx::AmmoAllGainJK3MP( slot, siege, doubled, owned, current );
			if ( gain ) {
				SetWeaponReserve(
					slot, jkx::GrantAmmo( spawnArgs, jkx::ArenaReserveKey( slot ), current, gain, current + gain ) );
			}
		}
		// BG_CanItemBeGrabbed accepts the all-ammo tag even at capacity.
		return true;
	}
	if ( definition->type == jkx::arenaItemType_t::HOLDABLE ) {
		// Pickup_Holdable selects the acquired item. Preserve the last
		// selection on a duplicate or when BG_IsItemSelectable excludes it.
		const int tag = definition->tag[ academy ? 1 : 0 ];
		if ( jkx::SelectablePickupMP( academy, tag ) ) {
			selectedHoldable	 = jkx::PickupSlotMP( academy, tag );
			classicSelector.item = selectedHoldable;
			++selectionSerial;
		}
	}
	if ( item == "item_medpac_big" ) {
		predicted.medpacBig = true;
		return true;
	}
	if ( item == "item_jetpack" ) {
		predicted.jetpack.carried = true;
		return true;
	}
	if ( item == "item_cloak" ) {
		predicted.cloak.carried = true;
		return true;
	}
	if ( item == "item_ammodisp" || item == "item_healthdisp" ) {
		hasDispenser = true;
		if ( item == "item_ammodisp" ) {
			hasAmmoDispenser = true;
		} else {
			hasHealthDispenser = true;
		}
		return true;
	}
	if ( item == "item_eweb_holdable" ) {
		spawnArgs.SetBool( "has_eweb", true );
		return true;
	}
	if ( item == "item_medpac" ) {
		return PickupMedPack( );
	}
	if ( item == "item_binoculars" ) {
		return PickupBinoculars( );
	}
	if ( item == "item_sentry_gun" ) {
		return PickupSentry( );
	}
	if ( item == "item_shield" ) {
		portableShield = true;
	} else if ( item == "item_seeker" ) {
		seeker = true;
	} else if ( definition->type == jkx::arenaItemType_t::POWERUP ) {
		const int tag = definition->tag[ academy ];
		if ( tag == 15 ) {
			lightUntil = 0;
			darkUntil  = 0;
			boonUntil  = 0;
		}
		int *const timers[] = { &lightUntil, &darkUntil, &boonUntil, &ysalamiriUntil };
		int		  &deadline = *timers[ tag - 12 ];
		deadline			= jkx::PowerupDeadlineMP( gameLocal.time, deadline, count ? count : definition->quantity );
		spawnArgs.Set( va( "toss_powerup_%d", tag ),
					   args.GetString( "toss_powerup", tag == 14 ? "toss_force_boon" : "" ) );
	} else if ( definition->type == jkx::arenaItemType_t::HEALTH ) {
		const int maximum = jkx::ArenaHealthLimit( inventory.maxHealth, definition->quantity );
		health += jkx::HealthPickupAmount( health, maximum, definition->quantity, count );
	} else if ( definition->type == jkx::arenaItemType_t::ARMOR ) {
		const int gain = jkx::ArenaArmorGain( academy, inventory.armor, inventory.maxHealth, *definition );
		inventory.armor += gain;
	} else if ( item == "ammo_force" ) {
		// The grab check uses 100. OpenJK's Siege bonus applies to every
		// Add_Ammo pool, including AMMO_FORCE, independently of Force energy.
		int		 &reserve  = inventory.ammo[ jkx::forceAmmoPoolMP ];
		const int quantity = count ? count : definition->quantity;
		const int after	   = jkx::ArenaAmmoAfterPickup( academy, reserve, jkx::forceAmmoMaxMP, quantity, doubled );
		reserve			   = jkx::GrantAmmo( spawnArgs, "ammo_force", reserve, quantity, after );
	} else {
		const int  slot		 = definition->slot[ academy ];
		const bool isWeapon	 = definition->type == jkx::arenaItemType_t::WEAPON;
		const bool dropped	 = args.GetBool( "dropped" );
		const bool explosive = slot >= 9 && slot <= 11;
		const int  maximum	 = jkx::ArenaAmmoLimit( slot, 0 );
		const int  current	 = WeaponReserve( slot );
		int		   quantity	 = count ? count : definition->quantity;
		if ( isWeapon ) {
			const int compare = jkx::ArenaComparisonSlot( slot, academy );
			const int supply =
				jkx::CompareEmplacedMP( slot, academy ) ? spawnArgs.GetInt( "ammo_emplaced" )
				: compare ? jkx::SignedReserve( spawnArgs, jkx::ArenaReserveKey( compare ), WeaponReserve( compare ) )
						  : 0;
			quantity = jkx::ArenaWeaponQuantity( quantity, supply, gameLocal.gameType == GAME_TDM && !siege, dropped );
		}
		const int after = jkx::ArenaAmmoAfterPickup( academy, current, maximum, quantity, doubled );
		SetWeaponReserve( slot, jkx::GrantAmmo( spawnArgs, jkx::ArenaReserveKey( slot ), current, quantity, after ) );
		// Touch_Item grants the matching weapon for explosive ammo, but never for loose rockets.
		if ( isWeapon || ( explosive && WeaponReserve( slot ) > 0 ) ) {
			inventory.weapons |= 1 << slot;
		}
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_RESERVE slot=%d item=%s before=%d after=%d owned=%d\n", entityNumber, item.c_str( ),
							  current, WeaponReserve( slot ), int( ( inventory.weapons & ( 1 << slot ) ) != 0 ) );
		}
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_PICKUP slot=%d item=%s weapons=%d health=%d armor=%d time=%d\n", entityNumber,
						  item.c_str( ), inventory.weapons, health, inventory.armor, gameLocal.time );
	}
	return true;
}

bool jkxMultiplayerPlayer::PickupDroppedWeapon( const idDict &args ) {
	const int slot	= args.GetInt( "tossSlot" );
	const bool academy	= GetGameTitle( ) == jkx::GAME_JK3;
	const int  fallback = jkx::TossQuantity( slot, academy );
	if ( !gameLocal.isServer || !CanGrabTossMP( args ) ) {
		return false;
	}
	const int maximum = jkx::ArenaAmmoLimit( slot, 0 );
	const int reserve = WeaponReserve( slot );
	inventory.weapons |= 1 << slot;
	const bool doubled = jkx::SiegeJK3MP( ) && spawnArgs.GetBool( "siege_double_ammo" );
	const int  count	= args.GetInt( "tossCount" );
	const int  quantity = jkx::ArenaWeaponQuantity( count ? count : fallback, 0, false, true );
	const int  after	= jkx::ArenaAmmoAfterPickup( academy, reserve, maximum, quantity, doubled );
	SetWeaponReserve( slot, jkx::GrantAmmo( spawnArgs, jkx::ArenaReserveKey( slot ), reserve, quantity, after ) );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_RECLAIM slot=%d weapon=%d before=%d reserve=%d time=%d\n", entityNumber, slot, reserve,
						  WeaponReserve( slot ), gameLocal.time );
	}
	return true;
}

void jkxMultiplayerPlayer::ApplyThrow( jkxMultiplayerPlayer &target, int rank, bool pull ) {
	target.ApplyThrowFromMP( *this, rank, pull );
}

void jkxMultiplayerPlayer::ApplyThrowFromMP( idActor &caster, int rank, bool pull ) {
	jkxMultiplayerPlayer &target = *this;
	jkxMultiplayerPlayer *player =
		caster.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( &caster ) : NULL;
	// Outcast plays the absorption cue on the player caster.
	const int residual = ( player ? player : this )->AbsorbConversionMP( target, rank, 20 );
	if ( residual >= 0 ) {
		// Even a fully absorbed shove reaches the minimum speed clamp.
		rank = residual;
	}
	const bool	 academy	  = caster.GetGameTitle( ) == jkx::GAME_JK3;
	const bool	 siegePull	  = academy && pull && jkx::SiegeJK3MP( );
	const idVec3 towardCaster = caster.GetPhysics( )->GetOrigin( ) - target.GetPhysics( )->GetOrigin( );
	const float	 yaw	 = siegePull ? idMath::AngleNormalize180( towardCaster.ToYaw( ) - target.viewAngles.yaw ) : 0;
	int			 defense	  = jkx::ThrowDefense( target.ForceRank( pull ? "force_pull_level" : "force_push_level" ),
												   target.usercmd.forwardmove || target.usercmd.rightmove );
	if ( academy && g_debugMelee.GetBool( ) && target.StuckToWall( ) ) {
		// G_LetGoOfWall ends the rebound without applying its normal launch.
		target.predicted.jumpMove	  = jkx::jumpMove_t::None;
		target.predicted.jumpLegsOnly = false;
		defense						  = 0;
	}
	const bool	 ready	 = defense && target.CanThrow( pull, true ) &&
						   jkx::CanCounterThrowMP( academy, target.GetPhysics( )->HasGroundContacts( ),
												   NetworkChargeStart( target.weapon ) >= 0, siegePull, pull, yaw );
	const int	 counter = ready ? defense : 0;
	if ( counter ) {
		target.StartThrowGesture( pull, true );
		target.predicted.hand = pull ? jkx::handExtend_t::CounterPull : jkx::handExtend_t::CounterPush;
	}
	idVec3		dir		 = -towardCaster;
	const float distance = dir.Normalize( );
	if ( pull && distance <= 256.0f &&
		 jkx::CanPullWeapon( rank, counter, distance, 1 + gameLocal.random.RandomInt( 10 ) ) ) {
		idVec3 direction = towardCaster + idVec3( 0, 0, 64 );
		direction.Normalize( );
		target.TossClientWeapon( direction * 500.0f );
	}
	const bool knockdown =
		academy ? jkx::ThrowKnockdownJK3MP( rank, defense, distance, target.IsInVehicle( ) || target.OperatingGun( ) )
				: jkx::ThrowKnockdown( rank, defense, distance );
	if ( knockdown && ( !jkx::KnockedDown( target.predicted.hand ) || target.predicted.handUntil <= gameLocal.time ) ) {
		target.predicted.hand			= jkx::handExtend_t::QuickKnockdown;
		target.predicted.handUntil		= gameLocal.time + ( academy ? 700 : 1100 );
	}
	if ( academy && target.IsInVehicle( ) ) {
		EjectForceRiderJK3MP( target, false, rank, distance );
	}
	if ( player && player->predicted.grippedUntil > gameLocal.time && target.predicted.gripUntil &&
		 target.predicted.gripTarget == gameLocal.GetSpawnId( player ) &&
		 rank >= target.ForceRank( "force_grip_level" ) ) {
		target.StopGrip( 1000 );
		player->predicted.grippedUntil = 0;
	}
	const int speed	   = jkx::ThrowSpeed( rank, counter, distance );
	idVec3	  velocity = dir * ( pull ? -speed : speed );
	if ( int( target.GetPhysics( )->GetLinearVelocity( ).z ) == 0 ) {
		velocity.z = Max( 128.0f, velocity.z );
	}
	if ( academy ) {
		target.predicted.enhancement.pushEffectTime = gameLocal.time + 600;
	}
	target.GetPhysics( )->SetLinearVelocity( velocity );
	target.RememberPusher( &caster );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf(
			"JKX_SHOVE slot=%d target=%d pull=%d rank=%d counter=%d speed=%d vz=%.2f hand=%d ready=%d frame=%d\n",
			caster.entityNumber, target.entityNumber, pull, rank, counter, speed, velocity.z,
			target.predicted.handUntil - gameLocal.time, target.predicted.throwReady - gameLocal.time,
			gameLocal.framenum );
	}
}

int jkxMultiplayerPlayer::ForceRank( const char *key ) const {
	// Test loadouts come from the server, including during command replay.
	const int rank = gameLocal.serverInfo.GetInt( "d_predictionForceRank" );
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP && rank > 0 && rank <= 3 ) {
		return rank;
	}
	const int base = spawnArgs.GetInt( key );
	if ( HasEnlightenment( false ) || HasEnlightenment( true ) ) {
		for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
			if ( !idStr::Icmp( key, forceKeysMP[ i ] ) ) {
				return jkx::EffectiveForceRankMP( i, base, spawnArgs.GetInt( "force_side" ), true );
			}
		}
	}
	return base;
}

jkx::forceUseMP_t jkxMultiplayerPlayer::ForceUse( ) const {
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool paired  = weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
						 static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Paired( );
	return { academy,
			 HasYsalamiri( ),
			 paired,
			 FallingToDeath( ),
			 academy &&
				 ( OperatingGun( ) || IsInVehicle( ) || ( JediVsMercJK3MP( ) && !JediLoadoutJK3MP( spawnArgs ) ) ),
			 academy && BrokenLimbsAtJK3( gameLocal.time ) != 0,
			 jkx::DuelOpponentMP( *this ) >= 0 };
}

bool jkxMultiplayerPlayer::ForcePowerUsableOn( jkxMultiplayerPlayer &target, int power ) const {
	// Lock-breaking Push goes directly to PushSaberLock. A normal cast
	// cannot affect either duelist, even when aimed at the opponent.
	if ( jkx::DuelOpponentMP( *this ) >= 0 || jkx::DuelOpponentMP( target ) >= 0 ) {
		return false;
	}
	return target.AffectedByPowerMP( ForceUse( ), power );
}

bool jkxMultiplayerPlayer::AffectedByPowerMP( const jkx::forceUseMP_t &use, int power ) {
	jkxMultiplayerPlayer   &target	  = *this;
	const bool				ysalamiri = target.HasYsalamiri( );
	if ( use.GripAbsorbed( power, ysalamiri, target.predicted.enhancement.absorbUntil, gameLocal.time ) ) {
		target.AbsorbHitJK3MP( );
		return false;
	}
	const bool special =
		power == jkx::forceLoadout_t::Grip && target.weapon && target.weapon->IsType( jkxWeaponSaber::Type ) &&
		jkx::SaberInSpecialJK3MP( static_cast<jkxWeaponSaber *>( target.weapon )->HeldMoves( ).Current( ) );
	// BG_InKnockDown includes the roll recovery clips after the hand clears.
	const bool down = target.KnockedDown( ) ||
					  jkx::RollGetupClipMP( target.predicted.jumpMove, target.predicted.jumpLegsOnly ) != NULL;
	return use.CanAffect( power, ysalamiri, special, down );
}

bool jkxMultiplayerPlayer::CanStartForcePower( int power ) const {
	const bool	  academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const idDict *primary = academy && *spawnArgs.GetString( "sab_primary" )
								? jkx::SaberDefinition( spawnArgs.GetString( "sab_primary" ) )
								: NULL;
	const bool	  saber	  = primary && jkx::RestrictHiltJK3MP( weapon && weapon->IsType( jkxWeaponSaber::Type ),
															   spawnArgs.GetBool( "saber_active", "1" ),
															   PartialSaberJK3MP( spawnArgs, primary ) );
	if ( !ForceUse( ).CanStart( power, saber && gameLocal.serverInfo.GetBool( "g_saberRestrictForce" ),
								academy && gameLocal.serverInfo.GetBool( "g_debugMelee" ) && StuckToWall( ) ) ) {
		return false;
	}
	if ( !saber ) {
		return true;
	}
	// WP_ForcePowerUsable checks both restriction masks with the primary
	// model present, even when the server's general restriction is off.
	static const char *const names[] = {
		"FP_HEAL",		 "FP_LEVITATION", "FP_SPEED", "FP_PUSH",		  "FP_PULL",		  "FP_TELEPATHY",
		"FP_GRIP",		 "FP_LIGHTNING",  "FP_RAGE",  "FP_PROTECT",		  "FP_ABSORB",		  "FP_TEAM_HEAL",
		"FP_TEAM_FORCE", "FP_DRAIN",	  "FP_SEE",	  "FP_SABER_OFFENSE", "FP_SABER_DEFENSE", "FP_SABERTHROW" };
	static_assert( sizeof( names ) / sizeof( names[ 0 ] ) == jkx::forceLoadout_t::Count );
	return power >= 0 && power < jkx::forceLoadout_t::Count && !jkx::SaberRestrictsPower( primary, names[ power ] ) &&
		   !jkx::SaberRestrictsPower( jkx::SaberDefinition( spawnArgs.GetString( "sab_secondary" ) ), names[ power ] );
}

void jkxMultiplayerPlayer::StopIneligibleForceMP( ) {
	// Both MP updates exempt Levitation here. Do not clear the jump or
	// the victim's incoming Grip when an outgoing power becomes illegal.
	using power					= jkx::forceLoadout_t;
	const jkx::forceUseMP_t use = ForceUse( );
	if ( predicted.gripUntil && ( !use.CanUseFPNow( power::Grip ) || !ForceRank( "force_grip_level" ) ) ) {
		StopGrip( 3000 );
	}
	if ( predicted.drainUntil && ( !use.CanUseFPNow( power::Drain ) || !ForceRank( "force_drain_level" ) ) ) {
		StopDrain( );
	}
	if ( predicted.lightningUntil &&
		 ( !use.CanUseFPNow( power::Lightning ) || !ForceRank( "force_lightning_level" ) ) ) {
		jkx::RunLightning( ForceRank( "force_lightning_level" ), false, false, gameLocal.time, predicted.forcePower,
						   predicted.lightningUntil, predicted.lightningReady );
	}
	// WP_ForcePowerRun stops Speed and Mind Trick. Only Speed also
	// checks forcelimit on activation, and other powers remain usable.
	const bool limited = ForceLimitedJK3MP( );
	if ( predicted.trickUntil &&
		 ( limited || !use.CanUseFPNow( power::Telepathy ) || !ForceRank( "force_mindtrick_level" ) ) ) {
		predicted.trickUntil   = 0;
		predicted.trickTargets = 0;
	}
	if ( predicted.speedUntil &&
		 ( limited || !use.CanUseFPNow( power::Speed ) || !ForceRank( "force_speed_level" ) ) ) {
		predicted.speedUntil = 0;
	}
	if ( predicted.flight.rank && !predicted.flight.returning && spawnArgs.GetBool( "saber_active", "1" ) &&
		 !use.CanUseFPNow( power::SaberThrow ) ) {
		predicted.flight.BeginReturn( gameLocal.time );
	}
}

void jkxMultiplayerPlayer::ForceTelepathy( int rank ) {
	const int now = gameLocal.time;
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	// ForceTelepathy checks the hand and weapon timers even on manual
	// cancellation. Merely having a saber in flight is not a weapon timer.
	const bool replay = gameLocal.isClient && !gameLocal.isNewFrame;
	if ( IsFlagCarrier( ) || WeaponHandActive( ) || ( !replay && weaponHand.pending ) || WeaponDropping( ) ||
		 WeaponRaising( ) || buttonHold.Active( predicted.life, now ) ||
		 ( weapon && weapon->GetNextAttackTime( ) > now ) ) {
		return;
	}
	if ( jkx::TrickActiveMP( predicted.trickUntil, now ) ) {
		if ( now > predicted.trickCancelTime ) {
			predicted.trickTargets = 0;
			predicted.trickUntil   = 0;
		}
		return;
	}
	if ( !jkx::MindTrickDuration( rank ) || predicted.forcePower < 20 ) {
		return;
	}
	static_assert( MAX_CLIENTS <= 32 );
	int				aimed = -1;
	int				npcCost = -1;
	jkx::trickAim_t aim	  = jkx::trickAim_t::Players;
	if ( academy || rank == 1 ) {
		trace_t trace;
		TraceForceAim( trace, jkx::mindTrickDistance / 2, MASK_PLAYERSOLID );
		if ( trace.fraction < 1 && trace.c.entityNum != ENTITYNUM_NONE ) {
			aimed = trace.c.entityNum;
			if ( academy && aimed >= MAX_CLIENTS ) {
				const bool solid =
					gameLocal.Contents( this, CommandEyePosition( ), NULL, mat3_identity, MASK_PLAYERSOLID, this ) != 0;
				// Direct organic targets consume the gesture before the area scan.
				// The server owns the NPC team and resolves charm or confusion.
				idEntity *hit = gameLocal.entities[ aimed ];
				const bool npc	   = hit && hit->IsType( jkxNPC::Type ) && hit->GetInstance( ) == GetInstance( );
				const bool noForce = npc && hit->spawnArgs.GetBool( "no_force" );
				if ( !solid && gameLocal.isServer && npc && !noForce ) {
					npcCost = static_cast<jkxNPC *>( hit )->MindTrickJK3MP( *this, rank );
				}
				aim = npcCost >= 0 ? jkx::trickAim_t::NPC
								   : jkx::TrickAimMP( academy, rank, true, solid, trace.fraction, noForce );
				if ( aim == jkx::trickAim_t::Diversion && gameLocal.isServer ) {
					jkx::AddAlertEventJK3MP( *this, trace.endpos, 512, jkx::alertLevel_t::SUSPICIOUS,
											 jkx::alertType_t::SOUND, true );
					jkx::AddAlertEventJK3MP( *this, trace.endpos, 512, jkx::alertLevel_t::SUSPICIOUS,
											 jkx::alertType_t::SIGHT, false, 50 );
					const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/jk2/force_touch", false );
					if ( effect ) {
						gameLocal.PlayEffect( effect, trace.endpos, trace.c.normal.ToMat3( ), false, vec3_origin, true,
											  false, EC_IMPACT );
					}
				}
			}
		}
	}
	const idVec3	origin = jkx::OutcastActorOrigin( *this );
	const int		radius = academy ? jkx::MindTrickRadiusJK3MP( rank ) : jkx::mindTrickDistance;
	const idBounds	box	   = idBounds( origin, origin ).Expand( radius );
	pvsHandle_t		pvs	  = { };
	if ( !academy && rank == 3 ) {
		pvs = gameLocal.pvs.SetupCurrentPVS( origin );
	}
	unsigned int targets = 0;
	for ( int i = 0; aim == jkx::trickAim_t::Players && i < gameLocal.numClients; ++i ) {
		idPlayer *viewer = gameLocal.GetClientByNum( i );
		if ( !viewer || viewer == this || viewer->spectating || ( rank > 1 && viewer->health <= 0 ) ||
			 viewer->GetInstance( ) != GetInstance( ) || !viewer->IsType( jkxMultiplayerPlayer::Type ) ) {
			continue;
		}
		jkxMultiplayerPlayer &target = *static_cast<jkxMultiplayerPlayer *>( viewer );
		if ( !jkx::MindTrickViewerMP( rank, OnSameTeam( *this, target ),
									  ForcePowerUsableOn( target, jkx::forceLoadout_t::Telepathy ) ) ) {
			continue;
		}
		const bool inBox = box.IntersectsBounds( viewer->GetPhysics( )->GetAbsBounds( ) );
		bool	   affected;
		if ( academy ) {
			idAngles delta = ang_zero;
			if ( rank == 2 && inBox ) {
				delta = ( jkx::OutcastActorOrigin( *viewer ) - CommandEyePosition( ) ).ToAngles( ) - viewAngles;
				delta.Normalize180( );
			}
			affected = jkx::MindTrickTargetJK3MP( rank, i == aimed, inBox, delta.pitch, delta.yaw );
		} else {
			const bool inPVS = rank == 3 && gameLocal.pvs.InCurrentPVS( pvs, jkx::OutcastActorOrigin( *viewer ) );
			affected		 = jkx::MindTrickTarget( rank, i == aimed, inBox, inPVS );
		}
		if ( affected ) {
			targets |= jkx::MindTrickBit( i );
			if ( !gameLocal.isClient ) {
				trickSpawnIds[ i ] = gameLocal.GetSpawnId( viewer );
			}
		}
	}
	if ( !academy && rank == 3 ) {
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
	if ( !targets && aim == jkx::trickAim_t::Players ) {
		return;
	}
	predicted.trickTargets	  = targets;
	predicted.trickUntil = aim == jkx::trickAim_t::Gesture || npcCost == 0 ? 0 : now + jkx::MindTrickDuration( rank );
	predicted.trickCancelTime = jkx::ForceCancelTimeMP( now, predicted.speedCancelTime, rank == 1 && targets );
	predicted.speedCancelTime = predicted.trickCancelTime;
	predicted.hand			  = jkx::handExtend_t::Push;
	predicted.handUntil		  = now + 1000;
	if ( !targets && !replay ) {
		// Academy pauses the extra weaponTime during the gesture. Like
		// PauseWeaponHand, keep the latch outside rewound command state.
		weaponHand.Hold( now, now + 1000, false );
	}
	if ( predicted.trickUntil ) {
		jkx::BotForceSoundMP( entityNumber );
		predicted.forcePower -= npcCost >= 0 ? npcCost : 20;
		// Held powers can start after this command's eligibility pass.
		// Raven charges the cast before cancelling the ongoing effect.
		if ( ForceLimitedJK3MP( ) ) {
			predicted.trickUntil   = 0;
			predicted.trickTargets = 0;
		}
	}
	if ( gameLocal.isServer ) {
		StartSoundShader( declManager->FindSound( "jkx/jk2/force/mindtrick" ), SND_CHANNEL_ANY, 0, true, NULL );
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_TRICK slot=%d rank=%d time=%d until=%d mask=%u energy=%d\n", entityNumber, rank, now,
						  predicted.trickUntil, targets, predicted.forcePower );
	}
}

void jkxMultiplayerPlayer::UpdateMindTrickEnts( ) {
	if ( !predicted.trickUntil ) {
		return;
	}
	if ( !predicted.trickTargets || predicted.trickUntil < gameLocal.time || IsFlagCarrier( ) ) {
		predicted.trickUntil   = 0;
		predicted.trickTargets = 0;
		return;
	}
	if ( gameLocal.isClient ) {
		return;
	}
	// A shot can reveal the caster independently to each viewer for four ticks.
	const int	lastDanger = Max( dangerTime, lastWeaponFireTime );
	const bool	reveal	   = lastDanger > 0 && gameLocal.time - lastDanger < 4 * gameLocal.msec;
	pvsHandle_t pvs		   = { };
	if ( reveal ) {
		pvs = gameLocal.pvs.SetupCurrentPVS( jkx::OutcastActorOrigin( *this ) );
	}
	for ( int i = 0; i < MAX_CLIENTS; ++i ) {
		const unsigned int bit = jkx::MindTrickBit( i );
		if ( !( predicted.trickTargets & bit ) ) {
			continue;
		}
		idPlayer *viewer = gameLocal.GetClientByNum( i );
		bool stop = !viewer || viewer->health <= 0 || viewer->spectating || viewer->GetInstance( ) != GetInstance( ) ||
					gameLocal.GetSpawnId( viewer ) != trickSpawnIds[ i ];
		if ( !stop && viewer->IsType( jkxMultiplayerPlayer::Type ) &&
			 static_cast<jkxMultiplayerPlayer *>( viewer )->predicted.seeingUntil >= gameLocal.time &&
			 gameLocal.time > 0 ) {
			stop = true;
			if ( d_predictionLog.GetBool( ) ) {
				gameLocal.Printf( "JKX_SEE_COUNTER caster=%d viewer=%d time=%d\n", entityNumber, i, gameLocal.time );
			}
		}
		bool visible = false;
		if ( !stop && reveal && gameLocal.pvs.InCurrentPVS( pvs, jkx::OutcastActorOrigin( *viewer ) ) ) {
			trace_t sight;
			gameLocal.TracePoint( this, sight, jkx::OutcastActorOrigin( *viewer ), jkx::OutcastActorOrigin( *this ),
								  MASK_SOLID, viewer );
			visible = sight.fraction == 1;
		}
		if ( stop || jkx::RevealMindTrickMP( reveal, visible,
											 viewer->IsType( jkxMultiplayerPlayer::Type ) &&
												 static_cast<jkxMultiplayerPlayer *>( viewer )->HasYsalamiri( ) ) ) {
			predicted.trickTargets &= ~bit;
		}
	}
	if ( reveal ) {
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
	if ( !predicted.trickTargets ) {
		predicted.trickUntil = 0;
	}
}

void jkxMultiplayerPlayer::StopGrip( int cooldown ) {
	if ( !gameLocal.isClient ) {
		idEntityPtr<jkxMultiplayerPlayer> target;
		target.SetSpawnId( predicted.gripTarget );
		jkxMultiplayerPlayer *victim = target.GetEntity( );
		if ( victim && victim->gripOwner.GetEntity( ) == this ) {
			if ( jkx::GripGaspMP( ForceRank( "force_grip_level" ), gameLocal.time - gripStarted,
								  victim->health > 0 ) ) {
				victim->StartSound( "snd_gasp", SND_CHANNEL_VOICE, 0, true, NULL );
			}
			victim->predicted.lifted = false;
			victim->gripOwner		 = NULL;
		}
	}
	predicted.gripUntil	 = 0;
	predicted.gripTarget = 0;
	predicted.gripReady	 = gameLocal.time + cooldown;
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_GRIP slot=%d time=%d active=0 energy=%d cooldown=%d\n", entityNumber, gameLocal.time,
						  predicted.forcePower, cooldown );
	}
}

void jkxMultiplayerPlayer::ForceGrip( bool held, int rank ) {
	const int now = gameLocal.time;
	if ( !predicted.gripUntil ) {
		if ( !held || predicted.lightningUntil || now < predicted.gripReady || rank < 1 || rank > 3 ||
			 predicted.forcePower < jkx::GripReserveMP( rank ) || WeaponDropping( ) || WeaponRaising( ) ||
			 ( weapon && weapon->GetNextAttackTime( ) > now ) ) {
			return;
		}
		idPlayer *aimed = AimedPlayer( 256, MASK_PLAYERSOLID );
		if ( !aimed || !aimed->IsType( jkxMultiplayerPlayer::Type ) ) {
			return;
		}
		jkxMultiplayerPlayer *victim = static_cast<jkxMultiplayerPlayer *>( aimed );
		if ( victim->predicted.grippedUntil >= now || !ForcePowerUsableOn( *victim, jkx::forceLoadout_t::Grip ) ||
			 GripTeammateBlocked( *this, *victim ) ) {
			return;
		}
		if ( GetGameTitle( ) == jkx::GAME_JK3 && victim->IsInVehicle( ) ) {
			EjectForceRiderJK3MP( *victim, true, rank, 0.0f );
		}
		predicted.gripTarget	 = gameLocal.GetSpawnId( victim );
		jkx::BotForceSoundMP( entityNumber );
		predicted.gripUntil		 = now + jkx::GripDuration( rank );
		predicted.gripDamageTime = 0;
		if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
			predicted.gripReady = 0;
		}
		predicted.forcePower -= 30;
		if ( !gameLocal.isClient ) {
			victim->gripOwner = this;
			gripStarted		  = now;
			gripSqueezed	  = false;
		}
		if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
			gameLocal.Printf( "JKX_GRIP slot=%d time=%d active=1 energy=%d rank=%d\n", entityNumber, now,
							  predicted.forcePower, rank );
		}
	}
	if ( !held ||
		 ( GetGameTitle( ) == jkx::GAME_JK3 &&
		   !jkx::DrainGripJK3MP( now, predicted.gripReady, predicted.forcePower ) ) ||
		 ( now > predicted.gripUntil && ( gameLocal.isClient || rank == 1 ) ) ) {
		StopGrip( 3000 );
		return;
	}
	// Only the server can decide whether a moving target is still eligible.
	if ( gameLocal.isClient ) {
		return;
	}
	idEntityPtr<jkxMultiplayerPlayer> target;
	target.SetSpawnId( predicted.gripTarget );
	jkxMultiplayerPlayer *victim = target.GetEntity( );
	if ( !victim || victim->health <= 0 || victim->spectating || victim->GetInstance( ) != GetInstance( ) ||
		 victim->gripOwner.GetEntity( ) != this || !ForcePowerUsableOn( *victim, jkx::forceLoadout_t::Grip ) ) {
		StopGrip( 3000 );
		return;
	}
	DoGripAction( *victim, rank );
	// Higher ranks release from DoGripAction after the final lift tick.
	if ( predicted.gripUntil && now > predicted.gripUntil ) {
		StopGrip( 3000 );
	}
}

void jkxMultiplayerPlayer::DoGripAction( jkxMultiplayerPlayer &target, int rank ) {
	BreakSpawnProtection( );
	const int	 now	  = gameLocal.time;
	const idVec3 origin	  = GetPhysics( )->GetOrigin( );
	const idVec3 start	  = target.GetPhysics( )->GetOrigin( );
	const idVec3 up		  = -GetPhysics( )->GetGravityNormal( );
	idVec3		 dir	  = start - origin;
	const float	 distance = dir.Length( );
	dir -= up * ( dir * up );
	dir.Normalize( );
	trace_t trace;
	gameLocal.TracePoint( this, trace, origin + up * 24, start + up * 24, MASK_PLAYERSOLID, this );
	const bool clear = trace.fraction == 1 || trace.c.entityNum == target.entityNumber;
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const int  residual = AbsorbConversionMP( target, rank, jkx::GripReserveMP( rank ) );
	if ( residual >= 0 ) {
		rank = residual;
	}
	if ( !rank ||
		 !jkx::KeepGrip( academy, rank, distance, dir * idAngles( 0, viewAngles.yaw, 0 ).ToForward( ), clear ) ) {
		StopGrip( 3000 );
		return;
	}
	target.predicted.grippedUntil = now + 1000;
	if ( academy ) {
		target.predicted.jetpack.active = false;
	}
	if ( now > predicted.gripDamageTime ) {
		predicted.gripDamageTime = now + 1000;
		target.Damage( this, this, vec3_origin, "damage_force_grip", 2, INVALID_JOINT );
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_GRIPPED target=%d time=%d hp=%d z=%.2f\n", target.entityNumber, now, target.health,
							  start.z );
		}
	}
	if ( rank == 1 || target.health <= 0 ) {
		return;
	}
	target.predicted.lifted = true;
	target.RememberPusher( this );
	if ( now > target.gripMoveTime ) {
		idVec3 velocity = target.GetPhysics( )->GetLinearVelocity( );
		if ( rank == 2 ) {
			velocity += up * ( 30 - velocity * up );
		} else {
			velocity		   = origin + viewAngles.ToForward( ) * 128 + up * 16 - start;
			const float length = velocity.Normalize( );
			velocity *= jkx::GripTransportSpeed( length );
		}
		target.GetPhysics( )->SetLinearVelocity( velocity );
		target.gripMoveTime = now + 300;
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_LIFT target=%d time=%d velocity=%s\n", target.entityNumber, now,
							  velocity.ToString( 2 ) );
		}
	}
	const int elapsed = now - gripStarted;
	const int squeeze = jkx::GripSqueeze( rank, elapsed, gripSqueezed );
	if ( squeeze ) {
		gripSqueezed = true;
		target.Damage( this, this, vec3_origin, "damage_force_grip", squeeze, INVALID_JOINT );
		// Custom choke samples must come from the victim's voice bank.
		target.StartSound( "snd_choke", SND_CHANNEL_VOICE, 0, true, NULL );
		if ( target.predicted.gripUntil ) {
			target.StopGrip( 3000 );
		}
		target.predicted.hand			= jkx::handExtend_t::Choke;
		target.predicted.handUntil		= now + 2000;
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_SQUEEZE target=%d time=%d damage=%d hp=%d\n", target.entityNumber, now, squeeze,
							  target.health );
		}
	}
}

bool jkxMultiplayerPlayer::WeaponHandActive( ) const {
	return DodgingMP( ) ||
		   jkx::WeaponHandActiveMP( predicted.hand, predicted.handUntil, gameLocal.time, predicted.gripUntil != 0,
									predicted.lightningUntil != 0 || predicted.drainUntil != 0 );
}

bool jkxMultiplayerPlayer::PauseWeaponHand( jkx::weaponSwitch_t &change ) {
	const bool active = WeaponHandActive( );
	if ( gameLocal.isClient && !gameLocal.isNewFrame ) {
		return active || weaponHand.pending || itemPressFrame == gameLocal.framenum;
	}
	const int  previous = gameLocal.time - gameLocal.msec;
	const bool academy	= GetGameTitle( ) == jkx::GAME_JK3;
	if ( active ) {
		const int deadline =
			change.phase == jkx::weaponSwitchPhase_t::Ready ? weapon->GetNextAttackTime( ) : change.deadline;
		// Academy clears weaponTime on knockdown. Outcast preserves it.
		weaponHand.Hold( previous, deadline, academy && KnockedDown( ) );
		return true;
	}
	if ( weaponHand.pending && academy && IsInVehicle( ) ) {
		return true;
	}
	weaponHand.Release( change, previous );
	return itemPressFrame == gameLocal.framenum;
}

#include "ChargedJump.inl"
#include "Drain.inl"
#include "Enhancement.inl"
#include "ForceDodge.inl"
#include "EnhancementNetwork.inl"
#include "ForceDefense.inl"
#include "DrainNetwork.inl"

void jkxMultiplayerPlayer::RunHeldPowers( const usercmd_t &cmd ) {
	using fp		   = jkx::forceLoadout_t;
	const bool	replay = gameLocal.isClient && !gameLocal.isNewFrame;
	rollGait_t &sample = rollGaits[ gameLocal.framenum % 256 ];
	if ( replay && !OwnsCommandMP( sample, gameLocal.framenum ) ) {
		forceButtonNeedRelease = false;
		return;
	}
	// Userinfo can change between the original command and its replay.
	// Keep only the choice. Corrected reserve can change which command
	// first qualifies for the press, including during consecutive rewinds.
	const bool bot =
		gameLocal.isServer && entityNumber >= 0 && entityNumber < MAX_CLIENTS && botManager.IsBot( entityNumber );
	if ( !replay && ( cmd.buttons & BUTTON_FORCE ) && bot && jkxBot::UsesArenaCommands( ) ) {
		// EA_ForcePower selects on the server for this command only.
		sample.forceSelection = jkxBot::ForClient( entityNumber ).forceSelection;
	} else if ( !replay && ( cmd.buttons & BUTTON_FORCE ) ) {
		const idDict *info		= GetUserInfo( );
		const char	 *selection = IsLocalClient( ) ? cvarSystem->GetCVarString( "selectedForcePower" )
								  : info		   ? info->GetString( "selectedForcePower", "push" )
												   : "";
		sample.forceSelection = !idStr::Icmp( selection, "jump" ) ? fp::Levitation : jkx::SelectedForceMP( selection );
	}
	const int power =
		sample.forceSelection >= 0 && ForceUse( ).CanUseFPNow( sample.forceSelection ) ? sample.forceSelection : -1;
	ChargeJumpMP( cmd, power == fp::Levitation );
	const jk2ForceBinding_t *selected = power >= 0 ? &jkx::ForceBinding( power ) : NULL;
	// Dedicated channels run before the selected one-shot. A held key
	// represents one command even if both bindings select the same power.
	const int channel = selected ? selected->heldButton : 0;
	if ( predicted.gripUntil || predicted.lightningUntil || predicted.drainUntil ) {
		// Either binding sustains the current hold. A release only clears
		// its deadline, leaving the hand occupied through this command.
		RunForceChannels( cmd.buttons | channel );
	} else {
		const int before = predicted.forcePower;
		RunForceChannels( cmd.buttons );
		if ( channel && !( cmd.buttons & channel ) && before == predicted.forcePower && !WeaponHandActive( ) ) {
			// A missed dedicated Grip still leaves the hand free. Conversely
			// a successful dedicated Drain beats a selected Grip.
			RunForceChannels( channel );
		}
	}
	const int  now		 = gameLocal.time;
	const bool academy	 = GetGameTitle( ) == jkx::GAME_JK3;
	const bool active	 = ( power == fp::Speed && ForceSpeedActive( now ) ) ||
						   ( power == fp::See && predicted.seeingUntil ) ||
						   ( power == fp::Telepathy && jkx::TrickActiveMP( predicted.trickUntil, now ) ) ||
						   ( power >= fp::Rage && predicted.enhancement.Active( ) == power );
	const bool available = selected && selected->impulse >= 0 &&
						   jkx::SpecificPowerAvailableMP( academy, power, ForceRank( selected->powerLevelKey ),
														  predicted.forcePower, active );
	const bool cast	   = jkx::SpecificPowerPressMP( academy, bot, power, available, forceButtonNeedRelease );
	sample.needRelease = forceButtonNeedRelease;
	if ( cast && selected ) {
		// This is BUTTON_FORCEPOWER, not a second generic command. Both
		// peers already have the usercmd. Do not send a reliable impulse.
		const int prior = predicted.handUntil;
		if ( power == fp::TeamHeal || power == fp::TeamForce ) {
			ForceTeamPower( power == fp::TeamHeal, true );
		} else {
			ApplyImpulseCommand( selected->impulse );
		}
		if ( gameLocal.isClient && !replay && predicted.handUntil > prior ) {
			weaponHand.sequence		 = 0;
			weaponHand.selectedFrame = gameLocal.framenum;
			weaponHand.start		 = gameLocal.time;
		}
	}
	UpdateItemButtonMP( cmd );
}

void jkxMultiplayerPlayer::RunForceChannels( int buttons ) {
	const int  now = gameLocal.time;
	const bool grip =
		( buttons & BUTTON_FORCE_GRIP ) && ( predicted.gripUntil || CanStartForcePower( jkx::forceLoadout_t::Grip ) );
	const bool lightning = ( buttons & BUTTON_FORCE_LIGHTNING ) &&
						   ( predicted.lightningUntil || CanStartForcePower( jkx::forceLoadout_t::Lightning ) );
	if ( DodgingMP( ) || predicted.handUntil > now ||
		 jkx::WeaponHandActiveMP( predicted.hand, predicted.handUntil, now, false, false ) ) {
		// WP_ForcePowerRun stops each held power when another hand state
		// replaces its hold. A choke or knockdown cannot pause the cast.
		if ( predicted.gripUntil ) {
			StopGrip( 3000 );
		}
		if ( predicted.lightningUntil ) {
			jkx::RunLightning( ForceRank( "force_lightning_level" ), false, false, now, predicted.forcePower,
							   predicted.lightningUntil, predicted.lightningReady );
		}
		StopDrain( );
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		return;
	}
	const bool drain	= ( buttons & BUTTON_FORCE_DRAIN ) != 0;
	const bool handBusy = WeaponDropping( ) || WeaponRaising( ) || ( weapon && weapon->GetNextAttackTime( ) > now );
	if ( predicted.drainUntil ) {
		ForceDrain( drain, handBusy, ForceRank( "force_drain_level" ) );
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		return;
	}
	const bool gripping = predicted.gripUntil != 0;
	ForceGrip( grip, ForceRank( "force_grip_level" ) );
	if ( gripping || predicted.gripUntil ) {
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		return;
	}
	const int  rank	  = ForceRank( "force_lightning_level" );
	const bool active = predicted.lightningUntil != 0;
	if ( jkx::RunLightning( rank, lightning, handBusy, now, predicted.forcePower, predicted.lightningUntil,
							predicted.lightningReady ) ) {
		if ( !active ) {
			jkx::BotForceSoundMP( entityNumber, true );
		}
		usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		if ( !gameLocal.isClient ) {
			ForceShootLightning( rank );
		}
	}
	if ( drain && !active && !predicted.lightningUntil && CanStartForcePower( jkx::forceLoadout_t::Drain ) ) {
		ForceDrain( true, handBusy, ForceRank( "force_drain_level" ) );
		if ( predicted.drainUntil ) {
			jkx::BotForceSoundMP( entityNumber );
			usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		}
	}
	if ( active != ( predicted.lightningUntil != 0 ) && d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_LIGHTNING slot=%d rank=%d time=%d active=%d energy=%d ready=%d\n", entityNumber, rank,
						  now, predicted.lightningUntil != 0, predicted.forcePower, predicted.lightningReady );
	}
}

void jkxMultiplayerPlayer::ForceLightningDamage( idEntity &victim, const idVec3 &direction,
												 const idVec3 &impactPoint ) {
	BreakSpawnProtection( );
	if ( &victim == this || !victim.fl.takedamage || victim.health <= 0 || victim.GetInstance( ) != GetInstance( ) ) {
		return;
	}
	// Arena NPCs have a client in codemp. Outcast's arena has no such
	// actors, and a generic damageable entity is not a Force recipient.
	if ( GetGameTitle( ) == jkx::GAME_JK3 && victim.IsType( jkxNPC::Type ) ) {
		if ( jkx::DuelOpponentMP( *this ) < 0 && ForceUse( ).CanUseFPNow( jkx::forceLoadout_t::Lightning ) ) {
			static_cast<jkxNPC &>( victim ).ReceiveLightningFromJK3MP(
				*this, ForceRank( "force_lightning_level" ), GetCurrentWeapon( ) == 12, direction, impactPoint );
		}
		return;
	}
	if ( !victim.IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	jkxMultiplayerPlayer &target = static_cast<jkxMultiplayerPlayer &>( victim );
	target.ApplyLightningFromMP( *this, ForceRank( "force_lightning_level" ), GetCurrentWeapon( ) == 12, direction,
								 impactPoint );
}

void jkxMultiplayerPlayer::ApplyLightningFromMP( idActor &caster, int rank, bool melee, const idVec3 &direction,
												 const idVec3 &impactPoint ) {
	jkxMultiplayerPlayer &target = *this;
	idEntity			 &victim = target;
	jkxMultiplayerPlayer *player =
		caster.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( &caster ) : NULL;
	const bool academy = caster.GetGameTitle( ) == jkx::GAME_JK3;
	if ( academy && !target.spectating && target.predicted.enhancement.noLightningTime >= gameLocal.time ) {
		target.predicted.forcePower = Min( 100, target.predicted.forcePower + 1 );
		return;
	}
	if ( target.spectating || !( player ? player->ForcePowerUsableOn( target, jkx::forceLoadout_t::Lightning )
										: AffectedByPowerMP( { true }, jkx::forceLoadout_t::Lightning ) ) ) {
		return;
	}
	const int before = victim.health;
	const int roll	   = 1 + gameLocal.random.RandomInt( 2 );
	const int residual = ( player ? player : this )->AbsorbConversionMP( target, rank, 1 );
	if ( academy && residual >= 0 ) {
		target.predicted.enhancement.noLightningTime = gameLocal.time + jkx::LightningImmunityMP( residual );
		target.SendEnhancementMP( );
	}
	const int damage = jkx::LightningDamageMP( academy, melee, rank, residual < 0 ? roll : int( residual > 0 ) );
	if ( damage ) {
		jkx::DamageAtContactMP( victim, &caster, &caster, direction, "damage_lightning_mp", damage, INVALID_JOINT,
								impactPoint );
	}
	if ( academy && !gameLocal.random.RandomInt( 3 ) ) {
		target.StartSound( va( "snd_lightninghit%d", 1 + gameLocal.random.RandomInt( 3 ) ), SND_CHANNEL_BODY, 0, true,
						   NULL );
	}
	int		 &until	   = target.predicted.electrifyTime;
	const int deadline = jkx::ElectrifyTime( gameLocal.time, until );
	if ( until != deadline ) {
		until = deadline;
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_ELECTRIFY slot=%d life=%d time=%d until=%d\n", target.entityNumber,
							  target.predicted.life, gameLocal.time, until );
		}
	}
	target.DempDecloakJK3MP( );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_SHOCK slot=%d target=%d time=%d before=%d hp=%d\n", caster.entityNumber,
						  victim.entityNumber, gameLocal.time, before, victim.health );
	}
}

void jkxMultiplayerPlayer::ForceShootLightning( int rank ) {
	const idVec3 origin	 = GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetGravityNormal( ) * 24;
	const idVec3 forward = viewAngles.ToForward( );
	trace_t		 trace;
	if ( rank < 3 ) {
		if ( gameLocal.Contents( this, origin, NULL, mat3_identity, MASK_SHOT_BOUNDINGBOX, this ) ) {
			return;
		}
		gameLocal.TracePoint( this, trace, origin, origin + forward * 2048, MASK_SHOT_BOUNDINGBOX, this );
		if ( trace.fraction < 1 && trace.c.entityNum >= 0 && trace.c.entityNum < MAX_GENTITIES ) {
			idEntity *hit = gameLocal.GetTraceEntity( trace );
			if ( hit ) {
				ForceLightningDamage( *hit, forward, trace.endpos );
			}
		}
		return;
	}
	idEntity *targets[ MAX_GENTITIES ];
	const int count		  = gameLocal.EntitiesTouchingBounds( this, idBounds( origin ).Expand( jkx::lightningRadiusMP ),
															  MASK_ALL, targets, MAX_GENTITIES );
	const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( origin );
	for ( int i = 0; i < count; ++i ) {
		idEntity &other = *targets[ i ];
		if ( &other == this || !other.fl.takedamage || other.health <= 0 || other.GetInstance( ) != GetInstance( ) ) {
			continue;
		}
		// Friendly fire filters the area search. Direct bolts reach the
		// victim's normal damage gate, including their hit feedback.
		if ( other.IsType( idPlayer::Type ) && !gameLocal.serverInfo.GetBool( "si_teamDamage" ) &&
			 OnSameTeam( *this, static_cast<idPlayer &>( other ) ) ) {
			continue;
		}
		const idBounds &bounds = other.GetPhysics( )->GetAbsBounds( );
		const idVec3	center = bounds.GetCenter( );
		idVec3			dir	   = center - origin;
		dir.Normalize( );
		if ( !jkx::LightningTarget( bounds.ShortestDistance( origin ), dir * forward, jkx::lightningRadiusMP ) ||
			 !gameLocal.pvs.InCurrentPVS( pvs, center ) ) {
			continue;
		}
		gameLocal.TracePoint( this, trace, origin, center, MASK_SHOT_BOUNDINGBOX, this );
		if ( trace.fraction < 1 && trace.c.entityNum != other.entityNumber ) {
			continue;
		}
		if ( other.IsType( idProjectile::Type ) ) {
			const idProjectile &projectile = static_cast<const idProjectile &>( other );
			if ( !jkx::LightningProjectileTarget( projectile.GetOwner( ) == this,
												  other.IsType( jkxThermalProjectile::Type ) ) ) {
				if ( d_predictionLog.GetBool( ) ) {
					gameLocal.Printf( "JKX_LIGHTNING_OWNED slot=%d target=%d time=%d hp=%d\n", entityNumber,
									  other.entityNumber, gameLocal.time, other.health );
				}
				continue;
			}
		}
		ForceLightningDamage( other, dir, center );
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
}

void jkxMultiplayerPlayer::UpdateMindTrickVisibility( renderEntity_t *weaponRender, renderEntity_t *headRender ) {
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( viewer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		PresentCloakJK3MP( *viewer, weaponRender, headRender );
	}
	const int viewerId = viewer ? gameLocal.GetSpawnId( viewer ) : -1;
	if ( viewerId != trickViewer ) {
		trickFade.time = 0;
		trickViewer	   = viewerId;
	}
	if ( ( !viewer || viewer == this ) && !wasHidden && trickFade.alpha == 255 ) {
		return;
	}
	const bool tricked = viewer && viewer != this && health > 0 && !spectating &&
						 jkx::TrickActiveMP( predicted.trickUntil, GestureTime( ) ) &&
						 ( predicted.trickTargets & jkx::MindTrickBit( viewer->entityNumber ) ) != 0;
	const bool fading  = trickFade.alpha < 255;
	// Prediction can visit this remote player several times per displayed
	// frame. A command rewind must not look like a new occupant of the slot.
	const int  fadeTime = gameLocal.isClient ? gameLocal.realClientTime : gameLocal.time;
	const bool hidden	= trickFade.Update( fadeTime, tricked );
	if ( hidden != wasHidden ) {
		wasHidden = hidden;
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_TRICK_VIEW slot=%d viewer=%d hidden=%d time=%d\n", entityNumber,
							  viewer ? viewer->entityNumber : -1, int( hidden ), gameLocal.time );
		}
	}
	const int  suppress					 = hidden ? viewer->entityNumber + 1 : entityNumber + 1;
	renderEntity_t *parts[]					  = { &renderEntity, headRender, weaponRender };
	for ( renderEntity_t *part : parts ) {
		if ( !part ) {
			continue;
		}
		part->suppressSurfaceInViewID = suppress;
		if ( ( fading || trickFade.alpha < 255 ) &&
			 ( part != &renderEntity || !disintegratedLife || disintegratedLife != predicted.life ) ) {
			// CG_Player clamps the final visible frame to one before
			// skipping the body. The separate thrown hilt stays visible.
			part->shaderParms[ SHADERPARM_ALPHA ] =
				part == weaponRender && predicted.flight.rank ? 1.0f : Max( 1, trickFade.alpha ) / 255.0f;
		}
	}
}

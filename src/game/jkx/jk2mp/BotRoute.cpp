// Copyright (C) 2026 JKX
// Jedi Outcast MP ai_main.c and ai_wpnav.c (Raven Software).
#include "../../../idlib/precompiled.h" // IWYU pragma: keep
#pragma hdrstop
#include "../../Game_local.h"
#include "../../bots/Bot.h"
#include "../../bots/BotObjective.h"
#include "../../mp/GameState.h"
#include "../mp/ai/BotFlag.h"
#include "../mp/ai/BotObjectiveGoal.h"
#include "../mp/ai/BotObjectiveBinding.h"
#include "../mp/ai/BotOrders.h"
#include "../mp/ai/BotEngagement.h"
#include "ai/BotCombat.h"
#include "../mp/ai/BotPriority.h"
#include "../mp/ArenaSpecial.h"
#include "../mp/ArenaRelic.h"
#include "../mp/ai/BotCamp.h"
#include "BotRoute.h"
#include "PortableShield.h"
#include "../ai/PortableSentry.h"
#include "../weapon/DeployedCharge.h"
#include "../weapon/ThermalProjectile.h"
#include "../mp/Player.h"
#include "../mp/Pickup.h"
#include "../mp/ai/Bot.h"
#include "../mp/ai/BotGoal.h"
#include "ai/BotTactics.h"
#include "ai/BotPersonality.h"
#include "../mp/ai/Jump.h"
#include "../mp/ai/BotTravel.h"
#include "../mp/ai/RouteJump.h"

namespace {
idCVar bot_camp( "bot_camp", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
				 "Allow arena bots to use authored camping points" );
using jkx::WPFLAG_ONEWAY_FWD;
using jkx::WPFLAG_ONEWAY_BACK;
constexpr int WPFLAG_GOALPOINT	 = 0x10000;
idCVar		  bot_wp_clearweight( "bot_wp_clearweight", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
								  "Clear authored item goals before weighting the arena trail" );
int			  itemInstance = -1;

struct shortcut_t {
	int target;
	int forceJumpTo;
};

struct waypoint_t {
	idList<shortcut_t>	  neighbors;
	idVec3				  origin;
	int					  flags;
	int					  forceJumpTo;
	float				  weight;
	float				  distToNext;
	float				  authoredWeight;
	bool				  authoredGoal;
	idEntityPtr<idItem>	  item;
	idEntityPtr<idEntity> objective;
	int					  authoredObjectives;
};

struct navigation_t {
	idEntityPtr<jkxArenaRelic> jmSaber;
	int						   jmTarget			   = -1;
	jkx::ctfState_t			   ctfState			   = jkx::ctfState_t::none;
	jkx::ctfState_t			   routedRole		   = jkx::ctfState_t::none;
	int						   flagBase[ 2 ]	   = { -1, -1 };
	int						   flagWaypoint[ 2 ]   = { -1, -1 };
	int						   flagSpawn[ 2 ]	   = { -1, -1 };
	int				flagPoint			= -1;
	int				wpDestSwitchTime	= 0;
	int				lastDeadTime		= 0;
	int				wpStoreDest			= -1;
	int				escapeDirTime		= 0;
	int				dontGoBack			= 0;
	int				runningAwayUntil	= 0;
	bool			refreshRoute		= false;
	int				wpCamping			= -1;
	int				wpCampingTo			= -1;
	int				isCamping			= 0;
	int						   campHoldUntil	   = 0;
	int						   campDuckUntil	   = 0;
	int				duckTime			= 0;
	int				jumpTime			= 0;
	bool					   jumpRequested	   = false;
	bool					   jumpedLastFrame	   = false;
	int				jumpPrep			= 0;
	int				jumpHoldTime		= 0;
	bool			jumpForward			= false;
	jkx::campPose_t campPose			= jkx::campPose_t::none;
	int	 wpSeenTime			 = 0;
	int	 wpTravelTime		 = 0;
	int	 wpDestIgnoreTime	 = 0;
	int	 avoidPoint			 = -1;
	int	 beStill			 = 0;
	int	 wpCurrent			 = -1;
	int				noUseTime			= 0;
	bool			waitingForNow		= false;
	bool wpDirection		 = false; // true traverses the chain backwards
	int	 wpDestination		 = -1;
	int	 destinationGrabTime = 0;
	int	 wpSwitchTime;
	int	 randomNavTime;
	bool randomNav;
};

idList<waypoint_t> trail;
navigation_t	   navigation[ MAX_CLIENTS ];

// Q4 puts shield fields in MASK_SOLID. Retrace past the owner's passable
// field so a wall or another player's field behind it still blocks the route.
jkx::waypointSight_t TraceWaypoint( idEntity *self, const idVec3 &origin, const idVec3 &end, const idBounds *bounds ) {
	const idEntity *pass  = self;
	idVec3			start = origin;
	for ( int i = 0; i < MAX_GENTITIES; i++ ) {
		trace_t trace;
		if ( bounds ) {
			gameLocal.TraceBounds( self, trace, start, end, *bounds, MASK_SOLID, pass );
		} else {
			gameLocal.TracePoint( self, trace, start, end, MASK_SOLID, pass );
		}
		if ( trace.fraction == 1 ) {
			return jkx::waypointSight_t::clear;
		}
		idEntity *hit = gameLocal.GetTraceEntity( trace );
		if ( !hit || !hit->IsType( jkxPortableShield::Type ) || !self->IsType( idPlayer::Type ) ) {
			return jkx::waypointSight_t::blocked;
		}
		if ( !static_cast<jkxPortableShield *>( hit )->IsOwner( static_cast<idPlayer *>( self ) ) ) {
			return jkx::waypointSight_t::shield;
		}
		if ( pass != self && trace.fraction <= 0 ) {
			break;
		}
		pass  = hit;
		start = trace.endpos;
	}
	return jkx::waypointSight_t::blocked;
}

// Raven's GetNearestVisibleWP caps ordinary searches at 800 units to avoid costly long traces.
// Reject distant candidates before testing the swept box, even when they share the PVS.
int NearestVisible( idEntity *self, const idVec3 &origin, float bestDist, bool item, int skip = -1 ) {
	const idBounds bounds( idVec3( -15, -15, -1 ), idVec3( 15, 15, 1 ) );
	const pvsHandle_t pvs		= gameLocal.pvs.SetupCurrentPVS( origin );
	int			   bestIndex = -1;
	for ( int i = 0; i < trail.Num( ); i++ ) {
		const float distance = ( trail[ i ].origin - origin ).Length( );
		if ( i != skip && distance < bestDist && ( !item || idMath::Fabs( trail[ i ].origin.z - origin.z ) < 15 ) &&
			 gameLocal.pvs.InCurrentPVS( pvs, trail[ i ].origin ) ) {
			if ( TraceWaypoint( self, origin, trail[ i ].origin, &bounds ) == jkx::waypointSight_t::clear ) {
				bestDist  = distance;
				bestIndex = i;
			}
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return bestIndex;
}

#include "../mp/ai/BotObjectiveBinding.inl"

// ai_wpnav.c CalculateWeightGoals. Item origins are authored trBase positions,
// independent of the model's resting height and idle animation.
void AssociateItems( idPlayer *self ) {
	if ( itemInstance == self->GetInstance( ) ) {
		return;
	}
	itemInstance	   = self->GetInstance( );
	const bool academy = self->GetGameTitle( ) == jkx::GAME_JK3;
	for ( int i = 0; i < trail.Num( ); i++ ) {
		waypoint_t &point = trail[ i ];
		point.item		  = NULL;
		point.objective	  = NULL;
		point.flags		  = ( point.flags & ~( WPFLAG_IMPERIALOBJ | WPFLAG_REBELOBJ ) ) | point.authoredObjectives;
		point.weight	  = point.authoredWeight;
		point.flags		  = ( point.flags & ~WPFLAG_GOALPOINT ) | ( point.authoredGoal ? WPFLAG_GOALPOINT : 0 );
	}
	AssociateObjectivesMP( *self );
	// Raven walks the spawn table once. The last nonzero item at a
	// waypoint wins, even if an earlier item had a higher weight.
	// Inhibited waypoints reserve entity numbers without increasing
	// num_entities. Later pickups can occupy slots beyond that count.
	for ( int index = 0; index < ENTITYNUM_MAX_NORMAL; ++index ) {
		idEntity *entity = gameLocal.entities[ index ];
		if ( !entity || entity->GetInstance( ) != itemInstance || !entity->IsType( idItem::Type ) ||
			 entity->spawnArgs.GetBool( "dropped" ) ) {
			continue;
		}
		idItem					  *item		  = static_cast<idItem *>( entity );
		const jkx::arenaItemDef_t *definition = jkx::FindItemMP( item->spawnArgs.GetString( "arena_item" ), academy );
		const int				   weight	  = definition ? jkx::BotGoalWeight( *definition, academy ) : 0;
		if ( !weight ) {
			continue;
		}
		const idVec3 origin = item->spawnArgs.GetVector( "origin" );
		const int	 i		= NearestVisible( item, origin, 64.0f, true );
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_BIND item=%s wp=%d weight=%d origin=%s\n",
							  item->spawnArgs.GetString( "arena_item" ), i, weight, origin.ToString( ) );
		}
		if ( i >= 0 ) {
			trail[ i ].item = item;
			if ( trail[ i ].flags & ( WPFLAG_IMPERIALOBJ | WPFLAG_REBELOBJ ) ) {
				trail[ i ].objective = item;
			}
			trail[ i ].flags |= WPFLAG_GOALPOINT;
			trail[ i ].weight = weight;
		}
	}
}

bool BotHasAssociated( jkxMultiplayerPlayer &player, const waypoint_t &wp ) {
	// Respawning pickups retain the association. BotHasAssociated tests
	// possession, not whether the pickup happens to be visible this tick.
	idItem *item = wp.item.GetEntity( );
	if ( !item || item->GetInstance( ) != player.GetInstance( ) ) {
		return true;
	}
	const idStr kind = item->spawnArgs.GetString( "arena_item" );
	if ( kind == "item_force_boon" ) {
		return player.HasForceBoon( );
	}
	if ( kind == "item_force_enlighten_light" || kind == "item_force_enlighten_dark" ) {
		return player.HasEnlightenment( kind == "item_force_enlighten_dark" );
	}
	if ( kind == "item_ysalimari" ) {
		return player.HasYsalamiri( );
	}
	if ( kind == "item_shield" ) {
		return player.HasPortableShield( );
	}
	if ( kind == "item_seeker" ) {
		return player.HasSeeker( );
	}
	if ( kind == "item_medpac" ) {
		return player.BotState( ).medpac;
	}
	if ( kind == "item_sentry_gun" ) {
		return player.BotState( ).sentry;
	}
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	const jkx::arenaItemDef_t *definition = jkx::FindItemMP( kind, academy );
	if ( !definition ) {
		return true;
	}
	const int slot = definition->slot[ academy ];
	if ( definition->type == jkx::arenaItemType_t::AMMO ) {
		const int tag	  = definition->tag[ academy ];
		const int reserve = tag == 1 ? player.ForceAmmoMP( ) : slot >= 0 ? player.WeaponReserve( slot ) : 0;
		return jkx::BotHasAmmoItemMP( tag, reserve );
	}
	return slot < 0 || ( player.inventory.weapons & ( 1 << slot ) ) != 0;
}

static int JumpRankMP( const idPlayer *self ) {
	return self->IsType( jkxMultiplayerPlayer::Type )
			   ? static_cast<const jkxMultiplayerPlayer *>( self )->ForceRank( "force_jump_level" )
			   : 0;
}

float TotalTrailDistance( int start, int end ) {
	if ( start < 0 || end < 0 || start >= trail.Num( ) || end >= trail.Num( ) ) {
		return -1.0f;
	}
	float	  total		= 0.0f;
	// Raven disabled the Force jump check in TotalTrailDistance. Test rank when committing
	// to the next link so a later jump does not disqualify the entire trail here.
	const int forbidden = end > start ? WPFLAG_ONEWAY_BACK : WPFLAG_ONEWAY_FWD;
	for ( int i = Min( start, end ); i < Max( start, end ); i++ ) {
		if ( trail[ i ].flags & forbidden ) {
			return -1.0f;
		}
		total += trail[ i ].distToNext;
	}
	return total;
}

// ai_main.c CheckForShorterRoutes. Raven scores remaining trail, not
// geometric distance to the adjacent point. Q4 must still accept the leg.
static int CheckForShorterRoutes( idPlayer *self, int current, int destination ) {
	navigation_t &state = navigation[ self->entityNumber ];
	if ( state.wpSwitchTime > gameLocal.time ) {
		return current;
	}
	const int rank		= JumpRankMP( self );
	int		  bestIndex = current;
	bool	  jump		= false;
	float	  bestLen	= TotalTrailDistance( current, destination );
	for ( int i = 0; i < trail[ current ].neighbors.Num( ); i++ ) {
		const shortcut_t &link = trail[ current ].neighbors[ i ];
		if ( link.target == state.avoidPoint ) {
			continue;
		}
		const float length = TotalTrailDistance( link.target, destination );
		if ( jkx::BotShorterRouteMP( bestLen, length, rank, link.forceJumpTo ) ) {
			bestIndex = link.target;
			jump	  = link.forceJumpTo > 0;
			bestLen	  = length;
		}
	}
	if ( jump ) {
		state.beStill = gameLocal.time + 1000;
		state.jumpTime = 0;
		if ( state.jumpPrep <= gameLocal.time ) {
			state.jumpHoldTime = gameLocal.time + jkx::BotJumpHoldMP( true, false, false );
		}
	}
	return bestIndex;
}

int GetBestIdleGoal( idPlayer *self, int current, int &highestWeight ) {
	navigation_t &state	  = navigation[ self->entityNumber ];
	const idDict &info	  = gameLocal.userInfo[ self->entityNumber ];
	const char	 *name	  = info.GetString( "ui_name" );
	const idDict *profile =
		jkxBot::FindProfile( botManager.IsBot( self->entityNumber ) ? info.GetString( "bot_profile", name ) : name );
	if ( profile && profile->GetInt( "camper" ) == 2 ) {
		state.randomNav = false;
	} else if ( state.randomNavTime < gameLocal.time ) {
		state.randomNav		= gameLocal.random.RandomInt( 10 ) < 4;
		state.randomNavTime = gameLocal.time + 5000 + gameLocal.random.RandomInt( 10001 );
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_RANDOM slot=%d random=%d time=%d until=%d\n", self->entityNumber,
							  int( state.randomNav ), gameLocal.time, state.randomNavTime );
		}
	}
	if ( state.randomNav ) {
		return -1;
	}
	highestWeight	 = 0;
	int desiredIndex = -1;
	for ( int i = 0; i < trail.Num( ); i++ ) {
		const waypoint_t &wp = trail[ i ];
		if ( !( wp.flags & WPFLAG_GOALPOINT ) || wp.weight <= highestWeight ||
			 BotHasAssociated( *static_cast<jkxMultiplayerPlayer *>( self ), wp ) ) {
			continue;
		}
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_ELIGIBLE slot=%d wp=%d item=%s weight=%d\n", self->entityNumber, i,
							  wp.item.GetEntity( )->spawnArgs.GetString( "arena_item" ), int( wp.weight ) );
		}
		const int distance = static_cast<int>( TotalTrailDistance( current, i ) );
		const int score	   = jkx::BotIdleScore( wp.weight, distance );
		if ( score > highestWeight ) {
			highestWeight = score;
			desiredIndex  = i;
		}
	}
	return desiredIndex;
}

void SetWaypoint( navigation_t &state, int point ) {
	state.wpCurrent	   = point;
	state.wpSeenTime   = gameLocal.time + 1500;
	state.wpTravelTime = gameLocal.time + 10000;
}

bool CheckForFunc( idPlayer *self, const idVec3 &point ) {
	trace_t trace;
	gameLocal.TracePoint( self, trace, point, point - idVec3( 0, 0, 64 ), MASK_SOLID, self );
	idEntity *hit = trace.fraction < 1 ? gameLocal.GetTraceEntity( trace ) : NULL;
	return hit && ( hit->IsType( idMover::Type ) || hit->IsType( idMover_Binary::Type ) );
}

void UpdateMoverWait( idPlayer *self, navigation_t &state, const idVec3 &origin ) {
	const int current	= state.wpCurrent;
	const int flags		= trail[ current ].flags;
	state.waitingForNow = false;
	if ( ( flags & ( jkx::WPFLAG_WAITFORFUNC | jkx::WPFLAG_NOMOVEFUNC ) ) &&
		 jkx::WaitForFunc( flags, CheckForFunc( self, trail[ current ].origin ) ) ) {
		state.beStill = gameLocal.time + 500;
	}
	const float distance   = ( trail[ current ].origin - origin ).Length( );
	const float horizontal = ( trail[ current ].origin - origin ).ToVec2( ).Length( );
	if ( horizontal < 16 && distance > 100 ) {
		state.waitingForNow = jkx::WaitingForNow( horizontal, distance, CheckForFunc( self, origin ) );
	} else if ( jkx::BotLiftApproachMP( horizontal, distance ) && CheckForFunc( self, origin ) ) {
		state.noUseTime = gameLocal.time + 2000;
	}
}

jkx::routeStatus_t WPOrgVisible( idPlayer *self, navigation_t &state, const idVec3 &origin ) {
	const waypoint_t &point = trail[ state.wpCurrent ];
	const jkx::waypointSight_t sight   = TraceWaypoint( self, origin, point.origin, NULL );
	const bool				   hostile = sight == jkx::waypointSight_t::shield;
	const jkx::routeStatus_t status =
		jkx::WaypointStatus( gameLocal.time, state.wpSeenTime, state.wpTravelTime, hostile );
	if ( status == jkx::routeStatus_t::travel ) {
		state.wpSeenTime = jkx::WaypointSeenTime( gameLocal.time, state.wpSeenTime, point.flags,
												  sight == jkx::waypointSight_t::clear );
	}
	return status;
}

void DropWaypoint( idPlayer *self, navigation_t &state, jkx::routeStatus_t reason ) {
	state.wpCamping	   = -1;
	state.isCamping	   = 0;
	const bool blocked = reason == jkx::routeStatus_t::shield;
	if ( blocked || reason == jkx::routeStatus_t::unreachable ) {
		state.wpStoreDest	= -1;
		state.wpDirection	= !state.wpDirection;
		state.wpDestination = -1;
		if ( blocked ) {
			state.wpDestIgnoreTime = gameLocal.time + 5000;
			state.beStill		   = 0;
			state.jumpTime		   = 0;
			state.duckTime		   = 0;
		} else {
			state.destinationGrabTime = jkx::BotDestinationDeadline( gameLocal.time, true );
		}
	}
	if ( bot_debug.GetInteger( ) ) {
		gameLocal.Printf( "JKX_BOT_DROP slot=%d wp=%d reason=%d time=%d seen=%d travel=%d\n", self->entityNumber,
						  state.wpCurrent, static_cast<int>( reason ), gameLocal.time, state.wpSeenTime,
						  state.wpTravelTime );
	}
	state.jumpHoldTime = 0;
	state.jumpPrep	   = 0;
	state.avoidPoint = state.wpCurrent;
	state.wpCurrent	 = -1;
}
}

void jkxBotRoute::Clear( ) {
	trail.Clear( );
	for ( int i = 0; i < MAX_CLIENTS; i++ ) {
		Reset( i );
	}
}

void jkxBotRoute::Reset( int slot ) {
	navigation_t fresh				= { };
	navigation[ slot ]				= fresh;
	navigation[ slot ].lastDeadTime = gameLocal.time;
}

void jkxBotRoute::ClearDestinationDelay( int slot ) {
	navigation[ slot ].destinationGrabTime = 0;
}

bool jkxBotRoute::HasTrail( ) {
	return trail.Num( ) != 0;
}

// Both ai_main.c paths probe a short, level step when no point can be
// acquired. Leave aim and attack with the combat owner if already firing.
bool jkxBotRoute::BotFallbackNavigation( idPlayer *self, bool visibleEnemy, idAngles &angles, usercmd_t &cmd ) {
	navigation_t &state = navigation[ self->entityNumber ];
	if ( !HasTrail( ) || state.wpCurrent >= 0 ) {
		return false;
	}
	const int now	   = gameLocal.time;
	state.jumpTime	   = now + 1500;
	state.jumpHoldTime = state.jumpTime;
	state.jumpForward  = false;
	bool clear		   = false;
	if ( !visibleEnemy ) {
		angles.pitch		= 0;
		angles.roll			= 0;
		const idVec3   from = self->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
		const idBounds bounds( idVec3( -15, -15, 0 ), idVec3( 15, 15, 32 ) );
		trace_t		   trace;
		gameLocal.TraceBounds( self, trace, from, from + angles.ToForward( ) * 16, bounds, MASK_SOLID, self );
		clear = trace.fraction == 1;
	}
	const jkx::botFallback_t action = jkx::BotFallbackMP( visibleEnemy, clear );
	jkxBot::ForClient( self->entityNumber ).doingFallback = action != jkx::botFallback_t::turn;
	if ( action == jkx::botFallback_t::turn ) {
		angles.yaw = gameLocal.random.RandomInt( 360 );
	}
	if ( action != jkx::botFallback_t::fire ) {
		for ( int i = 0; i < 3; i++ ) {
			cmd.angles[ i ] = ANGLE2SHORT( angles[ i ] - self->GetDeltaViewAngles( )[ i ] );
		}
	}
	cmd.forwardmove = action == jkx::botFallback_t::advance ? 127 : 0;
	cmd.rightmove	= 0;
	ApplyTraversal( self->entityNumber, cmd );
	return true;
}

void jkxBotRoute::FinishCommand( int slot, usercmd_t &cmd ) {
	navigation_t &state = navigation[ slot ];
	const bool	  jump	= jkx::BotJumpActionMP( state.jumpRequested, state.jumpedLastFrame );
	if ( state.jumpRequested ) {
		cmd.upmove = jkx::BotVerticalMoveMP( jump, cmd.upmove < 0 );
	}
	state.jumpedLastFrame = jump;
	state.jumpRequested	  = false;
	// BotInputToUserCommand probes for nearby switches even if tactics
	// stopped for chat or planting. Don't retrigger a lift or use a draw
	// during its delay. Holdable equipment has a separate command.
	if ( bot_pause.GetBool( ) || !jkx::BotUseReadyMP( gameLocal.time, state.noUseTime ) ) {
		return;
	}
	const int roll = 1 + gameLocal.random.RandomInt( 10 );
	if ( jkx::BotUseNearbyMP( roll ) ) {
		cmd.buttons |= BUTTON_USE;
	}
	if ( bot_debug.GetInteger( ) >= 3 ) {
		gameLocal.Printf( "JKX_BOT_USE slot=%d frame=%d time=%d deadline=%d roll=%d use=%d\n", slot, gameLocal.framenum,
						  gameLocal.time, state.noUseTime, roll, int( ( cmd.buttons & BUTTON_USE ) != 0 ) );
	}
}

void jkxBotRoute::ApplyTraversal( int slot, usercmd_t &cmd, bool saberJump ) {
	navigation_t &state		= navigation[ slot ];
	const bool campStill = jkx::BotCampStill( gameLocal.time, state.campHoldUntil );
	const bool	  still		= state.waitingForNow || state.beStill > gameLocal.time || campStill;
	if ( still ) {
		cmd.forwardmove = 0;
		cmd.rightmove	= 0;
		cmd.upmove		= 0;
	}
	// A maintained jump can request EA_Jump while the player jump is
	// held. An ordinary waypoint request waits for the button release.
	const bool hold = !state.waitingForNow && state.jumpHoldTime > gameLocal.time;
	if ( hold && state.jumpForward ) {
		cmd.forwardmove = 127;
	}
	state.jumpRequested = hold || saberJump;
	if ( !still && state.jumpTime > gameLocal.time ) {
		const idEntity *self = gameLocal.entities[ slot ];
		if ( self && self->IsType( jkxMultiplayerPlayer::Type ) &&
			 !static_cast<const jkxMultiplayerPlayer *>( self )->BotState( ).jumpHeld ) {
			state.jumpRequested = true;
		}
	}
	if ( ( campStill && jkx::BotCampDuck( gameLocal.time, state.campDuckUntil ) ) ||
		 ( !still && state.duckTime > gameLocal.time ) ) {
		cmd.upmove = -127;
	}
}

bool jkxBotRoute::IsCamping( int slot ) {
	return navigation[ slot ].wpCamping >= 0 && navigation[ slot ].isCamping >= gameLocal.time;
}

void jkxBotRoute::ShiftRoleTime( int slot, int deltaMsec ) {
	navigation_t &state = navigation[ slot ];
	int			 *deadlines[] = { &state.isCamping,			  &state.campHoldUntil, &state.campDuckUntil,
								  &state.destinationGrabTime, &state.lastDeadTime,	&state.wpDestSwitchTime };
	for ( int *deadline : deadlines ) {
		if ( *deadline > 0 ) {
			*deadline += Min( deltaMsec, idMath::INT_MAX - *deadline );
		}
	}
}

bool jkxBotRoute::CampTimerActive( int slot ) {
	return navigation[ slot ].isCamping > gameLocal.time;
}

bool jkxBotRoute::UpdateCamp( idPlayer *self, const idDict &profile, bool visible, float skill, idAngles &angles,
							  usercmd_t &cmd ) {
	navigation_t &state	  = navigation[ self->entityNumber ];
	const int	  now	  = gameLocal.time;
	const int	  weapon  = self->GetCurrentWeapon( );
	const bool	  enabled = bot_camp.GetBool( );
	const idVec3  origin  = self->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	const int	  point	   = state.wpCurrent;
	const bool	  touching = point >= 0 && point < trail.Num( ) &&
							 jkx::BotTouchesDestination( ( origin - trail[ point ].origin ).Length( ) );
	if ( state.wpCamping >= 0 ) {
		if ( !jkx::ContinueCamping( now, state.isCamping, visible, touching, weapon ) ) {
			state.wpCamping		= -1;
			state.wpCampingTo	= -1;
			state.isCamping		= 0;
			state.wpDestination = -1;
			return false;
		}
	} else {
		if ( touching && state.isCamping > now && !jkx::CanCampWithWeapon( weapon ) ) {
			state.isCamping = 0;
		}
		const int camper = profile.GetInt( "camper" );
		if ( !camper || !jkx::BotCanStartCamp( now, state.isCamping, enabled, visible, touching ) ||
			 !( trail[ point ].flags & ( jkx::WPFLAG_SNIPEORCAMP | jkx::WPFLAG_SNIPEORCAMPSTAND ) ) ) {
			return false;
		}
		const int  previous = jkx::NextWaypoint( point, trail.Num( ), !state.wpDirection );
		jkxBot	  &bot		= jkxBot::ForClient( self->entityNumber );
		idPlayer  *enemy = bot.targetId == -1 ? NULL : gameLocal.GetClientByNum( bot.targetId & ( MAX_GENTITIES - 1 ) );
		if ( enemy && gameLocal.GetSpawnId( enemy ) != bot.targetId ) {
			enemy = NULL;
		}
		const bool retreat = BotRetreatDecisionMP( bot, *static_cast<jkxMultiplayerPlayer *>( self ), profile, enemy,
												   weapon, bot.enemyDistance ) != 0;
		const bool guard   = jkx::BotCTFGuardDuty( gameLocal.gameType == GAME_CTF, state.ctfState );
		const jkx::campPose_t pose =
			jkx::CampPose( trail[ point ].flags, camper, enabled, retreat || guard, weapon, previous );
		if ( pose == jkx::campPose_t::none ) {
			return false;
		}
		state.campPose		= pose;
		state.wpCamping		= point;
		state.wpCampingTo	= previous;
		state.wpDestination = -1;
		state.isCamping		= jkx::CampDeadline( now, gameLocal.random.RandomInt( 15000 ) );
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_CAMP slot=%d wp=%d face=%d crouch=%d time=%d until=%d\n", self->entityNumber,
							  point, previous, state.campPose == jkx::campPose_t::crouch, now, state.isCamping );
		}
	}
	const int hold = jkx::BotCampHoldUntil( now, ( origin - trail[ state.wpCamping ].origin ).Length( ) );
	if ( !hold ) {
		state.wpDestination = state.wpCamping;
		return false;
	}
	// Keep the camp's beStill and duckTime separate from the waypoint
	// timers that UpdateDestination clears when pursuit takes over.
	state.campHoldUntil = hold;
	if ( state.campPose == jkx::campPose_t::crouch ) {
		state.campDuckUntil = hold;
	}
	// Keep the camp waypoint current while holding. A knock outside the
	// radius resumes native pathing to it with a fresh travel allowance.
	SetWaypoint( state, state.wpCamping );
	const idAngles goal = ( trail[ state.wpCampingTo ].origin - origin ).ToAngles( );
	BotChangeViewAngles( jkxBot::ForClient( self->entityNumber ), *self, profile, skill, goal, angles, cmd );
	cmd.forwardmove = 0;
	cmd.rightmove	= 0;
	cmd.upmove		= jkx::BotCampDuck( now, state.campDuckUntil ) ? -127 : 0;
	return true;
}

// ai_main.c GetNearestBadThing. Compare each candidate against the
// current best distance, then use the live clip origin for PVS and sight.
static idEntity *GetNearestBadThing( idPlayer *self, const idVec3 &origin, float skill ) {
	float			  bestDist = 800;
	idEntity		 *best	   = NULL;
	const pvsHandle_t pvs	   = gameLocal.pvs.SetupCurrentPVS( origin );
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent->GetInstance( ) != self->GetInstance( ) || ent->IsHidden( ) ) {
			continue;
		}
		bool fullRange = false;
		if ( ent->IsType( jkxPortableSentry::Type ) ) {
			idActor *owner = static_cast<jkxPortableSentry *>( ent )->Owner( );
			if ( !owner || !owner->IsType( idPlayer::Type ) || owner == self || ent->health <= 0 ||
				 ( gameLocal.IsTeamGame( ) && static_cast<idPlayer *>( owner )->team == self->team ) ) {
				continue;
			}
		} else if ( ent->IsType( idProjectile::Type ) ) {
			idProjectile *projectile = static_cast<idProjectile *>( ent );
			const char	 *splash	 = ent->spawnArgs.GetString( "def_splash_damage" );
			idEntity	 *owner		 = projectile->GetOwner( );
			// GetNearestBadThing also notices the owner of an ordinary
			// damaging bolt. This check is independent of splash and PVS.
			if ( owner && owner->IsType( idPlayer::Type ) && self->IsType( jkxMultiplayerPlayer::Type ) &&
				 *ent->spawnArgs.GetString( "def_damage" ) &&
				 ( ent->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( ) < 512 * 512 ) {
				jkxBot::NoticeAttacker( *static_cast<jkxMultiplayerPlayer *>( self ),
										static_cast<idPlayer *>( owner ) );
			}
			const bool	  friendly	 = owner && owner->IsType( idPlayer::Type ) && gameLocal.IsTeamGame( ) &&
									   static_cast<idPlayer *>( owner )->team == self->team;
			fullRange = ent->IsType( jkxDeployedCharge::Type ) || ent->IsType( jkxThermalProjectile::Type ) ||
						!idStr::Icmp( splash, "flechette_grenade_damage" );
			// The Push opportunity precedes rocket ownership, PVS and escape selection.
			if ( jkx::BotPushProjectileMP( *splash && *ent->spawnArgs.GetString( "def_damage" ), fullRange,
										   ( ent->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( ), skill ) ) {
				jkxBot::ForClient( self->entityNumber ).doForcePush = gameLocal.time + 700;
			}
			if ( !*splash || ( owner && !idStr::Icmp( splash, "rocket_damage" ) &&
							   jkx::BotIgnoreRocketMP( self->entityNumber, owner->entityNumber, friendly ) ) ) {
				continue;
			}
		} else {
			continue;
		}
		const idVec3 pos	  = ent->GetPhysics( )->GetOrigin( );
		const float	 distance = ( pos - origin ).Length( );
		if ( !jkx::DangerInRange( distance, bestDist, fullRange ) || !gameLocal.pvs.InCurrentPVS( pvs, pos ) ) {
			continue;
		}
		trace_t trace;
		gameLocal.TracePoint( self, trace, origin, pos, MASK_SOLID, self );
		if ( trace.fraction == 1 || gameLocal.GetTraceEntity( trace ) == ent ) {
			best	 = ent;
			bestDist = distance;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return best;
}

bool jkxBotRoute::EscapeHazard( idPlayer *self, float skill ) {
	navigation_t &state	 = navigation[ self->entityNumber ];
	const int	  now	 = gameLocal.time;
	const idVec3  origin = self->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	idEntity	 *danger = trail.Num( ) && jkx::MayScanDanger( now, state.escapeDirTime )
							   ? GetNearestBadThing( self, origin, skill )
							   : NULL;
	if ( !danger ) {
		if ( state.dontGoBack > now ) {
			return true;
		}
		if ( state.wpStoreDest >= 0 && state.wpDestIgnoreTime <= now ) {
			state.wpDestination = state.wpStoreDest;
			state.wpStoreDest	= -1;
			state.refreshRoute	= true;
			if ( bot_debug.GetInteger( ) ) {
				gameLocal.Printf( "JKX_BOT_RESTORE slot=%d destination=%d time=%d\n", self->entityNumber,
								  state.wpDestination, now );
			}
		}
		return false;
	}
	const bool entering	   = state.dontGoBack <= now;
	state.dontGoBack	   = now + 1500;
	state.runningAwayUntil = now + 100;
	if ( state.wpDestination >= 0 ) {
		state.wpStoreDest	= state.wpDestination;
		state.wpDestination = -1;
	}
	// GetIdealDestination abandons the spot but leaves isCamping running
	// for the heal decision and for the next camp's admission check.
	state.wpCamping = -1;
	if ( state.wpCurrent < 0 ) {
		const int point = NearestVisible( self, origin, 800, false, state.avoidPoint );
		if ( point < 0 ) {
			return false;
		}
		SetWaypoint( state, point );
	}
	const int	 current = state.wpCurrent;
	const int	 other	 = jkx::NextWaypoint( current, trail.Num( ), !state.wpDirection );
	const idVec3 pos	 = danger->GetPhysics( )->GetOrigin( );
	if ( other >= 0 && other != state.avoidPoint &&
		 ( trail[ other ].origin - pos ).LengthSqr( ) > ( trail[ current ].origin - pos ).LengthSqr( ) &&
		 jkx::PassWayCheck( !state.wpDirection, trail[ other ].flags,
							trail[ other ].origin.z - trail[ current ].origin.z, trail[ other ].forceJumpTo,
							JumpRankMP( self ) ) ) {
		state.wpDirection = !state.wpDirection;
		SetWaypoint( state, other );
		state.escapeDirTime = now + 500 + gameLocal.random.RandomInt( 501 );
		state.refreshRoute	= true;
	}
	if ( entering || current != state.wpCurrent ) {
		state.refreshRoute = true;
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_ESCAPE slot=%d danger=%s from=%d to=%d stored=%d time=%d hold=%d reverse=%d\n",
							  self->entityNumber, danger->GetType( )->classname, current, state.wpCurrent,
							  state.wpStoreDest, now, state.dontGoBack, state.escapeDirTime );
		}
	}
	return true;
}

static bool ClearFlagTrace( idEntity *flag, const idVec3 &origin, const idVec3 &destination, const idBounds &bounds ) {
	const idVec3 delta	  = destination - origin;
	const int	 segments = Max( 1, idMath::Ftoi( idMath::Ceil( delta.Length( ) / ( CM_MAX_TRACE_DIST - 1.0f ) ) ) );
	idVec3		 start	  = origin;
	for ( int i = 1; i <= segments; i++ ) {
		const idVec3 end = i == segments ? destination : origin + delta * ( float( i ) / segments );
		if ( TraceWaypoint( flag, start, end, &bounds ) != jkx::waypointSight_t::clear ) {
			return false;
		}
		start = end;
	}
	return true;
}

// ai_wpnav.c FlagObjects. Keep the original trail order as the tie-break.
static int FlagPoint( rvItemCTFFlag *flag ) {
	const idVec3   origin = flag->GetPhysics( )->GetOrigin( );
	const idBounds bounds( idVec3( -15, -15, -5 ), idVec3( 15, 15, 5 ) );
	int			   point = -1;
	float		   best	 = idMath::INFINITY;
	for ( int i = 0; i < trail.Num( ); i++ ) {
		const float distance = ( origin - trail[ i ].origin ).LengthSqr( );
		if ( distance < best && ClearFlagTrace( flag, origin, trail[ i ].origin, bounds ) ) {
			point = i;
			best  = distance;
		}
	}
	return point;
}

// GetNewFlagPoint keeps a nearby clear waypoint. Even behind an obstacle
// Raven replaced the old point only when a closer clear one could be found.
static int GetNewFlagPoint( idPlayer *self, int team, int current ) {
	rvItemCTFFlag *drop = BotObjectiveFindFlag( self, team, true, false );
	if ( !drop || !drop->spawnArgs.GetBool( "dropped" ) ) {
		return current;
	}
	const idVec3   origin = drop->GetPhysics( )->GetOrigin( );
	const idBounds bounds( idVec3( -15, -15, -5 ), idVec3( 15, 15, 5 ) );
	float		   best = ( trail[ current ].origin - origin ).Length( );
	if ( jkx::KeepDroppedFlagPoint( best ) &&
		 TraceWaypoint( drop, trail[ current ].origin, origin, &bounds ) == jkx::waypointSight_t::clear ) {
		return current;
	}
	for ( int i = 0; i < trail.Num( ); i++ ) {
		const float distance = ( trail[ i ].origin - origin ).Length( );
		if ( distance < best && ClearFlagTrace( drop, trail[ i ].origin, origin, bounds ) ) {
			best	= distance;
			current = i;
		}
	}
	return current;
}

static bool FlagObjects( idPlayer *self, navigation_t &state, rvCTFGameState &flags ) {
	for ( int team = TEAM_MARINE; team <= TEAM_STROGG; team++ ) {
		rvItemCTFFlag *base = BotObjectiveFindFlag( self, team, false, true );
		if ( !base ) {
			return false;
		}
		const int spawn = gameLocal.GetSpawnId( base );
		if ( state.flagSpawn[ team ] != spawn || state.flagBase[ team ] < 0 ) {
			const int point = FlagPoint( base );
			if ( point < 0 ) {
				return false;
			}
			state.flagSpawn[ team ]	   = spawn;
			state.flagBase[ team ]	   = point;
			state.flagWaypoint[ team ] = point;
		}
		state.flagWaypoint[ team ] = flags.GetFlagState( team ) == FS_DROPPED
										 ? GetNewFlagPoint( self, team, state.flagWaypoint[ team ] )
										 : state.flagBase[ team ];
	}
	return true;
}

struct flagTeam_t {
	int		  teammates = 0;
	int		  attackers = 0;
	idPlayer *carrier	= NULL;
	idPlayer *thief		= NULL;
};

static flagTeam_t FlagOrder( idPlayer *self, rvCTFGameState &flags ) {
	flagTeam_t team;
	const int  own	 = self->team;
	const int  enemy = own == TEAM_MARINE ? TEAM_STROGG : TEAM_MARINE;
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		idPlayer *other = gameLocal.GetClientByNum( i );
		if ( !other || other->spectating || other->GetInstance( ) != self->GetInstance( ) ) {
			continue;
		}
		// Both releases count attackers across the field and presume that
		// humans attack. Only the headcount is scoped to the bot's team.
		const jkx::ctfState_t role = navigation[ i ].ctfState;
		if ( !botManager.IsBot( i ) || role == jkx::ctfState_t::attacker || role == jkx::ctfState_t::retrieval ) {
			team.attackers++;
		}
		if ( other->team == own ) {
			team.teammates++;
			if ( flags.GetFlagState( enemy ) == FS_TAKEN && flags.GetFlagCarrier( enemy ) == i &&
				 other->IsFlagCarrier( ) ) {
				team.carrier = other;
			}
		} else if ( other->team == enemy && flags.GetFlagState( own ) == FS_TAKEN && flags.GetFlagCarrier( own ) == i &&
					other->IsFlagCarrier( ) ) {
			team.thief = other;
		}
	}
	return team;
}

void jkxBotRoute::CommanderBotCTFAI( idPlayer *leader ) {
	if ( gameLocal.gameType != GAME_CTF || !gameLocal.mpGame.GetGameState( ) ||
		 ( leader->team != TEAM_MARINE && leader->team != TEAM_STROGG ) ) {
		return;
	}
	const flagTeam_t team  = FlagOrder( leader, *static_cast<rvCTFGameState *>( gameLocal.mpGame.GetGameState( ) ) );
	int				 order = 0;
	// Issue orders to actual followers in slot order, then the leader.
	for ( int i = 0; i <= gameLocal.numClients; i++ ) {
		if ( i < gameLocal.numClients ) {
			idPlayer *member = gameLocal.GetClientByNum( i );
			if ( !member || member == leader || !botManager.IsBot( i ) || member->spectating ||
				 member->team != leader->team || member->GetInstance( ) != leader->GetInstance( ) ||
				 jkxBot::ForClient( i ).squadLeader.GetEntity( ) != leader ) {
				continue;
			}
		}
		navigation_t &state = navigation[ i == gameLocal.numClients ? leader->entityNumber : i ];
		state.ctfState		= jkx::FlagSquadOrder( state.ctfState, order, team.carrier != NULL, team.thief != NULL,
												   team.teammates, team.attackers );
	}
}

static void ClearFlagOrder( navigation_t &state ) {
	if ( state.flagPoint >= 0 && state.wpDestination == state.flagPoint ) {
		state.wpDestination = -1;
		state.refreshRoute	= true;
	}
	state.routedRole = jkx::ctfState_t::none;
	state.flagPoint	 = -1;
}

bool jkxBotRoute::CTFTakesPriority( idPlayer *self ) {
	if ( gameLocal.gameType != GAME_CTF || !trail.Num( ) || !gameLocal.mpGame.GetGameState( ) ||
		 ( self->team != TEAM_MARINE && self->team != TEAM_STROGG ) ) {
		return false;
	}
	navigation_t &state	 = navigation[ self->entityNumber ];
	const int	  now	 = gameLocal.time;
	const int	  weapon = self->GetCurrentWeapon( );
	const int	  age	 = now - state.lastDeadTime;
	const int	  saved	 = state.wpDestination;
	const bool	  chase	 = jkx::ChaseFlagWeapon( weapon, age, saved >= 0 && trail[ saved ].weight != 0 );
	if ( jkx::GatherFlagWeapon( weapon, age ) && state.wpCurrent >= 0 ) {
		AssociateItems( self );
		int		  weight = 0;
		const int idle	 = GetBestIdleGoal( self, state.wpCurrent, weight );
		if ( idle >= 0 ) {
			if ( state.wpDestSwitchTime < now ) {
				state.wpDestination = idle;
			}
			return true;
		}
	}
	rvCTFGameState &flags = *static_cast<rvCTFGameState *>( gameLocal.mpGame.GetGameState( ) );
	if ( !FlagObjects( self, state, flags ) ) {
		ClearFlagOrder( state );
		return false;
	}
	const flagTeam_t	  team = FlagOrder( self, flags );
	const jkx::ctfState_t role =
		jkx::FlagRole( state.ctfState, team.carrier == self, team.teammates, team.attackers, team.thief != NULL,
					   jkxBot::ForClient( self->entityNumber ).stateForced );
	state.ctfState = role;
	if ( role == jkx::ctfState_t::none ) {
		ClearFlagOrder( state );
		return false;
	}
	const int own	= self->team;
	const int enemy = own == TEAM_MARINE ? TEAM_STROGG : TEAM_MARINE;
	int		  point = -1;
	if ( jkx::TrackFlagCarrier( role ) ) {
		idPlayer *target = role == jkx::ctfState_t::guardCarrier ? team.carrier : team.thief;
		if ( !target ) {
			state.ctfState = jkx::ctfState_t::none;
			ClearFlagOrder( state );
			return false;
		}
		// BotGuardFlagCarrier and BotGetFlagBack keep priority even if
		// the carrier hasn't reached a usable point. Only a valid route
		// advances the random recheck timer.
		if ( state.wpDestSwitchTime >= now || state.wpCurrent < 0 ) {
			return true;
		}
		point = NearestVisible( target, target->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 ), 800, false );
		if ( point < 0 || TotalTrailDistance( state.wpCurrent, point ) < 0 ) {
			return true;
		}
		state.wpDestSwitchTime = now + 1000 + gameLocal.random.RandomInt( 4001 );
		state.wpDestination	   = point;
	} else {
		point				= state.flagWaypoint[ role == jkx::ctfState_t::attacker ? enemy : own ];
		const idVec3 origin = self->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
		if ( ( origin - trail[ point ].origin ).Length( ) > 256 ) {
			state.wpDestination = point;
		}
	}
	if ( state.routedRole != role || state.flagPoint != point ) {
		state.refreshRoute = true;
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_FLAG slot=%d team=%d role=%d wp=%d time=%d\n", self->entityNumber, own,
							  static_cast<int>( role ), point, now );
		}
	}
	state.flagPoint	 = point;
	state.routedRole = role;
	if ( chase ) {
		// Issue the flag order, but let a pistol user finish gathering a weapon.
		state.wpDestination = saved;
	}
	return true;
}

bool jkxBotRoute::CTFFlagMovement( idPlayer *self, idVec3 &goal ) {
	if ( gameLocal.gameType != GAME_CTF || !gameLocal.mpGame.GetGameState( ) ) {
		return false;
	}
	const navigation_t &state = navigation[ self->entityNumber ];
	rvCTFGameState	   &flags = *static_cast<rvCTFGameState *>( gameLocal.mpGame.GetGameState( ) );
	if ( state.wpDestination < 0 ) {
		return false;
	}
	// The releases never assign wantFlag. Recheck the live dropped item
	// each frame instead of following a stale position after a pickup.
	for ( int team = TEAM_STROGG; team >= TEAM_MARINE; team-- ) {
		if ( state.wpDestination != state.flagWaypoint[ team ] || flags.GetFlagState( team ) != FS_DROPPED ) {
			continue;
		}
		rvItemCTFFlag *drop = BotObjectiveFindFlag( self, team, true, false );
		if ( !drop || !drop->spawnArgs.GetBool( "dropped" ) ) {
			continue;
		}
		const idVec3 origin	  = self->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
		const idVec3 position = drop->GetPhysics( )->GetOrigin( );
		if ( !jkx::ReachDroppedFlag( ( origin - position ).Length( ) ) ) {
			return false;
		}
		trace_t		   trace;
		const idBounds bounds( idVec3( -15, -15, -7 ), idVec3( 15, 15, 7 ) );
		gameLocal.TraceBounds( self, trace, origin, position, bounds, MASK_SOLID, self );
		if ( trace.fraction == 1 || gameLocal.GetTraceEntity( trace ) == drop ) {
			goal = position;
			return true;
		}
		return false;
	}
	return false;
}

// ai_main.c JMTakesPriority. Academy shipped with the carrier scan
// disabled. Its restored Master rules use the OpenJK scan like Outcast.
bool jkxBotRoute::JMTakesPriority( idPlayer *self, idVec3 &goal, bool &direct ) {
	navigation_t &state = navigation[ self->entityNumber ];
	direct				= false;
	if ( !jkx::JediMasterMP( ) ) {
		return false;
	}
	idPlayer	  *master = jkx::FindMasterMP( self->GetInstance( ) );
	jkxArenaRelic *loose  = NULL;
	if ( !master ) {
		loose = state.jmSaber.GetEntity( );
		if ( !loose || loose->GetInstance( ) != self->GetInstance( ) || !loose->LooseMasterSaber( ) ) {
			loose = NULL;
			for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
				if ( ent->GetInstance( ) == self->GetInstance( ) && ent->IsType( jkxArenaRelic::Type ) &&
					 static_cast<jkxArenaRelic *>( ent )->LooseMasterSaber( ) ) {
					loose = static_cast<jkxArenaRelic *>( ent );
					break;
				}
			}
			state.jmSaber = loose;
		}
	}
	idEntity *target   = master ? static_cast<idEntity *>( master ) : loose;
	const int identity = target ? gameLocal.GetSpawnId( target ) : -1;
	if ( identity != state.jmTarget ) {
		// Don't carry a pickup destination into the holder's own combat loop.
		if ( state.jmTarget != -1 ) {
			state.wpDestination		  = -1;
			state.wpStoreDest		  = -1;
			state.destinationGrabTime = 0;
			state.refreshRoute		  = true;
		}
		state.jmTarget = identity;
	}
	if ( !target ||
		 !jkx::BotSeekMasterMP( true, master == self, state.dontGoBack > gameLocal.time, state.wpCamping >= 0 ) ) {
		return false;
	}
	const idVec3 lift( 0, 0, 24 );
	const idVec3 destination = target->GetPhysics( )->GetOrigin( ) + ( master ? lift : vec3_origin );
	if ( state.wpDestIgnoreTime <= gameLocal.time && state.destinationGrabTime < gameLocal.time && trail.Num( ) ) {
		const int point = NearestVisible( target, destination, 800, false );
		if ( point >= 0 ) {
			state.refreshRoute		  = state.refreshRoute || state.wpDestination != point;
			state.wpDestination		  = point;
			state.destinationGrabTime = gameLocal.time + 4000;
			if ( bot_debug.GetBool( ) ) {
				gameLocal.Printf( "JKX_BOT_MASTER slot=%d holder=%d wp=%d time=%d until=%d\n", self->entityNumber,
								  master ? master->entityNumber : -1, point, gameLocal.time,
								  state.destinationGrabTime );
			}
		}
	}
	const idVec3 origin = self->GetPhysics( )->GetOrigin( ) + lift;
	if ( jkx::BotCloseOnSaberMP( loose != NULL, ( destination - origin ).LengthSqr( ) ) ) {
		trace_t trace;
		gameLocal.TracePoint( self, trace, origin, destination, MASK_SOLID, self );
		if ( trace.fraction == 1 ) {
			goal   = destination;
			direct = true;
		}
	}
	return direct || state.wpDestination >= 0;
}

// Both TargetClosestObjective paths keep a usable destination even when
// another flagged point has become nearer. Distance is to the waypoint,
// while the sight trace and touch goal use the actual brush center.
static idEntity *ObjectiveEntityMP( int point, int flag ) {
	if ( point < 0 || point >= trail.Num( ) ) {
		return NULL;
	}
	const waypoint_t &wp	 = trail[ point ];
	idEntity		 *entity = wp.objective.GetEntity( );
	return jkx::BotObjectivePointMP( wp.flags, flag, entity && BotObjectiveUsableMP( *entity ) ) ? entity : NULL;
}

static bool TargetClosestObjectiveMP( idPlayer *self, navigation_t &state, jkxBot &bot, const idVec3 &origin ) {
	const int flag = BotObjectiveFlagMP( *self );
	idEntity *goal = ObjectiveEntityMP( state.wpDestination, flag );
	if ( !goal ) {
		float best = idMath::INFINITY;
		for ( int i = 0; i < trail.Num( ); i++ ) {
			idEntity *candidate = ObjectiveEntityMP( i, flag );
			if ( !candidate ) {
				continue;
			}
			const float distance = ( trail[ i ].origin - origin ).Length( );
			if ( distance < best ) {
				best				= distance;
				goal				= candidate;
				state.wpDestination = i;
			}
		}
	}
	if ( !goal ) {
		return false;
	}
	const float distance = ( trail[ state.wpDestination ].origin - origin ).Length( );
	bool		visible	 = false;
	if ( goal->fl.takedamage && distance < 1024 ) {
		const idVec3   center = goal->GetPhysics( )->GetAbsBounds( ).GetCenter( );
		const idBounds bounds( idVec3( -1, -1, -1 ), idVec3( 1, 1, 1 ) );
		trace_t		   trace;
		gameLocal.TraceBounds( self, trace, origin, center, bounds, MASK_SOLID, self );
		visible = trace.fraction == 1 || trace.c.entityNum == goal->entityNumber;
	}
	const int						weapon = self->GetCurrentWeapon( );
	const jkx::botObjectiveAction_t action =
		jkx::BotObjectiveActionMP( distance, goal->fl.takedamage, visible, weapon == 2 || jkx::BotMeleeMP( weapon ) );
	bot.shootGoal = action == jkx::botObjectiveAction_t::shoot ? goal : NULL;
	bot.touchGoal = action == jkx::botObjectiveAction_t::touch ? goal : NULL;
	return true;
}

static void DefendFromAttackersMP( idPlayer *self, navigation_t &state, const idVec3 &origin ) {
	// Raven assumes the nearest opponent is probably on offense. Pick
	// the opponent first, then test waypoint sight from their position.
	idPlayer *nearest = NULL;
	float	  best	  = 999999;
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		idPlayer *other = gameLocal.GetClientByNum( i );
		if ( !other || other->GetInstance( ) != self->GetInstance( ) || other->team == self->team ||
			 other->spectating || other->health <= 0 ) {
			continue;
		}
		const float distance = ( other->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 ) - origin ).Length( );
		if ( distance < best ) {
			best	= distance;
			nearest = other;
		}
	}
	if ( nearest ) {
		const idVec3 target = nearest->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
		const int	 point	= NearestVisible( nearest, target, 800, false );
		if ( point >= 0 ) {
			state.wpDestination		  = point;
			state.destinationGrabTime = gameLocal.time + 10000;
		}
	}
}

static bool ObjectiveVisibleMP( idPlayer *self, idEntity *goal, const idVec3 &origin ) {
	if ( goal->GetInstance( ) != self->GetInstance( ) || !BotObjectiveUsableMP( *goal ) ) {
		return false;
	}
	const idVec3	  center  = goal->GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( origin );
	const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, center );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( !visible ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( self, trace, origin, center, MASK_SOLID, self );
	return trace.fraction == 1 || trace.c.entityNum == goal->entityNumber;
}

bool jkxBotRoute::ObjectiveTakesPriorityMP( idPlayer *self ) {
	if ( !gameLocal.mpGame.ObjectiveRoundMP( ) || !trail.Num( ) ||
		 ( self->team != TEAM_MARINE && self->team != TEAM_STROGG ) ) {
		return false;
	}
	navigation_t &state = navigation[ self->entityNumber ];
	jkxBot		 &bot	= jkxBot::ForClient( self->entityNumber );
	bot.touchGoal		= NULL;
	const int now		= gameLocal.time;
	if ( state.wpCurrent >= 0 && state.wpDestIgnoreTime <= now && state.dontGoBack <= now &&
		 jkx::BotMayGrabDestination( state.destinationGrabTime, now ) ) {
		AssociateItems( self );
		const int saved	 = state.wpDestination;
		const int age	 = now - state.lastDeadTime;
		const int weapon = self->GetCurrentWeapon( );
		int		  weight = 0;
		const int idle	 = jkx::GatherFlagWeapon( weapon, age ) ? GetBestIdleGoal( self, state.wpCurrent, weight ) : -1;
		if ( idle >= 0 ) {
			if ( state.wpDestSwitchTime < now ) {
				state.wpDestination = idle;
			}
		} else {
			const idVec3 origin = self->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
			const int	 role	= BotObjectiveRoleMP( *self );
			const bool found = role != jkx::botObjectiveDefend && TargetClosestObjectiveMP( self, state, bot, origin );
			if ( jkx::BotDefendObjectiveMP( role, found ) ) {
				DefendFromAttackersMP( self, state, origin );
			}
			idEntity *goal = bot.shootGoal.GetEntity( );
			if ( goal && ( role != jkx::botObjectiveAttack || !found ) && !ObjectiveVisibleMP( self, goal, origin ) ) {
				bot.shootGoal = NULL;
			}
			// Keep pursuing the weapon while still processing objective interactions.
			if ( jkx::BotChaseObjectiveWeaponMP( weapon, age, saved >= 0 && trail[ saved ].weight != 0 ) ) {
				state.wpDestination = saved;
			}
		}
		state.refreshRoute = state.refreshRoute || state.wpDestination != saved;
	}
	if ( state.wpCurrent >= 0 && state.wpDestination >= 0 &&
		 TotalTrailDistance( state.wpCurrent, state.wpDestination ) < 0 ) {
		state.wpDestination		  = -1;
		state.destinationGrabTime = jkx::BotDestinationDeadline( now, true );
		state.refreshRoute		  = true;
	}
	// StandardBotAI shortens the destination hold while fighting.
	state.destinationGrabTime = jkx::BotObjectiveDeadlineMP(
		state.destinationGrabTime, now,
		bot.targetId != -1 && jkx::BotReactionReadyMP( now, bot.timeToReact, bot.enemySeenTime ) );
	return true;
}

// Both GetIdealDestination implementations pursue a grudge before
// following the squad. Only a reachable choice spends the switch timer.
bool jkxBotRoute::FollowLeaderMP( idPlayer *self, idPlayer *leader ) {
	const int slot	  = self->entityNumber;
	const int revenge = jkxBotPersonality::ForClient( slot ).RevengeEnemy( );
	idPlayer *target  = revenge >= 0 && revenge < gameLocal.numClients ? gameLocal.GetClientByNum( revenge ) : NULL;
	if ( !target || target->health <= 0 || target->spectating || target->GetInstance( ) != self->GetInstance( ) ) {
		target = leader;
	}
	if ( !target || !trail.Num( ) ) {
		return false;
	}
	navigation_t &state = navigation[ slot ];
	if ( state.wpCurrent >= 0 && state.wpDestSwitchTime < gameLocal.time ) {
		const int point =
			NearestVisible( target, target->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 ), 800, false );
		if ( point >= 0 && TotalTrailDistance( state.wpCurrent, point ) >= 0 ) {
			state.refreshRoute	   = state.refreshRoute || state.wpDestination != point;
			state.wpDestination	   = point;
			state.wpDestSwitchTime = gameLocal.time + 5000 + gameLocal.random.RandomInt( 5001 );
			if ( bot_debug.GetInteger( ) ) {
				gameLocal.Printf( "JKX_BOT_FOLLOW slot=%d target=%d destination=%d time=%d\n", slot,
								  target->entityNumber, point, gameLocal.time );
			}
		}
	}
	return true;
}

// Return true when the current roam path needs a new decision.
bool jkxBotRoute::UpdateDestination( idPlayer *self, bool pursuingEnemy ) {
	navigation_t &state = navigation[ self->entityNumber ];
	const bool	  refresh = state.refreshRoute;
	state.refreshRoute	  = false;
	state.waitingForNow	  = false;
	if ( pursuingEnemy ) {
		state.jumpHoldTime	= 0;
		state.jumpPrep		= 0;
		state.duckTime		= 0;
		state.jumpTime		= 0;
		state.beStill		= 0;
		state.wpCurrent		= -1;
		state.wpDestination = -1;
		return false;
	}
	if ( state.destinationGrabTime && jkx::BotMayGrabDestination( state.destinationGrabTime, gameLocal.time ) ) {
		state.destinationGrabTime = 0;
		return true;
	}
	int current = state.wpCurrent;
	if ( current < 0 ) {
		return HasTrail( );
	}
	const idVec3 origin	  = self->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	const jkx::routeStatus_t status	  = WPOrgVisible( self, state, origin );
	if ( status != jkx::routeStatus_t::travel ) {
		DropWaypoint( self, state, status );
		return true;
	}
	const int flags = trail[ current ].flags;
	if ( flags & jkx::WPFLAG_DUCK ) {
		state.duckTime = gameLocal.time + 100;
	}
	UpdateMoverWait( self, state, origin );
	const int	now		  = gameLocal.time;
	const float rise	  = trail[ current ].origin.z - origin.z;
	const int	rank	  = JumpRankMP( self );
	const bool	knowsJump = rank > 0;
	const float charge	  = self->IsType( jkxMultiplayerPlayer::Type )
								? static_cast<const jkxMultiplayerPlayer *>( self )->BotState( ).jumpCharge
								: 0.0f;
	const bool	canCharge = jkx::BotChargeAvailableMP( rank, charge );
	const bool	grounded  = self->GetPhysics( )->HasGroundContacts( );
	const bool	high	  = ( flags & jkx::WPFLAG_JUMP ) && rise + 16 > 40;
	if ( high && !knowsJump && rise + 16 > 64 ) {
		// WPConstantRoutine abandons this point, not the longer goal.
		state.wpCurrent	  = -1;
		state.wpDirection = !state.wpDirection;
		return true;
	}
	const bool chargeHigh = high && knowsJump && ( canCharge || !grounded );
	if ( chargeHigh ) {
		if ( grounded && state.jumpPrep < now - 300 ) {
			state.jumpPrep = now + 700;
		}
		state.beStill	 = now + 300;
		state.jumpTime	 = 0;
		state.wpSeenTime = Max( state.wpSeenTime, now + 600 );
	}
	const bool marked = trail[ current ].forceJumpTo != 0 && canCharge;
	if ( marked ) {
		state.jumpTime = 0;
	}
	const int hold = jkx::BotJumpHoldMP( chargeHigh, marked, state.jumpPrep > now );
	if ( hold ) {
		state.jumpHoldTime = now + hold;
	}
	state.jumpForward	 = rise < 64;
	const float distance = ( trail[ current ].origin - origin ).Length( );
	if ( !jkx::BotTouchesDestination( distance ) ) {
		return refresh;
	}
	// Touch renews the travel deadline even when the next leg is rejected.
	state.wpTravelTime = now + 10000;
	if ( flags & jkx::WPFLAG_NOMOVEFUNC ) {
		state.noUseTime = now + 4000;
	}
	if ( ( flags & jkx::WPFLAG_JUMP ) && !trail[ current ].forceJumpTo ) {
		state.jumpTime = gameLocal.time + 100;
	}
	if ( current == state.wpDestination ) {
		state.destinationGrabTime =
			jkx::BotDestinationDeadline( gameLocal.time, false, state.runningAwayUntil > gameLocal.time );
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_TOUCH slot=%d wp=%d distance=%.3f time=%d next=%d\n", self->entityNumber,
							  current, distance, gameLocal.time, state.destinationGrabTime );
		}
		state.wpDestination = -1;
	}
	if ( state.wpDestination >= 0 ) {
		state.wpDirection  = current > state.wpDestination;
		const int shortcut = CheckForShorterRoutes( self, current, state.wpDestination );
		if ( shortcut != current ) {
			SetWaypoint( state, shortcut );
			state.wpSwitchTime = gameLocal.time + 3000;
			if ( bot_debug.GetInteger( ) ) {
				gameLocal.Printf( "JKX_BOT_SHORTCUT slot=%d from=%d via=%d destination=%d time=%d\n",
								  self->entityNumber, current, shortcut, state.wpDestination, gameLocal.time );
			}
			// WPTouchRoutine changes the cursor. StandardBotAI still
			// evaluates the ordered step from that new point this frame.
			current			  = shortcut;
			state.jumpForward = trail[ current ].origin.z - origin.z < 64;
		}
	}
	const int next = jkx::NextWaypoint( current, trail.Num( ), state.wpDirection );
	if ( next < 0 || next == state.avoidPoint ||
		 !jkx::PassWayCheck( state.wpDirection, trail[ next ].flags, trail[ next ].origin.z - trail[ current ].origin.z,
							 trail[ next ].forceJumpTo, JumpRankMP( self ) ) ) {
		if ( state.wpDestination >= 0 ) {
			state.destinationGrabTime = jkx::BotDestinationDeadline( gameLocal.time, true );
			state.wpDestination		  = -1;
		}
		state.wpDirection = !state.wpDirection;
		state.avoidPoint  = -1;
		return true;
	}
	state.avoidPoint = -1;
	SetWaypoint( state, next );
	state.jumpForward = trail[ next ].origin.z - origin.z < 64;
	if ( bot_debug.GetInteger( ) ) {
		gameLocal.Printf( "JKX_BOT_STEP slot=%d from=%d to=%d distance=%.3f destination=%d time=%d\n",
						  self->entityNumber, current, next, distance, state.wpDestination, gameLocal.time );
	}
	return true;
}

static const char *TrailTitle( ) {
	return gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ? "JK3MP" : "JK2MP";
}

static float TrailLengthMP( const idDict &from, const idDict &to, const idVec3 &start ) {
	const idVec3 end	  = to.GetVector( "origin" );
	const float	 distance = from.GetFloat( "disttonext", "-1" );
	// Keep the route file's precision unless an editor rewired or moved this leg.
	if ( jkx::AuthoredTrailLengthMP( distance, !idStr::Icmp( from.GetString( "sourceTarget" ), to.GetString( "name" ) ),
									 from.FindKey( "sourceOrigin" ) && start == from.GetVector( "sourceOrigin" ),
									 to.FindKey( "sourceOrigin" ) && end == to.GetVector( "sourceOrigin" ) ) ) {
		return distance;
	}
	return ( end - start ).Length( );
}

void jkxBotRoute::LoadPathData( const idMapFile &map ) {
	Clear( );
	itemInstance = -1;
	idDict				   names;
	idList<const idDict *> points;
	for ( int i = 1; i < map.GetNumEntities( ); i++ ) {
		const idDict &args = map.GetEntity( i )->epairs;
		if ( idStr::Icmp( args.GetString( "classname" ), "bot_waypoint" ) != 0 ) {
			continue;
		}
		const char *name = args.GetString( "name" );
		if ( !*name || names.FindKey( name ) || !args.FindKey( "origin" ) ) {
			gameLocal.Warning( "Invalid bot waypoint '%s'", name );
			return;
		}
		names.SetInt( name, points.Append( &args ) );
	}
	if ( !points.Num( ) ) {
		return;
	}
	idList<int> next;
	idList<int> incoming;
	next.SetNum( points.Num( ) );
	incoming.SetNum( points.Num( ) );
	for ( int i = 0; i < points.Num( ); i++ ) {
		incoming[ i ] = 0;
	}
	for ( int i = 0; i < points.Num( ); i++ ) {
		const char *target = points[ i ]->GetString( "target" );
		next[ i ]		   = *target ? names.GetInt( target, "-1" ) : -1;
		if ( *target && ( next[ i ] < 0 || ++incoming[ next[ i ] ] > 1 ) ) {
			gameLocal.Warning( "Missing or multiply linked bot trail target '%s'", target );
			return;
		}
	}
	int index = 0;
	while ( index < points.Num( ) && incoming[ index ] ) {
		index++;
	}
	idList<int> sequence;
	idDict		order;
	while ( index >= 0 && index < points.Num( ) && trail.Num( ) < points.Num( ) ) {
		order.SetInt( points[ index ]->GetString( "name" ), sequence.Append( index ) );
		const idDict &args	  = *points[ index ];
		waypoint_t	 &wp	  = trail.Alloc( );
		wp.origin			  = args.GetVector( "origin" );
		wp.flags			  = args.GetInt( "flags" );
		wp.authoredObjectives = wp.flags & ( WPFLAG_IMPERIALOBJ | WPFLAG_REBELOBJ );
		wp.forceJumpTo		  = args.GetInt( "forceJumpTo" );
		wp.authoredWeight	  = bot_wp_clearweight.GetBool( ) ? 0 : args.GetFloat( "weight" );
		wp.authoredGoal		  = !bot_wp_clearweight.GetBool( ) && ( wp.flags & WPFLAG_GOALPOINT );
		wp.weight			  = wp.authoredWeight;
		if ( !wp.authoredGoal ) {
			wp.flags &= ~WPFLAG_GOALPOINT;
		}
		index		  = next[ index ];
		wp.distToNext = index < 0 ? 0.0f : TrailLengthMP( args, *points[ index ], wp.origin );
	}
	if ( index >= 0 || trail.Num( ) != points.Num( ) ) {
		gameLocal.Warning( "Bot trail must be one open chain of target links" );
		Clear( );
		return;
	}
	// ai_wpnav.c CalculateJumpRoutes runs after resolving the ordered chain.
	// Keep explicit editor ranks, including zero, independent of automatic classification.
	int disabled  = 0;
	int shortcuts = 0;
	for ( int i = 0; i < sequence.Num( ); i++ ) {
		const idDict &args = *points[ sequence[ i ] ];
		waypoint_t	 &point = trail[ i ];
		if ( !args.FindKey( "forceJumpTo" ) ) {
			const float previousRise = i > 0 ? point.origin.z - trail[ i - 1 ].origin.z : 0;
			const float nextRise	 = i + 1 < trail.Num( ) ? point.origin.z - trail[ i + 1 ].origin.z : 0;
			point.forceJumpTo		 = jkx::JumpRequirement( point.flags, previousRise, nextRise );
			if ( point.forceJumpTo ) {
				disabled++;
			}
		}
		for ( int slot = 1; slot <= 32; slot++ ) {
			const char *target = args.GetString( va( "target%d", slot ) );
			if ( !*target ) {
				continue;
			}
			shortcut_t link;
			link.target		 = order.GetInt( target, "-1" );
			link.forceJumpTo = args.GetInt( va( "forceJump%d", slot ) );
			if ( link.target < 0 || link.target == i || link.forceJumpTo < 0 ||
				 ( link.forceJumpTo > 3 && link.forceJumpTo != jkx::FORCE_JUMP_DISABLED ) ) {
				gameLocal.Warning( "Invalid bot shortcut from %s to %s", args.GetString( "name" ), target );
				continue;
			}
			trail[ i ].neighbors.Append( link );
			shortcuts++;
		}
	}
	gameLocal.Printf( "%s bot automatic jump exclusions: %d\n", TrailTitle( ), disabled );
	gameLocal.Printf( "%s bot shortcuts: %d\n", TrailTitle( ), shortcuts );
	gameLocal.Printf( "%s bot trail: %d waypoints\n", TrailTitle( ), trail.Num( ) );
}

// GetIdealDestination: take the adjacent point farther from the threat.
bool jkxBotRoute::RetreatGoal( idPlayer *self, const idVec3 &enemy, idVec3 &goal ) {
	const idVec3 lift( 0, 0, 24 );
	const int	 current = NearestVisible( self, self->GetPhysics( )->GetOrigin( ) + lift, 800, false );
	if ( current <= 0 || current + 1 >= trail.Num( ) ) {
		return false;
	}
	const float minusLen	= ( trail[ current - 1 ].origin - lift - enemy ).LengthSqr( );
	const float plusLen		= ( trail[ current + 1 ].origin - lift - enemy ).LengthSqr( );
	const int	destination = minusLen > plusLen ? current - 1 : current + 1;
	if ( TotalTrailDistance( current, destination ) < 0 ) {
		return false;
	}
	goal = trail[ destination ].origin - lift;
	if ( bot_debug.GetInteger( ) ) {
		gameLocal.Printf( "JKX_BOT_RETREAT slot=%d from=%d destination=%d time=%d\n", self->entityNumber, current,
						  destination, gameLocal.time );
	}
	return true;
}

bool jkxBotRoute::PickRoamGoal( idPlayer *self, const rvNavMesh &mesh, float maxImpactDelta, idVec3 &goal,
								rvNavPath &path ) {
	if ( !trail.Num( ) ) {
		return false;
	}
	if ( !self->IsType( jkxMultiplayerPlayer::Type ) ) {
		return false;
	}
	navigation_t &state = navigation[ self->entityNumber ];
	const idVec3  lift( 0, 0, 24 );
	const idVec3  start = self->GetPhysics( )->GetOrigin( );
	if ( state.wpCurrent < 0 ) {
		const int point = NearestVisible( self, start + lift, 800, false, state.avoidPoint );
		if ( point < 0 ) {
			state.avoidPoint = -1;
			return false;
		}
		SetWaypoint( state, point );
	}
	const int current = state.wpCurrent;
	if ( state.flagPoint < 0 && !gameLocal.mpGame.ObjectiveRoundMP( ) && state.dontGoBack <= gameLocal.time &&
		 state.wpCamping < 0 && state.wpDestIgnoreTime <= gameLocal.time &&
		 jkx::BotMayGrabDestination( state.destinationGrabTime, gameLocal.time ) ) {
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_SEARCH slot=%d time=%d\n", self->entityNumber, gameLocal.time );
		}
		AssociateItems( self );
		// GetIdealDestination checks possession when selecting a new goal.
		// An existing order survives an intervening pickup on the trail.
		if ( state.wpDestination < 0 && state.wpDestSwitchTime < gameLocal.time ) {
			int highestWeight	= 0;
			state.wpDestination = GetBestIdleGoal( self, current, highestWeight );
			if ( state.wpDestination >= 0 && bot_debug.GetInteger( ) ) {
				gameLocal.Printf( "%s bot %d trail %d -> %d weight %d\n", TrailTitle( ), self->entityNumber, current,
								  state.wpDestination, highestWeight );
			}
		} else if ( state.wpDestination >= 0 && TotalTrailDistance( current, state.wpDestination ) < 0 ) {
			state.wpDestination		  = -1;
			state.destinationGrabTime = jkx::BotDestinationDeadline( gameLocal.time, true );
		} else if ( state.wpDestination >= 0 && bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_RESUME slot=%d from=%d destination=%d time=%d\n", self->entityNumber, current,
							  state.wpDestination, gameLocal.time );
		}
	}
	// The native path ends at the next authored point, even during idle search cooldown.
	goal = trail[ current ].origin - lift;
	// Touch, shortcut and reacquisition can all change the point before
	// the next command. Test that point before asking for a static path.
	UpdateMoverWait( self, state, start + lift );
	// A lift between floors is outside the static graph. Retain the trail
	// while waiting, then ask for a new path when movement resumes.
	if ( state.waitingForNow || state.beStill > gameLocal.time ) {
		path.Clear( );
		state.refreshRoute = true;
		return true;
	}
	const bool riding	= CheckForFunc( self, start + lift );
	const bool boarding = ( trail[ current ].flags & jkx::WPFLAG_WAITFORFUNC ) != 0;
	if ( ( riding || boarding ) && ( goal - start ).LengthSqr( ) < 256 * 256 &&
		 mesh.WalkLegAccepted( start, goal, NULL ) ) {
		path.Clear( );
		path.Append( goal, NAVTRAVEL_WALK );
		return true;
	}
	if ( !mesh.FindPath( start, goal, path, false, maxImpactDelta ) ) {
		// An occupied mover temporarily disconnects its rider from static
		// nodes. Keep the original sight and travel deadlines in force.
		if ( riding ) {
			state.waitingForNow = true;
			state.refreshRoute	= true;
			return true;
		}
		DropWaypoint( self, state, jkx::routeStatus_t::unreachable );
		return false;
	}
	return true;
}

// A pair of WAITFORFUNC points over opposite stops explicitly requests
// riding this mover. The ordinary door damage key applies on blockage.
bool jkxBotRoute::IsRouteLift( const idEntity &mover ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !mover.IsType( idMover_Binary::Type ) ||
		 mover.spawnArgs.GetBool( "crusher" ) ) {
		return false;
	}
	const idBounds &body = mover.GetPhysics( )->GetAbsBounds( );
	idBounds		swept;
	if ( !static_cast<const idMover_Binary &>( mover ).GetTranslationBounds( body, swept ) ) {
		return false;
	}
	const float top	   = swept[ 1 ].z;
	const float bottom = swept[ 0 ].z + ( body[ 1 ].z - body[ 0 ].z );
	if ( top - bottom < 64 ) {
		return false;
	}
	bool lower = false;
	bool upper = false;
	for ( int i = 0; i < trail.Num( ); ++i ) {
		const waypoint_t &point = trail[ i ];
		if ( !( point.flags & jkx::WPFLAG_WAITFORFUNC ) ||
			 !body.ContainsPoint( idVec3( point.origin.x, point.origin.y, body[ 1 ].z ) ) ) {
			continue;
		}
		lower = lower || jkx::WaypointOverStop( point.origin.z, bottom );
		upper = upper || jkx::WaypointOverStop( point.origin.z, top );
		if ( lower && upper ) {
			if ( bot_debug.GetInteger( ) ) {
				gameLocal.Printf( "JKX_BOT_LIFT mover=%s bottom=%.2f top=%.2f\n", mover.GetName( ), bottom, top );
			}
			return true;
		}
	}
	return false;
}

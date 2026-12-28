// Copyright (C) 2026 JKX
#pragma once
#include "BotSquad.h"

class rvBot;
class jkxMultiplayerPlayer;

// Server input state. Player execution still owns all resource and damage decisions.
class jkxBot {
public:
	static bool StandardBotAI( jkxMultiplayerPlayer &self, const idDict &profile, float skill, idAngles &angles,
							   usercmd_t &cmd );
	void SaberInputMP( jkxMultiplayerPlayer &self, usercmd_t &cmd );
	void CheckForFriendInLOF( jkxMultiplayerPlayer &self, usercmd_t &cmd );
	static void BotDamageNotification( jkxMultiplayerPlayer &victim, idEntity *attacker, idEntity *inflictor );
	static void NoticeAttacker( jkxMultiplayerPlayer &self, idPlayer *source );
	static bool UsesRoster( );
	static bool UsesArenaCommands( );
	static bool RespawnAttack( int slot );
	static bool UsesRoutes( );
	static idStr PlayerDefinition( const char *name );
	static void FillUserInfoJK3( const char *name, idDict &info );
	static const idDict *FindProfile( const char *name );
	static const char *SelectProfile( const char *name, const rvBot *bots );
	static jkxBot &ForClient( int slot );
	void Reset( );
	void BeginFrame( usercmd_t &cmd );
	bool RequestImpulse( usercmd_t &cmd, int impulse );
	idEntityPtr<idPlayer> squadLeader;
	idEntityPtr<idEntity> shootGoal;
	idEntityPtr<idEntity> touchGoal;
	int					  siegeState		   = 0;
	bool				  objectiveGoal		   = false;
	bool				  objectiveEscape	   = false;
	bool				  objectiveChecked	   = false;
	bool				  isSquadLeader		   = false;
	int					  squadCannotLead	   = 0;
	int					  squadRegroupInterval = 0;
	int					  stateForced		   = 0;
	jkx::botTeamState_t	  teamplayState		   = jkx::botTeamState_t::none;
	int					  nextDecisionReport   = 0;
	int					  forceSelection	   = -1;
	bool				  forceHostile		   = false;
	int					  doForcePush		   = 0;
	int					  botChallengingTime   = 0;
	bool				  saberMove			   = false;
	idVec3				  saberGoal			   = vec3_origin;
	int					  saberJumpUntil	   = 0;
	int					  saberStillUntil	   = 0;
	int					  saberSTime		   = 0;
	int					  saberBTime		   = 0;
	int					  saberBFTime		   = 0;
	int					  nextStrafeTime	   = 0;
	int					  strafe			   = 0;
	int					  timeToReact		   = 0;
	int					  enemySeenTime		   = 0;
	float				  enemyDistance		   = 0.0f;
	bool				  enemyVisible		   = false;
	bool				  doingFallback		   = false;
	bool				  typing			   = false;
	int					  targetId			   = -1;
	idVec3				  lastEnemySpotted	   = vec3_origin;

	int		 aimOffsetTime	= 0;
	int		 nextFireReport = 0;
	idAngles aimOffset		= ang_zero;

	int	 chickenWussCalculationTime = 0;
	bool runningToEscapeThreat		= false;
	bool seekCover					= false;
	bool retreatToItem				= false;
	int	 saberThrowTime				= 0;
	int	 saberPowerTime				= 0;
	bool saberPower					= false;
	int	 saberDefendDecideTime		= 0;
	bool saberDefending				= false;
	bool meleeStrafeDir				= false;


	int		 altChargeTime		= 0;
	idAngles viewAngleSpeed		= ang_zero;
	int		 plantTime			= 0;
	int		 plantDecided		= 0;
	int		 plantContinue		= 0;
	int		 plantKillEmAll		= 0;
	int		 forceWeaponSelect	= 0;
	int		 lastVisibleEnemyId = -1;
	idVec3	 hereWhenSpotted	= vec3_origin;
	bool	 meleeApproach		= false;

private:
	int	 impulseSequence = 0;
	bool sentImpulse	 = false;
};

void BotChangeViewAngles( jkxBot &state, idPlayer &self, const idDict &profile, float skill, const idAngles &goal,
						  idAngles &angles, usercmd_t &cmd );

int BotRetreatDecisionMP( jkxBot &state, const jkxMultiplayerPlayer &self, const idDict &profile, idPlayer *enemy,
						  int weapon, float distance );

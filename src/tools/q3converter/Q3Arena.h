// Copyright (C) 2026 JKX
#pragma once
#include "../../idlib/Str.h"
#include "../../idlib/containers/List.h"

class idLexer;
class idDict;

namespace q3converter {
bool ReadSetupScript( idLexer &lexer, bool academy, const idStr &event, idDict &item );
struct siegeClass_t {
	idStr portrait;
	idStr classIcon;
	idStr description;
	float speed		  = 1.f;
	int	  index	  = -1;
	int	  playerClass = 0;
	int	  weapons = 0;
	idStr name;
	idStr forcedModel;
	idStr forcedSkin;
	idStr saber1;
	idStr saber2;
	int	  saberColor		= -1;
	int	  saber2Color		= -1;
	int	  saberStance		= 0;
	char  forcePowers[ 19 ] = "000000000000000000";
	int	  maxHealth	   = 100;
	int	  startHealth  = 100;
	int	  maxArmor	   = 0;
	int	  startArmor   = 0;
	int	  holdables	   = 0;
	bool  extraAmmo	   = false;
	bool  singleRocket = false;
	bool  heavyMelee   = false;
	bool  moreSaberDamage	= false;
	bool  fastForceRegen	= false;
	bool  statViewer		= false;
};

struct siegeTeam_t {
	idStr friendlyShader;
	idStr name;
	idStr classes[ 16 ];
	int	  count = 0;
};

bool ReadSiegeClass( const char *text, int length, siegeClass_t &out );
bool ReadSiegeTeam( const char *text, int length, siegeTeam_t &out );

struct siegeObjective_t {
	idStr mapPos;
	idStr mapIcon;
	idStr doneMapIcon;
	idStr litMapIcon;
	idStr description;
	idStr graphic;
	int	  final = 0;
	idStr target;
	bool  present = false;
	idStr message[ 2 ];
	idStr sound[ 2 ];
};

struct siegeSide_t {
	bool			 hasBriefing = false;
	idStr			 friendlyShader;
	idStr			 teamIcon;
	idStr			 name;
	idStr			 theme;
	idStr			 roundTarget;
	idStr			 roundMessage[ 2 ];
	idStr			 roundSound[ 2 ];
	int				 attackers = 0;
	int				 timed	  = 0;
	int				 required = 0;
	bool			 present  = false;
	siegeObjective_t objectives[ 16 ];
	int				 classCount = 0;
	siegeClass_t	 classes[ 16 ];
};

struct arenaNotice_t {
	idStr file;
	idStr text;
};

struct arenaPickup_t {
	const char *name;
	const char *model;
	int			respawn;
	const char *flag		= NULL;
	bool		academyOnly = false;
};

// Both bg_itemlist tables discourage placing ammo_force, but register
// the same energy cell model and ammo respawn as ammo_blaster.
constexpr arenaPickup_t ArenaEnergyCell( bool force ) {
	return { force ? "ammo_force" : "ammo_blaster", "models/items/energy_cell.md3", 40 };
}

// Both arena games index the same CG_Holocron model table by Force power.
struct arenaRelic_t {
	int			power;
	const char *model;
	const char *pose;
};

bool ArenaRelic( bool academy, bool master, int count, int notFree, int notTa, const char *gametype,
				 arenaRelic_t &relic );

struct arena_t {
	idStr		  mapGraphic;
	int			  arenaOrder   = -1;
	int			  parsedArenas = 0;
	arenaNotice_t notices[ 4 ];
	siegeSide_t	  sides[ 2 ];
	idStr		  longName;
	idStr		  loadingName;
	bool		  deathmatch = false;
	bool		  holocron	 = false;
	bool		  jediMaster = false;
	bool		  duel		 = false;
	bool		  siege		 = false;
	bool		  saga			= false;
	int			  preroundState = -1;
	idStr		  roundBeginTarget;
	bool		  ctf		 = false;
	bool		  cty		 = false;
	bool		  team		 = false;
	int	  levelFlags = -1;
	int	  pointCount = 0;
	idStr entities;

	bool Playable( ) const {
		return deathmatch || holocron || jediMaster || duel || team || ctf || siege || saga;
	}

	// CG_DrawInformation uses the BSP message independently of the
	// arena longname shown in the menu and server browser.
	idStr MapNames( ) const {
		idStr names = idStr( "\"name\" \"" ) + longName + "\"\n";
		if ( !loadingName.IsEmpty( ) ) {
			names += idStr( "\"loading_name\" \"" ) + loadingName + "\"\n";
		}
		return names;
	}
};

// Raven g_bot.c arena blocks and ai_wpnav.c LoadPathData, independent of the runtime bot manager.
bool ReadSiege( const char *text, int length, arena_t &arena );
bool ReadSaga( const char *text, int length, arena_t &arena );
bool BindSiegeClasses( arena_t &arena, const idList<siegeTeam_t> &teams, const idList<siegeClass_t> &classes );
idStr ArenaPreviewSource( const idStr &map );
bool ReadArena( const char *text, int length, const char *stem, bool academy, arena_t &arena );
bool ReadBotRoute( const char *text, int length, arena_t &arena );
} // namespace q3converter

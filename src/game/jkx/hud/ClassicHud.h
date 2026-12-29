// Copyright (C) 2026 JKX
#pragma once
class rvVehicle;
class jkxMount;
static constexpr int WEAPON_SWITCH_DELAY		= 150;
static constexpr int CLASSIC_SELECTOR_HOLD_TIME = 1400;
static constexpr int CLASSIC_SP_ITEM_COUNT		= 7;

struct classicWeaponEntry_t {
	const char *weapon;
	const char *title;
	const char *description;
};

static const classicWeaponEntry_t classicWeapons[] = {
	{ "weapon_saber", "WEAPON_SABER", "SABER_DESC" },
	{ "weapon_bryar", "WEAPON_BRYAR_PISTOL", "BLASTER_PISTOL_DESC" },
	{ "weapon_e11", "WEAPON_BLASTER", "BLASTER_RIFLE_DESC" },
	{ "weapon_disruptor", "WEAPON_DISRUPTOR", "DISRUPTOR_RIFLE_DESC" },
	{ "weapon_bowcaster", "WEAPON_BOWCASTER", "BOWCASTER_DESC" },
	{ "weapon_repeater", "WEAPON_REPEATER", "HEAVYREPEATER_DESC" },
	{ "weapon_demp2", "WEAPON_DEMP2", "DEMP2_DESC" },
	{ "weapon_flechette", "WEAPON_FLECHETTE", "FLECHETTE_DESC" },
	{ "weapon_rocket", "WEAPON_ROCKET_LAUNCHER", "MERR_SONN_DESC" },
	{ "weapon_thermal", "WEAPON_THERMAL", "THERMAL_DETONATOR_DESC" },
	{ "weapon_tripmine", "WEAPON_TRIP_MINE", "TRIP_MINE_DESC" },
	{ "weapon_detpack", "WEAPON_DET_PACK", "DET_PACK_DESC" },
	{ "weapon_baton", "WEAPON_STUN_BATON", "STUN_BATON_DESC" } };

static const classicWeaponEntry_t academyWeapons[] = {
	classicWeapons[ 0 ],
	{ "weapon_blaster_pistol", "WEAPON_BLASTER_PISTOL", "NEW_BLASTER_PISTOL_DESC" },
	classicWeapons[ 2 ],
	classicWeapons[ 3 ],
	classicWeapons[ 4 ],
	classicWeapons[ 5 ],
	classicWeapons[ 6 ],
	classicWeapons[ 7 ],
	{ "weapon_concussion_rifle", "WEAPON_CONCUSSION_RIFLE", "CONCUSSION_DESC" },
	classicWeapons[ 8 ],
	classicWeapons[ 9 ],
	classicWeapons[ 10 ],
	classicWeapons[ 11 ],
	{ "weapon_melee", "WEAPON_MELEE", "WEAPON_MELEE" },
	classicWeapons[ 12 ],
	classicWeapons[ 1 ] };

namespace jkx {
enum statusPage_t {
	STATUS_OUTCAST,
	STATUS_ACADEMY,
	STATUS_CAMPAIGN,
	STATUS_SELECTOR,
	STATUS_PAD,
	STATUS_VEHICLE,
	STATUS_LOCK,
	STATUS_BLOB,
	STATUS_TINT,
	STATUS_OPTICS,
	STATUS_TARGET,
	STATUS_SIGHT,
	STATUS_MESSAGES,
	STATUS_FLASH,
	STATUS_NETWORK,
	STATUS_POWERS,
	STATUS_SCORES,
	STATUS_RADAR,
	STATUS_SIEGE,
	STATUS_DUEL,
	STATUS_TEAM,
	STATUS_CHAT,
	STATUS_CENTER,
	STATUS_DAMAGE,
	STATUS_STANDINGS,
	STATUS_NOTICES,
	STATUS_COUNT
};

idUserInterface *StatusDocument( statusPage_t page );
void ReleaseStatusDocuments( );

// A strip is one ordered selection, including gaps and depleted inventory.
// Rebuild its visible slots from the viewed player on every presentation.
struct selectorIcons_t {
	static constexpr int radius = 3;
	idStr				 icons[ 2 * radius + 1 ];
	int					 counts[ 2 * radius + 1 ];
	selectorIcons_t( );
	void Set( int offset, const char *material, int count = -1 );
	void Present( const char *name, bool force, bool inventory, bool empty = false ) const;
};
}

class jkxClassicHud {
public:
	static void LoadHud( const idCmdArgs &args );
	static bool ClassicHudActive( );
	static bool Hide2D( );
	static bool HideStatus( const idPlayer &player );
	static bool MultiplayerActive( );
	static int MissionInfoFlashTime( );
	static void DrawClassicHud( idPlayer &player, int selected, int switchTime, bool datapad,
								const idEntity *boss = NULL );
	static void DrawPanelTurret( const idEntity &panel );
	static void DrawVehicleHud( const idPlayer &player, const jkxMount &mount );
	static idUserInterface *VehicleStatus( const char *page );
	static void PaintVehicleStatus( idUserInterface &status );
	static void VehicleFrame( idUserInterface &status, float fraction );
	static void VehicleBar( idUserInterface &status, int elapsed, int recharge );
	static void VehicleTics( idUserInterface &status, const char *group, int count, float fraction,
							 const idVec4 &color = colorWhite, bool dual = false );
	static void DrawClassicEmplaced( const idPlayer &player, const rvVehicle &mount );
	static const char *WeaponHudIcon( const idDict &definition, bool empty = false );
	static void ClassicPic( float x, float y, float width, float height, const char *material, bool centered = false,
							bool datapad = false, bool topAligned = false );

	static int WeaponAmmo( const idPlayer &player, int slot, const char *weapon );
	static bool WeaponIconAvailable( const idPlayer &player, int slot );
	static void DrawCampaignClock( );
	static void BeginCampaignHud( const idPlayer &player, bool indicators );
	static void QueueUseHint( );
	static void DrawCampaignItems( idPlayer &player );
	static void DrawCampaignMessages( const idPlayer &player );
	static void DrawAmmoWarning( );
	static const char *WeaponIconJK3( const char *weapon, bool empty = false );
	static void CycleInvenJK3MP( idPlayer &player, const char *command );
	static void InventoryCommand( const idCmdArgs &args );
	static void DrawInventorySP( idPlayer &player );

private:
	static void DrawCampaignPickups( idPlayer &player );
	static void DrawStripJK2SP( idPlayer &player );
	static void DrawStripJK3SP( idPlayer &player );
	static void DrawHUDJK3( idPlayer &player, int selected, int switchTime, const idEntity *boss );
	static void DrawClassicHealthMeter( int health, int maximum, bool topCenter, bool walker = false );
	static void DrawHUDJK2( idPlayer &player, int selected, int switchTime, bool datapad, const idEntity *boss );
};

// Copyright (C) 2026 JKX
#include "src/idlib/precompiled.h"
#include "src/game/jkx/sp/force/ThrowPose.h"
#include "src/game/jkx/sp/script/ForceOrders.h"
#include "src/game/jkx/jk3sp/force/ThrowRequest.h"
#include "src/game/jkx/jk3sp/force/HeldPowerRequest.h"
#include "src/tools/q3converter/Q3SkipBinding.h"
#include "src/game/jkx/sp/MissionStats.h"
#include "src/game/anim/Anim_Library.h"
#include "src/game/jkx/ai/FullName.h"
#include "src/game/jkx/jk3sp/ai/Spawn.h"
#include "src/game/jkx/jk3mp/SiegeWeapons.h"
#include "src/tools/q3converter/Q3Skeletal.h"
#include "src/tools/q3converter/Q3RavenGroup.h"
#include "src/tools/q3converter/Q3NPCProfile.h"
#include "src/tools/q3converter/Q3Arena.h"
#include "src/tools/q3converter/Q3BotPersonality.h"
#include "src/game/jkx/mp/ai/BotPersonality.h"
#include "src/tools/q3converter/Q3Loading.h"
#include "src/framework/SessionLoading.h"
#include "src/framework/jkx/Home.h"
#include "src/framework/jkx/MenuState.h"
#include "src/framework/jkx/Notice.h"
#include "src/tools/q3converter/Q3Score.h"
#include "src/tools/q3converter/Q3HudMenu.h"
#include "src/tools/q3converter/Q3DuelistScale.h"
#include "src/tools/q3converter/Q3ItemIndex.h"
#include "src/tools/q3converter/Q3WeaponFields.h"
#include "src/tools/q3converter/Q3MissileCallback.h"
#include "src/tools/q3converter/Q3WeaponDamage.h"

idCommon	 *common	 = NULL;
idCVarSystem *cvarSystem = NULL;
idSys		 *sys		 = NULL;

void TestRavenDoorSoundSets( );

namespace {
constexpr bool CheckDuelistScale( ) {
	q3converter::duelistScale_t scale;
	if ( scale.LockOffset( ) != 0.0f ) {
		return false;
	}
	scale.Apply( true, true, 150 );
	scale.Apply( true, false, 75 );
	scale.Apply( false, true, 100 );
	if ( scale.LockOffset( ) != 1.0f ) {
		return false;
	}
	scale.Apply( true, true, 0 );
	return scale.LockOffset( ) == 0.0f;
}

static_assert( CheckDuelistScale( ) );

using namespace q3converter;

#include "src/tools/q3converter/Q3SaberProfile.inl"

void Check( bool condition, const char *message ) {
	if ( !condition ) {
		fprintf( stderr, "%s\n", message );
		exit( 1 );
	}
}

void TestSetupScripts( ) {
	Check( q3converter::ArenaPreviewSource( "ffa_raven" ) == "video/ffa_raven.roq" &&
			   q3converter::ArenaPreviewSource( "mp/ffa2" ) == "mp/ffa2.roq" &&
			   q3converter::ArenaPreviewSource( "mp/../ffa2" ).IsEmpty( ) &&
			   q3converter::ArenaPreviewSource( "mp/" ).IsEmpty( ),
		   "arena cinematic lookup" );
	static const char source[] = "play \"sound/interface/button1\" ; setPlayerModel \"kyle/red\" ; setPlayerHead "
								 "\"*jan\" uiScript setForce \"red\" }";
	const int		  flags =
		LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGCONCAT | LEXFL_NOERRORS | LEXFL_NOWARNINGS;
	for ( int i = 0; i < 2; ++i ) {
		idDict	item;
		idLexer lexer( source, sizeof( source ) - 1, "setup", flags );
		Check( q3converter::ReadSetupScript( lexer, i != 0, "action", item ) &&
				   !idStr::Cmp( item.GetString( "action_model" ), "kyle/red" ) &&
				   !idStr::Cmp( item.GetString( "action_head" ), i ? "" : "*jan" ) &&
				   !idStr::Cmp( item.GetString( "setforce" ), "red" ),
			   "model script and team action" );
	}
	idDict			  item;
	static const char nested[] = "{ setPlayerModel ignored } setPlayerModel jan setPlayerModel kyle }";
	idLexer			  lexer( nested, sizeof( nested ) - 1, "focus", flags );
	Check( q3converter::ReadSetupScript( lexer, true, "onfocus", item ) &&
			   !idStr::Cmp( item.GetString( "onfocus_model" ), "kyle" ),
		   "last unconditional model" );
	static const char head[] =
		"show heads transition2 character 52 84 900 1000 20 25 setitemcolor headbut forecolor 1 1 1 1 }";
	idLexer action( head, sizeof( head ) - 1, "head", flags );
	idDict	tab;
	tab.Set( "name", "headbut" );
	Check( q3converter::ReadSetupScript( action, true, "action", tab ) &&
			   !idStr::Cmp( tab.GetString( "transition" ), "52 84 900 1000" ) && tab.GetInt( "interval" ) == 20 &&
			   tab.GetInt( "steps" ) == 25 && !idStr::Cmp( tab.GetString( "ink_headbut" ), "1 1 1 1" ),
		   "character zoom and active tab" );
	static const char zero[] = "transition2 character 0 0 0 0 20 0 }";
	idLexer			  invalidStep( zero, sizeof( zero ) - 1, "empty transition", flags );
	Check( !q3converter::ReadSetupScript( invalidStep, true, "action", tab ), "reject zero transition divisor" );
	static const char unsafe[] = "setPlayerModel \"../path\" }";
	idLexer			  invalid( unsafe, sizeof( unsafe ) - 1, "model", flags );
	Check( !q3converter::ReadSetupScript( invalid, true, "action", item ), "invalid setup path" );
}

void TestMenuLayout( ) {
	static const char source[] = "{ rect 20 30 180 120 border 1 borderSize 2 "
								 "itemDef { name Weapons group Tabs visible 1 decoration rect 0 0 30 10 } "
								 "itemDef { name weapons group tabs visible 1 rect -5 7 -90 40 border 1 "
								 " elementHeight 16 mouseEnter { show button_glow setitemrect button_glow 8 9 10 11 } "
								 " action { if test { hide other } } } }";
	idLexer			  lexer( source, sizeof( source ) - 1, "Classic menu", hudLexerFlags );
	hudWindow_t		  menu;
	idList<hudWindow_t> items;
	Check( ReadHudWindow( lexer, menu, &items ) && items.Num( ) == 2, "repeated item names in source order" );
	const hudWindow_t &control = items[ 1 ];
	Check( items[ 0 ].decoration && !items[ 0 ].action && control.action && control.visible &&
			   control.name == "weapons" && control.group == "tabs" && control.elementHeight == 16 &&
			   control.glowRect == idVec4( 8, 9, 10, 11 ),
		   "button and label ownership" );
	const idVec4 rect = MenuScreenRect( menu.rect, control.rect, menu.borderSize, control.borderSize );
	Check( rect == idVec4( 18, 40, -90, 40 ) && control.rect.x == -5, "two borders and signed client extents" );
	static const char full[] = "{ rect 10 15 50 80 fullScreen 1 }";
	idLexer			  screen( full, sizeof( full ) - 1, "full menu", hudLexerFlags );
	hudWindow_t		  parent;
	Check( ReadHudWindow( screen, parent, &items ) && parent.rect == idVec4( 0, 0, 640, 480 ), "full menu canvas" );
	static const char malformed[] = "{ itemDef { mouseEnter { setitemrect button_glow 1 2 } } }";
	idLexer			  bad( malformed, sizeof( malformed ) - 1, "bad hover", hudLexerFlags );
	Check( !ReadHudWindow( bad, parent, &items ), "reject incomplete hover rectangle" );
}

static_assert( jkx::InitialVisrangeJK3( -1, 0 ) == 1024 );
static_assert( jkx::InitialVisrangeJK3( 0, 1000 ) == 0 );
static_assert( jkx::InitialVisrangeJK3( 2000, 1001 ) == 700 );
static_assert( jkx::InitialVisrangeJK3( 100, 1000 ) == 100 );
static_assert( jkx::InitialVisrangeJK3( 1280, 1 ) == 1280 );

#include "N0ProfileTest.inl"
#include "X3ForceOrdersTest.inl"

static void TestMissionTotals( ) {
	idDict			  current;
	idDict			  next;
	const char *const fields[] = { "enemiesKilled", "saberThrownCnt",  "saberBlocksCnt", "legAttacksCnt",
								   "armAttacksCnt", "torsoAttacksCnt", "otherAttacksCnt" };
	int				  count	   = 0;
	for ( const char *field : fields ) {
		current.SetInt( field, ++count );
	}
	current.SetInt( "saberThrownCntExtra", 1 );
	next.SetInt( "saber_offense", 2 );
	jkx::TransferCombatTotalsSP( current, next, true );
	for ( const char *field : fields ) {
		Check( current.GetInt( field ) == next.GetInt( field ), "missing mission total on continuing map" );
	}
	Check( !next.FindKey( "saberThrownCntExtra" ), "non-stat key carried over" );
	jkx::TransferCombatTotalsSP( current, next, false );
	Check( next.GetNumKeyVals( ) == 1 && next.GetInt( "saber_offense" ) == 2, "mission reset affected loadout" );
}

void TestSaberProfile( ) {
	idDict menu;
	idDict preview;
	SaberMenuField( menu, "saberRadius1", "-1" );
	SaberMenuField( menu, "saberLength2", "2" );
	SaberMenuField( menu, "SaberLength2", "8" );
	SaberMenuField( menu, "bladeStyle2Start", "1" );
	SaberMenuField( menu, "noBlade2", "1" );
	SaberMenuBlades( menu, 2, preview );
	Check( preview.GetFloat( "menuBlade1_length" ) == 40 && preview.GetFloat( "menuBlade1_radius", "-1" ) == 0 &&
			   preview.GetFloat( "menuBlade2_length" ) == 2 && preview.GetFloat( "menuBlade2_radius" ) == 3 &&
			   preview.GetBool( "menuBlade1_visible" ) && !preview.GetBool( "menuBlade2_visible", "1" ),
		   "Academy menu defaults, blade one override and second style visibility" );
	SaberMenuField( menu, "saberLength", "33" );
	SaberMenuBlades( menu, 2, preview );
	Check( preview.GetFloat( "menuBlade1_length" ) == 33 && preview.GetFloat( "menuBlade2_length" ) == 2,
		   "Academy menu numbered length survives later base length" );
	idDict data;
	SaberProfileDefaults( data );
	Check( data.GetInt( "numBlades" ) == 1 && data.GetFloat( "saberLength" ) == 32 &&
			   data.GetFloat( "saberRadius" ) == 3 && !strcmp( data.GetString( "saberColor" ), "red" ) &&
			   !strcmp( data.GetString( "saberModel" ), "models/weapons2/saber_reborn/saber_w.glm" ) &&
			   data.GetBool( "throwable" ) && data.GetBool( "disarmable" ) && data.GetBool( "lockable" ) &&
			   data.GetBool( "activeBlocking" ),
		   "Academy hilt defaults" );
	int restrictions = 0;
	Check( SaberAudioField( "swingSound1" ) && SaberAudioField( "spinSound" ) && SaberAudioField( "bounce2Sound3" ) &&
			   SaberAudioField( "block2sound1" ) && SaberAudioField( "fallSound3" ) &&
			   !SaberAudioField( "hitSound4" ) && !SaberAudioField( "bladeEffect" ),
		   "Academy numbered and secondary sound banks" );
	SaberProfileField( data, "saberColor2", "blue", restrictions );
	SaberProfileField( data, "SaberColor", "green", restrictions );
	SaberProfileField( data, "saberColor1", "orange", restrictions );
	SaberProfileField( data, "saberColor8", "purple", restrictions );
	SaberProfileField( data, "saberLength", "0", restrictions );
	SaberProfileField( data, "saberRadius2", "-1", restrictions );
	SaberProfileField( data, "forceRestrict", "FP_PUSH", restrictions );
	SaberProfileField( data, "forceRestrict", "FP_PULL", restrictions );
	SaberProfileField( data, "boltToWrist", "1", restrictions );
	SaberProfileField( data, "saberStyleLearned", "FAST", restrictions );
	SaberProfileField( data, "saberStyleLearned", "strong", restrictions );
	SaberProfileField( data, "saberStyleForbidden", "staff", restrictions );
	Check( data.GetInt( "stylesLearned" ) == 10 && data.GetInt( "stylesForbidden" ) == 128, "repeated hilt styles" );
	SaberProfileField( data, "saberStyle", "staff", restrictions );
	SaberProfileField( data, "saberStyleLearned", "medium", restrictions );
	SaberProfileField( data, "singleBladeStyle", "medium", restrictions );
	Check( data.GetInt( "stylesLearned" ) == 132 && data.GetInt( "stylesForbidden" ) == 126 &&
			   !strcmp( data.GetString( "singleBladeStyle" ), "medium" ),
		   "exclusive hilt resets both masks in order" );
	SaberBladeLimits( data, true );
	Check( data.GetFloat( "saberLength" ) == 0, "empty hilt became visible" );
	SaberBladeLimits( data, false );
	Check( !data.FindKey( "saberColor2" ) && !data.FindKey( "saberColor1" ) &&
			   !strcmp( data.GetString( "saberColor" ), "green" ) &&
			   !strcmp( data.GetString( "saberColor8" ), "purple" ) && data.GetFloat( "saberLength" ) == 4 &&
			   data.GetFloat( "saberRadius2" ) == 0.25f,
		   "Academy blade override order and limits" );
	Check( !strcmp( data.GetString( "forceRestrict" ), "FP_PUSH" ) &&
			   !strcmp( data.GetString( "forceRestrict2" ), "FP_PULL" ) && data.GetBool( "boltToWrist" ),
		   "Academy hilt restrictions" );
}

void TestWeaponDamageDefaults( ) {
	idDict fields;
	Check( !ApplyWeaponDamageDefaults( "wp_concussion", false, fields ) &&
			   !ApplyWeaponDamageDefaults( "wp_unknown", true, fields ) && !fields.GetNumKeyVals( ),
		   "unknown or cross-title weapon acquired damage fields" );
	fields.Set( "Damage", "0" );
	fields.Set( "altDamage", "-2" );
	fields.Set( "splashRadius", "6.25" );
	Check( ApplyWeaponDamageDefaults( "WP_CONCUSSION", true, fields ) && fields.GetNumKeyVals( ) == 6 &&
			   fields.GetInt( "damage", "-1" ) == 0 && fields.GetInt( "altdamage" ) == -2 &&
			   fields.GetFloat( "splashradius" ) == 6.25f && fields.GetInt( "splashdamage" ) == 50 &&
			   fields.GetInt( "altsplashdamage", "-1" ) == 0 && fields.GetFloat( "altsplashradius", "-1" ) == 0,
		   "campaign damage fields lost independent overrides" );
	fields.Clear( );
	fields.Set( "splashdamage", "0" );
	fields.Set( "altsplashdamage", "-1" );
	fields.Set( "altsplashradius", "0.5" );
	Check( ApplyWeaponDamageDefaults( "wp_det_pack", false, fields ) && fields.GetInt( "damage" ) == 100 &&
			   fields.GetInt( "altdamage" ) == 100 && fields.GetInt( "splashdamage", "-1" ) == 0 &&
			   fields.GetFloat( "splashradius" ) == 200 && fields.GetInt( "altsplashdamage" ) == -1 &&
			   fields.GetFloat( "altsplashradius" ) == 0.5f,
		   "Outcast splash overrides changed another mode" );
}

void TestCampaignItemIndex( ) {
	campaignItemIndex_t records;
	idDict				fields;
	fields.Set( "classname", "weapon_pistol" );
	fields.Set( "type", "IT_WEAPON" );
	fields.Set( "tag", "WP_BRYAR_PISTOL" );
	records.Add( "itm_none", fields );
	records.Add( "itm_bryar_pistol_pickup", fields );
	fields.Set( "classname", "WEAPON_PISTOL" );
	records.Add( "itm_blaster_pistol_pickup", fields );
	fields.Set( "classname", "ammo_blaster" );
	fields.Set( "type", "IT_AMMO" );
	fields.Set( "tag", "AMMO_BLASTER" );
	records.Add( "itm_ammo_blaster_pickup", fields );
	fields.Set( "classname", "item_security_key" );
	fields.Set( "type", "IT_HOLDABLE" );
	fields.Set( "tag", "INV_SECURITY_KEY" );
	records.Add( "itm_security_key_pickup", fields );
	// Academy's bacta and medpak share a health tag, but have distinct classes.
	fields.Set( "type", "IT_HEALTH" );
	fields.Set( "tag", "ITM_MEDPAK_PICKUP" );
	fields.Set( "classname", "item_medpak_instant" );
	records.Add( "itm_medpak_pickup", fields );
	fields.Set( "classname", "item_bacta" );
	records.Add( "itm_bacta_pickup", fields );
	idDict index;
	for ( int i = 0; i < 2; ++i ) {
		records.Build( i != 0, index );
		const char *first = i ? "itm_blaster_pistol_pickup" : "itm_bryar_pistol_pickup";
		Check( !idStr::Cmp( index.GetString( "class_weapon_pistol" ), first ) &&
				   !idStr::Cmp( index.GetString( "it_weapon_wp_bryar_pistol" ), first ),
			   "Campaign item lookup used file order or the reserved head" );
		Check( !idStr::Cmp( index.GetString( "IT_AMMO_AMMO_BLASTER" ), "itm_ammo_blaster_pickup" ) &&
				   !idStr::Cmp( index.GetString( "IT_HOLDABLE_INV_SECURITY_KEY" ), "itm_security_key_pickup" ) &&
				   !index.FindKey( "IT_WEAPON_AMMO_BLASTER" ),
			   "Campaign item tag categories collided" );
		Check( !idStr::Cmp( index.GetString( "IT_HEALTH_ITM_MEDPAK_PICKUP" ), "itm_bacta_pickup" ) &&
				   !idStr::Cmp( index.GetString( "class_item_medpak_instant" ), "itm_medpak_pickup" ),
			   "Duplicate item tag hid a separate class" );
	}
}

void TestClassSetDontFlee( ) {
	idDict args;
	args.Set( "npc_class", "StormTrooper" );
	jkx::ClassSetDontFleeJK3( args, false );
	Check( !args.FindKey( "no_flee" ), "Ordinary infantry acquired a flee restriction" );
	args.Set( "npc_class", "Seeker" );
	jkx::ClassSetDontFleeJK3( args, true );
	Check( !args.FindKey( "no_flee" ), "Player seeker reached the final class dispatch" );
	jkx::ClassSetDontFleeJK3( args, false );
	Check( args.GetBool( "no_flee" ), "Enemy seeker missed class defaults" );
	args.SetBool( "no_flee", false );
	jkx::ClassSetDontFleeJK3( args, false );
	Check( !args.GetBool( "no_flee" ), "Cleared flee restriction was reapplied" );
	const char *const classes[] = { "REBORN", "assassin_droid", "Jan", "shadowtrooper", "BOBAFETT" };
	for ( const char *npcClass : classes ) {
		args.Clear( );
		args.Set( "npc_class", npcClass );
		jkx::ClassSetDontFleeJK3( args, false );
		Check( args.GetBool( "no_flee" ), npcClass );
	}
	const char *const roles[] = { "boss_character", "subboss_character", "rosh_dark", "heal_rosh" };
	for ( const char *role : roles ) {
		args.Clear( );
		args.SetBool( role, true );
		jkx::ClassSetDontFleeJK3( args, false );
		Check( args.GetBool( "no_flee" ), role );
	}
	const char *const types[] = { "Rax", "cultist_destroyer", "rosh_dark", "DKothos", "VKothos" };
	for ( const char *type : types ) {
		args.Clear( );
		args.Set( "npc_type", type );
		jkx::ClassSetDontFleeJK3( args, false );
		Check( args.GetBool( "no_flee" ), type );
	}
}

void TestBotGroups( ) {
	static_assert( jkxBotPersonality::Handicap( 0.99f ) == 0 && jkxBotPersonality::Handicap( 1 ) == 50 &&
				   jkxBotPersonality::Handicap( 1.99f ) == 50 && jkxBotPersonality::Handicap( 2 ) == 70 &&
				   jkxBotPersonality::Handicap( 3 ) == 90 && jkxBotPersonality::Handicap( 4 ) == 0 );
	idDict outcast;
	BotRosterDefaults( outcast, false );
	Check( !strcmp( outcast.GetString( "model" ), "visor/default" ) && outcast.GetInt( "color2" ) == 5 &&
			   !outcast.FindKey( "saber1" ) && !strcmp( outcast.GetString( "personality" ), "botfiles/default.jkb" ),
		   "Outcast bot defaults" );
	idDict academy;
	academy.Set( "color1", "0" );
	academy.Set( "saber1", "" );
	BotRosterDefaults( academy, true );
	Check( !strcmp( academy.GetString( "model" ), "kyle/default" ) && academy.GetInt( "color1" ) == 0 &&
			   academy.GetInt( "color2" ) == 4 && !strcmp( academy.GetString( "saber1" ), "single_1" ) &&
			   !strcmp( academy.GetString( "saber2" ), "none" ),
		   "Academy bot defaults or explicit red" );
	const int  flags	= LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES | LEXFL_NOERRORS | LEXFL_NOWARNINGS |
						  LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS;
	static_assert( botRosterBytes == 8192 && botRosterLimit == 1024 );
	const char	   primary[] = "{ name Lando funname \"Cloud City\" personality /botfiles/Lando.jkb }\n"
							   "{ name @STOPHERE }\n";
	const char	   extra[]	 = "{ name \"Jedi Master\" model kyle/default }\n";
	idList<idDict> profiles;
	idDict		   ids;
	idLexer		   base( flags );
	idLexer		   addon( flags );
	Check( base.LoadMemory( primary, sizeof( primary ) - 1, "botfiles/custom.txt" ) &&
			   ReadBotRoster( base, false, profiles, ids ) && profiles.Num( ) == 1 &&
			   !strcmp( profiles[ 0 ].GetString( "funname" ), "Cloud City" ) &&
			   !strcmp( profiles[ 0 ].GetString( "personality" ), "/botfiles/Lando.jkb" ) &&
			   !profiles[ 0 ].FindKey( "saber1" ),
		   "Outcast custom primary roster and authored display name" );
	Check( addon.LoadMemory( extra, sizeof( extra ) - 1, "scripts/custom.bot" ) &&
			   ReadBotRoster( addon, true, profiles, ids ) && profiles.Num( ) == 2 &&
			   !strcmp( profiles[ 1 ].GetString( "name" ), "Jedi Master" ) &&
			   !strcmp( profiles[ 1 ].GetString( "id" ), "Jedi_Master" ) &&
			   !strcmp( profiles[ 1 ].GetString( "saber1" ), "single_1" ),
		   "Academy supplemental roster identity and defaults" );
	const char *const rejected[] = { "{ name jedi_master }", "{ name ../bad }", "{ name broken", "junk" };
	for ( const char *entry : rejected ) {
		idLexer malformed( flags );
		Check( malformed.LoadMemory( entry, int( strlen( entry ) ), "scripts/rejected.bot" ) &&
				   !ReadBotRoster( malformed, true, profiles, ids ) && profiles.Num( ) == 2,
			   "malformed or colliding custom profile accepted" );
	}
	const char source[] = "Other { GeneralBotInfo { reflex 900 } }\n"
						  "GeneralBotInfo {\n reflex 15\n reflex 30\n Extra { nested { reflex 60 } }\n}\n"
						  "GeneralBotInfo {\n reflex 120\n}\nEmotionalAttachment {\n Kyle 2\n}\n"
						  "BotWeaponWeights {\n WP_BLASTER 0\n bot_name impostor\n}\n"
						  "BEGIN_CHAT_GROUPS\nBeloved Killed\n{\n Miss %s\n}\nBelovedKilled\n{\n Duplicate\n}\n";
	idLexer	   lexer( flags );
	idStr	   fields;
	Check( lexer.LoadMemory( source, sizeof( source ) - 1, "personality" ) && ReadBotPersonality( lexer, fields ) &&
			   strstr( fields, "\"reflex\" \"15\"\n\"attachment_Kyle\" \"2\"\n\"WP_BLASTER\" \"0\"\n"
							   "\"chat_BelovedKilled_0\" \"Miss %s\"\n\"chat_BelovedKilled\" \"1\"\n" ) &&
			   !strstr( fields, "impostor" ) && !strstr( fields, "\"WP_BLASTER\" \"12\"" ) &&
			   !strstr( fields, "\"reflex\" \"100\"" ) && !strstr( fields, "\"reflex\" \"120\"" ) &&
			   strstr( fields, "\"WP_SABER\" \"10\"" ) && strstr( fields, "\"forceinfo\" \"5-1-000000000000000000\"" ),
		   "bot group precedence, attachment alias or chat line changed" );
	const char truncated[] = "GeneralBotInfo {\n reflex 10\n}\nExtra { Nested { }";
	idLexer	   invalid( flags );
	fields = "unchanged";
	Check( invalid.LoadMemory( truncated, sizeof( truncated ) - 1, "broken" ) &&
			   !ReadBotPersonality( invalid, fields ) && fields == "unchanged",
		   "truncated bot group published" );
}

void TestRavenLists( ) {
	const char source[] = "[\r\n gfx/effects/fire2// first\r\n \"gfx/a b\"\n gfx/a  b\n gfx/effects/fire2\n]\n"
						  "sound/mover/start.wav\n[\n]\n[\nfirst\nsecond\n";
	idLexer	   lexer( LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	idStr	   values[ 4 ];
	int		   count;
	Check( lexer.LoadMemory( source, sizeof( source ) - 1, "media" ) && ReadRavenValues( lexer, values, 4, count ) &&
			   count == 4 && values[ 0 ] == "gfx/effects/fire2" && values[ 1 ] == "gfx/a b" &&
			   values[ 2 ] == "gfx/a  b" && values[ 3 ] == values[ 0 ],
		   "list entries lost order, whitespace or repeats" );
	Check( ReadRavenValues( lexer, values, 4, count ) && count == 1 && values[ 0 ] == "sound/mover/start.wav",
		   "scalar media after list" );
	Check( ReadRavenValues( lexer, values, 4, count ) && count == 0, "empty list invented an entry" );
	Check( !ReadRavenValues( lexer, values, 4, count ) && count == 0, "accepted unterminated list" );
	lexer.Reset( );
	Check( !ReadRavenValues( lexer, values, 3, count ) && count == 0, "silently truncated media" );
}

void TestScoreProfiles( ) {
	const char source[] =
		"levelmusic { first { uses second uses missing } second { uses base } "
		"base { extra { nested { explore wrong } } explore Old explore Quiet action Fight boss local useboss donor } "
		"base { explore wrong action wrong } donor { boss Finale boss wrong } "
		"empty { explore placeholder action placeholder } cycle { uses firstcycle } firstcycle { uses cycle } "
		"missing { uses nowhere } unsafe { explore ../bad action ok } "
		"badboss { explore quiet action fight useboss first } malformed { explore a action } } "
		"musicfiles { quiet { unknown { exit { time0 9 } } entry { marker0 1 } entry { marker0 2 } "
		"exit { time0 4 nextfile cue } } }";
	idList<unsigned char> bytes;
	bytes.SetNum( sizeof( source ) );
	memcpy( bytes.Ptr( ), source, sizeof( source ) );
	scoreProfile_t profile;
	Check( HasScoreMap( bytes, "FIRST" ) && !HasScoreMap( bytes, "nowhere" ) &&
			   ReadScoreMap( bytes, "FIRST", profile ) && profile.folder == "base" && profile.tracks[ 0 ] == "quiet" &&
			   profile.tracks[ 1 ] == "fight" && profile.bossFolder == "donor" && profile.boss == "finale",
		   "score alias changed the main folder or borrowed more than the boss track" );
	scoreTrack_t track;
	Check( ReadScoreTrack( bytes, "quiet", track ) && track.entries.GetInt( "marker0" ) == 1000 &&
			   track.exits.Num( ) == 1 && track.exits[ 0 ].cue == "cue",
		   "music subgroup lookup" );
	Check( ScoreEntryOffset( 87664, 72489 ) == 72489 && ScoreEntryOffset( 72489, 72489 ) == 72489 &&
			   ScoreEntryOffset( 42585, 72489 ) == 42585 && ScoreEntryOffset( 0, 1 ) == 0,
		   "Bespin action entry must seek to the end of the loop without discarding other entry points" );
	Check( ScoreExitAllowed( 111250, 108355, 7 ) && ScoreExitAllowed( 115750, 108355, 5 ) &&
			   ScoreExitAllowed( 100, 101, 511 ) && !ScoreExitAllowed( 100, 101, 512 ) &&
			   !ScoreExitAllowed( -1, 101, 0 ) && !ScoreExitAllowed( 600001, 101, 0 ) && !ScoreExitAllowed( 100, 0, 0 ),
		   "Both titles keep late exit markers within the score format limits" );
	const char *invalid[] = { "empty", "cycle", "missing", "unsafe", "badboss", "malformed" };
	for ( const char *map : invalid ) {
		Check( HasScoreMap( bytes, map ) && !ReadScoreMap( bytes, map, profile ) && profile.folder == "base",
			   "invalid score profile accepted or partially published" );
	}
	bytes[ bytes.Num( ) - 2 ] = ' ';
	Check( !ReadScoreMap( bytes, "base", profile ), "truncated score sibling accepted" );
	bytes.SetNum( bytes.Num( ) - 1 );
	Check( !ReadScoreMap( bytes, "base", profile ), "unterminated score metadata" );

	const char lists[] = "levelmusic { first { uses [\nbase\nmissing\n]\n } "
						 "base { explore [\nQuiet\nwrong\n]\n action Fight } } "
						 "musicfiles { quiet { entry { marker0 [\n1.25\n2\n]\n } exit { time0 4 nextfile cue } } }";
	bytes.SetNum( sizeof( lists ) );
	memcpy( bytes.Ptr( ), lists, sizeof( lists ) );
	scoreTrack_t listed;
	Check( ReadScoreMap( bytes, "first", profile ) && profile.folder == "base" && profile.tracks[ 0 ] == "quiet" &&
			   profile.tracks[ 1 ] == "fight" && ReadScoreTrack( bytes, "quiet", listed ) &&
			   listed.entries.GetInt( "marker0" ) == 1250,
		   "score lists did not select the first alias, track and marker" );
	bytes[ strrchr( lists, ']' ) - lists ] = ' ';
	Check( !HasScoreMap( bytes, "first" ), "ignored unterminated list after valid score metadata" );
}

void ReadProfile( const char *path, idList<unsigned char> &bytes ) {
	FILE *file = fopen( path, "rb" );
	Check( file != NULL, path );
	bytes.SetNum( 65537 );
	const size_t length	  = fread( bytes.Ptr( ), 1, bytes.Num( ), file );
	const bool	 complete = !ferror( file ) && length && length <= 65536;
	fclose( file );
	Check( complete, path );
	bytes.SetNum( int( length ) + 1 );
	bytes[ int( length ) ] = 0;
}

void TestRetailScore( const char *path, bool academy ) {
	idList<unsigned char> bytes;
	ReadProfile( path, bytes );
	idLexer lexer;
	Check( OpenScoreMetadata( lexer, bytes ) && ReadScoreGroup( lexer, "levelmusic" ), "no levelmusic table" );
	int		profiles = 0;
	int		aliases	 = 0;
	int		bosses	 = 0;
	idToken level;
	while ( lexer.ReadToken( &level ) && level != "}" ) {
		Check( lexer.ExpectTokenString( "{" ) && lexer.SkipBracedSection( false ) && HasScoreMap( bytes, level ),
			   "invalid levelmusic record" );
		scoreProfile_t profile;
		if ( !academy && !level.Icmp( "yavin_temple" ) ) {
			Check( !ReadScoreMap( bytes, level, profile ), "placeholder tracks exported" );
			continue;
		}
		Check( ReadScoreMap( bytes, level, profile ), level.c_str( ) );
		++profiles;
		scoreTrack_t parsed[ 2 ];
		for ( int i = 0; i < 2; ++i ) {
			Check( ReadScoreTrack( bytes, profile.tracks[ i ], parsed[ i ] ), profile.tracks[ i ].c_str( ) );
			for ( int j = 0; j < parsed[ i ].exits.Num( ); ++j ) {
				const scoreExit_t &exit = parsed[ i ].exits[ j ];
				Check( exit.marker.IsEmpty( ) || ( i == 1 && parsed[ 0 ].entries.FindKey( exit.marker ) ),
					   exit.cue.c_str( ) );
			}
		}
		if ( profile.folder.Icmp( level ) ) {
			++aliases;
		}
		if ( !profile.boss.IsEmpty( ) ) {
			++bosses;
		}
		const idStr *tracks[] = { &profile.tracks[ 0 ], &profile.tracks[ 1 ], &profile.boss };
		for ( const idStr *track : tracks ) {
			if ( !track->IsEmpty( ) ) {
				idLexer music;
				Check( OpenScoreMetadata( music, bytes ) && ReadScoreGroup( music, "musicfiles" ) &&
						   ReadScoreGroup( music, *track ),
					   track->c_str( ) );
			}
		}
		if ( !academy && !level.Icmp( "doom_shields" ) ) {
			Check( profile.folder == "artus_detention" && profile.bossFolder == "bespin_platform" &&
					   profile.boss == "besplat_boss",
				   "Outcast nested useboss lookup" );
		}
		if ( academy && !level.Icmp( "t3_hevil" ) ) {
			Check( profile.folder == "t2_wedge" && profile.bossFolder == "t2_wedge" && profile.boss == "besplat_boss",
				   "Academy inherited boss folder" );
		}
	}
	Check( level == "}" && !lexer.HadError( ) && profiles == ( academy ? 24 : 26 ) && aliases == ( academy ? 9 : 11 ) &&
			   bosses == ( academy ? 4 : 5 ),
		   "retail profile coverage" );
	printf( "%s: %d profiles, %d aliases, %d bosses\n", academy ? "JK3SP" : "JK2SP", profiles, aliases, bosses );
}

constexpr int siegeEWeb = 1 << 10;

void TestSiegeProfiles( arena_t &scenario ) {
	const char assault[] = "Other { ClassInfo { name Wrong } } ClassInfo { Extra { name Wrong } name \"Heavy Gunner\" "
						   "weapons WP_BLASTER|WP_REPEATER maxhealth 125 maxarmor 100 startarmor 0 "
						   "holdables HI_EWEB|HI_YSALIMIRI|HI_SEEKER } description \"@GUNNER\"";
	const char demo[] =
		"ClassInfo { name Demo weapons WP_BLASTER_PISTOL|WP_ROCKET_LAUNCHER starthealth 90 maxarmor 45 speed 1.25 "
		"classflags CFL_SINGLE_ROCKET|CFL_EXTRA_AMMO|CFL_HEAVYMELEE|CFL_MORESABERDMG|CFL_FASTFORCEREGEN "
		"forcepowers FP_JUMP,1|FP_PUSH,2||FP_PULL,2|FP_GRIP,1|FP_LIGHTNING,1|FP_DRAIN,2 "
		"holdables \"HI_SHIELD | HI_MEDPAC\" }";
	const char all[]  = "ClassInfo { name All weapons WP_SABER forcepowers FP_ALL }";
	const char levels[]	   = "ClassInfo { name Levels weapons WP_SABER "
							 "forcepowers \"FP_JUMP,1 | FP_LEVITATION,2 | FP_DRAIN,-1 | FP_SEE,8 | FP_SABERTHROW\" }";
	const char scout[]	   = "ClassInfo { name Scout weapons WP_SABER|WP_CONCUSSION_RIFLE startarmor 30 }";
	const char			 offense[]	 = "name A FriendlyShader \"sprites/rebel_attack\" UI { Classes { class1 Wrong } } "
									   "Classes { class2 Demo class1 \"Heavy Gunner\" } Classes { class1 Wrong }";
	const char defense[]   = "name B Classes { class1 Scout class3 Demo }";
	const char duplicate[] = "name A Classes { class1 Demo class1 Scout }";
	const char overflow[]  = "name A Classes { class1 Demo class17 Scout }";
	siegeClass_t		 entry;
	idList<siegeClass_t> classes;
	const char duel[] = "ClassInfo { name Duel weapons WP_SABER saber1 single_5 saber2 single_5 sabercolor 0 "
						"model Jedi_HM skin Siege class_shader \"gfx/mp/c_icon_jedi_general\" class_shader ignored "
						"saber2color 5 saberstyle SS_DUAL saberstyle SS_FAST|SS_MEDIUM }";
	Check( ReadSiegeClass( duel, sizeof( duel ) - 1, entry ) && entry.playerClass == 3 && entry.saber1 == "single_5" &&
			   entry.forcedModel == "jedi_hm" && entry.forcedSkin == "siege" && entry.saber2 == "single_5" &&
			   entry.saberColor == 0 && entry.saber2Color == 5 && entry.saberStance == 64,
		   "Siege saber loadout lost a hilt, explicit red or first authored stance" );
	Check( ReadSiegeClass( all, sizeof( all ) - 1, entry ) && entry.playerClass == 0 &&
			   !strcmp( entry.forcePowers, "333333333333333333" ),
		   "Siege all powers" );
	Check( ReadSiegeClass( levels, sizeof( levels ) - 1, entry ) && !strcmp( entry.forcePowers, "020000000000005003" ),
		   "Siege Force aliases, level limits and default rank" );
	Check( ReadSiegeClass( demo, sizeof( demo ) - 1, entry ) && entry.name == "Demo" && entry.speed == 1.25f &&
			   entry.maxHealth == 100 && !strcmp( entry.forcePowers, "010220110000020000" ) &&
			   entry.weapons == ( ( 1 << 2 ) | ( 1 << 4 ) | ( 1 << 11 ) ) && entry.startHealth == 90 &&
			   entry.startArmor == 45 && entry.extraAmmo && entry.singleRocket && entry.heavyMelee &&
			   entry.moreSaberDamage && entry.fastForceRegen && entry.holdables == ( ( 1 << 2 ) | ( 1 << 3 ) ),
		   "Siege class flags and inherited starting armor" );
	classes.Append( entry );
	Check( ReadSiegeClass( assault, sizeof( assault ) - 1, entry ) && entry.maxHealth == 125 &&
			   !strcmp( entry.forcePowers, "000000000000000000" ) && entry.startHealth == 100 &&
			   entry.maxArmor == 100 && entry.startArmor == 0 && !entry.extraAmmo && !entry.singleRocket &&
			   !entry.heavyMelee && !entry.moreSaberDamage && !entry.fastForceRegen &&
			   entry.holdables == ( siegeEWeb | ( 1 << 1 ) ),
		   "Siege explicit zero armor or class-only holdable" );
	classes.Append( entry );
	siegeTeam_t			team;
	idList<siegeTeam_t> teams;
	Check( ReadSiegeTeam( offense, sizeof( offense ) - 1, team ) && team.name == "A" && team.count == 2 &&
			   team.friendlyShader == "sprites/rebel_attack" && team.classes[ 0 ] == "Heavy Gunner" &&
			   team.classes[ 1 ] == "Demo",
		   "Siege team class order" );
	teams.Append( team );
	Check( ReadSiegeTeam( defense, sizeof( defense ) - 1, team ) && team.count == 1 && team.classes[ 0 ] == "Scout",
		   "Siege team must stop at first missing class number" );
	teams.Append( team );
	Check( !ReadSiegeTeam( duplicate, sizeof( duplicate ) - 1, team ) &&
			   !ReadSiegeTeam( overflow, sizeof( overflow ) - 1, team ) &&
			   !ReadSiegeClass( "ClassInfo { name Empty }", 24, entry ) &&
			   !ReadSiegeClass( demo, sizeof( demo ) - 2, entry ),
		   "malformed Siege profile accepted" );
	arena_t incomplete = scenario;
	Check( !BindSiegeClasses( incomplete, teams, classes ) && !incomplete.sides[ 0 ].classCount,
		   "unresolved Siege class published a partial team" );
	Check( ReadSiegeClass( scout, sizeof( scout ) - 1, entry ) && entry.maxArmor == 30 && entry.weapons == ( 1 << 3 ) &&
			   entry.startArmor == 30 && !entry.holdables,
		   "Siege inherited armor cap" );
	classes.Append( entry );
	const siegeTeam_t duplicateTeam = teams[ 1 ];
	teams.Append( duplicateTeam );
	Check( !BindSiegeClasses( incomplete, teams, classes ), "ambiguous Siege team accepted" );
	teams.RemoveIndex( 2 );
	classes.Append( entry );
	Check( !BindSiegeClasses( incomplete, teams, classes ), "ambiguous Siege class accepted" );
	classes.RemoveIndex( 3 );
	Check(
		BindSiegeClasses( scenario, teams, classes ) && scenario.sides[ 0 ].classCount == 2 &&
			scenario.sides[ 0 ].friendlyShader == "sprites/rebel_attack" &&
			scenario.sides[ 1 ].friendlyShader.IsEmpty( ) && scenario.sides[ 0 ].classes[ 0 ].name == "Heavy Gunner" &&
			( scenario.sides[ 0 ].classes[ 0 ].holdables & siegeEWeb ) && scenario.sides[ 0 ].classes[ 1 ].index == 0 &&
			scenario.sides[ 0 ].classes[ 0 ].index == 1 && scenario.sides[ 0 ].classes[ 1 ].extraAmmo &&
			scenario.sides[ 1 ].classCount == 1 && scenario.sides[ 1 ].classes[ 0 ].name == "Scout",
		"Siege theme or ordered class binding" );
}

void TestRetailSiege( int argc, char **argv ) {
	idList<siegeClass_t>  classes;
	idList<siegeTeam_t>	  teams;
	idList<idStr>		  missions;
	idList<unsigned char> bytes;
	for ( int i = 2; i < argc; ++i ) {
		const char *extension = strrchr( argv[ i ], '.' );
		Check( extension != NULL, argv[ i ] );
		if ( !idStr::Icmp( extension, ".siege" ) ) {
			missions.Append( idStr( argv[ i ] ) );
			continue;
		}
		ReadProfile( argv[ i ], bytes );
		const char *text = reinterpret_cast<const char *>( bytes.Ptr( ) );
		if ( !idStr::Icmp( extension, ".scl" ) ) {
			siegeClass_t entry;
			Check( ReadSiegeClass( text, bytes.Num( ) - 1, entry ), argv[ i ] );
			classes.Append( entry );
		} else {
			siegeTeam_t team;
			Check( !idStr::Icmp( extension, ".team" ) && ReadSiegeTeam( text, bytes.Num( ) - 1, team ), argv[ i ] );
			teams.Append( team );
		}
	}
	Check( classes.Num( ) && teams.Num( ) && missions.Num( ),
		   "--siege-profiles requires .scl, .team and .siege inputs" );
	printf( "Siege classes=%d teams=%d maps=%d\n", classes.Num( ), teams.Num( ), missions.Num( ) );
	for ( int m = 0; m < missions.Num( ); ++m ) {
		const idStr &path = missions[ m ];
		arena_t		 arena;
		arena.siege = true;
		ReadProfile( path.c_str( ), bytes );
		Check( ReadSiege( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, arena ) &&
				   BindSiegeClasses( arena, teams, classes ),
			   path.c_str( ) );
		int extraAmmo = 0;
		int doubled		= 0;
		int unsupported = 0;
		int eweb	  = 0;
		for ( const siegeSide_t &side : arena.sides ) {
			Check( side.classCount > 0 && side.classCount <= 16, path.c_str( ) );
			for ( int i = 0; i < side.classCount; ++i ) {
				const siegeClass_t		 &profile = side.classes[ i ];
				const jkx::siegeWeapons_t kit =
					jkx::SiegeWeapons( profile.weapons, profile.extraAmmo, profile.singleRocket );
				Check( ( kit.mask & ( 1 << kit.slot ) ) != 0, profile.name.c_str( ) );
				if ( kit.unsupported ) {
					printf( "unsupported class=%s weapons=0x%x\n", profile.name.c_str( ), kit.unsupported );
					++unsupported;
				}
				doubled += kit.doubleAmmo ? 1 : 0;
				extraAmmo += profile.extraAmmo ? 1 : 0;
				eweb += ( side.classes[ i ].holdables & siegeEWeb ) != 0 ? 1 : 0;
			}
		}
		printf( "%s team1=%d team2=%d extra_ammo=%d eweb=%d doubled=%d unsupported=%d\n", path.c_str( ),
				arena.sides[ 0 ].classCount, arena.sides[ 1 ].classCount, extraAmmo, eweb, doubled, unsupported );
	}
}

void TestCampaignMessage( ) {
	idStr package;
	idStr reference;
	Check( CampaignMessageReference( "@LEVEL_FIRST_CONTACT", package, reference ) && package == "LEVEL" &&
			   reference == "FIRST_CONTACT",
		   "campaign message package and reference" );
	Check( !CampaignMessageReference( "literal", package, reference ), "literal looked up as a token" );
	Check( !CampaignMessageReference( "@../LEVEL_TEST", package, reference ) &&
			   !CampaignMessageReference( "@LEVEL_", package, reference ),
		   "invalid campaign reference" );
	idStr decl;
	Check( !CampaignMessageKey( decl, "bad key", "Title" ) && !CampaignMessageKey( decl, "", "" ) && decl.IsEmpty( ),
		   "invalid campaign data entered the declaration" );
	Check( CampaignMessageKey( decl, "", "Title" ) && CampaignMessageKey( decl, "french", "Le \"titre\" %22\n" ),
		   "campaign message keys" );
	Check( decl == "\"loading_name\" \"Title\"\n\"loading_name_french\" \"Le %22titre%22 %2522%0A\"\n",
		   "campaign declaration escaping" );
	Check( Session_CampaignLoadingName( "Le %22titre%22 %2522%0A" ) == "\"Le \"titre\" %22\n\"",
		   "quoted campaign title decodes once" );
	Check( Session_CampaignLoadingName( "A%09B%0DC\\D" ) == "\"A\tB\rC\\D\"", "campaign whitespace and backslash" );
	Check( Session_AcademyOpening( "JK3/Yavin1", false, false ) &&
			   !Session_AcademyOpening( "jk3/yavin1", false, true ) &&
			   !Session_AcademyOpening( "jk3/yavin1", true, false ) &&
			   !Session_AcademyOpening( "jk3/yavin1b", false, false ) &&
			   !Session_AcademyOpening( "jk2/yavin1", false, false ),
		   "Academy opening card lifetime" );
	Check( Session_ReadableSize( 1024 ) == "1024 B" && Session_ReadableSize( 1610612736 ) == "1.50 GB" &&
			   Session_TransferSeconds( 4096, 0, 4096 ) == -1 && Session_TransferSeconds( 4096, 8192, 0 ) == -1 &&
			   Session_TransferSeconds( 4096, 8192, 4096 ) == 1 && Session_TransferSeconds( 4096, 512, 1 ) == 0 &&
			   Session_TransferSeconds( 1073741824, 2147483647, 1 ) == 1073741312 &&
			   Session_TransferProgress( 4095, 8192, 1000 ) == "3 KB / 8 KB" &&
			   Session_TransferProgress( 4096, 8192, 999 ) == "4 KB / 8 KB" &&
			   Session_TransferProgress( 4096, 8192, 1000 ) == "4 KB / 8 KB (4 KB/s - 00:00:01)" &&
			   Session_TransferProgress( 4096, 0, 1000 ) == "4 KB (4 KB/s)",
		   "arena transfer threshold, size, rate and ETA" );
	Check( Session_AcademyLoading( "jk3", "custom" ) && Session_AcademyLoading( "", "jk3/yavin1b" ) &&
			   !Session_AcademyLoading( "jk2", "jk3/custom" ) && !Session_AcademyLoading( "", "mp/other" ),
		   "Academy loading declaration overrides artwork bank" );
	Check( Session_ArenaLoadMode( "DM", false, false, false, 0 ) == 90069603 &&
			   Session_ArenaLoadMode( "Team DM", true, true, false, 0 ) == 91209609 &&
			   Session_ArenaLoadMode( "Duel", true, false, true, 0 ) == 91209607 &&
			   Session_ArenaLoadMode( "Team DM", false, true, false, 0 ) == 90069607 &&
			   Session_ArenaLoadMode( "CTF", true, false, false, 0 ) == 91209610 &&
			   !Session_ArenaLoadMode( "other", true, false, false, 0 ),
		   "retail loading mode labels" );
	Check( Session_ArenaRule( "DM", false, false ) == 90000598 && Session_ArenaRule( "CTF", true, false ) == 91205180 &&
			   !Session_ArenaRule( "Tourney", true, true ),
		   "load rules respect title and special modes" );
	Check( Session_OutcastLoading( "jk2", "custom", false ) && Session_OutcastLoading( "", "jk2/pit", false ) &&
			   !Session_OutcastLoading( "jk3", "jk2/pit", false ) &&
			   !Session_OutcastLoading( "", "jk3/yavin1", false ) &&
			   !Session_OutcastLoading( "jk2", "jk2/ffa_raven", true ) && !Session_OutcastLoading( "", "other", false ),
		   "Outcast SP dispatch honors explicit declarations before the requested map bank" );
	Check( !idStr::Icmp( Session_OutcastLevelshot( "bespin_undercity" ), "kejim_post" ) &&
			   !idStr::Icmp( Session_OutcastLevelshot( "pit" ), "pit" ) &&
			   Session_OutcastOpening( "kejim_post", false ) && !Session_OutcastOpening( "kejim_post", true ) &&
			   !Session_OutcastOpening( "bespin_undercity", false ),
		   "A reused Kejim shot does not select its opening, and full restores skip the opening" );
	Check( Session_UseSavePreview( "jk2", false, true ) && !Session_UseSavePreview( "jk2", false, false ) &&
			   !Session_UseSavePreview( "jk3", false, true ) && !Session_UseSavePreview( "", false, true ) &&
			   !Session_UseSavePreview( "jk2", true, true ),
		   "only an Outcast campaign restore takes the saved picture" );
	Check(
		Session_ArenaMapChange( "jk3", true, false, 1, 2 ) && Session_ArenaMapChange( "jk2", true, false, 1, 2 ) &&
			!Session_ArenaMapChange( "", true, false, 1, 2 ) && !Session_ArenaMapChange( "jk3", false, false, 1, 2 ) &&
			!Session_ArenaMapChange( "jk3", true, true, 1, 2 ) && !Session_ArenaMapChange( "jk3", true, false, 2, 2 ),
		"Arena map notice excludes initial and duplicate game init" );
}

void TestArena( ) {
	const char info[] =
		"{ map other type duel }\n{ map \"ffa_test\" longname \"A: B\" type \"ffa jedimaster duel team\" }";
	arena_t arena;
	const char cases[] = "{ map a longname A } { map b longname B type ffa } { map c longname C type powerduel } "
						 "{ map d longname D type team } { map e longname E type ctf }";
	for ( bool academy : { false, true } ) {
		arena_t missing;
		arena_t free;
		arena_t duel;
		arena_t teams;
		arena_t flag;
		Check( ReadArena( cases, sizeof( cases ) - 1, "a", academy, missing ) && missing.deathmatch && !missing.team,
			   "untyped arena admits FFA only" );
		Check( ReadArena( cases, sizeof( cases ) - 1, "b", academy, free ) && free.deathmatch && free.team,
			   "explicit FFA admits Team FFA" );
		Check( ReadArena( cases, sizeof( cases ) - 1, "c", academy, duel ) && duel.duel && !duel.deathmatch,
			   "powerduel includes duel" );
		Check( ReadArena( cases, sizeof( cases ) - 1, "d", academy, teams ) && teams.team == academy,
			   "OpenJK team-only extension" );
		Check( ReadArena( cases, sizeof( cases ) - 1, "e", academy, flag ) && flag.ctf && flag.Playable( ),
			   "CTF belongs to both multiplayer rotations" );
		arena_t	   special;
		const char modes[] = "{ map old longname Old type \"holocron jedimaster\" }";
		Check( ReadArena( modes, sizeof( modes ) - 1, "old", academy, special ) && special.Playable( ) &&
				   special.holocron && special.jediMaster && !special.deathmatch && !free.holocron && !free.jediMaster,
			   "FFA and the two special rulesets have independent map flags" );
		arenaRelic_t relic;
		Check( ArenaRelic( academy, true, 0, 0, 0, "jedimaster", relic ) && relic.power == -1 &&
				   !idStr::Cmp( relic.pose, academy ? "sab_kyle_model" : "saber_hilt_model" ) &&
				   idStr::CheckExtension( relic.model, ".md5mesh" ),
			   "both Jedi Master pickups use their native hilt pose" );
		Check( ArenaRelic( academy, false, -1, 0, 0, NULL, relic ) && relic.power == 0 &&
				   !idStr::Cmp( relic.model, "models/map_objects/mp/lt_heal.md3" ) && !relic.pose &&
				   ArenaRelic( academy, false, 18, 0, 0, "holocron", relic ) && relic.power == 17 &&
				   !idStr::Cmp( relic.model, "models/map_objects/mp/saber_throw.md3" ),
			   "Holocron count clamps into the MP power model table" );
		Check( !ArenaRelic( academy, true, 0, 1, 0, NULL, relic ) &&
				   !ArenaRelic( academy, false, 0, 0, 1, NULL, relic ) &&
				   !ArenaRelic( academy, true, 0, 0, 0, "ffa holocron", relic ) &&
				   !ArenaRelic( academy, false, 0, 0, 0, "", relic ),
			   "special pickups honor the non-team and exact ruleset exclusions" );
	}
	const arenaPickup_t forceCell	= ArenaEnergyCell( true );
	const arenaPickup_t blasterCell = ArenaEnergyCell( false );
	Check( !idStr::Cmp( forceCell.name, "ammo_force" ) && !idStr::Cmp( blasterCell.name, "ammo_blaster" ) &&
			   !idStr::Cmp( forceCell.model, "models/items/energy_cell.md3" ) &&
			   !idStr::Cmp( forceCell.model, blasterCell.model ) && forceCell.respawn == 40 &&
			   blasterCell.respawn == 40 && !forceCell.academyOnly && !blasterCell.academyOnly,
		   "arena energy cells keep separate ammo pools and the shared pickup model" );
	const char first[] = "{ map first type team }";
	Check( ReadArena( first, sizeof( first ) - 1, "ffa_test", false, arena ) && arena.arenaOrder == -1,
		   "unmatched master list" );
	Check( ReadArena( info, sizeof( info ) - 1, "ffa_test", false, arena ) && arena.longName == "A: B" &&
			   arena.deathmatch && arena.duel && arena.team && arena.arenaOrder == 2,
		   "arena metadata" );
	Check( arena.MapNames( ) == "\"name\" \"A: B\"\n", "absent world message keeps the arena name" );
	arena.loadingName = "BSP Title";
	Check( arena.MapNames( ) == "\"name\" \"A: B\"\n\"loading_name\" \"BSP Title\"\n",
		   "loading title must not replace the browser name" );
	Check( !ReadArena( info, sizeof( info ) - 1, "ffa_test", false, arena ), "duplicate arena accepted" );
	const char siege[] = "{ map \"mp/test\" longname \"Valley\" type \"siege\" }";
	arena_t	   scenario;
	Check( ReadArena( siege, sizeof( siege ) - 1, "mp/test", true, scenario ) && scenario.siege && !scenario.ctf &&
			   !scenario.team && !scenario.deathmatch && !scenario.duel,
		   "Siege mode registration" );
	const char mission[] =
		"Unknown { Nested { Teams { team1 Wrong } } } preround_state 1 roundbegin_target droidhead "
		"@Attack { UseTeam \"A\" briefing @SIEGE_TEST attackers 1 Timed 1800 RequiredObjectives 6 Objective1 { final "
		"-1 target \"start\" "
		"message_team1 \"@SIEGE_3_KOR_DS_LOST\" sound_team2 \"sound/chars/protocol/misc/siege6.mp3\" } "
		"Objective1 { target wrong } Display { Objective6 { final 0 } } "
		"Objective6 { final 1 } roundover_target end }\n"
		"Teams { team1 @Attack team2 @Defense } Teams { team1 Wrong } @Attack { UseTeam Wrong }\n"
		"@Defense { UseTeam B Objective1 { extra { final 1 } final 0 } }";
	Check( ReadSiege( mission, sizeof( mission ) - 1, scenario ) && scenario.sides[ 0 ].hasBriefing &&
			   !scenario.sides[ 1 ].hasBriefing && scenario.sides[ 0 ].theme == "A" &&
			   scenario.sides[ 0 ].timed == 1800 && scenario.sides[ 0 ].required == 6 &&
			   scenario.sides[ 0 ].attackers == 1 && scenario.sides[ 0 ].objectives[ 0 ].final == -1 &&
			   scenario.sides[ 0 ].objectives[ 0 ].target == "start" &&
			   scenario.sides[ 0 ].objectives[ 5 ].final == 1 && scenario.sides[ 0 ].roundTarget == "end" &&
			   scenario.sides[ 1 ].theme == "B" && scenario.sides[ 1 ].objectives[ 0 ].final == 0,
		   "Siege objective groups" );
	Check( scenario.mapGraphic == "gfx/mplevels/siege1_hoth", "Siege default map image" );
	const idStr custom = idStr( "mapgraphic \"gfx/mplevels/demo\" " ) + mission;
	const idStr empty  = idStr( "mapgraphic \"\" " ) + mission;
	Check( ReadSiege( custom.c_str( ), custom.Length( ), scenario ) && scenario.mapGraphic == "gfx/mplevels/demo" &&
			   ReadSiege( empty.c_str( ), empty.Length( ), scenario ) && scenario.mapGraphic.IsEmpty( ),
		   "Siege explicit empty map image clears the previous selection" );
	Check( scenario.preroundState == 1 && scenario.roundBeginTarget == "droidhead" &&
			   scenario.sides[ 0 ].objectives[ 0 ].message[ 0 ] == "#str_91150081" &&
			   scenario.sides[ 0 ].objectives[ 0 ].sound[ 1 ] == "sound/chars/protocol/misc/siege6.mp3",
		   "Siege start and recipient-specific objective cues" );
	const char sagaListing[] = "{ map old longname Old type saga }";
	const char sagaText[] =
		"Rebel { lostround \"Mission failed.\" } Imperial { RequiredObjectives 2 attackers 1 "
		"wonround \"Well done!\" roundover_sound_wewon \"sound/win.wav\" "
		"Objective1 { target open final -1 message_rebel \"Defend the gate\" sound_imperial \"sound/go.wav\" } "
		"Objective3 { final 1 } }";
	arena_t saga;
	arena_t unsupported;
	Check( ReadArena( sagaListing, sizeof( sagaListing ) - 1, "old", false, saga ) && saga.saga && saga.Playable( ) &&
			   !saga.siege && ReadArena( sagaListing, sizeof( sagaListing ) - 1, "old", true, unsupported ) &&
			   !unsupported.saga && !unsupported.Playable( ) &&
			   !ReadSaga( sagaText, sizeof( sagaText ) - 1, unsupported ),
		   "Saga is an Outcast multiplayer mode" );
	Check( ReadSaga( sagaText, sizeof( sagaText ) - 1, saga ) && saga.sides[ 0 ].required == 2 &&
			   saga.sides[ 0 ].attackers == 1 && saga.sides[ 0 ].objectives[ 0 ].target == "open" &&
			   saga.sides[ 0 ].objectives[ 0 ].final == -1 && saga.sides[ 0 ].objectives[ 2 ].final == 1 &&
			   saga.sides[ 1 ].roundMessage[ 1 ] == "Mission failed." &&
			   saga.sides[ 0 ].roundMessage[ 0 ] == "Well done!" &&
			   saga.sides[ 0 ].roundSound[ 0 ] == "sound/win.wav" &&
			   saga.sides[ 0 ].objectives[ 0 ].message[ 1 ] == "Defend the gate" &&
			   saga.sides[ 0 ].objectives[ 0 ].sound[ 0 ] == "sound/go.wav",
		   "Saga uses Imperial then Rebel regardless of file order and accepts sparse objectives" );
	Check( !ReadSaga( sagaText, sizeof( sagaText ) - 2, saga ) && !ReadSaga( sagaText, 8192, saga ),
		   "Saga rejects an unterminated group or a full-size input buffer" );
	const char sagaKeys[] =
		"imperial { wonround \"wrong side\" } Imperial { RequiredObjectives 3 RequiredObjectives 1 "
		"WonRound \"wrong case\" wonround \"Victory\" Objective01 { final 1 } "
		"Objective1 { message_imperial \"First\" message_imperial \"Second\" sound_rebel \"sound/lose.wav\" } "
		"wonround \"Late\" Objective2 { message_imperial \"Next\" } }";
	Check( ReadSaga( sagaKeys, sizeof( sagaKeys ) - 1, saga ) && saga.sides[ 0 ].required == 3 &&
			   saga.sides[ 0 ].roundMessage[ 0 ] == "Victory" && !saga.sides[ 1 ].present &&
			   saga.sides[ 0 ].objectives[ 0 ].message[ 0 ] == "First" &&
			   saga.sides[ 0 ].objectives[ 0 ].sound[ 1 ] == "sound/lose.wav" &&
			   saga.sides[ 0 ].objectives[ 1 ].message[ 0 ] == "Next",
		   "Saga resolves first exact paired key per team and numbered objective" );
	const char unquoted[] = "Rebel { lostround MissingQuotes }";
	Check( !ReadSaga( unquoted, sizeof( unquoted ) - 1, saga ), "Saga display text must be quoted" );
	TestSiegeProfiles( scenario );
	Check( !ReadSiege( mission, sizeof( mission ) - 2, scenario ) &&
			   !ReadSiege( mission, sizeof( mission ) - 1, arena ),
		   "truncated or non-Siege definition" );
	const char ctf[] = "{ map \"mp/ctf1\" longname \"Drop Zone\" type \"ctf cty\" }";
	arena_t	   flags;
	Check( ReadArena( ctf, sizeof( ctf ) - 1, "mp/ctf1", true, flags ) && flags.ctf && !flags.team &&
			   !flags.deathmatch && !arena.ctf && !flags.cty,
		   "CTF mode registration" );
	const char capture[] = "{ map \"ctf_test\" longname \"Test\" type \"ctf cty\" }";
	arena_t	   outcastFlags;
	Check( ReadArena( capture, sizeof( capture ) - 1, "ctf_test", false, outcastFlags ) && outcastFlags.ctf &&
			   outcastFlags.cty,
		   "Outcast capture modes" );
	const char route[] = "levelflags 3\r\n0 0 0.000000 (10 -12 24.125) { 2-1 1-0 } 49.875000\r\n"
						 "1 16384 0 (60 -12 24.125) { } 10\r\n2 65536 8 (70 -12 24.125) { 0 } 0\r\n";
	Check( ReadBotRoute( route, sizeof( route ) - 1, arena ) && arena.levelFlags == 3 && arena.pointCount == 3 &&
			   arena.entities.Find( "\"target\" \"wp_1\"\n\"target1\" \"wp_2\"\n\"forceJump1\" \"999\"" ) >= 0 &&
			   arena.entities.Find( "\"forceJump2\" \"999\"" ) >= 0 &&
			   arena.entities.Find(
				   "\"sourceOrigin\" \"10 -12 24.125\"\n\"sourceTarget\" \"wp_1\"\n\"disttonext\" \"49.875000\"" ) >=
				   0 &&
			   arena.entities.Find( "\"target\" \"wp_3\"" ) < 0 &&
			   arena.entities.Find( "\"origin\" \"10 -12 24.125\"" ) >= 0 &&
			   arena.entities.Find( "\"flags\" \"65536\"\n\"weight\" \"8\"" ) >= 0,
		   "route links or coordinates changed" );
	const char *invalid[] = { "", "0 0 0 (0 0 0) { 1 } 0", "1 0 0 (0 0 0) { } 0", "0 0 0 (1 2 3) { 0- } 0",
							  "0 0 0 (1 2 3) { 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 } 0" };
	for ( const char *bad : invalid ) {
		arena_t rejected;
		Check( !ReadBotRoute( bad, int( strlen( bad ) ), rejected ) && rejected.entities.IsEmpty( ),
			   "invalid trail accepted" );
	}
}

void TestRavenSkin( ) {
	const char skin[] = "// authored skin\r\n BODY , models/body_red.tga // variant\r\nbody,*off\ncap,[nomaterial]";
	idList<ravenSkinEntry_t> entries;
	Check( ReadRavenSkin( reinterpret_cast<const unsigned char *>( skin ), sizeof( skin ) - 1, entries ) &&
			   entries.Num( ) == 3 && strcmp( entries[ 0 ].surface, "BODY" ) == 0 &&
			   strcmp( entries[ 0 ].shader, "models/body_red.tga" ) == 0 &&
			   strcmp( entries[ 1 ].shader, "*off" ) == 0 && strcmp( entries[ 2 ].shader, "[nomaterial]" ) == 0,
		   "Raven skin lost a path or an authored surface override" );
	const char malformed[] = "head,models/head\nbody,models/body stray";
	Check( !ReadRavenSkin( reinterpret_cast<const unsigned char *>( malformed ), sizeof( malformed ) - 1, entries ) &&
			   entries.Num( ) == 0,
		   "Malformed skin left a partially populated output" );
	const char embeddedNull[] = "body,models/body\0red";
	Check(
		!ReadRavenSkin( reinterpret_cast<const unsigned char *>( embeddedNull ), sizeof( embeddedNull ) - 1, entries ),
		"Raven skin accepted an embedded NUL" );
}

void TestRavenClip( ) {
	Check( jkx::BindLibraryTiming( 1, "idle", "idle", -1 ) && jkx::BindLibraryTiming( 1, "run", "run", 0 ) &&
			   jkx::BindLibraryTiming( 1, "run", "run", 4 ) && !jkx::BindLibraryTiming( 1, "run", "run", -2 ) &&
			   !jkx::BindLibraryTiming( 1, "replacement", "idle", -1 ) && !jkx::BindLibraryTiming( 2, "run", "run", 0 ),
		   "Explicit clips must retain library timing without changing replacements or synced blends" );
	Check( jkx::ValidLibraryRange( 10, 12, 4, -40 ) && !jkx::ValidLibraryRange( 10, 12, 13, 30 ) &&
			   !jkx::ValidLibraryRange( 10, 12, -2, 30 ) && !jkx::ValidLibraryRange( 0, 0, 0, 30 ) &&
			   !jkx::ValidLibraryRange( 2147483640, 12, 0, 30 ) && !jkx::ValidLibraryRange( 0, 12, 0, 1001 ) &&
			   !jkx::ValidLibraryRange( 0, 2147484, 0, -1 ) && !jkx::ValidLibraryRange( 0, 12, 0, 0 ) &&
			   jkx::MatchesLibraryClip( 12, -40, 12, 40 ) && !jkx::MatchesLibraryClip( 12, 40, 11, 40 ) &&
			   !jkx::MatchesLibraryClip( 12, 40, 12, 20 ),
		   "Animation declarations must match the converted span and absolute playback rate" );
	Check( jkx::NominalLibraryLength( 12, 30 ) == 408 && jkx::NominalLibraryLength( 12, -30 ) == 408 &&
			   jkx::NominalLibraryLength( 1, 60 ) == 17 && !jkx::NominalLibraryLength( 0, 60 ) &&
			   !jkx::NominalLibraryLength( 1, 0 ) && !jkx::NominalLibraryLength( 2147484, 1 ),
		   "Nominal animation queries count every interval and reject empty or overflowing clips" );
	Check( jkx::NominalLibraryLength( 37, 20 ) == 1850 && jkx::NominalLibraryLength( 21, 30 ) == 714 &&
			   jkx::NominalLibraryLength( 16, 20 ) == 800 && jkx::NominalLibraryLength( 15, 20 ) == 750,
		   "Wall run, dismount, stop and backflip queries use the nominal clip span" );

	struct sample_t {
		int	  cycleCount;
		int	  frame1;
		int	  frame2;
		float frontlerp;
		float backlerp;
	};

	sample_t sample;
	// Drive the converted clip clock across two holds, a long catch-up and
	// a loop. Cue IDs here are source offsets, not playback indices.
	for ( bool reverseClip : { false, true } ) {
		for ( bool outcast : { false, true } ) {
			const int  times[]			= { 0, 0, 0, 100, 650, 750, 800, 816, 832, 900 };
			const int  forward[]		= { 0, 2, 13, 15, 0, 2 };
			const int  backward[]		= { 15, 13, 2, 0, 15, 13 };
			const int *expected			= reverseClip ? backward : forward;
			int		   cueByFrame[ 16 ] = { };
			for ( int source : { 0, 2, 7, 13, 15 } ) {
				cueByFrame[ reverseClip ? 15 - source : source ] = source + 1;
			}
			int count	  = 0;
			int priorTime = -1;
			for ( int elapsed : times ) {
				jkx::SampleLibraryAnim( priorTime, 16, 20, 0, -1, sample );
				const int previous = priorTime <= 0 ? -1 : sample.frame1;
				jkx::SampleLibraryAnim( elapsed, 16, 20, 0, -1, sample );
				const int				  current = sample.frame1;
				jkx::outcastFrameSounds_t sounds;
				for ( int key = previous; key != current; ) {
					key = ( key + 1 ) % 16;
					if ( key == 0 && jkx::RepeatedNpcStart( priorTime < 0 ? 0 : 1, 0, priorTime ) ) {
						continue;
					}
					if ( !cueByFrame[ key ] ) {
						continue;
					}
					if ( outcast ? sounds.Contact( previous, current, key, true, true )
								 : jkx::AnimationCueFrame( previous, current, key, true ) ) {
						Check( count < 6 && cueByFrame[ key ] - 1 == expected[ count ],
							   "Crossed cue IDs must preserve the direction of the converted Raven range" );
						++count;
					}
				}
				priorTime = elapsed;
			}
			Check( count == 6, "Stall, reverse or wrap lost an authored cue or duplicated a held frame" );
		}
	}
	jkx::outcastFrameSounds_t contacts;
	Check( !contacts.Contact( 2, 13, 7, true, true ) && !contacts.Contact( 2, 13, 12, true, false ) &&
			   contacts.Contact( 2, 13, 13, true, false ) && !contacts.Match( false, 13, 13, true ) &&
			   contacts.Match( true, 13, 13, true ),
		   "Outcast contacts obey reliable recovery and consume only the lower-body sound slot" );
	Check( !jkx::RepeatedNpcStart( 99, 100, 0 ) && !jkx::RepeatedNpcStart( 100, 100, 0 ) &&
			   jkx::RepeatedNpcStart( 116, 100, 0 ) && !jkx::RepeatedNpcStart( 200, 100, 1 ) &&
			   !jkx::RepeatedNpcStart( 1100, 100, 1000 ),
		   "A slow NPC replayed its opening cue or lost the next legitimate gait cycle" );
	Check( jkx::AnimationCueFrame( 1, 10, 4, false ) && jkx::AnimationCueFrame( 1, 10, 7, false ) &&
			   !jkx::AnimationCueFrame( 1, 10, 5, false ) && !jkx::AnimationCueFrame( 1, 10, 6, false ) &&
			   jkx::AnimationCueFrame( 12, 3, 15, true ) && !jkx::AnimationCueFrame( 12, 3, 16, true ) &&
			   !jkx::AnimationCueFrame( 12, 3, 2, true ) && jkx::AnimationCueFrame( 12, 3, 3, true ) &&
			   !jkx::AnimationCueFrame( 12, 3, 13, false ) && !jkx::AnimationCueFrame( 3, 2, 4, true ) &&
			   jkx::AnimationCueFrame( -1, 10, 0, false ),
		   "Imported frame cues recover within three frames and only on the outgoing tail of a loop" );
	// _humanoid_t1_sour BOTH_CIN_13 uses LOWEREVENTS, even for
	// weapon flashes. Advance both synchronized copies and hold each key.
	const int fireKeys[]		= { 189, 220, 240 };
	int		  pulses			= 0;
	int		  previousFireFrame = 188;
	for ( int current : { 189, 189, 217, 221, 239, 240, 240 } ) {
		for ( bool torso : { false, true } ) {
			const jkx::frameCommandOwner_t owner = jkx::FrameCommandOwner( torso, true, torso, !torso );
			for ( int key : fireKeys ) {
				if ( previousFireFrame < key && key <= current && owner.Accepts( false, true ) &&
					 jkx::AnimationCueFrame( previousFireFrame, current, key, false ) ) {
					++pulses;
				}
			}
		}
		previousFireFrame = current;
	}
	Check( pulses == 3, "Academy cinematic muzzle cues fire once per authored lower-body frame" );
	Check( jkx::CreatureEffectAxis( false, true, true, false ) == 2 &&
			   jkx::CreatureEffectAxis( true, true, true, false ) == 1 &&
			   jkx::CreatureEffectAxis( true, false, true, false ) == -1 &&
			   jkx::CreatureEffectAxis( true, true, false, false ) == -1 &&
			   jkx::CreatureEffectAxis( false, true, true, true ) == -1,
		   "Unbolted Academy creature effects must use SP up or MP world Y on a single visible client update" );
	// Either the torso or the legs can be the source of a full-body sync.
	// The disabled copy must only contribute its own part's sound.
	for ( bool fromLegs : { false, true } ) {
		const jkx::frameCommandOwner_t upper = jkx::FrameCommandOwner( !fromLegs, true, true, false );
		const jkx::frameCommandOwner_t lower = jkx::FrameCommandOwner( fromLegs, true, false, true );
		Check( upper.Accepts( true, false ) && !upper.Accepts( false, true ) && lower.Accepts( false, true ) &&
				   !lower.Accepts( true, false ) && upper.Accepts( false, false ) != lower.Accepts( false, false ),
			   "Synchronized body commands lost a part cue or duplicated a normal event" );
	}
	// A synchronized lower channel may have ordinary commands disabled.
	// A torso-only copy, replay and both kinds of fade-out own no step.
	Check( jkx::LowerFrameSteps( true, true, false, true ) && jkx::LowerFrameSteps( false, true, false, true ) &&
			   jkx::LowerFrameSteps( true, false, true, false ) && jkx::LowerFrameSteps( true, true, true, false ) &&
			   !jkx::LowerFrameSteps( false, false, false, true ) &&
			   !jkx::LowerFrameSteps( true, false, false, true ) && !jkx::LowerFrameSteps( true, true, false, false ),
		   "Academy NPC contacts need lower-channel ownership alongside players, without changing Outcast NPCs" );
	const jkx::frameCommandOwner_t legs	 = jkx::FrameCommandOwner( false, true, false, true, true );
	const jkx::frameCommandOwner_t torso = jkx::FrameCommandOwner( true, true, true, false, true );
	Check( legs.Accepts( false, false, true ) && !legs.Accepts( false, false ) &&
			   !torso.Accepts( false, false, true ) && torso.Accepts( false, false ) &&
			   jkx::FrameCommandOwner( true, true, true, true, true ).Accepts( false, false, true ) &&
			   !jkx::FrameCommandOwner( true, false, false, true, true ).Accepts( false, false, true ) &&
			   !jkx::FrameCommandOwner( true, true, false, true, true, true ).Accepts( false, false, true ) &&
			   jkx::FrameCommandOwner( true, false, false, true ).Accepts( false, false, true ),
		   "Multiplayer foot contacts need the active lower pose without changing native step commands" );
	const jkx::frameCommandOwner_t fullBody = jkx::FrameCommandOwner( true, true, true, true );
	Check( !fullBody.Accepts( true, false, false, true ) && !fullBody.Accepts( false, true, false, true ) &&
			   fullBody.Accepts( false, false, false, true ) && fullBody.Accepts( false, false, true, true ),
		   "Hidden campaign poses must mute body cues but still dispatch gameplay and AI step callbacks" );
	const jkx::frameCommandOwner_t replay	= jkx::FrameCommandOwner( true, false, true, true );
	Check( fullBody.Accepts( true, false ) && fullBody.Accepts( false, true ) && !replay.Accepts( true, false ) &&
			   !replay.Accepts( false, true ) && replay.Accepts( false, false ),
		   "Full-body cues must skip prediction replay and outgoing blends without filtering native commands" );
	Check(
		jkx::OutcastFrameSoundEnabled( true, false, false ) && !jkx::OutcastFrameSoundEnabled( false, false, false ) &&
			!jkx::OutcastFrameSoundEnabled( true, true, false ) && !jkx::OutcastFrameSoundEnabled( true, false, true ),
		"Outcast campaign model sounds leaked to another title, mode or first-person body" );
	jkx::outcastFrameSounds_t skipped;
	Check( skipped.Match( true, 6, 8, true ) && !skipped.Match( true, 8, 8, true ) &&
			   skipped.Match( false, 8, 8, true ) && !skipped.Match( false, 8, 8, true ),
		   "Outcast should reserve only the first matching sound on each body channel before rolling probability" );
	jkx::outcastFrameSounds_t exact;
	Check( !exact.Match( true, 6, 8, false ) && exact.Match( true, 8, 8, false ),
		   "Disabling Outcast missed sound recovery consumed the exact frame" );
	const idStr pain		= "snd_jk3frame_0_pain75";
	const idStr death		= "snd_jk3frame_30_death";
	const idStr nativeSound = "snd_pain";
	Check( jkx::AnimationVoiceChance( NULL ) == -1 && jkx::AnimationVoiceChance( &nativeSound ) == -1 &&
			   jkx::AnimationVoiceChance( &pain ) == 0 && jkx::AnimationVoiceChance( &death ) == 30 &&
			   jkx::AnimationVoiceAdmitted( 0, 99 ) && jkx::AnimationVoiceAdmitted( 30, 29 ) &&
			   !jkx::AnimationVoiceAdmitted( 30, 30 ),
		   "Academy actor voice commands lost their probability boundary" );
	Check( jkx::TerminalAnimationSound( &pain, NULL ) &&
			   jkx::TerminalAnimationSound( NULL, "jk3/anim/chars/saberdroid/droid_run_" ) &&
			   !jkx::TerminalAnimationSound( &nativeSound, NULL ) &&
			   !jkx::TerminalAnimationSound( NULL, "characters/footfall" ),
		   "Terminal animation samples must stay on the imported cue channels" );
	jkx::SampleLibraryAnim( 850, 18, 20, 0, -1, sample );
	Check( sample.frame1 == 17 && sample.frame2 == 0, "Assassin droid lost its terminal backward step" );
	Check( jkx::TerminalFootstepCandidate( "models/jk3/anims/human/miss.md5anim", 1, 14 ) &&
			   !jkx::TerminalFootstepCandidate( "models/characters/miss.md5anim", 1, 14 ) &&
			   !jkx::TerminalFootstepCandidate( "models/jk3/anims/human/miss.md5anim", 2, 14 ) &&
			   !jkx::TerminalFootstepCandidate( "models/jk3/anims/human/hold.md5anim", 1, 1 ) &&
			   jkx::ValidTerminalCommands( 1, -1 ) && !jkx::ValidTerminalCommands( 1, -2 ) &&
			   jkx::ValidTerminalCommands( 1, 0 ) && jkx::ValidTerminalCommands( 1, 4 ) &&
			   jkx::ValidTerminalCommands( 0, -2 ),
		   "Only a bound Raven clip may carry a final foot contact" );
	// Outcast MP BOTH_RUNBACK1 crosses the second step on sample 10 of 10.
	jkx::SampleLibraryAnim( 450, 10, 20, 0, -1, sample );
	Check( sample.frame1 == 9 && sample.frame2 == 0, "Backward running lost its final contact" );
	jkx::SampleLibraryAnim( 500, 10, 20, 0, -1, sample );
	Check( sample.frame1 == 0, "Backward running repeated its final contact" );
	// BOTH_KYLE_MISS has a left foot contact on its fourteenth and final sample.
	jkx::SampleLibraryAnim( 640, 14, 20, -1, 1, sample );
	Check( sample.frame1 == 12, "Terminal foot contact began early" );
	jkx::SampleLibraryAnim( 656, 14, 20, -1, 1, sample );
	Check( sample.frame1 == 13, "Frame interval crossing the last sample lost its foot contact" );
	jkx::SampleLibraryAnim( 704, 14, 20, -1, 1, sample );
	Check( sample.frame1 == 13, "Held terminal sample wrapped to the first frame" );
	jkx::SampleLibraryAnim( 575, 12, 20, 4, -1, sample );
	Check( sample.frame1 == 11 && sample.frame2 == 0 && sample.backlerp == 0.5f && sample.frontlerp == 0.5f,
		   "Ghoul2 positive loops interpolate the complete span" );
	jkx::SampleLibraryAnim( 1200, 12, 20, 4, -1, sample );
	Check( sample.frame1 == 0 && sample.frame2 == 1 && sample.cycleCount == 0, "Positive loop skipped the start" );
	jkx::SampleLibraryAnim( 650, 26, 40, 0, -1, sample );
	Check( sample.frame1 == 0 && sample.frame2 == 1 && sample.backlerp == 0, "Gait cycle lost a frame" );
	jkx::SampleLibraryAnim( 33, 12, 30, -1, 1, sample );
	Check( sample.frame1 == 0 && sample.frame2 == 1, "Thirty FPS advanced before the 34 ms deadline" );
	jkx::SampleLibraryAnim( 34, 12, 60, -1, 1, sample );
	Check( sample.frame1 == 2 && sample.backlerp == 0, "Sixty FPS must sample at 17 ms intervals" );
	jkx::SampleLibraryAnim( 374, 12, 30, -1, 1, sample );
	Check( sample.frame1 == 11 && sample.frame2 == 11 && sample.frontlerp == 1, "One-shot lost the final pose" );
	jkx::SampleLibraryAnim( 650, 26, 40, 0, 1, sample );
	Check( sample.frame1 == 25 && sample.frame2 == 25, "Explicit single playback wrapped a cycle" );
	jkx::SampleLibraryAnim( 50, 1, 20, 0, -1, sample );
	Check( sample.frame1 == 0 && sample.frame2 == 0, "Single-frame pose advanced outside its span" );
	const char			 config[] = "// animation ranges\r\n IDLE 2 +08 -1 20\r\nRUN 10 12 4 -40 // reverse\n";
	const unsigned char *data	  = reinterpret_cast<const unsigned char *>( config );
	ravenClip_t			 clip;
	Check( ReadRavenClip( data, sizeof( config ) - 1, "run", 22, clip ) && clip.first == 10 && clip.count == 12 &&
			   clip.loopFrames == 4 && clip.frameRate == -40,
		   "Authored clip lost range, loop or reverse rate" );
	Check( !ReadRavenClip( data, sizeof( config ) - 1, "RUN", 21, clip ) &&
			   !ReadRavenClip( data, sizeof( config ) - 1, "missing", 22, clip ) && clip.frameRate == -40,
		   "Out-of-bank or absent clip was accepted or changed the output" );
	Check( ReadRavenClip( data, sizeof( config ) - 1, "idle", 22, clip ) && clip.count == 8 && clip.loopFrames == -1,
		   "Signed decimal clip fields did not preserve decimal interpretation" );
	const char duplicate[] = "RUN 0 1 -1 10\nrun 1 1 -1 10";
	Check( !ReadRavenClip( reinterpret_cast<const unsigned char *>( duplicate ), sizeof( duplicate ) - 1, "run", 22,
						   clip ),
		   "Duplicate animation name was accepted" );
	const char split[] = "RUN 0 1 -1\n10";
	Check( !ReadRavenClip( reinterpret_cast<const unsigned char *>( split ), sizeof( split ) - 1, "RUN", 22, clip ),
		   "An incomplete animation row borrowed a field from the next row" );
	const char				 full[] = "IDLE 2 8 -1 20\nRUN 10 12 4 -40\nUNUSED 0 0 -1 0\n";
	idList<ravenNamedClip_t> clips;
	idStr					 invalid;
	Check( ReadRavenAnimationTable( reinterpret_cast<const unsigned char *>( full ), sizeof( full ) - 1, 22, clips,
									invalid ) &&
			   clips.Num( ) == 3 && clips[ 1 ].name == "RUN" && clips[ 1 ].clip.loopFrames == 4 &&
			   clips[ 1 ].clip.frameRate == -40 && clips[ 2 ].clip.count == 0,
		   "Full animation table lost a source slot, loop range, or reverse playback" );
	const char repeated[] = "RUN 0 1 -1 10\nRUN 0 1 -1 10";
	Check( ReadRavenAnimationTable( reinterpret_cast<const unsigned char *>( repeated ), sizeof( repeated ) - 1, 22,
									clips, invalid ) &&
			   clips.Num( ) == 1,
		   "Repeated identical animation must retain one binding" );
	Check( !ReadRavenAnimationTable( reinterpret_cast<const unsigned char *>( duplicate ), sizeof( duplicate ) - 1, 22,
									 clips, invalid ) &&
			   clips.Num( ) == 0 && invalid == "run",
		   "Full animation table accepted a duplicate or published partial output" );
}

} // namespace

static void CheckHome( jkx::home_t actual, jkx::home_t expected, const char *message ) {
	Check( actual.title == expected.title && actual.multiplayer == expected.multiplayer, message );
}

static void TestMenuHome( ) {
	// Bits follow first-run preference order, independently of the availability field order.
	const jkx::home_t choices[] = { { 2, false }, { 3, false }, { 2, true }, { 3, true }, { 0, false } };
	const char *const names[]	= { "jk2sp", "jk3sp", "jk2mp", "jk3mp", "" };
	for ( int i = 0; i < 5; ++i ) {
		CheckHome( jkx::ParseHome( names[ i ] ), choices[ i ], "parse remembered Jedi menu" );
		Check( !idStr::Cmp( jkx::HomeName( choices[ i ] ), names[ i ] ), "persist Jedi menu selection" );
	}
	CheckHome( jkx::ParseHome( "jk2sp-extra" ), choices[ 4 ], "reject a menu name suffix" );
	CheckHome( jkx::ParseHome( "jk4mp" ), choices[ 4 ], "reject an unknown title" );
	Check( !*jkx::HomeName( { 4, true } ), "do not persist an unknown title" );
	for ( int mask = 0; mask < 16; ++mask ) {
		const jkx::homeAvailability_t installed = { ( mask & 1 ) != 0, ( mask & 4 ) != 0, ( mask & 2 ) != 0,
													( mask & 8 ) != 0 };
		int							  first		= 0;
		while ( first < 4 && !( mask & ( 1 << first ) ) ) {
			++first;
		}
		for ( int i = 0; i < 5; ++i ) {
			const bool supported = ( mask & ( 1 << i ) ) != 0;
			Check( installed.Supports( choices[ i ] ) == supported, "Jedi menu availability" );
			CheckHome( installed.Resolve( choices[ i ] ), choices[ supported ? i : first ],
					   "first launch, remembered menu or removed title" );
			for ( int mode = 0; mode < 2; ++mode ) {
				const int  start	= mode * 2;
				const int  titles	= ( mask >> start ) & 3;
				const bool academy	= titles == 2 || ( titles == 3 && choices[ i ].title == 3 );
				const int  expected = titles ? start + ( academy ? 1 : 0 ) : 4;
				CheckHome( installed.ForMode( choices[ i ], mode != 0 ), choices[ expected ],
						   "mode switch must stay within the requested mode" );
			}
		}
	}
}

static void TestMenuSession( ) {
	idDict page;
	page.Set( "jedi.variant", "jk3mp" );
	Check( jkx::ClassicNoticeTitle( "jkx", "classic", &page, "jk2/pit" ) == 3,
		   "disconnected home overrides previous server" );
	page.Clear( );
	page.SetInt( "jk.load", 3 );
	Check( jkx::ClassicNoticeTitle( "jkx", "classic", &page, "jk2/pit" ) == 3, "modal follows page before map" );
	page.SetInt( "jk.load", 0 );
	page.SetBool( "join.info.academy", false );
	Check( jkx::ClassicNoticeTitle( "jkx", "classic", &page, "jk3/yavin1" ) == 2, "switch to Outcast server" );
	Check( !jkx::ClassicNoticeTitle( "jkx", "stock", &page, "jk3/yavin1" ), "stock modal" );
	Check( !jkx::ClassicNoticeTitle( "baseoq4", "classic", &page, "jk2/pit" ), "unmodified game modal" );
	Check( jkx::ClassicNoticeTitle( "jkx", "classic", NULL, "jk3/yavin1" ) == 3, "closed page falls back to map" );
	Check( !jkx::ClassicNoticeTitle( "jkx", "classic", NULL, "" ), "disconnect without a map" );
	jkx::menuState_t state;
	state.button	 = 1;
	state.capture	 = openq4::MENU_CAPTURE_FORCE;
	state.preview	 = "image";
	state.checkpoint = "auto";
	state.slotStamps.Set( "slot", "stamp" );
	state.suggestion = "name";
	state.Clear( );
	Check( !state.button && state.capture == openq4::MENU_CAPTURE_NONE && state.preview.IsEmpty( ) &&
			   state.checkpoint.IsEmpty( ) && !state.slotStamps.GetNumKeyVals( ) && state.suggestion.IsEmpty( ),
		   "session restart releases pointer and save state" );
}

int main( int argc, char **argv ) {
	Check( AcceptWeaponField( "fireTime", "10000", false ) && !AcceptWeaponField( "altRange", "10001", true ),
		   "fire and range limits" );
	Check( !AcceptWeaponField( "energyPerShot", "-1", true ) && AcceptWeaponField( "altEnergyPerShot", "0", true ),
		   "energy validation" );
	Check( AcceptWeaponField( "ammoType", "AMMO_NONE", false ) && !AcceptWeaponField( "ammoType", "10", true ),
		   "ammo ordinal validation" );
	Check( !AcceptWeaponField( "ammoLowCount", "120", false ) && AcceptWeaponField( "ammoLowCount", "120", true ),
		   "Academy concussion warning threshold" );
	Check( MissileCallback( "BRYAR_FUNC", false ) && !MissileCallback( "tusk_shot_func", false ) &&
			   MissileCallback( "tusk_shot_func", true ) && !MissileCallback( "unknown", true ),
		   "missile callback lookup" );
	Mem_Init( );
	idStr::InitMemory( );
	idDict::Init( );
	const bool siege = argc > 1 && !strcmp( argv[ 1 ], "--siege-profiles" );
	Check( argc == 1 || siege || ( argc == 4 && !strcmp( argv[ 1 ], "--score" ) ),
		   "--score <jk2 dms.dat> <jk3 dms.dat> or --siege-profiles path.scl ... path.team ... path.siege ..." );
	TestSetupScripts( );
	TestMenuLayout( );
	TestMenuHome( );
	TestMenuSession( );
	TestBotGroups( );
	TestRavenLists( );
	TestScoreProfiles( );
	if ( siege ) {
		TestRetailSiege( argc, argv );
	} else if ( argc == 4 ) {
		TestRetailScore( argv[ 2 ], false );
		TestRetailScore( argv[ 3 ], true );
	}
	TestClassSetDontFlee( );
	TestCampaignItemIndex( );
	TestSaberProfile( );
	TestNPCProfile( );
	TestForceOrders( );
	skipRequests_t			  requests;
	skipRequests_t::request_t request;
	Check( requests.Add( 17, "scripts/a.ibi" ) && requests.Add( 19, "scripts/A.ibi" ) && requests.Read( request ) &&
			   request.parent == 17 && !request.script.Icmp( "scripts/a.ibi" ) && !requests.Read( request ),
		   "Shared actor and world callback generated duplicate skip destinations" );
	Check( requests.Add( 17, "scripts/b.ibi" ) && requests.Add( 17, "scripts/a.ibi" ) && requests.Read( request ) &&
			   !request.script.Icmp( "scripts/b.ibi" ) && !requests.Read( request ),
		   "Nested cinematic skip dependency or cycle mishandled" );
	for ( int i = 2; i < 64; ++i ) {
		char path[ 32 ];
		idStr::snPrintf( path, sizeof( path ), "scripts/skip%d.ibi", i );
		Check( requests.Add( 17, path ), "Valid cinematic skip rejected within capacity" );
	}
	Check( requests.Add( 28, "scripts/A.ibi" ) && !requests.overflow && !requests.Add( 28, "scripts/extra.ibi" ) &&
			   requests.overflow,
		   "Cinematic skip capacity or reuse" );
	idList<skipBinding_t> skips;
	Check( AddSkipBinding( skips, "201", "intro.ibi", "jk3::icarus_skip_runner_174" ), "published skip" );
	Check( !AddSkipBinding( skips, "201", "INTRO.ibi", "jk3::icarus_skip_runner_167" ), "ambiguous skip" );
	Check( !AddSkipBinding( skips, "202", "exit.ibi", "jk3::icarus_skip_runner_174" ), "duplicate skip index" );
	Check( !AddSkipBinding( skips, "202", "exit.ibi", "jk3::icarus_skip_runner_2147483648" ), "overflowing skip" );
	Check( ConsumeSkipBinding( skips, 202, "intro.ibi" ) == -1 &&
			   ConsumeSkipBinding( skips, 201, "intro.ibi" ) == 174 &&
			   ConsumeSkipBinding( skips, 201, "intro.ibi" ) == -1,
		   "skip parent and single consumption" );
	TestMissionTotals( );
	TestWeaponDamageDefaults( );
	TestCampaignMessage( );
	TestArena( );
	TestRavenSkin( );
	TestRavenClip( );
	TestRavenDoorSoundSets( );
	idDict::Shutdown( );
	idStr::ShutdownMemory( );
	Mem_Shutdown( );
	return 0;
}

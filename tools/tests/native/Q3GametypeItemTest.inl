// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3GametypeItem.h"

static void TestGametypeItems( ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname gametype_item }\n"
		"{ classname gametype_item targetname \"\" }\n"
		"{ classname gametype_item targetname blue_flag_and_red_flag teamfilter blue }\n"
		"{ classname gametype_item targetname prefix_blue_flag_1 teamfilter red gametype \"ffa ctf\" }\n"
		"{ classname gametype_item targetname RED_FLAG }\n"
		"{ classname gametype_item targetname flag teamfilter red }\n"
		"{ classname gametype_item targetname red_flag notteam 1 }\n"
		"{ classname gametype_item targetname blue_flag notta 2 }\n"
		"{ classname gametype_item targetname red_flag gametype \"ffa team\" }\n"
		"{ classname gametype_item targetname blue_flag notfree 1 notteam 0 }\n"
		"{ classname GAMETYPE_ITEM targetname red_flag }\n";
	idList<unsigned char> bytes = EntityFixture( source, sizeof( source ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid gametype_item fixture" );
	Check( !GametypeItem( entities, 1, "" ) && !GametypeItem( entities, 2, "red" ), "unnamed gametype_item" );
	const char *red	 = GametypeItem( entities, 3, "" );
	const char *blue = GametypeItem( entities, 4, "" );
	Check( red && !strcmp( red, "team_CTF_redflag" ) && blue && !strcmp( blue, "team_CTF_blueflag" ),
		   "gametype_item red priority or ignored entity teamfilter" );
	Check( !GametypeItem( entities, 5, "red" ) && !GametypeItem( entities, 6, "" ),
		   "gametype_item case or generic name" );
	const char *overrideBlue = GametypeItem( entities, 3, "BlUe" );
	const char *overrideRed	 = GametypeItem( entities, 6, "RED" );
	Check( overrideBlue && !strcmp( overrideBlue, "team_CTF_blueflag" ) && overrideRed &&
			   !strcmp( overrideRed, "team_CTF_redflag" ),
		   "gametype_item level override" );
	Check( GametypeItemCTF( entities, 4 ) && !GametypeItemCTF( entities, 7 ) && !GametypeItemCTF( entities, 8 ) &&
			   !GametypeItemCTF( entities, 9 ) && GametypeItemCTF( entities, 10 ),
		   "gametype_item CTF admission" );
	Check( !GametypeItemCTF( entities, 11 ), "release G_CallSpawn requires exact classname" );
}

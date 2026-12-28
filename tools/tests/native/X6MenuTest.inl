// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/Menu.h"
#include "src/game/jkx/hud/Vehicle.h"

static void TestHudMenuData( ) {
	using variant = jkx::gameVariant_t;
	Check( !jkx::HudReloadCommand( variant::NONE ) && !jkx::HudReloadCommand( variant::JK2MP ),
		   "native or Outcast arena reload selected a campaign HUD" );
	Check( !strcmp( jkx::HudReloadCommand( variant::JK2SP ), "reloadFile def/jk2_hud_menu.def" ) &&
			   !strcmp( jkx::HudReloadCommand( variant::JK3SP ), "reloadFile def/jk3_classic.def" ) &&
			   !strcmp( jkx::HudReloadCommand( variant::JK3MP ), "reloadFile def/jk3_classic.def" ),
		   "campaign or OpenJK arena loadhud missed the active layout" );
	Check( !strcmp( jkx::SelectorMenu( false, false ), "weaponselecthud" ) &&
			   !strcmp( jkx::SelectorMenu( true, false ), "forceselecthud" ) &&
			   !strcmp( jkx::SelectorMenu( false, true ), "inventoryselecthud" ),
		   "incorrect selector menu" );
	Check( jkx::TurboHeightJK3( 50, 100, -11 ) == -5 && jkx::TurboHeightJK3( 101, 100, -11 ) == -11 &&
			   jkx::TurboHeightJK3( 1, 0, 9 ) == 9,
		   "turbo bar lost the imported signed height" );
}

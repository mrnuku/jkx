// Copyright (C) 2026 JKX
bool RetainedUI_UsesPickupPreference( const std::string &name ) {
	return name == "ui_autoSwitch" && !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
		   cvarSystem->Find( "cg_autoswitch" ) != NULL;
}

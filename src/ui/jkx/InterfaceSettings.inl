// Copyright (C) 2026 JKX
const PlayerSetting *JKXPlayerSetting( const std::string &cvar ) {
	if ( cvar != "jkx_enhancementBudget" || !JKXMenuActive( ) ) {
		return nullptr;
	}
	static const PlayerSetting budget = { 0, 0, 2, true, { }, { 0, 1, 2 } };
	return &budget;
}

bool JKXApplyPickupChoice( const StateValue &value ) {
	const int choice = RetainedUI_PickupChoice( static_cast<int>( std::get<double>( value ) ) );
	cvarSystem->SetCVarInteger( "cg_autoswitch", choice );
	return cvarSystem->GetCVarInteger( "cg_autoswitch" ) == choice;
}

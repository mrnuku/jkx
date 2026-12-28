// Copyright (C) 2026 JKX
static bool ReadPickupPreference( const std::string &name, size_t type, openq4::ui::StateValue &value ) {
	if ( type != 0 || !RetainedUI_UsesPickupPreference( name ) ) {
		return false;
	}
	value = static_cast<double>( RetainedUI_PickupChoice( cvarSystem->GetCVarInteger( "cg_autoswitch" ) ) );
	return true;
}

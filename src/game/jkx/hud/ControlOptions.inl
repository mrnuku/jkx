// Copyright (C) 2026 JKX
// Included inside namespace jkx in Controls.inl. Only expose settings
// with an active native input or gameplay consumer. use_ff selected
// FeelIt effects, not controller rumble.
static idCVar *ControlOptionCvar( const char *retail ) {
	struct controlOption_t {
		const char *item;
		const char *name;
	};

	static constexpr controlOption_t options[] = {
		{ "cl_run", "in_alwaysRun" },	  { "cg_autoswitch", "cg_autoswitch" },
		{ "cl_freelook", "in_freeLook" }, { "ui_mousePitch", "m_pitch" },
		{ "m_filter", "m_smooth" },		  { "sensitivity", "sensitivity" },
		{ "in_joystick", "in_joystick" }, { "joy_threshold", "in_joystickDeadZone" },
		{ "joy_xbutton", "joy_xbutton" }, { "joy_ybutton", "joy_ybutton" },
	};

	for ( const controlOption_t &option : options ) {
		if ( MenuEqual( retail, option.item ) ) {
			return cvarSystem->Find( option.name );
		}
	}
	return nullptr;
}

static bool ControlOptionAvailable( const char *retail ) {
	return ControlOptionCvar( retail ) != nullptr;
}

static float ControlOptionValue( const char *retail ) {
	const idCVar *option = ControlOptionCvar( retail );
	if ( !option ) {
		return 0.0f;
	}
	if ( MenuEqual( retail, "ui_mousePitch" ) ) {
		return ControlPitch( option->GetFloat( ), cvarSystem->GetCVarInteger( "m_invertLook" ) ) ? 1.0f : 0.0f;
	}
	if ( MenuEqual( retail, "m_filter" ) ) {
		return option->GetInteger( ) > 1 ? 1.0f : 0.0f;
	}
	if ( MenuEqual( retail, "joy_xbutton" ) && option->GetInteger( ) < 0 ) {
		return cvarSystem->GetCVarBool( "in_joystickLegacy" ) ? 1.0f : 0.0f;
	}
	if ( MenuEqual( retail, "joy_threshold" ) ) {
		const idCVar *move = cvarSystem->Find( "in_joystickMoveDeadZone" );
		return move && move->GetFloat( ) >= 0.0f ? move->GetFloat( ) : option->GetFloat( );
	}
	return option->GetFloat( );
}

static void SetControlOption( const char *retail, float value ) {
	idCVar *option = ControlOptionCvar( retail );
	if ( !option ) {
		return;
	}
	const bool enabled = value != 0.0f;
	if ( MenuEqual( retail, "ui_mousePitch" ) ) {
		// UI_Update writes +/-0.022. Account for Q4's separate pitch
		// inversion without changing either axis of the profile mask.
		option->SetFloat( ControlPitchValue( enabled, cvarSystem->GetCVarInteger( "m_invertLook" ) ) );
	} else if ( MenuEqual( retail, "m_filter" ) ) {
		// CL_MouseMove averages the last two raw deltas before dispatch
		// to looking or strafing. Q4's m_filter blends view angles later.
		option->SetInteger( enabled ? 2 : 1 );
		if ( idCVar *strafe = cvarSystem->Find( "m_strafeSmooth" ) ) {
			strafe->SetInteger( enabled ? 2 : 1 );
		}
	} else if ( MenuEqual( retail, "joy_threshold" ) ) {
		const float threshold = idMath::ClampFloat( 0.05f, 0.75f, value );
		option->SetFloat( threshold );
		// A negative axis value inherits the classic threshold. Sync
		// initialized axes even if the global setting hasn't changed.
		const char *const sticks[] = { "in_joystickMoveDeadZone", "in_joystickLookDeadZone" };
		for ( const char *name : sticks ) {
			idCVar *stick = cvarSystem->Find( name );
			if ( stick && stick->GetFloat( ) >= 0.0f ) {
				stick->SetFloat( threshold );
			}
		}
	} else if ( MenuEqual( retail, "sensitivity" ) ) {
		option->SetFloat( idMath::ClampFloat( 2.0f, 30.0f, value ) );
	} else if ( MenuEqual( retail, "cg_autoswitch" ) ) {
		option->SetInteger( idMath::ClampInt( 0, 2, int( value ) ) );
	} else {
		// SDL3 observes in_joystick changes directly on the next frame.
		option->SetBool( enabled );
	}
}

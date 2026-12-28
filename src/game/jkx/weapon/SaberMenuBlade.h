// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Raven UI_SaberDrawBlade. ReadRavenRigidTag preserves the Ghoul2 bolt columns.
// MP G2API_GetBoltMatrix rotates the tag by 270 degrees before UI_G2_GETBOLT
// returns it. The menu's -Y and -X then correspond to -X and +Y on the tag.
inline bool SaberMenuBlade( const char *type, int blade, bool legacy, bool multiplayer, const idVec3 &socketX,
							const idVec3 &socketY, const idVec3 &socketZ, idVec3 &origin, idVec3 &direction,
							float xScale = 1.0f ) {
	if ( !type ) {
		type = "SABER_SINGLE";
	}
	if ( blade < 0 || blade >= 8 || !idStr::Icmp( type, "SABER_SITH_SWORD" ) ) {
		return false;
	}
	const idVec3 forward = socketX * -1.0f;
	direction			 = forward;
	if ( !legacy ) {
		return true;
	}

	// Older models share one *flash bolt. Only SP scales the offsets with the UI.
	const float	 scale = multiplayer ? 1.0f : xScale;
	const idVec3 right = multiplayer ? socketY : socketY * -1.0f;
	if ( !idStr::Icmp( type, "SABER_STAFF" ) ) {
		if ( blade == 1 ) {
			direction = forward * -1.0f;
			origin	  = origin + direction * ( multiplayer ? 12.0f : 16.0f * scale );
		} else if ( blade == 0 && multiplayer ) {
			origin = origin + forward * 12.0f;
		}
	} else if ( !idStr::Icmp( type, "SABER_BROAD" ) || !idStr::Icmp( type, "SABER_PRONG" ) ) {
		if ( blade < 2 ) {
			const float width = !idStr::Icmp( type, "SABER_BROAD" ) ? 1.0f : 3.0f;
			origin			  = origin + right * ( ( blade ? width : -width ) * scale );
		}
	} else if ( !idStr::Icmp( type, "SABER_ARC" ) ) {
		if ( blade < 4 ) {
			idVec3 diagonal = right - socketZ;
			diagonal.Normalize( );
			origin = origin + forward * ( ( 8 - 8 * blade ) * scale );
			// The blended arc and star directions intentionally retain their lengths.
			direction = forward * ( 0.75f - 0.5f * blade ) + diagonal * ( blade == 0 || blade == 3 ? 0.25f : 0.75f );
		}
	} else if ( !idStr::Icmp( type, "SABER_SAI" ) ) {
		if ( blade == 1 || blade == 2 ) {
			origin = origin + right * ( ( blade == 1 ? -3.0f : 3.0f ) * scale );
		}
	} else if ( !idStr::Icmp( type, "SABER_CLAW" ) ) {
		if ( blade < 3 ) {
			origin = origin + forward * ( 2 * scale ) + socketZ * ( 2 * scale );
			if ( blade ) {
				origin = origin + right * ( ( blade == 1 ? 2.0f : -2.0f ) * scale );
			}
		}
	} else if ( !idStr::Icmp( type, "SABER_STAR" ) ) {
		if ( blade < 6 ) {
			static const float along[] = { 1.0f, 0.33f, -0.33f, -1.0f, -0.33f, 0.33f };
			static const float up[]	   = { 0.0f, 0.67f, 0.67f, 0.0f, -0.67f, -0.67f };
			direction				   = forward * along[ blade ] + socketZ * up[ blade ];
			origin					   = origin + direction * ( 8 * scale );
		}
	} else if ( !idStr::Icmp( type, "SABER_TRIDENT" ) ) {
		if ( blade < 3 ) {
			if ( blade ) {
				origin = origin + right * ( ( blade == 1 ? -6.0f : 6.0f ) * scale );
			}
			origin = origin + forward * ( 24 * scale );
		} else if ( blade == 3 ) {
			origin	  = origin - forward * ( 32 * scale );
			direction = forward * -1.0f;
		}
	} else if ( multiplayer && idStr::Icmp( type, "SABER_DAGGER" ) && idStr::Icmp( type, "SABER_LANCE" ) ) {
		// TranslateSaberType defaults unrecognized names to SABER_SINGLE.
		origin = origin + forward;
	}
	return true;
}

}

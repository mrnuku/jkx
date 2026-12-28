// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int useEWebImpulse	   = 48;
constexpr int useShieldImpulse	   = 53;
constexpr int useSeekerImpulse	   = 63;
constexpr int useBactaImpulse	   = 60;
constexpr int useBinocularsImpulse = 61;
constexpr int useSentryImpulse	   = 62;
constexpr int useJetpackImpulse		  = 67;
constexpr int useCloakImpulse		  = 68;
constexpr int useBactaBigImpulse	  = 69;
constexpr int useHealthDispImpulse	  = 70;
constexpr int useAmmoDispImpulse	  = 71;
constexpr int useSelectedCloakImpulse = 72;

// WriteUserCmdDelta omits local flags. Send selected button edges through
// EVENT_IMPULSE, leaving the independent GENCMD_USE_* commands intact.
constexpr int releaseItemImpulse = 73;

constexpr bool ItemButtonImpulseMP( int impulse ) {
	return impulse >= releaseItemImpulse && impulse <= releaseItemImpulse + 11;
}

enum class itemFailureMP_t {
	Seeker,
	Sentry,
	SentryRoom,
	ShieldRoom
};

constexpr bool ItemButtonDownMP( bool &awaitRelease, bool pressed, bool primary ) {
	// Both releases clear PMF_RESPAWNED only when attack and item use
	// are up together. After that, item use gets the first weapon tick.
	awaitRelease = awaitRelease && ( pressed || primary );
	return pressed && !awaitRelease;
}

struct itemPressMP_t {
	int tag		 = 0;
	int sequence = 0;

	constexpr bool Replay( int acknowledged ) const {
		return tag != 0 && sequence > acknowledged;
	}
};

constexpr bool ItemButtonEdgeMP( bool &held, int impulse ) {
	const bool pressed = impulse != releaseItemImpulse;
	const bool edge	   = pressed && !held;
	held			   = pressed;
	return edge;
}

constexpr int HoldableCommandMP( bool academy, int tag ) {
	switch ( tag ) {
		case 1:
			return useSeekerImpulse;
		case 2:
			return useShieldImpulse;
		case 3:
			return useBactaImpulse;
		case 4:
			return academy ? useBactaBigImpulse : -1;
		case 5:
			return useBinocularsImpulse;
		case 6:
			return useSentryImpulse;
		case 10:
			return academy ? useEWebImpulse : -1;
		case 11:
			return academy ? useSelectedCloakImpulse : -1;
		default:
			return -1;
	}
}

constexpr bool ConsumesHoldableMP( int tag ) {
	return ( tag >= 1 && tag <= 4 ) || tag == 6;
}

constexpr int SelectedHoldableMP( bool academy, int slot ) {
	if ( academy ) {
		return slot;
	}
	// Outcast omits the unused datapad entry from the HUD.
	return slot >= 0 && slot < 5 ? slot + ( slot >= 3 ? 2 : 1 ) : 0;
}

constexpr bool AcademyEquipmentImpulse( int impulse ) {
	return impulse >= useJetpackImpulse && impulse <= useSelectedCloakImpulse;
}

constexpr bool GenericItemMP( int impulse ) {
	return impulse == useEWebImpulse || impulse == useShieldImpulse || impulse == useSeekerImpulse ||
		   impulse == useBactaImpulse || impulse == useBinocularsImpulse || impulse == useSentryImpulse ||
		   AcademyEquipmentImpulse( impulse );
}

constexpr bool TimedPowerupActiveMP( int now, int until ) {
	return until > 0 && until >= now;
}

// BG_CanItemBeGrabbed checks Ysalamiri. The extra alignment check
// belongs to server-side Touch_Item and does not run in prediction.
constexpr bool CanGrabPowerupMP( int tag, bool ysalamiri, int side, bool server ) {
	if ( tag == 15 ) {
		return true;
	}
	return !ysalamiri && ( tag == 14 || ( ( tag == 12 || tag == 13 ) && ( !server || side == tag - 11 ) ) );
}

constexpr bool SelectablePickupMP( bool academy, int tag ) {
	return tag >= 1 && ( academy ? ( tag <= 6 || tag == 10 || tag == 11 ) : ( tag <= 6 && tag != 4 ) );
}

constexpr int PickupSlotMP( bool academy, int tag ) {
	return academy ? tag : tag - ( tag > 4 ? 2 : 1 );
}

constexpr int seekerLifetimeMP = 30000;

// ItemUse_Seeker spends the item in both branches. A Siege NPC is an
// independent actor, so only the orbit branch sets EF_SEEKERDRONE.
constexpr int SeekerDeadlineMP( int now, bool siege, bool npc ) {
	return siege && npc ? 0 : now + seekerLifetimeMP;
}

constexpr const char *SeekerSideJK3MP( bool blue, bool red ) {
	return blue ? "player" : red ? "enemy" : "neutral";
}

// SeekerDroneUpdate keeps EF_SEEKERDRONE through the deadline itself.
constexpr bool SeekerActiveMP( int now, int until ) {
	return until > 0 && now <= until;
}

constexpr bool SeekerFireReadyMP( int now, int until, int nextShot ) {
	return now <= until - 5000 && nextShot < now;
}

// PM_ItemUsable and G_ItemUsable reserve more clearance than PlaceShield.
// Neither downward sweep requires a floor hit, only a non-solid start.
constexpr float ShieldHullMP( bool admission ) {
	return admission ? 8.0f : 4.0f;
}

constexpr bool ShieldClearMP( float forwardFraction, bool forwardSolid, bool dropSolid ) {
	return forwardFraction > 0.9f && !forwardSolid && !dropSolid;
}

constexpr bool CanUseSentry( bool carried, bool deployed, bool alive, bool mounted ) {
	return carried && !deployed && alive && !mounted;
}

// Outcast blocks a drawn saber both on activation and during PM_Weapon.
// Academy retains the ready check but removes both saber restrictions.
constexpr bool BinocularWeaponAllowed( bool saber, bool academy ) {
	return !saber || academy;
}

constexpr bool CanUseBinoculars( bool carried, bool ready, bool saber, bool scoped, bool academy ) {
	return carried && ready && BinocularWeaponAllowed( saber, academy ) && !scoped;
}

// G_ItemUsable and ItemUse_MedPack. A rejected use keeps the holdable.
constexpr int MedPackHeal( bool carried, int health, int maximum, bool academy, bool large = false ) {
	if ( !carried || health <= 0 || health >= maximum ) {
		return 0;
	}
	const int amount = academy ? ( large ? 50 : 25 ) : 100;
	return maximum - health < amount ? maximum - health : amount;
}
}

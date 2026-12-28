// Copyright (C) 2026 JKX
#pragma once
#include "WeaponFire.h"
#include "ViewWeapon.h"

class jkxWeaponPresentation {
public:
	jkxWeaponPresentation( ) = default;
	~jkxWeaponPresentation( );
	void Clear( );
	void ClearChargeLight( );
	void ClearChargePresentation( );

	bool HasCharge( ) const {
		return chargeSprite != -1 || chargeLightHandle != -1;
	}

	static bool UseHDRBloom( );
	int LightId( ) const;
	void MoveDrawnCharge( const idVec3 &origin, bool firstPerson );
	void PresentCharge( idActor &actor, jkx::weapon_t weapon, const idDict &definition, const idVec3 &origin,
						const renderView_t *view, int viewID, int start );
	void Fired( idActor &actor, const idDict &definition, bool alternate, const idVec3 &origin, const idMat3 &axis,
				int viewID = 0 );
	void UpdateMuzzle( const idVec3 &origin );
	void PresentHand( idPlayer &actor, idAnimator &hand, bool ready, int raiseEnd );

	void BeginFrame( int start ) {
		chargeStart = start;
	}

private:
	jkx::handHolster_t holster;
	int				   chargeStart									  = -1;
	jkxWeaponPresentation( const jkxWeaponPresentation & )			  = delete;
	jkxWeaponPresentation &operator=( const jkxWeaponPresentation & ) = delete;
	void PresentChargeLight( idActor &actor, const idVec3 &muzzle, int viewID, int start, int fullChargeTime,
							 const idVec3 &color );
	qhandle_t	  chargeSprite		 = -1;
	qhandle_t	  chargeLightHandle	 = -1;
	renderLight_t chargeLight		 = { };
	bool		  chargeLightClipped = false;
	qhandle_t	  muzzleLightHandle	 = -1;
	renderLight_t muzzleLight		 = { };
	int			  muzzleEnd			 = 0;
};

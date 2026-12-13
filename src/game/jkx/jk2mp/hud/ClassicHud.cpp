#include "../../../Game_local.h"
#include "ClassicHud.h"
#include "../Charge.h"
#include "../../mp/hud/HudState.h"
#include "../../mp/Player.h"
#include "../../hud/ClassicHud.h"
#include "../../gamesys/ForceBindings.h"
#include "../../../Weapon.h"
#include "../../weapon/WeaponRocket.h"

void jkxClassicMatchHud::Text( const char *text, float x, float y, float width, const idVec4 &color, float size ) {
	if ( !text || !*text ) {
		return;
	}
	idList<uiHudPrimitive_t> glyphs;
	uiManager->BuildHudText( text, .18f, 1024, 15, glyphs );
	if ( !glyphs.Num( ) ) {
		return;
	}
	float left	= 1024;
	float right = 0;
	for ( int i = 0; i < glyphs.Num( ); i++ ) {
		for ( int n = 0; n < 4; n++ ) {
			left  = Min( left, glyphs[ i ].points[ n ].x );
			right = Max( right, glyphs[ i ].points[ n ].x );
		}
	}
	const float center = ( left + right ) * .5f;
	const float aspect = float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
						 ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
	const float scale  = Min( size * idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) ),
							  width / Max( 1.f, ( right - left + 4 ) * aspect ) );
	for ( int shadow = 1; shadow >= 0; shadow-- ) {
		renderSystem->SetColor( shadow ? idVec4( 0, 0, 0, color.w * .85f ) : color );
		for ( int i = 0; i < glyphs.Num( ); i++ ) {
			const uiHudPrimitive_t &item = glyphs[ i ];
			idVec2					quad[ 4 ];
			for ( int n = 0; n < 4; n++ ) {
				quad[ n ].Set( x + ( item.points[ n ].x - center + shadow ) * scale * aspect,
							   y + ( item.points[ n ].y - 7.5f + shadow ) * scale );
			}
			const idVec2 uv[ 4 ] = { idVec2( item.uv.x, item.uv.y ), idVec2( item.uv.z, item.uv.y ),
									 idVec2( item.uv.z, item.uv.w ), idVec2( item.uv.x, item.uv.w ) };
			renderSystem->DrawStretchTri( quad[ 0 ], quad[ 3 ], quad[ 2 ], uv[ 0 ], uv[ 3 ], uv[ 2 ], item.material );
			renderSystem->DrawStretchTri( quad[ 0 ], quad[ 2 ], quad[ 1 ], uv[ 0 ], uv[ 2 ], uv[ 1 ], item.material );
		}
	}
	renderSystem->SetColor( colorWhite );
}

static bool HasHoldable( const jkxHudState &state, int item ) {
	switch ( item ) {
		case 0:
			return state.medpac;
		case 1:
			return state.binoculars;
		case 2:
			return state.sentry;
		default:
			return false;
	}
}

void jkxClassicMatchHud::InventoryCommand( idPlayer &view, const char *command ) {
	if ( !view.IsType( jkxMultiplayerPlayer::Type ) || view.health <= 0 || view.spectating ) {
		return;
	}
	const jkxHudState state( *static_cast<jkxMultiplayerPlayer *>( &view ) );
	int				 &item = view.classicSelector.item;
	if ( !idStr::Icmp( command, "invuse" ) ) {
		if ( HasHoldable( state, item ) ) {
			static const int impulses[] = { jkx::useBactaImpulse, jkx::useBinocularsImpulse, jkx::useSentryImpulse };
			cmdSystem->BufferCommandText( CMD_EXEC_APPEND, va( "_impulse%d\n", impulses[ item ] ) );
		}
		return;
	}
	const int step = !idStr::Icmp( command, "invprev" ) ? 2 : 1;
	for ( int i = 0; i < 3; i++ ) {
		item = ( item + step ) % 3;
		if ( HasHoldable( state, item ) ) {
			view.classicSelector.itemEndTime = gameLocal.time + CLASSIC_SELECTOR_HOLD_TIME;
			return;
		}
	}
}

void jkxClassicMatchHud::DrawPlayer( idPlayer &view ) {
	if ( !view.IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	const jkxHudState state( *static_cast<jkxMultiplayerPlayer *>( &view ) );
	const int		  now	= gameLocal.time;
	const float		  scale = idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	int				  y		= 355;
	if ( view.weapon && view.weapon->IsType( jkxWeaponRocket::Type ) ) {
		const int time = static_cast<jkxWeaponRocket *>( view.weapon )->LockTime( );
		if ( time > 0 ) {
			const int count = idMath::ClampInt( 1, 8, 8 * time / jkx::rocketLock_t::feedback );
			renderSystem->SetColor4( 1, .15f, .08f, 1 );
			for ( int i = 0; i < count; i++ ) {
				const float angle = i * idMath::PI / 4;
				renderSystem->DrawStretchPic( 318 + 15 * idMath::Cos( angle ), 238 + 20 * idMath::Sin( angle ), 3, 4, 0,
											  0, 1, 1, declManager->FindMaterial( "_white" ) );
			}
			renderSystem->SetColor( colorWhite );
		}
	}
	if ( view.inventory.armor > 0 && view.inventory.armor < view.inventory.maxHealth / 4 && ( now / 400 ) % 2 ) {
		renderSystem->SetColor4( 1, .1f, .1f, .65f );
		jkxClassicHud::ClassicPic( 0, 400, 80, 80, "jk2/classic/armor2" );
		renderSystem->SetColor( colorWhite );
	}
	int maxAmmo = 0;
	if ( view.weapon && view.weapon->ReserveKey( maxAmmo ) != NULL && view.weapon->TotalAmmoCount( ) == 0 ) {
		Text( common->GetLocalizedString( "#str_981194" ), 320, 280, 230, colorRed );
	}
	const bool				 active[] = { state.speed, state.trick, state.grip, state.lightning };
	static const char *const icons[]  = { "speed", "telepathy", "grip", "l1" };
	for ( int i = 0; i < 4; i++ ) {
		if ( active[ i ] ) {
			renderSystem->SetColor( colorWhite );
			jkxClassicHud::ClassicPic( 603, y, 28, 28, va( "jk2/classic/force_%s", icons[ i ] ) );
			y -= 30;
		}
	}
	if ( &view != gameLocal.GetLocalPlayer( ) ) {
		return;
	}
	if ( view.classicSelector.itemEndTime > now &&
		 view.classicSelector.itemEndTime > view.classicSelector.forceEndTime &&
		 HasHoldable( state, view.classicSelector.item ) ) {
		const int item = view.classicSelector.item;
		for ( int i = 0; i < 3; i++ ) {
			if ( !HasHoldable( state, i ) ) {
				continue;
			}
			const int offset = ( i - item + 4 ) % 3 - 1;
			const int size	 = offset ? 36 : 60;
			jkxClassicHud::ClassicPic( 320 + offset * 60 - size / 2, 438 - size / 2, size, size,
									   va( "jk2/classic/holdable%d", i ), true );
		}
		Text( common->GetLocalizedString( item == 0	  ? "#str_90001899"
										  : item == 1 ? "#str_90001898"
													  : "#str_981193" ),
			  320, 480 - 94 * scale, 260, colorWhite );
	}
}

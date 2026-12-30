// Copyright (C) 2026 JKX
#include "../../idlib/precompiled.h"
#include "SetupUI.h"

#if defined( USE_SDL3 ) && !defined( ID_DEDICATED )
#include <SDL3/SDL.h>

void Sys_SDL_ApplyVideoHintDefaults( );

namespace jkxSetup {
namespace {

// Setup precedes the virtual filesystem and the game's language dictionary.
// Keep the bootstrap catalog in the executable alongside SDL's ASCII font.
struct Catalog {
	const char *converting;
	const char *baking;
	const char *enhancing;
	const char *elapsed;
	const char *maps;
	const char *hintMaps;
	const char *menu;
	const char *title;
	const char *folders;
	const char *browse;
	const char *hint;
	const char *textures;
	const char *schedule;
	const char *preset;
	const char *opener;
	const char *shared;
	const char *verify;
	const char *overall;
	const char *choices[ 14 ];
	const char *cancel;
	const char *accept;
	const char *bakePrompt;
	const char *bake;
	const char *skip;
	const char *errors[ INSTALL_FAILED + 1 ];
};

const Catalog english = {
	"JKX   /   CONVERTING MAP",
	"JKX   /   BAKING LIGHTING",
	"JKX   /   ENHANCING MATERIALS",
	"Elapsed",
	"JKX   /   CHOOSE MAP",
	"Click a map or use the arrow keys and Enter to play.",
	"Main menu",
	"JKX   /   SETUP",
	"Choose Quake 4 and at least one Jedi Knight installation.",
	"Choose folder...",
	"Select a folder to change it. Delete clears the selected path.",
	"Textures",
	"Enhancement timing",
	"GPU budget",
	"First mission",
	"Shared PBR",
	"Verify packages",
	"Overall",
	{ "Auto", "Original", "SPAN", "V3", "V4", "Before play", "In game (experimental)", "Gameplay", "Balanced",
	  "Maximum", "Kejim Post", "Yavin 1", "On demand", "Prepare now" },
	"Cancel",
	"Continue",
	"Without bounced light, interiors may look darker.\nBaking lighting on this computer may take several "
	"minutes.\n\nBake lighting before playing?",
	"Bake lighting",
	"Play now",
	{ "Choose the Quake 4 folder containing q4base/pak001.pk4.", "Select Jedi Outcast, Jedi Academy or both.",
	  "Check the Jedi Outcast installation. GameData/base must contain Outcast assets0, 1, 2 and 5.",
	  "Check the Jedi Academy installation. GameData/base must contain Academy assets0, 1, 2 and 3.",
	  "Could not save setup.cfg. Check folder permissions and the selected paths.",
	  ( "Installation failed. Check free disk space and the original game files.\n"
		"For details, see installer/jkx/logs/prepare.log." ) } };

const Catalog german = {
	"JKX   /   KARTE KONVERTIEREN",
	"JKX   /   LICHT BERECHNEN",
	"JKX   /   MATERIALIEN OPTIMIEREN",
	"Verstrichen",
	"JKX   /   KARTENWAHL",
	"Karte anklicken oder mit Pfeiltasten und Eingabe starten.",
	"Hauptmenue",
	"JKX   /   EINRICHTUNG",
	"Quake 4 und mindestens ein Jedi Knight-Spiel auswaehlen.",
	"Ordner suchen...",
	"Ordner zum Aendern anklicken. Entf leert den gewaehlten Pfad.",
	"Texturen",
	"Optimierung ab",
	"GPU-Budget",
	"Erste Mission",
	"Gemeinsames PBR",
	"Pakete pruefen",
	"Gesamt",
	{ "Auto", "Original", "SPAN", "V3", "V4", "Vor Spielbeginn", "Im Spiel (experimentell)", "Spiel", "Ausgewogen",
	  "Maximum", "Kejim Post", "Yavin 1", "Bei Bedarf", "Jetzt vorbereiten" },
	"Abbrechen",
	"Weiter",
	"Ohne indirektes Licht wirken Innenraeume eventuell dunkler.\nDie Berechnung auf diesem Computer kann mehrere "
	"Minuten dauern.\n\nLicht vor dem Spielen berechnen?",
	"Berechnen",
	"Jetzt spielen",
	{ "Den Quake 4-Ordner mit q4base/pak001.pk4 auswaehlen.", "Jedi Outcast, Jedi Academy oder beide auswaehlen.",
	  "Jedi Outcast pruefen. GameData/base muss assets0, 1, 2 und 5 von Outcast enthalten.",
	  "Jedi Academy pruefen. GameData/base muss assets0, 1, 2 und 3 von Academy enthalten.",
	  "setup.cfg konnte nicht gespeichert werden. Schreibrechte und Pfade pruefen.",
	  ( "Installation fehlgeschlagen. Freien Speicherplatz und Originalspieldateien pruefen.\n"
		"Details stehen in installer/jkx/logs/prepare.log." ) } };

const Catalog french = {
	"JKX   /   CONVERSION DE CARTE",
	"JKX   /   CALCUL DE L'ECLAIRAGE",
	"JKX   /   AMELIORATION DES MATERIAUX",
	"Temps ecoule",
	"JKX   /   CHOIX DE LA CARTE",
	"Cliquez sur une carte ou utilisez les fleches et la touche Entree.",
	"Menu principal",
	"JKX   /   CONFIGURATION",
	"Choisissez Quake 4 et au moins un jeu Jedi Knight.",
	"Parcourir...",
	"Cliquez pour changer de dossier. Suppr efface le chemin actif.",
	"Textures",
	"Quand ameliorer",
	"Budget GPU",
	"Premiere mission",
	"PBR partage",
	"Verifier les paquets",
	"Total",
	{ "Auto", "Original", "SPAN", "V3", "V4", "Avant de jouer", "En jeu (experimental)", "Jeu", "Equilibree",
	  "Maximale", "Kejim Post", "Yavin 1", "A la demande", "Preparer maintenant" },
	"Annuler",
	"Continuer",
	"Sans lumiere indirecte, les interieurs risquent d'etre plus sombres.\nLe calcul sur cet ordinateur peut prendre "
	"plusieurs minutes.\n\nCalculer l'eclairage avant de jouer ?",
	"Calculer",
	"Jouer maintenant",
	{ "Choisissez le dossier Quake 4 contenant q4base/pak001.pk4.",
	  "Choisissez Jedi Outcast, Jedi Academy ou les deux.",
	  "Verifiez Jedi Outcast. GameData/base doit contenir les archives assets0, 1, 2 et 5 de ce jeu.",
	  "Verifiez Jedi Academy. GameData/base doit contenir les archives assets0, 1, 2 et 3 de ce jeu.",
	  "Impossible d'enregistrer setup.cfg. Verifiez les chemins et les droits d'ecriture.",
	  ( "Echec de l'installation. Verifiez l'espace disque disponible et les fichiers du jeu d'origine.\n"
		"Pour plus de details, consultez installer/jkx/logs/prepare.log." ) } };

const Catalog spanish = {
	"JKX   /   CONVERSION DEL MAPA",
	"JKX   /   CALCULO DE ILUMINACION",
	"JKX   /   MEJORA DE MATERIALES",
	"Tiempo transcurrido",
	"JKX   /   ELEGIR MAPA",
	"Haz clic en un mapa o usa las flechas y pulsa Intro para jugar.",
	"Menu principal",
	"JKX   /   CONFIGURACION",
	"Elige Quake 4 y al menos un juego Jedi Knight.",
	"Elegir carpeta...",
	"Haz clic para cambiar de carpeta. Supr borra la ruta seleccionada.",
	"Texturas",
	"Cuando mejorar",
	"Uso de GPU",
	"Primera mision",
	"PBR compartido",
	"Verificar paquetes",
	"Total",
	{ "Auto", "Original", "SPAN", "V3", "V4", "Antes de jugar", "En juego (experimental)", "Juego", "Equilibrada",
	  "Maxima", "Kejim Post", "Yavin 1", "Bajo demanda", "Preparar ahora" },
	"Cancelar",
	"Continuar",
	"Sin luz indirecta, los interiores pueden verse mas oscuros.\nEl calculo en este equipo puede tardar varios "
	"minutos.\n\nCalcular la iluminacion antes de jugar?",
	"Calcular",
	"Jugar ahora",
	{ "Elige la carpeta de Quake 4 que contiene q4base/pak001.pk4.", "Selecciona Jedi Outcast, Jedi Academy o ambos.",
	  "Comprueba Jedi Outcast. GameData/base debe contener los archivos assets0, 1, 2 y 5 de este juego.",
	  "Comprueba Jedi Academy. GameData/base debe contener los archivos assets0, 1, 2 y 3 de este juego.",
	  "No se pudo guardar setup.cfg. Comprueba las rutas y los permisos de escritura.",
	  ( "No se pudo completar la instalacion. Comprueba el espacio libre en disco y los archivos originales del "
		"juego.\n"
		"Para mas detalles, consulta installer/jkx/logs/prepare.log." ) } };

const Catalog &Language( ) {
	SDL_Locale	 **locales = SDL_GetPreferredLocales( nullptr );
	const Catalog *text	   = &english;
	for ( int i = 0; locales && locales[ i ]; ++i ) {
		const char *language = locales[ i ]->language;
		if ( !SDL_strcmp( language, "en" ) ) {
			break;
		}
		if ( !SDL_strcmp( language, "de" ) ) {
			text = &german;
			break;
		}
		if ( !SDL_strcmp( language, "fr" ) ) {
			text = &french;
			break;
		}
		if ( !SDL_strcmp( language, "es" ) ) {
			text = &spanish;
			break;
		}
	}
	SDL_free( locales );
	return *text;
}

enum {
	QUAKE,
	OUTCAST,
	ACADEMY,
	MODEL,
	SCHEDULE = MODEL + 5,
	PRESET	 = SCHEDULE + 2,
	OPENER	 = PRESET + 3,
	SHARED	 = OPENER + 2,
	CANCEL	 = SHARED + 2,
	ACCEPT,
	COUNT
};

const char *const values[] = { "auto",	   "original", "span",	  "v3",	 "v4",	"loading", "background",
							   "gameplay", "balanced", "maximum", "jk2", "jk3", "no",	   "yes" };
const int		  width	   = 624;
const int		  height   = 456;

SDL_FRect Bounds( int index ) {
	if ( index < MODEL ) {
		return { 176, 77.0f + index * 31, 428, 26 };
	}
	if ( index < SCHEDULE ) {
		return { 176.0f + ( index - MODEL ) * 87, 207, 80, 26 };
	}
	if ( index < PRESET ) {
		return { 176.0f + ( index - SCHEDULE ) * 217, 241, 211, 26 };
	}
	if ( index < OPENER ) {
		return { 176.0f + ( index - PRESET ) * 145, 275, 138, 26 };
	}
	if ( index < CANCEL ) {
		return { 176.0f + ( index - OPENER ) % 2 * 217, index < SHARED ? 309.0f : 343.0f, 211, 26 };
	}
	return { index == CANCEL ? 322.0f : 468.0f, 403, 136, 33 };
}

void Color( SDL_Renderer *renderer, unsigned rgb ) {
	SDL_SetRenderDrawColor( renderer, ( rgb >> 16 ) & 255, ( rgb >> 8 ) & 255, rgb & 255, 255 );
}

void Label( SDL_Renderer *renderer, float x, float y, const char *label, unsigned rgb ) {
	Color( renderer, rgb );
	SDL_RenderDebugText( renderer, x, y, label );
}

void Plate( SDL_Renderer *renderer, SDL_FRect bounds, unsigned rgb ) {
	Color( renderer, rgb );
	for ( int i = 0; i < bounds.h; ++i ) {
		const float left  = bounds.x + SDL_max( 0, 6 - i );
		const float right = bounds.x + bounds.w - 1 - SDL_max( 0.0f, i + 7 - bounds.h );
		SDL_RenderLine( renderer, left, bounds.y + i, right, bounds.y + i );
	}
}

void Header( SDL_Renderer *renderer, const char *title, const char *hint ) {
	Color( renderer, 0x09131f );
	SDL_RenderClear( renderer );
	Plate( renderer, { 0, 0, width, 42 }, 0x183048 );
	Plate( renderer, { 0, 0, 8, 42 }, 0xffbe55 );
	SDL_SetRenderScale( renderer, 2, 2 );
	Label( renderer, 10, 7, title, 0xf3fbff );
	SDL_SetRenderScale( renderer, 1, 1 );
	Label( renderer, 20, 55, hint, 0xb6e5f5 );
}

void Draw( SDL_Renderer *renderer, const Catalog &text, idStr *const fields[], int focus ) {
	Header( renderer, text.title, text.folders );
	Label( renderer, 20, 176, text.hint, 0x9eb7ca );
	const char *rows[] = { "Quake 4",	  "Jedi Outcast", "Jedi Academy", text.textures,
						   text.schedule, text.preset,	  text.opener,	  text.shared };
	for ( int i = 0; i < COUNT; ++i ) {
		SDL_FRect box = Bounds( i );
		const int row = i < MODEL ? i : i < SCHEDULE ? 3 : i < PRESET ? 4 : i < OPENER ? 5 : i < SHARED ? 6 : 7;
		if ( i <= MODEL || i == SCHEDULE || i == PRESET || i == OPENER || i == SHARED ) {
			Label( renderer, 20, box.y + 9, rows[ row ], 0xebf6ff );
		}
		const bool disabled =
			( i >= OPENER && i < SHARED && fields[ 1 + i - OPENER ]->IsEmpty( ) ) ||
			( i >= SHARED && i < CANCEL &&
			  ( !fields[ 3 ]->Cmp( "original" ) || !cvarSystem->GetCVarBool( "jkx_enhancementAvailable" ) ) );
		const bool selected = !disabled && i >= MODEL && i < CANCEL && !fields[ row ]->Icmp( values[ i - MODEL ] );
		Plate( renderer, box, i == focus ? 0xffbe55 : selected ? 0x6adbf2 : 0x38536b );
		Plate( renderer, { box.x + 2, box.y + 2, box.w - 4, box.h - 4 },
			   disabled					 ? 0x09131f
			   : selected || i == ACCEPT ? 0x155f76
										 : 0x142539 );
		if ( i < MODEL ) {
			const char *path = fields[ i ]->c_str( );
			path += SDL_max( 0, fields[ i ]->Length( ) - 48 );
			while ( ( *path & 0xc0 ) == 0x80 ) {
				++path;
			}
			idStr caption = path == fields[ i ]->c_str( ) ? "" : "...";
			caption += *path ? path : text.browse;
			Label( renderer, box.x + 8, box.y + 9, caption.c_str( ), *path ? 0xe9f8ff : 0x91acbd );
		} else {
			const char *label = i == ACCEPT ? text.accept : i == CANCEL ? text.cancel : text.choices[ i - MODEL ];
			Label( renderer, box.x + ( box.w - SDL_strlen( label ) * 8 ) / 2, box.y + ( box.h - 8 ) / 2, label,
				   disabled ? 0x668099 : 0xf3fbff );
		}
	}
	SDL_RenderPresent( renderer );
}

// SDL may invoke the picker callback on a worker. Publish its copy to the
// event loop, which owns both the settings and the lifetime of the window.
struct Picker {
	SDL_AtomicInt ready;
	char		 *path;
};

void SDLCALL Picked( void *userdata, const char *const *files, int ) {
	Picker *picker = static_cast<Picker *>( userdata );
	picker->path   = files && files[ 0 ] ? SDL_strdup( files[ 0 ] ) : nullptr;
	SDL_SetAtomicInt( &picker->ready, 1 );
}

void UpdateSelection( Settings &settings ) {
	if ( settings.outcast.IsEmpty( ) != settings.academy.IsEmpty( ) ) {
		settings.opener = settings.outcast.IsEmpty( ) ? "jk3" : "jk2";
	}
	if ( !settings.model.Cmp( "original" ) || !cvarSystem->GetCVarBool( "jkx_enhancementAvailable" ) ) {
		settings.shared = "no";
	}
}

bool Run( SDL_Window *window, SDL_Renderer *renderer, Settings &settings, const Catalog &text ) {
	idStr			  *fields[] = { &settings.quake4,	&settings.outcast, &settings.academy, &settings.model,
									&settings.schedule, &settings.preset,  &settings.opener,  &settings.shared };
	const SDL_WindowID windowId = SDL_GetWindowID( window );
	int				   focus	= QUAKE;
	Picker			   picker	= { };
	bool			   picking	= false;
	bool			   closing	= false;
	bool			   redraw	= true;
	while ( true ) {
		if ( picking && SDL_GetAtomicInt( &picker.ready ) ) {
			if ( picker.path ) {
				*fields[ focus ] = picker.path;
				SDL_free( picker.path );
			}
			picking = false;
			redraw	= true;
		}
		if ( closing && !picking ) {
			return false;
		}
		if ( redraw ) {
			UpdateSelection( settings );
			const char *title = focus < MODEL && fields[ focus ]->Length( ) ? fields[ focus ]->c_str( ) : text.title;
			SDL_SetWindowTitle( window, title );
			Draw( renderer, text, fields, focus );
			redraw = false;
		}
		SDL_Event event;
		if ( !SDL_WaitEventTimeout( &event, 50 ) ) {
			continue;
		}
		if ( event.type == SDL_EVENT_QUIT ||
			 ( event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == windowId ) ) {
			closing = true;
			continue;
		}
		if ( picking || SDL_GetWindowFromEvent( &event ) != window ) {
			continue;
		}
		bool activate = false;
		if ( event.type == SDL_EVENT_WINDOW_EXPOSED || event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED ) {
			redraw = true;
		} else if ( event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT ) {
			SDL_FPoint point;
			SDL_RenderCoordinatesFromWindow( renderer, event.button.x, event.button.y, &point.x, &point.y );
			for ( int i = 0; i < COUNT; ++i ) {
				const SDL_FRect box = Bounds( i );
				if ( SDL_PointInRectFloat( &point, &box ) ) {
					focus	 = i;
					activate = true;
					break;
				}
			}
		} else if ( event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat ) {
			const SDL_Keycode key = event.key.key;
			if ( key == SDLK_ESCAPE ) {
				return false;
			}
			if ( key == SDLK_TAB || key == SDLK_LEFT || key == SDLK_RIGHT || key == SDLK_UP || key == SDLK_DOWN ) {
				const bool reverse =
					key == SDLK_LEFT || key == SDLK_UP || ( key == SDLK_TAB && ( event.key.mod & SDL_KMOD_SHIFT ) );
				focus = ( focus + ( reverse ? COUNT - 1 : 1 ) ) % COUNT;
			} else if ( focus < MODEL && ( key == SDLK_DELETE || key == SDLK_BACKSPACE ) ) {
				fields[ focus ]->Clear( );
			} else if ( key == SDLK_RETURN || key == SDLK_SPACE || key == SDLK_KP_ENTER ) {
				activate = true;
			}
			redraw = true;
		}
		if ( !activate ) {
			continue;
		}
		redraw = true;
		if ( focus >= CANCEL ) {
			return focus == ACCEPT;
		}
		if ( focus < MODEL ) {
			picking = true;
			SDL_SetAtomicInt( &picker.ready, 0 );
			SDL_ShowOpenFolderDialog( Picked, &picker, window,
									  fields[ focus ]->Length( ) ? fields[ focus ]->c_str( ) : nullptr, false );
		} else {
			*fields[ focus < SCHEDULE ? 3
					 : focus < PRESET ? 4
					 : focus < OPENER ? 5
					 : focus < SHARED ? 6
									  : 7 ] = values[ focus - MODEL ];
		}
	}
}

} // namespace

const char *RepairMessage( RepairReason reason ) {
	static const char *const messages[][ 4 ] = {
		{ "Invalid installation records", "Missing package", "Damaged package", "Conversion update required" },
		{ "Installationsdaten ungueltig", "Paket fehlt", "Paket beschaedigt", "Konvertierung aktualisieren" },
		{ "Installation invalide", "Paquet manquant", "Paquet endommage", "Conversion a mettre a jour" },
		{ "Datos de instalacion no validos", "Falta el paquete", "Paquete defectuoso", "Actualizar la conversion" } };
	const Catalog &text		= Language( );
	const int	   language = &text == &german ? 1 : &text == &french ? 2 : &text == &spanish ? 3 : 0;
	return messages[ language ][ static_cast<int>( reason ) ];
}

const char *SetupError( Error error ) {
	return Language( ).errors[ error ];
}

bool LocateSource( idStr &folder, bool academy ) {
	if ( !SDL_InitSubSystem( SDL_INIT_VIDEO ) ) {
		return false;
	}
	SDL_Window *window = SDL_GetKeyboardFocus( );
	SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_INFORMATION, Language( ).title,
							  SetupError( academy ? BAD_ACADEMY : BAD_OUTCAST ), window );
	Picker picker = { };
	SDL_ShowOpenFolderDialog( Picked, &picker, window, folder.IsEmpty( ) ? nullptr : folder.c_str( ), false );
	// Leave game events queued for the normal engine loop.
	while ( !SDL_GetAtomicInt( &picker.ready ) ) {
		SDL_PumpEvents( );
		SDL_Delay( 16 );
	}
	const bool selected = picker.path != nullptr;
	if ( selected ) {
		folder = picker.path;
		SDL_free( picker.path );
	}
	SDL_QuitSubSystem( SDL_INIT_VIDEO );
	return selected;
}

bool ValidChoices( const Settings &settings ) {
	const idStr *fields[] = { &settings.model, &settings.schedule, &settings.preset };
	const int	 limits[] = { MODEL, SCHEDULE, PRESET, OPENER };
	for ( int i = 0; i < 3; ++i ) {
		int choice = limits[ i ];
		while ( choice < limits[ i + 1 ] && fields[ i ]->Cmp( values[ choice - MODEL ] ) ) {
			++choice;
		}
		if ( choice == limits[ i + 1 ] ) {
			return false;
		}
	}
	return true;
}

namespace {

const int pageSize = 8;

SDL_FRect MapRow( int row ) {
	return { 20, 77.0f + row * 31, 584, 26 };
}

int RunMaps( SDL_Window *window, SDL_Renderer *renderer, const Catalog &text, const idStrList &names ) {
	const SDL_FRect previous = { 20, 335, 48, 33 };
	const SDL_FRect next	 = { 165, 335, 48, 33 };
	const SDL_FRect menu	 = { 468, 335, 136, 33 };
	const int		pages	 = ( names.Num( ) + pageSize - 1 ) / pageSize;
	int				selected = 0;
	bool			redraw	 = true;
	while ( true ) {
		const int page	= selected / pageSize;
		const int first = page * pageSize;
		const int rows	= SDL_min( pageSize, names.Num( ) - first );
		if ( redraw ) {
			Header( renderer, text.maps, text.hintMaps );
			for ( int i = 0; i < rows; ++i ) {
				const SDL_FRect box	   = MapRow( i );
				const bool		active = first + i == selected;
				Plate( renderer, box, active ? 0x155f76 : 0x142539 );
				Label( renderer, 30, box.y + 9, active ? ">" : "", 0xffbe55 );
				Label( renderer, 49, box.y + 9, names[ first + i ].Right( 68 ).c_str( ), 0xebf6ff );
			}
			Plate( renderer, menu, 0x183048 );
			Label( renderer, menu.x + ( menu.w - SDL_strlen( text.menu ) * 8 ) / 2, 347, text.menu, 0xebf6ff );
			if ( pages > 1 ) {
				Plate( renderer, previous, 0x183048 );
				Plate( renderer, next, 0x183048 );
				Label( renderer, 40, 347, "<", 0xffbe55 );
				Label( renderer, 185, 347, ">", 0xffbe55 );
				Label( renderer, 82, 347, va( "%d / %d", page + 1, pages ), 0xb6e5f5 );
			}
			SDL_RenderPresent( renderer );
			redraw = false;
		}
		SDL_Event event;
		if ( !SDL_WaitEvent( &event ) || event.type == SDL_EVENT_QUIT ) {
			return -1;
		}
		if ( SDL_GetWindowFromEvent( &event ) != window ) {
			continue;
		}
		int step = 0;
		if ( event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ) {
			return -1;
		} else if ( event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT ) {
			SDL_FPoint point;
			SDL_RenderCoordinatesFromWindow( renderer, event.button.x, event.button.y, &point.x, &point.y );
			for ( int i = 0; i < rows; ++i ) {
				const SDL_FRect box = MapRow( i );
				if ( SDL_PointInRectFloat( &point, &box ) ) {
					return first + i;
				}
			}
			if ( SDL_PointInRectFloat( &point, &menu ) ) {
				return -1;
			}
			if ( pages > 1 ) {
				step = SDL_PointInRectFloat( &point, &previous ) ? -1 : SDL_PointInRectFloat( &point, &next ) ? 1 : 0;
			}
		} else if ( event.type == SDL_EVENT_MOUSE_WHEEL && event.wheel.y != 0 ) {
			step = event.wheel.y > 0 ? -1 : 1;
		} else if ( event.type == SDL_EVENT_KEY_DOWN ) {
			const SDL_Keycode key = event.key.key;
			if ( key == SDLK_ESCAPE ) {
				return -1;
			}
			if ( key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE ) {
				return selected;
			}
			if ( key == SDLK_UP || key == SDLK_DOWN ) {
				selected = ( selected + ( key == SDLK_UP ? names.Num( ) - 1 : 1 ) ) % names.Num( );
			} else if ( key == SDLK_LEFT || key == SDLK_PAGEUP ) {
				step = -1;
			} else if ( key == SDLK_RIGHT || key == SDLK_PAGEDOWN ) {
				step = 1;
			}
		} else if ( event.type != SDL_EVENT_WINDOW_EXPOSED && event.type != SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED ) {
			continue;
		}
		if ( step ) {
			selected = ( ( page + pages + step ) % pages ) * pageSize;
		}
		redraw = true;
	}
}

int Dialog( Settings *settings, const char *error, const idStrList *names ) {
	Sys_SDL_ApplyVideoHintDefaults( );
	if ( !SDL_InitSubSystem( SDL_INIT_VIDEO ) ) {
		Sys_Printf( "%s\n", SDL_GetError( ) );
		return -1;
	}
	const Catalog &text	 = Language( );
	const char	  *title = names ? text.maps : text.title;
	SDL_Rect	   desktop		= { };
	const int	   dialogHeight = names ? 388 : height;
	const bool	   large = SDL_GetDisplayUsableBounds( SDL_GetPrimaryDisplay( ), &desktop ) && desktop.w >= width * 2 &&
						   desktop.h >= dialogHeight * 2 + 60;
	const float	   scale = large ? 2.0f : desktop.h > 0 && desktop.h < dialogHeight * 1.5f + 60 ? 1.0f : 1.5f;
	SDL_Window	  *window =
		SDL_CreateWindow( title, int( width * scale ), int( dialogHeight * scale ), SDL_WINDOW_RESIZABLE );
	SDL_Renderer *renderer = window ? SDL_CreateRenderer( window, nullptr ) : nullptr;
	int			  result   = -1;
	if ( renderer &&
		 SDL_SetRenderLogicalPresentation( renderer, width, dialogHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX ) ) {
		if ( error && *error ) {
			SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, text.title, error, window );
		}
		if ( names ) {
			result = RunMaps( window, renderer, text, *names );
		} else if ( Run( window, renderer, *settings, text ) ) {
			result = 0;
		}
	} else {
		SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, title, SDL_GetError( ), window );
	}
	SDL_DestroyRenderer( renderer );
	SDL_DestroyWindow( window );
	SDL_QuitSubSystem( SDL_INIT_VIDEO );
	return result;
}

} // namespace

bool ShowSetup( Settings &settings, const char *error ) {
	return Dialog( &settings, error, nullptr ) == 0;
}

int ChooseMap( const idStrList &names ) {
	return names.Num( ) ? Dialog( nullptr, nullptr, &names ) : -1;
}

namespace {
LoadingPresenter presenter;
const char		*openerName;
int				 overallTotal;
int				 overallDone;
float			 overallFraction;

struct ProgressWindow {
	SDL_Window	  *window;
	SDL_Renderer  *renderer;
	const Catalog *text;
	const char	  *title;
	idStr		   subject;
	Uint64		   start;
	Uint64		   nextDraw;
	bool		   installing;
	bool		   cancelled;
	bool		   restoreHiddenCursor;
};

ProgressWindow	progress;
const SDL_FRect cancelProgress = { 468, 135, 136, 30 };

// Keep unrelated input, window events and the process quit event in the
// queue. The engine is temporarily waiting on its worker on this thread.
bool SDLCALL KeepEngineEvent( void *, SDL_Event *event ) {
	if ( event->type == SDL_EVENT_QUIT ) {
		progress.cancelled = true;
		return true;
	}
	if ( SDL_GetWindowFromEvent( event ) != progress.window ) {
		return true;
	}
	if ( event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
		 ( event->type == SDL_EVENT_KEY_DOWN && event->key.key == SDLK_ESCAPE ) ) {
		progress.cancelled = true;
	} else if ( event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT ) {
		SDL_FPoint point;
		if ( SDL_RenderCoordinatesFromWindow( progress.renderer, event->button.x, event->button.y, &point.x,
											  &point.y ) &&
			 SDL_PointInRectFloat( &point, &cancelProgress ) ) {
			progress.cancelled = true;
		}
	}
	return false;
}
} // namespace

void SetLoadingPresenter( const char *map, LoadingPresenter callback ) {
	openerName = map;
	presenter  = callback;
}

void StartInstallSteps( int count ) {
	overallTotal	= count;
	overallDone		= 0;
	overallFraction = 0;
}

void AddInstallSteps( int count ) {
	if ( overallTotal ) {
		overallTotal += count;
	}
}

void CompleteInstallStep( ) {
	if ( overallDone < overallTotal ) {
		++overallDone;
		overallFraction = 0;
	}
}

void EndProgress( ) {
	if ( !progress.window ) {
		return;
	}
	if ( progress.restoreHiddenCursor ) {
		SDL_HideCursor( );
	}
	SDL_DestroyRenderer( progress.renderer );
	SDL_DestroyWindow( progress.window );
	progress.window	  = nullptr;
	progress.renderer = nullptr;
	SDL_QuitSubSystem( SDL_INIT_VIDEO );
}

static bool OpenProgress( const char *subject, bool baking, int materials, bool installing ) {
	EndProgress( );
	if ( presenter ) {
		progress.subject = materials ? Language( ).shared : baking ? Language( ).baking : Language( ).converting;
		return Progress( 0, 0 );
	}
	if ( cvarSystem->GetCVarBool( "r_hiddenWindow" ) ) {
		return true;
	}
	if ( !SDL_InitSubSystem( SDL_INIT_VIDEO ) ) {
		return false;
	}
	progress.text		= &Language( );
	progress.installing = installing;
	if ( installing ) {
		progress.title = progress.text->title;
	} else if ( materials > 0 ) {
		progress.title = progress.text->enhancing;
	} else {
		progress.title = baking ? progress.text->baking : progress.text->converting;
	}
	progress.subject = subject ? subject : "";
	progress.window	 = SDL_CreateWindow( progress.title, 936, overallTotal ? 336 : 276, SDL_WINDOW_RESIZABLE );
	if ( !progress.window ) {
		SDL_QuitSubSystem( SDL_INIT_VIDEO );
		return false;
	}
	// A temporary progress renderer must not replace the game's GL context.
	progress.restoreHiddenCursor = !SDL_CursorVisible( );
	SDL_ShowCursor( );
	progress.renderer = SDL_CreateRenderer( progress.window, "software" );
	if ( !progress.renderer || !SDL_SetRenderLogicalPresentation( progress.renderer, width, overallTotal ? 224 : 184,
																  SDL_LOGICAL_PRESENTATION_LETTERBOX ) ) {
		EndProgress( );
		return false;
	}
	progress.cancelled = false;
	progress.start	   = SDL_GetTicks( );
	progress.nextDraw  = 0;
	if ( !Progress( 0, materials ) ) {
		EndProgress( );
		return false;
	}
	if ( installing ) {
		// Show the first real item immediately, even before a long export.
		progress.nextDraw = 0;
	}
	return true;
}

bool BeginProgress( const char *map, bool baking, int materials ) {
	return OpenProgress( map, baking, materials, false );
}

bool BeginVerification( ) {
	return OpenProgress( Language( ).verify, false, 0, true );
}

bool BeginSharedProgress( ) {
	return OpenProgress( Language( ).shared, false, 1, false );
}

bool BeginInstallProgress( const char *title ) {
	if ( title && !idStr::Cmp( title, "jk2" ) ) {
		return OpenProgress( "Jedi Outcast", false, 0, true );
	}
	if ( title && !idStr::Cmp( title, "jk3" ) ) {
		return OpenProgress( "Jedi Academy", false, 0, true );
	}
	return false;
}

bool Progress( int step, int total, const char *item ) {
	if ( presenter ) {
		return presenter( openerName, step, total, item && *item ? item : progress.subject.c_str( ), overallDone,
						  overallTotal );
	}
	if ( !progress.window ) {
		return true;
	}
	SDL_PumpEvents( );
	SDL_FilterEvents( KeepEngineEvent, nullptr );
	const Uint64 now = SDL_GetTicks( );
	if ( progress.cancelled || ( now < progress.nextDraw && ( total <= 0 || step < total ) ) ) {
		return !progress.cancelled;
	}
	progress.nextDraw		= now + 100;
	SDL_Renderer  *renderer = progress.renderer;
	const Catalog &text		= *progress.text;
	Header( renderer, progress.title, progress.subject.Right( 71 ).c_str( ) );
	if ( item && *item ) {
		// Installation items include a byte count and a potentially long path.
		const idStr value = item;
		const idStr line  = progress.installing && value.Length( ) > 71 ? value.Left( 34 ) + "..." + value.Right( 34 )
																		: value.Right( 71 );
		Label( renderer, 20, 118, line.c_str( ), 0xb6e5f5 );
	}
	Plate( renderer, { 20, 84, 584, 23 }, 0x183048 );
	if ( total > 0 ) {
		const int	completed = SDL_clamp( step, 0, total );
		const float fraction  = static_cast<float>( completed ) / total;
		if ( fraction > 0 ) {
			Plate( renderer, { 20, 84, SDL_max( 12.0f, 584 * fraction ), 23 }, 0x155f76 );
		}
		const char *label = va( "%d%%  %d / %d", static_cast<int>( 100 * fraction ), completed, total );
		Label( renderer, ( width - SDL_strlen( label ) * 8.0f ) * 0.5f, 92, label, 0xebf6ff );
	} else {
		const float offset = static_cast<float>( ( now - progress.start ) % 2000 ) / 1000;
		Plate( renderer, { 20 + 500 * ( offset > 1 ? 2 - offset : offset ), 84, 84, 23 }, 0x155f76 );
	}
	if ( overallTotal ) {
		// Subtasks can restart their counters, e.g. geometry followed by lighting.
		if ( total > 0 ) {
			const float fraction = static_cast<float>( SDL_clamp( step, 0, total ) ) / total;
			overallFraction		 = SDL_max( overallFraction, fraction );
		}
		const float ratio = SDL_min( 1.0f, ( overallDone + overallFraction ) / overallTotal );
		Plate( renderer, { 20, 181, 584, 23 }, 0x183048 );
		if ( ratio > 0 ) {
			Plate( renderer, { 20, 181, SDL_max( 12.0f, 584 * ratio ), 23 }, 0x815323 );
		}
		const char *summary = va( "%s  %d / %d", text.overall, SDL_min( overallTotal, overallDone + 1 ), overallTotal );
		Label( renderer, ( width - SDL_strlen( summary ) * 8.0f ) * 0.5f, 189, summary, 0xf3fbff );
	}
	const int seconds = static_cast<int>( ( now - progress.start ) / 1000 );
	Label( renderer, 20, 146, va( "%s  %02d:%02d", text.elapsed, seconds / 60, seconds % 60 ), 0xb6e5f5 );
	Plate( renderer, cancelProgress, 0x183048 );
	Label( renderer, cancelProgress.x + ( cancelProgress.w - SDL_strlen( text.cancel ) * 8 ) / 2, 146, text.cancel,
		   0xffbe55 );
	SDL_RenderPresent( renderer );
	return true;
}

bool AskBake( const char *map ) {
	const Catalog				  &text		 = Language( );
	const SDL_MessageBoxButtonData buttons[] = { { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, text.skip },
												 { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, text.bake } };
	const SDL_MessageBoxData	   dialog	 = {
		SDL_MESSAGEBOX_INFORMATION, SDL_GetKeyboardFocus( ), map, text.bakePrompt, 2, buttons, nullptr };
	int choice = 0;
	return SDL_ShowMessageBox( &dialog, &choice ) && choice == 1;
}

} // namespace jkxSetup
#endif

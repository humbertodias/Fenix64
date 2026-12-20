/*
 *  Fenix - Videogame compiler/interpreter
 *  Current release       : FENIX - PROJECT 1.0 - R 0.82
 *  Last stable release   : 
 *  Project documentation : http://fenix.divsite.net
 *
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software 
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA
 *
 *  Copyright © 1999 José Luis Cebrián Pagüe
 *  Copyright © 2002 Fenix Team
 *
 */

/*
 * FILE        : main.c
 * DESCRIPTION : Main entry point for FXI
 *
 * HISTORY:	0.81 - Removed -w option
 *
 */

/*
 * INCLUDES
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "console_utf8.h"
#include <SDL_version.h>
#if SDL_MAJOR_VERSION >= 2
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>
#include "fxi.h"
#ifdef FENIX_LIBRETRO
#include "bridge.h"
#endif
#include "font.h"
#include "dcb.h"


/*
 *  GLOBAL VARIABLES
 */

int debug = 0 ;		/* EXTERN defined in fxi.h */
int fxi   = 0 ;		/* EXTERN defined in fxi.h */

extern int full_screen, double_buffer ;

/*
 *  FUNCTION : do_exit
 *
 *  Exits from the program cleanly ending operations
 *
 *  PARAMS:
 *      INT n: ERROR LEVEL to return to OS
 *
 *  RETURN VALUE: 
 *      No value
 *
 */

void
do_exit(int n)
{
#ifdef FENIX_LIBRETRO
	fenix_finish();
#else
	if (keytab_initialized) keytab_free() ;	
	if (selected_joystick!=NULL) SDL_JoystickClose(selected_joystick) ;
#if SDL_MAJOR_VERSION >= 2
	gr_video_quit() ;
#endif
	SDL_Quit() ;
	exit(n) ;
#endif
}

/*
 *  FUNCTION : main
 *
 *  Main function for FXI
 *
 *  PARAMS:
 *      INT n: ERROR LEVEL to return to OS
 *
 *  RETURN VALUE: 
 *      No value
 *
 */

#ifdef FENIX_LIBRETRO
int fenix_main(int argc, char **argv)
#else
int main (int argc, char **argv)
#endif
{
	char * filename = 0 ;
	char dcbname[2048] ;
	INSTANCE * mainproc_running ;
	int i, j ;
	int norun = 0 ;
	SDL_version sdl_version ;
	Uint32 sdl_flags = SDL_INIT_VIDEO | SDL_INIT_JOYSTICK ;
	char * ptr ;

    gr_con_printf ("\xAC" "15" VERSION) ;

	/* Find out if we are calling fxi.exe or whatever.exe */
 	ptr = argv[0] + strlen(argv[0]) ;
 	while (ptr > argv[0] && ptr[-1] != '\\' && ptr[-1] != '/') 
 		ptr-- ;
 	fxi = (strncmp(ptr,"fxi",3) == 0) || (strncmp(ptr,"FXI",3) == 0) ;
 
	/* Init RAND generator */
	srand (time(NULL)) ;

	/* Init SDL info */
#if SDL_MAJOR_VERSION >= 2
	SDL_SetMainReady() ;
#else
	sdl_flags |= SDL_INIT_CDROM ;
#endif
#ifdef FENIX_LIBRETRO
	if (fenix_init_sdl(sdl_flags, SDL_HINT_VIDEODRIVER) < 0) {
#else
	if (SDL_Init(sdl_flags) < 0) {
#endif
		console_printf ("SDL Init Error: %s\n", SDL_GetError()) ;
		do_exit(1) ;
	}

	if (fxi) {
		/* we are calling FXI.EXE */
#if SDL_MAJOR_VERSION >= 2
		SDL_GetVersion(&sdl_version) ;
#else
		sdl_version = *SDL_Linked_Version() ;
#endif
		gr_con_printf ("\xAC" "14SDL: %d.%d.%d (DLL loaded: %d.%d.%d)", 
				SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_PATCHLEVEL,
				sdl_version.major, sdl_version.minor, sdl_version.patch) ;
	}

	SDL_JoystickEventState (SDL_ENABLE) ;

 	if (!fxi) {
		/* calling WHATEVER.EXE must guess DCB/DAT filename */
 		filename = ptr ;
 		while (*ptr != '.') ptr++ ;
 		*ptr = 0 ;
	} else {
		/* Calling FXI.EXE so we must get all command line params */
		for (i = 1 ; i < argc ; i++) {
			if (strcmp(argv[i], "-gp2x") == 0) {
				dcb_allow_gp2x = 1 ;
				memmove (&argv[i], &argv[i+1], sizeof(*argv) * (argc-i)) ;
				argc-- ;
				i-- ;
			} else if (argv[i][0] == '-') {
				j = 1 ;
				while (argv[i][j]) {
#ifdef DEBUG
					if (argv[i][j] == 'd') debug = 1 ;
#endif
					if (argv[i][j] == 'r') norun = 1 ;
					//if (argv[i][j] == 'b') double_buffer = 1 ;
					if (argv[i][j] == 'f') enable_filtering = 1 ;
					if (argv[i][j] == 'i') {
						if (argv[i][j+1] == 0) {
							if (i == argc-1)
								gr_error ("You must provide a directory") ;
							file_addp (argv[i+1]);
							i++ ;
							break ;
						}
						file_addp (argv[i]+j+1) ;
						break ;
					}
					j++ ;
				}
			} else {
				if (!filename) {
					filename = argv[i] ;
					memmove (&argv[i], &argv[i+1], sizeof(*argv) * (argc-i)) ;
					argc-- ;
					i-- ;
				}
			}
		}

		if (!filename) {
			gr_error (VERSION "\nCopyright(C) 2002 Fenix Team\nCopyright (C)1999 Jose Luis Cebrian\n"
				"Fenix comes with ABSOLUTELY NO WARRANTY; see COPYING for details\n\n"
				"Usage: %s [options] file.dcb\n\n"
#ifdef DEBUG
				"   -d       Activate DEBUG mode\n"
#endif
//				"   -w       Execute in WINDOWED mode\n"
				"   -f       16bpp Filter ON (only 16bpp color mode)\n"
				"   -gp2x    Allow DCB v2 from Fenix 0.84 for GP2X\n"
//				"   -b       Double buffer ON\n\n"
				"This program is free software dsitributed under.\n\n"
				"GNU General Public License published by Free Software Foundation.\n"
				"Permission granted to distribute and/or modify as stated in the license\n"
				"agreement (GNU GPL version 2 or later).\n"
				"See COPYING for license details.\n",
				argv[0]) ;
			return 0 ;
		}
	}

	/* Initialization (modules needed before dcb_load) */

	gprof_init () ;
	string_init () ;
	init_c_type() ;
	
	/* Init application title for windowed modes */
	if (strlen(filename) > sizeof(dcbname) - 5) return 1 ;
	strcpy (dcbname, filename) ;
	apptitle = strdup(filename) ;

	if (!file_exists(dcbname))
	{
		/* Hack: con FXI renombrado, se permite que el fichero
		 * de datos tenga una extensión .DAT en vez de .DCB */

 		if (!fxi)
 		{
 			strcat (dcbname, ".dat") ;
 			if (!file_exists(dcbname))
 			{
 				strcpy (dcbname, filename) ;
 				strcat (dcbname, ".dcb") ;
 			}
 		}
 		else
 		{
 			strcat (dcbname, ".dcb") ;
 		}
	}

	if (!dcb_load (dcbname))
		return -1 ;

	/* If the dcb is not in debug mode, switch off the profiler */

	if (dcb.NID == 0)
		gprof_toggle();

	/* Initialization (modules needed after dcb_load) */
	
	fnc_init();
	#ifdef MMX_FUNCTIONS
		MMX_init();
	#endif

	grlib_init () ;
	sysproc_init () ;
	gr_font_systemfont (default_font);

	if (argc > 32) argc = 32 ;
	for (i = 0 ; i < argc ; i++)
	{
		int * ptr = &GLODWORD(ARGV_TABLE+i*4) ;
		*ptr = string_new(argv[i]) ;
		string_use (*ptr) ;
	}
	GLODWORD(ARGC) = argc-1 ;

	if (mainproc)
	{
		mainproc_running = instance_new (mainproc, 0) ;
#ifdef FENIX_LIBRETRO
		fenix_start();
#endif
		instance_go_all () ;
	}

	//if (cd_playing()) cd_stop() ;
	//string_dump() ;
	//gprof_dump ("profile.txt");

	do_exit(0);
	return 0;
}


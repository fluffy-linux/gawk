/*
 * debugload.c - loading of the debugger.
 *
 * This file is part of GAWK, the GNU implementation of the
 * AWK Programming Language.
 *
 * GAWK is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * GAWK is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA
 */

/*
 * The debugger, debug.c and command.y, which alone needs readline, is not in
 * gawk but in a library that gawk opens for --debug, so that gawk can be
 * installed without either.  The library defines the functions that this file
 * defines for gawk, by the same names, and uses gawk's own functions and
 * variables, which gawk exports for it (debugger.list, in Makefile.am).
 */

#include "awk.h"

#include <dlfcn.h>

#define DEBUGGER "libgawk-debugger.so"

/*
 * List the library in an ELF note, so that what packages gawk can tell without
 * running it; see
 * https://uapi-group.org/specifications/specs/elf_dlopen_metadata/.
 */
#ifdef __ELF__
#define DLOPEN_NOTE \
	"[{\"feature\":\"debugger\",\"description\":\"gawk --debug\"," \
	"\"priority\":\"recommended\",\"soname\":[\"" DEBUGGER "\"]}]"
static const struct {
	uint32_t namesz, descsz, type;
	char name[4];
	char desc[(sizeof DLOPEN_NOTE + 3) / 4 * 4];
} dlopen_note
	__attribute__ ((used, section (".note.dlopen"), aligned (4)))
	= { 4, sizeof DLOPEN_NOTE, 0x407c0c0a, "FDO", DLOPEN_NOTE };
#endif

static int (*debugger_prog)(INSTRUCTION *pc);
static void (*debugger_frame_popped)(void);

/* debugger_function --- the address of the debugger's function NAME */

static void *
debugger_function(void *debugger, const char *name)
{
	void *address = debugger != NULL ? dlsym(debugger, name) : NULL;

	if (address == NULL)
		fatal(_("the debugger is not available: %s"), dlerror());
	return address;
}

/* init_debug --- load the debugger and register its exec hooks */

void
init_debug()
{
	void *debugger = dlopen(DEBUGGER, RTLD_NOW);
	void (*debugger_init)(void) = debugger_function(debugger, "init_debug");

	debugger_prog = debugger_function(debugger, "debug_prog");
	debugger_frame_popped = debugger_function(debugger, "frame_popped");
	debugger_init();
}

/* debug_prog --- debugger entry point */

int
debug_prog(INSTRUCTION *pc)
{
	return debugger_prog(pc);
}

/* frame_popped --- tell the debugger that a function returned */

void
frame_popped()
{
	debugger_frame_popped();
}

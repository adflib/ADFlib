/*
 *  unadf - an unzip-like utility for Amiga disk images (ADF)
 *
 *  Copyright (C) 1999-2018 Laurent Clevy
 *                2019      Stuart Caie
 *                2023      Stuart Caie, Tomasz Wolak
 *                2024-2026 Tomasz Wolak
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
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, see <https://www.gnu.org/licenses/>.
 *
 */

#define _POSIX_C_SOURCE 200809L

#include "unadf_path.h"

#include "unadf_arg.h"
#include "unadf_fs.h"
#include "unadf_util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef WIN32
#  if defined _MSC_VER
#    define strcasecmp _stricmp
#  endif
#else
#  include <strings.h>
#endif  // WIN32

static void fix_win32_path( char *const name );


/* combines path and file to "path/file", or just "file" if path is blank */
char * join_path( const char *const path,
                  const char *const file )
{
    char *const newpath = malloc(strlen(path) + strlen(file) + 2);
    if (!newpath) {
        print_error( args.adf_file );
        exit(1);
    }
    sprintf(newpath, "%s%s%s", path, *path ? "/" : "", file);
    return newpath;
}

/* creates a suitable output filename from the amiga filename */
char * output_name( const char *const path,
                    const char *const name )
{
    /*         maybe                              maybe
                 |                                  |
       (extract_dir + "/") + (path + "/") + name + "_" + "\0"
                      +1             +1            +1     +1   -> length +4 */
    size_t dirlen = ( args.extract_dir ? strlen( args.extract_dir ) : 0 );
    const size_t outbuflen = dirlen + strlen(path) + strlen(name) + 4;
    char *const out = malloc( outbuflen );
    memset( out, 0, outbuflen );
    if (!out) {
        print_error( args.adf_file );
        exit(1);
    }

    /* copy user's extract directory, if needed */
    if (dirlen) {
        strcpy(out, args.extract_dir );
        if ( out[ dirlen - 1 ] != '/' ) {
            out[ dirlen++ ] = '/';
            out[ dirlen ] = '\0';
        }
    }

    /* append amiga path (in the volume) and name,
       then (if necessary/requested) update it */
    char *const outpath_amiga = &out[ dirlen ];
    if ( path && *path ) {
        strcpy( outpath_amiga, path );
        if ( outpath_amiga[ strlen( outpath_amiga ) - 1 ] != '/' )
            strcat( outpath_amiga, "/" );
    }
    strcat( outpath_amiga, name );

    char *const out_orig = strdup( out );
    if ( out_orig == NULL ) {
        free( out );
        print_error( args.adf_file );
        exit(1);
    }

    /* alter paths that are a problem for Windows */
    if ( args.win32_mangle )
        // mangle only amiga part of the path (not user-provided parameter)
        fix_win32_path( outpath_amiga );

    /* search for "../" and change to "xx" to stop directory traversal */
    for ( char *o = &out[ dirlen ]; *o; o++ ) {
        if (o[0] == '.' && o[1] == '.' && (o[2] == '/' || o[2] == '\\')) {
            o[0] = o[1] = 'x';
            o += 2;
        }
    }

    if ( strcmp( out_orig, out ) != 0 ) {
        fprintf(stderr, "Warning - pathname altered: '%s' -> '%s'\n", out_orig, out );
    }
    free( out_orig );

    return out;
}


/* alter file- and directory names that would cause problems on Windows:
 * https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file
 * 1. replace characters : * " ? < > | / \ and chars 1-31 with underscore
 * 2. replace any trailng dot or space with underscore (breaks Windows File Explorer)
 * 3. if filename is CON PRN AUX NUL COM[1-9] LPT[1-9], regardless of case or
 *    extension, insert an underscore (vestiges of CP/M retained by Windows)
 *
 * In this last case, the name will be _extended_ by 1 character!
 *
 * More info on this:
 *  https://stackoverflow.com/questions/1976007/what-characters-are-forbidden-in-windows-and-linux-directory-names
 *
 * Note that the forbidden characters for names on Amiga filesystems are
 * (more info: https://adflib.github.io/FAQ/adf_info.html#p42 ):
 *   - slash ("/") - path elements separator (like in Unix)
 *   - colon (":") - volume name designator (eg. df0:, dh1: etc.)
 * so, normally, these characters should not be an issue.
 * However, there can be some "hacked" disks, which may contain forbidden names...
 */

void fix_win32_name( char *const name )
{
    replace_win32_forbidden_characters( name );
    change_win32_reserved_names( name );
}

void replace_win32_forbidden_characters( char *const name )
{
    /* work forwards through name, replacing forbidden characters */
    unsigned char *o;
    for (o = (unsigned char *) name; *o; o++) {
        if (*o < 32   || *o == ':' || *o == '*' || *o == '"' || *o == '?' ||
            *o == '<' || *o == '>' || *o == '|' || *o == '/' || *o == '\\')
        {
            *o = '_';
        }
    }
    /* work backwards through name, replacing forbidden trailing chars */
    for (o--; o >= (unsigned char *) name && (*o == '.' || *o == ' '); o--) {
       *o = '_';
    }
}

/* the name, if changed, is _extended_ by 1 character(!),
   the memory space for that must be available(!!!) */
void change_win32_reserved_names( char *const name )
{
    /* temporarily remove file extension */
    char *const ext = strrchr(name, '.');
    if (ext) {
        *ext = '\0';
    }

    /* is the name (excluding extension) a reserved name in Windows? */
    const char *const reserved_names[] = {
        "CON", "PRN", "AUX", "NUL",
        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
    };
    for (unsigned int i = 0; i < sizeof(reserved_names)/sizeof(char **); i++) {
       if (strcasecmp(reserved_names[i], name) == 0) {
           if (ext) {
               /* restore extension and insert underscore, PRN.txt -> PRN_.txt */
               *ext = '.';
               memmove(&ext[1], ext, strlen(ext) + 1);
               *ext = '_';
           }
           else {
               /* no extension: append underscore, e.g. CON -> CON_ */
               char *o = &name[ strlen(name) ];
               *o++ = '_';
               *o++ = '\0';
           }
           return;
       }
    }

    /* not a reserved name, restore file extension */
    if (ext) {
        *ext = '.';
    }
}

/* must by called on the original amiga path (before changing path separator
   to the system one (ie. before changing '/' to '\' on Windows) */
static void fix_win32_path( char *const path )
{
    for ( char *name = path; name; ) {
        char *nextsep = strchr( name, '/' );
        if ( nextsep ) {
            *nextsep = '\0';
            fix_win32_name( name );
            *nextsep = '/';
            name = nextsep + 1;
        } else {
            fix_win32_name( name );
            break;
        }
    }
}

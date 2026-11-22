/* ------------------------------------------------------------ */
/*
HTTrack Website Copier, Offline Browser for Windows and Unix
Copyright (C) 1998-2026 Xavier Roche and other contributors

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see <http://www.gnu.org/licenses/>.

Important notes:

- We hereby ask people using this source NOT to use it in purpose of grabbing
emails addresses, or collecting any other private information on persons.
This would disgrace our work, and spoil the many hours we spent on it.

Please visit our Website: http://www.httrack.com
*/

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

#ifdef _WIN32
# define WIN32_LEAN_AND_MEAN
# include <windows.h>
# ifndef PATH_MAX
#  define PATH_MAX MAX_PATH
# endif
#else
# include <limits.h>
#endif


/**
 * Pure functions that don't rely on httrack
 * library. May still rely on the stdlib.
 * 
 * They are not pure in the sense that they
 * are idempotent, but in that you can compile
 * this file without having to compile all
 * the rest of the library.
 *
 * Author: Yvo Talvet
 */
//#define safe_path(size, buf, ...) (\
//((buf[0]=0), /* verifie les chaines "toto" */\
//static_assert(strlen(buf) > 1), /*verifie "" */  \
//static_assert(buf[0] == 0), /*seul "\0" pourrait passer ce test, mais c'est improbable vu qu'on est les seuls a utiliser cette fonction */  \
//safe_path_(size, buf, #__VA_ARGS__, __VA_ARGS__)))

char * sizeof_voidstar = (char[]){sizeof(void*) + '0'};

/** Cree des chemins pour chercher ou sauvegarder des fichiers en local,
 on veut des \ sur DOS et dérivés, / sur le reste, etc. */
#define safe_path(size, buf, ...) do { \
 static_assert(sizeof (buf) > sizeof(void*), "to keep from array decay, please provide an array buffer at least sizeof(void*)"); \
 (buf)[0]=0; /* extra protection against string litterals and bufers we cant write into */ \
 safe_path_((size), (buf), #__VA_ARGS__, __VA_ARGS__); } while (0)
static int safe_path_(int size, char buf[static size], char* args, ...) {
  assert(size <= PATH_MAX && "buffer trop grand");
  
  /// On vérifie d'abord que les fragments de chemin sont correctement
  /// formatés
  va_list va;
  va_start(va, args);
  {
    char *cur, *name, *prec;
    
    prec = NULL, cur = args;
    while((cur = strchr(cur, ','), cur?cur++:0)) {
      name = va_arg(va, char*);
      assert(name && "null path?");
      
      if(prec != NULL && (name[0] == '/' || name[0] == '\\')) {
        assert(0 && "Il faut mettre les / a la fin");
      }
      prec = cur;
    }
  }
  
  va_start(va, args);
  int written = vsnprintf(buf, size, "%s%s", va);
  va_end(va);
  assert(written < size && "string too long, malicious ?");
  int do_dos;
  do_dos = 0;
#if HTS_DOSNAME
  do_dos = 1
#endif
  if(do_dos) {
    char *c;
    c = buf;
    while((c = strchr(c, '/'))) { // apparently strchr is simd optimized
      *c = '\\'; // Unix-to-DOS style
    }
  } else {
    char *c;
    c = buf;
    while((c = strchr(c, '\\'))) { // apparently strchr is simd optimized
      *c = '/'; // Unix-to-DOS style
    }
  }

  return 0;
}

static char buf[PATH_MAX], too_long[PATH_MAX*2], too_short[10];
static char small[4];
static char const const_array[14];

static
int testing() {
  
  safe_path(sizeof buf, buf, "toto", "/tata");
  
  puts(buf);
  
#if defined(THIS_SHOULD_NOT_COMPILE)
  safe_path(sizeof const_array, const_array, "toto", "/tata");
  char*c;
  safe_path(123, c, "");
  safe_path(123, "foo", "");
#endif
  
  return 0;
}

#ifdef TESTING
int main() {
  return testing();
}
#endif


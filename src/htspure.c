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
#include <ctype.h>

#ifdef _WIN32
# define WIN32_LEAN_AND_MEAN
# include <windows.h>
# ifndef PATH_MAX
#  define PATH_MAX MAX_PATH
# endif
#else
# include <limits.h>
#endif

#if !defined(__STDC_VERSION__) || !__STDC_VERSION__ < 201112L
#define static_assert(exp, message) assert((exp) && message)
#endif

#include "htspure.h"

/**
 * Pure functions that don't rely on httrack
 * library. May still rely on the stdlib.
 * 
 * They are not pure in the sense that they
 * are idempotent, but in that you can compile
 * this file without having to compile all
 * the rest of the library. Idealy they should
 * not be prefixed with `hts_` since they are
 * general purpose, eg "pure"
 *
 * Author: github.com/meithal
 */


/** ============ PATHING  =================*/

#define _X(code, message)   [code] = message,

static const char* s_safe_path_error_messages[]= {
  _SAFE_PATH_ERRORS
};
#undef _X
#undef _SAFE_PATH_ERRORS


//#define safe_path(size, buf, ...) (\
//((buf[0]=0), /* verifie les chaines "toto" */\
//static_assert(strlen(buf) > 1), /*verifie "" */  \
//static_assert(buf[0] == 0), /*seul "\0" pourrait passer ce test, mais c'est improbable vu qu'on est les seuls a utiliser cette fonction */  \
//safe_path_(size, buf, #__VA_ARGS__, __VA_ARGS__)))

/* Avoid stupid DOS system folders/file such as 'nul' */
/* Based on linux/fs/umsdos/mangle.c */
static const char *hts_tbdev[] = {
  "/prn", "/con", "/aux", "/nul",
  "/lpt1", "/lpt2", "/lpt3", "/lpt4",
  "/com1", "/com2", "/com3", "/com4",
  "/clock$",
  "/emmxxxx0", "/xmsxxxx0", "/setverxx",
  ""
};

/** Cree des chemins pour chercher ou sauvegarder des fichiers en local,
 on veut des \ sur DOS et dérivés, / sur le reste, etc.
 
 Retourne le nombre de caracteres ecrit dans le buffer
 Les erreurs sont passées
 */
#define safe_path(error, size, buf, ...) do { \
 static_assert(sizeof (buf) > sizeof(void*), "to keep from array decay, please provide an array buffer at least sizeof(void*)"); \
 assert((buf)[0]==0);  /* Document that we need a clean buffer */ \
 (buf)[0] = 0; /* extra protection against string litterals and other buffers we cant write into */ \
 safe_path_((error), (size), (buf), #__VA_ARGS__, __VA_ARGS__); } while (0)
static int safe_path_(SAFE_PATH_ERROR_CODES * error, int size, char buf[static size], char* args, ...) {
  assert(size <= PATH_MAX && "buffer trop grand");
  
  int written, nb_args;
  *error = SAFE_PATH_ERROR_OK;
  
  written = 0;
  nb_args = 0;
  
  /// On vérifie d'abord que les fragments de chemin sont correctement
  /// formatés
  va_list va;
  va_start(va, args);
  {
    char *cur, *name, *prec;
    
    cur = args;
    do {
      
      name = va_arg(va, char*);
      
      assert(name && "null path?");
      if(name == NULL) {
        *error = SAFE_PATH_NO_PATH_GIVEN;
        goto fail;
      }
      /// We can safely do name[0] now
      
      if(name[0] == 0) {
        assert("empty path");
        *error = SAFE_PATH_EMPTY;
        goto fail;
      }
      /// We can assume path len is at least 1
      char* c;
      c = name;
      while(*c++) {
        /// On vire tous les caracteres non imprimables,
        /// On a deja géré les \0 avant
        if(!isgraph(c[-1])) {
          assert("dubius caracter");
          *error = SAFE_PATH_NONPRINT;
          goto fail;
        }
        //if()
      }
      
      
      /// ca nous evite
      
      nb_args ++;
      if(nb_args > 1) { /// on autorise les slash uniquement sur le premier fragment
        if((name[0] == '/' || name[0] == '\\')) {
          assert(0 && "Il faut mettre les / a la fin");
          *error = SAFE_PATH_NO_ENDING_SLASH;
          goto fail;
        }
      }
      
      if(name[0] == '.' && name[1]) {
        assert("Pas de chemins relatifs.");
        *error = SAFE_PATH_RELATIVE;
        goto fail;
      }
      
    } while(cur && (cur = strchr(cur, ','), cur?cur++:0));
  }
  
  va_start(va, args);
  written += vsnprintf(buf, size, "%s%s", va);
  va_end(va);
  assert(written < size && "string too long, malicious ?");
  if(written >= size) {
    *error = SAFE_PATH_TRUNCATION;
    goto fail;
  }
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
  
  if(0)
    fail:;
  
  return written;
}

#define ERR(code) s_safe_path_error_messages[(code)]
#define assert_test(error, exp) do {if(!(exp)) {fputs(ERR(error), stderr); return 1;}} while(0)


#if !defined(HTS_TESTING_PURE)
static
#endif
int hts_testing_pure() {
  static char buf[PATH_MAX], too_long[PATH_MAX*2], too_short[10];
  static char small[4];
  static char const const_array[14];
  
  SAFE_PATH_ERROR_CODES error;

  safe_path(&error, sizeof buf, buf, "toto/", "tata");
  
  assert_test(error, error == SAFE_PATH_ERROR_OK && strcmp(buf, "toto/tata") == 0);
  
  safe_path(&error, sizeof buf, buf, NULL);
  assert_test(error, error == SAFE_PATH_NO_PATH_GIVEN);
  
  safe_path(&error, sizeof buf, buf, "toto", "./tata");
  
#if defined(THIS_SHOULD_NOT_COMPILE)
  safe_path(sizeof const_array, const_array, "toto", "/tata");
  char*c;
  safe_path(123, c, "");
  safe_path(123, "foo", "");
#endif
  
  return 0;
}

#ifdef HTS_TESTING
int main() {
  return hts_testing_pure();
}
#endif

#undef ERR

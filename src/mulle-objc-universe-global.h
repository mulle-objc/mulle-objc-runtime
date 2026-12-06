//
//  mulle-objc-universe-global.h
//  mulle-objc-runtime
//
//  Copyright (c) 2018 Nat! - Mulle kybernetiK.
//  Copyright (c) 2016 Codeon GmbH.
//  All rights reserved.
//
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//
//  Redistributions of source code must retain the above copyright notice, this
//  list of conditions and the following disclaimer.
//
//  Redistributions in binary form must reproduce the above copyright notice,
//  this list of conditions and the following disclaimer in the documentation
//  and/or other materials provided with the distribution.
//
//  Neither the name of Mulle kybernetiK nor the names of its contributors
//  may be used to endorse or promote products derived from this software
//  without specific prior written permission.
//
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.
//
#ifndef mulle_objc_universe_global_h__
#define mulle_objc_universe_global_h__

#include "include.h"

#include "mulle-objc-universe-struct.h"


// why is this here ??
#ifdef MULLE__OBJC__RUNTIME_BUILD
# define MULLE_OBJC_RUNTIME_GLOBAL    MULLE_C_GLOBAL
#else
# if defined( MULLE_OBJC_RUNTIME_INCLUDE_DYNAMIC) || (defined( MULLE_INCLUDE_DYNAMIC) && ! defined( MULLE_OBJC_RUNTIME_INCLUDE_STATIC))
#  define MULLE_OBJC_RUNTIME_GLOBAL   MULLE_C_EXTERN_GLOBAL
# else
#  define MULLE_OBJC_RUNTIME_GLOBAL   extern
# endif
#endif


#pragma mark - default universe (0)

// must "unhide" this for windows :(
MULLE_OBJC_RUNTIME_GLOBAL
struct _mulle_objc_universe   mulle_objc_defaultuniverse;


// always returns same value (in same thread)
MULLE_C_CONST_NONNULL_RETURN static inline struct _mulle_objc_universe *
   mulle_objc_global_get_defaultuniverse( void)
{
   assert( ! _mulle_objc_universe_is_uninitialized( &mulle_objc_defaultuniverse) \
               && "The universe not initialized yet.\nIs a C function - possibly __attribute__((constructor)) - calling Objective-C prematurely? ");
   return( &mulle_objc_defaultuniverse);
}


// only __mulle_objc_global_get_universe should use this
MULLE_C_STATIC_ALWAYS_INLINE struct _mulle_objc_universe  *
   __mulle_objc_global_get_defaultuniverse( void)
{
   return( &mulle_objc_defaultuniverse);
}

#pragma mark - named universes

// must "unhide" this for windows :(

struct mulle_objc_universe_init_wrapper_for_windows
{
   struct mulle_concurrent_hashtable  map;
   mulle_atomic_pointer_t             mapinitvalue;
   int                                initvalue;
};


MULLE_OBJC_RUNTIME_GLOBAL
struct mulle_objc_universe_init_wrapper_for_windows   mulle_objc_universetable;


static inline struct mulle_concurrent_hashtable  *
   _mulle_objc_global_get_universe_table( void)
{
   return( &mulle_objc_universetable.map);
}


static inline void
   _mulle_objc_global_ensure_universe_table( void)
{
   struct mulle_concurrent_hashtable  *table;
   void                               *actual;

   table  = _mulle_objc_global_get_universe_table();
   actual = _mulle_atomic_pointer_read( &mulle_objc_universetable.mapinitvalue);
   if( actual == (void *) 2)
      return;

   actual = __mulle_atomic_pointer_cas( &mulle_objc_universetable.mapinitvalue,
                                        (void *) 1,
                                        (void *) 0);
   if( actual == (void *) 0)
   {
      // This registry has only a handful of live universes. On ILP32 we
      // deliberately accept the positive hashtable's top-bit aliasing rather
      // than maintaining a second registry for that negligible case.
      _mulle_concurrent_hashtable_init_positive( table, 8, &mulle_stdlib_allocator);
      _mulle_atomic_pointer_write( &mulle_objc_universetable.mapinitvalue,
                                   (void *) 2);
      return;
   }

   while( _mulle_atomic_pointer_read( &mulle_objc_universetable.mapinitvalue) != (void *) 2)
      mulle_thread_yield();
}


static inline intptr_t
   _mulle_objc_global_get_universe_hash( mulle_objc_universeid_t universeid)
{
   uintptr_t   hash;

   hash = (uintptr_t) universeid;
#if UINTPTR_MAX <= UINT32_MAX
   hash &= (uintptr_t) INTPTR_MAX;
#endif
   if( ! hash)
      hash = (uintptr_t) INTPTR_MAX;
   return( (intptr_t) hash);
}

// only __mulle_objc_global_get_universe should use this
static inline struct _mulle_objc_universe  *
   __mulle_objc_global_lookup_universe( mulle_objc_universeid_t universeid)
{
   _mulle_objc_global_ensure_universe_table();
   return( mulle_concurrent_hashtable_lookup(
      _mulle_objc_global_get_universe_table(),
      _mulle_objc_global_get_universe_hash( universeid)));
}


static inline struct _mulle_objc_universe  *
   mulle_objc_global_lookup_universe( mulle_objc_universeid_t universeid)
{
   struct _mulle_objc_universe  *universe;

   assert( universeid && "lookup would fail for default universe (use mulle_objc_global_get_universe)");

   _mulle_objc_global_ensure_universe_table();
   universe = mulle_concurrent_hashtable_lookup(
      _mulle_objc_global_get_universe_table(),
      _mulle_objc_global_get_universe_hash( universeid));
   assert( ( ! universe || ! _mulle_objc_universe_is_uninitialized( universe))
               && "universe not initialized yet");
   return( universe);
}


MULLE_OBJC_RUNTIME_GLOBAL
struct _mulle_objc_universe  *
   __mulle_objc_global_register_universe( mulle_objc_universeid_t universeid,
                                          struct _mulle_objc_universe *universe);

MULLE_OBJC_RUNTIME_GLOBAL
void
   __mulle_objc_global_unregister_universe( mulle_objc_universeid_t universeid,
                                            struct _mulle_objc_universe *universe);

MULLE_C_STATIC_ALWAYS_INLINE int
   _mulle_objc_universe_is_default( struct _mulle_objc_universe *universe)
{
   return( universe->universeid == MULLE_OBJC_DEFAULTUNIVERSEID);
}


//
// only call this before exiting main, if you use valgrind and dislike the
// leak, when using universes other than MULLE_OBJC_DEFAULTUNIVERSEID
// Remove the universe before calling this!
//
MULLE_OBJC_RUNTIME_GLOBAL
void   mulle_objc_global_reset_universetable( void);


MULLE_OBJC_RUNTIME_GLOBAL long   __mulle_objc_personality_v0;   // no idea what this is used for

MULLE_OBJC_RUNTIME_GLOBAL
size_t  __mulle_objc_global_get_alluniverses( struct _mulle_objc_universe **p,
                                              size_t n);

#endif

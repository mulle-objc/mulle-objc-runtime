//
//  mulle-objc-class-initialize.c
//  mulle-objc-runtime
//
//  Copyright (c) 2021 Nat! - Mulle kybernetiK.
//  Copyright (c) 2021 Codeon GmbH.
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
#include "mulle-objc-class-initialize.h"

#include "include-private.h"

#include "mulle-objc-class.h"
#include "mulle-objc-class-struct.h"
#include "mulle-objc-class-lookup.h"
#include "mulle-objc-class-search.h"
#include "mulle-objc-class-impcache.h"
#include "mulle-objc-call.h"
#include "mulle-objc-impcache.h"
#include "mulle-objc-infraclass.h"
#include "mulle-objc-object.h"
#include "mulle-objc-universe.h"



# pragma mark - cache



// This is the **initialize** cache not the **initial** cache.
//
// This runs before +initialize run. Its there so the method cache won't be
// used during execution of +initialize
//
static void   _mulle_objc_class_setup_initialize_cache( struct _mulle_objc_class *cls)
{
   struct _mulle_objc_universe   *universe;
   struct _mulle_objc_impcache   *icache;
   void                          *found;

   // now setup the cache and let it rip, except when we don't ever want one
   universe = _mulle_objc_class_get_universe( cls);
   icache   = &universe->empty_impcache;
   if( universe->debug.trace.method_cache)
      mulle_objc_universe_trace( universe, "use \"always empty cache\" on for +initialize "
                                           "%s %08lx \"%s\" (%p)",
                                           _mulle_objc_class_get_classtypename( cls),
                                           (unsigned long) _mulle_objc_class_get_classid( cls),
                                           _mulle_objc_class_get_name( cls),
                                           cls);
   // empty cache doesn't count towards "problem" caches
   found = __mulle_atomic_pointer_cas( &cls->cachepivot.pivot.entries,
                                       icache->cache.entries,
                                       universe->initial_impcache.cache.entries);
   assert( found == universe->initial_impcache.cache.entries);

   MULLE_C_UNUSED( found); // use :-/ for compiler
}


//
// this runs when the class is locked
//
// the **initial** cache is not the **initialize** cache!
//
static void   _mulle_objc_class_setup_initial_cache( struct _mulle_objc_class *cls,
                                                     struct _mulle_objc_impcache_callback *callback)
{
   struct _mulle_objc_universe   *universe;
   struct _mulle_objc_impcache   *icache;
   struct mulle_allocator        *allocator;
   mulle_objc_cache_uint_t       n_entries;
   void                          *found;

   // always empty cache is already installed
   if( _mulle_objc_class_get_state_bit( cls, MULLE_OBJC_CLASS_ALWAYS_EMPTY_CACHE))
      return;

   // your chance to change the cache algorithm and initial size
   universe  = _mulle_objc_class_get_universe( cls);
   n_entries = MULLE_OBJC_DEFAULT_CACHE_SIZE;     // could pull this from universe
   if( universe->callback.will_init_cache)
      n_entries = (*universe->callback.will_init_cache)( universe, cls, n_entries);

   allocator = _mulle_objc_universe_get_allocator( universe);
   icache    = mulle_objc_impcache_new( n_entries, callback, allocator);

   assert( icache);

   // trace this before the switch
   if( universe->debug.trace.method_cache)
      mulle_objc_universe_trace( universe, "new initial cache %p "
                                 "on %s %08lx \"%s\" (%p) with %u entries",
                                 icache,
                                 _mulle_objc_class_get_classtypename( cls),
                                 (unsigned long) _mulle_objc_class_get_classid( cls),
                                 _mulle_objc_class_get_name( cls),
                                 cls,
                                 icache->cache.size);
   //
   // count #caches. As long as there are zero true caches, the universe can
   // be much faster adding methods.
   //
   _mulle_atomic_pointer_increment( &cls->universe->cachecount_1);

   //
   // if someone else setup the cache during +initialize, that's OK, but
   // he must have set MULLE_OBJC_CLASS_CACHE_READY to ON so this
   // _mulle_objc_class_setup_initial_cache won't even be called
   //
   found = __mulle_atomic_pointer_cas( &cls->cachepivot.pivot.entries,
                                       icache->cache.entries,
                                       universe->empty_impcache.cache.entries);
   assert( found == universe->empty_impcache.cache.entries);

   MULLE_C_UNUSED( found); // use :-/ for compiler
}


int   _mulle_objc_class_setup_initial_cache_if_needed( struct _mulle_objc_class *cls,
                                                       struct _mulle_objc_impcache_callback *callback)
{
   if( _mulle_objc_class_get_state_bit( cls, MULLE_OBJC_CLASS_CACHE_READY))
      return( 0);

   _mulle_objc_class_setup_initial_cache( cls, callback);

   // this marks the class as ready to run
   _mulle_objc_class_set_state_bit( cls, MULLE_OBJC_CLASS_CACHE_READY);

   // Set initial standardimpmask for infraclasses (bits start at 0 = safe).
   // Only set if foundation standard IMPs are already registered.
   if( _mulle_objc_class_is_infraclass( cls))
   {
      struct _mulle_objc_universe     *universe;
      struct _mulle_objc_foundation   *foundation;

      universe   = _mulle_objc_class_get_universe( cls);
      foundation = _mulle_objc_universe_get_foundation( universe);
      if( foundation && foundation->standardimps[ 1])
      {
         struct _mulle_objc_infraclass   *infra;
         uint16_t                        bits;

         infra = (struct _mulle_objc_infraclass *) cls;
         bits  = _mulle_objc_infraclass_compute_standardimpmask( infra, foundation);
         _mulle_objc_infraclass_set_standardimpmask( infra, bits);
      }
   }
   return( 1);
}


# pragma mark - +initialize


MULLE_C_NEVER_INLINE
void   _mulle_objc_class_warn_recursive_initialize( struct _mulle_objc_class *cls)
{
   struct _mulle_objc_universe   *universe;

   universe = _mulle_objc_class_get_universe( cls);
   if( universe->debug.trace.initialize)
   {
      mulle_objc_universe_trace( universe, "recursive +[%s initialize] ignored.\n"
                     "break on _mulle_objc_class_warn_recursive_initialize to debug.",
              _mulle_objc_class_get_name( cls));
      mulle_objc_universe_maybe_hang_or_abort( universe);
   }
}


static void
   _mulle_objc_metaclass_call_initialize_deinitialize( struct _mulle_objc_metaclass *meta,
                                                       unsigned int inheritance,
                                                       mulle_objc_methodid_t methodid,
                                                       struct _mulle_objc_infraclass *infra)
{
   struct _mulle_objc_method            *method;
   struct _mulle_objc_universe          *universe;
   struct _mulle_objc_searcharguments   search;
   struct _mulle_objc_searchresult      result;
   mulle_objc_implementation_t          imp;
   int                                  preserve;
   int                                  is_initialize;

   preserve = errno;

   search = mulle_objc_searcharguments_make_default( methodid);
   method = mulle_objc_class_search_method( &meta->base,
                                            &search,
                                            inheritance,
                                            &result);

   universe = _mulle_objc_metaclass_get_universe( meta);

   if( ! method)
   {
      if( universe->debug.trace.initialize)
      {
         is_initialize = (methodid == MULLE_OBJC_INITIALIZE_METHODID);
         mulle_objc_universe_trace( universe, "no +[%s %sinitialize] found",
                                               _mulle_objc_metaclass_get_name( meta),
                                               is_initialize ? "" : "de");
      }
      return;
   }

   if( universe->debug.trace.initialize)
      mulle_objc_universe_trace( universe,
                                 "call +[%s %s] for class \"%s\"",
                                 _mulle_objc_class_get_name( result.class),
                                 _mulle_objc_method_get_name( method),
                                 _mulle_objc_infraclass_get_name( infra));

   imp = _mulle_objc_method_get_implementation( method);
//   if( universe->debug.method_call)
//      _mulle_objc_implementation_debug( imp,
//                                        infra,
//                                        _mulle_objc_method_get_methodid( initialize),
//                                        NULL,
//                                        &meta->base); // sic /

   {
      void   *parameter[ 5];

      mulle_objc_implementation_invoke( imp,
                                       (struct _mulle_objc_object *) infra,
                                       _mulle_objc_method_get_methodid( method),
                                       parameter);
   }

   if( universe->debug.trace.initialize)
      mulle_objc_universe_trace( universe,
                                 "done +[%s %s] for class \"%s\"",
                                 _mulle_objc_class_get_name( result.class),
                                 _mulle_objc_method_get_name( method),
                                 _mulle_objc_infraclass_get_name( infra));

   errno = preserve;
}


static void
   _mulle_objc_infraclass_call_mixins_initialize( struct _mulle_objc_infraclass *owner,
                                                           struct _mulle_objc_infraclass *infra)
{
   struct _mulle_objc_classpair                 *pair;
   struct _mulle_objc_mixinenumerator   rover;
   struct _mulle_objc_infraclass                *superclass;
   struct _mulle_objc_infraclass                *mixin;
   struct _mulle_objc_metaclass                 *metamixin;

   assert( ! _mulle_objc_infraclass_get_state_bit( owner, MULLE_OBJC_INFRACLASS_IS_MIXIN));

   // call all +initialize mixin methods for superclass first
   superclass = _mulle_objc_infraclass_get_superclass( owner);
   if( superclass)
      _mulle_objc_infraclass_call_mixins_initialize( superclass, infra);

   pair  = _mulle_objc_infraclass_get_classpair( owner);
   rover = _mulle_objc_classpair_enumerate_mixins( pair);
   while( (mixin = _mulle_objc_mixinenumerator_next( &rover)))
   {
      metamixin  = _mulle_objc_infraclass_get_metaclass( mixin);
      // just inherit from class nothing else
      _mulle_objc_metaclass_call_initialize_deinitialize( metamixin,
                                                          ~MULLE_OBJC_CLASS_DONT_INHERIT_CLASS,
                                                          MULLE_OBJC_INITIALIZE_METHODID,
                                                          infra);
   }
   _mulle_objc_mixinenumerator_done( &rover);
}



static void
   _mulle_objc_infraclass_call_initialize( struct _mulle_objc_infraclass *infra)
{
   struct _mulle_objc_metaclass   *meta;
   struct _mulle_objc_class       *cls;
   unsigned int                   inheritance;

   if( _mulle_objc_infraclass_get_state_bit( infra, MULLE_OBJC_INFRACLASS_IS_MIXIN))
      return;

   meta         = _mulle_objc_infraclass_get_metaclass( infra);
   cls          = _mulle_objc_metaclass_as_class( meta);
   inheritance  = _mulle_objc_class_get_inheritance( cls);
   inheritance |= MULLE_OBJC_CLASS_DONT_INHERIT_PROTOCOLS;
   inheritance |= MULLE_OBJC_CLASS_DONT_INHERIT_PROTOCOL_CATEGORIES;
   inheritance |= MULLE_OBJC_CLASS_DONT_INHERIT_PROTOCOL_META;
   inheritance |= MULLE_OBJC_CLASS_DONT_INHERIT_SUPERCLASS_INHERITANCE;

   _mulle_objc_metaclass_call_initialize_deinitialize( meta,
                                                       inheritance,
                                                       MULLE_OBJC_INITIALIZE_METHODID,
                                                       infra);
   //
   _mulle_objc_infraclass_call_mixins_initialize( infra, infra);
}


static void
   _mulle_objc_infraclass_call_mixins_deinitialize( struct _mulle_objc_infraclass *owner,
                                                             struct _mulle_objc_infraclass *infra)
{
   struct _mulle_objc_classpair                        *pair;
   struct _mulle_objc_mixinreverseenumerator   rover;
   struct _mulle_objc_infraclass                       *superclass;
   struct _mulle_objc_infraclass                       *mixin;
   struct _mulle_objc_metaclass                        *metamixin;

   assert( ! _mulle_objc_infraclass_get_state_bit( owner, MULLE_OBJC_INFRACLASS_IS_MIXIN));

   pair  = _mulle_objc_infraclass_get_classpair( owner);
   rover = _mulle_objc_classpair_reverseenumerate_mixins( pair);
   while( mixin = _mulle_objc_mixinreverseenumerator_next( &rover))
   {
      metamixin = _mulle_objc_infraclass_get_metaclass( mixin);
      // just inherit from class nothing else
      _mulle_objc_metaclass_call_initialize_deinitialize( metamixin,
                                                          ~MULLE_OBJC_CLASS_DONT_INHERIT_CLASS,
                                                          MULLE_OBJC_DEINITIALIZE_METHODID,
                                                          infra);
   }
   _mulle_objc_mixinreverseenumerator_done( &rover);

   // call all +initialize mixin methods for superclass first
   superclass = _mulle_objc_infraclass_get_superclass( owner);
   if( superclass)
      _mulle_objc_infraclass_call_mixins_deinitialize( superclass, infra);

}


void
   _mulle_objc_infraclass_call_deinitialize( struct _mulle_objc_infraclass *infra)
{
   struct _mulle_objc_metaclass   *meta;
   struct _mulle_objc_class       *cls;
   unsigned int                   inheritance;

   // do not deinitialize which has never been initialized
   if( ! _mulle_objc_infraclass_get_state_bit( infra, MULLE_OBJC_INFRACLASS_INITIALIZE_DONE))
      return;

   if( _mulle_objc_infraclass_get_state_bit( infra, MULLE_OBJC_INFRACLASS_IS_MIXIN))
      return;

   _mulle_objc_infraclass_call_mixins_deinitialize( infra, infra);

   meta         = _mulle_objc_infraclass_get_metaclass( infra);
   cls          = _mulle_objc_metaclass_as_class( meta);
   inheritance  = _mulle_objc_class_get_inheritance( cls);
   inheritance |= MULLE_OBJC_CLASS_DONT_INHERIT_PROTOCOLS;
   inheritance |= MULLE_OBJC_CLASS_DONT_INHERIT_PROTOCOL_CATEGORIES;
//   inheritance |= MULLE_OBJC_CLASS_DONT_INHERIT_PROTOCOL_META;

   _mulle_objc_metaclass_call_initialize_deinitialize( meta, inheritance, MULLE_OBJC_DEINITIALIZE_METHODID, infra);
}


// Call all +initializeSelf implementations (main class + all categories).
// Initializes the metaclass lock before the first call if dormant.
void   _mulle_objc_infraclass_call_initialize_self( struct _mulle_objc_infraclass *infra)
{
   struct _mulle_objc_metaclass         *meta;
   struct _mulle_objc_class             *cls;
   struct _mulle_objc_method            *method;
   struct _mulle_objc_searcharguments   search;
   struct _mulle_objc_searchresult      result;
   int                                  inheritance;
   int                                  first;

   if( _mulle_objc_infraclass_get_state_bit( infra, MULLE_OBJC_INFRACLASS_IS_MIXIN))
      return;

   meta        = _mulle_objc_infraclass_get_metaclass( infra);
   cls         = _mulle_objc_metaclass_as_class( meta);
   inheritance = MULLE_OBJC_CLASS_DONT_INHERIT_SUPERCLASS|MULLE_OBJC_CLASS_DONT_INHERIT_PROTOCOLS;
   first       = 1;

   search = mulle_objc_searcharguments_make_default( MULLE_OBJC_INITIALIZESELF_METHODID);
   for(;;)
   {
      method = mulle_objc_class_search_method( cls, &search, inheritance, &result);
      if( ! method)
         break;

      if( first)
      {
         // init lock before first +initializeSelf call
         if( _mulle_atomic_pointer_read( &meta->classpropertylock._depth) == (void *) -1)
            mulle_thread_recursive_mutex_init( &meta->classpropertylock);
         first = 0;
      }

      {
         void   *parameter[ 5];

         mulle_objc_implementation_invoke( _mulle_objc_method_get_implementation( method),
                                           (struct _mulle_objc_object *) infra,
                                           MULLE_OBJC_INITIALIZESELF_METHODID,
                                           parameter);
      }
      search = mulle_objc_searcharguments_make_previous( method);
   }
}


// Call all +deinitializeSelf implementations (main class + all categories).
// Destroys the metaclass lock after the last call.
void   _mulle_objc_infraclass_call_deinitialize_self( struct _mulle_objc_infraclass *infra)
{
   struct _mulle_objc_metaclass         *meta;
   struct _mulle_objc_class             *cls;
   struct _mulle_objc_method            *method;
   struct _mulle_objc_searcharguments   search;
   struct _mulle_objc_searchresult      result;
   int                                  inheritance;

   if( _mulle_objc_infraclass_get_state_bit( infra, MULLE_OBJC_INFRACLASS_IS_MIXIN))
      return;

   meta        = _mulle_objc_infraclass_get_metaclass( infra);
   cls         = _mulle_objc_metaclass_as_class( meta);
   inheritance = MULLE_OBJC_CLASS_DONT_INHERIT_SUPERCLASS|MULLE_OBJC_CLASS_DONT_INHERIT_PROTOCOLS;

   search = mulle_objc_searcharguments_make_default( MULLE_OBJC_DEINITIALIZESELF_METHODID);
   for(;;)
   {
      method = mulle_objc_class_search_method( cls, &search, inheritance, &result);
      if( ! method)
         break;

      {
         void   *parameter[ 5 ];

         mulle_objc_implementation_invoke( _mulle_objc_method_get_implementation( method),
                                           (struct _mulle_objc_object *) infra,
                                           MULLE_OBJC_DEINITIALIZESELF_METHODID,
                                           parameter);
      }
      search = mulle_objc_searcharguments_make_previous( method);
   }

   // Clear class property ivars: walk own classproperties, call setters with nil (v21)
   {
      struct _mulle_objc_propertylist   *list;
      struct _mulle_objc_property       *property;
      unsigned int                      i;

      mulle_concurrent_pointerarray_for( &meta->propertylists, list)
      {
         if( ! list)
            continue;
         for( i = 0; i < list->n_properties; i++)
         {
            property = &list->properties[ i];
            if( _mulle_objc_property_get_bits( property) & _mulle_objc_property_setterclear)
               mulle_objc_object_call_inline_variable( (struct _mulle_objc_object *) infra,
                                                       property->setter,
                                                       NULL);
         }
      }
   }

   // destroy lock if it was initialized
   if( _mulle_atomic_pointer_read( &meta->classpropertylock._depth) != (void *) -1)
      mulle_thread_recursive_mutex_done( &meta->classpropertylock);
}



static void  _mulle_objc_infraclass_setup_superclasses( struct _mulle_objc_infraclass *infra)
{
   struct _mulle_objc_classpair                 *pair;
   struct _mulle_objc_mixinenumerator   rover;
   struct _mulle_objc_infraclass                *mixin;
   struct _mulle_objc_infraclass                *superclass;

   /*
    * Ensure protocol classes are there
    */
   pair  = _mulle_objc_infraclass_get_classpair( infra);
   rover = _mulle_objc_classpair_enumerate_mixins( pair);
   while( (mixin = _mulle_objc_mixinenumerator_next( &rover)))
      _mulle_objc_infraclass_setup_if_needed( mixin);
   _mulle_objc_mixinenumerator_done( &rover);

   /*
    * Ensure superclass is there
    */
   superclass = _mulle_objc_infraclass_get_superclass( infra);
   if( superclass)
      _mulle_objc_infraclass_setup_if_needed( superclass);
}


static void  _mulle_objc_metaclass_setup_superclass( struct _mulle_objc_metaclass *meta)
{
   struct _mulle_objc_class        *superclass;
   struct _mulle_objc_infraclass   *infra;

   assert( _mulle_objc_class_is_metaclass( _mulle_objc_metaclass_as_class( meta)));

   /*
    * Ensure superclass is there (infraclass will do mixins)
    */
   superclass = _mulle_objc_metaclass_get_superclass( meta);
   if( superclass)
   {
      // this is a little convoluted, because the root superclass could
      // actually be an infraclass (NSObject)
      infra = _mulle_objc_class_get_infraclass( superclass);
      if( ! infra) // can happen if we hit root
         infra = _mulle_objc_class_as_infraclass( superclass);

      _mulle_objc_infraclass_setup_if_needed( infra);
   }
}


MULLE_OBJC_RUNTIME_GLOBAL
struct _mulle_objc_impcache_callback  _mulle_objc_impcache_callback_empty;


int   _mulle_objc_class_setup( struct _mulle_objc_class *cls)
{
   struct _mulle_objc_metaclass    *meta;
   struct _mulle_objc_infraclass   *infra;
   struct _mulle_objc_classpair    *pair;
   mulle_thread_mutex_t            *initialize_lock;
   mulle_thread_id_t               current_thread_id;

   assert( mulle_objc_class_is_current_thread_registered( cls));

   pair              = _mulle_objc_class_get_classpair( cls);
   infra             = _mulle_objc_classpair_get_infraclass( pair);
   current_thread_id = mulle_thread_id();

   //
   // Allow recursion to same class in same thread
   // if a second thread is incoming we want to lock, so that the other
   // thread can finish up.
   // With the new code, we shouldn't really be getting here anymore
   //
   if( _mulle_objc_infraclass_get_state_bit( infra, MULLE_OBJC_INFRACLASS_INITIALIZING))
   {
      // if we are the same thread, we do the slow call here
      if( (mulle_thread_id_t) _mulle_atomic_pointer_read( &pair->thread_id) == current_thread_id)
      {
         // is this still true ?
         if( cls->superclass)
            _mulle_objc_class_warn_recursive_initialize( cls);  // hmmm
         return( 1);  // go slow
      }
   }

   initialize_lock = _mulle_objc_classpair_get_lock( pair);
   mulle_thread_mutex_lock( initialize_lock);
   {
      // this has to be set before initializing
      // we make this atomic, just to be sure that it's set before
      // initializing...
      _mulle_atomic_pointer_write( &pair->thread_id, (void *) current_thread_id);
      if( _mulle_objc_infraclass_set_state_bit( infra, MULLE_OBJC_INFRACLASS_INITIALIZING))
      {
         // #>>> PROBLEMATIC #

         // As soon as we setup a method cache, the class is free to be
         // messaged by other threads. This means we have to run +initialize
         // without a cache. Other threads must be blocked in the
         // initialize_lock above. Therefore we can not put up the +initialize
         // caches yet for "pair", which would avoid the initialize pain when
         // a superclass calls subclass methods in +initialize.
         //
         meta = _mulle_objc_classpair_get_metaclass( pair);

         // MEMO: we are in state MULLE_OBJC_INFRACLASS_INITIALIZING, but
         //       not yet MULLE_OBJC_INFRACLASS_INITIALIZE_DONE.

         _mulle_objc_metaclass_setup_superclass( meta);
         _mulle_objc_infraclass_setup_superclasses( infra);

         // The superclasses are setup already though. And they ran
         // (or are running (!)) +initialize.
         // It is only guaranteed that +initialize on the superclass is
         // messaged before the subclass, it isn't guaranteed that it has
         // completed.

         _mulle_objc_class_setup_initialize_cache( _mulle_objc_metaclass_as_class( meta));
         _mulle_objc_class_setup_initialize_cache( _mulle_objc_infraclass_as_class( infra));


         _mulle_objc_infraclass_call_initialize_self( infra);
         _mulle_objc_infraclass_call_initialize( infra);

         //
         // now we can let it rip, NULL is standard callbacks
         // We can not do _mulle_objc_infraclass_call_initialize before
         // because we then get into recursion problems setting up the
         // cache. If we want to change the cache callbacks, we do what ?
         //
         _mulle_objc_class_setup_initial_cache_if_needed( _mulle_objc_metaclass_as_class( meta), NULL);
         _mulle_objc_class_setup_initial_cache_if_needed( _mulle_objc_infraclass_as_class( infra), NULL);


         _mulle_objc_infraclass_set_state_bit( infra, MULLE_OBJC_INFRACLASS_INITIALIZE_DONE);
      }
      else
      {
         // looks like someone else was quicker, fine
         assert( _mulle_objc_infraclass_get_state_bit( infra, MULLE_OBJC_INFRACLASS_INITIALIZE_DONE));
      }
   }
   mulle_thread_mutex_unlock( initialize_lock);
   return( 0);
}


#pragma mark - empty_cache callback

// the empty cache is never filled with anything
static void   *_mulle_objc_object_call_class_slow( void *obj,
                                                   mulle_objc_methodid_t methodid,
                                                   void *parameter,
                                                   struct _mulle_objc_class *cls)
{
   struct _mulle_objc_method     *method;
   mulle_objc_implementation_t   imp;
   void                          *result;

   method = mulle_objc_class_search_method_nofail( cls, methodid);
   imp    = _mulle_objc_method_get_implementation( method);
   result = mulle_objc_implementation_invoke( imp, obj, methodid, parameter);
   return( result);
}


static void   *_mulle_objc_object_call2_slow( void *obj,
                                             mulle_objc_methodid_t methodid,
                                             void *parameter)
{
   struct _mulle_objc_class      *cls;
   struct _mulle_objc_method     *method;
   mulle_objc_implementation_t   imp;
   void                          *result;

   cls    = _mulle_objc_object_get_isa( obj);
   method = mulle_objc_class_search_method_nofail( cls, methodid);
   imp    = _mulle_objc_method_get_implementation( method);
   result = mulle_objc_implementation_invoke( imp, obj, methodid, parameter);
   return( result);
}


static void *
   _mulle_objc_object_call_super_slow( void *obj,
                                      mulle_objc_methodid_t methodid,
                                      void *parameter,
                                      mulle_objc_superid_t superid,
                                      struct _mulle_objc_class *cls)
{
   struct _mulle_objc_method     *method;
   mulle_objc_implementation_t   imp;
   void                          *result;

   MULLE_C_UNUSED( obj);

   method = _mulle_objc_class_supersearch_method_nofail( cls, superid);
   imp    = _mulle_objc_method_get_implementation( method);
   result = mulle_objc_implementation_invoke( imp, obj, methodid, parameter);
   return( result);
}


struct _mulle_objc_impcache_callback  _mulle_objc_impcache_callback_empty =
{
   .call                       = _mulle_objc_object_call_class_slow,
   .call_cache_collision       = _mulle_objc_object_call2_slow,
   .call_cache_miss            = _mulle_objc_object_call2_slow,
   .supercall                  = _mulle_objc_object_call_super_slow,
   .supercall_cache_collision  = _mulle_objc_object_call_super_slow,
   .supercall_cache_miss       = _mulle_objc_object_call_super_slow,

   .refresh_method_nofail      = _mulle_objc_class_refresh_method_nofail,
   .refresh_supermethod_nofail = _mulle_objc_class_refresh_supermethod_nofail
};


#pragma mark - initial_impcache callback

static void   *_mulle_objc_object_call_class_needcache( void *obj,
                                                        mulle_objc_methodid_t methodid,
                                                        void *parameter,
                                                        struct _mulle_objc_class *cls)
{
   mulle_objc_implementation_t     f;
   struct _mulle_objc_cache        *cache;
   struct _mulle_objc_impcache     *icache;
   struct _mulle_objc_cacheentry   *entries;

   // +initialize will run "in here"
   // if we get a 1, we should run slow, if we get a 0 we can run fast
   // cache has been setup
   if( _mulle_objc_class_setup( cls))
      return( _mulle_objc_object_call_class_slow( obj, methodid, parameter, cls));

   // let the new cache now handle it properly
   entries = _mulle_objc_cachepivot_get_entries_atomic( &cls->cachepivot.pivot);
   cache   = _mulle_objc_cacheentry_get_cache_from_entries( entries);
   icache  = _mulle_objc_cache_get_impcache_from_cache( cache);
   f       = icache->callback.call_cache_miss;

   return( (*f)( obj, methodid, parameter));
}


static void   *_mulle_objc_object_call2_needcache( void *obj,
                                                   mulle_objc_methodid_t methodid,
                                                   void *parameter)
{
   struct _mulle_objc_class   *cls;
   void                       *result;

   cls    = _mulle_objc_object_get_isa( (struct _mulle_objc_object *) obj);
   result = _mulle_objc_object_call_class_needcache( obj, methodid, parameter, cls);
   return( result);
}


static void *
   _mulle_objc_object_call_super_needcache( void *obj,
                                            mulle_objc_methodid_t methodid,
                                            void *parameter,
                                            mulle_objc_superid_t superid,
                                            struct _mulle_objc_class *cls)
{
   struct _mulle_objc_cache        *cache;
   struct _mulle_objc_impcache     *icache;
   struct _mulle_objc_cacheentry   *entries;
   void                            *(*f)( void *,
                                          mulle_objc_methodid_t,
                                          void *,
                                          mulle_objc_superid_t,
                                          struct _mulle_objc_class *);

   // happens when we do +[super initialize] in +initialize
   if( _mulle_objc_class_setup( cls))
      return( _mulle_objc_object_call_super_slow( obj, methodid, parameter, superid, cls));

   // let the new cache now handle it properly
   entries = _mulle_objc_cachepivot_get_entries_atomic( &cls->cachepivot.pivot);
   cache   = _mulle_objc_cacheentry_get_cache_from_entries( entries);
   icache  = _mulle_objc_cache_get_impcache_from_cache( cache);
   f       = icache->callback.supercall_cache_miss;

   return( (*f)( obj, methodid, parameter, superid, cls));
}


struct _mulle_objc_impcache_callback   _mulle_objc_impcache_callback_initial =
{
   .call                       = _mulle_objc_object_call_class_needcache,
   .call_cache_collision       = _mulle_objc_object_call2_needcache,
   .call_cache_miss            = _mulle_objc_object_call2_needcache,
   .supercall                  = _mulle_objc_object_call_super_needcache,
   .supercall_cache_collision  = _mulle_objc_object_call_super_needcache,
   .supercall_cache_miss       = _mulle_objc_object_call_super_needcache,

   .refresh_method_nofail      = _mulle_objc_class_refresh_method_nofail,
   .refresh_supermethod_nofail = _mulle_objc_class_refresh_supermethod_nofail
};


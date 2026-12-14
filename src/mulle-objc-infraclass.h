//
//  mulle-objc-infraclass.h
//  mulle-objc-runtime
//
//  Copyright (c) 2018 Nat! - Mulle kybernetiK.
//  Copyright (c) 2017 Codeon GmbH.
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
#ifndef mulle_objc_infraclass_h__
#define mulle_objc_infraclass_h__

#include "include.h"

#include "mulle-objc-atomicpointer.h"
#include "mulle-objc-class-struct.h"
#include "mulle-objc-class.h"
#include "mulle-objc-walktypes.h"

#include <assert.h>


struct _mulle_objc_ivar;
struct _mulle_objc_ivarlist;
struct _mulle_objc_property;
struct _mulle_objc_method;
struct _mulle_objc_foundation;

//
// use thread local storage instead of global storage for reusable allocs
//
#ifndef MULLE_OBJC_CLASS_REUSE_ALLOC_THREAD
# define MULLE_OBJC_CLASS_REUSE_ALLOC_THREAD   1
#endif



enum _mulle_objc_infraclass_state
{
   MULLE_OBJC_INFRACLASS_HAS_CLEARABLE_PROPERTY = _MULLE_OBJC_CLASS_HAS_CLEARABLE_PROPERTY,
   MULLE_OBJC_INFRACLASS_WARN_PROTOCOL          = _MULLE_OBJC_CLASS_WARN_PROTOCOL,
   MULLE_OBJC_INFRACLASS_INITIALIZING           = MULLE_OBJC_CLASS_INITIALIZING,
   MULLE_OBJC_INFRACLASS_INITIALIZE_DONE        = MULLE_OBJC_CLASS_INITIALIZE_DONE,
   MULLE_OBJC_INFRACLASS_FINALIZE_DONE          = MULLE_OBJC_CLASS_FINALIZE_DONE,
   MULLE_OBJC_INFRACLASS_IS_MIXIN               = MULLE_OBJC_CLASS_IS_MIXIN
};


enum _mulle_objc_infraclass_placeholder_index
{
   MULLE_OBJC_INFRACLASS_CLASSCLUSTER_INDEX = 0,
   MULLE_OBJC_INFRACLASS_INSTANTIATE_INDEX  = 1,
   MULLE_OBJC_INFRACLASS_SINGLETON_INDEX    = 2
};


struct _mulle_objc_infraclass
{
   struct _mulle_objc_class                  base;

   mulle_objc_hash_t                         ivarhash;
   mulle_atomic_pointer_t                    taggedpointerindex;
   mulle_atomic_pointer_t                    coderversion; // for NSCoder

   struct mulle_concurrent_pointerarray      ivarlists;
   struct mulle_concurrent_pointerarray      propertylists;

#if 0
   struct mulle_concurrent_hashmap           cvars;
#endif
   // various placeholders
   union _mulle_objc_atomicobjectpointer_t   placeholders[ 3];

   struct mulle_allocator                    *allocator;  // must not be NULL
   mulle_atomic_pointer_t                    allocatedInstances;
   mulle_atomic_pointer_t                    standardimpmask;  // bit per family: 1 = IMP matches standard
   struct _mulle_concurrent_linkedlist       reuseallocs;
};


MULLE_OBJC_RUNTIME_GLOBAL
void   _mulle_objc_infraclass_plusinit( struct _mulle_objc_infraclass *infra,
                                        struct mulle_allocator *allocator);

MULLE_OBJC_RUNTIME_GLOBAL
void   _mulle_objc_infraclass_plusdone( struct _mulle_objc_infraclass *infra);



static inline struct _mulle_objc_class   *
   _mulle_objc_infraclass_as_class( struct _mulle_objc_infraclass *infra)
{
   return( &infra->base);
}


static inline struct _mulle_objc_infraclass   *
   _mulle_objc_class_as_infraclass( struct _mulle_objc_class *cls)
{
   assert( _mulle_objc_class_is_infraclass( cls));

   return( (struct _mulle_objc_infraclass *) cls);
}


# pragma mark - conveniences

static inline struct _mulle_objc_universe   *
   _mulle_objc_infraclass_get_universe( struct _mulle_objc_infraclass *infra)
{
   return( infra->base.universe);
}


static inline mulle_objc_classid_t
   _mulle_objc_infraclass_get_classid( struct _mulle_objc_infraclass *infra)
{
   return( infra->base.classid);
}


static inline mulle_objc_classid_t
   mulle_objc_infraclass_get_classid( struct _mulle_objc_infraclass *infra)
{
   return( infra ? infra->base.classid : MULLE_OBJC_NO_CLASSID);
}



static inline char   *
   _mulle_objc_infraclass_get_name( struct _mulle_objc_infraclass *infra)
{
   return( infra->base.name);
}


static inline struct _mulle_objc_infraclass   *
   _mulle_objc_infraclass_get_superclass( struct _mulle_objc_infraclass *infra)
{
   return( (struct _mulle_objc_infraclass *) infra->base.superclass);
}


static inline struct _mulle_objc_infraclass   *
   mulle_objc_infraclass_get_superclass( struct _mulle_objc_infraclass *infra)
{
   return( infra ? (struct _mulle_objc_infraclass *) infra->base.superclass : NULL);
}


static inline unsigned int
   _mulle_objc_infraclass_get_inheritance( struct _mulle_objc_infraclass *infra)
{
   return( infra->base.inheritance);
}


static inline void
   _mulle_objc_infraclass_set_inheritance( struct _mulle_objc_infraclass *infra,
                                           unsigned int inheritance)
{
   assert( (unsigned short) inheritance == inheritance);

   infra->base.inheritance = (unsigned short) inheritance;
}


static inline int
   _mulle_objc_infraclass_set_state_bit( struct _mulle_objc_infraclass *infra,
                                         enum _mulle_objc_infraclass_state bit)
{
   return( _mulle_objc_class_set_state_bit( &infra->base, bit));
}


static inline unsigned int
   _mulle_objc_infraclass_get_state_bit( struct _mulle_objc_infraclass *infra,
                                         enum _mulle_objc_infraclass_state bit)
{
   return( _mulle_objc_class_get_state_bit( &infra->base, bit));
}

static inline  int
   _mulle_objc_infraclass_is_initialized( struct _mulle_objc_infraclass *infra)
{
   return( _mulle_objc_class_get_state_bit( &infra->base,
                                            MULLE_OBJC_INFRACLASS_INITIALIZE_DONE));
}


static inline void
   mulle_objc_infraclass_add_methodlist_nofail( struct _mulle_objc_infraclass *infra,
                                                struct _mulle_objc_methodlist *list)
{
   MULLE_OBJC_RUNTIME_GLOBAL
   void   mulle_objc_class_add_methodlist_nofail( struct _mulle_objc_class *cls,
                                                  struct _mulle_objc_methodlist *list);

   mulle_objc_class_add_methodlist_nofail( &infra->base, list);
}


static inline size_t
   _mulle_objc_infraclass_get_allocationsize( struct _mulle_objc_infraclass *infra)
{
   return( _mulle_objc_class_get_allocationsize( &infra->base));
}


static inline size_t
   _mulle_objc_infraclass_get_instancesize( struct _mulle_objc_infraclass *infra)
{
   return( _mulle_objc_class_get_instancesize( &infra->base));
}


static inline struct _mulle_objc_method  *
    mulle_objc_infraclass_defaultsearch_method( struct _mulle_objc_infraclass *infra,
                                                mulle_objc_methodid_t methodid)
{
   MULLE_OBJC_RUNTIME_GLOBAL
   struct _mulle_objc_method   *
      _mulle_objc_class_defaultsearch_method( struct _mulle_objc_class *cls,
                                              mulle_objc_methodid_t methodid,
                                              int *error);
   int   error;

   return( _mulle_objc_class_defaultsearch_method( &infra->base, methodid, &error));
}


struct _mulle_objc_searchargumentscachable;

static inline mulle_objc_implementation_t
   _mulle_objc_infraclass_lookup_superimplementation( struct _mulle_objc_infraclass *infra,
                                                      mulle_objc_superid_t superid)
{
   MULLE_OBJC_RUNTIME_GLOBAL
   mulle_objc_implementation_t
      _mulle_objc_class_lookup_superimplementation_nofail( struct _mulle_objc_class *cls,
                                                           mulle_objc_superid_t superid);

   return( _mulle_objc_class_lookup_superimplementation_nofail( &infra->base, superid));
}


#pragma mark - petty accessors


static inline int
   _mulle_objc_infraclass_set_placeholder( struct _mulle_objc_infraclass *infra,
                                           enum _mulle_objc_infraclass_placeholder_index index,
                                           struct _mulle_objc_object *obj)
{
   assert( obj);
   return( _mulle_atomic_pointer_cas( &infra->placeholders[ index].pointer,
                                      obj,
                                      NULL));
}


static inline struct _mulle_objc_object *
   _mulle_objc_infraclass_get_placeholder( struct _mulle_objc_infraclass *infra,
                                           enum _mulle_objc_infraclass_placeholder_index index)
{
   return( _mulle_atomic_pointer_read( &infra->placeholders[ index].pointer));
}


static inline struct _mulle_objc_object *
   _mulle_objc_infraclass_get_instantiate( struct _mulle_objc_infraclass *infra)
{
   return( _mulle_objc_infraclass_get_placeholder( infra,
                                                   MULLE_OBJC_INFRACLASS_INSTANTIATE_INDEX));
}


// 1: it has worked, 0: someone else was faster
static inline int
   _mulle_objc_infraclass_set_instantiate( struct _mulle_objc_infraclass *infra,
                                            struct _mulle_objc_object *obj)
{
   return( _mulle_objc_infraclass_set_placeholder( infra,
                                                   MULLE_OBJC_INFRACLASS_INSTANTIATE_INDEX,
                                                   obj));
}



static inline struct _mulle_objc_object *
   _mulle_objc_infraclass_get_singleton( struct _mulle_objc_infraclass *infra)
{
   return( _mulle_objc_infraclass_get_placeholder( infra,
                                                   MULLE_OBJC_INFRACLASS_SINGLETON_INDEX));
}


// 1: it has worked, 0: someone else was faster
static inline int
   _mulle_objc_infraclass_set_singleton( struct _mulle_objc_infraclass *infra,
                                         struct _mulle_objc_object *obj)
{
   return( _mulle_objc_infraclass_set_placeholder( infra,
                                                   MULLE_OBJC_INFRACLASS_SINGLETON_INDEX,
                                                   obj));
}


static inline struct _mulle_objc_object *
   _mulle_objc_infraclass_get_classcluster( struct _mulle_objc_infraclass *infra)
{
   return( _mulle_objc_infraclass_get_placeholder( infra,
                                                   MULLE_OBJC_INFRACLASS_CLASSCLUSTER_INDEX));
}


// 1: it has worked, 0: someone else was faster
static inline int
   _mulle_objc_infraclass_set_classcluster( struct _mulle_objc_infraclass *infra,
                                            struct _mulle_objc_object *obj)
{
   return( _mulle_objc_infraclass_set_placeholder( infra,
                                                   MULLE_OBJC_INFRACLASS_CLASSCLUSTER_INDEX,
                                                   obj));
}


//
// version is kept in the infraclass
//
static inline uintptr_t
   _mulle_objc_infraclass_get_coderversion( struct _mulle_objc_infraclass *infra)
{
   return( (uintptr_t) _mulle_atomic_pointer_read( &infra->coderversion));
}


MULLE_C_NONNULL_RETURN
static inline struct mulle_allocator   *
   _mulle_objc_infraclass_get_allocator( struct _mulle_objc_infraclass *infra)
{
   return( infra->allocator);
}


static inline void
   _mulle_objc_infraclass_set_allocator( struct _mulle_objc_infraclass *infra,
                                         struct mulle_allocator  *allocator)
{
   assert( allocator);
   infra->allocator = allocator;
}


# pragma mark - standardimpmask (method family fast path bits)

static inline uint16_t
   _mulle_objc_infraclass_get_standardimpmask( struct _mulle_objc_infraclass *infra)
{
   return( (uint16_t) (uintptr_t) _mulle_atomic_pointer_read( &infra->standardimpmask));
}


static inline void
   _mulle_objc_infraclass_set_standardimpmask( struct _mulle_objc_infraclass *infra,
                                               uint16_t bits)
{
   _mulle_atomic_pointer_write( &infra->standardimpmask, (void *) (uintptr_t) bits);
}


// Atomic AND: can only clear bits, never set. Used during cache invalidation.
static inline void
   _mulle_objc_infraclass_and_standardimpmask( struct _mulle_objc_infraclass *infra,
                                               uint16_t bits)
{
   void   *old;
   void   *new;

   do
   {
      old = _mulle_atomic_pointer_read( &infra->standardimpmask);
      new = (void *) ((uintptr_t) old & (uintptr_t) bits);
      if( new == old)
         return;
   }
   while( ! _mulle_atomic_pointer_weakcas( &infra->standardimpmask, new, old));
}


MULLE_OBJC_RUNTIME_GLOBAL
uint16_t
   _mulle_objc_infraclass_compute_standardimpmask(
      struct _mulle_objc_infraclass *infra,
      struct _mulle_objc_foundation *foundation);

MULLE_OBJC_RUNTIME_GLOBAL
void
   _mulle_objc_infraclass_invalidate_standardimpmask(
      struct _mulle_objc_infraclass *infra,
      struct _mulle_objc_universe *universe);

MULLE_OBJC_RUNTIME_GLOBAL
void
   _mulle_objc_infraclass_update_standardimpmask(
      struct _mulle_objc_infraclass *infra,
      struct _mulle_objc_foundation *foundation,
      uint16_t familybits);


//
// version is kept in the infraclass
//
static inline unsigned int
   _mulle_objc_infraclass_get_taggedpointerindex( struct _mulle_objc_infraclass *infra)
{
   return( (unsigned int) (uintptr_t) _mulle_atomic_pointer_read( &infra->taggedpointerindex));
}


// 1: it has worked, 0: someone else was faster, can only be set once
static inline int
   _mulle_objc_infraclass_set_coderversion( struct _mulle_objc_infraclass *infra,
                                            uintptr_t value)
{
   if( ! value)
      return( 1);
   return( _mulle_atomic_pointer_cas( &infra->coderversion,
                                      (void *) value,
                                      NULL));
}


// 1: it has worked, 0: someone else was faster
static inline int
   _mulle_objc_infraclass_set_taggedpointerindex( struct _mulle_objc_infraclass *infra,
                                                  unsigned int value)
{
   if( ! value)
      return( 1);
   assert( value <= 0x7);
   return( _mulle_atomic_pointer_cas( &infra->taggedpointerindex,
                                      (void *) (uintptr_t) value,
                                      NULL));
}


static inline mulle_objc_hash_t
   _mulle_objc_infraclass_get_ivarhash( struct _mulle_objc_infraclass *infra)
{
   return( infra->ivarhash);
}


static inline void
   _mulle_objc_infraclass_set_ivarhash( struct _mulle_objc_infraclass *infra,
                                        mulle_objc_hash_t ivarhash)
{
   infra->ivarhash = ivarhash;
}


static inline int
   _mulle_objc_infraclass_is_taggedpointerclass( struct _mulle_objc_infraclass *infra)
{
   intptr_t   index;

   index = (intptr_t) _mulle_atomic_pointer_read( &infra->taggedpointerindex);
   return( index != 0);
}


# pragma mark - sanity check

MULLE_OBJC_RUNTIME_GLOBAL
int   mulle_objc_infraclass_is_sane( struct _mulle_objc_infraclass *infra);



static inline  int   mulle_objc_infraclass_is_subclass( struct _mulle_objc_infraclass *infra,
                                                        struct _mulle_objc_infraclass *kindofcls)
{
   if( ! kindofcls)
      return( 1);

   while( infra)
   {
      if( infra == kindofcls)
         return( 1);
      infra = _mulle_objc_infraclass_get_superclass( infra);
   }
   return( 0);
}



# pragma mark - properties

MULLE_OBJC_RUNTIME_GLOBAL
int   mulle_objc_infraclass_add_propertylist( struct _mulle_objc_infraclass *infra,
                                              struct _mulle_objc_propertylist *list);

MULLE_OBJC_RUNTIME_GLOBAL
void   mulle_objc_infraclass_add_propertylist_nofail( struct _mulle_objc_infraclass *infra,
                                                      struct _mulle_objc_propertylist *list);

MULLE_OBJC_RUNTIME_GLOBAL
struct _mulle_objc_property   *
   _mulle_objc_infraclass_search_property( struct _mulle_objc_infraclass *infra,
                                           mulle_objc_propertyid_t propertyid);

MULLE_OBJC_RUNTIME_GLOBAL
struct _mulle_objc_property  *
   mulle_objc_infraclass_search_property( struct _mulle_objc_infraclass *infra,
                                          mulle_objc_propertyid_t propertyid);


# pragma mark - ivar lists

MULLE_OBJC_RUNTIME_GLOBAL
int   _mulle_objc_infraclass_has_ivars( struct _mulle_objc_infraclass *infra);


MULLE_OBJC_RUNTIME_GLOBAL
int   mulle_objc_infraclass_add_ivarlist( struct _mulle_objc_infraclass *infra,
                                          struct _mulle_objc_ivarlist *list);

MULLE_OBJC_RUNTIME_GLOBAL
void   mulle_objc_infraclass_add_ivarlist_nofail( struct _mulle_objc_infraclass *infra,
                                                  struct _mulle_objc_ivarlist *list);


# pragma mark - ivars

MULLE_OBJC_RUNTIME_GLOBAL
struct _mulle_objc_ivar   *_mulle_objc_infraclass_search_ivar( struct _mulle_objc_infraclass *infra,
                                                               mulle_objc_ivarid_t ivarid);

MULLE_OBJC_RUNTIME_GLOBAL
struct _mulle_objc_ivar  *mulle_objc_infraclass_search_ivar( struct _mulle_objc_infraclass *infra,
                                                             mulle_objc_ivarid_t ivarid);


#pragma mark - walkers


MULLE_OBJC_RUNTIME_GLOBAL
mulle_objc_walkcommand_t
	_mulle_objc_infraclass_walk_ivars( struct _mulle_objc_infraclass *infra,
                                      unsigned int inheritance,
                                      mulle_objc_walkivarscallback_t f,
                                      void *userinfo);
MULLE_OBJC_RUNTIME_GLOBAL
mulle_objc_walkcommand_t
	_mulle_objc_infraclass_walk_properties( struct _mulle_objc_infraclass *infra,
                                           unsigned int inheritance,
                                           mulle_objc_walkpropertiescallback_t f,
                                           void *userinfo);

MULLE_OBJC_RUNTIME_GLOBAL
mulle_objc_walkcommand_t
	mulle_objc_infraclass_walk( struct _mulle_objc_infraclass   *infra,
                               enum mulle_objc_walkpointertype_t  type,
                               mulle_objc_walkcallback_t callback,
                               void *parent,
                               void *userinfo);

#pragma mark - some other methods, that are only defined on infraclass

MULLE_OBJC_RUNTIME_GLOBAL
int    mulle_objc_infraclass_is_mixin( struct _mulle_objc_infraclass *infra);

// check is same, but also emits warnings
MULLE_OBJC_RUNTIME_GLOBAL
int    mulle_objc_infraclass_check_mixin( struct _mulle_objc_infraclass *infra);


// hairy code for the compat layer
static inline void
  __mulle_objc_infraclass_set_instancesize( struct _mulle_objc_infraclass *infra,
                                            size_t size)
{
   infra->base.allocationsize = sizeof( struct _mulle_objc_objectheader) + size
   + infra->base.headerextrasize;
}


MULLE_OBJC_RUNTIME_GLOBAL
void   _mulle_objc_infraclass_call_categories_unload( struct _mulle_objc_infraclass *infra);

MULLE_OBJC_RUNTIME_GLOBAL
void   _mulle_objc_infraclass_call_finalize( struct _mulle_objc_infraclass *infra);

MULLE_OBJC_RUNTIME_GLOBAL
void   _mulle_objc_infraclass_call_unload( struct _mulle_objc_infraclass *infra);

MULLE_OBJC_RUNTIME_GLOBAL
void   _mulle_objc_infraclass_call_willfinalize( struct _mulle_objc_infraclass *infra);


// move where ?
static inline void
   _mulle_objc_infraclass_setup_if_needed( struct _mulle_objc_infraclass *infra)
{
   MULLE_OBJC_RUNTIME_GLOBAL
   int  _mulle_objc_class_setup( struct _mulle_objc_class *cls);

   if( ! _mulle_objc_infraclass_get_state_bit( infra, MULLE_OBJC_INFRACLASS_INITIALIZE_DONE))
      _mulle_objc_class_setup( _mulle_objc_infraclass_as_class( infra));
}


#pragma mark - class property lock (called by compiler-synthesized +lock/+unlock/+tryLock)

MULLE_OBJC_RUNTIME_GLOBAL
void   mulle_objc_infraclass_lock_classproperty( struct _mulle_objc_infraclass *infra);

MULLE_OBJC_RUNTIME_GLOBAL
void   mulle_objc_infraclass_unlock_classproperty( struct _mulle_objc_infraclass *infra);

MULLE_OBJC_RUNTIME_GLOBAL
int    mulle_objc_infraclass_trylock_classproperty( struct _mulle_objc_infraclass *infra);


#endif /* mulle_objc_infraclass_h */

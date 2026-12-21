//
//  mulle-objc-builtin.h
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
#ifndef mulle_objc_builtin_h__
#define mulle_objc_builtin_h__

#include "include.h"

#include "mulle-objc-call.h"
#include "mulle-objc-retain-release.h"
#include "mulle-objc-object-convenience.h"

#include <assert.h>

# pragma mark - compiler support

//
// use partial inline calls, to reduce code size
// for accessors, calls.
// TODO: code a generic mulle_objc_object_call function that uses various
//       callers dependening on optimization setting
//
#define MULLE_OBJC_NSCOPYING_PROTOCOLID          0x903fb1df
#define MULLE_OBJC_NSMUTABLECOPYING_PROTOCOLID   0x4aa86031


//
// THESE ARE DEFINED IN ..retain-release.h
//
// static inline void   *mulle_objc_object_call_release( void *self)
// {
//    return( mulle_objc_object_call_inline_partial( self,
//                                                   MULLE_OBJC_RELEASE_METHODID,
//                                                   self));
// }
//
//
// static inline void   *mulle_objc_object_call_retain( void *self)
// {
//    return( mulle_objc_object_call_inline_partial( self,
//                                                   MULLE_OBJC_RETAIN_METHODID,
//                                                   self));
// }


// MEMO: If you use mulle_objc_object_call_copy or 
//       mulle_objc_object_call_mutablecopy without the Objective-C compier
//       then it is critical that your C compiler defines TAO the same as
//       the runtime is compiled with, otherwise the conformsto goes awry.
//       See: cmake/CCompiler.cmake
//
static inline void   *mulle_objc_object_call_copy( void *self)
{
   void   *parameter[ 5];

   assert( ! self || mulle_objc_object_conformsto_protocolid( self, MULLE_OBJC_NSCOPYING_PROTOCOLID));
   return( mulle_objc_object_call_inline_partial( self,
                                                  MULLE_OBJC_COPY_METHODID,
                                                  parameter));
}


static inline void   *mulle_objc_object_call_mutablecopy( void *self)
{
   void   *parameter[ 5];

   assert( ! self || mulle_objc_object_conformsto_protocolid( self, MULLE_OBJC_NSMUTABLECOPYING_PROTOCOLID));
   return( mulle_objc_object_call_inline_partial( self,
                                                  MULLE_OBJC_MUTABLECOPY_METHODID,
                                                  parameter));
}


static inline void   *mulle_objc_object_call_mulle_allocator( void *self)
{
   void   *parameter[ 5];

   return( mulle_objc_object_call_inline_partial( self,
                                                  MULLE_OBJC_MULLE_ALLOCATOR_METHODID,
                                                  parameter));
}


//
// this is used by some property code
//
static inline void   *mulle_objc_object_call_autorelease( void *self)
{
   void   *parameter[ 5];

   return( mulle_objc_object_call_inline_partial( self,
                                                  MULLE_OBJC_AUTORELEASE_METHODID,
                                                  parameter));
}


static inline void   mulle_objc_object_call_willchange( void *self)
{
   void   *parameter[ 5];

   mulle_objc_object_call_inline_partial( self,
                                          MULLE_OBJC_WILLCHANGE_METHODID,
                                          parameter);
}


static inline void   *mulle_objc_object_call_willreadrelationship( void *self,
                                                                   void *value)
{
   return( mulle_objc_object_call_inline_partial( self,
                                                  MULLE_OBJC_WILLREADRELATIONSHIP_METHODID,
                                                  value));
}


static inline void   mulle_objc_object_call_addobject( void *self, void *value)
{
   mulle_objc_object_call_inline_partial( self,
                                          MULLE_OBJC_ADDOBJECT_METHODID,
                                          value);
}


static inline void   mulle_objc_object_call_removeobject( void *self, void *value)
{
   mulle_objc_object_call_inline_partial( self,
                                          MULLE_OBJC_REMOVEOBJECT_METHODID,
                                          value);
}

#ifndef NDEBUG

static inline void   assert_same_mulle_allocator( struct _mulle_objc_object *self,
                                                  struct _mulle_objc_object *value)
{
   if( ! value)
      return;
   if( ! _mulle_objc_object_lookup_implementation_no_forward( self, MULLE_OBJC_MULLE_ALLOCATOR_METHODID))
      return;
   if( ! _mulle_objc_object_lookup_implementation_no_forward( value, MULLE_OBJC_MULLE_ALLOCATOR_METHODID))
      return;

   assert( mulle_objc_object_call_mulle_allocator( value) ==
           mulle_objc_object_call_mulle_allocator( self));
}

#else
# define assert_same_mulle_allocator( self, value)
#endif

enum mulle_objc_property_accessor_strategy
{
   mulle_objc_property_accessor_autorelease   = 0x0,   // default
   mulle_objc_property_accessor_noautorelease = 0x1,   // getter
   mulle_objc_property_accessor_atomic        = 0x2,   // getter + setter
   mulle_objc_property_accessor_copy          = 0x4,   // setter
   mulle_objc_property_accessor_mutable_copy  = 0x8    // setter
};


//
// this is called by the compiler for retain or copy of objects only
// TODO: conceivably move this out of the runtime. This should optimize
// nicely, as is_copy/is_atomic are usually constants
//
static inline void
   mulle_objc_object_set_property_value( void *self,
                                         mulle_objc_methodid_t _cmd,
                                         ptrdiff_t offset,
                                         struct _mulle_objc_object *value,
                                         int strategy)
{
   void   **p_ivar;
   void   *old;

   MULLE_C_UNUSED( _cmd);

   if( ! self)
      return;

   // proetection against wrap-around to root meta, which then clobbers
   // the runtime struct !
   assert( _mulle_objc_class_is_infraclass( _mulle_objc_object_get_isa( self)));

   if( strategy & mulle_objc_property_accessor_copy)
   {
      if( strategy & mulle_objc_property_accessor_mutable_copy)  // da apple way
         value = mulle_objc_object_call_mutablecopy( value);
      else
         value = mulle_objc_object_call_copy( value);
   }
   else
      mulle_objc_object_call_retain( value);

   assert_same_mulle_allocator( self, value);

   p_ivar = (void **) &((char *) self)[ offset];
   if( strategy & mulle_objc_property_accessor_atomic)
   {
      // TODO: old and wrong (fix)
      old = _mulle_atomic_pointer_set( (mulle_atomic_pointer_t *) p_ivar, value);
      mulle_objc_object_call_autorelease( old);
   }
   else
   {
      mulle_objc_object_call_autorelease( *p_ivar);
      *p_ivar = value;
   }
}


//
// this is called by the compiler for a 'copy' of a C string (char *) property.
// 'char *' is not an object, so the string can not be copied by sending
// -copy to it. Instead it is duplicated with an allocator and the old value
// is freed with the same allocator.
//
// For an atomic property the universe allocator is used, because it has been
// prepared for abafree with mulle_aba_init (a class allocator generally has
// not). For a non-atomic property the allocator of the instance is used, which
// is also the allocator that frees instance memory.
//
MULLE_C_STATIC_ALWAYS_INLINE
void
   mulle_objc_object_set_property_cstring( void *self,
                                           mulle_objc_methodid_t _cmd,
                                           ptrdiff_t offset,
                                           char *value,
                                           int strategy)
{
   char                    **p_ivar;
   char                    *old;
   struct mulle_allocator  *allocator;

   MULLE_C_UNUSED( _cmd);

   if( ! self)
      return;

   // protection against wrap-around to root meta, which then clobbers
   // the runtime struct !
   assert( _mulle_objc_class_is_infraclass( _mulle_objc_object_get_isa( self)));

   p_ivar = (char **) &((char *) self)[ offset];

   if( strategy & mulle_objc_property_accessor_atomic)
   {
      struct _mulle_objc_universe   *universe;
      void                          *actual;

      // need universe allocator for abafree
      universe  = _mulle_objc_object_get_universe( self);
      allocator = _mulle_objc_universe_get_allocator( universe);

      old = (char *) _mulle_atomic_pointer_read( (mulle_atomic_pointer_t *) p_ivar);
      if( value == old)
         return;

      if( value)
         value = mulle_allocator_strdup( allocator, value);

      actual = __mulle_atomic_pointer_cas( (mulle_atomic_pointer_t *) p_ivar,
                                           value,
                                           old);
      if( actual == old)
         mulle_allocator_abafree( allocator, old);
      else
         mulle_allocator_free( allocator, value);
      return;
   }

   if( value == *p_ivar)
      return;

   allocator = _mulle_objc_infraclass_get_allocator(
                  _mulle_objc_class_as_infraclass(
                     _mulle_objc_object_get_isa( self)));
   if( value)
      value = mulle_allocator_strdup( allocator, value);

   mulle_allocator_free( allocator, *p_ivar);
   *p_ivar = value;
}


MULLE_C_STATIC_ALWAYS_INLINE
void   *
   mulle_objc_object_get_property_value( void *self,
                                         mulle_objc_methodid_t _cmd,
                                         ptrdiff_t offset,
                                         int strategy)
{
   void                            **p_ivar;
   void                            *value;
   struct _mulle_objc_foundation   *foundation;
   struct _mulle_objc_universe     *universe;

   MULLE_C_UNUSED( _cmd);

   // TODO: check if these self checks arent super superflous in terms of
   //       compiler emission )
   if( ! self)
      return( NULL);

   // protection against wrap-around to root meta, which then clobbers
   // the runtime struct !
   assert( _mulle_objc_class_is_infraclass( _mulle_objc_object_get_isa( self)));

   p_ivar = (void **) &((char *) self)[ offset];
   if( strategy & mulle_objc_property_accessor_atomic)
   {
      // TODO: wrong (fix!) can race with autorelease
      value = _mulle_atomic_pointer_read( (mulle_atomic_pointer_t *) p_ivar);
   }
   else
      value = *p_ivar;

   if( strategy & mulle_objc_property_accessor_noautorelease)
      return( value);

   if( value)
   {
      universe   = _mulle_objc_object_get_universe( value);
      foundation = _mulle_objc_universe_get_foundation( universe);
      value      = (*foundation->retain_autorelease)( value);
   }
   return( value);
}


static inline void   mulle_objc_object_add_to_container( void *self,
                                                         ptrdiff_t offset,
                                                         void *value)
{
   void   **p_ivar;

   // TODO: check if these self checks arent super superflous in terms of
   //       compiler emission )
   if( ! self)
      return;

   // protection against wrap-around to root meta, which then clobbers
   // the runtime struct !
   assert( _mulle_objc_class_is_infraclass( _mulle_objc_object_get_isa( self)));

   p_ivar = (void **) &((char *) self)[ offset];

   assert_same_mulle_allocator( self, value);
   mulle_objc_object_call_addobject( *p_ivar, value);
}


static inline void   mulle_objc_object_remove_from_container( void *self,
                                                              ptrdiff_t offset,
                                                              void *value)
{
   void   **p_ivar;

   // TODO: check if these self checks arent super superflous in terms of
   //       compiler emission )
   if( ! self)
      return;

   // protection against wrap-around to root meta, which then clobbers
   // the runtime struct !
   assert( _mulle_objc_class_is_infraclass( _mulle_objc_object_get_isa( self)));

   p_ivar = (void **) &((char *) self)[ offset];
   mulle_objc_object_call_removeobject( *p_ivar, value);
}


static inline void   mulle_objc_object_will_change( void *self)
{
   mulle_objc_object_call_willchange( self);
}


static inline void   mulle_objc_object_will_read_relationship( void *self,
                                                               ptrdiff_t offset)
{
   void   **p_ivar;

   // TODO: check if these self checks arent super superflous in terms of
   //       compiler emission )
   if( ! self)
      return;

   // protection against wrap-around to root meta, which then clobbers
   // the runtime struct !
   assert( _mulle_objc_class_is_infraclass( _mulle_objc_object_get_isa( self)));

   p_ivar  = (void **) &((char *) self)[ offset];
   *p_ivar = mulle_objc_object_call_willreadrelationship( self, *p_ivar);
}

#endif

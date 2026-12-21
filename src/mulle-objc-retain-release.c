//
//  mulle-objc-retain-release.c
//  mulle-objc-runtime
//
//  Copyright (c) 2018 Nat! - Mulle kybernetiK.
//  Copyright (c) 2014 Codeon GmbH.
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
#include "mulle-objc-retain-release.h"

#include "mulle-objc-call.h"
#include "mulle-objc-object-convenience.h"



uintptr_t  _mulle_objc_object_get_retaincount_notps_noslow( void *obj)
{
   struct _mulle_objc_objectheader    *header;
   intptr_t                            retaincount_1;

   header        = _mulle_objc_object_get_objectheader( obj);
   retaincount_1 = _mulle_objc_objectheader_get_retaincount_1( header);
   if( retaincount_1 == MULLE_OBJC_NEVER_RELEASE)
      return( MULLE_OBJC_NEVER_RELEASE);
   assert( retaincount_1 != MULLE_OBJC_SLOW_RELEASE);
   if( retaincount_1 == -1)
      return( 0);
   if( retaincount_1 < 0)
      return( retaincount_1 - INTPTR_MIN);
   return( retaincount_1 + 1);
}


uintptr_t  __mulle_objc_object_get_retaincount( void *obj)
{
   struct _mulle_objc_objectheader    *header;
   intptr_t                            retaincount_1;

   header        = _mulle_objc_object_get_objectheader( obj);
   retaincount_1 = _mulle_objc_objectheader_get_retaincount_1( header);
   if( retaincount_1 == MULLE_OBJC_NEVER_RELEASE)
      return( MULLE_OBJC_NEVER_RELEASE);
   if( retaincount_1 == MULLE_OBJC_SLOW_RELEASE)
   {
       void   *parameter[ 5];

       // if this recurses, it's the implementors fault, must not call __mulle_objc_object_get_retaincount
      return( (uintptr_t)  mulle_objc_object_call_inline_partial( obj, MULLE_OBJC_RETAINCOUNT_METHODID, parameter));
   }
   if( retaincount_1 == -1)
      return( 0);
   if( retaincount_1 < 0)
      return( retaincount_1 - INTPTR_MIN);
   return( retaincount_1 + 1);
}


/* ideally, we enter with retainCount == 0
   call finalize, afterwards retainCount is still 0
   then we call dealloc

   but finalize may up the retainCount and we don't want to
   call it again, nor do we want to call dealloc

   so we add INTPTR_MIN to the retainCount and only dealloc
   when we reach INTPTR_MIN again
 */

void  _mulle_objc_object_tryfinalizetrydealloc( void *obj)
{
   struct _mulle_objc_objectheader     *header;
   volatile intptr_t                   retaincount_1;  // volatile vooodo ?

   // when we enter this, we are single threaded if -1
   // but we are not when we have been finalized

   // can't finalize or dealloc constant objects
   assert( ! _mulle_objc_object_is_constant( obj));

   header        = _mulle_objc_object_get_objectheader( obj);
   retaincount_1 = (intptr_t) _mulle_atomic_pointer_read( &header->_retaincount_1);

   if( retaincount_1 == -1)  // yes ? :: single threaded(!)
   {
      // but potentially not anymore after that
      retaincount_1 += INTPTR_MIN + 1;
      _mulle_atomic_pointer_write( &header->_retaincount_1, (void *) retaincount_1);

      _mulle_objc_object_call_finalize( obj);

      // reread
      retaincount_1 = (intptr_t) _mulle_atomic_pointer_read( &header->_retaincount_1);
   }

   if( retaincount_1 == INTPTR_MIN)    // yes ? :: single threaded(!)
   {
      // set it back to be nice
      _mulle_atomic_pointer_write( &header->_retaincount_1, (void *) -1);
      _mulle_objc_object_call_dealloc( obj);
   }
}


//
// this is the "user" method to finalize
//
void  _mulle_objc_object_perform_finalize( void *obj)
{
   struct _mulle_objc_objectheader  *header;
   volatile intptr_t                retaincount_1;  // volatile vooodo ?
   intptr_t                         new_retaincount_1;

   //
   // can't finalize constant objects, why ? because we can't do the
   // retaincount to signal finalized state and running only once
   //
   assert( ! _mulle_objc_object_is_constant( obj));

   header = _mulle_objc_object_get_objectheader( obj);
   do
   {
      retaincount_1 = (intptr_t) _mulle_atomic_pointer_read( &header->_retaincount_1);
      if( retaincount_1 < 0)
         return;     // already finalized

      new_retaincount_1 = retaincount_1 + INTPTR_MIN + 1;
   }
   while( ! _mulle_atomic_pointer_cas( &header->_retaincount_1,
                                       (void *) new_retaincount_1,
                                       (void *) retaincount_1));

   _mulle_objc_object_call_finalize( obj);
}


void   _mulle_objc_objects_retain( void **objects, size_t n)
{
   void   **sentinel;

   // assume compiler can do unrolling
   sentinel = &objects[ n];

   while( objects < sentinel)
   {
      mulle_objc_object_call_retain( *objects++);
   }
}


void   _mulle_objc_objects_release( void **objects, size_t n)
{
   void   **sentinel;

   // assume compiler can do unrolling
   sentinel = &objects[ n];

   while( objects < sentinel)
   {
      mulle_objc_object_call_release( *objects++);
   }
}


void   _mulle_objc_objects_releaseandzero( void **objects, size_t n)
{
   void   **sentinel;
   void   *p;

   // assume compiler can do unrolling
   sentinel = &objects[ n];

   while( objects < sentinel)
   {
      p = *objects++;
      if( p)
      {
         objects[ -1] = 0;
         _mulle_objc_object_call_release( p);
      }
   }
}


void   mulle_objc_object_release2( void *obj, void *unused)
{
   MULLE_C_UNUSED( unused);

   mulle_objc_object_release_inline( obj);
}


// use this for hand written method methodlists of -retain only
void   *_mulle_objc_object_retain( void *obj, mulle_objc_methodid_t sel, void *param)
{
   MULLE_C_UNUSED( sel);
   MULLE_C_UNUSED( param);
   _mulle_objc_object_retain_inline( obj);
   return( obj);
}


// use this for hand written method methodlists of -retain only
void   *_mulle_objc_object_release( void *obj, mulle_objc_methodid_t sel, void *param)
{
   MULLE_C_UNUSED( sel);
   MULLE_C_UNUSED( param);
   mulle_objc_object_release_inline( obj);
   return( param);  // Bogus
}

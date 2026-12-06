//
//  mulle-objc-load.h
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
#ifndef mulle_objc_load_h__
#define mulle_objc_load_h__

#include "include.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "mulle-objc-uniqueid.h"


struct _mulle_objc_category;
struct _mulle_objc_callqueue;
struct _mulle_objc_class;
struct _mulle_objc_infraclass;
struct _mulle_objc_ivarlist;
struct _mulle_objc_methodlist;
struct _mulle_objc_propertylist;
struct _mulle_objc_protocollist;
struct _mulle_objc_superlist;
struct _mulle_objc_universe;


struct _mulle_objc_dependency
{
   mulle_objc_classid_t      classid;
   mulle_objc_categoryid_t   categoryid;
};


//
// mulle_concurrent_hashtable positive mode reserves the top intptr_t bit for
// migration. Class IDs are 32 bit, so ILP32 necessarily aliases IDs that only
// differ in that bit. The loader rechecks the full class ID before completing a
// waiter, making the rare alias a spurious wakeup rather than a wrong load.
//
static inline intptr_t
   _mulle_objc_classid_to_waitqueue_hash( mulle_objc_classid_t classid)
{
   uintptr_t   hash;

   hash = (uintptr_t) classid & (uintptr_t) INTPTR_MAX;
   if( ! hash)
      hash = (uintptr_t) INTPTR_MAX;
   return( (intptr_t) hash);
}


//
// up the number if binary loads are incompatible
// this is read and checked against by the compiler
//
#define MULLE_OBJC_RUNTIME_LOAD_VERSION   21


// future idea: specify more than one universe
struct _mulle_objc_loaduniverse
{
   mulle_objc_universeid_t          universeid;
   char                             *universename;
};


struct _mulle_objc_loadclassbase
{
   mulle_objc_classid_t              classid;
   char                              *classname;

   struct _mulle_objc_methodlist     *classmethods;
   struct _mulle_objc_methodlist     *instancemethods;
   struct _mulle_objc_propertylist   *classproperties;    // v21: → metaclass propertylist
   struct _mulle_objc_propertylist   *properties;

   struct _mulle_objc_protocollist   *protocols;

   char                              *origin;
};


struct _mulle_objc_loadclass
{
   struct _mulle_objc_loadclassbase  base;

   mulle_objc_hash_t                 classivarhash;

   mulle_objc_classid_t              superclassid;
   char                              *superclassname;
   mulle_objc_hash_t                 superclassivarhash;

   int                               fastclassindex;
   int                               instancesize;
   int                               classinstancesize;   // v21: size of class property ivars (incl. inherited)

   struct _mulle_objc_ivarlist       *instancevariables;
   struct _mulle_objc_ivarlist       *classvariables;     // v21: → metaclass ivarlist

   mulle_objc_classid_t              *mixinids;
};


struct _mulle_objc_loadmixin
{
   struct _mulle_objc_loadclassbase  base;
};


struct _mulle_objc_loadcategory
{
   mulle_objc_categoryid_t           categoryid;
   char                              *categoryname;

   mulle_objc_classid_t              classid;
   char                              *classname;           // useful ??
   mulle_objc_hash_t                 classivarhash;

   struct _mulle_objc_methodlist     *classmethods;       // contains categoryid
   struct _mulle_objc_methodlist     *instancemethods;
   struct _mulle_objc_propertylist   *classproperties;    // v21: → metaclass propertylist
   struct _mulle_objc_propertylist   *properties;

   struct _mulle_objc_protocollist   *protocols;
   mulle_objc_classid_t              *mixinids;

   char                              *origin;
};


// class
struct _mulle_objc_loadclasslist
{
   unsigned int                    n_loadclasses;
   struct _mulle_objc_loadclass    *loadclasses[ 1];
};


static inline size_t  mulle_objc_sizeof_loadclasslist( unsigned int n_loadclasses)
{
   return( sizeof( struct _mulle_objc_loadclasslist) +
                  (n_loadclasses - 1) * sizeof( struct _mulle_objc_loadclass *));
}

// mixin
struct _mulle_objc_loadmixinlist
{
   unsigned int                     n_loadmixins;
   struct _mulle_objc_loadmixin    *loadmixins[ 1];
};


static inline size_t  mulle_objc_sizeof_loadmixinlist( unsigned int n_loadmixins)
{
   return( sizeof( struct _mulle_objc_loadmixinlist) +
                  (n_loadmixins - 1) * sizeof( struct _mulle_objc_loadmixin *));
}


// category
struct _mulle_objc_loadcategorylist
{
   unsigned int                      n_loadcategories;
   struct _mulle_objc_loadcategory   *loadcategories[ 1];
};


static inline size_t  mulle_objc_sizeof_loadcategorylist( unsigned int n_load_categories)
{
   return( sizeof( struct _mulle_objc_loadcategorylist) +
           (n_load_categories - 1) * sizeof( struct _mulle_objc_loadcategory *));
}


struct _mulle_objc_loadstringlist
{
   unsigned int                n_loadstrings;
   struct _mulle_objc_object   *loadstrings[ 1];
};


struct _mulle_objc_loadhashedstring
{
   mulle_objc_uniqueid_t   uniqueid;
   char                    *string;
};


struct _mulle_objc_loadhashedstringlist
{
   unsigned int                          n_loadentries;
   struct _mulle_objc_loadhashedstring   loadentries[ 1];
};


MULLE_OBJC_RUNTIME_GLOBAL
int  mulle_objc_loadhashedstring_is_sane( struct _mulle_objc_loadhashedstring *p);

MULLE_OBJC_RUNTIME_GLOBAL
int   _mulle_objc_loadhashedstring_compare( struct _mulle_objc_loadhashedstring *a,
                                            struct _mulle_objc_loadhashedstring *b);

MULLE_OBJC_RUNTIME_GLOBAL
void   mulle_objc_loadhashedstring_sort( struct _mulle_objc_loadhashedstring *methods,
                                         unsigned int n);


MULLE_OBJC_RUNTIME_GLOBAL
char   *_mulle_objc_loadhashedstring_find( struct _mulle_objc_loadhashedstring *buf,
                                             unsigned int n,
                                             mulle_objc_uniqueid_t search);

static inline char   *
   mulle_objc_loadhashedstringlist_find( struct _mulle_objc_loadhashedstringlist *map,
                                           mulle_objc_uniqueid_t search)
{
   if( map)
      return( _mulle_objc_loadhashedstring_find( map->loadentries, map->n_loadentries, search));
   return( NULL);
}


MULLE_OBJC_RUNTIME_GLOBAL
char   *_mulle_objc_loadhashedstring_bsearch( struct _mulle_objc_loadhashedstring *buf,
                                              unsigned int n,
                                              mulle_objc_uniqueid_t search);

static inline char   *
   mulle_objc_loadhashedstringlist_search( struct _mulle_objc_loadhashedstringlist *map,
                                            mulle_objc_uniqueid_t search)
{
   if( map)
      return( _mulle_objc_loadhashedstring_bsearch( map->loadentries, map->n_loadentries, search));
   return( NULL);
}


static inline void   mulle_objc_loadhashedstringlist_sort( struct _mulle_objc_loadhashedstringlist *map)
{
   if( map)
      mulle_objc_loadhashedstring_sort( map->loadentries, map->n_loadentries);
}


//
// this adds version info to the loaded classes and the
// categories. .
//
enum _mulle_objc_loadinfobits
{
   // 8 bits universe bits
   _mulle_objc_loadinfo_unsorted            = 0x1,
   _mulle_objc_loadinfo_aaomode             = 0x2,
   _mulle_objc_loadinfo_notaggedptrs        = 0x4,
   _mulle_objc_loadinfo_nofastcalls         = 0x8,
   _mulle_objc_loadinfo_threadaffineobjects = 0x10,
   _mulle_objc_loadinfo_utf8_strings        = 0x20,
   _mulle_objc_loadinfo_propertylist_sorted = 0x40,
   // 0x80 still unused

   // 4 bits opti level
   _mulle_objc_loadinfo_optlevel_0          = (0 << 8),  // actual values...
   _mulle_objc_loadinfo_optlevel_1          = (1 << 8),
   _mulle_objc_loadinfo_optlevel_2          = (2 << 8),
   _mulle_objc_loadinfo_optlevel_3          = (3 << 8),
   _mulle_objc_loadinfo_optlevel_s          = (7 << 8),

   // 3 bits inline level
   _mulle_objc_loadinfo_inlinelevel_none    = (0 << 12),
   _mulle_objc_loadinfo_inlinelevel_minimal = (1 << 12),
   _mulle_objc_loadinfo_inlinelevel_partial = (2 << 12),
   _mulle_objc_loadinfo_inlinelevel_default = (3 << 12),
   _mulle_objc_loadinfo_inlinelevel_full    = (4 << 12),
   // 1 bit unused

   // Brainstormed. Not for real yet.
   // 12 bits used for code-features
   _mulle_objc_loadinfo_no_pointer_dereference_read   = 0x010000,
   _mulle_objc_loadinfo_no_pointer_dereference_write  = 0x020000,
   _mulle_objc_loadinfo_no_pointer_arithmetic         = 0x040000,
   _mulle_objc_loadinfo_no_c_data_pointer_changes     = 0x080000,

   _mulle_objc_loadinfo_no_c_function_pointer_changes = 0x100000,
   _mulle_objc_loadinfo_no_c_function_calls           = 0x200000,
   _mulle_objc_loadinfo_no_alloc_free                 = 0x400000,
   _mulle_objc_loadinfo_no_retain_release             = 0x800000

   // next  2 bits free for foundation (future: somehow)
   // last  2 bits free for user       (future: somehow)
};


//
// the load is the MULLE_OBJC_RUNTIME_LOAD_VERSION built into the compiler
// The runtime is the MULLE_OBJC_RUNTIME_VERSION read by the compiler.
// The foundation version is necessary for the fastcalls. Since the foundation
// defines the fastcalls and fastclasses, the foundation must match.
// Whenever the fastcall/fastclasses change you need to update the foundation
// number.
// There is no minor/major scheme with respect to foundation.
//
struct mulle_objc_loadversion
{
   uint32_t   load;
   uint32_t   runtime;
   uint32_t   foundation;
   uint32_t   user;
   uint32_t   bits;
};


struct _mulle_objc_loadinfo
{
   struct mulle_objc_loadversion             version;

   struct _mulle_objc_loaduniverse           *loaduniverse;
   struct _mulle_objc_loadclasslist          *loadclasslist;
   struct _mulle_objc_loadmixinlist  *loadmixinlist;
   struct _mulle_objc_loadcategorylist       *loadcategorylist;
   struct _mulle_objc_superlist              *loadsuperlist;
   struct _mulle_objc_loadstringlist         *loadstringlist;
   struct _mulle_objc_loadhashedstringlist   *loadhashedstringlist;  // optional for debugging

   char   *origin;
};


// should give the file that was used to compile it, if available
// can return NULL
MULLE_OBJC_RUNTIME_GLOBAL
char  *mulle_objc_loadinfo_get_origin( struct _mulle_objc_loadinfo *info);

# pragma mark  - "master" load call

//
// use this if the compiler was able to sort all protocol_uniqueids
// all method lists referenced by load_categories and loadclasses by
// their methodid. Anything passed to `mulle_objc_loadinfo_enqueue_nofail`
// must reside in permanent memory and not be freed until the universe
// is destructed.
//
MULLE_OBJC_RUNTIME_GLOBAL
void   mulle_objc_loadinfo_enqueue_nofail( struct _mulle_objc_loadinfo *info);

// checks that loadinfo is compatibly compiled
MULLE_OBJC_RUNTIME_GLOBAL
void    mulle_objc_universe_assert_loadinfo( struct _mulle_objc_universe *universe,
                                             struct _mulle_objc_loadinfo *info);


MULLE_OBJC_RUNTIME_GLOBAL
void
	mulle_objc_loadclass_print_unfulfilled_dependency( struct _mulle_objc_loadclass *info,
                                                      struct _mulle_objc_universe *universe);

MULLE_OBJC_RUNTIME_GLOBAL
void
	mulle_objc_loadcategory_print_unfulfilled_dependency( struct _mulle_objc_loadcategory *info,
                                                         struct _mulle_objc_universe *universe);

#endif

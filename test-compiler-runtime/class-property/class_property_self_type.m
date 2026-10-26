#include <mulle-objc-runtime/mulle-objc-runtime.h>
#include <stdio.h>

#pragma clang diagnostic ignored "-Wobjc-root-class"
#pragma clang diagnostic ignored "-Wobjc-property-implementation"

//
// self in + methods is the class object: it must remain compatible with
// Class/id, allow class message sends, inherited class ivars and [super].
//
@interface Foo
@property (class, assign) int base;
+ (Class) klass;
+ (id) identity;
+ (instancetype) instance;
@end

@implementation Foo

+ (Class) klass
{
   return( self);
}

+ (id) identity
{
   return( self);
}

+ (instancetype) instance
{
   return( (Foo *) self);
}

@end

@interface Bar : Foo
@property (class, assign) int own;
@end

@implementation Bar

+ (void) setup
{
   self->_base = 2;
   self->_own  = 3;
}

+ (int) total
{
   return( self->_base + [super base] + self->_own);
}

@end

int   main( void)
{
   if( (id) [Foo klass] != [Foo identity])
   {
      printf( "FAIL: Class/id mismatch\n");
      return( 1);
   }

   [Bar setup];
   if( [Bar total] != 7)
   {
      printf( "FAIL: total is %d, expected 7\n", [Bar total]);
      return( 1);
   }

   return( 0);
}

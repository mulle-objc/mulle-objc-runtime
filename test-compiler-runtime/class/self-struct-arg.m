#include <mulle-objc-runtime/mulle-objc-runtime.h>
#include <stdio.h>

#pragma clang diagnostic ignored "-Wobjc-root-class"


//
// [self take:[self make]] in a + method must pass the struct return value
// by address, just like [T take:[T make]] does.
//
typedef struct
{
   float   r;
   float   g;
   float   b;
   float   a;
} PlainColor;


@interface T

+ (int) take:(PlainColor) color;
+ (PlainColor) make;
+ (int) viaSelfClass;
+ (int) viaNamedClass;

@end


@implementation T

+ (int) take:(PlainColor) color
{
   return( color.r == 1.0f &&
           color.g == 2.0f &&
           color.b == 3.0f &&
           color.a == 4.0f);
}


+ (PlainColor) make
{
   PlainColor   color = { 1.0f, 2.0f, 3.0f, 4.0f };

   return( color);
}


+ (int) viaSelfClass
{
   return( [self take:[self make]]);
}


+ (int) viaNamedClass
{
   return( [T take:[T make]]);
}

@end


int   main( void)
{
   if( ![T viaSelfClass])
   {
      printf( "FAIL: struct argument via self was corrupted\n");
      return( 1);
   }

   if( ![T viaNamedClass])
   {
      printf( "FAIL: struct argument via named class was corrupted\n");
      return( 1);
   }

   return( 0);
}

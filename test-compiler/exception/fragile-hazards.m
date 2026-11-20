// Regression test for fragile @try exception handling with many locals.
//
// FragileHazards used to emit a single inline asm carrying one "*m" memory
// operand per local variable. Each memory operand needs a general purpose
// register, so on AArch64 a @try with ~30 locals exhausted the register file
// and compilation failed with:
//
//    error: inline assembly requires more registers than available
//
// The hazard operands are now emitted in small batches, so this must compile
// (and run) on every architecture, no matter how many locals are in scope.
//
// The locals are volatile so they are guaranteed to be stack allocas, even
// when compiled with optimization, which is what the hazards are built from.
#include <mulle-objc-runtime/mulle-objc-runtime.h>

#include <stdio.h>


int   main( void)
{
   volatile int   v00 =  0;
   volatile int   v01 =  1;
   volatile int   v02 =  2;
   volatile int   v03 =  3;
   volatile int   v04 =  4;
   volatile int   v05 =  5;
   volatile int   v06 =  6;
   volatile int   v07 =  7;
   volatile int   v08 =  8;
   volatile int   v09 =  9;
   volatile int   v10 = 10;
   volatile int   v11 = 11;
   volatile int   v12 = 12;
   volatile int   v13 = 13;
   volatile int   v14 = 14;
   volatile int   v15 = 15;
   volatile int   v16 = 16;
   volatile int   v17 = 17;
   volatile int   v18 = 18;
   volatile int   v19 = 19;
   volatile int   v20 = 20;
   volatile int   v21 = 21;
   volatile int   v22 = 22;
   volatile int   v23 = 23;
   volatile int   v24 = 24;
   volatile int   v25 = 25;
   volatile int   v26 = 26;
   volatile int   v27 = 27;
   volatile int   v28 = 28;
   volatile int   v29 = 29;
   volatile int   v30 = 30;
   volatile int   v31 = 31;
   volatile int   v32 = 32;
   volatile int   v33 = 33;
   volatile int   v34 = 34;
   volatile int   v35 = 35;
   volatile int   v36 = 36;
   volatile int   v37 = 37;
   volatile int   v38 = 38;
   volatile int   v39 = 39;

   @try
   {
      printf( "try\n");
   }
   @catch( id e)
   {
      printf( "unexpected exception: %p\n", e);
   }

   printf( "%d\n", v00 + v01 + v02 + v03 + v04 + v05 + v06 + v07 + v08 + v09
                 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19
                 + v20 + v21 + v22 + v23 + v24 + v25 + v26 + v27 + v28 + v29
                 + v30 + v31 + v32 + v33 + v34 + v35 + v36 + v37 + v38 + v39);
   return( 0);
}

// Compatibility definitions for compilers other than MSVC.

#pragma once

#include <stddef.h>
#include <type_traits>

//  The keywords and the predefined macros of MSVC, that clang provides for a
//  Windows target, but GCC does not.

#if defined( __GNUC__ ) && !defined( __clang__ )

#if defined( __x86_64__ )
#define _M_AMD64        100
#define _M_X64          100
#elif defined( __i386__ )
#define _M_IX86         600
#endif

#define __forceinline   inline __attribute__(( always_inline ))
#define __assume( exp ) do { if ( !( exp ) ) __builtin_unreachable(); } while ( 0 )
#define _int64          __int64
#define sealed          final

#endif  //  __GNUC__ && !__clang__

//  The Windows min() / max() are written as a conditional expression.  The
//  operands are often an ESE endian wrapper on one side and the underlying
//  integer on the other, which only MSVC accepts.  Let class types decay to
//  their value first, and leave all other types alone.
//
//  This has to be included before any header that defines min() or max().

#if defined( __clang__ ) || defined( __GNUC__ )

template< class T, size_t N >
constexpr T* OSFlatten_( T (&rg)[ N ], int )
{
    return rg;
}

template< class T >
constexpr auto OSFlatten_( const T& t, int ) -> typename std::enable_if< std::is_class< T >::value, decltype( +t ) >::type
{
    return +t;
}

template< class T >
constexpr const T& OSFlatten_( const T& t, long )
{
    return t;
}

#ifndef min
#define min( a, b )     ( ( OSFlatten_( ( a ), 0 ) < OSFlatten_( ( b ), 0 ) ) ? OSFlatten_( ( a ), 0 ) : OSFlatten_( ( b ), 0 ) )
#endif

#ifndef max
#define max( a, b )     ( ( OSFlatten_( ( a ), 0 ) > OSFlatten_( ( b ), 0 ) ) ? OSFlatten_( ( a ), 0 ) : OSFlatten_( ( b ), 0 ) )
#endif

#endif  //  __clang__

//  MSVC emits every inline function (/Zc:inline-), and the code relies on that when an
//  inline function is defined in one source file, but called from another one.  Other
//  compilers have to be told to emit such functions.

#if defined( __clang__ ) || defined( __GNUC__ )
#define INLINE_EMIT     inline __attribute__(( used ))
#else
#define INLINE_EMIT     inline
#endif

// Compatibility definitions for compilers other than MSVC.

#pragma once

//  The Windows min() / max() are written as a conditional expression.  The
//  operands are often an ESE endian wrapper on one side and the underlying
//  integer on the other, which only MSVC accepts.  Let class types decay to
//  their value first, and leave all other types alone.
//
//  This has to be included before any header that defines min() or max().

#ifdef __clang__

template< bool fCond, class T >
struct OSEnableIf_
{
};

template< class T >
struct OSEnableIf_< true, T >
{
    typedef T type;
};

template< class T, size_t N >
constexpr T* OSFlatten_( T (&rg)[ N ], int )
{
    return rg;
}

template< class T >
constexpr auto OSFlatten_( const T& t, int ) -> typename OSEnableIf_< __is_class( T ), decltype( +t ) >::type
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

#ifdef __clang__
#define INLINE_EMIT     inline __attribute__(( used ))
#else
#define INLINE_EMIT     inline
#endif

// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.

//  The compiler intrinsics the synchronization library and the OS layer use, under names
//  of our own: GCC has no intrinsics for them, and the Windows headers may declare
//  functions with the names that MSVC uses.
//
//  NOTE:  DO NOT INCLUDE WINDOWS HEADERS IN THIS FILE

#ifndef _CCINTRIN_HXX_INCLUDED
#define _CCINTRIN_HXX_INCLUDED

#ifdef _MSC_VER

extern "C" {
#ifdef _M_IX86
#else  //  !_M_IX86
    void* __cdecl _InterlockedExchangePointer( void* volatile *Target, void* Value );
    void* __cdecl _InterlockedCompareExchangePointer( void* volatile *_Destination, void* _Exchange, void* _Comparand );

    #pragma intrinsic( _InterlockedExchangePointer )
    #pragma intrinsic( _InterlockedCompareExchangePointer )
#endif  //  _M_IX86
} // extern "C"

#define OSInterlockedExchange _InterlockedExchange
#define OSInterlockedExchangePointer _InterlockedExchangePointer
#define OSInterlockedCompareExchange _InterlockedCompareExchange
#define OSInterlockedCompareExchange64 _InterlockedCompareExchange64
#define OSInterlockedCompareExchangePointer _InterlockedCompareExchangePointer
#define OSInterlockedExchangeAdd _InterlockedExchangeAdd
#define OSInterlockedExchangeAdd16 _InterlockedExchangeAdd16
#define OSInterlockedCompareExchange16 _InterlockedCompareExchange16
#define OSBitScanForward _BitScanForward
#define OSBitScanReverse _BitScanReverse
#define OSBitScanReverse64 _BitScanReverse64

#else // !_MSC_VER

//  Details:
//      http://gcc.gnu.org/onlinedocs/gcc-4.1.2/gcc/Atomic-Builtins.html
//      But there is another set here:
//          http://gcc.gnu.org/wiki/Atomic/GCCMM/LIbrary
//      that I didn't use, that maybe we should've.

inline LONG __cdecl OSInterlockedExchange( LONG volatile * _Target, LONG _Value )
{
    return __sync_lock_test_and_set( _Target, _Value );
}

inline void* __cdecl OSInterlockedExchangePointer( void* volatile *Target, void* Value )
{
    return __sync_lock_test_and_set( Target, Value );
}

inline LONG OSInterlockedCompareExchange( LONG volatile * _Destination, LONG _Exchange, LONG _Comparand )
{
    return __sync_val_compare_and_swap( _Destination, _Comparand, _Exchange );
}

inline __int64 OSInterlockedCompareExchange64( __int64 volatile * _Destination, __int64 _Exchange, __int64 _Comparand )
{
    return __sync_val_compare_and_swap( _Destination, _Comparand, _Exchange );
}

inline void* __cdecl OSInterlockedCompareExchangePointer( void* volatile *_Destination, void* _Exchange, void* _Comparand )
{
    return __sync_val_compare_and_swap( _Destination, _Comparand, _Exchange );
}

inline LONG __cdecl OSInterlockedExchangeAdd( LONG volatile * _Addend, LONG _Value )
{
    return __sync_fetch_and_add( _Addend, _Value );
}

inline SHORT OSInterlockedExchangeAdd16( SHORT volatile * _Addend, SHORT _Value )
{
    return __sync_fetch_and_add( _Addend, _Value );
}

inline SHORT OSInterlockedCompareExchange16( SHORT volatile * _Destination, SHORT _Exchange, SHORT _Comparand )
{
    return __sync_val_compare_and_swap( _Destination, _Comparand, _Exchange );
}

inline unsigned char OSBitScanForward( unsigned long * _Index, unsigned long _Mask )
{
    if ( !_Mask )
    {
        return 0;
    }
    *_Index = __builtin_ctzl( _Mask );
    return 1;
}

inline unsigned char OSBitScanReverse( unsigned long * _Index, unsigned long _Mask )
{
    if ( !_Mask )
    {
        return 0;
    }
    *_Index = 31 - __builtin_clzl( _Mask );
    return 1;
}

inline unsigned char OSBitScanReverse64( unsigned long * _Index, unsigned __int64 _Mask )
{
    if ( !_Mask )
    {
        return 0;
    }
    *_Index = 63 - __builtin_clzll( _Mask );
    return 1;
}

#if !defined( __clang__ ) && !defined( _rotl64 )
inline unsigned __int64 _rotl64( unsigned __int64 _Value, int _Shift )
{
    return ( _Value << ( _Shift & 63 ) ) | ( _Value >> ( -_Shift & 63 ) );
}
#endif

#endif // _MSC_VER

#endif  //  _CCINTRIN_HXX_INCLUDED

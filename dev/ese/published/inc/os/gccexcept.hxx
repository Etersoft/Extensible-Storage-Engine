// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.

//  GCC has no __try / __except. Pass the guarded block and the filter as
//  lambdas so that the filter can use local variables before Wine unwinds
//  the stack. The handler itself stays in the calling function.
//
//  A return in the guarded block returns from the lambda. A goto, break or
//  continue cannot leave it. GCC may optimize away stores to locals before
//  a faulting memory access, so the handler cannot rely on those stores.

#pragma once

typedef void ( __cdecl *PFNOSGuarded )( void* pvGuarded );
typedef LONG ( __stdcall *PFNOSExceptionFilter )( struct _EXCEPTION_POINTERS* pexp, void* pvFilter );

bool FOSExceptionGuard( PFNOSGuarded pfnGuarded, void* pvGuarded, PFNOSExceptionFilter pfnFilter, void* pvFilter );

template< class TFilter >
static LONG __stdcall LOSExceptionFilter_( struct _EXCEPTION_POINTERS* pexp, void* pvFilter )
{
    return ( *static_cast< TFilter* >( pvFilter ) )( pexp );
}

template< class TGuarded, class TFilter >
inline bool FOSExceptionGuard( TGuarded& guarded, TFilter filter )
{
    return FOSExceptionGuard( []( void* pv ) { ( *static_cast< TGuarded* >( pv ) )(); },
                              &guarded, LOSExceptionFilter_< TFilter >, &filter );
}

#define __try               if ( auto osGuarded = [&]() -> void
#define __except( filter )  ; FOSExceptionGuard( osGuarded, [&]( struct _EXCEPTION_POINTERS* const pexpFilter ) -> LONG \
                                { (void)pexpFilter; return ( filter ); } ) )

//  Only the filter has access to the exception pointers.
#undef GetExceptionInformation
#undef GetExceptionCode
#define GetExceptionInformation()   pexpFilter
#define GetExceptionCode()          ( pexpFilter->ExceptionRecord->ExceptionCode )

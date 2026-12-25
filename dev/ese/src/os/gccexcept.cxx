// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.

#if defined( __GNUC__ ) && !defined( __clang__ )

//  The Wine build defines this for clang. GCC needs the winecrt0 handlers.
#undef USE_COMPILER_EXCEPTIONS
#include <windows.h>
#include <wine/exception.h>
#include "gccexcept.hxx"

bool FOSExceptionGuard( PFNOSGuarded pfnGuarded, void* pvGuarded, PFNOSExceptionFilter pfnFilter, void* pvFilter )
{
    __TRY
    {
        pfnGuarded( pvGuarded );
    }
    __EXCEPT_CTX( pfnFilter, pvFilter )
    {
        return true;
    }
    __ENDTRY
    return false;
}

#endif  //  __GNUC__ && !__clang__

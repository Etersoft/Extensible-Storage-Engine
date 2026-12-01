// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.

//** SYSTEM **********************************************************

#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>
#include <limits.h>
#include <minmax.h>
#include <ctype.h>

#include <specstrings.h>

#include <algorithm>
#include <functional>
#include <memory>
using std::binary_search;
using std::copy_backward;
using std::distance;
using std::find;
using std::find_if;
using std::for_each;
using std::is_same;
using std::lower_bound;
using std::mem_fn;
using std::sort;
using std::unique_ptr;

//** COMPILER CONTROL ************************************************

#pragma warning ( disable : 4127 )  //  conditional expression is constant
#pragma warning ( disable : 4200 )  //  we allow zero sized arrays
#pragma warning ( disable : 4201 )  //  we allow unnamed structs/unions
#pragma warning ( disable : 4355 )  //  we allow the use of this in ctor-inits
#pragma warning ( 3 : 4244 )        //  do not hide data truncations
#pragma inline_depth( 255 )
#pragma inline_recursion( on )

//** OSAL *************************************************************

#define OS_LAYER_VIOLATIONS
#include "os.hxx"

//** JET API **********************************************************

#include "jet.h"                    //  Public JET API definitions

//** Checksum API *****************************************************

#include "checksum.hxx"

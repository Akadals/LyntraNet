// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LLYNTRA_ANNOTATIONS_H__
#define __INCL_LLYNTRA_ANNOTATIONS_H__

#if defined(_MSC_VER)
#include <sal.h>
#define LT_IN _In_
#define LT_OUT _Out_
#define LT_OUT_WRITES_BYTES_ALL(size) _Out_writes_bytes_all_(size)
#else
#define LT_IN
#define LT_OUT
#define LT_OUT_WRITES_BYTES_ALL(size)
#endif

#endif // __INCL_LLYNTRA_ANNOTATIONS_H__
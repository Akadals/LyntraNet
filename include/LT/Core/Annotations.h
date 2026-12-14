#pragma once

// Keep SAL metadata on MSVC without requiring its SDK in shared headers.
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

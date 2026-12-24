// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_MEMORY_H__
#define __INCL_LYNTRA_MEMORY_H__

#include <cstdint>
#include <cstring>
#include <cstddef>
#include <LT/Core/Annotations.h>

namespace LT::Memory
{
	template<size_t Size>
    void Copy(
        LT_OUT_WRITES_BYTES_ALL(Size)    void* _dest,
        LT_IN                            const void* _src
    );

    void Copy(
        LT_OUT_WRITES_BYTES_ALL(_size)   void* _dest,
        LT_IN                            const void* _src,
        LT_IN                            size_t _size
    );
}
#endif
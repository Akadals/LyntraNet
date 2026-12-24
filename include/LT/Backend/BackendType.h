// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <cstdint>

namespace LT
{
	enum class BackendType : uint8_t {
		NONE,
		IOCP,
		EPOLL,
		KQUEUE
	};

	enum class IOBackendType
	{
		None,
		IOCP,
		EPOLL,
		IO_URING,
		KQUEUE
	}; //임시 (플랫폼별로 사용 가능 타입 선언 예정)
}

// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_RING_BUFFER_H__
#define __INCL_LYNTRA_RING_BUFFER_H__

#include <LT/Core/Annotations.h>
#include <LT/Memory/Memory.h>
#include <atomic>
#include <memory>
#include <span>
#include <string_view>
#include <type_traits>
#include <algorithm>
#include <bit>

#include <LT/Concurrency/ConcurrentPolicy.h>

namespace LT {
	template<ConcurrentPolicy, size_t Size>
	class RingBuffer;

	template<typename T>
	struct RingBufferTraits;

	template<ConcurrentPolicy Policy, size_t Size>
	struct RingBufferTraits<RingBuffer<Policy, Size>>
	{
		static constexpr size_t Capacity = std::bit_ceil(Size);
		static constexpr size_t Mask = Capacity - 1;
	};

	template <typename Derived>
	class RingBufferContainer : public CRTPContainer<Derived> {
	protected:
		static constexpr size_t m_capacity =
			RingBufferTraits<Derived>::Capacity;

		static constexpr size_t m_mask =
			RingBufferTraits<Derived>::Mask;
		explicit RingBufferContainer() noexcept = default;
	public:

		size_t Size()		const noexcept { return this->DerivedImpl().SizeImpl(); }
		size_t Capacity()	const noexcept { return m_capacity; }

		template<size_t ByteSize>
		bool TryWrite(const std::byte* __restrict _src) noexcept
		{ return this->DerivedImpl().template TryWriteImpl<ByteSize>(_src); }
		bool TryWrite(const std::byte* __restrict _src, size_t _len) noexcept
		{ return this->DerivedImpl().TryWriteImpl(_src, _len); }
		bool TryWrite(std::span<const std::byte> _src) noexcept
		{ return this->DerivedImpl().TryWriteImpl(_src); }


		template<size_t ByteSize>
		bool TryRead(std::byte* __restrict _dest) noexcept
		{ return this->DerivedImpl().template TryReadImpl<ByteSize>(_dest); }
		bool TryRead(std::byte* __restrict _dest, size_t _len) noexcept
		{ return this->DerivedImpl().TryReadImpl(_dest, _len); }
		bool TryRead(std::span<std::byte> _dest) noexcept
		{ return this->DerivedImpl().TryReadImpl(_dest); }


		template<size_t ByteSize>
		void ReadPreview(std::byte* __restrict _dest) noexcept
		{ return this->DerivedImpl().template ReadPreviewImpl<ByteSize>(_dest); }
		void ReadPreview(std::byte* __restrict _dest, size_t _len) noexcept
		{ return this->DerivedImpl().ReadPreviewImpl(_dest, _len); }
		void ReadPreview(std::span<std::byte> _dest) noexcept
		{ return this->DerivedImpl().ReadPreviewImpl(_dest); }

		bool operator<<(std::span<const std::byte> _src) noexcept
		{ return this->DerivedImpl().TryWriteImpl(_src); }
		bool operator>>(std::span<std::byte> _dest) noexcept
		{ return this->DerivedImpl().TryReadImpl(_dest); }

		void Clear() noexcept { return this->DerivedImpl().ClearImpl(); }
	};

	template<size_t Size>
	class RingBuffer<SPSC, Size> : 
		public RingBufferContainer<RingBuffer<SPSC, Size>> {
		friend RingBufferContainer<RingBuffer<SPSC, Size>>;
	private:
		std::unique_ptr<std::byte[]> m_buffer;

		mutable CacheLineAtomic m_head;
		mutable CacheLineAtomic m_tail;
	public:
		RingBuffer() :
			m_buffer(std::make_unique<std::byte[]>(this->m_capacity)) {}
	private:
		template<size_t ByteSize>
		bool TryWriteImpl(const std::byte* __restrict _src)					noexcept;
		bool TryWriteImpl(const std::byte* __restrict _src, size_t _len)	noexcept;
		bool TryWriteImpl(std::span<const std::byte> _src)					noexcept;

		template<size_t ByteSize>
		bool TryReadImpl(std::byte* __restrict _dest)				noexcept;
		bool TryReadImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		bool TryReadImpl(std::span<std::byte> _dest)				noexcept;

		template<size_t ByteSize>
		void ReadPreviewImpl(std::byte* __restrict _dest)				noexcept;
		void ReadPreviewImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		void ReadPreviewImpl(std::span<std::byte> _dest)				noexcept;

		void ClearImpl()	noexcept;
		size_t SizeImpl()	const noexcept;
	};

	template<size_t Size>
	class RingBuffer<SPSC_UNSAFE, Size> : 
		public RingBufferContainer<RingBuffer<SPSC_UNSAFE, Size>> {
		friend RingBufferContainer<RingBuffer<SPSC_UNSAFE, Size>>;
	private:
		std::unique_ptr<std::byte[]> m_buffer;

		mutable CacheLineCached m_head;
		mutable CacheLineCached m_tail;
	public:
		RingBuffer() :
			m_buffer(std::make_unique<std::byte[]>(this->m_capacity)) {}
	private:
		template<size_t ByteSize>
		bool TryWriteImpl(const std::byte* __restrict _src)					noexcept;
		bool TryWriteImpl(const std::byte* __restrict _src, size_t _len)	noexcept;
		bool TryWriteImpl(std::span<const std::byte> _src)					noexcept;

		template<size_t ByteSize>
		bool TryReadImpl(std::byte* __restrict _dest)				noexcept;
		bool TryReadImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		bool TryReadImpl(std::span<std::byte> _dest)				noexcept;

		template<size_t ByteSize>
		void ReadPreviewImpl(std::byte* __restrict _dest)				noexcept;
		void ReadPreviewImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		void ReadPreviewImpl(std::span<std::byte> _dest)				noexcept;

		void ClearImpl()	noexcept;
		size_t SizeImpl()	const noexcept;
	};

	template<size_t Size>
	class RingBuffer<MPSC, Size> : 
		public RingBufferContainer<RingBuffer<MPSC, Size>> {
		friend RingBufferContainer<RingBuffer<MPSC, Size>>;
	private:
		size_t m_mask;

		mutable CacheLineAtomic m_head;
		mutable CacheLineAtomic m_tail;
	public:
		RingBuffer();
	private:
		template<size_t ByteSize>
		bool TryWriteImpl(const std::byte* __restrict _src)					noexcept;
		bool TryWriteImpl(const std::byte* __restrict _src, size_t _len)	noexcept;
		bool TryWriteImpl(std::span<const std::byte> _src)					noexcept;

		template<size_t ByteSize>
		bool TryReadImpl(std::byte* __restrict _dest)				noexcept;
		bool TryReadImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		bool TryReadImpl(std::span<std::byte> _dest)				noexcept;

		template<size_t ByteSize>
		void ReadPreviewImpl(std::byte* __restrict _dest)				noexcept;
		void ReadPreviewImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		void ReadPreviewImpl(std::span<std::byte> _dest)				noexcept;

		void ClearImpl()	noexcept;
		size_t SizeImpl()	const noexcept;
	};

	template<size_t Size>
	class RingBuffer<SPMC, Size> : 
		public RingBufferContainer<RingBuffer<SPMC, Size>> {
		friend RingBufferContainer<RingBuffer<SPMC, Size>>;
	private:
		size_t m_mask;

		mutable CacheLineAtomic m_head;
		mutable CacheLineAtomic m_tail;
	public:
		RingBuffer();
	private:
		template<size_t ByteSize>
		bool TryWriteImpl(const std::byte* __restrict _src)					noexcept;
		bool TryWriteImpl(const std::byte* __restrict _src, size_t _len)	noexcept;
		bool TryWriteImpl(std::span<const std::byte> _src)					noexcept;

		template<size_t ByteSize>
		bool TryReadImpl(std::byte* __restrict _dest)				noexcept;
		bool TryReadImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		bool TryReadImpl(std::span<std::byte> _dest)				noexcept;

		template<size_t ByteSize>
		void ReadPreviewImpl(std::byte* __restrict _dest)				noexcept;
		void ReadPreviewImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		void ReadPreviewImpl(std::span<std::byte> _dest)				noexcept;

		void ClearImpl()	noexcept;
		size_t SizeImpl()	const noexcept;
	};

	template<size_t Size>
	class RingBuffer<MPMC, Size> : 
		public RingBufferContainer<RingBuffer<MPMC, Size>> {
		friend RingBufferContainer<RingBuffer<MPMC, Size>>;
	private:
		std::unique_ptr<std::byte[]> m_buffer;

		size_t m_mask;

		mutable CacheLineAtomic m_reserveHead;
		mutable CacheLineAtomic m_publishHead;

		mutable CacheLineAtomic m_reserveTail;
		mutable CacheLineAtomic m_publishTail;
	public:
		RingBuffer();
	private:
		template<size_t ByteSize>
		bool TryWriteImpl(const std::byte* __restrict _src)					noexcept;
		bool TryWriteImpl(const std::byte* __restrict _src, size_t _len)	noexcept;
		bool TryWriteImpl(std::span<const std::byte> _src)					noexcept;

		template<size_t ByteSize>
		bool TryReadImpl(std::byte* __restrict _dest)				noexcept;
		bool TryReadImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		bool TryReadImpl(std::span<std::byte> _dest)				noexcept;

		template<size_t ByteSize>
		void ReadPreviewImpl(std::byte* __restrict _dest)				noexcept;
		void ReadPreviewImpl(std::byte* __restrict _dest, size_t _len)	noexcept;
		void ReadPreviewImpl(std::span<std::byte> _dest)				noexcept;

		void ClearImpl()	noexcept;
		size_t SizeImpl()	const noexcept;
	};

	struct ZeroCopyReadView
	{
		std::string_view first;
		std::string_view second;

		size_t Size() const noexcept { return first.size() + second.size(); }
		bool Empty() const noexcept { return first.empty() && second.empty(); }
	};

	template<size_t Size>
	class RingBuffer<ZeroCopy, Size> {
	public:
		struct Region
		{
			std::byte* firstPtr = nullptr;
			size_t firstSize = 0;
			std::byte* secondPtr = nullptr;
			size_t secondSize = 0;

			Region(
				LT_OUT_WRITES_BYTES_ALL(_firstSize)	std::byte* _firstPtr,
				LT_OUT								size_t _firstSize,
				LT_OUT_WRITES_BYTES_ALL(_secondSize)	std::byte* _secondPtr,
				LT_OUT								size_t _secondSize) :
				firstPtr(_firstPtr),
				firstSize(_firstSize),
				secondPtr(_secondPtr),
				secondSize(_secondSize
				) {}

			bool Empty() const
			{
				return firstSize + secondSize == 0;
			}
		};
		struct WriteRegion : public Region
		{
			size_t writableSize = 0;
			WriteRegion(
				LT_OUT_WRITES_BYTES_ALL(_firstSize)	std::byte* _firstPtr,
				LT_OUT								size_t _firstSize,
				LT_OUT_WRITES_BYTES_ALL(_secondSize) std::byte* _secondPtr,
				LT_OUT								size_t _secondSize,
				LT_OUT								size_t _writableSize) :
				Region(
					_firstPtr,
					_firstSize,
					_secondPtr,
					_secondSize),
				writableSize(_writableSize) {}
		};
		struct ReadRegion : public Region
		{
			size_t readableSize = 0;
			ReadRegion(
				LT_OUT_WRITES_BYTES_ALL(_firstSize)	std::byte* _firstPtr,
				LT_OUT								size_t _firstSize,
				LT_OUT_WRITES_BYTES_ALL(_secondSize) std::byte* _secondPtr,
				LT_OUT								size_t _secondSize,
				LT_OUT								size_t _readableSize
			) :
				Region(
					_firstPtr,
					_firstSize,
					_secondPtr,
					_secondSize),
				readableSize(_readableSize) {}
		};
	private:
		std::unique_ptr<std::byte[]> m_buffer;

		size_t m_capacity;
		size_t m_mask;

		mutable CacheLineAtomic m_head;
		mutable CacheLineAtomic m_tail;
	public:
		RingBuffer();

		WriteRegion AcquireWriteRegion();
		ReadRegion AcquireReadRegion();

		void CommitWrite(
			LT_IN size_t _size
		);
		void CommitRead(
			LT_IN size_t _size
		);
	};
}

#include <LT/Concurrency/detail/ConcurrentRingBuffer/ConcurrentRingBufferSPSC.inl>
#include <LT/Concurrency/detail/ConcurrentRingBuffer/ConcurrentRingBufferMPSC.inl>
#include <LT/Concurrency/detail/ConcurrentRingBuffer/ConcurrentRingBufferSPMC.inl>
#include <LT/Concurrency/detail/ConcurrentRingBuffer/ConcurrentRingBufferMPMC.inl>
#include <LT/Concurrency/detail/ConcurrentRingBuffer/ConcurrentRingBufferUnsafeSPSC.inl>
#include <LT/Concurrency/detail/ConcurrentRingBuffer/ConcurrentRingBufferZeroCopy.inl>
#endif //__INCL_LYNTRA_RING_BUFFER_H__
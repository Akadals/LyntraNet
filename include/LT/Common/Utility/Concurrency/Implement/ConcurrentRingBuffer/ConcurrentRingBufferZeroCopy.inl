namespace LT {
	template<size_t Size>
	RingBuffer<ZeroCopy, Size>::RingBuffer() {
		m_capacity = 1;
		while (m_capacity < Size) m_capacity <<= 1;

		m_mask = m_capacity - 1;
		m_buffer = std::make_unique<std::byte[]>(m_capacity);
	}
	template<size_t Size>
	RingBuffer<ZeroCopy, Size>::WriteRegion RingBuffer<ZeroCopy, Size>::AcquireWriteRegion()
	{
		size_t h = m_head.value.load(std::memory_order_acquire);
		size_t t = m_tail.value.load(std::memory_order_relaxed);

		size_t readable = t - h;
		size_t writable = m_capacity - readable;

		size_t headIdx = h & m_mask;
		size_t tailIdx = t & m_mask;

		size_t contiguous =
			(tailIdx >= headIdx)
			? (m_capacity - tailIdx)
			: (headIdx - tailIdx);
		size_t size =
			(std::min)(writable, contiguous);

		return
		{
			&m_buffer[tailIdx],
			size,
			&m_buffer[0],
			writable - size,
			writable
		};
	}

	template<size_t Size>
	RingBuffer<ZeroCopy, Size>::ReadRegion RingBuffer<ZeroCopy, Size>::AcquireReadRegion()
	{
		size_t h = m_head.value.load(std::memory_order_relaxed);
		size_t t = m_tail.value.load(std::memory_order_acquire);

		size_t readable = t - h;

		size_t headIdx = h & m_mask;
		size_t tailIdx = t & m_mask;

		size_t contiguous =
			(tailIdx >= headIdx)
			? tailIdx - headIdx
			: m_capacity - headIdx;

		size_t size =
			(std::min)(readable, contiguous);

		return
		{
			&m_buffer[headIdx],
			size,
			&m_buffer[0],
			readable - size,
			readable
		};
	}

	template<size_t Size>
	void RingBuffer<ZeroCopy, Size>::CommitWrite(size_t _size)
	{
		size_t tail = m_tail.value.load(std::memory_order_relaxed);
		m_tail.value.store(tail + _size, std::memory_order_release);
	}

	template<size_t Size>
	void RingBuffer<ZeroCopy, Size>::CommitRead(size_t _size)
	{
		size_t head = m_head.value.load(std::memory_order_relaxed);
		m_head.value.store(head + _size, std::memory_order_release);
	}
}
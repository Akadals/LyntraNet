namespace LT {
    template<typename T, size_t Size>
    LockFreePool<SPSC, T, Size>::LockFreePool()
        : m_nodes(std::make_unique<Slot[]>(Size)) {
        this->m_capacity.store(Size, std::memory_order_relaxed);
        for (size_t index = 1; index < Size; ++index) {
            m_nodes[index - 1].next.store(static_cast<std::uint32_t>(index), std::memory_order_relaxed);
        }
    }

    template<typename T, size_t Size>
    T* LockFreePool<SPSC, T, Size>::AcquireImpl() noexcept {
        const PoolHandle handle = AcquireHandle();
        if (handle.index == m_invalidIndex) return nullptr;

        return std::addressof(m_nodes[handle.index].object);
    }

    template<typename T, size_t Size>
    PoolLease<T> LockFreePool<SPSC, T, Size>::AcquireLeasedImpl() noexcept {
        const PoolHandle handle = AcquireHandle();
        if (handle.index == m_invalidIndex) return {};

        return PoolLease<T>(std::addressof(m_nodes[handle.index].object), this, handle,
            [](void* _pool, PoolHandle _handle) noexcept {
                static_cast<LockFreePool*>(_pool)->ReleaseHandle(_handle);
            });
    }

    template<typename T, size_t Size>
    void LockFreePool<SPSC, T, Size>::ReleaseImpl(T* _object) noexcept {
        if (!_object) return;

        size_t first = 0;
        size_t last = Size;
        const std::less<T*> less;
        while (first < last) {
            const size_t middle = first + (last - first) / 2;
            if (less(std::addressof(m_nodes[middle].object), _object)) {
                first = middle + 1;
            } else {
                last = middle;
            }
        }

        if (first == Size || std::addressof(m_nodes[first].object) != _object) return;

        const auto lifecycle = m_nodes[first].lifecycle.load(std::memory_order_relaxed);
        ReleaseHandle({static_cast<std::uint32_t>(first), Generation(lifecycle)});
    }

    template<typename T, size_t Size>
    void LockFreePool<SPSC, T, Size>::ReleaseImpl(PoolLease<T> _lease) noexcept {
        _lease.Reset();
    }

    template<typename T, size_t Size>
    PoolHandle LockFreePool<SPSC, T, Size>::AcquireHandle() noexcept {
        auto current = m_head.load(std::memory_order_acquire);
        for (;;) {
            const PoolHead head = UnpackHead(current);
            if (head.index == m_invalidIndex) return {m_invalidIndex, 0};

            Slot& node = m_nodes[head.index];
            const auto next = node.next.load(std::memory_order_relaxed);
            if (m_head.compare_exchange_weak(current, Pack(next, head.generation + 1),
                    std::memory_order_acquire, std::memory_order_acquire)) {
                const auto generation = Generation(node.lifecycle.load(std::memory_order_relaxed)) + 1u;
                node.lifecycle.store(PackState(PoolObjectState::IN_USE, generation), std::memory_order_relaxed);
                return {head.index, generation};
            }
        }
    }

    template<typename T, size_t Size>
    void LockFreePool<SPSC, T, Size>::ReleaseHandle(PoolHandle _handle) noexcept {
        Slot& node = m_nodes[_handle.index];
        auto expected = PackState(PoolObjectState::IN_USE, _handle.generation);
        const auto freeState = PackState(PoolObjectState::FREE, _handle.generation);
        if (!node.lifecycle.compare_exchange_strong(expected, freeState, std::memory_order_relaxed)) return;

        auto current = m_head.load(std::memory_order_relaxed);
        for (;;) {
            const PoolHead head = UnpackHead(current);
            node.next.store(head.index, std::memory_order_relaxed);
            if (m_head.compare_exchange_weak(current, Pack(_handle.index, head.generation + 1),
                    std::memory_order_release, std::memory_order_relaxed)) {
                return;
            }
        }
    }

    template<typename T, size_t Size>
    constexpr std::uint64_t LockFreePool<SPSC, T, Size>::Pack(std::uint32_t _value, std::uint32_t _generation) noexcept {
        return (static_cast<std::uint64_t>(_generation) << 32) | _value;
    }

    template<typename T, size_t Size>
    constexpr std::uint64_t LockFreePool<SPSC, T, Size>::PackState(PoolObjectState _state, std::uint32_t _generation) noexcept {
        return Pack(static_cast<std::uint32_t>(_state), _generation);
    }

    template<typename T, size_t Size>
    constexpr std::uint32_t LockFreePool<SPSC, T, Size>::Generation(std::uint64_t _value) noexcept {
        return static_cast<std::uint32_t>(_value >> 32);
    }

    template<typename T, size_t Size>
    constexpr PoolHead LockFreePool<SPSC, T, Size>::UnpackHead(std::uint64_t _value) noexcept {
        return {static_cast<std::uint32_t>(_value), Generation(_value)};
    }

    template<typename T>
    LockFreePool<SPSC, T, 0>::LockFreePool(size_t _size) {
        if (_size == 0 || _size > UINT32_MAX) {
            throw std::invalid_argument("LockFreePool size must be in [1, UINT32_MAX]");
        }

        for (size_t index = 0; index < _size; ++index) {
            PoolNode* node = AddNode();
            node->next = m_available;
            m_available = node;
        }
    }

    template<typename T>
    size_t LockFreePool<SPSC, T, 0>::BucketIndex(T* _object) const noexcept {
        return std::hash<T*>{}(_object) % m_buckets.size();
    }

    template<typename T>
    auto LockFreePool<SPSC, T, 0>::AddNode() -> PoolNode* {
        PoolNode* node = std::addressof(m_nodes.emplace_front(this));
        auto& bucket = m_buckets[BucketIndex(std::addressof(node->object))];
        node->bucketNext = bucket.load(std::memory_order_relaxed);
        bucket.store(node, std::memory_order_release);
        this->m_capacity.fetch_add(1, std::memory_order_relaxed);
        return node;
    }

    template<typename T>
    auto LockFreePool<SPSC, T, 0>::AcquireNode() noexcept -> PoolNode* {
        if (!m_available) {
            m_available = m_returned.exchange(nullptr, std::memory_order_acquire);
        }

        PoolNode* node = m_available;
        if (node) {
            m_available = node->next;
        } else {
            try {
                node = AddNode();
            } catch (...) {
                return nullptr;
            }
        }

        node->generation.fetch_add(1, std::memory_order_relaxed);
        return node;
    }

    template<typename T>
    T* LockFreePool<SPSC, T, 0>::AcquireImpl() noexcept {
        PoolNode* node = AcquireNode();
        return node ? std::addressof(node->object) : nullptr;
    }

    template<typename T>
    PoolLease<T> LockFreePool<SPSC, T, 0>::AcquireLeasedImpl() noexcept {
        PoolNode* node = AcquireNode();
        if (!node) return {};

        const PoolHandle handle{0, node->generation.load(std::memory_order_relaxed)};
        return PoolLease<T>(std::addressof(node->object), node, handle,
            [](void* _context, PoolHandle _handle) noexcept {
                auto* node = static_cast<PoolNode*>(_context);
                node->owner->ReleaseNode(node, _handle.generation);
            });
    }

    template<typename T>
    void LockFreePool<SPSC, T, 0>::ReleaseImpl(T* _object) noexcept {
        if (!_object) return;

        PoolNode* node = m_buckets[BucketIndex(_object)].load(std::memory_order_acquire);
        while (node && std::addressof(node->object) != _object) {
            node = node->bucketNext;
        }
        if (node) {
            ReleaseNode(node, node->generation.load(std::memory_order_relaxed));
        }
    }

    template<typename T>
    void LockFreePool<SPSC, T, 0>::ReleaseImpl(PoolLease<T> _lease) noexcept {
        _lease.Reset();
    }

    template<typename T>
    void LockFreePool<SPSC, T, 0>::ReleaseNode(PoolNode* _node, std::uint32_t _generation) noexcept {
        if ((_generation & 1u) == 0) return;
        if (!_node->generation.compare_exchange_strong(_generation, _generation + 1,
                std::memory_order_relaxed)) return;

        auto head = m_returned.load(std::memory_order_relaxed);
        do {
            _node->next = head;
        } while (!m_returned.compare_exchange_weak(head, _node,
            std::memory_order_release, std::memory_order_relaxed));
    }
}

#pragma once

#include <cstddef>
#include <vector>
#include <memory>
#include <utility>
#include <new>
#include <cassert>

namespace me
{
    template<typename T, std::size_t ChunkSize = 65536>
    class ObjectPool
    {
public:
        ObjectPool() { AllocateChunk(); }
        ~ObjectPool() = default;

        ObjectPool(const ObjectPool&) = delete;
        ObjectPool& operator= (const ObjectPool&) = delete;

        template<typename... Args>
        T* Acquire(Args&&... args)
        {
            if (free_list_ ==nullptr)
            {
                AllocateChunk();
            }
            Slot* slot = free_list_;
            free_list_ = free_list_->next_free;
            ++in_use_;
            // Placement New：在已预分配好的内存地址上原地构造对象，0 次 malloc！
            return new (slot->stroage) T(std::forward<Args>(args)...);
        }

        void Release(T* ptr)
        {
            assert(ptr != nullptr);
            assert(in_use_ > 0);

            ptr->~T();
            auto* slot = reinterpret_cast<Slot*>(ptr);
            slot->next_free = free_list_;
            free_list_ = slot;
            --in_use_;
        }

        [[nodiscard]] std::size_t InUse() const { return in_use_; }
        [[nodiscard]] std::size_t Capacity() const { return ChunkSize * chunks_.size(); }
private:
        union Slot
        {
            Slot* next_free;
            alignas(T) std::byte stroage[sizeof(T)];
        };
        
        void AllocateChunk()
        {
            auto chunk = std::make_unique<Slot[]>(ChunkSize);

            for (std::size_t i = 0; i < ChunkSize - 1; i++)
            {
                chunk[i].next_free = &chunk[i + 1];
            }

            chunk[ChunkSize - 1].next_free = free_list_;
            free_list_ = &chunk[0];
            chunks_.push_back(std::move(chunk));
        }


        Slot* free_list_ {nullptr};
        std::vector<std::unique_ptr<Slot[]>> chunks_;
        std::size_t in_use_ {0};
    };

} // namespace me

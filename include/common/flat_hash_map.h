#pragma once

#include <cstdint>
#include <vector>
namespace me
{
// 专为整数 Key (如 OrderId) 设计的开放寻址线性探测哈希表
// 特点：连续内存(Cache友好)、热路径零单节点分配、后移删除(无墓碑退化)
    template<typename Key, typename Value>
    class  FlatHashMap
    {
public:
        explicit FlatHashMap(std::size_t initial_capacity = 1024)
        {
            std::size_t cap = 16;
            while (cap < initial_capacity) cap <<= 1;
            table_.resize(cap);
            mask_ = cap - 1; 
        }

        bool Insert(Key key, Value value)
        {
            if ((size_ + 1) * 2 > table_.size()) // 负载因子大于0.5就考虑扩容，保证线性探测极短
            {
                Rehash(table_.size() * 2);
            }

            std::size_t idx = Hash(key) & mask_; // 当 x 为二次幂的时候， x % N = x & (N - 1)
            while (table_[idx].occupied)
            {
                if (table_[idx].key == key)
                {
                    return false;
                }
                idx = (idx + 1) & mask_;
            }

            table_[idx] = Entry{key, value, true};
            ++size_;
            return true;
        }

        [[nodiscard]] Value* Find(Key key) noexcept
        {
            std::size_t idx = Hash(key) & mask_;
            while (table_[idx].occupied)
            {
                if (table_[idx].key == key)
                {
                    return &table_[idx].value;
                }
                idx = (idx + 1) & mask_;
            }
            return nullptr;
        }

        bool Erase(Key key)
        {
            std::size_t idx = Hash(key) & mask_;
            while (table_[idx].occupied)
            {
                if (table_[idx].key == key)
                {
                    --size_;
                    std::size_t hole = idx;
                    std::size_t cur = (idx + 1) & mask_;
                    while (table_[cur].occupied)
                    {
                        std::size_t ideal = Hash(table_[cur].key) & mask_;
                        if (((cur - ideal) & mask_) >= ((cur - hole) & mask_))
                        {
                            table_[hole] = table_[cur];
                            hole = cur;
                        }
                        cur = (cur + 1) & mask_;
                    }
                    table_[hole].occupied = false;
                    return true;
                }
                idx = (idx + 1) & mask_;
            }
            return false;
        }

        [[nodiscard]] bool Contains(Key key) const noexcept
        {
            std::size_t idx = Hash(key) & mask_;
            while (table_[idx].occupied)
            {
                if (table_[idx].key == key)
                {
                    return true;
                }
                idx = (idx + 1) & mask_;
            }
            return false;
        }

        template<typename Func>
        void ForEach(Func&& fn) const
        {
            for (const auto& entry : table_)
            {
                if (entry.occupied) fn(entry.key, entry.value);
            }
        }

        [[nodiscard]] std::size_t Size() const noexcept { return size_; }
        [[nodiscard]] bool Empty() const noexcept { return size_ == 0; }

private:
        static std::size_t Hash(Key key) noexcept // // SplitMix64 混淆，打散连续递增的 OrderId，大幅减少哈希冲突
        {
            std::uint64_t x = static_cast<std::uint64_t>(key);
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;

            return static_cast<std::size_t>(x ^ (x >> 31));
        }

        void Rehash(std::size_t new_cap)
        {
            std::vector<Entry> old_table = std::move(table_);
            table_.assign(new_cap, Entry{});
            mask_ = new_cap - 1;
            size_ = 0;

            for (const auto& entry : old_table)
            {
                if (entry.occupied)
                {
                    Insert(entry.key, entry.value);
                }
            }
        }


        struct Entry
        {
            Key key {};
            Value value {};
            bool occupied {false};
        };
        
        std::vector<Entry> table_;
        std::size_t size_ {0};
        std::size_t mask_ {0};
    };
    
} // namespace me

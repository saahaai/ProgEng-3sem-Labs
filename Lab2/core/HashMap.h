#ifndef LAB2_HASHMAP_H
#define LAB2_HASHMAP_H

#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <string>
#include <utility>
#include <limits>
#include <new>
#include "UnqPtr.h"
#include "../errors/exceptions.h"
#include "DynamicArray.h"
#include "IDictionary.h"

constexpr std::uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
constexpr std::uint64_t FNV_PRIME = 1099511628211ULL;

inline std::uint64_t HashString(const std::string& str) noexcept {
    std::uint64_t hash = FNV_OFFSET_BASIS;
    for (const unsigned char c : str) hash = (hash ^ c) * FNV_PRIME;
    return hash;
}

template <typename TValue>
class HashMap : public IDictionary<std::string, TValue> {
private:
    struct Node {
        std::string key;
        TValue value;
        UnqPtr<Node> next;
        Node(std::string&& key, TValue&& value)
            : key(std::move(key)), value(std::move(value)), next(nullptr) {}
        ~Node() noexcept {
            while (next) {
                auto removed = std::move(next);
                next = std::move(removed->next);
            }
        }
    };

    std::size_t size_;
    DynamicArray<UnqPtr<Node>> buckets_;
    bool autoRehash_;
    std::size_t growthFactor_;
    std::size_t rehashCount_ = 0;

    static constexpr std::size_t MaxBuckets =
    static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ) / sizeof(UnqPtr<Node>);

    static auto AllocateBuckets(std::size_t count) {
        if (count > MaxBuckets)
            throw OverflowException(
                "HashMap: переполнение числа корзин"
            );

        return DynamicArray<UnqPtr<Node>>(
            static_cast<int>(count)
        );
    }

    static std::size_t GrowLimit(std::size_t count) noexcept {
        return count / 4 * 3 + (count % 4 * 3) / 4;
    }

public:
    explicit HashMap(std::size_t init_bucketCount = 16,
                     bool autoRehash = true, std::size_t growthFactor = 2);

    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;
    HashMap(HashMap&& other) noexcept;
    HashMap& operator=(HashMap&& other) noexcept;

    TValue* Find(const std::string& key);

    const TValue* Find(const std::string& key) const;

    bool Insert(std::string key, TValue value);

    bool TryRemove(const std::string& key);

    void Rehash(std::size_t newBucketCount);

    bool ContainsKey(const std::string& key) const override {
        return Find(key) != nullptr;
    }

    TValue& Get(const std::string& key) override {
        auto* value = Find(key);
        if (!value) throw InvalidArgumentException("HashMap: ключ не найден");
        return *value;
    }

    const TValue& Get(const std::string& key) const override {
        const auto* value = Find(key);
        if (!value) throw InvalidArgumentException("HashMap: ключ не найден");
        return *value;
    }

    void Add(std::string key, TValue value) override {
        if (!Insert(std::move(key), std::move(value)))
            throw InvalidArgumentException("HashMap: вставка невозможна");
    }

    void Remove(const std::string& key) override {
        if (!TryRemove(key)) throw InvalidArgumentException("HashMap: ключ не найден");
    }

    std::size_t Size() const {
        return size_;
    }
    std::size_t BucketCount() const {
        return buckets_.GetSize();
    }
    std::size_t GetCount() const override {
        return Size();
    }
    std::size_t GetCapacity() const override {
        const auto count = BucketCount();
        if (count == 0) return 0;
        if (!autoRehash_) return std::numeric_limits<std::size_t>::max();
        return std::max(size_, GrowLimit(count));
    }

    double LoadFactor() const {
        return buckets_.GetSize() ? static_cast<double>(size_) / buckets_.GetSize() : 0.0;
    }

    std::size_t NonEmptyBucketCount() const;

    std::size_t MaxChainLength() const;

    std::size_t RehashCount() const {
        return rehashCount_;
    }

    std::size_t EstimatedStructuralBytes() const {
        return sizeof(*this)
            + static_cast<std::size_t>(buckets_.GetCapacity())
                * sizeof(UnqPtr<Node>)
            + size_ * sizeof(Node);
    }

    std::size_t CollisionCount() const {
        return size_ - NonEmptyBucketCount();
    }

    template <typename Func>
    void ForEach(Func&& visit) const;
};

template <typename TValue>
HashMap<TValue>::HashMap(
    std::size_t init_bucketCount,
    bool autoRehash,
    std::size_t growthFactor
)
    : size_(0), buckets_(),
      autoRehash_(autoRehash),
      growthFactor_(growthFactor) {

    if (init_bucketCount == 0 || growthFactor < 2)
        throw InvalidArgumentException(
            "HashMap: неверные параметры таблицы"
        );

    buckets_ = AllocateBuckets(init_bucketCount);
}

template <typename TValue>
HashMap<TValue>::HashMap(HashMap&& other) noexcept
    : size_(std::exchange(other.size_, 0)),
      buckets_(std::move(other.buckets_)),
      autoRehash_(other.autoRehash_),
      growthFactor_(other.growthFactor_),
      rehashCount_(std::exchange(other.rehashCount_, 0)) {}

template <typename TValue>
HashMap<TValue>& HashMap<TValue>::operator=(HashMap&& other) noexcept {
    if (this != &other) {
        buckets_ = std::move(other.buckets_);
        size_ = std::exchange(other.size_, 0);
        autoRehash_ = other.autoRehash_;
        growthFactor_ = other.growthFactor_;
        rehashCount_ = std::exchange(other.rehashCount_, 0);
    }
    return *this;
}

template <typename TValue>
const TValue* HashMap<TValue>::Find(const std::string& key) const {
    if (buckets_.GetSize() == 0) return nullptr;
    std::size_t i = HashString(key) % buckets_.GetSize();
    const UnqPtr<Node>* current = &buckets_.GetRef(i);
    while (*current) {
        if ((*current)->key == key) return &((*current)->value);
        current = &((*current)->next);
    }
    return nullptr;
}

template <typename TValue>
TValue* HashMap<TValue>::Find(const std::string& key) {
    return const_cast<TValue*>(static_cast<const HashMap&>(*this).Find(key));
}

template <typename TValue>
bool HashMap<TValue>::Insert(std::string key, TValue value) {
    if (Find(key)) return false;
    if (size_ == std::numeric_limits<std::size_t>::max())
        throw OverflowException("HashMap: переполнение размера");
    std::size_t target = buckets_.GetSize() == 0 ? 1 : buckets_.GetSize();
    if (autoRehash_) {
        while (size_ + 1 > GrowLimit(target)) {
            if (target > MaxBuckets / growthFactor_)
                throw OverflowException("HashMap: переполнение числа корзин");
            target *= growthFactor_;
        }
    }
    const auto hash = HashString(key);
    auto ins = MakeUnq<Node>(std::move(key), std::move(value));
    if (target != buckets_.GetSize()) Rehash(target);
    const std::size_t i = hash % buckets_.GetSize();
    ins->next = std::move(buckets_.GetRef(i));
    buckets_.GetRef(i) = std::move(ins);
    ++size_;
    return true;
}

template <typename TValue>
bool HashMap<TValue>::TryRemove(const std::string& key) {
    if (buckets_.GetSize() == 0) return false;
    std::size_t i = HashString(key) % buckets_.GetSize();
    UnqPtr<Node>* current = &buckets_.GetRef(i);
    while (*current) {
        if ((*current)->key == key) {
            auto removed = std::move(*current);
            *current = std::move(removed->next);
            --size_;
            if (autoRehash_ && buckets_.GetSize() > 1 &&
                LoadFactor() < 0.375 / static_cast<double>(growthFactor_)) {
                std::size_t target = buckets_.GetSize() / growthFactor_;
                if (target == 0) target = 1;
                if (size_ <= GrowLimit(target)) {
                    try { Rehash(target); } catch (const std::bad_alloc&) {}
                }
            }
            return true;
        }
        current = &((*current)->next);
    }
    return false;
}

template <typename TValue>
void HashMap<TValue>::Rehash(std::size_t newBucketCount) {
    if (newBucketCount == 0)
        throw InvalidArgumentException(
            "Rehash: число корзин должно быть больше 0"
        );

    const auto oldBucketCount = BucketCount();

    if (newBucketCount == oldBucketCount) return;

    auto newBuckets = AllocateBuckets(newBucketCount);

    for (std::size_t i = 0; i < oldBucketCount; ++i) {
        while (buckets_.GetRef(i)) {
            auto current = std::move(buckets_.GetRef(i));

            buckets_.GetRef(i) = std::move(current->next);

            std::size_t newI =
                HashString(current->key) % newBucketCount;

            current->next = std::move(newBuckets.GetRef(newI));
            newBuckets.GetRef(newI) = std::move(current);
        }
    }
    buckets_ = std::move(newBuckets);

    if (oldBucketCount != 0 &&
        rehashCount_ != std::numeric_limits<std::size_t>::max())
        ++rehashCount_;
}

template <typename TValue>
std::size_t HashMap<TValue>::NonEmptyBucketCount() const {
    std::size_t count = 0;
    for (std::size_t i = 0; i < buckets_.GetSize(); ++i)
        if (buckets_.GetRef(i)) ++count;
    return count;
}

template <typename TValue>
std::size_t HashMap<TValue>::MaxChainLength() const {
    std::size_t maxLength = 0;
    for (std::size_t i = 0; i < buckets_.GetSize(); ++i) {
        std::size_t length = 0;
        const UnqPtr<Node>* current = &buckets_.GetRef(i);
        while (*current) {
            ++length;
            current = &((*current)->next);
        }
        if (length > maxLength) maxLength = length;
    }
    return maxLength;
}

template <typename TValue>
template <typename Func>
void HashMap<TValue>::ForEach(Func&& visit) const {
    for (std::size_t i = 0; i < buckets_.GetSize(); ++i) {
        const UnqPtr<Node>* current = &buckets_.GetRef(i);
        while (*current) {
            const Node& node = **current;
            visit(node.key, node.value);
            current = &node.next;
        }
    }
}


#endif

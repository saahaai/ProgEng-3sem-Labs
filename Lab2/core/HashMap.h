#ifndef LAB2_HASHMAP_H
#define LAB2_HASHMAP_H

#include <cstdint>
#include <cstddef>
#include <string>
#include <utility>
#include <limits>
#include <new>
#include "UnqPtr.h"
#include "../errors/exceptions.h"

constexpr std::uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
constexpr std::uint64_t FNV_PRIME = 1099511628211ULL;

inline std::uint64_t HashString(const std::string& str) noexcept {
    std::uint64_t hash = FNV_OFFSET_BASIS;
    for (const unsigned char c : str) hash = (hash ^ c) * FNV_PRIME;
    return hash;
}

template <typename TValue>
class HashMap {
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

    std::size_t bucketCount_;
    std::size_t size_;
    UnqPtr<UnqPtr<Node>[]> buckets_; // лучше переделать через DynamicArray
    bool autoRehash_;
    std::size_t growthFactor_;
    std::size_t rehashCount_ = 0;

    static constexpr std::size_t MaxBuckets =
        static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()) / sizeof(UnqPtr<Node>);

    static auto AllocateBuckets(std::size_t count) {
        if (count > MaxBuckets)
            throw OverflowException("HashMap: переполнение числа корзин");
        return MakeUnqArray<UnqPtr<Node>>(count);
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
    bool Remove(const std::string& key);
    void Rehash(std::size_t newBucketCount);

    bool ContainsKey(const std::string& key) const {
        return Find(key) != nullptr;
    }

    TValue& Get(const std::string& key) {
        auto* value = Find(key);
        if (!value) throw InvalidArgumentException("HashMap: ключ не найден");
        return *value;
    }

    const TValue& Get(const std::string& key) const {
        const auto* value = Find(key);
        if (!value) throw InvalidArgumentException("HashMap: ключ не найден");
        return *value;
    }

    void Add(std::string key, TValue value) {
        if (!Insert(std::move(key), std::move(value)))
            throw InvalidArgumentException("HashMap: вставка невозможна");
    }

    void RemoveOrThrow(const std::string& key) {
        if (!Remove(key)) throw InvalidArgumentException("HashMap: ключ не найден");
    }

    std::size_t Size() const { return size_; }
    std::size_t BucketCount() const { return bucketCount_; }
    std::size_t GetCount() const { return Size(); }
    std::size_t GetCapacity() const { return BucketCount(); }

    double LoadFactor() const {
        return bucketCount_ ? static_cast<double>(size_) / bucketCount_ : 0.0;
    }

    std::size_t NonEmptyBucketCount() const;
    std::size_t MaxChainLength() const;
    std::size_t RehashCount() const { return rehashCount_; }
    std::size_t EstimatedStructuralBytes() const {
        return sizeof(*this) + bucketCount_ * sizeof(UnqPtr<Node>) + size_ * sizeof(Node);
    }
    std::size_t CollisionCount() const { return size_ - NonEmptyBucketCount(); }

    template <typename Visitor>              //необязательно
    void ForEach(Visitor&& visit) const;
    // почитать про функтор
    // Functor<A>
    // func: A -> B
    // fmap: Functor<A>, A -> B |-> Functor<B>
};

template <typename TValue>
HashMap<TValue>::HashMap(std::size_t init_bucketCount, bool autoRehash,
                         std::size_t growthFactor)
    : bucketCount_(init_bucketCount), size_(0), buckets_(nullptr),
      autoRehash_(autoRehash), growthFactor_(growthFactor) {
    if (init_bucketCount == 0 || growthFactor < 2)
        throw InvalidArgumentException("HashMap: неверные параметры таблицы");
    buckets_ = AllocateBuckets(bucketCount_);
}

template <typename TValue>
HashMap<TValue>::HashMap(HashMap&& other) noexcept
    : bucketCount_(std::exchange(other.bucketCount_, 0)),
      size_(std::exchange(other.size_, 0)), buckets_(std::move(other.buckets_)),
      autoRehash_(other.autoRehash_), growthFactor_(other.growthFactor_),
      rehashCount_(std::exchange(other.rehashCount_, 0)) {}

template <typename TValue>
HashMap<TValue>& HashMap<TValue>::operator=(HashMap&& other) noexcept {
    if (this != &other) {
        buckets_ = std::move(other.buckets_);
        bucketCount_ = std::exchange(other.bucketCount_, 0);
        size_ = std::exchange(other.size_, 0);
        autoRehash_ = other.autoRehash_;
        growthFactor_ = other.growthFactor_;
        rehashCount_ = std::exchange(other.rehashCount_, 0);
    }
    return *this;
}

template <typename TValue>
const TValue* HashMap<TValue>::Find(const std::string& key) const {
    if (bucketCount_ == 0 || !buckets_) return nullptr;
    std::size_t i = HashString(key) % bucketCount_;
    const UnqPtr<Node>* current = &buckets_[i];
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
    std::size_t target = bucketCount_ == 0 ? 1 : bucketCount_;
    if (autoRehash_) {
        while (size_ + 1 > GrowLimit(target)) {
            if (target > MaxBuckets / growthFactor_)
                throw OverflowException("HashMap: переполнение числа корзин");
            target *= growthFactor_;
        }
    }
    const auto hash = HashString(key);
    auto ins = MakeUnq<Node>(std::move(key), std::move(value));
    if (target != bucketCount_) Rehash(target);
    const std::size_t i = hash % bucketCount_;
    ins->next = std::move(buckets_[i]);
    buckets_[i] = std::move(ins);
    ++size_;
    return true;
}

template <typename TValue>
bool HashMap<TValue>::Remove(const std::string& key) {
    if (bucketCount_ == 0 || !buckets_) return false;
    std::size_t i = HashString(key) % bucketCount_;
    UnqPtr<Node>* current = &buckets_[i];
    while (*current) {
        if ((*current)->key == key) {
            auto removed = std::move(*current);
            *current = std::move(removed->next);
            --size_;
            if (autoRehash_ && bucketCount_ > 1 &&
                LoadFactor() < 0.375 / static_cast<double>(growthFactor_)) {
                std::size_t target = bucketCount_ / growthFactor_;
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
        throw InvalidArgumentException("Rehash: число корзин должно быть больше 0");
    if (newBucketCount == bucketCount_) return;
    auto newBuckets = AllocateBuckets(newBucketCount);
    for (std::size_t i = 0; i < bucketCount_; ++i) {
        while (buckets_[i]) {
            auto current = std::move(buckets_[i]);
            buckets_[i] = std::move(current->next);
            std::size_t newI = HashString(current->key) % newBucketCount;
            current->next = std::move(newBuckets[newI]);
            newBuckets[newI] = std::move(current);
        }
    }
    buckets_ = std::move(newBuckets);
    if (bucketCount_ != 0 && rehashCount_ != std::numeric_limits<std::size_t>::max())
        ++rehashCount_;
    bucketCount_ = newBucketCount;
}

template <typename TValue>
std::size_t HashMap<TValue>::NonEmptyBucketCount() const {
    std::size_t count = 0;
    for (std::size_t i = 0; i < bucketCount_; ++i)
        if (buckets_[i]) ++count;
    return count;
}

template <typename TValue>
std::size_t HashMap<TValue>::MaxChainLength() const {
    std::size_t maxLength = 0;
    for (std::size_t i = 0; i < bucketCount_; ++i) {
        std::size_t length = 0;
        const UnqPtr<Node>* current = &buckets_[i];
        while (*current) {
            ++length;
            current = &((*current)->next);
        }
        if (length > maxLength) maxLength = length;
    }
    return maxLength;
}

template <typename TValue>
template <typename Visitor>
void HashMap<TValue>::ForEach(Visitor&& visit) const {
    for (std::size_t i = 0; i < bucketCount_; ++i) {
        const UnqPtr<Node>* current = &buckets_[i];
        while (*current) {
            const Node& node = **current;
            visit(node.key, node.value);
            current = &node.next;
        }
    }
}


#endif

#ifndef LAB2_HASHMAP_H
#define LAB2_HASHMAP_H

#include <cstdint>
#include <string>
#include <utility>
#include <cstddef>
#include "UnqPtr.h"
#include "exceptions.h"

constexpr std::uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
constexpr std::uint64_t FNV_PRIME = 1099511628211ULL;

inline std::uint64_t HashString(const std::string& str) {
    std::uint64_t hash = FNV_OFFSET_BASIS;
    for (const unsigned char c : str) {
        hash = (hash ^ c) * FNV_PRIME;
    }
    return hash;
}

template <typename TValue>
class HashMap {
private:
    struct Node {
        std::string key;
        TValue value;
        UnqPtr<Node> next;

        explicit Node(std::string key, TValue value) : key(std::move(key)), value(std::move(value)), next(nullptr) {}
    };

    std::size_t bucketCount_;
    std::size_t size_;
    UnqPtr<UnqPtr<Node>[]> buckets_;
    bool autoRehash_;
public:
    explicit HashMap(std::size_t init_bucketCount = 16, bool autoRehash = true);

    TValue* Find(const std::string& key);

    bool Insert(std::string key, TValue value);

    bool Remove(const std::string& key);

    void Rehash(std::size_t newBucketCount);

    std::size_t Size() const;

    std::size_t BucketCount() const;

    double LoadFactor() const;

    std::size_t NonEmptyBucketCount() const;

    std::size_t MaxChainLength() const;

    std::size_t CollisionCount() const;
};

template <typename TValue>
HashMap<TValue>::HashMap(std::size_t init_bucketCount, bool autoRehash)
    : bucketCount_(init_bucketCount)
    , size_(0)
    , buckets_(nullptr)
    , autoRehash_(autoRehash) {
    if (init_bucketCount == 0) {
        throw InvalidArgumentException("HashMap: init_bucketCount должен быть больше 0");
    }
    buckets_ = MakeUnqArray<UnqPtr<Node>>(bucketCount_);
}

template <typename TValue>
TValue* HashMap<TValue>::Find(const std::string& key) {
    if (bucketCount_ == 0 || !buckets_) {
        return nullptr;
    }

    std::size_t i = HashString(key) % bucketCount_;
    UnqPtr<Node>* current = &buckets_[i];

    while (*current) {
        if ((*current)->key == key) {
            return &((*current)->value);
        }
        current = &((*current)->next);
    }
    return nullptr;
}

template <typename TValue>
bool HashMap<TValue>::Insert(std::string key, TValue value) {
    if (bucketCount_ == 0 || !buckets_) {
        return false;
    }

    if (Find(key) != nullptr) {
        return false;
    }

    if (autoRehash_) {
        double nextLoadFactor = static_cast<double>(size_ + 1) / bucketCount_;
        if (nextLoadFactor > 0.75) {
            Rehash(bucketCount_ * 2);
        }
    }

    std::size_t i = HashString(key) % bucketCount_;

    UnqPtr<Node> ins = MakeUnq<Node>(std::move(key), std::move(value));
    ins->next = std::move(buckets_[i]);
    buckets_[i] = std::move(ins);
    size_++;
    return true;
}

template <typename TValue>
bool HashMap<TValue>::Remove(const std::string& key) {
    if (bucketCount_ == 0 || !buckets_) {
        return false;
    }
    std::size_t i = HashString(key) % bucketCount_;
    UnqPtr<Node>* current = &buckets_[i];
    while (*current) {
        if ((*current)->key == key) {
            UnqPtr<Node> removed = std::move(*current);
            *current = std::move(removed->next);
            size_--;
            return true;
        }
        current = &((*current)->next);
    }
    return false;
}

template <typename TValue>
void HashMap<TValue>::Rehash(std::size_t newBucketCount) {
    if (newBucketCount == 0) {
        throw InvalidArgumentException("Rehash - newBucketCount должен быть больше 0");
    }

    if (newBucketCount == bucketCount_) {
        return;
    }

    UnqPtr<UnqPtr<Node>[]> newBuckets = MakeUnqArray<UnqPtr<Node>>(newBucketCount);
    for (std::size_t i = 0; i < bucketCount_; i++) {
        while (buckets_[i]) {
            UnqPtr<Node> current = std::move(buckets_[i]);
            buckets_[i] = std::move(current->next);

            std::size_t newI = HashString(current->key) % newBucketCount;
            current->next = std::move(newBuckets[newI]);
            newBuckets[newI] = std::move(current);
        }
    }
    buckets_ = std::move(newBuckets);
    bucketCount_ = newBucketCount;
}

template <typename TValue>
std::size_t HashMap<TValue>::Size() const {
    return size_;
}

template <typename TValue>
std::size_t HashMap<TValue>::BucketCount() const {
    return bucketCount_;
}

template <typename TValue>
double HashMap<TValue>::LoadFactor() const {
    return static_cast<double>(size_) / bucketCount_;
}

template <typename TValue>
std::size_t HashMap<TValue>::NonEmptyBucketCount() const {
    std::size_t count = 0;

    for (std::size_t i = 0; i < bucketCount_; ++i) {
        if (buckets_[i]) {
            ++count;
        }
    }

    return count;
}

template <typename TValue>
std::size_t HashMap<TValue>::CollisionCount() const {
    return size_ - NonEmptyBucketCount();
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

        if (length > maxLength) {
            maxLength = length;
        }
    }

    return maxLength;
}


#endif

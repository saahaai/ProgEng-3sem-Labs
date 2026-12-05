#ifndef LAB2_IDICTIONARY_H
#define LAB2_IDICTIONARY_H

#include <cstddef>

template <typename TKey, typename TValue>
class IDictionary {
public:
    virtual ~IDictionary() = default;

    virtual std::size_t GetCount() const = 0;
    virtual std::size_t GetCapacity() const = 0;

    virtual TValue& Get(const TKey& key) = 0;
    virtual const TValue& Get(const TKey& key) const = 0;

    virtual bool ContainsKey(const TKey& key) const = 0;
    virtual void Add(TKey key, TValue value) = 0;
    virtual void Remove(const TKey& key) = 0;
};

#endif

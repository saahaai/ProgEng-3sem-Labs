#ifndef LABARATORNAYA2_SEQUENCE_H
#define LABARATORNAYA2_SEQUENCE_H

#include <functional>

template <typename T>
class Sequence {
public:
    virtual ~Sequence() = default;

    virtual T GetFirst() const = 0;
    virtual T GetLast() const = 0;
    virtual T Get(int index) const = 0;
    virtual int GetLength() const = 0;

    virtual Sequence<T>* GetSubsequence(int startIndex, int endIndex) const = 0;

    virtual Sequence<T>* Append(const T& item) = 0;
    virtual Sequence<T>* Prepend(const T& item) = 0;
    virtual Sequence<T>* InsertAt(const T& item, int index) = 0;
    virtual Sequence<T>* RemoveAt(int index) = 0;
    
    virtual void ForEach(const std::function<void(const T&)>& action) const = 0;

    virtual Sequence<T>* Concat(const Sequence<T>* other) const = 0;

    virtual Sequence<T>* Clone() const = 0;
};


#endif

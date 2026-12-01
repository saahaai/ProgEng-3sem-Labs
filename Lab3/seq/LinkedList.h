#ifndef LABARATORNAYA2_LINKEDLIST_H
#define LABARATORNAYA2_LINKEDLIST_H

#include "../errors/exceptions.h"
#include <functional>
#include <limits>
#include <utility>

template <typename T>
class ListSequence;

template <typename T>
class LinkedList {
public:
    LinkedList();
    LinkedList(const T* items, int size);
    LinkedList(const LinkedList& other);
    LinkedList& operator=(const LinkedList<T>& other);
    LinkedList(LinkedList&& other);
    LinkedList& operator=(LinkedList&& other);
    ~LinkedList();

    T GetFirst() const;
    T GetLast() const;
    int GetSize() const;
    T Get(int index) const;
    T operator[](int index) const;

    LinkedList<T>* GetSubList(int startIndex, int endIndex) const;

    void Append(const T& item);
    void Prepend(const T& item);
    void InsertAt(const T& item, int index);
    void RemoveAt(int index);

    void ForEach(const std::function<void(const T&)>& action) const;

    LinkedList<T>* Concat(const LinkedList<T>* list) const;


private:
    friend class ListSequence<T>;

    struct Node {
        T data;
        Node* next;
        explicit Node(const T& value) : data(value), next(nullptr) {}
    };

    Node* head_;
    Node* tail_;
    int size_;
    mutable bool traversing_ = false;

    void Clear();
    void Copy(const LinkedList& other);
    LinkedList<T> Slice(int startIndex, int endIndex) const;
    void CheckMutation() const;
};

template <typename T>
LinkedList<T>::LinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

template <typename T>
void LinkedList<T>::Copy(const LinkedList& other) {
    other.ForEach([this](const T& item) { Append(item); });
}

template <typename T>
void LinkedList<T>::Clear() {
    while (head_ != nullptr) {
        Node* temp = head_;
        head_ = head_->next;
        delete temp;
    }
    tail_ = nullptr;
    size_ = 0;
}

template <typename T>
LinkedList<T>::LinkedList(const T* items, int size) : LinkedList() {
    if (size < 0) {
        throw InvalidArgumentException("LinkedList: отрицательный размер списка");
    }
    if (items == nullptr && size > 0) {
        throw NullPointerException("LinkedList: передан nullptr при ненулевом размере");
    }
    for (int i = 0; i < size; i++) {
        Append(items[i]);
    }
}

template<typename T>
LinkedList<T>::LinkedList(const LinkedList &other) : LinkedList() {
    Copy(other);
}

template<typename T>
LinkedList<T>& LinkedList<T>::operator=(const LinkedList<T>& other) {
    if (this != &other) {
        CheckMutation();
        LinkedList<T> copy(other);
        *this = std::move(copy);
    }
    return *this;
}

template<typename T>
LinkedList<T>::LinkedList(LinkedList &&other) : LinkedList() {
    *this = std::move(other);
}

template <typename T>
LinkedList<T>& LinkedList<T>::operator=(LinkedList &&other) {
    if (this != &other) {
        CheckMutation();
        other.CheckMutation();
        Clear();
        head_ = std::exchange(other.head_, nullptr);
        tail_ = std::exchange(other.tail_, nullptr);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

template<typename T>
LinkedList<T>::~LinkedList() {
    Clear();
}

template<typename T>
T LinkedList<T>::GetFirst() const {
    if (size_ == 0) {
        throw EmptyContainerException("LinkedList::GetFirst - список пустой");
    }
    return head_->data;
}

template<typename T>
T LinkedList<T>::GetLast() const {
    if (size_ == 0) {
        throw EmptyContainerException("LinkedList::GetLast - список пустой");
    }
    return tail_->data;
}

template<typename T>
int LinkedList<T>::GetSize() const {
    return size_;
}

template<typename T>
T LinkedList<T>::Get(int index) const {
    if (index >= size_ || index < 0) {
        throw IndexOutOfRangeException("LinkedList::Get - выход за пределы списка");
    }
    const Node* current = head_;
    for (int i = 0; i < index; i++) {
        current = current->next;
    }
    return current->data;
}

template<typename T>
T LinkedList<T>::operator[](int index) const {
    return Get(index);
}

template<typename T>
LinkedList<T>* LinkedList<T>::GetSubList(int startIndex, int endIndex) const {
    return new LinkedList<T>(Slice(startIndex, endIndex));
}

template<typename T>
LinkedList<T> LinkedList<T>::Slice(int startIndex, int endIndex) const {
    if (startIndex < 0 || endIndex < 0) {
        throw IndexOutOfRangeException("LinkedList::GetSubList - отрицательный индекс");
    }
    if (startIndex > endIndex) {
        throw InvalidArgumentException("LinkedList::GetSubList - старт больше конца");
    }
    if (endIndex >= size_) {
        throw IndexOutOfRangeException("LinkedList::GetSubList - выход за пределы списка");
    }

    LinkedList<T> result;

    const Node* current = head_;
    for (int i = 0; i < startIndex; i++) {
        current = current->next;
    }

    for (int i = startIndex; i <= endIndex; i++) {
        result.Append(current->data);
        current = current->next;
    }
    return result;
}

template<typename T>
void LinkedList<T>::Append(const T &item) {
    CheckMutation();
    if (size_ == std::numeric_limits<int>::max()) {
        throw OverflowException("LinkedList::Append - переполнение размера списка");
    }
    Node* newNode = new Node(item);
    if (head_ == nullptr) {
        head_ = newNode;
        tail_ = newNode;
    } else {
        tail_->next = newNode;
        tail_ = newNode;
    }
    size_++;
}

template<typename T>
void LinkedList<T>::Prepend(const T &item) {
    CheckMutation();
    if (size_ == std::numeric_limits<int>::max()) {
        throw OverflowException("LinkedList::Prepend - переполнение размера списка");
    }
    Node* newNode = new Node(item);
    if (head_ == nullptr) {
        head_ = newNode;
        tail_ = newNode;
    } else {
        newNode->next = head_;
        head_ = newNode;
    }
    size_++;
}

template<typename T>
void LinkedList<T>::InsertAt(const T& item, int index) {
    CheckMutation();
    if (index > (size_) || index < 0) {
        throw IndexOutOfRangeException("LinkedList::InsertAt - выход за пределы списка");
    }

    if (size_ == std::numeric_limits<int>::max()) {
        throw OverflowException("LinkedList::InsertAt - переполнение размера списка");
    }

    if (index == 0) {
        Prepend(item);
        return;
    }
    if (index == size_) {
        Append(item);
        return;
    }

    Node* newNode = new Node(item);
    Node* current = head_;

    for (int i = 0; i < index - 1; i++) {
        current = current->next;
    }
    newNode->next = current->next;
    current->next = newNode;
    size_++;
}

template<typename T>
void LinkedList<T>::RemoveAt(int index) {
    CheckMutation();
    if (index < 0 || index >= size_) {
        throw IndexOutOfRangeException("LinkedList::RemoveAt - выход за пределы списка");
    }

    Node* previous = nullptr;
    Node* current = head_;
    for (int i = 0; i < index; ++i) {
        previous = current;
        current = current->next;
    }

    if (previous == nullptr) {
        head_ = current->next;
    } else {
        previous->next = current->next;
    }
    if (current == tail_) {
        tail_ = previous;
    }
    --size_;
    delete current;
}

template<typename T>
void LinkedList<T>::ForEach(const std::function<void(const T&)>& action) const {
    const bool wasTraversing = std::exchange(traversing_, true);
    try {
        for (const Node* current = head_; current != nullptr; current = current->next) {
            action(current->data);
        }
    } catch (...) {
        traversing_ = wasTraversing;
        throw;
    }
    traversing_ = wasTraversing;
}

template<typename T>
void LinkedList<T>::CheckMutation() const {
    if (traversing_) {
        throw InvalidArgumentException("LinkedList: изменение списка во время обхода");
    }
}

template<typename T>
LinkedList<T>* LinkedList<T>::Concat(const LinkedList<T>* list) const {
    if (list == nullptr) {
        throw NullPointerException("LinkedList::Concat - передан nullptr");
    }
    if (list->size_ > std::numeric_limits<int>::max() - size_) {
        throw OverflowException("LinkedList::Concat: переполнение размера результата");
    }

    LinkedList<T> result(*this);
    result.Copy(*list);
    return new LinkedList<T>(std::move(result));
}





#endif

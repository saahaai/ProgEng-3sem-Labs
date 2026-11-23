#ifndef LABARATORNAYA2_LINKEDLIST_H
#define LABARATORNAYA2_LINKEDLIST_H

#include "../errors/exceptions.h"
#include <limits>
#include <utility>

// Односвязный список. Сохранён исходный интерфейс из ДЗ.
// Дополнения для ЛР-2: доступ без копирования, обход, поиск и удаление.
template <typename T>
class LinkedList {
public:
    LinkedList();
    LinkedList(const T* items, int size);
    LinkedList(const LinkedList& other);
    LinkedList& operator=(const LinkedList<T>& other);
    LinkedList(LinkedList&& other) noexcept;
    LinkedList& operator=(LinkedList&& other) noexcept;
    ~LinkedList();

    // Совместимость с исходным API: возвращают копию значения.
    T GetFirst() const;
    T GetLast() const;
    int GetSize() const;
    T Get(int index) const;
    T operator[](int index) const;

    // Новые операции без копирования. Индексный доступ остаётся O(n).
    T& GetRef(int index);
    const T& GetRef(int index) const;
    T& operator[](int index);

    LinkedList<T>* GetSubList(int startIndex, int endIndex) const;

    void Append(const T& item);
    void Append(T&& item);
    void Prepend(const T& item);
    void Prepend(T&& item);
    void InsertAt(const T& item, int index);
    void RemoveAt(int index);

    // Поиск по условию: nullptr, если подходящего элемента нет.
    template <typename Predicate>
    T* FindIf(Predicate predicate);

    template <typename Predicate>
    const T* FindIf(Predicate predicate) const;

    // Удаление первого элемента, удовлетворяющего условию.
    // Возвращает false, если такой элемент отсутствует.
    template <typename Predicate>
    bool RemoveIf(Predicate predicate);

    // Последовательный обход O(n), без копирования элементов.
    template <typename Visitor>
    void ForEach(Visitor visitor);

    template <typename Visitor>
    void ForEach(Visitor visitor) const;

    LinkedList<T>* Concat(const LinkedList<T>* list) const;

private:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& value) : data(value), next(nullptr) {}
        explicit Node(T&& value) : data(std::move(value)), next(nullptr) {}
    };

    Node* head_;
    Node* tail_;
    int size_;

    void Clear() noexcept;
    void Copy(const LinkedList& other);
    void Swap(LinkedList& other) noexcept;
    Node* NodeAt(int index) const;
    void RemoveNode(Node* previous, Node* current) noexcept;
    void CheckCanAdd() const;
    void AttachBack(Node* node) noexcept;
    void AttachFront(Node* node) noexcept;
};

template <typename T>
LinkedList<T>::LinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

template <typename T>
void LinkedList<T>::CheckCanAdd() const {
    if (size_ == std::numeric_limits<int>::max()) {
        throw OverflowException("LinkedList: переполнение размера списка");
    }
}

template <typename T>
void LinkedList<T>::AttachBack(Node* node) noexcept {
    if (tail_ == nullptr) {
        head_ = tail_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    ++size_;
}

template <typename T>
void LinkedList<T>::AttachFront(Node* node) noexcept {
    node->next = head_;
    head_ = node;
    if (tail_ == nullptr) {
        tail_ = node;
    }
    ++size_;
}

template <typename T>
void LinkedList<T>::Copy(const LinkedList& other) {
    for (Node* p = other.head_; p != nullptr; p = p->next) {
        Append(p->data);
    }
}

template <typename T>
void LinkedList<T>::Clear() noexcept {
    while (head_ != nullptr) {
        Node* old = head_;
        head_ = head_->next;
        delete old;
    }
    tail_ = nullptr;
    size_ = 0;
}

template <typename T>
void LinkedList<T>::Swap(LinkedList& other) noexcept {
    using std::swap;
    swap(head_, other.head_);
    swap(tail_, other.tail_);
    swap(size_, other.size_);
}

template <typename T>
LinkedList<T>::LinkedList(const T* items, int size)
    : head_(nullptr), tail_(nullptr), size_(0) {
    if (size < 0) {
        throw InvalidArgumentException("LinkedList: отрицательный размер списка");
    }
    if (items == nullptr && size > 0) {
        throw NullPointerException("LinkedList: передан nullptr при ненулевом размере");
    }
    try {
        for (int i = 0; i < size; ++i) {
            Append(items[i]);
        }
    } catch (...) {
        Clear();
        throw;
    }
}

template <typename T>
LinkedList<T>::LinkedList(const LinkedList& other)
    : head_(nullptr), tail_(nullptr), size_(0) {
    try {
        Copy(other);
    } catch (...) {
        Clear();
        throw;
    }
}

template <typename T>
LinkedList<T>& LinkedList<T>::operator=(const LinkedList<T>& other) {
    if (this != &other) {
        LinkedList copy(other);  // Сначала создаём копию, только потом заменяем данные.
        Swap(copy);
    }
    return *this;
}

template <typename T>
LinkedList<T>::LinkedList(LinkedList&& other) noexcept
    : head_(other.head_), tail_(other.tail_), size_(other.size_) {
    other.head_ = other.tail_ = nullptr;
    other.size_ = 0;
}

template <typename T>
LinkedList<T>& LinkedList<T>::operator=(LinkedList&& other) noexcept {
    if (this != &other) {
        Clear();
        head_ = other.head_;
        tail_ = other.tail_;
        size_ = other.size_;
        other.head_ = other.tail_ = nullptr;
        other.size_ = 0;
    }
    return *this;
}

template <typename T>
LinkedList<T>::~LinkedList() {
    Clear();
}

template <typename T>
typename LinkedList<T>::Node* LinkedList<T>::NodeAt(int index) const {
    if (index < 0 || index >= size_) {
        throw IndexOutOfRangeException("LinkedList: выход за пределы списка");
    }
    Node* p = head_;
    for (int i = 0; i < index; ++i) {
        p = p->next;
    }
    return p;
}

template <typename T>
T LinkedList<T>::GetFirst() const {
    if (head_ == nullptr) {
        throw EmptyContainerException("LinkedList::GetFirst - список пустой");
    }
    return head_->data;
}

template <typename T>
T LinkedList<T>::GetLast() const {
    if (tail_ == nullptr) {
        throw EmptyContainerException("LinkedList::GetLast - список пустой");
    }
    return tail_->data;
}

template <typename T>
int LinkedList<T>::GetSize() const {
    return size_;
}

template <typename T>
T LinkedList<T>::Get(int index) const {
    return NodeAt(index)->data;
}

template <typename T>
T LinkedList<T>::operator[](int index) const {
    return Get(index);
}

template <typename T>
T& LinkedList<T>::GetRef(int index) {
    return NodeAt(index)->data;
}

template <typename T>
const T& LinkedList<T>::GetRef(int index) const {
    return NodeAt(index)->data;
}

template <typename T>
T& LinkedList<T>::operator[](int index) {
    return GetRef(index);
}

template <typename T>
LinkedList<T>* LinkedList<T>::GetSubList(int startIndex, int endIndex) const {
    if (startIndex < 0 || endIndex < 0 || endIndex >= size_) {
        throw IndexOutOfRangeException("LinkedList::GetSubList - выход за пределы списка");
    }
    if (startIndex > endIndex) {
        throw InvalidArgumentException("LinkedList::GetSubList - старт больше конца");
    }

    LinkedList* result = new LinkedList();
    try {
        Node* p = NodeAt(startIndex);
        for (int i = startIndex; i <= endIndex; ++i) {
            result->Append(p->data);
            p = p->next;
        }
    } catch (...) {
        delete result;
        throw;
    }
    return result;
}

template <typename T>
void LinkedList<T>::Append(const T& item) {
    CheckCanAdd();
    AttachBack(new Node(item));
}

template <typename T>
void LinkedList<T>::Append(T&& item) {
    CheckCanAdd();
    AttachBack(new Node(std::move(item)));
}

template <typename T>
void LinkedList<T>::Prepend(const T& item) {
    CheckCanAdd();
    AttachFront(new Node(item));
}

template <typename T>
void LinkedList<T>::Prepend(T&& item) {
    CheckCanAdd();
    AttachFront(new Node(std::move(item)));
}

template <typename T>
void LinkedList<T>::InsertAt(const T& item, int index) {
    if (index < 0 || index > size_) {
        throw IndexOutOfRangeException("LinkedList::InsertAt - выход за пределы списка");
    }
    CheckCanAdd();
    if (index == 0) {
        Prepend(item);
        return;
    }
    if (index == size_) {
        Append(item);
        return;
    }
    Node* p = NodeAt(index - 1);
    Node* node = new Node(item);
    node->next = p->next;
    p->next = node;
    ++size_;
}

template <typename T>
void LinkedList<T>::RemoveNode(Node* previous, Node* current) noexcept {
    if (previous == nullptr) {
        head_ = current->next;
    } else {
        previous->next = current->next;
    }
    if (tail_ == current) {
        tail_ = previous;
    }
    delete current;
    --size_;
}

template <typename T>
void LinkedList<T>::RemoveAt(int index) {
    if (index < 0 || index >= size_) {
        throw IndexOutOfRangeException("LinkedList::RemoveAt - выход за пределы списка");
    }
    Node* previous = nullptr;
    Node* p = head_;
    for (int i = 0; i < index; ++i) {
        previous = p;
        p = p->next;
    }
    RemoveNode(previous, p);
}

template <typename T>
template <typename Predicate>
T* LinkedList<T>::FindIf(Predicate predicate) {
    for (Node* p = head_; p != nullptr; p = p->next) {
        if (predicate(static_cast<const T&>(p->data))) {
            return &p->data;
        }
    }
    return nullptr;
}

template <typename T>
template <typename Predicate>
const T* LinkedList<T>::FindIf(Predicate predicate) const {
    for (const Node* p = head_; p != nullptr; p = p->next) {
        if (predicate(static_cast<const T&>(p->data))) {
            return &p->data;
        }
    }
    return nullptr;
}

template <typename T>
template <typename Predicate>
bool LinkedList<T>::RemoveIf(Predicate predicate) {
    Node* previous = nullptr;
    Node* p = head_;
    while (p != nullptr) {
        if (predicate(static_cast<const T&>(p->data))) {
            RemoveNode(previous, p);
            return true;
        }
        previous = p;
        p = p->next;
    }
    return false;
}

template <typename T>
template <typename Visitor>
void LinkedList<T>::ForEach(Visitor visitor) {
    for (Node* p = head_; p != nullptr; p = p->next) {
        visitor(p->data);
    }
}

template <typename T>
template <typename Visitor>
void LinkedList<T>::ForEach(Visitor visitor) const {
    for (const Node* p = head_; p != nullptr; p = p->next) {
        visitor(p->data);
    }
}

template <typename T>
LinkedList<T>* LinkedList<T>::Concat(const LinkedList<T>* list) const {
    if (list == nullptr) {
        throw NullPointerException("LinkedList::Concat - передан nullptr");
    }
    if (list->size_ > std::numeric_limits<int>::max() - size_) {
        throw OverflowException("LinkedList::Concat: переполнение размера результата");
    }

    LinkedList* result = new LinkedList();
    try {
        result->Copy(*this);
        result->Copy(*list);
    } catch (...) {
        delete result;
        throw;
    }
    return result;
}

#endif

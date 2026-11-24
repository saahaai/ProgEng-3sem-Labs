#pragma once

#include "Book.h"

#include <functional>
#include <memory>

struct BookDocument {
    Book book;
    DynamicArray<IndexEntry> hashEntries;
    DynamicArray<IndexEntry> avlEntries;
    bool indexesEqual = false;

    BookDocument(std::string text, int pageSize, int lineSize, IndexMode mode,
                 int buckets, bool resize, const std::function<void()>& beforeSnapshot)
        : book(std::move(text), pageSize, lineSize, mode, buckets, resize) {
        beforeSnapshot();
        if (hasHash()) hashEntries = book.GetHashAlphabeticalIndex();
        if (hasAVL()) avlEntries = book.GetAVLAlphabeticalIndex();
        if (hasHash() && hasAVL()) indexesEqual = Book::EqualIndexes(hashEntries, avlEntries);
    }

    bool hasHash() const { return book.GetMode() == IndexMode::Hash || book.GetMode() == IndexMode::Both; }
    bool hasAVL() const { return book.GetMode() == IndexMode::AVL || book.GetMode() == IndexMode::Both; }
};

using BookDocumentPtr = std::shared_ptr<const BookDocument>;

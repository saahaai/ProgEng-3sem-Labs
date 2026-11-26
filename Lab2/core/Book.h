#ifndef LAB2_BOOK_H
#define LAB2_BOOK_H

#include <cstddef>
#include <limits>
#include <string>
#include <utility>
#include "HashMap.h"
#include "DynamicArray.h"
#include "AVLTree.h"
#include "../errors/exceptions.h"

struct Position {
    std::size_t page;
    std::size_t line;
};

struct WordOccurrence {
    std::string word;
    Position position;
};

struct BookPage {
    DynamicArray<std::string> lines;
};

struct WordKey {
    std::string word;
    static bool Less(const std::string& a, const std::string& b);

    bool operator<(const WordKey& other) const {
        return Less(word, other.word);
    }

    bool operator==(const WordKey& other) const {
        return word == other.word;
    }
};

struct IndexEntry {
    std::string word;
    DynamicArray<Position> positions;
};

enum class IndexMode { None, Hash, AVL, Both };

class Book {
public:
    using Positions = DynamicArray<Position>;
    using HashIndex = HashMap<Positions>;
    using AVLIndex = AVLTree<WordKey, Positions>;

private:
    friend struct WordKey; // подумать над убиранием friend
    std::string text_;
    std::size_t pageCapacity_;
    std::size_t lineCapacity_;
    DynamicArray<WordOccurrence> occurrences_;
    DynamicArray<BookPage> pages_;
    HashIndex hashIndex_;
    AVLIndex avlIndex_;
    IndexMode mode_;

    static bool IsWordCharacter(char32_t c);
    static char32_t ToLower(char32_t c);
    static char32_t ReadUtf8(const std::string& text, std::size_t& i);
    static void AppendUtf8(std::string& text, char32_t c);
    static bool IsWhitespace(char32_t c);
    std::size_t PageLimit(std::size_t pageNumber) const;
    void LayoutText();

    template <typename Visitor>
    static void ForEachWord(const std::string& text, Visitor&& visit);
    void ExtractWordsFromFragment(const std::string& fragment, Position position);
    static void AddPosition(Positions& positions, Position position);
    template <typename Index, typename MakeKey>
    static void FillIndex(Index& index, const DynamicArray<WordOccurrence>& occurrences,
                          MakeKey&& makeKey);
    static void SortEntries(DynamicArray<IndexEntry>& entries);

public:
    Book(std::string text, std::size_t pageCapacity, std::size_t lineCapacity,
         IndexMode mode = IndexMode::Both, std::size_t initialBuckets = 16,
         bool autoRehash = true, std::size_t growthFactor = 2);

    const std::string& GetText() const { return text_; }
    std::size_t PageCount() const { return pages_.GetSize(); }
    const BookPage& GetPage(std::size_t pageNumber) const;
    const DynamicArray<WordOccurrence>& GetOccurrences() const { return occurrences_; }
    IndexMode GetMode() const { return mode_; }

    static HashIndex BuildHashIndex(const DynamicArray<WordOccurrence>& occurrences,
                                    std::size_t initialBuckets = 16,
                                    bool autoRehash = true, std::size_t growthFactor = 2);
    static AVLIndex BuildAVLIndex(const DynamicArray<WordOccurrence>& occurrences);
    const HashIndex& GetHashIndex() const { return hashIndex_; }
    const AVLIndex& GetAVLIndex() const { return avlIndex_; }

    static std::string NormalizeQuery(const std::string& query);
    static void ValidateUtf8(const std::string& text);
    const Positions* FindHash(const std::string& word) const;
    const Positions* FindAVL(const std::string& word) const;
    static DynamicArray<std::size_t> UniquePages(const Positions& positions);
    DynamicArray<std::size_t> FindHashPages(const std::string& word) const;
    DynamicArray<std::size_t> FindAVLPages(const std::string& word) const;

    static DynamicArray<IndexEntry> AlphabeticalIndex(const HashIndex& index);
    static DynamicArray<IndexEntry> AlphabeticalIndex(const AVLIndex& index);
    DynamicArray<IndexEntry> GetHashAlphabeticalIndex() const { return AlphabeticalIndex(hashIndex_); }
    DynamicArray<IndexEntry> GetAVLAlphabeticalIndex() const { return AlphabeticalIndex(avlIndex_); }
    static bool EqualIndexes(const DynamicArray<IndexEntry>& first,
                             const DynamicArray<IndexEntry>& second);
};

inline bool Book::IsWordCharacter(char32_t c) {
    return (c >= U'а' && c <= U'я') || (c >= U'А' && c <= U'Я') ||
           c == U'ё' || c == U'Ё' || (c >= U'a' && c <= U'z') ||
           (c >= U'A' && c <= U'Z') || (c >= U'0' && c <= U'9');
}

inline char32_t Book::ToLower(char32_t c) {
    if (c >= U'A' && c <= U'Z') return c + (U'a' - U'A');
    if (c >= U'А' && c <= U'Я') return c + (U'а' - U'А');
    if (c == U'Ё') return U'ё';
    return c;
}

inline char32_t Book::ReadUtf8(const std::string& text, std::size_t& i) {
    if (i >= text.size()) throw InvalidArgumentException("Book: выход за границы UTF-8 строки");
    unsigned char first = static_cast<unsigned char>(text[i]);
    if (first <= 0x7F) { ++i; return first; }
    std::size_t length;
    char32_t code;
    if (first >= 0xC2 && first <= 0xDF) { length = 2; code = first & 0x1F; }
    else if (first >= 0xE0 && first <= 0xEF) { length = 3; code = first & 0x0F; }
    else if (first >= 0xF0 && first <= 0xF4) { length = 4; code = first & 0x07; }
    else throw InvalidArgumentException("Book: некорректный UTF-8");
    if (length > text.size() - i) throw InvalidArgumentException("Book: неполный UTF-8 символ");
    for (std::size_t j = 1; j < length; ++j) {
        unsigned char byte = static_cast<unsigned char>(text[i + j]);
        if ((byte & 0xC0) != 0x80) throw InvalidArgumentException("Book: некорректный UTF-8");
        code = (code << 6) | (byte & 0x3F);
    }
    if ((length == 3 && code < 0x800) || (length == 4 && code < 0x10000) ||
        (code >= 0xD800 && code <= 0xDFFF) || code > 0x10FFFF)
        throw InvalidArgumentException("Book: недопустимый Unicode-символ");
    i += length;
    return code;
}

inline void Book::AppendUtf8(std::string& text, char32_t c) {
    if (c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF))
        throw InvalidArgumentException("Book: недопустимый Unicode-символ");
    if (c <= 0x7F) text.push_back(static_cast<char>(c));
    else if (c <= 0x7FF) {
        text.push_back(static_cast<char>(0xC0 | (c >> 6)));
        text.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    } else if (c <= 0xFFFF) {
        text.push_back(static_cast<char>(0xE0 | (c >> 12)));
        text.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
        text.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    } else {
        text.push_back(static_cast<char>(0xF0 | (c >> 18)));
        text.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
        text.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
        text.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    }
}

template <typename Visitor>
inline void Book::ForEachWord(const std::string& text, Visitor&& visit) {
    std::string word;
    std::size_t i = 0;
    auto SaveWord = [&]() {
        if (!word.empty()) {
            visit(word);
            word.clear();
        }
    };
    while (i < text.size()) {
        char32_t c = ReadUtf8(text, i);
        if (IsWordCharacter(c)) AppendUtf8(word, ToLower(c));
        else if (c == U'-' && !word.empty() && i < text.size()) {
            std::size_t nextIndex = i;
            if (IsWordCharacter(ReadUtf8(text, nextIndex))) word.push_back('-');
            else SaveWord();
        } else SaveWord();
    }
    SaveWord();
}

inline void Book::ExtractWordsFromFragment(const std::string& fragment, Position position) {
    ForEachWord(fragment, [&](const std::string& word) {
        occurrences_.push_back(WordOccurrence{word, position});
    });
}

inline bool Book::IsWhitespace(char32_t c) {
    return (c >= U'\t' && c <= U'\r') || c == U' ' || c == 0x85 || c == 0xA0 ||
           c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 ||
           c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000;
}

inline std::size_t Book::PageLimit(std::size_t pageNumber) const {
    if (pageNumber == 1) return pageCapacity_ / 2;
    if (pageNumber % 10 == 0) return pageCapacity_ / 4 * 3 + (pageCapacity_ % 4 * 3) / 4;
    return pageCapacity_;
}

inline void Book::LayoutText() {
    std::size_t pageNumber = 0, lineNumber = 0;
    std::size_t pageUsed = 0, lineUsed = 0;
    std::string fragment;
    std::size_t fragmentLength = 0;
    auto PlaceFragment = [&]() {
        if (fragment.empty()) return;
        if (fragmentLength > lineCapacity_)
            throw InvalidArgumentException("Book: фрагмент длиннее строки");
        bool fitsPage = false;
        if (pageNumber != 0) {
            std::size_t limit = PageLimit(pageNumber);
            fitsPage = pageUsed < limit && fragmentLength <= limit - pageUsed - 1;
        }
        if (!fitsPage) {
            std::size_t nextPage = pageNumber + 1;
            if (fragmentLength > PageLimit(nextPage))
                throw InvalidArgumentException("Book: фрагмент не помещается на страницу");
            pages_.push_back(BookPage{});
            pageNumber = nextPage;
            lineNumber = 1;
            pageUsed = lineUsed = fragmentLength;
            pages_.GetRef(static_cast<int>(pageNumber - 1)).lines.push_back(fragment);
        } else {
            pageUsed += fragmentLength + 1;
            bool fitsLine = lineUsed < lineCapacity_ && fragmentLength <= lineCapacity_ - lineUsed - 1;
            auto& lines = pages_.GetRef(static_cast<int>(pageNumber - 1)).lines;
            if (fitsLine) {
                auto& line = lines.GetRef(static_cast<int>(lineNumber - 1));
                line += ' ';
                line += fragment;
                lineUsed += fragmentLength + 1;
            } else {
                lines.push_back(fragment);
                ++lineNumber;
                lineUsed = fragmentLength;
            }
        }
        ExtractWordsFromFragment(fragment, Position{pageNumber, lineNumber});
        fragment.clear();
        fragmentLength = 0;
    };
    std::size_t i = 0;
    if (text_.compare(0, 3, "\xEF\xBB\xBF") == 0) i = 3;
    while (i < text_.size()) {
        std::size_t start = i;
        char32_t c = ReadUtf8(text_, i);
        if (IsWhitespace(c)) PlaceFragment();
        else { fragment.append(text_, start, i - start); ++fragmentLength; }
    }
    PlaceFragment();
}

inline bool WordKey::Less(const std::string& a, const std::string& b) {
    auto category = [](const std::string& s) {
        bool digitsOnly = !s.empty();
        std::size_t i = 0;
        while (i < s.size()) {
            char32_t c = Book::ReadUtf8(s, i);
            if ((c >= U'а' && c <= U'я') || c == U'ё') return 0;
            if (c >= U'a' && c <= U'z') return 1;
            if (c < U'0' || c > U'9') digitsOnly = false;
        }
        return digitsOnly ? 2 : 3;
    };
    int ca = category(a), cb = category(b);
    if (ca != cb) return ca < cb;
    if (ca == 2) {
        std::size_t ia = a.find_first_not_of('0');
        std::size_t ib = b.find_first_not_of('0');
        if (ia == std::string::npos) ia = a.size();
        if (ib == std::string::npos) ib = b.size();
        std::size_t la = a.size() - ia, lb = b.size() - ib;
        if (la != lb) return la < lb;
        int cmp = a.compare(ia, la, b, ib, lb);
        if (cmp != 0) return cmp < 0;
        return a.size() < b.size();
    }
    auto rank = [](char32_t c) -> char32_t {
        if (c == U'ё') return 6;
        if (c >= U'а' && c <= U'я') return c - U'а' + (c > U'е' ? 1 : 0);
        if (c >= U'a' && c <= U'z') return 33 + c - U'a';
        if (c >= U'0' && c <= U'9') return 59 + c - U'0';
        if (c == U'-') return 69;
        return 70 + c;
    };
    std::size_t ia = 0, ib = 0;
    while (ia < a.size() && ib < b.size()) {
        char32_t ra = rank(Book::ReadUtf8(a, ia));
        char32_t rb = rank(Book::ReadUtf8(b, ib));
        if (ra != rb) return ra < rb;
    }
    return ia == a.size() && ib < b.size();
}

inline void Book::AddPosition(Positions& positions, Position position) {
    if (positions.GetSize() != 0) {
        const Position& last = positions.GetRef(positions.GetSize() - 1);
        if (last.page == position.page && last.line == position.line) return;
    }
    positions.push_back(position);
}

template <typename Index, typename MakeKey>
inline void Book::FillIndex(Index& index, const DynamicArray<WordOccurrence>& occurrences,
                            MakeKey&& makeKey) {
    for (int i = 0; i < occurrences.GetSize(); ++i) {
        const auto& occurrence = occurrences.GetRef(i);
        decltype(auto) key = makeKey(occurrence.word);
        auto* positions = index.Find(key);
        if (positions) AddPosition(*positions, occurrence.position);
        else {
            Positions newPositions;
            newPositions.push_back(occurrence.position);
            index.Insert(key, std::move(newPositions));
        }
    }
}

inline Book::HashIndex Book::BuildHashIndex(const DynamicArray<WordOccurrence>& occurrences,
                                          std::size_t initialBuckets, bool autoRehash,
                                          std::size_t growthFactor) {
    HashIndex result(initialBuckets, autoRehash, growthFactor);
    FillIndex(result, occurrences, [](const std::string& word) -> const std::string& {
        return word;
    });
    return result;
}

inline Book::AVLIndex Book::BuildAVLIndex(const DynamicArray<WordOccurrence>& occurrences) {
    AVLIndex result;
    FillIndex(result, occurrences, [](const std::string& word) {
        return WordKey{word};
    });
    return result;
}

inline Book::Book(std::string text, std::size_t pageCapacity, std::size_t lineCapacity,
                  IndexMode mode, std::size_t initialBuckets, bool autoRehash, std::size_t growthFactor)
    : text_(std::move(text)), pageCapacity_(pageCapacity), lineCapacity_(lineCapacity),
      occurrences_(), pages_(), hashIndex_(1, false), avlIndex_(), mode_(mode) {
    if (pageCapacity_ == 0 || lineCapacity_ == 0)
        throw InvalidArgumentException("Book: вместимость должна быть больше 0");
    LayoutText();
    if (mode_ == IndexMode::Both || mode_ == IndexMode::Hash)
        hashIndex_ = BuildHashIndex(occurrences_, initialBuckets, autoRehash, growthFactor);
    if (mode_ == IndexMode::Both || mode_ == IndexMode::AVL)
        avlIndex_ = BuildAVLIndex(occurrences_);
}

inline const BookPage& Book::GetPage(std::size_t pageNumber) const {
    if (pageNumber == 0 || pageNumber > PageCount())
        throw InvalidArgumentException("Book: некорректный номер страницы");
    return pages_.GetRef(static_cast<int>(pageNumber - 1));
}

inline void Book::ValidateUtf8(const std::string& text) {
    std::size_t i = 0;
    while (i < text.size()) ReadUtf8(text, i);
}

inline std::string Book::NormalizeQuery(const std::string& query) {
    std::string result;
    bool multiple = false;
    ForEachWord(query, [&](const std::string& word) {
        if (result.empty()) result = word;
        else multiple = true;
    });
    return multiple ? std::string{} : result;
}

inline const Book::Positions* Book::FindHash(const std::string& word) const {
    std::string key = NormalizeQuery(word);
    return key.empty() ? nullptr : hashIndex_.Find(key);
}

inline const Book::Positions* Book::FindAVL(const std::string& word) const {
    std::string key = NormalizeQuery(word);
    return key.empty() ? nullptr : avlIndex_.Find(WordKey{std::move(key)});
}

inline DynamicArray<std::size_t> Book::UniquePages(const Positions& positions) {
    DynamicArray<std::size_t> pages;
    for (int i = 0; i < positions.GetSize(); ++i) {
        std::size_t page = positions.GetRef(i).page;
        if (pages.GetSize() == 0 || pages.GetRef(pages.GetSize() - 1) != page)
            pages.push_back(page);
    }
    return pages;
}

inline DynamicArray<std::size_t> Book::FindHashPages(const std::string& word) const {
    const auto* positions = FindHash(word);
    return positions ? UniquePages(*positions) : DynamicArray<std::size_t>{};
}

inline DynamicArray<std::size_t> Book::FindAVLPages(const std::string& word) const {
    const auto* positions = FindAVL(word);
    return positions ? UniquePages(*positions) : DynamicArray<std::size_t>{};
}

inline void Book::SortEntries(DynamicArray<IndexEntry>& entries) {
    auto siftDown = [&](int root, int count) {
        while (root < count / 2) {
            int child = 2 * root + 1;
            if (child + 1 < count && WordKey::Less(entries.GetRef(child).word,
                                                   entries.GetRef(child + 1).word)) ++child;
            if (!WordKey::Less(entries.GetRef(root).word, entries.GetRef(child).word)) break;
            std::swap(entries.GetRef(root), entries.GetRef(child));
            root = child;
        }
    };
    const int n = entries.GetSize();
    for (int i = n / 2; i > 0; --i) siftDown(i - 1, n);
    for (int end = n; end > 1; --end) {
        std::swap(entries.GetRef(0), entries.GetRef(end - 1));
        siftDown(0, end - 1);
    }
}

inline DynamicArray<IndexEntry> Book::AlphabeticalIndex(const HashIndex& index) {
    if (index.Size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw OverflowException("Book: слишком большой указатель");
    DynamicArray<IndexEntry> result;
    result.Reserve(static_cast<int>(index.Size()));
    index.ForEach([&](const std::string& word, const Positions& positions) {
        result.push_back(IndexEntry{word, positions});
    });
    SortEntries(result);
    return result;
}

inline DynamicArray<IndexEntry> Book::AlphabeticalIndex(const AVLIndex& index) {
    if (index.Size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw OverflowException("Book: слишком большой указатель");
    DynamicArray<IndexEntry> result;
    result.Reserve(static_cast<int>(index.Size()));
    index.Traverse(TreeOrder::LKP, [&](const WordKey& key, const Positions& positions) {
        result.push_back(IndexEntry{key.word, positions});
    });
    return result;
}

inline bool Book::EqualIndexes(const DynamicArray<IndexEntry>& first,
                               const DynamicArray<IndexEntry>& second) {
    if (first.GetSize() != second.GetSize()) return false;
    for (int i = 0; i < first.GetSize(); ++i) {
        const auto& left = first.GetRef(i);
        const auto& right = second.GetRef(i);
        if (left.word != right.word || left.positions.GetSize() != right.positions.GetSize())
            return false;
        for (int j = 0; j < left.positions.GetSize(); ++j) {
            const auto& a = left.positions.GetRef(j);
            const auto& b = right.positions.GetRef(j);
            if (a.page != b.page || a.line != b.line) return false;
        }
    }
    return true;
}

#endif

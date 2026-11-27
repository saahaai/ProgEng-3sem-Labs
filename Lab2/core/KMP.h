#ifndef LAB2_KMP_H
#define LAB2_KMP_H

#include "DynamicArray.h"
#include <limits>
#include <string>
#include "exceptions.h"

namespace KMP {
    inline DynamicArray<int> PrefixFunction(const std::string& pattern) {
        if (pattern.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            throw OverflowException("pref_f - слишком длинная строка");
        }
        DynamicArray<int> a(static_cast<int>(pattern.size()), 0);
        for (std::size_t i = 1; i < a.GetSize(); i++) {
            int j = a[i - 1];
            while (j > 0 && pattern[i] != pattern[j]) {
                j = a[j - 1];
            }
            if (pattern[i] == pattern[j]) {
                ++j;
            }
            a[i] = j;
        }
        return a;
    }

    inline bool Contains(const std::string& text, const std::string& pattern, const DynamicArray<int>& pref) {
        if (pattern.size() == 0) {
            return true;
        }
        int j = 0;
        for (int i = 0; i < text.length(); i++) {
            while (j > 0 && text[i] != pattern[j]) {
                j = pref[j - 1];
            }
            if (text[i] == pattern[j]) {
                ++j;
            }
            if (j == pref.GetSize()) {
                return true;
            }
        }
        return false;
    }
}

#endif

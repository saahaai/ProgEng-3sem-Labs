#ifndef LAB2_UTF8_H
#define LAB2_UTF8_H

#include <string>
#include <cstddef>
#include "../errors/exceptions.h"

namespace Utf8 {
    inline char32_t ReadUtf8(const std::string& text, std::size_t& i) {
        if (i >= text.size()) {
            throw InvalidArgumentException("Book: выход за границы UTF-8 строки");
        }
        unsigned char first = static_cast<unsigned char>(text[i]);
        if (first <= 0x7F) {
            ++i; return first;
        }
        std::size_t length;
        char32_t code;
        if (first >= 0xC2 && first <= 0xDF) {
            length = 2;
            code = first & 0x1F;
        }
        else if (first >= 0xE0 && first <= 0xEF) {
            length = 3;
            code = first & 0x0F;
        }
        else if (first >= 0xF0 && first <= 0xF4) {
            length = 4;
            code = first & 0x07;
        }
        else {
            throw InvalidArgumentException("utf-8: некорректный UTF-8");
        }
        if (length > text.size() - i) {
            throw InvalidArgumentException("Book: неполный UTF-8 символ");
        }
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

    inline void AppendUtf8(std::string& text, char32_t c) {
        if (c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) {
            throw InvalidArgumentException("Book: недопустимый Unicode-символ");
        }
        if (c <= 0x7F) {
            text.push_back(static_cast<char>(c));
        }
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


}


#endif

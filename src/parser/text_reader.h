#pragma once

#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace futaba {

inline std::string readFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        throw std::runtime_error("Cannot open " + path);

    std::string contents((size_t)file.tellg(), '\0');
    file.seekg(0);
    file.read(contents.data(), (std::streamsize)contents.size());
    return contents;
}

// The next...() functions return the front of `text` and remove it from `text`

inline std::string_view nextField(std::string_view& text, char separator) {
    const size_t end = text.find(separator);
    const std::string_view field = text.substr(0, end);
    text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    return field;
}

inline std::string_view nextLine(std::string_view& text) {
    return nextField(text, '\n');
}

inline bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// Empty at the end of the text
inline std::string_view nextWord(std::string_view& text) {
    size_t begin = 0;
    while (begin < text.size() && isSpace(text[begin]))
        ++begin;

    size_t end = begin;
    while (end < text.size() && !isSpace(text[end]))
        ++end;

    const std::string_view word = text.substr(begin, end - begin);
    text.remove_prefix(end);
    return word;
}

// False, with value 0, if the next word is not a finite number
template <typename T>
bool nextNumber(std::string_view& text, T& value) {
    value = T(0);
    std::string_view word = nextWord(text);
    if (!word.empty() && word.front() == '+')
        word.remove_prefix(1);
    if (word.find_first_of("nN") != std::string_view::npos)   // nan or inf
        return false;

    const std::from_chars_result result = std::from_chars(word.data(), word.data() + word.size(), value);
    return result.ec != std::errc::invalid_argument;
}

} // namespace futaba

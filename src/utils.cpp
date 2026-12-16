#include "utils.hpp"
#include <iostream>

std::string multiply_string(const std::string& string, int times) {
    std::string result;
    for (int i = 0; i < times; i++) {
        result += string;
    }
    return result;
}
std::vector<std::string_view> slice_by(const char *string, char sep) {
    std::vector<std::string_view> slices;
    size_t len = 0;
    size_t offset = 0;
    for (int i = 0; string[i]; i++) {
        char c = string[i];
        if (c == sep) {
            slices.emplace_back(std::string_view(string + offset, len));
            offset += len + 1;
            len = 0;
        } else {
            len++;
        }
    }
    slices.emplace_back(std::string_view(string + offset, len));
    return slices;
}

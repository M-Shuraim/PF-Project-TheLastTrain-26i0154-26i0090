#include "util.h"
#include <iostream>
using namespace std;

int clamp_int(int val, int min_val, int max_val) {
    if (val < min_val) return min_val;
    if (val > max_val) return max_val;
    return val;
}

bool is_blank_char(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

void trim_whitespace(char* str) {
    int start = 0;
    while (is_blank_char(str[start])) start++;

    int i = 0;
    while (str[start] != '\0') {
        str[i++] = str[start++];
    }
    str[i] = '\0';

    while (i > 0 && is_blank_char(str[i - 1])) {
        str[--i] = '\0';
    }
}

bool string_equals(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && a[i] == b[i]) i++;
    return a[i] == '\0' && b[i] == '\0';
}

void print_header(const char* title) {
    cout << "\n===========================================\n";
    cout << " " << title << "\n";
    cout << "===========================================\n";
}

void clear_screen() {
    for (int i = 0; i < 30; i++) cout << "\n";
}

bool read_input_line(char* buffer, int size) {
    cin.getline(buffer, size);
    if (cin.eof() && buffer[0] == '\0') return false;

    if (cin.fail() && !cin.eof()) {
        cin.clear();
        char extra;
        while (cin.get(extra) && extra != '\n') { }
    }
    return true;
}

bool find_two_digits(const char* text, int& first, int& second) {
    int found = 0;
    for (int i = 0; text[i] != '\0' && found < 2; i++) {
        if (text[i] >= '0' && text[i] <= '9') {
            if (found == 0) first = text[i] - '0';
            else second = text[i] - '0';
            found++;
        }
    }
    return found == 2;
}

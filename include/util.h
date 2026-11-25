#ifndef UTIL_H
#define UTIL_H

// Helper utilities for clamping, string comparisons, and screen control
int clamp_int(int val, int min_val, int max_val);
void trim_whitespace(char* str);
bool string_equals(const char* a, const char* b);
void print_header(const char* title);
void clear_screen();

// Extra small helpers used for reading and checking user input
bool is_blank_char(char c);                                        // space, tab or newline?
bool read_input_line(char* buffer, int size);                      // false when input has ended
bool find_two_digits(const char* text, int& first, int& second);   // "F3-R2" or "3 2" -> 3 and 2

#endif // UTIL_H

#ifndef PARKWISE_STORAGE_H
#define PARKWISE_STORAGE_H

#include <string>
#include <vector>

// Read a text file into lines, accepting LF and CRLF line endings.
// On failure, the caller's existing vector remains unchanged.
bool readLines(const std::string& path, std::vector<std::string>& lines);

// Write one record per line. Returns false on validation or I/O errors.
// main.cpp uses this to stage files before replacing previous saves.
bool writeLines(const std::string& path,
                const std::vector<std::string>& lines);

// Split a record on a delimiter, preserving empty fields.
// An empty input represents one empty field.
std::vector<std::string> split(const std::string& text, char delimiter);

// Combine fields using the same delimiter, without escaping or quoting.
std::string join(const std::vector<std::string>& fields, char delimiter);

#endif

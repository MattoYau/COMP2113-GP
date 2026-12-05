#include "storage.h"
#include <filesystem>
#include <fstream>
#include <system_error>

namespace fs = std::filesystem;

namespace {

// Parking records are plain text. Reject control characters other than tabs
// so binary or damaged files are not mistaken for valid text records.
bool validLine(const std::string& line) {
    for (unsigned char c : line) {
        if ((c < 32 && c != '\t') || c == 127) {
            return false;
        }
    }
    return true;
}

bool validPath(const std::string& path) {
    return !path.empty() && path.find('\0') == std::string::npos;
}

// Avoid trying to read directories, pipes or other special files.
bool readableFile(const std::string& path) {
    if (!validPath(path)) {
        return false;
    }

    std::error_code error;
    return fs::is_regular_file(path, error) && !error;
}

// A new file is allowed, but existing directories, special files and
// symbolic links are not valid output targets for the saved records.
bool writableFile(const std::string& path) {
    if (!validPath(path)) {
        return false;
    }

    std::error_code error;
    const auto status = fs::symlink_status(path, error);
    if (error && error != std::errc::no_such_file_or_directory) {
        return false;
    }

    return status.type() == fs::file_type::not_found ||
           fs::is_regular_file(status);
}

// Handle text files produced by Windows or editors which add a UTF-8 BOM.
void normalizeLine(std::string& line, bool firstLine) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    const std::string bom = "\xEF\xBB\xBF";
    if (firstLine && line.compare(0, bom.size(), bom) == 0) {
        line.erase(0, bom.size());
    }
}

} // namespace

bool readLines(const std::string& path, std::vector<std::string>& lines) {
    if (!readableFile(path)) {
        return false;
    }

    // Binary mode lets us handle line endings consistently across platforms.
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        return false;
    }

    // Read into a temporary vector: do not expose a partially read file.
    std::vector<std::string> result;
    std::string line;
    bool firstLine = true;

    while (std::getline(input, line)) {
        normalizeLine(line, firstLine);
        firstLine = false;

        if (!validLine(line)) {
            return false;
        }
        result.push_back(line);
    }

    // EOF is normal. A failed read before EOF indicates an I/O problem.
    if (input.bad() || !input.eof()) {
        return false;
    }

    lines.swap(result);
    return true;
}

bool writeLines(const std::string& path,
                const std::vector<std::string>& lines) {
    if (!writableFile(path)) {
        return false;
    }

    // Validate every record before opening the destination in truncate mode.
    for (const auto& line : lines) {
        if (!validLine(line)) {
            return false;
        }
    }

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        return false;
    }

    for (const auto& line : lines) {
        output << line << '\n';
        if (!output) {
            return false;
        }
    }

    // Buffered write errors may only appear when flushing or closing.
    output.flush();
    if (!output) {
        return false;
    }
    output.close();
    return !output.fail();
}

std::vector<std::string> split(const std::string& text, char delimiter) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    std::size_t end = text.find(delimiter);

    while (end != std::string::npos) {
        fields.push_back(text.substr(start, end - start));
        start = end + 1;
        end = text.find(delimiter, start);
    }

    // Include the final field, even if it is empty.
    fields.push_back(text.substr(start));
    return fields;
}

std::string join(const std::vector<std::string>& fields, char delimiter) {
    std::string result;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (i != 0) {
            result += delimiter;
        }
        result += fields[i];
    }
    return result;
}

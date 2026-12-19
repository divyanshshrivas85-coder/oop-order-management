#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP

#include "Exceptions.hpp"

#include <algorithm>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <typeinfo>
#include <vector>

namespace aitr {

// OOP Concept: Class Templates
template <typename T>
class Repository {
private:
    std::string repoName_;
    std::vector<std::shared_ptr<T>> items_;

    void traceTemplateCall(const std::string& op) const {
        TraceLogger::instance().log(
            TraceCategory::TMPL,
            "Repository<" + repoName_ + ">::" + op
        );
    }

public:
    explicit Repository(const std::string& repoName) : repoName_(repoName) {
        TraceLogger::instance().log(
            TraceCategory::TMPL,
            "Instantiated Repository<" + repoName_ + "> container"
        );
    }

    ~Repository() {
        items_.clear();
    }

    void add(const std::shared_ptr<T>& item) {
        if (!item) {
            throw OrderSystemException("ERR_NULL_ITEM", "Cannot store null pointer in Repository<" + repoName_ + ">");
        }
        int id = item->getId();
        if (contains(id)) {
            throw DuplicateIdException(
                repoName_ + " with ID #" + std::to_string(id) + " already exists in Repository<" + repoName_ + ">!"
            );
        }
        items_.push_back(item);
        traceTemplateCall("add(id=#" + std::to_string(id) + ") [size=" + std::to_string(items_.size()) + "]");
    }

    bool contains(int id) const {
        for (const auto& it : items_) {
            if (it && it->getId() == id) return true;
        }
        return false;
    }

    std::shared_ptr<T> findById(int id) const {
        traceTemplateCall("findById(#" + std::to_string(id) + ")");
        for (const auto& it : items_) {
            if (it && it->getId() == id) {
                return it;
            }
        }
        throw OrderNotFoundException(
            repoName_ + " #" + std::to_string(id) + " not found in Repository<" + repoName_ + ">!"
        );
    }

    void removeById(int id) {
        auto it = std::find_if(items_.begin(), items_.end(),
            [id](const std::shared_ptr<T>& elem) { return elem && elem->getId() == id; });
        if (it == items_.end()) {
            throw OrderNotFoundException(
                "Cannot delete: " + repoName_ + " #" + std::to_string(id) + " not found!"
            );
        }
        items_.erase(it);
        traceTemplateCall("removeById(#" + std::to_string(id) + ") [size=" + std::to_string(items_.size()) + "]");
    }

    void clear() {
        items_.clear();
        traceTemplateCall("clear() [size=0]");
    }

    std::size_t count() const {
        return items_.size();
    }

    const std::vector<std::shared_ptr<T>>& getAll() const {
        return items_;
    }

    void forEach(const std::function<void(const std::shared_ptr<T>&)>& fn) const {
        for (const auto& it : items_) {
            if (it) fn(it);
        }
    }

    // OOP Concept: File Handling
    std::size_t saveToCsv(const std::string& filePath,
                          const std::string& header,
                          const std::function<std::string(const T&)>& rowSerializer) const {
        std::ofstream out(filePath.c_str(), std::ios::out | std::ios::trunc);
        if (!out.is_open()) {
            throw FilePersistenceException("Failed to open CSV file for writing: " + filePath);
        }
        out << header << "\n";
        std::size_t written = 0;
        for (const auto& it : items_) {
            if (it) {
                out << rowSerializer(*it) << "\n";
                ++written;
            }
        }
        out.close();
        if (!out.good()) {
            throw FilePersistenceException("Write error occurred while saving CSV: " + filePath);
        }
        TraceLogger::instance().log(
            TraceCategory::FILE_IO,
            "Saved " + std::to_string(written) + " " + repoName_ + " record(s) -> " + filePath
        );
        return written;
    }

    // Helper: parse a single CSV line handling double-quoted fields
    static std::vector<std::string> parseCsvLine(const std::string& line) {
        std::vector<std::string> fields;
        std::string current;
        bool inQuotes = false;
        for (std::size_t i = 0; i < line.size(); ++i) {
            char c = line[i];
            if (inQuotes) {
                if (c == '"') {
                    if (i + 1 < line.size() && line[i + 1] == '"') {
                        current.push_back('"');
                        ++i;
                    } else {
                        inQuotes = false;
                    }
                } else {
                    current.push_back(c);
                }
            } else {
                if (c == '"') {
                    inQuotes = true;
                } else if (c == ',') {
                    fields.push_back(current);
                    current.clear();
                } else if (c != '\r') {
                    current.push_back(c);
                }
            }
        }
        fields.push_back(current);
        return fields;
    }

    // Helper: escape a CSV field if it contains comma or quote
    static std::string escapeCsv(const std::string& value) {
        if (value.find_first_of(",\"\n\r") == std::string::npos) {
            return value;
        }
        std::string escaped = "\"";
        for (char c : value) {
            if (c == '"') escaped += "\"\"";
            else escaped.push_back(c);
        }
        escaped.push_back('"');
        return escaped;
    }

    // OOP Concept: File Handling
    std::size_t loadFromCsv(const std::string& filePath,
                            const std::function<std::shared_ptr<T>(const std::vector<std::string>&)>& rowParser) {
        std::ifstream in(filePath.c_str());
        if (!in.is_open()) {
            throw FilePersistenceException("CSV file not found or unreadable: " + filePath);
        }
        std::string line;
        bool isFirstLine = true;
        std::vector<std::shared_ptr<T>> loaded;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            if (isFirstLine) {
                isFirstLine = false;
                continue; // skip header row
            }
            auto cols = parseCsvLine(line);
            auto obj = rowParser(cols);
            if (obj) {
                loaded.push_back(obj);
            }
        }
        in.close();
        items_.clear();
        for (const auto& obj : loaded) {
            items_.push_back(obj);
        }
        TraceLogger::instance().log(
            TraceCategory::FILE_IO,
            "Loaded " + std::to_string(loaded.size()) + " " + repoName_ + " record(s) <- " + filePath
        );
        return loaded.size();
    }
};

} // namespace aitr

#endif // REPOSITORY_HPP

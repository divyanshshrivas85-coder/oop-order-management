#ifndef EXCEPTIONS_HPP
#define EXCEPTIONS_HPP

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace aitr {

// ============================================================================
// Live OOP Event Tracing Types (powers the real-time OOP Trace Panel in UI)
// ============================================================================
enum class TraceCategory {
    CTOR,       // Constructor calls
    DTOR,       // Destructor calls
    VIRT,       // Virtual function / runtime polymorphism dispatch
    TMPL,       // Template class/function instantiations & calls
    OP_OVER,    // Operator overloading (+, <<)
    FUNC_OVER,  // Function overloading (applyDiscount overloads)
    FRIEND,     // Friend function private-member inspection
    EXCEPT,     // Exception thrown / caught
    FILE_IO,    // fstream CSV persistence
    INFO        // General app event
};

struct TraceEntry {
    int sequenceId = 0;
    std::string timestamp;
    TraceCategory category = TraceCategory::INFO;
    std::string tag;
    std::string message;
};

// OOP Concept: Classes and Objects
class TraceLogger {
private:
    std::vector<TraceEntry> entries_;
    int nextSeq_ = 1;
    std::size_t maxEntries_ = 500;

    // Counts per OOP concept for the live OOP Coverage Matrix
    int ctorCount_ = 0;
    int dtorCount_ = 0;
    int virtCount_ = 0;
    int tmplCount_ = 0;
    int opOverCount_ = 0;
    int funcOverCount_ = 0;
    int friendCount_ = 0;
    int exceptCount_ = 0;
    int fileCount_ = 0;

    static std::string currentTimeString() {
        auto now = std::chrono::system_clock::now();
        std::time_t rawTime = std::chrono::system_clock::to_time_t(now);
        std::tm localBuf{};
#if defined(_MSC_VER)
        localtime_s(&localBuf, &rawTime);
#else
        std::tm* tmpTm = std::localtime(&rawTime);
        if (tmpTm) {
            localBuf = *tmpTm;
        }
#endif
        std::ostringstream oss;
        oss << std::setfill('0')
            << std::setw(2) << localBuf.tm_hour << ':'
            << std::setw(2) << localBuf.tm_min << ':'
            << std::setw(2) << localBuf.tm_sec;
        return oss.str();
    }

    static std::string categoryToTag(TraceCategory cat) {
        switch (cat) {
            case TraceCategory::CTOR:      return "CTOR";
            case TraceCategory::DTOR:      return "DTOR";
            case TraceCategory::VIRT:      return "VIRT";
            case TraceCategory::TMPL:      return "TMPL";
            case TraceCategory::OP_OVER:   return "OP+ ";
            case TraceCategory::FUNC_OVER: return "OVLD";
            case TraceCategory::FRIEND:    return "FRND";
            case TraceCategory::EXCEPT:    return "EXCP";
            case TraceCategory::FILE_IO:   return "FILE";
            case TraceCategory::INFO:      return "INFO";
        }
        return "INFO";
    }

public:
    void log(TraceCategory cat, const std::string& message) {
        if (entries_.size() >= maxEntries_) {
            entries_.erase(entries_.begin());
        }
        TraceEntry entry;
        entry.sequenceId = nextSeq_++;
        entry.timestamp = currentTimeString();
        entry.category = cat;
        entry.tag = categoryToTag(cat);
        entry.message = message;
        entries_.push_back(entry);

        switch (cat) {
            case TraceCategory::CTOR:      ++ctorCount_; break;
            case TraceCategory::DTOR:      ++dtorCount_; break;
            case TraceCategory::VIRT:      ++virtCount_; break;
            case TraceCategory::TMPL:      ++tmplCount_; break;
            case TraceCategory::OP_OVER:   ++opOverCount_; break;
            case TraceCategory::FUNC_OVER: ++funcOverCount_; break;
            case TraceCategory::FRIEND:    ++friendCount_; break;
            case TraceCategory::EXCEPT:    ++exceptCount_; break;
            case TraceCategory::FILE_IO:   ++fileCount_; break;
            case TraceCategory::INFO:      break;
        }
    }

    const std::vector<TraceEntry>& getEntries() const { return entries_; }
    void clear() { entries_.clear(); }
    std::size_t size() const { return entries_.size(); }

    int getCtorCount() const { return ctorCount_; }
    int getDtorCount() const { return dtorCount_; }
    int getVirtCount() const { return virtCount_; }
    int getTmplCount() const { return tmplCount_; }
    int getOpOverCount() const { return opOverCount_; }
    int getFuncOverCount() const { return funcOverCount_; }
    int getFriendCount() const { return friendCount_; }
    int getExceptCount() const { return exceptCount_; }
    int getFileCount() const { return fileCount_; }

    int getTotalEvents() const {
        return ctorCount_ + dtorCount_ + virtCount_ + tmplCount_ +
               opOverCount_ + funcOverCount_ + friendCount_ +
               exceptCount_ + fileCount_;
    }

    // Singleton access so constructors/destructors/operators can trace automatically
    static TraceLogger& instance() {
        static TraceLogger logger;
        return logger;
    }
};

// OOP Concept: Exception Handling
// Custom Exception Hierarchy (used with try/catch blocks across the app)
class OrderSystemException : public std::runtime_error {
private:
    std::string errorCode_;

public:
    OrderSystemException(const std::string& code, const std::string& message)
        : std::runtime_error(message), errorCode_(code) {}

    const std::string& getCode() const { return errorCode_; }
};

class InvalidAmountException : public OrderSystemException {
public:
    explicit InvalidAmountException(const std::string& msg)
        : OrderSystemException("ERR_INVALID_AMOUNT", msg) {}
};

class InsufficientStockException : public OrderSystemException {
public:
    explicit InsufficientStockException(const std::string& msg)
        : OrderSystemException("ERR_OUT_OF_STOCK", msg) {}
};

class OrderNotFoundException : public OrderSystemException {
public:
    explicit OrderNotFoundException(const std::string& msg)
        : OrderSystemException("ERR_NOT_FOUND", msg) {}
};

class DuplicateIdException : public OrderSystemException {
public:
    explicit DuplicateIdException(const std::string& msg)
        : OrderSystemException("ERR_DUPLICATE_ID", msg) {}
};

class FilePersistenceException : public OrderSystemException {
public:
    explicit FilePersistenceException(const std::string& msg)
        : OrderSystemException("ERR_FILE_IO", msg) {}
};

class UnauthorizedActionException : public OrderSystemException {
public:
    explicit UnauthorizedActionException(const std::string& msg)
        : OrderSystemException("ERR_UNAUTHORIZED", msg) {}
};

} // namespace aitr

#endif // EXCEPTIONS_HPP

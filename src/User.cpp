#include "User.hpp"
#include "Exceptions.hpp"

#include <sstream>

namespace aitr {

// Static member definitions (Live C++ Object Counter for User hierarchy)
int User::liveUserCount_ = 0;
int User::totalUsersCreated_ = 0;
int User::totalUsersDestroyed_ = 0;

// OOP Concept: Constructors and Destructors
User::User(int id, const std::string& name, const std::string& email, const std::string& department)
    : userId_(id), email_(email), department_(department), name_(name) {
    if (name.empty()) {
        throw OrderSystemException("ERR_INVALID_USER", "User name cannot be empty!");
    }
    ++liveUserCount_;
    ++totalUsersCreated_;
    TraceLogger::instance().log(
        TraceCategory::CTOR,
        "User(#" + std::to_string(userId_) + ", \"" + name_ + "\") [liveUsers=" + std::to_string(liveUserCount_) + "]"
    );
}

User::User(const User& other)
    : userId_(other.userId_), email_(other.email_), department_(other.department_), name_(other.name_) {
    ++liveUserCount_;
    ++totalUsersCreated_;
    TraceLogger::instance().log(
        TraceCategory::CTOR,
        "User Copy-Ctor(#" + std::to_string(userId_) + ") [liveUsers=" + std::to_string(liveUserCount_) + "]"
    );
}

User::~User() {
    --liveUserCount_;
    ++totalUsersDestroyed_;
    TraceLogger::instance().log(
        TraceCategory::DTOR,
        "~User(#" + std::to_string(userId_) + ", \"" + name_ + "\") [liveUsers=" + std::to_string(liveUserCount_) + "]"
    );
}

// OOP Concept: Encapsulation
int User::getId() const { return userId_; }
const std::string& User::getName() const { return name_; }
const std::string& User::getEmail() const { return email_; }
const std::string& User::getDepartment() const { return department_; }

void User::setName(const std::string& name) {
    if (name.empty()) {
        throw OrderSystemException("ERR_INVALID_USER", "User name cannot be empty!");
    }
    name_ = name;
}

void User::setEmail(const std::string& email) {
    if (email.find('@') == std::string::npos) {
        throw OrderSystemException("ERR_INVALID_EMAIL", "Email must contain '@' symbol!");
    }
    email_ = email;
}

std::string User::describe() const {
    return "#" + std::to_string(userId_) + " " + name_ + " (" + department_ + ")";
}

int User::getLiveCount() { return liveUserCount_; }
int User::getTotalCreated() { return totalUsersCreated_; }
int User::getTotalDestroyed() { return totalUsersDestroyed_; }

// ============================================================================
// Derived Class: Customer
// ============================================================================
// OOP Concept: Inheritance
Customer::Customer(int id,
                   const std::string& name,
                   const std::string& email,
                   const std::string& department,
                   const std::string& loyaltyTier,
                   int rewardPoints)
    : User(id, name, email, department), loyaltyTier_(loyaltyTier), rewardPoints_(rewardPoints) {
    TraceLogger::instance().log(
        TraceCategory::CTOR,
        "Customer(#" + std::to_string(id) + ", tier=" + loyaltyTier_ + ")"
    );
}

Customer::~Customer() {
    TraceLogger::instance().log(
        TraceCategory::DTOR,
        "~Customer(#" + std::to_string(getId()) + ") released loyalty profile"
    );
}

const std::string& Customer::getLoyaltyTier() const { return loyaltyTier_; }
int Customer::getRewardPoints() const { return rewardPoints_; }

void Customer::addRewardPoints(int pts) {
    if (pts > 0) rewardPoints_ += pts;
}

std::string Customer::getRole() const { return "Customer"; }

std::string Customer::getPrivilegeSummary() const {
    return "Create Orders, Merge Own Orders, View Receipts (" + loyaltyTier_ + " Tier)";
}

double Customer::getDiscountEntitlement() const {
    if (loyaltyTier_ == "Platinum") return 15.0;
    if (loyaltyTier_ == "Gold") return 10.0;
    return 5.0;
}

bool Customer::canDeleteOrders() const { return false; }
bool Customer::canModifyInventory() const { return false; }

std::string Customer::describe() const {
    return "[Customer | " + loyaltyTier_ + "] " + User::describe() +
           " | Pts: " + std::to_string(rewardPoints_);
}

// ============================================================================
// Derived Class: Admin
// ============================================================================
// OOP Concept: Inheritance
Admin::Admin(int id,
             const std::string& name,
             const std::string& email,
             const std::string& department,
             int clearanceLevel,
             const std::string& designation)
    : User(id, name, email, department), clearanceLevel_(clearanceLevel), designation_(designation) {
    TraceLogger::instance().log(
        TraceCategory::CTOR,
        "Admin(#" + std::to_string(id) + ", level=" + std::to_string(clearanceLevel_) + ")"
    );
}

Admin::~Admin() {
    TraceLogger::instance().log(
        TraceCategory::DTOR,
        "~Admin(#" + std::to_string(getId()) + ") revoked elevated session"
    );
}

int Admin::getClearanceLevel() const { return clearanceLevel_; }
const std::string& Admin::getDesignation() const { return designation_; }

std::string Admin::getRole() const { return "Admin"; }

std::string Admin::getPrivilegeSummary() const {
    return "Full CRUD, Delete Orders, Restock Inventory, Audit (Clearance L" +
           std::to_string(clearanceLevel_) + ")";
}

double Admin::getDiscountEntitlement() const {
    return 20.0;
}

bool Admin::canDeleteOrders() const { return true; }
bool Admin::canModifyInventory() const { return true; }

std::string Admin::describe() const {
    return "[Admin | L" + std::to_string(clearanceLevel_) + " " + designation_ + "] " + User::describe();
}

// OOP Concept: Friend Functions
std::string auditUserAccount(const User& user) {
    std::ostringstream oss;
    oss << "Security Audit -> ID #" << user.userId_
        << " | Email: " << user.email_
        << " | Dept: " << user.department_
        << " | Role: " << user.getRole();
    TraceLogger::instance().log(TraceCategory::FRIEND, "auditUserAccount(): " + oss.str());
    return oss.str();
}

} // namespace aitr

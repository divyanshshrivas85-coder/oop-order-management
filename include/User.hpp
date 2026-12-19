#ifndef USER_HPP
#define USER_HPP

#include <string>

namespace aitr {

class TraceLogger;

// ============================================================================
// OOP Concepts: Abstract Base Class, Encapsulation, Constructors/Destructors,
//               Inheritance, Runtime Polymorphism, Friend Function
// ============================================================================
// OOP Concept: Classes and Objects
class User {
private:
    // OOP Concept: Encapsulation
    int userId_;
    std::string email_;
    std::string department_;

    // Live C++ Object Counter (shared across all User-derived objects)
    static int liveUserCount_;
    static int totalUsersCreated_;
    static int totalUsersDestroyed_;

protected:
    std::string name_;

public:
    // OOP Concept: Constructors and Destructors
    User(int id, const std::string& name, const std::string& email, const std::string& department);
    User(const User& other);
    virtual ~User();

    // OOP Concept: Encapsulation
    int getId() const;
    const std::string& getName() const;
    const std::string& getEmail() const;
    const std::string& getDepartment() const;

    void setName(const std::string& name);
    void setEmail(const std::string& email);

    // OOP Concept: Runtime Polymorphism (Virtual Functions)
    virtual std::string getRole() const = 0;
    virtual std::string getPrivilegeSummary() const = 0;
    virtual double getDiscountEntitlement() const = 0;
    virtual bool canDeleteOrders() const = 0;
    virtual bool canModifyInventory() const = 0;
    virtual std::string describe() const;

    // Live object lifecycle counters
    static int getLiveCount();
    static int getTotalCreated();
    static int getTotalDestroyed();

    // OOP Concept: Friend Functions
    friend std::string auditUserAccount(const User& user);
};

// ============================================================================
// Derived Class #1: Customer (inherits publicly from User)
// ============================================================================
// OOP Concept: Inheritance
class Customer : public User {
private:
    std::string loyaltyTier_;
    int rewardPoints_;

public:
    Customer(int id,
             const std::string& name,
             const std::string& email,
             const std::string& department,
             const std::string& loyaltyTier = "Silver",
             int rewardPoints = 120);
    ~Customer() override;

    const std::string& getLoyaltyTier() const;
    int getRewardPoints() const;
    void addRewardPoints(int pts);

    std::string getRole() const override;
    std::string getPrivilegeSummary() const override;
    double getDiscountEntitlement() const override;
    bool canDeleteOrders() const override;
    bool canModifyInventory() const override;
    std::string describe() const override;
};

// ============================================================================
// Derived Class #2: Admin (inherits publicly from User)
// ============================================================================
// OOP Concept: Inheritance
class Admin : public User {
private:
    int clearanceLevel_;
    std::string designation_;

public:
    Admin(int id,
          const std::string& name,
          const std::string& email,
          const std::string& department,
          int clearanceLevel = 5,
          const std::string& designation = "Lab Coordinator");
    ~Admin() override;

    int getClearanceLevel() const;
    const std::string& getDesignation() const;

    std::string getRole() const override;
    std::string getPrivilegeSummary() const override;
    double getDiscountEntitlement() const override;
    bool canDeleteOrders() const override;
    bool canModifyInventory() const override;
    std::string describe() const override;
};

// Friend function declaration
std::string auditUserAccount(const User& user);

} // namespace aitr

#endif // USER_HPP

#ifndef ORDER_HPP
#define ORDER_HPP

#include <iostream>
#include <memory>
#include <string>

namespace aitr {

// OOP Concept: Function Templates
template <typename T>
T calculateTax(T amount, T taxRatePercent) {
    return amount + (amount * taxRatePercent / static_cast<T>(100));
}

// ============================================================================
// Supporting Domain Class: InventoryItem (stored in Repository<InventoryItem>)
// ============================================================================
// OOP Concept: Classes and Objects
class InventoryItem {
private:
    int skuId_;
    std::string name_;
    std::string category_;
    double unitPrice_;
    int stockQty_;

public:
    InventoryItem(int skuId,
                  const std::string& name,
                  const std::string& category,
                  double unitPrice,
                  int stockQty);

    int getId() const;
    const std::string& getName() const;
    const std::string& getCategory() const;
    double getUnitPrice() const;
    int getStockQty() const;

    void setStockQty(int qty);
    void reserveStock(int qty);
    void restock(int qty);

    std::string toCsvRow() const;
    static std::string csvHeader();
};

// ============================================================================
// Base Class: Order
// Demonstrates: Classes & Objects, Constructors/Destructors, Encapsulation,
//               Virtual Functions (Runtime Polymorphism), Function Overloading,
//               Operator Overloading (+, <<), Friend Functions, Live Counters
// ============================================================================
// OOP Concept: Classes and Objects
class Order {
private:
    // OOP Concept: Encapsulation
    int orderId_;
    std::string itemName_;
    int quantity_;
    double baseAmount_;
    double discountApplied_;
    std::string promoTag_;
    std::string status_;
    std::string createdDate_;

    // Live C++ Object Counter (incremented in ctor, decremented in dtor)
    static int liveOrderCount_;
    static int totalOrdersCreated_;
    static int totalOrdersDestroyed_;
    static int nextMergedIdHint_;

protected:
    std::string customerName_;

public:
    // OOP Concept: Constructors and Destructors
    Order(int id,
          const std::string& customerName,
          const std::string& itemName,
          int quantity,
          double baseAmount,
          const std::string& status = "Confirmed",
          const std::string& createdDate = "2026-12-19");

    // Copy Constructor
    Order(const Order& other);

    // Virtual Destructor (ensures derived destructors execute via base pointer)
    virtual ~Order();

    // OOP Concept: Encapsulation
    int getId() const;
    const std::string& getCustomerName() const;
    const std::string& getItemName() const;
    int getQuantity() const;
    double getBaseAmount() const;
    double getDiscountApplied() const;
    const std::string& getPromoTag() const;
    const std::string& getStatus() const;
    const std::string& getCreatedDate() const;
    double getNetBaseAmount() const;

    void setBaseAmount(double amount);
    void setStatus(const std::string& status);
    void setDiscountRaw(double amount, const std::string& tag);

    // OOP Concept: Compile-time Polymorphism (Function Overloading)
    void applyDiscount(double percentage);
    void applyDiscount(double flatAmount, const std::string& promoCode);

    // OOP Concept: Runtime Polymorphism (Virtual Functions)
    virtual std::string getOrderType() const = 0;
    virtual double getTaxRatePercent() const;
    virtual double getShippingFee() const = 0;
    virtual int getEstimatedDays() const = 0;
    virtual double calculateFinalBill() const;
    virtual std::string getDispatchNote() const;
    virtual std::string toCsvRow() const;

    static std::string csvHeader();

    // OOP Concept: Operator Overloading
    std::shared_ptr<Order> operator+(const Order& other) const;

    // Static Live Counter API
    static int getLiveCount();
    static int getTotalCreated();
    static int getTotalDestroyed();
    static void setNextIdHint(int id);
    static int consumeNextMergedId();

    // OOP Concept: Friend Functions
    friend std::string auditOrder(const Order& order);
    // OOP Concept: Operator Overloading
    friend std::ostream& operator<<(std::ostream& out, const Order& order);
};

// ============================================================================
// Derived Class #1: StandardOrder
// ============================================================================
// OOP Concept: Inheritance
class StandardOrder : public Order {
private:
    double standardShipping_;

public:
    StandardOrder(int id,
                  const std::string& customerName,
                  const std::string& itemName,
                  int quantity,
                  double baseAmount,
                  double standardShipping = 60.0,
                  const std::string& status = "Confirmed",
                  const std::string& createdDate = "2026-12-19");

    ~StandardOrder() override;

    std::string getOrderType() const override;
    double getTaxRatePercent() const override;
    double getShippingFee() const override;
    int getEstimatedDays() const override;
    double calculateFinalBill() const override;
    std::string getDispatchNote() const override;
    std::string toCsvRow() const override;
};

// ============================================================================
// Derived Class #2: ExpressOrder
// ============================================================================
// OOP Concept: Inheritance
class ExpressOrder : public Order {
private:
    double expressFee_;
    std::string prioritySlot_;

public:
    ExpressOrder(int id,
                 const std::string& customerName,
                 const std::string& itemName,
                 int quantity,
                 double baseAmount,
                 double expressFee = 250.0,
                 const std::string& prioritySlot = "Same-Day Air",
                 const std::string& status = "Priority Dispatch",
                 const std::string& createdDate = "2026-12-19");

    ~ExpressOrder() override;

    const std::string& getPrioritySlot() const;

    std::string getOrderType() const override;
    double getTaxRatePercent() const override;
    double getShippingFee() const override;
    int getEstimatedDays() const override;
    double calculateFinalBill() const override;
    std::string getDispatchNote() const override;
    std::string toCsvRow() const override;
};

// Friend functions declared at namespace scope
std::string auditOrder(const Order& order);
std::ostream& operator<<(std::ostream& out, const Order& order);

} // namespace aitr

#endif // ORDER_HPP

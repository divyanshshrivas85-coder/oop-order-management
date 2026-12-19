#include "Order.hpp"
#include "Exceptions.hpp"
#include "Repository.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace aitr {

// ============================================================================
// InventoryItem Implementation
// ============================================================================
InventoryItem::InventoryItem(int skuId,
                             const std::string& name,
                             const std::string& category,
                             double unitPrice,
                             int stockQty)
    : skuId_(skuId), name_(name), category_(category), unitPrice_(unitPrice), stockQty_(stockQty) {
    if (unitPrice < 0.0) {
        throw InvalidAmountException("Inventory item price cannot be negative!");
    }
    if (stockQty < 0) {
        throw InsufficientStockException("Initial inventory stock cannot be negative!");
    }
}

int InventoryItem::getId() const { return skuId_; }
const std::string& InventoryItem::getName() const { return name_; }
const std::string& InventoryItem::getCategory() const { return category_; }
double InventoryItem::getUnitPrice() const { return unitPrice_; }
int InventoryItem::getStockQty() const { return stockQty_; }

void InventoryItem::setStockQty(int qty) {
    if (qty < 0) {
        throw InsufficientStockException("Stock quantity cannot be negative!");
    }
    stockQty_ = qty;
}

void InventoryItem::reserveStock(int qty) {
    if (qty <= 0) {
        throw InvalidAmountException("Order quantity must be greater than zero!");
    }
    if (qty > stockQty_) {
        throw InsufficientStockException(
            "Insufficient stock for \"" + name_ + "\": requested " +
            std::to_string(qty) + ", available " + std::to_string(stockQty_) + "."
        );
    }
    stockQty_ -= qty;
}

void InventoryItem::restock(int qty) {
    if (qty <= 0) {
        throw InvalidAmountException("Restock quantity must be positive!");
    }
    stockQty_ += qty;
}

std::string InventoryItem::csvHeader() {
    return "SKU_ID,Name,Category,UnitPrice,StockQty";
}

std::string InventoryItem::toCsvRow() const {
    std::ostringstream oss;
    oss << skuId_ << ','
        << Repository<InventoryItem>::escapeCsv(name_) << ','
        << Repository<InventoryItem>::escapeCsv(category_) << ','
        << std::fixed << std::setprecision(2) << unitPrice_ << ','
        << stockQty_;
    return oss.str();
}

// ============================================================================
// Order Base Class Static Members (Live C++ Object Counter)
// ============================================================================
int Order::liveOrderCount_ = 0;
int Order::totalOrdersCreated_ = 0;
int Order::totalOrdersDestroyed_ = 0;
int Order::nextMergedIdHint_ = 1010;

// OOP Concept: Constructors and Destructors
Order::Order(int id,
             const std::string& customerName,
             const std::string& itemName,
             int quantity,
             double baseAmount,
             const std::string& status,
             const std::string& createdDate)
    : orderId_(id),
      itemName_(itemName),
      quantity_(quantity),
      baseAmount_(baseAmount),
      discountApplied_(0.0),
      promoTag_("None"),
      status_(status),
      createdDate_(createdDate),
      customerName_(customerName) {
    if (baseAmount < 0.0) {
        throw InvalidAmountException(
            "Rejected Order #" + std::to_string(id) + ": base amount cannot be negative (INR " +
            std::to_string(static_cast<int>(baseAmount)) + ")."
        );
    }
    if (quantity <= 0) {
        throw InvalidAmountException("Order quantity must be at least 1!");
    }
    if (customerName.empty()) {
        throw OrderSystemException("ERR_INVALID_CUSTOMER", "Customer name cannot be empty!");
    }
    ++liveOrderCount_;
    ++totalOrdersCreated_;
    if (id >= nextMergedIdHint_) {
        nextMergedIdHint_ = id + 1;
    }
    TraceLogger::instance().log(
        TraceCategory::CTOR,
        "Order(#" + std::to_string(orderId_) + ", \"" + customerName_ + "\") [live=" + std::to_string(liveOrderCount_) + "]"
    );
}

Order::Order(const Order& other)
    : orderId_(other.orderId_),
      itemName_(other.itemName_),
      quantity_(other.quantity_),
      baseAmount_(other.baseAmount_),
      discountApplied_(other.discountApplied_),
      promoTag_(other.promoTag_),
      status_(other.status_),
      createdDate_(other.createdDate_),
      customerName_(other.customerName_) {
    ++liveOrderCount_;
    ++totalOrdersCreated_;
    TraceLogger::instance().log(
        TraceCategory::CTOR,
        "Order Copy-Ctor(#" + std::to_string(orderId_) + ") [live=" + std::to_string(liveOrderCount_) + "]"
    );
}

Order::~Order() {
    --liveOrderCount_;
    ++totalOrdersDestroyed_;
    TraceLogger::instance().log(
        TraceCategory::DTOR,
        "~Order(#" + std::to_string(orderId_) + ") [live=" + std::to_string(liveOrderCount_) + "]"
    );
}

// OOP Concept: Encapsulation
int Order::getId() const { return orderId_; }
const std::string& Order::getCustomerName() const { return customerName_; }
const std::string& Order::getItemName() const { return itemName_; }
int Order::getQuantity() const { return quantity_; }
double Order::getBaseAmount() const { return baseAmount_; }
double Order::getDiscountApplied() const { return discountApplied_; }
const std::string& Order::getPromoTag() const { return promoTag_; }
const std::string& Order::getStatus() const { return status_; }
const std::string& Order::getCreatedDate() const { return createdDate_; }

double Order::getNetBaseAmount() const {
    return (baseAmount_ > discountApplied_) ? (baseAmount_ - discountApplied_) : 0.0;
}

void Order::setBaseAmount(double amount) {
    if (amount < 0.0) {
        throw InvalidAmountException("Base amount cannot be negative!");
    }
    baseAmount_ = amount;
}

void Order::setStatus(const std::string& status) {
    status_ = status;
}

void Order::setDiscountRaw(double amount, const std::string& tag) {
    if (amount < 0.0) {
        throw InvalidAmountException("Discount cannot be negative!");
    }
    discountApplied_ = (amount > baseAmount_) ? baseAmount_ : amount;
    promoTag_ = tag.empty() ? "None" : tag;
}

// OOP Concept: Compile-time Polymorphism (Function Overloading)
void Order::applyDiscount(double percentage) {
    if (percentage <= 0.0 || percentage > 90.0) {
        throw InvalidAmountException("Discount percentage must be between 0.1% and 90%.");
    }
    double amt = baseAmount_ * (percentage / 100.0);
    discountApplied_ = amt;
    std::ostringstream tag;
    tag << std::fixed << std::setprecision(1) << percentage << "% OFF";
    promoTag_ = tag.str();

    std::ostringstream msg;
    msg << "applyDiscount(double=" << std::fixed << std::setprecision(1) << percentage
        << "%) on #" << orderId_ << " (-Rs." << std::setprecision(2) << amt << ")";
    TraceLogger::instance().log(TraceCategory::FUNC_OVER, msg.str());
}

// OOP Concept: Compile-time Polymorphism (Function Overloading)
void Order::applyDiscount(double flatAmount, const std::string& promoCode) {
    if (flatAmount <= 0.0 || flatAmount >= baseAmount_) {
        throw InvalidAmountException("Flat promo discount must be > 0 and less than base amount!");
    }
    if (promoCode.empty()) {
        throw OrderSystemException("ERR_PROMO_CODE", "Promo code cannot be empty!");
    }
    discountApplied_ = flatAmount;
    promoTag_ = promoCode;

    std::ostringstream msg;
    msg << "applyDiscount(double=" << std::fixed << std::setprecision(2) << flatAmount
        << ", promo=\"" << promoCode << "\") on #" << orderId_;
    TraceLogger::instance().log(TraceCategory::FUNC_OVER, msg.str());
}

double Order::getTaxRatePercent() const {
    return 5.0; // Default GST 5%
}

// OOP Concept: Function Templates
double Order::calculateFinalBill() const {
    return calculateTax<double>(getNetBaseAmount(), getTaxRatePercent());
}

std::string Order::getDispatchNote() const {
    return "Standard surface dispatch via Order* vtable";
}

std::string Order::csvHeader() {
    return "OrderID,Type,Customer,Item,Qty,BaseAmount,Discount,PromoTag,ShippingOrFee,Status,Date";
}

std::string Order::toCsvRow() const {
    std::ostringstream oss;
    oss << orderId_ << ','
        << getOrderType() << ','
        << Repository<Order>::escapeCsv(customerName_) << ','
        << Repository<Order>::escapeCsv(itemName_) << ','
        << quantity_ << ','
        << std::fixed << std::setprecision(2) << baseAmount_ << ','
        << discountApplied_ << ','
        << Repository<Order>::escapeCsv(promoTag_) << ','
        << getShippingFee() << ','
        << Repository<Order>::escapeCsv(status_) << ','
        << createdDate_;
    return oss.str();
}

// OOP Concept: Operator Overloading
std::shared_ptr<Order> Order::operator+(const Order& other) const {
    int mergedId = consumeNextMergedId();
    std::string mergedCustomer = (customerName_ == other.customerName_)
        ? customerName_
        : (customerName_ + " + " + other.customerName_);
    std::string mergedItem = itemName_ + " + " + other.itemName_;
    if (mergedItem.size() > 48) {
        mergedItem = itemName_.substr(0, 20) + "... + " + other.itemName_.substr(0, 20);
    }
    int mergedQty = quantity_ + other.quantity_;
    double mergedBase = getNetBaseAmount() + other.getNetBaseAmount();
    bool upgradeToExpress = (getOrderType() == "Express" || other.getOrderType() == "Express");

    std::shared_ptr<Order> merged;
    if (upgradeToExpress) {
        double fee = std::max(getShippingFee(), other.getShippingFee());
        if (fee < 150.0) fee = 250.0;
        merged = std::make_shared<ExpressOrder>(
            mergedId, mergedCustomer, mergedItem, mergedQty, mergedBase, fee, "Merged Priority", "Merged"
        );
    } else {
        merged = std::make_shared<StandardOrder>(
            mergedId, mergedCustomer, mergedItem, mergedQty, mergedBase,
            std::max(getShippingFee(), other.getShippingFee()), "Merged"
        );
    }
    merged->setDiscountRaw(0.0, "Merged(op+)");

    std::ostringstream msg;
    msg << "Order #" << orderId_ << " + Order #" << other.orderId_
        << " => " << merged->getOrderType() << "Order #" << mergedId
        << " (base=Rs." << std::fixed << std::setprecision(2) << mergedBase << ")";
    TraceLogger::instance().log(TraceCategory::OP_OVER, msg.str());
    return merged;
}

int Order::getLiveCount() { return liveOrderCount_; }
int Order::getTotalCreated() { return totalOrdersCreated_; }
int Order::getTotalDestroyed() { return totalOrdersDestroyed_; }

void Order::setNextIdHint(int id) {
    if (id > nextMergedIdHint_) nextMergedIdHint_ = id;
}

int Order::consumeNextMergedId() {
    return nextMergedIdHint_++;
}

// ============================================================================
// StandardOrder Implementation
// ============================================================================
StandardOrder::StandardOrder(int id,
                             const std::string& customerName,
                             const std::string& itemName,
                             int quantity,
                             double baseAmount,
                             double standardShipping,
                             const std::string& status,
                             const std::string& createdDate)
    : Order(id, customerName, itemName, quantity, baseAmount, status, createdDate),
      standardShipping_(standardShipping) {
    TraceLogger::instance().log(
        TraceCategory::CTOR,
        "StandardOrder(#" + std::to_string(id) + ", ship=Rs." + std::to_string(static_cast<int>(standardShipping_)) + ")"
    );
}

StandardOrder::~StandardOrder() {
    TraceLogger::instance().log(
        TraceCategory::DTOR,
        "~StandardOrder(#" + std::to_string(getId()) + ") closed surface manifest"
    );
}

std::string StandardOrder::getOrderType() const { return "Standard"; }
double StandardOrder::getTaxRatePercent() const { return 5.0; }
double StandardOrder::getShippingFee() const { return standardShipping_; }
int StandardOrder::getEstimatedDays() const { return 5; }

// OOP Concept: Runtime Polymorphism (Virtual Functions)
double StandardOrder::calculateFinalBill() const {
    return calculateTax<double>(getNetBaseAmount(), 5.0) + standardShipping_;
}

std::string StandardOrder::getDispatchNote() const {
    return "StandardOrder::calculateFinalBill() -> 5% GST + Rs. " +
           std::to_string(static_cast<int>(standardShipping_)) + " shipping (4-5 days)";
}

std::string StandardOrder::toCsvRow() const {
    return Order::toCsvRow();
}

// ============================================================================
// ExpressOrder Implementation
// ============================================================================
ExpressOrder::ExpressOrder(int id,
                           const std::string& customerName,
                           const std::string& itemName,
                           int quantity,
                           double baseAmount,
                           double expressFee,
                           const std::string& prioritySlot,
                           const std::string& status,
                           const std::string& createdDate)
    : Order(id, customerName, itemName, quantity, baseAmount, status, createdDate),
      expressFee_(expressFee),
      prioritySlot_(prioritySlot) {
    TraceLogger::instance().log(
        TraceCategory::CTOR,
        "ExpressOrder(#" + std::to_string(id) + ", fee=Rs." + std::to_string(static_cast<int>(expressFee_)) + ")"
    );
}

ExpressOrder::~ExpressOrder() {
    TraceLogger::instance().log(
        TraceCategory::DTOR,
        "~ExpressOrder(#" + std::to_string(getId()) + ") released priority air slot"
    );
}

const std::string& ExpressOrder::getPrioritySlot() const { return prioritySlot_; }
std::string ExpressOrder::getOrderType() const { return "Express"; }
double ExpressOrder::getTaxRatePercent() const { return 12.0; }
double ExpressOrder::getShippingFee() const { return expressFee_; }
int ExpressOrder::getEstimatedDays() const { return 1; }

// OOP Concept: Runtime Polymorphism (Virtual Functions)
double ExpressOrder::calculateFinalBill() const {
    return calculateTax<double>(getNetBaseAmount(), 12.0) + expressFee_;
}

std::string ExpressOrder::getDispatchNote() const {
    return "ExpressOrder::calculateFinalBill() -> 12% GST + Rs. " +
           std::to_string(static_cast<int>(expressFee_)) + " express fee (" + prioritySlot_ + ")";
}

std::string ExpressOrder::toCsvRow() const {
    return Order::toCsvRow();
}

// OOP Concept: Friend Functions
std::string auditOrder(const Order& order) {
    std::ostringstream oss;
    oss << "Order #" << order.orderId_
        << " | Private baseAmount=Rs." << std::fixed << std::setprecision(2) << order.baseAmount_
        << " | discount=Rs." << order.discountApplied_
        << " (" << order.promoTag_ << ")"
        << " | Polymorphic Final=Rs." << order.calculateFinalBill();
    TraceLogger::instance().log(TraceCategory::FRIEND, "auditOrder(): " + oss.str());
    return oss.str();
}

// OOP Concept: Operator Overloading
std::ostream& operator<<(std::ostream& out, const Order& order) {
    out << "[" << order.getOrderType() << "] Order #" << order.orderId_
        << " | Customer: " << order.customerName_
        << " | Item: " << order.itemName_ << " x" << order.quantity_
        << " | Base: Rs." << std::fixed << std::setprecision(2) << order.baseAmount_
        << " | Final: Rs." << order.calculateFinalBill();
    TraceLogger::instance().log(
        TraceCategory::OP_OVER,
        "operator<< serialized Order #" + std::to_string(order.orderId_)
    );
    return out;
}

} // namespace aitr

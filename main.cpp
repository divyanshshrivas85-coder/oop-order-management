#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>

using namespace std;

// ==========================================
// 8a. FUNCTION TEMPLATE
// ==========================================
template <typename T>
T calculateTax(T amount, T taxRate) {
    return amount + (amount * taxRate / 100);
}

// ==========================================
// 8b. CLASS TEMPLATE
// ==========================================
template <typename T>
class OrderVault {
private:
    vector<T> records;
public:
    void store(T item) {
        records.push_back(item);
    }
    int count() const {
        return records.size();
    }
};

// ==========================================
// 1. BASE CLASS (Encapsulation, Constructors, Virtual, Overloading)
// ==========================================
class Order {
private:
    // 3. ENCAPSULATION (Private data members)
    int orderId;
    double amount;

protected:
    string customerName;

public:
    // 2. CONSTRUCTOR
    Order(int id, string name, double amt) : orderId(id), customerName(name) {
        // 12. EXCEPTION HANDLING (Validation in constructor)
        if (amt < 0) {
            throw invalid_argument("Order amount cannot be negative!");
        }
        amount = amt;
    }

    // 2. VIRTUAL DESTRUCTOR
    virtual ~Order() {
        cout << "[Destructor] Cleaning up Order #" << orderId << endl;
    }

    // Getters & Setters (Encapsulation)
    int getId() const { return orderId; }
    double getAmount() const { return amount; }
    void setAmount(double amt) {
        if (amt < 0) throw invalid_argument("Amount cannot be negative!");
        amount = amt;
    }

    // 6. FUNCTION OVERLOADING (Same name, different parameters)
    void applyDiscount(double percentage) {
        amount -= amount * (percentage / 100.0);
        cout << "Applied " << percentage << "% discount to Order #" << orderId << endl;
    }

    void applyDiscount(double flatAmount, string promoCode) {
        if (flatAmount < amount) {
            amount -= flatAmount;
            cout << "Applied promo [" << promoCode << "] (-$" << flatAmount << ") to Order #" << orderId << endl;
        }
    }

    // 10. VIRTUAL FUNCTION (Runtime Polymorphism)
    virtual double calculateFinalBill() const {
        return calculateTax(amount, 5.0); // 5% standard tax
    }

    // 7. OPERATOR OVERLOADING (+ and <<)
    double operator+(const Order& other) const {
        return this->amount + other.amount;
    }

    friend ostream& operator<<(ostream& out, const Order& o) {
        out << "Order ID: #" << o.orderId 
            << " | Customer: " << o.customerName 
            << " | Base Amount: $" << o.amount;
        return out;
    }

    // 9. FRIEND FUNCTION DECLARATION
    friend void auditOrder(const Order& o);
};

// 9. FRIEND FUNCTION DEFINITION (Accesses private 'amount' and 'orderId')
void auditOrder(const Order& o) {
    cout << "[SECURITY AUDIT] Inspecting private data -> Order #" 
         << o.orderId << " holds exact base value: $" << o.amount << endl;
}

// ==========================================
// 4. INHERITANCE (Derived Class)
// ==========================================
class ExpressOrder : public Order {
private:
    double expressFee;

public:
    ExpressOrder(int id, string name, double amt, double fee)
        : Order(id, name, amt), expressFee(fee) {}

    ~ExpressOrder() override {
        cout << "[Destructor] Express delivery slot released for #" << getId() << endl;
    }

    // 5 & 10. POLYMORPHISM (Overriding Virtual Function)
    double calculateFinalBill() const override {
        double taxedBase = calculateTax(getAmount(), 5.0);
        return taxedBase + expressFee;
    }
};

// ==========================================
// 11. FILE HANDLING FUNCTIONS
// ==========================================
void saveReceiptToFile(const Order& o) {
    ofstream outFile("orders_log.txt", ios::app);
    if (outFile.is_open()) {
        outFile << o << " | Final Billed: $" << o.calculateFinalBill() << "\n";
        outFile.close();
        cout << "[File Saved] Receipt written to orders_log.txt" << endl;
    }
}

void readReceiptsFromFile() {
    ifstream inFile("orders_log.txt");
    string line;
    cout << "\n--- Reading Saved Receipts from Disk ---" << endl;
    if (inFile.is_open()) {
        while (getline(inFile, line)) {
            cout << line << endl;
        }
        inFile.close();
    }
    cout << "----------------------------------------\n" << endl;
}

// ==========================================
// MAIN EXECUTION
// ==========================================
int main() {
    cout << "=== SMART ORDER MANAGEMENT SYSTEM ===\n\n";

    // Using Class Template
    OrderVault<int> idVault;

    // 12. EXCEPTION HANDLING (try-catch)
    try {
        // 1. Creating Objects
        Order standardOrder(101, "Aryan", 200.0);
        ExpressOrder priorityOrder(102, "Riya", 350.0, 25.0);

        idVault.store(standardOrder.getId());
        idVault.store(priorityOrder.getId());

        // 7. Operator Overloading (<<)
        cout << standardOrder << endl;
        cout << priorityOrder << endl << endl;

        // 6. Function Overloading
        standardOrder.applyDiscount(10.0);               // Percentage overload
        priorityOrder.applyDiscount(50.0, "WELCOME50");  // Promo code overload
        cout << endl;

        // 9. Friend Function
        auditOrder(standardOrder);
        cout << endl;

        // 7. Operator Overloading (+)
        double combinedBase = standardOrder + priorityOrder;
        cout << "Combined Base Value of Both Orders: $" << combinedBase << endl << endl;

        // 5 & 10. Runtime Polymorphism via Base Class Pointers
        Order* polyPtr1 = &standardOrder;
        Order* polyPtr2 = &priorityOrder;

        cout << "Final Bill (Standard via Base Pointer): $" << polyPtr1->calculateFinalBill() << endl;
        cout << "Final Bill (Express via Base Pointer):  $" << polyPtr2->calculateFinalBill() << endl << endl;

        // 11. File Handling
        saveReceiptToFile(standardOrder);
        saveReceiptToFile(priorityOrder);
        readReceiptsFromFile();

        cout << "Total Orders Tracked in Template Vault: " << idVault.count() << "\n\n";

        // Triggering an intentional exception to demonstrate catch block
        cout << "Testing invalid order creation..." << endl;
        Order invalidOrder(103, "TestUser", -50.0);

    } catch (const exception& e) {
        cerr << "[EXCEPTION CAUGHT] Error: " << e.what() << "\n\n";
    }

    return 0;
}

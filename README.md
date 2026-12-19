# AITR Smart Order Management System (100% Pure C++ Desktop GUI)

A native **100% C++ desktop GUI** mini project for **OOPM** at **Acropolis Institute of Technology & Research (AITR), Indore — Dept. of CSIT**.  
Built using **Dear ImGui + GLFW + OpenGL 3 + `stb_image.h`** with **zero HTML, CSS, Python, or JavaScript files**.

---

## Project Structure

```text
oop-order-management/
├── assets/
│   └── acropolis-logo.png     # Official AITR emblem loaded via stb_image.h
├── include/
│   ├── Exceptions.hpp         # Custom exception hierarchy + live TraceLogger
│   ├── User.hpp               # Abstract User -> Customer, Admin + friend audit
│   ├── Order.hpp              # Order -> StandardOrder, ExpressOrder + op+ / op<<
│   ├── Repository.hpp         # Generic class template Repository<T> + CSV I/O
│   └── UIManager.hpp          # Dear ImGui glass/navy AITR UI manager
├── src/
│   ├── main.cpp               # GLFW + OpenGL3 + Dear ImGui main loop
│   ├── User.cpp               # User hierarchy implementation
│   ├── Order.cpp              # Order hierarchy, operator+, friend functions
│   └── UIManager.cpp          # Branding, KPI cards, Order/Inventory UI, Trace panel
├── third_party/               # Pure C/C++ vendored Dear ImGui, GLFW, stb_image.h
├── CMakeLists.txt             # Clean CMake build (uses third_party/ or FetchContent)
└── build.bat                  # One-click Windows g++ / MinGW build script
```

---

## 10 Core C++ OOP Concepts Demonstrated

| # | Concept | Implementation |
|---|---|---|
| 1 | **Classes & Objects** | `Order`, `StandardOrder`, `ExpressOrder`, `User`, `Customer`, `Admin`, `InventoryItem`, `Repository<T>`, `UIManager` |
| 2 | **Constructors & Destructors** | Parameterized, copy, and `virtual` destructors tracking live heap object count (`Order::getLiveCount()`, `User::getLiveCount()`) |
| 3 | **Encapsulation** | Strict `private` data members with validated getters/setters |
| 4 | **Inheritance** | `User` → `Customer` / `Admin` and `Order` → `StandardOrder` / `ExpressOrder` |
| 5 | **Runtime Polymorphism** | `virtual` functions (`calculateFinalBill()`, `getRole()`, `getPrivilegeSummary()`, `getDispatchNote()`) dispatched through base pointers |
| 6 | **Operator Overloading** | `Order::operator+` merges two orders into a new polymorphic `Order`; `friend operator<<` formats receipts |
| 7 | **Templates** | Class template `Repository<T>` (`Order`, `User`, `InventoryItem`) and function template `calculateTax<T>()` |
| 8 | **Friend Functions** | `auditOrder(const Order&)` and `auditUserAccount(const User&)` inspect private fields |
| 9 | **Exception Handling** | Custom `OrderSystemException` hierarchy (`InvalidAmountException`, `InsufficientStockException`, `DuplicateIdException`, `OrderNotFoundException`, `UnauthorizedActionException`, `FilePersistenceException`) caught with `try/catch` |
| 10 | **File Handling (CSV)** | `std::ifstream` / `std::ofstream` persistence for `data/orders.csv`, `data/inventory.csv`, and receipt export |
| + | **Function Overloading** | `applyDiscount(double percent)` vs `applyDiscount(double flatAmount, const std::string& promoCode)` |

---

## Build & Run

### Option A: One-Click Windows `g++` Build Script
```bat
build.bat
build\aitr_order_gui.exe
```

### Option B: CMake Build
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

---

## UI Highlights
- **AITR Glass/Navy Theme**: Deep Navy (`#0A1128`), Royal Blue (`#2695D1`), Sky Accent (`#7EAAFF`).
- **Branded Header**: Renders `assets/acropolis-logo.png` cleanly in a frosted badge alongside AITR CSIT metadata (student name/roll no. editable directly in the UI!) and a live `User*` switcher (`Customer` vs `Admin`).
- **KPI Metric Cards**: Total Orders, Total Revenue (GST), Live C++ Object Counter, and OOP Trace Events.
- **Orders & Inventory Console**: Create `StandardOrder` vs `ExpressOrder`, merge any 2 orders with `operator+`, apply overloaded discounts, trigger friend audits, run virtual dispatch tests, trigger exception lab tests, and delete orders.
- **Live C++ OOP Trace Panel**: Real-time color-coded log of `[CTOR]`, `[DTOR]`, `[VIRT]`, `[TMPL]`, `[OP+]`, `[FRND]`, `[EXCP]`, and `[FILE]` calls.

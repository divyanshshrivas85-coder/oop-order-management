#ifndef UI_MANAGER_HPP
#define UI_MANAGER_HPP

#include "Exceptions.hpp"
#include "Order.hpp"
#include "Repository.hpp"
#include "User.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>

#include <memory>
#include <string>
#include <vector>

namespace aitr {

// ============================================================================
// UIManager: Native Dear ImGui + GLFW + OpenGL + stb_image.h presentation layer
// Applies AITR Royal Blue (#2695D1), Deep Navy (#0A1128), Sky Accent (#7EAAFF)
// glass/navy theme and binds directly to the pure C++ OOP domain model.
// ============================================================================
class UIManager {
private:
    GLFWwindow* window_ = nullptr;

    // Texture for Acropolis Institute logo (loaded via stb_image.h)
    unsigned int logoTextureId_ = 0;
    int logoWidth_ = 0;
    int logoHeight_ = 0;
    bool logoLoaded_ = false;
    std::string logoPathUsed_;

    // Fonts
    ImFont* fontRegular_ = nullptr;
    ImFont* fontBold_ = nullptr;
    ImFont* fontTitle_ = nullptr;
    ImFont* fontMono_ = nullptr;
    ImFont* fontKpi_ = nullptr;

    // OOP Concept: Class Templates
    Repository<Order> orderRepo_;
    Repository<User> userRepo_;
    Repository<InventoryItem> inventoryRepo_;

    // OOP Concept: Runtime Polymorphism (Virtual Functions)
    std::shared_ptr<User> activeUser_;
    int activeUserIndex_ = 1; // Default to Admin so all buttons work immediately

    // Persistence paths
    std::string ordersCsvPath_;
    std::string inventoryCsvPath_;
    std::string receiptsLogPath_;
    bool autoSaveCsv_ = true;

    // Interactive UI state
    int nextOrderId_ = 1007;
    int activeWorkspaceTab_ = 0; // 0 = Orders, 1 = Inventory, 2 = Users & OOP Matrix
    int orderTypeFilter_ = 0;    // 0 = All, 1 = Standard, 2 = Express
    char searchBuf_[128] = "";
    std::vector<int> selectedForMerge_; // IDs selected via checkbox (up to 2)

    // Trace panel filters
    int traceFilter_ = 0; // 0=All, 1=CTOR, 2=DTOR, 3=VIRT, 4=TMPL, 5=OP+, 6=FRND, 7=EXCP, 8=FILE
    bool traceAutoScroll_ = true;
    int lastTraceCount_ = 0;

    // Modal state
    bool showCreateOrderModal_ = false;
    bool openCreateOrderPending_ = false;
    int newOrderType_ = 0; // 0 = StandardOrder, 1 = ExpressOrder
    int newOrderItemIdx_ = 0;
    int newOrderQty_ = 1;
    char newOrderCustomer_[96] = "Aryan Sharma";
    double newOrderExtraFee_ = 250.0;
    char newOrderPromoSlot_[64] = "Same-Day Air";
    bool newOrderCustomAmount_ = false;
    double newOrderCustomBase_ = 1500.0;

    bool showMergeModal_ = false;
    bool openMergePending_ = false;
    bool mergeRemoveOriginals_ = true;

    bool showExceptionLab_ = false;
    bool openExceptionLabPending_ = false;

    bool showDiscountModal_ = false;
    bool openDiscountPending_ = false;
    int discountTargetOrderId_ = -1;
    int discountMode_ = 0; // 0 = %, 1 = flat + promo
    double discountPercent_ = 10.0;
    double discountFlat_ = 200.0;
    char discountPromo_[48] = "AITR2026";

    bool showRestockModal_ = false;
    bool openRestockPending_ = false;
    int restockSkuId_ = -1;
    int restockQty_ = 10;

    // Toast notification banner
    std::string toastMessage_;
    int toastKind_ = 0; // 0 = info, 1 = success, 2 = warning, 3 = error
    double toastTimer_ = 0.0;

    // Editable student metadata for header
    char submittedBy_[128] = "[Your Name & Roll No.]";
    bool showStudentEdit_ = false;

    // Helpers
    void applyAitrTheme();
    void loadFonts();
    bool loadLogoTexture();
    void seedInitialData();
    void ensureDataDirectory();
    void showToast(const std::string& msg, int kind, double seconds = 4.5);
    void persistIfEnabled();

    // Actions exercising OOP concepts
    void createOrderFromModal();
    void mergeSelectedOrders();
    void deleteOrderById(int orderId);
    void runVirtualDispatchDemo();
    void exportReceiptsLog();
    void saveAllCsv();
    void reloadAllCsv();
    void triggerExceptionTest(int kind);

    // Rendering sections
    void renderAmbientBackground();
    void renderHeaderBar(float width);
    void renderKpiRow(float width);
    void renderMainWorkspace(float width, float height);
    void renderOrdersTab();
    void renderInventoryTab();
    void renderUsersAndMatrixTab();
    void renderTracePanel(float width, float height);
    void renderStatusToast(float windowW);
    void renderModals();

public:
    explicit UIManager(GLFWwindow* window);
    ~UIManager();

    bool initialize();
    void renderFrame(double deltaTime);
    void shutdown();

    // Non-copyable
    UIManager(const UIManager&) = delete;
    UIManager& operator=(const UIManager&) = delete;
};

} // namespace aitr

#endif // UI_MANAGER_HPP

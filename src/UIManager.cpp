#include "UIManager.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>

#if defined(_WIN32)
#include <direct.h>
#include <windows.h>
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#else
#include <sys/stat.h>
#endif

namespace aitr {

namespace {

// ============================================================================
// AITR Brand Palette (#2695D1 Royal Blue | #0A1128 Deep Navy | #7EAAFF Sky)
// ============================================================================
constexpr ImVec4 kDeepNavy      = ImVec4(0.039f, 0.067f, 0.157f, 1.00f); // #0A1128
constexpr ImVec4 kNavyElevated  = ImVec4(0.063f, 0.106f, 0.235f, 0.94f); // #101B3C
constexpr ImVec4 kCardBg        = ImVec4(0.071f, 0.118f, 0.255f, 0.90f); // Glass card
constexpr ImVec4 kCardBgHover   = ImVec4(0.094f, 0.157f, 0.325f, 0.95f);
constexpr ImVec4 kRoyalBlue     = ImVec4(0.149f, 0.584f, 0.820f, 1.00f); // #2695D1
constexpr ImVec4 kRoyalBlueDim  = ImVec4(0.149f, 0.584f, 0.820f, 0.22f);
constexpr ImVec4 kSkyAccent     = ImVec4(0.494f, 0.667f, 1.000f, 1.00f); // #7EAAFF
constexpr ImVec4 kSkyBorder     = ImVec4(0.494f, 0.667f, 1.000f, 0.24f);
constexpr ImVec4 kTextPrimary   = ImVec4(0.925f, 0.949f, 1.000f, 1.00f); // #ECF2FF
constexpr ImVec4 kTextMuted     = ImVec4(0.588f, 0.667f, 0.816f, 1.00f); // #96AAD0
constexpr ImVec4 kEmerald       = ImVec4(0.184f, 0.831f, 0.616f, 1.00f); // #2FD49D
constexpr ImVec4 kAmber         = ImVec4(0.961f, 0.718f, 0.298f, 1.00f); // #F5B74C
constexpr ImVec4 kCoral         = ImVec4(0.941f, 0.392f, 0.471f, 1.00f); // #F06478
constexpr ImVec4 kViolet        = ImVec4(0.655f, 0.545f, 0.980f, 1.00f); // #A78BFA

inline ImU32 toU32(const ImVec4& c, float alphaScale = 1.0f) {
    ImVec4 out = c;
    out.w *= alphaScale;
    return ImGui::ColorConvertFloat4ToU32(out);
}

std::string formatINR(double val) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << val;
    std::string raw = oss.str();
    std::size_t dot = raw.find('.');
    std::string intPart = (dot == std::string::npos) ? raw : raw.substr(0, dot);
    std::string fracPart = (dot == std::string::npos) ? "" : raw.substr(dot);

    // Indian numbering format (e.g., 1,23,456.78)
    bool neg = false;
    if (!intPart.empty() && intPart[0] == '-') {
        neg = true;
        intPart.erase(0, 1);
    }
    if (intPart.size() > 3) {
        std::string grouped = intPart.substr(intPart.size() - 3);
        int pos = static_cast<int>(intPart.size()) - 3;
        while (pos > 0) {
            int take = (pos >= 2) ? 2 : 1;
            grouped = intPart.substr(pos - take, take) + "," + grouped;
            pos -= take;
        }
        intPart = grouped;
    }
    return std::string(neg ? "-Rs. " : "Rs. ") + intPart + fracPart;
}

std::string toLowerCopy(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

bool fileExists(const std::string& path) {
    std::ifstream f(path.c_str(), std::ios::binary);
    return f.good();
}

std::string getExecutableDir() {
#if defined(_WIN32)
    char buf[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        std::string full(buf, len);
        std::size_t pos = full.find_last_of("\\/");
        if (pos != std::string::npos) return full.substr(0, pos);
    }
#endif
    return ".";
}

std::string resolveAssetPath(const std::string& relativePath) {
    if (fileExists(relativePath)) return relativePath;
    std::string exeDir = getExecutableDir();
    std::string cand1 = exeDir + "/" + relativePath;
    if (fileExists(cand1)) return cand1;
    std::string cand2 = exeDir + "/../" + relativePath;
    if (fileExists(cand2)) return cand2;
    return relativePath;
}

bool drawPillButton(const char* label, const ImVec4& accent, bool active, const ImVec2& size = ImVec2(0, 0)) {
    ImVec4 bg = active ? accent : ImVec4(accent.x, accent.y, accent.z, 0.16f);
    ImVec4 bgHov = active ? ImVec4(std::min(1.0f, accent.x + 0.08f), std::min(1.0f, accent.y + 0.08f),
                                   std::min(1.0f, accent.z + 0.08f), 1.0f)
                          : ImVec4(accent.x, accent.y, accent.z, 0.28f);
    ImVec4 bgAct = ImVec4(accent.x, accent.y, accent.z, 0.90f);
    ImVec4 txt = active ? ImVec4(0.03f, 0.05f, 0.11f, 1.0f) : ImVec4(0.92f, 0.95f, 1.0f, 1.0f);

    ImGui::PushStyleColor(ImGuiCol_Button, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bgHov);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, bgAct);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(accent.x, accent.y, accent.z, active ? 0.9f : 0.45f));
    ImGui::PushStyleColor(ImGuiCol_Text, txt);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(5);
    return clicked;
}

void drawBadge(const char* text, const ImVec4& color) {
    ImVec2 pad(8.0f, 3.0f);
    ImVec2 textSize = ImGui::CalcTextSize(text);
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 maxPos(pos.x + textSize.x + pad.x * 2.0f, pos.y + textSize.y + pad.y * 2.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(pos, maxPos, toU32(color, 0.18f), 6.0f);
    dl->AddRect(pos, maxPos, toU32(color, 0.55f), 6.0f, 0, 1.0f);
    dl->AddText(ImVec2(pos.x + pad.x, pos.y + pad.y), toU32(color, 1.0f), text);
    ImGui::Dummy(ImVec2(textSize.x + pad.x * 2.0f, textSize.y + pad.y * 2.0f));
}

ImVec4 traceCategoryColor(TraceCategory cat) {
    switch (cat) {
        case TraceCategory::CTOR:      return kEmerald;
        case TraceCategory::DTOR:      return kCoral;
        case TraceCategory::VIRT:      return kViolet;
        case TraceCategory::TMPL:      return kSkyAccent;
        case TraceCategory::OP_OVER:   return kAmber;
        case TraceCategory::FUNC_OVER: return ImVec4(0.38f, 0.85f, 0.96f, 1.0f);
        case TraceCategory::FRIEND:    return kRoyalBlue;
        case TraceCategory::EXCEPT:    return ImVec4(1.00f, 0.35f, 0.42f, 1.0f);
        case TraceCategory::FILE_IO:   return ImVec4(0.25f, 0.84f, 0.78f, 1.0f);
        case TraceCategory::INFO:      return kTextMuted;
    }
    return kTextMuted;
}

} // namespace

// ============================================================================
// UIManager Lifecycle
// ============================================================================
UIManager::UIManager(GLFWwindow* window)
    : window_(window),
      orderRepo_("Order"),
      userRepo_("User"),
      inventoryRepo_("InventoryItem") {
    ordersCsvPath_ = "data/orders.csv";
    inventoryCsvPath_ = "data/inventory.csv";
    receiptsLogPath_ = "data/orders_receipts_log.txt";
}

UIManager::~UIManager() {
    shutdown();
}

bool UIManager::initialize() {
    ensureDataDirectory();
    loadFonts();
    applyAitrTheme();
    loadLogoTexture();
    seedInitialData();

    TraceLogger::instance().log(
        TraceCategory::INFO,
        "AITR Smart Order Management GUI initialized (100% Pure C++ + OpenGL3)"
    );
    return true;
}

void UIManager::shutdown() {
    if (logoTextureId_ != 0) {
        glDeleteTextures(1, &logoTextureId_);
        logoTextureId_ = 0;
        logoLoaded_ = false;
    }
}

void UIManager::ensureDataDirectory() {
#if defined(_WIN32)
    _mkdir("data");
#else
    mkdir("data", 0755);
#endif
}

void UIManager::loadFonts() {
    ImGuiIO& io = ImGui::GetIO();
    const char* uiFontCandidates[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };
    const char* boldFontCandidates[] = {
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/calibrib.ttf",
        "C:/Windows/Fonts/arialbd.ttf"
    };
    const char* monoFontCandidates[] = {
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/cour.ttf"
    };

    std::string regPath, boldPath, monoPath;
    for (const char* p : uiFontCandidates) {
        if (fileExists(p)) { regPath = p; break; }
    }
    for (const char* p : boldFontCandidates) {
        if (fileExists(p)) { boldPath = p; break; }
    }
    for (const char* p : monoFontCandidates) {
        if (fileExists(p)) { monoPath = p; break; }
    }

    if (!regPath.empty()) {
        fontRegular_ = io.Fonts->AddFontFromFileTTF(regPath.c_str(), 15.5f);
    }
    if (!boldPath.empty()) {
        fontBold_ = io.Fonts->AddFontFromFileTTF(boldPath.c_str(), 16.0f);
        fontTitle_ = io.Fonts->AddFontFromFileTTF(boldPath.c_str(), 20.5f);
        fontKpi_ = io.Fonts->AddFontFromFileTTF(boldPath.c_str(), 26.0f);
    }
    if (!monoPath.empty()) {
        fontMono_ = io.Fonts->AddFontFromFileTTF(monoPath.c_str(), 12.8f);
    }

    if (!fontRegular_) fontRegular_ = io.Fonts->AddFontDefault();
    if (!fontBold_) fontBold_ = fontRegular_;
    if (!fontTitle_) fontTitle_ = fontBold_;
    if (!fontKpi_) fontKpi_ = fontBold_;
    if (!fontMono_) fontMono_ = fontRegular_;
}

void UIManager::applyAitrTheme() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding    = 14.0f;
    s.ChildRounding     = 12.0f;
    s.FrameRounding     = 8.0f;
    s.PopupRounding     = 12.0f;
    s.ScrollbarRounding = 9.0f;
    s.GrabRounding      = 8.0f;
    s.TabRounding       = 8.0f;

    s.WindowPadding     = ImVec2(16.0f, 16.0f);
    s.FramePadding      = ImVec2(11.0f, 7.0f);
    s.ItemSpacing       = ImVec2(9.0f, 8.0f);
    s.ItemInnerSpacing  = ImVec2(6.0f, 5.0f);
    s.ScrollbarSize     = 10.0f;
    s.WindowBorderSize  = 1.0f;
    s.ChildBorderSize   = 1.0f;
    s.PopupBorderSize   = 1.0f;
    s.FrameBorderSize   = 0.0f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]                 = kTextPrimary;
    c[ImGuiCol_TextDisabled]         = kTextMuted;
    c[ImGuiCol_WindowBg]             = kDeepNavy;
    c[ImGuiCol_ChildBg]              = kCardBg;
    c[ImGuiCol_PopupBg]              = ImVec4(0.055f, 0.094f, 0.212f, 0.98f);
    c[ImGuiCol_Border]               = kSkyBorder;
    c[ImGuiCol_BorderShadow]         = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    c[ImGuiCol_FrameBg]              = ImVec4(0.047f, 0.082f, 0.192f, 0.92f);
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.082f, 0.137f, 0.294f, 0.95f);
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.106f, 0.184f, 0.376f, 1.00f);
    c[ImGuiCol_TitleBg]              = kNavyElevated;
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.086f, 0.165f, 0.341f, 1.00f);
    c[ImGuiCol_MenuBarBg]            = kNavyElevated;
    c[ImGuiCol_ScrollbarBg]          = ImVec4(0.039f, 0.067f, 0.157f, 0.50f);
    c[ImGuiCol_ScrollbarGrab]        = ImVec4(0.149f, 0.584f, 0.820f, 0.45f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.494f, 0.667f, 1.000f, 0.65f);
    c[ImGuiCol_ScrollbarGrabActive]  = kRoyalBlue;
    c[ImGuiCol_CheckMark]            = kSkyAccent;
    c[ImGuiCol_SliderGrab]           = kRoyalBlue;
    c[ImGuiCol_SliderGrabActive]     = kSkyAccent;
    c[ImGuiCol_Button]               = kRoyalBlue;
    c[ImGuiCol_ButtonHovered]        = ImVec4(0.220f, 0.660f, 0.900f, 1.00f);
    c[ImGuiCol_ButtonActive]         = ImVec4(0.118f, 0.478f, 0.690f, 1.00f);
    c[ImGuiCol_Header]               = ImVec4(0.149f, 0.584f, 0.820f, 0.28f);
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.149f, 0.584f, 0.820f, 0.45f);
    c[ImGuiCol_HeaderActive]         = ImVec4(0.149f, 0.584f, 0.820f, 0.62f);
    c[ImGuiCol_Separator]            = ImVec4(0.494f, 0.667f, 1.000f, 0.20f);
    c[ImGuiCol_TableHeaderBg]        = ImVec4(0.055f, 0.102f, 0.235f, 0.98f);
    c[ImGuiCol_TableBorderStrong]    = ImVec4(0.494f, 0.667f, 1.000f, 0.26f);
    c[ImGuiCol_TableBorderLight]     = ImVec4(0.494f, 0.667f, 1.000f, 0.11f);
    c[ImGuiCol_TableRowBg]           = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    c[ImGuiCol_TableRowBgAlt]        = ImVec4(0.494f, 0.667f, 1.000f, 0.035f);
    c[ImGuiCol_ModalWindowDimBg]     = ImVec4(0.02f, 0.035f, 0.085f, 0.72f);
}

bool UIManager::loadLogoTexture() {
    logoPathUsed_ = resolveAssetPath("assets/acropolis-logo.png");
    int w = 0, h = 0, channels = 0;
    stbi_set_flip_vertically_on_load(0);
    unsigned char* pixels = stbi_load(logoPathUsed_.c_str(), &w, &h, &channels, 4);
    if (!pixels) {
        TraceLogger::instance().log(
            TraceCategory::EXCEPT,
            "Logo PNG not found at " + logoPathUsed_ + " (using vector fallback emblem)"
        );
        logoLoaded_ = false;
        return false;
    }

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pixels);
    logoTextureId_ = static_cast<unsigned int>(tex);
    logoWidth_ = w;
    logoHeight_ = h;
    logoLoaded_ = true;

    TraceLogger::instance().log(
        TraceCategory::FILE_IO,
        "Loaded Acropolis logo via stb_image.h (" + std::to_string(w) + "x" + std::to_string(h) + " RGBA)"
    );
    return true;
}

void UIManager::seedInitialData() {
    // 1. Seed Users (demonstrates User -> Customer / Admin inheritance)
    userRepo_.add(std::make_shared<Customer>(
        201, "Aryan Sharma", "aryan.csit@acropolis.in", "CSIT", "Gold", 420));
    userRepo_.add(std::make_shared<Admin>(
        101, "Prof. Priya Verma", "priya.hod@acropolis.in", "CSIT", 5, "OOPM Lab Admin"));
    userRepo_.add(std::make_shared<Customer>(
        202, "Riya Patidar", "riya.csit@acropolis.in", "CSIT", "Platinum", 890));
    activeUser_ = userRepo_.getAll()[1]; // Start signed in as Admin
    activeUserIndex_ = 1;

    // 2. Try loading Inventory from CSV; otherwise seed rich CSIT campus hardware store data
    bool loadedInv = false;
    if (fileExists(inventoryCsvPath_)) {
        try {
            inventoryRepo_.loadFromCsv(inventoryCsvPath_,
                [](const std::vector<std::string>& cols) -> std::shared_ptr<InventoryItem> {
                    if (cols.size() < 5) return nullptr;
                    return std::make_shared<InventoryItem>(
                        std::stoi(cols[0]), cols[1], cols[2], std::stod(cols[3]), std::stoi(cols[4])
                    );
                });
            loadedInv = (inventoryRepo_.count() > 0);
        } catch (const std::exception& e) {
            TraceLogger::instance().log(TraceCategory::EXCEPT, std::string("CSV inventory load fallback: ") + e.what());
        }
    }

    if (!loadedInv) {
        inventoryRepo_.add(std::make_shared<InventoryItem>(501, "Arduino Uno R4 Kit",       "IoT Lab",      1850.0, 24));
        inventoryRepo_.add(std::make_shared<InventoryItem>(502, "Raspberry Pi 5 (8GB)",     "Embedded",     6950.0, 12));
        inventoryRepo_.add(std::make_shared<InventoryItem>(503, "ESP32 DevKit v1 (Pair)",   "IoT Lab",       920.0, 38));
        inventoryRepo_.add(std::make_shared<InventoryItem>(504, "Mechanical Keyboard RGB",  "Peripherals",  3200.0, 15));
        inventoryRepo_.add(std::make_shared<InventoryItem>(505, "27\" QHD Coding Monitor",  "Displays",    18400.0,  6));
        inventoryRepo_.add(std::make_shared<InventoryItem>(506, "C++ Primer (5th Ed.)",     "Books",        1250.0, 30));
        inventoryRepo_.add(std::make_shared<InventoryItem>(507, "USB-C Logic Analyzer",     "Hardware",     2450.0,  9));
    }

    // 3. Try loading Orders from CSV; otherwise seed polymorphic StandardOrder & ExpressOrder objects
    bool loadedOrders = false;
    if (fileExists(ordersCsvPath_)) {
        try {
            inventoryRepo_.count();
            orderRepo_.loadFromCsv(ordersCsvPath_,
                [](const std::vector<std::string>& cols) -> std::shared_ptr<Order> {
                    if (cols.size() < 11) return nullptr;
                    int id = std::stoi(cols[0]);
                    const std::string& type = cols[1];
                    const std::string& customer = cols[2];
                    const std::string& item = cols[3];
                    int qty = std::stoi(cols[4]);
                    double base = std::stod(cols[5]);
                    double disc = std::stod(cols[6]);
                    const std::string& promo = cols[7];
                    double fee = std::stod(cols[8]);
                    const std::string& status = cols[9];
                    const std::string& date = cols[10];

                    std::shared_ptr<Order> o;
                    if (type == "Express") {
                        o = std::make_shared<ExpressOrder>(id, customer, item, qty, base, fee, "Same-Day Air", status, date);
                    } else {
                        o = std::make_shared<StandardOrder>(id, customer, item, qty, base, fee, status, date);
                    }
                    if (disc > 0.0 || (!promo.empty() && promo != "None")) {
                        o->setDiscountRaw(disc, promo);
                    }
                    return o;
                });
            loadedOrders = (orderRepo_.count() > 0);
        } catch (const std::exception& e) {
            TraceLogger::instance().log(TraceCategory::EXCEPT, std::string("CSV orders load fallback: ") + e.what());
        }
    }

    if (!loadedOrders) {
        auto o1 = std::make_shared<StandardOrder>(1001, "Aryan Sharma",  "Arduino Uno R4 Kit",      2, 3700.0,  60.0, "Confirmed",         "2026-12-17");
        auto o2 = std::make_shared<ExpressOrder> (1002, "Riya Patidar",  "Raspberry Pi 5 (8GB)",    1, 6950.0, 250.0, "Same-Day Air",      "Priority Dispatch", "2026-12-18");
        auto o3 = std::make_shared<StandardOrder>(1003, "Kabir Mehta",   "C++ Primer (5th Ed.)",    3, 3750.0,  60.0, "Confirmed",         "2026-12-18");
        auto o4 = std::make_shared<ExpressOrder> (1004, "Ananya Joshi",  "27\" QHD Coding Monitor", 1,18400.0, 350.0, "Next-Day Courier",  "Priority Dispatch", "2026-12-19");
        auto o5 = std::make_shared<StandardOrder>(1005, "Devansh Dubey", "ESP32 DevKit v1 (Pair)",  4, 3680.0,  60.0, "Packed",            "2026-12-19");
        auto o6 = std::make_shared<ExpressOrder> (1006, "Sneha Chouhan", "Mechanical Keyboard RGB", 1, 3200.0, 220.0, "Campus Express",    "Out for Delivery",  "2026-12-19");

        o1->applyDiscount(10.0);               // Function overload #1 (percent)
        o2->applyDiscount(500.0, "AITR500");   // Function overload #2 (flat + promo)

        orderRepo_.add(o1);
        orderRepo_.add(o2);
        orderRepo_.add(o3);
        orderRepo_.add(o4);
        orderRepo_.add(o5);
        orderRepo_.add(o6);

        saveAllCsv();
    }

    int maxId = 1000;
    for (const auto& o : orderRepo_.getAll()) {
        if (o && o->getId() > maxId) maxId = o->getId();
    }
    nextOrderId_ = maxId + 1;
    Order::setNextIdHint(nextOrderId_);

    // Trigger one initial friend audit & virtual dispatch so OOP matrix starts alive
    if (!orderRepo_.getAll().empty()) {
        auditOrder(*orderRepo_.getAll().front());
        double sample = orderRepo_.getAll().front()->calculateFinalBill();
        (void)sample;
        TraceLogger::instance().log(
            TraceCategory::VIRT,
            "Startup vtable check -> " + orderRepo_.getAll().front()->getDispatchNote()
        );
    }
}

void UIManager::showToast(const std::string& msg, int kind, double seconds) {
    toastMessage_ = msg;
    toastKind_ = kind;
    toastTimer_ = seconds;
}

void UIManager::persistIfEnabled() {
    if (!autoSaveCsv_) return;
    try {
        saveAllCsv();
    } catch (const std::exception& e) {
        showToast(std::string("Auto-save failed: ") + e.what(), 3);
    }
}

// ============================================================================
// Core Domain Actions (invoked by GUI buttons)
// ============================================================================
void UIManager::createOrderFromModal() {
    try {
        const auto& inv = inventoryRepo_.getAll();
        if (inv.empty()) {
            throw OrderSystemException("ERR_NO_INVENTORY", "No inventory items available.");
        }
        int safeIdx = std::max(0, std::min(newOrderItemIdx_, static_cast<int>(inv.size()) - 1));
        auto item = inv[static_cast<std::size_t>(safeIdx)];

        double baseAmt = newOrderCustomAmount_
            ? newOrderCustomBase_
            : (item->getUnitPrice() * static_cast<double>(newOrderQty_));

        if (baseAmt < 0.0) {
            throw InvalidAmountException("Order base amount cannot be negative!");
        }
        if (!newOrderCustomAmount_) {
            item->reserveStock(newOrderQty_);
        }

        int id = nextOrderId_++;
        Order::setNextIdHint(nextOrderId_);
        std::string customer(newOrderCustomer_);
        std::shared_ptr<Order> created;

        if (newOrderType_ == 0) {
            created = std::make_shared<StandardOrder>(
                id, customer, item->getName(), newOrderQty_, baseAmt, newOrderExtraFee_
            );
        } else {
            created = std::make_shared<ExpressOrder>(
                id, customer, item->getName(), newOrderQty_, baseAmt, newOrderExtraFee_, newOrderPromoSlot_
            );
        }

        orderRepo_.add(created);
        TraceLogger::instance().log(
            TraceCategory::VIRT,
            "vtable dispatch -> " + created->getDispatchNote() + " = " + formatINR(created->calculateFinalBill())
        );

        persistIfEnabled();
        showToast("Created " + created->getOrderType() + "Order #" + std::to_string(id) +
                  " (" + formatINR(created->calculateFinalBill()) + ")", 1);
        showCreateOrderModal_ = false;
        ImGui::CloseCurrentPopup();
    } catch (const OrderSystemException& e) {
        TraceLogger::instance().log(TraceCategory::EXCEPT, "[" + e.getCode() + "] " + e.what());
        showToast(e.getCode() + ": " + e.what(), 3, 5.5);
    } catch (const std::exception& e) {
        TraceLogger::instance().log(TraceCategory::EXCEPT, std::string("[STD_EXCEPT] ") + e.what());
        showToast(std::string("Exception: ") + e.what(), 3, 5.5);
    }
}

// OOP Concept: Operator Overloading
void UIManager::mergeSelectedOrders() {
    try {
        if (selectedForMerge_.size() != 2) {
            throw OrderSystemException("ERR_MERGE_SELECT", "Select exactly 2 orders to merge using operator+!");
        }
        auto a = orderRepo_.findById(selectedForMerge_[0]);
        auto b = orderRepo_.findById(selectedForMerge_[1]);

        // Invokes overloaded Order::operator+(const Order& other)
        std::shared_ptr<Order> merged = (*a) + (*b);
        if (merged->getId() >= nextOrderId_) {
            nextOrderId_ = merged->getId() + 1;
        }
        orderRepo_.add(merged);

        if (mergeRemoveOriginals_) {
            int idA = a->getId();
            int idB = b->getId();
            a.reset();
            b.reset();
            orderRepo_.removeById(idA);
            orderRepo_.removeById(idB);
        }
        selectedForMerge_.clear();
        persistIfEnabled();

        showToast("Merged via operator+ => " + merged->getOrderType() + "Order #" +
                  std::to_string(merged->getId()) + " (" + formatINR(merged->calculateFinalBill()) + ")", 1, 5.0);
        showMergeModal_ = false;
        ImGui::CloseCurrentPopup();
    } catch (const OrderSystemException& e) {
        TraceLogger::instance().log(TraceCategory::EXCEPT, "[" + e.getCode() + "] " + e.what());
        showToast(e.getCode() + ": " + e.what(), 3, 5.5);
    }
}

void UIManager::deleteOrderById(int orderId) {
    try {
        if (activeUser_ && !activeUser_->canDeleteOrders()) {
            throw UnauthorizedActionException(
                "Current polymorphic User (" + activeUser_->getRole() + ": " +
                activeUser_->getName() + ") lacks delete privilege! Switch to Admin in header."
            );
        }
        orderRepo_.removeById(orderId);
        selectedForMerge_.erase(
            std::remove(selectedForMerge_.begin(), selectedForMerge_.end(), orderId),
            selectedForMerge_.end()
        );
        persistIfEnabled();
        showToast("Deleted Order #" + std::to_string(orderId) + " (~dtor invoked)", 2);
    } catch (const OrderSystemException& e) {
        TraceLogger::instance().log(TraceCategory::EXCEPT, "[" + e.getCode() + "] " + e.what());
        showToast(e.getCode() + ": " + e.what(), 3, 5.5);
    }
}

// OOP Concept: Runtime Polymorphism (Virtual Functions)
void UIManager::runVirtualDispatchDemo() {
    if (orderRepo_.count() == 0) {
        showToast("No orders available for virtual dispatch test.", 2);
        return;
    }
    int count = 0;
    for (const auto& ptr : orderRepo_.getAll()) {
        // Runtime polymorphism via base class pointer (Order*)
        Order* basePtr = ptr.get();
        double finalBill = basePtr->calculateFinalBill();
        TraceLogger::instance().log(
            TraceCategory::VIRT,
            "Order* #" + std::to_string(basePtr->getId()) + " -> " +
            basePtr->getOrderType() + "Order::calculateFinalBill() = " + formatINR(finalBill)
        );
        ++count;
    }
    if (activeUser_) {
        TraceLogger::instance().log(
            TraceCategory::VIRT,
            "User* -> " + activeUser_->getRole() + "::getPrivilegeSummary() [" +
            activeUser_->getName() + "]"
        );
    }
    showToast("Dispatched " + std::to_string(count) + " virtual Order* calls (see Trace Panel).", 0);
}

// OOP Concept: File Handling
void UIManager::exportReceiptsLog() {
    try {
        std::ofstream out(receiptsLogPath_.c_str(), std::ios::out | std::ios::trunc);
        if (!out.is_open()) {
            throw FilePersistenceException("Cannot open receipts log file: " + receiptsLogPath_);
        }
        out << "=== AITR Indore - CSIT OOPM Mini Project Receipts ===\n";
        out << "Submitted By: " << submittedBy_ << "\n\n";
        for (const auto& o : orderRepo_.getAll()) {
            out << *o << "\n"; // friend operator<<
        }
        out.close();
        TraceLogger::instance().log(TraceCategory::FILE_IO, "Exported formatted receipts via operator<< -> " + receiptsLogPath_);
        showToast("Exported receipts to " + receiptsLogPath_, 1);
    } catch (const OrderSystemException& e) {
        TraceLogger::instance().log(TraceCategory::EXCEPT, "[" + e.getCode() + "] " + e.what());
        showToast(e.what(), 3);
    }
}

// OOP Concept: File Handling
void UIManager::saveAllCsv() {
    ensureDataDirectory();
    orderRepo_.saveToCsv(ordersCsvPath_, Order::csvHeader(),
                         [](const Order& o) { return o.toCsvRow(); });
    inventoryRepo_.saveToCsv(inventoryCsvPath_, InventoryItem::csvHeader(),
                             [](const InventoryItem& i) { return i.toCsvRow(); });
}

// OOP Concept: File Handling
void UIManager::reloadAllCsv() {
    try {
        orderRepo_.loadFromCsv(ordersCsvPath_,
            [](const std::vector<std::string>& cols) -> std::shared_ptr<Order> {
                if (cols.size() < 11) return nullptr;
                int id = std::stoi(cols[0]);
                std::shared_ptr<Order> o;
                if (cols[1] == "Express") {
                    o = std::make_shared<ExpressOrder>(
                        id, cols[2], cols[3], std::stoi(cols[4]),
                        std::stod(cols[5]), std::stod(cols[8]),
                        "Same-Day Air", cols[9], cols[10]
                    );
                } else {
                    o = std::make_shared<StandardOrder>(
                        id, cols[2], cols[3], std::stoi(cols[4]),
                        std::stod(cols[5]), std::stod(cols[8]),
                        cols[9], cols[10]
                    );
                }
                double disc = std::stod(cols[6]);
                if (disc > 0.0 || (!cols[7].empty() && cols[7] != "None")) {
                    o->setDiscountRaw(disc, cols[7]);
                }
                return o;
            });
        inventoryRepo_.loadFromCsv(inventoryCsvPath_,
            [](const std::vector<std::string>& cols) -> std::shared_ptr<InventoryItem> {
                if (cols.size() < 5) return nullptr;
                return std::make_shared<InventoryItem>(
                    std::stoi(cols[0]), cols[1], cols[2], std::stod(cols[3]), std::stoi(cols[4])
                );
            });
        selectedForMerge_.clear();
        showToast("Reloaded orders.csv & inventory.csv from disk!", 1);
    } catch (const std::exception& e) {
        TraceLogger::instance().log(TraceCategory::EXCEPT, std::string("CSV reload error: ") + e.what());
        showToast(std::string("Reload failed: ") + e.what(), 3);
    }
}

// OOP Concept: Exception Handling
void UIManager::triggerExceptionTest(int kind) {
    try {
        switch (kind) {
            case 0: {
                StandardOrder bad(9999, "TestUser", "Invalid Item", 1, -500.0);
                (void)bad;
                break;
            }
            case 1: {
                if (!inventoryRepo_.getAll().empty()) {
                    InventoryItem copy = *inventoryRepo_.getAll().front();
                    copy.reserveStock(9999);
                } else {
                    throw InsufficientStockException("Requested 9999 units, 0 in stock.");
                }
                break;
            }
            case 2: {
                if (!orderRepo_.getAll().empty()) {
                    int existingId = orderRepo_.getAll().front()->getId();
                    auto dup = std::make_shared<StandardOrder>(existingId, "DupUser", "Clone", 1, 500.0);
                    orderRepo_.add(dup);
                } else {
                    throw DuplicateIdException("Duplicate Order ID #1001 detected!");
                }
                break;
            }
            case 3: {
                orderRepo_.findById(404404);
                break;
            }
            case 4: {
                throw UnauthorizedActionException("Customer role attempted Admin-only order deletion!");
            }
            case 5: {
                orderRepo_.saveToCsv("Z:/non_existent_drive/aitr_orders.csv", Order::csvHeader(),
                                     [](const Order& o) { return o.toCsvRow(); });
                break;
            }
            default:
                break;
        }
    } catch (const OrderSystemException& e) {
        TraceLogger::instance().log(TraceCategory::EXCEPT, "CAUGHT [" + e.getCode() + "] " + e.what());
        showToast("Caught " + e.getCode() + ": " + e.what(), 3, 5.5);
    } catch (const std::exception& e) {
        TraceLogger::instance().log(TraceCategory::EXCEPT, std::string("CAUGHT std::exception: ") + e.what());
        showToast(std::string("Caught std::exception: ") + e.what(), 3, 5.5);
    }
}

// ============================================================================
// Frame Rendering
// ============================================================================
void UIManager::renderAmbientBackground() {
    ImDrawList* bg = ImGui::GetBackgroundDrawList();
    ImVec2 sz = ImGui::GetIO().DisplaySize;

    // Subtle deep-navy gradient base
    bg->AddRectFilledMultiColor(
        ImVec2(0, 0), sz,
        IM_COL32(8, 15, 38, 255),
        IM_COL32(12, 24, 54, 255),
        IM_COL32(9, 17, 40, 255),
        IM_COL32(6, 12, 30, 255)
    );

    // Soft radial ambient brand glow circles (Royal Blue #2695D1 & Sky Accent #7EAAFF)
    auto drawGlow = [&](ImVec2 center, float radius, ImU32 colorCore) {
        for (int i = 5; i >= 1; --i) {
            float t = static_cast<float>(i) / 5.0f;
            int alpha = static_cast<int>((1.0f - t * 0.72f) * 20.0f);
            ImU32 col = (colorCore & 0x00FFFFFF) | (static_cast<ImU32>(alpha) << 24);
            bg->AddCircleFilled(center, radius * t, col, 48);
        }
    };
    drawGlow(ImVec2(sz.x * 0.12f, sz.y * 0.08f), 360.0f, IM_COL32(38, 149, 209, 255));
    drawGlow(ImVec2(sz.x * 0.88f, sz.y * 0.16f), 310.0f, IM_COL32(126, 170, 255, 255));
    drawGlow(ImVec2(sz.x * 0.50f, sz.y * 0.95f), 420.0f, IM_COL32(38, 149, 209, 255));
}

void UIManager::renderFrame(double deltaTime) {
    if (toastTimer_ > 0.0) {
        toastTimer_ -= deltaTime;
        if (toastTimer_ < 0.0) toastTimer_ = 0.0;
    }

    renderAmbientBackground();

    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);

    ImGuiWindowFlags rootFlags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
        ImGuiWindowFlags_NoBackground;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f, 14.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("AITR_RootCanvas", nullptr, rootFlags);

    float availW = ImGui::GetContentRegionAvail().x;
    renderHeaderBar(availW);
    ImGui::Dummy(ImVec2(0.0f, 4.0f));

    renderKpiRow(availW);
    ImGui::Dummy(ImVec2(0.0f, 6.0f));

    float bodyH = ImGui::GetContentRegionAvail().y;
    float gap = 14.0f;
    float traceW = std::max(330.0f, std::min(430.0f, availW * 0.31f));
    float mainW = availW - traceW - gap;

    renderMainWorkspace(mainW, bodyH);
    ImGui::SameLine(0.0f, gap);
    renderTracePanel(traceW, bodyH);

    ImGui::End();
    ImGui::PopStyleVar(2);

    renderModals();
    renderStatusToast(io.DisplaySize.x);
}

void UIManager::renderHeaderBar(float width) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.063f, 0.106f, 0.235f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.149f, 0.584f, 0.820f, 0.42f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 14.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 12.0f));

    ImGui::BeginChild("HeaderBar", ImVec2(width, 82.0f), true, ImGuiWindowFlags_NoScrollbar);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();
    // Top Royal Blue -> Sky Accent brand ribbon along header card
    dl->AddRectFilledMultiColor(
        ImVec2(wp.x + 12.0f, wp.y), ImVec2(wp.x + width - 12.0f, wp.y + 3.0f),
        toU32(kRoyalBlue), toU32(kSkyAccent), toU32(kSkyAccent), toU32(kRoyalBlue)
    );

    // Logo in frosted rounded pill badge for maximum contrast against #0A1128
    ImVec2 logoBoxSize(64.0f, 56.0f);
    ImVec2 logoPos = ImGui::GetCursorScreenPos();
    dl->AddRectFilled(logoPos, ImVec2(logoPos.x + logoBoxSize.x, logoPos.y + logoBoxSize.y),
                      IM_COL32(246, 249, 255, 250), 10.0f);
    dl->AddRect(logoPos, ImVec2(logoPos.x + logoBoxSize.x, logoPos.y + logoBoxSize.y),
                toU32(kSkyAccent, 0.65f), 10.0f, 0, 1.5f);

    if (logoLoaded_ && logoTextureId_ != 0 && logoWidth_ > 0 && logoHeight_ > 0) {
        float pad = 5.0f;
        float maxW = logoBoxSize.x - pad * 2.0f;
        float maxH = logoBoxSize.y - pad * 2.0f;
        float aspect = static_cast<float>(logoWidth_) / static_cast<float>(logoHeight_);
        float drawW = maxW;
        float drawH = drawW / aspect;
        if (drawH > maxH) {
            drawH = maxH;
            drawW = drawH * aspect;
        }
        float offX = (logoBoxSize.x - drawW) * 0.5f;
        float offY = (logoBoxSize.y - drawH) * 0.5f;
        ImGui::SetCursorScreenPos(ImVec2(logoPos.x + offX, logoPos.y + offY));
        ImGui::Image(static_cast<ImTextureID>(static_cast<intptr_t>(logoTextureId_)), ImVec2(drawW, drawH));
    } else {
        dl->AddText(ImVec2(logoPos.x + 12.0f, logoPos.y + 20.0f), toU32(kDeepNavy), "AITR");
    }

    ImGui::SetCursorScreenPos(ImVec2(logoPos.x + logoBoxSize.x + 14.0f, logoPos.y + 4.0f));
    ImGui::BeginGroup();
    ImGui::PushFont(fontTitle_);
    ImGui::TextColored(kTextPrimary, "Acropolis Institute of Technology & Research, Indore");
    ImGui::PopFont();
    ImGui::SameLine(0.0f, 8.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, kSkyAccent);
    ImGui::Text("|  Dept. of CSIT");
    ImGui::PopStyleColor();

    ImGui::PushFont(fontRegular_);
    ImGui::TextColored(kTextMuted, "OOPM Mini Project (100%% C++)  |  Submitted By: ");
    ImGui::SameLine(0.0f, 0.0f);
    if (!showStudentEdit_) {
        ImGui::TextColored(kSkyAccent, "%s", submittedBy_);
        ImGui::SameLine(0.0f, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.149f, 0.584f, 0.820f, 0.16f));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 2.0f));
        if (ImGui::SmallButton("Edit")) showStudentEdit_ = true;
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
    } else {
        ImGui::SetNextItemWidth(200.0f);
        ImGui::InputText("##submittedBy", submittedBy_, sizeof(submittedBy_));
        ImGui::SameLine(0.0f, 6.0f);
        if (ImGui::SmallButton("Done")) showStudentEdit_ = false;
    }
    ImGui::PopFont();
    ImGui::EndGroup();

    // Right side controls: Active User polymorphic switcher + CSV actions
    float rightZoneW = 408.0f;
    float rightStart = width - rightZoneW - 14.0f;
    if (rightStart > 630.0f) {
        ImGui::SetCursorPos(ImVec2(rightStart, 24.0f));
        ImGui::BeginGroup();

        ImGui::AlignTextToFramePadding();
        ImGui::PushStyleColor(ImGuiCol_Text, kTextMuted);
        ImGui::Text("User*:");
        ImGui::PopStyleColor();
        ImGui::SameLine(0.0f, 6.0f);
        ImGui::SetNextItemWidth(178.0f);
        std::string preview = activeUser_
            ? (activeUser_->getRole() + ": " + activeUser_->getName())
            : "None";
        if (ImGui::BeginCombo("##activeUser", preview.c_str())) {
            const auto& users = userRepo_.getAll();
            for (std::size_t i = 0; i < users.size(); ++i) {
                bool sel = (static_cast<int>(i) == activeUserIndex_);
                std::string label = "[" + users[i]->getRole() + "] " + users[i]->getName();
                if (ImGui::Selectable(label.c_str(), sel)) {
                    activeUserIndex_ = static_cast<int>(i);
                    activeUser_ = users[i];
                    TraceLogger::instance().log(
                        TraceCategory::VIRT,
                        "Switched User* -> " + activeUser_->getRole() + "::getPrivilegeSummary() (" +
                        activeUser_->getName() + ")"
                    );
                    showToast("Active User*: " + activeUser_->getRole() + " - " + activeUser_->getName(), 0);
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine(0.0f, 8.0f);
        if (drawPillButton("Save CSV", kRoyalBlue, false, ImVec2(82.0f, 0.0f))) {
            try {
                saveAllCsv();
                showToast("Saved orders.csv & inventory.csv!", 1);
            } catch (const std::exception& e) {
                showToast(e.what(), 3);
            }
        }
        ImGui::SameLine(0.0f, 6.0f);
        if (drawPillButton("Reload", kSkyAccent, false, ImVec2(68.0f, 0.0f))) {
            reloadAllCsv();
        }
        ImGui::EndGroup();
    }

    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

void UIManager::renderKpiRow(float width) {
    // Compute live KPI metrics directly from Repository<Order> via virtual dispatch
    int totalOrders = static_cast<int>(orderRepo_.count());
    int stdCount = 0;
    int expCount = 0;
    double totalRevenue = 0.0;
    double totalDiscount = 0.0;

    for (const auto& o : orderRepo_.getAll()) {
        if (!o) continue;
        if (o->getOrderType() == "Express") ++expCount;
        else ++stdCount;
        totalRevenue += o->calculateFinalBill();
        totalDiscount += o->getDiscountApplied();
    }

    int liveObjects = Order::getLiveCount() + User::getLiveCount();
    int totalEvents = TraceLogger::instance().getTotalEvents();
    int totalStockUnits = 0;
    for (const auto& item : inventoryRepo_.getAll()) {
        totalStockUnits += item->getStockQty();
    }

    float gap = 14.0f;
    float cardW = (width - gap * 3.0f) * 0.25f;
    float cardH = 104.0f;

    auto drawKpiCard = [&](const char* id,
                           const char* title,
                           const std::string& value,
                           const std::string& subtitle,
                           const ImVec4& accent,
                           const char* badgeText) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, kCardBg);
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(accent.x, accent.y, accent.z, 0.34f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 13.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 13.0f));

        ImGui::BeginChild(id, ImVec2(cardW, cardH), true, ImGuiWindowFlags_NoScrollbar);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 wp = ImGui::GetWindowPos();

        // Top glowing accent bar
        dl->AddRectFilled(
            ImVec2(wp.x + 14.0f, wp.y),
            ImVec2(wp.x + cardW * 0.48f, wp.y + 3.0f),
            toU32(accent, 0.95f), 2.0f
        );
        // Subtle corner accent orb
        dl->AddCircleFilled(
            ImVec2(wp.x + cardW - 22.0f, wp.y + cardH - 18.0f),
            34.0f, toU32(accent, 0.08f), 28
        );

        ImGui::TextColored(kTextMuted, "%s", title);
        ImGui::SameLine();
        float badgeW = ImGui::CalcTextSize(badgeText).x + 16.0f;
        ImGui::SetCursorPosX(cardW - badgeW - 14.0f);
        drawBadge(badgeText, accent);

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.0f);
        ImGui::PushFont(fontKpi_);
        ImGui::TextColored(kTextPrimary, "%s", value.c_str());
        ImGui::PopFont();

        ImGui::TextColored(kTextMuted, "%s", subtitle.c_str());
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
    };

    std::string sub1 = std::to_string(stdCount) + " Standard  |  " + std::to_string(expCount) + " Express";
    std::string sub2 = "Discounts saved: " + formatINR(totalDiscount);
    std::string sub3 = "Orders: " + std::to_string(Order::getLiveCount()) +
                       "  |  Users: " + std::to_string(User::getLiveCount()) +
                       "  |  +" + std::to_string(Order::getTotalCreated()) +
                       " / -" + std::to_string(Order::getTotalDestroyed());
    std::string sub4 = std::to_string(inventoryRepo_.count()) + " SKUs  |  " +
                       std::to_string(totalStockUnits) + " units in stock";

    drawKpiCard("KPI_Orders",  "TOTAL ORDERS",         std::to_string(totalOrders), sub1, kRoyalBlue, "Repository<T>");
    ImGui::SameLine(0.0f, gap);
    drawKpiCard("KPI_Revenue", "TOTAL REVENUE (GST)",  formatINR(totalRevenue),       sub2, kEmerald,   "Virtual Bill");
    ImGui::SameLine(0.0f, gap);
    drawKpiCard("KPI_LiveObj", "LIVE C++ OBJECTS",     std::to_string(liveObjects), sub3, kSkyAccent, "Ctor / Dtor");
    ImGui::SameLine(0.0f, gap);
    drawKpiCard("KPI_Events",  "OOP TRACE EVENTS",     std::to_string(totalEvents), sub4, kViolet,    "Live Runtime");
}

void UIManager::renderMainWorkspace(float width, float height) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kNavyElevated);
    ImGui::PushStyleColor(ImGuiCol_Border, kSkyBorder);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 14.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));

    ImGui::BeginChild("MainWorkspace", ImVec2(width, height), true, ImGuiWindowFlags_NoScrollbar);

    // Sleek custom tab strip
    if (drawPillButton("Orders Console", kRoyalBlue, activeWorkspaceTab_ == 0, ImVec2(142.0f, 32.0f)))
        activeWorkspaceTab_ = 0;
    ImGui::SameLine(0.0f, 8.0f);
    if (drawPillButton("Inventory Store", kSkyAccent, activeWorkspaceTab_ == 1, ImVec2(142.0f, 32.0f)))
        activeWorkspaceTab_ = 1;
    ImGui::SameLine(0.0f, 8.0f);
    if (drawPillButton("Users & OOP Matrix", kViolet, activeWorkspaceTab_ == 2, ImVec2(166.0f, 32.0f)))
        activeWorkspaceTab_ = 2;

    // Right-aligned Auto-save CSV toggle
    float togglePos = width - 150.0f;
    if (togglePos > 480.0f) {
        ImGui::SameLine(togglePos);
        ImGui::Checkbox("Auto-save CSV", &autoSaveCsv_);
    }

    ImGui::Separator();
    ImGui::Dummy(ImVec2(0.0f, 2.0f));

    if (activeWorkspaceTab_ == 0) renderOrdersTab();
    else if (activeWorkspaceTab_ == 1) renderInventoryTab();
    else renderUsersAndMatrixTab();

    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

void UIManager::renderOrdersTab() {
    // Action Toolbar
    if (drawPillButton("+ Standard Order", kEmerald, true)) {
        newOrderType_ = 0;
        newOrderExtraFee_ = 60.0;
        newOrderCustomAmount_ = false;
        showCreateOrderModal_ = true;
        openCreateOrderPending_ = true;
    }
    ImGui::SameLine(0.0f, 7.0f);
    if (drawPillButton("+ Express Order", kAmber, true)) {
        newOrderType_ = 1;
        newOrderExtraFee_ = 250.0;
        newOrderCustomAmount_ = false;
        showCreateOrderModal_ = true;
        openCreateOrderPending_ = true;
    }
    ImGui::SameLine(0.0f, 7.0f);
    std::string mergeLabel = "Merge (op+) [" + std::to_string(selectedForMerge_.size()) + "/2]";
    if (drawPillButton(mergeLabel.c_str(), kAmber, selectedForMerge_.size() == 2)) {
        if (selectedForMerge_.size() == 2) {
            showMergeModal_ = true;
            openMergePending_ = true;
        } else {
            showToast("Check any 2 order rows first to merge them with operator+!", 2);
        }
    }
    ImGui::SameLine(0.0f, 7.0f);
    if (drawPillButton("Virtual Dispatch", kViolet, false)) {
        runVirtualDispatchDemo();
    }
    ImGui::SameLine(0.0f, 7.0f);
    if (drawPillButton("Test Exceptions", kCoral, false)) {
        showExceptionLab_ = true;
        openExceptionLabPending_ = true;
    }

    // Second row: Filter chips + Search + Export log
    if (drawPillButton("All", kSkyAccent, orderTypeFilter_ == 0)) orderTypeFilter_ = 0;
    ImGui::SameLine(0.0f, 5.0f);
    if (drawPillButton("Standard", kEmerald, orderTypeFilter_ == 1)) orderTypeFilter_ = 1;
    ImGui::SameLine(0.0f, 5.0f);
    if (drawPillButton("Express", kAmber, orderTypeFilter_ == 2)) orderTypeFilter_ = 2;

    ImGui::SameLine(0.0f, 14.0f);
    ImGui::SetNextItemWidth(220.0f);
    ImGui::InputTextWithHint("##orderSearch", "Search customer / item / ID...", searchBuf_, sizeof(searchBuf_));

    ImGui::SameLine(0.0f, 10.0f);
    if (drawPillButton("Export Receipts", kRoyalBlue, false)) {
        exportReceiptsLog();
    }

    ImGui::Dummy(ImVec2(0.0f, 4.0f));

    // Order Table
    std::string needle = toLowerCopy(searchBuf_);
    ImGuiTableFlags tableFlags =
        ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
        ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp |
        ImGuiTableFlags_Resizable;

    float tableH = ImGui::GetContentRegionAvail().y - 26.0f;
    if (ImGui::BeginTable("OrdersTable", 9, tableFlags, ImVec2(0.0f, std::max(160.0f, tableH)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Sel",      ImGuiTableColumnFlags_WidthFixed, 34.0f);
        ImGui::TableSetupColumn("ID",       ImGuiTableColumnFlags_WidthFixed, 56.0f);
        ImGui::TableSetupColumn("Type",     ImGuiTableColumnFlags_WidthFixed, 76.0f);
        ImGui::TableSetupColumn("Customer", ImGuiTableColumnFlags_WidthStretch, 1.05f);
        ImGui::TableSetupColumn("Item",     ImGuiTableColumnFlags_WidthStretch, 1.35f);
        ImGui::TableSetupColumn("Qty",      ImGuiTableColumnFlags_WidthFixed, 38.0f);
        ImGui::TableSetupColumn("Base",     ImGuiTableColumnFlags_WidthFixed, 92.0f);
        ImGui::TableSetupColumn("Final Bill", ImGuiTableColumnFlags_WidthFixed, 106.0f);
        ImGui::TableSetupColumn("Actions",  ImGuiTableColumnFlags_WidthFixed, 166.0f);
        ImGui::TableHeadersRow();

        // Copy pointers so inline delete does not invalidate iteration
        std::vector<std::shared_ptr<Order>> snapshot = orderRepo_.getAll();
        int deleteQueuedId = -1;

        for (const auto& o : snapshot) {
            if (!o) continue;
            if (orderTypeFilter_ == 1 && o->getOrderType() != "Standard") continue;
            if (orderTypeFilter_ == 2 && o->getOrderType() != "Express") continue;
            if (!needle.empty()) {
                std::string hay = toLowerCopy(
                    std::to_string(o->getId()) + " " + o->getCustomerName() + " " + o->getItemName() + " " + o->getPromoTag()
                );
                if (hay.find(needle) == std::string::npos) continue;
            }

            ImGui::TableNextRow(ImGuiTableRowFlags_None, (o->getDiscountApplied() > 0.0) ? 44.0f : 36.0f);
            ImGui::PushID(o->getId());

            // Checkbox for operator+ merge
            ImGui::TableSetColumnIndex(0);
            auto selIt = std::find(selectedForMerge_.begin(), selectedForMerge_.end(), o->getId());
            bool checked = (selIt != selectedForMerge_.end());
            if (ImGui::Checkbox("##sel", &checked)) {
                if (checked) {
                    if (selectedForMerge_.size() >= 2) {
                        selectedForMerge_.erase(selectedForMerge_.begin());
                    }
                    selectedForMerge_.push_back(o->getId());
                } else if (selIt != selectedForMerge_.end()) {
                    selectedForMerge_.erase(selIt);
                }
            }

            ImGui::TableSetColumnIndex(1);
            ImGui::TextColored(kSkyAccent, "#%d", o->getId());

            ImGui::TableSetColumnIndex(2);
            if (o->getOrderType() == "Express") drawBadge("EXPRESS", kAmber);
            else drawBadge("STD", kEmerald);

            ImGui::TableSetColumnIndex(3);
            ImGui::TextUnformatted(o->getCustomerName().c_str());

            ImGui::TableSetColumnIndex(4);
            ImGui::TextUnformatted(o->getItemName().c_str());
            if (o->getDiscountApplied() > 0.0) {
                ImGui::PushStyleColor(ImGuiCol_Text, kEmerald);
                ImGui::Text("  Promo: %s", o->getPromoTag().c_str());
                ImGui::PopStyleColor();
            }

            ImGui::TableSetColumnIndex(5);
            ImGui::Text("%d", o->getQuantity());

            ImGui::TableSetColumnIndex(6);
            ImGui::TextColored(kTextMuted, "%s", formatINR(o->getBaseAmount()).c_str());

            ImGui::TableSetColumnIndex(7);
            ImGui::PushFont(fontBold_);
            ImGui::TextColored(kTextPrimary, "%s", formatINR(o->calculateFinalBill()).c_str());
            ImGui::PopFont();

            ImGui::TableSetColumnIndex(8);
            if (drawPillButton("Audit", kRoyalBlue, false, ImVec2(50.0f, 25.0f))) {
                std::string result = auditOrder(*o); // friend function!
                showToast("Friend Audit -> " + result, 0, 5.0);
            }
            ImGui::SameLine(0.0f, 4.0f);
            if (drawPillButton("Disc", kEmerald, false, ImVec2(48.0f, 25.0f))) {
                discountTargetOrderId_ = o->getId();
                showDiscountModal_ = true;
                openDiscountPending_ = true;
            }
            ImGui::SameLine(0.0f, 4.0f);
            if (drawPillButton("Del", kCoral, false, ImVec2(44.0f, 25.0f))) {
                deleteQueuedId = o->getId();
            }

            ImGui::PopID();
        }
        ImGui::EndTable();

        if (deleteQueuedId != -1) {
            deleteOrderById(deleteQueuedId);
        }
    }

    ImGui::TextColored(kTextMuted, "Tip: Check 2 rows to merge them via Order::operator+  |  Click 'Audit' to invoke friend auditOrder() on private fields.");
}

void UIManager::renderInventoryTab() {
    ImGui::TextColored(kSkyAccent, "Repository<InventoryItem>");
    ImGui::SameLine();
    ImGui::TextColored(kTextMuted, "- Live stock managed via generic C++ class template with CSV persistence.");
    ImGui::Dummy(ImVec2(0.0f, 4.0f));

    ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                            ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp;
    if (ImGui::BeginTable("InventoryTable", 6, flags, ImVec2(0.0f, ImGui::GetContentRegionAvail().y - 6.0f))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("SKU",        ImGuiTableColumnFlags_WidthFixed, 64.0f);
        ImGui::TableSetupColumn("Item Name",  ImGuiTableColumnFlags_WidthStretch, 1.8f);
        ImGui::TableSetupColumn("Category",   ImGuiTableColumnFlags_WidthStretch, 0.9f);
        ImGui::TableSetupColumn("Unit Price", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Stock",      ImGuiTableColumnFlags_WidthFixed, 106.0f);
        ImGui::TableSetupColumn("Action",     ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableHeadersRow();

        for (const auto& item : inventoryRepo_.getAll()) {
            ImGui::TableNextRow(ImGuiTableRowFlags_None, 36.0f);
            ImGui::PushID(item->getId());

            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(kSkyAccent, "#%d", item->getId());

            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(item->getName().c_str());

            ImGui::TableSetColumnIndex(2);
            drawBadge(item->getCategory().c_str(), kRoyalBlue);

            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%s", formatINR(item->getUnitPrice()).c_str());

            ImGui::TableSetColumnIndex(4);
            std::string stockTxt = std::to_string(item->getStockQty()) + " units";
            if (item->getStockQty() <= 8) drawBadge(stockTxt.c_str(), kAmber);
            else drawBadge(stockTxt.c_str(), kEmerald);

            ImGui::TableSetColumnIndex(5);
            if (drawPillButton("+ Restock", kEmerald, false, ImVec2(92.0f, 25.0f))) {
                restockSkuId_ = item->getId();
                restockQty_ = 10;
                showRestockModal_ = true;
                openRestockPending_ = true;
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}

void UIManager::renderUsersAndMatrixTab() {
    float availW = ImGui::GetContentRegionAvail().x;
    float gap = 12.0f;
    float cardW = (availW - gap * 2.0f) / 3.0f;

    ImGui::TextColored(kSkyAccent, "Polymorphic User Hierarchy (User -> Customer / Admin)");
    ImGui::Dummy(ImVec2(0.0f, 2.0f));

    const auto& users = userRepo_.getAll();
    for (std::size_t i = 0; i < users.size(); ++i) {
        const auto& u = users[i];
        bool isAdmin = (u->getRole() == "Admin");
        ImVec4 accent = isAdmin ? kAmber : kRoyalBlue;
        if (i > 0) ImGui::SameLine(0.0f, gap);

        ImGui::PushID(u->getId());
        ImGui::PushStyleColor(ImGuiCol_ChildBg, kCardBg);
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(accent.x, accent.y, accent.z, activeUserIndex_ == static_cast<int>(i) ? 0.9f : 0.35f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.0f);
        ImGui::BeginChild("UserCard", ImVec2(cardW, 134.0f), true, ImGuiWindowFlags_NoScrollbar);

        drawBadge(u->getRole().c_str(), accent);
        ImGui::SameLine();
        ImGui::TextColored(kTextMuted, "#%d", u->getId());

        ImGui::PushFont(fontBold_);
        ImGui::TextColored(kTextPrimary, "%s", u->getName().c_str());
        ImGui::PopFont();
        ImGui::TextColored(kTextMuted, "%s", u->getEmail().c_str());
        ImGui::TextColored(kEmerald, "Max Discount: %.0f%%", u->getDiscountEntitlement());

        if (drawPillButton("Audit User", accent, false, ImVec2(92.0f, 25.0f))) {
            std::string audit = auditUserAccount(*u);
            showToast(audit, 0, 5.0);
        }
        ImGui::SameLine(0.0f, 6.0f);
        bool isActive = (activeUserIndex_ == static_cast<int>(i));
        if (drawPillButton(isActive ? "Active" : "Use", kSkyAccent, isActive, ImVec2(66.0f, 25.0f))) {
            activeUserIndex_ = static_cast<int>(i);
            activeUser_ = u;
            showToast("Switched active User* to " + u->getName(), 0);
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);
        ImGui::PopID();
    }

    ImGui::Dummy(ImVec2(0.0f, 10.0f));
    ImGui::TextColored(kSkyAccent, "10 Core C++ OOP Concepts - Live Verification Matrix");
    ImGui::Dummy(ImVec2(0.0f, 2.0f));

    auto& tl = TraceLogger::instance();
    struct ConceptRow {
        const char* conceptName;
        const char* implementation;
        int liveHits;
        ImVec4 color;
    };
    const ConceptRow rows[] = {
        { "1. Classes & Objects",       "Order, User, InventoryItem, UIManager",       Order::getTotalCreated() + User::getTotalCreated(), kRoyalBlue },
        { "2. Constructors / Dtors",    "Parameterized, Copy, Virtual ~Order / ~User", tl.getCtorCount() + tl.getDtorCount(),              kEmerald   },
        { "3. Encapsulation",           "private fields + validated getters/setters",  static_cast<int>(orderRepo_.count()),               kSkyAccent },
        { "4. Inheritance",             "User->Customer/Admin; Order->Std/Express",    static_cast<int>(userRepo_.count() + orderRepo_.count()), kAmber },
        { "5. Runtime Polymorphism",    "virtual calculateFinalBill(), getRole()",     tl.getVirtCount(),                                  kViolet    },
        { "6. Operator Overloading",    "Order::operator+ & friend operator<<",        tl.getOpOverCount(),                                kAmber     },
        { "7. Templates",               "Repository<T> & calculateTax<T>",             tl.getTmplCount(),                                  kSkyAccent },
        { "8. Friend Functions",        "auditOrder() & auditUserAccount()",           tl.getFriendCount(),                                kRoyalBlue },
        { "9. Exception Handling",      "OrderSystemException hierarchy (try/catch)",  tl.getExceptCount(),                                kCoral     },
        { "10. File Handling (CSV)",    "std::ifstream / ofstream CSV persistence",    tl.getFileCount(),                                  kEmerald   },
        { "+ Bonus: Function Overload", "applyDiscount(%) vs applyDiscount(flat,code)",tl.getFuncOverCount(),                              ImVec4(0.38f, 0.85f, 0.96f, 1.0f) }
    };

    if (ImGui::BeginTable("OopMatrix", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY,
                          ImVec2(0.0f, ImGui::GetContentRegionAvail().y - 4.0f))) {
        ImGui::TableSetupColumn("OOP Concept", ImGuiTableColumnFlags_WidthFixed, 210.0f);
        ImGui::TableSetupColumn("C++ Implementation", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Live Calls", ImGuiTableColumnFlags_WidthFixed, 92.0f);
        ImGui::TableHeadersRow();

        for (const auto& r : rows) {
            ImGui::TableNextRow(ImGuiTableRowFlags_None, 28.0f);
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(r.color, "%s", r.conceptName);
            ImGui::TableSetColumnIndex(1);
            ImGui::TextColored(kTextMuted, "%s", r.implementation);
            ImGui::TableSetColumnIndex(2);
            std::string hitTxt = std::to_string(r.liveHits) + " hits";
            drawBadge(hitTxt.c_str(), r.liveHits > 0 ? kEmerald : kTextMuted);
        }
        ImGui::EndTable();
    }
}

void UIManager::renderTracePanel(float width, float height) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.047f, 0.082f, 0.192f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.149f, 0.584f, 0.820f, 0.36f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 14.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));

    ImGui::BeginChild("TracePanel", ImVec2(width, height), true, ImGuiWindowFlags_NoScrollbar);

    // Header
    ImGui::PushFont(fontBold_);
    ImGui::TextColored(kSkyAccent, "LIVE C++ OOP TRACE");
    ImGui::PopFont();
    ImGui::SameLine(0.0f, 8.0f);
    drawBadge("LIVE", kEmerald);

    ImGui::SameLine(width - 70.0f);
    if (drawPillButton("Clear", kCoral, false, ImVec2(54.0f, 24.0f))) {
        TraceLogger::instance().clear();
    }

    // Filter chips (2 balanced rows so nothing clips at narrower widths)
    const char* filterNames[] = { "All", "CTOR", "DTOR", "VIRT", "TMPL", "OP+", "FRND", "EXCP", "FILE" };
    const ImVec4 filterColors[] = { kSkyAccent, kEmerald, kCoral, kViolet, kSkyAccent, kAmber, kRoyalBlue, kCoral, ImVec4(0.25f, 0.84f, 0.78f, 1.0f) };
    for (int i = 0; i < 9; ++i) {
        if (i > 0 && i != 5) ImGui::SameLine(0.0f, 5.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 3.0f));
        if (drawPillButton(filterNames[i], filterColors[i], traceFilter_ == i)) {
            traceFilter_ = i;
        }
        ImGui::PopStyleVar();
    }

    ImGui::SameLine(0.0f, 10.0f);
    ImGui::Checkbox("Auto-scroll", &traceAutoScroll_);
    ImGui::Separator();

    // Monospace trace stream with clean wrapping
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.027f, 0.047f, 0.118f, 0.94f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 9.0f);
    ImGui::BeginChild("TraceScrollArea", ImVec2(0.0f, ImGui::GetContentRegionAvail().y - 54.0f), true,
                      ImGuiWindowFlags_None);

    ImGui::PushFont(fontMono_);
    const auto& entries = TraceLogger::instance().getEntries();
    for (const auto& e : entries) {
        bool match = (traceFilter_ == 0) ||
            (traceFilter_ == 1 && e.category == TraceCategory::CTOR) ||
            (traceFilter_ == 2 && e.category == TraceCategory::DTOR) ||
            (traceFilter_ == 3 && e.category == TraceCategory::VIRT) ||
            (traceFilter_ == 4 && e.category == TraceCategory::TMPL) ||
            (traceFilter_ == 5 && (e.category == TraceCategory::OP_OVER || e.category == TraceCategory::FUNC_OVER)) ||
            (traceFilter_ == 6 && e.category == TraceCategory::FRIEND) ||
            (traceFilter_ == 7 && e.category == TraceCategory::EXCEPT) ||
            (traceFilter_ == 8 && e.category == TraceCategory::FILE_IO);
        if (!match) continue;

        ImVec4 catCol = traceCategoryColor(e.category);
        std::string line = e.timestamp + " [" + e.tag + "] ";
        ImGui::TextColored(catCol, "%s", line.c_str());
        ImGui::SameLine(0.0f, 0.0f);
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextColored(kTextPrimary, "%s", e.message.c_str());
        ImGui::PopTextWrapPos();
    }
    ImGui::PopFont();

    if (traceAutoScroll_ && static_cast<int>(entries.size()) != lastTraceCount_) {
        ImGui::SetScrollHereY(1.0f);
        lastTraceCount_ = static_cast<int>(entries.size());
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    // Bottom live heap/object meter
    ImGui::Dummy(ImVec2(0.0f, 2.0f));
    float maxBar = std::max(12.0f, static_cast<float>(Order::getLiveCount() + User::getLiveCount()));
    float orderFrac = static_cast<float>(Order::getLiveCount()) / maxBar;
    ImGui::TextColored(kTextMuted, "Heap Live Objects  |  Order: %d  |  User: %d  |  FPS: %.0f",
                       Order::getLiveCount(), User::getLiveCount(), ImGui::GetIO().Framerate);
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, kRoyalBlue);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.08f, 0.13f, 0.28f, 0.9f));
    ImGui::ProgressBar(orderFrac, ImVec2(-1.0f, 8.0f), "");
    ImGui::PopStyleColor(2);

    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

void UIManager::renderModals() {
    // 1. Create Order Modal (StandardOrder vs ExpressOrder)
    if (openCreateOrderPending_) {
        ImGui::OpenPopup("Create New Order");
        openCreateOrderPending_ = false;
    }
    if (ImGui::BeginPopupModal("Create New Order", &showCreateOrderModal_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(kSkyAccent, "Choose Derived Class (Order Inheritance):");
        if (ImGui::RadioButton("StandardOrder (5% GST + shipping)", newOrderType_ == 0)) {
            newOrderType_ = 0;
            newOrderExtraFee_ = 60.0;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("ExpressOrder (12% GST + air fee)", newOrderType_ == 1)) {
            newOrderType_ = 1;
            newOrderExtraFee_ = 250.0;
        }

        ImGui::Separator();
        ImGui::SetNextItemWidth(340.0f);
        ImGui::InputText("Customer Name", newOrderCustomer_, sizeof(newOrderCustomer_));

        const auto& inv = inventoryRepo_.getAll();
        if (!inv.empty()) {
            newOrderItemIdx_ = std::max(0, std::min(newOrderItemIdx_, static_cast<int>(inv.size()) - 1));
            std::string preview = inv[static_cast<std::size_t>(newOrderItemIdx_)]->getName() +
                                  " (" + formatINR(inv[static_cast<std::size_t>(newOrderItemIdx_)]->getUnitPrice()) + ")";
            ImGui::SetNextItemWidth(340.0f);
            if (ImGui::BeginCombo("Inventory SKU", preview.c_str())) {
                for (std::size_t i = 0; i < inv.size(); ++i) {
                    bool sel = (static_cast<int>(i) == newOrderItemIdx_);
                    std::string label = inv[i]->getName() + " | Stock: " + std::to_string(inv[i]->getStockQty());
                    if (ImGui::Selectable(label.c_str(), sel)) newOrderItemIdx_ = static_cast<int>(i);
                }
                ImGui::EndCombo();
            }
        }

        ImGui::SetNextItemWidth(160.0f);
        ImGui::InputInt("Quantity", &newOrderQty_);
        if (newOrderQty_ < 1) newOrderQty_ = 1;

        ImGui::Checkbox("Override base amount (test negative-amount exception)", &newOrderCustomAmount_);
        if (newOrderCustomAmount_) {
            ImGui::SetNextItemWidth(200.0f);
            ImGui::InputDouble("Custom Base (INR)", &newOrderCustomBase_, 100.0, 500.0, "%.2f");
        }

        ImGui::SetNextItemWidth(200.0f);
        ImGui::InputDouble(newOrderType_ == 0 ? "Standard Shipping" : "Express Fee", &newOrderExtraFee_, 10.0, 50.0, "%.2f");
        if (newOrderType_ == 1) {
            ImGui::SetNextItemWidth(260.0f);
            ImGui::InputText("Priority Slot", newOrderPromoSlot_, sizeof(newOrderPromoSlot_));
        }

        double previewBase = newOrderCustomAmount_
            ? newOrderCustomBase_
            : (inv.empty() ? 0.0 : inv[static_cast<std::size_t>(newOrderItemIdx_)]->getUnitPrice() * newOrderQty_);
        double taxRate = (newOrderType_ == 0) ? 5.0 : 12.0;
        double previewFinal = (previewBase >= 0.0) ? (calculateTax<double>(previewBase, taxRate) + newOrderExtraFee_) : 0.0;

        ImGui::Separator();
        ImGui::TextColored(kEmerald, "Preview calculateTax<double>(%.2f, %.0f%%) + fee = %s",
                           previewBase, taxRate, formatINR(previewFinal).c_str());

        if (drawPillButton("Construct Order", newOrderType_ == 0 ? kEmerald : kAmber, true, ImVec2(170.0f, 34.0f))) {
            createOrderFromModal();
        }
        ImGui::SameLine();
        if (drawPillButton("Cancel", kTextMuted, false, ImVec2(100.0f, 34.0f))) {
            showCreateOrderModal_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 2. Merge Orders Modal (Order::operator+)
    if (openMergePending_) {
        ImGui::OpenPopup("Merge Orders (operator+)");
        openMergePending_ = false;
    }
    if (ImGui::BeginPopupModal("Merge Orders (operator+)", &showMergeModal_, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (selectedForMerge_.size() == 2) {
            try {
                auto a = orderRepo_.findById(selectedForMerge_[0]);
                auto b = orderRepo_.findById(selectedForMerge_[1]);
                bool willBeExp = (a->getOrderType() == "Express" || b->getOrderType() == "Express");
                ImGui::TextColored(kAmber, "Operator Overload Preview:  (*orderA) + (*orderB)");
                ImGui::Separator();
                ImGui::Text("Order A: #%d [%s]  %s - %s", a->getId(), a->getOrderType().c_str(),
                            a->getCustomerName().c_str(), formatINR(a->getNetBaseAmount()).c_str());
                ImGui::Text("Order B: #%d [%s]  %s - %s", b->getId(), b->getOrderType().c_str(),
                            b->getCustomerName().c_str(), formatINR(b->getNetBaseAmount()).c_str());
                ImGui::Dummy(ImVec2(0.0f, 4.0f));
                ImGui::TextColored(kEmerald, "Result Type: %sOrder  |  Combined Base: %s  |  Qty: %d",
                                   willBeExp ? "Express" : "Standard",
                                   formatINR(a->getNetBaseAmount() + b->getNetBaseAmount()).c_str(),
                                   a->getQuantity() + b->getQuantity());
                ImGui::Checkbox("Remove original orders after merging (triggers ~dtor)", &mergeRemoveOriginals_);
                ImGui::Dummy(ImVec2(0.0f, 4.0f));
                if (drawPillButton("Execute operator+", kAmber, true, ImVec2(170.0f, 34.0f))) {
                    mergeSelectedOrders();
                }
                ImGui::SameLine();
            } catch (const std::exception& e) {
                ImGui::TextColored(kCoral, "Error: %s", e.what());
            }
        }
        if (drawPillButton("Cancel", kTextMuted, false, ImVec2(100.0f, 34.0f))) {
            showMergeModal_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 3. Exception Test Lab Modal
    if (openExceptionLabPending_) {
        ImGui::OpenPopup("C++ Exception Handling Lab");
        openExceptionLabPending_ = false;
    }
    if (ImGui::BeginPopupModal("C++ Exception Handling Lab", &showExceptionLab_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(kCoral, "Trigger real C++ exceptions caught by try/catch blocks:");
        ImGui::TextColored(kTextMuted, "Every event is logged live in the OOP Trace Panel as [EXCP].");
        ImGui::Separator();

        if (drawPillButton("1. Negative Amount (InvalidAmountException)", kCoral, false, ImVec2(390.0f, 32.0f)))
            triggerExceptionTest(0);
        if (drawPillButton("2. Out of Stock (InsufficientStockException)", kAmber, false, ImVec2(390.0f, 32.0f)))
            triggerExceptionTest(1);
        if (drawPillButton("3. Duplicate Order ID (DuplicateIdException)", kViolet, false, ImVec2(390.0f, 32.0f)))
            triggerExceptionTest(2);
        if (drawPillButton("4. Missing ID Lookup (OrderNotFoundException)", kRoyalBlue, false, ImVec2(390.0f, 32.0f)))
            triggerExceptionTest(3);
        if (drawPillButton("5. Access Denied (UnauthorizedActionException)", kAmber, false, ImVec2(390.0f, 32.0f)))
            triggerExceptionTest(4);
        if (drawPillButton("6. Disk Write Error (FilePersistenceException)", kCoral, false, ImVec2(390.0f, 32.0f)))
            triggerExceptionTest(5);

        ImGui::Dummy(ImVec2(0.0f, 6.0f));
        if (drawPillButton("Close Lab", kSkyAccent, true, ImVec2(140.0f, 32.0f))) {
            showExceptionLab_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 4. Apply Discount Modal (Function Overloading!)
    if (openDiscountPending_) {
        ImGui::OpenPopup("Apply Discount (Function Overloading)");
        openDiscountPending_ = false;
    }
    if (ImGui::BeginPopupModal("Apply Discount (Function Overloading)", &showDiscountModal_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(kSkyAccent, "Target Order #%d", discountTargetOrderId_);
        ImGui::RadioButton("applyDiscount(double percent)", &discountMode_, 0);
        ImGui::RadioButton("applyDiscount(double flatAmount, string promoCode)", &discountMode_, 1);
        ImGui::Separator();

        if (discountMode_ == 0) {
            ImGui::SetNextItemWidth(200.0f);
            ImGui::InputDouble("Percentage (%)", &discountPercent_, 1.0, 5.0, "%.1f");
        } else {
            ImGui::SetNextItemWidth(200.0f);
            ImGui::InputDouble("Flat INR Off", &discountFlat_, 50.0, 100.0, "%.2f");
            ImGui::SetNextItemWidth(200.0f);
            ImGui::InputText("Promo Code", discountPromo_, sizeof(discountPromo_));
        }

        if (drawPillButton("Apply Overload", kEmerald, true, ImVec2(150.0f, 32.0f))) {
            try {
                auto target = orderRepo_.findById(discountTargetOrderId_);
                if (discountMode_ == 0) target->applyDiscount(discountPercent_);
                else target->applyDiscount(discountFlat_, discountPromo_);
                persistIfEnabled();
                showToast("Applied discount to Order #" + std::to_string(discountTargetOrderId_), 1);
                showDiscountModal_ = false;
                ImGui::CloseCurrentPopup();
            } catch (const std::exception& e) {
                TraceLogger::instance().log(TraceCategory::EXCEPT, std::string("Discount rejected: ") + e.what());
                showToast(e.what(), 3);
            }
        }
        ImGui::SameLine();
        if (drawPillButton("Cancel", kTextMuted, false, ImVec2(100.0f, 32.0f))) {
            showDiscountModal_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 5. Restock Modal
    if (openRestockPending_) {
        ImGui::OpenPopup("Restock Inventory SKU");
        openRestockPending_ = false;
    }
    if (ImGui::BeginPopupModal("Restock Inventory SKU", &showRestockModal_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(kSkyAccent, "Restock SKU #%d", restockSkuId_);
        ImGui::SetNextItemWidth(160.0f);
        ImGui::InputInt("Units to Add", &restockQty_);
        if (drawPillButton("Confirm Restock", kEmerald, true, ImVec2(150.0f, 32.0f))) {
            try {
                if (activeUser_ && !activeUser_->canModifyInventory()) {
                    throw UnauthorizedActionException("Only Admin users can modify inventory stock!");
                }
                auto item = inventoryRepo_.findById(restockSkuId_);
                item->restock(restockQty_);
                persistIfEnabled();
                showToast("Restocked " + item->getName() + " (now " + std::to_string(item->getStockQty()) + ")", 1);
                showRestockModal_ = false;
                ImGui::CloseCurrentPopup();
            } catch (const std::exception& e) {
                TraceLogger::instance().log(TraceCategory::EXCEPT, std::string("Restock error: ") + e.what());
                showToast(e.what(), 3);
            }
        }
        ImGui::SameLine();
        if (drawPillButton("Cancel", kTextMuted, false, ImVec2(90.0f, 32.0f))) {
            showRestockModal_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void UIManager::renderStatusToast(float windowW) {
    if (toastTimer_ <= 0.0 || toastMessage_.empty()) return;

    ImVec4 accent = kRoyalBlue;
    if (toastKind_ == 1) accent = kEmerald;
    else if (toastKind_ == 2) accent = kAmber;
    else if (toastKind_ == 3) accent = kCoral;

    float alpha = (toastTimer_ < 0.7) ? static_cast<float>(toastTimer_ / 0.7) : 1.0f;
    ImGui::SetNextWindowBgAlpha(0.95f * alpha);
    ImVec2 textSz = ImGui::CalcTextSize(toastMessage_.c_str());
    float toastW = std::min(windowW - 60.0f, std::max(320.0f, textSz.x + 44.0f));
    ImGui::SetNextWindowPos(ImVec2((windowW - toastW) * 0.5f, ImGui::GetIO().DisplaySize.y - 68.0f));
    ImGui::SetNextWindowSize(ImVec2(toastW, 44.0f));

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.051f, 0.086f, 0.200f, 0.96f * alpha));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(accent.x, accent.y, accent.z, 0.85f * alpha));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 11.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 11.0f));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                             ImGuiWindowFlags_NoNav;
    if (ImGui::Begin("ToastBanner", nullptr, flags)) {
        ImGui::TextColored(ImVec4(accent.x, accent.y, accent.z, alpha), "%s", toastMessage_.c_str());
    }
    ImGui::End();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

} // namespace aitr

// [0.7.0 7.3.6 T3] specs/features/0.7.0-mission-code.md
#include "test_T3_mission_rules.h"
namespace {
// 실측한 짝의 자리(도)예요.
constexpr double kPairLat = 35.1601234, kPairLon = 129.1612345;
struct Value { const char* name; std::uint8_t autopilot; VehicleClass vehicleClass; Item item; std::optional<Item> want; };
struct Pair { const char* name; VehicleClass vehicleClass; Item sent; Item received; Item want; };
// 항목은 {명령, 틀, param1~4, param5·6, param7(, autocontinue)}예요.
const Value kValues[] = {
    {"n1", kAp, kMc, {16, 3, 5.7, 1, 2, N, kLat, kLon, 30}, Item{16, 3, 5, 0, 0, 0, kLat, kLon, 3000}},
    {"n2", kAp, kMc, {16, 3, 65535, 0, 0, 0, kLat, kLon, 30}, Item{16, 3, 65535, 0, 0, 0, kLat, kLon, 3000}},
    {"n3", kAp, kMc, {16, 3, 65536, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"n4", kAp, kMc, {16, 3, -1, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"n5", kAp, kOther, {16, 3, 5.7, 1, 2, N, kLat, kLon, 30}, Item{16, 3, 5, 0, 0, 0, kLat, kLon, 3000}},
    {"n6", kAp, kFw, {16, 3, 5.7, 10.6, -5, 90, kLat, kLon, 30}, Item{16, 3, 0, 10, 255, 0, kLat, kLon, 3000}},
    {"n7", kAp, kVt, {16, 3, 5.7, 10.6, -5, 90, kLat, kLon, 30}, Item{16, 3, 0, 10, 255, 0, kLat, kLon, 3000}},
    {"n8", kAp, kFw, {16, 3, 0, 300, 300, 0, kLat, kLon, 30}, Item{16, 3, 0, 255, 255, 0, kLat, kLon, 3000}},
    {"n9", kAp, kFw, {16, 3, 0, -1, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"n10", kAp, kUnknown, {16, 3, 5, 0, 0, N, kLat, kLon, 30}, std::nullopt},
    {"n11", kAp, kMc, {16, 10, 0, 0, 0, 0, kLat, kLon, 1.05}, Item{16, 10, 0, 0, 0, 0, kLat, kLon, 105}},
    {"n12", kAp, kMc, {16, 0, 0, 0, 0, 0, kLat, kLon, -12.3}, Item{16, 0, 0, 0, 0, 0, kLat, kLon, -1230}},
    {"n13", kAp, kMc, {16, 2, 0, 0, 0, 0, 351591658, 1291611946, 30, false}, Item{16, 0, 0, 0, 0, 0, kLat, kLon, 3000}},
    {"n14", kAp, kMc, {17, 3, 1, 1, -30.5, N, kLat, kLon, 30}, Item{17, 3, 0, 0, -30, 0, kLat, kLon, 3000}},
    {"n15", kAp, kMc, {17, 3, 0, 0, -65535, 0, kLat, kLon, 30}, Item{17, 3, 0, 0, -65535, 0, kLat, kLon, 3000}},
    {"n16", kAp, kMc, {17, 3, 0, 0, 65536, 0, kLat, kLon, 30}, std::nullopt},
    {"n17", kAp, kMc, {18, 3, 2.5, 1, 259, 2, kLat, kLon, 30}, Item{18, 3, 2, 0, 250, 1, kLat, kLon, 3000}},
    {"n18", kAp, kMc, {18, 3, 0.25, 0, 50, 0, kLat, kLon, 30}, Item{18, 3, 0.25, 0, 50, 0, kLat, kLon, 3000}},
    {"n19", kAp, kMc, {18, 3, 0.3, 0, 50, 0, kLat, kLon, 30}, std::nullopt},
    {"n20", kAp, kMc, {18, 3, 2, 0, -300, 0, kLat, kLon, 30}, Item{18, 3, 2, 0, -300, 0, kLat, kLon, 3000}},
    {"n21", kAp, kMc, {18, 3, 2, 0, 255, 0, kLat, kLon, 30}, Item{18, 3, 2, 0, 255, 0, kLat, kLon, 3000}},
    {"n22", kAp, kMc, {18, 3, 2, 0, 255.5, 0, kLat, kLon, 30}, Item{18, 3, 2, 0, 250, 0, kLat, kLon, 3000}},
    {"n23", kAp, kMc, {18, 3, 256, 0, 50, 0, kLat, kLon, 30}, std::nullopt},
    {"n24", kAp, kMc, {18, 3, -1, 0, 50, 0, kLat, kLon, 30}, std::nullopt},
    {"n25", kAp, kMc, {18, 3, 2, 0, 2560, 0, kLat, kLon, 30}, std::nullopt},
    {"n26", kAp, kMc, {19, 3, 3.7, 1, -60, 2, kLat, kLon, 30}, Item{19, 3, 3, 0, -1, 1, kLat, kLon, 3000}},
    {"n27", kAp, kMc, {19, 3, 0, 0, 0, 0, kLat, kLon, 30}, Item{19, 3, 0, 0, 1, 0, kLat, kLon, 3000}},
    {"n28", kAp, kMc, {19, 3, 65536, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"n29", kAp, kMc, {20, 3, 1, 0, 0, 0, kLat, kLon, 30}, Item{20, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"n30", kAp, kMc, {21, 3, 25.6, 2, 0, N, kLat, kLon, 5.5}, Item{21, 3, 25, 0, 0, 1, kLat, kLon, 550}},
    {"n31", kAp, kMc, {21, 3, -1, 0, 0, N, kLat, kLon, 0}, std::nullopt},
    {"n32", kAp, kMc, {21, 3, 65536, 0, 0, N, kLat, kLon, 0}, std::nullopt},
    {"n33", kAp, kMc, {22, 3, 15.5, 0, 0, 90, kLat, kLon, 20.25}, Item{22, 3, 15, 0, 0, 0, kLat, kLon, 2025}},
    {"n34", kAp, kMc, {22, 3, 65536, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"n35", kAp, kMc, {31, 3, 1, 300.5, 0, 1, kLat, kLon, 30}, Item{31, 3, 0, 300, 0, 1, kLat, kLon, 3000}},
    {"n36", kAp, kMc, {31, 3, 0, -65536, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"n37", kAp, kMc, {84, 3, 1, 1, 0, 90, kLat, kLon, 30}, Item{84, 3, 0, 0, 0, 0, kLat, kLon, 3000}},
    {"n38", kAp, kMc, {85, 3, 1, 0, 30, N, kLat, kLon, 0}, Item{85, 3, 1, 0, 0, 0, kLat, kLon, 0}},
    {"n39", kAp, kMc, {85, 3, 65536, 0, 0, 0, kLat, kLon, 0}, std::nullopt},
    {"n40", kAp, kMc, {93, 2, 5.7, -1, -1, -1, 0, 0, 0}, Item{93, 0, 5.699999809265137, -1, -1, -1, 0, 0, 0}},
    {"n41", kAp, kMc, {94, 3, 5.5, 1, 2, 3, kLat, kLon, 30}, Item{94, 3, 5.5, 0, 0, 0, kLat, kLon, 3000}},
    {"n42", kAp, kMc, {112, 2, 2.5, 1, 2, 3, 0, 0, 0}, Item{112, 0, 2.5, 1, 2, 3, 0, 0, 0}},
    {"n43", kAp, kMc, {114, 2, 12.5, 1, 2, 3, 0, 0, 0}, Item{114, 0, 12.5, 1, 2, 3, 0, 0, 0}},
    {"n44", kAp, kMc, {115, 2, 90, 20.5, 1, 0, 0, 0, 0}, Item{115, 0, 90, 20.5, 1, 0, 0, 0, 0}},
    {"n45", kAp, kMc, {177, 2, 2, 1.6, 3, 4, 0, 0, 0}, Item{177, 0, 2, 1, 0, 0, 0, 0, 0}},
    {"n46", kAp, kMc, {177, 2, 2, -1, 0, 0, 0, 0, 0}, Item{177, 0, 2, -1, 0, 0, 0, 0, 0}},
    {"n47", kAp, kMc, {177, 2, 2, 32767, 0, 0, 0, 0, 0}, Item{177, 0, 2, 32767, 0, 0, 0, 0, 0}},
    {"n48", kAp, kMc, {177, 2, 2, 40000, 0, 0, 0, 0, 0}, std::nullopt},
    {"n49", kAp, kMc, {177, 2, 65536, 1, 0, 0, 0, 0, 0}, std::nullopt},
    {"n50", kAp, kMc, {178, 2, 1, 5.333, -1, 1, 0, 0, 0}, Item{178, 0, 1, 5.333000183105469, -1, 0, 0, 0, 0}},
    {"n51", kAp, kMc, {178, 2, 1, 5, -1, N, 0, 0, 7}, Item{178, 0, 1, 5, -1, 0, 0, 0, 0}},
    {"n52", kAp, kMc, {179, 3, 1, 2, 3, 4, kLat, kLon, 5}, Item{179, 3, 1, 0, 0, 0, kLat, kLon, 500}},
    {"n53", kAp, kMc, {179, 2, 1, 0, 0, 0, 0, 0, 0}, Item{179, 0, 1, 0, 0, 0, 0, 0, 0}},
    {"n54", kAp, kMc, {189, 3, 1, 2, 3, 4, kLat, kLon, 15}, Item{189, 3, 0, 0, 0, 0, kLat, kLon, 1500}},
    {"n55", kAp, kMc, {189, 2, 0, 0, 0, 0, 0, 0, 0}, Item{189, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"n56", kAp, kMc, {195, 3, 1, 2, 3, 4, kLat, kLon, 10}, Item{195, 3, 1, 0, 0, 0, kLat, kLon, 1000}},
    {"n57", kAp, kMc, {201, 3, 3, 2, 3, 4, kLat, kLon, 10}, Item{201, 3, 3, 0, 0, 0, kLat, kLon, 1000}},
    {"n58", kAp, kMc, {197, 2, 1, 2, 3, 4, 0, 0, 0}, Item{197, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"n59", kAp, kMc, {206, 2, 25.6, -1, 1, 5, 0, 0, 0}, Item{206, 0, 25.600000381469727, 0, 1, 0, 0, 0, 0}},
    {"n60", kAp, kMc, {206, 2, 25, 0, 0, 0, 0, 0, 0}, Item{206, 0, 25, 0, 0, 0, 0, 0, 0}},
    {"n61", kAp, kMc, {2000, 2, 1, 2, 3, 4, 0, 0, 0}, Item{2000, 0, 1, 2, 3, 4, 0, 0, 0}},
    {"n62", kAp, kMc, {2001, 2, 1, 2, 3, 4, 0, 0, 0}, Item{2001, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"n63", kAp, kMc, {2501, 2, 1, 2, 3, 4, 0, 0, 0}, Item{2501, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"n64", kAp, kMc, {30, 3, 1, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"n65", kAp, kMc, {82, 3, 3, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"n66", kAp, kMc, {183, 2, 5, 1500, 0, 0, 0, 0, 0}, std::nullopt},
    {"n67", kPx4, kMc, {16, 3, 5, 2, 7, N, kLat, kLon, 50}, Item{16, 3, 5, 2, 0, N, kLat, kLon, 50}},
    {"n68", kPx4, kMc, {16, 6, 5, 2, 7, -90, kLat, kLon, 50.1}, Item{16, 3, 5, 2, 0, 270, kLat, kLon, 50.099998474121094}},
    {"n69", kPx4, kMc, {16, 3, 0, 0, 0, 450, kLat, kLon, 50}, Item{16, 3, 0, 0, 0, 90, kLat, kLon, 50}},
    {"n70", kPx4, kMc, {16, 3, 0, 0, 0, 359.9999, kLat, kLon, 50}, Item{16, 3, 0, 0, 0, 0, kLat, kLon, 50}},
    {"n71", kPx4, kMc, {16, 3, 0, 0, 0, 45.0004, kLat, kLon, 50}, Item{16, 3, 0, 0, 0, 45, kLat, kLon, 50}},
    {"n72", kPx4, kMc, {16, 3, 0, 0, 0, 45.0006, kLat, kLon, 50}, Item{16, 3, 0, 0, 0, 45.001, kLat, kLon, 50}},
    {"n73", kPx4, kOther, {16, 3, 5, 2, 7, 0, kLat, kLon, 50}, Item{16, 3, 5, 2, 0, 0, kLat, kLon, 50}},
    {"n74", kPx4, kUnknown, {16, 3, 5, 2, 7, 0, kLat, kLon, 50}, std::nullopt},
    {"n75", kPx4, kMc, {17, 3, 1, 2, -30.5, 10, kLat, kLon, 50}, Item{17, 3, 0, 0, -30.5, 10, kLat, kLon, 50}},
    {"n76", kPx4, kMc, {19, 3, 3.7, 0.5, 40, 2, kLat, kLon, 50}, Item{19, 3, 3.700000047683716, 1, 40, 1, kLat, kLon, 50}},
    {"n77", kPx4, kMc, {19, 3, 3.7, 0, -40, N, kLat, kLon, 50}, Item{19, 3, 3.700000047683716, 0, -40, 0, kLat, kLon, 50}},
    {"n78", kPx4, kMc, {21, 3, 0, 2.7, 5, 90, kLat, kLon, 0}, Item{21, 3, 0, 2, 0, 90, kLat, kLon, 0}},
    {"n79", kPx4, kMc, {21, 3, 25, 0, 0, 0, kLat, kLon, 0}, std::nullopt},
    {"n80", kPx4, kMc, {22, 3, 15, 1, 1, N, kLat, kLon, 50}, Item{22, 3, 0, 0, 0, N, kLat, kLon, 50}},
    {"n81", kPx4, kMc, {84, 3, 1, 1, 1, 10, kLat, kLon, 50}, Item{84, 3, 0, 0, 0, 10, kLat, kLon, 50}},
    {"n82", kPx4, kMc, {85, 3, 1, 1, 1, 10, kLat, kLon, 0}, Item{85, 3, 0, 0, 0, 10, kLat, kLon, 0}},
    {"n83", kPx4, kMc, {31, 3, 0.5, 60.5, 5, 2, kLat, kLon, 50}, Item{31, 3, 1, 60.5, 0, 1, kLat, kLon, 50}},
    {"n84", kPx4, kMc, {80, 3, 3, 1, 1, 1, kLat, kLon, 50}, Item{80, 3, 0, 0, 0, 0, kLat, kLon, 50}},
    {"n85", kPx4, kMc, {195, 3, 3, 1, 1, 1, kLat, kLon, 50}, Item{195, 3, 0, 0, 0, 0, kLat, kLon, 50}},
    {"n86", kPx4, kMc, {201, 3, 3, 1, 1, 1, kLat, kLon, 50}, Item{201, 3, 0, 0, 0, 0, kLat, kLon, 50}},
    {"n87", kPx4, kMc, {4501, 3, 3, 1, 1, 1, kLat, kLon, 50}, Item{4501, 3, 0, 0, 0, 0, kLat, kLon, 50}},
    {"n88", kPx4, kMc, {177, 2, 1.7, 2.9, 3, 4, 0, 0, 0}, Item{177, 2, 1, 2, 3, 4, 0, 0, 0}},
    {"n89", kPx4, kMc, {177, 2, 1, -1, 0, 0, 0, 0, 0}, std::nullopt},
    {"n90", kPx4, kMc, {177, 2, 1, 65536, 0, 0, 0, 0, 0}, std::nullopt},
    {"n91", kPx4, kMc, {177, 2, 32768, 1, 0, 0, 0, 0, 0}, std::nullopt},
    {"n92", kPx4, kMc, {178, 2, 1, 5.333, -1, 0, 0, 0, 0}, Item{178, 2, 1, 5.333000183105469, -1, 0, 0, 0, 0}},
    {"n93", kPx4, kMc, {187, 2, 0.5, N, N, N, N, N, N}, Item{187, 2, 0.5, N, N, N, N, N, N}},
    {"n94", kPx4, kMc, {30, 3, 1, 0, 0, 0, 0, 0, 100}, Item{30, 2, 1, 0, 0, 0, 0, 0, 100}},
    {"n95", kPx4, kFw, {16, 1, 0, 0, 0, 0, 1, 2, 3}, std::nullopt},
    {"n96", kGeneric, kMc, {16, 3, 5, 0, 0, N, kLat, kLon, 50}, std::nullopt},
    // 표의 벡터가 보지 않는 §3.8의 칸. ArduPilot 표의 줄마다 네 칸이 모두 0이 아닌 수(이름 끝의 a는 양수, b는 param2~4가 음수)예요.
    {"3.8 AP 16 C a", kAp, kMc, {16, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{16, 3, 3, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 16 C b", kAp, kMc, {16, 3, 3.7, -0.6, -1.5, -4.4, kLat, kLon, 30}, Item{16, 3, 3, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 16 W a", kAp, kFw, {16, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{16, 3, 0, 2, 1, 0, kLat, kLon, 3000}},
    {"3.8 AP 16 W b", kAp, kFw, {16, 3, 3.7, -0.6, -1.5, -4.4, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 17 a", kAp, kMc, {17, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{17, 3, 0, 0, 1, 0, kLat, kLon, 3000}},
    {"3.8 AP 17 b", kAp, kMc, {17, 3, 3.7, -0.6, -1.5, -4.4, kLat, kLon, 30}, Item{17, 3, 0, 0, -1, 0, kLat, kLon, 3000}},
    {"3.8 AP 18 a", kAp, kMc, {18, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{18, 3, 3, 0, 1, 1, kLat, kLon, 3000}},
    {"3.8 AP 18 b", kAp, kMc, {18, 3, 3.7, -0.6, -1.5, -4.4, kLat, kLon, 30}, Item{18, 3, 3, 0, -1, 0, kLat, kLon, 3000}},
    {"3.8 AP 19 a", kAp, kMc, {19, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{19, 3, 3, 0, 1, 1, kLat, kLon, 3000}},
    {"3.8 AP 19 b", kAp, kMc, {19, 3, 3.7, -0.6, -1.5, -4.4, kLat, kLon, 30}, Item{19, 3, 3, 0, -1, 0, kLat, kLon, 3000}},
    {"3.8 AP 20 a", kAp, kMc, {20, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{20, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"3.8 AP 84 a", kAp, kMc, {84, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{84, 3, 0, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 189 a", kAp, kMc, {189, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{189, 3, 0, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 197 a", kAp, kMc, {197, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{197, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"3.8 AP 2001 a", kAp, kMc, {2001, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{2001, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"3.8 AP 2501 a", kAp, kMc, {2501, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{2501, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"3.8 AP 21 a", kAp, kMc, {21, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{21, 3, 3, 0, 0, 1, kLat, kLon, 3000}},
    {"3.8 AP 22 a", kAp, kMc, {22, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{22, 3, 3, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 31 a", kAp, kMc, {31, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{31, 3, 0, 2, 0, 4.4, kLat, kLon, 3000}},
    {"3.8 AP 31 b", kAp, kMc, {31, 3, 3.7, -0.6, -1.5, -4.4, kLat, kLon, 30}, Item{31, 3, 0, 0, 0, -4.4, kLat, kLon, 3000}},
    {"3.8 AP 85 a", kAp, kMc, {85, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{85, 3, 3, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 177 a", kAp, kMc, {177, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{177, 0, 3, 2, 0, 0, 0, 0, 0}},
    {"3.8 AP 177 b", kAp, kMc, {177, 2, 3.7, -0.6, -1.5, -4.4, 7, 8, 9}, Item{177, 0, 3, 0, 0, 0, 0, 0, 0}},
    {"3.8 AP 178 a", kAp, kMc, {178, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{178, 0, 3.7, 2.6, 1.5, 0, 0, 0, 0}},
    {"3.8 AP 178 b", kAp, kMc, {178, 2, 3.7, -0.6, -1.5, -4.4, 7, 8, 9}, Item{178, 0, 3.7, -0.6, -1.5, 0, 0, 0, 0}},
    {"3.8 AP 93 a", kAp, kMc, {93, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{93, 0, 3.7, 2.6, 1.5, 4.4, 0, 0, 0}},
    {"3.8 AP 93 b", kAp, kMc, {93, 2, 3.7, -0.6, -1.5, -4.4, 7, 8, 9}, Item{93, 0, 3.7, -0.6, -1.5, -4.4, 0, 0, 0}},
    {"3.8 AP 112 a", kAp, kMc, {112, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{112, 0, 3.7, 2.6, 1.5, 4.4, 0, 0, 0}},
    {"3.8 AP 112 b", kAp, kMc, {112, 2, 3.7, -0.6, -1.5, -4.4, 7, 8, 9}, Item{112, 0, 3.7, -0.6, -1.5, -4.4, 0, 0, 0}},
    {"3.8 AP 114 a", kAp, kMc, {114, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{114, 0, 3.7, 2.6, 1.5, 4.4, 0, 0, 0}},
    {"3.8 AP 114 b", kAp, kMc, {114, 2, 3.7, -0.6, -1.5, -4.4, 7, 8, 9}, Item{114, 0, 3.7, -0.6, -1.5, -4.4, 0, 0, 0}},
    {"3.8 AP 115 a", kAp, kMc, {115, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{115, 0, 3.7, 2.6, 1.5, 4.4, 0, 0, 0}},
    {"3.8 AP 115 b", kAp, kMc, {115, 2, 3.7, -0.6, -1.5, -4.4, 7, 8, 9}, Item{115, 0, 3.7, -0.6, -1.5, -4.4, 0, 0, 0}},
    {"3.8 AP 2000 a", kAp, kMc, {2000, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{2000, 0, 3.7, 2.6, 1.5, 4.4, 0, 0, 0}},
    {"3.8 AP 2000 b", kAp, kMc, {2000, 2, 3.7, -0.6, -1.5, -4.4, 7, 8, 9}, Item{2000, 0, 3.7, -0.6, -1.5, -4.4, 0, 0, 0}},
    {"3.8 AP 94 a", kAp, kMc, {94, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{94, 3, 3.7, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 179 a", kAp, kMc, {179, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{179, 3, 3.7, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 195 a", kAp, kMc, {195, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{195, 3, 3.7, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 201 a", kAp, kMc, {201, 3, 3.7, 2.6, 1.5, 4.4, kLat, kLon, 30}, Item{201, 3, 3.7, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 206 a", kAp, kMc, {206, 2, 3.7, 2.6, 1.5, 4.4, 7, 8, 9}, Item{206, 0, 3.7, 0, 1, 0, 0, 0, 0}},
    {"3.8 AP 206 b", kAp, kMc, {206, 2, 3.7, -0.6, -1.5, -4.4, 7, 8, 9}, Item{206, 0, 3.7, 0, 0, 0, 0, 0, 0}},
    // ArduPilot의 끝 값: 칸에 드는 가장 큰 수와 가장 작은 수는 값이 있고, 조금이라도 넘으면 없어요. 견주기 전에 float32로 바꿔요.
    {"3.8 AP 16 max", kAp, kMc, {16, 3, 65535, 0, 0, 0, kLat, kLon, 30}, Item{16, 3, 65535, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 16 min", kAp, kMc, {16, 3, 0, 0, 0, 0, kLat, kLon, 30}, Item{16, 3, 0, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 16 over", kAp, kMc, {16, 3, 65535.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 16 under", kAp, kMc, {16, 3, -0.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 19 max", kAp, kMc, {19, 3, 65535, 0, 0, 0, kLat, kLon, 30}, Item{19, 3, 65535, 0, 1, 0, kLat, kLon, 3000}},
    {"3.8 AP 19 min", kAp, kMc, {19, 3, 0, 0, 0, 0, kLat, kLon, 30}, Item{19, 3, 0, 0, 1, 0, kLat, kLon, 3000}},
    {"3.8 AP 19 over", kAp, kMc, {19, 3, 65535.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 19 under", kAp, kMc, {19, 3, -0.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 21 max", kAp, kMc, {21, 3, 65535, 0, 0, 0, kLat, kLon, 30}, Item{21, 3, 65535, 0, 0, 1, kLat, kLon, 3000}},
    {"3.8 AP 21 min", kAp, kMc, {21, 3, 0, 0, 0, 0, kLat, kLon, 30}, Item{21, 3, 0, 0, 0, 1, kLat, kLon, 3000}},
    {"3.8 AP 21 over", kAp, kMc, {21, 3, 65535.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 21 under", kAp, kMc, {21, 3, -0.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 22 max", kAp, kMc, {22, 3, 65535, 0, 0, 0, kLat, kLon, 30}, Item{22, 3, 65535, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 22 min", kAp, kMc, {22, 3, 0, 0, 0, 0, kLat, kLon, 30}, Item{22, 3, 0, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 22 over", kAp, kMc, {22, 3, 65535.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 22 under", kAp, kMc, {22, 3, -0.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 85 max", kAp, kMc, {85, 3, 65535, 0, 0, 0, kLat, kLon, 30}, Item{85, 3, 65535, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 85 min", kAp, kMc, {85, 3, 0, 0, 0, 0, kLat, kLon, 30}, Item{85, 3, 0, 0, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 85 over", kAp, kMc, {85, 3, 65535.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 85 under", kAp, kMc, {85, 3, -0.5, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 16 W max", kAp, kVt, {16, 3, -1, 255.5, 255.5, 0, kLat, kLon, 30}, Item{16, 3, 0, 255, 255, 0, kLat, kLon, 3000}},
    {"3.8 AP 16 W min", kAp, kVt, {16, 3, 65536, 0, -0.5, 0, kLat, kLon, 30}, Item{16, 3, 0, 0, 255, 0, kLat, kLon, 3000}},
    {"3.8 AP 16 W under", kAp, kVt, {16, 3, 0, -0.5, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 17 max", kAp, kMc, {17, 3, 0, 0, 65535, 0, kLat, kLon, 30}, Item{17, 3, 0, 0, 65535, 0, kLat, kLon, 3000}},
    {"3.8 AP 17 over", kAp, kMc, {17, 3, 0, 0, 65535.5, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 17 under", kAp, kMc, {17, 3, 0, 0, -65535.5, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 18 max", kAp, kMc, {18, 3, 255, 0, 2550, 0.5, kLat, kLon, 30}, Item{18, 3, 255, 0, 2550, 1, kLat, kLon, 3000}},
    {"3.8 AP 18 min", kAp, kMc, {18, 3, 0, 0, -2550, 0, kLat, kLon, 30}, Item{18, 3, 0, 0, -2550, 0, kLat, kLon, 3000}},
    {"3.8 AP 18 turns over", kAp, kMc, {18, 3, 255.5, 0, 50, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 18 radius over", kAp, kMc, {18, 3, 2, 0, 2550.5, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 18 radius under", kAp, kMc, {18, 3, 2, 0, -2550.5, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 18 whole turns", kAp, kMc, {18, 3, 1.5, 0, 254.7, -1, kLat, kLon, 30}, Item{18, 3, 1, 0, 254, 0, kLat, kLon, 3000}},
    {"3.8 AP 18 three quarters", kAp, kMc, {18, 3, 0.75, 0, -255.5, 0, kLat, kLon, 30}, Item{18, 3, 0.75, 0, -250, 0, kLat, kLon, 3000}},
    {"3.8 AP 18 eighth", kAp, kMc, {18, 3, 0.125, 0, 50, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 18 below 0", kAp, kMc, {18, 3, -0.25, 0, 50, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 19 signs", kAp, kMc, {19, 3, 1, 0, -0.5, 0.5, kLat, kLon, 30}, Item{19, 3, 1, 0, -1, 1, kLat, kLon, 3000}},
    {"3.8 AP 31 max", kAp, kMc, {31, 3, 0, 65535, 0, 0, kLat, kLon, 30}, Item{31, 3, 0, 65535, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 31 min", kAp, kMc, {31, 3, 0, -65535, 0, 0, kLat, kLon, 30}, Item{31, 3, 0, -65535, 0, 0, kLat, kLon, 3000}},
    {"3.8 AP 31 over", kAp, kMc, {31, 3, 0, 65535.5, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 31 under", kAp, kMc, {31, 3, 0, -65535.5, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 AP 177 max", kAp, kMc, {177, 2, 65535, 32767, 0, 0, 7, 8, 9}, Item{177, 0, 65535, 32767, 0, 0, 0, 0, 0}},
    {"3.8 AP 177 min", kAp, kMc, {177, 2, 0, -1, 0, 0, 7, 8, 9}, Item{177, 0, 0, -1, 0, 0, 0, 0, 0}},
    {"3.8 AP 177 number over", kAp, kMc, {177, 2, 65535.5, 1, 0, 0, 7, 8, 9}, std::nullopt},
    {"3.8 AP 177 number under", kAp, kMc, {177, 2, -0.5, 1, 0, 0, 7, 8, 9}, std::nullopt},
    {"3.8 AP 177 repeat over", kAp, kMc, {177, 2, 2, 32767.5, 0, 0, 7, 8, 9}, std::nullopt},
    {"3.8 AP 177 repeat under", kAp, kMc, {177, 2, 2, -1.5, 0, 0, 7, 8, 9}, std::nullopt},
    {"3.8 AP 18 float32 first", kAp, kMc, {18, 3, 0.2500000001, 0, 2550.00001, 0, kLat, kLon, 30}, Item{18, 3, 0.25, 0, 2550, 0, kLat, kLon, 3000}},
    {"3.8 AP 206 above 0", kAp, kMc, {206, 2, 25, 0, 0.5, 0, 7, 8, 9}, Item{206, 0, 25, 0, 1, 0, 0, 0, 0}},
    // ArduPilot의 틀과 autocontinue: 자리 명령의 틀 2는 0이 되고 고도를 cm로 반올림하며, 틀 1은 그대로, 자리가 아니면 틀 0이에요.
    {"3.8 AP frame 2", kAp, kMc, {16, 2, 0, 0, 0, 0, 351591658, 1291611946, 1.15}, Item{16, 0, 0, 0, 0, 0, kLat, kLon, 115}},
    {"3.8 AP frame 2 half", kAp, kMc, {16, 2, 0, 0, 0, 0, 351591658, 1291611946, 0.125}, Item{16, 0, 0, 0, 0, 0, kLat, kLon, 13}},
    {"3.8 AP frame 1", kAp, kMc, {16, 1, 0, 0, 0, 0, 1, 2, 3, false}, Item{16, 1, 0, 0, 0, 0, 1, 2, 300}},
    {"3.8 AP plain frame 1", kAp, kMc, {178, 1, 1, 5, -1, 0, 7, 8, 9, false}, Item{178, 0, 1, 5, -1, 0, 0, 0, 0}},
    // PX4: 줄마다 네 칸이 모두 0이 아닌 수와 음수 기수, 기수의 반올림, 177의 끝 값, float32로 먼저 바꾸기, 틀 2인 자리 명령, 다른 틀, autocontinue예요.
    {"3.8 PX4 16 a", kPx4, kMc, {16, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{16, 3, 3.7, 2.6, 0, 355.6, kLat, kLon, 30}},
    {"3.8 PX4 16 b", kPx4, kMc, {16, 3, 3.7, -2.6, -1.5, 0.5, kLat, kLon, 30}, Item{16, 3, 3.7, -2.6, 0, 0.5, kLat, kLon, 30}},
    {"3.8 PX4 17 a", kPx4, kMc, {17, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{17, 3, 0, 0, 1.5, 355.6, kLat, kLon, 30}},
    {"3.8 PX4 17 b", kPx4, kMc, {17, 3, 3.7, -2.6, -1.5, 0.5, kLat, kLon, 30}, Item{17, 3, 0, 0, -1.5, 0.5, kLat, kLon, 30}},
    {"3.8 PX4 19 a", kPx4, kMc, {19, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{19, 3, 3.7, 1, 1.5, 0, kLat, kLon, 30}},
    {"3.8 PX4 19 b", kPx4, kMc, {19, 3, 3.7, -2.6, -1.5, 0.5, kLat, kLon, 30}, Item{19, 3, 3.7, 0, -1.5, 1, kLat, kLon, 30}},
    {"3.8 PX4 19 c", kPx4, kMc, {19, 3, 3.7, 2.6, -1.5, -4.4, kLat, kLon, 30}, Item{19, 3, 3.7, 1, -1.5, 0, kLat, kLon, 30}},
    {"3.8 PX4 21 a", kPx4, kMc, {21, 3, 0, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{21, 3, 0, 2, 0, 355.6, kLat, kLon, 30}},
    {"3.8 PX4 21 b", kPx4, kMc, {21, 3, 0, -2.6, -1.5, 0.5, kLat, kLon, 30}, Item{21, 3, 0, -2, 0, 0.5, kLat, kLon, 30}},
    {"3.8 PX4 21 NaN", kPx4, kMc, {21, 3, N, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 PX4 21 float32 first", kPx4, kMc, {21, 3, 1e-50, 2.99999999999, 0, 0, kLat, kLon, 30}, Item{21, 3, 0, 3, 0, 0, kLat, kLon, 30}},
    {"3.8 PX4 21 below 0", kPx4, kMc, {21, 3, -1, 0, 0, 0, kLat, kLon, 30}, std::nullopt},
    {"3.8 PX4 22 a", kPx4, kMc, {22, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{22, 3, 0, 0, 0, 355.6, kLat, kLon, 30}},
    {"3.8 PX4 84 a", kPx4, kMc, {84, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{84, 3, 0, 0, 0, 355.6, kLat, kLon, 30}},
    {"3.8 PX4 85 a", kPx4, kMc, {85, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{85, 3, 0, 0, 0, 355.6, kLat, kLon, 30}},
    {"3.8 PX4 31 a", kPx4, kMc, {31, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{31, 3, 1, 2.6, 0, 0, kLat, kLon, 30}},
    {"3.8 PX4 31 b", kPx4, kMc, {31, 3, 3.7, -2.6, -1.5, 0.5, kLat, kLon, 30}, Item{31, 3, 1, -2.6, 0, 1, kLat, kLon, 30}},
    {"3.8 PX4 31 below 0", kPx4, kMc, {31, 3, -1, 0, 0, 0, kLat, kLon, 30}, Item{31, 3, 0, 0, 0, 0, kLat, kLon, 30}},
    {"3.8 PX4 80 a", kPx4, kMc, {80, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{80, 3, 0, 0, 0, 0, kLat, kLon, 30}},
    {"3.8 PX4 195 a", kPx4, kMc, {195, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{195, 3, 0, 0, 0, 0, kLat, kLon, 30}},
    {"3.8 PX4 201 a", kPx4, kMc, {201, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{201, 3, 0, 0, 0, 0, kLat, kLon, 30}},
    {"3.8 PX4 4501 a", kPx4, kMc, {4501, 3, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{4501, 3, 0, 0, 0, 0, kLat, kLon, 30}},
    {"3.8 PX4 heading 360", kPx4, kMc, {16, 3, 0, 0, 0, 360, kLat, kLon, 30}, Item{16, 3, 0, 0, 0, 0, kLat, kLon, 30}},
    {"3.8 PX4 heading half", kPx4, kMc, {16, 3, 0, 0, 0, 0.0625, kLat, kLon, 30}, Item{16, 3, 0, 0, 0, 0.063, kLat, kLon, 30}},
    {"3.8 PX4 heading float32 first", kPx4, kMc, {16, 3, 0, 0, 0, 123.4565, kLat, kLon, 30}, Item{16, 3, 0, 0, 0, 123.456, kLat, kLon, 30}},
    {"3.8 PX4 heading -720.5", kPx4, kMc, {16, 3, 0, 0, 0, -720.5, kLat, kLon, 30}, Item{16, 3, 0, 0, 0, 359.5, kLat, kLon, 30}},
    {"3.8 PX4 177 a", kPx4, kMc, {177, 2, 3.7, 2.6, 1.5, -4.4, 7, 8, 9}, Item{177, 2, 3, 2, 1.5, -4.4, 7, 8, 9}},
    {"3.8 PX4 177 max", kPx4, kMc, {177, 2, 32767, 65535, 0, 0, 7, 8, 9}, Item{177, 2, 32767, 65535, 0, 0, 7, 8, 9}},
    {"3.8 PX4 177 float32 first", kPx4, kMc, {177, 2, 32767.0001, 65535.001, 0, 0, 7, 8, 9}, Item{177, 2, 32767, 65535, 0, 0, 7, 8, 9}},
    {"3.8 PX4 177 min", kPx4, kMc, {177, 2, 0, 0, 0, 0, 7, 8, 9}, Item{177, 2, 0, 0, 0, 0, 7, 8, 9}},
    {"3.8 PX4 177 number over", kPx4, kMc, {177, 2, 32767.5, 1, 0, 0, 7, 8, 9}, std::nullopt},
    {"3.8 PX4 177 number under", kPx4, kMc, {177, 2, -0.5, 1, 0, 0, 7, 8, 9}, std::nullopt},
    {"3.8 PX4 177 repeat over", kPx4, kMc, {177, 2, 1, 65535.5, 0, 0, 7, 8, 9}, std::nullopt},
    {"3.8 PX4 177 repeat under", kPx4, kMc, {177, 2, 1, -0.5, 0, 0, 7, 8, 9}, std::nullopt},
    {"3.8 PX4 178 a", kPx4, kMc, {178, 2, 3.7, 2.6, 1.5, -4.4, 7, 8, 9}, Item{178, 2, 3.7, 2.6, 1.5, -4.4, 7, 8, 9}},
    {"3.8 PX4 16 frame 2", kPx4, kMc, {16, 2, 3.7, 2.6, 1.5, -4.4, 7, 8, 9}, Item{16, 2, 3.7, 2.6, 1.5, -4.4, 7, 8, 9}},
    {"3.8 PX4 21 frame 2", kPx4, kMc, {21, 2, 3.7, 2.6, 1.5, -4.4, 7, 8, 9}, Item{21, 2, 3.7, 2.6, 1.5, -4.4, 7, 8, 9}},
    {"3.8 PX4 16 frame 0", kPx4, kMc, {16, 0, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{16, 0, 3.7, 2.6, 0, 355.6, kLat, kLon, 30}},
    {"3.8 PX4 16 frame 10", kPx4, kMc, {16, 10, 3.7, 2.6, 1.5, -4.4, kLat, kLon, 30}, Item{16, 10, 3.7, 2.6, 0, 355.6, kLat, kLon, 30}},
    {"3.8 PX4 178 frame 1", kPx4, kMc, {178, 1, 1, 5, -1, 0, 7, 8, 9}, std::nullopt},
    {"3.8 PX4 autocontinue", kPx4, kMc, {16, 3, 0, 0, 0, 0, kLat, kLon, 30, false}, Item{16, 3, 0, 0, 0, 0, kLat, kLon, 30, false}},
};
// ArduPilot 4.7.2 SITL에 보낸 것과 되읽은 것, 둘의 값이에요.
const Pair kPairs[] = {
    {"m1", kMc, {16, 3, 5.7, 0, 0, N, kPairLat, kPairLon, 30}, {16, 3, 5, 0, 0, 0, kPairLat, kPairLon, 30}, {16, 3, 5, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m2", kMc, {16, 5, 0, 0, 0, N, kPairLat, kPairLon, 30}, {16, 0, 0, 0, 0, 0, kPairLat, kPairLon, 30}, {16, 0, 0, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m3", kMc, {16, 6, 0, 0, 0, N, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 0, 0, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m4", kMc, {16, 11, 0, 0, 0, N, kPairLat, kPairLon, 30}, {16, 10, 0, 0, 0, 0, kPairLat, kPairLon, 30}, {16, 10, 0, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m5", kMc, {16, 10, 0, 0, 0, N, kPairLat, kPairLon, 30}, {16, 10, 0, 0, 0, 0, kPairLat, kPairLon, 30}, {16, 10, 0, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m6", kMc, {16, 0, 0, 0, 0, N, kPairLat, kPairLon, 30}, {16, 0, 0, 0, 0, 0, kPairLat, kPairLon, 30}, {16, 0, 0, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m7", kMc, {16, 3, 0, 0, 0, 90, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 0, 0, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m8", kOther, {16, 3, 5.7, 0, 0, N, kPairLat, kPairLon, 30}, {16, 3, 5, 0, 0, 0, kPairLat, kPairLon, 30}, {16, 3, 5, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m9", kFw, {16, 3, 5.7, 0, 0, N, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 0, 0, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m10", kFw, {16, 3, 0, 10.6, 0, N, kPairLat, kPairLon, 30}, {16, 3, 0, 10, 0, 0, kPairLat, kPairLon, 30}, {16, 3, 0, 10, 0, 0, kPairLat, kPairLon, 3000}},
    {"m11", kFw, {16, 3, 0, 300, 0, N, kPairLat, kPairLon, 30}, {16, 3, 0, 255, 0, 0, kPairLat, kPairLon, 30}, {16, 3, 0, 255, 0, 0, kPairLat, kPairLon, 3000}},
    {"m12", kFw, {16, 3, 0, 0, -5, N, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 255, 0, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 255, 0, kPairLat, kPairLon, 3000}},
    {"m13", kVt, {16, 3, 0, 0, 300, N, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 255, 0, kPairLat, kPairLon, 30}, {16, 3, 0, 0, 255, 0, kPairLat, kPairLon, 3000}},
    {"m14", kMc, {17, 3, 0, 0, -30.5, N, kPairLat, kPairLon, 30}, {17, 3, 0, 0, -30, 0, kPairLat, kPairLon, 30}, {17, 3, 0, 0, -30, 0, kPairLat, kPairLon, 3000}},
    {"m15", kMc, {18, 3, 2.5, 0, 50, 0, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 50, 0, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 50, 0, kPairLat, kPairLon, 3000}},
    {"m16", kMc, {18, 3, 0.25, 0, 50, 0, kPairLat, kPairLon, 30}, {18, 3, 0.25, 0, 50, 0, kPairLat, kPairLon, 30}, {18, 3, 0.25, 0, 50, 0, kPairLat, kPairLon, 3000}},
    {"m17", kMc, {18, 3, 2, 0, 259, 0, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 250, 0, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 250, 0, kPairLat, kPairLon, 3000}},
    {"m18", kMc, {18, 3, 2, 0, 256, 0, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 250, 0, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 250, 0, kPairLat, kPairLon, 3000}},
    {"m19", kMc, {18, 3, 2, 1, 50, 0, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 50, 0, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 50, 0, kPairLat, kPairLon, 3000}},
    {"m20", kMc, {18, 3, 2, 0, 50, 1, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 50, 1, kPairLat, kPairLon, 30}, {18, 3, 2, 0, 50, 1, kPairLat, kPairLon, 3000}},
    {"m21", kMc, {19, 3, 3.7, 0, 0, 0, kPairLat, kPairLon, 30}, {19, 3, 3, 0, 1, 0, kPairLat, kPairLon, 30}, {19, 3, 3, 0, 1, 0, kPairLat, kPairLon, 3000}},
    {"m22", kFw, {19, 3, 5, 0, -60, 0, kPairLat, kPairLon, 30}, {19, 3, 5, 0, -1, 0, kPairLat, kPairLon, 30}, {19, 3, 5, 0, -1, 0, kPairLat, kPairLon, 3000}},
    {"m23", kMc, {19, 3, 5, 0, 0, 1, kPairLat, kPairLon, 30}, {19, 3, 5, 0, 1, 1, kPairLat, kPairLon, 30}, {19, 3, 5, 0, 1, 1, kPairLat, kPairLon, 3000}},
    {"m24", kMc, {20, 3, 0, 0, 0, 0, kPairLat, kPairLon, 30}, {20, 0, 0, 0, 0, 0, 0, 0, 0}, {20, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"m25", kMc, {20, 2, 1, 0, 0, 0, 0, 0, 0}, {20, 0, 0, 0, 0, 0, 0, 0, 0}, {20, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"m26", kMc, {21, 3, 25.6, 0, 0, N, kPairLat, kPairLon, 0}, {21, 3, 25, 0, 0, 1, kPairLat, kPairLon, 0}, {21, 3, 25, 0, 0, 1, kPairLat, kPairLon, 0}},
    {"m27", kMc, {21, 3, 0, 2, 0, N, kPairLat, kPairLon, 0}, {21, 3, 0, 0, 0, 1, kPairLat, kPairLon, 0}, {21, 3, 0, 0, 0, 1, kPairLat, kPairLon, 0}},
    {"m28", kMc, {21, 3, 0, 0, 0, N, kPairLat, kPairLon, 5.5}, {21, 3, 0, 0, 0, 1, kPairLat, kPairLon, 5.5}, {21, 3, 0, 0, 0, 1, kPairLat, kPairLon, 550}},
    {"m29", kFw, {22, 3, 15.5, 0, 0, N, kPairLat, kPairLon, 30}, {22, 3, 15, 0, 0, 0, kPairLat, kPairLon, 30}, {22, 3, 15, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m30", kMc, {22, 3, 0, 0, 0, N, kPairLat, kPairLon, 20.25}, {22, 3, 0, 0, 0, 0, kPairLat, kPairLon, 20.25}, {22, 3, 0, 0, 0, 0, kPairLat, kPairLon, 2025}},
    {"m31", kFw, {31, 3, 1, 60, 0, 1, kPairLat, kPairLon, 30}, {31, 3, 0, 60, 0, 1, kPairLat, kPairLon, 30}, {31, 3, 0, 60, 0, 1, kPairLat, kPairLon, 3000}},
    {"m32", kFw, {31, 3, 0, 300.5, 0, 0, kPairLat, kPairLon, 30}, {31, 3, 0, 300, 0, 0, kPairLat, kPairLon, 30}, {31, 3, 0, 300, 0, 0, kPairLat, kPairLon, 3000}},
    {"m33", kVt, {84, 3, 0, 0, 0, N, kPairLat, kPairLon, 30}, {84, 3, 0, 0, 0, 0, kPairLat, kPairLon, 30}, {84, 3, 0, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m34", kVt, {85, 3, 1, 0, 0, N, kPairLat, kPairLon, 0}, {85, 3, 1, 0, 0, 0, kPairLat, kPairLon, 0}, {85, 3, 1, 0, 0, 0, kPairLat, kPairLon, 0}},
    {"m35", kVt, {85, 3, 0, 0, 30, N, kPairLat, kPairLon, 0}, {85, 3, 0, 0, 0, 0, kPairLat, kPairLon, 0}, {85, 3, 0, 0, 0, 0, kPairLat, kPairLon, 0}},
    {"m36", kMc, {93, 2, 5.7, -1, -1, -1, 0, 0, 0}, {93, 0, 5.7, -1, -1, -1, 0, 0, 0}, {93, 0, 5.7, -1, -1, -1, 0, 0, 0}},
    {"m37", kMc, {94, 3, 5.5, 0, 0, 0, kPairLat, kPairLon, 30}, {94, 3, 5.5, 0, 0, 0, kPairLat, kPairLon, 30}, {94, 3, 5.5, 0, 0, 0, kPairLat, kPairLon, 3000}},
    {"m38", kMc, {112, 2, 5.5, 0, 0, 0, 0, 0, 0}, {112, 0, 5.5, 0, 0, 0, 0, 0, 0}, {112, 0, 5.5, 0, 0, 0, 0, 0, 0}},
    {"m39", kMc, {114, 2, 30.5, 0, 0, 0, 0, 0, 0}, {114, 0, 30.5, 0, 0, 0, 0, 0, 0}, {114, 0, 30.5, 0, 0, 0, 0, 0, 0}},
    {"m40", kMc, {115, 2, 90, 0, 0, 0, 0, 0, 0}, {115, 0, 90, 0, 0, 0, 0, 0, 0}, {115, 0, 90, 0, 0, 0, 0, 0, 0}},
    {"m41", kMc, {177, 2, 1, 1.6, 0, 0, 0, 0, 0}, {177, 0, 1, 1, 0, 0, 0, 0, 0}, {177, 0, 1, 1, 0, 0, 0, 0, 0}},
    {"m42", kMc, {177, 2, 1, -1, 0, 0, 0, 0, 0}, {177, 0, 1, -1, 0, 0, 0, 0, 0}, {177, 0, 1, -1, 0, 0, 0, 0, 0}},
    {"m43", kMc, {178, 2, 1, 5.333, -1, 0, 0, 0, 0}, {178, 0, 1, 5.333, -1, 0, 0, 0, 0}, {178, 0, 1, 5.333, -1, 0, 0, 0, 0}},
    {"m44", kMc, {178, 2, 1, 5, -1, 1, 0, 0, 0}, {178, 0, 1, 5, -1, 0, 0, 0, 0}, {178, 0, 1, 5, -1, 0, 0, 0, 0}},
    {"m45", kMc, {178, 3, 1, 5, -1, 0, 0, 0, 0}, {178, 0, 1, 5, -1, 0, 0, 0, 0}, {178, 0, 1, 5, -1, 0, 0, 0, 0}},
    {"m46", kMc, {179, 3, 0, 0, 0, 0, kPairLat, kPairLon, 5}, {179, 3, 0, 0, 0, 0, kPairLat, kPairLon, 5}, {179, 3, 0, 0, 0, 0, kPairLat, kPairLon, 500}},
    {"m47", kMc, {179, 2, 1, 0, 0, 0, 0, 0, 0}, {179, 0, 1, 0, 0, 0, 0, 0, 0}, {179, 0, 1, 0, 0, 0, 0, 0, 0}},
    {"m48", kFw, {189, 2, 0, 0, 0, 0, 0, 0, 0}, {189, 0, 0, 0, 0, 0, 0, 0, 0}, {189, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"m49", kFw, {189, 3, 0, 0, 0, 0, kPairLat, kPairLon, 15}, {189, 3, 0, 0, 0, 0, kPairLat, kPairLon, 15}, {189, 3, 0, 0, 0, 0, kPairLat, kPairLon, 1500}},
    {"m50", kMc, {195, 3, 1, 0, 0, 0, kPairLat, kPairLon, 10}, {195, 3, 1, 0, 0, 0, kPairLat, kPairLon, 10}, {195, 3, 1, 0, 0, 0, kPairLat, kPairLon, 1000}},
    {"m51", kMc, {197, 2, 0, 0, 0, 0, 0, 0, 0}, {197, 0, 0, 0, 0, 0, 0, 0, 0}, {197, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"m52", kMc, {201, 3, 3, 0, 0, 0, kPairLat, kPairLon, 10}, {201, 3, 3, 0, 0, 0, kPairLat, kPairLon, 10}, {201, 3, 3, 0, 0, 0, kPairLat, kPairLon, 1000}},
    {"m53", kMc, {206, 2, 25.6, 0, 0, 0, 0, 0, 0}, {206, 0, 25.6, 0, 0, 0, 0, 0, 0}, {206, 0, 25.6, 0, 0, 0, 0, 0, 0}},
    {"m54", kMc, {206, 2, 25, -1, 1, 0, 0, 0, 0}, {206, 0, 25, 0, 1, 0, 0, 0, 0}, {206, 0, 25, 0, 1, 0, 0, 0, 0}},
    {"m55", kMc, {2000, 2, 0, 2, 5, 7, 0, 0, 0}, {2000, 0, 0, 2, 5, 7, 0, 0, 0}, {2000, 0, 0, 2, 5, 7, 0, 0, 0}},
    {"m56", kMc, {2001, 2, 0, 0, 0, 0, 0, 0, 0}, {2001, 0, 0, 0, 0, 0, 0, 0, 0}, {2001, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"m57", kMc, {2501, 2, 0, 0, 0, 0, 0, 0, 0}, {2501, 0, 0, 0, 0, 0, 0, 0, 0}, {2501, 0, 0, 0, 0, 0, 0, 0, 0}},
};
}
class MissionRulesValuesTest : public QObject {
    Q_OBJECT
private slots:
    void test_T3_normalised_data() { addRows(kValues); }
    /** T3 n1~n96과 §3.8의 나머지 칸: 같음 비교용 값은 기체가 저장했다가 되돌려 줄 값이고, 표 밖이거나 칸에 들어가지 않으면 없어요. */
    void test_T3_normalised()
    {
        QFETCH(int, index);
        const auto& row = kValues[index];
        const auto& rules = rulesOf(row.autopilot);
        const auto got = rules.normalised(row.vehicleClass, rules.wireForm(row.item));
        QCOMPARE(got.has_value(), row.want.has_value());
        if (got) QVERIFY2(sameValue(*got, *row.want, kTolerance), qPrintable(text(*got)));
    }
    /** T3 §3.8: 0~65535의 명령 가운데 값이 있는 것이에요. ArduPilot은 표의 명령뿐이고 PX4는 모두이며, 모르는 종류와 범용은 없어요. */
    void test_T3_normalised_commands()
    {
        const Numbers table{16, 17, 18, 19, 20, 21, 22, 31, 84, 85, 93, 94, 112, 114, 115, 177, 178, 179, 189, 195, 197, 201, 206,
                            2000, 2001, 2501};
        for (const auto vehicleClass : kClasses) {
            const auto valued = [vehicleClass](std::uint8_t autopilot) {
                const auto& rules = rulesOf(autopilot);
                return commandsWhere([&](std::uint16_t command) {
                    return rules.normalised(vehicleClass, rules.wireForm({command, 3})).has_value();
                });
            };
            const bool known = vehicleClass != kUnknown;
            QCOMPARE(valued(kAp), known ? table : Numbers());
            QCOMPARE(valued(kPx4).size(), known ? 65536 : 0);
            QVERIFY(valued(kGeneric).isEmpty());
        }
    }
    /** T3 §3.8: 0~255의 모든 틀이에요. ArduPilot은 자리 명령의 틀 2와 자리 아닌 명령의 틀이 0이 되고, PX4는 전역 틀의 자리 명령과 틀 2만 값이 있어요. */
    void test_T3_normalised_frames()
    {
        for (int frame = 0; frame <= 255; ++frame) {
            for (const std::uint16_t command : {std::uint16_t(16), std::uint16_t(178)}) {
                const Item item{command, static_cast<std::uint8_t>(frame)};
                const auto ap = rulesOf(kAp).wireForm(item);
                const bool keeps = command == 16 && ap.frame != 2;
                QCOMPARE(int(rulesOf(kAp).normalised(kMc, ap).value().frame), keeps ? int(ap.frame) : 0);
                const auto px4 = rulesOf(kPx4).wireForm(item);
                const auto value = rulesOf(kPx4).normalised(kMc, px4);
                const bool valued = px4.frame == 2 || (command == 16 && QList{0, 3, 10}.contains(px4.frame));
                QCOMPARE(value.has_value(), valued);
                if (value) QCOMPARE(value->frame, px4.frame);
            }
        }
    }
    void test_T3_measured_pairs_data() { addRows(kPairs); }
    /** T3 m1~m57: ArduPilot 4.7.2 SITL에 보낸 것과 되읽은 것의 값이 서로 같고 표와 같아요. */
    void test_T3_measured_pairs()
    {
        QFETCH(int, index);
        const auto& row = kPairs[index];
        const auto& rules = rulesOf(kAp);
        const auto sent = rules.normalised(row.vehicleClass, rules.wireForm(row.sent));
        const auto received = rules.normalised(row.vehicleClass, rules.wireForm(rules.receivedForm(row.received)));
        QVERIFY(sent && received);
        QVERIFY2(sameValue(*sent, *received, kTolerance), qPrintable(text(*sent) + " / " + text(*received)));
        QVERIFY2(sameValue(*sent, row.want, kTolerance), qPrintable(text(*sent)));
        QVERIFY2(sameValue(*received, row.want, kTolerance), qPrintable(text(*received)));
    }
};
QTEST_GUILESS_MAIN(MissionRulesValuesTest)
#include "test_T3_mission_rules_values.moc"

// [0.8.0 2.5.5] specs/features/0.8.0-addon-code.md
// [0.0.1 T1] specs/features/0.0.1-shell.md
#pragma once
#include <kgc/ui/PanelRegistry.h>
#include <kgc/ui/Slots.h>
#include <kgc/ui/Navigator.h>
#include <kgc/ui/RuntimePanelRegistry.h>
#include <kgc/ui/ThemeSwitcher.h>
#include <QQmlEngine>

namespace kgc::ui {
/** 기능이 화면에 등록할 통로를 참조로 묶어요.
 * 입력: 등록부와 슬롯과 탐색기와 엔진, 둘째 쪽 등록부와 테마 전환기.
 * 출력: 참조 묶음.
 * 실패: 없음.
 */
struct UiRegistry {
    PanelRegistry& panels;
    TopbarSlot& topbar;
    StatusChipSlot& statusChips;
    RightTabSlot& rightTabs;
    MapLayerSlot& mapLayers;
    BottomActionSlot& bottomActions;
    Navigator& navigator;
    QQmlEngine& engine;
    RuntimePanelRegistry& runtimePanels;
    ThemeSwitcher& themes;
};
}

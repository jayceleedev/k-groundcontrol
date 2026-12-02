// [0.7.0 6.16 1.6] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionEditor.h>
namespace kgc::ui { struct UiRegistry; }
namespace kgc::mission {
/** 미션의 화면 기여를 등록하고 두 컨트롤러를 만들어요(앱 시작 때 한 번, Composition이 불러요).
 * 입력: 화면 등록부와 앱에 하나인 전역 편집기예요.
 * 출력: 상단바 미션 메뉴(mission.select, 순서 9, 묶음 5), 우 탭 mission(60), 지도 레이어 mission(27)·missionTools(80)를 등록하고,
 *       MissionEditController·MissionController를 만들어요(둘 다 편집기가 소유해요).
 * 실패: 같은 id의 상단바 항목·우 탭·지도 레이어를 다시 등록하는 것은 프로그래밍 오류예요(자리 표시 mission.select를 먼저 지워야 해요).
 * 흐름:
 * 1. TopbarSlot::registerItem — "mission.select"에 MissionSelect.qml을 둬요.
 * 2. RightTabSlot::registerTab — "mission" 탭(문맥 RightTab "미션")에 MissionTab.qml을 둬요.
 * 3. MapLayerSlot::registerLayer — "mission"(MissionLayer.qml)과 "missionTools"(MissionToolsLayer.qml)를 둬요.
 * 4. new MissionEditController(편집기, Navigator), new MissionController(편집기, TopbarSlot) — QML 싱글턴이 이 둘을 돌려줘요.
 */
void registerUi(kgc::ui::UiRegistry& registry, MissionEditor& editor);
}

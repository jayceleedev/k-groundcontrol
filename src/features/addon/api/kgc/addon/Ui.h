// [0.8.0 8.6] specs/features/0.8.0-addon-code.md
#pragma once
namespace kgc::ui { struct UiRegistry; }
namespace kgc::addon {
class AddonService;
/** 플러그인 화면을 앱 화면 등록부에 이어요.
 * 입력: 화면 등록부와 전역 플러그인 서비스예요. Composition이 start() 앞에 한 번 불러요.
 * 출력: 좌 메뉴 둘째 쪽(플러그인)·패널 창 공급자·아이콘 그림 공급자 addonIcon·AddonController를 둬요.
 * 실패: 없어요.
 * 흐름:
 * 1. AddonUiLink — 엔진이 생기기 전에 테마·번역·패널 연결을 걸어요.
 * 2. QQmlEngine::addImageProvider — 앱 엔진에 아이콘 그림 공급자 addonIcon을 달아요.
 * 3. RuntimePanelRegistry::setPage — 플러그인 쪽의 이름·아이콘·머리줄·빈 쪽을 둬요.
 * 4. RuntimePanelRegistry::setProvider — 가운데 패널 창을 AddonPanels가 내주게 해요.
 * 5. AddonController — 앱 엔진의 형 있는 싱글턴을 만들어요.
 */
void registerUi(kgc::ui::UiRegistry& registry, AddonService& service);
}

# K-GroundControl 기반 문서 (BASE)

- 상태: **승인됨 (2026-10-24, 사용자)** — 초안 7, 설계 검토 6회(마지막 pass). 이후 변경은 사실 고치기만 하고 알리며, 구조 결정을 바꾸는 것은 다시 승인
- 이 문서가 정하는 것: **무엇을 어떻게 구분해서 어디에 두는가.** 모듈의 모양과 경계, 설정·상태·고정값·공통 함수·저장소·주기 작업·서비스·입출력의 자리, 로그·오류·알림의 규칙, 그것을 지키는 자동 검사. 기능이 무엇을 하는지는 `specs/REQUIREMENTS.md`와 `specs/features/`가 정한다.
- 이 문서가 승인되기 전에는 기능 스펙을 쓰지 않는다. 기능 스펙의 "기반" 절은 이 문서의 이름을 그대로 쓴다. 구현 중에 여기 없는 자리가 필요해지면 만들지 않고 이 문서로 돌아온다.
- **문서의 권위**: BASE가 원본이고, 저장소 루트 `AGENTS.md`(구현자용, 영어)는 그 번역이다. 어긋나면 BASE를 따른다. 구현자(D12)가 이 문서만 읽고도 같은 구조를 세울 수 있게 **다른 판이나 문서를 참조하지 않고** 쓴다.
- **요구사항과의 관계**: 요구사항 R-N6의 "층 0~4"를 모듈러 모놀리스로 구체화한다(§1.2). R-N6·R-N2의 문구 개정은 승인 사항 §17-9.

## 1. 구조의 이름 — 모듈러 모놀리스

실행 파일은 하나(K-GroundControl)이고, 안은 **경계가 분명한 모듈**로 나뉘며, 모듈끼리는 **공개 인터페이스(`api/`)로만** 말한다.

| 종류 | 뜻 | 자리 | 의존 |
|---|---|---|---|
| **바탕 모듈(platform)** | 모든 기능이 쓰는 바탕. 기능을 모른다. 넷이 층을 이룬다: `app`(0) < `comm`(1) < `vehicle`(2) < `ui`(2.5) | `src/platform/<이름>/` | 아래층만 |
| **기능 모듈(feature)** | 기능 하나 = 모듈 하나. 로직(`internal/`)과 화면(`ui/`)을 함께 갖는다 | `src/features/<id>/` | 바탕 넷 + 순위표(§3.2)에서 **더 아래 순위**인 기능의 `api/` |
| **조립(main)** | 모듈을 하나로 묶는 얇은 껍데기. 로직 없음 | `src/main/` | 전부 |

**경계는 두 겹으로 지킨다.**
- **컴파일러**: 모듈마다 CMake 정적 라이브러리 타깃 하나. `target_include_directories`에 **`api/`만 PUBLIC**, `internal/`·`ui/`는 PRIVATE. include 형식은 **`<kgc/<모듈 경로>/X.h>`**(`api/kgc/<모듈 경로>/`에 둔다). 바탕 하위 영역은 부모 경로를 잇는다: `<kgc/vehicle/firmware/FirmwarePlugin.h>`, `<kgc/comm/mavlink/Mavlink.h>`. 다른 모듈의 `internal/`은 꺾쇠 include로는 닿지 않는다.
- **검사(§14)**: 컴파일러가 못 보는 것 — `..`가 든 상대 경로 include(금지), `api/` 헤더가 `internal/`을 include하는 것(금지: api는 pimpl 또는 인터페이스+팩토리), **모듈 그래프의 순환**(CMake는 정적 라이브러리 순환을 허용하므로 각 `CMakeLists.txt`의 `target_link_libraries` 텍스트로 순위표와 대조), QML `import` 방향.

### 1.1 첫째 원칙 — 부분만 보고 고칠 수 있다 (R-N1~N7)

| # | 원칙 | 코드에서의 뜻 |
|---|---|---|
| 1 | 모듈 = 폴더 하나 | 밖에서 쓰는 것은 `api/`에만. 내부는 `internal/`(기능 모듈은 `ui/`도) |
| 2 | 모듈마다 자기 설명서 | 폴더 안 `MODULE.md`(§12). `api/`나 모듈 간 의존이 바뀐 커밋에서 함께 고친다(R-N2를 이렇게 좁힘 — §17-9) |
| 3 | 공유 상태는 주인 하나 | 묶음마다 주인 하나(§5). 나머지는 읽기만 |
| 4 | 펌웨어 차이는 한 계층 | `platform/vehicle/firmware/`가 **데이터와 순수 함수**로 내놓고(§8), 단계 실행은 `vehicle/command`의 `StepRunner`, 무엇을 언제 실행할지는 기능 모듈. 전송 방식별 절차는 기능 모듈의 `internal/paths/<방식>/`(§8.1) |
| 5 | 크기 상한 | 파일 **400줄**, 함수 **60줄**, QML **300줄**(물리 줄, 빈 줄·주석 포함). 제3자·생성 코드 제외 |
| 6 | 의존은 한 방향 | 바탕: app < comm < vehicle < ui. 기능: 순위표 아래로만(줄을 건너뛰어 아래로 가는 것은 허용, 같은 순위끼리는 금지). 기능 안: `ui/` → `internal/` → `api/`. 아래가 위에 알릴 때는 Qt 시그널·상태·**기여 등록**(§9.8)·`Navigator`(이름으로 열기) |
| 7 | 이름은 용어집에서 | §13의 낱말만. 새 낱말은 용어집에 먼저 |

### 1.2 요구사항 층과의 대응

| 요구사항 R-N6 | 이 문서 |
|---|---|
| 0층 앱 기반 | `platform/app` |
| 1층 통신 | `platform/comm` |
| 2층 기체 모델 | `platform/vehicle` |
| (요구사항에 없던 층) 화면 바탕 | `platform/ui` — 테마·공용 부품·패널 등록부·슬롯·Navigator |
| 3층 기체 서비스 | 각 기능 모듈의 `internal/` |
| 4층 화면 | 각 기능 모듈의 `ui/` + `features/shell` |

## 2. 기술 기반 (D3·D4·R-N18; §17-1~2 확정)

- 언어 **C++23**(`std::expected`). GCC 13+, MSVC 2022 17.8+(CMake가 `/std:c++latest`로 넘긴다).
- Qt 6.12 LTS. 층별로 쓸 수 있는 Qt 모듈: `app` Core·Network·Sql·Positioning·TextToSpeech(`app/net`만 Qml 더함 — 플러그인 엔진의 네트워크 공장, 0.8.0) / `comm` + SerialPort / `vehicle` 추가 없음 / `platform/ui` + Quick·Qml·QuickControls·QuickEffects·Graphs·Svg / 기능 모듈 + Location·Multimedia·Graphs·Quick3D(필요한 기능만). Qt 비공개 API(`Qt6::LocationPrivate`, `*_p.h`)는 `features/map/internal/geoservice/`만, 그리고 QtQuick의 단축키 판정 이름 셋(`qt_quick_shortcut_context_matcher`·`qt_quick_set_shortcut_context_matcher`·`QQuickShortcutContext`; 앞의 두 함수는 헤더 없이 선언)은 `features/addon/internal/`의 한 파일만(검사 `qt_private`, 0.8.0). Qt를 올리면 지도와 기둥 식(Qt 카메라 모형: 초점 거리 H/(2·tan(시야각/2)), 카메라 거리, 기울기 축 — `TiltMath`)을, 그리고 단축키 판정 함수가 아직 내보내지는지와 Controls가 그것을 덮어쓰는 차례를 다시 확인한다(0.6.1 스펙 §8 T1 벡터를 새 Qt의 투영 행렬과 대조). GPL-3.0이라 모듈 제한 없음.
- 빌드 CMake ≥ 3.28 + Ninja, `CMakePresets.json`(linux-debug·linux-release·windows-release). Qt는 aqtinstall 패치 버전 고정, C/C++ 의존과 자원 꾸러미(아이콘 Tabler Icons 3.49.0, npm 꾸러미 URL + SHA-256)는 CPM(태그·체크섬 고정), vcpkg 안 씀. 제3자 코드는 CPM 캐시에 두고 모든 검사에서 제외.
- MAVLink: `mavlink/c_library_v2` CPM 커밋 고정, 방언 **ardupilotmega**(common 포함). include는 `<kgc/comm/mavlink/Mavlink.h>` **한 곳**을 통해서만(설정 매크로 뒤 include). 메시지 정보 표(`MAVLINK_USE_MESSAGE_INFO`)는 `comm/mavlink/internal/MessageInfo.cpp` 한 파일에서만 켠다(검사 `mavlink_include`, 0.8.0). 허용: `comm`·`vehicle`·기능 `internal/`. 금지: `app`, `platform/ui`, 모든 `ui/`. PX4 이벤트 해석은 libevents(CPM).
- QML 모듈: 바탕 `Kgc.Ui`, 기능마다 `Kgc.<Id>`(`qt_add_qml_module`, STATIC). `src/main`이 `Q_IMPORT_QML_PLUGIN`으로 전부 링크하고 `Composition`이 기능마다 `registerUi(uiRegistry, <그 모듈의 전역 서비스>)`(전역 부분이 없는 기체별 모듈 — `vehicleInfo`·`preflight` — 은 `registerUi(uiRegistry)`, 활성 기체를 보는 모듈은 `registerUi(uiRegistry, VehicleRegistry&)`; 이것도 앱 시작 때 한 번 부르고, 컨트롤러는 그 안에서 만들어 활성 기체에 다시 묶는다 — §3.1 얻는 법. 혼합 모듈은 그 전역 서비스를 넘긴다; 선언은 그 모듈 `api/kgc/<id>/Ui.h`; `kgc::ui::UiRegistry`는 PanelRegistry·슬롯 다섯·Navigator·QQmlEngine·`RuntimePanelRegistry`·`ThemeSwitcher`(0.8.0)·`CellContentRegistry`(0.8.3)를 묶은 참조 묶음)를 **직접 호출**한다(정적 초기화 객체에 기대지 않는다 — 링커가 버린다).
- 네임스페이스는 모듈 경로를 따른다: `kgc::app`, `kgc::comm::mavlink`, `kgc::vehicle::firmware`, `kgc::esc`, `kgc::tracker`.
- 버전은 `CMakeLists.txt`의 `project(VERSION)` 한 곳. 정보 창·로그·산출물 이름이 읽는다. `0.0.1`부터.

## 3. 폴더

```
k-groundcontrol/
├─ CMakeLists.txt  CMakePresets.json  cmake/(CPM, deploy, notices/extra.json)
├─ src/
│  ├─ platform/
│  │  ├─ app/       0   boot settings secrets paths store scheduler job net log(LogSink LogFeed) errors notify i18n units geo crc util
│  │  ├─ comm/      1   links(serial udp tcp mock) rawport(ByteStream RawPort PortRegistry PortLease) mavlink(parser channel signing codec) espflash(ESP 시리얼 부트로더 클라이언트) tlog joystick
│  │  ├─ vehicle/   2   registry Vehicle states firmware(px4 ardupilot generic) outbound(VehicleSender) safety(ArmGuard WorkLock ArmedPolicy RebootWindow JobArmWatch) command(CommandQueue StepRunner)
│  │  └─ ui/        2.5 Theme themes(ThemeBase + 테마 파일) components(§9.7 목록) ThemeSwitcher(resolveTheme) UiSettingValues PanelRegistry SlotModel Slots(Topbar StatusChip RightTab MapLayer BottomAction) WindowPlacement Navigator RuntimePanelRegistry PanelProvider CellContentRegistry CellProvider RuntimeWindowHost EngineGuard UiValues
│  ├─ features/<id>/   api/kgc/<id>/  internal/  ui/  CMakeLists.txt  MODULE.md
│  └─ main/            main.cpp Composition.cpp
├─ tracker/            ESP32 스케치 + protocol/ 공용 헤더 (§11)
├─ firmware/tracker/<변종>/   CI가 넣는 트래커 이미지
├─ i18n/  resources/(qrc icons/icons.txt silhouettes data/<이름>/)  cmake/icons/Icons.cmake  tools/check/(+hooks/ requirements.txt)  tests/  docs/(+`plugins/` 플러그인 개발자 문서, 0.8.0)  examples/(예시 플러그인 — 빌드·`tools/check`·배포 밖, 0.8.0)  specs/
├─ cmake/gen/SettingsGen.cmake   설정 접근자 생성기(CMake 스크립트, 빌드 의존에 Python 없음)
├─ .github/(workflows/ ISSUE_TEMPLATE/)  AGENTS.md  LICENSE  PLUGIN-EXCEPTION.md(플러그인 라이선스 예외, GPL-3.0 §7)  README.md   (THIRD_PARTY_NOTICES.md는 빌드가 만들어 산출물에 넣음 §15)
└─ .pm/   (gitignore)
```

- 바탕 모듈의 하위 영역(`comm/mavlink`, `vehicle/firmware` 등)은 **각각 타깃 하나·`api/` 하나·`MODULE.md` 하나·네임스페이스 하나**. CMake 타깃 이름은 경로를 `_`로 이은 `kgc_<경로>`(`kgc_app_log`, `kgc_comm_mavlink`, `kgc_ui`, 기능은 `kgc_<id>`), 조립은 `kgc_composition`, 실행 파일은 `KGroundControl`. 헤더만 있는 모듈은 INTERFACE 타깃. `ModuleId` 형은 `app/errors`의 `ErrorCode.h`에 있으므로 모든 모듈은 `kgc_app_errors`에 기댄다. 같은 바탕 안의 순서는 그 바탕 모듈 `MODULE.md`가 적는다.
- 모듈 폴더 안: `api/kgc/<id>/`(공개 헤더 — `<Id>Service.h`, `<Id>States.h`, `Errors.h`, `ModuleId.h`; 생성 `Settings.h`는 빌드 폴더 §4), `internal/`(로직, `Constants.h`, `Events.h`, `settings/<id>.settings.json`, `paths/`), `ui/`(`<Id>Panel.qml`, `<Id>Controller.{h,cpp}`, `register.cpp`), `CMakeLists.txt`, `MODULE.md`. 바탕 모듈과 화면 없는 기능은 `ui/`가 없다. 그 버전에 로직이 없는 기능 모듈은 `internal/`이 없어도 된다(`api/`·`ui/`·`MODULE.md`만; 0.0.4).

### 3.1 기능 모듈 표 — id · 수명 · 보이는 곳

| id | 한국어 | 수명 | 보이는 곳 | 요구 |
|---|---|---|---|---|
| `shell` | 틀 | 전역 | 메인 창(기준 1920×900, 최소는 화면 가용 영역과 작은 쪽, 그 아래선 축소 배치), 상단·좌·우·하단 바의 틀, 슬롯 배치. 앱 아이콘 → `Navigator.open("appSettings","about")` | R-N24 |
| `notify` | 알림 화면 | 전역 | 상단 벨·목록·토스트·TTS 호출 | §10 |
| `ai` | AI 세팅 | 전역 패널 + 기체별 서비스 | 상단 오른쪽 아이콘·패널, 첫 사용 동의 | R-D4~D8, R-N23 |
| `reference` | 참고 | 전역 | 좌 메뉴 16, 사이트 소개와 바로가기(0.0.4 §16) | 사용자 지시 2026-10-30 |
| `appSettings` | 앱 설정 | 전역 | 좌 메뉴 17, **정보 창**(버전·라이선스·고지·소스) | R-N16·17·22 |
| `addon` | 플러그인(사용자가 넣는 QML) | 전역 | 좌 메뉴 맨 위 전환 칸의 둘째 쪽 '플러그인'과 그 목록, 가운데 플러그인 패널, 앱 설정 '플러그인' 범주, 지도 도형·플러그인 알림 레이어(0.8.1), 플러그인 창과 세컨드 패널 칸(0.8.3) | R-D38, R-D39 |
| `uiGallery` | UI 부품 목록(개발 단계) | 전역 | 좌 메뉴 18(appSettings 뒤 구분선 다음) | R-N25 |
| `secondPanel` | 세컨드 패널 | 전역 | 하단바 오른쪽 단추, 별도 창(칸 배치 최대 6, 칸마다 내용 고르기 — 0.8.3 플러그인 칸, 뒤에 앱 정보 부품) | R-N26, R-D39 |
| `analyze` | 인스펙터·콘솔·앱 로그 뷰어·진동 | 기체별 + 전역(앱 로그) | 좌 메뉴(나중 순서), 하단바 오른쪽 단추(앱 로그 창) | E3, C-55·57 |
| `link` | 연결 | 전역 | 상단 연결 옵션(포트·속도·연결) + 하단 기체 칩(링크 상태) + 연결 팝업. 저장된 링크 목록의 편집 화면은 `appSettings`가 갖고, 둘 다 바탕 `comm/links/LinkManager` api를 직접 쓴다(같은 순위라 서로 부르지 않음) | R-Q1, C-1~C-8 |
| `fly` | 비행 조작 | 기체별 | 상단바 조작 띠(슬롯), 여기로 가기(지도 누르기 창·목표 표식(3D에서 목표 고도 기둥)·선회 원 레이어) | R-Q4·R-Q5 |
| `mission` | 미션 | **전역 편집기**(`MissionEditor`: .plan 편집·저장, 기체 없이도) + **기체별** `MissionService`(전송·동기·현재 항목) | 지도 패널 편집 레이어(띠 포함), **우 사이드바 미션 탭**, 상단바 미션 선택·시작·WP 슬롯 | R-Q5(미션 실행)·R-Q7·R-Q8, R-N13 |
| `vehicleInfo` | 기체 정보 | 기체별 | 우 사이드바 계기 + 개요·상세·메시지 탭, 하단 센서 ✓/✕·배터리·RSSI 칩 | B2~B5, F-7, F-9 |
| `preflight` | 비행 전 점검 | 기체별 | 우 사이드바 점검 탭; 점검표 정의 `resources/data/preflight/` | F-46·47 |
| `logs` | 로그 분석 | 전역 뷰어 + 기체별 내려받기 | 좌 메뉴 11, 우 사이드바 로그 탭, tlog 재생 | E1·E2, C-12 |
| `layout` | 기체 구성도(+기체 종류) | 기체별 | 좌 메뉴 3 | 5.5절, S-34~37 |
| `sensors` | 센서 보정 | 기체별 | 좌 메뉴 4 | S-38~48 |
| `radio` | 조종기(+조이스틱 설정) | 기체별 | 좌 메뉴 5 | S-49~52 |
| `flightModes` | 비행 모드 | 기체별 | 좌 메뉴 6 | S-53·54 |
| `power` | 배터리·전원 | 기체별 | 좌 메뉴 7 | S-55~57 |
| `failsafe` | 안전·페일세이프 | 기체별 | 좌 메뉴 8 | S-62~64 |
| `motors` | 모터 시험 | 기체별 | 좌 메뉴 9 | S-58·59 |
| `tuning` | 튜닝 | 기체별 | 좌 메뉴 10 | S-65~68 |
| `fcFlash` | 펌웨어 세팅 | 전역 | 좌 메뉴 1 | R-Q10 |
| `sitl` | 시뮬레이션(ArduPilot SITL 받기·실행·연결) | 전역 | 좌 메뉴 2(fcFlash와 같은 묶음, 뒤에 구분선); 기체는 멀티콥터·헬리·비행기·쿼드플레인·로버 | 사용자 지시 2026-11-03 |
| `esc` | ESC 설정 | 전역 | 좌 메뉴 12 | 5.2절 |
| `elrs` | ELRS 설정 | 전역 | 좌 메뉴 13 | 5.3절 |
| `tracker` | 안테나 트래커 | 전역 | 좌 메뉴 14, 하단 칩, 지도 부채꼴 레이어 | 5.4절 |
| `map` | 지도 | 전역 | 지도 부품 `MapPane`(타일·축척·기체 아이콘·궤적·홈·기울이기(3D 단추 45° ↔ 위에서 보기, 3D에서 오른쪽 끌기 30~60°, 시야각 20°, 방위 없음 — 북쪽 위)·고도 기둥(`MapPole`, 기체·목표·미리 보기가 같이 씀)), 타일 받기·저장(`TileSource`·`TileStore`)과 지도 종류는 전역 하나; `shell`이 가운데 영역에 하나 놓는다. 펜스·랠리·ADS-B는 그리지 않는다(기여 레이어) | B10 |
| `video` | 영상 | 전역 | 지도 PiP 레이어 | B11 |
| `terrain` | 지형 | 전역 조회 + 기체별 응답(TERRAIN_REQUEST) | 지도 단면 레이어 | C6, F-56 |
| `gcsposition` | GCS GPS | 전역 | 하단 칩 | R-Q3, C-47 |
| `params` | 수동 기체 설정(파라미터) | 전역 재연결 + 기체별 `ParamService` | 좌 메뉴 15 | R-D1·D2, S-10~14 |
| `extras` | GeoTag·ADS-B·Remote ID·Flight Review·RTK/NTRIP·포워딩·서명·카메라·짐벌·사용자 동작·SiK | 기능 스펙 때 **각각 모듈로** 쪼갬 | — | E5, R-Q3·Q6·Q10 |

- **수명 규칙**: 전역 모듈은 `Composition`이 하나 만든다(앱 수명). 기체별 모듈은 Vehicle이 생길 때 `Composition`이 만들고 **부모를 Vehicle로** 둔다. **혼합 수명** 모듈은 전역 서비스와 기체별 서비스를 **따로** 두고(`LogsViewer` 전역 / `LogDownloadService::of(vehicle)`), 이름으로 구분한다.
- **얻는 법**: 기체별 서비스는 그 모듈 `api/`의 정적 조회 `XService::of(Vehicle*)`(내부는 Vehicle의 자식 검색). 컨트롤러는 `VehicleRegistry::activeChanged`에 **다시 묶는다**.

### 3.2 기능 순위표 (숫자가 클수록 아래; 의존은 아래로만, 줄 건너뛰기 허용, 같은 순위끼리 금지)

| 순위 | 기능 |
|---|---|
| 1 | `shell` |
| 2 | `notify` `ai` `appSettings` `reference` `analyze` `link` `uiGallery` `secondPanel` |
| 3 | `fly` `mission` `vehicleInfo` `preflight` `logs` `addon` |
| 4 | `layout` |
| 5 | `sensors` `radio` `flightModes` `power` `failsafe` `motors` `tuning` `fcFlash` `sitl` `esc` `elrs` `tracker` |
| 6 | `map` |
| 7 | `video` `terrain` `gcsposition` |
| 8 | `params` |
| 9 | `extras`(쪼개질 때 각 모듈의 순위를 기능 스펙이 정한다; 정하기 전에는 9) |
| — | 바탕(모든 기능보다 아래): `app`(0) < `comm`(1) < `vehicle`(2) < `platform/ui`(2.5) — 왼쪽이 더 아래 |

- 위가 아래의 `api/`를 쓴다. **아래가 위를 쓰지 않는다** — 위에 보이려면 §9.8 기여 등록, 위를 열려면 `Navigator::open(id, arg)`, 위의 값이 필요하면 그 값을 더 아래 모듈이나 상태로 내린다.
- 예: `layout`(4)이 `motors`(5)의 api를 불러 **그림 모터 시험**을 한다(주인은 layout, OperationKind `MotorTest`). R-D35의 "표식≠기체값이면 시험 잠금" 판정은 `motors`가 할 수 없으므로(위의 `LayoutStates`를 읽을 수 없다) **`layout`이 판정해 그 결과를 `motors` api 호출의 인자로 넘긴다**.
- `esc`·`elrs`·`tracker`(5)가 파라미터(`SERVO_BLH_*`, `PASSTHRU_EN`)를 읽고 쓰는 것은 `params`(8)가 아래라서 허용.
- `map`(6)은 레이어 슬롯의 그릇이고 `video`·`terrain`(7)·`tracker`·`mission`·`fly`·`extras`(ADS-B)는 `platform/ui`의 `MapLayerSlot`에 등록한다(§9.8). `map`은 그들을 모른다. `map`도 자기 레이어(궤적·홈·기체)를 `MapLayerSlot`에 등록한다.
- `fly`(3)는 `map`(6)의 QML 부품 `MapPole`(QML `Kgc.Map`; `kgc_fly` → `kgc_map` 링크)로 목표 기둥을 그린다(기체 기둥과 같은 부품·같은 함수). `mission`(3)은 `map` api의 투영 함수(`Projection.h`)로 경로·표식을 그린다(누르기 자리도).
- 순환은 `tools/check`가 각 모듈 `CMakeLists.txt`의 `target_link_libraries` 텍스트를 이 표와 대조해 잡는다(configure·Qt 불필요).

## 4. 설정 — 세 가지를 섞지 않는다 (§17-5 확정)

| 종류 | 뜻 | 자리 | 바꾸는 사람 | 저장 |
|---|---|---|---|---|
| **부팅 설정** | 뜨기 전에 정해지는 것: 데이터 폴더, 로그 수준·회전, 개발 플래그(`--sitl`, `--display`, `--extra-serial <경로>`; 반복 가능, 파일이 있을 때만 목록에 든다; `--tile-host <https 주소>`, `--tile-ca <PEM 파일>`, `--github-host <https 주소>`(0.8.2)(시험용, 명령줄만, ini 아님); `--no-plugins`(명령줄만, 0.8.0)); BootOptions는 `QML_XHR_ALLOW_FILE_READ`·`QML_XHR_ALLOW_FILE_WRITE`를 지우고, `QML_DISK_CACHE`를 `aot`로 두고 `QML_FORCE_DISK_CACHE`를 지운다(0.8.0) | `platform/app/boot/BootOptions`: 명령줄 + `kgc.ini`(`QStandardPaths::AppConfigLocation`) | 개발자·고급 사용자 | ini |
| **운영 설정** | 쓰면서 바꾸는 값 | 정의는 각 모듈 `internal/settings/<id>.settings.json`; 저장·검색은 `platform/app/settings/Settings`(QSettings) | 사용자 | QSettings **IniFormat** — `QSettings(IniFormat, UserScope, "K-GroundControl", "K-GroundControl")`로 명시 생성(`QCoreApplication`의 organizationName은 **비워 둠**, applicationName만 `K-GroundControl`); Linux `~/.config/K-GroundControl/K-GroundControl.ini`, Windows `%APPDATA%\K-GroundControl\K-GroundControl.ini`; 레지스트리 안 씀 |
| **고정값** | 바꾸면 안 되는 수 | 모듈 `internal/Constants.h`; 여러 모듈이 쓰는 값만 `platform/app/constants/`(§6) | 코드 | 코드 |

- 운영 설정은 **메타데이터 먼저**(R-N17). 항목: `id`(`<모듈>.<이름>`), `type`(`bool|int|double|string|enum|list<object>`), `default`, `min/max`, `enum`, `labelKey`(번역 키), `category`(모듈 id). 빌드 때 생성기 `cmake/gen/SettingsGen.cmake`(CMake `string(JSON)`, Python 불필요)가 **모듈마다** 빌드 폴더 `${CMAKE_BINARY_DIR}/gen/<id>/kgc/<id>/Settings.h`에 형이 있는 접근자(enum은 `<name>Values()`, min/max가 있는 int·double은 `<name>Min()`·`<name>Max()`도)를 만든다(소스 트리에 커밋하지 않음; include는 `<kgc/<id>/Settings.h>` 그대로). 설정을 가진 모듈은 자기 타깃을 만든 뒤 `kgc_use_settings(<target> <id>)`를 불러 `${CMAKE_BINARY_DIR}/gen/<id>`(PUBLIC include)와 `kgc_app_settings`(PUBLIC 링크)를 붙인다 — 그래서 다른 모듈의 설정은 그 모듈 타깃을 링크해야만 보이고, 순위 검사가 방향을 지킨다. 바탕 하위 영역의 설정 모듈 id는 경로의 마지막 낱말 하나(`safety.*`, 생성 이름공간 `kgc::safety::settings`, 포함 `<kgc/safety/Settings.h>`) — 생성기가 한 낱말만 받는다. `Settings`는 정의의 min/max를 지킨다: 범위 밖 쓰기는 거부(`setValue`가 `false`), 저장된 값이 범위 밖이면 읽을 때 default(판정은 `app/settings` api의 `withinRange`). 없는 키는 컴파일 오류. 코드에 설정 키 문자열을 쓰지 않는다. 바탕 `app/settings`는 모듈을 모르고 등록·저장·검색만 한다.
- **다른 모듈의 설정을 읽을 때**는 그 모듈 `api/`의 접근자를 순위표 방향으로만. 여러 기능이 함께 쓰는 안전 설정은 바탕에 둔다: 길게 누르기 시간 → `platform/ui`(`ui.holdToConfirmMs`; 같은 자리에 테마 `ui.theme`, 배경 `ui.backgroundKind`·`ui.backgroundImage`, 계기 모양 `ui.instrumentStyle` — 우 사이드바와 세컨드 패널이 함께 씀, 0.0.4 §12), 유도 거리·고도 한계 → `platform/vehicle/safety`(`safety.guidedMaxDistanceM`·`guidedMinAltitudeM`·`guidedMaxAltitudeM`, 0.6.0); 강제 시동 보이기는 그 버전.
- 설정 기본값은 JSON에만(코드 상수와 두 곳 금지).
- **비밀값**(API 키·서명 키·바인드 문구·WiFi 비밀번호): `platform/app/secrets/SecretStore`(QtKeychain, §17-4). 값은 `Secret` 형으로만: `QString` 암시 변환 없음, `QDebug <<` 없음, `reveal()`은 허용 파일에서만(검사). 설정 JSON에는 "있음/없음"만.
- **파일 자리**(`platform/app/paths/Paths`, 데이터 폴더 아래 — 데이터 폴더 기본값은 `QStandardPaths::AppLocalDataLocation`(organizationName이 비어 있으므로 Linux `~/.local/share/K-GroundControl`, Windows `%LOCALAPPDATA%\K-GroundControl`), 부팅 설정 `--data-dir`/`[paths] dataDir`로 바꿀 수 있음; `kgc.ini`는 `QStandardPaths::AppConfigLocation`(Linux `~/.config/K-GroundControl/kgc.ini`, Windows `%LOCALAPPDATA%\K-GroundControl\kgc.ini`)): `logs/app`, `logs/tlog`, `logs/onboard`, `missions`, `layouts`, `params/backups`(쓰기 전 전체 백업), `params/cache`(PX4 해시 캐시), `ai/changes`(AI·구성도 변경 사유), `video`, `cache/firmware`(해시 기록), `cache/tiles`, `cache/metadata`, `cache/terrain`, `cache/sitl`(SITL 실행 파일), `sitl`(SITL 실행 폴더, 기체별 `eeprom.bin`), `plugins`(플러그인 폴더 `<id>/` — 폴더 이름은 `id`와 같고 만든 이의 파일만; `.`으로 시작하는 폴더는 읽지 않음), `plugin-records`(앱의 플러그인 기록: 순서·끄기·문제·자기 설정·출처·이전 버전·교체 기록·창 자리(0.8.3); `plugins`와 같은 볼륨).
- **플러그인 자기 설정**(0.8.0): 운영 설정이 아니다. 플러그인마다 `plugin-records/<id>/settings.json`의 키 → JSON 값(키 `[A-Za-z0-9._-]` 1~64자, 256개·64 KiB까지), 주인은 `addon`의 `SettingsStore`; 업데이트·되돌리기에도 남고 지우면 함께 지운다. 생성 접근자·`settings_keys` 검사의 대상이 아니다.

## 5. 상태(states) — 묶음마다 주인 하나

- **바탕 묶음**(기체 자체의 값)은 `platform/vehicle/states/VehicleStates`(QObject, 기체마다 하나)가 갖는다. 값 묶음은 `Q_GADGET` 구조체 + `Q_PROPERTY … NOTIFY <bundle>Changed`; 큰 목록은 `QAbstractListModel`(행 단위 변경). 주인은 `VehicleStateOwner` 하나. 메시지 해석은 `internal/updaters/<Bundle>Updater`의 **순수 함수**(메시지 → 묶음 변경)라 Owner는 배선만 한다. QML은 활성 기체의 VehicleStates에 직접 바인딩해도 된다.
- **기능 묶음**(기능이 만드는 값)은 그 기능의 기체별 서비스가 `api/`로 내놓는다: `GoToTarget`(보낸 목표와 확인 단계) ← `features/fly` `FlyService`(기체별), `MissionSync` ← `features/mission` `MissionService`(기체별). 바탕은 기능 묶음을 모른다.
- 같은 값을 자기 캐시로 들지 않는다. 쓰려면 주인에게 요청하지 않는다 — 쓸 일은 상태가 아니라 명령(§9.2). 예외 셋: `features/map`의 이어 그리기(`MotionTrack`·`TurnTrack`, 0.6.2)는 마지막으로 받은 자리·기수와 그린 자리·기수를 든다 — 그리기(표식·기둥·따라가기 가운데·궤적 끝)만 읽고, 판정·송신·글은 늘 상태 값을 읽는다. `features/mission`은 계획 홈 셈의 지난 H(10 m 넘게 떨어질 때만 옮김), 시동 때 얼어 있는 이륙 H와 기수, 떠난 기체의 마지막 H·종류, 한 번 안 기체 종류(비행 상태가 비어도)를 든다 — 계획·그림·자동 자리·종류 판정에 쓴다(0.7.0). `features/addon`은 기체마다 플러그인에 마지막으로 알린 파라미터 값(값이 실제로 바뀔 때만 `paramChanged`, 0.8.1), 앱의 비행·미션 실행이 끝날 때의 모드(플러그인 모드 바꾸기의 `appModeHeld` 판정, 0.8.1), 플러그인 표면이 마지막으로 알린 기체 종류(`vehicleClassChanged`, 0.8.0)와 활성 기체(`activeVehicleChanged`, `AddonApi::activeSysid_`, 0.8.0)를 든다 — 알릴지·거부할지 판정에만 쓰고, 플러그인에 내는 값은 늘 상태에서 읽는다.
- 구조체 이름은 `<이름>Bundle`(`LinkBundle`, comm의 `Link`와 겹치지 않게), 프로퍼티와 시그널은 소문자 이름(`link`·`linkChanged`). 아래 표는 전체 모습이고 버전마다 필요한 필드부터 넣는다. 0.1.0의 배터리는 SYS_STATUS 하나의 `BatteryBundle`이고 `Battery[]` 목록은 BATTERY_STATUS를 쓰는 버전에서, `Capabilities`는 HEARTBEAT 단계 필드만이다.

| 묶음 | 담는 것 | 출처 | 주인 | 모양 |
|---|---|---|---|---|
| `Link` | 연결 여부·주 링크·손실률·마지막 수신 시각·끊김·재부팅 중·**임대로 멈춤(`suspended`)** | 자동조종기(compid 1)의 모든 메시지, RADIO_STATUS, 시퀀스, RebootWindow, `LinkManager::suspended` | `VehicleStateOwner`(1Hz 끊김 검사도 여기; `suspended`·`rebooting`이면 끊김으로 판정하지 않음) | Q_GADGET |
| `Arming` | armed, 모드(id+표시 이름), 준비 상태(`systemStatus`, HEARTBEAT의 `system_status`), **기체 쪽** 시동 불가 사유 | HEARTBEAT, SYS_STATUS, EVENT/STATUSTEXT(플러그인 해석 함수) | Owner | Q_GADGET |
| `Attitude` | roll·pitch·yaw·각속도 | ATTITUDE | Owner | Q_GADGET |
| `Position` | 위도·경도·AMSL·상대 고도·속도·헤딩·홈(`homeLatDeg`·`homeLonDeg`·`homeAltAmslM`)·GCS 거리 | GLOBAL_POSITION_INT, HOME_POSITION(기체가 생길 때 REQUEST_MESSAGE로 한 번 요청); 3D GPS를 잡았거나 홈을 안 뒤에만 위도·경도를 채움(`gatePosition`, 0.6.0 — GPS 고정 전 (0, 0) 근처 값을 버림) | Owner | Q_GADGET |
| `Gps` | fix·위성·HDOP·인스턴스 | GPS_RAW_INT, GPS2_RAW | Owner | Q_GADGET |
| `Battery[]` | 전압·전류·잔량·소모·셀 | BATTERY_STATUS, SYS_STATUS | Owner | ListModel |
| `Sensors` | 센서별 켜짐·건강 | SYS_STATUS 비트 | Owner | Q_GADGET |
| `Rc` | 채널 값·RSSI | RC_CHANNELS | Owner | Q_GADGET |
| `Flight` | 비행 시간·거리·착륙 상태·VTOL 상태 | EXTENDED_SYS_STATE, 계산; ArduPilot은 SET_MESSAGE_INTERVAL로 1 Hz 요청(플러그인 `messageIntervals`; 실패하면 한 번 더, 다시 이어질 때·만료될 때 다시); 5초 동안 오지 않거나 링크가 끊기면 −1로 비움; 0.6.0은 착륙 상태·VTOL 상태만 | Owner | Q_GADGET |
| `NavTarget` | 기체 항법 목표(받은 수 `targetCount`)와 선회 | POSITION_TARGET_GLOBAL_INT, ORBIT_EXECUTION_STATUS; 3초 안 오면 비움 | Owner | Q_GADGET |
| `Components` | 그 기체의 자동조종기 밖 컴포넌트(compid·MAV_TYPE), 5초 하트비트가 없으면 뺌 | compid ≠ 1의 HEARTBEAT | Owner | Q_GADGET |
| `Messages` | STATUSTEXT·이벤트 목록(심각도·시각·읽음); 0.6.0은 목록 없이 STATUSTEXT마다 `vehicleMessage(VehicleMessage)` 신호 | STATUSTEXT, EVENT | Owner | ListModel |
| `Esc[]` | rpm·전압·전류·온도 | ESC_STATUS/INFO, AP ESC_TELEMETRY | Owner | ListModel |
| `Capabilities` | 기능 비트마스크, 버전·UID, 지원 범위(D17) 판정 | **단계별**: HEARTBEAT → AUTOPILOT_VERSION → `reportParamsReady()`(params가 알림) → `reportProbe(cap, ok)`(기능이 알림) | Owner | Q_GADGET |
| `ArmBlockers` | **GCS 쪽** 시동 불가 사유(보정 뒤 재부팅 전, 방향 변경 뒤 재보정 전, PASSTHRU_EN 확인 전, 작업 잠금 중…) | 기능의 요청 | `vehicle/safety/ArmGuard` — `block(reason) → 토큰`, `release(토큰)` | ListModel |
| `Params` | 값 전체·내려받기 진행·메타데이터 | PARAM_VALUE, FTP | `features/params` `ParamService`(기체별) — 값을 드는 **유일한 곳** | ListModel |
| `MissionSync` | 목록 상태·줄 수·현재 줄·전체 수·미션 상태·거부·끝남 | MISSION_CURRENT, MISSION_ITEM_REACHED, STATUSTEXT, 전송 결과 | `features/mission` `MissionService`(기체별) | Q_GADGET |
| `LayoutStates` | 구성도 표식·기체값과의 차이 | 구성도 파일, Params | `features/layout`(기체별) | ListModel |
| `TrackerStates` | 연결·모드·헤딩·각도·GPS·전압·리셋 원인 | 트래커 프로토콜 | `features/tracker` `TrackerService`(전역) | Q_GADGET |
| `GcsPositionStates` | GCS 위치·fix | NMEA/UBX | `features/gcsposition`(전역) | Q_GADGET |

- 스레드: 링크 워커 → `LinkManager::messageReceived(linkId, msg)` **큐드 시그널** → GUI 스레드의 Owner가 갱신. 묶음은 `Q_DECLARE_METATYPE`.

## 6. 고정값·열거·오류 코드·로그 사건

- **고정값**: 모듈 `internal/Constants.h`. 여러 모듈이 쓰는 값만 `platform/app/constants/`: `mavlink.h`(ACK 1200ms·3회, GCS 하트비트 1Hz, 끊김 3500ms, GCS sysid 255·compid 190, 좌표 배율 1e7, cm 배율 100; ACK 값은 `CommandQueue` 버전부터), `safety.h`(비상 정지 21196, 강제 시동 2989, 모터 시험 3초; 0.6.0에 비상 정지 `kEmergencyStopMagic`부터, 강제 시동·모터 시험은 쓰는 버전), `mission.h`(1500 ms·5회, 무응답 10 s, 마지막 항목 뒤 3 s). CRC 다항식은 `app/crc`, 트래커 프로토콜 상수는 공용 헤더(§11)에만.
- 검사 범위: `chrono` 리터럴, 타이머·Timeout 인자, 4자리 이상 16진수, 3자리 이상 10진수(허용 360·180·90·1000·60). 오프셋·시프트·인덱스(<256)는 대상 아님. QML은 `width`·`height`·`implicitWidth`·`implicitHeight`·`padding`·`*Padding`·`margins`·`*Margin`·`spacing`·`radius`의 0 아닌 숫자 리터럴(값 전체가 리터럴일 때)과 색 리터럴(`"transparent"` 제외)을 `platform/ui/Theme.qml`과 `platform/ui/themes/`에만 둔다(anchors·z·opacity 등은 대상 아님; 검사 `qml_literal`).
- **열거**: 모듈 `api/`의 `enum class`. 모듈 안에서만 쓰는 구현 열거형은 `internal/`에 둔다. 펌웨어가 정하는 열거(모드·회전·서보 기능)는 플러그인이 메타데이터에서 읽어 제공.
- **모듈 id**: 모듈마다 `api/kgc/<id>/ModuleId.h`에 `inline constexpr kgc::app::errors::ModuleId kModuleId{18};`(16비트, 모듈별 고유, 10진). 바탕 `app/errors/ModuleId`는 형만 정의하고 값을 모른다. 중복은 검사가 모아 본다. `ModuleId.h`는 고정값 검사에서 제외한다.
- **오류 코드**: `platform/app/errors/ErrorCode = {ModuleId module; uint16 code;}` 하나의 형. 모듈은 `api/kgc/<id>/Errors.h`에 `enum class EscError : uint16_t`와 `ErrorCode make(EscError)`를 둔다. `Result<T> = std::expected<T, ErrorCode>`. 사용자 문구는 모듈이 `errorText(ErrorCode)`(번역 대상)로.
- **로그 사건**: `platform/app/log/LogEvent = {ModuleId, uint16}` 형. 모듈은 `internal/Events.h`에 `enum class EscEvent : uint16_t`. 검사가 전부 모아 중복·미등록을 본다.

## 7. 자료 규격(파일 형식)과 원본 데이터

| 형식 | 자리(코드) | 문서 |
|---|---|---|
| 설정 메타데이터 `*.settings.json` | `platform/app/settings` | `specs/formats/settings.md` |
| 앱 로그(한 줄 = 시각·수준·카테고리·사건·메시지) | `platform/app/log` | `specs/formats/applog.md` |
| 미션 `.plan`(QGC v1 호환; 0.7.0은 열기·저장) | `features/mission`(`PlanFile`) | `specs/formats/plan.md`; `.waypoints`·KML·SHP·명령 카탈로그는 쓰는 버전 |
| 기체 구성도 `.kgclayout.json` + `.params` 묶음, 실루엣 | `features/layout`, `resources/silhouettes/` | `specs/formats/layout.md` |
| PX4 보드 ID 표 `px4-boards.json`(출처 PX4 `firmware.prototype`, BSD-3; 항목의 `names`는 PX4 v1.17.0 `CONFIG_CDCACM_PRODUCTSTR`, BSD-3) | `features/fcFlash`, `resources/data/fcflash/` | 0.2.0, 0.4.1 스펙 |
| 파라미터 파일(QGC 형식 + MP 2열 읽기), 작업 단위 묶음 정의(펌웨어·버전별), PX4 해시 캐시(묶음 제목은 플러그인의 표, §8) | `features/params`, `resources/data/params/` | `specs/formats/params.md`, `taskset.md` |
| 비행 전 점검표 정의 | `features/preflight`, `resources/data/preflight/` | `specs/formats/preflight.md` |
| 텔레메트리 로그 `.tlog`(8바이트 BE µs + 패킷), CSV 텔레메트리 | `platform/comm/tlog` | `specs/formats/tlog.md` |
| 기체 로그 `.ulg` `.bin` 읽기 | `features/logs` | `specs/formats/onboard-log.md` |
| 지형 캐시 | `features/terrain` | `specs/formats/terrain-cache.md` |
| 트래커 프로토콜 | `tracker/protocol/kgc_tracker_protocol.h`(원본, §11) | `specs/formats/tracker-protocol.md` |
| AI·구성도 변경 기록, 파라미터 백업 | `features/ai`, `features/layout`, `features/params` | `specs/formats/changes.md` |
| 번역 `.ts/.qm` | `i18n/` | — |
| 플러그인 선언 `plugin.json`, 앱의 플러그인 기록(`order.json`·`problems.json`·`settings.json`·`source.json`·`previous.json`·`journal.json`·`window.json`(0.8.3)), 플러그인 zip 받기, 등록된 플러그인 목록 `plugins.json`(읽기만, 0.8.3) | `features/addon` | `specs/formats/plugin.md` |

규격 문서는 기능 스펙과 함께 쓰고, 읽기·쓰기 함수는 그 모듈 하나에만. 펌웨어별 데이터는 플러그인 아래 `data/`.

## 8. 펌웨어 플러그인 계층 (R-Q12·R-N4) — 데이터와 순수 함수만

- 자리 `platform/vehicle/firmware/`: `api/kgc/vehicle/firmware/FirmwarePlugin.h`, `internal/{px4,ardupilot,generic}/`.
- **선택**: **compid 1이고 `autopilot ≠ MAV_AUTOPILOT_INVALID`인 첫 HEARTBEAT**로 `FirmwarePluginFactory`가 고른다(짐벌·컴패니언 하트비트는 거른다). 모르는 autopilot이면 `generic`. 그 뒤 바꾸지 않으며, 값이 바뀌면 기체를 새로 만든다.
- **내놓는 것**: 기능 비트마스크 초기값과 단계별 보강 규칙; 모드 표(id ↔ 표시 이름); 이륙·일시정지·고도 변경·속도 변경의 **`CommandStep` 목록**(어떤 메시지를 어떤 순서로, 어떤 ACK를 기다리는지 — 실행은 `StepRunner`(§9.2); `CommandStep`의 칸은 form·command·param·frame·x·y·z·`confirmModes`(목록, 하나라도 맞으면 끝)·confirmArmed); 시동 불가 사유 해석 함수(PX4 events / AP PreArm 텍스트 → 사유 목록); 파라미터 메타데이터 출처와 이름 바꿈표, 값 인코딩(`ParamEncoding`), 묶음 제목(`paramGroupTitle`, 첫 단계 가지 접두어 → 제목), 파일 건너뛰기 목록(`paramFileSkip`); 미션 규칙 `MissionRules`(번호·미션 모드·이륙/끝 명령·끝 동작·이륙 자리·보내는 꼴과 같음 비교·시작/공중 시작/이어가기 단계·거부·파라미터 이름); 보정 방식 기술자(STATUSTEXT 파싱 / 역방향 명령); 구성도 대응표(R-D33); AI 거부 목록(R-D5 ⑥); 지원 버전 범위(D17); 고도 틀 값(`AltitudeFrame` — `app/geo/Altitude`는 펌웨어를 모르고 frame을 인자로 받는다, R-N11); 기체 종류 판정 `vehicleClassOf`·`flightShapeOf`(MAVLink 공통 규칙; 멀티콥터 종류 type은 `vtol_state`와 상관없이 멀티콥터 — ArduCopter는 늘 3을 보냄; `vtol_state` 1~4는 고정익 type에서만 VTOL, QGC와 같음), 스틱을 따르는 모드는 땅에서만 고르게 하는 `modeChoosable`(`fly`에서 옮김, 0.8.1)와 type만으로는 종류를 정할 수 없는지 `vtolStateDecidesClass`(플러그인; 참이면 비행 상태를 받기 전 종류 모름), 시동을 걸면 곧바로 이륙하거나 달리는 모드 `launchOnArmModes`(미션 모드도; 이 모드에서는 '시동' 단추 흐림), 모드 내림 목록 `flightModes`(이름 표와 양방향 일치, 스틱을 따르는 모드 표시 `pilotControlled`), 유도 모드 `guidedMode`, 시동·해제·비상 정지·모드·이륙·착륙·RTL·일시정지·여기로 가기의 `CommandStep` 목록(빈 목록 = 지원 안 함 = 단추 숨김; 모드 바꾸기는 기체 종류를 받음 — 쿼드플레인 RTL·QRTL의 확인 목록; 일시정지는 펌웨어 버전을 받음 — PX4 1.12 전은 빈 목록), 이륙 방식 `TakeoffKind`과 고정 이륙 고도 파라미터 이름, 기체 종류별 이륙 `AltitudeFrame`과 여기로 가기 `AltitudeFrame`, 선회 원 규칙 `loiterCircle`·`loitersAtTarget`과 파라미터 이름, 연결 때 요청할 `messageIntervals`.
- 플러그인은 **실행하지 않는다**(기체에 보내지 않고 상태를 쓰지 않는다). 기능 모듈이 `plugin.takeoffSteps()`를 받아 `StepRunner`에 넘긴다(§9.2).
- 검사: `vehicle/firmware/` 밖에서 `MAV_AUTOPILOT_PX4`·`MAV_AUTOPILOT_ARDUPILOTMEGA` 비교, `"PX4"`·`"ArduPilot"`·`"APM"` 문자열 비교를 잡되 **허용 목록**: `features/fcFlash`(펌웨어 선택 화면), `features/logs`(.ulg/.bin), `features/params`(메타데이터 출처 표시), 번역 파일. 기능 모듈 안에 펌웨어 이름의 하위 폴더는 금지.

### 8.1 전송 방식별 절차의 자리
펌웨어가 아니라 **전송 방식**에 따라 절차가 다른 것은 기능 모듈 `internal/paths/<방식>/`: `esc/internal/paths/{blhPassthrough, serialControl, direct}`, `elrs/internal/paths/{uart, wifi, bfPassthrough, etxPassthrough, fcPassthrough}`. 어느 방식을 쓸지는 `Capabilities`와 사용자 선택으로 고른다. **ESP 시리얼 부트로더 클라이언트**(SLIP·스텁·DTR/RTS 리셋·MD5 검증)는 `elrs`와 `tracker`가 함께 쓰므로 바탕 `platform/comm/espflash`에 둔다(`<kgc/comm/espflash/EspFlasher.h>`); `elrs/internal/paths/uart`와 `tracker`의 굽기는 이것을 부른다.

## 9. 조립·수명·송신·공통 틀

### 9.1 조립과 수명
- `src/main/Composition`이 모든 `api/`를 include해 조립한다(로직 없음). `main.cpp`: BootOptions → Paths → LogSink(여기서부터 로그) → (`--tile-ca`가 있으면) `trustCertificateFile` → Settings → Translator → Composition → Shell 창.
- `comm/links/LinkManager`(링크), `vehicle/registry/VehicleRegistry`(기체, sysid 키; compid 1이 자동조종기, 다른 compid는 그 기체의 컴포넌트 — 0.8.0부터 알려진 기체의 compid ≠ 1 메시지는 `Vehicle::componentMessageReceived`로 내고 목록은 묶음 `Components`; 기체를 만드는 규칙은 그대로이고 `Component` 객체는 쓰는 버전에서). 앱이 읽는 스트림 메시지의 id는 `vehicle/states`의 `appReadMessageIds()` 한 곳에 두고, 스트림 메시지를 새로 읽는 모듈은 같은 커밋에 id를 더한다(플러그인이 그 간격을 못 바꾸게; 검사 `app_read_ids`, 0.8.1). **활성 기체** `VehicleRegistry::active` 하나 — 상단바 기체 표시, 트래커 기본 대상, 구성도 편집 대상이 본다.
- 수명은 §3.1 규칙. 기체 삭제: `vehicleRemoved` → `deleteLater`. 참조는 `QPointer`/활성 기체 프로퍼티.
- **포트 소유 등록부** `comm/rawport/PortRegistry`: 모든 시리얼 포트의 현재 소유자 — MAVLink 링크 / `RawPort`(트래커·GCS GPS처럼 오래 쥐는 비-MAVLink 포트) / `PortLease`(굽기·패스스루, R-Q1a (가)형). **굽기·패스스루는 임대 없이 포트를 열 수 없다.** USB 자동 연결은 등록부에 있는 포트를 건드리지 않는다. 0.1.0은 포트 소유자가 시리얼 링크 하나뿐이라 등록부 없이 시리얼 링크를 먼저 만들고, 임대가 생기는 버전에 등록부를 더한다. 0.2.0의 임대는 빈 포트만 받고, `suspend`와 소유자 `RawPort`는 쓰는 버전에서 더한다. `PortLease`는 `comm/rawport` 안에 둔다.
- **임대의 동작**(R-Q1a (가)): `PortLease::acquire(port, quietFor)`는 그 포트를 쓰던 MAVLink 링크에 `LinkManager::suspend(link)`를 걸어 **GCS 하트비트·자동 재접속·끊김 경고를 멈추고**, `quietFor`만큼 조용히 기다린 뒤(값은 호출한 기능이 넘긴다 — AP BLHeli 경로의 4초는 `esc/internal/paths/blhPassthrough`가 안다; 바탕은 그 뜻을 모른다) **`RawPort` 손잡이**를 넘긴다. `Link.suspended`=true가 되고 기체는 "작업 중"으로 표시된다. 임대 중 그 기체로 가는 Sender 송신은 `ErrorCode LinkSuspended`(`vehicle/outbound`의 `Errors.h`)로 즉시 실패한다. **큐에 남아 있던 명령도 `LinkSuspended`로 끝내고 재시도하지 않는다**(R-Q1a (가)의 "명령 큐를 멈춘다"는 뜻이 이것이다; 임대가 풀린 뒤 필요한 명령은 작업이 다시 보낸다). **기체의 링크 중 하나라도 임대 중이면 그 기체 전체를 `suspended`로 본다**(보수적; 살아 있는 다른 링크로도 보내지 않고, 끊김 판정도 멈춘다). `release()`가 포트를 돌려받고 `resume(link)`으로 되돌린다.
- **포트 손잡이**: `comm/rawport/ByteStream`(인터페이스 — 작업 스레드에서 막아서 쓰는 바이트 읽기·쓰기, 그리고 **선택적** 제어 `canControlLine()`·`setBaud()`·`setDtrRts()`)과 그것을 실제 시리얼 포트로 구현한 `RawPort`. 이것이 **유일한 비-MAVLink 시리얼 통로**다. `espflash`·`esc/internal/paths/direct`·`elrs/internal/paths/uart`는 `ByteStream`만 받는다(`QSerialPort`를 직접 만들지 않는다). BF·EdgeTX 패스스루처럼 다른 통로 위에 ESP 부트로더를 태울 때는 `ByteStream`을 구현한 래퍼를 넘기고, 래퍼는 `canControlLine()==false`를 돌려 `EspFlasher`가 DTR/RTS 리셋 대신 패스스루 쪽 리셋 절차를 쓰게 한다.
- **의도한 재부팅 구간** `vehicle/safety/RebootWindow`: 기능이 `begin(vehicle, timeout)`으로 열면 그동안 끊김 판정이 "끊김"이 아니라 "재부팅 중"(`Link.rebooting`)이 된다(R-Q1a (나)).

### 9.2 기체로 나가는 문 하나와 시동 중 규칙
- `vehicle/outbound/VehicleSender`가 기체로 가는 **모든 MAVLink 송신**의 유일한 문(주 링크 선택, sysid·compid 채움). 송신마다 `OutboundKind`(Arm, Motion, Command, Param, Mission, Other). **예외 하나**: 링크 유지 GCS 하트비트는 대상 기체가 정해지기 전에 나가야 하므로 같은 모듈의 `LinkHeartbeat`(전역, 링크마다 1Hz)가 보낸다. `Other`처럼 `WorkLock`·`RebootWindow`로 막지 않고, 임대(`suspended`)가 생기는 버전에 그 링크에서 멈춘다.
- **시동 중 규칙(R-N10)은 두 곳에서 판정한다.**
  - ① **작업 시작 때**: 호출자가 `OperationKind`를 밝히고 `vehicle/safety/ArmedPolicy::check(kind, scope)`를 부른다. `scope`는 `One(vehicle)`(그 기체만 본다) 또는 `Any`(연결된 기체 중 하나라도 시동 중이면 시동 중으로 본다). **기체 없는 작업**(ESC 직접 연결·ELRS UART/WiFi·트래커 굽기)은 모두 `Any`로 판정한다 — 어느 기체든 시동 중이면 조종 중인 장치를 구울 수 있으므로. 결과는 `Allow / AllowWithWarning(길게 눌러 확인) / Deny`. 표는 R-N10을 그대로 옮긴다:

    | OperationKind | 시동 중 |
    |---|---|
    | `SetupPage`(보정·기체 종류·조종기 등 설정 페이지 열기), `FcFlash`, `EscFlash`, `ElrsFlash`, `TrackerFlash`(scope Any), `EscConfig`, `ElrsConfig`, `AiWrite`, `ParamBulk`(파일 일괄), `LayoutWrite`, `MotorTest`, `AddonInstall`(플러그인 설치·업데이트·되돌리기·지우기, scope Any; 0.8.2) | Deny |
    | `ParamSingle`, `Tuning`, `Autotune` | AllowWithWarning |
    | `TrackerConfig`, `TrackerCalib`, `TrackerManual` | Allow(추적 중단 경고) |
    | `FlyAction`(시동·이륙·착륙·RTL·일시정지·유도), `MissionStartStop`, `Read`(읽기·내려받기), `MapDownload`(기체와 무관, check 안 부름), `MissionWrite`(미션 보내기·지우기; 시동이 걸린 채 미션 모드면 `mission`이 거부), `AddonCommand`(플러그인 명령·원시 메시지; 플러그인의 모드 바꾸기는 `FlyAction`, 파라미터 쓰기는 `ParamSingle`이고 플러그인은 판정이 Allow일 때만 씀; 0.8.1) | Allow(각자의 길게 누르기 규칙) |
  - ② **Sender에서**: `OperationKind`를 모르므로 **`WorkLock`과 `RebootWindow`만** 본다 — 잠금 중에는 `Arm`·`Motion`·`Command`·`Param`·`Mission` 송신을 **토큰을 쥔 작업의 것만 통과**시킨다(다른 작업·화면의 송신은 거부). `Command` 전부를 막는 것은 R-Q1a (나)의 목록보다 넓은데, 작업 중 다른 명령이 끼어드는 것을 막기 위한 **의도**다. **`Other`(GCS 하트비트·스트림 요청 등 링크 유지 송신)는 막지 않는다**(R-Q1a (나) 하트비트 유지). 재부팅 구간의 기체에는 `Arm`·`Motion`을 보내지 않는다. 시동 중의 `Param`·`Mission` 송신은 ②에서 막지 않는다(판정은 ①에서 끝남).
  - **작업 도중 시동이 걸리면**: `vehicle/safety/JobArmWatch`(Job에 붙은 도우미)가 `Arming.armed` 변화를 보고 Deny 종류는 Job을 **중단**(안전한 단계까지 끝낸 뒤), AllowWithWarning 종류는 경고만.
- `vehicle/command/CommandQueue`는 Sender 위의 **재시도 계층**(COMMAND_LONG/INT·ACK·타임아웃·재시도). 보정 시작처럼 ACK가 늦는 명령은 `{retries=0, timeout=설정값}` 모드로 큐를 탄다 — 예외 목록 없음. AP 가속도 보정의 "다음"(COMMAND_ACK 송신)도 Sender를 지난다. `CommandQueue`는 COMMAND_LONG·COMMAND_INT(`CommandInt`)를 한 큐로 보내고, 송신 종류는 명령마다 `CommandOptions.kind`(기본 Command; `StepRunner`의 단계는 시동 Arm·그 밖 Motion). `preempt`는 보내고 기다리던 명령과 같은 `context`로 줄 선 명령을 `Preempted`로 끝내고 바로 보낸다(다른 context의 줄은 그대로 뒤에 나감) — `fly`의 비상 정지·시동 끄기만 쓴다. 명령 단계는 기체마다 하나인 `StepRunner`(`vehicle/command`)가 실행하고 `fly`와 `mission`이 같이 써서 `busy`와 끼어들기 문맥이 하나다(0.7.0). 플러그인 명령은 플러그인·기체마다 따로 만든 `CommandQueue`(1200 ms·재시도 1회)로 나가고 ACK는 `ackMatches`(번호와 보낸 컴포넌트)로 거른다; 앱도 보내는 511·512만 자동조종기에는 기체의 큐로 보내(모든 플러그인 합쳐 기체마다 하나까지; 플러그인이 멈추면 그 플러그인이 바꾼 스트림 간격을 되돌리는 511도 같은 자리) 두 큐에 같은 번호가 동시에 있지 않다. 앱의 비행·미션 실행이 시작되면 그 기체의 플러그인 큐는 멈추고 남은 명령은 `cancelled`로 끝난다. 플러그인의 모드 바꾸기는 `StepRunner`의 양보 실행이라 `busy()`를 켜지 않고 단계를 재시도 없이 보내며, 앱의 비행·미션 실행이 시작되면 끝난다(그때 아직 큐에 줄 서 있던 그 단계는 `CommandQueue::withdraw`로 빠진다) — 그래서 앱의 첫 명령은 플러그인 때문에 약 3.6초까지 늦는다. `CommandQueue::sendNow`(줄 밖에서 곧바로 한 번, ACK 없음, 송신 결과를 돌려줌)는 앱이 끝날 때 플러그인이 바꾼 스트림 간격을 되돌리는 데만 쓴다(0.8.1). 앱이 보내는 명령 번호(511·512 빼고)는 모두 플러그인 거부 표(0.8.0 코드 스펙 §5.4.3)에 있다 — 앱이 새 명령 번호를 보내기 시작하는 버전은 같은 커밋에 그 번호를 거부 표에 더한다(앱 큐는 ACK를 번호로만 맞추므로, 0.8.1).
- 보내기 스레드: Sender가 `QMetaObject::invokeMethod(link, …, Qt::QueuedConnection)`으로 링크 워커에 넘긴다.
- 0.1.0의 Sender는 `Other`만 보내므로 `WorkLock`·`RebootWindow` 검사와 `LinkSuspended`가 없다. `vehicle/safety`가 생기는 버전에 더한다. §9.1의 `Component`도 그때까지 만들지 않는다. `vehicle/safety`는 0.2.0에 `ArmedPolicy`부터 들어오고, `WorkLock`·`RebootWindow`·`JobArmWatch`는 쓸 곳이 생기는 버전에 더한다. 0.2.0의 FC 굽기는 링크를 닫고 하므로 필요 없다. 0.8.2의 플러그인 설치·업데이트·되돌리기·지우기(`AddonInstall`, Deny)는 기체에 쓰지 않는 디스크 작업이라 `JobArmWatch` 없이 `Installer`가 걸음마다(확인 창 뒤, 첫 이름 바꾸기 앞) `ArmedPolicy::check(AddonInstall, Any)`를 다시 본다; `JobArmWatch`는 기체에 쓰는 Deny 작업이 처음 생기는 버전에서 더한다.
- 검사: 링크 쓰기 API는 `comm/`·`vehicle/outbound/` 밖 금지; `command_(long|int)_(pack|encode)`는 `vehicle/command/` 밖 금지.

### 9.3 바깥과 닿는 자리

| 무엇 | 유일한 자리 | 검사 |
|---|---|---|
| HTTP(S) | `platform/app/net/Http`: HTTPS만, 타임아웃·재시도, 다운로드 캐시+해시 기록(0.2.0에는 없고 뒤 버전), `onlineChanged`(R-N13, `Aborted`는 무시), 시험용 인증서 `trustCertificateFile`(부팅 `--tile-ca`, 그 실행의 모든 HTTPS), 최종 HTTP 상태 400 이상 오류 `HttpStatus`(`kHttpErrorStatusMin`); 결과의 HTTP 상태(`status()`)·응답 머리글(`responseHeader`), `maxBytes`(넘으면 `TooLarge`), 4xx는 다시 시도하지 않음(0.8.2); 플러그인 엔진의 QML 네트워크는 `createQmlNetworkFactory`(HTTPS만, 플러그인 id를 붙임, 0.8.0) | `QNetworkAccessManager`가 밖에 있으면 |
| 환경 변수 | `platform/app/boot/BootOptions` | `qEnvironmentVariable`·`getenv` 위치 |
| 시리얼 포트 | `platform/comm/links/serial`, `platform/comm/rawport`(그 밖은 `RawPort`/`ByteStream` 인터페이스만; `comm/lease`·`comm/espflash` 포함) | `QSerialPort` 생성 위치 |
| Windows 장치 조회(SetupAPI, USB 이름) | `platform/comm/links/serial` | — |
| 조이스틱(SDL3) | `platform/comm/joystick` | SDL include 위치 |
| SQL(SQLite: 타일·메타데이터·펌웨어 캐시) | `platform/app/store`(`kgc_app_store`, ModuleId 21) | QtSql include·`QSqlQuery` 위치(0.5.0부터) |
| TTS | `platform/app/notify/Speech` | — |
| 다른 프로그램 실행 | `features/sitl/internal`(`QProcess`) | `QProcess` 위치 |
| Qt 비공개 API | `features/map/internal/geoservice/`, 단축키 판정 이름 셋(함수 둘과 `QQuickShortcutContext`)은 `features/addon/internal/ShortcutMatch.cpp` 한 파일(0.8.0) | `_p.h` include·`Qt6::*Private`·그 이름 셋의 위치 |

### 9.4 오래 걸리는 작업과 오류
- `platform/app/job/Job`(QObject): `OperationKind`, 상태(대기·진행·성공·실패·취소), 단계 이름, 진행률, 남은 시간, `cancel()`, 끝날 때 `finished(Result<void>)` 한 번, `errorCode`·`errorText` 프로퍼티. **Job은 상위 층을 모른다**: 임대·잠금·ArmGuard 토큰은 상위 층이 `job.hold(Releaser)`로 넘긴 **형을 지운 해제 핸들**(이동만 되는 호출 가능 객체)로 쥐고, 끝날 때 역순으로 부른다(RAII). 시동 감시는 2층 `vehicle/safety/JobArmWatch`가 `attach(job, scope)`로 붙여서 `Arming.armed` 변화에 Job을 중단·경고한다(§9.2). `OperationKind` 열거는 0층 `<kgc/app/job/OperationKind.h>`에 두는데 기능 이름(`EscFlash`, `LayoutWrite`…)이 들어 있다 — **"바탕은 기능을 모른다"의 명시적 예외 하나**(이름표 열거일 뿐 코드 의존이 아니다). 화면은 `platform/ui/components/JobView.qml`로 보여 준다. FC·ESC·ELRS·트래커 굽기, 미션 전송, 파라미터 내려받기, 보정, 로그 내려받기, 지도 영역 받기(`MapDownload`), 플러그인 설치·업데이트·되돌리기·지우기(`AddonInstall`, 0.8.2)가 전부 Job이다. **예외 하나**: FC 굽기의 포트 임대는 재시도와 재연결 때문에 Job보다 오래 살아서 `hold`가 아니라 `FcFlashService`가 쥔다.
- `Result<T> = std::expected<T, ErrorCode>`. 함수는 예외 대신 Result. 예외·`Q_ASSERT`·`qFatal`은 프로그램 버그에만. 워커 스레드의 오류는 `ErrorCode`를 큐드 시그널로 소유 객체에 올리고, 알림은 소유 객체만 낸다.

### 9.5 주기 작업·타임아웃·스레드
- `platform/app/scheduler/Scheduler`에 **이름 있는 반복 작업만** `registerTask(name, period, owner, context, fn)`(`register`는 C++ 예약어)(`fn`은 context 스레드에서 돌고 owner가 사라지면 끝난다; 이름이 겹치면 프로그래밍 오류): GCS 하트비트 1Hz(`LinkHeartbeat`가 GUI 스레드에서 만들고 링크 워커가 쓴다 — §9.2의 예외), AP 스트림 요청 반복 500ms(`VehicleSender`), 끊김 검사 1Hz, 기체 없음 검사 1Hz(`LinkService`), 시리얼 포트 목록 1Hz, tlog 플러시. 플러그인 맥박 `addonPulse` 100 ms(GUI), 감시 `addonWatchdog` 25 ms(감시 워커), 메시지 전달 `addonDelivery` 50 ms(GUI)(0.8.0). 트래커 각도 송신은 반복이 아니라 **위치 수신에 따라**(최대 5Hz 제한은 `Timeout`).
- 일회성 타임아웃은 이름 붙은 `app/scheduler/Timeout`. QML `Timer`는 `platform/ui/components/TimerBox`만. 화면 프레임마다 그리는 움직임은 QML `FrameAnimation`(그리기만; 셈은 지난 때(`QElapsedTimer`)로 하고 움직일 것이 없으면 멈춘다)이고 이름 있는 반복 작업이 아니다(0.6.2 `mapMotion`). 검사 대상 `QTimer`·`singleShot`·`startTimer(`·`QBasicTimer`·QML `Timer {`.
- 스레드: 링크 I/O·MAVLink 파싱은 링크마다 워커, **영상 디코드·지형 조회와 타일 저장소(`TileStore`, SQLite)는 워커**(R-N15). 플러그인 응답 없음 감시 워커(0.8.0), 플러그인 아이콘 SVG를 그리는 일꾼(`IconRaster`, 0.8.0)과 플러그인 zip 풀기 워커(0.8.2)도 워커(`features/addon`). 타일 내려받기는 `Http`(비동기, GUI 스레드에서 부름), 타일 그림(JPEG/PNG) 풀기는 Qt Location이 GUI 스레드에서 한다(바꿀 수 없음). 상태 갱신·기능 로직·화면은 GUI 스레드.

### 9.6 공통 함수
`app/geo`(층 0, ModuleId 22) — `Geodesy`의 `distanceMeters`(하버사인, 반지름 6371007.2 = Qt와 같음)·`isKnownPosition`, `Altitude`의 `AltitudeFrame`(`Amsl`·`RelativeHome`·`AboveCurrent`, 지형·타원체고↔MSL은 그 버전)·`altitudeIn`(홈 기준 → 틀, 여기로 가기)·`heightIn`(지금 자리 위 → 틀, 이륙). 고도 변환은 이 둘만(R-N11). R-D23 방위·고각은 트래커 버전. `app/units`(ModuleId 23: `distanceText`·`lengthNumber`·`positionText`), `app/crc`(CRC16-XMODEM, CRC-0xA001, CRC8-0xD5, RTCM3의 CRC-24Q `crc24q`(0.8.1) — 시험 벡터는 `tests/`), `app/util`(ModuleId 24: `writeWhole`). 네임스페이스 범위의 자유 함수가 두 모듈에 같은 이름이면 검사가 잡는다.

### 9.7 화면 바탕 `platform/ui` (QML 모듈 `Kgc.Ui`)
- `Theme.qml`(크기·색·글꼴 토큰; 색·모양 토큰은 `current` 테마 객체에서; 지도 토큰 색 7·크기 8은 0.5.0 스펙 §5.5; 기둥 토큰은 색 `mapShadow`(검정 35 % `#59000000`, 모든 테마 같은 값)·크기 `mapPoleWidth`·`mapPoleMinLength`·수 `mapPoleOpacity`(0.6.1); 비행 토큰은 색 `flyTarget`·`flyLoiter` — 둘 다 `#d946ef` 마젠타, 모든 테마 같은 값: 위성 사진 위에서 보이고 항공 계기의 항법 목표 관례 색이며 지도의 다른 색과 갈림; 크기 `flyTargetSize`·`flyTargetLineWidth`·`flyLoiterWidth`·`flyWindowWidth`·`flyModePopupWidth`(창 폭 둘은 바깥 폭)·`mapLabelGap`, 시간 `flyToastMs`, 0.6.0; 미션 토큰은 색 `missionLine`·`missionMark`·`missionMarkInk`·`missionSelected`·`missionCurrent`(모든 테마 같은 값)·크기 `missionMarkSize`·`missionDotSize`·`missionHandleSize`·`missionLineWidth`·`missionArrowSize`·`missionMarkReach`·`missionHandleReach`·`missionHandleMinLength`·`missionRowHeight`·`missionMenuWidth`·`missionTitleWidth`·수 `missionFlownOpacity`·시간 `missionToastMs`(0.7.0); 플러그인 토큰은 색 `addon`·`addonSoft`·`addonLine`·`addonInk`(테마마다 값)과 크기 `addonRowHeight`·`addonNameWidth`·`addonVersionWidth`·`addonLabelWidth`·`addonDetailIndent`(코드 스펙 §8.2, 0.8.0)), `themes/`(`ThemeBase.qml`이 토큰을 required로 정하고 테마 하나 = 파일 하나, QML 내부 형; 검사 `theme_tokens`), **`ThemeSwitcher`**(`Theme.current`의 유일한 주인; 고르는 판정은 순수 함수 `resolveTheme`), **`UiSettingValues`**(바탕 화면 설정값을 QML에 냄: 길게 누르기 시간과 범위, 배경 종류·사진과 그 판정, 계기 모양과 그 목록), `applyDefaultSurfaceFormat()`(창 전 MSAA 4), `components/`(버튼·고르기·입력·표시·묶음·알림·차트·아이콘 부품, 설정 화면 틀 `SettingsPage`(카테고리 1 : 항목 3)과 TimerBox — 목록은 0.0.2 스펙 §3.5와 0.0.4 스펙 §3.3(`AttitudeIndicator`, 색 토큰 `attitudeSky`·`attitudeGround`)·§3.4(`EmptyState`)·§12(`PrimaryFlightDisplay`·`HeadUpDisplay`, 계기·OSD·HUD·3D 색 토큰); 기체 3D `VehicleAttitude3D`는 Quick3D를 쓰므로 기능 `vehicleInfo` 안; JobView는 app/job과 함께; 차트 셋은 Qt Graphs를 감쌈; 아이콘은 Tabler, `IconGlyph`가 테마 색을 입힘); `Kgc.Ui`의 약속한 부품과 Theme 토큰(0.8.0 코드 스펙 §3.6의 목록)은 플러그인 API(`apiVersion`)의 일부다 — 이름·속성·뜻을 빼거나 바꾸면 플러그인 API의 주 판을 올리고, 더하기만 하면 부 판을 올린다. 약속한 부품은 루트 문맥 프로퍼티를 읽지 않는다(플러그인 엔진의 루트 문맥은 비어 있다; 바탕 값은 `UiValues` 같은 읽기 전용 싱글턴으로, 0.8.0). Controls 스타일은 **Basic** 고정(`main`이 `QQuickStyle::setStyle`), `Shell`의 `palette`는 Theme 토큰에 묶음. `PanelRegistry`(좌 메뉴 패널 항목: `id`, `order`, `group`(구분선 묶음 번호), `titleKey`(번역 문맥 "Menu"의 한국어 원문 — C++에서 `QT_TRANSLATE_NOOP("Menu", …)`로 적고 QML이 `qsTranslate("Menu", titleKey)`로 그리며 `Translator.language`가 바뀌면 다시 평가), `icon`(아이콘 자원 URL), `component`(QML 컴포넌트 URL 또는 비어 있음); **자리 표시(Placeholder)** `registerPlaceholder(id, order, group, titleKey, icon)` — 아직 없는 **기여**의 메뉴 자리를 `Composition`이 등록; 모듈이 있어도 그 기여가 아직 없으면 자리 표시), `RuntimePanelRegistry`(좌 메뉴 둘째 쪽: 실행 중 더하기·고치기·지우기, 역할은 제목·아이콘·색 묶음·상태 글·상태 종류·켜짐·항목 있음·부제·첫 문제·자세히 대상; 가운데 패널의 화면은 `PanelProvider`가 자기 엔진에서 만든 C++ `QQuickWindow`를 내주고, 셸의 `RuntimePanelHost`가 Qt `WindowContainer`로 몸통 위에 둔다 — 바탕은 누가 공급하는지 모르고, 다른 엔진의 항목은 앱 장면에 들어오지 않는다; 앱 팝업이 몸통과 겹치는 동안 몸통은 정지 그림이고 자식 창은 숨는다; 0.8.0), `EngineGuard`, `UiValues`(읽기 전용, 모든 엔진), **슬롯**(`TopbarSlot` 왼쪽/가운데/오른쪽, `StatusChipSlot` 하단 왼쪽/오른쪽 — 둘 다 `registerPlaceholder`로 아직 없는 기능의 자리를 `Composition`이 잡아 둠(상단은 영역·묶음 번호·아이콘·아이콘만 여부·모양 `shape`(단추·드롭다운·표시; 0.0.4 §14), 하단은 쪽; 이름은 번역 문맥 "Bar"; 순서는 0.0.4 스펙 §15), `TopbarSlot.setHidden(id, hidden)`·역할 `hidden`(숨은 항목은 자리와 구분선이 사라지고 구분선은 보이는 항목끼리 셈), `RightTabSlot`(`registerTab(id, order, titleKey, component, placement)`; `placement` = `Top`(탭 줄 위 계기 칸, 하나만 — 둘째는 `UiError::TopTaken`) | `Tab`; 이름 번역 문맥 "RightTab"; 0.0.4 §3.2), `MapLayerSlot`(`registerLayer(id, order, component)`; `component`는 뿌리가 `MapItemGroup`(QtLocation)이고 `property var mapPane`을 가진 QML 파일 주소 — 지도 부품마다 모든 항목을 만들어 얹고 `z = order`(클수록 위), `platform/ui`는 QtLocation을 import하지 않고 주소만 든다; 0.5.0 스펙 §5.5; `MapPane.tapped(coordinate, position)`이 지도 누르기의 공통 입구이고 레이어가 `mapPane`으로 듣는다(새 슬롯 없음), 다만 `tapOwner`가 비었을 때만 `tapped`이고 주인이 있으면 `ownerTapped`다(0.7.0)), 하단바 맨 오른쪽 단추 `BottomActionSlot`; 공통 바탕 `SlotModel` — `add(entry)`·order 정렬·같은 id 거부·`SlotModel.setValue`(없는 id는 `UiError::UnknownId`)), `Navigator`(`open(panelId, arg)`, `openTab(tabId)`·`tabRequested`(우 탭)).
- **별도 창**: 기능 컨트롤러가 소유한 `SeparateWindow`가 창을 만든다(처음 열 때 같은 엔진의 루트 문맥에서, 창의 부모는 `SeparateWindow`, transientParent 없음, 닫으면 숨김). 자리는 `WindowPlacement`(화면 기준 좌표, 끌어오기 식)로 복원·저장하고, 창 일은 공용 도우미 `SeparateWindow`가 한다. `Composition`이 셸 창 닫기를 앱 종료에 잇는다. 플러그인 창(0.8.3)은 `addon`이 열린 플러그인 창마다 `SeparateWindow` 하나로 만든 앱 엔진의 겉창이고(처음 크기는 플러그인 뿌리의 implicit 크기, 없으면 800×600; 자리는 `plugin-records/<id>/window.json`; 다음 실행 때 저절로 열지 않음; 닫기는 숨김이 아니라 놓기), 그 안의 공용 `RuntimeWindowHost`가 플러그인 엔진의 C++ 자식 창을 든다.
- 기능 모듈의 `ui/register.cpp`가 `registerUi(uiRegistry, service)`(전역 부분이 없는 기체별 모듈은 `registerUi(uiRegistry)`)에서 패널·슬롯 기여·레이어를 등록하고 자기 컨트롤러를 만든다. **새 컨트롤러(0.1.0부터)는 형이 있는 QML 싱글턴**(`QML_ELEMENT`·`QML_SINGLETON`·`static create`, 객체는 `registerUi`가 만들어 C++가 소유, QML은 `Kgc.<Id>`를 명시해 import)으로 내서 qmllint가 이름을 검사하게 한다. `create()`는 `kgc::ui::appEngineOnly(engine, instance_.data())`로 앱 엔진에만 내준다(플러그인 엔진에서는 쓸 수 없음 — 기능의 `Kgc.<Id>`는 플러그인이 가져올 수 없고(import 거절), 가져올 수 있는 `Kgc.Addon`의 앱 싱글턴은 `create()`가 `nullptr`를 돌려줘 Qt 경고 "…returns a null pointer"가 나오며, 잰 `AddonController`는 값 없는 빈 형 객체; 인자 없는 생성자 금지; 검사 `qml_singleton_guard`, 0.8.0). 기존 컨텍스트 프로퍼티(`<id>Controller`)는 그 모듈을 고치는 버전에서 옮긴다(예외 한 번: `shellController`·`appSettingsController`는 0.5.0에서 옮기지 않고 따로 하는 작은 일에서 옮긴다). `shell`은 **잎 모듈**: 틀을 그리고 등록부를 읽어 배치만 한다(예외: 가운데 지도 부품 `MapPane`은 `map`의 QML을 직접 놓는다, 0.5.0).
- 컨트롤러(`<Id>Controller`)는 상태를 표시값으로 옮기고 서비스를 호출만. 판정은 서비스·ArmedPolicy.
- QML `import` 허용: `QtQuick*`·`QtQml*`, §2의 Qt 모듈(Location·Positioning·Multimedia·Graphs·Quick3D), `Kgc.Ui`, 자기 `Kgc.<Id>`, **순위표에서 아래인** `Kgc.<Id>`. 그 밖은 검사가 잡는다. 데이터 폴더 `plugins/` 아래의 플러그인 파일과 저장소의 예시 플러그인(`examples/plugins/`, `tools/check` 밖)은 저장소 코드가 아니라 `src/`의 규칙(가져오기·Timer·console·리터럴·크기)을 받지 않고 §9.9의 경계를 받는다; `tests/fixtures/plugins/`의 QML은 `tools/check`가 보므로 검사를 통과하는 최소 꼴만 둔다.

### 9.8 기여 등록(아래가 위에 보이는 법)

| 기여 | 누가 | 어디에 |
|---|---|---|
| 상단바 조작 띠(모드·ARM·이륙·착륙·RTL·일시정지·비상 정지) | `fly` | `TopbarSlot(가운데)` |
| 상단바 미션 선택·시작·WP | `mission` | `TopbarSlot(가운데)` |
| 상단바 연결 옵션(포트·속도·연결) | `link` | `TopbarSlot(오른쪽)` |
| 상단바 벨 | `notify` | `TopbarSlot(오른쪽)` |
| 상단바 AI 아이콘·패널 | `ai` | `TopbarSlot(오른쪽)` |
| 하단 기체 칩·연결 팝업 | `link` | `StatusChipSlot(왼쪽)` |
| 하단 센서 ✓/✕·배터리·RSSI 칩 | `vehicleInfo` | `StatusChipSlot(왼쪽)` |
| 하단 트래커·GCS GPS 칩 | `tracker`, `gcsposition` | `StatusChipSlot(오른쪽)` |
| 하단바 맨 오른쪽 단추(세컨드 패널, 앱 로그) | `secondPanel`, `analyze` | `BottomActionSlot` |
| 세컨드 패널 칸의 내용(0.8.3) | `addon`(플러그인 칸), 뒤에 앱 정보 부품을 내는 기능 | `CellContentRegistry`(id `<공급자>:<이름>`, 앞머리마다 공급자 `CellProvider`; 칸은 `secondPanel`이 그림) |
| 우 사이드바 탭 | `vehicleInfo`(계기·개요·상세·메시지), `logs`(로그), `preflight`(점검), **`mission`(미션, 순서 60)** | `RightTabSlot` |
| 지도 레이어 | `map`(궤적·홈·기체), `mission` 27(경로·표식·편집)·`missionTools` 80(편집 띠·토스트), 펜스·랠리는 그 버전, `fly`(목표·선회 `flyTarget` 25, 여기로 가기 창 `flyGoTo` 90), `tracker`(부채꼴), `terrain`(단면), `video`(PiP), `extras`의 ADS-B 모듈(교통), `addon`(플러그인 도형 `addonShapes` 28, 플러그인 알림 `addonToast` 85; 0.8.1) | `MapLayerSlot` — `map`이 그릇 |
| 가운데 지도 부품 `MapPane` | `map` | `shell`이 가운데에 놓음(순위 1 → 6) |
| 좌 메뉴 패널 | §3.1 좌 메뉴 모듈 | `PanelRegistry` |
| 좌 메뉴 둘째 쪽·가운데 플러그인 패널·창으로 열기(0.8.3) | `addon` | `RuntimePanelRegistry`(`hasWindow`·`openWindow`) |
| 앱 설정 '플러그인' 범주 | `addon`(`AddonSettingsSection`) | `appSettings`가 `Kgc.Addon`을 import(순위 2 → 3) |
| 정보 창 | `appSettings` | `Navigator.open("appSettings","about")` |

### 9.9 플러그인 경계(0.8.0)
- 플러그인마다 `QQmlEngine` 하나(빈 루트 문맥, import 경로 `qrc:/qt/qml` + Qt QML 폴더), 엔진 전용 URL 가로채기(Qt 모듈은 허용 목록 `kAllowedQtModules` — 약속한 여섯(QtQuick·Controls·Layouts·Shapes·Effects·QtQml)과 그것들·약속한 `Kgc.Ui` 부품이 안에서 부르는 모듈, 재서 정함 — 만, GPL 전용 Qt 모듈(Qt Graphs·Qt Quick 3D 등)은 넣지 않음(`PLUGIN-EXCEPTION.md`가 기대는 것), `Kgc`는 `Kgc.Ui`·`Kgc.Addon` qmldir만; 그 밖의 Qt 모듈(QtLocation·QtPositioning·QtGraphs 포함)·다른 `Kgc.*`·`Kgc.Addon`의 앱 전용 파일·플러그인 폴더 밖 파일·원격 코드·qmldir `plugin` 줄·`module` 줄에 `Qt…`·`Kgc…` 이름을 쓴 플러그인 폴더의 qmldir을 막음; 막은 모듈의 qmldir은 Qt가 거절하는 qmldir로 돌려 프로세스에 이미 등록된 C++ 형으로도 import되지 않게 함(`QtQml.WorkerScript`의 자동 import만 예외); URL 종류를 보고 경로를 풀고 정리한 뒤 견줌; 값 URL은 https·http만 넘기고 네트워크 공장이 https만 통과; `data:` 따위 그 밖 scheme 금지), HTTPS만인 네트워크 공장(멈춘 플러그인의 공장은 닫는다), 앱 싱글턴은 플러그인 엔진에서 쓸 수 없음(기능 화면의 `Kgc.<Id>`는 가져오기 거절, `Kgc.Addon`의 앱 싱글턴은 Qt 경고 "…returns a null pointer" — 잰 `AddonController`는 값 없는 빈 형 객체). 플러그인 항목은 앱 장면에 넣지 않는다: 패널·창·칸(0.8.3)은 C++ `QQmlComponent`로 만들어 Qt `WindowContainer`가 든 자식 창에(공용 `RuntimeWindowHost` — 패널은 셸, 칸은 세컨드 패널, 창은 `addon`이 만든 앱 엔진 겉창; 셸 `Loader` 금지), 지도 레이어는 `MapShapes` 데이터를 앱이 그림. 앱이 만든 플러그인 자식 창은 주인 창과 함께 등록하고, 주인 밖에서 보이거나 보이는 채 부모가 바뀌면 그 플러그인을 멈춘다; 떼기는 늘 창(`QWindow`) 숨기기 → `window = null` → 같은 호출에서 새 주인에 붙이거나 지우기(0.8.3). 창 지킴(`WindowGuard`): 플러그인 엔진이 띄운 창은 숨기고 그 플러그인을 멈추고, 플러그인 창이 300 ms 안의 누름 없이 초점을 가져가면 빼앗기 전에 마지막으로 제대로 초점을 받은 창(셸·세컨드 패널·플러그인 겉창, 또는 사용자가 안을 눌러 초점을 받은 플러그인 창)에 돌려주고 그때 그 창이 받는 초점 잃음·활성 바뀜은 삼키고 초점이 돌아가기 전에 빼앗은 창에 온 키는 그 창으로 보내며(앱 단추의 누름·길게 누르기가 끊기거나 놓은 뒤 확인되지 않게), 모달은 곧바로 비모달로. 프로세스 전체 값(앱 이름·판, `QStyleHints`의 쓸 수 있는 값)은 플러그인이 바꾸면 되돌리고 응용 글꼴은 지운다 — 그래서 앱 코드는 시작 뒤 그 값을 바꾸지 않고 색 구성을 요청하지 않으며(`setColorScheme`) 응용 글꼴(`FontLoader`·`QFontDatabase::addApplicationFont`)을 쓰지 않는다. `Qt.openUrlExternally`는 https·http(브라우저)와 그 플러그인 폴더 안의 폴더만 연다 — `file:` 처리기는 앱 전체라 플러그인을 켠 실행에서는 앱 코드도 `file:`로는 폴더만 열 수 있다(파일은 거부, 로그 `FileOpenRefused`; `--no-plugins`이면 처리기가 없다). 네이티브 메뉴는 앱 전체에서 끈다(`main.cpp`의 `Qt::AA_DontUseNativeMenuWindows`: 플러그인 `Menu`의 `Popup.Native`는 Windows에서 `QWindow`가 아닌 팝업 메뉴라 창 지킴이 보지 못한다; 앱의 메뉴도 Qt가 그린다). 단축키 지킴: 플러그인 단축키는 그 플러그인의 패널·창·칸 창에 초점이 있고 `WindowShortcut`일 때만; 앱의 `WindowShortcut`은 셸 창(과 그 자식 창)에 초점이 있을 때만, `ApplicationShortcut`은 늘(Qt 기본, 0.8.3)(QtQuick 비공개 함수, §2). 플러그인은 자기 창 부분을 사용자가 그 플러그인의 창(패널·창·칸)을 누르거나 놓거나 친 뒤 1초 안에만 `Addon.openWindow()`로 연다(0.8.3). `WorkerScript`를 쓰면 멈춘다. 응답 없음 감시(3초, `setInterrupted`; 첫 맥박 뒤에 켜지고 엔진은 QML보다 먼저 감시에 든다; 멈출 때 앱이 사건을 넘기던 객체의 플러그인을 먼저 끊어 본다 — 그 표시는 플러그인의 QML 객체·패널·창·칸 창이 받은 사건에만 남는다(`Qt.callLater`·Promise·XHR·`Image` 되부름·애니메이션은 표시 없음); 끊을 수 있는 것은 자바스크립트 실행뿐이라, 표시가 남은 사건에서 끊을 수 없는 Qt 안의 일로 멈췄으면 멈춤이 끝난 뒤 그 플러그인을 멈추고, 표시가 없으면 로그 `GUI stall not attributed`만 남긴다). 네이티브 코드(`.so`·`.dll`·`.dylib`, qmldir `plugin`)나 링크가 든 폴더와 폴더 이름 ≠ `id`인 폴더는 읽지 않는다. 문제·로그 줄은 같은 것을 합치고 10초에 20개까지. 보내기는 `Kgc.Addon` → 고정 방언에 있는 명령 번호만·거부 표·`ArmedPolicy`·`VehicleSender`/`CommandQueue`/`StepRunner`(양보 실행)/`ParamService`(따로 쓰기)(0.8.1). 앱 QML은 시스템 끌기(`Drag.Automatic`·`startDrag()`)를 쓰지 않는다(끌린 앱 항목이 플러그인 `DropArea`의 `drop.source`로 넘어간다). 플러그인은 믿고 쓰는 코드다: 한 프로세스 안이라 `QtQuick`의 파일 쓰기(`textDocument.saveAs`·`Canvas.save`·`saveToFile`), 클립보드, 끊을 수 없는 Qt 안의 일, 메모리 소진, Qt 결함의 충돌은 막지 못한다(0.8.0 스펙 §2 받아들이는 것 14). GCS 하트비트는 GUI 스레드에 그대로 둔다 — 플러그인이 GUI 스레드를 잡는 동안 나가지 않고, 얼어붙은 GCS는 기체에게 끊긴 것으로 보인다.

## 10. 로그·오류·알림·번역 (§17-6 확정)

- **로그 통로** `platform/app/log/LogFeed`: 파일에 쓴 줄과 같은 기록(`LogRecord`, seq)을 화면에 넘기는 유일한 통로. seq는 `publish`가 잠금 안에서 매기고 늘 queued로 낸다. 로그 화면이 낳은 `kgc.qt` 경고는 통로로 다시 내보내지 않는다(되돌이 막기; 막을 경로는 기능이 내고 조립이 넘김 — 바탕은 기능 경로를 모름). 다른 모듈은 로그 파일을 다시 읽지 않는다. `LogSink::setQtMessageTap` 하나가 Qt 메시지를 먼저 받을 수 있다(플러그인 console 귀속과 넘침 막기, 0.8.0).
- **로그**: 호출은 `KGC_LOG_DEBUG / KGC_LOG_INFO / KGC_LOG_WARN / KGC_LOG_ERROR(kCategory, EscEvent::FlashFailed, "Message", 값…)` **네 수준 매크로**(같은 모양; 이 문서에서 `KGC_LOG`라 하면 이 넷)로만(`qDebug`·`qInfo`·`qWarning` 직접 호출과 QML `console.log` 금지 — 검사). 카테고리는 모듈 경로(`kgc.comm.serial`, `kgc.esc`). 메시지는 **영어**(2026-10-27 사용자 결정): 짧은 구, 첫 글자 대문자, 마침표 없음, 값은 콜론 뒤, 절은 쉼표(`"Panel opened: esc"`). 한글을 넣지 않고 번역하지 않는다(앱 로그 창에도 원문 그대로). 사건은 모듈 `Events.h`의 열거(§6). `platform/app/log/LogSink`가 Qt 메시지 핸들러로 파일 회전(부팅 설정)과 비밀값 마스킹을 한다. tlog·포워딩에는 `comm/mavlink/signing`의 필터가 SETUP_SIGNING을 뺀다(R-N12·R-N23).
- **오류**: §6의 `ErrorCode`. 사용자 문구는 `tr()`.
- **알림**: `platform/app/notify/Notify`(저장·수준 `Info/Warning/Critical`·출처(기체·트래커·GCS·앱)·시각·읽음) — 상단 벨·토스트·TTS(`Speech`)가 읽는 한 입구. 기체 메시지 중 무엇을 알림으로 올릴지는 **기능 스펙(B4)이 정한다**. `Notify`가 생기기 전까지 기능의 실패 토스트는 기능 화면이 직접 보인다(params·fly·mission; `mission`은 파일 저장 성공도; `addon`은 플러그인 알림 토스트 — 레이어 `addonToast`, 수준 info·warning, 0.8.1). `Notify` 버전에서 옮긴다.
- **화면 문구 문체**(2026-11-28 사용자 결정): 화면·토스트·오류 글·안내의 한국어 원문은 **명사형 간결체** — "시동 실패", "기체 응답 없음", "연결 해제 후 시작 가능", "도착 후 제자리 정지". 끝 마침표 없음, 뜻 단위가 둘이면 가운데만 ". "("신호 없음. 기체가 14550으로 보내는지 확인"). 실패 알림 앞부분은 "… 실패". 확인 질문만 "…하시겠습니까?". 단추·이름표는 짧은 명사. 상태는 명령으로 읽히지 않게("연결됨", "시뮬레이터 멈춤"). 영어 번역의 뜻을 기준으로 쓴다. 코드 주석·docstring은 그대로 "…해요"체. 자세한 규칙과 용어표는 `specs/ui/text-style.md`.
- **플러그인 글**(0.8.0): 플러그인이 준 글(이름·설명·패널 안의 글·알림 글)은 앱의 번역 체계 밖이다(`name`·`description`은 언어별 글 객체에서 앱 언어 → `en` → 첫 항목으로 고른다). 플러그인 문제 글과 플러그인이 받는 `reason`은 영어 원문 그대로 화면(앱 설정 → 플러그인의 자세히, 가운데 오류 카드)에 보이고 번역하지 않는다(로그처럼). 앱 화면은 플러그인이 준 글을 글자 그대로 보인다(`Text.PlainText`; 플러그인 글이 든 로그 줄을 그리는 앱 로그 창 `LogView`도; 서식 글로 읽으면 앱 엔진이 그 안의 그림 주소를 거르지 않고 받는다, 0.8.0).
- **화면 문구를 만드는 순서**(2026-11-28 사용자 결정, 앞으로의 규칙): 스펙 §6에 영어를 먼저 정하고, 한국어는 영어를 기준으로 ChatGPT(Codex CLI)가 `specs/ui/text-style.md`대로 쓴 뒤 검토를 거쳐 PM이 확정한다. 확정한 한국어가 코드의 번역 원문이고 영어는 `i18n/kgc_en.ts`에 둔다(원문 언어는 그대로 한국어).
- **번역**: 원문 **한국어**, `i18n/kgc_en.ts`가 영어. `platform/app/i18n/Translator`가 언어를 바꾸고(`languageChanged`), `Composition`이 그 시그널을 `QQmlEngine::retranslate()`에 이어 재시작 없이 전환(플러그인 엔진은 `addon`이 같은 시그널에 이어 그 엔진마다 `retranslate()`한다, 0.8.0)(R-N16; Translator는 QML 엔진을 모름). 검사: C++의 한글 리터럴이 `tr(`·`QT_TR_NOOP(`·`QT_TRANSLATE_NOOP(` 밖에 있으면(`KGC_LOG` 메시지 안의 한글도 잡는다), QML의 `text:`·`title:`·`placeholderText:`·`ToolTip.text:` 리터럴이 `qsTr(` 없이 있으면 잡는다.
- **부팅 단계의 터미널 출력**(명령줄 옵션 설명·부팅 오류)은 번역기가 설치되기 전이라 **한국어 원문**을 그대로 보인다. 문자열 검사를 위해 `QT_TRANSLATE_NOOP("BootOptions", …)`로 표시하고, `.ts`의 영어는 나중에 터미널 출력을 번역할 때 쓸 자리로 둔다(지금은 화면에 나오지 않음).

## 11. 트래커 스케치 `tracker/` (R-D27)

- `tracker/`에 둔다(별도 프로그램, 층 규칙 없음, 크기 검사는 받음). 빌드 도구(PlatformIO/ESP-IDF)는 **트래커 기능 스펙에서** 정한다. `.github/workflows/tracker.yml`이 변종별 이미지를 만들고 패키징이 `firmware/tracker/<변종>/`에 넣는다(R-D28).
- 공용 헤더 `tracker/protocol/kgc_tracker_protocol.h`: **C99 헤더 전용**, `static inline` 함수가 바이트를 리틀 엔디언으로 직접 읽고 쓴다(패킹 구조체 금지 — MSVC/GCC 차이). 프레임 CRC·매직값·프로토콜 버전·명령 id·절대 한계는 **이 헤더에만**. GCS 쪽은 `features/tracker/internal/protocol/`이 이 파일 하나를 include한다(복사 금지; `src/` 밖 include 허용은 이곳뿐).
- 장치 설정(서보 범위·반전·중립·슬루·히스테리시스·편각·생존 시간)의 **주인은 ESP32 NVS**. GCS는 `TrackerStates`로 읽고 "설정 쓰기" 명령으로만 바꾼다. GCS 운영 설정에는 추적 대상·위치 출처·고정 좌표만.
- 평상시 연결은 `comm/rawport/RawPort`로 쥔다(PortRegistry 등록).

## 12. 모듈 설명서 `MODULE.md` 틀

```
# <모듈 id> (<바탕 n층 | 기능 순위 n>)
역할: 한 문장.
수명: 전역 | 기체별 | 혼합(전역 X + 기체별 Y).
받는 것: 읽는 상태 묶음·시그널·설정(이름으로).
주는 것: api/의 클래스·함수·시그널·상태 묶음.
기여: 등록하는 슬롯·패널·레이어.
의존: 쓰는 모듈(api 이름).
안 하는 것: 일부러 하지 않는 일과 그것을 하는 모듈.
흐름(사용자가 따라가는 진입점이 있으면): 1. … 2. …
```
- 100줄 이하. `api/`나 모듈 간 의존이 바뀐 커밋에서 함께 고친다(검사).

## 13. 용어집 (한국어 ↔ 식별자)

| 한국어 | 식별자 | 뜻 |
|---|---|---|
| 바탕 모듈 / 기능 모듈 / 조립 | `platform` / `feature` / `main` | §1 |
| 공개 인터페이스 / 내부 / 화면 | `api` / `internal` / `ui` | 모듈 폴더 |
| 화면 바탕 | `platform/ui` | 테마·부품·등록부·슬롯 |
| 기여 지점 / 이름으로 열기 / 자리 표시 | `Slot` / `Navigator` / `Placeholder` | §9.7·9.8 |
| 테마 / 테마 바탕 / 테마 판정 / 테마 바꾸개 / 유리 바탕 | `Theme` / `ThemeBase` / `resolveTheme`·`ThemeChoice`·`ThemeReason` / `ThemeSwitcher` / `GlassSurface` | §9.7 |
| 화면 설정값 노출 / 슬롯 바탕 / 배경·지도 바닥 / 가운데 안쪽 / UI 부품 목록 / 아이콘 그림 / 범위 판정 | `UiSettingValues` / `SlotModel` / `mapStage` / `centerViewport` / `uiGallery` / `IconGlyph` / `withinRange` | 부품 이름은 0.0.2 스펙 §3.5; `mapStage`는 배경과 가운데 지도를 담는 바닥(0.5.0) |
| 계기(자세 표시) / 빈 상태 / 우 탭 자리 | `AttitudeIndicator` / `EmptyState` / `RightTabPlacement` | 0.0.4 |
| 계기 모양 / PFD / HUD / OSD / 기체 3D / 자북 표시 | `ui.instrumentStyle` / `PrimaryFlightDisplay` / `HeadUpDisplay` / `osd*`(objectName 접두) / `VehicleAttitude3D` / `compassNorth` | 0.0.4 §12 |
| 세컨드 패널 / 칸 배치 / 하단 단추 슬롯 / 로그 통로 / 로그 기록 / 창 자리 / 화면 정보 / 별도 창 도우미 / 수준 이름 | `secondPanel` / `CellArrangement` / `BottomActionSlot` / `LogFeed` / `LogRecord` / `WindowPlacement` / `ScreenInfo` / `SeparateWindow` / `logLevelName` | 0.0.3 |
| 기체 / 활성 기체 / 컴포넌트 | `Vehicle` / `ActiveVehicle` / `Component` | |
| 링크 / 주 링크 / 원시 포트 / 포트 임대 / 포트 등록부 | `Link` / `PrimaryLink` / `RawPort` / `PortLease` / `PortRegistry` | §9.1 |
| 상태 묶음 / 주인 / 목록 상태 | `Bundle` / `Owner` / `ListModel` | §5 |
| 기능 비트마스크 | `Capability` | |
| 펌웨어 플러그인 / 명령 단계 | `FirmwarePlugin` / `CommandStep` | §8 |
| 송신 문 / 링크 하트비트 / 송신 종류 / 명령 큐 | `VehicleSender` / `LinkHeartbeat` / `OutboundKind` / `CommandQueue` | §9.2 |
| 작업 종류 / 기체 범위 | `OperationKind` / `VehicleScope` | 시동 중 규칙 판정 |
| 작업 잠금 / 시동 지킴이 / 시동 중 규칙 / 재부팅 구간 / 작업 시동 감시 | `WorkLock` / `ArmGuard` / `ArmedPolicy` / `RebootWindow` / `JobArmWatch` | |
| 포트 손잡이 / 바이트 스트림 / 해제 핸들 | `RawPort` / `ByteStream` / `Releaser` | §9.1, §9.4 |
| 상태 구조체 | `LinkBundle`·`ArmingBundle`·`AttitudeBundle`·`PositionBundle`·`GpsBundle`·`BatteryBundle`·`CapabilitiesBundle` | §5, 0.1.0 |
| 연결 낱말 | `MavlinkParser` / `dropV1NonHeartbeat` / `LinkConfig` / `LinkError` / `UdpLink` / `SerialLink` / `LinkService` / `LinkController` / `UdpPeers` / `serialErrorClosesLink` / `noVehicleTooLong` / `PortInfo` | 0.1.0, 0.1.1, 0.2.0 |
| 굽기 낱말 | `Bootloader` / `FirmwareImage` / `FlashWorker` / `crc32Bootloader` / `scanManifest` / `pickCandidate` | 0.2.0 |
| 보드 이름 맞추기 낱말 | `usbName` / `usbNameFromSysfs` / `usbNameWindows` / `BoardMatch` / `nameMatches` / `recognize` / `preselect` / `MatchResult` / `OtherBoard` / `ManifestBoard` / `ManifestScan` / `Px4Board` / `px4Boards` / `manifestOtherBoards` / `px4OtherBoards` / `otherBoards` / `showOtherBoards` | 0.4.1 |
| 명령·HTTP 낱말 | `CommandLong` / `CommandOptions` / `CommandResult` / `HttpRequest` / `HttpOptions` / `gunzip` | 0.2.0 |
| 기체 낱말 | `StreamRequest` / `VehicleSelection` / `isLinkLost` / `VehicleInfoValues` | 0.1.0 |
| 작업 | `Job` | §9.4 |
| 서비스 / 컨트롤러 / 패널 / 메뉴 | `Service` / `Controller` / `Panel` / `Menu` | |
| 파라미터 / 묶음(계열) / 작업 단위 묶음 | `Param` / `ParamGroup` / `TaskSet` | |
| 파라미터 트리 / 마디 / 가지 / 잎 / 접두어 / 펼침 / 펼침 표시 / 첫 단계 / 전체(줄) / 묶음 제목 | `ParamTree` / `ParamNode` / `branch` / `leaf` / `prefix` / `expanded` / `paramsNodeToggle_`(objectName 접두) / `depth` 0 / `"*"` / `paramGroupTitle` | 0.4.2 |
| 파라미터 트리 낱말 | `buildParamTree` / `underParamNode` / `visibleParamNodes` / `paramNodeText` / `ParamTreeModel` / `setNames` / `toggle` / `expandTo` / `collapseAll` / `contains` / `isExpanded` / `key`·`depth`·`count`(마디 필드·역할) / `tree` / `nodeKey` / `setNodeKey` / `toggleNode` / `nodeLabel` / `paramsNode_`(objectName 접두) / `paramTreeIndent` / `paramTreeRowHeight` | 0.4.2 |
| 대기값 / 파라미터 설명 데이터 / 파일 비교 | `pending` / `ParamMeta` / `FileDiff` | |
| 미션 / 미션 편집기 / 유도 명령 / 미션 서비스 | `Mission` / `MissionEditor` / `GuidedAction` / `MissionService` | 0.7.0 |
| 시동 / 해제 / 비상 정지 / 길게 눌러 확인 | `Arm` / `Disarm` / `EmergencyStop` / `HoldToConfirm` | |
| 기체 구성도 / 부품 표식 | `Layout` / `LayoutMarker` | 5.5절 |
| 안테나 트래커 / 받침 정면 방위 | `Tracker` / `BaseHeading` | 5.4절 |
| 알림 / 기체 메시지 | `Notification` / `VehicleMessage` | |
| 앱 로그 / 텔레메트리 로그 / 기체 로그 | `AppLog` / `TelemetryLog` / `OnboardLog` | |
| 로그 사건 / 기체 이벤트 | `LogEvent` / `VehicleEvent` | 우리 로그 / PX4 events |
| 로그 수준 | `LogLevel`(Debug·Info·Warn·Error), `parseLogLevel` | `app/log` api의 enum과 이름 변환, 부팅 설정이 넘김 |
| 운영 설정 / 부팅 설정 / 고정값 / 비밀값 / 모듈 id | `Setting` / `BootOption` / `Constant` / `Secret` / `ModuleId` | |
| 펌웨어 세팅 모듈 / 안전·페일세이프 모듈 / 연결 모듈 / 참고 모듈 / 시뮬레이션 모듈 | `fcFlash` / `failsafe` / `link` / `reference` / `sitl` | 기능 id |
| 시뮬레이터 / 시뮬레이션 기체 종류 / 배포판 / 홈 위치 / 속도 배수 / 값 초기화 | `Simulator` / `SitlVehicle` / `SitlRelease` / `SitlHome` / `speedup` / `wipe` | 0.4.0 |
| 시뮬레이션 낱말 | `SitlService` / `SitlController` / `SitlState` / `SitlPlatform` / `SitlFile` / `SitlError` / `SitlDownload` / `SitlHomeField` / `sitlFiles` / `sitlFolderName` / `sitlModel` / `sitlRunFolderName` / `sitlArguments` / `checkHome` / `ChoiceCard` / `cacheSitl` / `kUdpPort` / `<이름>Default`(설정 기본값 접근자) | 0.4.0 |
| 지도 부품 / 지도 서비스 / 지도 종류(위성·하이브리드·일반) / 지도 제어 / 기체 표식 목록 / 보던 곳 / 따라가기 / 궤적 / 영역 받기 / 타일 공급 / 타일 저장소 / 덩이 저장소 / 기체 홈 위치 / 지도 위치 있음 / 타일 서버 바꾸기 / 시험용 인증서 | `MapPane` / `MapService` / `settings::MapType`(`Satellite`·`Hybrid`·`Road`) / `MapController` / `VehicleMarkerModel` / `SavedView`(`lat`·`lon`·`zoom`) / `follow` / `trail` / `MapDownload` / `TileSource` / `TileStore` / `BlobStore` / `homeLatDeg`·`homeLonDeg`·`homeAltAmslM`·`updateHomePosition`(`HomePositionUpdater`) / `isMapPosition` / `tileHost`(`--tile-host`, `parseTileHost`) / `tileCa`(`--tile-ca`, `trustCertificateFile`, `exitBadCertificate`) | 0.5.0 |
| 타일 낱말 | `tileUrl` / `tileKey` / `TileXY`(`x`·`y`) / `TileRange`(`x`·`y`·`columns`·`rows`) / `tileOf` / `tileRange` / `tileCount` / `metersPerPixel` / `ScaleBarLength`(`meters`·`pixels`) / `scaleBar` / `scaleLabel` / `sizeText` / `tileImageFormat` / `tileErrorName` / `planDownload` / `appendTrailPoint` | 0.5.0 순수 함수 |
| 지도 서비스 낱말 | `mapType` / `setMapType` / `mapTypeChanged` / `language` / `setLanguage` / `languageChanged` / `vehicles` / `startDownload` / `downloadJob` / `dismissDownload` / `downloadChanged` / `requestStoreSize` / `storeSizeReady` / `clearStore` / `storeCleared` / `storeFailed` / `trailOf` / `clearTrails` / `trailPointAdded` / `trailsCleared` / `lastView` / `saveView` / `TrailBook`(`pointAdded`·`cleared`) / `MapDownloadJob`(`job`·`start`) / `TileTicket` / `Pending`(단계 `Pin`·`Lookup`·`Http`) / `Waiter`(`ticket`·`done`; 깃발 `pin`은 덩이 저장소 낱말) / `fetch` / `cancel` / `onlineAgain` / TileStore 멤버 `lookup`·`found`·`missing`·`save`·`pinned`·`size`·`sized`·`failed` / `tileSource`(자유 함수) / `MapServicePrivate` / `storeThread`·`store`·`storeBroken`(`MapService::Private`) / `mapLifetime` / `createUiRegistry` | 0.5.0 |
| 지도 화면 낱말 | `MapInput` / `MapControls` / `MapScaleBar` / `MapDownloadCard` / `TrailLayer` / `HomeLayer` / `VehicleLayer` / `MapControllerStore`(나눈 파일) / `mapPane`(레이어·제어·카드 속성) / `mapTrails`·`mapHomes`·`mapVehicles`(레이어 id) / `layer`(레이어 위임자 속성) / `showControls` / `rememberView` / `selecting` / `armPending` / `map`(MapPane 별칭·입력·축척 속성) / `layers` / `reportLayerFailed` / `mapTypeNames` / `activeSysid` / `activeSysidChanged` / `activeCoordinate` / `activeHasPosition` / `activePositionChanged` / `minZoom` / `maxZoom` / `saveViewDelayMs` / `scaleFor`(`pixels`·`label`) / `estimateText` / `planError` / `downloadRunning` / `downloadFailed` / `downloadResultText` / `downloadError` / `refreshStoreSize` / `storeTotalText` / `storePinnedText` / `storeError` / `storeChanged` / `step`(`view`·`select`·`plan`·`download`) / `area` / `zoomFrom` / `zoomTo` / `choose` / `zoomAround` / `areaBetween` / `lastArea` / `startCentroid` / `dragAnchor` / `userPanned` / `selectionMoved` / `selectionDone` / `sysid`·`coordinate`·`heading`·`active`·`homeCoordinate`·`hasHome`·`hasPosition`(역할) / `registerLayer`·`component`(MapLayerSlot) / `downloadCard`(MapControls 속성) / QML id `pane`·`canvas`·`input`·`wheelHandler`·`saveViewTimer`·`card`·`popup`·`marker`·`zoomFromBox`·`zoomToBox`·`tilde`·`controls`·`attribution` | 0.5.0 |
| 지도 objectName | `centerMap` / `mapCanvas` / `mapInput` / `mapDrag` / `mapSelectDrag` / `mapWheel` / `mapPinch` / `mapSelectionRect` / `mapLayer_` / `mapTrail_` / `mapHome_` / `mapVehicle_`(접두) / `mapScaleBar` / `mapScaleLabel` / `mapScaleLine` / `mapAttribution` / `mapControls` / `mapZoomIn` / `mapZoomOut` / `mapFollow` / `mapTypeButton` / `mapTypePopup` / `mapTypeChoice` / `mapClearTrails` / `mapStoreButton` / `mapDownloadCard` / `mapCardInputBlock` / `mapCardTapBlock` / `mapControlsInputBlock` / `mapStoreText` / `mapStoreError` / `mapDownloadArea` / `mapStoreClear` / `mapSelectHint` / `mapSelectCancel` / `mapZoomFrom` / `mapZoomTo` / `mapPlanCount` / `mapPlanType` / `mapPlanLimit` / `mapDownloadStart` / `mapReselect` / `mapPlanCancel` / `mapDownloadJob` / `mapDownloadResult` / `mapDownloadClose` / `panelInputBlock` / `panelTapBlock` / `mapStoreLimitField` / `mapTrailSpacingField` / `mapTrailLengthField` / `mapAutoFollowToggle` | 0.5.0 |
| 본 타일 저장 한도 / 궤적 점 간격 / 궤적 최대 점 수 / 따라가기 자동 켜기 | `tileStoreLimitMb` / `trailMinMeters` / `trailMaxPoints` / `autoFollow`(설정과 `MapController` 속성; 바뀜 신호 `…Changed`, 범위 속성 `…Min`·`…Max`) / TileStore `setLimit` | 0.5.0 설정 |
| 지도 플러그인 낱말 | provider `kgc` / `KgcGeoServiceFactory` / `KgcMappingEngine` / `KgcTileFetcher` / `KgcTileReply`(`deliver`) / `KgcTileCache` / `kgc_plugin.json` / `refreshVisible` / `Qt6::LocationPrivate` / `qt_private`(검사) | 0.5.0 |
| 지도 고정값·설정·토큰 | `kMinZoom` / `kMaxZoom` / `kTileSize` / `kMaxMercatorLatitude` / `kMetersPerPixelAtZoom0` / `kBytesPerKilobyte` / `kMaxDownloadTiles` / `kEvictEverySaves` / `kAvgTileBytes` / `kDownloadParallel` / `kSaveViewDelayMs` / `kTileTimeout` / `kOnlineProbeInterval` / `kTileMemoryCacheBytes` / `kTileExtraTextureBytes` / `kTileSourceProperty` / Timeout `mapOnlineProbe` / 연결 이름 `mapTiles` / `map.mapType` / `map.lastLatitude` / `map.lastLongitude` / `map.lastZoom` / `map.tileStoreLimitMb` / `map.trailMinMeters` / `map.trailMaxPoints` / `map.autoFollow` / `mapVehicle`·`mapVehicleOther`·`mapVehicleOutline`·`mapTrail`·`mapHome`·`mapHomeInk`·`mapSelection`(색) / `mapVehicleSize`·`mapHomeSize`·`mapTrailWidth`·`mapScaleMaxWidth`·`mapScaleTickHeight`·`mapControlGap`·`mapCardWidth`·`mapSelectionWidth`(크기) | 0.5.0 |
| 지도·저장소·HTTP 오류와 로그 | `MapError`(`TooManyTiles`·`BadZoomRange`·`DownloadBusy`·`TileFailed`·`StoreFailed`) / `MapEvent`(`StoreReset`·`StoreFailed`·`TileFailed`·`DownloadStarted`·`DownloadFinished`·`DownloadCancelled`·`LayerFailed`) / `StoreError`(`OpenFailed`·`QueryFailed`) / `StoreEvent`(`Opened`·`OpenFailed`·`QueryFailed`) / `HttpError::BadCertificate`·`HttpError::HttpStatus` / `failureOf` / `kHttpErrorStatusMin` / `NetEvent::CertificateTrusted` | 0.5.0 |
| 덩이 저장소 낱말 | `app/store` / `open` / `get` / `put` / `pin` / `totalBytes` / `pinnedBytes` / `evictUnpinned` / `clear` / `blobs`(표: `data`·`bytes`·`pinned`·`used`; 열쇠 열은 있는 낱말 `key`) / `blobs_evict`(색인) | 0.5.0 |
| 정수 확대 / 휠 모음 / 잔 값 흐름 / 핀치 끝 맞춤 / 타일 화소 배수 / 다른 배수 대신 쓰기 | `ZoomStep`(파일) / `wheelStep` / `WheelStep`(`steps`·`sum`·`fine`) / `zoomStepTarget`(인자 `current`) / `pinchSnapTarget`(인자 `startZoom`·`endZoom`) / `wheelStep`의 인자 `sinceStepMs` / `tilePixelRatioFor`(인자 `screenRatio`) / `tilePixelRatio` / `setTilePixelRatio` / `tilePixelRatioChanged` / `fallbackStale` / `decideTileRatio`(인자 `logAlways`) / `startFallback` / `fallbackServed_` / 멤버 `tilePixelRatio_`(TileSource)·`ratio_`(MapDownloadJob)·`pixelRatio_`(KgcTileCache) / `Pending`의 단계 `Fallback`·필드 `ratio`·`fallbackError` / 인자 `ratio`(`tileUrl`·`tileKey`·`fetch`·`MapDownloadJob`) / `KgcTileCache` 생성자 인자 `pixelRatio` / `wheelGestureTimeout` / QML `wheelSum`·`wheelFine`·`lastStepTime`·`pinchStartZoom`·`pinchPoint`·지역 `wheel` / `kWheelNotch` / `kWheelStepIntervalMs` / `kWheelGestureTimeout` / `kPinchSnapMin` / `kZoomEpsilon` / `kHighDpiMinRatio` / `kHighDpiBytesFactor` / `MapEvent`의 `TileRatio`·`WheelInput` / 키 끝 `@2`·주소 끝 `&scale=2` | 0.5.1 |
| 고도·거리 함수 / 고도 틀 / 위치 앎 | `app/geo` / `Geodesy`·`distanceMeters`·`kEarthMeanRadiusM` / `Altitude`·`AltitudeFrame`(`Amsl`·`RelativeHome`·`AboveCurrent`)·`altitudeIn`·`heightIn` / `isKnownPosition` | 0.6.0 |
| 명령 낱말 | `CommandInt`(`frame`·`x`·`y`·`z`) / `CommandOptions`의 `kind`·`preempt` / `CommandFailure::Preempted` / `kEmergencyStopMagic`(`safety.h`) | 0.6.0 |
| 비행 상태·기체 항법 목표 | `FlightBundle`(`landedState`·`vtolState`)·`flight`·`flightChanged`·`updateFlight`(`FlightUpdater`)·`kFlightStale` / `NavTargetBundle`(`latDeg`·`lonDeg`·`altM`·`orbitRadiusM`·`orbitLatDeg`·`orbitLonDeg`·`targetCount`)·`navTarget`·`navTargetChanged`·`updateNavTarget`·`updateOrbit`·`isStale`(`NavTargetUpdater`)·`kNavTargetStale` / `vehicleMessage`·`statusTextOf`(`StatusTextUpdater`) / Owner 멤버 `consumeNavigation`·`clearFlight`·`expireFlight`·`expireNavTarget`·`flightAtMs_`·`targetAtMs_`·`orbitAtMs_` | 0.6.0 |
| 비행 데이터(플러그인) | `VehicleClass`(`Unknown`·`Multicopter`·`FixedWing`·`Vtol`·`Other`) / `FlightShape`(`Hover`·`Forward`) / `TakeoffKind`(`None`·`WithAltitude`·`FixedAltitude`) / `CommandForm`(`Long`·`Int`) / `CommandStep` 칸 `form`·`command`·`param1`~`param7`·`frame`·`x`·`y`·`z`·`confirmModes`·`confirmArmed` / `FlightMode`(`customMode`·`name`·`pilotControlled`) / `MessageInterval`(`messageId`·`intervalUs`) / `LoiterCircle`(`show`·`radiusM`·`clockwise`) / `vehicleClassOf` / `flightShapeOf` / `messageIntervals` / `vtolStateDecidesClass` / `launchOnArmModes` / `flightModes` / `guidedMode` / `setModeSteps` / `armSteps` / `disarmSteps` / `emergencyStopSteps` / `takeoffKind` / `takeoffAltitudeParam` / `takeoffAltitudeFrame` / `takeoffSteps` / `landSteps` / `rtlSteps` / `pauseSteps` / `goToAltitudeFrame` / `goToSteps` / `loiterRadiusParam` / `vtolHoverParam` / `loitersAtTarget` / `loiterCircle` / 내부 `armStep`·`modeStep`·`repositionStep`·`px4Mode`(`Steps`)·`ArduPilotModes`·`ArduPilotFly`·`Px4Fly`·`VehicleClass.cpp` / `kCoordinateScale`·`kExtendedSysStateIntervalUs`·`kLoiterRadiusDefaultM`·`kLoiterRadiusSmallM`·`kPx4KeepLatLonMajor`·`kPx4KeepLatLonMinor` / Vehicle `requestMessageIntervals`·`requestMessageInterval`·`requestMessage` | 0.6.0 |
| 유도 한계 | `safety.guidedMaxDistanceM`·`safety.guidedMinAltitudeM`·`safety.guidedMaxAltitudeM`(모듈 id `safety`) / `GuidedLimits`(`maxDistanceM`·`minAltitudeM`·`maxAltitudeM`)·`guidedLimits` / `GuidedCheck`(`Ok`·`TooFar`·`TooLow`·`TooHigh`)·`checkGuided` | 0.6.0 |
| 상단바 숨김 | `setHidden` / `hidden`(역할) / `SlotModel::setValue` / `UiError::UnknownId` | 0.6.0 |
| 비행 조작 모듈 낱말 | `fly`(`kgc_fly`·`Kgc.Fly`) / `FlyService` / `FlyController` / `FlyTypes` / `FlyActionKind`(`Arm`·`Disarm`·`EmergencyStop`·`Takeoff`·`Land`·`Rtl`·`Pause`·`SetMode`·`GoTo`) / `GoToState`(`None`·`Sending`·`Accepted`·`Confirmed`) / `GoToTarget`(`latDeg`·`lonDeg`·`altitudeRelM`·`state`) / `FlyCapabilities`(`vehicleClass`·`shape`·`classKnown`·`takeoff`·`takeoffFixedAltitudeM`·`takeoffAltitudeParam`·`land`·`rtl`·`pause`·`goTo`·`loitersAtTarget`·`modes`·`launchOnArmModes`) / `FlyReadiness`(`arm`·`disarm`·`emergencyStop`·`takeoff`·`land`·`rtl`·`pause`·`setMode`·`goTo`) / `FlyInputs`(`capabilities`·`linkOk`·`armed`·`landedState`·`hasPosition`·`hasHome`·`busy`·`modeId`) / `readinessOf` / `modeChoosable` / `actionName` / `flyErrorName` / `actionFailureText` / `GoToTracker`(`begin`·`accept`·`watch`·`fail`·`clear`·`changed`·`rejected`·`watchEnded`·`previous_`·`guidedMode_`·`seenCount_`·`lastVehicleTarget_`·`watching_`) / 서비스 `capabilities`·`readiness`·`busy`·`arm`·`disarm`·`emergencyStop`·`takeoff`·`land`·`rtl`·`pause`·`setMode`·`checkGoTo`·`goTo`·`distanceToM`·`target`·`loiter`·`capabilitiesChanged`·`readinessChanged`·`targetChanged`·`loiterChanged`·`actionFinished`·`refresh`·`paramValue`·`start`·`pendingReason_` / `FlyChecks`·`FlyText`(파일) / `registerFly`(조립) | 0.6.0 |
| 비행 화면 낱말 | 컨트롤러 속성 `hasVehicle`·`sysid`·`vehicleText`·`modeText`·`currentMode`·`modes`(항목 `customMode`·`name`·`choosable`)·`armed`·`busy`·`canArm`·`canDisarm`·`canEmergencyStop`·`canTakeoff`·`canLand`·`canRtl`·`canPause`·`canSetMode`·`canGoTo`·`takeoffKind`·`takeoffFixedText`·`takeoffAltitude`·`guidedMaxDistanceM`·`guidedMinAltitudeM`·`guidedMaxAltitudeM`(+`…Min`·`…Max`)·`guidedAltitudeFrom`·`guidedAltitudeTo`·`vehicleCoordinate`·`targetVisible`·`targetPending`·`targetCoordinate`·`targetText`·`loiterVisible`·`loiterRadius`·`loiterText`·`goToHint` / 신호 `vehicleChanged`(활성 기체가 바뀔 때만)·`stateChanged`·`readinessChanged`·`takeoffAltitudeChanged`·`limitsChanged`·`vehicleCoordinateChanged`·`targetChanged`·`loiterChanged`·`toast` / 함수 `goToProblem`·`defaultGoToAltitude` / QML 파일 `FlyVehicle`·`FlyMode`·`FlyArm`·`FlyTakeoff`·`FlyLand`·`FlyRtl`·`FlyPause`·`FlyEmergencyStop`·`FlyHoldButton`·`FlyTargetLayer`·`FlyGoToLayer`·`FlyGoToWindow` / QML 속성·함수 `danger`·`pressedSysid`·`pressedArmed`·`chosen`·`chosenEntry`·`chosenName`·`chosenChoosable`·`point`·`open`·`openAt`·`close`·`sysid`(창)·`flipX`·`flipY`·`prepare`·`problem`·`cancelled`·`sent` / QML id `toastPopup`·`toast`·`toastTimer`·`popup`·`altitudeBox`·`goToWindow`·`content`·`loiterLabel`·`stopButton` / 레이어 id `flyTarget`·`flyGoTo` | 0.6.0 |
| 비행 objectName | `topbar_fly.vehicle`~`topbar_fly.emergencyStop`(여덟) / `flyVehicleText` / `flyBusy` / `flyEmergencyStopTip` / `flyToast` / `flyToastText` / `flyModePopup` / `flyModeChoice_`(접두) / `flyModeChosen` / `flyModeConfirm` / `flyModeCancel` / `flyTakeoffWindow` / `flyTakeoffAltitude` / `flyTakeoffFixed` / `flyTakeoffConfirm` / `flyTakeoffCancel` / `flyGoToTarget` / `flyGoToTargetLabel` / `flyLoiterCircle` / `flyLoiterLabel` / `flyGoToPreview` / `flyGoToWindowItem` / `flyGoToWindow` / `flyGoToInputBlock` / `flyGoToTapBlock` / `flyGoToTitle` / `flyGoToPosition` / `flyGoToDistance` / `flyGoToAltitude` / `flyGoToHint` / `flyGoToProblem` / `flyGoToConfirm` / `flyGoToCancel` / `guidedMaxDistanceField` / `guidedMinAltitudeField` / `guidedMaxAltitudeField` | 0.6.0 |
| 비행 고정값·토큰·오류·로그 | `kTargetConfirmTimeout` / `kTargetMatchMeters` / `kTargetMismatchCount` / `kDefaultTakeoffAltitudeM` / Timeout `flyTargetConfirm` / `flyTarget`·`flyLoiter`(색) / `flyTargetSize`·`flyTargetLineWidth`·`flyLoiterWidth`·`flyWindowWidth`·`flyModePopupWidth`·`mapLabelGap`(크기) / `flyToastMs` / `FlyError`(`NoLink`·`NoAck`·`Denied`·`Unsupported`·`TemporarilyRejected`·`Failed`·`ModeNotChanged`·`ArmNotChanged`·`TargetRejected`·`Busy`·`NotReady`·`HomeUnknown`·`PositionUnknown`·`TooFar`·`AltitudeOutOfRange`·`Preempted`·`PolicyDenied`·`Gone`·`TargetWithoutMode`) / `FlyEvent`(`ActionStarted`·`ActionFinished`·`ActionFailed`·`GoToSent`·`GoToConfirmed`·`GoToRejected`·`GoToUnreported`·`TargetCleared`) | 0.6.0 |
| 지도 누르기·고도 글 | `tapped`(MapInput·MapPane 신호) / `mapTap`(objectName) / `altitudeText`·`AltitudeText`(역할) / `mapVehicleAltitude_`(objectName 접두) | 0.6.0 |
| 시뮬레이션 쿼드플레인 | `SitlVehicle::QuadPlane` / `settings::Vehicle::Quadplane`(생성) / `quadplane`(설정 값·모델·폴더) / `kQuadPlaneParams` / `sitlVehicle_quadplane` | 0.6.0 |
| 늦은 이유·GPS 고정 전 위치 | `actionReason`(FlyService 신호) / `gatePosition` / `kPositionFixMin` | 0.6.0 |
| 기울인 지도 / 3D 보기 / 위에서 보기 / 기울기 / 시야각 / 기울인 지도 셈 / 지도 카메라 / 오른쪽 끌기 | `tilt`(Qt `Map.tilt`, 0 = 위에서 보기; `SavedView` 필드·`lastView`의 `"tilt"`·`saveView`와 MapController `saveView`·`poleOffset`·`screenHeading`의 인자·MapPole `ground`의 지역)·`tilted`(MapPane; `FlyGoToWindow.prepare`의 인자) / `fieldOfView`(Qt `Map.fieldOfView`; MapController 인자) / `TiltMath`(파일) / `MapCamera`(`width`·`height`(MapController 인자)·`tiltDeg`·`fieldOfViewDeg`·`zoom`(있는 낱말, 새 쓰임; MapController 인자·MapPole `ground`의 지역)) / `dragTilt`(인자 `startTilt`·`dyPixels`) / `tiltFromSaved`(인자 `stored`) / `TiltMath.cpp`·`test_T1_tilt_math.cpp`의 지역·인자 이름: §5.2 식 기호 그대로 `t`·`k`·`A`·`B`·`ppm`·`Hh`·`Q`·`D0`·`D1`·`s`·`L`·`z`·`u`·`h`·`r`·`X`·`Y`(`dx`·`dy`는 둘째 행 `PoleOffset`)와 인자 `camera` / `kFieldOfView` / `kTiltDefault` / `kTiltMin` / `kTiltMax` / `kTiltPerPixel` / `map.lastTilt` / `tiltDefault`(MapController) / `tiltStart`(MapInput) / objectName `mapTilt`·`mapTiltDrag` / 아이콘 `badge-3d` | 0.6.1 |
| 고도 기둥 / 그림자 점 / 기둥 꼭대기 / 화면 기수각 / 숫자 고도 / 착륙함(표식) | `MapPole`(QML; `map`·`coordinate`(있는 낱말, 새 쓰임)·`heightM`(`poleOffset`·MapController 인자)·`color`·`dashed`·`markerSize`·`viewportRevision`·`bumpViewport`·`ground`(MapController 인자)·`offset`·`shown`·`topX`·`topY`) / `PoleOffset`(`valid`·`dx`·`dy` — `dx`·`dy`는 §5.2 식 기호) / `poleOffset`(인자 `groundX`·`groundY`·`latitudeDeg`·`minLength`(MapController 인자); MapController는 `latitude`, 나머지 인자는 첫 행·이 행의 낱말) / `screenHeading`(인자 `headingDeg`; MapController는 `heading`(있는 낱말, 새 쓰임)) / `kPoleMinAltitudeM` / `altitudeRelM`·`AltitudeRelM`(VehicleMarkerModel 역할) / `landed`·`Landed`(VehicleMarkerModel 역할, 착륙 상태 땅이면 참) / `targetAltitude`(FlyController) / `previewAltitude`(FlyGoToWindow) / 토큰 `mapShadow`(색)·`mapPoleWidth`·`mapPoleMinLength`(크기)·`mapPoleOpacity`(수) | 0.6.1 |
| 고도 기둥 objectName·QML id | `mapVehiclePole_`·`mapVehicleArrow_`(접두) / `mapPoleLine` / `mapPoleShadow` / `flyGoToTargetPole` / `flyGoToTargetMark` / `flyGoToPreviewPole` / `flyGoToPreviewMark` / QML id `mapPole`(MapPole 뿌리)·`mapVehicles`(VehicleLayer 뿌리; 있는 낱말, 새 쓰임)·`pole`·`arrow`(VehicleLayer)·`flyTarget`(FlyTargetLayer 뿌리, `layer`에서 바꿈; 있는 낱말, 새 쓰임)·`targetPole`·`targetMark`·`previewPole`·`previewMark` / 지역 `view`(화살표 rotation; 있는 낱말, 새 쓰임)·`center`·`fov`·`revision`(MapPole `ground`; 같은 곳의 `zoom`·`tilt`는 첫 행) / `FlyGoToWindow.prepare`의 새 인자 `mapHeight`(`prepare`는 있는 낱말, 새 쓰임; 새 인자 `tilted`는 첫 행; `flipY`는 그대로 "창이 점 아래") | 0.6.1 |
| 이어 그리기 / 그린 자리 / 이어 돌리기 / 바로 옮김 / 이어 그릴 기체 | `MotionMath`(파일) / `MotionPose`(`latDeg`·`lonDeg`·`heightM` — 있는 낱말, 새 쓰임) / `MotionTrack`(`from`·`to`·`atMs`·`spanMs`) / `TurnTrack`(`fromDeg`·`toDeg`·`atMs`·`spanMs`) / `glides`(인자 `armed`(있는 낱말, 새 쓰임)·`groundSpeedMs`(`PositionBundle` 필드 이름 그대로)) / `trackFix`(인자 `track`·`fix`·`glide`·`nowMs`) / `shownAt` / `isMoving` / `trackTurn`(인자 `headingDeg` — 있는 낱말, 새 쓰임) / `shownTurn` / `isTurning` / `trailReached`(인자 `heldMs`) / 파일 안 `isKnown`·`shortWay`·지역 `next`·`shown`·`away`·`heights`·`rise`·`part` / `test_T1_motion_math.cpp`의 지역 이름은 §8 T1 그대로(`A`·`B`·`C`·`F`·`M`·`N`·`g`·`u`·`v`·`w`) / `kMotionSpan` / `kTurnSpan` / `kMotionJumpM` / `kMotionMinM` / `kMotionMinRiseM` / `kTurnMinDeg` / `kMotionMinSpeedMs` | 0.6.2 |
| 그린 값(표식) / 붙들어 둔 궤적 점 / 닿은 궤적 점 / 그린 활성 기체 / 프레임마다 옮기기 / 궤적 끝 선 | VehicleMarkerModel 역할 `shownCoordinate`·`ShownCoordinate`·`shownHeightM`·`ShownHeightM`·`shownHeading`·`ShownHeading` / `Row`(`vehicle`·`track`·`turn`·`shown`(있는 낱말, 새 쓰임)·`shownHeading`·`held`) / `HeldPoint`(`atMs`·`coordinate`) / `rowOf`·`receive`·`publish`(마지막은 있는 낱말, 새 쓰임; 인자 `at` = 줄 번호)·`advance`·`moving`·`setMoving`·`shownOf`·`holdTrailPoint`·`heldOf`·`dropHeld`·`differs`·`clock_`·`moving_`·지역 `known`·`roles` / 신호 `shownChanged`·`movingChanged`·`trailPointReached` / MapController `shownActive`·`shownActiveChanged`·`moving`·`movingChanged`·`advance` / objectName `mapMotion`·`mapTrailTip_`(접두) / QML id `trailLine`, 속성 `lastPoint` | 0.6.2 |
| 미션 모듈 | `mission`(`kgc_mission`·`Kgc.Mission`) / 파일 이름은 코드 스펙 §1.3 / QML 파일 `MissionLayer`·`MissionToolsLayer`·`MissionTab`·`MissionRow`·`MissionFields`·`MissionNumber`·`MissionCombo`·`MissionKind`·`MissionSelect`·`MissionDialogs`·`MissionStart`·`MissionProgress`·`MissionHoldButton` / `registerMission`(조립) / `MissionEditor`·`MissionService`의 함수와 신호는 코드 스펙 §4.10·§5.3의 선언, 그 밖의 형·함수·필드·역할은 코드 스펙의 선언 블록, objectName은 코드 스펙 §6 | 0.7.0 |
| 미션 항목 / 줄 / 줄 종류 / 초안 / 초안 관계 / 보낼 것 | `MissionItem` / `MissionEntry`(`id`·`jumpTarget`·`ownPlace`·`fromVehicle`·`locked`·`json`) / `RowKind` / `MissionDraft`(`plannedHome`·`kind`·`document`)·`MissionDocument`(`origin`·`filePath`·`planRoot`·`savedEntries`·`savedHome`·`savedKind`)·`MissionOrigin`·`nextMissionId`·`indexOfId`·`jumpMissing` / `DraftRelation` / `MissionPlan` | 0.7.0 |
| 줄 셈 | `MissionRows`(`lo`·`hi`·`virtualTop`·`virtualBottom`·`startsWithTakeoff`·`airStartRow`)·`missionRows`·`insertIndex`·`handleIndex`·`inheritedAltitude`·`altitudeEditable`·`seqOfRow`·`rowOfSeq`·`kNoRow`·`kTopRow`·`kBottomRow`·`kHomeRow` | 0.7.0 |
| 자리 셈 | `planHome`·`PlanPlace`·`HomeInput`·`HomeChoice`·`RowPlace`·`rowPlaces`·`markOwnPlaces`·`firstPoint`·`PlaceInput`·`TakeoffPlace`(`Ignored`·`AtHome`·`Ahead`)·`kHomeHysteresisM`·`kHomeBesideM`·`kTakeoffAheadMinM`·`kTakeoffAheadMaxM` | 0.7.0 |
| 펌웨어 미션 규칙 | `MissionRules`(`planFirmwareType`·`homeIsItem`·`keepsOldOnFailure`·`uploadCancel`·`hasMissionId`·`missionModes`·`modesAfterRtlItem`·`launchesOnGround`·`needsTakeoff`·`takeoffCommand`·`takeoffNeedsPitch`·`endCommands`·`endWithoutItem`·`takeoffPlace`·`keepsHold`·`isPlace`·`wireForm`·`receivedForm`·`normalised`·`startSteps`·`airSteps`·`continueSteps`·`confirmsCurrent`·`reportsState`·`outcome`·`isRejectText`·`deniedMeansRejected`·`restartParam`·`restartBlocksAir`·`landingParam`·`landingRequired`)·`missionRules`·`EndWithoutItem`·`UploadCancel`·`MissionOutcome`·`FirmwareChoice`·`choices`·`vehicleTypeOf`·`usesDegrees`·`isNavCommand`·`missionCurrentStep`·`missionStartStep`·`ArduPilotMission`·`Px4Mission`·`GenericMission`·고정값 `kMissionAltitudeNudgeM`·`kUnsigned8Max`·`kUnsigned16Max`·`kSigned16Max`·`kTurnsRadiusMaxM`·`kPx4MissionStateMajor`·`kPx4MissionStateMinor` | 0.7.0 |
| 단계 실행기 | `StepRunner`(`Done`·`Late`·`busyChanged`)·`StepError`·`steps`(Vehicle의 함수; 있는 낱말, 새 쓰임)·`StepPacking`(파일: `toCommandLong`·`toCommandInt`·`outboundKindOf`·`errorOf`)·`kConfirmTimeout`·`kReasonGrace`·Timeout `stepConfirm`·`stepReasonGrace`·`flyErrorOf`·`flyResult`·`onLateReason` | 0.7.0 |
| 전송 | `MissionError`(§7.2의 값)·`MissionEvent`(§7.4의 사건)·`MissionWire`·`CodecFailure`·`DecodedMission`·`encodeMission`·`decodeMission`·`sameMission`·`needsReadBack`·`MissionProtocol`·`ProtocolStep`·`ProtocolAction`·`ProtocolEnd`·`MissionTransfer`·`TransferResult`·`TransferOutcome`·`TransferEnd`·`MissionReadBack`·`listKnown`·`MissionWatch`(`forget`)·`MissionListState`·`MissionSyncBundle`·`MissionTransferKind`·`MissionWriteStep`(`Sending`(있는 낱말, 새 쓰임)·`Checking`·`Clearing`·`Cancelling`)·`MissionWrite`·`CurrentMessage`·`receiveSeq`·`missionTransfer`·`missionReject`, 서비스의 `checkSend`·`refusedRow`·`checkRead`·`checkClear`·`goFromReadiness`·`goFrom`·`listHome`·`listRevision`·`transferDone`·`transferTotal`·`automaticTransfer`·`writeStep`·`lastOutcome`·`landingValue`·`progressed`, `MissionWatch`의 `reached`·`vehicleText`(있는 낱말, 새 쓰임)·`startDenied`·`uploaded`·`looked`·`ran`·`uploadedSinceRun`, 고정값 `kMissionAnswerTimeout`·`kMissionRetries`·`kMissionIdleTimeout`·`kMissionFinalTimeout`·`kRejectWindow`·`kMismatchCount`·`kRejectSeverityMax` | 0.7.0 |
| 시작·이어가기 | `MissionAction`·`MissionBlock`·`MissionReadiness`·`startReadiness`·`rowReadiness`·`ReadinessInput`(`listStateKnown`)·`TransferInput`·`writeBlock`·`readBlock`·`MissionRun`(`SeqRange`)·`missionSeqConfirm`·`kSeqConfirmTimeout` | 0.7.0 |
| 편집 | `editing`·`selectedId`·`reconcile`·`clean_`·`listNews_`·`DraftHistory`(`rebase`·`amend`)·`amendEntries`·`adaptEntries`·`MissionWarning`·`RowWarning`·`rowWarning`·`takeKeys`·`keysWanted`·`beginDrag`·`dragTo`·`endDrag`·`beginInsertDrag`·`applyAltitude`·`MissionStats`·`missionStats`·`MissionKind`·`kind`(있는 낱말, 새 쓰임)·`newItem`·`newEntries`·`moveEntry`·`removeEntry`·`setEndCommand`·`setEntryAltitude`·`sameEntries`, `MissionEditor`의 `home`·`homeOwned`·`places`·`vehiclePlaces`·`kindFromVehicle`·`chooseKind`·`starred`·`unsaved`·`takeVehicleList`·`failedItem`·`insertWaypoint`·`insertBefore`·`setHold`·`setEnd`·`addTakeoff`·`dragId`, 고정값 `kUndoLimit`·`kFirstAltitudeM`·`kAltitudeMinM`·`kAltitudeMaxM`·`kHoldMaxS`·`kHoverSpeedMs`·`kCruiseSpeedMs` | 0.7.0 |
| 미션 파일 | `PlanFile`·`PlanContent`·`PlanFailure`·`parsePlan`·`writePlan`·`SavedPlan`·`savedPlans`·`entryOfObject`·`objectOfEntry`·`kSavedPlanLimit` | 0.7.0 |
| 미션 화면 | `MissionController`(`canCancel`)·`MissionEditController`(`starred`)·`MissionRowModel`·`MissionMarkModel`(`AtHomeRole`)·`MissionOverlay`(`dashed`(있는 낱말, 새 쓰임)·`markAt`·`handleAt`·`markPosition`·`handlePosition`·`groundPoint`·`viewFit`)·`OverlayShapes`(`overlayShapes`·`OverlayInput`·`OverlaySizes`·`OverlayMark`·`OverlayHandle`·`MarkState`·`markIndexAt`·`handleIndexAt`)·`MissionText`(`commandTitle`·`endTitle`·`rowTitle`·`rowValue`·`relativeTakeoff`·`statsText`·`blockText`·`actionFailure`·`failureText`·`warningText`·`missionErrorName`·`missionActionName`)·고정값 `kClipMarginPx`·`kDoubleTapPx`·`kMarkTiePx`·`kFitMarginPx`·`kFitMaxZoom`, 두 컨트롤러의 프로퍼티와 함수는 코드 스펙 §6.6·§6.7의 이름, 레이어 id `mission`·`missionTools`, 탭 id `mission`, 탭의 고정된 아래 칸 `missionFoot`(objectName), 토큰 `missionLine`·`missionMark`·`missionMarkInk`·`missionSelected`·`missionCurrent`(색)·`missionMarkSize`·`missionDotSize`·`missionHandleSize`·`missionLineWidth`·`missionArrowSize`·`missionMarkReach`·`missionHandleReach`·`missionHandleMinLength`·`missionRowHeight`·`missionMenuWidth`·`missionTitleWidth`(크기)·`missionFlownOpacity`·`missionToastMs` | 0.7.0 |
| 지도 누르기 주인 / 투영 / 보기 맞추기 | `tapOwner`·`ownerTapped` / `Projection`(`MapView`·`MapPoint`·`ProjectedPoint`·`projectPoints`·`routePieces`·`groundFor`) / `fitPoints`·`MapFit`·`viewWanted`·`kFitSingleZoom`·`kNearPlaneRatio`·`kGroundRounds`·`kGroundStepPx` | 0.7.0 |
| 우 탭 열기 / 공용 함수 | `Navigator::openTab`·`tabRequested` / `app/units`(`distanceText`·`lengthNumber`·`positionText`)·`app/util`·`writeWhole`·`isReason`·`kReasonSeverityMax`·`systemStatus`(`vehicle/states`)·`kCentimetresPerMetre`(`app/constants`) | 0.7.0 |
| 플러그인(사용자가 넣는 QML) / 플러그인 모듈 | `addon`(`kgc_addon`·`Kgc.Addon`·`kgc::addon`) / 파일 이름은 코드 스펙 §1 / `registerAddon`(조립) / `AddonService`·`AddonDeps`·`AddonHost`·`AddonError`(코드 스펙의 값)·`AddonEvent`(§7의 사건) | 0.8.0 |
| 플러그인 폴더 / 기록 폴더 | `Paths::plugins`(`plugins`) / `Paths::pluginRecords`(`plugin-records`) | 0.8.0 |
| 플러그인 선언 / 플러그인 API 판 / 호환 | `plugin.json`·`Manifest`·`ManifestFailure`·`ManifestProblem`·`parseManifest`·`missingFile`·`textIn` / `apiVersion`·`ApiVersion`·`parseApiVersion`·`kApiMajor`·`kApiMinor`·`parseVersion`·`newerVersion` / `apiCompatible` | 0.8.0 |
| 폴더 읽기 / 못 쓰는 사유 / 순서 / 끄기 | `scanFolder`·`Found`·`hasNativeCode` / `Unusable`(`BadManifest`·`MissingFile`·`FolderMismatch`·`NativeCode`·`Link`·`Incompatible`) / `order.json`·`mergeOrder`·`listed`·`moveBy`·`forget` / 끄기 표시 `order.json`의 `off`·`setOff`(코드 스펙 §6.4) | 0.8.0 |
| 플러그인 엔진 / 부분(패널·백그라운드·지도 레이어·창·칸) / 목록 | `AddonEngine` / `Part`(`panel`·`background`·`mapLayer`·`window`·`cell`) / `PluginCatalog`·`PluginRecord` | 0.8.0(`mapLayer`는 0.8.0부터 읽고 그 부분은 0.8.1부터 만든다; `window`·`cell`은 0.8.2부터 세고 0.8.3부터 만든다) |
| 문제 / 문제 기록 / 문제 거르기 | `Problem` / `ProblemLog`(`problems.json`) / `ProblemLimiter`·`ProblemKey`·`Admit` | 0.8.0 |
| 플러그인 자기 설정 | `SettingsStore`(`settings.json`; `setting`·`setSetting`·`removeSetting`·`settingKeys`) | 0.8.0 |
| 응답 없음 감시 / 감시 단계 / 사건 표시 | `Watchdog`(Timeout·작업 `addonPulse`·`addonWatchdog`; `noteDelivery`, 신호 `uninterruptible`) / `watchStep`·`WatchState`·`WatchAction`·`WatchStepResult`·끊는 차례 `probeOrder` / 사건마다 받는 플러그인 엔진(`WindowGuard` G0 → `noteDelivery`) | 0.8.0 |
| PM이 정한 이름(입력에 없던 것, rulings-3 §1) | `AddonHost`의 `move`·`setOff`·`catalog`·`problems`·`settings`·`messages`·`watchdog`·`icons`·`vehicles`·`translator`·`pluginOf`·[0.8.1] `commands`·`modes`·`params`·`notify`·`shapesOf`·`notified`·`shapesChanged`·[0.8.2] `installer`·`forgetOrder`, `AddonApi::host()`(C++만)·[0.8.1] `AddonApi::close()`·`closed()`(C++만, 붙잡은 엔진의 표면을 닫음, 코드 스펙 §4.12 6), `AddonService`의 `translator()`, [0.8.2] `Installer`의 `armedChanged`·`failed`, `PluginCatalog`의 멤버(코드 스펙 §6.8) / `UpdateState`(`AddonLook.h`) / `PanelInput`·`PanelGuardAction`·`panelGuardAction`(`WindowGuard.h`) / `StopReason`(로그 낱말 `panel closed`·`reload`·`not responding`·`WorkerScript`·`window`·`off`·`update`·`removal`·`exit`) / `WindowGuard`의 `StopWindow`·`Delivering` / 붙잡은 엔진의 공장을 닫는 `closed`(`createQmlNetworkFactory`의 셋째 인자) / `BusyMeter`(늦음 = 마지막 맥박이 `kGuiLateAge` 200 ms보다 오래됨, 창 `kGuiBusyWindow`) / Theme 크기 `addonRowHeight`·`addonNameWidth`·`addonVersionWidth`·`addonLabelWidth`·`addonDetailIndent` / objectName `runtimePanelContainer`·`runtimePanelSnapshot` / 고정값 `kNameMax`·`kAuthorMax`·`kDescriptionMax`·`kManifestPathMax`·`kProblemsSaveDelay`·`kSettingsSaveDelay`·`kRenameTries`·`kRenameRetry`·`kGithubApiVersion`·`kCommitShort`, `Timeout` `addonProblemsSave`·`addonProblemWindow`·`addonSettingsSave` / 파일 `PluginCommandsRaw.cpp` / 시험 정의 `KGC_FIXTURES`·`KGC_EXAMPLES`·[0.8.2] `KGC_TEST_DATA` / `singleWriteRefusal`·`SingleWriteFacts`(`params`) / 하네스 폴더 `.pm/tests/0.8.0-tester/harness/plugins/`와 그 고정물 `panel-only`·`background-only`·`broken-background`·`broken-runtime`·`broken-reach`·`message-probe`·`vehicle-probe`·`shapes-probe`·`broken-window-loop`·`broken-sort`·`broken-timed-loop`·`broken-icon`·`broken-writes`·`broken-worker-net`·`vehicle-probe-b`(코드 스펙 §9.14.3) | 0.8.0; `commands`·`modes`·`params`·`notify`(`AddonHost`)·`AddonApi::close()`·`closed()`·`notified`·`shapesChanged`·`shapesOf`·`PluginCommandsRaw.cpp`·`singleWriteRefusal`·`SingleWriteFacts`·`vehicle-probe`·`vehicle-probe-b`·`shapes-probe` 0.8.1(`UpdateState`는 `AddonLook.h`의 자료 칸이라 0.8.0부터 있고 0.8.0·0.8.1에서는 늘 기본값, 코드 스펙 §8 머리); `AddonHost::installer()`·`forgetOrder()`·`Installer::armedChanged`·`KGC_TEST_DATA`·`kRenameTries`·`kRenameRetry`·`kGithubApiVersion`·`kCommitShort` 0.8.2 |
| 스펙 메모로 정한 이름(0.8.0~0.8.2 관문 2, 2026-12-11) | 내부 함수 `qmldirWordLines`·`blockedRedirect`(`UrlPolicy.h`)·`guardOwnWindow`(`WindowGuard.cpp`의 이름 없는 공간, `ownWindow`의 사본)·`vehicleClassFor`(`VehicleMaps.h`)·`githubNamesAllowed`(`GithubUrl.h`)·`githubFailure`(`GithubClient.h`)·`pluginIdAllowed`(`Manifest.h`)·`copySourceText`(`AddonLook.h`) / 멤버 `AddonHost::isOff`(0.8.2)·`WindowGuard::openQrcUrl`(G5′) / QML 함수 `AddonRow.forceLayout`·`AddonDetails.forceLayout`, id `list`(`AddonSettingsSection`)·`details`(`AddonRow`) / 파일 `internal/AddonHostPrivate.h`·`AddonHostShapes.cpp`·`AddonHostOrder.cpp`·`PluginCommandsPrivate.h`·`InstallJournalSwap.cpp`, 시험 `test_T13_install_journal_swap`·`tests/test_T13_install_journal.h`, 시험 슬롯 `test_T35d_blocked_redirect`(`test_T4_addon_url_policy` 안)·`test_T12_short_entry`·`test_T20_copy_source`, 시험 파일 `tests/test_T3_plugin_catalog.cpp`(슬롯 `test_T3_plugin_catalog`; 0.8.0 코드 스펙 §10.27) | 0.8.0(`test_T35d_blocked_redirect` 포함); `vehicleClassFor`·`AddonHostShapes.cpp`·`PluginCommandsPrivate.h` 0.8.1; `isOff`·`githubNamesAllowed`·`githubFailure`·`pluginIdAllowed`·`copySourceText`·`AddonHostOrder.cpp`·`InstallJournalSwap.cpp`·T13 시험 둘·`test_T12_short_entry`·`test_T20_copy_source` 0.8.2; `test_T3_plugin_catalog` 0.8.3(첫 구현 단계) |
| 경계 | `AddonUrlInterceptor`·`urlVerdict`·`UrlVerdict`·`UrlFacts`(`qmldirReserved`: 플러그인 폴더 `qmldir`의 `module` 줄이 `Qt`·`Kgc`로 시작하는 이름)·`qmldirNamesReserved`·qmldir 낱말(UTF-8, 앞의 U+FEFF를 떼고 `QChar::isSpace`로 나눈 낱말, `#`부터 버림, 따옴표를 뗌; §6.3 `qmldirHasPlugin`도 씀)·`kQmldirMaxBytes`(65 536: 그보다 긴 `qmldir`은 `qmldirHasPlugin` 참 — Qt는 `qmldir`을 끝까지 읽는다, 0.8.0)·허용 목록 `kAllowedQtModules`(플러그인 엔진이 가져올 수 있는 Qt 모듈, 재서 정함)·거절 `qmldir` 자원 `qrc:/kgc-addon/blocked/qmldir` / `createQmlNetworkFactory`·`qmlRequestAllowed`·`QmlRequest`·`QmlRequestObserver`(`app/net`) / `ConsoleTap`(`Console`)·`pluginOfFile`·`LineLimiter`(`take`·`Take`·`expire`·`flush`; `ConsoleTap::expire`는 맥박마다)·`kConsoleLinesPerWindow`·`kQtLinesPerWindow`·`setQtMessageTap`·`QtMessageTap`(`app/log`) | 0.8.0 |
| 앱 엔진 지킴 / 읽기 전용 화면 값 | `markAppEngine`·`isAppEngine`·`appEngineOnly`(`EngineGuard`) / `UiValues`(`holdToConfirmMs`) | 0.8.0 |
| 실행 중 패널 등록부 / 패널 공급자 / 좌 메뉴 쪽 | `RuntimePanelRegistry`·`RuntimePanelEntry`·`RuntimePage` / `PanelProvider`(창을 내주고 거두는 함수 이름은 코드 스펙 §2.5) / `shell.leftMenuPage`(`menu`·`runtime`)·`leftMenuPage`(ShellController) | 0.8.0 |
| 창 지킴 / 단축키 지킴 / 정지 그림 | `WindowGuard`(플러그인 창 숨기고 그 플러그인 멈추기, `file:` 열기는 폴더만, 초점 300 ms와 빼앗기 전 초점 창의 초점 잃음 삼키기, 빼앗긴 초점 동안의 키를 그 창으로 — G3b, 등록한 창의 `stolen`, 모달 되돌림, 기대 주인 지킴 G7과 입력 기록 G8(0.8.3)) / `ShortcutMatch`(파일 `src/features/addon/internal/ShortcutMatch.cpp`; `ensureShortcutMatch`·`dropShortcutMatch`·`shortcutDecision`; Qt 이름 셋 `qt_quick_shortcut_context_matcher`·`qt_quick_set_shortcut_context_matcher`·`QQuickShortcutContext`) / 정지 그림(objectName `runtimePanelSnapshot`) | 0.8.0 |
| 플러그인 그림 / 프로세스 값 지킴 | `IconRaster`(`renderIcons`·`iconUrl`·[0.8.1] `markerUrl`·`markerReady`)·`IconImages`·`AddonIconProvider`(앱 엔진의 그림 공급자 `addonIcon`, 주소 `image://addonIcon/<이름>/<n>`)·`kIconMaxBytes`·`kIconRenderLimit`·`kIconPixels`·`Timeout` `addonIconLimit` / 프로세스 값 지킴(`AddonHost`; 이름·판과 스타일 힌트 여섯은 되돌림, 로그 `AppIdentityRestored`; 응용 글꼴은 지움, 로그 `PluginFontRemoved`) | 0.8.0, 표식 0.8.1 |
| 메시지 정보 / 메시지 풀기·싸기 | `MessageInfo`·`FieldInfo`·`FieldType`·`messageInfo` / `decodeMessage`·`encodePayload`·`EncodeFault`·`EncodeFailure`·`Payload`·`setTargets`·`finalizeMessage`(`MessageCodec`) | 0.8.0, 싸기 0.8.1 |
| 메시지 구독 / 묶어 보내기 / 메시지 나누기 | `MessageSubscription`(`name`·`sysid`·`compid`·`every`·`enabled`·`received`) / `Coalescer`·`DeliveryKey` / `MessageHub`(작업 `addonDelivery`)·`messageValue`(`MessageJs`)·`VehicleMaps`·`vehicleClassName` | 0.8.0 |
| 컴포넌트 목록 | `ComponentsBundle`(`compids`·`types`·`seenMs`)·`components`·`componentsChanged`·`componentMessageReceived`·`consumeComponent`·`seeComponent`·`expireComponents`·`kComponentStale` | 0.8.0 |
| 플러그인 표면 | `Addon`(`id`·`version`·`apiVersion`·`appApiVersion`·`folder`·`language`·`vehicles`·`activeVehicle`·`vehicle`·[0.8.1] `notify`·[0.8.3] `openWindow`·`partOf`)·`AddonApi`(파일)·`AddonVehicle`(`sysid`·`active`·`firmware`·`firmwareVersion`·`vehicleClass`(신호 `firmwareChanged`·`firmwareVersionChanged`·`vehicleClassChanged`)·묶음 이름 그대로·`components`·[0.8.1] `modes`(`modesChanged`)·`setMode`·`sendCommand`·`sendRaw`·`param`·`paramsReady`·`paramChanged`·`writeParam`) | 0.8.0, 0.8.1 |
| 플러그인 명령 / 원시 메시지 / 한 개 쓰기 / 양보 실행 / 앱이 읽는 메시지 | `AddonCommand`·`PluginCommands`(`PluginCommandsRaw.cpp`·`PluginStreams.cpp`)·`CommandGate`·`commandVerdict`·`CommandVerdict`·`commandRoute`·`CommandRoute`·`commandKind`·`commandFrameBytes`·`commandStatus`·`ackMatches`·`HeadCommand`·`SendCheck`(`streams`·`streamKnown`·`appModeHeld`)·`kStreamIntervalFloorUs`·`kStreamsMax`·로그 `PluginStreamRestored` / `RawGate`·`rawRule`·`RawRule`·`rawTarget`·`tunnelRefusal`·`kTunnelLocalTypeMin`·`rtcmFramesOk`·`RtcmAssembler`(`lastDropped`)·`ByteBudget`·`crc24q`·`kRtcmCrcPolynomial`·`kRtcmCrcMask`(`app/crc`) / `writeSingle`(`ParamService`, `singleJob_`·`writeDeferred_`)·`ParamGate`(`watch`·`forget`·`valuesChanged`) / `StepRunner`의 `yielding`·`running()`·`CommandQueue::sendNow`·`CommandQueue::withdraw`·`ModeGate`(`watch`·`forget`·`appModeHeld`)·`ModeCheck`의 `appEndMs`·`appModeHeld`·`kAppModeHoldOff` / `appReadMessageIds`(`AppMessages`)·검사 `app_read_ids` / `reason` `geofence` | 0.8.1 |
| 지도 도형 / 플러그인 알림 | `MapShapes`(`shapes`)·`Shape`·`ShapeSet`·`parseShapes`·레이어 `addonShapes`(`AddonShapesLayer`) / 레이어 `addonToast`(`AddonToastLayer`)·`pluginToast`·`pluginToastText`(알림 글을 한 번에 채움, `AddonLook`) | 0.8.1 |
| 플러그인 화면 | `AddonController`(`plugins`·`appApiVersion`·`pluginsEnabled`·`pluginsLocked`·`expandedId`·`details`·`problems`·`openFolder`·`reload`·`moveUp`·`moveDown`·`copyProblems`·`clearProblems`·`toast`; 끄기 함수는 코드 스펙 §8)·`AddonListModel`·`ProblemModel`·`AddonUiLink`·QML `AddonSettingsSection`(`reveal` — 앱 설정의 `onArg`가 부름)·`AddonRow`·`AddonDetails`·`AddonPageHeader`·`AddonPageEmpty`, 셸 QML `LeftMenuSwitch`·`RuntimeMenuPage`·`RuntimePanelHost`(0.8.3부터 `Kgc.Ui`의 `RuntimeWindowHost`를 감쌈), [0.8.3] `AddonDetails`의 부분 줄 `addonDetailParts` | 0.8.0 |
| 기록 파일의 판(읽음·읽을 수 없음·새 판) / 기록 폴더 잠금 / 문제 글 자르기 / 자기 설정 깊이 / 출처가 맞음 / 설치 사실 / 링크를 따르지 않는 지우기 / 교체 복구 결과 / 풀기 결과 | `RecordFile.h`: `RecordVersion`(`Readable`·`Unreadable`·`Newer`)·`recordVersion`·`writeRecord`, 꼬리 `.unreadable`(0.8.0) / `plugin-records/.lock`(`QLockFile`, 로그 낱말 `locked`)·`AddonHost::recordsLocked`(`--no-plugins` 없이 시작했는데 기록 폴더 잠금을 못 잡음)(0.8.0) / `clipProblem`·`kProblemTextMax`·`kProblemFileMax`(0.8.0) / `kSettingsMaxDepth`(0.8.0) / `sourceApplies`(0.8.2) / `InstallFacts`·`readInstallFacts`·`PluginRecord::install`·`PluginCatalog::remove`·`setCheck`(0.8.2) / `removeTree`(0.8.2) / `JournalRead`(`Corrupt`·`Newer`)·`SwapFacts::liveMatches`·`PreviousRecord`(`Write`·`Keep`·`Remove`)·`Recovery::previous`·`Recovered`(`NoJournal`·`Finished`·`Undone`·`NotDone`)·`InstallJournal::pending`·`InstallJournal::setTestHooks`(시험 이음새: 걸음 뒤·실패한 이름 바꾸기 뒤)·`recover(Journal*)`(고친 journal을 돌려줌)(0.8.2) / `extractZip`·`ZipOutcome`, 고정값 `kZipMaxSegmentBytes`·`kZipModeMask`·`kZipModeFile`·`kZipModeFolder`·`kZipCommentMax`·`kHttpForbidden`·`kHttpNotFound`·`kHttpGone`·`kHttpTooManyRequests`·`kHttpLegalBlock`, 시험 슬롯 `test_T13_junction`, 로그 낱말 `newer`·`other volume`(0.8.2) | 0.8.0, 0.8.2 |
| 플러그인 설치 / 교체 기록 / 출처 기록 / 이전 버전 | `AddonInstall`·`Installer`·`AddonInstallController`·`UpdateCheck`·`GithubClient`·`GithubUrl`·`parseGithubUrl`·`RepoRef`·`RateLimit`·`ZipRules`·`ZipExtract`·`miniz_read` / `InstallJournal`(`journal.json`) / `SourceRecord`(`source.json`) / `previous`(`previous.json`) / `--github-host`(`githubHost`)·`retryAllowed`·`maxBytes`·`TooLarge`·`kHttpClientErrorMax`(`app/net`) | 0.8.2 |
| 등록된 플러그인 목록 / 플러그인 검색(찾기) | `PluginIndex`(`open`·`refresh`·`loading`·`loaded`·`entries`·`failure`·`limitedUntil`·`changed`)·`IndexEntry`·`IndexFile`·`IndexFailure`·`parsePluginIndex`·`searchIndex`·`AddonHost::index` / `GithubCall::Index`·`pluginIndex`·`kIndexOwner`·`kIndexRepo`·`kIndexBranch`·`kIndexFile`·`kIndexMaxBytes` / `pluginNameAllowed`·`pluginDescriptionAllowed`·`pluginAuthorAllowed`(`Manifest.h`) / `AddonSearchController`(`query`·`results`·`loading`·`loaded`·`empty`·`failed`·`failureReason`·`open`·`refresh`·`openRepository`)·QML `AddonFindView`·`AddonSearchRow`·`AddonInstallStatus`·`AddonSettingsSection`의 `finding`·`showFind`·`showTop` / 로그 `PluginIndexLoaded`·`PluginIndexFailed` / objectName은 검색 스펙 §6 | 0.8.3 |
| 플러그인 창 / 창 부분 / 겉창 | `window`(plugin.json)·`Part::Window`·`openWindowPart`·`closeWindowPart`·`windowPartSize`·`windowReleasing`·`setWindowOpener`·`requestWindowFromPlugin` / `AddonWindows`(`open`·`isOpen`·`window`·`release`·`snapshot`·`savePlacement`·`closed`·`titles`·`problems`·`saveDelayMs`)·`AddonUiLink::windows`·`AddonWindow.qml`(objectName `addonWindow_<id>`) / `window.json`·`WindowRecord`(`parseWindowRecord`·`windowRecordJson`)·`kWindowSaveDelay`·`kWindowDefaultSize` | 0.8.3 |
| 칸 부분 / 칸 내용 / 칸 내용 등록부 / 칸 공급자 | `cell`(plugin.json)·`Part::Cell`·`openCellPart`·`closeCellPart`·`cellReleasing`·`orderForgotten` / `CellContent`·`CellLook`·`cellLook`·`PluginFacts.hasCell` / `CellContentRegistry`(`setCell`·`cells`·`setOrder`·`setProvider`·`detach`·`resetItem`·`forget`·`forgotten`·`removed`·`lockChoices`·`lockedText`; 문맥 프로퍼티 `cellContentRegistry`; 그림 공급자 `cellContent`; 내부 머리 파일 `StillPictures.h`의 `StillStore`·`StillProvider`) / `CellProvider`(`cellWindow`·`releaseCell`)·`AddonCells`·`AddonUiLink::cells` | 0.8.3 |
| 칸 고르기 | `secondPanel.cell1`…`cell6`·`cellContents`·`setCellContent`·`forgetCellContent`·`cellContentsChanged`·`chooseCellContent`(컨트롤러)·`chooseContent`·`forgetContent`·`contentsToRun`(`CellChoice.h`)·`SecondPanelCell`·`CellChooser` | 0.8.3 |
| 공용 창 자리 / 창 공급원 약속 | `RuntimeWindowHost`(QML, `Kgc.Ui`; `source`·`key`·`freezeOnAnyPopup`·`problemText`·`detailsShown`·`namePrefix`·`nameSuffix`·`shown`·`detailsRequested`) / `window`·`release`·`snapshot`·`detachRequested`·`itemReset` | 0.8.3 |
| 창으로 열기 | `RuntimePanelEntry.hasWindow`·`RuntimePanelRegistry::openWindow`·`PanelProvider::openWindow`·`PluginFacts.hasWindow`·`EntryLook.hasWindow`·`AddonPanels::openWindow`(objectName `runtimeItemWindow_<id>`·`panelWindowButton`) | 0.8.3 |
| 기대 주인 지킴 / 입력 뒤 창 열기 / 부분 줄 | `notePluginWindow`·`forgetPluginWindow`·`hostVerdict`·`HostEvent`·`HostVerdict` / `Addon.openWindow`·[OPEN-6] `Addon.partOf`·`recentUserInput`·`lastInput`·`kOpenWindowAfterInput` / `partsText`(앱 설정 "부분", objectName `addonDetailParts`) | 0.8.3 |
| 멈춘 까닭 낱말 | `StopReason::WindowClosed`(`window closed`)·`CellClosed`(`cell closed`) | 0.8.3 |

## 14. 자동 검사 `tools/check/` (R-N21; §17-7 확정)

커밋 훅(`core.hooksPath=tools/check/hooks`)과 CI(push된 최신 커밋 하나, `<sha>~1..<sha>`, `fetch-depth: 2`; 2026-10-27 사용자 결정)가 같은 Python 3 스크립트를 돈다. 함수 길이는 lizard(`tools/check/requirements.txt`로 버전 고정; 훅은 PATH의 `python3`에 lizard가 없으면 `pip install -r tools/check/requirements.txt`를 안내하고 실패). 검사 스크립트는 **Qt·configure 없이** 돈다. 제3자·생성 코드 제외.

| 검사 | 규칙 | 도입 |
|---|---|---|
| 경계 | (컴파일러) 남의 `internal/`·`ui/` include 불가. (스크립트) 바탕 층 순서 app<comm<vehicle<ui, 바탕→기능 include 금지, 기능 안 ui→internal→api 방향, `..` include 금지, api→internal include 금지, **모듈 그래프 순환과 순위 위반**(각 모듈 `CMakeLists.txt`의 `target_link_libraries`를 텍스트로 읽어 §3.2와 대조 — configure·Qt 없이 돈다) | 0.0.1 |
| 크기 | 파일 400 / 함수 60 / QML 300 | 0.0.1 |
| MODULE.md | 모듈마다 있고 100줄 이하; api·의존 변경 커밋에 함께 | 0.0.1 |
| QML import | §9.7 허용 목록 밖 import | 0.0.1 |
| 문자열(QML) | `text:`·`title:`·`placeholderText:`·`ToolTip.text:` 리터럴에 `qsTr(` 없음; `console.log` | 0.0.1 |
| QML 리터럴 | §6 QML 범위(`qml_literal`) | 0.0.2 |
| 테마 토큰 | `themes/`의 각 파일이 `ThemeBase` required 토큰을 정확히 채움(`theme_tokens`) | 0.0.2 |
| MAVLink include | `<kgc/comm/mavlink/Mavlink.h>` 밖의 `mavlink/*.h`, `ui/`의 MAVLink | 0.1.x |
| 펌웨어 분기 | §8 규칙 + 허용 목록 | 0.1.x |
| 송신 | §9.2 규칙 | 0.1.x |
| 바깥 접점 | §9.3 표 | 각 자리가 처음 쓰일 때(SQL은 0.5.0부터) |
| 타이머 | §9.5 | 0.1.x |
| 고정값 | §6 범위. `src/`만 보고 `Constants.h`·`platform/app/constants/`·`ModuleId.h`·생성 코드는 제외 | 0.1.x |
| 설정 키 | 설정 키 문자열 리터럴(생성 접근자 밖) | 0.1.x |
| 로그·오류 | `qDebug` 계열 직접 호출; 등록부(모든 모듈 `Events.h`·`Errors.h`·`ModuleId.h`) 밖·중복; `KGC_LOG` 메시지에 문장 어미(…다/…요) | 0.1.x |
| 로그 언어 | `KGC_LOG_*` 호출 안 문자열 리터럴에 한글(check `log_english`) | 2026-10-27 |
| 문자열(C++) | 한글 리터럴이 `tr(`·`QT_TR_NOOP(`·`QT_TRANSLATE_NOOP(` 밖 | 0.1.x |
| 비밀값 | `Secret::reveal()`이 허용 파일 밖 | 비밀값이 처음 쓰일 때 |
| 이름 중복 | 자유 함수 이름이 두 모듈에. 모듈마다 있어야 하는 `registerUi`·`make`·`errorText`는 제외 | 0.1.x |
| qmllint | `linux.yml`이 전체 빌드 뒤 형이 있는 컨트롤러를 쓰는 모듈을 `--unqualified disable --max-warnings 0`으로 검사 | 0.1.0 |
| `qt_private` | Qt 비공개 헤더(`*_p.h`)와 `*Private` CMake 대상은 `features/map/internal/geoservice/`·map `CMakeLists.txt`만; 단축키 판정 이름 셋(`qt_quick_shortcut_context_matcher`·`qt_quick_set_shortcut_context_matcher`·`QQuickShortcutContext`)은 `features/addon/internal/`의 한 파일만(0.8.0) | 0.5.0, 0.8.0 |
| `qml_singleton_guard` | `QML_SINGLETON` 형은 `create()`에 `appEngineOnly`/`isAppEngine`, 인자 없는 생성자 금지; `platform/ui` 싱글턴은 읽기 전용(WRITE·MEMBER·RESET·Q_INVOKABLE·slots 없음); 기능의 만들 수 있는 C++ QML 형(class·struct; `Q_NAMESPACE` 열거 묶음은 형이 아니라 빼고 봄)은 `MissionOverlay`와 `features/addon/ui/surface/`만; 앱 QML(`src/`)에 시스템 끌기(`Drag.Automatic`·`startDrag()`) 금지 | 0.8.0 |
| 메시지 정보 | `MAVLINK_USE_MESSAGE_INFO`는 `MessageInfo.cpp`만(`mavlink_include`) | 0.8.0 |
| `app_read_ids` | `src/`에서 `comm/mavlink`·`features/addon`·`AppMessages.cpp` 밖의 `MAVLINK_MSG_ID_*`(꼬리 `_LEN`·`_MIN_LEN`·`_CRC` 뗌)는 `appReadMessageIds()`의 이름이거나 프로토콜 답 여섯(MISSION_REQUEST(_INT)·MISSION_ITEM_INT·MISSION_COUNT·MISSION_ACK·COMMAND_ACK) | 0.8.1 |

## 15. 빌드·CI·배포 (R-N18~R-N22)

- `.github/workflows/`: `check.yml`(구조 검사만, Qt 없음; `tests/`는 `linux.yml`·`windows.yml`의 ctest에서), `linux.yml`(Ubuntu 24.04 → AppImage), `windows.yml`(MSVC 2022, Qt 6.12.x aqtinstall → zip), `tracker.yml`(트래커 이미지). 태그에서 Release. 내려받는 산출물은 한 번만 압축한다: 파일 하나(zip·AppImage)를 `actions/upload-artifact@v7`의 `archive: false`로 올려 Actions 산출물이 그 파일 그대로다(산출물 이름 = 파일 이름), `retention-days: 2`로 이틀 뒤 지운다(저장 한도; 태그의 Release 파일은 그대로 남음).
- 산출물에 `LICENSE`, `THIRD_PARTY_NOTICES.md`(CPM 목록 + `cmake/notices/extra.json`의 CPM 밖 의존 — Qt(LGPL-3.0)·GStreamer·MSVC 재배포 런타임·linuxdeploy·트래커 라이브러리 — 를 CI가 합쳐 생성; 소스 URL은 `project(HOMEPAGE_URL)`에서), 소스 위치. 정보 창(`appSettings`)이 이것을 읽어 보여 준다. SBOM은 0.1.x부터.
- 0.0.1 산출물: Windows zip(windeployqt·MSVC 런타임) + AppImage. GStreamer·NSIS는 영상 기능이 들어오는 버전부터.
- 0.5.0부터: CI Qt 모듈에 `qtlocation qtpositioning`, Linux apt에 `libxkbcommon-dev`(개발 PC도). 배포에서 Qt geoservices 플러그인을 빼고 SQL 드라이버는 SQLite만(AppImage는 걸러 낸 플러그인 사본, Windows는 `--skip-plugin-types`·`--exclude-plugins`).
- 0.8.0부터: 배포 뒤 플러그인에 약속한 Qt 모듈(QtQuick, QtQuick.Controls·Layouts·Shapes·Effects, QtQml)이 없으면 배포가 실패한다. 예시 플러그인(`examples/plugins/`)은 싣지 않는다. 0.8.2부터 `project()`의 언어에 C(miniz).

## 16. 이 문서가 정하지 않는 것
각 기능의 동작(기능 스펙), 화면의 모양(`specs/ui/`), 바이트 명세(규격 문서), 테스트 내용, 알림 승격 기준(B4), 트래커 빌드 도구(트래커 스펙), 성능 수치, `extras`의 모듈 분할(각 기능 스펙).

## 17. 승인 사항

| # | 물음 | 상태 |
|---|---|---|
| 1 | C++23 + `std::expected` | **확정** 2026-10-24 |
| 2 | MAVLink 방언 ardupilotmega(c_library_v2 CPM) | **확정** |
| 3 | 테스트 자리: 프로토콜 시험 벡터·순수 함수 단위 테스트만 `tests/`; 기능 확인 테스트는 `.pm/tests/`(저장소·CI 밖에 남음) | **확정** |
| 4 | 비밀값 QtKeychain | **확정** |
| 5 | 운영 설정 QSettings | **확정** |
| 6 | 번역 원문 한국어 | **확정** |
| 7 | 검사용 Python 3 + lizard 고정 | **확정** |
| 8 | 네임스페이스·크기 상한 400/60/300 | **확정** |
| 9 | **요구사항 개정**: R-N6을 "모듈러 모놀리스(§1.2 대응표)"로, R-N2를 "api·의존 변경 커밋에서 함께"로 좁힘. 기능 간 의존은 순위표(§3.2)로 허용, 역방향은 기여 등록·Navigator·상태로 | **확정** 2026-10-24 |
| 10 | 기능 id: `firmware`→`fcFlash`, `safety`→`failsafe`; 와이어프레임 id 맞춤 | **확정** 2026-10-24 |
| 11 | **초안 3·4의 폴더 변경**: `platform/ui` 신설, `api/kgc/<경로>/` include 형식, 기능 모듈 `link`·`map`·`vehicleInfo`·`preflight`·`analyze`·`extras` 추가, `mission` 전역 편집기+기체별 서비스 분리 | **확정** 2026-10-24 |

## 18. 검토·승인 기록

| 날짜 | 누가 | 무엇 |
|---|---|---|
| 2026-10-24 | reviewer-1 | 설계 검토 1: fail, 20개(`.pm/base/reviewer-1.md`) → 초안 2 |
| 2026-10-24 | 사용자 | §17 1~8 확정 |
| 2026-10-24 | reviewer-2 | 설계 검토 2: fail, 이전 15 해결·5 부분, 새 12개(`.pm/base/reviewer-2.md`) → 초안 3 |
| 2026-10-24 | reviewer-3 | 설계 검토 3: fail, 이전 6 해결·6 부분, 새 8개(`.pm/base/reviewer-3.md`) → 초안 4(참조 없이 완결, params 순위 8, 슬롯은 platform/ui 한 곳, ArmedPolicy 표·VehicleScope·② 범위, `link` 모듈, mission 분리, QML import 허용, 하위 영역 접두어·ModuleId, 기여 표 보완) |
| 2026-10-24 | 사용자 | §17 9·10·11 승인(R-N6·R-N2 개정, 기능 id, 폴더 변경) |
| 2026-10-24 | reviewer-4 | 설계 검토 4: fail, 이전 7 해결·1 부분, 새 6개(`.pm/base/reviewer-4.md`) → 초안 5(comm/espflash, map 레이어 정리, OperationKind 0층·JobArmWatch, scope Any 통일·② Other 통과, 문장·순위·부등호, ModuleId, PortLease 동작, 센서 칩·링크 편집 주인) |
| 2026-10-24 | reviewer-5 | 설계 검토 5: fail, 이전 6 해결·2 부분, 새 4개(`.pm/base/reviewer-5.md`) → 초안 6(Link.suspended·끊김 검사 예외·LinkSuspended 오류, acquire(quietFor), RawPort/ByteStream 손잡이, Job Releaser·OperationKind 예외 명시, 사소 5건) |
| 2026-10-24 | reviewer-6 | 설계 검토 6: **pass**, 사소 3건(`.pm/base/reviewer-6.md`) → 초안 7(임대 중 큐 처리·기체 단위 suspended, ByteStream/RawPort 경계) |
| 2026-10-24 | 사용자 | **이 문서 전체 승인** |
| 2026-10-24 | PM | 사실 고치기(알림만): §9.5 `register`→`registerTask`(C++ 예약어, AGENTS.md 검토 지적) |
| 2026-10-24 | PM | 사용자 결정 반영(알림만): §3.1 shell 행 R-N24 (b)(최소 = 기준과 화면 가용 영역 중 작은 쪽, 축소 배치) |
| 2026-10-24 | PM | 사실 고치기(알림만, 0.0.1 스펙 검토 3 지적): §3 CMake 타깃 이름 규칙·INTERFACE·errors 의존, §2·§9.7 `registerUi(uiRegistry, service)`·`UiRegistry`·컨트롤러 컨텍스트 프로퍼티, §10 KGC_LOG 수준 매크로 넷, §15 check.yml은 구조 검사만 |
| 2026-10-24 | PM | 사실 고치기(알림만, 0.0.1 스펙 검토 2 지적): graphviz 문구 2곳 제거, 생성 Settings.h 위치, 트리의 NOTICES, 문자열 검사에 `QT_TRANSLATE_NOOP(`, QSettings 명시 생성·organizationName 비움·kgc.ini 경로, 훅 안내, main 순서 |
| 2026-10-24 | PM | 사실 고치기(알림만, 0.0.1 스펙 검토 지적): 설정 생성기 `cmake/gen/SettingsGen.cmake`(빌드 폴더 생성), QSettings IniFormat·조직/앱 이름, 데이터 폴더 기본값·`--data-dir`, PanelRegistry 항목(order·group·titleKey·icon)·자리 표시 등록·메뉴 제목 번역 방식, 순환 검사는 CMakeLists 텍스트(configure 불필요), 훅 requirements.txt·fetch-depth, 고지 목록·HOMEPAGE_URL |
| 2026-10-25 | PM | 사실 고치기(알림만, 0.0.1 구조 검수 1 지적 15·7): §10 번역 전환 문구(Translator는 엔진을 모르고 Composition이 `engine.retranslate()` 연결), §13 용어 `LogLevel` |
| 2026-10-25 | PM | 사실 고치기(알림만, 0.0.1 구조 검수 3 지적 r2-2): §10 부팅 단계 터미널 출력 규칙 |
| 2026-10-25 | 사용자 | 0.0.2 스펙 초안 4와 함께 승인: §2 platform/ui Qt 모듈(QuickEffects·Graphs·Svg)·Tabler 꾸러미, §3 트리·§3.1 `uiGallery`·§3.2 순위 2, §4 생성 헤더 위치·`kgc_use_settings`·Values/Min/Max·범위 지키기·`ui.theme`, §6 QML 리터럴 자리, §9.7 테마·ThemeSwitcher·UiSettingValues·부품·Basic 스타일·SlotModel, §13 용어, §14 `qml_literal`·`theme_tokens` |
| 2026-10-25 | 사용자 | 0.0.2 검수 중 요청 반영(알림만): §4 배경 설정 자리, §9.7 `SettingsPage`; 화면 전체 MSAA 4는 0.0.2 스펙 §3.11 |
| 2026-10-25 | PM | 사실 고치기(알림만): §9.7 UiSettingValues 설명에 배경, `applyDefaultSurfaceFormat` |
| 2026-10-25 | 사용자 | 0.0.3 스펙 초안 3과 함께 승인: §3 트리(LogFeed·BottomAction·WindowPlacement), §3.1 `secondPanel`·`analyze` 보이는 곳, §3.2 순위 2 `secondPanel`, §9.7 BottomActionSlot·SlotModel 등록·별도 창 규칙·기여 표, §10 LogFeed, §13 용어 |
| 2026-10-25 | PM | 사실 고치기(알림만, 0.0.3 구조 검수 1): §9.7 `SeparateWindow`, §10 되돌이 막기 경로는 조립이 넘김, §13 용어 |
| 2026-10-25 | PM | 사실 고치기(알림만): §9.7 별도 창 부모 = SeparateWindow |
| 2026-10-26 | 사용자 | 좌 메뉴 구분선: fcFlash 뒤에도(묶음 fcFlash / layout~logs / esc~tracker / params·appSettings / uiGallery) |
| 2026-10-26 | 사용자 | 상단바·하단바 자리 표시: `TopbarSlot`·`StatusChipSlot`의 `registerPlaceholder`, 순서는 시안대로(0.0.3 §12.5) |
| 2026-10-26 | 사용자 | 0.0.4 스펙 초안 3과 함께 승인: §2·§9.7 전역 부분 없는 기체별 모듈의 `registerUi(uiRegistry)`, §3 로직 없는 기능 모듈은 `internal/` 생략 가능, §9.7 `RightTabSlot.registerTab`·`placement`·부품 둘·색 토큰·자리 표시 = 아직 없는 기여, §13 용어 |
| 2026-10-26 | 사용자 | 0.0.4 §12 초안 2와 함께 승인: §4 바탕 설정에 `ui.instrumentStyle`(주인 ui), §9.7 `UiSettingValues` 계기 모양·부품 `PrimaryFlightDisplay`·`HeadUpDisplay`·`VehicleAttitude3D`(vehicleInfo), §13 용어 |
| 2026-10-27 | 사용자 | 로그 메시지는 영어(모든 프로젝트): §10 로그·번역 검사, §14 검사표 `log_english`; 0.0.1~0.0.3 스펙과 formats/applog의 로그 문구 예시도 영어로 |
| 2026-10-27 | 사용자 | §14 CI 구조 검사는 push 범위의 모든 커밋이 아니라 최신 커밋 하나만 |
| 2026-10-28 | 사용자 | §15 산출물 한 번만 압축(upload-artifact v7 `archive: false`, Windows zip·Linux AppImage) — 0.0.4 검수에서 zip 안 zip |
| 2026-10-30 | 사용자 | §9.7 `TopbarSlot.registerPlaceholder`에 `shape`(0.0.4 §14) |
| 2026-10-30 | 사용자 | §3.1·§9.8 상단바 연결 옵션은 `link`, 상단바 차례는 0.0.4 §15 |
| 2026-10-30 | 사용자 | §3.1·§3.2·§13 기능 `reference`(참고), 좌 메뉴 15, appSettings 16, uiGallery 17(0.0.4 §16) |
| 2026-10-30 | 사용자 | §15 Actions 산출물 보관 2일(`retention-days: 2`) — 저장 한도 초과로 업로드 실패 |
| 2026-10-31 | 사용자 | 0.1.0 스펙 초안 2와 함께 승인(§10): §2·§9.7 `registerUi(uiRegistry, VehicleRegistry&)`, 새 컨트롤러는 QML 싱글턴; §4 `--extra-serial`; §5 `<이름>Bundle`과 0.1.0 부분집합; §6 GCS id; §9.1·§9.2 등록부·안전 검사는 뒤 버전; §9.5 `registerTask`의 `fn`, GCS 하트비트는 Sender; §13 낱말; §14 고정값·이름 중복 범위와 qmllint |
| 2026-10-31 | 사용자 | 0.1.1 스펙 초안 2와 함께 승인(§8): §5 `Link` 마지막 수신 시각, §9.2·§9.5 링크 유지 하트비트는 `LinkHeartbeat`, §9.5 스트림 요청 반복·기체 없음 검사, §13 낱말 |
| 2026-11-01 | 사용자 | 0.2.0 스펙 초안 2와 함께 승인(§10): §3 `vehicle/command`·`vehicle/safety` 자리, `PortLease`는 `comm/rawport`, §4 `--extra-serial` 반복, §7 `px4-boards.json`, §9.1 `ByteStream`은 막아서 쓰는 인터페이스, §9.2 `ArmedPolicy`부터, §9.3 캐시는 뒤 버전, §9.4 굽기 임대 예외, §13 낱말 |
| 2026-11-03 | 사용자 | 0.3.0 스펙과 함께 승인(§10): §3.1 `params` 혼합 수명, §8 플러그인 파라미터 항목, §13 용어 |
| 2026-11-03 | 사용자 | 0.4.0 스펙과 함께 승인(§10): §3.1·§3.2 기능 `sitl`(순위 5, 좌 메뉴 2, 뒤 메뉴 번호 하나씩 밀림), §4 파일 자리 `cache/sitl`·`sitl`, §9.3 다른 프로그램 실행, §13 용어 |
| 2026-11-05 | 사용자 | 0.4.1 스펙 초안 2와 함께 승인(§10): §7 `px4-boards.json`의 `names`, §9.3 Windows SetupAPI는 `comm/links/serial`만, §13 보드 이름 맞추기 낱말 |
| 2026-11-25 | 사용자 | 0.4.2 스펙 초안 2와 함께 승인(§10): §7 묶음 이름 데이터 파일 뺌, §8 `paramGroup` 뺌·`paramGroupTitle`은 첫 단계 접두어의 제목, §13 파라미터 트리 낱말 |
| 2026-11-26 | 사용자 | 0.5.0 스펙 초안 2와 함께 승인(§10): §2·§14 Qt 비공개 API는 지도 geoservice만(`qt_private`), §3.1·§3.2 `map`은 지도 부품 `MapPane`과 자기 레이어, §4 `--tile-host`·`--tile-ca`, §5 `Position` 홈, §9.1 main 순서에 `trustCertificateFile`, §9.2 `MapDownload` 허용, §9.3 HTTP 시험용 인증서·`HttpStatus`·`Aborted`, Qt 비공개 API 행, SQL 검사 0.5.0부터, §9.4 지도 영역 받기 Job, §9.5 타일 스레드, §9.7 `MapLayerSlot.registerLayer`·지도 토큰·`shellController` 예외, §9.8 `map` 레이어·`MapPane`, §13 배경·지도 바닥과 지도 낱말, §15 CI·배포 |
| 2026-11-27 | 사용자 | 0.5.0 결정 5: 지도 설정 넷(`map.tileStoreLimitMb`·`trailMinMeters`·`trailMaxPoints`·`autoFollow`)과 앱 설정 "지도" 칸, §9.7 `appSettingsController`도 0.5.0에서 옮기지 않음과 `shell`의 `MapPane` 예외, §13 지도 설정 낱말(세 고정값은 설정으로) |
| 2026-11-27 | PM | 0.5.0 구현 B단계 검수 고침: §13 지도 QML id `controls`·`attribution`(카드·컨트롤 앵커) |
| 2026-11-27 | PM | 0.5.0 앱 시험 고침: §13 지도 낱말 `dragAnchor`, objectName `mapControlsInputBlock` |
| 2026-11-27 | 사용자 | 0.5.1 스펙 초안 3과 함께 승인(§10): §13 정수 확대·타일 화소 배수 낱말(2배 문턱 1.15) |
| 2026-11-28 | 사용자 | 0.6.0 스펙 초안 3과 함께 승인(§10): §3.1 `sitl` 기체 다섯·`fly` 보이는 곳(여기로 가기), §4 바탕 하위 영역의 설정 모듈 id는 마지막 낱말 하나·유도 한계 설정 셋(`safety.*`), §5 `Flight` 출처와 만료·`NavTarget`·`vehicleMessage` 신호·기능 묶음 `GoToTarget`, §6 `safety.h`는 비상 정지부터, §8 기체 종류 판정·비행 데이터·`CommandStep` 칸, §9.2 `CommandInt`·`CommandOptions.kind`·`preempt`, §9.6 `app/geo`(ModuleId 22, `distanceMeters`·`isKnownPosition`·`altitudeIn`·`heightIn`), §9.7 `TopbarSlot.setHidden`·`SlotModel.setValue`·`UiError::UnknownId`·비행 토큰(마젠타)·`MapPane.tapped`, §9.8 `fly` 레이어 `flyTarget`·`flyGoTo`, §10 `Notify` 전 기능 실패 토스트, §13 비행 낱말 |
| 2026-11-28 | 사용자 | 0.6.0 승인 뒤 고침 셋(스펙 §12): 기체 종류는 QGC 규칙(멀티콥터 type은 `vtol_state`를 보지 않음, §8), 늦게 오는 기체 이유 글을 떠 있는 실패 토스트에 덧붙임, GPS 고정 전 위치는 모름(`gatePosition`, §5 `Position`), §13 낱말 |
| 2026-11-28 | 사용자 | 화면 문구 문체를 명사형 간결체로(§10 '화면 문구 문체'; 0.6.0 스펙 §13), 앱 화면 문구 전부 |
| 2026-11-28 | 사용자 | 화면 문구는 영어를 기준으로 만든다(§10 '화면 문구를 만드는 순서', `specs/ui/text-style.md`) |
| 2026-11-29 | 사용자 | 0.6.1 스펙 초안 5와 함께 승인(§9): §2 Qt를 올리면 기둥 식(`TiltMath`)도 다시 확인, §3.1 `map` 기울이기(3D 단추·오른쪽 끌기·시야각 20°·방위 없음)·고도 기둥 `MapPole`과 `fly` 목표 고도 기둥, §3.2 `fly` → `map` `MapPole`, §9.7 기둥 토큰, §13 기울인 지도·고도 기둥 낱말, `specs/ui/text-style.md` §3 "3D 보기"; 0.5.0 §5.6.9 "방위·기울기는 어디서도 쓰지 않는다"를 바꿈(방위 없음, 기울기 0 또는 30~60°, 시야각 20° 고정); 3D 따라가기는 땅 점(그림자)을 가운데에(§10 물음 1, 사용자 답) |
| 2026-11-30 | 사용자 | 0.6.2 스펙 초안 3과 함께 승인(§9): §5 이어 그리기 예외, §9.5 `FrameAnimation`, §13 이어 그리기 낱말; 0.5.0 따라가기 ①②⑤·`trailOf`·`TrailLayer`·`VehicleLayer`·`VehicleMarkerModel`과 0.6.1 §5.6·§5.8·§5.11의 문장을 바꿈 |
| 2026-12-02 | 사용자 | 0.7.0 스펙과 함께 승인(§11): §1.1·§3 `StepRunner`, §3.1 `mission`, §3.2 `mission` → `map`, §5 `MissionSync`·`systemStatus`·예외 둘, §6 `mission.h`·`mavlink.h`, §7 `.plan`, §8 `MissionRules`·`launchOnArmModes`·단계 실행, §9.2 `MissionWrite`·`StepRunner`, §9.6·§9.7 `app/units`·`app/util`·`tapOwner`·`openTab`·미션 토큰, §9.8 우 탭·레이어, §10 토스트, §13 미션 낱말, `specs/ui/text-style.md` §3 미션 낱말 |
| 2026-12-04 | 사용자 | 0.8.0 스펙(0.8.0~0.8.2)과 함께 승인(§11): §2 `app/net` Qml·Qt 비공개 API 둘째 예외·메시지 정보 한 파일·`UiRegistry`의 두 칸·폴더 나무(`codec`·`examples/`), §3·§3.1·§3.2 `addon`(순위 3), §4 `--no-plugins`·`--github-host`·XHR·QML 디스크 캐시 환경 변수·`plugins`·`plugin-records`·플러그인 자기 설정, §5 `Components`·`addon`의 캐시 예외, §7 플러그인 기록, §8 `modeChoosable`, §9.1 컴포넌트 메시지·`appReadMessageIds`, §9.2 `AddonCommand`·`AddonInstall`·플러그인 명령 큐·양보 실행과 `CommandQueue::withdraw`·앱 명령 번호와 거부 표·`JobArmWatch` 없는 0.8.2 설치, §9.3 `Http` 더하기·네트워크 공장·Qt 비공개 행, §9.4 Job 목록의 플러그인 설치, §9.5 작업·워커(감시·아이콘 그리기·zip 풀기), §9.6 `crc24q`, §9.7 플러그인 토큰·`RuntimePanelRegistry`·`EngineGuard`·`UiValues`·`appEngineOnly`·플러그인 파일·`Kgc.Ui`의 약속, §9.8 기여, §9.9 플러그인 경계(믿고 쓰는 코드·하트비트·앱 전체 `file:` 처리기·네이티브 메뉴 끔·앱 코드가 바꾸지 않는 프로세스 값과 쓰지 않는 응용 글꼴), §10 Qt 메시지 고리·`addon`의 알림 토스트·플러그인 글·플러그인 엔진의 번역, §13 플러그인 낱말, §14 `qt_private`·`qml_singleton_guard`·메시지 정보·`app_read_ids`, §15 배포 가드, `specs/ui/text-style.md` §3 플러그인 낱말 |
| 2026-12-06 | 사용자 | 0.7.0 스펙 고침(메모 38) 승인: §13 `MissionRules`에 `takeoffNeedsPitch`(ArduPilot 고정익만 참: 22의 param1이 0·NaN이면 다른 종류용) |
| 2026-12-11 | 사용자 | 0.8.3 스펙과 함께 승인(§11, `0.8.3-addon.md` §12의 추천안 그대로): §2 `UiRegistry`의 `CellContentRegistry`·`platform/ui`의 `CellContentRegistry`·`CellProvider`·`RuntimeWindowHost`, §3.1 `addon`·`secondPanel`(R-D39), §4·§7 `window.json`, §9.7 플러그인 창(겉창·자리·다시 열지 않음)·세컨드 패널 칸의 내용·창으로 열기, §9.9 앱 장면 밖의 패널·창·칸과 떼기 차례·기대 주인·초점 돌려주기·단축키·감시 표시·`Addon.openWindow()`의 1초 규칙, §13 창·칸 낱말과 `window`·`cell` 부분(`<U4 ① 판>`부터 셈), `specs/ui/text-style.md` §3 창·칸 낱말; 0.8.0 CODE의 떼기 차례(U4 ②)와 부분 다섯(U4 ①) |
| 2026-12-11 | 사용자 | 0.8.0~0.8.2 스펙 메모 승인 반영(0.8.0 메모 1~85, 0.8.1 메모 1~43, 0.8.2 메모 1~38; 0.8.3 승인 때 함께 받음): §5 `addon`이 드는 값에 마지막으로 알린 활성 기체, §9.7·§11 앱 싱글턴은 플러그인 엔진에서 "쓸 수 없음"(null이 아님 — 기능의 `Kgc.<Id>`는 가져오기 거절, `Kgc.Addon`의 것은 Qt 경고, 잰 `AddonController`는 값 없는 빈 형 객체), §13 스펙 메모로 정한 이름 한 줄(시험 슬롯·파일 이름 포함)과 `UpdateState`의 단계, §14 `qml_singleton_guard`에 `MEMBER`·`RESET` |

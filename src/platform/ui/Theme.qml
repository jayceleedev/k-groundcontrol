// [0.8.0 8.2] specs/features/0.8.0-addon-code.md
// [0.8.0 2.5.6] specs/features/0.8.0-addon-code.md
// [0.7.0 2.9] specs/features/0.7.0-mission-code.md
// [0.6.1 5.13 T7] specs/features/0.6.1-map-tilt.md
// [0.6.0 5.8] specs/features/0.6.0-fly.md
// [0.5.0 S5] specs/features/0.5.0-map.md
// [0.4.2 6.4] specs/features/0.4.2-param-tree.md
// [0.3.0 6.8 6.8-1] specs/features/0.3.0-params.md
// [0.1.0 T14] specs/features/0.1.0-link.md
// [0.0.4 T30 T31] specs/features/0.0.4-righttabs.md
// [0.0.4 T8 T9 T9b T12] specs/features/0.0.4-righttabs.md
// [0.0.4 T16 T19 T20 T23a T25a T29] specs/features/0.0.4-righttabs.md
// [0.0.3 T17 T18 T19] specs/features/0.0.3-windows.md
// [0.0.1 T1] specs/features/0.0.1-shell.md
// [0.0.2 T8 T12 T13 T22] specs/features/0.0.2-theme.md
pragma Singleton
import QtQuick
import "themes"
QtObject {
    readonly property int baseWidth: 1920
    readonly property int baseHeight: 900
    property real uiScale: 1
    readonly property int topBarHeight: Math.round(48 * uiScale)
    readonly property int leftMenuCollapsedWidth: Math.round(56 * uiScale)
    readonly property int rightBarWidth: Math.round(280 * uiScale)
    readonly property int bottomBarHeight: Math.round(32 * uiScale)
    readonly property int instrumentHeight: Math.round(240 * uiScale)
    readonly property int inset: Math.round(8 * uiScale)
    // 막대가 숨겨져도 내용 폭이 바뀌지 않도록 홈을 항상 비워 둬요.
    readonly property int scrollBarWidth: Math.round(8 * uiScale)
    readonly property int scrollGutter: scrollBarWidth + inset
    readonly property int panelInset: Math.round(16 * uiScale)
    readonly property int menuGap: Math.round(3 * uiScale)
    // 좌 메뉴 묶음 사이 구분선이 차지하는 세로 공간이에요(선은 그 가운데).
    readonly property int menuSeparatorSpace: Math.round(17 * uiScale)
    readonly property int menuHeight: Math.round(36 * uiScale)
    readonly property int iconSize: Math.round(20 * uiScale)
    readonly property int appIconSize: Math.round(40 * uiScale)
    readonly property int appIconPadding: 0
    readonly property int rightTabHeight: Math.round(32 * uiScale)
    readonly property int panelHeaderHeight: Math.round(48 * uiScale)
    readonly property real lineWidth: 1 * uiScale
    readonly property int fontSize: Math.round(13 * uiScale)
    readonly property int titleSize: Math.round(14 * uiScale)
    readonly property int dialogWidth: Math.round(720 * uiScale)
    readonly property int dialogHeight: Math.round(560 * uiScale)
    readonly property int languageWidth: Math.round(240 * uiScale)
    // 단추·선택·입력 부품의 기본 높이를 맞춰요.
    readonly property int controlHeight: Math.round(36 * uiScale)
    // 다른 부품 안에 들어가는 테두리 없는 아이콘 단추(닫기·지우기)의 누르는 영역과 아이콘 크기예요.
    readonly property int flatIconButtonSize: Math.round(24 * uiScale)
    readonly property int flatIconSize: Math.round(16 * uiScale)
    // 틀을 다루는 상자 단추(좌 메뉴 접기·패널 닫기)의 크기와 그 안 아이콘 크기예요. 두 단추가 같은 값을 써서 모양이 같아요.
    readonly property int frameButtonSize: Math.round(28 * uiScale)
    readonly property int frameIconSize: Math.round(18 * uiScale)
    // 텍스트·숫자·목록 입력란의 기본 너비예요.
    readonly property int topbarFieldWidth: Math.round(150 * uiScale)
    readonly property int inputWidth: Math.round(240 * uiScale)
    // 입력란의 이름표와 오류 글에 한 줄을 확보해요.
    readonly property int inputLabelHeight: Math.round(36 * uiScale)
    // 목록 선택 창이 지나치게 길어지지 않게 해요.
    readonly property int comboPopupHeight: Math.round(240 * uiScale)
    // 선택 단추 사이의 간격을 정해요.
    readonly property int choiceGap: Math.round(3 * uiScale)
    // 길게 누르는 동안 채워지는 빨간 외곽선을 눈에 띄게 해요. 그 단추의 초점 테두리도 이 굵기라 그 위를 꼭 맞게 덮어요.
    readonly property int holdOutlineWidth: Math.round(2 * uiScale)
    // 회전 표시의 방향 표식 두께예요.
    readonly property int spinnerMarkHeight: Math.round(3 * uiScale)
    // 토글 손잡이가 테두리에 닿지 않게 해요.
    readonly property int switchInset: Math.round(3 * uiScale)
    // 값 타일에 필요한 최소 너비예요.
    readonly property int valueTileWidth: Math.round(108 * uiScale)
    // 큰 값과 그 아래 단위 사이를 띄워요.
    readonly property int valueLabelGap: Math.round(3 * uiScale)
    // 이름과 값을 나란히 읽는 줄의 기본 너비예요.
    readonly property int keyValueWidth: Math.round(240 * uiScale)
    // 양방향 값 막대의 기본 너비예요.
    readonly property int levelBarWidth: Math.round(240 * uiScale)
    // 막대 밖으로 드러나는 눈금 길이예요.
    readonly property int levelTickLength: Math.round(3 * uiScale)
    // 진행 막대의 기본 너비예요.
    readonly property int progressWidth: Math.round(240 * uiScale)
    // 축이 있는 차트의 기본 너비예요.
    readonly property int chartWidth: Math.round(480 * uiScale)
    // 축이 있는 차트의 기본 높이예요.
    readonly property int chartHeight: Math.round(240 * uiScale)
    // 차트 아래 범례 자리를 확보해요.
    readonly property int chartLegendHeight: Math.round(36 * uiScale)
    // 원형 차트의 기본 지름이에요.
    readonly property int pieDiameter: Math.round(240 * uiScale)
    // 작은 추세선의 기본 너비예요.
    readonly property int sparklineWidth: Math.round(240 * uiScale)
    // 작은 추세선의 기본 높이예요.
    readonly property int sparklineHeight: Math.round(36 * uiScale)
    // 고리 계기의 기본 지름이에요.
    readonly property int ringDiameter: Math.round(144 * uiScale)
    // 반원 계기의 기본 너비예요.
    readonly property int arcGaugeWidth: Math.round(240 * uiScale)
    // 반원 계기와 값 글자에 필요한 높이예요.
    readonly property int arcGaugeHeight: Math.round(156 * uiScale)
    // 칸 색 지도의 기본 너비예요.
    readonly property int heatmapWidth: Math.round(240 * uiScale)
    // 표의 기본 너비예요.
    readonly property int dataTableWidth: Math.round(480 * uiScale)
    // 표에서 한 줄을 읽기 좋은 높이예요.
    readonly property int dataRowHeight: Math.round(36 * uiScale)
    // 기록 목록의 기본 너비예요.
    readonly property int logViewWidth: Math.round(480 * uiScale)
    // 기록 목록의 기본 높이예요.
    readonly property int logViewHeight: Math.round(144 * uiScale)
    // 기록 글자와 줄 경계 사이를 띄워요.
    readonly property int logLinePadding: Math.round(3 * uiScale)
    // 확인 대화 상자의 기본 너비예요.
    readonly property int confirmDialogWidth: Math.round(480 * uiScale)
    // 빈 상태 안내의 설명처럼 본문보다 한 단계 작은 글자예요.
    readonly property int captionSize: Math.round(11 * uiScale)
    // 계기 원의 지름이에요. pitch ±30°가 원 가장자리(반지름)에 닿아요.
    readonly property int attitudeDialSize: Math.round(160 * uiScale)
    // 계기 roll 눈금의 길이와 roll 지침 삼각형의 크기예요.
    readonly property int attitudeMarkLength: Math.round(8 * uiScale)
    // 계기 pitch ±10° 눈금(긴 것)과 ±20° 눈금(짧은 것)의 너비예요.
    readonly property int attitudePitchMarkWide: Math.round(40 * uiScale)
    readonly property int attitudePitchMarkNarrow: Math.round(24 * uiScale)
    // 계기 가운데 고정 기체 표시의 날개 너비예요.
    readonly property int attitudeAircraftWidth: Math.round(60 * uiScale)
    // 계기 칸 맨 위 모양 단추 줄의 높이예요. 그림 칸은 계기 칸에서 이만큼 줄어요.
    readonly property int instrumentStyleBarHeight: Math.round(24 * uiScale)
    // PFD 왼쪽 속도 띠·오른쪽 고도 띠의 너비예요.
    readonly property int attitudeTapeWidth: Math.round(44 * uiScale)
    // PFD·HUD 방위 띠의 높이예요.
    readonly property int attitudeHeadingTapeHeight: Math.round(20 * uiScale)
    // 띠 가운데 숫자 상자의 높이예요.
    readonly property int attitudeReadoutHeight: Math.round(18 * uiScale)
    // 수동 기체 설정 패널의 파라미터 트리·단추 칸 너비와 표 행 높이예요. 행 높이는 값 편집기가 들어갈 만큼이에요.
    readonly property int paramGroupWidth: Math.round(240 * uiScale)
    readonly property int paramActionsWidth: Math.round(130 * uiScale)
    readonly property int paramRowHeight: Math.round(34 * uiScale)
    // 파라미터 트리의 한 단계 들여쓰기와 줄 높이예요. 트리 줄은 표 행보다 낮아요.
    readonly property int paramTreeIndent: Math.round(14 * uiScale)
    readonly property int paramTreeRowHeight: Math.round(26 * uiScale)
    // 수동 기체 설정 표의 열 너비예요. 남는 폭은 설명 열이 써요.
    readonly property int paramNameWidth: Math.round(220 * uiScale)
    readonly property int paramValueWidth: Math.round(130 * uiScale)
    readonly property int paramDefaultWidth: Math.round(100 * uiScale)
    readonly property int paramUnitWidth: Math.round(56 * uiScale)
    readonly property int paramRangeWidth: Math.round(190 * uiScale)
    // 수동 기체 설정 패널의 토스트를 보여 주는 시간이에요(밀리초).
    readonly property int paramToastMs: 4000
    // 지도 기체 화살표와 홈 표식의 크기, 궤적 선 두께예요.
    readonly property int mapVehicleSize: Math.round(28 * uiScale)
    readonly property int mapHomeSize: Math.round(22 * uiScale)
    readonly property int mapTrailWidth: Math.round(3 * uiScale)
    // 지도 축척 막대의 가장 긴 폭과 양 끝 눈금 높이예요.
    readonly property int mapScaleMaxWidth: Math.round(120 * uiScale)
    readonly property int mapScaleTickHeight: Math.round(6 * uiScale)
    // 지도 제어 단추 사이와 단추·카드 사이 간격, 지도 저장 카드 폭, 영역 고르기 칸 테두리 두께예요.
    readonly property int mapControlGap: Math.round(6 * uiScale)
    readonly property int mapCardWidth: Math.round(300 * uiScale)
    readonly property int mapSelectionWidth: Math.round(2 * uiScale)
    // 고도 기둥 선 두께와 표식 가장자리부터 잰 기둥 최소 길이(MapPole이 표식 반을 더해요), 기둥 선의 불투명도예요.
    readonly property int mapPoleWidth: Math.round(2 * uiScale)
    readonly property int mapPoleMinLength: Math.round(16 * uiScale)
    readonly property real mapPoleOpacity: 0.75
    // 여기로 가기 목표 표식의 크기와 선 두께, 선회 원 선 두께예요.
    readonly property int flyTargetSize: Math.round(22 * uiScale)
    readonly property int flyTargetLineWidth: Math.round(2 * uiScale)
    readonly property int flyLoiterWidth: Math.round(2 * uiScale)
    // 이륙 창·여기로 가기 창과 모드 창의 바깥 폭(테두리와 안쪽 여백 포함)이에요.
    readonly property int flyWindowWidth: Math.round(260 * uiScale)
    readonly property int flyModePopupWidth: Math.round(300 * uiScale)
    // 지도 표식 오른쪽에 붙는 글과의 간격이에요.
    readonly property int mapLabelGap: Math.round(4 * uiScale)
    // 비행 명령 실패 토스트를 보여 주는 시간이에요(밀리초).
    readonly property int flyToastMs: 6000
    // 미션 표식·기체 미션 점·끼워 넣기 손잡이의 크기, 경로 선 두께, 방향 화살표 크기예요.
    readonly property int missionMarkSize: Math.round(24 * uiScale)
    readonly property int missionDotSize: Math.round(8 * uiScale)
    readonly property int missionHandleSize: Math.round(16 * uiScale)
    readonly property int missionLineWidth: Math.round(3 * uiScale)
    readonly property int missionArrowSize: Math.round(7 * uiScale)
    // 표식·손잡이를 누를 수 있는 거리와, 손잡이를 두는 가장 짧은 구간의 화면 길이예요.
    readonly property int missionMarkReach: Math.round(22 * uiScale)
    readonly property int missionHandleReach: Math.round(14 * uiScale)
    readonly property int missionHandleMinLength: Math.round(60 * uiScale)
    // 미션 탭 줄 높이, 상단바 미션 메뉴 폭, 상단바 미션 이름의 가장 긴 폭이에요.
    readonly property int missionRowHeight: Math.round(34 * uiScale)
    readonly property int missionMenuWidth: Math.round(260 * uiScale)
    readonly property int missionTitleWidth: Math.round(150 * uiScale)
    // 지난 구간 선의 불투명도와 미션 토스트(실패, 파일 저장 성공)를 보여 주는 시간(밀리초)이에요.
    readonly property real missionFlownOpacity: 0.35
    readonly property int missionToastMs: 6000
    // 앱 설정 플러그인 줄의 높이, 줄의 이름·버전 칸, 자세히의 이름표 칸과 왼쪽 들여쓰기예요.
    readonly property int addonRowHeight: Math.round(46 * uiScale)
    readonly property int addonNameWidth: Math.round(120 * uiScale)
    readonly property int addonVersionWidth: Math.round(56 * uiScale)
    readonly property int addonLabelWidth: Math.round(110 * uiScale)
    readonly property int addonDetailIndent: Math.round(72 * uiScale)
    // ThemeSwitcher만 current를 바꿔요. 부품은 Theme의 토큰만 읽어요.
    property ThemeBase current: Light {}
    readonly property color series1: current.series1
    readonly property color series2: current.series2
    readonly property color series3: current.series3
    readonly property color series4: current.series4
    readonly property color series5: current.series5
    readonly property color series6: current.series6
    readonly property list<color> seriesColors: [series1, series2, series3, series4, series5, series6]
    readonly property color chartGrid: current.chartGrid
    readonly property color chartAxis: current.chartAxis
    readonly property color dangerInk: current.dangerInk
    readonly property color window: current.window
    readonly property color region: current.region
    readonly property color surface: current.surface
    readonly property color surfaceAlt: current.surfaceAlt
    readonly property color overlay: current.overlay
    readonly property color ink: current.ink
    readonly property color inkMuted: current.inkMuted
    readonly property color inkInverse: current.inkInverse
    readonly property color inkDisabled: current.inkDisabled
    readonly property color line: current.line
    readonly property color lineStrong: current.lineStrong
    readonly property color focus: current.focus
    readonly property color accent: current.accent
    readonly property color accentHover: current.accentHover
    readonly property color accentPressed: current.accentPressed
    readonly property color accentInk: current.accentInk
    readonly property color ok: current.ok
    readonly property color warn: current.warn
    readonly property color danger: current.danger
    readonly property color info: current.info
    readonly property color idle: current.idle
    readonly property color okSoft: current.okSoft
    readonly property color warnSoft: current.warnSoft
    readonly property color dangerSoft: current.dangerSoft
    readonly property color infoSoft: current.infoSoft
    readonly property color glassTint: current.glassTint
    readonly property real glassBlur: current.glassBlur
    readonly property int glassBlurMax: current.glassBlurMax
    readonly property color glassEdge: current.glassEdge
    readonly property real glassShine: current.glassShine
    readonly property int radiusSmall: Math.round(current.radiusSmall * uiScale)
    readonly property int radiusMedium: Math.round(current.radiusMedium * uiScale)
    readonly property int radiusLarge: Math.round(current.radiusLarge * uiScale)
    readonly property color shadowColor: current.shadowColor
    readonly property color mapPatternA: current.mapPatternA
    readonly property color mapPatternB: current.mapPatternB
    readonly property color attitudeSky: current.attitudeSky
    readonly property color attitudeGround: current.attitudeGround
    readonly property color attitudeMark: current.attitudeMark
    readonly property color attitudeTape: current.attitudeTape
    readonly property color osdInk: current.osdInk
    readonly property color osdShadow: current.osdShadow
    readonly property color attitudeAircraft: current.attitudeAircraft
    readonly property color hudBackground: current.hudBackground
    readonly property color hudInk: current.hudInk
    readonly property color modelBody: current.modelBody
    readonly property color modelAccent: current.modelAccent
    readonly property color compassRing: current.compassRing
    readonly property color compassNorthColor: current.compassNorthColor
    readonly property color mapVehicle: current.mapVehicle
    readonly property color mapVehicleOther: current.mapVehicleOther
    readonly property color mapVehicleOutline: current.mapVehicleOutline
    readonly property color mapTrail: current.mapTrail
    readonly property color mapHome: current.mapHome
    readonly property color mapHomeInk: current.mapHomeInk
    readonly property color mapSelection: current.mapSelection
    readonly property color mapShadow: current.mapShadow
    readonly property color flyTarget: current.flyTarget
    readonly property color flyLoiter: current.flyLoiter
    readonly property color missionLine: current.missionLine
    readonly property color missionMark: current.missionMark
    readonly property color missionMarkInk: current.missionMarkInk
    readonly property color missionSelected: current.missionSelected
    readonly property color missionCurrent: current.missionCurrent
    readonly property color addon: current.addon
    readonly property color addonSoft: current.addonSoft
    readonly property color addonLine: current.addonLine
    readonly property color addonInk: current.addonInk
    readonly property int order: current.order
    readonly property bool dark: current.dark
    readonly property bool glass: current.glass
    readonly property bool shadow: current.shadow
    readonly property string titleKey: current.titleKey
    readonly property string fontFamily: current.fontFamily
    readonly property string monoFamily: current.monoFamily
}

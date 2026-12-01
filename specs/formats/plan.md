# 미션 파일 `.plan` (`features/mission` 소유)

한 읽기·쓰기 코드 `PlanFile`·`PlanItems`(순수)만 이 형식을 다룬다. QGroundControl(v5.1.5와 master)의 JSON 파일이고, 우리가 고치지 않는 것은 **읽은 JSON을 그대로 들고 있다가 고친 키만 덧쓴다**. 확장자 `.plan`, UTF-8, 첫 글자 `{`. 쓰기는 `QJsonDocument::toJson(Indented)`(키 이름순, 줄 끝 `\n`)라 값과 배열 순서는 남고 공백과 키 순서는 바뀐다.

## 파일의 꼴
뿌리:

| 키 | 값 | 읽기 | 쓰기 |
|---|---|---|---|
| `fileType` | `"Plan"` | 다르면 `FileNotPlan` | `"Plan"` |
| `version` | 1 | 1보다 크면 `FileVersion`, 1이 아닌 그 밖(없음·숫자 아님 포함) `FileNotPlan` | 1 |
| `groundStation` | 글 | 보지 않음 | `"K-GroundControl"` |
| `mission` | 객체 | 없으면 `FileNotPlan` | 아래 |
| `geoFence`, `rallyPoints` | 객체 | 없어도, 어느 판이어도 받음 | 있으면 온 그대로, 없으면 `{"circles":[],"polygons":[],"version":2}`, `{"points":[],"version":2}` |
| 그 밖 | – | 남김 | 온 그대로 |

`mission`:

| 키 | 값 | 읽기 | 쓰기 |
|---|---|---|---|
| `version` | 2 | 수이고 2보다 크면 `FileVersion`, 그 밖(없음·수가 아님 포함)은 받음 | 2 |
| `firmwareType` | `MAV_AUTOPILOT` | 숫자가 아니면 `FileNotPlan` | 지금 종류의 펌웨어(`kind().autopilot`: 종류를 아는 기체가 있으면 그 기체의 것, 아니면 초안의 것. ArduPilot 3, PX4 12, 0~255의 다른 값은 온 그대로, 그 밖은 0) |
| `vehicleType` | `MAV_TYPE` | 없거나 숫자가 아니면 0(종류 모름) | 기체의 HEARTBEAT type, 아니면 파일의 값, 아니면 종류의 값(멀티콥터 2, 고정익 1, VTOL 22, 그 밖 10). 앞의 둘은 그 종류와 맞을 때만 |
| `plannedHomePosition` | [위도, 경도, 해수면 고도 m] | 길이 3인 배열이 아니면 `FileNotPlan`. 위도·경도가 수가 아니거나 0, 0이면 모름(고도도 모름), 고도가 수가 아니면 고도만 모름 | [H 위도, H 경도, H 고도(모르면 0)], H를 모르면 [0, 0, 0] |
| `items` | 배열 | 배열이 아니면 `FileNotPlan` | 아래 |
| `cruiseSpeed`, `hoverSpeed` | m/s | 쓰지 않음 | 있으면 온 그대로, 없으면 15, 5 |
| `globalPlanAltitudeMode` | 0~5 | 쓰지 않음 | 있으면 온 그대로, 없으면 0 |
| 그 밖 | – | 남김 | 온 그대로 |

## 항목
`items`의 하나가 줄 하나다. `type`이 `SimpleItem`·`ComplexItem`이 아니거나 객체가 아니면 `FileItem`(항목 번호).

**`SimpleItem` 읽기**
- `command`(정수 0~65535), `frame`(정수 0~255), `autoContinue`(참·거짓), `params`(7칸, 1~4칸은 숫자나 null)가 모두 있어야 한다. 하나라도 아니면 `FileItem`. 5~7칸은 숫자가 아니면 NaN, 1~4칸의 null도 NaN이다.
- 옛 꼴: `params`가 없고 `param1`~`param4`(숫자 넷)가 있으면 그것을 `params`로, `coordinate`(길이 3)가 있으면 `params` 뒤에 세 칸을 붙인다. 그 뒤 7칸이어야 한다.
- `frame` 5·6·11은 0·3·10으로 읽는다(INT 꼴, 같은 뜻).
- 고도는 `params[6]`만 쓴다. `Altitude`·`AltitudeMode`·`AMSLAltAboveTerrain`은 읽지 않고 남긴다(`AltitudeMode`의 뜻은 QGC 판마다 달라 `frame`이 진짜다).
- 점프(177)의 `params[0]`은 대상의 `doJumpId`다. 그 `doJumpId`를 가진 `SimpleItem`(여럿이면 첫째)이 대상 줄이고, 없거나 null이면 `FileJump`(177의 항목 번호). `doJumpId`는 다른 데 쓰지 않는다.
- 모르는 명령, 프레임 10, `params[6]` null(지형 고도가 아직 없는 파일)도 받는다. 읽기 전용 줄이 된다.

**`ComplexItem` 읽기**: 어느 `complexItemType`이든 객체를 통째로 들고 편집할 수 없는 줄 하나가 된다(보내기 안 됨, 옮기기와 지우기 됨). 안의 `Items`는 펼치지 않는다.

**쓰기** — 줄마다 읽은 객체에서 시작해(새 줄은 빈 객체) 다음을 덧쓴다. `ComplexItem`은 객체 그대로다.

| 키 | 값 |
|---|---|
| `type`, `command`, `frame`, `autoContinue` | `"SimpleItem"`, 줄의 값 |
| `doJumpId` | 줄 번호(1부터; `ComplexItem`도 번호 하나를 차지한다) |
| `params` | 일곱 칸, NaN은 null. 177의 첫 칸은 대상 줄의 번호. 자동 자리 줄(첫 줄의 이륙, 끝 줄의 착륙)의 5·6칸은 지금 쓰는 자리, 모르면 null |
| `param1`~`param4`, `coordinate` | 지움(남기면 QGC가 좌표를 두 번 붙인다) |
| `Altitude`, `AltitudeMode`, `AMSLAltAboveTerrain` | 읽은 객체를 위 읽기 규칙으로 푼 명령·프레임·일곱째 칸과 줄의 `command`·`frame`·`param7`이 같으면(NaN끼리 같음) 세 키를 건드리지 않는다. 다르거나 새 줄이면: 전역 프레임(0·3·10)이고 고도가 유한하면 고도, 프레임 3 → 1·0 → 2·10 → 4, null로 쓰고, 아니면 셋 다 지운다 |
| 그 밖 | 온 그대로 |

- 대상이 없는 점프가 있는 목록은 쓰지 않는다(편집기가 `JumpTarget`으로 거부).
- 새 줄의 값: 이륙 22 [0(고정익 15), 0, 0, null, 자리, 고도] 프레임 3 · VTOL 이륙 84 [0, 0, 0, null, 자리, 고도] 3 · 웨이포인트 16 [대기 초, 0, 0, null, 점, 고도] 3 · RTL 20 [0 × 7] 2 · 착륙 21·85 [0, 0, 0, null, 점, 0] 3.
- ArduPilot의 첫 줄 이륙 자리는 기체가 쓰지 않으므로 H를 쓴다.

## 남는 것과 바뀌는 것
열어서 그대로 저장하면 다음만 다르다: `groundStation`, 두 `version`, `doJumpId`와 점프의 대상 번호, 옛 꼴의 `params`, 프레임 5·6·11, 자동 이륙·착륙 자리의 5·6칸, 없던 `cruiseSpeed`·`hoverSpeed`·`globalPlanAltitudeMode`·펜스·랠리, `firmwareType`·`vehicleType`·`plannedHomePosition`(지금 종류와 H). 실제 파일 28개(PX4 5, MAVSDK 5, ArduPilot 2, QGC 16)로 셈: 27개가 열리고(나머지 하나는 `mission`이 없어 `FileNotPlan`) 위에 적은 것만 다르며, 한 번 더 열고 저장하면 바이트까지 같다.

## 저장된 미션
데이터 폴더 `missions`의 `*.plan`(대소문자 안 가림), 고친 때가 새것부터 8개, 이름은 확장자를 뺀 파일 이름. 그 안의 폴더는 보지 않는다.

## 오류
| `MissionError` | 때 |
|---|---|
| `FileOpen` | 파일을 못 읽음 |
| `FileNotPlan` | JSON이 아님, 뿌리가 객체가 아님, 위 표의 필수 키가 없거나 다름 |
| `FileVersion` | 뿌리 `version` > 1, `mission.version` > 2 |
| `FileItem` | 항목을 읽을 수 없음(항목 번호) |
| `FileJump` | 점프 대상이 없음(177의 항목 번호) |
| `FileWrite` | 파일을 못 씀. 앞 파일은 그대로(`writeWhole`) |

실패하면 초안은 바뀌지 않는다. 검사 차례: JSON → `fileType` → 뿌리 `version` → `mission` → `mission.version` → `items`·`plannedHomePosition`·`firmwareType` → 항목을 앞에서부터 → 점프를 앞에서부터.

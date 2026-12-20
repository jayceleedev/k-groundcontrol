# 플러그인 선언 `plugin.json`과 앱의 플러그인 기록 (`features/addon` 소유)

`features/addon`의 읽기·쓰기 코드(`Manifest`·`PluginOrder`·`ProblemLog`·`SettingsStore`·[0.8.2] `SourceRecord`·`InstallJournal`·[0.8.3] `WindowRecord`·`PluginIndex`)만 이 형식들을 다룬다. 규칙의 코드는 `specs/features/0.8.0-addon-code.md` §6·§7과 [0.8.3] `0.8.3-addon-code.md` §5.1·§7, 화면은 `0.8.0-addon.md` §6과 [0.8.3] `0.8.3-addon.md`. 모든 파일은 UTF-8 JSON이다. 앱이 쓰는 기록은 `QJsonDocument::toJson(Compact)`(키는 이름순, 줄바꿈 없음)를 `writeWhole`(다 쓰거나 그대로)로 쓰고, 읽을 때 키 차례와 공백을 보지 않는다. 시각은 지역 시각에 오프셋을 붙인 ISO 8601(`2026-12-03T14:05:11+09:00`)이다.

앱의 기록 파일(`order.json`·`problems.json`·`settings.json`·`source.json`·`previous.json`·`journal.json`·[0.8.3] `window.json`)을 읽을 때 [0.8.0]:
- 뿌리가 객체이고 `version`이 숫자 1이면 그 판으로 읽는다(틀린 항목만 버림, 아래 표마다).
- `version`이 1보다 큰 정수면 **새 판의 기록**이다: 이 판은 그 파일을 읽지도 쓰지도 않는다(그 기록은 이번 실행의 메모리에만 있다). 더 새 앱으로 만든 기록을 옛 앱이 지우지 않게 하려는 것이다.
- 그 밖(열지 못함, JSON 객체가 아님, `version`이 없거나 숫자 1이 아님)은 **읽을 수 없는 기록**이다: 빈 기록으로 시작하고, 처음 쓰기 전에 그 파일을 `<이름>.unreadable`로 바꿔 둔다(`settings.json.unreadable`). `<이름>.unreadable`이 이미 있으면 그것은 그대로 두고 읽을 수 없는 파일 위에 쓴다. 바꾸지 못하면 쓰지 않는다(메모리에만).
- `journal.json`만 다르다(아래).

## 폴더
```
<데이터 폴더>/
  plugins/                      사용자가 여는 폴더. 만든 이의 파일만 있다
    <id>/                       폴더 이름 = plugin.json의 id
      plugin.json
      …                         QML, 그림, qmldir(plugin 줄 없음)
  plugin-records/               앱의 기록. 같은 볼륨의 형제
    .lock                       이 데이터 폴더를 쓰는 앱 하나의 잠금(QLockFile)
    order.json
    <이름>.unreadable           읽을 수 없던 기록을 처음 쓰기 전에 옮겨 둔 것(어느 기록 파일이든)
    <id>/
      problems.json
      settings.json
      storage/                  엔진의 offline storage 자리(쓰이지 않음)
      source.json               [0.8.2] GitHub에서 설치했을 때만
      previous/                 [0.8.2] 보관한 이전 판(만든 이의 파일)
      previous.json             [0.8.2] 그 판의 출처 + keptAt
      window.json               [0.8.3] 플러그인 창의 자리(창을 한 번 연 뒤)
    journal.json                [0.8.2] 교체가 도는 동안만
    .staging/<uuid>/            [0.8.2] 받아 푼 것(확인 창 동안)
    .download/<uuid>.zip        [0.8.2] 받은 zip
    .trash/<uuid>/              [0.8.2] 교체·지우기의 치울 것
```
- `plugins/` 아래에서 이름이 `.`으로 시작하는 항목과 보통 파일은 읽지 않는다. 링크(심볼릭 링크·정션·`.lnk`)나 네이티브·미리 번역한 코드(`.so`·`.dll`·`.dylib`, `.qmlc`·`.jsc`·`.mjsc`, `plugin`·`optional plugin` 줄이 있거나 64 KiB(65 536바이트)보다 긴 `qmldir`)가 든 폴더는 목록에 있고 불러오지 않는다. `.qmlc`·`.jsc`·`.mjsc`는 Qt가 같은 이름의 소스 대신 읽어 돌리는 번역된 코드다. 앱은 디스크의 번역된 코드를 아예 읽지 않으므로(코드 스펙 §2.2 `QML_DISK_CACHE=aot`) 다른 이름의 소스 옆 `<이름>c`(`Part.view` 옆 `Part.viewc`)도 돌지 않는다 — 세 꼬리는 흔한 이름을 목록에서 먼저 알리는 것이다. 플러그인 폴더의 `qmldir`이 `module` 줄에 `Qt`나 `Kgc`로 시작하는 이름(대소문자 그대로)을 쓰면 그 폴더는 목록에 있고 불러올 수 있지만, 불러올 때 그 `qmldir`이 막혀 그것을 쓰는 QML 파일이 불러지지 않는다(문제 `Module not available to plugins: <그 qmldir>`; 기능 스펙 6.7-2). 폴더 읽기와 설치는 이 줄을 보지 않는다.
- `<uuid>`는 소문자 16진 32자. `.staging`·`.download`·`.trash`는 시작할 때 교체 기록을 마쳤거나 교체 기록이 없을 때만 비우고(`journal.json`이 남아 있으면 그 S·T가 필요하다), 작업 하나가 끝날 때는 `journal.json`이 없을 때만 그 작업의 것을 지운다.
- 앱은 기록 폴더 안의 것을 지울 때 링크(심볼릭 링크·정션·`.lnk`)를 따라가지 않는다: 링크는 그 항목만 지우고 보통 폴더만 안으로 들어간다. 그래서 링크로 넣은 플러그인을 지워도 링크가 가리키는 폴더는 그대로다.
- `plugins/`와 `plugin-records/`는 같은 볼륨이어야 한다(교체가 이름 바꾸기다). `plugins/`를 다른 드라이브로 링크해 두면 설치·업데이트·되돌리기·지우기가 "플러그인 기록 저장 안 됨"으로 거부된다.
- `plugin-records/<id>/`는 불러올 수 있는 플러그인에만 생기고 지우기와 함께 없어진다. 업데이트·되돌리기는 `problems.json`·`settings.json`·`window.json`을 건드리지 않는다.

## `plugin.json` (만든 이가 쓴다)
최대 65 536바이트(더 크면 "plugin.json 오류", 이유 `larger than 64 KiB`). UTF-8 BOM은 받는다. 같은 키가 두 번이면 뒤의 값이다. 모르는 키는 무시한다.

| 키 | 값 | 필수 | 틀리면(이유 글) |
|---|---|---|---|
| `id` | 글 `^[a-z0-9][a-z0-9-]{2,39}$` — 소문자·숫자·`-`, 3~40자, 첫 글자는 소문자나 숫자. Windows 장치 이름(`con` `prn` `aux` `nul` `com0`~`com9` `lpt0`~`lpt9`)이 아님(그 이름의 폴더는 Windows에서 만들 수 없다). 폴더 이름과 같아야 한다 | 예 | `id: bad value`; 폴더 이름과 다르면 "폴더 이름과 id 다름"(`id is <id>`) |
| `name` | 글, 또는 언어 → 글 객체(`{"en": "Vehicle glance", "ko": "기체 한눈에"}`). 글마다 공백 아닌 글자가 하나 이상, 코드 포인트 60개 이하, 보이지 않는 글자(유니코드 종류 Cc·Cf·Zl·Zp — 줄바꿈 같은 제어 글자, U+202E 같은 방향 바꿈, U+200B 같은 폭 없는 글자, U+2028 — 그리고 그려지지 않는 글자 U+115F·U+1160·U+3164·U+FFA0(한글 채움 글자)·U+2800(점자 빈칸)) 없음 | 예 | `name: bad value` |
| `version` | 글 `x.y.z`: 정확히 세 부분, 부분마다 0~99999, 앞 0 없음(`1.0.0`, `2.10.3`; `1.0`·`01.0.0`·`1.0.0-beta`는 틀림) | 예 | `version: bad value` |
| `apiVersion` | **글** `주.부`, 부분마다 0~9999, 앞 0 없음(`"1.0"`, `"1.10"`; 숫자 `1.0`은 틀림 — JSON 숫자 1.10은 1.1이 된다) | 예 | `apiVersion: bad value` |
| `author` | 글, 공백 아닌 글자 하나 이상, 코드 포인트 100개 이하, 보이지 않는 글자(`name`과 같음) 없음 | 예 | `author: bad value` |
| `description` | `name`과 같은 꼴, 글마다 코드 포인트 500개 이하(빈 글은 틀림), 보이지 않는 글자(줄바꿈 포함) 없음 | 아니오 | `description: bad value` |
| `icon` | 상대 경로, `.svg`로 끝남. 없으면 앱의 퍼즐 아이콘 | 아니오 | `icon: bad path` |
| `panel` | 상대 경로, `.qml`로 끝남. 뿌리는 `Item`(가운데 패널) | 하나 이상 | `panel: bad path` |
| `background` | 상대 경로, `.qml`로 끝남. 뿌리는 아무 `QtObject`(보이지 않음, 앱 시작부터 돎) | 하나 이상 | `background: bad path` |
| `mapLayer` [API 1.1] | 상대 경로, `.qml`로 끝남. 뿌리는 `MapShapes`(API 1.1). 앱 0.8.0도 경로와 파일을 검사하고 부분으로 센다(만들지는 않는다; `apiVersion` "1.1"인 플러그인은 0.8.0에서 "API 1.1 필요") | 하나 이상 | `mapLayer: bad path` |
| `window` [API 1.2] | 상대 경로, `.qml`로 끝남. 뿌리는 `Item`(앱이 여는 플러그인 창: 앱이 만든 겉창 안에 보임, 제목 "<이름> — K-GroundControl", 자리 기억). `panel`과 같은 파일이어도 된다(곳마다 새 뿌리). [U4 ①] 앱 0.8.2부터 경로와 파일을 검사하고 부분으로 센다(0.8.3 앞의 앱은 만들지는 않는다; `apiVersion` "1.2"인 플러그인은 그 앱에서 "API 1.2 필요"). 0.8.2 앞의 앱(0.8.0부터)은 이 키를 모르는 키로 무시한다: `window`·`cell`만 있는 플러그인은 `no panel, background or mapLayer`, 다른 부분도 있으면 그 부분만 본다. 앱 0.8.3은 적힌 `apiVersion`과 상관없이 만든다 | 하나 이상 | `window: bad path` |
| `cell` [API 1.2] | 상대 경로, `.qml`로 끝남. 뿌리는 `Item`(세컨드 패널 칸: 사용자가 그 칸에 고르고 세컨드 패널이 그 칸을 보이는 동안 돎). `window`와 같은 세기·검사 | 하나 이상 | `cell: bad path` |

- 상대 경로: `/`로 나눔, 비지 않음, 200자 이하, `/`로 시작하지 않음, `\`·`:` 없음, 빈 조각·`.`·`..` 없음. 확장자는 대소문자 그대로(`Panel.QML`은 틀림). 그 파일이 폴더 안에 보통 파일로 있어야 한다(없으면 "파일 없음", 이유 = 그 경로; `icon`, `panel`, `background`, `mapLayer`, `window`, `cell` 차례의 첫째).
- `panel`·`background`·`mapLayer`·`window`·`cell`이 하나도 없으면 `no panel, background, mapLayer, window or cell`.
- 검사 차례: 크기 → JSON(`not JSON at line N`, 빈 파일은 줄 1) → 객체(`not a JSON object`) → `id`·`name`·`version`·`apiVersion`·`author`(없으면 `<키>: missing`; `null`은 있는 것이고 형이 틀림) → `description`·`icon`·`panel`·`background`·`mapLayer`·`window`·`cell` → 부분 하나 이상.
- 이름 고르기: 글이면 그대로; 객체면 앱 언어(`ko`·`en`) → `en` → 이름순 첫 키(파일에 쓴 차례가 아님).
- 호환: `apiVersion`의 주가 앱의 것과 같고 부가 앱의 부 이하(부분마다 정수: `"1.10"` > `"1.9"`). 앱의 플러그인 API는 0.8.0이 `"1.0"`, 0.8.1·0.8.2가 `"1.1"`, 0.8.3이 `"1.2"`. 호환 안 되면 "API %1 필요"로 목록에만 있다.

```json
{
  "id": "vehicle-glance",
  "name": {"en": "Vehicle glance", "ko": "기체 한눈에"},
  "version": "1.0.0",
  "apiVersion": "1.0",
  "author": "K-GroundControl",
  "description": "Mode, altitude, battery and VFR_HUD of the active vehicle",
  "icon": "icon.svg",
  "panel": "Panel.qml",
  "background": "Background.qml"
}
```
GitHub에서 설치하려면 저장소의 맨 위(최신 릴리스의 소스 zip, 릴리스가 없으면 기본 가지의 zip에서 맨 위 폴더 바로 아래)에 `plugin.json`이 있어야 한다. 저장소 이름은 상관없고 설치된 폴더 이름은 `id`다.

## `order.json` [0.8.0]
```json
{"off":["gimbal-pad"],"order":["vehicle-glance","gimbal-pad"],"version":1}
```
| 키 | 값 | 읽기 |
|---|---|---|
| `version` | 숫자 1 | 위의 읽기 규칙(1보다 큰 정수면 손대지 않음, 그 밖은 빈 기록으로 시작하고 처음 쓰기 전에 `order.json.unreadable`로) |
| `order` | 폴더 이름의 배열 — 좌 플러그인 쪽과 앱 설정 목록의 차례. 손으로 뺀 폴더의 이름도 남는다(다시 넣으면 그 자리; [0.8.2] GitHub에서 새로 설치하면 끝) | 비지 않은 글만, 처음 나온 것만. 배열이 아니면 빈 목록 |
| `off` | 꺼 둔 폴더 이름의 배열. 꺼 둔 플러그인은 목록에 있고 불러오지 않는다 | `order`와 같음. 없으면 빈 목록 |

- 폴더 읽기 뒤 `order`에 없는 폴더(못 쓰는 것 포함)를 이름순(UTF-16 코드 단위, 대문자가 먼저)으로 끝에 붙이고 바뀌었으면 쓴다. ▲▼는 보이는 이름끼리 자리를 바꾸고 없는 폴더의 이름은 제 칸에 둔다. [0.8.2] 그 이름을 `order`와 `off`에서 빼는 것은 둘뿐이다: 지우기, 그리고 GitHub에서의 새 설치(업데이트가 아님; 교체 전에 빼므로 새 플러그인은 끝에 붙고 켜져 있다).

## `<id>/problems.json` [0.8.0]
```json
{"problems":[{"app":"0.8.0","count":3,"file":"main.qml","kind":"runtime","lastTime":"2026-12-03T14:07:40+09:00","line":42,"text":"TypeError: x","time":"2026-12-03T14:05:11+09:00","version":"1.2.0"}],"version":1}
```
| 키 | 값 |
|---|---|
| `version` | 숫자 1(그 밖은 위의 읽기 규칙) |
| `problems` | 문제 배열, 오래된 것부터, 200개까지(읽을 때 많으면 뒤의 200개) |
| `time` / `lastTime` | 처음 / 마지막으로 합쳐진 때 |
| `count` | 1 이상(같은 불러오기에서 같은 문제가 난 횟수) |
| `version` / `app` | 그때 플러그인 판 / 앱 판 |
| `file` | 플러그인 폴더에서의 상대 경로, 폴더 밖이면 URL 글, 모르면 `""`. 코드 포인트 500개까지(넘으면 앞 499개와 `…`) |
| `line` | 줄, 모르면 0 |
| `kind` | `load` `runtime` `console` `unresponsive` `network` `send` `settings` `window` |
| `text` | 영어(Qt의 글 그대로, 또는 앱의 문제 글). 번역하지 않는다. 코드 포인트 2 000개까지(넘으면 앞 1 999개와 `…`; 같은 문제인지는 자른 글로 견준다) |

- 항목은 `time`·`lastTime`이 ISO로 읽히고 `count` ≥ 1이고 `kind`·`text`가 비지 않아야 하며, 아닌 항목만 버린다. 같은 불러오기 안의 같은 문제(`kind`·`file`·`line`·`text`)는 한 항목(`count`), 10초에 새 항목 20개까지이고 넘으면 그 창 끝에 `Problems suppressed: N in 10 s` 한 항목(`kind` `runtime`). "문제 지우기"는 `"problems":[]`를 쓴다.

## `<id>/settings.json` [0.8.0]
```json
{"values":{"count":12},"version":1}
```
| 키 | 값 |
|---|---|
| `version` | 숫자 1(그 밖은 위의 읽기 규칙) |
| `values` | 플러그인 자기 설정: 키 `^[A-Za-z0-9._-]{1,64}$` → JSON 값(null·참거짓·수·글·배열·객체, 배열·객체는 32단까지 — `[1]`이 1단). 256개까지 |

- 파일 전체(이 꼴 그대로의 Compact 바이트)가 65 536바이트를 넘게 하는 쓰기는 거부된다. 수는 유한해야 한다. 키 규칙에 맞지 않는 키는 읽을 때 버린다. 앱 설정(`K-GroundControl.ini`)과 상관없다.

## `<id>/source.json` [0.8.2]
```json
{"commit":"3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2","installedAt":"2026-12-03T14:02:00+09:00","kind":"branch","owner":"sar-lab","pluginVersion":"1.1.0","ref":"main","repo":"kgc-search","url":"https://github.com/sar-lab/kgc-search","version":1}
```
| 키 | 값 |
|---|---|
| `version` | 숫자 1 |
| `url` | `https://github.com/<owner>/<repo>`(바로 이 글; 시험용 대체 서버로 설치해도 같다) |
| `owner`, `repo` | GitHub 주인 `^[A-Za-z0-9][A-Za-z0-9-]{0,38}$`, 저장소 `^[A-Za-z0-9._-]{1,100}$`(`.`·`..` 아님) |
| `kind` | `release`(최신 릴리스) 또는 `branch`(릴리스가 없어 기본 가지) |
| `ref` | 릴리스 태그(`v1.2.0`) 또는 가지 이름(`main`) |
| `commit` | 받은 zip의 EOCD 주석의 커밋, 소문자 16진 40자 |
| `installedAt` | 설치한 때 |
| `pluginVersion` | 그때 `plugin.json`의 `version` |

- 하나라도 틀리면 파일이 없는 것으로 본다(그 플러그인은 "폴더에 직접 넣음", 업데이트 확인 없음). 없으면 손으로 넣은 플러그인이다.
- `pluginVersion`이 지금 `plugin.json`의 `version`과 다르면 그 출처는 쓰지 않는다("폴더에 직접 넣음"): GitHub에서 설치한 폴더를 손으로 지우고 같은 이름의 다른 폴더를 넣었거나 손으로 고친 것이다. 파일은 그대로 둔다.

## `<id>/previous.json` [0.8.2]
```json
{"commit":"3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2","installedAt":"2026-12-03T14:02:00+09:00","keptAt":"2026-12-04T09:30:00+09:00","kind":"branch","owner":"sar-lab","pluginVersion":"1.1.0","ref":"main","repo":"kgc-search","url":"https://github.com/sar-lab/kgc-search","version":1}
```
- `source.json`과 같은 키 + `keptAt`(업데이트로 보관한 때). `<id>/previous/`(그 판의 만든 이 파일)와 늘 함께 있다. 업데이트는 그때의 `source.json`에 `keptAt`을 붙여 이 파일로 쓰고, 되돌리기는 `keptAt`을 뺀 이 내용을 `source.json`으로 쓰고 이 파일을 지운다(되돌린 뒤 보관한 판 없음). 보관은 하나뿐이다.

## `<id>/window.json` [0.8.3]
```json
{"placement":"DP-1|120|80|640|420","version":1}
```
| 키 | 값 |
|---|---|
| `version` | 숫자 1(그 밖은 위의 읽기 규칙: 1보다 큰 정수면 읽지도 쓰지도 않고, 읽을 수 없으면 빈 값으로 시작하고 처음 쓰기 전에 `window.json.unreadable`로) |
| `placement` | 그 플러그인 창의 자리 `"<화면 이름>\|x\|y\|w\|h"`(`0.0.3-windows.md` §3.4의 꼴: x·y는 그 화면 가용 영역 왼쪽 위 기준, 논리 픽셀; 화면 이름에 `\|`가 있어도 오른쪽부터 넷을 뗀다). 글이 아니면 `""`(기본 자리: 주 화면 가운데, 처음 크기는 창 뿌리의 `implicitWidth`×`implicitHeight`, 없으면 800×600) |

- 그 실행에서 그 플러그인 창을 처음 열 때 한 번 읽고(그 뒤 그 실행은 메모리의 값을 쓴다 — 실행 중에 손으로 고친 파일은 다음 실행에 읽힌다), 보통 상태에서 옮기거나 크기를 바꾼 뒤 0.5초, 창을 닫을 때, 앱이 끝날 때 쓴다(최소화·최대화 중에는 쓰지 않는다). 창은 다음 실행에 저절로 열리지 않는다.
- 불러올 수 있는 플러그인에만 생기고(창을 한 번이라도 열었을 때) 지우기와 함께 없어진다. 업데이트·되돌리기는 건드리지 않는다. 기록 폴더가 없으면 이번 실행의 메모리에만 있다.
- 같은 이름의 화면이 둘이면 첫째로 돌아간다(알려진 한계).

## `journal.json` [0.8.2]
```json
{"id":"rtk-status","op":"update","source":{"commit":"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb","installedAt":"2026-12-04T09:30:00+09:00","kind":"release","owner":"gnss-tools","pluginVersion":"2.1.0","ref":"v2.1.0","repo":"kgc-rtk","url":"https://github.com/gnss-tools/kgc-rtk","version":1},"staging":".staging/0123456789abcdef0123456789abcdef","step":"liveMoved","trash":".trash/fedcba9876543210fedcba9876543210","version":1}
```
| 키 | 값 |
|---|---|
| `version` | 숫자 1 |
| `op` | `install` `update` `rollback` `remove` |
| `id` | 그 플러그인 폴더 이름(비지 않음, `/`·`\`·`:` 없음, `.`으로 시작 안 함; 못 쓰는 폴더의 지우기면 `id` 규칙과 다를 수 있다) |
| `step` | 마지막으로 마친 걸음: `begin` `previousTrashed` `liveMoved` `newPlaced` `recordsTrashed` |
| `staging` | `install`·`update`만: `.staging/<uuid>`(`plugin-records` 기준) |
| `trash` | `.trash/<uuid>` |
| `source` | `install`·`update`만: 교체가 끝나면 쓸 `source.json`의 내용 |

- 교체가 도는 동안만 있다. 앱이 그 사이 꺼지면 다음 시작이 폴더 읽기 전에(플러그인 폴더와 기록을 보고) 교체를 마치거나 되돌린 뒤 이 파일을 지운다. 걸음과 복구는 코드 스펙 §7.8.
- 지우기가 `order.json`에서 그 이름을 뺄 때도 위의 읽기 규칙을 따른다: 새 판이면 손대지 않고(뺀 것으로 본다), 읽을 수 없으면 `order.json.unreadable`로 옮긴 뒤 빈 기록을 쓴다.
- 남아 있는 동안은(그 자리에서 마치지 못한 교체) 그 S·T를 지우지 않고, 새 설치·업데이트·되돌리기·지우기는 시작 전에 복구를 한 번 더 해 본 뒤에도 남아 있으면 "다른 플러그인 작업 진행 중"으로 거부된다.
- `version`이 1보다 큰 정수이거나 `op`·`step`이 이 판이 모르는 낱말이면 새 판의 기록이다: 지우지도 고치지도 않고, 시작의 비우기도 하지 않는다(새 판의 앱이 마친다). 그 밖에 읽을 수 없는 파일(JSON이 아님, 위 표에 안 맞음)은 `journal.json.unreadable`로 바꿔 두고 그 시작에는 `.staging`·`.download`·`.trash`를 비우지 않는다.

## zip (GitHub에서 받는 것) [0.8.2]
- 최신 릴리스의 소스 zip(`zipball_url`), 릴리스가 없으면 기본 가지의 zip. 릴리스 첨부 파일은 쓰지 않는다. 받기는 32 MiB까지.
- 맨 위에 폴더 하나(이름은 보지 않고 뗌) 또는 맨 위에 `plugin.json`. 항목 2000개, 파일 16 MiB(선언과 실제), 합 64 MiB까지. 이름은 UTF-8, `\`·`:`·`<>"|?*`·제어 글자·빈 조각·`.`·`..`·끝 점이나 공백·Windows 장치 이름(`CON`·`PRN`·`AUX`·`NUL`·`COM0~9`·`LPT0~9`·`COM¹²³`·`LPT¹²³`·`CONIN$`·`CONOUT$`, 확장자가 붙어도, 첫 점 앞에 공백이 있어도 — `nul .txt`) 없음, 대소문자만 다른 같은 이름 없음. 맨 위 폴더를 뗀 뒤의 경로가 200자까지, 그 조각마다 100자·UTF-8 255바이트까지(맨 위 폴더 `<주인>-<저장소>-<커밋 7자>`는 길이를 세지 않는다). 보통 파일과 폴더만(링크·장치 없음), 암호화 없음, 저장·deflate만, CRC가 맞음, `.so`·`.dll`·`.dylib`·`.qmlc`·`.jsc`·`.mjsc`와 `plugin` 줄이 있거나 64 KiB보다 긴 `qmldir` 없음. EOCD 주석에 40자 커밋(GitHub의 zip은 늘 있다; 다른 규칙을 모두 본 뒤에 본다).

## `plugins.json` (등록된 플러그인 목록, GitHub에서 읽기만 한다) [0.8.3]
K-GroundControl 제작자가 저장소 `jayceleedev/kgc-plugins`에서 관리한다. 규칙의 원본은 `specs/features/0.8.3-addon-search.md` §4이고 F 번호도 그것이다. 앱은 디스크에 저장하지 않는다.

주소(진짜): `https://raw.githubusercontent.com/jayceleedev/kgc-plugins/refs/heads/main/plugins.json`. `--github-host`면 `<host>/raw/jayceleedev/kgc-plugins/refs/heads/main/plugins.json`.

```json
{
  "format": 1,
  "plugins": [
    {
      "id": "kgc-plugin-test",
      "repo": "jayceleedev/kgc-plugin-test",
      "name": {"en": "Plugin test", "ko": "플러그인 시험"},
      "description": {"en": "The example plugin that is installed from GitHub", "ko": "GitHub에서 설치하는 예제 플러그인"},
      "author": "K-GroundControl"
    }
  ]
}
```
- **F1** 맨 위는 객체, `format`은 정수, `plugins`는 배열이다. JSON이 아니거나 이 꼴이 아니면 `BadShape`. `format`이 1보다 큰 정수면 `Newer`(그 밖의 칸은 보지 않는다). 1보다 작으면 `BadShape`. 모르는 칸은 무시한다.
- **F2** 항목의 다섯 칸은 모두 있어야 한다. `id`는 `pluginIdAllowed`, `name`·`description`·`author`는 `plugin.json`의 같은 칸과 같은 규칙(`Manifest.cpp`의 값 검사를 함께 쓴다), `repo`는 `parseGithubUrl`로 읽었을 때 `<주인>/<저장소>`가 글자 그대로 되돌아오고 `pastedRef`가 비어야 한다(`a/b.git`·주소·조각 셋은 빠진다). 어긋난 항목은 그 항목만 뺀다. 겹침은 앞에서 **받아들인** 항목하고만 본다: `id`가 같거나 `repo`가 같으면(대소문자 무시) 뒤의 것을 뺀다. 뺀 배열 칸 하나마다 `skipped`에 하나씩 센다.
- **F3** 크기는 1 MiB까지(`kIndexMaxBytes`, `HttpOptions::maxBytes`). 앞의 UTF-8 BOM은 받지 않는다(JSON 아님).

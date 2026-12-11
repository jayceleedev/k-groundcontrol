# 화면 문구 문체와 만드는 법 (사용자 결정 2026-11-28)

K-GroundControl의 한국어 화면 문구(단추·이름표·토스트·오류 글·안내·터미널 도움말)를 쓰는 규칙이에요. BASE §10 '화면 문구 문체'·'번역'과 AGENTS §5가 이 파일을 가리켜요. 코드 주석·docstring·로그는 이 규칙의 대상이 아니에요(주석은 "…해요"체, 로그는 영어).

## 1. 만드는 순서 — 영어가 기준
1. **영어로 뜻을 먼저 정해요.** 스펙 §6에 각 문구의 영어를 먼저 써요(무엇을 알리는지, 상태인지 명령인지가 영어에서 분명해야 해요).
2. **한국어는 영어를 기준으로 ChatGPT가 써요.** PM이 이 파일의 §2·§3을 규칙으로 주고, `{문맥, 영어, (있으면) 지금 한국어}` 목록을 Codex CLI(`codex exec`)에 묶음으로 맡겨요.
3. **검토**: 새 문맥 검토자가 영어와 뜻이 같은지, 상태가 명령으로 읽히지 않는지, §3 용어와 맞는지, 자리표시(%1…)가 그대로인지 보고, PM이 확정해요.
4. 확정한 한국어가 코드의 번역 원문(`tr`·`qsTr`·`QT_TRANSLATE_NOOP`)이 되고, 영어는 `i18n/kgc_en.ts`에 들어가요. 구현자는 스펙의 한국어·영어를 그대로 써요.

## 2. 문체 — 명사형 간결체
- 명사형으로 끝내요: "시동 실패", "기체 응답 없음", "연결 해제 후 시작 가능", "도착 후 제자리 정지". "…요/…다/…함"으로 끝내지 않아요.
- 끝 마침표는 없어요. 뜻 단위가 둘이면 가운데에만 ". "을 써요: "신호 없음. 기체가 14550으로 보내는지 확인".
- 확인 질문만 "…하시겠습니까?": "FC를 재부팅하시겠습니까?".
- 실패 알림 앞부분은 "… 실패"("이륙 실패", "모드 변경 실패"), 이유는 명사형("기체가 거부", "기체 모드 변경 안 됨").
- 상태는 명령으로 읽히지 않게: 상태 값은 "…됨"("연결됨", "인식됨", "전송됨"), 끝난 일 알림은 "… 완료", 멈춘 상태는 "멈춤". "정지"는 정지 단추와 "비상 정지"에만 써요.
- 앱이 스스로 하는 일을 사용자 지시로 읽을 수 있으면 "자동"을 넣어요("쓰기 전 전체 값 자동 백업").
- 단추·이름표는 짧은 명사: "이륙", "취소", "모드: %1", "길게 눌러 이륙".
- 안전 경고는 짧아도 뜻이 분명하게: "모터 즉시 정지. 공중이면 추락".
- 자리표시 %1 %2…, `\n`, 단위(m·km·ms·KB·MB·Hz), 숫자, 영문 고유명사(RTL·PX4·ArduPilot·SITL·ESC·GPS·FC·MAVLink)는 그대로.
- 지금 한국어보다 길어지지 않게. 대개 더 짧게.

## 3. 용어 (같은 뜻은 같은 낱말)
| 뜻(영어) | 한국어 |
|---|---|
| Download | 받기 |
| Connected (상태) / Connect (단추) / Connection (이름표) | 연결됨 / 연결 / 연결 |
| Disconnect | 단추 "끊기", 문장 "연결 해제", 상태 "연결 끊김" |
| Reconnect | 재연결 |
| Recognized | 인식됨 |
| Cancelled (상태) / Cancel (단추) | 취소 완료 / 취소 |
| Remaining (양) / Time left / Used | 잔량 / 남음 / 사용량 |
| Selected / Not selected | 선택됨 / 선택 안 됨 |
| Checked / Unchecked (체크 칸) | 체크됨 / 체크 안 됨 |
| Details (단추) / Data (탭) | 자세히 / 상세 |
| Flash (펌웨어 쓰기) / Install / Program 단계 | 굽기 / 올리기 / 쓰기 |
| Out of range / larger than, timed out | 범위 밖 / 초과 |
| Stopped (상태) / Stopped unexpectedly / Stop (단추) / Interrupted | 멈춤 / 비정상 종료 / 정지 / 중단 |
| Refused | "<주체>가 거부" |
| Not sent / not accepted, vehicle accepts | "<주체>가 … 미전송/미수락", 수락 |
| Not supported | "지원하지 않는 X" |
| Did not happen / Not doing | "… 안 됨" / "… 안 함" |
| Select (문장) / 기존 단추·제목 | 선택 / 고르기 |
| Load | 불러오기 |
| Now (문장) | 현재 (스펙이 정한 이름표 "지금"은 그대로) |
| Status: 오른쪽 탭 / 절 제목 | 개요 / 상태 |
| OK: 상태 / 단추 | 정상 / 확인 |
| Plane | 비행기 |
| Armed / Disarmed 값, Disarm 동작 | 시동 / 해제, 시동 끄기 |
| Warning (수준) | 경고 |
| 3D view (단추 풍선) | 3D 보기 |
| Mission | 미션 |
| Send | 보내기 |
| Continue (mission) | 이어가기 |
| Hold time | 대기 시간 |
| When finished | 끝나면 |
| Waypoint | 웨이포인트 |
| Item (mission) | 항목 |
| Pattern | 패턴 |
| Jump target | 점프 대상 |
| Clear (vehicle mission) | 지우기 |
| Undo / Redo | 되돌리기 / 다시 하기 |
| Vehicle type | 기체 종류 |
| Landing point | 착륙 지점 |
| Install (plugin) | 설치 |
| Remove | 지우기 |
| Update | 업데이트 |
| Roll back | 이전 버전으로 되돌리기 |
| Reload | 다시 읽기 |
| Problems | 문제 |
| Off (state) | 꺼짐 |
| Turn on · Turn off | 켜기 · 끄기 |
| Not responding | 응답 없음 |
| Source (where installed from) | 출처 |
| Open in window | 창으로 열기 |
| Window (plugin) | 창 |
| Cell (second panel) | 칸 |
| Fill cell | 칸 채우기 |
| Clear cell | 비우기 |
| Parts | 부분 |
| Background (plugin part, runs without a screen) | 백그라운드(배경 그림은 "배경") |
| Map shapes (plugin part) | 지도 도형 |
| 비행 낱말 | 기체, 시동, 이륙, 착륙, RTL, 일시정지, 비상 정지, 모드, 홈, 고도, 여기로 가기, 목표, 선회, 유도 비행 |

새 낱말이 생기면 이 표에 한 줄 더하고 BASE §13 용어집과 맞춰요.

## 4. 기록
- 2026-11-28 사용자: "영어 기준으로 한글을 다 손보자. chatgpt를 써서 구어체 말고 좀 더 빠르고 간결한 문체로" → 앱 화면 문구 619개를 다시 씀(바뀐 것 184개, 0.6.0 스펙 §13).
- 2026-11-28 사용자: "앞으로 영어를 기준으로 번역은 이런식으로 하기로 하자" → §1의 순서를 앞으로의 규칙으로 정함.

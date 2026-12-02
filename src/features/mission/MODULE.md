# mission (기능 순위 3)
역할: 지도와 우 탭에서 미션(기체에 보내는 항목 목록)을 만들고 .plan 파일로 열고 저장하며, 활성 기체와 주고받고 시작해요.
수명: 혼합(전역 MissionEditor — 앱에 하나인 초안, 기체 없이도 + 기체별 MissionService — 전송·동기·현재 항목). 0.7.0 S2에는 둘이 함께 쓸 형과 순수 함수만 있고, 두 객체와 Composition 연결은 S3에 생겨요.
받는 것: FirmwarePlugin.missionRules(MissionRules — 이륙 명령·끝 명령, 이륙 자리의 뜻 takeoffPlace, 지상 시작에 이륙이 필요한지, landingParam 값에 따른 착륙 요구), vehicle/command의 StepError(오류 이름·글).
  서비스·편집기·화면과 함께 받을 것(S3~S5, 지금은 받지 않아요): VehicleRegistry.active·activeChanged·vehicleAdded·vehicleRemoved, Vehicle.steps·sender·messageReceived, 상태 link·arming·position·capabilities·flight·vehicleMessage, Params(restartParam·landingParam의 값), 설정 safety.guidedMinAltitudeM·guidedMaxAltitudeM(경고 표시), MapPane.tapOwner·ownerTapped.
주는 것: ModuleId 115. Errors.h의 MissionError(NoLink … FileWrite, 27값)·make·errorText(줄 번호 없는 글: mission 코드는 문맥 "Mission", vehicle/command 코드는 그 모듈의 글(문맥 "Command"), 그 밖은 빈 글). MissionTypes.h의 kNoRow·kTopRow·kBottomRow·kHomeRow, RowKind, MissionOrigin, DraftRelation, MissionEntry(id·item·jumpTarget·ownPlace·fromVehicle·locked·json), PlanPlace(known), MissionKind, MissionDocument, MissionDraft, MissionRows, RowPlace, MissionPlan, MissionReadBack, MissionStats, MissionWarning, RowWarning. §5의 api(MissionStates·MissionService)와 MissionEditor는 S3에, Ui.h(registerUi)는 S4에 더해요.
기여: 상단바 셋(9·10·11), 우 탭 mission 60, 지도 레이어 mission 27·missionTools 80 — 화면과 함께(S4) 등록해요. 지금은 없어요.
의존: app/errors, app/job, app/log, app/geo(distanceMeters·isKnownPosition), app/units, app/util, app/paths, app/scheduler, app/constants, comm/mavlink(명령·프레임 번호, .cpp에서만), vehicle/registry, vehicle/firmware(MissionItem·usesDegrees·isNavCommand·MissionRules), vehicle/safety, vehicle/command(StepError), vehicle/outbound, vehicle/states, ui, map, params, Qt Positioning(QGeoCoordinate — 북쪽 30 m·앞쪽 이륙 자리 셈).
안 하는 것: 펌웨어 이름을 비교하지 않아요(차이는 MissionRules에서만 읽어요). 속도·선회·ROI·카메라·짐벌·점프·지연 같은 명령은 편집하지 않고 읽기 전용 줄로 온 그대로 둬요. 측량·복도 같은 패턴(ComplexItem)은 통째로 들고 다시 쓰기만 하고 보내지 않아요. 지오펜스·랠리는 파일에 남기기만 해요. 해수면·지형 고도 입력, .waypoints·KML·SHP, 초안 자동 저장은 하지 않아요. 운영 설정은 두지 않아요.
내부: Constants.h(되돌리기 100·저장된 미션 8·첫 고도 50 m·고도 1~5000 m·대기 65535 s·H 10 m·첫 점 옆 30 m·앞쪽 이륙 100~300 m·빠르기 5·15 m/s와 전송·화면의 값), Events.h(MissionEvent, 범주 kgc.mission), MissionIds(nextMissionId — 줄과 문서의 번호, GUI 스레드), MissionText(failureText·missionErrorName).
순수 함수(tests/ T4~T7):
- MissionRows: missionRows(줄 종류·lo·hi·가상 줄·첫 비행 줄의 이륙·공중 시작 줄·착륙), insertIndex, handleIndex, inheritedAltitude, seqOfRow, rowOfSeq, altitudeEditable.
- MissionPlaces: planHome(HomeInput → HomeChoice, ①~⑥과 10 m 흔들림 막기), rowPlaces(PlaceInput → 줄마다 RowPlace), firstPoint, markOwnPlaces, PlanPlace::known.
- MissionStats: missionStats(경로 거리와 시간).
- MissionEdits: newItem, newEntries, moveEntry, removeEntry, setEndCommand, setEntryAltitude(고도 범위는 여기서만), adaptEntries, rowWarning, amendEntries, indexOfId, jumpMissing, sameEntries.
- DraftHistory: push·undo·redo(100단계, 같은 문서는 지금 문서를 남김), rebase 둘, amend.
- PlanItems(entryOfObject·objectOfEntry), PlanFile(PlanContent·PlanFailure·parsePlan·writePlan), SavedPlans(SavedPlan·savedPlans): .plan 형식은 specs/formats/plan.md예요. 읽은 JSON을 들고 고친 키만 덧써요.
.plan 읽기 차례: JSON → fileType → 뿌리 version → mission → mission.version → items·plannedHomePosition·firmwareType → 항목을 앞에서부터 → 점프를 앞에서부터. 실패는 PlanFailure(File… 오류, 항목 번호)예요.
흐름(보내기·시작·편집): 진입점이 생기는 단계에서 써요(편집·보내기 S3~S4, 시작 S5). 지금은 사용자가 따라가는 진입점이 없어요.

# addon (기능 순위 3)
역할: 사용자가 데이터 폴더의 plugins/에 넣은 QML 플러그인을 읽고, 판정하고, 플러그인마다 엔진 하나로 돌리며, 그 기록(순서·끄기·문제·자기 설정)을 맡아요.
수명: 전역. Composition이 addonLifetime(첫 자식) 아래에 AddonService 하나를 만들어 맨 먼저 지워져요.
받는 것: VehicleRegistry(vehicles·active·vehicleAdded·vehicleRemoved·activeChanged), Vehicle.messageReceived·componentMessageReceived·steps·commands·sender·
  plugin(vtolStateDecidesClass·flightModes·setModeSteps·rtlSteps·landSteps), VehicleStates의 상태 묶음 전부(link·arming·attitude·position·gps·battery·
  capabilities·flight·navTarget·components와 그 …Changed), appReadMessageIds(vehicle/states), messageInfo·decodeMessage·encodePayload·setTargets·finalizeMessage
  (comm/mavlink), CommandQueue(send·receiveAck·stop·sendNow)·StepRunner(busy·running·start 양보 실행·busyChanged), modeChoosable(vehicle/firmware),
  ParamService(of·params·job·downloadState·writeSingle; Params의 dataChanged·rowsInserted·rowsRemoved), crc24q(app/crc),
  ArmedPolicy(AddonCommand·FlyAction·ParamSingle·AddonInstall), Job(app/job), Http, Scheduler(addonPulse·addonWatchdog·addonDelivery), Translator(language·languageChanged), BootOptions.noPlugins·githubHost(Composition이 AddonDeps로 넘김),
  Paths::plugins·pluginRecords, Timeout(app/scheduler), writeWhole(app/util), createQmlNetworkFactory(app/net), 로그(app/log, Qt 메시지 탭 LogSink::setQtMessageTap).
주는 것(api/):
- AddonError(1~11, 보내기 거절 20~32, [0.8.2] GitHub 설치 40~55)·make·errorText(error, detail), ModuleId 116.
- AddonDeps·AddonService(start·host·translator; 소멸자가 AddonHost::shutdown), registerUi(UiRegistry&, AddonService&).
주는 것(QML Kgc.Addon):
- 플러그인 엔진(플러그인 API 1.1): Addon 싱글턴(이름표 id·version·apiVersion·appApiVersion·folder·language, 기체 vehicles·activeVehicle·vehicle(sysid),
  자기 설정 setting·setSetting·removeSetting·settingKeys·settingChanged; 앱 엔진에서는 쓸 수 없음 — Qt의 "… returns a null pointer" 경고; C++만 close·closed),
  AddonVehicle(만들 수 없음: sysid·active·firmware·firmwareVersion·vehicleClass와 상태 여덟 묶음·components; [1.1] modes·paramsReady·param·paramChanged,
  보내기 setMode·sendCommand·sendRaw·writeParam — 결과 done은 늘 이벤트 고리에서, 멈춘 플러그인에는 부르지 않음),
  MessageSubscription(만들 수 있음: name·sysid·compid·every·enabled, received; 앱 엔진에서는 구독하지 않음), [1.1] Addon.notify(text, level — 플러그인마다 2초에 하나),
  MapShapes(만들 수 있음, mapLayer 뿌리: shapes·shapesChanged; 앱 엔진에서는 아무도 읽지 않음).
- 앱 엔진: AddonController(plugins·problems·appApiVersion·pluginsEnabled·pluginsLocked·jobRunning·expandedId·details, openFolder·reload·moveUp·moveDown·setOn·
  copyProblems·clearProblems, toast, 지도의 mapCircles·mapLines·mapPolygons·mapMarkers(≤ 10 Hz)·mapShapesChanged·pluginToast(이름까지 채운 글, 수준);
  플러그인 엔진에서는 쓸 수 없음 — Qt의 "… returns a null pointer" 경고가 그 플러그인의 문제이고, 이름은 앱 값 없는 빈 객체), 공개 형 AddonSettingsSection(앱 설정 범주, reveal(id)),
  내부 형 ui/AddonRow.qml·ui/AddonDetails.qml·ui/AddonPageHeader.qml·ui/AddonPageEmpty.qml·ui/AddonToastLayer.qml·ui/AddonShapesLayer.qml·ui/AddonInstallBar.qml·ui/AddonDialogs.qml.
- 앱 엔진 [0.8.2]: AddonInstallController(job·armed·preview·errorText, fetch·fetchUpdate·confirm·cancel·checkUpdate·previewRollback·rollback·remove, toast; 글은 읽을 때 지금 언어로). [0.8.3] AddonSearchController(query·results{id, repo, name, description, author, installed}·loading·loaded·empty·failed·failureReason, open·refresh·openRepository; "설치됨"은 PluginCatalog에 그 id가 있는지).
- ui/의 모델: AddonListModel(앱 설정 줄, 차례 = 왼쪽 플러그인 쪽, 역할은 RowButtons 칸 이름, on은 상태가 아니라 AddonHost::isOff(끈 목록 order.off)), ProblemModel(펼친 줄의 문제, line = problemLine).
주는 것(internal/, 순수 함수 — tests/가 include해요):
- Manifest: parseManifest·relativePathAllowed·pluginIdAllowed·pluginNameAllowed·pluginDescriptionAllowed·pluginAuthorAllowed(뒤의 넷은 PluginIndex도 씀)·missingFile·textIn·manifestDetail(plugin.json 규칙, specs/formats/plugin.md; 부분 다섯 panel·background·mapLayer·window·cell을 세고 검사 — window·cell은 0.8.3이 만들어요). Versions: parseApiVersion·apiCompatible·parseVersion·newerVersion.
- FolderScan: scanFolder·scanOne·hasNativeCode·isNativeLibrary·qmldirHasPlugin(qmldir 낱말은 UrlPolicy.h의 규칙). PluginOrder: order.json 읽기·쓰기, mergeOrder·listed·forget·moveBy·setOff(끈 목록).
- UrlPolicy: normalisedPath·urlVerdict·qmldirNamesReserved·blockedRedirect와 QQmlAbstractUrlInterceptor(막은 것은 qrc:/kgc-blocked/로, 막은 모듈의 qmldir는 qrc:/kgc-addon/blocked/qmldir로 돌려요).
- WatchStep: watchStep·probeOrder·BusyMeter(멈춤 감시의 단계 판정). Coalescer: 메시지 구독의 최신 값 묶기(열쇠마다 50 ms)와 every 구독의 초당 한도(플러그인마다 50).
- VehicleMaps: 상태 묶음 → 플러그인이 보는 맵(키는 표 그대로, 수는 double), componentsList, vehicleClassName, vehicleClassFor(종류 판정 5.2-3 하나, AddonVehicle·ModeGate가 씀). MessageJs: 푼 메시지 → JS 객체 {name, sysid, compid, time, fields}(수 배열은 진짜 JS 배열).
- ProblemLimiter·ProblemLog: 10초 창 20개 제한, problems.json(200개), 문제 복사 글. SettingsStore: 플러그인 자기 설정 settings.json(256 열쇠, 64 KiB, 깊이 32). RecordFile: 기록 파일의 판 읽기와 못 읽는 파일을 .unreadable로 비켜 두고 쓰기.
- WindowGuard(panelGuardAction), ShortcutMatch(shortcutDecision), ConsoleTap(pluginOfFile·LineLimiter)의 순수 판정.
- AddonLook: entryLook·rowLook·rowButtons·reasonText·apiText·compatibilityText·problemLine·pluginToastText·sourceText·sourceLine·previousLine·previewTexts(번역 문맥 "Addon"), sourceViewOf(기록 → 화면 출처), copySourceText(문제 복사 글의 Source: folder 또는 GitHub 출처의 영어 줄, 번역 안 함). PluginCatalog: 플러그인 기록 목록과 상태(changed·wasReset).
- Shapes: parseShapes·shapeColourOk(지도 도형 넷 검사 — 플러그인마다 200개·5000점, 반지름 100 000 m·굵기 10 px, 색은 약속한 Theme 이름·#rrggbb·#aarrggbb, 표식 그림은 폴더 안 SVG, 빈 fill·icon은 없는 것과 같음; 문제는 한 번에 첫 하나).
- CommandGate(parseCommand·commandVerdict·commandReason·commandRoute·commandKind·commandFrameBytes·commandStatus·ackMatches·sendRefusal; 고정 방언 MAV_CMD 201개, 거부 63개, 511 칸), RawGate(rawRule 14개·rawTarget·tunnelRefusal·rtcmFramesOk·RtcmAssembler·rawFrameBytes·encodeReason·ByteBudget), ModeGate(modeRefusal·modeStatus), ParamGate(paramRefusal·paramStatus).
- [0.8.2] GithubUrl: parseGithubUrl·githubNamesAllowed(붙여 넣은 주소 꼴, 주인·저장소 이름 규칙). RateLimit: rateLimitedUntil(403·429의 한도 머리글). GithubClient(순수): githubOutcome·githubFailure(TooLarge라도 400 이상이면 그 상태)·githubHosts·githubUrl·parseRelease·parseRepo·parseSha. UpdateCheck(순수): nextCheckCall·checkRef·checkResult(REST 셋까지). [0.8.3] PluginIndex(순수): parsePluginIndex(plugins.json, 어긋난 항목만 뺌)·searchIndex(낱말 모두, 모든 언어, 지금 언어의 이름 차례).
- [0.8.2] ZipRules: planZip·zipComment·zipFaultText(항목 2000·파일 16 MiB·합 64 MiB·이름·링크·네이티브 코드). ZipExtract: extractZip(miniz로 스테이징 아래에만 새 파일로 풀기, 커밋은 EOCD 주석). SourceRecord: parseSource·writeSource·sourceApplies·readInstallFacts. InstallJournal: parseJournal·writeJournal·recoveryPlan·removeTree(링크·정션을 따라가지 않고 지움).
엔진과 지휘(internal/):
- AddonEngine: 플러그인마다 QQmlEngine 하나(import 경로, URL 가로채기, https만 통과하는 네트워크 공장, 부분 만들기·지우기, WorkerScript 찾기, 멈춤·붙잡기).
- Watchdog: 감시 스레드와 두 작업(addonPulse 100 ms GUI, addonWatchdog 25 ms 감시 스레드). 사건 표시(noteDelivery)의 플러그인부터, 그다음 touch 차례로 끊어 보고, 표시가 남은 사건에서 끊을 수 없이 멈췄으면 멈춤이 끝난 뒤 그 플러그인을 멈춰요(uninterruptible).
- WindowGuard: 앱 전체 사건 거르개(플러그인을 켰을 때만). 사건마다 받는 플러그인을 감시에 알리고(G0), 플러그인 엔진의 창은 숨기고 그 플러그인을 멈추며(G1), 누름 없이 초점을 가져간 패널 창은 셸 창에 돌려주고 그동안 셸 창의 초점 잃음을 삼키고 패널 창에 온 키를 셸 창으로 보내요(G2~G3b). 모달은 곧바로 비모달로(G4), file: 처리기는 폴더만 열고 파일은 거부(G5, FileOpenRefused), qrc: 처리기는 가로채기가 막아 돌린 주소(blockedRedirect)를 플랫폼에 넘기지 않고 버리고 다른 qrc: 주소는 앞처럼 넘겨요(G5), 초점 없는 플러그인 창으로 가는 단축키는 버려요(G6).
- ShortcutMatch: Qt Quick의 단축키 판정을 감싸 플러그인 단축키는 그 패널 창에 초점이 있고 WindowShortcut일 때만(ensureShortcutMatch·dropShortcutMatch). ConsoleTap: Qt 메시지 탭. 플러그인 파일의 console.warn·error는 문제로, log·info·debug는 DEBUG PluginConsole(10초 20줄), 그 밖 Qt 메시지는 10초 50줄.
- 프로세스 값 지킴(AddonHost): 앱 이름·판·조직·표시 이름과 쓸 수 있는 스타일 힌트 여섯은 되돌리고(AppIdentityRestored), 응용 글꼴은 지워요(PluginFontRemoved).
- IconRaster: plugin.json icon SVG와 [0.8.1] 도형 표식 SVG(markerUrl, 처음 쓸 때 일꾼, 다 그리면 markerReady)를 일꾼 스레드에서 48×48 그림으로(64 KiB, 200 ms 한도), 앱 엔진의 그림 공급자 addonIcon.
- InstallJournal(InstallJournal.cpp 순수, InstallJournalSwap.cpp 교체): run(L 확인 → .trash와 journal.json begin → 이름 바꾸기와 step → 기록 → journal.json 지움; 이름 바꾸기 실패는 200 ms마다 다섯 번, 그래도 안 되면 이 세션의 recover), recover(디스크의 사실로 옛 것 또는 새 것 하나로 마침, 새 판·망가진 journal.json은 두거나 .unreadable로), clean(.staging·.download·.trash 비우기), pending.
- AddonHost: 기록 폴더 잠금(plugin-records/.lock), 시작·첫 맥박의 부분(background·mapLayer)·다시 읽기·하나 다시 읽기(새 이름은 order.json 끝에, 출처는 readInstallFacts)·패널 열기·닫기·멈춤·붙잡기·끄기·켜기·끝; order.json·▲▼·끄기·forgetOrder(AddonHostOrder.cpp); 지도 레이어 뿌리 MapShapes의 shapesChanged → shapesChanged(이름)·shapesOf(AddonHostShapes.cpp), notify → notified; installer()·[0.8.3] index(). 업데이트·되돌리기·지우기 중 상태는 그 작업이 reloadOne하거나 목록에서 뺄 때까지 남아요.
- [0.8.2] Installer(Installer.cpp 거부·업데이트 확인·시동, InstallerSteps.cpp 받기·검사·교체): Job(AddonInstall) 하나 — 곧바로 거부 표(작업 없음, 돌려준 오류), 그 뒤의 끝은 succeeded·failed. GithubClient(REST는 재시도 없이, zip·raw는 기본 재시도·크기 한도, 한도면 WARN GithubLimited), ZipExtract(일꾼 스레드 addonZipExtract), InstallJournal(교체), UpdateCheck(누를 때만, 결과는 PluginCatalog::setCheck). 시동 검사는 확인 뒤와 첫 이름 바꾸기 앞이에요(JobArmWatch 없음). [0.8.3] PluginIndex: 등록된 플러그인 목록(저장소 jayceleedev/kgc-plugins의 plugins.json, 1 MiB)을 찾기를 처음 열 때 한 번과 새로 고침 때만 받아 메모리에만 쥐어요. 실패해도 앞의 목록은 남아요.
- MessageHub: 플러그인의 구독(플러그인마다 64개), 원하는 id만 한 번 풀기, 플러그인마다 Coalescer, 전달 작업 addonDelivery(50 ms GUI), 10초마다 버린 메시지 문제; 플러그인이 멈추면 forget.
- PluginCommands: 플러그인·기체마다 CommandQueue(1200 ms·재시도 1·8개), 자동조종기로 가는 511·512는 기체의 큐(모두 합쳐 하나), ACK 거르기, 앱 실행이 시작되면 큐를 멈춤(cancelled/app action), 바이트 몫(2048·3072 B/s), 원시 메시지·RTCM 조각, 바꾼 스트림을 멈출 때 되돌림(앱 끝은 sendNow).
- ModeGate: 모드 바꾸기를 StepRunner의 양보 실행으로, 앱 실행이 끝난 뒤 30초와 사용자의 RTL·착륙 모드 동안 막음. ParamGate: 읽기·값 바뀜 알림·writeSingle.
기여: 좌 메뉴 둘째 쪽 "플러그인"(RuntimePanelRegistry.setPage, 머리줄·빈 쪽), 목록의 플러그인마다 항목 "addon:<폴더 이름>"(--no-plugins면 없음), 가운데 패널 창의 PanelProvider(AddonPanels), 플러그인 엔진마다 ThemeSwitcher.attachEngine, 지도 레이어 addonShapes(28, 미션 27 위·기체 30 아래)·addonToast(85),
  앱 설정 범주 "플러그인"(AddonSettingsSection, appSettings가 import; 머리줄의 찾기는 Navigator로 "appSettings", "addons//find", 자세히는 "addons/<폴더 이름>").
의존: app/errors, ui, vehicle/registry, vehicle/safety, Qt Qml·Quick(공개); app/log, app/paths, app/scheduler, app/i18n, app/job, app/net, app/util, app/constants, app/crc, comm/mavlink, vehicle/command, vehicle/outbound, vehicle/states, vehicle/firmware, params, Qt Svg·Positioning(비공개), miniz_read(miniz 3.1.2, zip 읽기, 비공개), QML QtLocation(레이어 둘).
안 하는 것: C++(네이티브) 코드가 든 플러그인은 불러오지 않아요(.so·.dll·.dylib·.qmlc·.jsc·.mjsc, qmldir의 plugin 줄). 플러그인 마켓·목록 서버·등록 목록의 디스크 저장·자동 업데이트, http(암호화 없음)·소켓·프로그램 실행·자기 폴더와 자기 설정 밖의 파일 API, WorkerScript, 플러그인끼리의 통신, 같은 플러그인 둘 동시 실행, Notify(벨·음성)와 플러그인 알림의 기록은 하지 않아요(기능 스펙 §3).
  플러그인 번역 파일(.qm), 플러그인이 띄우는 창·팝업 창(늘 거부)과 앱 팝업의 Popup.Window, 앱이 여는 플러그인 창(plugin.json에 선언)과 세컨드 패널 칸(0.8.3에서, 결정 15),
  플러그인을 따로 프로세스로 돌리기, 앱이 초점을 가진 동안의 플러그인 단축키, 플러그인의 시동·시동 끄기·이륙·착륙·RTL·일시정지·비상 정지·길게 누르기 동작, 미션 편집·전송, 3초보다 짧은 되풀이 멈춤 잡기, Wayland 네이티브(AppImage는 xcb), 끈 플러그인의 문제 기록 따로 보이기, 좌 목록의 개수 표시(결정 7)도 하지 않아요.
  플러그인 라이선스 글은 이 모듈이 아니라 docs/plugins/licence.md와 저장소 뿌리의 PLUGIN-EXCEPTION.md에 있어요. 플러그인 항목은 앱 장면에 들어가지 않아요: 패널은 C++ QQuickWindow(셸의 WindowContainer가 붙임)에 그려요.
기록 파일: plugin-records/.lock(실행 하나만 기록을 씀), plugin-records/order.json(순서·끈 목록), plugin-records/<이름>/problems.json, plugin-records/<이름>/settings.json, [0.8.2] plugin-records/<이름>/source.json·previous.json·previous/, plugin-records/journal.json(교체 중만)·.staging/·.download/·.trash/. 판(version)이 1이 아니면 못 읽는 것으로 보고, 더 큰 판은 덮어쓰지 않아요.
로그: 범주 kgc.addon, 사건 AddonEvent(internal/Events.h), 글은 영어예요. 플러그인 문제 글과 reason 글도 영어 그대로이고 번역하지 않아요.
흐름(시작):
1. AddonService 생성 — AddonHost가 기록 폴더 잠금을 잡고, 플러그인을 켰으면 ConsoleTap(탭)·WindowGuard(설치)·Watchdog(스레드와 두 작업)·프로세스 값 지킴을 차례로 둬요.
2. registerUi — AddonUiLink(항목·공급자·테마·번역), 그림 공급자 addonIcon, 둘째 쪽, 공급자, AddonController·AddonInstallController·AddonSearchController를 둬요.
3. AddonService::start — [0.8.2] 끊긴 교체 되살리기(Installer::recoverAtStart: recover, NotDone이 아니면 clean), 폴더 읽기, 아이콘 그림, order.json 합치기, 문제·자기 설정 읽기, 목록 reset → 둘째 쪽 항목이에요. QML은 아직 돌지 않아요.
4. 첫 addonPulse — Watchdog::started → AddonHost::startParts가 background나 mapLayer가 있는 플러그인마다 엔진(Addon·Theme 먼저, 단축키 판정 감싸기 E9)과 부분을 만들어요. 감시가 백그라운드를 끊은 플러그인은 레이어·시작 줄 없이 건너뛰고(멈춤은 큐의 blamed) 다음 플러그인으로 가요.
흐름(패널 열기):
1. 셸이 항목을 누름 → RuntimePanelRegistry::window("addon:<이름>") → AddonPanels::panelWindow.
2. AddonHost::openPanel — 엔진이 없으면 만들고, 숨긴 QQuickWindow를 WindowGuard에 알린 뒤(notePanelWindow) 틀(Control, 플러그인 Theme)과 패널 뿌리를 만들어 돌려줘요.
3. 닫기 — 셸이 플러그인 창과 컨테이너를 숨기고 window = null로 둔 뒤 release → AddonHost::closePanel이 뿌리·틀 → 창(forgetPanelWindow) → (패널만 있으면) 엔진 차례로 지워요.
흐름(다시 읽기):
1. AddonController::reload → AddonHost::reload — 모든 플러그인을 stop(Reload)으로 멈춰요(열린 패널은 셸이 먼저 떼어 냄). 멈출 때마다 지우며 돈 QML이 큐에 넣은 console·요청·가로채기 보고를 엔진 객체를 지우기 전에 받아 앞 불러오기의 문제로 남겨요.
2. 문제·자기 설정을 파일에 쓰고, 멈춤 표시를 지우고, 일꾼이 끝난 붙잡은 엔진을 지워요.
3. 폴더를 다시 읽으며 플러그인마다 "오류"를 0부터 세고(문제 기록은 남음) 목록 reset → AddonUiLink가 addon: 항목을 모두 빼고 다시 넣어요(열린 패널은 셸이 닫음).
4. startParts — 새 엔진으로 다시 시작해요.
흐름(앱 설정 → 플러그인):
1. ▲▼ → AddonController.moveUp·moveDown → AddonHost::move — order.json을 쓰고 목록 기록을 새 차례로 놓아요(AddonUiLink가 등록부 setOrder), 그다음 AddonListModel::moved. 끄기·켜기 → setOn → AddonHost::setOff — 끈 목록을 쓰고 stop(Off) 또는 reloadOne.
2. 자세히 → AddonController.expandedId — ProblemModel이 그 플러그인의 문제를, details가 설명·폴더·이유·호환성을 내요.
3. 문제 복사 → ProblemLog::copyText → 클립보드와 토스트. 문제 지우기 → ProblemLog::clear.
4. 사용자가 누른 ▲▼·끄기/켜기·문제 지우기의 기록 쓰기가 실패하면 toast(errorText(RecordFailed)) — 앱 설정 토스트예요.
흐름(메시지 받기):
1. MessageSubscription::componentComplete(또는 속성 바뀜) → messageIdOf(이름) → MessageHub::subscribe(모르는 이름·65번째는 문제 runtime).
2. 기체의 messageReceived·componentMessageReceived → 원하는 id면 decodeMessage 한 번 → every는 admitEvery, 최신 값은 offer·due·take.
3. 전달은 이벤트 고리로(구독 객체 문맥) → messageValue → received(message); 빠른 흐름은 addonDelivery 틱에서 나가요.
흐름(보내기):
1. AddonVehicle.sendCommand → PluginCommands::send — parseCommand, sendRefusal(판정·컴포넌트·시동·움직임·기다림·스트림 수), 바이트 몫 → 기체의 큐(511·512) 또는 플러그인 큐 → ACK(messageReceived·componentMessageReceived, ackMatches) → commandStatus → done. sendRaw는 같은 몫으로 VehicleSender::send(255/190).
2. setMode → ModeGate::setMode — modeRefusal → StepRunner::start(…, yielding); 앱의 실행이 밀면 cancelled/app action(앱의 start가 끝난 뒤 이벤트 고리에서 받음, 큐가 비었으면 앱의 첫 송신 뒤). writeParam → ParamGate::write → writeSingle.
3. 플러그인이 멈추면 AddonHost::stop의 4에서 PluginCommands::stop(큐 멈춤·스트림 되돌림), engineDestroying에서 Addon::close(늦은 done·앱 신호 끊음). 기체가 사라지면 PluginCommands·ModeGate·ParamGate::forget이 남은 보내기를 failed/vehicle gone으로 끝낸 뒤 AddonVehicle이 지워져요.
흐름(알림·도형): 1. Addon.notify — 글 고치기(Cc·Cf·Zl·Zp → 빈칸)·수준·2초 한도 → AddonHost::notify → notified → AddonController가 pluginToast와 로그 Plugin notification → AddonToastLayer(6초). 2. MapShapes.shapesChanged(만든 직후·지운 직후에도) → AddonHost::shapesChanged → AddonController가 100 ms 뒤 바뀐 플러그인만 parseShapes(문제 하나) → 네 목록 → AddonShapesLayer.
흐름(끝):
1. AddonService 소멸 → AddonHost::shutdown — 탭 떼기 → 남은 요약(flush) → 프로세스 값 지킴 풀기 → WindowGuard::uninstall(거르개·초점) → dropShortcutMatch.
2. 모든 플러그인을 멈추고(exit), 붙잡은 엔진을 놓은 뒤 WindowGuard를 지워 file·qrc 처리기를 떼요(소멸자). 그래서 멈추며 돈 onDestruction의 Qt.openUrlExternally도 처리기를 지나요(막은 주소는 버리고, 플러그인 폴더 안 파일은 열지 않아요). 3. 문제·자기 설정을 쓰고, Watchdog을 지워요. AddonHost와 함께 지워지는 PluginCommands가 기체의 큐에 남은 스트림 되돌림(앞서 멈춘 플러그인의 것)을 sendNow로 보내요.
흐름([0.8.2] 설치):
1. AddonInstallController.fetch·fetchUpdate → Installer::fetch(주소)·fetchUpdate(id) — 곧바로 거부(--no-plugins·작업 중·교체 기록 없음·남은 journal.json을 recover해도 남음·다른 볼륨·시동·주소·출처) 뒤 Job "릴리스 정보 받는 중".
2. GithubClient::fetchLatest(없으면 repository로 기본 가지) → download(.download/<uuid>.zip, 32 MiB) → ZipExtract(.staging/<uuid>) → plugin.json·네이티브·파일·같은 id → InstallPreview(previewChanged).
3. confirm — 시동 검사, "설치 중", 업데이트면 stop(Update)·"업데이트 중", 새 설치면 남은 previous·forgetOrder, 첫 이름 바꾸기 앞 시동 검사 → InstallJournal::run → reloadOne·succeeded.
4. rollback·remove — 시동 → stop(Update·Removal) → (지우기: 문제·설정 flush·forget) → 시동 → run → 성공이면 reloadOne(되돌리기) 또는 forgetOrder·PluginCatalog::remove; 실패면 reloadOne. 화면은 성공이면 토스트, 실패면 설치·업데이트는 전환 아래 오류 글(AddonInstallStatus), 되돌리기·지우기는 토스트 하나예요.
흐름([0.8.3] 플러그인 찾기):
1. showFind → AddonSearchController.open, 새로 고침·다시 시도 → refresh → PluginIndex → GithubClient::pluginIndex → parsePluginIndex → changed(INFO Plugin list loaded, 실패는 WARN Plugin list failed) → results. 2. AddonFindView의 검색 글 → query → searchIndex(네트워크 없이). 3. AddonSearchRow의 설치 → AddonInstallController.fetch("주인/저장소"). 작업 상태는 두 화면에서 보이고, 목록이 바뀌면(catalogChanged·wasReset) 그 줄의 installed도 바뀌어요.
이름 붙인 예외: internal/ShortcutMatch.cpp(Qt Quick이 내보내는 비공개 함수 둘을 손으로 선언, 검사 qt_private). Qt를 올릴 때마다 그 함수와 판정 자리를 다시 봐요.

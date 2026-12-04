# addon (기능 순위 3)
역할: 사용자가 데이터 폴더의 plugins/에 넣은 QML 플러그인을 읽고, 판정하고, 그 기록(순서·끄기·문제·자기 설정)을 맡아요.
수명: 전역. 지금은 순수 부분과 기록만 있고, 앱(src/main)은 아직 이 모듈을 링크하지 않아요. 엔진·창 지킴·감시·화면은 다음 단계(S4~S6)에 같은 모듈에 더해요.
받는 것: Paths::plugins·pluginRecords가 정한 폴더 경로(부르는 쪽이 넘겨요), Timeout(app/scheduler), writeWhole(app/util), 로그(app/log).
주는 것(api/): AddonError(1~11)·make·errorText(error, detail), ModuleId 116.
주는 것(internal/, 순수 함수 — tests/가 include해요):
- Manifest: parseManifest·relativePathAllowed·missingFile·textIn·manifestDetail(plugin.json 규칙, specs/formats/plugin.md).
- Versions: parseApiVersion·apiCompatible·parseVersion·newerVersion.
- FolderScan: scanFolder·scanOne·hasNativeCode·isNativeLibrary·qmldirHasPlugin(qmldir 낱말은 UrlPolicy.h의 규칙).
- PluginOrder: order.json 읽기·쓰기, mergeOrder·listed·forget·moveBy·setOff(끈 목록).
- UrlPolicy: normalisedPath·urlVerdict·qmldirNamesReserved와 QQmlAbstractUrlInterceptor(막은 것은 qrc:/kgc-blocked/로, 막은 모듈의 qmldir는 qrc:/kgc-addon/blocked/qmldir로 돌려요).
- WatchStep: watchStep·probeOrder·BusyMeter(멈춤 감시의 단계 판정).
- Coalescer: 상태 묶음 알림 모으기와 every 구독의 초당 한도.
- ProblemLimiter·ProblemLog: 10초 창 20개 제한, problems.json(200개), 문제 복사 글.
- SettingsStore: 플러그인 자기 설정 settings.json(256 열쇠, 64 KiB, 깊이 32).
- RecordFile: 기록 파일의 판 읽기와 못 읽는 파일을 .unreadable로 비켜 두고 쓰기.
- WindowGuard(panelGuardAction), ShortcutMatch(shortcutDecision), ConsoleTap(pluginOfFile·LineLimiter)의 순수 판정.
- AddonLook: entryLook·rowLook·rowButtons·reasonText·apiText·compatibilityText·problemLine(번역 문맥 "Addon").
- PluginCatalog: 플러그인 기록 목록과 상태(changed·wasReset).
기여: 아직 없어요(둘째 쪽 항목·PanelProvider·앱 설정 범주는 S4·S6에 와요).
의존: app/errors, ui, vehicle/registry, vehicle/safety, Qt Qml·Quick(공개); app/log, app/paths, app/scheduler, app/i18n, app/job, app/net, app/util, app/constants, comm/mavlink, vehicle/command, vehicle/outbound, vehicle/states, vehicle/firmware, params, Qt Svg(비공개).
안 하는 것: C++(네이티브) 코드가 든 플러그인은 불러오지 않아요(.so·.dll·.dylib·.qmlc·.jsc·.mjsc, qmldir의 plugin 줄). 플러그인 마켓·자동 업데이트, http(암호화 없음)·소켓·프로그램 실행·자기 폴더와 자기 설정 밖의 파일 API, WorkerScript, 플러그인끼리의 통신, 같은 플러그인 둘 동시 실행, Notify(벨·음성)는 하지 않아요(기능 스펙 §3).
기록 파일: plugin-records/order.json(순서·끈 목록), plugin-records/<이름>/problems.json, plugin-records/<이름>/settings.json. 판(version)이 1이 아니면 못 읽는 것으로 보고, 더 큰 판은 덮어쓰지 않아요.
로그: 범주 kgc.addon, 사건 AddonEvent(internal/Events.h), 글은 영어예요. 플러그인 문제 글과 reason 글도 영어 그대로이고 번역하지 않아요.

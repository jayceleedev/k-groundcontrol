# app/log (바탕 0층)
역할: 앱 로그를 기록하고 회전하며 최근 기록을 화면에 전달해요.
수명: 전역.
받는 것: 조립이 넘기는 로그 폴더·최소 수준·회전 크기·보관 개수, 수준 매크로의 LogEvent와 사건 이름·메시지, Qt 메시지, attachFeed의 통로와 경고 출처 접두 목록.
주는 것: LogEvent, LogLevel, parseLogLevel·logLevelName(한 표의 양방향 변환), LogSink::install·attachFeed, LogSink::setQtMessageTap(QtMessageTap 탭 하나, 참이면 kgc.qt로 쓰지 않음; 처리기 안에서 파일에 쓰기 전에 그 메시지를 낸 스레드에서 잠금 밖으로 불러요), LogRecord, LogFeed(publish·recent·capacity·recordAdded), KGC_LOG 수준 매크로 넷. 기록 구현은 detail과 비공개 멤버에 둬요. LogFeed는 publish의 잠금 안에서 순번·보관·큐 등록을 함께 하고, LogSink는 파일 잠금 밖에서 넘기며, 화면이 받는 중이거나 넘겨받은 경고 출처 경로에서 생긴 Qt 경고는 파일에만 남겨요(되돌이 막기).
값 넣기: KGC_LOG의 값은 하나씩 QString::arg가 쓰던 글로 바꾼 뒤 메시지에 한 번에 넣어요(detail::formatMessage). 그래서 값 안의 %n은 쓴 그대로 남아요.
기여: 없음.
의존: app/errors, Qt Core.
안 하는 것: 비밀값 마스킹은 비밀값을 도입하는 버전에서 맡아요. 부팅 파일은 app/boot가 읽어요.

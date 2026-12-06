# app/boot (바탕 0층)
역할: 명령줄과 부팅 설정을 읽어요.
수명: 전역.
받는 것: 프로그램 이름을 포함한 명령줄 인자(시험용 --tile-host·--tile-ca·--github-host, 플러그인을 불러오지 않는 --no-plugins 포함), AppConfigLocation의 kgc.ini 안 log·paths 항목.
주는 것: 반복해서 지정할 수 있는 가상 시리얼 시험용 --extra-serial 경로 목록, 시험용 타일 서버 tileHost(parseTileHost로 https://호스트[:포트]만 받아 끝 "/" 없이 다듬음)와 시험 서버 전부(타일·GitHub 대체)의 인증서 PEM 파일 tileCa(--tile-ca), GitHub 대신 쓰는 시험 서버 githubHost(--github-host, parseTileHost로 다듬음), BootOptions::parse 값 묶음(logLevel은 app/log의 LogLevel), 인증서를 읽지 못했을 때 터미널에 알리고 끝내는 exitBadCertificate, --no-plugins의 noPlugins. BootOptions는 QML_XHR_ALLOW_FILE_READ·QML_XHR_ALLOW_FILE_WRITE를 지워요(플러그인 XHR이 파일을 못 읽고 못 쓰게). QML_DISK_CACHE를 aot로 두고 QML_FORCE_DISK_CACHE를 지워요(플러그인 폴더에 둔 번역된 코드 <소스>c가 소스 대신 돌지 않게). 잘못된 명령줄 수준과 꼴이 틀린 --tile-host·--github-host는 종료하고 파일 수준 오타는 Info로 되돌려요.
기여: 없음.
의존: app/errors, app/log(LogLevel, parseLogLevel), Qt Core.
안 하는 것: 다른 명령줄 옵션을 받거나 로그를 찍지 않아요. tileHost·tileCa·githubHost·noPlugins는 kgc.ini에서 읽지 않고, 인증서를 읽는 일은 app/net의 trustCertificateFile이 맡아요. 운영 설정은 app/settings가 맡아요.

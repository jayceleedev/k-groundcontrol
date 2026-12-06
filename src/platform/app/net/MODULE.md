# app/net (바탕 0층)
역할: HTTPS 요청과 내려받기, gzip 풀기를 한 곳에서 맡아요.
수명: 전역 Http 하나(Composition이 만들어요). 요청마다 HttpRequest 하나.
받는 것: 주소, 저장 경로, HttpOptions.
주는 것: Http, HttpRequest(status·responseHeader — 마지막 응답의 상태와 머리글, 이름 대소문자 무시), HttpOptions(maxBytes — 넘으면 TooLarge, .part 지움), redirectAllowed, retryAllowed(4xx는 다시 보내지 않음, 모든 호출에서 retries보다 먼저), gunzip, failureOf(마지막 실패의 오류: 상태 400 이상은 HttpStatus, 그 밖은 TimedOut·NetworkFailed), trustCertificateFile(--tile-ca 시험용 인증서; 시험용 인증서는 그 실행의 모든 HTTPS 요청에 적용, 시스템 루트 인증서도 계속 믿음), HttpError(BadCertificate·HttpStatus·TooLarge 포함, TooLarge의 글은 받기 실패), errorText, QmlNetwork(qmlRequestAllowed, createQmlNetworkFactory — 플러그인 엔진의 네트워크 공장: HTTPS만 내보내고, 플러그인 id를 User-Agent에 적고, 막은 요청은 denied://refused로 바꾸며, 요청마다 관찰자에 알리고, closed로 닫으면 관찰자 없이 모두 막아요; 플러그인 요청의 로그는 관찰자를 받는 쪽이 남겨요). onlineChanged는 성공과 HttpStatus·TooLarge를 온라인으로 보고 Aborted는 무시해요. 마지막 실패마다 "Request failed: <host>, HTTP <status>|TimedOut|TooLarge|NetworkFailed"를 경고로 남겨요.
기여: 없음.
의존: app/errors, app/log, Qt Network, Qt Qml(플러그인 네트워크 공장의 형만), zlib(gunzip 안에서만).
안 하는 것: 다운로드 캐시와 해시 기록은 뒤 버전이에요(0.2.0 §10-5). 응답 해석은 부르는 모듈이 맡아요.

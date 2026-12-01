# app/units (바탕 0층)
역할: 거리·길이·좌표를 화면 글로 만드는 표시 단위 함수를 한 곳에 둬요.
수명: 없음(순수 함수).
받는 것: 거리·길이(m), 위도·경도(도).
주는 것: Units.h의 distanceText("259 m"·"1.2 km", NaN은 "—")·lengthNumber(소수 한 자리, 끝 ".0" 뺌)·positionText(소수 여섯 자리 둘), ModuleId 23.
기여: 없음.
의존: app/errors, Qt Core.
안 하는 것: 단위 설정(미터·피트 고르기)은 그 버전에서 더해요. 거리를 재는 일은 app/geo가 맡아요.
순수 함수(tests/): distanceText·lengthNumber·positionText.

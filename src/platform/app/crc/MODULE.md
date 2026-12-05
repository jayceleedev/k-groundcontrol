# app/crc (바탕 0층)
역할: 프로토콜이 쓰는 CRC 계산을 한 곳에 모아요.
수명: 없음(헤더만 있는 순수 함수).
받는 것: 계산할 바이트와 이어 계산할 상태.
주는 것: crc32Bootloader, 그 다항식과 초기값(Constants.h). 이전 반환값을 넘겨 이어 계산하며 마지막 XOR은 하지 않아요. crc24q(RTCM3의 CRC-24Q)와 kRtcmCrcPolynomial·kRtcmCrcMask.
기여: 없음.
의존: app/errors.
안 하는 것: 바이트를 읽거나 비교하지 않아요. 비교와 판정은 부르는 모듈이 맡아요.

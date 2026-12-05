# comm/mavlink (바탕 1층)
역할: 방언과 링크별 파싱 상태를 한 곳에 모아요.
수명: 전역 링크 관리 수명 안의 링크별 파서.
받는 것: 각 링크 워커의 수신 바이트.
주는 것: 방언과 메시지 메타타입의 입구 Mavlink.h, 완성 프레임만 내놓는 MavlinkParser::parse, dropV1NonHeartbeat, MessageCodec(고정 방언의 메시지 정보 messageInfo — 번호·이름으로 찾음, 받은 메시지의 모든 필드를 이름 → 값으로 푸는 decodeMessage, 필드 이름 → 값을 페이로드로 싸는 encodePayload(EncodeFault·EncodeFailure·Payload; 사전 순 첫 실패), 있는 대상 칸만 채우는 setTargets, 생성 함수와 같은 프레임으로 마무리하는 finalizeMessage).
메시지 정보 표: MAVLINK_USE_MESSAGE_INFO는 internal/MessageInfo.cpp 한 곳에서만 켜요(정보 함수가 바깥 연결이라 둘째 번역 단위는 링크가 깨져요). 표는 처음 부를 때 한 번 만들어요.
기여: 없음.
의존: app/errors, Qt Core.
수신 복구: 손상 프레임의 끝에서 읽은 다음 시작 표식을 버리지 않고 새 프레임으로 이어가요.
안 하는 것: 화면 표시와 사용자 명령은 기능 모듈이 맡아요.

# [0.8.0 1.7] specs/features/0.8.0-addon-code.md
import re
from checks._cpp import sources, clean, line

LIST = 'src/platform/vehicle/states/internal/AppMessages.cpp'
SKIPPED = ('src/platform/comm/mavlink/', 'src/features/addon/')
# 앱이 요청한 일의 프로토콜 답이라 스트림 간격과 상관없는 메시지예요. PARAM_VALUE는 목록에 있으므로 여기 두지 않아요.
ANSWERS = {'MISSION_REQUEST', 'MISSION_REQUEST_INT', 'MISSION_ITEM_INT', 'MISSION_COUNT', 'MISSION_ACK', 'COMMAND_ACK'}
NAME = re.compile(r'\bMAVLINK_MSG_ID_(\w+)')


def message(identifier):
    """길이·CRC 꼬리를 떼어 메시지 이름만 남겨요.

    입력: MAVLINK_MSG_ID_ 뒤의 낱말.
    출력: 끝의 _MIN_LEN·_LEN·_CRC를 뗀 이름.
    실패: 없음.
    """
    return re.sub(r'_(?:MIN_LEN|LEN|CRC)$', '', identifier)


def check(ctx):
    """앱이 읽는 스트림 메시지가 appReadMessageIds()에 빠짐없이 있는지 확인해요(플러그인이 그 간격을 못 바꾸게).

    입력: 검사 문맥.
    출력: 목록에도 프로토콜 답에도 없는 MAVLINK_MSG_ID_ 이름의 위치.
    실패: AppMessages.cpp가 없으면(0.8.1 앞) 보지 않아요.
    """
    if LIST not in ctx['files']:
        return
    listed = {message(match[1]) for match in NAME.finditer(clean(ctx['files'][LIST]))}
    for path, text in sources(ctx):
        if path == LIST or path.startswith(SKIPPED):
            continue
        for match in NAME.finditer(text):
            name = message(match[1])
            if name not in listed and name not in ANSWERS:
                yield path, line(text, match.start()), f'앱이 읽는 스트림 {name}이 appReadMessageIds()에 없음'

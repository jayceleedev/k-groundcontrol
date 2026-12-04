# [0.8.0 T27] specs/features/0.8.0-addon.md
# [0.8.0 1.7] specs/features/0.8.0-addon-code.md
"""앱의 형 있는 QML 싱글턴과 만들 수 있는 C++ QML 형이 플러그인 엔진에 새지 않게 확인해요."""
import re
from checks._cpp import sources, clean, line

CLASS = re.compile(r'\b(?:class|struct)\s+(?:\w+\s+)*?(\w+)\s*(?:final\s*)?(?::[^;{}]*)?\{')
CREATABLE_TYPE = 'MissionOverlay'
SURFACE = 'src/features/addon/ui/surface/'
DRAG = re.compile(r'\bDrag\.Automatic\b|\bstartDrag\s*\(')


def class_bodies(code):
    """클래스·구조체마다 이름과 본문 범위를 찾아요(enum class는 빼요).

    입력: 주석과 문자열을 가린 코드.
    출력: (이름, 시작, 본문 끝) 목록.
    실패: 닫히지 않은 본문은 파일 끝까지로 봐요.
    """
    found = []
    for match in CLASS.finditer(code):
        if re.search(r'\benum\s*$', code[:match.start()]):
            continue
        end, depth = match.end(), 1
        while end < len(code) and depth:
            depth += (code[end] == '{') - (code[end] == '}')
            end += 1
        found.append((match[1], match.start(), end))
    return found


def own_body(bodies, position):
    """그 자리를 직접 품은(가장 안쪽) 클래스를 골라요.

    입력: class_bodies의 목록과 문자 위치.
    출력: (이름, 시작, 끝) 또는 None.
    실패: 없음.
    """
    inside = [body for body in bodies if body[1] <= position < body[2]]
    return min(inside, key=lambda body: body[2] - body[1]) if inside else None


def brace_block(code, start):
    """start 뒤 첫 '{'부터 짝이 맞는 '}'까지를 돌려줘요.

    입력: 코드와 찾기 시작할 위치.
    출력: 본문 글(없으면 빈 글).
    실패: 없음.
    """
    opening = code.find('{', start)
    if opening < 0:
        return ''
    end, depth = opening + 1, 1
    while end < len(code) and depth:
        depth += (code[end] == '{') - (code[end] == '}')
        end += 1
    return code[opening:end]


def create_body(name, body, codes):
    """그 싱글턴의 create(QQmlEngine…) 본문을 클래스 안 정의나 .h·.cpp의 바깥 정의에서 찾아요.

    입력: 클래스 이름, 클래스 본문, 경로 → 가린 코드 사전.
    출력: 본문 글, 정의가 없으면 None.
    실패: 없음.
    """
    inline = re.search(r'\bcreate\s*\(\s*QQmlEngine[^)]*\)\s*\{', body)
    if inline:
        return brace_block(body, inline.end() - 1)
    pattern = re.compile(r'\b' + name + r'\s*::\s*create\s*\(\s*QQmlEngine[^)]*\)\s*\{')
    for code in codes.values():
        match = pattern.search(code)
        if match:
            return brace_block(code, match.end() - 1)
    return None


def default_constructible(name, body):
    """인자 없이 부를 수 있는 생성자가 있는지 봐요(선언한 생성자가 없으면 암묵 기본 생성자가 있어요).

    입력: 클래스 이름과 본문.
    출력: 참이면 Qt가 create()를 무시하고 그 생성자로 만들 수 있어요.
    실패: 없음.
    """
    declared = False
    for match in re.finditer(r'(?<![~\w:])' + name + r'\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)(\s*=\s*delete)?', body):
        declared = True
        if match[2]:
            continue
        params = [part.strip() for part in re.split(r',(?![^<]*>)', match[1]) if part.strip()]
        if not params or params == ['void'] or all('=' in part for part in params):
            return True
    return not declared


def singleton_findings(path, name, body, codes):
    """형 있는 싱글턴 하나의 규칙을 봐요.

    입력: 경로, 클래스 이름, 본문, 경로 → 가린 코드 사전.
    출력: 위반 글 목록.
    실패: 없음.
    """
    if path.startswith('src/platform/ui/'):
        # MEMBER와 RESET도 QML에서 그 속성을 쓰거나 되돌릴 수 있게 해요.
        if re.search(r'\b(?:WRITE|MEMBER|RESET|Q_INVOKABLE|slots|Q_SLOTS|Q_SLOT)\b', body):
            return ['platform/ui 싱글턴은 읽기 전용(WRITE·MEMBER·RESET·Q_INVOKABLE·slots 금지): ' + name]
        return []
    found = []
    if not re.search(r'\bstatic\s+' + name + r'\s*\*\s*create\s*\(\s*QQmlEngine\s*\*', body):
        found.append('형 있는 싱글턴의 create(QQmlEngine*) 선언 없음: ' + name)
    created = create_body(name, body, codes)
    guarded = created is not None and re.search(r'\b(?:appEngineOnly|isAppEngine)\s*\(', created)
    # 선언이 없으면 위의 글 하나로 충분해요. 선언은 있는데 정의가 없거나 지킴이 없으면 알려요.
    if not guarded and (created is not None or not found):
        found.append('형 있는 싱글턴의 create()가 앱 엔진 지킴(appEngineOnly) 없음: ' + name)
    if default_constructible(name, body):
        found.append('형 있는 싱글턴에 인자 없이 부를 수 있는 생성자 금지: ' + name)
    return found


def check(ctx):
    """형 있는 싱글턴의 create() 지킴, 만들 수 있는 기능 QML 형, 앱 QML의 시스템 끌기를 확인해요.

    입력: 검사 문맥.
    출력: 위반 위치.
    실패: 없음.
    """
    codes = {path: clean(text, True) for path, text in ctx['files'].items()
             if path.startswith('src/') and path.endswith(('.h', '.cpp'))}
    for path, code in codes.items():
        if not path.endswith('.h'):
            continue
        bodies = class_bodies(code)
        for name, start, end in bodies:
            body = code[start:end]
            macros = [m for m in re.finditer(r'\bQML_(?:SINGLETON|ELEMENT|NAMED_ELEMENT|UNCREATABLE|ANONYMOUS)\b', body)
                      if own_body(bodies, start + m.start())[0:2] == (name, start)]
            kinds = {m[0] for m in macros}
            if 'QML_SINGLETON' in kinds:
                for message in singleton_findings(path, name, body, codes):
                    yield path, line(code, start), message
            elif kinds & {'QML_ELEMENT', 'QML_NAMED_ELEMENT'} and not kinds & {'QML_UNCREATABLE', 'QML_ANONYMOUS'} \
                    and path.startswith('src/features/') and name != CREATABLE_TYPE and not path.startswith(SURFACE):
                yield path, line(code, start), '만들 수 있는 C++ QML 형은 MissionOverlay와 addon/ui/surface만: ' + name
    for path, code in sources(ctx, qml=True):
        if not path.endswith('.qml'):
            continue
        for match in DRAG.finditer(code):
            yield path, line(code, match.start()), '앱 QML의 시스템 끌기 금지(Drag.Automatic·startDrag)'

// [0.7.0 6.2] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/errors/ErrorCode.h>
#include <QString>
namespace kgc::mission {
/** 미션·명령 오류의 이유 글을 만들어요(번역 문맥 "Mission", 부를 때마다 지금 언어로).
 * 입력: 오류 코드 error와 그 오류가 가리키는 줄 번호 row(1부터, 0 = 모름)예요.
 * 출력: vehicle/command의 코드는 그 모듈의 errorText이고, 미션 코드는 기능 스펙 §7.2의 글에 row를 넣은 것이에요.
 *       row가 0이면 패턴·지원 안 함·항목 거부는 번호 없는 글, 위치 없음·점프 대상·파일 항목은 번호 자리에 "?"예요.
 * 실패: 다른 모듈의 코드와 모르는 번호는 빈 글이에요.
 */
QString failureText(kgc::app::errors::ErrorCode error, int row);
/** 로그에 쓰는 오류 이름을 만들어요.
 * 입력: 오류 코드 error예요.
 * 출력: MissionError·StepError의 열거 이름 그대로의 영어("NoAnswer", "Denied")예요.
 * 실패: 다른 모듈의 코드와 모르는 번호는 빈 글이에요.
 */
QString missionErrorName(kgc::app::errors::ErrorCode error);
}

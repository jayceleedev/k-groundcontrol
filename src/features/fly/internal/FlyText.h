// [0.7.0 2.5] specs/features/0.7.0-mission-code.md
// [0.6.0 5.11.3 T9] specs/features/0.6.0-fly.md
#pragma once
#include <kgc/fly/Errors.h>
#include <kgc/fly/FlyTypes.h>
#include <QString>
namespace kgc::fly {
/** 로그에 쓰는 동작 이름을 만들어요.
 * 입력: 동작 종류 kind예요.
 * 출력: 열거 이름 그대로의 영어("GoTo")예요.
 * 실패: 없어요.
 */
QString actionName(FlyActionKind kind);
/** 로그에 쓰는 오류 이름을 만들어요.
 * 입력: 비행 오류 error예요.
 * 출력: 열거 이름 그대로의 영어("ModeNotChanged")예요.
 * 실패: 없어요.
 */
QString flyErrorName(FlyError error);
/** 실패 토스트의 앞 글(무엇을 못 했는지)을 만들어요(번역 문맥 "Fly").
 * 입력: 동작 종류 kind예요.
 * 출력: 지금 언어의 글이에요("그곳으로 가지 못했어요").
 * 실패: 없어요.
 */
QString actionFailureText(FlyActionKind kind);
}

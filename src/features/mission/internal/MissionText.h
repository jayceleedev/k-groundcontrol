// [0.7.0 6.6-4 6.6-8 T13] specs/features/0.7.0-mission.md
// [0.7.0 6.2 T13] specs/features/0.7.0-mission-code.md
// [0.7.0 6.2] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/errors/ErrorCode.h>
#include <kgc/mission/MissionStates.h>
#include <kgc/mission/MissionTypes.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <QList>
#include <QString>
#include <cstdint>
namespace kgc::mission {
/** 명령 번호의 이름을 만들어요(번역 문맥 "Mission", 부를 때마다 지금 언어로).
 * 입력: MAV_CMD 번호 command예요.
 * 출력: 22 "이륙", 84 "VTOL 이륙", 16 "웨이포인트", 20 "RTL", 21 "착륙", 85 "VTOL 착륙 지점", 그 밖은 "명령 %1"이에요.
 *       가운데에 있는 20·21·85와 프레임 0의 16도 이 이름이에요.
 * 실패: 없어요.
 */
QString commandTitle(std::uint16_t command);
/** 끝 고르기 목록의 이름을 만들어요.
 * 입력: 끝 명령 command(0 = 끝 줄 없이)와 끝 항목이 없을 때 기체가 하는 일 none이에요.
 * 출력: 20 "RTL", 85 "VTOL 착륙 지점", 21은 none이 선회·RTL이면 "착륙 지점" 아니면 "착륙",
 *       0은 제자리 "제자리"·선회 "선회"·RTL "RTL (홈에서 선회)"·모름 "없음"이에요.
 * 실패: 그 밖의 명령은 빈 글이에요.
 */
QString endTitle(std::uint16_t command, kgc::vehicle::firmware::EndWithoutItem none);   // command가 0이면 끝 항목이 없을 때 기체가 하는 일로 이름을 지어요
/** 목록 줄의 이름을 만들어요.
 * 입력: 줄 entry와 그 줄의 종류 kind예요.
 * 출력: 이륙·그 밖은 commandTitle, 웨이포인트 "웨이포인트", 끝 "끝나면", 패턴 "패턴 (편집 불가)"이에요.
 * 실패: 없어요.
 */
QString rowTitle(const MissionEntry& entry, RowKind kind);
/** 목록 줄의 값 글을 만들어요.
 * 입력: 줄 목록 entries, 줄 자리 index, 그 줄의 종류 kind, 이륙 고도를 높이로 보는지 relative(relativeTakeoff)예요.
 * 출력: 고도를 고칠 수 있는 줄(relative면 이륙 줄도)은 "50 m"(고도를 모르면 "—")이고, 그 밖은 param1~7을 뒤에서부터 0·NaN을 뺀
 *       "p1, p2, …"(NaN은 "—", 177의 첫 칸은 대상 줄의 지금 번호)예요.
 * 실패: 끝·패턴 줄과 남는 수가 없는 줄, 범위 밖의 자리는 빈 글이에요.
 */
QString rowValue(const QList<MissionEntry>& entries, int index, RowKind kind, bool relative = false);   // relative는 relativeTakeoff()의 값이에요
/** 이륙 고도를 프레임과 상관없이 지금 자리 위 높이로 나는 기체인지 알려요.
 * 입력: 미션 규칙 rules와 기체 종류 vehicleClass예요.
 * 출력: VTOL이고 84의 이륙 자리를 쓰지 않으면(ArduPilot 쿼드플레인) 참이에요.
 * 실패: 그 밖은 거짓이에요.
 */
bool relativeTakeoff(const kgc::vehicle::firmware::MissionRules& rules, kgc::vehicle::firmware::VehicleClass vehicleClass);   // 이륙 고도를 프레임과 상관없이 지금 자리 위 높이로 나는 기체면 참이에요(ArduPilot VTOL)
/** 띠의 거리·시간 글을 만들어요.
 * 입력: 경로의 거리와 시간 stats예요.
 * 출력: "%1 · 약 %2분"(거리 글, 분은 반올림하고 1분 아래는 1분)이에요.
 * 실패: 거리가 0이면 빈 글이에요.
 */
QString statsText(const MissionStats& stats);
/** 시작·여기부터 단추가 흐린 이유 글을 만들어요(기능 스펙 §6.6-4, 번역 문맥 "Mission").
 * 입력: 흐린 이유 block과 재시작 파라미터 이름 restartParam(h12·h13의 %1)이에요.
 * 출력: 까닭마다 h1~h16의 글이에요.
 * 실패: None은 빈 글이에요.
 */
QString blockText(MissionBlock block, const QString& restartParam);            // 시작·여기부터 단추가 흐린 이유를 글로 바꿔요
/** 시작·이어가기·여기부터 실패 토스트의 머리 글을 만들어요.
 * 입력: 동작 action이에요.
 * 출력: 시작·공중 시작 "미션 시작 실패", 이어가기 "미션 이어가기 실패", 여기부터 "여기부터 비행 실패"예요.
 * 실패: None은 빈 글이에요.
 */
QString actionFailure(MissionAction action);
/** 미션·명령 오류의 이유 글을 만들어요(번역 문맥 "Mission", 부를 때마다 지금 언어로).
 * 입력: 오류 코드 error와 그 오류가 가리키는 줄 번호 row(1부터, 0 = 모름)예요.
 * 출력: vehicle/command의 코드는 그 모듈의 errorText이고, 미션 코드는 기능 스펙 §7.2의 글에 row를 넣은 것이에요.
 *       row가 0이면 패턴·지원 안 함·항목 거부는 번호 없는 글, 위치 없음·점프 대상·파일 항목은 번호 자리에 "?"예요.
 * 실패: 다른 모듈의 코드와 모르는 번호는 빈 글이에요.
 */
QString failureText(kgc::app::errors::ErrorCode error, int row);               // 미션·명령 오류의 이유 글이에요. row 0 = 줄을 모름
/** 탭의 경고 줄 글을 만들어요.
 * 입력: 경고와 그 줄 warning, 착륙 요구 파라미터 이름 landingParam이에요.
 * 출력: 패턴·점프 대상·다른 종류·이륙 없음·착륙 없음의 글(기능 스펙 §7.1 w1~w5)이에요.
 * 실패: 경고가 없으면 빈 글이에요.
 */
QString warningText(const RowWarning& warning, const QString& landingParam);
/** 로그에 쓰는 오류 이름을 만들어요.
 * 입력: 오류 코드 error예요.
 * 출력: MissionError·StepError의 열거 이름 그대로의 영어("NoAnswer", "Denied")예요.
 * 실패: 다른 모듈의 코드와 모르는 번호는 빈 글이에요.
 */
QString missionErrorName(kgc::app::errors::ErrorCode error);                   // 로그에 쓰는 MissionError·StepError의 열거 이름이에요
/** 로그에 쓰는 동작 이름을 만들어요.
 * 입력: 동작 action이에요.
 * 출력: "Start", "StartInAir", "Continue", "GoFrom"이에요.
 * 실패: None은 빈 글이에요.
 */
QString missionActionName(MissionAction action);                               // 로그에 쓰는 열거 이름이에요
}

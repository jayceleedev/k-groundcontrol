// [0.7.0 4.9 T7] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/errors/ErrorCode.h>
#include <kgc/mission/MissionTypes.h>
#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <expected>
namespace kgc::mission {
/** .plan 파일 하나의 내용이에요.
 * 입력: parsePlan이 채우거나 편집기가 저장할 값으로 채워요.
 * 출력: 줄 entries, 줄마다의 자리 places(쓸 때 자동 자리), 계획 홈 home, firmwareType·vehicleType, 읽은 뿌리 객체 root예요.
 * 실패: 읽은 내용의 places는 빈 목록이에요.
 */
struct PlanContent { QList<MissionEntry> entries; QList<RowPlace> places; PlanPlace home; int firmwareType = 0; int vehicleType = 0; QJsonObject root; };
/** 파일을 읽지 못한 까닭이에요.
 * 입력: 없어요.
 * 출력: 오류 error(MissionError의 File…)와 항목 번호 item(1부터, 0 = 파일 전체)이에요.
 * 실패: 없어요.
 */
struct PlanFailure { kgc::app::errors::ErrorCode error; int item = 0; };
/** .plan 바이트를 읽어요(specs/formats/plan.md, 검사 차례도 그 문서대로).
 * 입력: 파일 바이트 bytes예요.
 * 출력: 줄·계획 홈·firmwareType·vehicleType·뿌리 객체예요. 자기 자리 표시(markOwnPlaces)는 하지 않아요(편집기가 해요).
 * 실패: JSON이 아니거나 필수 키가 틀리면 FileNotPlan, 새 판이면 FileVersion, 항목을 못 읽으면 FileItem, 점프 대상이 없으면 FileJump예요.
 */
std::expected<PlanContent, PlanFailure> parsePlan(const QByteArray& bytes);
/** .plan 바이트를 써요(읽은 뿌리 객체에 고친 키만 덧써요).
 * 입력: 쓸 내용 content예요(대상이 없는 점프는 편집기가 미리 거부해요).
 * 출력: QJsonDocument::toJson(Indented)의 바이트예요(키 이름순, 끝 줄바꿈). 펜스·랠리·모르는 키는 온 그대로예요.
 * 실패: 없어요.
 */
QByteArray writePlan(const PlanContent& content);
}

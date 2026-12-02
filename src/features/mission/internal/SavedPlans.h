// [0.7.0 4.9 T7] specs/features/0.7.0-mission-code.md
#pragma once
#include <QList>
#include <QString>
namespace kgc::mission {
/** 메뉴의 저장된 미션 하나예요.
 * 입력: 없어요(savedPlans가 만들어요).
 * 출력: 절대 경로 path와 확장자를 뺀 파일 이름 name이에요.
 * 실패: 없어요.
 */
struct SavedPlan { QString path; QString name; };
/** 폴더의 .plan 파일을 고친 때가 새것부터 골라요(그 안의 폴더는 보지 않아요).
 * 입력: 폴더 folder(데이터 폴더의 missions)와 가장 많은 수 limit이에요.
 * 출력: *.plan(대소문자를 가리지 않아요)인 읽을 수 있는 파일 앞 limit개예요. 고친 때가 같으면 이름순이에요.
 * 실패: 폴더가 없으면 빈 목록이에요.
 */
QList<SavedPlan> savedPlans(const QString& folder, int limit);
}

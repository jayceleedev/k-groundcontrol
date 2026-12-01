// [0.7.0 2.1] specs/features/0.7.0-mission-code.md
#pragma once
#include <QByteArray>
#include <QString>
namespace kgc::app::util {
/** 파일을 다 쓰거나 하나도 쓰지 않아요(QSaveFile).
 * 입력: 파일 경로 path와 내용 bytes예요.
 * 출력: 전부 써서 그 경로에 놓였으면 참이에요. 있던 파일은 새 내용으로 바뀌어요.
 * 실패: 열지 못했거나 다 쓰지 못했으면 거짓이고, 있던 파일은 그대로예요.
 */
bool writeWhole(const QString& path, const QByteArray& bytes);
}

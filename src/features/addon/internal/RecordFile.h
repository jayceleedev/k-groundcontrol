// [0.8.0 6.1] specs/features/0.8.0-addon-code.md
#pragma once
#include <QByteArray>
#include <QString>
namespace kgc::addon {
// 기록 파일을 처음 읽을 때 본 판이에요: 더 새 앱의 기록은 덮어쓰지 않으려고 따로 둬요.
enum class RecordVersion { Readable, Unreadable, Newer };
// 뿌리 객체의 version: 1 → Readable, 1보다 큰 정수 → Newer, 그 밖 → Unreadable
RecordVersion recordVersion(const QByteArray& json);
// found: 처음 읽을 때 본 것. Newer면 쓰지 않고, Unreadable이면 먼저 <path>.unreadable로 옮겨 둬요.
bool writeRecord(const QString& path, const QByteArray& bytes, RecordVersion found);
}

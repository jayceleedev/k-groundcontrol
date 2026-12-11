// [0.8.0 7.6] specs/features/0.8.0-addon-code.md
#pragma once
#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QtGlobal>
#include <expected>
namespace kgc::addon {
// 중앙 디렉터리의 한 항목이에요. size: 선언한 풀린 크기
struct ZipEntry { QByteArray name; quint16 madeBy = 0; quint32 externalAttr = 0; quint16 method = 0; bool encrypted = false;
                  quint64 size = 0; };
// 풀 파일 하나예요. index: 중앙 디렉터리 번호, path: 맨 위 폴더를 뗀 상대 경로
struct ZipFile { int index = 0; QString path; quint64 size = 0; };
// 풀 폴더(맨 위 폴더를 뗀 경로)와 파일이에요.
struct ZipPlan { QStringList folders; QList<ZipFile> files; };
// zip이 어긴 규칙이에요(§7.6 planZip의 차례와 풀기의 결과).
enum class ZipRule { TooMany, NotUtf8, BadName, LongName, Special, Encrypted, Method, Layout, NoManifest, Duplicate,
                     TooLarge, TotalTooLarge, Native, Crc, SizeMismatch, NoCommit };
struct ZipFault { ZipRule rule; QString name; };
std::expected<ZipPlan, ZipFault> planZip(const QList<ZipEntry>& entries);
QByteArray zipComment(const QByteArray& zip);          // EOCD의 주석, 없으면 빈 값
QString zipFaultText(const ZipFault& fault);           // "Unsafe zip: %1"의 %1(영어)
}

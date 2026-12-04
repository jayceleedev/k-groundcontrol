// [0.8.0 6.3] specs/features/0.8.0-addon-code.md
#pragma once
#include "Manifest.h"
#include "Versions.h"
#include <QByteArray>
#include <QList>
#include <QString>
#include <optional>
namespace kgc::addon {
// 플러그인 폴더를 쓸 수 없는 까닭이에요(None = 쓸 수 있음).
enum class Unusable { None, BadManifest, MissingFile, FolderMismatch, NativeCode, Link, Incompatible };
struct Found { QString folderName; QString folder; std::optional<Manifest> manifest; Unusable reason; QString detail; };   // 열쇠: folderName
QList<Found> scanFolder(const QString& pluginsDir, ApiVersion app);
Found scanOne(const QString& pluginsDir, const QString& folderName, ApiVersion app);   // 다시 읽기 하나(reloadOne, 켜기)
bool hasNativeCode(const QString& folder);
bool isNativeLibrary(const QString& fileName);      // .so .dll .dylib .qmlc .jsc .mjsc, 대소문자 무시 — ZipRules도 씀
bool qmldirHasPlugin(const QByteArray& qmldir);     // "plugin …" 또는 "optional plugin …" 줄(§4.3 qmldir 낱말), 또는 64 KiB보다 김 — ZipExtract·UrlPolicy도 씀
}

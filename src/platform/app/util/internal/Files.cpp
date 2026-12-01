// [0.7.0 2.1] specs/features/0.7.0-mission-code.md
#include <kgc/app/util/Files.h>
#include <QSaveFile>
namespace kgc::app::util {
bool writeWhole(const QString& path, const QByteArray& bytes)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}
}

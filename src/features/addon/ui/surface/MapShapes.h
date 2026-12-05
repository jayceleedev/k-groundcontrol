// [0.8.0 3.2 3.3 3.5 5.9] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
namespace kgc::addon {
/** 플러그인의 지도 레이어 부분(plugin.json mapLayer)의 뿌리예요(플러그인 API 1.1).
 * 입력: shapes — 도형 넷(circle·line·polygon·marker)의 맵 목록이에요(꼴은 코드 스펙 5.9-2).
 * 출력: 바뀔 때마다 shapesChanged예요. 앱은 그 뒤 초당 10번까지 읽어 앱의 지도 레이어(addonShapes)에 그려요.
 *       이 객체도 플러그인 항목도 지도에 들어가지 않아요(앱은 데이터만 읽어요).
 * 실패: 이 객체는 검사하지 않아요. 잘못된 항목은 앱이 읽을 때 건너뛰고 문제 "Map shape %1: %2"를 남겨요.
 *       앱 엔진에서 만들면 아무도 읽지 않아요.
 */
class MapShapes : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList shapes READ shapes WRITE setShapes NOTIFY shapesChanged)
public:
    /** 빈 도형 목록을 만들어요.
     * 입력: 부모예요.
     * 출력: shapes가 빈 객체예요.
     * 실패: 없어요.
     */
    explicit MapShapes(QObject* parent = nullptr);
    QVariantList shapes() const;
    /** 도형 목록을 바꿔요.
     * 입력: QML이 넘긴 목록이에요. JS 객체가 QJSValue째 온 칸은 맵·목록으로 바꿔 둬요.
     * 출력: 값이 달라졌으면 shapesChanged예요.
     * 실패: 없어요.
     */
    void setShapes(const QVariantList& shapes);
signals:
    void shapesChanged();
private:
    QVariantList shapes_;
};
}

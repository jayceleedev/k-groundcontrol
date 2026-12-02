// [0.7.0 6.4] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-13~27 6.1-56~61 6.5-5~9] specs/features/0.7.0-mission.md
#pragma once
#include "OverlayShapes.h"
#include <kgc/mission/MissionEditor.h>
#include <kgc/mission/MissionService.h>
#include <QAbstractItemModel>
#include <QGeoCoordinate>
#include <QList>
#include <QMetaObject>
#include <QPointF>
#include <QPointer>
#include <QQuickItem>
#include <QVariant>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
namespace kgc::mission {
class MissionMarkModel;
/** 지도 부품 하나 위에서 초안과 기체 목록의 그림을 셈하고 누름을 판정하는 보이지 않는 항목이에요(MissionLayer가 하나씩 만들어요).
 * 입력: 그 지도 부품의 가운데·확대·기울기·시야각과 크기, 누름 반지름과 그림 크기(Theme 토큰),
 *       전역 편집기(MissionEditController::instance()->editor())와 묶인 서비스의 목록·동기·시동이에요.
 * 출력: 선 조각들(line·flown·toHome·poles·arrows·vehicleLine), 점선인지 dashed, 표식·점·손잡이 모델과 누름·자리 함수예요.
 *       바뀜은 표시만 해 두고 프레임마다 한 번(updatePolish) 셈해요. 누름·자리 함수는 먼저 셈해서 지난 그림으로 판정하지 않아요.
 * 실패: 편집기 컨트롤러가 없으면 그릴 것이 없어요.
 */
class MissionOverlay : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QGeoCoordinate center MEMBER center_ NOTIFY viewChanged)
    Q_PROPERTY(double zoom MEMBER zoom_ NOTIFY viewChanged)
    Q_PROPERTY(double tilt MEMBER tilt_ NOTIFY viewChanged)
    Q_PROPERTY(double fieldOfView MEMBER fieldOfView_ NOTIFY viewChanged)
    Q_PROPERTY(double markRadius MEMBER markRadius_ NOTIFY sizesChanged)          // 표식을 누르는 반지름이에요
    Q_PROPERTY(double handleRadius MEMBER handleRadius_ NOTIFY sizesChanged)
    Q_PROPERTY(double handleMinLength MEMBER handleMinLength_ NOTIFY sizesChanged)
    Q_PROPERTY(double poleMinLength MEMBER poleMinLength_ NOTIFY sizesChanged)
    Q_PROPERTY(double arrowSize MEMBER arrowSize_ NOTIFY sizesChanged)
    Q_PROPERTY(bool dashed READ dashed NOTIFY shapesChanged)                      // 참이면 초안을 점선으로 그려요
    Q_PROPERTY(QVariant line READ line NOTIFY shapesChanged)                      // QList<QList<QPointF>>이고 PathMultiline.paths에 그대로 넣어요
    Q_PROPERTY(QVariant flown READ flown NOTIFY shapesChanged)
    Q_PROPERTY(QVariant toHome READ toHome NOTIFY shapesChanged)
    Q_PROPERTY(QVariant poles READ poles NOTIFY shapesChanged)
    Q_PROPERTY(QVariant arrows READ arrows NOTIFY shapesChanged)
    Q_PROPERTY(QVariant vehicleLine READ vehicleLine NOTIFY shapesChanged)
    Q_PROPERTY(QAbstractItemModel* marks READ marks CONSTANT)                     // MissionMarkModel이에요
    Q_PROPERTY(QAbstractItemModel* dots READ dots CONSTANT)
    Q_PROPERTY(QAbstractItemModel* handles READ handles CONSTANT)                 // markId = beforeId
public:
    /** 입력: 부모 항목이에요. 출력: 편집기 신호를 듣고 첫 셈을 예약한 항목이에요. 실패: 편집기 컨트롤러가 없으면 빈 그림이에요. */
    explicit MissionOverlay(QQuickItem* parent = nullptr);
    /** 입력: 항목 좌표의 점이에요. 출력: 표식(누르기·끌기)이나 손잡이가 닿으면 참이라 그 누름은 미션 것이에요. 실패: 없어요. */
    bool contains(const QPointF& point) const override;                           // 표식이나 손잡이가 닿는 곳이면 그 누름은 미션이 가져가요
    /** 입력: 화면 점 point와 끌기인지 drag예요. 출력: 줄 id, 끌기에서만 kHomeRow예요(코드 스펙 §6.3 N1~N4). 실패: 없으면 0이에요. */
    Q_INVOKABLE int markAt(QPointF point, bool drag) const;                       // 줄 id나 kHomeRow(drag만)를 돌려줘요. 0 = 없음
    /** 입력: 화면 점 point예요. 출력: 가장 가까운 손잡이의 beforeId예요. 실패: 없으면 0이에요. */
    Q_INVOKABLE int handleAt(QPointF point) const;                                // 손잡이의 beforeId를 돌려줘요. 0 = 없음
    /** 입력: 줄 id나 kHomeRow예요. 출력: 그 표식의 그린 자리예요. 실패: 없으면 (0, 0)이에요. */
    Q_INVOKABLE QPointF markPosition(int id) const;                               // 줄 표식·H의 at이고, 없으면 (0, 0)이에요
    /** 입력: 손잡이의 beforeId예요. 출력: 그 손잡이의 자리예요. 실패: 없으면 (0, 0)이에요. */
    Q_INVOKABLE QPointF handlePosition(int beforeId) const;                       // 손잡이 자리이고, 없으면 (0, 0)이에요
    /** 표식이 화면 점 mark에 그려지려면 땅 점이 화면 어디여야 하는지 구해요(3D 끌기).
     * 입력: 표식이 그려질 화면 점 mark, 줄 id(0이면 beforeId 앞에 넣을 새 줄), 손잡이의 beforeId예요.
     * 출력: 줄은 그 줄의 높이, 새 줄은 물려받을 고도로 groundFor를 부른 땅의 화면 점이에요. 2D는 늘 mark예요.
     * 실패: kHomeRow와 모르는 id는 mark 그대로예요.
     */
    Q_INVOKABLE QPointF groundPoint(QPointF mark, int id, int beforeId) const;    // 표식이 mark에 그려지는 화면 땅 점을 돌려줘요
    /** 초안이 하나도 보이지 않을 때 보기를 옮길 곳을 구해요(파일 열기·기체에서 받기 뒤).
     * 입력: 그 지도 부품의 확대 범위 minZoom·maxZoom이에요.
     * 출력: {center, zoom}(여백 80 px, 확대는 17 이하)이에요.
     * 실패: 점이 없거나 크기가 0이거나 이미 보이는 점이 있으면 빈 맵이에요.
     */
    Q_INVOKABLE QVariantMap viewFit(double minZoom, double maxZoom) const;        // 보기를 옮길 {center, zoom}이고, 옮길 것이 없으면 빈 맵이에요
    /** 입력: 없어요. 출력: 기체가 있고 관계가 같음이 아니면 참(초안을 점선으로 그려요)이에요. 실패: 없어요. */
    bool dashed() const;
    /** 입력: 없어요. 출력: 앞으로 갈 구간의 선 조각들이에요. 실패: 없으면 빈 목록이에요. */
    QVariant line() const;
    /** 입력: 없어요. 출력: 지나간 구간의 선 조각들이에요. 실패: 없으면 빈 목록이에요. */
    QVariant flown() const;
    /** 입력: 없어요. 출력: 끝 RTL의 마지막 점에서 H까지의 선 조각들이에요. 실패: 없으면 빈 목록이에요. */
    QVariant toHome() const;
    /** 입력: 없어요. 출력: 기둥마다 {땅 점, 꼭대기}예요. 실패: 없으면 빈 목록이에요. */
    QVariant poles() const;
    /** 입력: 없어요. 출력: 화살표마다 세모의 세 점이에요. 실패: 없으면 빈 목록이에요. */
    QVariant arrows() const;
    /** 입력: 없어요. 출력: 기체 목록의 선 조각들이에요. 실패: 없으면 빈 목록이에요. */
    QVariant vehicleLine() const;
    /** 입력: 없어요. 출력: 초안 표식 모델(H가 있으면 맨 앞)이에요. 실패: 없어요. */
    QAbstractItemModel* marks() const;
    /** 입력: 없어요. 출력: 기체 목록의 점 모델이에요. 실패: 없어요. */
    QAbstractItemModel* dots() const;
    /** 입력: 없어요. 출력: 손잡이 모델(markId = beforeId)이에요. 실패: 없어요. */
    QAbstractItemModel* handles() const;
signals:
    void viewChanged();
    void sizesChanged();
    void shapesChanged();
protected:
    void geometryChange(const QRectF& now, const QRectF& before) override;
    void updatePolish() override;
private:
    void markModel();
    void markView();
    void rebindService();
    void compute() const;
    void fillModel() const;
    QGeoCoordinate center_;
    double zoom_ = 0, tilt_ = 0, fieldOfView_ = 0;
    double markRadius_ = 0, handleRadius_ = 0, handleMinLength_ = 0, poleMinLength_ = 0, arrowSize_ = 0;
    QPointer<MissionEditor> editor_;
    QPointer<MissionService> service_;
    QList<QMetaObject::Connection> serviceLinks_;
    MissionMarkModel* marks_;
    MissionMarkModel* dots_;
    MissionMarkModel* handles_;
    // 셈은 읽는 함수(contains 등)에서도 먼저 하므로 바뀔 수 있는 값이에요.
    mutable bool modelDirty_ = true;
    mutable bool viewDirty_ = true;
    mutable bool published_ = false;
    mutable bool dashed_ = false;
    mutable OverlayInput input_;
    mutable OverlayShapes shapes_;      // 마지막 셈이에요(누름 판정과 자리에 써요)
    OverlayShapes drawn_;               // 마지막으로 알린 셈이에요(프로퍼티와 모델에 나간 것)
    bool drawnDashed_ = false;
};
}

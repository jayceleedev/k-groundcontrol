// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
#pragma once
#include "ProblemLog.h"
#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
namespace kgc::addon {
class AddonHost;
/** 펼친 줄(AddonController.expandedId)의 문제 목록이에요. 오래된 것이 위(기록 차례)이고 ProblemLog가 쥔 만큼(최대 200)이에요.
 * 입력: AddonHost의 ProblemLog와 목록(그 플러그인의 지금 버전)이에요.
 * 출력: 역할 line·time(ISO)·place·text·kind·version·count·sinceLoad예요. line은 problemLine이 만든 한 줄 글(영어, 번역 안 함)이에요.
 * 실패: 없어요. setPlugin("")이면 빈 모델이에요.
 */
class ProblemModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum class Role { Line = Qt::UserRole + 1, Time, Place, Text, Kind, Version, Count, SinceLoad };
    /** 빈 문제 모델을 만들어요.
     * 입력: 호스트와 부모(AddonController)예요.
     * 출력: 빈 모델이에요.
     * 실패: 없어요.
     */
    ProblemModel(AddonHost& host, QObject* parent);
    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    /** 보일 플러그인을 바꾸고 그 문제를 읽어요.
     * 입력: 플러그인 폴더 이름, 빈 글이면 없음이에요.
     * 출력: 모델 reset이에요.
     * 실패: 없어요.
     */
    void setPlugin(const QString& id);
    /** 지금 플러그인의 문제를 다시 읽어요(문제가 바뀜, 언어·날짜가 바뀜).
     * 입력: 없음.
     * 출력: 모델 reset이에요.
     * 실패: 없어요.
     */
    void refresh();
private:
    AddonHost& host_;
    QString plugin_;
    QList<Problem> problems_;
};
}

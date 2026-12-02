// [0.7.0 4.11 4.14] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-49 6.1-50 6.4] specs/features/0.7.0-mission.md
#include "MissionEditorPrivate.h"
#include "Events.h"
#include "MissionEdits.h"
#include "MissionIds.h"
#include "MissionText.h"
#include "PlanFile.h"
#include <kgc/app/log/Log.h>
#include <kgc/app/util/Files.h>
#include <kgc/mission/Errors.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QFile>
#include <QJsonValue>
#include <limits>
namespace kgc::mission {
namespace {
using kgc::vehicle::firmware::VehicleClass;
using kgc::vehicle::firmware::vehicleClassOf;
// 열기·저장의 실패를 로그에 남기고 그 오류를 돌려줘요.
kgc::app::errors::Result<void> fileFailure(kgc::app::errors::ErrorCode error)
{
    KGC_LOG_WARN(kCategory, MissionEvent::FileFailed, "Mission file failed: %1", missionErrorName(error));
    return std::unexpected(error);
}
// HEARTBEAT·파일의 type이 그 종류를 나타내면 그대로 써요(쿼드플레인의 HEARTBEAT 고정익 1은 VTOL이 아니라 쓰지 않아요).
bool typeFits(int type, VehicleClass vehicleClass)
{
    return type >= 0 && vehicleClassOf(type, -1) == vehicleClass;
}
}
void MissionEditor::chooseKind(const MissionKind& kind)
{
    if (kindFromVehicle() || kind == this->kind()) return;
    d_->edit([&](MissionDraft& next, int&) {
        next.kind = kind;
        adaptEntries(next.entries, d_->rulesOf(kind.autopilot), kind.vehicleClass, home());
        return true;
    });
}
kgc::app::errors::Result<void> MissionEditor::openFile(const QString& path)
{
    if (d_->drag.id != 0) return std::unexpected(make(MissionError::NotReady));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        d_->failedItem = 0;
        return fileFailure(make(MissionError::FileOpen));
    }
    const auto content = parsePlan(file.readAll());
    if (!content) {
        d_->failedItem = content.error().item;
        return fileFailure(content.error().error);
    }
    d_->failedItem = 0;
    // 파일의 종류는 초안에 남아요. 종류를 아는 기체가 활성이면 셈에는 그 기체의 종류를 써요.
    const int firmware = content->firmwareType;
    const bool byte = firmware >= 0 && firmware <= std::numeric_limits<std::uint8_t>::max();
    MissionKind fileKind{std::uint8_t(byte ? firmware : 0), vehicleClassOf(content->vehicleType, -1)};
    if (fileKind.vehicleClass == VehicleClass::Unknown) fileKind.vehicleClass = kind().vehicleClass;
    const Private::Seen before = d_->seen();
    d_->history.push(d_->draft);
    MissionDraft& draft = d_->draft;
    draft.entries = content->entries;
    draft.plannedHome = content->home;
    draft.kind = fileKind;
    draft.document = {nextMissionId(), MissionOrigin::New, path, content->root, {}, {}, {}};
    markOwnPlaces(draft.entries, content->home);
    draft.document.savedEntries = draft.entries;
    draft.document.savedHome = draft.plannedHome;
    draft.document.savedKind = draft.kind;
    d_->touch();
    d_->selected = kNoRow;
    d_->recompute();
    d_->announce(before, true);
    d_->reconcile();
    KGC_LOG_INFO(kCategory, MissionEvent::FileOpened, "Mission file opened: %1 items", draft.entries.size());
    return {};
}
kgc::app::errors::Result<void> MissionEditor::saveFile(const QString& path)
{
    MissionDraft& draft = d_->draft;
    for (qsizetype index = 0; index < draft.entries.size(); ++index) {
        if (!jumpMissing(draft.entries, int(index))) continue;
        // 그대로 쓰면 다시 열 수 없는 파일이 돼요.
        d_->failedItem = int(index) + 1;
        return fileFailure(make(MissionError::JumpTarget));
    }
    const VehicleClass vehicleClass = kind().vehicleClass;
    int vehicleType = kgc::vehicle::firmware::vehicleTypeOf(vehicleClass);
    const int savedType = draft.document.planRoot.value(QStringLiteral("mission")).toObject().value(QStringLiteral("vehicleType")).toInt(-1);
    if (typeFits(savedType, vehicleClass)) vehicleType = savedType;
    if (d_->service) {
        const int heartbeatType = d_->service->vehicle().states()->capabilities().vehicleType;
        if (typeFits(heartbeatType, vehicleClass)) vehicleType = heartbeatType;
    }
    const PlanContent content{draft.entries, d_->places, d_->home.place, int(kind().autopilot), vehicleType, draft.document.planRoot};
    if (!kgc::app::util::writeWhole(path, writePlan(content))) {
        d_->failedItem = 0;
        return fileFailure(make(MissionError::FileWrite));
    }
    d_->failedItem = 0;
    draft.document.filePath = path;
    draft.document.savedEntries = draft.entries;
    draft.document.savedHome = draft.plannedHome;
    draft.document.savedKind = draft.kind;
    KGC_LOG_INFO(kCategory, MissionEvent::FileSaved, "Mission file saved: %1 items", draft.entries.size());
    emit draftChanged();
    // 기체가 없으면 별표는 저장 여부라서 저장하면 바뀔 수 있어요.
    const bool nowStar = starred();
    if (nowStar != d_->starShown) {
        d_->starShown = nowStar;
        emit relationChanged();
    }
    return {};
}
}

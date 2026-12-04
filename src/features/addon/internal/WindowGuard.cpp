// [0.8.0 4.5] specs/features/0.8.0-addon-code.md
#include "WindowGuard.h"
#include "Constants.h"
namespace kgc::addon {
PanelGuardAction panelGuardAction(PanelInput event, qint64 nowMs, qint64 lastPressMs, Qt::WindowModality modality)
{
    switch (event) {
    case PanelInput::Press:
        return PanelGuardAction::NotePress;
    case PanelInput::Activated: {
        // 사용자가 패널 안을 막 눌렀을 때만 패널 창이 초점을 가져도 돼요. 시계가 거꾸로 가면 누름이 없던 것으로 봐요.
        const qint64 sincePress = nowMs - lastPressMs;
        const bool userGave = lastPressMs >= 0 && sincePress >= 0 && sincePress < kFocusPressWindow.count();
        return userGave ? PanelGuardAction::None : PanelGuardAction::GiveBackFocus;
    }
    case PanelInput::ModalityChanged:
        // 되돌린 뒤 오는 자기 신호(NonModal)는 그냥 지나가요.
        return modality != Qt::NonModal ? PanelGuardAction::MakeNonModal : PanelGuardAction::None;
    }
    return PanelGuardAction::None;
}
}

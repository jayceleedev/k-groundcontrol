// [0.8.0 4.5] specs/features/0.8.0-addon-code.md
#pragma once
#include <QtGlobal>
#include <qnamespace.h>
namespace kgc::addon {
// 패널 창이 받은 사건 가운데 지킴이 보는 셋이에요.
enum class PanelInput { Press, Activated, ModalityChanged };
enum class PanelGuardAction { None, NotePress, GiveBackFocus, MakeNonModal };
PanelGuardAction panelGuardAction(PanelInput event, qint64 nowMs, qint64 lastPressMs, Qt::WindowModality modality);
}

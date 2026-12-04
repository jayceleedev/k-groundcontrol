// [0.8.0 2.5.2] specs/features/0.8.0-addon-code.md
#include <kgc/ui/UiValues.h>
#include <kgc/ui/Settings.h>
namespace kgc::ui {
UiValues::UiValues(QObject* parent) : QObject(parent)
{
    settings::onHoldToConfirmMsChanged(this, [this](int) { emit holdToConfirmMsChanged(); });
}
int UiValues::holdToConfirmMs() const { return settings::holdToConfirmMs(); }
}

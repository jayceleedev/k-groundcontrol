// [0.8.0 4.1 4.10 4.12 5.9] specs/features/0.8.0-addon-code.md
#include "AddonHostPrivate.h"
#include "AddonEngine.h"
namespace kgc::addon {
bool AddonHost::Private::startLayer(AddonHost& host, const QString& name, AddonEngine& engine)
{
    QObject* layer = engine.createPart(Part::Layer);
    if (!layer) return false;
    // MapShapes 형은 ui/surface/에 있어(internal/은 include하지 않아요) 신호 이름으로 이어요.
    QObject::connect(layer, SIGNAL(shapesChanged()), &host, SLOT(layerShapesChanged()));
    // 만들 때 정해진 첫 shapes는 신호 없이 들어오므로 만든 직후에 한 번 알려요(§5.9-1).
    emit host.shapesChanged(name);
    return true;
}

void AddonHost::Private::releaseLayer(AddonHost& host, const QString& name, AddonEngine& engine)
{
    // 멈춤·끄기·다시 읽기 따위에서 뿌리를 지운 직후에 알리면 다시 읽을 때 shapesOf가 빈 목록이라 그 도형이 빠져요.
    const bool had = engine.part(Part::Layer) != nullptr;
    engine.releasePart(Part::Layer);
    if (had) emit host.shapesChanged(name);
}

QVariantList AddonHost::shapesOf(const QString& name) const
{
    const AddonEngine* engine = d_->engines.value(name);
    const QObject* root = engine ? engine->part(Part::Layer) : nullptr;
    return root ? root->property("shapes").toList() : QVariantList();
}

void AddonHost::layerShapesChanged()
{
    // 어느 플러그인의 뿌리가 바뀌었는지 보낸 객체로 찾아요.
    for (auto it = d_->engines.cbegin(); it != d_->engines.cend(); ++it) {
        if (it.value()->part(Part::Layer) == sender()) emit shapesChanged(it.key());
    }
}
}

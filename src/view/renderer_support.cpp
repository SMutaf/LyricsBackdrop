#include "view/renderer_support.h"

#include <QByteArray>
#include <QQuickItem>
#include <QQuickWindow>

#include <cstdlib>

namespace lw::view {
namespace {

// Asked for once: an environment that changes under a running application is
// not something the scene should follow frame by frame.
[[nodiscard]] bool turnedOff() {
    static const bool off =
        qEnvironmentVariableIsSet("LW_NO_SHADERS") && qgetenv("LW_NO_SHADERS") != QByteArray("0");
    return off;
}

}  // namespace

bool rendererRunsOurShaders(QSGRendererInterface::GraphicsApi api) {
    if (turnedOff()) {
        return false;
    }

#ifndef LW_HAS_SHADERS
    // Nothing was baked, so there is nothing to run whatever the renderer is.
    Q_UNUSED(api)
    return false;
#else
    switch (api) {
    case QSGRendererInterface::OpenGL:
    case QSGRendererInterface::Direct3D11:
    case QSGRendererInterface::Direct3D12:
    case QSGRendererInterface::Vulkan:
    case QSGRendererInterface::Metal:
        return true;

    case QSGRendererInterface::Software:
    case QSGRendererInterface::OpenVG:
    case QSGRendererInterface::Null:
    case QSGRendererInterface::Unknown:
        break;
    }

    return false;
#endif
}

Renderer::Renderer(QObject* parent) : QObject(parent) {}

bool Renderer::allowed() {
    if (turnedOff()) {
        return false;
    }

#ifdef LW_HAS_SHADERS
    return true;
#else
    return false;
#endif
}

bool rendererRunsOurShaders(const QQuickItem* item) {
    if (item == nullptr || item->window() == nullptr) {
        return false;
    }

    QSGRendererInterface* renderer = item->window()->rendererInterface();
    return renderer != nullptr && rendererRunsOurShaders(renderer->graphicsApi());
}

}  // namespace lw::view

#pragma once

#include <QObject>
#include <QSGRendererInterface>

class QQuickItem;

namespace lw::view {

// Whether a renderer can run shaders of our own.
//
// Two things have to be true: the kit had the tool to bake them when this was
// built, and the renderer drawing this window is one that runs them at all.
// The software renderer is not — it draws with a painter and has no pipeline
// to put a shader in — and neither is a renderer that has not said what it
// is. Both happen: the software one is what a machine without a usable
// graphics device falls back to, and what the tests draw with.
//
// Setting LW_NO_SHADERS in the environment answers no whatever the renderer
// is. That is what lets the plainer way of drawing be looked at, and timed,
// on a machine that would otherwise never take it.
//
// It is a plain function of the answer rather than something that goes
// looking, so that the choice can be tested without a graphics device.
[[nodiscard]] bool rendererRunsOurShaders(QSGRendererInterface::GraphicsApi api);

// The same question for an item that is on screen. An item in no window yet
// cannot know, and says no: drawing the fallback for a frame costs a frame of
// the plainer picture, where guessing the other way costs a frame of nothing
// at all.
[[nodiscard]] bool rendererRunsOurShaders(const QQuickItem* item);

// The same two answers, for the parts of the scene that are QML rather than
// geometry of our own.
//
// QML can ask the renderer what it is by itself, through GraphicsInfo, but it
// cannot know whether anything was baked or whether somebody asked for the
// plainer way on the command line. This is that half of the question.
class Renderer : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool allowed READ allowed CONSTANT)

public:
    explicit Renderer(QObject* parent = nullptr);

    [[nodiscard]] static bool allowed();
};

}  // namespace lw::view

#include "app/style_editor_window.h"

#include "app/style_editor.h"
#include "app/style_preview.h"
#include "app/theme_model.h"

#include <QLoggingCategory>
#include <QQmlContext>
#include <QQuickView>
#include <QSize>
#include <QUrl>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logStyleEditor, "lw.app.styleeditor")

// Wide enough for the preview to be the size of the window rather than a
// thumbnail beside the controls, which is the whole point of the layout.
constexpr int kWidth = 1180;
constexpr int kHeight = 740;

constexpr int kMinimumWidth = 900;
constexpr int kMinimumHeight = 600;

}  // namespace

StyleEditorWindow::StyleEditorWindow(StyleEditor& editor,
                                     StylePreview& preview,
                                     ThemeModel& themes,
                                     QObject* parent)
    : QObject(parent), m_editor(editor), m_preview(preview), m_themes(themes) {}

StyleEditorWindow::~StyleEditorWindow() = default;

void StyleEditorWindow::show() {
    if (!m_window) {
        m_window = std::make_unique<QQuickView>();
        m_window->setTitle(QStringLiteral("lyrics-wallpaper"));
        m_window->setResizeMode(QQuickView::SizeRootObjectToView);
        m_window->resize(kWidth, kHeight);
        m_window->setMinimumSize(QSize(kMinimumWidth, kMinimumHeight));

        m_window->rootContext()->setContextProperty(QStringLiteral("editor"), &m_editor);
        m_window->rootContext()->setContextProperty(QStringLiteral("preview"), &m_preview);
        m_window->rootContext()->setContextProperty(QStringLiteral("themes"), &m_themes);
        m_window->setSource(QUrl(QStringLiteral("qrc:/lw/app/StyleEditorWindow.qml")));

        if (m_window->status() == QQuickView::Error) {
            qCWarning(logStyleEditor) << "the style editor could not be loaded";
            m_window.reset();
            return;
        }

        // The placeholder song loops only while somebody is watching it.
        connect(m_window.get(), &QQuickView::visibleChanged, this, [this](bool visible) {
            m_preview.setRunning(visible);
        });
    }

    m_window->show();
    m_window->raise();
    m_window->requestActivate();
}

bool StyleEditorWindow::isVisible() const {
    return m_window != nullptr && m_window->isVisible();
}

}  // namespace lw::app

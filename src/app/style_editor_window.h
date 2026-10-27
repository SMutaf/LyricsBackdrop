#pragma once

#include <QObject>

#include <memory>

class QQuickView;

namespace lw::app {

class StyleEditor;
class StylePreview;
class ThemeModel;

// The style editor window.
//
// It owns a window and nothing else: what a style contains is the document's
// business, what the controls are is the editor's, and what the preview shows
// is the preview's. This puts the three in front of the user and keeps the
// preview's loop running only while they are looking at it.
class StyleEditorWindow : public QObject {
    Q_OBJECT

public:
    // All three must outlive this window.
    StyleEditorWindow(StyleEditor& editor,
                      StylePreview& preview,
                      ThemeModel& themes,
                      QObject* parent = nullptr);
    ~StyleEditorWindow() override;

    // Brings it up, building it the first time.
    void show();

    [[nodiscard]] bool isVisible() const;

private:
    StyleEditor& m_editor;
    StylePreview& m_preview;
    ThemeModel& m_themes;
    std::unique_ptr<QQuickView> m_window;
};

}  // namespace lw::app

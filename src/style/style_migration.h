#pragma once

#include "style/style_document.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace lw::style {

// Carrying the old appearance settings forward.
//
// Before the style document there were two places the look was kept: a theme
// file with sections called font, colors, layout and effects, and five
// adjustments in the settings file that were merged over it. Both are read
// here and turned into a document, so that a user who had set their text size
// and alignment finds them where they left them rather than back at the
// defaults.
//
// This is a one-way translation. Nothing writes the old shapes any more.

// True for a theme file written before the style document existed: it has the
// old sections and no layers.
[[nodiscard]] bool looksLikeLegacyTheme(const QJsonObject& object);

// Applies an old theme-shaped object onto a document, leaving anything it
// does not mention alone.
void applyLegacyTheme(StyleDocument& document, const QJsonObject& theme);

// Applies the five adjustments the old settings file kept in its "appearance"
// section. Only the ones the user had actually set are applied: in that file
// a text size of zero and a line count of -1 both meant "whatever the theme
// says".
void applyLegacyAppearance(StyleDocument& document, const QJsonObject& appearance);

// Reads either shape. A document with layers is read as itself; anything that
// looks like an old theme file is translated.
[[nodiscard]] StyleDocument readStyleOrLegacy(const QJsonObject& object,
                                              QStringList* problems = nullptr);

}  // namespace lw::style

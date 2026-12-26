#include "app/chosen_key.h"

#include "platform/i_global_hotkey.h"

#include <QKeyCombination>
#include <QKeySequence>

namespace lw::app {

ChosenKey::ChosenKey(std::unique_ptr<platform::IGlobalHotkey> listener, QObject* parent)
    : QObject(parent), m_listener(std::move(listener)) {
    if (m_listener) {
        connect(m_listener.get(), &platform::IGlobalHotkey::pressed, this, &ChosenKey::pressed);
    }
}

ChosenKey::~ChosenKey() = default;

bool ChosenKey::canBeHeard() const {
    return m_listener != nullptr;
}

bool ChosenKey::works() const {
    return m_works;
}

void ChosenKey::follow(const QString& name) {
    if (name == m_name) {
        return;
    }
    m_name = name;
    listen(true);
}

bool ChosenKey::isChoosing() const {
    return m_choosing;
}

void ChosenKey::setChoosing(bool choosing) {
    if (m_choosing == choosing) {
        return;
    }

    m_choosing = choosing;
    listen(false);
    emit choosingChanged();
}

QString ChosenKey::nameOf(int key, int modifiers) {
    const auto pressed = static_cast<Qt::Key>(key);
    switch (pressed) {
    case Qt::Key_unknown:
    case Qt::Key_Control:
    case Qt::Key_Shift:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_Escape:
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Backspace:
        return {};
    default:
        break;
    }

    const Qt::KeyboardModifiers with =
        Qt::KeyboardModifiers(modifiers) & (Qt::ControlModifier | Qt::AltModifier
                                            | Qt::ShiftModifier | Qt::MetaModifier);
    const bool alone = (pressed >= Qt::Key_F1 && pressed <= Qt::Key_F24)
                       || pressed == Qt::Key_Pause || pressed == Qt::Key_ScrollLock;
    if (!alone && !(with & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))) {
        return {};
    }

    return QKeySequence(QKeyCombination(with, pressed)).toString(QKeySequence::PortableText);
}

void ChosenKey::listen(bool another) {
    bool works = false;
    if (m_listener) {
        const QKeySequence wanted =
            m_choosing ? QKeySequence{} : QKeySequence::fromString(m_name, QKeySequence::PortableText);
        works = m_listener->setKey(wanted) && !wanted.isEmpty();
    }

    if (works != m_works || another) {
        m_works = works;
        emit worksChanged();
    }
}

}  // namespace lw::app

// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "Shortcuts.h"

#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDBusReply>
#include <QKeySequence>

Shortcuts::Shortcuts(QObject *parent)
    : QObject(parent)
    , m_daemon(QStringLiteral("org.kde.kglobalaccel"), QStringLiteral("/kglobalaccel"), QStringLiteral("org.kde.KGlobalAccel"))
{
    qDBusRegisterMetaType<QList<QStringList>>();
    qDBusRegisterMetaType<QList<int>>();
}

static QString text(const QList<int> &codes)
{
    QStringList keys;
    for (int code : codes)
        if (code)
            keys << QKeySequence(code).toString(QKeySequence::NativeText);
    return keys.join(QStringLiteral(", "));
}

QVariantList Shortcuts::list()
{
    QVariantList out;
    const QDBusReply<QList<QStringList>> components = m_daemon.call(QStringLiteral("allMainComponents"));
    for (const QStringList &component : components.value()) {
        const QDBusReply<QList<QStringList>> actions = m_daemon.call(QStringLiteral("allActionsForComponent"), component);
        for (const QStringList &id : actions.value()) {
            if (id.size() < 4)
                continue;
            const QDBusReply<QList<int>> keys = m_daemon.call(QStringLiteral("shortcut"), id);
            out << QVariantMap{{QStringLiteral("id"), id},
                               {QStringLiteral("group"), id.at(2).isEmpty() ? id.at(0) : id.at(2)},
                               {QStringLiteral("name"), id.at(3).isEmpty() ? id.at(1) : id.at(3)},
                               {QStringLiteral("keys"), text(keys.value())}};
        }
    }
    return out;
}

int Shortcuts::code(int key, int modifiers)
{
    switch (key) {
    case 0:
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_unknown:
        return 0;
    default:
        break;
    }
    const int held = modifiers & int(Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
    // Taking a plain letter or Return as a global shortcut would make it impossible to type.
    const bool functionKey = key >= Qt::Key_F1 && key <= Qt::Key_F35;
    const bool special = key == Qt::Key_Print || key >= Qt::Key_Back;
    if (!(held & ~int(Qt::ShiftModifier)) && !functionKey && !special)
        return 0;
    return held | key;
}

QString Shortcuts::assign(const QStringList &id, int code)
{
    if (code) {
        const QDBusReply<QStringList> owner = m_daemon.call(QStringLiteral("action"), code);
        const QStringList other = owner.value();
        if (other.size() >= 4 && (other.at(0) != id.value(0) || other.at(1) != id.value(1)))
            return tr("%1 is already used by \"%2\".").arg(text({code}), other.at(3));
    }
    const QDBusMessage reply = m_daemon.call(QStringLiteral("setForeignShortcut"), id,
                                             QVariant::fromValue(code ? QList<int>{code} : QList<int>{}));
    return reply.type() == QDBusMessage::ErrorMessage ? reply.errorMessage() : QString();
}

QString Shortcuts::restoreDefault(const QStringList &id)
{
    // The older defaultShortcut() answers with the current key; only the ...Keys form keeps the default apart.
    const QDBusMessage reply = m_daemon.call(QStringLiteral("defaultShortcutKeys"), id);
    if (reply.type() == QDBusMessage::ErrorMessage)
        return reply.errorMessage();
    int code = 0;
    // a(ai): key sequences of up to four codes; the first code of the first one is the shortcut
    const QDBusArgument sequences = reply.arguments().value(0).value<QDBusArgument>();
    sequences.beginArray();
    if (!sequences.atEnd()) {
        sequences.beginStructure();
        sequences.beginArray();
        if (!sequences.atEnd())
            sequences >> code;
    }
    if (!code)
        return tr("No default is known for this shortcut.");
    return assign(id, code);
}

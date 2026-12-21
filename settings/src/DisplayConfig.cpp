// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "DisplayConfig.h"

#include <QJsonArray>
#include <QPointF>
#include <QSizeF>
#include <QVector>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSet>
#include <QStandardPaths>
#include <QtMath>

DisplayConfig::DisplayConfig(const QString &tool, QObject *parent)
    : QObject(parent)
    , m_tool(tool)
{
    if (m_tool.isEmpty())
        m_tool = qEnvironmentVariable("SMECHDESKTOP_KSCREEN_DOCTOR");
    if (m_tool.isEmpty())
        m_tool = QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor"));
}

QString DisplayConfig::run(const QStringList &args, QByteArray *out) const
{
    if (m_tool.isEmpty())
        return tr("kscreen-doctor is not installed (package libkscreen-bin).");
    QProcess p;
    p.start(m_tool, args);
    if (!p.waitForStarted(3000))
        return tr("kscreen-doctor could not be started.");
    if (!p.waitForFinished(15000)) {
        p.kill();
        return tr("kscreen-doctor did not answer.");
    }
    if (out)
        *out = p.readAllStandardOutput();
    if (p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0)
        return tr("kscreen-doctor failed: %1").arg(QString::fromUtf8(p.readAllStandardError()).trimmed().left(300));
    return QString();
}

void DisplayConfig::refresh()
{
    QByteArray json;
    QString err = run({QStringLiteral("-j")}, &json);
    QVariantList outs;
    if (err.isEmpty())
        outs = parse(json, &err);
    m_available = err.isEmpty() && !outs.isEmpty();
    m_error = m_available ? QString() : (err.isEmpty() ? tr("No display answered. Is KWin running?") : err);
    m_outputs = outs;
    emit changed();
}

QVariantList DisplayConfig::parse(const QByteArray &json, QString *error)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error)
            *error = QObject::tr("The display list could not be read.");
        return {};
    }
    QVariantList result;
    const QJsonArray outs = doc.object().value(QStringLiteral("outputs")).toArray();
    for (const QJsonValue &v : outs) {
        const QJsonObject o = v.toObject();
        if (!o.value(QStringLiteral("connected")).toBool(true))
            continue;
        QVariantMap m;
        m[QStringLiteral("name")] = o.value(QStringLiteral("name")).toString();
        m[QStringLiteral("id")] = o.value(QStringLiteral("id")).toInt();
        m[QStringLiteral("enabled")] = o.value(QStringLiteral("enabled")).toBool();
        m[QStringLiteral("primary")] = o.value(QStringLiteral("enabled")).toBool() && o.value(QStringLiteral("priority")).toInt() == 1;
        m[QStringLiteral("x")] = o.value(QStringLiteral("pos")).toObject().value(QStringLiteral("x")).toInt();
        m[QStringLiteral("y")] = o.value(QStringLiteral("pos")).toObject().value(QStringLiteral("y")).toInt();
        m[QStringLiteral("scale")] = o.value(QStringLiteral("scale")).toDouble(1.0);
        m[QStringLiteral("rotation")] = o.value(QStringLiteral("rotation")).toInt(1);
        const QString current = o.value(QStringLiteral("currentModeId")).toVariant().toString();
        m[QStringLiteral("modeId")] = current;
        QVariantList modes;
        for (const QJsonValue &mv : o.value(QStringLiteral("modes")).toArray()) {
            const QJsonObject mo = mv.toObject();
            QVariantMap mm;
            mm[QStringLiteral("id")] = mo.value(QStringLiteral("id")).toVariant().toString();
            mm[QStringLiteral("width")] = mo.value(QStringLiteral("size")).toObject().value(QStringLiteral("width")).toInt();
            mm[QStringLiteral("height")] = mo.value(QStringLiteral("size")).toObject().value(QStringLiteral("height")).toInt();
            mm[QStringLiteral("refresh")] = mo.value(QStringLiteral("refreshRate")).toDouble();
            modes.append(mm);
            if (mm[QStringLiteral("id")].toString() == current) {
                m[QStringLiteral("width")] = mm[QStringLiteral("width")];
                m[QStringLiteral("height")] = mm[QStringLiteral("height")];
                m[QStringLiteral("refresh")] = mm[QStringLiteral("refresh")];
            }
        }
        if (!m.contains(QStringLiteral("width"))) { // a disabled output has no current mode: use its first
            if (!modes.isEmpty()) {
                const QVariantMap first = modes.first().toMap();
                m[QStringLiteral("width")] = first[QStringLiteral("width")];
                m[QStringLiteral("height")] = first[QStringLiteral("height")];
                m[QStringLiteral("refresh")] = first[QStringLiteral("refresh")];
                m[QStringLiteral("modeId")] = first[QStringLiteral("id")];
            } else {
                m[QStringLiteral("width")] = 0;
                m[QStringLiteral("height")] = 0;
                m[QStringLiteral("refresh")] = 0.0;
            }
        }
        m[QStringLiteral("modes")] = modes;
        result.append(m);
    }
    if (error)
        error->clear();
    return result;
}

QString DisplayConfig::rotationName(int rotation)
{
    switch (rotation) {
    case 2: return QStringLiteral("left");
    case 4: return QStringLiteral("inverted");
    case 8: return QStringLiteral("right");
    default: return QStringLiteral("none");
    }
}

QString DisplayConfig::validate(const QVariantList &config)
{
    int enabled = 0, primary = 0;
    QSet<QString> names;
    for (const QVariant &v : config) {
        const QVariantMap o = v.toMap();
        const QString name = o.value(QStringLiteral("name")).toString();
        if (name.isEmpty() || names.contains(name) || name.contains(QLatin1Char('.')) || name.contains(QLatin1Char(' ')))
            return QObject::tr("An output has no usable name.");
        names.insert(name);
        if (!o.value(QStringLiteral("enabled")).toBool())
            continue;
        enabled++;
        if (o.value(QStringLiteral("primary")).toBool())
            primary++;
        if (o.value(QStringLiteral("modeId")).toString().isEmpty())
            return QObject::tr("The monitor %1 has no resolution chosen.").arg(name);
        const double scale = o.value(QStringLiteral("scale")).toDouble();
        if (scale < 0.5 || scale > 4.0)
            return QObject::tr("The scale of %1 must be between 50% and 400%.").arg(name);
        const int rot = o.value(QStringLiteral("rotation")).toInt();
        if (rot != 1 && rot != 2 && rot != 4 && rot != 8)
            return QObject::tr("The rotation of %1 is not valid.").arg(name);
    }
    if (enabled == 0)
        return QObject::tr("At least one monitor must stay on.");
    if (primary != 1)
        return QObject::tr("Exactly one monitor must be the primary one.");
    return QString();
}

QStringList DisplayConfig::arguments(const QVariantList &config)
{
    QStringList args;
    int priority = 2;
    for (const QVariant &v : config) {
        const QVariantMap o = v.toMap();
        const QString p = QStringLiteral("output.") + o.value(QStringLiteral("name")).toString() + QLatin1Char('.');
        if (!o.value(QStringLiteral("enabled")).toBool()) {
            args << p + QStringLiteral("disable");
            continue;
        }
        args << p + QStringLiteral("enable");
        args << p + QStringLiteral("mode.") + o.value(QStringLiteral("modeId")).toString();
        args << p + QStringLiteral("scale.") + QString::number(o.value(QStringLiteral("scale")).toDouble(), 'g', 4);
        args << p + QStringLiteral("rotation.") + rotationName(o.value(QStringLiteral("rotation")).toInt());
        args << p + QStringLiteral("position.%1,%2").arg(o.value(QStringLiteral("x")).toInt()).arg(o.value(QStringLiteral("y")).toInt());
        args << p + QStringLiteral("priority.") + QString::number(o.value(QStringLiteral("primary")).toBool() ? 1 : priority++);
    }
    return args;
}

// size of an output on the desktop: the mode divided by the scale, width and height swapped when it is turned sideways
static QSizeF logicalSize(const QVariantMap &o)
{
    double w = o.value(QStringLiteral("width")).toDouble(), h = o.value(QStringLiteral("height")).toDouble();
    const double s = qMax(0.5, o.value(QStringLiteral("scale")).toDouble());
    const int rot = o.value(QStringLiteral("rotation")).toInt();
    if (rot == 2 || rot == 8)
        qSwap(w, h);
    return QSizeF(w / s, h / s);
}

QVariantList DisplayConfig::resolved(const QVariantList &draft)
{
    QVariantList outs = draft;
    const int n = outs.size();
    QVector<bool> placed(n, false);
    QVector<QPointF> pos(n);
    int primary = -1;
    for (int i = 0; i < n && primary < 0; i++)
        if (outs[i].toMap().value(QStringLiteral("enabled")).toBool() && outs[i].toMap().value(QStringLiteral("primary")).toBool())
            primary = i;
    if (primary < 0)
        return outs;
    placed[primary] = true;
    pos[primary] = QPointF(0, 0);
    auto indexOf = [&](const QString &name) {
        for (int i = 0; i < n; i++)
            if (outs[i].toMap().value(QStringLiteral("name")).toString() == name)
                return i;
        return -1;
    };
    for (int round = 0; round < n; round++) {
        bool progress = false;
        for (int i = 0; i < n; i++) {
            const QVariantMap o = outs[i].toMap();
            if (placed[i] || !o.value(QStringLiteral("enabled")).toBool())
                continue;
            int a = indexOf(o.value(QStringLiteral("anchor")).toString());
            if (a < 0 || a == i || !outs[a].toMap().value(QStringLiteral("enabled")).toBool())
                a = primary;
            if (!placed[a])
                continue; // its anchor comes later
            const QSizeF as = logicalSize(outs[a].toMap()), sz = logicalSize(o);
            const QString place = o.value(QStringLiteral("place")).toString();
            QPointF p = pos[a];
            if (place == QLatin1String("left"))
                p.setX(pos[a].x() - sz.width());
            else if (place == QLatin1String("above"))
                p.setY(pos[a].y() - sz.height());
            else if (place == QLatin1String("below"))
                p.setY(pos[a].y() + as.height());
            else
                p.setX(pos[a].x() + as.width()); // right (also the default)
            pos[i] = p;
            placed[i] = true;
            progress = true;
        }
        if (!progress)
            break;
    }
    double minx = 0, miny = 0;
    for (int i = 0; i < n; i++)
        if (placed[i]) {
            minx = qMin(minx, pos[i].x());
            miny = qMin(miny, pos[i].y());
        }
    for (int i = 0; i < n; i++) {
        QVariantMap o = outs[i].toMap();
        if (placed[i]) {
            o[QStringLiteral("x")] = qRound(pos[i].x() - minx);
            o[QStringLiteral("y")] = qRound(pos[i].y() - miny);
        }
        outs[i] = o;
    }
    return outs;
}

QString DisplayConfig::apply(const QVariantList &draft)
{
    const QVariantList config = resolved(draft);
    const QString bad = validate(config);
    if (!bad.isEmpty())
        return bad;
    const QVariantList before = m_outputs;
    const QString err = run(arguments(config));
    if (!err.isEmpty())
        return err;
    m_previous = before;
    refresh();
    return QString();
}

QString DisplayConfig::revert()
{
    if (m_previous.isEmpty())
        return QString();
    const QVariantList back = m_previous;
    const QString err = run(arguments(back));
    m_previous.clear();
    refresh();
    return err;
}

void DisplayConfig::keep()
{
    m_previous.clear();
}

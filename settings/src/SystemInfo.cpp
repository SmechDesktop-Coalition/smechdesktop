// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "SystemInfo.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QClipboard>
#include <QProcess>
#include <QRegularExpression>
#include <QScreen>
#include <QStorageInfo>
#include <QSysInfo>
#include <QVariantMap>

namespace
{
QVariantMap row(const QString &label, const QString &value)
{
    return {{QStringLiteral("label"), label}, {QStringLiteral("value"), value}};
}
QVariantMap section(const QString &title, const QVariantList &rows)
{
    return {{QStringLiteral("title"), title}, {QStringLiteral("rows"), rows}};
}
} // namespace

SystemInfo::SystemInfo(const QString &root, QObject *parent)
    : QObject(parent)
    , m_root(root.endsWith(QLatin1Char('/')) ? root.chopped(1) : root)
{
}

QString SystemInfo::readFile(const QString &path) const
{
    QFile f(m_root + path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

QString SystemInfo::humanBytes(qint64 bytes)
{
    const double gib = bytes / (1024.0 * 1024.0 * 1024.0);
    if (gib >= 1.0)
        return QStringLiteral("%1 GiB").arg(gib, 0, 'f', 1);
    return QStringLiteral("%1 MiB").arg(qRound(bytes / (1024.0 * 1024.0)));
}

QString SystemInfo::humanDuration(qint64 seconds)
{
    const qint64 days = seconds / 86400, hours = (seconds % 86400) / 3600, minutes = (seconds % 3600) / 60;
    auto unit = [](qint64 n, const char *one, const char *many) { return QStringLiteral("%1 %2").arg(n).arg(QLatin1String(n == 1 ? one : many)); };
    if (days > 0)
        return unit(days, "day", "days") + QStringLiteral(", ") + unit(hours, "hour", "hours");
    if (hours > 0)
        return unit(hours, "hour", "hours") + QStringLiteral(", ") + unit(minutes, "minute", "minutes");
    return unit(minutes, "minute", "minutes");
}

QString SystemInfo::osValue(const QString &key) const
{
    const QStringList lines = readFile(QStringLiteral("/etc/os-release")).split(QLatin1Char('\n'));
    for (const QString &l : lines) {
        if (l.startsWith(key + QLatin1Char('='))) {
            QString v = l.mid(key.size() + 1).trimmed();
            if (v.size() >= 2 && (v.startsWith(QLatin1Char('"')) || v.startsWith(QLatin1Char('\''))))
                v = v.mid(1, v.size() - 2);
            return v;
        }
    }
    return QString();
}

QString SystemInfo::cpuModel(int *threads) const
{
    const QStringList lines = readFile(QStringLiteral("/proc/cpuinfo")).split(QLatin1Char('\n'));
    QString model;
    int n = 0;
    for (const QString &l : lines) {
        if (l.startsWith(QLatin1String("processor")))
            ++n;
        else if (model.isEmpty() && l.startsWith(QLatin1String("model name"))) {
            const int c = l.indexOf(QLatin1Char(':'));
            if (c >= 0)
                model = l.mid(c + 1).simplified();
        }
    }
    *threads = n;
    return model;
}

qint64 SystemInfo::memKiB(const QString &key) const
{
    static const QRegularExpression num(QStringLiteral("(\\d+)"));
    for (const QString &l : readFile(QStringLiteral("/proc/meminfo")).split(QLatin1Char('\n'))) {
        if (l.startsWith(key + QLatin1Char(':'))) {
            const auto m = num.match(l);
            return m.hasMatch() ? m.captured(1).toLongLong() : -1;
        }
    }
    return -1;
}

QStringList SystemInfo::graphicsDrivers() const
{
    QStringList out;
    const QDir drm(m_root + QStringLiteral("/sys/class/drm"));
    const QStringList cards = drm.entryList({QStringLiteral("card[0-9]*")}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &c : cards) {
        if (c.contains(QLatin1Char('-'))) // card0-HDMI-A-1 and friends are connectors
            continue;
        QFile f(drm.filePath(c + QStringLiteral("/device/uevent")));
        if (!f.open(QIODevice::ReadOnly))
            continue;
        for (const QString &l : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'))) {
            if (l.startsWith(QLatin1String("DRIVER="))) {
                out << l.mid(7);
                break;
            }
        }
    }
    return out;
}

QString SystemInfo::packageVersion(const QString &package)
{
    QProcess p;
    p.start(QStringLiteral("dpkg-query"), {QStringLiteral("-W"), QStringLiteral("-f=${Version}"), package});
    if (!p.waitForFinished(2000) || p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0)
        return QString();
    return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
}

QVariantList SystemInfo::sections() const
{
    const QString na = tr("unknown");
    const bool isReal = m_root.isEmpty(); // the root "/" is stored without its slash; only the real system has packages and a disk to ask
    QVariantList result;

    // ---- software
    QVariantList sw;
    const QString pretty = osValue(QStringLiteral("PRETTY_NAME"));
    sw << row(tr("Operating system"), pretty.isEmpty() ? na : pretty);
    const QString kernel = QSysInfo::kernelVersion();
    sw << row(tr("Kernel"), kernel.isEmpty() ? na : kernel);
    sw << row(tr("Architecture"), QSysInfo::currentCpuArchitecture());
    sw << row(tr("Qt"), QString::fromLatin1(qVersion()));
    result << section(tr("Software"), sw);

    // ---- SmechDesktop components (versions of the installed packages)
    QVariantList desk;
    for (const auto &p : {std::pair<QString, QString>{tr("SmechDesktop"), QStringLiteral("smechdesktop-generic")},
                          std::pair<QString, QString>{tr("KWin"), QStringLiteral("kwin-smechdesktop")},
                          std::pair<QString, QString>{tr("SmechBar"), QStringLiteral("smechbar")}}) {
        const QString v = isReal ? packageVersion(p.second) : QString();
        desk << row(p.first, v.isEmpty() ? tr("not installed") : v);
    }
    const QString de = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
    const QString st = qEnvironmentVariable("XDG_SESSION_TYPE");
    desk << row(tr("Session"), de.isEmpty() && st.isEmpty() ? na : (de + QStringLiteral(" (") + (st.isEmpty() ? na : st) + QLatin1Char(')')));
    result << section(tr("Desktop"), desk);

    // ---- hardware
    QVariantList hw;
    int threads = 0;
    const QString cpu = cpuModel(&threads);
    hw << row(tr("Processor"), cpu.isEmpty() ? na : (threads > 0 ? tr("%1 (%2 threads)").arg(cpu).arg(threads) : cpu));
    const qint64 total = memKiB(QStringLiteral("MemTotal")), avail = memKiB(QStringLiteral("MemAvailable"));
    hw << row(tr("Memory"), total < 0 ? na : (avail < 0 ? humanBytes(total * 1024) : tr("%1, %2 available").arg(humanBytes(total * 1024), humanBytes(avail * 1024))));
    const QStringList gpus = graphicsDrivers();
    hw << row(tr("Graphics driver"), gpus.isEmpty() ? na : gpus.join(QStringLiteral(", ")));
    if (isReal) {
        const QStorageInfo root = QStorageInfo::root();
        if (root.isValid())
            hw << row(tr("Disk (/)"), tr("%1, %2 free").arg(humanBytes(root.bytesTotal()), humanBytes(root.bytesAvailable())));
    }
    result << section(tr("Hardware"), hw);

    // ---- screens (only when a GUI is running)
    if (qGuiApp) {
        QVariantList scr;
        int i = 1;
        for (QScreen *s : QGuiApplication::screens()) {
            const QSize sz = s->size() * s->devicePixelRatio();
            scr << row(tr("Screen %1").arg(i++),
                       tr("%1: %2 × %3 at %4 Hz, scale %5").arg(s->name()).arg(sz.width()).arg(sz.height()).arg(qRound(s->refreshRate())).arg(s->devicePixelRatio()));
        }
        if (!scr.isEmpty())
            result << section(tr("Display"), scr);
    }

    // ---- uptime
    const QString up = readFile(QStringLiteral("/proc/uptime")).split(QLatin1Char(' ')).value(0);
    bool ok = false;
    const double secs = up.toDouble(&ok);
    QVariantList run;
    run << row(tr("Host name"), QSysInfo::machineHostName());
    run << row(tr("Uptime"), ok ? humanDuration(static_cast<qint64>(secs)) : na);
    result << section(tr("Running"), run);
    return result;
}

QString SystemInfo::asText() const
{
    QString text;
    for (const QVariant &sv : sections()) {
        const QVariantMap s = sv.toMap();
        text += s.value(QStringLiteral("title")).toString() + QLatin1Char('\n');
        for (const QVariant &rv : s.value(QStringLiteral("rows")).toList()) {
            const QVariantMap r = rv.toMap();
            text += QStringLiteral("  ") + r.value(QStringLiteral("label")).toString() + QStringLiteral(": ") + r.value(QStringLiteral("value")).toString()
                + QLatin1Char('\n');
        }
        text += QLatin1Char('\n');
    }
    return text.trimmed() + QLatin1Char('\n');
}

void SystemInfo::copyToClipboard() const
{
    if (QGuiApplication::clipboard())
        QGuiApplication::clipboard()->setText(asText());
}

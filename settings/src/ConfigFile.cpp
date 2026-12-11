// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "ConfigFile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

ConfigFile::ConfigFile(const QString &path)
    : m_path(path)
{
}

bool ConfigFile::isHeader(const QString &line)
{
    const QString t = line.trimmed();
    return t.size() >= 2 && t.startsWith(QLatin1Char('[')) && t.endsWith(QLatin1Char(']'));
}

bool ConfigFile::parseKeyLine(const QString &line, QString *key, QString *value)
{
    const QString t = line.trimmed();
    if (t.isEmpty() || t.startsWith(QLatin1Char('#')) || t.startsWith(QLatin1Char(';')) || t.startsWith(QLatin1Char('[')))
        return false;
    const int eq = t.indexOf(QLatin1Char('='));
    if (eq <= 0)
        return false;
    if (key)
        *key = t.left(eq).trimmed();
    if (value)
        *value = t.mid(eq + 1).trimmed();
    return true;
}

bool ConfigFile::load()
{
    m_lines.clear();
    m_dirty = false;
    QFile f(m_path);
    if (!f.exists())
        return true;
    if (!f.open(QIODevice::ReadOnly))
        return false;
    QString text = QString::fromUtf8(f.readAll());
    if (text.endsWith(QLatin1Char('\n')))
        text.chop(1);
    if (!text.isEmpty() || f.size() > 0) {
        m_lines = text.split(QLatin1Char('\n'));
        for (QString &l : m_lines) {
            if (l.endsWith(QLatin1Char('\r')))
                l.chop(1);
        }
    }
    return true;
}

bool ConfigFile::findSection(const QString &section, Range *range) const
{
    if (section.isEmpty()) {
        int end = m_lines.size();
        for (int i = 0; i < m_lines.size(); ++i) {
            if (isHeader(m_lines.at(i))) {
                end = i;
                break;
            }
        }
        *range = {-1, 0, end};
        return true;
    }
    const QString wanted = QLatin1Char('[') + section + QLatin1Char(']');
    for (int i = 0; i < m_lines.size(); ++i) {
        if (m_lines.at(i).trimmed() == wanted) {
            int end = m_lines.size();
            for (int j = i + 1; j < m_lines.size(); ++j) {
                if (isHeader(m_lines.at(j))) {
                    end = j;
                    break;
                }
            }
            *range = {i, i + 1, end};
            return true;
        }
    }
    return false;
}

int ConfigFile::findKey(const Range &range, const QString &key) const
{
    for (int i = range.begin; i < range.end; ++i) {
        QString k;
        if (parseKeyLine(m_lines.at(i), &k, nullptr) && k == key)
            return i;
    }
    return -1;
}

bool ConfigFile::contains(const QString &section, const QString &key) const
{
    Range r;
    return findSection(section, &r) && findKey(r, key) >= 0;
}

QString ConfigFile::value(const QString &section, const QString &key, const QString &fallback) const
{
    Range r;
    if (!findSection(section, &r))
        return fallback;
    const int i = findKey(r, key);
    if (i < 0)
        return fallback;
    QString v;
    parseKeyLine(m_lines.at(i), nullptr, &v);
    return v;
}

void ConfigFile::setValue(const QString &section, const QString &key, const QString &value)
{
    const QString newLine = key + QLatin1Char('=') + value;
    Range r;
    if (!findSection(section, &r)) {
        if (!m_lines.isEmpty() && !m_lines.last().trimmed().isEmpty())
            m_lines << QString();
        m_lines << QLatin1Char('[') + section + QLatin1Char(']');
        m_lines << newLine;
        m_dirty = true;
        return;
    }
    const int k = findKey(r, key);
    if (k >= 0) {
        QString current;
        parseKeyLine(m_lines.at(k), nullptr, &current);
        if (current != value) { // the same value changes nothing, not even the spacing of the line
            m_lines[k] = newLine;
            m_dirty = true;
        }
        return;
    }
    int pos = r.end;
    while (pos > r.begin && m_lines.at(pos - 1).trimmed().isEmpty())
        --pos;
    m_lines.insert(pos, newLine);
    m_dirty = true;
}

bool ConfigFile::remove(const QString &section, const QString &key)
{
    Range r;
    if (!findSection(section, &r))
        return false;
    const int k = findKey(r, key);
    if (k < 0)
        return false;
    m_lines.removeAt(k);
    m_dirty = true;
    return true;
}

bool ConfigFile::save(QString *error)
{
    if (!m_dirty)
        return true;
    const QString dir = QFileInfo(m_path).absolutePath();
    if (!QDir().mkpath(dir)) {
        if (error)
            *error = QStringLiteral("Cannot create %1").arg(dir);
        return false;
    }
    QSaveFile f(m_path); // writes a temporary file next to the target and renames it over the target on commit
    if (!f.open(QIODevice::WriteOnly)) {
        if (error)
            *error = QStringLiteral("Cannot write %1: %2").arg(m_path, f.errorString());
        return false;
    }
    const QByteArray data = m_lines.isEmpty() ? QByteArray() : (m_lines.join(QLatin1Char('\n')) + QLatin1Char('\n')).toUtf8();
    if (f.write(data) != data.size() || !f.commit()) {
        if (error)
            *error = QStringLiteral("Cannot write %1: %2").arg(m_path, f.errorString());
        return false;
    }
    m_dirty = false;
    return true;
}

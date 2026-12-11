// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include <QString>
#include <QStringList>

// An editor for INI-style files (smechbar.conf, smechdesktop-branding.conf, kwinrc) that changes only the keys it is
// asked to change.  Everything else in the file (comments, blank lines, unknown keys, their order) is written back as
// it was.  A file without "[section]" headers (smechbar.conf) uses the empty section name "".  Writes are atomic: the
// new content goes to a temporary file in the same directory that replaces the old one in a single rename.
class ConfigFile
{
public:
    explicit ConfigFile(const QString &path);

    QString path() const { return m_path; }

    // A missing file counts as an empty file.  Returns false only when the file exists and cannot be read.
    bool load();

    bool contains(const QString &section, const QString &key) const;
    QString value(const QString &section, const QString &key, const QString &fallback = QString()) const;

    void setValue(const QString &section, const QString &key, const QString &value);
    bool remove(const QString &section, const QString &key);

    bool isDirty() const { return m_dirty; }

    // Does nothing when nothing changed.  Creates the parent directory if needed.
    bool save(QString *error = nullptr);

private:
    struct Range
    {
        int header; // index of the "[section]" line, -1 for the part before the first header
        int begin;  // first body line
        int end;    // one past the last body line
    };

    bool findSection(const QString &section, Range *range) const;
    int findKey(const Range &range, const QString &key) const;
    static bool isHeader(const QString &line);
    static bool parseKeyLine(const QString &line, QString *key, QString *value);

    QString m_path;
    QStringList m_lines;
    bool m_dirty = false;
};

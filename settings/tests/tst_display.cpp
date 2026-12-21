// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "DisplayConfig.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

// What `kscreen-doctor -j` printed in a nested KWin (one output), plus a second, disabled monitor.
static const char *kSample = R"JSON({
  "features": 255,
  "outputs": [
    { "clones": [], "connected": true, "currentModeId": "1", "enabled": true, "id": 1, "name": "WL-0",
      "modes": [ { "id": "1", "name": "1920x1080@60", "refreshRate": 60, "size": {"height": 1080, "width": 1920} },
                 { "id": "2", "name": "1280x720@60", "refreshRate": 60, "size": {"height": 720, "width": 1280} } ],
      "pos": {"x": 0, "y": 0}, "priority": 1, "rotation": 1, "scale": 1, "size": {"height": 1080, "width": 1920}, "type": 0 },
    { "clones": [], "connected": true, "currentModeId": "", "enabled": false, "id": 2, "name": "HDMI-A-1",
      "modes": [ { "id": "7", "name": "2560x1440@144", "refreshRate": 143.9, "size": {"height": 1440, "width": 2560} } ],
      "pos": {"x": 0, "y": 0}, "priority": 0, "rotation": 1, "scale": 1, "size": {"height": 0, "width": 0}, "type": 0 },
    { "clones": [], "connected": false, "currentModeId": "", "enabled": false, "id": 3, "name": "DP-9", "modes": [],
      "pos": {"x": 0, "y": 0}, "priority": 0, "rotation": 1, "scale": 1, "size": {"height": 0, "width": 0}, "type": 0 }
  ] })JSON";

static QVariantMap out(const QString &name, bool enabled, bool primary, int w, int h, double scale = 1, int rot = 1, const QString &place = QString(),
                       const QString &anchor = QString())
{
    QVariantMap m{{"name", name}, {"enabled", enabled}, {"primary", primary}, {"width", w}, {"height", h}, {"scale", scale}, {"rotation", rot},
                  {"modeId", "1"}, {"x", 0}, {"y", 0}};
    if (!place.isEmpty())
        m["place"] = place;
    if (!anchor.isEmpty())
        m["anchor"] = anchor;
    return m;
}

class TstDisplay : public QObject
{
    Q_OBJECT
private slots:
    void parsesTheRealFormat()
    {
        QString err;
        const QVariantList outs = DisplayConfig::parse(kSample, &err);
        QVERIFY(err.isEmpty());
        QCOMPARE(outs.size(), 2); // the unplugged DP-9 is left out
        const QVariantMap a = outs[0].toMap();
        QCOMPARE(a["name"].toString(), QString("WL-0"));
        QVERIFY(a["primary"].toBool());
        QCOMPARE(a["width"].toInt(), 1920);
        QCOMPARE(a["refresh"].toDouble(), 60.0);
        QCOMPARE(a["modes"].toList().size(), 2);
        const QVariantMap b = outs[1].toMap();
        QVERIFY(!b["enabled"].toBool());
        QVERIFY(!b["primary"].toBool());
        QCOMPARE(b["width"].toInt(), 2560); // no current mode: the first one is shown
        QCOMPARE(b["modeId"].toString(), QString("7"));
    }

    void garbageIsAnError()
    {
        QString err;
        QVERIFY(DisplayConfig::parse("not json", &err).isEmpty());
        QVERIFY(!err.isEmpty());
    }

    void validation()
    {
        QVERIFY(DisplayConfig::validate({out("A", true, true, 1920, 1080)}).isEmpty());
        QVERIFY(!DisplayConfig::validate({out("A", false, false, 1920, 1080)}).isEmpty());                              // everything off
        QVERIFY(!DisplayConfig::validate({out("A", true, true, 1920, 1080), out("B", true, true, 1920, 1080)}).isEmpty()); // two primaries
        QVERIFY(!DisplayConfig::validate({out("A", true, false, 1920, 1080)}).isEmpty());                               // no primary
        QVERIFY(!DisplayConfig::validate({out("A", true, true, 1920, 1080, 9.0)}).isEmpty());                           // scale out of range
        QVERIFY(!DisplayConfig::validate({out("A", true, true, 1920, 1080, 1, 3)}).isEmpty());                          // bad rotation
        QVERIFY(!DisplayConfig::validate({out("A.B", true, true, 1920, 1080)}).isEmpty());                              // a dot would break the argument
    }

    void positionsRight()
    {
        const QVariantList r = DisplayConfig::resolved({out("A", true, true, 1920, 1080), out("B", true, false, 1280, 720, 1, 1, "right", "A")});
        QCOMPARE(r[1].toMap()["x"].toInt(), 1920);
        QCOMPARE(r[1].toMap()["y"].toInt(), 0);
    }

    void positionsLeftAboveBelowAreShiftedToZero()
    {
        QVariantList r = DisplayConfig::resolved({out("A", true, true, 1920, 1080), out("B", true, false, 1280, 720, 1, 1, "left", "A")});
        QCOMPARE(r[0].toMap()["x"].toInt(), 1280); // the whole layout moves so that nothing is negative
        QCOMPARE(r[1].toMap()["x"].toInt(), 0);
        r = DisplayConfig::resolved({out("A", true, true, 1920, 1080), out("B", true, false, 1280, 720, 1, 1, "above", "A")});
        QCOMPARE(r[0].toMap()["y"].toInt(), 720);
        QCOMPARE(r[1].toMap()["y"].toInt(), 0);
        r = DisplayConfig::resolved({out("A", true, true, 1920, 1080), out("B", true, false, 1280, 720, 1, 1, "below", "A")});
        QCOMPARE(r[1].toMap()["y"].toInt(), 1080);
    }

    void scaleAndRotationChangeTheLogicalSize()
    {
        // A at 200% is 960 wide on the desktop; B (turned sideways) goes right of it
        const QVariantList r = DisplayConfig::resolved({out("A", true, true, 1920, 1080, 2.0), out("B", true, false, 1280, 720, 1, 2, "right", "A")});
        QCOMPARE(r[1].toMap()["x"].toInt(), 960);
        // C is placed right of B, whose logical width is its height (720) because it is turned
        const QVariantList q = DisplayConfig::resolved({out("A", true, true, 1920, 1080), out("B", true, false, 1280, 720, 1, 2, "right", "A"),
                                                  out("C", true, false, 800, 600, 1, 1, "right", "B")});
        QCOMPARE(q[2].toMap()["x"].toInt(), 1920 + 720);
    }

    void aDisabledOutputKeepsNoPosition()
    {
        const QVariantList r = DisplayConfig::resolved({out("A", true, true, 1920, 1080), out("B", false, false, 1280, 720, 1, 1, "right", "A")});
        QCOMPARE(r[1].toMap()["x"].toInt(), 0);
    }

    void argumentsAreOneAtomicCall()
    {
        const QVariantList cfg = DisplayConfig::resolved({out("A", true, true, 1920, 1080, 1.5, 1), out("B", true, false, 1280, 720, 1, 8, "right", "A"),
                                                    out("C", false, false, 800, 600)});
        const QStringList a = DisplayConfig::arguments(cfg);
        QVERIFY(a.contains("output.A.enable"));
        QVERIFY(a.contains("output.A.mode.1"));
        QVERIFY(a.contains("output.A.scale.1.5"));
        QVERIFY(a.contains("output.A.rotation.none"));
        QVERIFY(a.contains("output.A.position.0,0"));
        QVERIFY(a.contains("output.A.priority.1"));
        QVERIFY(a.contains("output.B.rotation.right"));
        QVERIFY(a.contains("output.B.position.1280,0")); // 1920 / 1.5
        QVERIFY(a.contains("output.B.priority.2"));
        QVERIFY(a.contains("output.C.disable"));
        QVERIFY(!a.contains("output.C.mode.1"));
    }

    void applyAndRevertRunTheTool()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString json = dir.filePath("sample.json"), log = dir.filePath("calls.log"), tool = dir.filePath("kscreen-doctor");
        {
            QFile f(json);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(kSample);
        }
        {
            QFile f(tool);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray("#!/bin/sh\nif [ \"$1\" = \"-j\" ]; then cat '") + json.toUtf8() + "'; else echo \"$@\" >> '" + log.toUtf8() + "'; fi\n");
            f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        }
        DisplayConfig d(tool);
        d.refresh();
        QVERIFY(d.available());
        QCOMPARE(d.outputs().size(), 2);

        // turn the second monitor on, to the right
        QVariantList draft = d.outputs();
        QVariantMap b = draft[1].toMap();
        b["enabled"] = true;
        b["place"] = "right";
        b["anchor"] = "WL-0";
        draft[1] = b;
        QVERIFY2(d.apply(draft).isEmpty(), "apply failed");
        QVERIFY(d.hasPrevious());
        QString calls = QString::fromUtf8([&] { QFile f(log); f.open(QIODevice::ReadOnly); return f.readAll(); }());
        QVERIFY(calls.contains("output.HDMI-A-1.enable"));
        QVERIFY(calls.contains("output.HDMI-A-1.position.1920,0"));

        QVERIFY(d.revert().isEmpty()); // back to the state before: HDMI-A-1 off
        QVERIFY(!d.hasPrevious());
        calls = QString::fromUtf8([&] { QFile f(log); f.open(QIODevice::ReadOnly); return f.readAll(); }());
        QVERIFY(calls.contains("output.HDMI-A-1.disable"));
    }

    void noToolMeansNotAvailable()
    {
        DisplayConfig d(QStringLiteral("/nonexistent/kscreen-doctor"));
        d.refresh();
        QVERIFY(!d.available());
        QVERIFY(!d.error().isEmpty());
    }

    void badDraftIsRefusedWithoutRunningAnything()
    {
        DisplayConfig d(QStringLiteral("/nonexistent/kscreen-doctor"));
        QVERIFY(!d.apply({out("A", false, false, 1920, 1080)}).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TstDisplay)
#include "tst_display.moc"

// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media_identifier.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace ol;

namespace {

// 128 KiB of bytes i % 256: first and last chunk are the same pattern.
QString writePattern(const QTemporaryDir &dir, const QString &name, qint64 size)
{
    const QString path = dir.filePath(name);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return {};
    QByteArray data(size, Qt::Uninitialized);
    for (qint64 i = 0; i < size; ++i)
        data[i] = char(i % 256);
    f.write(data);
    return path;
}

} // namespace

class TestMediaIdentifier : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void knownValue()
    {
        // Checked against a byte-by-byte reimplementation of the algorithm.
        QTemporaryDir dir;
        const QString path = writePattern(dir, QStringLiteral("a.mkv"), 131072);
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray all = f.readAll();
        quint64 expected = 131072;
        for (qint64 off : {qint64(0), qint64(131072 - 65536)})
            for (qint64 i = 0; i < 65536; i += 8) {
                quint64 w = 0;
                for (int b = 7; b >= 0; --b)
                    w = (w << 8) | quint8(all[off + i + b]);
                expected += w;
            }
        const auto key = MediaIdentifier::computeNow(path);
        QVERIFY(key);
        QCOMPARE(key->hash, QStringLiteral("%1").arg(expected, 16, 16, QLatin1Char('0')));
        QCOMPARE(key->size, 131072);
    }

    void survivesRename()
    {
        QTemporaryDir dir;
        const QString path = writePattern(dir, QStringLiteral("Episode 01.mkv"), 200000);
        const auto before = MediaIdentifier::computeNow(path);
        QVERIFY(QFile::rename(path, dir.filePath(QStringLiteral("renamed.mkv"))));
        const auto after = MediaIdentifier::computeNow(dir.filePath(QStringLiteral("renamed.mkv")));
        QVERIFY(before && after);
        QCOMPARE(*before, *after);
    }

    void differentFilesDiffer()
    {
        QTemporaryDir dir;
        const auto a = MediaIdentifier::computeNow(writePattern(dir, QStringLiteral("a"), 200000));
        const auto b = MediaIdentifier::computeNow(writePattern(dir, QStringLiteral("b"), 200008));
        QVERIFY(a && b);
        QVERIFY(a->hash != b->hash);
    }

    void errors()
    {
        QTemporaryDir dir;
        QCOMPARE(MediaIdentifier::computeNow(dir.filePath(QStringLiteral("missing"))).error().code,
                 Error::Code::NotFound);
        QCOMPARE(MediaIdentifier::computeNow(writePattern(dir, QStringLiteral("tiny"), 100)).error().code,
                 Error::Code::Unsupported);
    }

    void streamsUseTheirLocation()
    {
        const auto key = MediaIdentifier::computeNow(QStringLiteral("av://lavfi:testsrc"));
        QVERIFY(key);
        QCOMPARE(key->hash, QStringLiteral("url:av://lavfi:testsrc"));
    }

    void identifyRunsOffThread()
    {
        QTemporaryDir dir;
        const QString path = writePattern(dir, QStringLiteral("a.mkv"), 200000);
        MediaIdentifier identifier;
        auto future = identifier.identify(path);
        future.waitForFinished();
        QCOMPARE(future.result().value(), MediaIdentifier::computeNow(path).value());
    }
};

QTEST_GUILESS_MAIN(TestMediaIdentifier)
#include "tst_media_identifier.moc"

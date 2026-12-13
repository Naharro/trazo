#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QtTest>

#include "backend.h"
#include "drawings.h"
#include "glyphs.h"
#include "theme.h"
#include "translator.h"

class TrazoTests : public QObject {
    Q_OBJECT

private slots:
    // Follows every stroke point by point, lifting between strokes.
    static void traceAll(Backend &backend)
    {
        while (!backend.completed()) {
            const auto stroke = backend.strokes()[backend.currentStroke()];
            const int at = backend.currentStroke();
            QVERIFY(backend.press(stroke.first()));
            for (const QPointF &p : stroke)
                backend.move(p);
            backend.release();
            QVERIFY(backend.currentStroke() > at);
        }
    }

    void everyLetterCanBeTraced()
    {
        const QString letters = Backend::sequence() + QStringLiteral("áéíóúüÁÉÍÓÚÜ");
        for (QChar c : letters) {
            Backend backend;
            backend.setText(QString(c));
            QVERIFY2(backend.missing().isEmpty(), qPrintable(QString(c)));
            QVERIFY2(backend.strokeCount() > 0, qPrintable(QString(c)));
            QSignalSpy finished(&backend, &Backend::finished);
            traceAll(backend);
            QCOMPARE(finished.count(), 1);
        }
    }

    void everyDrawingCanBeTraced()
    {
        Backend backend;
        for (int i = 0; i < Drawings::all().size(); ++i) {
            backend.setDrawing(i);
            QVERIFY(backend.drawingMode());
            QVERIFY2(backend.strokeCount() > 0, qPrintable(Drawings::all()[i].name));
            QVERIFY(backend.currentDrawing());
            const QRectF bounds = backend.bounds();
            for (const auto &stroke : backend.strokes())
                for (const QPointF &p : stroke)
                    QVERIFY2(bounds.contains(p), qPrintable(Drawings::all()[i].name));
            QSignalSpy finished(&backend, &Backend::finished);
            traceAll(backend);
            QCOMPARE(finished.count(), 1);
        }
    }

    void modesSwitchBetweenTextAndDrawings()
    {
        Backend backend;
        backend.setText("casa");
        backend.setDrawingMode(true);
        QCOMPARE(backend.strokeCount(), Drawings::all()[0].strokes.size());
        backend.next();
        QCOMPARE(backend.drawing(), 1);
        backend.previous();
        backend.previous();
        QCOMPARE(backend.drawing(), Drawings::all().size() - 1);
        backend.setDrawingMode(false);
        QCOMPARE(backend.text(), QString("casa"));
        QCOMPARE(backend.strokeCount(), 6);
        // Typing always goes back to letters.
        backend.setDrawingMode(true);
        backend.setText("casa");
        QVERIFY(!backend.drawingMode());
    }

    void glyphsStayInsideTheNotebook()
    {
        for (QChar c : Backend::sequence() + QStringLiteral("ÁÜíñ")) {
            const auto glyph = Glyphs::glyph(c);
            QVERIFY(glyph);
            for (const QString &path : glyph->strokes)
                for (const QPointF &p : Glyphs::outline(path)) {
                    QVERIFY2(p.x() >= -4 && p.x() <= glyph->width + 4, qPrintable(QString(c) + " " + path));
                    QVERIFY2(p.y() >= Glyphs::Top && p.y() <= Glyphs::Bottom, qPrintable(QString(c) + " " + path));
                }
        }
    }

    void wordsLayOutLettersInARow()
    {
        Backend backend;
        backend.setText("casa");
        QCOMPARE(backend.strokeCount(), 1 + 2 + 1 + 2);
        QVERIFY(backend.strokes()[1].first().x() > backend.strokes()[0].last().x());
        traceAll(backend);
        QVERIFY(backend.completed());
    }

    void unknownCharactersAreReported()
    {
        Backend backend;
        backend.setText("a#b");
        QCOMPARE(backend.missing(), QString("#"));
        QCOMPARE(backend.strokeCount(), 1 + 1 + 2);
        QVERIFY(!backend.supports("ç#"));
        QVERIFY(backend.supports("Ñandú"));
    }

    void mustStartAtTheGreenDot()
    {
        Backend backend;
        backend.setText("L");
        QSignalSpy missed(&backend, &Backend::missed);
        QVERIFY(!backend.press(QPointF(50, 50)));
        QCOMPARE(missed.count(), 1);
        QVERIFY(!backend.started());
    }

    void cannotShortcutAcrossTheLetter()
    {
        Backend backend;
        backend.setText("O");
        // The O ends where it starts; dragging on the spot must not finish it.
        const QPointF top = backend.strokes()[0].first();
        QVERIFY(backend.press(top));
        backend.move(top + QPointF(-1, 1));
        backend.move(top);
        QVERIFY(!backend.completed());
        QVERIFY(backend.progressIndex() < 5);
    }

    void wanderingOffStopsAndResumes()
    {
        Backend backend;
        backend.setText("I");
        QSignalSpy lost(&backend, &Backend::lost);
        QVERIFY(backend.press(QPointF(7, 0)));
        backend.move(QPointF(7, 50));
        const int reached = backend.progressIndex();
        QVERIFY(reached > 20);
        backend.move(QPointF(120, 50));
        QCOMPARE(lost.count(), 1);
        QVERIFY(!backend.tracing());
        QCOMPARE(backend.progressIndex(), reached);
        // Picks up from where it stopped, not from the top.
        QVERIFY(!backend.press(QPointF(7, 0)));
        QVERIFY(backend.press(QPointF(7, 50)));
        backend.move(QPointF(7, 100));
        QVERIFY(backend.completed());
    }

    void smallLettersForgiveAFingertip()
    {
        Backend backend;
        backend.setText("A");
        QVERIFY(!backend.press(QPointF(40, 40)));
        backend.setFingerSize(40);
        QVERIFY(backend.press(QPointF(40, 40)));
    }

    void fastSwipesStillCount()
    {
        Backend backend;
        backend.setText("l");
        QVERIFY(backend.press(QPointF(7, 0)));
        backend.move(QPointF(7, 100));
        QVERIFY(backend.completed());
    }

    void undoTakesBackTheLastStroke()
    {
        Backend backend;
        backend.setText("T");
        QVERIFY(backend.press(QPointF(35, 0)));
        backend.move(QPointF(35, 100));
        backend.release();
        QCOMPARE(backend.currentStroke(), 1);
        backend.undo();
        QCOMPARE(backend.currentStroke(), 0);
        QVERIFY(!backend.started());
        backend.redo();
        QCOMPARE(backend.currentStroke(), 1);
    }

    void nextWalksTheAlphabet()
    {
        Backend backend;
        backend.setText("N");
        backend.next();
        QCOMPARE(backend.text(), QString("Ñ"));
        backend.setText("9");
        backend.next();
        QCOMPARE(backend.text(), QString("A"));
        backend.previous();
        QCOMPARE(backend.text(), QString("9"));
    }

    void carDrivesTheRouteAndHopsBetweenStrokes()
    {
        Backend backend;
        backend.setText("T");
        QCOMPARE(backend.carPose(0).position, QPointF(35, 0));
        QCOMPARE(backend.carPose(1).position, QPointF(70, 0));
        QCOMPARE(backend.carPose(0.2).lift, 0.0);
        QVERIFY(qAbs(backend.carPose(0.2).angle - 90) < 1);
        bool hopped = false;
        for (double t = 0; t <= 1; t += 0.01)
            hopped = hopped || backend.carPose(t).lift > 5;
        QVERIFY(hopped);
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        QFile colors(dir.path() + "/theme/colors.toml");
        QVERIFY(colors.open(QIODevice::WriteOnly));
        colors.write("accent = \"#112233\"\n");
        colors.close();

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        auto write = [](const QString &path, const QByteArray &data) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
        };
        QVERIFY(write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n"));
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(write(response, "{\"int\":0}"));

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(write(response, "{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "ru\n");
        write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"}})");
        write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(TrazoTests)
#include "trazo_tests.moc"

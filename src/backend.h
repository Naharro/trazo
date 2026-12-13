#pragma once

#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QStack>
#include <QVector>
#include <algorithm>

#include "drawings.h"

// Where the car is along the finished route, in letter units.
struct CarPose {
    QPointF position;
    double angle = 0;   // degrees, 0 facing right, clockwise on screen
    double lift = 0;    // how high it jumps between strokes
};

// The letters or word being traced and how far the child has got.
//
// Every stroke is a polyline with points 2 units apart. Progress is the
// current stroke and the index of the furthest point the finger has reached
// on it, so a child who lifts their finger picks up where they left off.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(QString missing READ missing NOTIFY textChanged)
    Q_PROPERTY(int strokeCount READ strokeCount NOTIFY textChanged)
    Q_PROPERTY(double journeyLength READ journeyLength NOTIFY textChanged)
    Q_PROPERTY(int currentStroke READ currentStroke NOTIFY progressChanged)
    Q_PROPERTY(bool started READ started NOTIFY progressChanged)
    Q_PROPERTY(bool completed READ completed NOTIFY progressChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY progressChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY progressChanged)
    Q_PROPERTY(bool drawingMode READ drawingMode WRITE setDrawingMode NOTIFY textChanged)
    Q_PROPERTY(int drawing READ drawing WRITE setDrawing NOTIFY textChanged)
    Q_PROPERTY(QStringList drawingNames READ drawingNames CONSTANT)

public:
    static constexpr int MaxLength = 12;
    static constexpr double Spacing = 2;
    // A finger counts as on the line within this distance of it; the guide
    // is drawn 22 units wide, so this forgives a wobble past its edge.
    static constexpr double Tolerance = 22;
    static constexpr double StartTolerance = 28;
    static constexpr double LostDistance = 50;
    // How far along the line ahead the finger is looked for.
    static constexpr double LookAhead = 40;
    static constexpr double LetterGap = 24;
    static constexpr double SpaceWidth = 40;
    // Room around the letters for the guide's width and the green dot's halo.
    static constexpr double Margin = 20;

    explicit Backend(QObject *parent = nullptr);

    // The width of a fingertip in letter units. On a small window the letter
    // shrinks, and tolerances measured in letter units alone would demand
    // millimetre precision from a child's finger.
    void setFingerSize(double units) { m_finger = units; }
    double tolerance() const { return std::max(Tolerance, m_finger); }
    double startTolerance() const { return std::max(StartTolerance, m_finger * 1.3); }
    double lostDistance() const { return std::max(LostDistance, m_finger * 2.5); }

    QString text() const { return m_text; }
    void setText(const QString &text);
    QString missing() const { return m_missing; }

    // Drawings mode traces a shape or picture instead of the text.
    bool drawingMode() const { return m_drawingMode; }
    void setDrawingMode(bool on);
    int drawing() const { return m_drawing; }
    void setDrawing(int index);
    QStringList drawingNames() const;
    const Drawing *currentDrawing() const;

    int strokeCount() const { return m_strokes.size(); }
    int currentStroke() const { return m_stroke; }
    int progressIndex() const { return m_index; }
    bool started() const { return m_stroke > 0 || m_index > 0; }
    bool completed() const { return !m_strokes.isEmpty() && m_stroke >= m_strokes.size(); }
    bool tracing() const { return m_tracing; }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }

    const QVector<QVector<QPointF>> &strokes() const { return m_strokes; }
    int strokeLetter(int stroke) const { return m_strokeLetter.value(stroke); }
    int strokeNumber(int stroke) const { return m_strokeNumber.value(stroke); }
    QRectF bounds() const;

    double journeyLength() const { return m_journeyLength; }
    CarPose carPose(double progress) const;

    Q_INVOKABLE bool supports(const QString &text) const;

    // Pointer input in letter units. press() returns whether it landed on the
    // green dot where tracing continues.
    bool press(QPointF point);
    void move(QPointF point);
    void release();

    Q_INVOKABLE void restart();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();

    static QString sequence();

signals:
    void textChanged();
    void progressChanged();
    void finished();   // the last stroke was just completed
    void missed();     // pressed away from the green dot
    void lost();       // wandered off the line mid-stroke

private:
    struct State {
        int stroke = 0;
        int index = 0;
    };

    void rebuild();
    void buildText();
    void buildDrawing();
    void step(QPointF point);
    void completeStroke(QPointF point);
    void restore(State state);
    void stepSequence(int direction);

    QString m_text;
    QString m_missing;
    QVector<QVector<QPointF>> m_strokes;
    QVector<int> m_strokeLetter, m_strokeNumber;
    double m_width = 0;
    double m_left = 0, m_right = 60, m_top = 0, m_bottom = 100;
    bool m_drawingMode = false;
    int m_drawing = 0;
    double m_journeyLength = 0;
    double m_finger = 0;

    int m_stroke = 0;
    int m_index = 0;
    bool m_tracing = false;
    QPointF m_last;
    QStack<State> m_undo, m_redo;
};

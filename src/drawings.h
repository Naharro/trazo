#pragma once

#include <QColor>
#include <QString>
#include <QStringList>
#include <QVector>

// A shape or simple picture to trace, in the same path language as letters
// (see glyphs.h). Strokes are what the child traces; fills are the colours
// that appear once it's done, painted in order under the outlines. Small
// details such as windows are fills only, so nothing needs tracing that is
// thinner than a finger.
struct Drawing {
    struct Fill {
        QString path;
        QColor color;
    };

    QString name;            // English; shown through qsTr()
    QStringList strokes;
    QVector<QColor> lineColors; // per stroke once coloured; invalid means the default outline
    QVector<Fill> fills;
};

namespace Drawings {

const QVector<Drawing> &all();

}

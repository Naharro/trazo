#include "drawings.h"

#include <cmath>

namespace {

// Strokes are written roughly as a child would draw them: outlines first,
// starting at the top and going down, then the parts that hang off them.

QString circle(double cx, double cy, double r, double start = -90, double sweep = -360) {
    return QString("A %1 %2 %3 %3 %4 %5").arg(cx).arg(cy).arg(r).arg(start).arg(sweep);
}

QString ellipse(double cx, double cy, double rx, double ry, double start, double sweep) {
    return QString("A %1 %2 %3 %4 %5 %6").arg(cx).arg(cy).arg(rx).arg(ry).arg(start).arg(sweep);
}

QString star(double cx, double cy, double outer, double inner) {
    QString path;
    for (int i = 0; i <= 10; ++i) {
        const double a = (-90 + i * 36) * M_PI / 180, r = i % 2 ? inner : outer;
        path += QString("%1 %2 %3 ").arg(i ? "L" : "M").arg(cx + r * std::cos(a)).arg(cy + r * std::sin(a));
    }
    return path.trimmed();
}

const QColor Red("#e63946"), Orange("#f4a261"), DeepOrange("#e76f51"), Yellow("#ffd60a"),
    Green("#52b788"), DarkGreen("#2d6a4f"), Teal("#2a9d8f"), Blue("#4895ef"), Sky("#a8dadc"),
    Pink("#ff70a6"), Purple("#9b5de5"), Brown("#8d5524"), Cream("#fff3b0"), White("#f1faee"),
    Tyre("#2b2b30"), Hub("#b8b8c0");

}

const QVector<Drawing> &Drawings::all() {
    static const QVector<Drawing> drawings = [] {
        QVector<Drawing> d;

        // Shapes.
        d << Drawing{"Circle", {circle(60, 60, 60)}, {}, {{circle(60, 60, 60), Red}}};
        d << Drawing{"Square", {"M 0 0 L 0 120 L 120 120 L 120 0 L 0 0"}, {},
                     {{"M 0 0 L 0 120 L 120 120 L 120 0 Z", Blue}}};
        d << Drawing{"Triangle", {"M 60 0 L 0 105 L 120 105 L 60 0"}, {},
                     {{"M 60 0 L 0 105 L 120 105 Z", Green}}};
        d << Drawing{"Rectangle", {"M 0 0 L 0 100 L 170 100 L 170 0 L 0 0"}, {},
                     {{"M 0 0 L 0 100 L 170 100 L 170 0 Z", Orange}}};
        d << Drawing{"Diamond", {"M 60 0 L 0 75 L 60 150 L 120 75 L 60 0"}, {},
                     {{"M 60 0 L 0 75 L 60 150 L 120 75 Z", Purple}}};
        d << Drawing{"Star", {star(65, 68, 66, 28)}, {}, {{star(65, 68, 66, 28), Yellow}}};
        // A heart is two halves from the dip at the top, both ending at the point.
        const QString heartLeft = "M 60 25 C 55 5 35 -5 15 12 C -5 30 0 70 60 110";
        const QString heartRight = "M 60 25 C 65 5 85 -5 105 12 C 125 30 120 70 60 110";
        d << Drawing{"Heart", {heartLeft, heartRight}, {},
                     {{"M 60 25 C 55 5 35 -5 15 12 C -5 30 0 70 60 110 C 120 70 125 30 105 12 C 85 -5 65 5 60 25",
                       Pink}}};

        // Pictures.
        d << Drawing{"House",
                     {"M 20 100 L 20 220 L 180 220 L 180 100", "M 0 100 L 100 0 L 200 100",
                      "M 80 220 L 80 155 L 120 155 L 120 220"},
                     {},
                     {{"M 20 100 L 180 100 L 180 220 L 20 220 Z", Orange},
                      {"M 0 100 L 100 0 L 200 100 Z", Red},
                      {"M 80 220 L 80 155 L 120 155 L 120 220 Z", Brown},
                      {"M 132 120 L 165 120 L 165 150 L 132 150 Z", Sky},
                      {"M 35 120 L 68 120 L 68 150 L 35 150 Z", Sky}}};

        const QString carBody = "M 10 110 L 10 66 L 55 58 L 85 0 L 165 0 L 200 58 L 235 66 L 235 110 L 10 110";
        d << Drawing{"Car",
                     {carBody, circle(60, 112, 24), circle(185, 112, 24)},
                     {},
                     {{carBody, Red},
                      {"M 97 18 L 155 18 L 178 54 L 76 54 Z", Sky},
                      {circle(60, 112, 24), Tyre}, {circle(185, 112, 24), Tyre},
                      {circle(60, 112, 9), Hub}, {circle(185, 112, 9), Hub}}};

        d << Drawing{"Truck",
                     {"M 0 10 L 0 110 L 170 110 L 170 10 L 0 10", "M 170 40 L 225 40 L 262 78 L 262 110 L 170 110",
                      circle(50, 114, 24), circle(215, 114, 24)},
                     {},
                     {{"M 0 10 L 0 110 L 170 110 L 170 10 Z", Teal},
                      {"M 170 40 L 225 40 L 262 78 L 262 110 L 170 110 Z", Yellow},
                      {"M 184 52 L 220 52 L 244 76 L 184 76 Z", Sky},
                      {circle(50, 114, 24), Tyre}, {circle(215, 114, 24), Tyre},
                      {circle(50, 114, 9), Hub}, {circle(215, 114, 9), Hub}}};

        const QString caravanBody = "M 20 20 L 195 20 C 228 20 240 42 240 72 L 240 118 L 20 118 L 20 20";
        d << Drawing{"Caravan",
                     {caravanBody, "M 175 118 L 175 52 L 215 52 L 215 118", "M 240 105 L 285 105",
                      circle(100, 120, 24)},
                     {},
                     {{caravanBody, Cream},
                      {"M 20 82 L 240 82 L 240 94 L 20 94 Z", Teal},
                      {"M 175 118 L 175 52 L 215 52 L 215 118 Z", DeepOrange},
                      {"M 45 42 L 140 42 L 140 72 L 45 72 Z", Sky},
                      {circle(100, 120, 24), Tyre}, {circle(100, 120, 9), Hub}}};

        d << Drawing{"Tree",
                     {circle(100, 75, 70), "M 85 145 L 85 215 L 115 215 L 115 145"},
                     {},
                     {{"M 85 120 L 115 120 L 115 215 L 85 215 Z", Brown}, {circle(100, 75, 70), Green},
                      {circle(70, 60, 10), DarkGreen}, {circle(125, 95, 10), DarkGreen}}};

        Drawing sun{"Sun", {circle(110, 110, 45)}, {QColor()}, {{circle(110, 110, 45), Yellow}}};
        for (int i = 0; i < 8; ++i) {
            const double a = (-90 + i * 45) * M_PI / 180;
            sun.strokes << QString("M %1 %2 L %3 %4")
                               .arg(110 + 66 * std::cos(a)).arg(110 + 66 * std::sin(a))
                               .arg(110 + 104 * std::cos(a)).arg(110 + 104 * std::sin(a));
            sun.lineColors << Orange;
        }
        d << sun;

        d << Drawing{"Boat",
                     {"M 0 125 L 210 125 L 170 172 L 40 172 L 0 125", "M 105 125 L 105 0",
                      "M 105 10 L 185 105 L 112 105"},
                     {QColor(), Brown, QColor()},
                     {{"M 0 125 L 210 125 L 170 172 L 40 172 Z", Red},
                      {"M 105 10 L 185 105 L 105 105 Z", White},
                      {"M 21 150 L 189 150 L 170 172 L 40 172 Z", Blue}}};

        const QString fishBody = ellipse(85, 60, 75, 45, 180, 360);
        d << Drawing{"Fish",
                     {fishBody, "M 160 60 L 210 18 L 210 102 L 160 60", "M 48 46 L 48 49"},
                     {QColor(), QColor(), Tyre},
                     {{"M 160 60 L 210 18 L 210 102 Z", DeepOrange}, {fishBody, Orange},
                      {circle(48, 48, 7), Tyre}}};
        return d;
    }();
    return drawings;
}

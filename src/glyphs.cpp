#include "glyphs.h"

#include <QHash>
#include <QLineF>
#include <QRegularExpression>
#include <cmath>

namespace {

// Strokes follow the order taught in school print: top to bottom, left to
// right, and circles counter-clockwise from the top or from "two o'clock".
const QHash<QChar, Glyph> &table() {
    static const QHash<QChar, Glyph> glyphs = [] {
        QHash<QChar, Glyph> g;
        // Capitals.
        g['A'] = {80, {"M 40 0 L 0 100", "M 40 0 L 80 100", "M 15 62 L 65 62"}};
        g['B'] = {65, {"M 0 0 L 0 100", "M 0 0 L 35 0 A 35 25 25 25 -90 180 L 0 50",
                       "M 0 50 L 38 50 A 38 75 27 25 -90 180 L 0 100"}};
        g['C'] = {76, {"A 42 50 42 50 -40 -280"}};
        g['D'] = {70, {"M 0 0 L 0 100", "M 0 0 L 20 0 C 85 0 85 100 20 100 L 0 100"}};
        g['E'] = {60, {"M 0 0 L 0 100", "M 0 0 L 60 0", "M 0 50 L 48 50", "M 0 100 L 60 100"}};
        g['F'] = {60, {"M 0 0 L 0 100", "M 0 0 L 60 0", "M 0 50 L 48 50"}};
        g['G'] = {84, {"A 42 50 42 50 -40 -310", "M 52 58 L 84 58"}};
        g['H'] = {70, {"M 0 0 L 0 100", "M 70 0 L 70 100", "M 0 50 L 70 50"}};
        g['I'] = {14, {"M 7 0 L 7 100"}};
        g['J'] = {55, {"M 55 0 L 55 70 A 27.5 70 27.5 30 0 180"}};
        g['K'] = {65, {"M 0 0 L 0 100", "M 65 0 L 2 52 L 65 100"}};
        g['L'] = {55, {"M 0 0 L 0 100 L 55 100"}};
        g['M'] = {80, {"M 0 0 L 0 100", "M 0 0 L 40 70 L 80 0 L 80 100"}};
        g['N'] = {70, {"M 0 0 L 0 100", "M 0 0 L 70 100 L 70 0"}};
        g['O'] = {84, {"A 42 50 42 50 -90 -360"}};
        g['P'] = {59, {"M 0 0 L 0 100", "M 0 0 L 32 0 A 32 27 27 27 -90 180 L 0 54"}};
        g['Q'] = {86, {"A 42 50 42 50 -90 -360", "M 50 72 L 86 106"}};
        g['R'] = {62, {"M 0 0 L 0 100", "M 0 0 L 32 0 A 32 27 27 27 -90 180 L 0 54", "M 26 54 L 62 100"}};
        g['S'] = {62, {"M 58 14 C 50 -3 6 -4 6 24 C 6 50 60 46 60 74 C 60 104 10 106 2 86"}};
        g['T'] = {70, {"M 35 0 L 35 100", "M 0 0 L 70 0"}};
        g['U'] = {66, {"M 0 0 L 0 67 A 33 67 33 33 180 -180 L 66 0"}};
        g['V'] = {76, {"M 0 0 L 38 100 L 76 0"}};
        g['W'] = {100, {"M 0 0 L 22 100 L 50 25 L 78 100 L 100 0"}};
        g['X'] = {70, {"M 0 0 L 70 100", "M 70 0 L 0 100"}};
        g['Y'] = {72, {"M 0 0 L 36 50", "M 72 0 L 36 50 L 36 100"}};
        g['Z'] = {66, {"M 0 0 L 66 0 L 0 100 L 66 100"}};

        // Lowercase print.
        const QString bowl = "A 30 70 30 30 -30 -360";
        g['a'] = {60, {bowl, "M 60 40 L 60 100"}};
        g['b'] = {60, {"M 0 0 L 0 100", "A 30 70 30 30 180 360"}};
        g['c'] = {56, {"A 30 70 30 30 -40 -280"}};
        g['d'] = {60, {bowl, "M 60 0 L 60 100"}};
        g['e'] = {60, {"M 2 70 L 60 70 A 30 70 30 30 0 -310"}};
        g['f'] = {44, {"M 44 8 C 36 -2 15 -4 15 20 L 15 100", "M 0 42 L 38 42"}};
        g['g'] = {60, {bowl, "M 60 40 L 60 112 C 60 140 10 140 4 122"}};
        g['h'] = {58, {"M 0 0 L 0 100", "M 0 68 A 29 68 29 28 180 180 L 58 100"}};
        g['i'] = {14, {"M 7 40 L 7 100", "M 7 18 L 7 21"}};
        g[QChar(0x131)] = {14, {"M 7 40 L 7 100"}}; // dotless i, the base of í
        g['j'] = {38, {"M 34 40 L 34 112 C 34 140 4 140 0 122", "M 34 18 L 34 21"}};
        g['k'] = {52, {"M 0 0 L 0 100", "M 50 40 L 2 72 L 52 100"}};
        g['l'] = {14, {"M 7 0 L 7 100"}};
        g['m'] = {86, {"M 0 40 L 0 100", "M 0 66 A 21.5 66 21.5 26 180 180 L 43 100",
                       "M 43 66 A 64.5 66 21.5 26 180 180 L 86 100"}};
        g['n'] = {56, {"M 0 40 L 0 100", "M 0 68 A 28 68 28 28 180 180 L 56 100"}};
        g['o'] = {60, {"A 30 70 30 30 -90 -360"}};
        g['p'] = {60, {"M 0 40 L 0 135", "A 30 70 30 30 180 360"}};
        g['q'] = {60, {bowl, "M 60 40 L 60 135"}};
        g['r'] = {42, {"M 0 40 L 0 100", "M 0 72 C 4 48 24 38 42 44"}};
        g['s'] = {46, {"M 42 50 C 36 36 4 36 4 55 C 4 72 44 66 44 84 C 44 104 6 104 2 90"}};
        g['t'] = {38, {"M 14 12 L 14 90 C 14 102 30 102 38 96", "M 0 40 L 34 40"}};
        g['u'] = {56, {"M 0 40 L 0 72 A 28 72 28 28 180 -180 L 56 40", "M 56 40 L 56 100"}};
        g['v'] = {56, {"M 0 40 L 28 100 L 56 40"}};
        g['w'] = {84, {"M 0 40 L 20 100 L 42 50 L 64 100 L 84 40"}};
        g['x'] = {54, {"M 0 40 L 54 100", "M 54 40 L 0 100"}};
        g['y'] = {56, {"M 0 40 L 28 100", "M 56 40 L 14 135"}};
        g['z'] = {54, {"M 0 40 L 54 40 L 0 100 L 54 100"}};

        // Digits.
        g['0'] = {60, {"A 30 50 30 50 -90 -360"}};
        g['1'] = {36, {"M 6 22 L 30 0 L 30 100"}};
        g['2'] = {58, {"M 4 24 C 6 -6 56 -6 56 24 C 56 50 16 70 2 100 L 58 100"}};
        g['3'] = {58, {"M 4 14 C 18 -4 56 -4 56 24 C 56 42 42 48 26 48 C 46 48 58 58 58 76 C 58 104 12 106 2 88"}};
        g['4'] = {60, {"M 38 0 L 0 66 L 60 66", "M 46 0 L 46 100"}};
        g['5'] = {58, {"M 10 0 L 6 44 C 26 30 58 36 58 68 C 58 104 12 106 2 86", "M 10 0 L 52 0"}};
        g['6'] = {60, {"M 50 6 C 24 -6 2 22 2 68 A 30 68 28 32 180 -360"}};
        g['7'] = {58, {"M 0 0 L 58 0 L 18 100"}};
        g['8'] = {60, {"M 52 20 C 52 -5 6 -5 6 22 C 6 46 56 50 56 76 C 56 106 4 106 4 76 C 4 50 52 46 52 20"}};
        g['9'] = {56, {"A 28 30 26 30 0 -360 L 54 100"}};
        return g;
    }();
    return glyphs;
}

QString path(std::initializer_list<double> values, const char *commands) {
    // Fills "M %1 %2 L %3 %4"-style templates with numbers.
    QString text = QString::fromLatin1(commands);
    for (double v : values)
        text = text.arg(v);
    return text;
}

}

std::optional<Glyph> Glyphs::glyph(QChar c) {
    const auto &glyphs = table();
    if (auto it = glyphs.constFind(c); it != glyphs.constEnd())
        return *it;

    // Accented letters are the plain letter plus one more stroke for the mark,
    // written last, as children are taught.
    const QString parts = c.decomposition();
    if (parts.size() != 2)
        return std::nullopt;
    QChar base = parts[0];
    const ushort mark = parts[1].unicode();
    if (base == 'i' && mark != 0x303)
        base = QChar(0x131);
    auto it = glyphs.constFind(base);
    if (it == glyphs.constEnd())
        return std::nullopt;

    Glyph out = *it;
    const double x = out.width / 2, y = base.isUpper() ? -16 : 22;
    switch (mark) {
    case 0x301: // acute
        out.strokes << path({x + 8, y - 10, x - 6, y + 8}, "M %1 %2 L %3 %4");
        break;
    case 0x300: // grave
        out.strokes << path({x - 8, y - 10, x + 6, y + 8}, "M %1 %2 L %3 %4");
        break;
    case 0x308: // diaeresis, two dots
        out.strokes << path({x - 12, y, x - 12, y + 3}, "M %1 %2 L %3 %4")
                    << path({x + 12, y, x + 12, y + 3}, "M %1 %2 L %3 %4");
        break;
    case 0x303: // tilde
        out.strokes << path({x - 20, y + 4, x - 9, y - 9, x + 9, y + 13, x + 20, y}, "M %1 %2 C %3 %4 %5 %6 %7 %8");
        break;
    default:
        return std::nullopt;
    }
    return out;
}

QVector<QPointF> Glyphs::outline(const QString &path) {
    static const QRegularExpression separators("[\\s,]+");
    const QStringList tokens = path.split(separators, Qt::SkipEmptyParts);
    QVector<QPointF> out;
    int i = 0;
    auto number = [&] { return tokens.value(i++).toDouble(); };
    auto point = [&] {
        const double x = number();
        const double y = number();
        return QPointF(x, y);
    };
    auto lineTo = [&](QPointF p) {
        if (out.isEmpty() || out.last() != p)
            out << p;
    };

    while (i < tokens.size()) {
        const QString command = tokens[i++];
        if (command == "M" || command == "L") {
            lineTo(point());
        } else if (command == "Q") {
            const QPointF p0 = out.isEmpty() ? QPointF() : out.last(), c = point(), p1 = point();
            for (int k = 1; k <= 32; ++k) {
                const double t = k / 32.0, u = 1 - t;
                lineTo(u * u * p0 + 2 * u * t * c + t * t * p1);
            }
        } else if (command == "C") {
            const QPointF p0 = out.isEmpty() ? QPointF() : out.last(), c1 = point(), c2 = point(), p1 = point();
            for (int k = 1; k <= 48; ++k) {
                const double t = k / 48.0, u = 1 - t;
                lineTo(u * u * u * p0 + 3 * u * u * t * c1 + 3 * u * t * t * c2 + t * t * t * p1);
            }
        } else if (command == "A") {
            const QPointF center = point();
            const double rx = number(), ry = number(), start = number(), sweep = number();
            const int steps = std::max(8, int(std::abs(sweep) / 3));
            for (int k = 0; k <= steps; ++k) {
                const double a = (start + sweep * k / steps) * M_PI / 180;
                lineTo(center + QPointF(rx * std::cos(a), ry * std::sin(a)));
            }
        }
    }
    return out;
}

double Glyphs::length(const QVector<QPointF> &points) {
    double total = 0;
    for (int i = 1; i < points.size(); ++i)
        total += QLineF(points[i - 1], points[i]).length();
    return total;
}

QVector<QPointF> Glyphs::resample(const QVector<QPointF> &points, double spacing) {
    if (points.size() < 2)
        return points;
    QVector<QPointF> out{points.first()};
    double carried = 0;
    for (int i = 1; i < points.size(); ++i) {
        const QPointF a = points[i - 1], b = points[i];
        const double segment = QLineF(a, b).length();
        double at = spacing - carried;
        while (at <= segment) {
            out << a + (b - a) * (at / segment);
            at += spacing;
        }
        carried = segment - (at - spacing);
    }
    if (QLineF(out.last(), points.last()).length() > spacing * 0.25)
        out << points.last();
    else
        out.last() = points.last();
    return out;
}

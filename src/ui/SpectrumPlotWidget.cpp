#include "ui/SpectrumPlotWidget.h"

#include <QContextMenuEvent>
#include <QFile>
#include <QFileDialog>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QTextStream>
#include <algorithm>
#include <cmath>

namespace rho::ui {

SpectrumPlotWidget::SpectrumPlotWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(200);
}

void SpectrumPlotWidget::clear() {
    m_orbitalMode = false;
    m_scatterMode = false;
    m_lineMode = false;
    m_moEnergiesEv.clear();
    m_sticks.clear();
    m_curve.clear();
    update();
}

void SpectrumPlotWidget::setOrbitalLevels(const std::vector<double>& energiesEv,
                                          int homoIndex, int lumoIndex) {
    m_orbitalMode = true;
    m_scatterMode = false;
    m_lineMode = false;
    m_title = "Molecular Orbital Energy Levels (eV)";
    m_moEnergiesEv = energiesEv;
    m_homoIdx = homoIndex;
    m_lumoIdx = lumoIndex;
    m_sticks.clear();
    m_curve.clear();
    update();
}

void SpectrumPlotWidget::setScatterData(const QString& title, const QString& xLabel, const QString& yLabel,
                                        const std::vector<std::pair<double, double>>& points,
                                        double xMin, double xMax, double yMax) {
    m_orbitalMode = false;
    m_scatterMode = true;
    m_lineMode = false;
    m_title = title;
    m_xLabel = xLabel;
    m_yLabel = yLabel;
    m_sticks = points;
    m_curve.clear();
    m_xMin = xMin;
    m_xMax = xMax;
    m_yMax = yMax;
    m_invertX = false;
    update();
}

void SpectrumPlotWidget::setLineData(const QString& title, const QString& xLabel, const QString& yLabel,
                                     const std::vector<std::pair<double, double>>& points,
                                     double xMin, double xMax) {
    m_orbitalMode = false;
    m_scatterMode = false;
    m_lineMode = true;
    m_title = title;
    m_xLabel = xLabel;
    m_yLabel = yLabel;
    m_sticks = points;
    m_curve = points;
    m_invertX = false;

    if (points.empty()) {
        m_xMin = 0.0;
        m_xMax = 1.0;
        m_yMax = 1.0;
        update();
        return;
    }

    std::sort(m_curve.begin(), m_curve.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });

    if (xMax <= xMin) {
        m_xMin = m_curve.front().first;
        m_xMax = m_curve.back().first;
        if (m_xMax <= m_xMin) {
            m_xMax = m_xMin + 1.0;
        }
    } else {
        m_xMin = xMin;
        m_xMax = xMax;
    }

    m_yMax = 0.0;
    for (const auto& [px, py] : m_curve) {
        m_yMax = std::max(m_yMax, py);
    }
    m_yMax = (m_yMax <= 1e-9) ? 1.0 : m_yMax * 1.15;
    update();
}

void SpectrumPlotWidget::setData(const QString& title, const QString& xLabel, const QString& yLabel,
                                 const std::vector<std::pair<double, double>>& sticks,
                                 double xMin, double xMax, double fwhm, bool invertX) {
    m_orbitalMode = false;
    m_scatterMode = false;
    m_lineMode = false;
    m_title = title;
    m_xLabel = xLabel;
    m_yLabel = yLabel;
    m_sticks = sticks;
    m_invertX = invertX;
    m_curve.clear();

    if (m_sticks.empty()) {
        update();
        return;
    }

    if (xMax <= xMin) {
        auto [minIt, maxIt] = std::minmax_element(
            m_sticks.begin(), m_sticks.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });
        const double span = std::max(50.0, maxIt->first - minIt->first);
        m_xMin = std::max(0.0, minIt->first - 0.1 * span);
        m_xMax = maxIt->first + 0.1 * span;
    } else {
        m_xMin = xMin;
        m_xMax = xMax;
    }

    const int nPts = 500;
    const double gamma = std::max(0.05, fwhm * 0.5);
    m_yMax = 1e-6;
    for (int i = 0; i < nPts; ++i) {
        const double x = m_xMin + (m_xMax - m_xMin) * static_cast<double>(i) / (nPts - 1);
        double y = 0.0;
        for (const auto& [cx, inten] : m_sticks) {
            const double dx = x - cx;
            y += inten * (gamma * gamma) / (dx * dx + gamma * gamma);
        }
        m_curve.emplace_back(x, y);
        m_yMax = std::max(m_yMax, y);
    }
    for (const auto& [cx, inten] : m_sticks) {
        m_yMax = std::max(m_yMax, inten);
    }
    m_yMax *= 1.1;

    update();
}

void SpectrumPlotWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRect r = rect();
    p.fillRect(r, QColor(24, 27, 32));

    const int left = 72, right = 18, top = 28, bottom = 38;
    const QRect plotRect(left, top, std::max(10, r.width() - left - right),
                         std::max(10, r.height() - top - bottom));

    p.setPen(QColor(220, 225, 232));
    QFont tf = p.font();
    tf.setBold(true);
    p.setFont(tf);
    p.drawText(QRect(0, 4, r.width(), 20), Qt::AlignCenter, m_title);

    p.setPen(QColor(70, 76, 86));
    p.drawRect(plotRect);

    if (m_orbitalMode) {
        if (m_moEnergiesEv.empty()) {
            p.setPen(QColor(135, 145, 160));
            p.drawText(plotRect, Qt::AlignCenter, "No molecular orbital energies available");
            return;
        }
        // Show window around HOMO/LUMO (up to 8 occupied + 8 virtual)
        const int center = (m_homoIdx >= 0) ? m_homoIdx : static_cast<int>(m_moEnergiesEv.size() / 2);
        const int iStart = std::max(0, center - 7);
        const int iEnd = std::min(static_cast<int>(m_moEnergiesEv.size()) - 1, center + 8);
        double minE = m_moEnergiesEv[static_cast<size_t>(iStart)];
        double maxE = m_moEnergiesEv[static_cast<size_t>(iEnd)];
        const double pad = std::max(2.0, (maxE - minE) * 0.12);
        minE -= pad;
        maxE += pad;

        const int cx = plotRect.center().x();
        const int halfW = std::min(90, plotRect.width() / 4);
        p.setFont(QFont(p.font().family(), 8));

        for (int i = iStart; i <= iEnd; ++i) {
            const double e = m_moEnergiesEv[static_cast<size_t>(i)];
            const double t = (e - minE) / std::max(1e-9, maxE - minE);
            const int y = plotRect.bottom() - static_cast<int>(t * plotRect.height());

            QColor col(110, 165, 235);
            QString tag;
            if (i == m_homoIdx) { col = QColor(76, 200, 110); tag = QString("HOMO (%1 eV)").arg(e, 0, 'f', 2); }
            else if (i == m_lumoIdx) { col = QColor(255, 160, 60); tag = QString("LUMO (%1 eV)").arg(e, 0, 'f', 2); }
            else if (m_lumoIdx >= 0 && i >= m_lumoIdx) { col = QColor(150, 155, 168); }

            p.setPen(QPen(col, (i == m_homoIdx || i == m_lumoIdx) ? 2.6 : 1.6));
            p.drawLine(cx - halfW, y, cx + halfW, y);
            if (!tag.isEmpty()) {
                p.setPen(col);
                p.drawText(cx + halfW + 8, y + 4, tag);
            }
        }
        if (m_homoIdx >= 0 && m_lumoIdx >= 0) {
            const double gap = m_moEnergiesEv[static_cast<size_t>(m_lumoIdx)] -
                               m_moEnergiesEv[static_cast<size_t>(m_homoIdx)];
            p.setPen(QColor(210, 215, 224));
            p.drawText(plotRect.left() + 8, plotRect.bottom() - 8,
                       QString("HOMO–LUMO Gap: %1 eV").arg(gap, 0, 'f', 3));
        }
        return;
    }

    if (m_sticks.empty()) {
        p.setPen(QColor(135, 145, 160));
        p.drawText(plotRect, Qt::AlignCenter, "No spectral data available");
        return;
    }

    auto mapX = [&](double x) -> double {
        double t = (x - m_xMin) / std::max(1e-9, m_xMax - m_xMin);
        if (m_invertX) t = 1.0 - t;
        return plotRect.left() + t * plotRect.width();
    };
    auto mapY = [&](double y) -> double {
        const double t = y / std::max(1e-9, m_yMax);
        return plotRect.bottom() - t * plotRect.height();
    };

    // Grid & ticks
    p.setFont(QFont(p.font().family(), 8));
    for (int i = 0; i <= 4; ++i) {
        const double frac = static_cast<double>(i) / 4.0;
        const int gx = plotRect.left() + static_cast<int>(frac * plotRect.width());
        p.setPen(QColor(42, 46, 54));
        p.drawLine(gx, plotRect.top(), gx, plotRect.bottom());

        const double xVal = m_invertX ? (m_xMax - frac * (m_xMax - m_xMin))
                                      : (m_xMin + frac * (m_xMax - m_xMin));
        p.setPen(QColor(175, 182, 192));
        const int prec = (std::abs(m_xMax - m_xMin) < 5.0) ? 2 : 0;
        p.drawText(QRect(gx - 30, plotRect.bottom() + 4, 60, 14),
                   Qt::AlignCenter, QString::number(xVal, 'f', prec));
    }

    int yPrec = 2;
    if (m_yMax >= 100.0) yPrec = 0;
    else if (m_yMax >= 10.0) yPrec = 1;
    else if (m_yMax < 0.2) yPrec = 3;
    for (int i = 0; i <= 4; ++i) {
        const double frac = static_cast<double>(i) / 4.0;
        const int gy = plotRect.bottom() - static_cast<int>(frac * plotRect.height());
        p.setPen(QColor(42, 46, 54));
        p.drawLine(plotRect.left(), gy, plotRect.right(), gy);

        const double yVal = frac * m_yMax;
        p.setPen(QColor(175, 182, 192));
        p.drawText(QRect(16, gy - 7, plotRect.left() - 22, 14),
                   Qt::AlignRight | Qt::AlignVCenter, QString::number(yVal, 'f', yPrec));
    }

    p.save();
    p.translate(12, plotRect.center().y());
    p.rotate(-90.0);
    p.setPen(QColor(200, 206, 214));
    p.drawText(QRect(-plotRect.height() / 2, -8, plotRect.height(), 16),
               Qt::AlignCenter, m_yLabel);
    p.restore();

    if (m_scatterMode) {
        for (const auto& [sx, sy] : m_sticks) {
            if (sx < m_xMin || sx > m_xMax || sy < 0.0 || sy > m_yMax) continue;
            QColor col(55, 205, 95);
            if (sx < -0.01) col = QColor(65, 145, 245);
            else if (sx > 0.01) col = QColor(235, 80, 70);
            p.setPen(Qt::NoPen);
            p.setBrush(col);
            p.drawEllipse(QPointF(mapX(sx), mapY(sy)), 1.8, 1.8);
        }
        p.setPen(QColor(200, 206, 214));
        p.drawText(QRect(plotRect.left(), r.height() - 18, plotRect.width(), 16),
                   Qt::AlignCenter, m_xLabel);
        return;
    }

    if (m_lineMode) {
        if (!m_curve.empty()) {
            QPainterPath path;
            path.moveTo(mapX(m_curve[0].first), mapY(m_curve[0].second));
            for (size_t i = 1; i < m_curve.size(); ++i) {
                path.lineTo(mapX(m_curve[i].first), mapY(m_curve[i].second));
            }
            p.setPen(QPen(QColor(82, 168, 255), 2.0));
            p.drawPath(path);
            if (m_curve.size() <= 120) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(135, 202, 255));
                for (const auto& [cx, cy] : m_curve) {
                    p.drawEllipse(QPointF(mapX(cx), mapY(cy)), 2.4, 2.4);
                }
            }
        }
        p.setPen(QColor(200, 206, 214));
        p.drawText(QRect(plotRect.left(), r.height() - 18, plotRect.width(), 16),
                   Qt::AlignCenter, m_xLabel);
        return;
    }

    // Broadened curve
    if (!m_curve.empty()) {
        QPainterPath path;
        path.moveTo(mapX(m_curve[0].first), mapY(m_curve[0].second));
        for (size_t i = 1; i < m_curve.size(); ++i) {
            path.lineTo(mapX(m_curve[i].first), mapY(m_curve[i].second));
        }
        p.setPen(QPen(QColor(82, 168, 255), 1.8));
        p.drawPath(path);
    }

    // Stick lines
    p.setPen(QPen(QColor(255, 193, 75), 1.2));
    for (const auto& [cx, inten] : m_sticks) {
        if (cx < m_xMin || cx > m_xMax) continue;
        const double sx = mapX(cx);
        p.drawLine(QPointF(sx, plotRect.bottom()), QPointF(sx, mapY(inten)));
    }

    // Axis labels
    p.setPen(QColor(200, 206, 214));
    p.drawText(QRect(plotRect.left(), r.height() - 18, plotRect.width(), 16),
               Qt::AlignCenter, m_xLabel);
}

bool SpectrumPlotWidget::saveAsPng(const QString& filePath) {
    QPixmap pix(size() * 2);
    pix.setDevicePixelRatio(2.0);
    render(&pix);
    return pix.save(filePath, "PNG");
}

bool SpectrumPlotWidget::saveAsCsv(const QString& filePath) const {
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream ts(&f);
    if (m_orbitalMode) {
        ts << "MO_Index,Energy_eV,Role\n";
        for (size_t i = 0; i < m_moEnergiesEv.size(); ++i) {
            QString role = "Virtual";
            if (static_cast<int>(i) == m_homoIdx) role = "HOMO";
            else if (static_cast<int>(i) == m_lumoIdx) role = "LUMO";
            else if (m_homoIdx >= 0 && static_cast<int>(i) < m_homoIdx) role = "Occupied";
            ts << (i + 1) << "," << m_moEnergiesEv[i] << "," << role << "\n";
        }
        return true;
    }
    ts << m_xLabel << "," << m_yLabel << "\n";
    for (const auto& [x, y] : m_sticks) {
        ts << x << "," << y << "\n";
    }
    return true;
}

void SpectrumPlotWidget::contextMenuEvent(QContextMenuEvent* event) {
    QMenu menu(this);
    auto* actPng = menu.addAction("Save Plot as PNG...");
    auto* actCsv = menu.addAction("Export Plot Data as CSV...");
    QAction* chosen = menu.exec(event->globalPos());
    if (chosen == actPng) {
        const QString p = QFileDialog::getSaveFileName(this, "Save Plot PNG", "plot.png", "PNG (*.png)");
        if (!p.isEmpty()) saveAsPng(p);
    } else if (chosen == actCsv) {
        const QString p = QFileDialog::getSaveFileName(this, "Export Plot CSV", "plot.csv", "CSV (*.csv)");
        if (!p.isEmpty()) saveAsCsv(p);
    }
}

} // namespace rho::ui

#pragma once

#include <QString>
#include <QWidget>
#include <utility>
#include <vector>

namespace rho::ui {

class SpectrumPlotWidget : public QWidget {
    Q_OBJECT

public:
    explicit SpectrumPlotWidget(QWidget* parent = nullptr);

    void setData(const QString& title, const QString& xLabel, const QString& yLabel,
                 const std::vector<std::pair<double, double>>& sticks,
                 double xMin = 0.0, double xMax = 0.0, double fwhm = 20.0, bool invertX = false);
    void setScatterData(const QString& title, const QString& xLabel, const QString& yLabel,
                        const std::vector<std::pair<double, double>>& points,
                        double xMin, double xMax, double yMax);
    void setLineData(const QString& title, const QString& xLabel, const QString& yLabel,
                     const std::vector<std::pair<double, double>>& points,
                     double xMin = 0.0, double xMax = 0.0);
    void setOrbitalLevels(const std::vector<double>& energiesEv, int homoIndex, int lumoIndex);
    void clear();

    bool saveAsPng(const QString& filePath);
    bool saveAsCsv(const QString& filePath) const;

protected:
    void paintEvent(QPaintEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    bool m_orbitalMode = false;
    bool m_scatterMode = false;
    bool m_lineMode = false;
    std::vector<double> m_moEnergiesEv;
    int m_homoIdx = -1;
    int m_lumoIdx = -1;

    QString m_title = "Spectrum";
    QString m_xLabel = "X";
    QString m_yLabel = "Intensity";
    std::vector<std::pair<double, double>> m_sticks;
    std::vector<std::pair<double, double>> m_curve;
    double m_xMin = 0.0;
    double m_xMax = 100.0;
    double m_yMax = 1.0;
    bool m_invertX = false;
};

} // namespace rho::ui

#pragma once

#include "viz/MoleculeGLWidget.h"

#include <QWidget>

class QButtonGroup;
class QPushButton;

namespace rho::ui {

class SketcherPaletteWidget : public QWidget {
    Q_OBJECT

public:
    explicit SketcherPaletteWidget(QWidget* parent = nullptr);

    void setActiveElement(int atomicNumber);
    void setActiveTool(viz::EditorTool tool);

signals:
    void toolSelected(rho::viz::EditorTool tool);
    void elementSelected(int atomicNumber);
    void moreElementsRequested();
    void bondOrderSelected(int order);
    void templateRequested(const QString& templateName);
    void buildIdentifierRequested();
    void cleanGeometryRequested();

private:
    QButtonGroup* m_toolGroup = nullptr;
    QButtonGroup* m_elemGroup = nullptr;
    QButtonGroup* m_bondGroup = nullptr;
    QPushButton* m_moreElemBtn = nullptr;
};

} // namespace rho::ui

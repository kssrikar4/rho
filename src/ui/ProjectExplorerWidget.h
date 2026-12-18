#pragma once

#include "project/ProjectDatabase.h"

#include <QWidget>
#include <cstdint>
#include <vector>

class QLabel;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

namespace rho::ui {

class ProjectExplorerWidget : public QWidget {
    Q_OBJECT

public:
    explicit ProjectExplorerWidget(QWidget* parent = nullptr);

    void setProjectInfo(const QString& projectName, const QString& dbPath);
    void setMolecules(const std::vector<project::MoleculeSummary>& molecules);

signals:
    void saveCurrentMoleculeRequested();
    void loadMoleculeRequested(int64_t moleculeId);
    void deleteMoleculeRequested(int64_t moleculeId);

private:
    QLabel* m_projectLabel = nullptr;
    QTreeWidget* m_tree = nullptr;
    QPushButton* m_saveBtn = nullptr;
    QPushButton* m_deleteBtn = nullptr;
};

} // namespace rho::ui

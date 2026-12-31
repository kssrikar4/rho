#pragma once

#include "core/Molecule.h"
#include "engines/CalculationManager.h"
#include "engines/EngineRegistry.h"
#include "project/ProjectDatabase.h"
#include "viz/MoleculeGLWidget.h"

#include <QMainWindow>
#include <QUndoStack>
#include <cstdint>
#include <vector>

class QAction;
class QActionGroup;
class QDockWidget;
class QLabel;
class QPushButton;

namespace rho::ui {

class ConsoleWidget;
class InspectorWidget;
class ProjectExplorerWidget;
class ResultsWidget;
class SketcherPaletteWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

    viz::MoleculeGLWidget* viewport() const { return m_viewport; }
    const Molecule& molecule() const { return m_molecule; }
    QUndoStack* undoStack() { return &m_undoStack; }
    project::ProjectDatabase& projectDatabase() { return m_db; }
    engines::CalculationManager* calculationManager() const { return m_calcManager; }
    ResultsWidget* resultsWidget() const { return m_results; }

    bool openProjectFile(const QString& filePath);
    bool importXyzFile(const QString& filePath);

private slots:
    void onNewMolecule();
    void onNewProject();
    void onOpenProject();
    void onExportArchive();
    void onImportArchive();
    void onSaveMoleculeToProject();
    void onLoadMoleculeFromProject(int64_t id);
    void onDeleteMoleculeFromProject(int64_t id);
    void onImportXyz();
    void onExportXyz();
    void onImportOpenBabel();
    void onExportOpenBabel();
    void onFromSmiles();
    void onShowIdentifiers();
    void onCopyAtoms();
    void onPasteAtoms();
    void onEditInternalCoordinate();
    void onCleanGeometry();
    void onConformerBatchXtb();
    void onNewCalculation();
    void onCancelCalculation();
    void onCalculationHistory();
    void onSelectElement();
    void onSelectAllAtoms();
    void onInvertSelection();
    void onSelectConnectedFragment();
    void onSelectByElement();
    void onDeleteSelectedAtoms();
    void onPerceiveBonds();
    void onToggleTheme(bool dark);
    void onAbout();

private:
    void setupMenusAndToolbars();
    void setupDocks();
    void setupConnections();
    void applyTheme(bool dark);
    void syncUiAfterMoleculeEdit();
    void refreshProjectExplorer();
    void updateElementButtonText();

    Molecule m_molecule;
    int64_t m_currentProjectMoleculeId = 0;
    QUndoStack m_undoStack;
    project::ProjectDatabase m_db;
    engines::CalculationManager* m_calcManager = nullptr;
    std::vector<engines::EngineStatus> m_engineStatuses;
    int m_activeElementZ = 6;
    bool m_darkTheme = true;

    viz::MoleculeGLWidget* m_viewport = nullptr;
    ProjectExplorerWidget* m_explorer = nullptr;
    SketcherPaletteWidget* m_sketcher = nullptr;
    InspectorWidget* m_inspector = nullptr;
    ResultsWidget* m_results = nullptr;
    ConsoleWidget* m_console = nullptr;

    QAction* m_elementAction = nullptr;
    QAction* m_darkThemeAction = nullptr;
    QAction* m_cancelCalcAction = nullptr;
    QPushButton* m_stopCalcBtn = nullptr;
    QActionGroup* m_toolGroup = nullptr;
    QActionGroup* m_styleGroup = nullptr;
    QLabel* m_statusCoordsLabel = nullptr;
    std::vector<QDockWidget*> m_docks;
};

} // namespace rho::ui

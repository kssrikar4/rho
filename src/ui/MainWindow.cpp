#include "ui/MainWindow.h"
#include "core/ElementData.h"
#include "core/MolecularProperties.h"
#include "core/RuntimeEnvironment.h"
#include "core/UndoCommands.h"
#include "io/ChemistryBridge.h"
#include "io/XyzCodec.h"
#include "ui/CalculationSetupDialog.h"
#include "ui/CalculationHistoryDialog.h"
#include "ui/ConsoleWidget.h"
#include "ui/InspectorWidget.h"
#include "ui/PeriodicTableDialog.h"
#include "ui/ProjectExplorerWidget.h"
#include "ui/ResultsWidget.h"
#include "ui/SketcherPaletteWidget.h"

#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QPalette>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>
#include <queue>
#include <unordered_set>

namespace rho::ui {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("rho (ρ) — Computational Chemistry Workspace");
    resize(1360, 860);

    m_calcManager = new engines::CalculationManager(this);
    m_viewport = new viz::MoleculeGLWidget(this);
    setCentralWidget(m_viewport);

    setupDocks();
    setupMenusAndToolbars();
    setupConnections();

    applyTheme(true);

    // Load initial reference molecule (Water)
    m_molecule = Molecule::createWater();
    m_viewport->setMolecule(&m_molecule);
    syncUiAfterMoleculeEdit();

    m_engineStatuses = engines::EngineRegistry::probeAvailableEngines();
    m_explorer->setProjectInfo({}, {});

    m_console->appendInfo("rho initialized.");
    if (RuntimeEnvironment::hasBundledRuntime()) {
        m_console->appendInfo("Self-contained runtime: " + RuntimeEnvironment::runtimeRoot());
    } else {
        m_console->appendWarning("Bundled runtime not found; falling back to system PATH.");
    }
    for (const auto& eng : m_engineStatuses) {
        m_console->appendInfo(QString("Engine probe [%1]: %2").arg(eng.name, eng.note));
    }
}

void MainWindow::setupDocks() {
    setDockNestingEnabled(true);

    auto* leftDock = new QDockWidget("Project Explorer", this);
    leftDock->setObjectName("ProjectExplorerDock");
    m_explorer = new ProjectExplorerWidget(leftDock);
    leftDock->setWidget(m_explorer);
    addDockWidget(Qt::LeftDockWidgetArea, leftDock);

    auto* sketchDock = new QDockWidget("Molecular Sketcher", this);
    sketchDock->setObjectName("SketcherDock");
    m_sketcher = new SketcherPaletteWidget(sketchDock);
    sketchDock->setWidget(m_sketcher);
    addDockWidget(Qt::LeftDockWidgetArea, sketchDock);
    tabifyDockWidget(leftDock, sketchDock);
    sketchDock->raise();

    auto* rightDock = new QDockWidget("Molecular Inspector", this);
    rightDock->setObjectName("InspectorDock");
    m_inspector = new InspectorWidget(rightDock);
    rightDock->setWidget(m_inspector);
    addDockWidget(Qt::RightDockWidgetArea, rightDock);

    auto* resultsDock = new QDockWidget("Calculation Results", this);
    resultsDock->setObjectName("ResultsDock");
    m_results = new ResultsWidget(resultsDock);
    resultsDock->setWidget(m_results);
    addDockWidget(Qt::RightDockWidgetArea, resultsDock);
    tabifyDockWidget(rightDock, resultsDock);
    rightDock->raise();

    auto* bottomDock = new QDockWidget("Console & Job Monitor", this);
    bottomDock->setObjectName("ConsoleDock");
    m_console = new ConsoleWidget(bottomDock);
    bottomDock->setWidget(m_console);
    addDockWidget(Qt::BottomDockWidgetArea, bottomDock);
}

void MainWindow::setupMenusAndToolbars() {
    // File menu
    auto* fileMenu = menuBar()->addMenu("&File");
    auto* actNewMol = fileMenu->addAction("&New Molecule", QKeySequence::New, this, &MainWindow::onNewMolecule);
    auto* actNewProj = fileMenu->addAction("New &Project...", this, &MainWindow::onNewProject);
    auto* actOpenProj = fileMenu->addAction("&Open Project...", QKeySequence::Open, this, &MainWindow::onOpenProject);
    auto* actSaveMol = fileMenu->addAction("&Save Molecule to Project", QKeySequence::Save, this,
                                           &MainWindow::onSaveMoleculeToProject);
    fileMenu->addAction("Export Project &Archive (.rho.zip)...", this, &MainWindow::onExportArchive);
    fileMenu->addAction("Import Project A&rchive (.rho.zip)...", this, &MainWindow::onImportArchive);
    fileMenu->addSeparator();
    auto* actImportXyz = fileMenu->addAction("&Import Molecule...", QKeySequence("Ctrl+I"),
                                             this, &MainWindow::onImportXyz);
    auto* actExportXyz = fileMenu->addAction("&Export Molecule...", QKeySequence("Ctrl+E"),
                                             this, &MainWindow::onExportXyz);
    fileMenu->addAction("Build from &SMILES / InChI...", QKeySequence("Ctrl+Shift+S"), this, &MainWindow::onFromSmiles);
    fileMenu->addAction("Show SMILES && &InChI...", this, &MainWindow::onShowIdentifiers);

    auto* sampleMenu = fileMenu->addMenu("Load &Sample");
    sampleMenu->addAction("Water (H2O)", this, [this]() {
        m_undoStack.clear();
        m_currentProjectMoleculeId = 0;
        m_molecule = Molecule::createWater();
        m_viewport->setMolecule(&m_molecule);
        syncUiAfterMoleculeEdit();
        m_console->appendInfo("Loaded sample molecule: Water (H2O).");
    });
    sampleMenu->addAction("Methane (CH4)", this, [this]() {
        m_undoStack.clear();
        m_currentProjectMoleculeId = 0;
        m_molecule = Molecule::createMethane();
        m_viewport->setMolecule(&m_molecule);
        syncUiAfterMoleculeEdit();
        m_console->appendInfo("Loaded sample molecule: Methane (CH4).");
    });
    sampleMenu->addAction("Benzene (C6H6)", this, [this]() {
        m_undoStack.clear();
        m_currentProjectMoleculeId = 0;
        m_molecule = Molecule::createBenzene();
        m_viewport->setMolecule(&m_molecule);
        syncUiAfterMoleculeEdit();
        m_console->appendInfo("Loaded sample molecule: Benzene (C6H6).");
    });

    fileMenu->addSeparator();
    fileMenu->addAction("E&xit", QKeySequence::Quit, this, &QWidget::close);

    // Edit menu
    auto* editMenu = menuBar()->addMenu("&Edit");
    auto* actUndo = m_undoStack.createUndoAction(this, "&Undo");
    actUndo->setShortcut(QKeySequence::Undo);
    auto* actRedo = m_undoStack.createRedoAction(this, "&Redo");
    actRedo->setShortcut(QKeySequence::Redo);
    editMenu->addAction(actUndo);
    editMenu->addAction(actRedo);
    editMenu->addSeparator();
    editMenu->addAction("&Copy Atoms / Molecule", QKeySequence::Copy, this, &MainWindow::onCopyAtoms);
    editMenu->addAction("&Paste Atoms / Molecule", QKeySequence::Paste, this, &MainWindow::onPasteAtoms);
    editMenu->addSeparator();
    auto* actDeleteSel = editMenu->addAction("&Delete Selected Atoms", QKeySequence::Delete, this,
                                             &MainWindow::onDeleteSelectedAtoms);
    editMenu->addAction("Edit &Internal Coordinate (Length/Angle/Dihedral)...",
                        QKeySequence("Ctrl+G"), this, &MainWindow::onEditInternalCoordinate);
    editMenu->addAction("&Perceive Bonds", this, &MainWindow::onPerceiveBonds);

    // Select menu (UCSF Chimera-style selection)
    auto* selectMenu = menuBar()->addMenu("&Select");
    selectMenu->addAction("Select &All", QKeySequence::SelectAll, this, &MainWindow::onSelectAllAtoms);
    selectMenu->addAction("&Clear Selection", QKeySequence("Escape"), m_viewport,
                          &viz::MoleculeGLWidget::clearSelection);
    selectMenu->addAction("&Invert Selection", QKeySequence("Ctrl+Shift+I"), this,
                          &MainWindow::onInvertSelection);
    selectMenu->addSeparator();
    selectMenu->addAction("Connected &Fragment", QKeySequence("Ctrl+F"), this,
                          &MainWindow::onSelectConnectedFragment);
    selectMenu->addAction("By &Element...", this, &MainWindow::onSelectByElement);

    // Tools menu
    auto* toolsMenu = menuBar()->addMenu("&Tools");
    m_toolGroup = new QActionGroup(this);
    auto addTool = [&](const QString& text, viz::EditorTool tool, const QKeySequence& shortcut) {
        auto* act = toolsMenu->addAction(text);
        act->setCheckable(true);
        act->setShortcut(shortcut);
        m_toolGroup->addAction(act);
        connect(act, &QAction::triggered, this, [this, tool]() {
            m_viewport->setEditorTool(tool);
        });
        return act;
    };
    auto* actNav = addTool("&Navigate / Select", viz::EditorTool::Navigate, QKeySequence("F1"));
    auto* actAddAtom = addTool("&Add Atom", viz::EditorTool::AddAtom, QKeySequence("F2"));
    auto* actAddBond = addTool("Add / Cycle &Bond", viz::EditorTool::AddBond, QKeySequence("F3"));
    auto* actDelAtom = addTool("&Delete Atom", viz::EditorTool::DeleteAtom, QKeySequence("F4"));
    auto* actMeasure = addTool("&Measure Geometry", viz::EditorTool::Measure, QKeySequence("F5"));
    actNav->setChecked(true);

    toolsMenu->addSeparator();
    m_elementAction = toolsMenu->addAction("Element: C (6)", this, &MainWindow::onSelectElement);
    updateElementButtonText();
    toolsMenu->addAction("Clean Geometry (MMFF94/UFF)", this, &MainWindow::onCleanGeometry);

    // Calculate menu
    auto* calcMenu = menuBar()->addMenu("&Calculate");
    auto* actNewCalc = calcMenu->addAction("&New Calculation...", QKeySequence("Ctrl+Return"),
                                           this, &MainWindow::onNewCalculation);
    m_cancelCalcAction = calcMenu->addAction("&Cancel Running Calculation", this,
                                             &MainWindow::onCancelCalculation);
    m_cancelCalcAction->setEnabled(false);
    calcMenu->addSeparator();
    calcMenu->addAction("Calculation &History && Compare...", QKeySequence("Ctrl+H"), this,
                        &MainWindow::onCalculationHistory);
    calcMenu->addAction("Conformer Search + Parallel Batch xtb...", this,
                        &MainWindow::onConformerBatchXtb);

    // View menu
    auto* viewMenu = menuBar()->addMenu("&View");
    auto* actResetCam = viewMenu->addAction("&Reset Camera", QKeySequence("R"), m_viewport,
                                            &viz::MoleculeGLWidget::resetCamera);
    viewMenu->addSeparator();
    m_styleGroup = new QActionGroup(this);
    auto addStyle = [&](const QString& text, viz::RenderStyle style) {
        auto* act = viewMenu->addAction(text);
        act->setCheckable(true);
        m_styleGroup->addAction(act);
        connect(act, &QAction::triggered, this, [this, style]() {
            m_viewport->setRenderStyle(style);
        });
        return act;
    };
    auto* actBallStick = addStyle("Ball && Stick", viz::RenderStyle::BallAndStick);
    auto* actStick = addStyle("Stick", viz::RenderStyle::Stick);
    auto* actSpaceFill = addStyle("Space-Fill (vdW)", viz::RenderStyle::SpaceFill);
    actBallStick->setChecked(true);

    viewMenu->addSeparator();
    auto* actLabels = viewMenu->addAction("Show Atom &Labels");
    actLabels->setCheckable(true);
    connect(actLabels, &QAction::toggled, m_viewport, &viz::MoleculeGLWidget::setShowLabels);

    m_darkThemeAction = viewMenu->addAction("&Dark Theme");
    m_darkThemeAction->setCheckable(true);
    m_darkThemeAction->setChecked(true);
    connect(m_darkThemeAction, &QAction::toggled, this, &MainWindow::onToggleTheme);

    // Help menu
    auto* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("&About rho", this, &MainWindow::onAbout);

    // Toolbars
    auto* fileBar = addToolBar("File");
    fileBar->setObjectName("FileToolBar");
    fileBar->addAction(actNewMol);
    fileBar->addAction(actNewProj);
    fileBar->addAction(actOpenProj);
    fileBar->addAction(actSaveMol);
    fileBar->addSeparator();
    fileBar->addAction(actImportXyz);
    fileBar->addAction(actExportXyz);
    fileBar->addSeparator();
    fileBar->addAction(actUndo);
    fileBar->addAction(actRedo);

    auto* buildBar = addToolBar("Builder");
    buildBar->setObjectName("BuilderToolBar");
    buildBar->addAction(actNav);
    buildBar->addAction(actAddAtom);
    buildBar->addAction(m_elementAction);
    buildBar->addAction(actAddBond);
    buildBar->addAction(actDelAtom);
    buildBar->addAction(actMeasure);
    buildBar->addSeparator();
    buildBar->addAction(actDeleteSel);

    auto* viewBar = addToolBar("View");
    viewBar->setObjectName("ViewToolBar");
    viewBar->addAction(actBallStick);
    viewBar->addAction(actStick);
    viewBar->addAction(actSpaceFill);
    viewBar->addSeparator();
    viewBar->addAction(actLabels);
    viewBar->addAction(actResetCam);

    auto* calcBar = addToolBar("Calculate");
    calcBar->setObjectName("CalculateToolBar");
    calcBar->addAction(actNewCalc);
    calcBar->addAction(m_cancelCalcAction);

    m_statusCoordsLabel = new QLabel(this);
    statusBar()->addPermanentWidget(m_statusCoordsLabel);
}

void MainWindow::setupConnections() {
    connect(m_viewport, &viz::MoleculeGLWidget::statusMessage, this, [this](const QString& msg) {
        statusBar()->showMessage(msg, 5000);
    });

    connect(m_viewport, &viz::MoleculeGLWidget::atomAddRequested, this,
            [this](int atomicNumber, Vec3 pos, AtomId bondedTo) {
                m_undoStack.beginMacro("Add Atom");
                auto* addCmd = new AddAtomCommand(&m_molecule, atomicNumber, pos,
                                                  [this]() { syncUiAfterMoleculeEdit(); });
                m_undoStack.push(addCmd);
                if (bondedTo != 0 && addCmd->addedAtomId() != 0) {
                    m_undoStack.push(new AddBondCommand(&m_molecule, bondedTo, addCmd->addedAtomId(), 1,
                                                        [this]() { syncUiAfterMoleculeEdit(); }));
                }
                m_undoStack.endMacro();
            });

    connect(m_viewport, &viz::MoleculeGLWidget::atomDeleteRequested, this, [this](AtomId id) {
        m_undoStack.push(new RemoveAtomCommand(&m_molecule, id,
                                               [this]() { syncUiAfterMoleculeEdit(); }));
    });

    connect(m_viewport, &viz::MoleculeGLWidget::bondToggleRequested, this, [this](AtomId a, AtomId b) {
        if (const Bond* existing = m_molecule.findBondBetween(a, b)) {
            if (existing->order < 3) {
                m_undoStack.push(new SetBondOrderCommand(&m_molecule, existing->id, existing->order + 1,
                                                         [this]() { syncUiAfterMoleculeEdit(); }));
            } else {
                m_undoStack.push(new RemoveBondCommand(&m_molecule, existing->id,
                                                       [this]() { syncUiAfterMoleculeEdit(); }));
            }
        } else {
            m_undoStack.push(new AddBondCommand(&m_molecule, a, b, m_viewport->activeBondOrder(),
                                                [this]() { syncUiAfterMoleculeEdit(); }));
        }
    });

    connect(m_sketcher, &SketcherPaletteWidget::toolSelected, this, [this](viz::EditorTool tool) {
        m_viewport->setEditorTool(tool);
    });
    connect(m_sketcher, &SketcherPaletteWidget::elementSelected, this, [this](int z) {
        m_activeElementZ = z;
        m_viewport->setActiveElement(z);
        updateElementButtonText();
        m_viewport->setEditorTool(viz::EditorTool::AddAtom);
        m_sketcher->setActiveTool(viz::EditorTool::AddAtom);
    });
    connect(m_sketcher, &SketcherPaletteWidget::moreElementsRequested, this, &MainWindow::onSelectElement);
    connect(m_sketcher, &SketcherPaletteWidget::bondOrderSelected, m_viewport,
            &viz::MoleculeGLWidget::setActiveBondOrder);
    connect(m_sketcher, &SketcherPaletteWidget::templateRequested, this, [this](const QString& name) {
        m_undoStack.clear();
        m_currentProjectMoleculeId = 0;
        if (name == "Water") m_molecule = Molecule::createWater();
        else if (name == "Methane") m_molecule = Molecule::createMethane();
        else if (name == "Benzene") m_molecule = Molecule::createBenzene();
        m_viewport->setMolecule(&m_molecule);
        syncUiAfterMoleculeEdit();
    });
    connect(m_sketcher, &SketcherPaletteWidget::buildIdentifierRequested, this, &MainWindow::onFromSmiles);
    connect(m_sketcher, &SketcherPaletteWidget::cleanGeometryRequested, this, &MainWindow::onCleanGeometry);

    connect(m_inspector, &InspectorWidget::nameChanged, this, [this](const QString& name) {
        m_molecule.setName(name);
        syncUiAfterMoleculeEdit();
    });
    connect(m_inspector, &InspectorWidget::chargeChanged, this, [this](int c) {
        m_molecule.setCharge(c);
        syncUiAfterMoleculeEdit();
    });
    connect(m_inspector, &InspectorWidget::multiplicityChanged, this, [this](int m) {
        m_molecule.setMultiplicity(m);
        syncUiAfterMoleculeEdit();
    });
    connect(m_inspector, &InspectorWidget::atomCoordinateEdited, this,
            [this](AtomId id, Vec3 newPos) {
                if (const Atom* a = m_molecule.findAtom(id)) {
                    m_undoStack.push(new MoveAtomCommand(&m_molecule, id, a->position, newPos,
                                                         [this]() { syncUiAfterMoleculeEdit(); }));
                }
            });
    connect(m_inspector, &InspectorWidget::atomFrozenToggled, this, [this](AtomId id, bool frozen) {
        m_molecule.setAtomFrozen(id, frozen);
    });
    connect(m_inspector, &InspectorWidget::atomIsotopeEdited, this, [this](AtomId id, int mass) {
        m_molecule.setAtomIsotope(id, mass);
        syncUiAfterMoleculeEdit();
    });
    connect(m_inspector, &InspectorWidget::atomFragmentEdited, this, [this](AtomId id, int frag) {
        m_molecule.setAtomFragment(id, frag);
    });

    connect(m_explorer, &ProjectExplorerWidget::saveCurrentMoleculeRequested, this,
            &MainWindow::onSaveMoleculeToProject);
    connect(m_explorer, &ProjectExplorerWidget::loadMoleculeRequested, this,
            &MainWindow::onLoadMoleculeFromProject);
    connect(m_explorer, &ProjectExplorerWidget::deleteMoleculeRequested, this,
            &MainWindow::onDeleteMoleculeFromProject);

    connect(m_results, &ResultsWidget::animateModeRequested, m_viewport,
            &viz::MoleculeGLWidget::startModeAnimation);
    connect(m_results, &ResultsWidget::stopAnimationRequested, m_viewport,
            &viz::MoleculeGLWidget::stopModeAnimation);
    connect(m_results, &ResultsWidget::isosurfaceRequested, m_viewport,
            &viz::MoleculeGLWidget::setIsosurfaces);
    connect(m_results, &ResultsWidget::clearIsosurfaceRequested, m_viewport,
            &viz::MoleculeGLWidget::clearIsosurfaces);

    connect(m_calcManager, &engines::CalculationManager::jobStarted, this,
            [this](uint64_t jobId, const QString& summary) {
                m_cancelCalcAction->setEnabled(true);
                m_console->appendInfo(QString("Job #%1 started: %2").arg(jobId).arg(summary));
                statusBar()->showMessage(QString("Running: %1").arg(summary));
            });

    connect(m_calcManager, &engines::CalculationManager::jobFinished, this,
            [this](uint64_t jobId, const engines::CalculationResult& res,
                   const engines::CalculationSpec& spec) {
                m_cancelCalcAction->setEnabled(m_calcManager->isRunning());
                m_results->setResult(res, spec);

                if (auto* dock = findChild<QDockWidget*>("ResultsDock")) {
                    dock->raise();
                }

                if (res.success) {
                    m_console->appendInfo(
                        QString("Job #%1 finished (%2 s). Energy = %3 Eh")
                            .arg(jobId)
                            .arg(res.elapsedSeconds, 0, 'f', 2)
                            .arg(res.totalEnergyHartree.value_or(0.0), 0, 'f', 8));
                    statusBar()->showMessage("Calculation completed", 5000);

                    if (res.optimizedMolecule.has_value() &&
                        spec.calcType == engines::CalcType::GeometryOptimization) {
                        const QString origName = m_molecule.name();
                        const int origChg = m_molecule.charge();
                        const int origMult = m_molecule.multiplicity();
                        m_molecule = *res.optimizedMolecule;
                        m_molecule.setName(origName);
                        m_molecule.setCharge(origChg);
                        m_molecule.setMultiplicity(origMult);
                        m_viewport->setMolecule(&m_molecule);
                        syncUiAfterMoleculeEdit();
                        m_console->appendInfo("Applied optimized geometry to viewport.");
                    }
                } else {
                    m_console->appendError(QString("Job #%1 failed: %2").arg(jobId).arg(res.errorMessage));
                    statusBar()->showMessage("Calculation failed", 5000);
                }

                if (m_db.isOpen() && m_currentProjectMoleculeId > 0) {
                    QString err;
                    m_db.saveCalculation(
                        m_currentProjectMoleculeId, res.engineName, res.engineVersion,
                        engines::calcTypeToString(spec.calcType), spec.method, spec.basisSet,
                        m_molecule.charge(), m_molecule.multiplicity(), res.statusText,
                        res.rawInput, res.rawOutput, res.totalEnergyHartree, res.errorMessage, &err);
                }
            });
}

void MainWindow::syncUiAfterMoleculeEdit() {
    m_viewport->refreshMolecule();
    m_inspector->updateFromMolecule(m_molecule);
    m_statusCoordsLabel->setText(QString("%1 | %2 atoms, %3 bonds | Q=%4, 2S+1=%5")
                                     .arg(MolecularProperties::hillFormula(m_molecule))
                                     .arg(m_molecule.atoms().size())
                                     .arg(m_molecule.bonds().size())
                                     .arg(m_molecule.charge())
                                     .arg(m_molecule.multiplicity()));
}

void MainWindow::onNewMolecule() {
    m_undoStack.clear();
    m_currentProjectMoleculeId = 0;
    m_molecule = Molecule("Untitled");
    m_viewport->setMolecule(&m_molecule);
    syncUiAfterMoleculeEdit();
    m_console->appendInfo("Created new empty molecule.");
}

bool MainWindow::openProjectFile(const QString& filePath) {
    QString err;
    if (!m_db.createOrOpen(filePath, QFileInfo(filePath).completeBaseName(), &err)) {
        m_console->appendError("Project error: " + err);
        return false;
    }
    refreshProjectExplorer();
    m_console->appendInfo("Opened project: " + filePath);
    return true;
}

void MainWindow::onNewProject() {
    const QString path = QFileDialog::getSaveFileName(
        this, "Create rho Project", QString(), "rho Project (*.rho.sqlite *.sqlite)");
    if (path.isEmpty()) return;
    openProjectFile(path);
}

void MainWindow::onOpenProject() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Open rho Project", QString(), "rho Project (*.rho.sqlite *.sqlite);;All Files (*)");
    if (path.isEmpty()) return;
    openProjectFile(path);
}

void MainWindow::onSaveMoleculeToProject() {
    if (!m_db.isOpen()) {
        onNewProject();
        if (!m_db.isOpen()) return;
    }
    QString err;
    const int64_t savedId = m_db.saveMolecule(m_molecule, m_currentProjectMoleculeId, &err);
    if (savedId <= 0) {
        m_console->appendError("Failed to save molecule: " + err);
        return;
    }
    m_currentProjectMoleculeId = savedId;
    refreshProjectExplorer();
    m_console->appendInfo(QString("Saved '%1' (id=%2) to project.").arg(m_molecule.name()).arg(savedId));
}

void MainWindow::onLoadMoleculeFromProject(int64_t id) {
    QString err;
    auto loaded = m_db.loadMolecule(id, &err);
    if (!loaded) {
        m_console->appendError("Failed to load molecule: " + err);
        return;
    }
    m_undoStack.clear();
    m_currentProjectMoleculeId = id;
    m_molecule = std::move(*loaded);
    m_viewport->setMolecule(&m_molecule);
    syncUiAfterMoleculeEdit();
    m_console->appendInfo(QString("Loaded '%1' (id=%2) from project.").arg(m_molecule.name()).arg(id));
}

void MainWindow::onDeleteMoleculeFromProject(int64_t id) {
    QString err;
    if (!m_db.deleteMolecule(id, &err)) {
        m_console->appendError("Failed to delete molecule: " + err);
        return;
    }
    if (m_currentProjectMoleculeId == id) {
        m_currentProjectMoleculeId = 0;
    }
    refreshProjectExplorer();
    m_console->appendInfo(QString("Deleted molecule id=%1 from project.").arg(id));
}

void MainWindow::refreshProjectExplorer() {
    m_explorer->setProjectInfo(m_db.projectName(), m_db.filePath());
    m_explorer->setMolecules(m_db.listMolecules());
}

bool MainWindow::importXyzFile(const QString& filePath) {
    const auto res = io::XyzCodec::readFile(filePath, true);
    if (!res.ok || res.frames.empty()) {
        m_console->appendError("XYZ import failed: " + res.error);
        return false;
    }
    m_undoStack.clear();
    m_currentProjectMoleculeId = 0;
    m_molecule = res.frames.front();
    m_viewport->setMolecule(&m_molecule);
    syncUiAfterMoleculeEdit();
    m_console->appendInfo(QString("Imported '%1' (%2 atoms, %3 frames).")
                              .arg(filePath)
                              .arg(m_molecule.atoms().size())
                              .arg(res.frames.size()));
    return true;
}

void MainWindow::onImportXyz() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Import Molecular Structure", QString(),
        "All Supported (*.xyz *.mol *.sdf *.pdb *.cif *.mol2);;XYZ Files (*.xyz);;MOL/SDF (*.mol *.sdf);;PDB (*.pdb);;CIF (*.cif);;MOL2 (*.mol2);;All Files (*)");
    if (path.isEmpty()) return;
    const QString ext = QFileInfo(path).suffix().toLower();
    if (ext == "xyz" || ext.isEmpty()) {
        if (!importXyzFile(path)) {
            QMessageBox::warning(this, "Import Failed", "See Console for details.");
        }
        return;
    }
    const auto res = io::ChemistryBridge::importViaOpenBabel(path, ext);
    if (!res.ok) {
        m_console->appendError("Import failed: " + res.error);
        QMessageBox::warning(this, "Import Failed", res.error);
        return;
    }
    m_undoStack.clear();
    m_currentProjectMoleculeId = 0;
    m_molecule = res.molecule;
    m_viewport->setMolecule(&m_molecule);
    syncUiAfterMoleculeEdit();
    m_console->appendInfo(QString("Imported '%1' (%2 atoms).").arg(path).arg(m_molecule.atoms().size()));
}

void MainWindow::onExportXyz() {
    const QString path = QFileDialog::getSaveFileName(
        this, "Export Molecular Structure", m_molecule.name() + ".xyz",
        "XYZ Files (*.xyz);;MDL MOL (*.mol);;SDF (*.sdf);;PDB (*.pdb);;CIF (*.cif);;MOL2 (*.mol2)");
    if (path.isEmpty()) return;
    const QString ext = QFileInfo(path).suffix().toLower();
    QString err;
    const bool ok = (ext == "xyz" || ext.isEmpty())
                        ? io::XyzCodec::writeFile(path, m_molecule, &err)
                        : io::ChemistryBridge::exportViaOpenBabel(m_molecule, path, ext, &err);
    if (!ok) {
        m_console->appendError("Export failed: " + err);
        QMessageBox::warning(this, "Export Failed", err);
        return;
    }
    m_console->appendInfo("Exported structure to: " + path);
}

void MainWindow::onSelectElement() {
    PeriodicTableDialog dlg(m_activeElementZ, this);
    if (dlg.exec() == QDialog::Accepted) {
        m_activeElementZ = dlg.selectedAtomicNumber();
        m_viewport->setActiveElement(m_activeElementZ);
        m_sketcher->setActiveElement(m_activeElementZ);
        updateElementButtonText();
    }
}

void MainWindow::onSelectAllAtoms() {
    std::vector<AtomId> ids;
    ids.reserve(m_molecule.atoms().size());
    for (const auto& a : m_molecule.atoms()) ids.push_back(a.id);
    m_viewport->selectAtoms(ids);
}

void MainWindow::onInvertSelection() {
    const auto& cur = m_viewport->selectedAtoms();
    std::unordered_set<AtomId> selSet(cur.begin(), cur.end());
    std::vector<AtomId> inv;
    for (const auto& a : m_molecule.atoms()) {
        if (!selSet.count(a.id)) inv.push_back(a.id);
    }
    m_viewport->selectAtoms(inv);
}

void MainWindow::onSelectConnectedFragment() {
    const auto& cur = m_viewport->selectedAtoms();
    if (cur.empty()) {
        statusBar()->showMessage("Select at least one seed atom first", 3000);
        return;
    }
    std::unordered_set<AtomId> visited(cur.begin(), cur.end());
    std::queue<AtomId> q;
    for (AtomId id : cur) q.push(id);
    while (!q.empty()) {
        const AtomId u = q.front();
        q.pop();
        for (const auto& b : m_molecule.bonds()) {
            AtomId v = 0;
            if (b.atomA == u) v = b.atomB;
            else if (b.atomB == u) v = b.atomA;
            if (v != 0 && !visited.count(v)) {
                visited.insert(v);
                q.push(v);
            }
        }
    }
    std::vector<AtomId> out(visited.begin(), visited.end());
    m_viewport->selectAtoms(out);
}

void MainWindow::onSelectByElement() {
    PeriodicTableDialog dlg(m_activeElementZ, this);
    if (dlg.exec() != QDialog::Accepted) return;
    const int targetZ = dlg.selectedAtomicNumber();
    std::vector<AtomId> ids;
    for (const auto& a : m_molecule.atoms()) {
        if (a.atomicNumber == targetZ) ids.push_back(a.id);
    }
    m_viewport->selectAtoms(ids);
}

void MainWindow::updateElementButtonText() {
    if (const ElementInfo* el = ElementData::byAtomicNumber(m_activeElementZ)) {
        m_elementAction->setText(QString("Element: %1 (%2)").arg(el->symbol).arg(el->atomicNumber));
    }
}

void MainWindow::onDeleteSelectedAtoms() {
    const auto selected = m_viewport->selectedAtoms();
    if (selected.empty()) return;
    m_undoStack.beginMacro("Delete Selected Atoms");
    for (AtomId id : selected) {
        m_undoStack.push(new RemoveAtomCommand(&m_molecule, id,
                                               [this]() { syncUiAfterMoleculeEdit(); }));
    }
    m_undoStack.endMacro();
}

void MainWindow::onPerceiveBonds() {
    m_molecule.perceiveBonds();
    syncUiAfterMoleculeEdit();
    m_console->appendInfo(QString("Perceived %1 bonds.").arg(m_molecule.bonds().size()));
}

void MainWindow::onToggleTheme(bool dark) {
    applyTheme(dark);
}

void MainWindow::applyTheme(bool dark) {
    m_darkTheme = dark;
    qApp->setStyle("Fusion");
    if (dark) {
        QPalette p;
        p.setColor(QPalette::Window, QColor(36, 40, 47));
        p.setColor(QPalette::WindowText, QColor(225, 229, 235));
        p.setColor(QPalette::Base, QColor(26, 29, 34));
        p.setColor(QPalette::AlternateBase, QColor(42, 46, 54));
        p.setColor(QPalette::ToolTipBase, QColor(30, 34, 40));
        p.setColor(QPalette::ToolTipText, QColor(225, 229, 235));
        p.setColor(QPalette::Text, QColor(225, 229, 235));
        p.setColor(QPalette::Button, QColor(48, 53, 62));
        p.setColor(QPalette::ButtonText, QColor(225, 229, 235));
        p.setColor(QPalette::BrightText, Qt::red);
        p.setColor(QPalette::Highlight, QColor(58, 110, 165));
        p.setColor(QPalette::HighlightedText, Qt::white);
        qApp->setPalette(p);
    } else {
        qApp->setPalette(qApp->style()->standardPalette());
    }
    m_viewport->setDarkBackground(dark);
}

void MainWindow::onAbout() {
    QMessageBox::about(
        this, "About rho (ρ)",
        "<b>rho (ρ) 0.1.0</b><br>"
        "Cross-platform computational chemistry desktop application.<br><br>"
        "Self-contained scientific runtime with 3D OpenGL builder, xtb, Psi4, PySCF, "
        "RDKit, Open Babel, SQLite provenance, and parallel batch execution.");
}

void MainWindow::onImportOpenBabel() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Import Molecular Structure", QString(),
        "Chemical Files (*.mol *.sdf *.pdb *.cif *.mol2);;All Files (*)");
    if (path.isEmpty()) return;
    const QString ext = QFileInfo(path).suffix().toLower();
    const auto res = io::ChemistryBridge::importViaOpenBabel(path, ext);
    if (!res.ok) {
        m_console->appendError("Import failed: " + res.error);
        QMessageBox::warning(this, "Import Failed", res.error);
        return;
    }
    m_undoStack.clear();
    m_currentProjectMoleculeId = 0;
    m_molecule = res.molecule;
    m_viewport->setMolecule(&m_molecule);
    syncUiAfterMoleculeEdit();
    m_console->appendInfo(QString("Imported '%1' (%2 atoms).").arg(path).arg(m_molecule.atoms().size()));
}

void MainWindow::onExportOpenBabel() {
    const QString path = QFileDialog::getSaveFileName(
        this, "Export Molecular Structure", m_molecule.name() + ".mol",
        "MDL MOL (*.mol);;SDF (*.sdf);;PDB (*.pdb)");
    if (path.isEmpty()) return;
    const QString ext = QFileInfo(path).suffix().toLower();
    QString err;
    if (!io::ChemistryBridge::exportViaOpenBabel(m_molecule, path, ext, &err)) {
        m_console->appendError("Export failed: " + err);
        QMessageBox::warning(this, "Export Failed", err);
        return;
    }
    m_console->appendInfo("Exported structure to: " + path);
}

void MainWindow::onFromSmiles() {
    bool ok = false;
    const QString ident = QInputDialog::getText(
        this, "Build 3D Molecule from SMILES or InChI",
        "Enter SMILES or InChI (e.g. CCO or InChI=1S/...):", QLineEdit::Normal, "CCO", &ok);
    if (!ok || ident.trimmed().isEmpty()) return;

    const auto res = io::ChemistryBridge::moleculeFromSmiles(ident.trimmed(), true);
    if (!res.ok) {
        m_console->appendError("Identifier build failed: " + res.error);
        QMessageBox::warning(this, "Identifier Error", res.error);
        return;
    }
    m_undoStack.clear();
    m_currentProjectMoleculeId = 0;
    m_molecule = res.molecule;
    m_viewport->setMolecule(&m_molecule);
    syncUiAfterMoleculeEdit();
    m_console->appendInfo(QString("Built 3D structure from '%1' (%2 atoms).")
                              .arg(ident.trimmed())
                              .arg(m_molecule.atoms().size()));
}

void MainWindow::onShowIdentifiers() {
    if (m_molecule.atoms().empty()) return;
    QString smiles, inchi, err;
    if (!io::ChemistryBridge::toIdentifiers(m_molecule, smiles, inchi, &err)) {
        QMessageBox::warning(this, "Identifier Error", err);
        return;
    }
    QMessageBox::information(
        this, "Chemical Identifiers",
        QString("<b>SMILES:</b> %1<br><br><b>InChI:</b> %2")
            .arg(smiles.toHtmlEscaped(), inchi.toHtmlEscaped()));
}

void MainWindow::onCopyAtoms() {
    if (m_molecule.atoms().empty()) return;
    const auto& sel = m_viewport->selectedAtoms();
    std::unordered_set<AtomId> targetSet(sel.begin(), sel.end());
    const bool copyAll = targetSet.empty();

    QJsonArray atomsArr;
    for (const auto& a : m_molecule.atoms()) {
        if (!copyAll && !targetSet.count(a.id)) continue;
        atomsArr.append(QJsonObject{
            {"id", static_cast<qint64>(a.id)},
            {"z", a.atomicNumber},
            {"x", a.position.x},
            {"y", a.position.y},
            {"z_coord", a.position.z},
            {"formal_charge", a.formalCharge},
            {"isotope", a.isotopeMassNumber},
            {"fragment_id", a.fragmentId},
            {"frozen", a.frozen}
        });
    }
    QJsonArray bondsArr;
    for (const auto& b : m_molecule.bonds()) {
        if (!copyAll && (!targetSet.count(b.atomA) || !targetSet.count(b.atomB))) continue;
        bondsArr.append(QJsonObject{
            {"a", static_cast<qint64>(b.atomA)},
            {"b", static_cast<qint64>(b.atomB)},
            {"order", b.order}
        });
    }

    auto* mime = new QMimeData();
    mime->setData("application/x-rho-molecule",
                  QJsonDocument(QJsonObject{{"atoms", atomsArr}, {"bonds", bondsArr}})
                      .toJson(QJsonDocument::Compact));
    QApplication::clipboard()->setMimeData(mime);
    m_console->appendInfo(QString("Copied %1 atom(s) to clipboard.").arg(atomsArr.size()));
}

void MainWindow::onPasteAtoms() {
    const QMimeData* mime = QApplication::clipboard()->mimeData();
    if (!mime || !mime->hasFormat("application/x-rho-molecule")) return;
    const QJsonDocument doc = QJsonDocument::fromJson(mime->data("application/x-rho-molecule"));
    if (!doc.isObject()) return;

    const QJsonObject obj = doc.object();
    const QJsonArray atomsArr = obj["atoms"].toArray();
    const QJsonArray bondsArr = obj["bonds"].toArray();
    if (atomsArr.isEmpty()) return;

    QHash<qint64, AtomId> idMap;
    std::vector<AtomId> pastedIds;
    const double offset = m_molecule.atoms().empty() ? 0.0 : 1.8;

    for (const auto& v : atomsArr) {
        const QJsonObject ao = v.toObject();
        const AtomId newId = m_molecule.addAtom(
            ao["z"].toInt(6),
            {ao["x"].toDouble() + offset, ao["y"].toDouble(), ao["z_coord"].toDouble()},
            ao["formal_charge"].toInt(0),
            ao["isotope"].toInt(0),
            {},
            ao["frozen"].toBool(false));
        m_molecule.setAtomFragment(newId, ao["fragment_id"].toInt(1));
        idMap.insert(ao["id"].toInteger(), newId);
        pastedIds.push_back(newId);
    }
    for (const auto& v : bondsArr) {
        const QJsonObject bo = v.toObject();
        const AtomId a = idMap.value(bo["a"].toInteger(), 0);
        const AtomId b = idMap.value(bo["b"].toInteger(), 0);
        if (a != 0 && b != 0) {
            m_molecule.addBond(a, b, bo["order"].toInt(1));
        }
    }
    syncUiAfterMoleculeEdit();
    m_viewport->selectAtoms(pastedIds);
    m_console->appendInfo(QString("Pasted %1 atom(s) from clipboard.").arg(pastedIds.size()));
}

void MainWindow::onEditInternalCoordinate() {
    const auto& sel = m_viewport->selectedAtoms();
    if (sel.size() == 2) {
        const auto cur = MolecularProperties::distance(m_molecule, sel[0], sel[1]);
        if (!cur) return;
        bool ok = false;
        const double val = QInputDialog::getDouble(
            this, "Set Bond Length", "New distance (Å):", *cur, 0.2, 20.0, 4, &ok);
        if (ok && MolecularProperties::setBondLength(m_molecule, sel[0], sel[1], val)) {
            syncUiAfterMoleculeEdit();
        }
    } else if (sel.size() == 3) {
        const auto cur = MolecularProperties::angleDegrees(m_molecule, sel[0], sel[1], sel[2]);
        if (!cur) return;
        bool ok = false;
        const double val = QInputDialog::getDouble(
            this, "Set Bond Angle", "New angle (degrees):", *cur, 1.0, 179.9, 2, &ok);
        if (ok && MolecularProperties::setBondAngle(m_molecule, sel[0], sel[1], sel[2], val)) {
            syncUiAfterMoleculeEdit();
        }
    } else if (sel.size() == 4) {
        const auto cur = MolecularProperties::dihedralDegrees(m_molecule, sel[0], sel[1], sel[2], sel[3]);
        if (!cur) return;
        bool ok = false;
        const double val = QInputDialog::getDouble(
            this, "Set Dihedral Angle", "New dihedral (degrees):", *cur, -180.0, 180.0, 2, &ok);
        if (ok && MolecularProperties::setDihedral(m_molecule, sel[0], sel[1], sel[2], sel[3], val)) {
            syncUiAfterMoleculeEdit();
        }
    } else {
        QMessageBox::information(
            this, "Internal Coordinate Editor",
            "Select 2 atoms (bond length), 3 atoms (bond angle), or 4 atoms (dihedral) in the 3D viewport first.");
    }
}

void MainWindow::onCleanGeometry() {
    if (m_molecule.atoms().empty()) return;
    const auto res = io::ChemistryBridge::cleanGeometry(m_molecule);
    if (!res.ok) {
        m_console->appendError("Geometry cleanup failed: " + res.error);
        return;
    }
    m_undoStack.clear();
    m_molecule = res.molecule;
    m_viewport->setMolecule(&m_molecule);
    syncUiAfterMoleculeEdit();
    m_console->appendInfo("Cleaned 3D geometry using RDKit MMFF94/UFF.");
}

void MainWindow::onConformerBatchXtb() {
    bool ok = false;
    const QString smiles = QInputDialog::getText(
        this, "Conformer Search + Parallel Batch xtb",
        "Enter SMILES for conformer generation:", QLineEdit::Normal, "CCCC", &ok);
    if (!ok || smiles.trimmed().isEmpty()) return;

    m_console->appendInfo("Generating conformers (RDKit ETKDGv3)...");
    const auto confs = io::ChemistryBridge::generateConformers(smiles.trimmed(), 6);
    if (!confs.ok || confs.conformers.empty()) {
        m_console->appendError("Conformer generation failed: " + confs.error);
        return;
    }

    std::vector<Molecule> mols;
    for (const auto& c : confs.conformers) mols.push_back(c.molecule);

    m_console->appendInfo(QString("Running parallel batch xtb (ProcessPoolExecutor) on %1 conformers...")
                              .arg(mols.size()));
    const auto batch = io::ChemistryBridge::runParallelBatchXtb(mols, {"--gfn", "2", "--sp"});
    if (!batch.ok) {
        m_console->appendError("Batch xtb failed: " + batch.error);
        return;
    }

    m_console->appendInfo(QString("Batch completed in %1 s using %2 worker processes:")
                              .arg(batch.totalElapsedSeconds, 0, 'f', 2)
                              .arg(batch.workers));
    for (const auto& item : batch.items) {
        if (item.ok && item.energyHartree) {
            m_console->appendInfo(QString("  %1: %2 Eh (%3 s)")
                                      .arg(item.id)
                                      .arg(*item.energyHartree, 0, 'f', 8)
                                      .arg(item.elapsedSeconds, 0, 'f', 2));
        } else {
            m_console->appendWarning(QString("  %1: FAILED (%2)").arg(item.id, item.error));
        }
    }
}

void MainWindow::onNewCalculation() {
    if (m_molecule.atoms().empty()) {
        QMessageBox::information(this, "Empty Molecule", "Add or import a molecule before running a calculation.");
        return;
    }
    CalculationSetupDialog dlg(m_molecule, m_engineStatuses, this);
    if (dlg.exec() == QDialog::Accepted) {
        const auto spec = dlg.calculationSpec();
        m_calcManager->submitCalculation(m_molecule, spec);
    }
}

void MainWindow::onCancelCalculation() {
    m_calcManager->cancelAll();
    m_console->appendWarning("Cancellation requested for running calculation.");
}

void MainWindow::onCalculationHistory() {
    if (!m_db.isOpen()) {
        QMessageBox::information(this, "No Project Open",
                                 "Open or create a project database first to inspect calculation history.");
        return;
    }
    CalculationHistoryDialog dlg(m_db, this);
    dlg.exec();
}

void MainWindow::onExportArchive() {
    if (!m_db.isOpen()) {
        QMessageBox::information(this, "No Project Open", "Open or create a project first.");
        return;
    }
    const QString zipPath = QFileDialog::getSaveFileName(
        this, "Export Portable Project Archive", "project.rho.zip", "rho Archive (*.rho.zip *.zip)");
    if (zipPath.isEmpty()) return;

    QString err;
    if (!io::ChemistryBridge::exportProjectArchive(m_db.filePath(), zipPath, m_db.projectName(), &err)) {
        m_console->appendError("Archive export failed: " + err);
        QMessageBox::warning(this, "Archive Export Failed", err);
        return;
    }
    m_console->appendInfo("Exported verified project archive: " + zipPath);
}

void MainWindow::onImportArchive() {
    const QString zipPath = QFileDialog::getOpenFileName(
        this, "Import Portable Project Archive", QString(), "rho Archive (*.rho.zip *.zip)");
    if (zipPath.isEmpty()) return;

    const QString destDb = QFileDialog::getSaveFileName(
        this, "Save Extracted Project Database", "imported.rho.sqlite", "rho Project (*.rho.sqlite *.sqlite)");
    if (destDb.isEmpty()) return;

    QString err;
    if (!io::ChemistryBridge::importProjectArchive(zipPath, destDb, &err)) {
        m_console->appendError("Archive import failed: " + err);
        QMessageBox::warning(this, "Archive Import Failed", err);
        return;
    }
    openProjectFile(destDb);
    m_console->appendInfo("Imported and verified project archive from: " + zipPath);
}

} // namespace rho::ui

#include "ui/SketcherPaletteWidget.h"
#include "core/ElementData.h"

#include <QButtonGroup>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace rho::ui {

SketcherPaletteWidget::SketcherPaletteWidget(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 6);
    root->setSpacing(6);

    // 1. Interaction Tools
    auto* toolBox = new QGroupBox("Tools", this);
    auto* toolGrid = new QGridLayout(toolBox);
    toolGrid->setSpacing(3);
    m_toolGroup = new QButtonGroup(this);
    m_toolGroup->setExclusive(true);

    struct ToolDef { QString label; viz::EditorTool tool; QString tip; };
    const ToolDef tools[] = {
        {"Orbit",    viz::EditorTool::Navigate,   "Orbit/Pan/Zoom & Click Select (F1)"},
        {"Box Sel",  viz::EditorTool::SelectBox,  "Drag Box to Select Atoms (Alt+Drag)"},
        {"+ Atom",   viz::EditorTool::AddAtom,    "Click to Place or Attach Atom (F2)"},
        {"Bond",     viz::EditorTool::AddBond,    "Click Two Atoms to Add/Cycle Bond (F3)"},
        {"Erase",    viz::EditorTool::DeleteAtom, "Click Atom to Delete (F4)"},
        {"Measure",  viz::EditorTool::Measure,    "Select 2-4 Atoms to Measure (F5)"}
    };
    int idx = 0;
    for (const auto& t : tools) {
        auto* btn = new QPushButton(t.label, toolBox);
        btn->setCheckable(true);
        btn->setToolTip(t.tip);
        if (t.tool == viz::EditorTool::Navigate) btn->setChecked(true);
        m_toolGroup->addButton(btn, static_cast<int>(t.tool));
        toolGrid->addWidget(btn, idx / 2, idx % 2);
        connect(btn, &QPushButton::clicked, this, [this, tool = t.tool]() {
            emit toolSelected(tool);
        });
        ++idx;
    }
    root->addWidget(toolBox);

    // 2. Quick Elements (RCSB Chemical Sketch Tool style)
    auto* elemBox = new QGroupBox("Elements", this);
    auto* elemGrid = new QGridLayout(elemBox);
    elemGrid->setSpacing(3);
    m_elemGroup = new QButtonGroup(this);
    m_elemGroup->setExclusive(true);

    const int quickZ[] = {6, 1, 7, 8, 9, 15, 16, 17, 35};
    for (int i = 0; i < 9; ++i) {
        const int z = quickZ[i];
        const ElementInfo* el = ElementData::byAtomicNumber(z);
        auto* btn = new QPushButton(el ? el->symbol : QString::number(z), elemBox);
        btn->setCheckable(true);
        btn->setToolTip(el ? el->name : "");
        if (z == 6) btn->setChecked(true);
        m_elemGroup->addButton(btn, z);
        elemGrid->addWidget(btn, i / 3, i % 3);
        connect(btn, &QPushButton::clicked, this, [this, z]() {
            emit elementSelected(z);
        });
    }
    m_moreElemBtn = new QPushButton("Table...", elemBox);
    m_moreElemBtn->setToolTip("Open Full 118-Element Periodic Table");
    elemGrid->addWidget(m_moreElemBtn, 3, 0, 1, 3);
    connect(m_moreElemBtn, &QPushButton::clicked, this,
            &SketcherPaletteWidget::moreElementsRequested);
    root->addWidget(elemBox);

    // 3. Bond Order
    auto* bondBox = new QGroupBox("Bond Order", this);
    auto* bondRow = new QHBoxLayout(bondBox);
    bondRow->setSpacing(3);
    m_bondGroup = new QButtonGroup(this);
    m_bondGroup->setExclusive(true);
    const struct { QString label; int order; } bonds[] = {
        {"1", 1}, {"2", 2}, {"3", 3}, {"Ar", 4}
    };
    for (const auto& b : bonds) {
        auto* btn = new QPushButton(b.label, bondBox);
        btn->setCheckable(true);
        if (b.order == 1) btn->setChecked(true);
        m_bondGroup->addButton(btn, b.order);
        bondRow->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [this, ord = b.order]() {
            emit bondOrderSelected(ord);
        });
    }
    root->addWidget(bondBox);

    // 4. Templates & Quick Build
    auto* tmplBox = new QGroupBox("Templates & Build", this);
    auto* tmplGrid = new QGridLayout(tmplBox);
    tmplGrid->setSpacing(3);

    const QStringList tmpls = {"Water", "Methane", "Benzene"};
    for (int i = 0; i < tmpls.size(); ++i) {
        auto* btn = new QPushButton(tmpls[i], tmplBox);
        tmplGrid->addWidget(btn, i / 2, i % 2);
        connect(btn, &QPushButton::clicked, this, [this, name = tmpls[i]]() {
            emit templateRequested(name);
        });
    }
    auto* smilesBtn = new QPushButton("SMILES / InChI...", tmplBox);
    tmplGrid->addWidget(smilesBtn, 2, 0, 1, 2);
    connect(smilesBtn, &QPushButton::clicked, this,
            &SketcherPaletteWidget::buildIdentifierRequested);

    auto* cleanBtn = new QPushButton("Clean 3D (MMFF94)", tmplBox);
    tmplGrid->addWidget(cleanBtn, 3, 0, 1, 2);
    connect(cleanBtn, &QPushButton::clicked, this,
            &SketcherPaletteWidget::cleanGeometryRequested);

    root->addWidget(tmplBox);
    root->addStretch();
}

void SketcherPaletteWidget::setActiveElement(int atomicNumber) {
    if (auto* btn = m_elemGroup->button(atomicNumber)) {
        btn->setChecked(true);
    } else if (auto* checked = m_elemGroup->checkedButton()) {
        m_elemGroup->setExclusive(false);
        checked->setChecked(false);
        m_elemGroup->setExclusive(true);
    }
}

void SketcherPaletteWidget::setActiveTool(viz::EditorTool tool) {
    if (auto* btn = m_toolGroup->button(static_cast<int>(tool))) {
        btn->setChecked(true);
    }
}

} // namespace rho::ui

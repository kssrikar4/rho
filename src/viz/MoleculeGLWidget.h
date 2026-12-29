#pragma once

#include "core/Molecule.h"
#include "viz/CubeIsosurface.h"

#include <QMatrix4x4>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLWidget>
#include <QTimer>
#include <QVector3D>
#include <vector>

namespace rho::viz {

enum class RenderStyle {
    BallAndStick,
    Stick,
    SpaceFill
};

enum class EditorTool {
    Navigate,
    SelectBox,
    AddAtom,
    AddBond,
    DeleteAtom,
    Measure
};

class MoleculeGLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    explicit MoleculeGLWidget(QWidget* parent = nullptr);
    ~MoleculeGLWidget() override;

    void setMolecule(const Molecule* mol);
    void refreshMolecule();

    void setRenderStyle(RenderStyle style);
    RenderStyle renderStyle() const { return m_style; }

    void setEditorTool(EditorTool tool);
    EditorTool editorTool() const { return m_tool; }

    void setActiveElement(int atomicNumber) { m_activeElementZ = atomicNumber; }
    int activeElement() const { return m_activeElementZ; }

    void setActiveBondOrder(int order) { m_activeBondOrder = std::clamp(order, 1, 4); }
    int activeBondOrder() const { return m_activeBondOrder; }

    void setDarkBackground(bool dark);
    bool isDarkBackground() const { return m_darkBg; }

    void setShowLabels(bool show);
    bool showLabels() const { return m_showLabels; }

    void resetCamera();
    void clearSelection();
    void selectAtoms(const std::vector<AtomId>& ids);
    const std::vector<AtomId>& selectedAtoms() const { return m_selectedAtoms; }

    void startModeAnimation(const std::vector<Vec3>& displacements, double amplitude = 0.35);
    void stopModeAnimation();

    void setIsosurfaces(const SurfaceMesh& posMesh, const SurfaceMesh& negMesh,
                        const SurfaceMesh& midMesh = {});
    void clearIsosurfaces();

signals:
    void selectionChanged(const std::vector<rho::AtomId>& selectedAtoms);
    void atomAddRequested(int atomicNumber, rho::Vec3 position, rho::AtomId bondedTo);
    void atomDeleteRequested(rho::AtomId atomId);
    void bondToggleRequested(rho::AtomId a, rho::AtomId b);
    void atomMovedRequested(rho::AtomId atomId, rho::Vec3 oldPos, rho::Vec3 newPos);
    void statusMessage(const QString& msg);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    struct Mesh {
        QOpenGLVertexArrayObject vao;
        QOpenGLBuffer vbo{QOpenGLBuffer::VertexBuffer};
        QOpenGLBuffer ibo{QOpenGLBuffer::IndexBuffer};
        int indexCount = 0;
        bool initialized = false;
    };

    void buildSphereMesh(int stacks, int slices);
    void buildCylinderMesh(int slices);
    void drawMesh(Mesh& mesh, const QMatrix4x4& model, const QVector3D& color, float alpha = 1.0f);

    QMatrix4x4 viewMatrix() const;
    QMatrix4x4 projectionMatrix() const;
    void screenRay(const QPoint& pos, QVector3D& originOut, QVector3D& dirOut) const;
    AtomId pickAtom(const QPoint& pos) const;
    QVector3D unprojectToTargetPlane(const QPoint& pos) const;

    void drawOverlay(QPainter& painter);
    QString currentMeasurementText() const;

    const Molecule* m_molecule = nullptr;
    RenderStyle m_style = RenderStyle::BallAndStick;
    EditorTool m_tool = EditorTool::Navigate;
    int m_activeElementZ = 6;
    int m_activeBondOrder = 1;
    bool m_darkBg = true;
    bool m_showLabels = false;

    // Camera (spherical orbit around target)
    QVector3D m_target{0.0f, 0.0f, 0.0f};
    float m_distance = 10.0f;
    float m_yaw = 30.0f;
    float m_pitch = 20.0f;

    // Interaction state
    QPoint m_pressPos;
    QPoint m_lastMousePos;
    bool m_orbiting = false;
    bool m_panning = false;
    bool m_boxSelecting = false;
    QRect m_selectionRect;
    AtomId m_bondStartAtom = 0;
    std::vector<AtomId> m_selectedAtoms;

    // GL resources
    bool m_glReady = false;
    QOpenGLShaderProgram m_program;
    Mesh m_sphereMesh;
    Mesh m_cylinderMesh;

    // Vibrational mode animation
    QTimer m_animTimer;
    double m_animPhase = 0.0;
    double m_animAmplitude = 0.35;
    std::vector<Vec3> m_modeDisplacements;

    // Volumetric isosurfaces
    void uploadSurfaceMesh(const SurfaceMesh& mesh, QOpenGLVertexArrayObject& vao,
                           QOpenGLBuffer& vbo, int& vertexCount);
    QOpenGLVertexArrayObject m_isoPosVao;
    QOpenGLBuffer m_isoPosVbo{QOpenGLBuffer::VertexBuffer};
    int m_isoPosVertCount = 0;
    QOpenGLVertexArrayObject m_isoNegVao;
    QOpenGLBuffer m_isoNegVbo{QOpenGLBuffer::VertexBuffer};
    int m_isoNegVertCount = 0;
    QOpenGLVertexArrayObject m_isoMidVao;
    QOpenGLBuffer m_isoMidVbo{QOpenGLBuffer::VertexBuffer};
    int m_isoMidVertCount = 0;
    SurfaceMesh m_pendingPosMesh;
    SurfaceMesh m_pendingNegMesh;
    SurfaceMesh m_pendingMidMesh;
    bool m_isoDirty = false;
};

} // namespace rho::viz

#include "viz/MoleculeGLWidget.h"
#include "core/ElementData.h"
#include "core/MolecularProperties.h"

#include <QMouseEvent>
#include <QPainter>
#include <QQuaternion>
#include <QWheelEvent>
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <limits>

namespace rho::viz {

namespace {

const char* kVertexShader = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;

out vec3 vWorldPos;
out vec3 vNormal;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vWorldPos = worldPos.xyz;
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    gl_Position = uProj * uView * worldPos;
}
)GLSL";

const char* kFragmentShader = R"GLSL(
#version 330 core
in vec3 vWorldPos;
in vec3 vNormal;

uniform vec3 uColor;
uniform vec3 uCameraPos;
uniform float uAlpha;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 L1 = normalize(vec3(0.5, 0.8, 1.0));
    vec3 L2 = normalize(vec3(-0.7, -0.4, 0.4));

    float diff1 = max(dot(N, L1), 0.0);
    float diff2 = max(dot(N, L2), 0.0) * 0.35;

    vec3 H = normalize(L1 + V);
    float spec = pow(max(dot(N, H), 0.0), 48.0) * 0.35;

    vec3 ambient = 0.24 * uColor;
    vec3 lit = ambient + (diff1 + diff2) * uColor + vec3(spec);
    FragColor = vec4(clamp(lit, 0.0, 1.0), uAlpha);
}
)GLSL";

float atomRenderRadius(int atomicNumber, RenderStyle style) {
    const ElementInfo* el = ElementData::byAtomicNumber(atomicNumber);
    if (style == RenderStyle::SpaceFill) {
        return el ? static_cast<float>(el->vdwRadius) : 1.5f;
    }
    if (style == RenderStyle::Stick) {
        return 0.14f;
    }
    // BallAndStick: scaled covalent radius
    const float cov = el ? static_cast<float>(el->covalentRadius) : 0.7f;
    return std::clamp(cov * 0.42f, 0.22f, 0.65f);
}

QVector3D toQVec(const Vec3& v) {
    return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
}

} // namespace

MoleculeGLWidget::MoleculeGLWidget(QWidget* parent) : QOpenGLWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    connect(&m_animTimer, &QTimer::timeout, this, [this]() {
        m_animPhase += 0.22;
        update();
    });
}

MoleculeGLWidget::~MoleculeGLWidget() {
    if (!m_glReady) return;
    makeCurrent();
    m_sphereMesh.vao.destroy();
    m_sphereMesh.vbo.destroy();
    m_sphereMesh.ibo.destroy();
    m_cylinderMesh.vao.destroy();
    m_cylinderMesh.vbo.destroy();
    m_cylinderMesh.ibo.destroy();
    m_isoPosVao.destroy();
    m_isoPosVbo.destroy();
    m_isoNegVao.destroy();
    m_isoNegVbo.destroy();
    doneCurrent();
}

void MoleculeGLWidget::setMolecule(const Molecule* mol) {
    m_molecule = mol;
    m_selectedAtoms.clear();
    m_bondStartAtom = 0;
    resetCamera();
    update();
}

void MoleculeGLWidget::refreshMolecule() {
    // Prune any deleted atom IDs from selection
    if (m_molecule) {
        m_selectedAtoms.erase(
            std::remove_if(m_selectedAtoms.begin(), m_selectedAtoms.end(),
                           [this](AtomId id) { return m_molecule->findAtom(id) == nullptr; }),
            m_selectedAtoms.end());
    } else {
        m_selectedAtoms.clear();
    }
    update();
}

void MoleculeGLWidget::setRenderStyle(RenderStyle style) {
    m_style = style;
    update();
}

void MoleculeGLWidget::setEditorTool(EditorTool tool) {
    m_tool = tool;
    m_bondStartAtom = 0;
    update();
}

void MoleculeGLWidget::setDarkBackground(bool dark) {
    m_darkBg = dark;
    update();
}

void MoleculeGLWidget::setShowLabels(bool show) {
    m_showLabels = show;
    update();
}

void MoleculeGLWidget::clearSelection() {
    m_selectedAtoms.clear();
    m_bondStartAtom = 0;
    emit selectionChanged(m_selectedAtoms);
    update();
}

void MoleculeGLWidget::selectAtoms(const std::vector<AtomId>& ids) {
    m_selectedAtoms = ids;
    emit selectionChanged(m_selectedAtoms);
    update();
}

void MoleculeGLWidget::startModeAnimation(const std::vector<Vec3>& displacements, double amplitude) {
    m_modeDisplacements = displacements;
    m_animAmplitude = amplitude;
    m_animPhase = 0.0;
    if (!m_modeDisplacements.empty()) {
        m_animTimer.start(33);
    }
}

void MoleculeGLWidget::stopModeAnimation() {
    m_animTimer.stop();
    m_modeDisplacements.clear();
    update();
}

void MoleculeGLWidget::setIsosurfaces(const SurfaceMesh& posMesh, const SurfaceMesh& negMesh,
                                      const SurfaceMesh& midMesh) {
    m_pendingPosMesh = posMesh;
    m_pendingNegMesh = negMesh;
    m_pendingMidMesh = midMesh;
    m_isoDirty = true;
    update();
}

void MoleculeGLWidget::clearIsosurfaces() {
    m_pendingPosMesh.vertices.clear();
    m_pendingNegMesh.vertices.clear();
    m_pendingMidMesh.vertices.clear();
    m_isoDirty = true;
    update();
}

void MoleculeGLWidget::uploadSurfaceMesh(const SurfaceMesh& mesh, QOpenGLVertexArrayObject& vao,
                                         QOpenGLBuffer& vbo, int& vertexCount) {
    if (!vao.isCreated()) vao.create();
    if (!vbo.isCreated()) vbo.create();
    vertexCount = static_cast<int>(mesh.vertices.size() / 6);
    if (vertexCount == 0) return;

    vao.bind();
    vbo.bind();
    vbo.allocate(mesh.vertices.data(), static_cast<int>(mesh.vertices.size() * sizeof(float)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          reinterpret_cast<void*>(3 * sizeof(float)));
    vao.release();
}

void MoleculeGLWidget::resetCamera() {
    if (!m_molecule || m_molecule->atoms().empty()) {
        m_target = {0.0f, 0.0f, 0.0f};
        m_distance = 10.0f;
        m_yaw = 30.0f;
        m_pitch = 20.0f;
        update();
        return;
    }

    QVector3D minP(std::numeric_limits<float>::max(),
                   std::numeric_limits<float>::max(),
                   std::numeric_limits<float>::max());
    QVector3D maxP(-std::numeric_limits<float>::max(),
                   -std::numeric_limits<float>::max(),
                   -std::numeric_limits<float>::max());

    for (const auto& atom : m_molecule->atoms()) {
        const QVector3D p = toQVec(atom.position);
        minP.setX(std::min(minP.x(), p.x()));
        minP.setY(std::min(minP.y(), p.y()));
        minP.setZ(std::min(minP.z(), p.z()));
        maxP.setX(std::max(maxP.x(), p.x()));
        maxP.setY(std::max(maxP.y(), p.y()));
        maxP.setZ(std::max(maxP.z(), p.z()));
    }

    m_target = 0.5f * (minP + maxP);
    const float radius = std::max(1.5f, 0.5f * (maxP - minP).length() + 1.5f);
    m_distance = radius * 2.6f;
    m_yaw = 30.0f;
    m_pitch = 20.0f;
    update();
}

void MoleculeGLWidget::initializeGL() {
    if (!initializeOpenGLFunctions()) {
        emit statusMessage("OpenGL 3.3 Core functions unavailable");
        return;
    }

    if (!m_program.addShaderFromSourceCode(QOpenGLShader::Vertex, kVertexShader) ||
        !m_program.addShaderFromSourceCode(QOpenGLShader::Fragment, kFragmentShader) ||
        !m_program.link()) {
        emit statusMessage("Failed to compile OpenGL shaders: " + m_program.log());
        return;
    }

    buildSphereMesh(20, 28);
    buildCylinderMesh(20);
    m_glReady = true;
}

void MoleculeGLWidget::resizeGL(int w, int h) {
    if (!m_glReady) return;
    glViewport(0, 0, w, std::max(1, h));
}

void MoleculeGLWidget::buildSphereMesh(int stacks, int slices) {
    std::vector<float> verts;
    std::vector<unsigned int> indices;

    for (int i = 0; i <= stacks; ++i) {
        const float phi = static_cast<float>(M_PI) * static_cast<float>(i) / static_cast<float>(stacks);
        const float y = std::cos(phi);
        const float r = std::sin(phi);
        for (int j = 0; j <= slices; ++j) {
            const float theta = 2.0f * static_cast<float>(M_PI) * static_cast<float>(j) / static_cast<float>(slices);
            const float x = r * std::cos(theta);
            const float z = r * std::sin(theta);
            verts.push_back(x);
            verts.push_back(y);
            verts.push_back(z);
            verts.push_back(x);
            verts.push_back(y);
            verts.push_back(z);
        }
    }

    const int stride = slices + 1;
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            const unsigned int a = static_cast<unsigned int>(i * stride + j);
            const unsigned int b = static_cast<unsigned int>((i + 1) * stride + j);
            indices.push_back(a);
            indices.push_back(b);
            indices.push_back(a + 1);
            indices.push_back(a + 1);
            indices.push_back(b);
            indices.push_back(b + 1);
        }
    }

    m_sphereMesh.vao.create();
    m_sphereMesh.vao.bind();
    m_sphereMesh.vbo.create();
    m_sphereMesh.vbo.bind();
    m_sphereMesh.vbo.allocate(verts.data(), static_cast<int>(verts.size() * sizeof(float)));
    m_sphereMesh.ibo.create();
    m_sphereMesh.ibo.bind();
    m_sphereMesh.ibo.allocate(indices.data(), static_cast<int>(indices.size() * sizeof(unsigned int)));

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          reinterpret_cast<void*>(3 * sizeof(float)));

    m_sphereMesh.vao.release();
    m_sphereMesh.indexCount = static_cast<int>(indices.size());
    m_sphereMesh.initialized = true;
}

void MoleculeGLWidget::buildCylinderMesh(int slices) {
    std::vector<float> verts;
    std::vector<unsigned int> indices;

    // Unit cylinder along +Y from y=0 to y=1
    for (int i = 0; i <= 1; ++i) {
        const float y = static_cast<float>(i);
        for (int j = 0; j <= slices; ++j) {
            const float theta = 2.0f * static_cast<float>(M_PI) * static_cast<float>(j) / static_cast<float>(slices);
            const float x = std::cos(theta);
            const float z = std::sin(theta);
            verts.push_back(x);
            verts.push_back(y);
            verts.push_back(z);
            verts.push_back(x);
            verts.push_back(0.0f);
            verts.push_back(z);
        }
    }

    const int stride = slices + 1;
    for (int j = 0; j < slices; ++j) {
        const unsigned int a = static_cast<unsigned int>(j);
        const unsigned int b = static_cast<unsigned int>(stride + j);
        indices.push_back(a);
        indices.push_back(b);
        indices.push_back(a + 1);
        indices.push_back(a + 1);
        indices.push_back(b);
        indices.push_back(b + 1);
    }

    m_cylinderMesh.vao.create();
    m_cylinderMesh.vao.bind();
    m_cylinderMesh.vbo.create();
    m_cylinderMesh.vbo.bind();
    m_cylinderMesh.vbo.allocate(verts.data(), static_cast<int>(verts.size() * sizeof(float)));
    m_cylinderMesh.ibo.create();
    m_cylinderMesh.ibo.bind();
    m_cylinderMesh.ibo.allocate(indices.data(), static_cast<int>(indices.size() * sizeof(unsigned int)));

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          reinterpret_cast<void*>(3 * sizeof(float)));

    m_cylinderMesh.vao.release();
    m_cylinderMesh.indexCount = static_cast<int>(indices.size());
    m_cylinderMesh.initialized = true;
}

QMatrix4x4 MoleculeGLWidget::viewMatrix() const {
    const float yawRad = qDegreesToRadians(m_yaw);
    const float pitchRad = qDegreesToRadians(m_pitch);
    const QVector3D offset(
        m_distance * std::cos(pitchRad) * std::sin(yawRad),
        m_distance * std::sin(pitchRad),
        m_distance * std::cos(pitchRad) * std::cos(yawRad)
    );
    QMatrix4x4 view;
    view.lookAt(m_target + offset, m_target, QVector3D(0.0f, 1.0f, 0.0f));
    return view;
}

QMatrix4x4 MoleculeGLWidget::projectionMatrix() const {
    QMatrix4x4 proj;
    const float aspect = static_cast<float>(width()) / static_cast<float>(std::max(1, height()));
    proj.perspective(40.0f, aspect, 0.1f, 500.0f);
    return proj;
}

void MoleculeGLWidget::drawMesh(Mesh& mesh, const QMatrix4x4& model, const QVector3D& color, float alpha) {
    if (!mesh.initialized) return;
    m_program.setUniformValue("uModel", model);
    m_program.setUniformValue("uColor", color);
    m_program.setUniformValue("uAlpha", alpha);
    mesh.vao.bind();
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, nullptr);
    mesh.vao.release();
}

void MoleculeGLWidget::paintGL() {
    if (!m_glReady) return;

    if (m_darkBg) {
        glClearColor(0.11f, 0.13f, 0.16f, 1.0f);
    } else {
        glClearColor(0.94f, 0.95f, 0.97f, 1.0f);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const QMatrix4x4 view = viewMatrix();
    const QMatrix4x4 proj = projectionMatrix();
    const QVector3D camPos = view.inverted().column(3).toVector3D();

    if (m_molecule && !m_molecule->atoms().empty()) {
        m_program.bind();
        m_program.setUniformValue("uView", view);
        m_program.setUniformValue("uProj", proj);
        m_program.setUniformValue("uCameraPos", camPos);

        auto animatedPos = [&](size_t idx, const Vec3& basePos) -> QVector3D {
            if (m_animTimer.isActive() && idx < m_modeDisplacements.size()) {
                const double s = std::sin(m_animPhase) * m_animAmplitude;
                return toQVec(basePos + m_modeDisplacements[idx] * s);
            }
            return toQVec(basePos);
        };

        // Draw atoms
        for (size_t i = 0; i < m_molecule->atoms().size(); ++i) {
            const auto& atom = m_molecule->atoms()[i];
            const ElementInfo* el = ElementData::byAtomicNumber(atom.atomicNumber);
            const QColor c = el ? el->cpkColor : QColor(200, 100, 200);
            const QVector3D color(c.redF(), c.greenF(), c.blueF());
            const float radius = atomRenderRadius(atom.atomicNumber, m_style);
            const QVector3D pos = animatedPos(i, atom.position);

            QMatrix4x4 model;
            model.translate(pos);
            model.scale(radius);
            drawMesh(m_sphereMesh, model, color, 1.0f);

            const bool isSelected =
                std::find(m_selectedAtoms.begin(), m_selectedAtoms.end(), atom.id) != m_selectedAtoms.end();
            if (isSelected || atom.id == m_bondStartAtom) {
                QMatrix4x4 selModel;
                selModel.translate(pos);
                selModel.scale(radius * 1.24f);
                const QVector3D hlColor = (atom.id == m_bondStartAtom)
                                              ? QVector3D(0.2f, 0.9f, 0.4f)
                                              : QVector3D(1.0f, 0.78f, 0.15f);
                drawMesh(m_sphereMesh, selModel, hlColor, 0.42f);
            }
        }

        // Draw bonds (omitted in SpaceFill)
        if (m_style != RenderStyle::SpaceFill) {
            const float bondRad = (m_style == RenderStyle::Stick) ? 0.12f : 0.085f;
            const QVector3D bondColor(0.68f, 0.71f, 0.75f);

            for (const auto& bond : m_molecule->bonds()) {
                const int idxA = m_molecule->atomIndex(bond.atomA);
                const int idxB = m_molecule->atomIndex(bond.atomB);
                if (idxA < 0 || idxB < 0) continue;

                const QVector3D pA = animatedPos(static_cast<size_t>(idxA), m_molecule->atoms()[static_cast<size_t>(idxA)].position);
                const QVector3D pB = animatedPos(static_cast<size_t>(idxB), m_molecule->atoms()[static_cast<size_t>(idxB)].position);
                const QVector3D dir = pB - pA;
                const float len = dir.length();
                if (len < 1e-4f) continue;

                const QVector3D dirN = dir / len;
                const QQuaternion rot = QQuaternion::rotationTo(QVector3D(0.0f, 1.0f, 0.0f), dirN);

                // Perpendicular vector for multi-bond offsets
                QVector3D perp = QVector3D::crossProduct(dirN, QVector3D(0.0f, 0.0f, 1.0f));
                if (perp.lengthSquared() < 1e-4f) {
                    perp = QVector3D::crossProduct(dirN, QVector3D(1.0f, 0.0f, 0.0f));
                }
                perp.normalize();

                const int count = (bond.order == 2 || bond.order == 4) ? 2 : (bond.order == 3 ? 3 : 1);
                const float subRad = (count == 1) ? bondRad : bondRad * 0.62f;
                const float spacing = bondRad * 1.45f;

                for (int k = 0; k < count; ++k) {
                    const float offset = (count == 1)
                                             ? 0.0f
                                             : (static_cast<float>(k) - 0.5f * static_cast<float>(count - 1)) * spacing;
                    QMatrix4x4 model;
                    model.translate(pA + perp * offset);
                    model.rotate(rot);
                    model.scale(subRad, len, subRad);
                    drawMesh(m_cylinderMesh, model, bondColor, 1.0f);
                }
            }
        }

        if (m_isoDirty) {
            uploadSurfaceMesh(m_pendingPosMesh, m_isoPosVao, m_isoPosVbo, m_isoPosVertCount);
            uploadSurfaceMesh(m_pendingNegMesh, m_isoNegVao, m_isoNegVbo, m_isoNegVertCount);
            uploadSurfaceMesh(m_pendingMidMesh, m_isoMidVao, m_isoMidVbo, m_isoMidVertCount);
            m_isoDirty = false;
        }

        if (m_isoPosVertCount > 0 || m_isoNegVertCount > 0 || m_isoMidVertCount > 0) {
            QMatrix4x4 ident;
            m_program.setUniformValue("uModel", ident);
            m_program.setUniformValue("uAlpha", 0.55f);
            if (m_isoPosVertCount > 0) {
                m_program.setUniformValue("uColor", QVector3D(0.20f, 0.55f, 0.95f));
                m_isoPosVao.bind();
                glDrawArrays(GL_TRIANGLES, 0, m_isoPosVertCount);
                m_isoPosVao.release();
            }
            if (m_isoNegVertCount > 0) {
                m_program.setUniformValue("uColor", QVector3D(0.92f, 0.32f, 0.25f));
                m_isoNegVao.bind();
                glDrawArrays(GL_TRIANGLES, 0, m_isoNegVertCount);
                m_isoNegVao.release();
            }
            if (m_isoMidVertCount > 0) {
                m_program.setUniformValue("uColor", QVector3D(0.20f, 0.82f, 0.35f));
                m_isoMidVao.bind();
                glDrawArrays(GL_TRIANGLES, 0, m_isoMidVertCount);
                m_isoMidVao.release();
            }
        }

        m_program.release();
    }

    glDisable(GL_DEPTH_TEST);
    QPainter painter(this);
    drawOverlay(painter);
}

void MoleculeGLWidget::drawOverlay(QPainter& painter) {
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor textColor = m_darkBg ? QColor(225, 230, 238) : QColor(30, 35, 42);

    if (m_showLabels && m_molecule) {
        const QMatrix4x4 vp = projectionMatrix() * viewMatrix();
        painter.setPen(textColor);
        QFont f = painter.font();
        f.setPointSize(9);
        f.setBold(true);
        painter.setFont(f);

        int idx = 1;
        for (const auto& atom : m_molecule->atoms()) {
            const QVector4D clip = vp * QVector4D(toQVec(atom.position), 1.0f);
            if (clip.w() > 0.0f) {
                const QVector3D ndc = clip.toVector3DAffine();
                const float sx = (ndc.x() * 0.5f + 0.5f) * static_cast<float>(width());
                const float sy = (1.0f - (ndc.y() * 0.5f + 0.5f)) * static_cast<float>(height());
                const ElementInfo* el = ElementData::byAtomicNumber(atom.atomicNumber);
                const QString lbl = QString("%1%2").arg(el ? el->symbol : "X").arg(idx);
                painter.drawText(QPointF(sx + 8.0f, sy - 6.0f), lbl);
            }
            ++idx;
        }
    }

    const QString meas = currentMeasurementText();
    if (!meas.isEmpty()) {
        painter.setPen(m_darkBg ? QColor(255, 210, 90) : QColor(150, 75, 0));
        QFont f = painter.font();
        f.setPointSize(10);
        f.setBold(true);
        painter.setFont(f);
        painter.drawText(12, 24, meas);
    }

    if (m_boxSelecting && !m_selectionRect.isNull()) {
        painter.setPen(QPen(QColor(82, 168, 255), 1.5, Qt::DashLine));
        painter.setBrush(QColor(82, 168, 255, 45));
        painter.drawRect(m_selectionRect.normalized());
    }

    if (!m_molecule || m_molecule->atoms().empty()) {
        painter.setPen(m_darkBg ? QColor(140, 150, 165) : QColor(100, 110, 125));
        painter.drawText(rect(), Qt::AlignCenter,
                         "Empty workspace — import an XYZ file, load a sample, or use Add Atom");
    }
}

QString MoleculeGLWidget::currentMeasurementText() const {
    if (!m_molecule || m_selectedAtoms.size() < 2) return {};
    if (m_selectedAtoms.size() == 2) {
        if (auto d = MolecularProperties::distance(*m_molecule, m_selectedAtoms[0], m_selectedAtoms[1])) {
            return QString("Distance: %1 Å").arg(*d, 0, 'f', 4);
        }
    } else if (m_selectedAtoms.size() == 3) {
        if (auto a = MolecularProperties::angleDegrees(*m_molecule, m_selectedAtoms[0],
                                                       m_selectedAtoms[1], m_selectedAtoms[2])) {
            return QString("Angle: %1 °").arg(*a, 0, 'f', 2);
        }
    } else if (m_selectedAtoms.size() >= 4) {
        const size_t n = m_selectedAtoms.size();
        if (auto dih = MolecularProperties::dihedralDegrees(*m_molecule, m_selectedAtoms[n - 4],
                                                            m_selectedAtoms[n - 3],
                                                            m_selectedAtoms[n - 2],
                                                            m_selectedAtoms[n - 1])) {
            return QString("Dihedral: %1 °").arg(*dih, 0, 'f', 2);
        }
    }
    return {};
}

void MoleculeGLWidget::screenRay(const QPoint& pos, QVector3D& originOut, QVector3D& dirOut) const {
    const float x = (2.0f * static_cast<float>(pos.x())) / static_cast<float>(std::max(1, width())) - 1.0f;
    const float y = 1.0f - (2.0f * static_cast<float>(pos.y())) / static_cast<float>(std::max(1, height()));

    const QMatrix4x4 invVP = (projectionMatrix() * viewMatrix()).inverted();
    const QVector4D nearPt = invVP * QVector4D(x, y, -1.0f, 1.0f);
    const QVector4D farPt = invVP * QVector4D(x, y, 1.0f, 1.0f);
    originOut = nearPt.toVector3DAffine();
    dirOut = (farPt.toVector3DAffine() - originOut).normalized();
}

AtomId MoleculeGLWidget::pickAtom(const QPoint& pos) const {
    if (!m_molecule) return 0;
    QVector3D rayOrigin, rayDir;
    screenRay(pos, rayOrigin, rayDir);

    AtomId bestId = 0;
    float bestT = std::numeric_limits<float>::max();

    for (const auto& atom : m_molecule->atoms()) {
        const QVector3D center = toQVec(atom.position);
        const float r = atomRenderRadius(atom.atomicNumber, m_style) * 1.15f;
        const QVector3D oc = rayOrigin - center;
        const float b = QVector3D::dotProduct(oc, rayDir);
        const float c = QVector3D::dotProduct(oc, oc) - r * r;
        const float disc = b * b - c;
        if (disc >= 0.0f) {
            const float t = -b - std::sqrt(disc);
            if (t > 0.0f && t < bestT) {
                bestT = t;
                bestId = atom.id;
            }
        }
    }
    return bestId;
}

QVector3D MoleculeGLWidget::unprojectToTargetPlane(const QPoint& pos) const {
    QVector3D rayOrigin, rayDir;
    screenRay(pos, rayOrigin, rayDir);
    const QVector3D planeNormal = (viewMatrix().inverted().column(2).toVector3D()).normalized();
    const float denom = QVector3D::dotProduct(rayDir, planeNormal);
    if (std::abs(denom) < 1e-5f) return m_target;
    const float t = QVector3D::dotProduct(m_target - rayOrigin, planeNormal) / denom;
    return rayOrigin + rayDir * std::max(0.5f, t);
}

void MoleculeGLWidget::mousePressEvent(QMouseEvent* event) {
    m_pressPos = event->pos();
    m_lastMousePos = event->pos();

    if (event->button() == Qt::LeftButton &&
        (m_tool == EditorTool::SelectBox || (event->modifiers() & Qt::AltModifier))) {
        m_boxSelecting = true;
        m_selectionRect = QRect(m_pressPos, m_pressPos);
        update();
        return;
    }

    if (event->button() == Qt::MiddleButton ||
        (event->button() == Qt::LeftButton && m_tool == EditorTool::Navigate &&
         !(event->modifiers() & Qt::ShiftModifier))) {
        // Check if user clicked an atom in Navigate mode without dragging; we handle selection on release if not dragged,
        // or orbit if dragged.
        m_orbiting = true;
        return;
    }

    if (event->button() == Qt::RightButton ||
        (event->button() == Qt::LeftButton && (event->modifiers() & Qt::ShiftModifier) &&
         m_tool == EditorTool::Navigate)) {
        m_panning = true;
        return;
    }

    if (event->button() == Qt::LeftButton) {
        const AtomId hit = pickAtom(event->pos());
        if (m_tool == EditorTool::AddAtom) {
            if (hit != 0 && m_molecule) {
                if (const Atom* base = m_molecule->findAtom(hit)) {
                    const ElementInfo* elBase = ElementData::byAtomicNumber(base->atomicNumber);
                    const ElementInfo* elNew = ElementData::byAtomicNumber(m_activeElementZ);
                    const double bondLen = (elBase ? elBase->covalentRadius : 0.75) +
                                           (elNew ? elNew->covalentRadius : 0.75);
                    std::vector<QVector3D> nbrDirs;
                    for (const auto& b : m_molecule->bonds()) {
                        AtomId otherId = 0;
                        if (b.atomA == hit) otherId = b.atomB;
                        else if (b.atomB == hit) otherId = b.atomA;
                        if (otherId != 0) {
                            if (const Atom* nbr = m_molecule->findAtom(otherId)) {
                                QVector3D d = toQVec(nbr->position) - toQVec(base->position);
                                if (d.lengthSquared() > 1e-6f) {
                                    nbrDirs.push_back(d.normalized());
                                }
                            }
                        }
                    }
                    QVector3D placeDir = viewMatrix().row(0).toVector3D().normalized();
                    if (nbrDirs.size() == 1) {
                        const QVector3D n0 = nbrDirs[0];
                        QVector3D ref = viewMatrix().row(0).toVector3D().normalized();
                        if (std::abs(QVector3D::dotProduct(n0, ref)) > 0.9f) {
                            ref = viewMatrix().row(1).toVector3D().normalized();
                        }
                        QVector3D perp = (ref - n0 * QVector3D::dotProduct(n0, ref)).normalized();
                        placeDir = (-0.5f * n0 + 0.8660254f * perp).normalized();
                    } else if (nbrDirs.size() >= 2) {
                        QVector3D sum(0.0f, 0.0f, 0.0f);
                        for (const auto& nd : nbrDirs) sum += nd;
                        if (sum.lengthSquared() > 1e-4f) {
                            placeDir = (-sum).normalized();
                        } else {
                            QVector3D cross = QVector3D::crossProduct(nbrDirs[0], nbrDirs[1]);
                            if (cross.lengthSquared() > 1e-4f) {
                                placeDir = cross.normalized();
                            }
                        }
                    }
                    const Vec3 newPos = {
                        base->position.x + bondLen * placeDir.x(),
                        base->position.y + bondLen * placeDir.y(),
                        base->position.z + bondLen * placeDir.z()
                    };
                    emit atomAddRequested(m_activeElementZ, newPos, hit);
                }
            } else {
                const QVector3D p = unprojectToTargetPlane(event->pos());
                emit atomAddRequested(m_activeElementZ, {p.x(), p.y(), p.z()}, 0);
            }
        } else if (m_tool == EditorTool::DeleteAtom) {
            if (hit != 0) {
                emit atomDeleteRequested(hit);
            }
        } else if (m_tool == EditorTool::AddBond) {
            if (hit != 0) {
                if (m_bondStartAtom == 0) {
                    m_bondStartAtom = hit;
                    emit statusMessage("Select second atom to create or cycle bond");
                    update();
                } else if (m_bondStartAtom != hit) {
                    emit bondToggleRequested(m_bondStartAtom, hit);
                    m_bondStartAtom = 0;
                    update();
                } else {
                    m_bondStartAtom = 0;
                    update();
                }
            }
        } else if (m_tool == EditorTool::Measure) {
            if (hit != 0) {
                auto it = std::find(m_selectedAtoms.begin(), m_selectedAtoms.end(), hit);
                if (it == m_selectedAtoms.end()) {
                    if (m_selectedAtoms.size() >= 4) {
                        m_selectedAtoms.erase(m_selectedAtoms.begin());
                    }
                    m_selectedAtoms.push_back(hit);
                } else {
                    m_selectedAtoms.erase(it);
                }
                emit selectionChanged(m_selectedAtoms);
                const QString m = currentMeasurementText();
                if (!m.isEmpty()) emit statusMessage(m);
                update();
            } else {
                clearSelection();
            }
        }
    }
}

void MoleculeGLWidget::mouseMoveEvent(QMouseEvent* event) {
    const QPoint delta = event->pos() - m_lastMousePos;
    m_lastMousePos = event->pos();

    if (m_boxSelecting) {
        m_selectionRect = QRect(m_pressPos, event->pos());
        update();
        return;
    }

    if (m_orbiting) {
        m_yaw -= static_cast<float>(delta.x()) * 0.45f;
        m_pitch = std::clamp(m_pitch + static_cast<float>(delta.y()) * 0.45f, -89.0f, 89.0f);
        update();
    } else if (m_panning) {
        const QMatrix4x4 invView = viewMatrix().inverted();
        const QVector3D right = invView.column(0).toVector3D();
        const QVector3D up = invView.column(1).toVector3D();
        const float scale = m_distance * 0.0015f;
        m_target -= right * static_cast<float>(delta.x()) * scale;
        m_target += up * static_cast<float>(delta.y()) * scale;
        update();
    }
}

void MoleculeGLWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (m_boxSelecting && event->button() == Qt::LeftButton) {
        m_boxSelecting = false;
        const QRect normRect = m_selectionRect.normalized();
        m_selectionRect = QRect();
        const bool additive = (event->modifiers() & Qt::ControlModifier) ||
                              (event->modifiers() & Qt::ShiftModifier);
        if (!additive) m_selectedAtoms.clear();

        if (m_molecule) {
            if (normRect.width() < 4 && normRect.height() < 4) {
                const AtomId hit = pickAtom(event->pos());
                if (hit != 0) {
                    auto it = std::find(m_selectedAtoms.begin(), m_selectedAtoms.end(), hit);
                    if (it == m_selectedAtoms.end()) m_selectedAtoms.push_back(hit);
                    else if (additive) m_selectedAtoms.erase(it);
                }
            } else {
                const QMatrix4x4 vp = projectionMatrix() * viewMatrix();
                for (const auto& atom : m_molecule->atoms()) {
                    const QVector4D clip = vp * QVector4D(toQVec(atom.position), 1.0f);
                    if (clip.w() > 0.0f) {
                        const QVector3D ndc = clip.toVector3DAffine();
                        const int sx = static_cast<int>((ndc.x() * 0.5f + 0.5f) * width());
                        const int sy = static_cast<int>((1.0f - (ndc.y() * 0.5f + 0.5f)) * height());
                        if (normRect.contains(sx, sy)) {
                            if (std::find(m_selectedAtoms.begin(), m_selectedAtoms.end(), atom.id) ==
                                m_selectedAtoms.end()) {
                                m_selectedAtoms.push_back(atom.id);
                            }
                        }
                    }
                }
            }
        }
        emit selectionChanged(m_selectedAtoms);
        update();
        return;
    }

    if (event->button() == Qt::LeftButton && m_tool == EditorTool::Navigate && m_orbiting &&
        (event->pos() - m_pressPos).manhattanLength() < 4) {
        // Treat tiny movement as a selection click
        const AtomId hit = pickAtom(event->pos());
        if (hit != 0) {
            if (event->modifiers() & Qt::ControlModifier) {
                auto it = std::find(m_selectedAtoms.begin(), m_selectedAtoms.end(), hit);
                if (it == m_selectedAtoms.end()) m_selectedAtoms.push_back(hit);
                else m_selectedAtoms.erase(it);
            } else {
                m_selectedAtoms = {hit};
            }
            emit selectionChanged(m_selectedAtoms);
            update();
        }
    }
    m_orbiting = false;
    m_panning = false;
}

void MoleculeGLWidget::wheelEvent(QWheelEvent* event) {
    const float steps = static_cast<float>(event->angleDelta().y()) / 120.0f;
    m_distance = std::clamp(m_distance * std::pow(0.88f, steps), 1.5f, 150.0f);
    update();
}

} // namespace rho::viz

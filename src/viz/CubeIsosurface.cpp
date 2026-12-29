#include "viz/CubeIsosurface.h"
#include "core/Units.h"

#include <QRegularExpression>
#include <QStringList>
#include <cmath>

namespace rho::viz {

CubeGrid parseGaussianCube(const QString& cubeText) {
    CubeGrid grid;
    if (cubeText.trimmed().isEmpty()) return grid;

    static const QRegularExpression ws("\\s+");
    const QStringList lines = cubeText.split('\n');
    if (lines.size() < 7) return grid;

    auto parseLineNums = [&](int idx) -> QStringList {
        return lines[idx].trimmed().split(ws, Qt::SkipEmptyParts);
    };

    const QStringList l2 = parseLineNums(2);
    const QStringList l3 = parseLineNums(3);
    const QStringList l4 = parseLineNums(4);
    const QStringList l5 = parseLineNums(5);
    if (l2.size() < 4 || l3.size() < 4 || l4.size() < 4 || l5.size() < 4) return grid;

    const int nAtoms = std::abs(l2[0].toInt());
    const float b2a = static_cast<float>(Units::BOHR_TO_ANGSTROM);

    grid.originAngstrom = {l2[1].toFloat() * b2a, l2[2].toFloat() * b2a, l2[3].toFloat() * b2a};
    grid.nx = std::abs(l3[0].toInt());
    grid.stepX = {l3[1].toFloat() * b2a, l3[2].toFloat() * b2a, l3[3].toFloat() * b2a};
    grid.ny = std::abs(l4[0].toInt());
    grid.stepY = {l4[1].toFloat() * b2a, l4[2].toFloat() * b2a, l4[3].toFloat() * b2a};
    grid.nz = std::abs(l5[0].toInt());
    grid.stepZ = {l5[1].toFloat() * b2a, l5[2].toFloat() * b2a, l5[3].toFloat() * b2a};

    if (grid.nx < 2 || grid.ny < 2 || grid.nz < 2) return grid;
    const size_t total = static_cast<size_t>(grid.nx) * grid.ny * grid.nz;
    grid.values.reserve(total);

    int dataStart = 6 + nAtoms;
    for (int li = dataStart; li < lines.size() && grid.values.size() < total; ++li) {
        const QStringList toks = parseLineNums(li);
        for (const auto& t : toks) {
            bool ok = false;
            const float val = t.toFloat(&ok);
            if (ok) grid.values.push_back(val);
            if (grid.values.size() >= total) break;
        }
    }

    grid.valid = (grid.values.size() == total);
    return grid;
}

namespace {

void emitTri(std::vector<float>& out, const QVector3D& a, const QVector3D& b,
             const QVector3D& c, bool flipWinding) {
    const QVector3D p1 = a;
    const QVector3D p2 = flipWinding ? c : b;
    const QVector3D p3 = flipWinding ? b : c;
    QVector3D n = QVector3D::crossProduct(p2 - p1, p3 - p1);
    const float len = n.length();
    if (len < 1e-8f) return;
    n /= len;

    auto push = [&](const QVector3D& p) {
        out.push_back(p.x()); out.push_back(p.y()); out.push_back(p.z());
        out.push_back(n.x()); out.push_back(n.y()); out.push_back(n.z());
    };
    push(p1); push(p2); push(p3);
}

void marchTetrahedron(std::vector<float>& out,
                      const QVector3D p[4], const float v[4], float iso) {
    int inside[4], outside[4];
    int nIn = 0, nOut = 0;
    for (int i = 0; i < 4; ++i) {
        if (v[i] >= iso) inside[nIn++] = i;
        else outside[nOut++] = i;
    }
    if (nIn == 0 || nIn == 4) return;

    auto interp = [&](int i, int j) -> QVector3D {
        const float denom = v[j] - v[i];
        const float t = (std::abs(denom) < 1e-12f) ? 0.5f : (iso - v[i]) / denom;
        return p[i] + (p[j] - p[i]) * t;
    };

    if (nIn == 1) {
        const int a = inside[0];
        emitTri(out, interp(a, outside[0]), interp(a, outside[1]), interp(a, outside[2]), false);
    } else if (nIn == 3) {
        const int a = outside[0];
        emitTri(out, interp(a, inside[0]), interp(a, inside[1]), interp(a, inside[2]), true);
    } else if (nIn == 2) {
        const QVector3D q0 = interp(inside[0], outside[0]);
        const QVector3D q1 = interp(inside[0], outside[1]);
        const QVector3D q2 = interp(inside[1], outside[0]);
        const QVector3D q3 = interp(inside[1], outside[1]);
        emitTri(out, q0, q1, q3, false);
        emitTri(out, q0, q3, q2, false);
    }
}

} // namespace

SurfaceMesh extractIsosurface(const CubeGrid& grid, float isovalue) {
    SurfaceMesh mesh;
    if (!grid.valid) return mesh;

    const bool negative = (isovalue < 0.0f);
    const float target = negative ? -isovalue : isovalue;

    auto sample = [&](int ix, int iy, int iz) -> float {
        const float val = grid.at(ix, iy, iz);
        return negative ? -val : val;
    };

    // 6-tetrahedra decomposition of each voxel cube
    static constexpr int kTets[6][4] = {
        {0, 5, 1, 6}, {0, 1, 2, 6}, {0, 2, 3, 6},
        {0, 3, 7, 6}, {0, 7, 4, 6}, {0, 4, 5, 6}
    };
    static constexpr int kOff[8][3] = {
        {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0},
        {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1}
    };

    for (int ix = 0; ix < grid.nx - 1; ++ix) {
        for (int iy = 0; iy < grid.ny - 1; ++iy) {
            for (int iz = 0; iz < grid.nz - 1; ++iz) {
                QVector3D cp[8];
                float cv[8];
                bool hasAbove = false, hasBelow = false;
                for (int c = 0; c < 8; ++c) {
                    const int cx = ix + kOff[c][0];
                    const int cy = iy + kOff[c][1];
                    const int cz = iz + kOff[c][2];
                    cp[c] = grid.pos(cx, cy, cz);
                    cv[c] = sample(cx, cy, cz);
                    if (cv[c] >= target) hasAbove = true;
                    else hasBelow = true;
                }
                if (!hasAbove || !hasBelow) continue;

                for (int t = 0; t < 6; ++t) {
                    QVector3D tp[4];
                    float tv[4];
                    for (int k = 0; k < 4; ++k) {
                        tp[k] = cp[kTets[t][k]];
                        tv[k] = cv[kTets[t][k]];
                    }
                    marchTetrahedron(mesh.vertices, tp, tv, target);
                }
            }
        }
    }
    return mesh;
}

void extractNciIsosurfaces(const CubeGrid& rdgGrid, const CubeGrid& signGrid, float rdgIso,
                           SurfaceMesh& attractiveOut, SurfaceMesh& vdwOut, SurfaceMesh& repulsiveOut) {
    attractiveOut.vertices.clear();
    vdwOut.vertices.clear();
    repulsiveOut.vertices.clear();
    if (!rdgGrid.valid || !signGrid.valid) return;
    if (rdgGrid.nx != signGrid.nx || rdgGrid.ny != signGrid.ny || rdgGrid.nz != signGrid.nz) return;

    static constexpr int kTets[6][4] = {
        {0, 5, 1, 6}, {0, 1, 2, 6}, {0, 2, 3, 6},
        {0, 3, 7, 6}, {0, 7, 4, 6}, {0, 4, 5, 6}
    };
    static constexpr int kOff[8][3] = {
        {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0},
        {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1}
    };

    for (int ix = 0; ix < rdgGrid.nx - 1; ++ix) {
        for (int iy = 0; iy < rdgGrid.ny - 1; ++iy) {
            for (int iz = 0; iz < rdgGrid.nz - 1; ++iz) {
                QVector3D cp[8];
                float cv[8];
                bool hasAbove = false, hasBelow = false;
                for (int c = 0; c < 8; ++c) {
                    const int cx = ix + kOff[c][0];
                    const int cy = iy + kOff[c][1];
                    const int cz = iz + kOff[c][2];
                    cp[c] = rdgGrid.pos(cx, cy, cz);
                    cv[c] = rdgGrid.at(cx, cy, cz);
                    if (cv[c] >= rdgIso) hasAbove = true;
                    else hasBelow = true;
                }
                if (!hasAbove || !hasBelow) continue;

                const float s = signGrid.at(ix, iy, iz);
                if (std::abs(s) > 0.1f) continue;
                SurfaceMesh* targetMesh = &vdwOut;
                if (s < -0.01f) targetMesh = &attractiveOut;
                else if (s > 0.01f) targetMesh = &repulsiveOut;

                for (int t = 0; t < 6; ++t) {
                    QVector3D tp[4];
                    float tv[4];
                    for (int k = 0; k < 4; ++k) {
                        tp[k] = cp[kTets[t][k]];
                        tv[k] = cv[kTets[t][k]];
                    }
                    marchTetrahedron(targetMesh->vertices, tp, tv, rdgIso);
                }
            }
        }
    }
}

} // namespace rho::viz

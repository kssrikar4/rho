#pragma once

#include <QString>
#include <QVector3D>
#include <vector>

namespace rho::viz {

struct CubeGrid {
    bool valid = false;
    int nx = 0, ny = 0, nz = 0;
    QVector3D originAngstrom;
    QVector3D stepX, stepY, stepZ; // Angstrom
    std::vector<float> values;     // size nx * ny * nz

    float at(int ix, int iy, int iz) const {
        return values[static_cast<size_t>((ix * ny + iy) * nz + iz)];
    }
    QVector3D pos(int ix, int iy, int iz) const {
        return originAngstrom + stepX * float(ix) + stepY * float(iy) + stepZ * float(iz);
    }
};

struct SurfaceMesh {
    std::vector<float> vertices; // interleaved pos(3) + normal(3)
    bool empty() const { return vertices.empty(); }
};

CubeGrid parseGaussianCube(const QString& cubeText);
SurfaceMesh extractIsosurface(const CubeGrid& grid, float isovalue);
void extractNciIsosurfaces(const CubeGrid& rdgGrid, const CubeGrid& signGrid, float rdgIso,
                           SurfaceMesh& attractiveOut, SurfaceMesh& vdwOut, SurfaceMesh& repulsiveOut);

} // namespace rho::viz

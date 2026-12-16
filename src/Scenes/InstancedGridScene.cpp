#include "InstancedGridScene.h"
#include "ShaderHandler.h"
#include <algorithm>

namespace {
    // ---- Layout knobs ------------------------------------------------------
    const u32 GRID_SIZE = 20;                 // GRID_SIZE^3 instances
    const float SPACING = 3.f;                // distance between cell centers
    const float FILL = 0.8f;                  // fraction of a cell the mesh fills (<1 leaves gaps)
    const Vec3 GRID_CENTER(0.f, 0.f, -40.f);  // camera starts at (0,0,3) looking down -Z

    // ---- Swap the mesh here ------------------------------------------------
    // Any mesh works: the scene auto-fits it to a grid cell below.
    //   return Mesh::cube();
    //   return Mesh::fromOBJ("../src/res/objects/teapot.obj", true);
    shared<Mesh> makeGridMesh() {
        //return Mesh::fromOBJ("../src/res/objects/bunny.obj", true);
        return Mesh::fromOBJ("../src/res/objects/teapot.obj", true);
        //return Mesh::cube();
    }

    // Axis-aligned bounds of a mesh's vertices.
    struct Bounds { Vec3 min, max; };

    Bounds meshBounds(const Mesh& mesh) {
        Bounds b{ Vec3(0.f), Vec3(0.f) };
        bool first = true;
        for (const VertexAttribute& v : mesh.vertices) {
            if (first) {
                b.min = b.max = Vec3(v.x, v.y, v.z);
                first = false;
                continue;
            }
            b.min = Vec3(std::min(b.min.x, v.x), std::min(b.min.y, v.y), std::min(b.min.z, v.z));
            b.max = Vec3(std::max(b.max.x, v.x), std::max(b.max.y, v.y), std::max(b.max.z, v.z));
        }
        return b;
    }

    Drawable floorPlane = Drawable::Plane();
    shared<InstancedDrawable> grid;
}

Scene instancedGridScene() {
    shared<Mesh> mesh = makeGridMesh();

    // Fit: uniform scale so the mesh's largest dimension fills FILL of a cell,
    // then an offset that moves the mesh's bounding-box center to the origin.
    Bounds b = meshBounds(*mesh);
    Vec3 size = b.max - b.min;
    float largest = std::max(size.x, std::max(size.y, size.z));
    float scale = (largest > 0.f) ? (SPACING * FILL) / largest : 1.f;
    Vec3 center = (b.min + b.max) * 0.5f;
    Vec3 centerOffset = center * -scale;   // no rotation, so a plain position offset recenters it

    shared<PBRMaterial> mat = std::make_shared<PBRMaterial>(nullptr, nullptr, nullptr,
            Color(0.85f, 0.8f, 1.f, 1.f), 0.3f, 0.5f);

    grid = std::make_shared<InstancedDrawable>(mesh, mat, GRID_SIZE * GRID_SIZE * GRID_SIZE);

    float half = (GRID_SIZE - 1) * 0.5f;
    size_t i = 0;
    for (u32 x = 0; x < GRID_SIZE; x++) {
        for (u32 y = 0; y < GRID_SIZE; y++) {
            for (u32 z = 0; z < GRID_SIZE; z++) {
                Vec3 cell((x - half) * SPACING, (y - half) * SPACING, (z - half) * SPACING);

                // Written once; operator[] marks the drawable dirty, the first
                // draw uploads, and nothing touches it afterwards.
                Transform& t = (*grid)[i++];
                t.pos = GRID_CENTER + cell + centerOffset;
                t.scale = Vec3(scale);
            }
        }
    }

    // Floor just below the cube so the shadows have something to land on.
    float extent = GRID_SIZE * SPACING;
    floorPlane.rotateX(radians(90));
    floorPlane.setPos(Vec3(0.f, GRID_CENTER.y - extent * 0.5f - SPACING, GRID_CENTER.z));
    floorPlane.setScale(Vec3(extent * 4.f));
    floorPlane.setMaterial(std::make_shared<PBRMaterial>(nullptr, nullptr, nullptr,
            Color(0.6f), 0.f, 0.9f));

    return Scene({ &floorPlane, grid.get() });
}

void setUpInstancedGridLighting(ShaderHandler& handler) {
    handler.dLight.setColor(Color(1.f, 0.95f, 0.85f, 1.f));
    handler.dLight.setDir(Vec3(-0.4f, -1.f, -0.5f));

    PointLight l(GRID_CENTER + Vec3(0.f, GRID_SIZE * SPACING * 0.5f + 6.f, 8.f), PointLightProperties());
    l.setColor(Color(1.f, 0.9f, 0.7f, 1.f));
    l.setIntensity(150.);
    l.properties.attenuation = Vec3(1.0, 0.045, 0.0075);
    handler.addPointLight(l);
}

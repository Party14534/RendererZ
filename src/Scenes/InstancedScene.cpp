#include "InstancedScene.h"
#include "ShaderHandler.h"
#include <cmath>
#include <cstdlib>

namespace {
    // The bunny is ~5k triangles (a cube is 12), and the shadow pass draws
    // everything twice, so keep the counts modest. Raise them to stress-test.
    const u32 SWARM_COUNT = 2000;
    const u32 RING_COUNT = 300;

    const Vec3 SWARM_CENTER(0.f, 2.f, -35.f);
    const float SWARM_RADIUS = 28.f;
    const float RING_RADIUS = 12.f;
    const float FLOOR_Y = -10.f;

    // Per-instance animation state. Lives next to (not inside) the
    // InstancedDrawable: the drawable only owns Transforms.
    struct Orbiter {
        float radius, angle, height, orbitSpeed;
        Vec3 spin;      // radians/second around each axis
        Vec3 tumble0;   // starting rotation
    };

    float randRange(float lo, float hi) {
        return lo + (float)rand() / (float)RAND_MAX * (hi - lo);
    }

    Drawable floorPlane = Drawable::Plane();

    shared<InstancedDrawable> swarm;
    shared<InstancedDrawable> ring;
    std::vector<Orbiter> swarmState;
    std::vector<Orbiter> ringState;

    std::vector<Orbiter> makeOrbiters(u32 count, float minR, float maxR,
            float heightSpread, float minSpeed, float maxSpeed)
    {
        std::vector<Orbiter> out;
        out.reserve(count);
        for (u32 i = 0; i < count; i++) {
            Orbiter o;
            o.radius = randRange(minR, maxR);
            o.angle = randRange(0.f, 6.283f);
            o.height = randRange(-heightSpread, heightSpread);
            o.orbitSpeed = randRange(minSpeed, maxSpeed);
            o.spin = Vec3(randRange(-1.f, 1.f), randRange(-1.f, 1.f), randRange(-1.f, 1.f));
            o.tumble0 = Vec3(randRange(0.f, 6.283f), randRange(0.f, 6.283f), randRange(0.f, 6.283f));
            out.push_back(o);
        }
        return out;
    }

    void animate(InstancedDrawable& d, const std::vector<Orbiter>& state, double t) {
        for (size_t i = 0; i < d.size(); i++) {
            const Orbiter& o = state[i];
            float a = o.angle + (float)t * o.orbitSpeed;

            // operator[] marks the whole drawable dirty, so the buffer is
            // re-uploaded once at the next draw no matter how many we touch.
            Transform& tr = d[i];
            tr.pos = SWARM_CENTER + Vec3(cos(a) * o.radius, o.height, sin(a) * o.radius);
            tr.rotation = o.tumble0 + o.spin * (float)t;
        }
    }

    void initScales(InstancedDrawable& d, float lo, float hi) {
        for (size_t i = 0; i < d.size(); i++) {
            d[i].scale = Vec3(randRange(lo, hi));
        }
    }
}

Scene instancedTestScene() {
    srand(1234); // deterministic layout between runs

    // Floor: a normal single Drawable, so both draw paths are on screen at once.
    floorPlane.rotateX(radians(90));
    floorPlane.setPos(Vec3(0, FLOOR_Y, SWARM_CENTER.z));
    floorPlane.setScale(Vec3(200.f));
    floorPlane.setMaterial(std::make_shared<PBRMaterial>(nullptr, nullptr, nullptr,
            Color(0.6f), 0.f, 0.9f));

    // One bunny mesh shared by both instanced drawables.
    shared<Mesh> bunny = Mesh::fromOBJ("../src/res/objects/bunny.obj", true);

    shared<PBRMaterial> rockMat = std::make_shared<PBRMaterial>(nullptr, nullptr, nullptr,
            Color(0.9f, 0.55f, 0.3f, 1.f), 0.1f, 0.8f);
    shared<PBRMaterial> metalMat = std::make_shared<PBRMaterial>(nullptr, nullptr, nullptr,
            Color(0.4f, 0.6f, 1.f, 1.f), 0.9f, 0.25f);

    swarm = std::make_shared<InstancedDrawable>(bunny, rockMat, SWARM_COUNT);
    ring = std::make_shared<InstancedDrawable>(bunny, metalMat, RING_COUNT);

    // The bunny is ~0.15 units tall at scale 1, hence the large scales.
    initScales(*swarm, 8.f, 25.f);
    initScales(*ring, 12.f, 18.f);

    swarmState = makeOrbiters(SWARM_COUNT, RING_RADIUS + 4.f, SWARM_RADIUS, 6.f, 0.02f, 0.15f);
    ringState = makeOrbiters(RING_COUNT, RING_RADIUS - 1.f, RING_RADIUS + 1.f, 0.5f, 0.3f, 0.3f);

    // Place everything at its t = 0 pose so the first frame is already valid.
    animate(*swarm, swarmState, 0.0);
    animate(*ring, ringState, 0.0);

    return Scene({ &floorPlane, swarm.get(), ring.get() });
}

void setUpInstancedLighting(ShaderHandler& handler) {
    handler.dLight.setColor(Color(1.f, 0.95f, 0.85f, 1.f));
    handler.dLight.setDir(Vec3(-0.4f, -1.f, -0.5f));

    PointLight l(SWARM_CENTER + Vec3(0, 6, 0), PointLightProperties());
    l.setColor(Color(1.f, 0.9f, 0.7f, 1.f));
    l.setIntensity(150.);
    l.properties.attenuation = Vec3(1.0, 0.045, 0.0075);
    handler.addPointLight(l);
}

void updateInstancedScene(double t, ShaderHandler&) {
    animate(*swarm, swarmState, t);
    animate(*ring, ringState, t);
}

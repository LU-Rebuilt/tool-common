// The camera every 3D view shares: up is up and nothing is mirrored. Absolute, not a round
// trip: +Y must be higher in the picture, and from the front (no turn, no tilt) +X is to the
// right and +Z comes towards the viewer, as in the game (right-handed, Y up). Picking has to
// agree with what is drawn. The part that draws is left out where there is no OpenGL.

#include "gl_helpers.h"
#include "gl_viewport_widget.h"
#include "orbit_camera.h"
#include "ray_pick.h"

#include <QApplication>
#include <QImage>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <cmath>
#include <cstdio>

using namespace gl_viewport;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("%s:%d: failed: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

static float dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// A small square facing every way, around a point
static RenderMesh spot(float x, float y, float z) {
    RenderMesh m;
    const float s = 0.4f;
    for (int i = 0; i < 8; ++i)
        for (float v : {x + (i & 1 ? s : -s), y + (i & 2 ? s : -s), z + (i & 4 ? s : -s)}) m.vertices.push_back(v);
    m.indices = {0,2,1,1,2,3, 4,5,6,5,7,6, 0,1,4,1,5,4, 2,6,3,3,6,7, 0,4,2,2,4,6, 1,3,5,3,7,5};
    return m;
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    OrbitCamera front;
    front.yaw = front.pitch = 0;
    front.distance = 20;
    float at[3], ahead[3], right[3], up[3];
    front.getPosition(at);
    front.getBasis(ahead, right, up);
    CHECK(at[2] > 19 && std::fabs(at[0]) < 1e-3f && std::fabs(at[1]) < 1e-3f);
    CHECK(right[0] > 0.999f && up[1] > 0.999f && ahead[2] < -0.999f);

    for (float yaw : {0.0f, 30.0f, 120.0f, 250.0f})
        for (float pitch : {-60.0f, 0.0f, 25.0f, 89.0f}) {
            OrbitCamera c;
            c.yaw = yaw;
            c.pitch = pitch;
            c.getBasis(ahead, right, up);
            CHECK(up[1] > 0 && std::fabs(right[1]) < 1e-5f);
            const float across[3] = {ahead[1] * up[2] - ahead[2] * up[1], ahead[2] * up[0] - ahead[0] * up[2], ahead[0] * up[1] - ahead[1] * up[0]};
            CHECK(dot(across, right) > 0.999f);  // mirrored it would be -1
            c.getPosition(at);
            CHECK(pitch == 0 || (at[1] > 0) == (pitch > 0));  // a positive tilt looks from above
        }

    // From above: X to the right, Z down. This is how flat maps of a zone are drawn, too.
    OrbitCamera above;
    above.yaw = 0;
    above.pitch = 89;
    above.getBasis(ahead, right, up);
    CHECK(ahead[1] < -0.99f && right[0] > 0.99f && up[2] < -0.99f);

    // What is clicked: 200 x 200 pixels, the pointer right of the middle and above it
    const std::vector<RenderMesh> spots = {spot(5, 0, 0), spot(-5, 0, 0), spot(0, 5, 0), spot(0, -5, 0)};
    const int off = static_cast<int>(5 / (20 * std::tan(22.5 * 3.14159265 / 180)) * 100);
    CHECK(pickMesh(100 + off, 100, 200, 200, front, spots) == 0);
    CHECK(pickMesh(100 - off, 100, 200, 200, front, spots) == 1);
    CHECK(pickMesh(100, 100 - off, 200, 200, front, spots) == 2);
    CHECK(pickMesh(100, 100 + off, 200, 200, front, spots) == 3);

    // And what is drawn
    QSurfaceFormat format;
    format.setVersion(2, 1);
    format.setProfile(QSurfaceFormat::CompatibilityProfile);
    QOpenGLContext context;
    context.setFormat(format);
    QOffscreenSurface surface;
    surface.setFormat(format);
    surface.create();
    if (context.create() && context.makeCurrent(&surface)) {
        QOpenGLFramebufferObject target(200, 200, QOpenGLFramebufferObject::Depth);
        target.bind();
        auto drawn = [&](const OrbitCamera& camera, const RenderMesh& m) {
            glViewport(0, 0, 200, 200);
            glClearColor(0, 0, 0, 1);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
            glSetPerspective(viewAngle(1), 1, 1, 1000);
            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();
            camera.applyGLTransform();
            glColor3f(1, 1, 1);
            glBegin(GL_TRIANGLES);
            for (uint32_t i : m.indices) glVertex3fv(&m.vertices[i * 3]);
            glEnd();
            const QImage image = target.toImage();
            double x = 0, y = 0, n = 0;
            for (int py = 0; py < image.height(); ++py)
                for (int px = 0; px < image.width(); ++px)
                    if (qGray(image.pixel(px, py)) > 128) { x += px; y += py; ++n; }
            return n > 0 ? QPointF(x / n, y / n) : QPointF(-1, -1);
        };
        for (size_t i = 0; i < spots.size(); ++i) {
            const QPointF p = drawn(front, spots[i]);
            CHECK(pickMesh(static_cast<int>(std::lround(p.x())), static_cast<int>(std::lround(p.y())), 200, 200, front, spots) == static_cast<int>(i));
        }
        CHECK(drawn(front, spots[0]).x() > 120 && drawn(front, spots[2]).y() < 80);
        CHECK(drawn(above, spots[0]).x() > 120 && drawn(above, spot(0, 0, 5)).y() > 120);
    } else {
        std::puts("no OpenGL here: only the numbers were checked");
    }
    return failures != 0;
}

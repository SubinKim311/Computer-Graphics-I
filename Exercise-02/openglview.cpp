// ========================================================================= //
// Authors: Daniel Rutz, Daniel Ströter, Roman Getto, Matthias Bein          //
//                                                                           //
// GRIS - Graphisch Interaktive Systeme                                      //
// Technische Universität Darmstadt                                          //
// Fraunhoferstrasse 5                                                       //
// D-64283 Darmstadt, Germany                                                //
//                                                                           //
// Content: Widget for showing OpenGL scene                                  //
// ========================================================================= //

#include <cmath>

#include <QtDebug>
#include <QMatrix4x4>
#include <QOpenGLVersionFunctionsFactory>

#include "shader.h"
#include "openglview.h"

namespace {
// material ids of the studio shader (Shader/Studio.frag)
enum Material { ROOM = 0, LAMP = 1, DECK = 2, RIM = 3, CAR_PAINT = 4 };

constexpr float TURNTABLE_RADIUS = 4.5f;
constexpr float TURNTABLE_HEIGHT = 0.39f;
constexpr int TURNTABLE_SEGMENTS = 128;
constexpr float TURNTABLE_SPEED = 10.f; // degrees per second
constexpr float KEY_LIGHT_SPEED = 2.0f; // radians per second
}

OpenGLView::OpenGLView(QWidget* parent) : QOpenGLWidget(parent) {
    setDefaults();

    connect(&fpsCounterTimer, &QTimer::timeout, this, &OpenGLView::refreshFpsCounter);
    fpsCounterTimer.setInterval(1000);
    fpsCounterTimer.setSingleShot(false);
    fpsCounterTimer.start();
    fpsElapsedTimer.start();
}

void OpenGLView::setGridSize(int gridSize)
{
    this->gridSize = gridSize;
    emit triangleCountChanged(getTriangleCount());
}

void OpenGLView::initializeGL()
{
    //load OpenGL functions
    f = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_2_1>(QOpenGLContext::currentContext());
    const GLubyte* versionString = f->glGetString(GL_VERSION);
    qDebug("The current OpenGL version is: %s\n", versionString);

    // set OpenGL ptrs for the TriangleMeshes
    sphereMesh.setGLFunctionPtr(f);
    teddyMesh.setGLFunctionPtr(f);

    //Load ballon mesh
    char const *filename = "../Modelle/Sketched-Teddy-org.obj";
    teddyMesh.loadOBJ(filename);

    //Load the sphere of the light
    sphereMesh.loadOBJ("../Modelle/sphere.obj");

    // black screen
    f->glClearColor(0.f,0.f,0.f,1.f);
    // enable depth buffer
    f->glEnable(GL_DEPTH_TEST);
    // set shading model
    f->glShadeModel(GL_SMOOTH);
    // set lighting and material
    GLfloat global_ambient[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    GLfloat ambientLight[]   = { 0.1f, 0.1f, 0.1f, 1.0f };
    GLfloat diffuseLight[]   = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat specularLight[]  = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat shininess = 128.0f;
    f->glLightModelfv(GL_LIGHT_MODEL_AMBIENT, global_ambient);
    f->glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
    f->glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
    f->glLightfv(GL_LIGHT0, GL_SPECULAR, specularLight);
    f->glEnable(GL_LIGHT0);
    // enable use of glColor instead of glMaterial for ambient and diffuse property
    f->glEnable(GL_COLOR_MATERIAL);
    f->glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    // white shiny specular highlights
    GLfloat specularLightMaterial[] =  { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat shininessMaterial = 128.0f;
    f->glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininessMaterial);
    f->glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specularLightMaterial);
    f->glEnable(GL_NORMALIZE);

    // showroom scene (task 5)
    carMesh.setGLFunctionPtr(f);
    cubeMesh.setGLFunctionPtr(f);
    carMesh.loadOBJ("../Modelle/83ford-gt90.obj");
    cubeMesh.loadOBJ("../Modelle/cube.obj");
    studioProgram = readShaders(f, "../Shader/Studio.vert", "../Shader/Studio.frag");
    animationTimer.start();

    emit triangleCountChanged(getTriangleCount());
}

void OpenGLView::resizeGL(int w, int h)
{
    //Calculate new projection matrix
    QMatrix4x4 projectionMatrix;
    const float aspectRatio = static_cast<float>(w) / static_cast<float>(h);
    projectionMatrix.perspective(65.f, aspectRatio, 0.1f, 100.f);

    //Resize viewport
    f->glViewport(0, 0, w, h);

    //Set projection matrix
    f->glMatrixMode(GL_PROJECTION);
    f->glLoadIdentity();
    f->glMultMatrixf(projectionMatrix.constData());
    f->glMatrixMode(GL_MODELVIEW);
    f->glLoadIdentity();
    
    update();
}

void OpenGLView::paintGL()
{
    if (currentScene == Scene::SHOWROOM) {
        drawShowroom();
        ++frameCounter;
        update();
        return;
    }

    // clear and set camera
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // f->glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Set to black or any color you want for the
    // background
    f->glLoadIdentity();

    // translate to centerPos
    f->glTranslatef(centerPos.x(), centerPos.y(), centerPos.z());

    // disable lighting for coordinate system and light sphere
    f->glDisable(GL_LIGHTING);

    // rotate scene, then render cs
    f->glRotatef(angleX,0.0f,1.0f,0.0f);
    f->glRotatef(angleY,1.0f,0.0f,0.0f);
    drawCS();

    // set the current render-method / shader
    f->glUseProgram(currentProgram);


    if (lightMoves) {
        moveLight();
    }

    // draw sphere for light still without lighting
    drawLight();
    
    // scale scene to fixed box size
    float scale = 5.0f / std::max(1, gridSize);
    f->glScalef(scale, scale, scale);

    // draw objects
    f->glEnable(GL_LIGHTING);
    f->glColor3f(1.f,0.1f,0.1f);

    f->glFinish();
    drawTimer.start();

    for (int i = -gridSize; i <= gridSize; ++i) {
        for (int j = -gridSize; j <= gridSize; ++j) {
            if (i != 0 || j != 0) {
                float r = (float) i / (2.0f * gridSize) + 0.5f;
                float g = (float) j / (2.0f * gridSize) + 0.5f;
                float b = 1.0f - 0.5f * r - 0.5f * g;
                f->glColor3f(r, g, b);
            } else f->glColor3f(1, 1, 1);
            f->glPushMatrix();
            f->glTranslatef(4.0f * i, 0.0f, 4.0f * j);
            // Task 3: Performance study (Sketched-Teddy, 91,262 triangles per mesh, Release build,
            // VSync off). Draw time = time for the grid loop, measured with QElapsedTimer between
            // two glFinish() calls, averaged over one second.
            //
            //                gridSize 2 (25 meshes, 2.3M tris)   gridSize 3 (49 meshes, 4.5M tris)
            // Immediate      26 FPS   37.1 ms                     13 FPS   73.0 ms
            // Vertex array   80 FPS   11.4 ms                     46 FPS   20.9 ms
            // VBO           730 FPS    0.7 ms                    570 FPS    1.0 ms
            //
            // Immediate mode is the slowest because every single corner of every triangle is sent
            // to the graphics card with its own function call. Vertex arrays hand over the whole
            // mesh at once, which saves most of these calls. But the mesh data is still copied to
            // the graphics card again in every frame. VBOs copy the mesh data to the graphics card
            // only once, when the model is loaded. After that, drawing only tells the graphics card
            // to use the data it already has. That is why VBOs are by far the fastest, and why
            // their time hardly grows with more teddies.
            // Note on the measurement procedure:
            // The glFinish() calls are necessary because OpenGL works asynchronously: without them,
            // the FPS counter showed about 2700 FPS in VBO mode with gridSize=2, although the GPU
            // had not finished drawing. On the other hand, the glFinish() calls slow down the whole
            // program, because the CPU has to wait for the GPU in every frame. This isn't really a
            // problem for our comparison, because this is the case for all three modes.
            switch (currentRenderMode) {
                case RenderMode::ARRAY:
                    teddyMesh.drawArray();
                    break;
                case RenderMode::VBO:
                    teddyMesh.drawVBO();
                    break;
                default:
                    teddyMesh.drawImmediate();
                    break;
            }
            f->glPopMatrix();
        }
    }

    f->glFinish();
    drawTimeSumNs += drawTimer.nsecsElapsed();

    ++frameCounter;
    update();

    //f->glDisable(GL_NORMALIZE);
}

void OpenGLView::drawCS()
{
    f->glBegin(GL_LINES);
    // red X
    f->glColor3f(1.f, 0.f, 0.f);
    f->glVertex3f(0.f, 0.f, 0.f);
    f->glVertex3f(5.f, 0.f, 0.f);
    // green Y
    f->glColor3f(0.f, 1.f, 0.f);
    f->glVertex3f(0.f, 0.f, 0.f);
    f->glVertex3f(0.f, 5.f, 0.f);
    // blue Z
    f->glColor3f(0.f, 0.f, 1.f);
    f->glVertex3f(0.f, 0.f, 0.f);
    f->glVertex3f(0.f, 0.f, 5.f);
    f->glEnd();
}

void OpenGLView::drawLight()
{
    // set light position in within current coordinate system
    GLfloat lp[] = { lightPos.x(), lightPos.y(), lightPos.z(), 1.0f };
    f->glLightfv(GL_LIGHT0, GL_POSITION, lp);

    // draw yellow sphere for light source
    f->glPushMatrix();
    f->glTranslatef(lp[0], lp[1], lp[2]);
    f->glScalef(0.3f, 0.3f, 0.3f);
    f->glColor3f(1,1,0);
    sphereMesh.drawImmediate();
    f->glPopMatrix();
}

void OpenGLView::moveLight()
{
    lightPos.rotY(lightMotionSpeed * (deltaTimer.restart() / 1000.f));
}

unsigned int OpenGLView::getTriangleCount() const
{
    if (currentScene == Scene::SHOWROOM) {
        // car + 7 boxes (floor, wall, 5 light strips) + turntable (fan and side strip)
        return carMesh.getTriangles().size() + 7 * cubeMesh.getTriangles().size()
                + 3 * TURNTABLE_SEGMENTS;
    }
    // The draw loop runs from -gridSize to +gridSize, i.e. 2 * gridSize + 1 objects per axis. The
    // framework used gridSize * gridSize, which is wrong.
    const unsigned int side = 2 * gridSize + 1;
    return side * side * teddyMesh.getTriangles().size() + sphereMesh.getTriangles().size();
}

void OpenGLView::setDefaults()
{
    if (currentScene == Scene::SHOWROOM) {
        showroomCamera = ShowroomCamera();
        return;
    }

    // scene Information
    centerPos = Vec3f(1.0f, -2.0f, -5.0f);
    angleX = 0.0f;
    angleY = 0.0f;
    // light information
    lightPos = Vec3f(-10.0f, 0.0f, 0.0f);
    lightMotionSpeed = 80.0f;
}

void OpenGLView::refreshFpsCounter()
{
    // the QTimer does not fire exactly every 1000 ms, so divide by the real elapsed time
    const qint64 elapsedMs = fpsElapsedTimer.restart();
    if (elapsedMs > 0) {
        emit fpsCountChanged(qRound(frameCounter * 1000.0 / elapsedMs));
    }
    if (frameCounter > 0) {
        emit drawTimeChanged(drawTimeSumNs / 1e6 / frameCounter);
        drawTimeSumNs = 0;
    }
    frameCounter = 0;
}

void OpenGLView::triggerLightMovement(bool shouldMove)
{
    lightMoves = shouldMove;
    if (lightMoves) {
        if (deltaTimer.isValid()) {
            deltaTimer.restart();
        } else {
            deltaTimer.start();
        }
    }
}

void OpenGLView::cameraMoves(float deltaX, float deltaY, float deltaZ)
{
    if (currentScene == Scene::SHOWROOM) {
        showroomCamera.panX += deltaX * 0.025f;
        showroomCamera.panY += deltaY * 0.025f;
        showroomCamera.zoom = std::clamp(showroomCamera.zoom + deltaZ * 0.025f, -18.f, 5.f);
        return;
    }

    centerPos[0] += deltaX;
    centerPos[1] += deltaY;
    centerPos[2] += deltaZ;

    update();
}

void OpenGLView::cameraRotates(float deltaX, float deltaY)
{
    if (currentScene == Scene::SHOWROOM) {
        showroomCamera.yaw += deltaX * 0.35f;
        showroomCamera.pitch = std::clamp(showroomCamera.pitch + deltaY * 0.3f, 2.f, 65.f);
        return;
    }

    angleX = std::fmod(angleX + deltaX, 360.f);
    angleY += deltaY;
}

void OpenGLView::changeShader(unsigned int index) {
    makeCurrent();
    currentProgram = 0;
    switch (index) {
        case 0:
            f->glUseProgram(0);
            f->glShadeModel(GL_SMOOTH);
            break;
        case 1:
            f->glUseProgram(0);
            f->glShadeModel(GL_FLAT);
            break;
        default:
            currentProgram = programIDs.at(index - 2);
            try {
                f->glUseProgram(currentProgram);
            } catch (std::out_of_range& ex) {
                qFatal("Tried to access shader index that has not been loaded! %s", ex.what());
            }
    }
    doneCurrent();
}

void OpenGLView::changeRenderMode(unsigned int index) {
    switch (index) {
        default:
            qCritical("Tried to set rendermode to unknown index! Assuming immediate mode...");
            // [[fallthrough]];
        case 0:
            currentRenderMode = RenderMode::IMMEDIATE;
            break;
        case 1:
            currentRenderMode = RenderMode::ARRAY;
            break;
        case 2:
            currentRenderMode = RenderMode::VBO;
            break;
    }
}

void OpenGLView::compileShader(const QString& vertexShaderPath, const QString& fragmentShaderPath) {
    // called from a button, i.e. outside paintGL, so the GL context must be made current
    makeCurrent();
    GLuint programHandle = readShaders(f, vertexShaderPath, fragmentShaderPath);
    doneCurrent();
    if (programHandle) {
        programIDs.push_back(programHandle);
        emit shaderCompiled(programIDs.size() - 1);
    }
}

void OpenGLView::setScene(int index)
{
    currentScene = static_cast<Scene>(index);
    // avoid a jump of the animation after the showroom was hidden for a while
    lastShowroomFrameMs = animationTimer.elapsed();
    emit triangleCountChanged(getTriangleCount());
}

void OpenGLView::drawMesh(TriangleMesh &mesh)
{
    switch (currentRenderMode) {
    case RenderMode::ARRAY:
        mesh.drawArray();
        break;
    case RenderMode::VBO:
        mesh.drawVBO();
        break;
    default:
        mesh.drawImmediate();
        break;
    }
}

void OpenGLView::setMaterial(int material)
{
    f->glUniform1i(f->glGetUniformLocation(studioProgram, "material"), material);
}

void OpenGLView::drawShowroom()
{
    // advance the animation by the time since the last frame, so it can be paused
    const qint64 nowMs = animationTimer.elapsed();
    const float dt = (nowMs - lastShowroomFrameMs) / 1000.f;
    lastShowroomFrameMs = nowMs;
    const float time = nowMs / 1000.f;
    if (!turntablePaused) {
        turntableAngle = std::fmod(turntableAngle + TURNTABLE_SPEED * dt, 360.f);
    }
    if (lightMoves) {
        keyLightAngle += KEY_LIGHT_SPEED * dt; // "Licht bewegen" checkbox
    }

    // keep the light and clear colour changes local to this scene
    f->glPushAttrib(GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT);
    f->glClearColor(0.055f, 0.062f, 0.075f, 1.f);
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // showroom camera: pan, zoom and tilt with the mouse. On narrow windows it
    // moves back so that the whole turntable stays visible.
    const float aspect = float(width()) / std::max(height(), 1);
    f->glLoadIdentity();
    f->glTranslatef(showroomCamera.panX, showroomCamera.panY - 0.8f,
                    showroomCamera.zoom - 9.6f / std::min(1.f, aspect));
    f->glRotatef(showroomCamera.pitch, 1.f, 0.f, 0.f);

    f->glUseProgram(studioProgram);
    f->glUniform1f(f->glGetUniformLocation(studioProgram, "time"), time);

    setupShowroomLights();
    drawRoom();

    // scene graph: room -> turntable -> car. The car sits on the turntable
    // and inherits its rotation. Dragging the mouse adds showroomCamera.yaw.
    f->glPushMatrix();
    f->glRotatef(turntableAngle + showroomCamera.yaw, 0.f, 1.f, 0.f);
    drawTurntable();
    drawCar();
    f->glPopMatrix();

    f->glUseProgram(0);
    f->glPopAttrib();
}

void OpenGLView::setupShowroomLights()
{
    // The current modelview matrix only contains the camera, so these positions
    // are room coordinates. glLightfv transforms them to eye coordinates.
    const float angle = keyLightAngle;

    struct Light
    {
        GLenum id;
        GLfloat position[4];
        GLfloat color[4];
    };
    const Light lights[] = {
        // key light, circles around the car
        { GL_LIGHT0,
          { 5.f * std::sin(angle), 6.f, 5.f * std::cos(angle), 1.f },
          { 1.3f, 1.25f, 1.18f, 1.f } },
        // cool fill light from the right
        { GL_LIGHT1, { 5.f, 3.f, 1.f, 1.f }, { 0.3f, 0.5f, 1.8f, 1.f } },
        // warm back light
        { GL_LIGHT2, { 0.f, 4.f, -5.f, 1.f }, { 1.8f, 0.8f, 0.2f, 1.f } },
    };
    for (const Light &light : lights) {
        f->glLightfv(light.id, GL_POSITION, light.position);
        f->glLightfv(light.id, GL_DIFFUSE, light.color);
    }
}

void OpenGLView::drawBox(const Vec3f &center, const Vec3f &halfSize, int material)
{
    // cube.obj spans -1..1, so scaling by halfSize gives the wanted size
    setMaterial(material);
    f->glPushMatrix();
    f->glTranslatef(center.x(), center.y(), center.z());
    f->glScalef(halfSize.x(), halfSize.y(), halfSize.z());
    drawMesh(cubeMesh);
    f->glPopMatrix();
}

void OpenGLView::drawRoom()
{
    drawBox({ 0.f, -0.49f, 0.f }, { 40.f, 0.1f, 40.f }, ROOM); // floor
    drawBox({ 0.f, 3.f, -7.f }, { 40.f, 9.f, 0.1f }, ROOM); // back wall
    // two light strips on each side of the back wall and one across the top
    for (float side : { -1.f, 1.f }) {
        drawBox({ side * 5.6f, 2.4f, -6.8f }, { 0.055f, 2.8f, 0.04f }, LAMP);
        drawBox({ side * 6.4f, 2.4f, -6.8f }, { 0.018f, 2.8f, 0.04f }, LAMP);
    }
    drawBox({ 0.f, 5.15f, -6.8f }, { 5.6f, 0.05f, 0.04f }, LAMP);
}

void OpenGLView::drawTurntable()
{
    constexpr float twoPi = 6.2831853f;

    // top: a disc made of a triangle fan around the centre
    setMaterial(DECK);
    f->glBegin(GL_TRIANGLE_FAN);
    f->glNormal3f(0.f, 1.f, 0.f);
    f->glVertex3f(0.f, 0.f, 0.f);
    for (int i = 0; i <= TURNTABLE_SEGMENTS; ++i) {
        const float a = i * twoPi / TURNTABLE_SEGMENTS;
        f->glVertex3f(TURNTABLE_RADIUS * std::cos(a), 0.f, -TURNTABLE_RADIUS * std::sin(a));
    }
    f->glEnd();

    // side: a ring of quads with normals pointing outwards
    setMaterial(RIM);
    f->glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= TURNTABLE_SEGMENTS; ++i) {
        const float a = i * twoPi / TURNTABLE_SEGMENTS;
        const float x = std::cos(a), z = std::sin(a);
        f->glNormal3f(x, 0.f, z);
        f->glVertex3f(TURNTABLE_RADIUS * x, 0.f, TURNTABLE_RADIUS * z);
        f->glVertex3f(TURNTABLE_RADIUS * x, -TURNTABLE_HEIGHT, TURNTABLE_RADIUS * z);
    }
    f->glEnd();
}

void OpenGLView::drawCar()
{
    setMaterial(CAR_PAINT);
    f->glPushMatrix();
    // the model uses z as up axis, OpenGL uses y
    f->glRotatef(-90.f, 1.f, 0.f, 0.f);
    // move the bounding box centre to x = y = 0 and the wheels (lowest point) to z = 0
    f->glTranslatef(0.883f, 0.915f, 0.527f);
    // The car can use a shader chosen in the shader drop-down (e.g. the toon shader).
    // With a fixed-function entry selected, currentProgram is 0 and the studio shader stays.
    if (currentProgram != 0) {
        f->glUseProgram(currentProgram);
    }
    drawMesh(carMesh);
    f->glUseProgram(studioProgram);
    f->glPopMatrix();
}

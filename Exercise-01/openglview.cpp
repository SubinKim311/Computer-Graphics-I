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

#include "openglview.h"

OpenGLView::OpenGLView(QWidget *parent) : QOpenGLWidget(parent)
{
    setDefaults();

    // Load Meshes
    balloonMesh.loadLSA("../Modelle/ballon.lsa");
    dragonMesh.loadOBJ("../Modelle/chinese-fireball-dragon.obj");
    castleMesh.loadOBJ("../Modelle/hrusov-castle.obj");

    // Load the sphere of the light
    sphereMesh.loadOBJ("../Modelle/sphere.obj");

    connect(&fpsCounterTimer, &QTimer::timeout, this, &OpenGLView::refreshFpsCounter);
    fpsCounterTimer.setInterval(1000);
    fpsCounterTimer.setSingleShot(false);
    fpsCounterTimer.start();
}

void OpenGLView::initializeGL()
{
    // load OpenGL functions
    f = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_2_1>(QOpenGLContext::currentContext());
    const GLubyte *versionString = f->glGetString(GL_VERSION);
    qDebug("The current OpenGL version is: %s\n", versionString);

    // black screen
    f->glClearColor(0.f, 0.f, 0.f, 1.f);
    // enable depth buffer
    f->glEnable(GL_DEPTH_TEST);
    // set shading model
    f->glShadeModel(GL_SMOOTH);
    // set lighting and material
    GLfloat global_ambient[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    GLfloat ambientLight[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    GLfloat diffuseLight[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat specularLight[] = { 1.0f, 1.0f, 1.0f, 1.0f };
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
    GLfloat specularLightMaterial[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat shininessMaterial = 128.0f;
    f->glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininessMaterial);
    f->glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specularLightMaterial);

    // Recalc normals for resized meshes
    f->glEnable(GL_NORMALIZE);
}

void OpenGLView::resizeGL(int w, int h)
{
    // Calculate new projection matrix
    QMatrix4x4 projectionMatrix;
    const float aspectRatio = static_cast<float>(w) / static_cast<float>(h);
    projectionMatrix.perspective(65.f, aspectRatio, 0.1f, 1000.f);

    // Resize viewport
    f->glViewport(0, 0, w, h);

    // Set projection matrix
    f->glMatrixMode(GL_PROJECTION);
    f->glLoadIdentity();
    f->glMultMatrixf(projectionMatrix.constData());
    f->glMatrixMode(GL_MODELVIEW);
    f->glLoadIdentity();

    update();
}

void OpenGLView::paintGL()
{
    // clear and set camera
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    f->glLoadIdentity();

    // translate to centerPos
    f->glTranslatef(centerPos.x(), centerPos.y(), centerPos.z());

    // disable lighting for coordinate system and light sphere
    f->glDisable(GL_LIGHTING);

    // rotate scene, then render cs
    f->glRotatef(angleX, 0.0f, 1.0f, 0.0f);
    f->glRotatef(angleY, 1.0f, 0.0f, 0.0f);
    drawCS();

    if (lightMoves) {
        moveLight();
    }

    // draw sphere for light still without lighting
    drawLight();

    // draw object
    f->glEnable(GL_LIGHTING);

    const float offsetX = (gridCols - 1) * SPACING_X / 2.f;
    const float offsetZ = (gridRows - 1) * SPACING_Z / 2.f;
    for (int i = 0; i < sceneCount; i++) {
        int row = i / gridCols; // No floor function needed because of integer division
        int col = i % gridCols;

        f->glPushMatrix();
        f->glTranslatef(col * SPACING_X - offsetX, 0.f, -row * SPACING_Z + offsetZ);
        drawScene();
        f->glPopMatrix();
    }

    ++frameCounter;
    update();

    // Emit the triangle count to be shown in the UI.
    emit triangleCountChanged(getTriangleCount());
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
    f->glColor3f(1, 1, 0);
    sphereMesh.draw(f);
    f->glPopMatrix();
}

void OpenGLView::drawScene()
{
    // Balloon
    f->glColor3f(0.1f, 0.5f, 0.9f);
    f->glPushMatrix();
    f->glTranslatef(4.0f, 7.0f, -3.0f);
    f->glScalef(0.5f, 0.5f, 0.5f);
    balloonMesh.draw(f);
    f->glPopMatrix();

    // Dragon
    f->glColor3f(0.8f, 0.4f, 0.f);
    f->glPushMatrix();
    f->glTranslatef(-3.0f, 6.0f, -3.0f);
    f->glRotatef(60.f, 0.f, 1.f, 0.f);
    f->glScalef(0.3f, 0.3f, 0.3f);
    dragonMesh.draw(f);
    f->glPopMatrix();

    // Castle
    f->glColor3f(0.2f, 0.4f, 0.2f);
    f->glPushMatrix();
    f->glTranslatef(0.f, 0.f, -2.f);
    castleMesh.draw(f);
    f->glPopMatrix();
}

void OpenGLView::moveLight()
{
    lightPos.rotY(lightMotionSpeed * (deltaTimer.restart() / 1000.f));
}

unsigned int OpenGLView::getTriangleCount() const
{
    // SOLVED: 5. Needs to be updated for multiple rendered meshes.
    size_t sceneTriangles = balloonMesh.getTriangles().size() + dragonMesh.getTriangles().size()
            + castleMesh.getTriangles().size();
    return sphereMesh.getTriangles().size() + sceneCount * sceneTriangles;
}

void OpenGLView::setDefaults()
{
    fitCameraToScenes(); // also sets the light position
    // light information
    lightMotionSpeed = 80.0f;
}

void OpenGLView::refreshFpsCounter()
{
    emit fpsCountChanged(frameCounter);
    frameCounter = 0;
}

void OpenGLView::recalcNormals(bool weightByAngle)
{
    balloonMesh.calculateNormals(weightByAngle);
    dragonMesh.calculateNormals(weightByAngle);
    castleMesh.calculateNormals(weightByAngle);
    update();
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

void OpenGLView::updateSceneCount(int count)
{
    sceneCount = count;
    gridCols = static_cast<int>(std::ceil(std::sqrt(sceneCount)));
    gridRows = (sceneCount + gridCols - 1) / gridCols; // Rounded up integer division
    fitCameraToScenes();
}

void OpenGLView::fitCameraToScenes()
{
    // Half extent of the whole grid; +7 / +8 = half size of one scene
    const float halfWidth = (gridCols - 1) * SPACING_X / 2.f + 7.f;
    const float halfDepth = (gridRows - 1) * SPACING_Z / 2.f + 8.f;
    const float radius = std::sqrt(halfWidth * halfWidth + halfDepth * halfDepth);

    // Distance at which a sphere of this radius fits into the 65° fov
    const float distance = radius / std::sin(32.5f * M_PI / 180.f);

    centerPos = Vec3f(0.f, -4.f, -distance); // -4 because scene center is around 4 units high
    angleX = 0.f;
    angleY = 20.f; // Look slightly from above

    // Update light position
    lightPos = Vec3f(-(radius + 5.f), 0.f, 0.f);
}

void OpenGLView::cameraMoves(float deltaX, float deltaY, float deltaZ)
{
    centerPos[0] += deltaX;
    centerPos[1] += deltaY;
    centerPos[2] += deltaZ;

    update();
}

void OpenGLView::cameraRotates(float deltaX, float deltaY)
{
    angleX = std::fmod(angleX + deltaX, 360.f);
    angleY += deltaY;
}

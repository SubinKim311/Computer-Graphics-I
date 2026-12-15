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
    triMesh.setGLFunctionPtr(f);

    //Load ballon mesh
    char const* filename = "../Modelle/ballon.obj";
    triMesh.loadOBJ(filename);

    //Load the sphere of the light
    sphereMesh.loadOBJ("../Modelle/sphere.obj");

    // Update triangle count after loading meshes
    emit triangleCountChanged(getTriangleCount());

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
    if (showroom) {
        drawShowroom();
        ++frameCounter;
        update();
        return;
    }
    // clear and set camera
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
//    f->glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Set to black or any color you want for the background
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
            switch (currentRenderMode) {
                case RenderMode::ARRAY:
                    triMesh.drawArray();
                    break;
                case RenderMode::VBO:
                    triMesh.drawVBO();
                    break;
                default:
                    triMesh.drawImmediate();
                    break;
            }
            f->glPopMatrix();
        }
    }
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
    // Task 3

    // Calculate the actual number of objects
    const unsigned int side = 2 * gridSize + 1;
    const unsigned int objectCount = side * side;

    // Calculate the total number of triangles
    return static_cast<unsigned int>(
        objectCount * triMesh.getTriangles().size()
        + sphereMesh.getTriangles().size()
    );
}

void OpenGLView::setDefaults()
{
    if (showroom) {
        panX = panY = zoom = yaw = 0;
        pitch = 14;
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
    // Measure the actual elapsed time in milliseconds
    const qint64 elapsed = fpsElapsedTimer.restart();

    if (elapsed > 0) {
        // Calculate frames per second
        const double fps = frameCounter * 1000.0 / elapsed;

        // Update the FPS display
        emit fpsCountChanged(static_cast<int>(fps + 0.5));
    }

    // Reset the frame counter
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
    if (showroom) {
        panX += deltaX * .025f;
        panY += deltaY * .025f;
        zoom = std::min(5.f, std::max(-18.f, zoom + deltaZ * .025f));
        return;
    }
    centerPos[0] += deltaX;
    centerPos[1] += deltaY;
    centerPos[2] += deltaZ;

    update();
}

void OpenGLView::cameraRotates(float deltaX, float deltaY)
{
    if (showroom) {
        yaw += deltaX * .35f;
        pitch = std::max(2.f, std::min(65.f, pitch + deltaY * .3f));
        return;
    }
    angleX = std::fmod(angleX + deltaX, 360.f);
    angleY += deltaY;
}

void OpenGLView::changeShader(unsigned int index) {
    if (showroom) { carShader = index; return; }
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
    makeCurrent();
    GLuint programHandle = readShaders(f, vertexShaderPath, fragmentShaderPath);
    doneCurrent();
    if (programHandle) {
        programIDs.push_back(programHandle);
        emit shaderCompiled(static_cast<unsigned>(programIDs.size() - 1));
    }
}


void OpenGLView::setShowroom(bool on)
{
    showroom = on; studioCountShown = false;
    studioClock.start();
    previousFrame = 0;
    if (!on && lightMoves) deltaTimer.restart();
    if (!on) emit triangleCountChanged(getTriangleCount());
    update();
}

void OpenGLView::drawShowroom()
{
    if (!studioProgram) {
        studioProgram = readShaders(f, "../Shader/Studio.vert", "../Shader/Studio.frag");
        if (!studioProgram) { showroom = false; return; }
        car.setGLFunctionPtr(f);
        cube.setGLFunctionPtr(f);
        car.loadOBJ("../Modelle/83ford-gt90.obj");
        cube.loadOBJ("../Modelle/cube.obj");
    }
    if (!studioCountShown) {
        emit triangleCountChanged(static_cast<unsigned>(car.getTriangles().size()+7*cube.getTriangles().size()+3*128));
        studioCountShown = true;
    }
    const qint64 now = studioClock.elapsed();
    const float dt = (now - previousFrame) * .001f;
    previousFrame = now;
    if (!rotationPaused) turn = std::fmod(turn + 10.f*dt, 360.f);
    if (lightMoves) lampAngle += dt;
    const float t = now * .001f;
    f->glPushAttrib(GL_ALL_ATTRIB_BITS);
    f->glClearColor(.055f,.062f,.075f,1);
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    f->glUseProgram(studioProgram);
    f->glUniform1f(f->glGetUniformLocation(studioProgram,"time"),t);
    f->glMatrixMode(GL_MODELVIEW);
    f->glPushMatrix();
    f->glLoadIdentity();
    const float aspect = float(width())/std::max(height(),1);
    f->glTranslatef(panX,panY-.8f,zoom-9.6f/std::min(1.f,aspect));
    f->glRotatef(pitch,1,0,0);
    auto lamp = [&](int id,float x,float y,float z,float r,float g,float b) {
        GLfloat pos[] = {x,y,z,1}, color[] = {r,g,b,1};
        f->glLightfv(GL_LIGHT0+id,GL_POSITION,pos);
        f->glLightfv(GL_LIGHT0+id,GL_DIFFUSE,color);
    };
    const float s = std::sin(lampAngle), c = std::cos(lampAngle);
    lamp(0,-4*c+3*s,6,3*c+4*s,1.3f,1.25f,1.18f);
    lamp(1,5,3,1,.62f,.78f,1.1f);
    lamp(2,0,4,-5,1.4f,1.11f,.86f);

    // Material IDs: room, lamps, deck, metal edge, paint.
    const GLint material = f->glGetUniformLocation(studioProgram,"material");
    auto drawMesh = [&](TriangleMesh& mesh) {
        switch (currentRenderMode) {
            case RenderMode::ARRAY: mesh.drawArray(); break;
            case RenderMode::VBO: mesh.drawVBO(); break;
            default: mesh.drawImmediate(); break;
        }
    };
    auto box = [&](float x,float y,float z,float a,float b,float c,int id) {
        f->glUniform1i(material,id);
        f->glPushMatrix();
        f->glTranslatef(x,y,z);
        f->glScalef(a,b,c);
        drawMesh(cube);
        f->glPopMatrix();
    };
    box(0,-.49f,0,40,.1f,40,0);
    box(0,3,-7,40,9,.1f,0);
    for(int side : {-1,1}) {
        box(side*5.6f,2.4f,-6.8f,.055f,2.8f,.04f,1);
        box(side*6.4f,2.4f,-6.8f,.018f,2.8f,.04f,1);
    }
    box(0,5.15f,-6.8f,5.6f,.05f,.04f,1);

    // The car inherits the rotation of the turntable.
    f->glPushMatrix();
    f->glRotatef(turn+yaw,0,1,0);
    constexpr int segments = 128;
    f->glUniform1i(material,2);
    f->glBegin(GL_TRIANGLE_FAN);
    f->glNormal3f(0,1,0);
    f->glVertex3f(0,0,0);
    for(int i=0;i<=segments;++i) {
        float a = i*6.2831853f/segments;
        f->glVertex3f(4.5f*std::cos(a),0,-4.5f*std::sin(a));
    }
    f->glEnd();
    f->glUniform1i(material,3);
    f->glBegin(GL_QUAD_STRIP);
    for(int i=0;i<=segments;++i) {
        float a = i*6.2831853f/segments;
        float x=std::cos(a),z=std::sin(a);
        f->glNormal3f(x,0,z);
        f->glVertex3f(4.5f*x,0,4.5f*z);
        f->glVertex3f(4.5f*x,-.39f,4.5f*z);
    }
    f->glEnd();
    f->glUniform1i(material,4);
    f->glRotatef(-90,1,0,0);
    f->glTranslatef(.883411f,.91516f,.526727f);
    // Keep the room in Studio shading while comparing shaders on the car.
    f->glColor3f(.85f,.14f,.075f);
    if (carShader == 1) {
        if (!toonProgram)
            toonProgram = readShaders(f, "../Shader/ToonShader.vert", "../Shader/ToonShader.frag");
        if (toonProgram) f->glUseProgram(toonProgram);
    } else if (carShader == 2 || carShader == 3) {
        f->glUseProgram(0);
        f->glEnable(GL_LIGHTING);
        f->glEnable(GL_LIGHT0);
        f->glEnable(GL_LIGHT1);
        f->glEnable(GL_LIGHT2);
        f->glShadeModel(carShader == 2 ? GL_SMOOTH : GL_FLAT);
    } else if (carShader >= 4 && carShader-4 < programIDs.size()) {
        f->glUseProgram(programIDs[carShader-4]);
    }
    drawMesh(car);
    f->glPopMatrix();
    f->glPopMatrix();
    f->glPopAttrib();
    f->glUseProgram(currentProgram);
}



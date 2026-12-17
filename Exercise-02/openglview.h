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

#ifndef OPENGLVIEW_H
#define OPENGLVIEW_H

#include <QByteArray>
#include <QTimer>
#include <QString>
#include <QElapsedTimer>
#include <QOpenGLFunctions_2_1>
#include <QObject>
#include <QOpenGLWidget>

#include "trianglemesh.h"
#include "vec3.h"

class OpenGLView : public QOpenGLWidget
{
    Q_OBJECT
public:
    OpenGLView(QWidget* parent = nullptr);

public slots:
    void setGridSize(int gridSize);
    void setDefaults();
    void refreshFpsCounter();
    void triggerLightMovement(bool shouldMove = true);
    void cameraMoves(float deltaX, float deltaY, float deltaZ);
    void cameraRotates(float deltaX, float deltaY);
    void changeShader(unsigned int index);
    void changeRenderMode(unsigned int index);
    void compileShader(const QString& vertexShaderPath, const QString& fragmentShaderPath);
    void setScene(int index);
    void setTurntablePaused(bool paused) { turntablePaused = paused; }

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

signals:
    void fpsCountChanged(int newFps);
    void triangleCountChanged(unsigned int newTriangles);
    void drawTimeChanged(double ms);
    void shaderCompiled(unsigned int index);

private:
    //current render mode
    enum class RenderMode {
        IMMEDIATE = 0,
        ARRAY = 1,
        VBO = 2,
    } currentRenderMode;
    GLuint currentProgram = 0;

    QOpenGLFunctions_2_1* f;

    // scene Information
    Vec3f centerPos;
    float angleX, angleY;

    //light information
    Vec3f lightPos;
    float lightMotionSpeed;

    //rendered objects
    TriangleMesh teddyMesh;
    TriangleMesh sphereMesh;

    //count of objects to render
    int gridSize;

    //FPS counter, needed for FPS calculation
    unsigned int frameCounter = 0;

    //timer for counting FPS
    QTimer fpsCounterTimer;
    QElapsedTimer fpsElapsedTimer;

    //timer for counting delta time of a frame, needed for light movement
    QElapsedTimer deltaTimer;
    bool lightMoves = false;

    QElapsedTimer drawTimer;
    qint64 drawTimeSumNs = 0;

    //shaders
    std::vector<GLuint> programIDs;

    // showroom scene (task 5)
    enum class Scene { PERFORMANCE = 0, SHOWROOM = 1 } currentScene = Scene::PERFORMANCE;
    TriangleMesh carMesh;
    TriangleMesh cubeMesh;
    GLuint studioProgram = 0;
    QElapsedTimer animationTimer;

    struct ShowroomCamera
    {
        float panX = 0.f, panY = 0.f, zoom = 0.f;
        float yaw = 0.f; // extra turntable rotation from the mouse, degrees
        float pitch = 14.f; // camera tilt, degrees
    } showroomCamera;
    bool turntablePaused = false;
    float turntableAngle = 120.f; // degrees
    float keyLightAngle = 0.f; // radians
    qint64 lastShowroomFrameMs = 0;

    void drawMesh(TriangleMesh &mesh);
    void setMaterial(int material);
    void drawShowroom();
    void setupShowroomLights();
    void drawBox(const Vec3f &center, const Vec3f &halfSize, int material);
    void drawRoom();
    void drawTurntable();
    void drawCar();

    void drawCS();
    void drawLight();
    void moveLight();
    unsigned int getTriangleCount() const;
};

#endif // OPENGLVIEW_H

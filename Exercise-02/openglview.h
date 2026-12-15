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
    void pauseRotation(bool paused) { rotationPaused = paused; }
    void setShowroom(bool on);
    void setGridSize(int gridSize);
    void setDefaults();
    void refreshFpsCounter();
    void triggerLightMovement(bool shouldMove = true);
    void cameraMoves(float deltaX, float deltaY, float deltaZ);
    void cameraRotates(float deltaX, float deltaY);
    void changeShader(unsigned int index);
    void changeRenderMode(unsigned int index);
    void compileShader(const QString& vertexShaderPath, const QString& fragmentShaderPath);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

signals:
    void fpsCountChanged(int newFps);
    void triangleCountChanged(unsigned int newTriangles);
    void shaderCompiled(unsigned int index);

private:
    TriangleMesh car, cube;
    bool showroom = false, studioCountShown = false;
    GLuint studioProgram = 0, toonProgram = 0;
    unsigned carShader = 0;
    bool rotationPaused = false;
    float turn = 120, lampAngle = 0;
    float panX = 0, panY = 0, zoom = 0, yaw = 0, pitch = 14;
    qint64 previousFrame = 0;
    QElapsedTimer studioClock;
    void drawShowroom();
    //current render mode
    enum class RenderMode {
        IMMEDIATE = 0,
        ARRAY = 1,
        VBO = 2,
    } currentRenderMode = RenderMode::IMMEDIATE;
    GLuint currentProgram = 0;

    QOpenGLFunctions_2_1* f;

    // scene Information
    Vec3f centerPos;
    float angleX, angleY;

    //light information
    Vec3f lightPos;
    float lightMotionSpeed;

    //rendered objects
    TriangleMesh triMesh;
    TriangleMesh sphereMesh;

    //count of objects to render
    int gridSize;

    //FPS counter, needed for FPS calculation
    unsigned int frameCounter = 0;

    // Timer for accurate FPS measurement
    QElapsedTimer fpsElapsedTimer;

    //timer for counting FPS
    QTimer fpsCounterTimer;

    //timer for counting delta time of a frame, needed for light movement
    QElapsedTimer deltaTimer;
    bool lightMoves = false;

    //shaders
    std::vector<GLuint> programIDs;

    void drawCS();
    void drawLight();
    void moveLight();
    unsigned int getTriangleCount() const;
};

#endif // OPENGLVIEW_H




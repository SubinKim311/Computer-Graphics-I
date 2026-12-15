// =========================================================================           //
// Authors: Daniel Rutz, Daniel Ströter, Roman Getto, Matthias Bein                    //
//                                                                                     //
// GRIS - Graphisch Interaktive Systeme                                                //
// Technische Universität Darmstadt                                                    //
// Fraunhoferstrasse 5                                                                 //
// D-64283 Darmstadt, Germany                                                          //
//                                                                                     //
// Content: Main Window class, mouse handling, init of UI signal-slot conns            //
// =========================================================================           //

#include <functional>

#include <QFileDialog>
#include <QMouseEvent>

#include "mainwindow.h"
#include "./ui_mainwindow.h"

void MainWindow::refreshStatusBarMessage() const {
    statusBar()->showMessage(tr("FPS: %1, Triangles: %2").arg(fpsCount).arg(triangleCount));
}

void MainWindow::changeTriangleCount(unsigned int triangles)
{
    triangleCount = triangles;
    refreshStatusBarMessage();
}

void MainWindow::changeFpsCount(unsigned int fps)
{
    fpsCount = fps;
    refreshStatusBarMessage();
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    auto scene = new QCheckBox("GT90 Showroom", this);
    ui->verticalLayout->insertWidget(0, scene);
    auto pause = new QCheckBox("Pause rotation", this);
    ui->verticalLayout->insertWidget(1, pause);
    pause->hide();
    connect(pause, &QCheckBox::toggled, ui->openGLWidget, &OpenGLView::pauseRotation);
    connect(scene, &QCheckBox::toggled, this, [this,pause](bool on) {
        auto shaders = ui->shaderComboBox;
        QSignalBlocker block(shaders);
        // Keep the choices for the two scenes independent.
        const int active = on ? 1 : 0;
        shaderChoice[1-active] = shaders->currentIndex();
        modeChoice[1-active] = ui->drawModeComboBox->currentIndex();
        if (on) {
            shaders->insertItem(0, "Studio");
            shaders->insertItem(1, "Toon");
        } else {
            shaders->removeItem(0);
            shaders->removeItem(0);
        }
        shaders->setCurrentIndex(shaderChoice[active]);
        ui->drawModeComboBox->setCurrentIndex(modeChoice[active]);
        ui->openGLWidget->setShowroom(on);
        ui->openGLWidget->changeShader(shaderChoice[active]);
        ui->gridSizeSpinBox->setDisabled(on);
        pause->setVisible(on);
    });
    connect(ui->exitButton, &QPushButton::clicked, qApp, &QApplication::exit);
    connect(ui->gridSizeSpinBox, &QSpinBox::valueChanged, ui->openGLWidget, &OpenGLView::setGridSize);
    connect(ui->lightMovementCheckBox, &QCheckBox::clicked, ui->openGLWidget, &OpenGLView::triggerLightMovement);
    connect(ui->resetViewButton, &QPushButton::clicked, ui->openGLWidget, &OpenGLView::setDefaults);
    connect(ui->drawModeComboBox, &QComboBox::currentIndexChanged, ui->openGLWidget, &OpenGLView::changeRenderMode);
    connect(ui->shaderComboBox, &QComboBox::currentIndexChanged, ui->openGLWidget, &OpenGLView::changeShader);
    connect(ui->loadNewShaderButton, &QPushButton::clicked, this, &MainWindow::openShaderLoadingDialog);

    connect(ui->openGLWidget, &OpenGLView::triangleCountChanged, this, &MainWindow::changeTriangleCount);
    connect(ui->openGLWidget, &OpenGLView::fpsCountChanged, this, &MainWindow::changeFpsCount);
    connect(ui->openGLWidget, &OpenGLView::shaderCompiled, this, &MainWindow::addShaderToList, Qt::QueuedConnection);

    ui->openGLWidget->setGridSize(ui->gridSizeSpinBox->value());

    statusBar()->showMessage(tr("OpenGL-Fenster geöffnet."));
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::mousePressEvent(QMouseEvent *ev)
{
    mousePos = ev->pos();
}

void MainWindow::mouseMoveEvent(QMouseEvent *ev)
{
    const auto newPos = ev->pos();
    //rotate
    if (ev->buttons() & Qt::LeftButton) {
        ui->openGLWidget->cameraRotates((newPos.x() - mousePos.x()) * mouseSensitivy, (newPos.y() - mousePos.y()) * mouseSensitivy);
    }

    //zoom (here translation in z)
    if (ev->buttons() & Qt::RightButton) {
        ui->openGLWidget->cameraMoves(0.f, 0.f, -(newPos.y() - mousePos.y()) * mouseSensitivy);
    }

    // translation in xy
    if (ev->buttons() & Qt::MiddleButton) {
        ui->openGLWidget->cameraMoves(0.2f * (newPos.x() - mousePos.x()) * mouseSensitivy, -0.2f * (newPos.y() - mousePos.y()) * mouseSensitivy, 0.f);
    }

    mousePos = ev->pos();
}

void MainWindow::openShaderLoadingDialog() {
    const auto vertexShaderFileName = QFileDialog::getOpenFileName(this, QStringLiteral("Vertexshader auswählen"), QString(), QStringLiteral("Vertex Shader File (*.vert)"), nullptr, QFileDialog::DontUseNativeDialog);
    if (vertexShaderFileName.isEmpty()) return;
    const auto fragmentShaderFileName = QFileDialog::getOpenFileName(this, QStringLiteral("Fragmentshader auswählen"), QString(), QStringLiteral("Fragment Shader File (*.frag)"), nullptr, QFileDialog::DontUseNativeDialog);
    
    if (fragmentShaderFileName.isEmpty()) return;

    ui->openGLWidget->compileShader(vertexShaderFileName, fragmentShaderFileName);
}

void MainWindow::addShaderToList(unsigned int index) {
    ui->shaderComboBox->addItem(QStringLiteral("Shader %1").arg(index));
}





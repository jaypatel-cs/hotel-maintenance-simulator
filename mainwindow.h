// Declare the app window and its controls.
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPointF>
#include "simulation.h"

using namespace std;

// Name the Qt classes used by the pointers below.
class QComboBox;
class QLineEdit;
class QLabel;
class QPushButton;
class QTableWidget;
class QGraphicsScene;
class QGraphicsView;
class QGraphicsLineItem;
class QGraphicsEllipseItem;
class QGraphicsPathItem;
class QPlainTextEdit;
class QTimer;

class MainWindow : public QMainWindow {
private:
    // Create the graph and queue before the simulation that uses them.
    Maintenance maintenance;
    HotelGraph hotel;
    Simulation simulation;
    bool paused = false;
    int frames = 0;

    QComboBox *locationInput;
    QComboBox *urgencyInput;
    QComboBox *connectionInput;
    QComboBox *speedInput;
    QLineEdit *problemInput;
    QLineEdit *cancelInput;
    QLabel *summary;
    QLabel *locationDetails;
    QLabel *message;
    QLabel *workerLabels[2];
    QPushButton *connectionButton;
    QPushButton *pauseButton;
    QPushButton *stepButton;
    QTableWidget *requestTable;
    QPlainTextEdit *activity;
    QTimer *timer;
    QGraphicsScene *mapScene;
    QGraphicsView *mapView;

    // Store drawing positions and shapes. These do not decide BFS routes.
    map<string, QPointF> positions;
    map<string, QPushButton *> locationButtons;
    map<pair<string, string>, QGraphicsLineItem *> connectionLines;
    QGraphicsEllipseItem *workerMarkers[2];
    QGraphicsPathItem *workerRoutes[2];

    void setupHotel();
    void buildWindow();
    void buildMap();
    void selectLocation(const QString &name);
    void addRequest();
    void cancelRequest();
    void toggleConnection();
    void resetSimulation();
    // Update the display; update the request table only when needed.
    void refreshSimulation(bool updateTable = true);
    void showMessage(const QString &text, bool error = false);

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void loadDemoRequests();
};

#endif

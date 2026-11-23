// COSC 303 - Desktop controls, worker markers, colored routes, and activity log.
#include "mainwindow.h"
#include <QApplication>
#include <QAbstractItemView>
#include <QComboBox>
#include <QFormLayout>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsPathItem>
#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QStatusBar>
#include <QTableWidget>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPen>
#include <random>

using namespace std;

// The window and scheduler share one graph and one queue, not independent copies.
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), simulation(hotel, maintenance) {
    setupHotel();
    buildWindow();
    buildMap();
    selectLocation("Lobby");
    refreshSimulation();
    setWindowTitle("Hotel Management Simulator");
    resize(1220, 960);
    setMinimumSize(1000, 760);

    // One timer drives both workers. Each callback advances 0.05 simulated seconds at 1x.
    // Using a timer keeps the window responsive; we never sleep inside a button handler.
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() {
        if (paused) return;
        simulation.advance(0.05 * speedInput->currentData().toDouble());
        frames++;
        refreshSimulation(frames % 4 == 0);
    });
    timer->start(50);
}

// Locations are graph vertices. Hallways, stairs, and elevators are undirected edges.
void MainWindow::setupHotel() {
    // Same layout as the terminal version.
    for (const string &name : vector<string>{
         "Lobby", "Maintenance Office", "Hallway 1", "Room 101", "Room 102",
         "Room 103", "Stairs 1", "Elevator 1", "Hallway 2", "Room 201",
         "Room 202", "Room 203", "Stairs 2", "Elevator 2"}) {
        hotel.addLocation(name);
    }
    hotel.addConnection("Lobby", "Maintenance Office");
    hotel.addConnection("Lobby", "Hallway 1");
    for (const string &name : vector<string>{
         "Room 101", "Room 102", "Room 103", "Stairs 1", "Elevator 1"}) {
        hotel.addConnection("Hallway 1", name);
    }
    for (const string &name : vector<string>{
         "Room 201", "Room 202", "Room 203", "Stairs 2", "Elevator 2"}) {
        hotel.addConnection("Hallway 2", name);
    }
    // These are the two links between floors. Closing both separates the floors.
    hotel.addConnection("Stairs 1", "Stairs 2");
    hotel.addConnection("Elevator 1", "Elevator 2");
}


// Qt owns the widgets placed in this window and frees them when the window is destroyed.
void MainWindow::buildWindow() {
    QWidget *page = new QWidget(this);
    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(page);
    setCentralWidget(scroll);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(22, 18, 22, 18);
    layout->setSpacing(12);

    QLabel *title = new QLabel("Hotel Maintenance Simulator");
    title->setStyleSheet("font-size:26px;font-weight:700;");
    layout->addWidget(title);
    summary = new QLabel;
    summary->setObjectName("summary");
    layout->addWidget(summary);

    QHBoxLayout *controls = new QHBoxLayout;
    pauseButton = new QPushButton("Pause");
    pauseButton->setObjectName("pauseButton");
    stepButton = new QPushButton("Step 0.5s");
    stepButton->setObjectName("stepButton");
    stepButton->setEnabled(false);
    speedInput = new QComboBox;
    speedInput->addItem("1x speed", 1.0);
    speedInput->addItem("2x speed", 2.0);
    speedInput->addItem("4x speed", 4.0);
        QPushButton *demoButton = new QPushButton("Add two random requests");
    demoButton->setObjectName("demoButton");
    QPushButton *resetButton = new QPushButton("Reset simulation");
    controls->addWidget(pauseButton);
    controls->addWidget(stepButton);
    controls->addWidget(speedInput);
    controls->addWidget(demoButton);
    controls->addStretch();
    controls->addWidget(resetButton);
    layout->addLayout(controls);

    // Each label uses the same color as that worker's marker and route.
    QHBoxLayout *crew = new QHBoxLayout;
    for (int i = 0; i < 2; i++) {
        workerLabels[i] = new QLabel;
        workerLabels[i]->setObjectName("workerLabel" + QString::number(i + 1));
        workerLabels[i]->setWordWrap(true);
        workerLabels[i]->setMinimumHeight(76);
        QString color = i == 0 ? "#bd3030" : "#2067d6";
        workerLabels[i]->setStyleSheet("background:white;border:2px solid " + color +
                                      ";border-radius:6px;padding:8px;color:" + color + ";");
        crew->addWidget(workerLabels[i], 1);
    }
    layout->addLayout(crew);

    QHBoxLayout *workspace = new QHBoxLayout;
    QVBoxLayout *form = new QVBoxLayout;
    QLabel *formTitle = new QLabel("New maintenance request");
    formTitle->setStyleSheet("font-size:17px;font-weight:600;");
    form->addWidget(formTitle);
    QFormLayout *fields = new QFormLayout;
    fields->setRowWrapPolicy(QFormLayout::WrapAllRows);
    locationInput = new QComboBox;
    locationInput->setObjectName("locationInput");
    for (const auto &entry : hotel.getLocations()) {
        locationInput->addItem(QString::fromStdString(entry.first));
    }
    problemInput = new QLineEdit;
    problemInput->setObjectName("problemInput");
    problemInput->setPlaceholderText("Describe the problem");
    problemInput->setMaxLength(200);
    urgencyInput = new QComboBox;
    urgencyInput->setObjectName("urgencyInput");
    // The numeric data is separate from the visible text. Index zero selects High.
    urgencyInput->addItem("1 - High", 1);
    urgencyInput->addItem("2 - Medium", 2);
    urgencyInput->addItem("3 - Low", 3);
    urgencyInput->setCurrentIndex(1);
    fields->addRow("Location", locationInput);
    fields->addRow("Problem", problemInput);
    fields->addRow("Urgency", urgencyInput);
    form->addLayout(fields);
    QPushButton *addButton = new QPushButton("Add request");
    addButton->setObjectName("addRequestButton");
    form->addWidget(addButton);
    message = new QLabel("Add requests and the crew will handle them automatically.");
    message->setObjectName("feedback");
    message->setWordWrap(true);
    form->addWidget(message);
    locationDetails = new QLabel;
    locationDetails->setWordWrap(true);
    form->addWidget(locationDetails);
    form->addStretch();
    QWidget *formPanel = new QWidget;
    formPanel->setLayout(form);
    formPanel->setFixedWidth(280);
    workspace->addWidget(formPanel);

    QVBoxLayout *mapLayout = new QVBoxLayout;
    QLabel *legend = new QLabel("Red: Worker 1    Blue: Worker 2    Dashed gray: closed connection");
    legend->setWordWrap(true);
    mapLayout->addWidget(legend);
    mapScene = new QGraphicsScene(this);
    mapView = new QGraphicsView(mapScene);
    mapView->setObjectName("hotelMap");
    mapView->setRenderHint(QPainter::Antialiasing);
    mapView->setMinimumSize(640, 410);
    mapLayout->addWidget(mapView);
    workspace->addLayout(mapLayout, 1);
    layout->addLayout(workspace);

    QHBoxLayout *closures = new QHBoxLayout;
    closures->addWidget(new QLabel("Connection:"));
    connectionInput = new QComboBox;
    connectionInput->setObjectName("connectionInput");
    for (const auto &entry : hotel.getLocations()) {
        for (const string &neighbor : entry.second) {
            // Each undirected edge is listed twice. Add only one of those copies.
            if (entry.first < neighbor) {
                QStringList endpoints = {QString::fromStdString(entry.first),
                                         QString::fromStdString(neighbor)};
                connectionInput->addItem(endpoints.join(" / "), endpoints);
            }
        }
    }
    closures->addWidget(connectionInput, 1);
    connectionButton = new QPushButton("Close connection");
    connectionButton->setObjectName("connectionButton");
    closures->addWidget(connectionButton);
    layout->addLayout(closures);

    // Enter an ID from either the waiting table or a worker's assignment.
    QHBoxLayout *cancelRow = new QHBoxLayout;
    cancelRow->addWidget(new QLabel("Remove request ID:"));

    cancelInput = new QLineEdit;
    cancelInput->setObjectName("cancelInput");
    cancelInput->setPlaceholderText("Enter the request ID");
    cancelRow->addWidget(cancelInput);

    QPushButton *cancelButton = new QPushButton("Remove request");
    cancelButton->setObjectName("cancelButton");
    cancelRow->addWidget(cancelButton);

    layout->addLayout(cancelRow);

    // Clicking Remove or pressing Return runs the same removal function.
    connect(cancelButton, &QPushButton::clicked,
            this, &MainWindow::cancelRequest);
    connect(cancelInput, &QLineEdit::returnPressed,
            this, &MainWindow::cancelRequest);

    layout->addWidget(new QLabel("Waiting requests: urgency first, then earlier ID. Assigned work appears in the crew panels."));
    requestTable = new QTableWidget(0, 5);
    requestTable->setObjectName("requestTable");
    requestTable->setHorizontalHeaderLabels({"ID", "Location", "Problem", "Urgency", "Repair left"});
    requestTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    requestTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    requestTable->setSortingEnabled(false);
    requestTable->verticalHeader()->hide();
    requestTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    requestTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    requestTable->setMinimumHeight(120);
    layout->addWidget(requestTable);
    layout->addWidget(new QLabel("Activity log"));
    activity = new QPlainTextEdit;
    activity->setReadOnly(true);
    activity->setMaximumHeight(110);
    layout->addWidget(activity);
    statusBar()->showMessage("1x: 1.8 seconds per connection, 8 seconds per repair. Shared paths use separate colored lanes.");

    // connect() tells Qt which function to call after a click or field change.
    // [this] lets a short callback access this window's member variables.
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addRequest);
    connect(problemInput, &QLineEdit::returnPressed, this, &MainWindow::addRequest);
    connect(locationInput, &QComboBox::currentTextChanged, this, &MainWindow::selectLocation);
    connect(connectionButton, &QPushButton::clicked, this, &MainWindow::toggleConnection);
    connect(connectionInput, &QComboBox::currentTextChanged, this,
            [this](const QString &) { refreshSimulation(false); });
    connect(pauseButton, &QPushButton::clicked, this, [this]() {
        paused = !paused;
        pauseButton->setText(paused ? "Resume" : "Pause");
        stepButton->setEnabled(paused);
        refreshSimulation();
    });
    connect(stepButton, &QPushButton::clicked, this, [this]() {
        simulation.advance(0.5);
        refreshSimulation();
    });
    connect(demoButton, &QPushButton::clicked, this, &MainWindow::loadDemoRequests);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::resetSimulation);
    connect(requestTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        selectLocation(requestTable->item(row, 1)->text());
    });
    page->setStyleSheet(
        "QWidget { background:#f4f6f9;color:#20364a;font-size:13px; }"
        "QLineEdit,QComboBox,QPushButton { background:white;border:1px solid #afbdcc;"
        "border-radius:5px;padding:7px;min-height:20px; }"
        "QPushButton:hover { background:#dfeaf5; }"
        "QPushButton:disabled { color:#8b97a3; }"
        "QTableWidget,QPlainTextEdit,QGraphicsView { background:white;border:1px solid #bdcbd7; }"
        "QHeaderView::section { background:#20364a;color:white;padding:6px; }");
}

// Coordinates only control the picture; graph edges determine actual routes.
void MainWindow::buildMap() {
    // Coordinates only control the drawing. Connections still come from graph.h.
    positions = {
        {"Maintenance Office", QPointF(8, 142)}, {"Lobby", QPointF(155, 142)},
        {"Room 101", QPointF(320, 65)}, {"Room 102", QPointF(460, 65)},
        {"Room 103", QPointF(600, 65)}, {"Hallway 1", QPointF(460, 142)},
        {"Stairs 1", QPointF(320, 205)}, {"Elevator 1", QPointF(600, 205)},
        {"Hallway 2", QPointF(460, 290)}, {"Room 201", QPointF(155, 345)},
        {"Room 202", QPointF(460, 345)}, {"Room 203", QPointF(600, 345)},
        {"Stairs 2", QPointF(320, 290)}, {"Elevator 2", QPointF(600, 290)}
    };
    mapScene->setSceneRect(0, 0, 728, 405);
    QGraphicsTextItem *floor1 = mapScene->addText("FIRST FLOOR");
    floor1->setDefaultTextColor(QColor("#53677a"));
    floor1->setPos(8, 12);
    QGraphicsTextItem *floor2 = mapScene->addText("SECOND FLOOR");
    floor2->setDefaultTextColor(QColor("#53677a"));
    floor2->setPos(8, 264);
    for (const auto &entry : hotel.getLocations()) {
        for (const string &neighbor : entry.second) {
            // Each undirected edge appears twice in the adjacency list.
            // Draw only the alphabetically ordered version to avoid overlapping duplicates.
            if (entry.first < neighbor) {
                // Buttons are 124 by 40 pixels. Adding (62, 20) connects their centers.
                QPointF first = positions.at(entry.first) + QPointF(62, 20);
                QPointF second = positions.at(neighbor) + QPointF(62, 20);
                connectionLines[make_pair(entry.first, neighbor)] =
                    mapScene->addLine(QLineF(first, second), QPen(QColor("#9aafc1"), 2));
            }
        }
    }
    for (const auto &entry : hotel.getLocations()) {
        QString name = QString::fromStdString(entry.first);
        QPushButton *button = new QPushButton(name);
        button->setFixedSize(124, 40);
        button->setAccessibleName("Hotel location " + name);
        // A proxy lets a normal Qt button live inside the graphics scene.
        QGraphicsProxyWidget *item = mapScene->addWidget(button);
        item->setPos(positions.at(entry.first));
        item->setZValue(1);
        locationButtons[entry.first] = button;
        // Capture name by value so each callback remembers its own location after the loop.
        connect(button, &QPushButton::clicked, this, [this, name]() { selectLocation(name); });
    }

    // Draw colored routes above gray edges but below location buttons.
    // Numbered markers sit above everything so their positions remain easy to see.
    for (int i = 0; i < 2; i++) {
        QColor color(i == 0 ? "#d83b3b" : "#2067d6");
        workerRoutes[i] = mapScene->addPath(QPainterPath(), QPen(color, 4));
        workerRoutes[i]->setZValue(0.5);
        workerMarkers[i] = mapScene->addEllipse(-11, -11, 22, 22,
                                              QPen(Qt::white, 2), QBrush(color));
        workerMarkers[i]->setZValue(10);
        workerMarkers[i]->setToolTip("Worker " + QString::number(i + 1));
        QGraphicsSimpleTextItem *number = new QGraphicsSimpleTextItem(QString::number(i + 1), workerMarkers[i]);
        number->setBrush(Qt::white);
        number->setPos(-number->boundingRect().width() / 2, -number->boundingRect().height() / 2);
    }
}


// Map clicks and dropdown changes both select the location used by the form.
void MainWindow::selectLocation(const QString &name) {
    string location = name.toStdString();
    if (!hotel.hasLocation(location)) return;
    // Setting the dropdown emits its changed signal. This check stops a repeat loop.
    if (locationInput->currentText() != name) locationInput->setCurrentText(name);
    QStringList neighbors;
    for (const string &neighbor : hotel.getLocations().at(location)) {
        QString text = QString::fromStdString(neighbor);
        if (!hotel.isConnectionOpen(location, neighbor)) text += " (closed)";
        neighbors.append(text);
    }
    locationDetails->setText("Connected to: " + neighbors.join(", "));
    for (const auto &entry : locationButtons) {
        entry.second->setStyleSheet(entry.first == location ?
            "background:#f4d8b0;color:#563619;border:2px solid #be802d;border-radius:5px;font-size:11px;" :
            "background:#edf3f8;color:#233c53;border:1px solid #afc1d1;border-radius:5px;font-size:11px;");
    }
}

void MainWindow::showMessage(const QString &text, bool error) {
    message->setText(text);
    message->setStyleSheet(error ? "color:#ad2525;" : "color:#226447;");
}

// The scheduler assigns accepted requests automatically; there is no manual Complete button.
void MainWindow::addRequest() {
    QString problem = problemInput->text().trimmed();
    string location = locationInput->currentText().toStdString();
    if (problem.isEmpty() || !hotel.hasLocation(location)) {
        showMessage("Choose a hotel location and enter a problem.", true);
        return;
    }
    if (!maintenance.addRequest(location, problem.toStdString(), urgencyInput->currentData().toInt())) {
        showMessage("The request could not be added.", true);
        return;
    }
    simulation.schedule();
    problemInput->clear();
    refreshSimulation();
    showMessage("Request added. Available workers are assigned before any interruption.");
}

void MainWindow::toggleConnection() {
    // Endpoints are stored as data, so there is no need to parse the visible label.
    QStringList endpoints = connectionInput->currentData().toStringList();
    if (endpoints.size() != 2) return;
    string first = endpoints[0].toStdString();
    string second = endpoints[1].toStdString();
    bool open = hotel.isConnectionOpen(first, second);
    hotel.setConnectionOpen(first, second, !open);
    simulation.schedule();
    selectLocation(locationInput->currentText());
    refreshSimulation();
    showMessage(QString(open ? "Closed " : "Reopened ") + endpoints.join(" / ") +
                ". Workers already crossing finish that connection first.");
}

void MainWindow::resetSimulation() {
    // Replace the graph contents in place, preserving Simulation's reference to it.
    hotel = HotelGraph();
    setupHotel();
    simulation.reset();
    paused = false;
    pauseButton->setText("Pause");
    stepButton->setEnabled(false);
    selectLocation(locationInput->currentText());
    refreshSimulation();
    showMessage("Reset complete. Requests, repair progress, closures, and counts were cleared.");
}

// Generate two requests using any location in the hotel.
// The problem determines urgency instead of choosing urgency separately.
void MainWindow::loadDemoRequests() {
    // static creates this once and keeps it available between button clicks.
    static mt19937 generator(random_device{}());

    vector<string> locations;
    for (const auto &entry : hotel.getLocations()) {
        locations.push_back(entry.first);
    }

    if (locations.empty()) return;

    uniform_int_distribution<int> chooseLocation(
        0, static_cast<int>(locations.size()) - 1
    );

    QStringList generated;

    for (int i = 0; i < 2; i++) {
        string location = locations[chooseLocation(generator)];

        // Each pair contains a problem and its urgency.
        // 1 = high, 2 = medium, 3 = low.
        vector<pair<string, int>> problems;

        if (location.find("Room ") == 0) {
            problems = {
                {"Water leak", 1},
                {"AC not cooling", 2},
                {"Burned-out lamp bulb", 3}
            };
        } else if (location.find("Elevator ") == 0) {
            problems = {
                {"Elevator not working", 1},
                {"Incorrect floor indicator", 2},
                {"Cabin light flickering", 3}
            };
        } else if (location.find("Stairs ") == 0) {
            problems = {
                {"Broken handrail", 1},
                {"Door closer not working", 2},
                {"Light bulb needs replacing", 3}
            };
        } else if (location.find("Hallway ") == 0) {
            problems = {
                {"Exposed electrical wiring", 1},
                {"Thermostat not working", 2},
                {"Flickering light", 3}
            };
        } else if (location == "Lobby") {
            problems = {
                {"Water leak creating a slip hazard", 1},
                {"Entrance door not closing", 2},
                {"Light bulb needs replacing", 3}
            };
        } else {
            // The remaining location is Maintenance Office.
            problems = {
                {"Electrical outlet sparking", 1},
                {"Office AC not working", 2},
                {"Broken cabinet handle", 3}
            };
        }

        uniform_int_distribution<int> chooseProblem(
            0, static_cast<int>(problems.size()) - 1
        );

        const pair<string, int> &problem = problems[chooseProblem(generator)];
        maintenance.addRequest(location, problem.first, problem.second);

        // Show which problems were generated, including their urgency.
        generated.append(
            QString::fromStdString(location + ": " + problem.first) +
            " (urgency " + QString::number(problem.second) + ")"
        );
    }

    // Add both before scheduling so they are considered together.
    simulation.schedule();
    refreshSimulation();
    showMessage(generated.join("\n"));
}

// Move the marker between the centers of its current connection's endpoints.
// travelProgress is between 0 and 1, so this is a smooth position along the line.
void MainWindow::refreshSimulation(bool updateTable) {
    const vector<Worker> &workers = simulation.getWorkers();
    vector<Request> pending = maintenance.getPendingRequests();
    int busy = 0;
    for (int i = 0; i < 2; i++) {
        const Worker &worker = workers[i];
        if (worker.busy) busy++;
        QString label = "Worker " + QString::number(i + 1) + " | " +
                        QString::fromStdString(simulation.status(i));
        if (worker.busy) {
            label += " | Request #" + QString::number(worker.request.id) +
                     " | Urgency " + QString::number(worker.request.urgency) +
                     " | " + QString::fromStdString(worker.request.location) +
                     " | Repair left: " + QString::number(worker.request.remainingRepair, 'f', 1) + "s";
        } else {
            label += " | " + QString::fromStdString(worker.location);
        }
        vector<string> route = simulation.displayRoute(i);
        QStringList names;
        for (const string &name : route) names.append(QString::fromStdString(name));
        if (!route.empty()) {
            label += "\nRoute: " + names.join(" -> ") + " (" +
                     QString::number(static_cast<int>(route.size()) - 1) + " connections left)";
        }
        workerLabels[i]->setText(label);

        // Slightly offset red and blue lanes so two workers on one edge remain visible.
        QPointF offset(0, i == 0 ? -9 : 9);
        QPointF point = positions.at(worker.location) + QPointF(62, 20);
        if (!worker.nextLocation.empty()) {
            QPointF destination = positions.at(worker.nextLocation) + QPointF(62, 20);
            point += (destination - point) * worker.travelProgress;
        }
        workerMarkers[i]->setPos(point + offset);
        QPainterPath drawing;
        for (int j = 0; j < static_cast<int>(route.size()); j++) {
            QPointF next = positions.at(route[j]) + QPointF(62, 20) + offset;
            if (j == 0) drawing.moveTo(next);
            else drawing.lineTo(next);
        }
        workerRoutes[i]->setPath(drawing);
    }
    summary->setText(QString("%1s simulated | %2 waiting | %3 active | %4 completed | %5 interruptions%6")
        .arg(simulation.getElapsed(), 0, 'f', 1).arg(static_cast<int>(pending.size())).arg(busy)
        .arg(simulation.getCompleted()).arg(simulation.getInterruptions()).arg(paused ? " | PAUSED" : ""));

    for (const auto &entry : connectionLines) {
        bool open = hotel.isConnectionOpen(entry.first.first, entry.first.second);
        entry.second->setPen(QPen(QColor(open ? "#b2bfca" : "#505963"), open ? 2 : 3,
                                 open ? Qt::SolidLine : Qt::DashLine));
    }
    QStringList endpoints = connectionInput->currentData().toStringList();
    if (endpoints.size() == 2) {
        bool open = hotel.isConnectionOpen(endpoints[0].toStdString(), endpoints[1].toStdString());
        connectionButton->setText(open ? "Close connection" : "Reopen connection");
    }
    if (updateTable) {
        requestTable->setRowCount(static_cast<int>(pending.size()));
        for (int row = 0; row < static_cast<int>(pending.size()); row++) {
            const Request &request = pending[row];
            QStringList cells = {QString::number(request.id), QString::fromStdString(request.location),
                QString::fromStdString(request.problem), QString::number(request.urgency),
                QString::number(request.remainingRepair, 'f', 1) + "s"};
            for (int column = 0; column < 5; column++) {
                requestTable->setItem(row, column, new QTableWidgetItem(cells[column]));
            }
        }
    }
    // Only replace log text when an event was added, so the log does not flicker each frame.
    QStringList lines;
    for (const string &event : simulation.getEvents()) lines.append(QString::fromStdString(event));
    QString text = lines.join("\n");
    if (activity->toPlainText() != text) {
        activity->setPlainText(text);
        activity->moveCursor(QTextCursor::End);
    }
}

// Check the entered ID, then remove the matching waiting or assigned request.
void MainWindow::cancelRequest() {
    bool valid;
    int id = cancelInput->text().trimmed().toInt(&valid);

    if (!valid || id <= 0) {
        showMessage("Enter a valid positive request ID.", true);
        return;
    }

    if (!simulation.cancelRequest(id)) {
        showMessage("No waiting or active request has that ID.", true);
        return;
    }

    cancelInput->clear();
    refreshSimulation();
    showMessage("Removed request #" + QString::number(id) + ".");
}
// COSC 303 - Start the desktop application.
#include <QApplication>
#include "mainwindow.h"

using namespace std;

int main(int argc, char *argv[]) {
    // Qt needs one application object to manage windows, mouse clicks, and keyboard input.
    // argc and argv also let us read command-line options such as --demo.
    QApplication app(argc, argv);

    // Use a consistent basic appearance across different operating systems.
    QApplication::setStyle("Fusion");

    // Creating the window also creates the hotel graph and all of its controls.
    MainWindow window;
    // Sample requests are optional. Normal startup begins with an empty queue.
    if (app.arguments().contains("--demo")) window.loadDemoRequests();
    window.show();

    // Keep listening for clicks and other events until the user closes the app.
    return app.exec();
}
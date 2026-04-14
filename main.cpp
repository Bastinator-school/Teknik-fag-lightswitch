#include <QApplication>
#include <QDebug>
#include <QPushButton>
#include "BluetoothController.h"


void Update_Button(bool on, QPushButton& button)
{
    if (on == true)
    {
        button.setStyleSheet("background-color: green;");
    }
    if (on == false)
    {
        button.setStyleSheet("background-color: red;");
    }
}

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    QPushButton button("not connected");
    button.resize(200, 100);
    button.setStyleSheet("background-color: yellow;");

    BluetoothController lamp;

    QObject::connect(&lamp, &BluetoothController::statusChanged, [&](bool on) { Update_Button(on, button); });
    lamp.connect_to_lamp();
    lamp.requestStatus();

    button.show();
    return QApplication::exec();
};

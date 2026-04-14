#include <QApplication>
#include <QDebug>
#include <QPushButton>
#include "BluetoothController.h"

bool On_Off = false;
void Update_Button(bool on, QPushButton& button)
{
    if (on == true)
    {
        button.setStyleSheet("background-color: green;");
        button.setText("on");
        On_Off = true;
    }
    if (on == false)
    {
        button.setStyleSheet("background-color: red;");
        button.setText("off");
        On_Off = false;
    }
}

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    QPushButton button("not connected");
    BluetoothController lamp;

    button.resize(200, 100);
    button.setStyleSheet("background-color: yellow;");
    QObject::connect(&button, &QPushButton::clicked, [&] ()
    {
       if (On_Off == true)
       {
           lamp.setLampState(false);
       }
        else if (On_Off == false)
        {
            lamp.setLampState(true);
        }
    });


    QObject::connect(&lamp, &BluetoothController::statusChanged, [&](bool on) { Update_Button(on, button); });
    lamp.connect_to_lamp();

    QObject::connect(&lamp, &BluetoothController::connected, [&] ()
    {
        lamp.requestStatus();
    });

    button.show();
    return QApplication::exec();
};

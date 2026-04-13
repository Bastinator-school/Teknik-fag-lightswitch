#include <QApplication>
#include <QDebug>
#include <QPushButton>
#include <QtBluetooth/QBluetoothDeviceInfo>
#include <QtBluetooth/QBluetoothServiceInfo>
#include <QtBluetooth/QBluetoothDeviceDiscoveryAgent>
#include <QtBluetooth/QBluetoothServiceDiscoveryAgent>
#include <QtBluetooth/QBluetoothSocket>
#include <QtBluetooth/QBluetoothUuid>


bool On_Off = false; //on=true, off=false

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    QPushButton button("Hello world!");
    button.resize(200, 100);
    button.setStyleSheet("background-color: yellow;");


    auto applyButtonState = [&button]() {
        button.setStyleSheet(On_Off ? "background-color: green;" : "background-color: red;");
    };

    QBluetoothDeviceDiscoveryAgent deviceDiscoveryAgent;
    QBluetoothServiceDiscoveryAgent serviceDiscoveryAgent;
    QBluetoothAddress targetAddress;
    QBluetoothSocket* socket = nullptr;
    const QBluetoothUuid serialPortUuid(QStringLiteral("00001101-0000-1000-8000-00805F9B34FB"));
    bool sawAnyService = false;
    bool sawSerialPortService = false;

    QObject::connect(&deviceDiscoveryAgent, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered,
                     [&](const QBluetoothDeviceInfo& device) {
        if (device.address().toString() == "98:D3:C1:FD:ED:AE") { //|| device.name() == "HC-05" || device.name() == "HC-5") {
            targetAddress = device.address();
            qInfo() << "HC-05 found at" << targetAddress.toString();
            deviceDiscoveryAgent.stop();
            sawAnyService = false;
            sawSerialPortService = false;
            serviceDiscoveryAgent.setRemoteAddress(targetAddress);
            serviceDiscoveryAgent.start(QBluetoothServiceDiscoveryAgent::FullDiscovery);
        }
    });

    QObject::connect(&serviceDiscoveryAgent, &QBluetoothServiceDiscoveryAgent::serviceDiscovered,
                     [&](const QBluetoothServiceInfo& service) {
        sawAnyService = true;
        qInfo() << "Service:" << service.serviceName() << service.serviceUuid().toString();

        if (service.serviceUuid() == serialPortUuid) {
            sawSerialPortService = true;
            qInfo() << "Serial Port service found, connecting...";
            serviceDiscoveryAgent.stop();
            if (socket) {
                socket->connectToService(service);
            }
        }
    });


    QObject::connect(&serviceDiscoveryAgent, &QBluetoothServiceDiscoveryAgent::finished, [&] {
        if (!sawAnyService) {
            qInfo() << "Service discovery finished: Qt saw zero services on this device.";
            qInfo() << "Trying UUID-based fallback connect...";
            if (socket) {
                socket->connectToService(targetAddress, serialPortUuid);
            }
        } else if (!sawSerialPortService) {
            qInfo() << "Service discovery finished: Qt saw services, but none matched Serial Port (SPP).";
        }
        qInfo() << "Service discovery finished.";
    });

    if (!deviceDiscoveryAgent.isActive() && !serviceDiscoveryAgent.isActive()) {
        qInfo() << "Starting Bluetooth scan...";
        deviceDiscoveryAgent.start(QBluetoothDeviceDiscoveryAgent::ClassicMethod);
    }

    // Keep socket setup here as requested: below discovery start and above button creation.
    socket = new QBluetoothSocket(QBluetoothServiceInfo::RfcommProtocol, &a);
    QObject::connect(socket, &QBluetoothSocket::connected, [] {
        qInfo() << "Connected to HC-05 service.";
    });
    QObject::connect(socket, &QBluetoothSocket::errorOccurred, [socket](QBluetoothSocket::SocketError) {
        qWarning() << "Socket error:" << socket->errorString();
    });

    QObject::connect(socket, &QBluetoothSocket::connected, [socket, &applyButtonState] {
    if (socket && socket->state() == QBluetoothSocket::SocketState::ConnectedState)
    {
        socket->write("2");
        qInfo() << "sent 2";

        QObject::connect(socket, &QBluetoothSocket::readyRead, [socket, &applyButtonState]
        {
            while (socket->canReadLine()) {
                QByteArray line = socket->readLine().trimmed();
                qInfo() << "RX raw:" << line;
                if (line == "1" || line == "0")
                {
                    if (line == "1")
                    {
                        On_Off = true;
                        applyButtonState();
                    }
                    if (line == "0")
                    {
                        On_Off = false;
                        applyButtonState();
                    }
                    qInfo() << "got status stopping listening";
                    return;
                }
            }

        });
    }
});

    QObject::connect(&button, &QPushButton::clicked, [&] {
            On_Off = !On_Off;
            applyButtonState();
            if (socket && socket->state() == QBluetoothSocket::SocketState::ConnectedState) {
                socket->write(On_Off ? "1" : "0");
                qInfo() << (On_Off ? "Sent: 1" : "Sent: 0");
            } else {
                qWarning() << "Bluetooth socket is not connected yet.";
                button.setText("Lamp not connected yet");
                button.setStyleSheet("background-color: yellow;");
            }
    });
    button.show();
    return QApplication::exec();
};

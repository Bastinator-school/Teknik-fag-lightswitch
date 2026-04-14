#include "BluetoothController.h"
#include <QtBluetooth/QBluetoothDeviceInfo>
#include <QtBluetooth/QBluetoothServiceInfo>
#include <QtBluetooth/QBluetoothDeviceDiscoveryAgent>
#include <QtBluetooth/QBluetoothServiceDiscoveryAgent>
#include <QtBluetooth/QBluetoothSocket>
#include <QtBluetooth/QBluetoothUuid>

BluetoothController::BluetoothController(QObject* parent)
    : QObject(parent), m_deviceDiscoveryAgent(new QBluetoothDeviceDiscoveryAgent(this)),
      m_serviceDiscoveryAgent(new QBluetoothServiceDiscoveryAgent(this)),
      m_socket(new QBluetoothSocket(QBluetoothServiceInfo::RfcommProtocol, this)),
      m_serialPortUuid(QStringLiteral("00001101-0000-1000-8000-00805F9B34FB")), m_sawAnyService(false),
      m_sawSerialPortService(false), m_onOff(false)


{
}

void BluetoothController::connect_to_lamp()
{

    QObject::connect(m_deviceDiscoveryAgent, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered, this,
                     &BluetoothController::onDeviceDiscovered);

    QObject::connect(m_serviceDiscoveryAgent, &QBluetoothServiceDiscoveryAgent::serviceDiscovered, this,
                     &BluetoothController::onServiceDiscovered);

    QObject::connect(m_serviceDiscoveryAgent, &QBluetoothServiceDiscoveryAgent::finished, this,
                     &BluetoothController::onServiceDiscoveryFinished);



    QObject::connect(m_socket, &QBluetoothSocket::errorOccurred, this, &BluetoothController::onSocketError);

    QObject::connect(m_socket, &QBluetoothSocket::connected, this, &BluetoothController::onSocketConnected);
    QObject::connect(m_socket, &QBluetoothSocket::readyRead, this, &BluetoothController::onSocketReadyRead);

    QObject::connect(m_serviceDiscoveryAgent, &QBluetoothServiceDiscoveryAgent::errorOccurred,
                 this, [this](QBluetoothServiceDiscoveryAgent::Error e) {
    qWarning() << "Service discovery error:" << e
               << m_serviceDiscoveryAgent->errorString();
});

    if (!m_deviceDiscoveryAgent->isActive() && !m_serviceDiscoveryAgent->isActive())
    {
        qInfo() << "Starting Bluetooth scan...";
        m_deviceDiscoveryAgent->start(QBluetoothDeviceDiscoveryAgent::ClassicMethod);
    }
}

void BluetoothController::onSocketConnected()
{
    emit connected();
    qInfo() << "Socket connected.";

}

void BluetoothController::onSocketReadyRead()
{
    while (m_socket->canReadLine())
    {
        QByteArray line = m_socket->readLine().trimmed();
        qInfo() << "RX raw:" << line;
        if (line == "1" || line == "0")
        {
            if (line == "1")
            {
                emit statusChanged(true);
            }
            if (line == "0")
            {
                emit statusChanged(false);
            }
        }
    }
}

void BluetoothController::onDeviceDiscovered(const QBluetoothDeviceInfo& device)
{
    qInfo() << "Device found" << device.name() << device.address().toString();
    if (device.address().toString() == "98:D3:C1:FD:ED:AE")
    {
        //|| device.name() == "HC-05" || device.name() == "HC-5") {
        m_targetAddress = device.address();
        qInfo() << "HC-05 found at" << m_targetAddress.toString();
        m_deviceDiscoveryAgent->stop();
        m_sawAnyService = false;
        m_sawSerialPortService = false;
        m_serviceDiscoveryAgent->setRemoteAddress(m_targetAddress);
        m_serviceDiscoveryAgent->start(QBluetoothServiceDiscoveryAgent::FullDiscovery);
    }
}

void BluetoothController::onServiceDiscovered(const QBluetoothServiceInfo& service)
{
    m_sawAnyService = true;
    qInfo() << "Service:" << service.serviceName() << service.serviceUuid().toString();

    if (service.serviceUuid() == m_serialPortUuid)
    {
        m_sawSerialPortService = true;
        qInfo() << "Serial Port service found, connecting...";
        m_serviceDiscoveryAgent->stop();
        if (m_socket)
        {
            m_socket->connectToService(service);
        }
    }
}

void BluetoothController::onServiceDiscoveryFinished()
{
    if (!m_sawAnyService)
    {
        qInfo() << "Service discovery finished: Qt saw zero services on this device.";
        qInfo() << "Trying UUID-based fallback connect...";
        if (m_socket)
        {
            m_socket->connectToService(m_targetAddress, m_serialPortUuid);
        }
    }
    else if (!m_sawSerialPortService)
    {
        qInfo() << "Service discovery finished: Qt saw services, but none matched Serial Port (SPP).";
    }
    qInfo() << "Service discovery finished.";
}

void BluetoothController::onSocketError(QBluetoothSocket::SocketError error)
{
    Q_UNUSED(error);
    emit errorOccurred(m_socket->errorString());
    qWarning() << "m_socket error:" << m_socket->errorString();
}

void BluetoothController::requestStatus()
{
    if (m_socket && m_socket->state() == QBluetoothSocket::SocketState::ConnectedState)
    {
        m_socket->write("2");
        qInfo() << "sent 2";
    }
}

void BluetoothController::setLampState(bool on)
{
    if (m_socket && m_socket->state() == QBluetoothSocket::SocketState::ConnectedState)
    {
        m_socket->write(on ? "1" : "0");
        qInfo() << (on ? "Sent: 1" : "Sent: 0");
    }
}

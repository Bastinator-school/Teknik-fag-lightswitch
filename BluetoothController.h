#pragma once

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QtBluetooth/QBluetoothAddress>
#include <QtBluetooth/QBluetoothSocket>
#include <QtBluetooth/QBluetoothUuid>

class QBluetoothDeviceInfo;
class QBluetoothServiceInfo;
class QBluetoothDeviceDiscoveryAgent;
class QBluetoothServiceDiscoveryAgent;

class BluetoothController : public QObject
{
    Q_OBJECT

public:
    explicit BluetoothController(QObject* parent = nullptr);

    void connect_to_lamp();
    void requestStatus();
    void setLampState(bool on);


signals:
    void connected();
    void disconnected();
    void errorOccurred(const QString& message);
    void statusChanged(bool on);
    void rawLineReceived(const QByteArray& line);

private slots:
    void onDeviceDiscovered(const QBluetoothDeviceInfo& device);
    void onServiceDiscovered(const QBluetoothServiceInfo& service);
    void onServiceDiscoveryFinished();
    void onSocketConnected();
    void onSocketError(QBluetoothSocket::SocketError error);
    void onSocketReadyRead();

private:

    QBluetoothDeviceDiscoveryAgent* m_deviceDiscoveryAgent;
    QBluetoothServiceDiscoveryAgent* m_serviceDiscoveryAgent;
    QBluetoothSocket* m_socket;
    QBluetoothAddress m_targetAddress;
    const QBluetoothUuid m_serialPortUuid;
    bool m_sawAnyService;
    bool m_sawSerialPortService;
    bool m_onOff;
};

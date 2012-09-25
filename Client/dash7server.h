#ifndef DASH7SERVER_H
#define DASH7SERVER_H

#include <QObject>
#include <QMutex>
#include <QCoreApplication>
#include "common.h"
#include "mpipemessage.h"
#include "filesystemmessages.h"
#include "agaidiapimessages.h"

class DASH7Server : public QObject
{
    Q_OBJECT

    Q_CLASSINFO("D-Bus Interface", "com.agaidi.DASH7Server")
    /// Network settings
    Q_PROPERTY(quint16 VID                  READ VID                    WRITE setVID)
    Q_PROPERTY(quint8 deviceSubnet          READ deviceSubnet           WRITE setDeviceSubnet)
    Q_PROPERTY(quint8 beaconSubnet          READ beaconSubnet           WRITE setBeaconSubnet)
    /// Active settings
    Q_PROPERTY(quint16 activeSettings       READ activeSettings         WRITE setActiveSettings)
    /// @todo create enums for some of these bitfields?
    Q_PROPERTY(quint8 activeScheduler       READ activeScheduler        WRITE setActiveScheduler)
    Q_PROPERTY(quint8 deviceClass           READ deviceClass            WRITE setDeviceClass)
    Q_PROPERTY(bool transfer345WayState     READ transfer345WayState    WRITE setTransfer345WayState)
    Q_PROPERTY(bool transfer2WayState       READ transfer2WayState      WRITE setTransfer2WayState)
    Q_PROPERTY(bool FECTX                   READ FECTX                  WRITE setFECTX)
    Q_PROPERTY(bool FECRX                   READ FECRX                  WRITE setFECRX)
    Q_PROPERTY(quint8 activeChannelClass    READ activeChannelClass     WRITE setActiveChannelClass)   /// @todo Is this a mutually exclusive bitfield?
    /// Default frame configuration bitfield
    Q_PROPERTY(quint8 defaultFrameConfig    READ defaultFrameConfig     WRITE setDefaultFrameConfig)
    Q_PROPERTY(bool listen                  READ listen                 WRITE setListen)
    Q_PROPERTY(bool dataLinkLayerSecurity   READ dataLinkLayerSecurity  WRITE setDataLinkLayerSecurity)
    Q_PROPERTY(bool useVID                  READ useVID                 WRITE setUseVID)
    Q_PROPERTY(bool networkLayerSecurity    READ networkLayerSecurity   WRITE setNetworkLayerSecurity)

    Q_PROPERTY(quint8 beaconRedundancy      READ beaconRedundancy       WRITE setBeaconRedundancy)
    Q_PROPERTY(quint16 holdScanSeriesCycles READ holdScanSeriesCycles   WRITE setHoldScanSeriesCycles)

    /// Device parameters
    Q_PROPERTY(quint64 UID                    READ UID WRITE setUID)
    /// Supported settings
    Q_PROPERTY(quint16 supportedSettings      READ supportedSettings)
    /// @todo create enums for some of these bitfields?
    Q_PROPERTY(quint8 supportedScheduler      READ supportedScheduler)
    Q_PROPERTY(quint8 supportedDeviceClasses  READ supportedDeviceClasses)
    Q_PROPERTY(bool transfer345WaySupported   READ transfer345WaySupported)
    Q_PROPERTY(bool transfer2WaySupported     READ transfer2WaySupported)
    Q_PROPERTY(bool FECTXSupported            READ FECTXSupported)
    Q_PROPERTY(bool FECRXSupported            READ FECRXSupported)
    Q_PROPERTY(quint8 supportedChannelClasses READ supportedChannelClasses)

    Q_PROPERTY(quint8 maxFrameLength        READ maxFrameLength)
    Q_PROPERTY(quint8 maxFramesPerPacket    READ maxFramesPerPacket)
    Q_PROPERTY(quint16 DLLSAvailableMethods READ DLLSAvailableMethods)
    Q_PROPERTY(quint16 NLSAvailableMethods  READ NLSAvailableMethods)
    Q_PROPERTY(quint16 totalISFBMemory      READ totalISFBMemory)
    Q_PROPERTY(quint16 availableISFBMemory  READ availableISFBMemory)
    Q_PROPERTY(quint16 totalISFSBMemory     READ totalISFSBMemory)
    Q_PROPERTY(quint16 availableISFSBMemory READ availableISFSBMemory)
    Q_PROPERTY(quint16 totalGFBMemory       READ totalGFBMemory)
    Q_PROPERTY(quint16 availableGFBMemory   READ availableGFBMemory)
    Q_PROPERTY(quint16 GFBFileSize          READ GFBFileSize)
    Q_PROPERTY(quint8 SessionStackDepth     READ SessionStackDepth)
    Q_PROPERTY(QString firmwareAndVersion   READ firmwareAndVersion)

    /// Channel configuration
    Q_PROPERTY(quint8 channelCount READ channelCount)

    /// Real time scheduler
    Q_PROPERTY(quint16 sleepScanSeriesSyncMask       READ sssSyncMask  WRITE setSSSSyncMask)
    Q_PROPERTY(quint16 sleepScanSeriesSyncValue      READ sssSyncValue WRITE setSSSSyncValue)
    Q_PROPERTY(quint16 holdScanSeriesSyncMask        READ hssSyncMask  WRITE setHSSSyncMask)
    Q_PROPERTY(quint16 holdScanSeriesSyncValue       READ hssSyncValue WRITE setHSSSyncValue)
    Q_PROPERTY(quint16 beaconTransmitSeriesSyncMask  READ btsSyncMask  WRITE setBTSSyncMask)
    Q_PROPERTY(quint16 beaconTransmitSeriesSyncValue READ btsSyncValue WRITE setBTSSyncValue)

    /// Sleep scan periods
    Q_PROPERTY(quint8 sleepScanChannelCount READ sleepScanChannelCount)

    /// Hold scan periods
    Q_PROPERTY(quint8 holdScanChannelCount  READ holdScanChannelCount)

    /// Beacon transmit periods
    Q_PROPERTY(quint8 holdScanChannelCount  READ holdScanChannelCount)

public:
    explicit DASH7Server(QObject *parent = 0);
    ~DASH7Server();

    /// Property methods
    /// Network settings
    quint16 VID() const;
    void setVID(const quint16 vid);
    quint8 deviceSubnet() const;
    void setDeviceSubnet(const quint8 subnet);
    quint8 beaconSubnet() const;
    void setBeaconSubnet(const quint8 subnet);
    /// Active settings
    quint16 activeSettings() const;
    void setActiveSettings(const quint16 activeSettings);
    quint8 activeScheduler() const;
    void setActiveScheduler(const quint8 scheduler);
    quint8 deviceClass() const;
    void setDeviceClass(const quint8 deviceClass);
    bool transfer345WayState() const;
    void setTransfer345WayState(const bool state);
    bool transfer2WayState() const;
    void setTransfer2WayState(const bool state);
    bool FECTX() const;
    void setFECTX(const bool state);
    bool FECRX() const;
    void setFECRX(const bool state);
    quint8 activeChannelClass() const;
    void setActiveChannelClass(const quint8 channelClass);
    /// Default frame configuration bitfield
    quint8 defaultFrameConfig() const;
    void setDefaultFrameConfig(const quint8 frameConfig);
    bool listen() const;
    void setListen(const bool state);
    bool dataLinkLayerSecurity() const;
    void setDataLinkLayerSecurity(const bool state);
    bool useVID() const;
    void setUseVID(const bool state);
    bool networkLayerSecurity() const;
    void setNetworkLayerSecurity(const bool state);

    quint8 beaconRedundancy() const;
    void setBeaconRedundancy(const quint8 redundancyValue);
    quint16 holdScanSeriesCycles() const;
    void setHoldScanSeriesCycles(const quint16 cycles);

    /// Device parameters
    quint64 UID() const;
    void setUID(const quint64 uid);
    /// Supported settings
    quint16 supportedSettings() const;
    quint8 supportedScheduler() const;
    quint8 supportedDeviceClasses() const;
    bool transfer345WaySupported() const;
    bool transfer2WaySupported() const;
    bool FECTXSupported() const;
    bool FECRXSupported() const;
    quint8 supportedChannelClasses() const;

    quint8 maxFrameLength() const;
    quint8 maxFramesPerPacket() const;
    quint16 DLLSAvailableMethods() const;
    quint16 NLSAvailableMethods() const;
    quint16 totalISFBMemory() const;
    quint16 availableISFBMemory() const;
    quint16 totalISFSBMemory() const;
    quint16 availableISFSBMemory() const;
    quint16 totalGFBMemory() const;
    quint16 availableGFBMemory() const;
    quint16 GFBFileSize() const;
    quint8 SessionStackDepth() const;
    QString firmwareAndVersion() const;

    /// Channel configuration
    quint8 channelCount();

    /// Real time scheduler
    /// @todo Add methods for getting and setting the whole ISF!
    quint16 sssSyncMask() const;
    void setSSSSyncMask(const quint16 mask);
    quint16 sssSyncValue() const;
    void setSSSSyncValue(const quint16 value);
    quint16 hssSyncMask() const;
    void setHSSSyncMask(const quint16 mask);
    quint16 hssSyncValue() const;
    void setHSSSyncValue(const quint16 value);
    quint16 btsSyncMask() const;
    void setBTSSyncMask(const quint16 mask);
    quint16 btsSyncValue() const;
    void setBTSSyncValue(const quint16 value);

    /// Sleep scan periods
    quint8 sleepScanChannelCount() const;

    /// Hold scan periods
    quint8 holdScanChannelCount() const;

    /// Beacon transmit periods
    quint8 beaconTransmitCount() const;

signals:
    void reserveMPipe(const QObject* commObject, int timeout, bool& reserved) const;
    void releaseMPipe(const QObject* commObject) const;

    void sendMessage(const QObject* sender, MPipeMessage& msg) const;

    void logEvent(const QString &event);

    /// Relays unwanted messages to the Controller
    void messageToController(const MPipeMessage& message) const;

public slots:
    /// Network settings
    bool networkSettings(quint16& vid, quint8& deviceSubnet, quint8& beaconSubnet, quint8& activeScheduler,
                         quint8& deviceClass, bool& transfer345WayState, bool& transfer2WayState, bool& FECTX,
                         bool& FECRX, quint8& activeChannelClass, bool& listen, bool& dataLinkLayerSecurity, bool& useVID,
                         bool& networkLayerSecurity, quint8& beaconRedundancy, quint16& holdScanSeriesCycles);
    bool setNetworkSettings(const quint16 vid, const quint8 deviceSubnet, const quint8 beaconSubnet, const quint8 activeScheduler,
                            const quint8 deviceClass, const bool transfer345WayState, const bool transfer2WayState,
                            const bool FECTX, const bool FECRX, const quint8 activeChannelClass, const bool listen,
                            const bool dataLinkLayerSecurity, const bool useVID, const bool networkLayerSecurity,
                            const quint8 beaconRedundancy, const quint16 holdScanSeriesCycles);

    /// Device parameters
    bool deviceParameters(quint64& uid, quint8& supportedScheduler,  quint8& supportedDeviceClasses,
                          bool& transfer345WayStateSupported,  bool& transfer2WayStateSupported,
                          bool& FECTXSupported, bool& FECRXSupported,  quint8& supportedChannelClasses,
                          quint8& maxFrameLength, quint8& maxFramesPerPacket,  quint16& DLLSAvailableMethods,
                          quint16& NLSAvailableMethods,  quint16& totalISFBMemory,  quint16& availableISFBMemory,
                          quint16& totalISFSBMemory, quint16& availableISFSBMemory,  quint16& totalGFBMemory,
                          quint16& availableGFBMemory,  quint16& GFBFileSize,  quint8& SessionStackDepth,
                          QString& firmwareAndVersion);

//    void setDeviceParameters(const quint64 uid, const quint8 supportedScheduler, const quint8 supportedDeviceClasses,
//                             const bool transfer345WayStateSupported, const bool transfer2WayStateSupported,
//                             const bool FECTXSupported, const bool FECRXSupported, const quint8 supportedChannelClasses,
//                             const quint8 maxFrameLength, const quint8 maxFramesPerPacket, const quint16 DLLSAvailableMethods,
//                             const quint16 NLSAvailableMethods, const quint16 totalISFBMemory, const quint16 availableISFBMemory,
//                             const quint16 totalISFSBMemory, const quint16 availableISFSBMemory, const quint16 totalGFBMemory,
//                             const quint16 availableGFBMemory, const quint16 GFBFileSize, const quint8 SessionStackDepth,
//                             const QString firmwareAndVersion);


    /// Channel configuration
    bool addChannel(const quint8 channelSpectrumID,
                    const bool autoscaleEnabled, const quint8 autoscaleID,
                    const bool txPowerLimitAutoscale, const quint8 txPowerLimit,
                    const quint8 linkQualityFilterLevel,
                    const bool CSRSSIAutoscale, const quint8 CSRSSILevel,
                    const bool CCARSSIAutoscale, const quint8 CCARSSILevel,
                    const quint8 regulatoryCode,
                    const quint8 txDutyCycle);
    bool editChannel(int index,
                     const quint8 channelSpectrumID,
                     const bool autoscaleEnabled, const quint8 autoscaleID,
                     const bool txPowerLimitAutoscale, const quint8 txPowerLimit,
                     const quint8 linkQualityFilterLevel,
                     const bool CSRSSIAutoscale, const quint8 CSRSSILevel,
                     const bool CCARSSIAutoscale, const quint8 CCARSSILevel,
                     const quint8 regulatoryCode,
                     const quint8 txDutyCycle);
    bool getChannel(int index,
                    quint8& channelSpectrumID,
                    bool& autoscaleEnabled, quint8& autoscaleID,
                    bool& txPowerLimitAutoscale, quint8& txPowerLimit,
                    quint8& linkQualityFilterLevel,
                    bool& CSRSSIAutoscale, quint8& CSRSSILevel,
                    bool& CCARSSIAutoscale, quint8& CCARSSILevel,
                    quint8& regulatoryCode,
                    quint8& txDutyCycle);
    bool removeChannel(int index);

    /// Sleep scan periods
    bool addSleepScanChannel(const quint8 channelID,
                             const bool foregroundScan,
                             const bool multiplier,
                             const quint8 timeout,
                             const quint16 nextScan);
    bool editSleepScanChannel(int index,
                              const quint8 channelID,
                              const bool foregroundScan,
                              const bool multiplier,
                              const quint8 timeout,
                              const quint16 nextScan);
    bool getSleepScanChannel(int index,
                             quint8& channelID,
                             bool& foregroundScan,
                             bool& multiplier,
                             quint8& timeout,
                             quint16& nextScan);
    bool removeSleepScanChannel(int index);

    /// Hold scan periods
    bool addHoldScanChannel(const quint8 channelID,
                            const bool foregroundScan,
                            const bool multiplier,
                            const quint8 timeout,
                            const quint16 nextScan);
    bool editHoldScanChannel(int index,
                             const quint8 channelID,
                             const bool foregroundScan,
                             const bool multiplier,
                             const quint8 timeout,
                             const quint16 nextScan);
    bool getHoldScanChannel(int index,
                            quint8& channelID,
                            bool& foregroundScan,
                            bool& multiplier,
                            quint8& timeout,
                            quint16& nextScan);
    bool removeHoldScanChannel(int index);


    /// Beacon transmit periods
    bool addBeaconTransmitChannel(const quint8 channelID,
                                  const bool useVID,
                                  const bool useNLS,
                                  const bool disableCSMA,
                                  const bool disableResponse,
                                  const bool useISFB,
                                  const quint8 maxReturnedBytes,
                                  const quint8 fileID,
                                  const quint16 offset,
                                  const quint16 nextBeacon);
    bool editBeaconTransmitChannel(int index,
                                   const quint8 channelID,
                                   const bool useVID,
                                   const bool useNLS,
                                   const bool disableCSMA,
                                   const bool disableResponse,
                                   const bool useISFB,
                                   const quint8 maxReturnedBytes,
                                   const quint8 fileID,
                                   const quint16 offset,
                                   const quint16 nextBeacon);
    bool getBeaconTransmitChannel(int index,
                                  quint8& channelID,
                                  bool& useVID,
                                  bool& useNLS,
                                  bool& disableCSMA,
                                  bool& disableResponse,
                                  bool& useISFB,
                                  quint8& maxReturnedBytes,
                                  quint8& fileID,
                                  quint16& offset,
                                  quint16& nextBeacon);
    bool removeBeaconTransmitChannel(int index);

    bool reset();
    bool reflash(/*Some parameters here?*/);

    /// Reserves the MPipe and reads the given amount of data from the given file to the QByteArray data and releases the MPipe afterwards
    /// Used through the DBUS
    bool readFromISF(quint8 fileID, quint16 offset, quint16 length, QByteArray& data) const;
    /// Reserves the MPipe and writes the given data to the given file and releases the MPipe afterwards
    /// Used through the DBUS
    bool writeToISF(quint8 fileID, quint16 offset, QByteArray &data) const;

    /// Creates a new ISF file
    /// Used through the DBUS
    bool createISF(quint8 fileID, quint8 permissions, quint16 length, quint16 alloc);

    /// Send Shell data to ISF
    /// Used to asynchronously send data in SC Case
    bool shellDataToSRAM(quint8 slot, quint8 sourcePort, quint8 destinationPort, const QByteArray &data);

private slots:
    /// Handles the received messages
    void messageHandler(const MPipeMessage& msg);
    /// Handles all error situations
    void errorHandler(Client::ErrorCode);

private:
    /// Reserves the MPipe and reads the given amount of data from the given file to the QByteArray data
    /// @note Does not release the MPipe!
    bool readData(quint8 fileID, quint16 offset, quint16 length, QByteArray& data) const;
    /// Reserves the MPipe and writes the given data to the given file
    /// @note Does not release the MPipe!
    bool writeData(quint8 fileID, quint16 offset, QByteArray &data) const;
    /// Reserves the MPipe and reads the header of the given file
    /// @note Does not release the MPipe!
    bool readHeader(quint8 fileID, quint8& permissions, quint16& length, quint16& alloc) const;

    MPipeMessage* m_responseMsg;
    QMutex*       m_responseMutex;
};

#endif // DASH7SERVER_H

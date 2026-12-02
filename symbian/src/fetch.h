#ifndef POGODA_FETCH_H
#define POGODA_FETCH_H

#include <e32base.h>
#include <es_sock.h>
#include <in_sock.h>
#include "weather.h"

enum TWeatherResult {
    EWeatherSuccess, EWeatherOffline, EWeatherBadKey, EWeatherBadResponse
};

class MWeatherObserver {
public:
    virtual void WeatherFinished(TWeatherResult result, const TWeather& weather) = 0;
};

class CWeatherFetch : public CActive {
public:
    static CWeatherFetch* NewL(MWeatherObserver& observer);
    ~CWeatherFetch();
    void Start(const TWeatherConfig& config);

private:
    CWeatherFetch(MWeatherObserver& observer);
    void RunL();
    void DoCancel();
    void Receive();
    void Finish(TWeatherResult result);
    void CloseRequest();
    TWeatherResult ParseBody(const TDesC8& body);
    static TInt Timeout(TAny* self);

    enum TStage { EIdle, EResolving, EConnecting, ESending, EReceiving };

    MWeatherObserver& iObserver;
    CPeriodic* iDeadline;
    HBufC8* iResponse;
    RSocketServ iServer;
    RHostResolver iResolver;
    RSocket iSocket;
    TNameEntry iHost;
    TBuf8<384> iRequest;
    TInetAddr iAddress;
    TBool iNumeric;
    TBuf8<768> iChunk;
    TSockXfrLength iReceived;
    TWeather iWeather;
    TStage iStage;
};

#endif

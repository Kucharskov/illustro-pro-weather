#ifndef POGODA_WEATHER_H
#define POGODA_WEATHER_H

#include <e32std.h>

class RFs;

struct TWeatherConfig {
    TBuf8<20> iLatitude;
    TBuf8<20> iLongitude;
    TBuf8<8> iLanguage;
    TBuf8<64> iAppId;
    TBuf8<64> iServer;
    TInt iPort;
    TBool iDemo;
    TBool iBacklight;
    TInt iNightStart;   // hour when the dim palette starts, 0-23
    TInt iNightEnd;     // hour when it ends; equal hours turn it off

    TBool IsNight(TInt hour) const;

    void SetDefaults();
    TInt Load(RFs& fs, const TDesC& path);
    void MakeRequest(TDes8& request) const;
};

struct TWeather {
    TBuf<128> iDescription;
    TInt iTemperature;
    TInt iFeelsLike;
    TInt iPressure;
    TInt iHumidity;
    TInt iWindTenths;
    TBuf<4> iIcon;      // OpenWeather icon code such as "01d", may be empty
    TInt iSunrise;      // minutes after local midnight at the location, -1 if unknown
    TInt iSunset;

    TInt Parse(const TDesC8& json);
    void SetDemo();
};

#endif

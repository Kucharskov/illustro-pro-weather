#ifndef POGODA_VIEW_H
#define POGODA_VIEW_H

#include <coecntrl.h>
#include <gdi.h>

class CFbsBitmap;
struct TWeather;

// Bitmap order in weather.mbm, written by tools/make-weather-icons.py: the
// KIconCount day icons first, then the same icons for the night palette.
enum TWeatherIcon {
    EIconClearDay, EIconClearNight, EIconFewDay, EIconFewNight, EIconClouds,
    EIconBroken, EIconShower, EIconRain, EIconThunder, EIconSnow, EIconMist,
    KIconCount
};

struct TDigitStyle {
    TInt iWidth;
    TInt iHeight;
    TInt iStroke;
    TBool iGhost;   // draw unlit segments in a dim colour
};

struct TPalette {
    TRgb iBack;
    TRgb iText;     // values, title, softkeys
    TRgb iLabel;    // row labels
    TRgb iDim;      // date, footer, secondary text
    TRgb iBar;      // the 1px separators and the active page dot
    TRgb iOff;      // unlit clock segments, inactive page dot
};

class CWeatherView : public CCoeControl {
public:
    enum TPage { EPageClock, EPageDetails, KPageCount };

    void ConstructL(const TRect& screen, const TDesC& iconFile);
    ~CWeatherView();

    void SetWeather(const TWeather* readings, const TDesC& footer);
    void SetNight(TBool night);
    void ChangePage(TInt step);

private:
    void Draw(const TRect& dirty) const;
    void DrawClockPage(CWindowGc& gc) const;
    void DrawDetailsPage(CWindowGc& gc) const;
    void DrawFrame(CWindowGc& gc) const;
    void DrawClock(CWindowGc& gc, const TTime& now, TInt top) const;
    void DrawDigit(CWindowGc& gc, const TDigitStyle& style, TInt digit, TInt x, TInt y) const;
    TInt DrawTemperature(CWindowGc& gc, const TInt* reading, TInt x, TInt y) const;
    void Row(CWindowGc& gc, const TDesC& label, const TDesC& value, TInt baseline) const;
    void Bar(CWindowGc& gc, TInt y) const;
    void Center(CWindowGc& gc, const CFont& font, const TDesC& text, TInt baseline) const;
    void Fit(const CFont& font, TDes& text, TInt width) const;
    const CFbsBitmap* Icon() const;

    const TWeather* iReadings;
    TBuf<48> iFooter;
    TPalette iPalette;
    TBool iNight;
    TInt iPage;
    CFbsBitmap* iIcons[2 * KIconCount];
};

#endif

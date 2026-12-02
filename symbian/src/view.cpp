#include "view.h"

#include <eikenv.h>
#include <fbs.h>

#include "weather.h"

namespace {

const TInt KMargin = 10;

_LIT(KTrimMark, "\x2026");
_LIT(KNotAvailable, "N/A");
_LIT(KTitle, "POGODA");
_LIT(KRefresh, "Od\x015b" L"wie\x017c");
_LIT(KExit, "Wyj\x015b" L"cie");
_LIT(KPressure, "Ci\x015b" L"nienie");
_LIT(KHumidity, "Wilgotno\x015b\x0107");
_LIT(KFeelsLike, "odczuwalna");
_LIT(KSunrise, "Wsch\x00f3" L"d");
_LIT(KSunset, "Zach\x00f3" L"d");
_LIT(KTemperatureValue, "%d\x00b0 (~%d\x00b0)");

// No arrays of pointers or objects with constructors here: an EKA1 app is a
// DLL and may not have writable static data.
TPtrC DayName(TInt day, TBool shortForm) {
    if (shortForm) {
        switch (day) {
        case 0: return TPtrC(_S("pon."));
        case 1: return TPtrC(_S("wt."));
        case 2: return TPtrC(_S("\x015b" L"r."));
        case 3: return TPtrC(_S("czw."));
        case 4: return TPtrC(_S("pt."));
        case 5: return TPtrC(_S("sob."));
        default: return TPtrC(_S("niedz."));
        }
    }
    switch (day) {
    case 0: return TPtrC(_S("poniedzia\x0142" L"ek"));
    case 1: return TPtrC(_S("wtorek"));
    case 2: return TPtrC(_S("\x015b" L"roda"));
    case 3: return TPtrC(_S("czwartek"));
    case 4: return TPtrC(_S("pi\x0105" L"tek"));
    case 5: return TPtrC(_S("sobota"));
    default: return TPtrC(_S("niedziela"));
    }
}

TPtrC MonthName(TInt month) {
    switch (month) {
    case 0: return TPtrC(_S("stycznia"));
    case 1: return TPtrC(_S("lutego"));
    case 2: return TPtrC(_S("marca"));
    case 3: return TPtrC(_S("kwietnia"));
    case 4: return TPtrC(_S("maja"));
    case 5: return TPtrC(_S("czerwca"));
    case 6: return TPtrC(_S("lipca"));
    case 7: return TPtrC(_S("sierpnia"));
    case 8: return TPtrC(_S("wrze\x015b" L"nia"));
    case 9: return TPtrC(_S("pa\x017a" L"dziernika"));
    case 10: return TPtrC(_S("listopada"));
    default: return TPtrC(_S("grudnia"));
    }
}

// Big clock digits with dim unlit segments, smaller temperature digits
// without them.
const TDigitStyle KClockDigits = { 30, 46, 6, ETrue };
const TDigitStyle KTemperatureDigits = { 16, 28, 4, EFalse };

// Segments a-g as bits: a top, b top right, c bottom right, d bottom,
// e bottom left, f top left, g middle.
const TUint8 KSegments[] = {
    0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f
};

TPalette MakePalette(TBool night) {
    TPalette palette;
    if (night) {
        // Dark red on black: readable from the pillow, not a reading lamp.
        palette.iBack = TRgb(0, 0, 0);
        palette.iText = TRgb(150, 40, 30);
        palette.iLabel = TRgb(120, 32, 24);
        palette.iDim = TRgb(92, 25, 18);
        palette.iBar = TRgb(70, 16, 12);
        palette.iOff = TRgb(22, 6, 5);
    } else {
        palette.iBack = TRgb(19, 23, 30);
        palette.iText = TRgb(238, 240, 244);
        palette.iLabel = TRgb(211, 217, 226);
        palette.iDim = TRgb(150, 163, 180);
        palette.iBar = TRgb(7, 101, 238);
        palette.iOff = TRgb(34, 41, 54);
    }
    return palette;
}

TInt IconIndex(const TDesC& code) {
    if (code.Length() != 3) return KErrNotFound;
    const TBool night = code[2] == 'n';
    const TPtrC group(code.Left(2));
    if (group == _L("01")) return night ? EIconClearNight : EIconClearDay;
    if (group == _L("02")) return night ? EIconFewNight : EIconFewDay;
    if (group == _L("03")) return EIconClouds;
    if (group == _L("04")) return EIconBroken;
    if (group == _L("09")) return EIconShower;
    if (group == _L("10")) return EIconRain;
    if (group == _L("11")) return EIconThunder;
    if (group == _L("13")) return EIconSnow;
    if (group == _L("50")) return EIconMist;
    return KErrNotFound;
}

// One tapered LCD segment drawn with 1px rectangles so the result is the
// same on every graphics driver. The centre line runs from (x0,y0) to
// (x1,y1), horizontally or vertically.
void Segment(CWindowGc& gc, TInt stroke, TInt x0, TInt y0, TInt x1, TInt y1) {
    const TBool horizontal = y0 == y1;
    for (TInt i = 0; i < stroke; ++i) {
        const TInt offset = 2 * i + 1 - stroke;
        const TInt inset = ((offset < 0 ? -offset : offset) + 1) / 2;
        const TInt across = i - stroke / 2;
        if (horizontal) {
            gc.DrawRect(TRect(x0 + inset, y0 + across, x1 - inset + 1, y0 + across + 1));
        } else {
            gc.DrawRect(TRect(x0 + across, y0 + inset, x0 + across + 1, y1 - inset + 1));
        }
    }
}

} // namespace

void CWeatherView::ConstructL(const TRect& screen, const TDesC& iconFile) {
    CreateWindowL();
    SetRect(screen);
    iPalette = MakePalette(EFalse);
    for (TInt i = 0; i < 2 * KIconCount; ++i) {
        CFbsBitmap* bitmap = new (ELeave) CFbsBitmap;
        if (bitmap->Load(iconFile, i) == KErrNone) {
            iIcons[i] = bitmap;
        } else {
            delete bitmap;
        }
    }
    ActivateL();
}

CWeatherView::~CWeatherView() {
    for (TInt i = 0; i < 2 * KIconCount; ++i) delete iIcons[i];
}

void CWeatherView::SetWeather(const TWeather* readings, const TDesC& footer) {
    iReadings = readings;
    iFooter.Copy(footer.Left(iFooter.MaxLength()));
    DrawNow();
}

void CWeatherView::SetNight(TBool night) {
    if (night == iNight) return;
    iNight = night;
    iPalette = MakePalette(night);
    DrawNow();
}

void CWeatherView::ChangePage(TInt step) {
    iPage = (iPage + step + KPageCount) % KPageCount;
    DrawNow();
}

void CWeatherView::Draw(const TRect& /*dirty*/) const {
    CWindowGc& gc = SystemGc();
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(iPalette.iBack);
    gc.Clear();
    gc.SetBrushStyle(CGraphicsContext::ENullBrush);
    if (iPage == EPageClock) DrawClockPage(gc);
    else DrawDetailsPage(gc);
    DrawFrame(gc);
}

const CFbsBitmap* CWeatherView::Icon() const {
    if (!iReadings) return 0;
    const TInt index = IconIndex(iReadings->iIcon);
    if (index < 0) return 0;
    return iIcons[index + (iNight ? KIconCount : 0)];
}

void CWeatherView::DrawClockPage(CWindowGc& gc) const {
    const CFont& small = *iEikonEnv->AnnotationFont();
    const CFont& normal = *iEikonEnv->NormalFont();
    const TInt width = Size().iWidth;

    TTime now;
    now.HomeTime();
    DrawClock(gc, now, 10);

    const TDateTime date = now.DateTime();
    // "poniedziałek, 30 października" is too wide; use "pon." then.
    TBuf<40> dateLine;
    const TPtrC month(MonthName(date.Month()));
    for (TInt shortForm = 0; shortForm < 2; ++shortForm) {
        const TPtrC day(DayName(now.DayNoInWeek(), shortForm));
        dateLine.Format(_L("%S, %d %S"), &day, date.Day() + 1, &month);
        if (small.TextWidthInPixels(dateLine) <= width - 2 * KMargin) break;
    }
    gc.SetPenColor(iPalette.iDim);
    gc.UseFont(&small);
    Center(gc, small, dateLine, 73);
    gc.DiscardFont();
    Bar(gc, 82);

    // Icon and temperature between the two bars.
    const CFbsBitmap* icon = Icon();
    TInt textLeft = KMargin;
    if (icon) {
        gc.BitBlt(TPoint(KMargin, 89), icon);
        textLeft = KMargin + 32 + 8;
    }
    DrawTemperature(gc, iReadings ? &iReadings->iTemperature : 0, textLeft, 91);

    // Humidity and wind on the right; their units make labels unnecessary.
    if (iReadings) {
        TBuf<16> humidity, wind;
        humidity.Format(_L("%d%%"), iReadings->iHumidity);
        wind.Format(_L("%d,%d m/s"), iReadings->iWindTenths / 10, iReadings->iWindTenths % 10);
        const TInt right = width - KMargin;
        gc.SetPenColor(iPalette.iLabel);
        gc.UseFont(&normal);
        gc.DrawText(humidity, TPoint(right - normal.TextWidthInPixels(humidity), 102));
        gc.DrawText(wind, TPoint(right - normal.TextWidthInPixels(wind), 118));
        gc.DiscardFont();
    }
    Bar(gc, 129);

    TBuf<132> status;
    if (iReadings) status.Copy(iReadings->iDescription);
    else status.Copy(KNotAvailable);
    const CFont* font = &normal;
    if (normal.TextWidthInPixels(status) > width - 2 * KMargin) font = &small;
    Fit(*font, status, width - 2 * KMargin);
    gc.SetPenColor(iPalette.iText);
    gc.UseFont(font);
    Center(gc, *font, status, 145);
    gc.DiscardFont();

    if (iReadings) {
        TBuf<32> feels;
        feels.Format(_L("%S %d\x00b0"), &KFeelsLike, iReadings->iFeelsLike);
        gc.SetPenColor(iPalette.iDim);
        gc.UseFont(&small);
        Center(gc, small, feels, 158);
        gc.DiscardFont();
    }
    Bar(gc, 164);
}

void CWeatherView::DrawDetailsPage(CWindowGc& gc) const {
    const CFont& title = *iEikonEnv->TitleFont();

    gc.SetPenColor(iPalette.iText);
    gc.UseFont(&title);
    Center(gc, title, KTitle, 20);
    gc.DiscardFont();

    TBuf<32> temp, pressure, humidity, wind;
    TPtrC description;
    if (iReadings) {
        description.Set(iReadings->iDescription);
        temp.Format(KTemperatureValue, iReadings->iTemperature, iReadings->iFeelsLike);
        pressure.Format(_L("%d hPa"), iReadings->iPressure);
        humidity.Format(_L("%d%%"), iReadings->iHumidity);
        wind.Format(_L("%d,%d m/s"), iReadings->iWindTenths / 10, iReadings->iWindTenths % 10);
    }
    TBuf<8> rise, set;
    if (iReadings && iReadings->iSunrise >= 0) {
        rise.Format(_L("%02d:%02d"), iReadings->iSunrise / 60, iReadings->iSunrise % 60);
        set.Format(_L("%02d:%02d"), iReadings->iSunset / 60, iReadings->iSunset % 60);
    }
    Row(gc, _L("Status"), description, 39);
    Row(gc, _L("Temperatura"), temp, 59);
    Row(gc, KPressure, pressure, 79);
    Row(gc, KHumidity, humidity, 99);
    Row(gc, _L("Wiatr"), wind, 119);
    Row(gc, KSunrise, rise, 139);
    Row(gc, KSunset, set, 159);
}

// Footer, page dots and softkey labels shared by both pages.
void CWeatherView::DrawFrame(CWindowGc& gc) const {
    const CFont& small = *iEikonEnv->AnnotationFont();
    const CFont& normal = *iEikonEnv->NormalFont();
    const TInt width = Size().iWidth;

    gc.SetPenColor(iPalette.iDim);
    gc.UseFont(&small);
    Center(gc, small, iFooter, 180);
    gc.DiscardFont();

    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    for (TInt page = 0; page < KPageCount; ++page) {
        const TInt x = width / 2 - 6 + page * 8;
        gc.SetBrushColor(page == iPage ? iPalette.iBar : iPalette.iOff);
        gc.DrawRect(TRect(x, 194, x + 4, 198));
    }
    gc.SetBrushStyle(CGraphicsContext::ENullBrush);
    gc.SetPenStyle(CGraphicsContext::ESolidPen);

    gc.SetPenColor(iPalette.iText);
    gc.UseFont(&normal);
    gc.DrawText(KRefresh, TPoint(KMargin, 201));
    gc.DrawText(KExit, TPoint(width - KMargin - normal.TextWidthInPixels(KExit), 201));
    gc.DiscardFont();
}

void CWeatherView::DrawClock(CWindowGc& gc, const TTime& now, TInt top) const {
    const TDateTime time = now.DateTime();
    const TInt pairGap = 6;
    const TInt colon = 18;
    const TDigitStyle& style = KClockDigits;
    const TInt total = 4 * style.iWidth + 2 * pairGap + colon;
    TInt x = (Size().iWidth - total) / 2;

    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    DrawDigit(gc, style, time.Hour() / 10, x, top);
    DrawDigit(gc, style, time.Hour() % 10, x + style.iWidth + pairGap, top);
    x += 2 * style.iWidth + pairGap;
    gc.SetBrushColor(iPalette.iText);
    const TInt dot = style.iStroke - 1;
    const TInt dotX = x + (colon - dot) / 2;
    gc.DrawRect(TRect(TPoint(dotX, top + style.iHeight / 3 - dot / 2), TSize(dot, dot)));
    gc.DrawRect(TRect(TPoint(dotX, top + 2 * style.iHeight / 3 - dot / 2 + 1), TSize(dot, dot)));
    x += colon;
    DrawDigit(gc, style, time.Minute() / 10, x, top);
    DrawDigit(gc, style, time.Minute() % 10, x + style.iWidth + pairGap, top);
    gc.SetBrushStyle(CGraphicsContext::ENullBrush);
    gc.SetPenStyle(CGraphicsContext::ESolidPen);
}

void CWeatherView::DrawDigit(CWindowGc& gc, const TDigitStyle& style, TInt digit,
                             TInt x, TInt y) const {
    const TInt stroke = style.iStroke;
    const TInt half = stroke / 2;
    const TInt left = x + half;
    const TInt right = x + style.iWidth - half;
    const TInt topLine = y + half;
    const TInt middle = y + style.iHeight / 2;
    const TInt bottom = y + style.iHeight - half;
    const TUint lit = digit < 0 ? 0x40 : KSegments[digit];  // -1 draws a minus
    for (TInt segment = 0; segment < 7; ++segment) {
        if (lit & (1 << segment)) gc.SetBrushColor(iPalette.iText);
        else if (style.iGhost) gc.SetBrushColor(iPalette.iOff);
        else continue;
        switch (segment) {
        case 0: Segment(gc, stroke, left, topLine, right, topLine); break;
        case 1: Segment(gc, stroke, right, topLine, right, middle); break;
        case 2: Segment(gc, stroke, right, middle, right, bottom); break;
        case 3: Segment(gc, stroke, left, bottom, right, bottom); break;
        case 4: Segment(gc, stroke, left, middle, left, bottom); break;
        case 5: Segment(gc, stroke, left, topLine, left, middle); break;
        default: Segment(gc, stroke, left, middle, right, middle); break;
        }
    }
}

// Temperature in segment digits with a degree mark, "--" without a
// reading; returns the width.
TInt CWeatherView::DrawTemperature(CWindowGc& gc, const TInt* reading, TInt x, TInt y) const {
    const TDigitStyle& style = KTemperatureDigits;
    const TInt gap = 3;
    const TInt start = x;
    const TInt middle = y + style.iHeight / 2;
    const TRect dash(0, middle - style.iStroke / 2, 9, middle + style.iStroke / 2);
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(iPalette.iText);
    TInt value = reading ? *reading : 0;
    const TInt dashes = !reading ? 2 : (value < 0 ? 1 : 0);
    for (TInt i = 0; i < dashes; ++i) {
        // A minus is a plain bar, narrower than a digit.
        TRect bar(dash);
        bar.Move(x, 0);
        gc.DrawRect(bar);
        x += dash.Width() + gap;
    }
    if (value < 0) value = -value;
    // Without unlit segments a "1" would leave a hole on its left, so it
    // only takes the width of its stroke.
    const TInt digits[] = { value / 10 % 10, value % 10 };
    for (TInt i = value >= 10 ? 0 : 1; reading && i < 2; ++i) {
        const TInt shift = digits[i] == 1 ? style.iWidth - style.iStroke : 0;
        DrawDigit(gc, style, digits[i], x - shift, y);
        x += style.iWidth - shift + gap;
    }
    // Degree mark: a small hollow square.
    gc.SetBrushColor(iPalette.iText);
    const TInt size = 7;
    const TInt line = 2;
    gc.DrawRect(TRect(x, y, x + size, y + line));
    gc.DrawRect(TRect(x, y + size - line, x + size, y + size));
    gc.DrawRect(TRect(x, y, x + line, y + size));
    gc.DrawRect(TRect(x + size - line, y, x + size, y + size));
    gc.SetBrushStyle(CGraphicsContext::ENullBrush);
    gc.SetPenStyle(CGraphicsContext::ESolidPen);
    return x + size - start;
}

// Label on the left in the small bold font, value right-aligned in the
// normal font. A value that does not fit drops to the small font and, if it
// still does not fit, is cut with an ellipsis.
void CWeatherView::Row(CWindowGc& gc, const TDesC& label, const TDesC& value,
                       TInt baseline) const {
    const CFont& small = *iEikonEnv->AnnotationFont();
    const CFont& normal = *iEikonEnv->NormalFont();
    const TInt right = Size().iWidth - KMargin;
    gc.SetPenColor(iPalette.iLabel);
    gc.UseFont(&small);
    gc.DrawText(label, TPoint(KMargin, baseline));
    gc.DiscardFont();

    const TInt available = right - KMargin - small.TextWidthInPixels(label) - 6;
    TBuf<132> shown;
    shown.Copy(value.Length() ? value : KNotAvailable());
    const CFont& font = normal.TextWidthInPixels(shown) <= available ? normal : small;
    Fit(font, shown, available);
    gc.SetPenColor(iPalette.iText);
    gc.UseFont(&font);
    gc.DrawText(shown, TPoint(right - font.TextWidthInPixels(shown), baseline));
    gc.DiscardFont();
    Bar(gc, baseline + 5);
}

void CWeatherView::Bar(CWindowGc& gc, TInt y) const {
    gc.SetPenColor(iPalette.iBar);
    gc.DrawLine(TPoint(KMargin, y), TPoint(Size().iWidth - KMargin, y));
}

void CWeatherView::Center(CWindowGc& gc, const CFont& font, const TDesC& text,
                          TInt baseline) const {
    gc.DrawText(text, TPoint((Size().iWidth - font.TextWidthInPixels(text)) / 2, baseline));
}

void CWeatherView::Fit(const CFont& font, TDes& text, TInt width) const {
    if (font.TextWidthInPixels(text) <= width) return;
    TInt count = font.TextCount(text, Max(0, width - font.TextWidthInPixels(KTrimMark)));
    if (count > 0 && text[count - 1] >= 0xd800 && text[count - 1] <= 0xdbff) --count;
    text.SetLength(count);
    text.TrimRight();
    text.Append(KTrimMark);
}

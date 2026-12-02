#include <eikapp.h>
#include <eikappui.h>
#include <eikdoc.h>
#include <eikenv.h>
#include <eikon.hrh>

#include "fetch.h"
#include "view.h"

namespace {

const TInt KRefreshMicros = 30 * 60 * 1000000;
// Comfortably below the shortest backlight timeout the phone offers.
const TInt KKeepAwakeMicros = 5 * 1000000;
_LIT(KLoading, "Pobieranie\x2026");
_LIT(KOffline, "Brak po\x0142\x0105" L"czenia");
_LIT(KConfigError, "Sprawd\x017a" L" pogoda.ini");
_LIT(KBadKey, "B\x0142\x0105" L"d klucza");
_LIT(KBadResponse, "B\x0142\x0105" L"d danych");
_LIT(KDemo, "Demo");

class MMinuteObserver {
public:
    virtual void MinuteChanged() = 0;
};

// Fires at the start of every minute, so the clock costs one wake-up a
// minute instead of polling.
class CMinuteTimer : public CTimer {
public:
    static CMinuteTimer* NewL(MMinuteObserver& observer) {
        CMinuteTimer* self = new (ELeave) CMinuteTimer(observer);
        CleanupStack::PushL(self);
        self->ConstructL();
        CleanupStack::Pop(self);
        return self;
    }

    void Start() {
        Cancel();
        TTime now;
        now.HomeTime();
        TDateTime time = now.DateTime();
        time.SetSecond(0);
        time.SetMicroSecond(0);
        TTime next(time);
        next += TTimeIntervalMinutes(1);
        At(next);
    }

private:
    CMinuteTimer(MMinuteObserver& observer)
        : CTimer(EPriorityStandard), iObserver(observer) {
        CActiveScheduler::Add(this);
    }

    // KErrAbort means the user changed the clock; redraw and re-arm anyway.
    void RunL() {
        Start();
        iObserver.MinuteChanged();
    }

    MMinuteObserver& iObserver;
};

class CWeatherAppUi : public CEikAppUi, private MWeatherObserver, private MMinuteObserver {
public:
    void ConstructL() {
        BaseConstructL(ENoAppResourceFile | ENoScreenFurniture);
        TFileName folder(Application()->AppFullName());
        folder.SetLength(folder.LocateReverse('\\') + 1);
        iConfigPath = folder;
        iConfigPath.Append(_L("pogoda.ini"));
        TFileName icons(folder);
        icons.Append(_L("weather.mbm"));

        iView = new (ELeave) CWeatherView;
        iView->ConstructL(TRect(iEikonEnv->ScreenDevice()->SizeInPixels()), icons);
        iFetch = CWeatherFetch::NewL(*this);
        iRefresh = CPeriodic::NewL(CActive::EPriorityLow);
        iRefresh->Start(KRefreshMicros, KRefreshMicros, TCallBack(RefreshTimer, this));
        iKeepAwake = CPeriodic::NewL(CActive::EPriorityIdle);
        iMinute = CMinuteTimer::NewL(*this);
        iMinute->Start();
        iForeground = ETrue;
        Refresh();
    }

    ~CWeatherAppUi() {
        delete iMinute;
        delete iKeepAwake;
        delete iRefresh;
        delete iFetch;
        delete iView;
    }

private:
    void HandleCommandL(TInt command) {
        if (command == EEikCmdExit) Exit();
    }

    TKeyResponse HandleKeyEventL(const TKeyEvent& key, TEventCode type) {
        if (type != EEventKey) return EKeyWasNotConsumed;
        switch (key.iCode) {
        case EKeyDevice1:
        case EKeyEscape:
            Exit();
            return EKeyWasConsumed;
        case EKeyDevice0:
        case EKeyDevice3:
            Refresh();
            return EKeyWasConsumed;
        case EKeyLeftArrow:
            iView->ChangePage(-1);
            return EKeyWasConsumed;
        case EKeyRightArrow:
            iView->ChangePage(1);
            return EKeyWasConsumed;
        default:
            return EKeyWasNotConsumed;
        }
    }

    // In the background the clock and the backlight keep-alive stop; the
    // 30-minute refresh keeps running so the data is fresh on return.
    void HandleForegroundEventL(TBool foreground) {
        CEikAppUi::HandleForegroundEventL(foreground);
        iForeground = foreground;
        if (foreground) {
            iMinute->Start();
            MinuteChanged();
        } else {
            iMinute->Cancel();
        }
        UpdateKeepAwake();
    }

    void MinuteChanged() {
        TTime now;
        now.HomeTime();
        iView->SetNight(iConfig.IsNight(now.DateTime().Hour()));
        iView->DrawNow();
    }

    void UpdateKeepAwake() {
        const TBool wanted = iForeground && iConfig.iBacklight;
        if (wanted && !iKeepAwake->IsActive()) {
            User::ResetInactivityTime();
            iKeepAwake->Start(KKeepAwakeMicros, KKeepAwakeMicros, TCallBack(KeepAwake, this));
        } else if (!wanted) {
            iKeepAwake->Cancel();
        }
    }

    static TInt KeepAwake(TAny*) {
        User::ResetInactivityTime();
        return 0;
    }

    void Refresh() {
        if (iFetching) return;
        TWeatherConfig config;
        const TInt error = config.Load(iEikonEnv->FsSession(), iConfigPath);
        if (error == KErrNone) iConfig = config;
        else iConfig.SetDefaults();
        UpdateKeepAwake();
        MinuteChanged();
        if (error != KErrNone) {
            Show(KConfigError);
            return;
        }
        if (iConfig.iDemo) {
            iDemo.SetDemo();
            iView->SetWeather(&iDemo, KDemo);
            return;
        }
        iFetching = ETrue;
        Show(KLoading);
        iFetch->Start(iConfig);
    }

    static TInt RefreshTimer(TAny* self) {
        static_cast<CWeatherAppUi*>(self)->Refresh();
        return 0;
    }

    void Show(const TDesC& state) {
        iView->SetWeather(iHasWeather ? &iLastWeather : 0, state);
    }

    void WeatherFinished(TWeatherResult result, const TWeather& weather) {
        iFetching = EFalse;
        switch (result) {
        case EWeatherSuccess: {
            iLastWeather = weather;
            iHasWeather = ETrue;
            TTime now;
            now.HomeTime();
            const TDateTime time = now.DateTime();
            TBuf<24> updated;
            updated.Format(_L("Aktualizacja %02d:%02d"), time.Hour(), time.Minute());
            Show(updated);
            break;
        }
        case EWeatherOffline: Show(KOffline); break;
        case EWeatherBadKey: Show(KBadKey); break;
        case EWeatherBadResponse: Show(KBadResponse); break;
        }
    }

    CWeatherView* iView;
    CWeatherFetch* iFetch;
    CPeriodic* iRefresh;
    CPeriodic* iKeepAwake;
    CMinuteTimer* iMinute;
    TFileName iConfigPath;
    TWeatherConfig iConfig;
    TWeather iLastWeather;
    TWeather iDemo;
    TBool iFetching;
    TBool iHasWeather;
    TBool iForeground;
};

class CWeatherDocument : public CEikDocument {
public:
    CWeatherDocument(CEikApplication& app) : CEikDocument(app) {}
private:
    CEikAppUi* CreateAppUiL() {
        return new (ELeave) CWeatherAppUi;
    }
};

class CWeatherApplication : public CEikApplication {
private:
    TUid AppDllUid() const { return TUid::Uid(WEATHER_UID); }

    CApaDocument* CreateDocumentL() {
        return new (ELeave) CWeatherDocument(*this);
    }
};

} // namespace

EXPORT_C CApaApplication* NewApplication() {
    return new CWeatherApplication;
}

GLDEF_C TInt E32Dll(TDllReason) {
    return KErrNone;
}

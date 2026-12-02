#include "fetch.h"

namespace {

const TInt KResponseLimit = 8192;
const TInt KTimeoutMicros = 20000000;

// A complete response has a length or ends when the server closes the socket.
TInt HttpBody(const TDesC8& response, TBool closed, TPtrC8& body) {
    const TInt boundary = response.Find(_L8("\r\n\r\n"));
    if (boundary == KErrNotFound) return closed ? KErrCorrupt : KRequestPending;

    const TInt statusEnd = response.Find(_L8("\r\n"));
    const TPtrC8 status(response.Left(statusEnd));
    if (status.Length() < 12 ||
        (status.Left(9) != _L8("HTTP/1.0 ") && status.Left(9) != _L8("HTTP/1.1 ")) ||
        (status.Length() > 12 && status[12] != ' ')) {
        return KErrCorrupt;
    }
    const TPtrC8 code(status.Mid(9, 3));
    if (code == _L8("401")) return KErrAccessDenied;
    if (code != _L8("200")) return KErrCorrupt;

    TInt length = KErrNotFound;
    TInt offset = statusEnd + 2;
    while (offset < boundary) {
        const TPtrC8 rest(response.Mid(offset, boundary - offset));
        TInt end = rest.Find(_L8("\r\n"));
        if (end == KErrNotFound) end = rest.Length();
        const TPtrC8 line(rest.Left(end));
        const TInt colon = line.Locate(':');
        if (colon < 1) return KErrCorrupt;
        const TPtrC8 name(line.Left(colon));
        TLex8 value(line.Mid(colon + 1));
        value.SkipSpace();
        if (name.CompareF(_L8("Transfer-Encoding")) == 0) return KErrNotSupported;
        if (name.CompareF(_L8("Content-Length")) == 0) {
            TInt declared = 0;
            if (value.Val(declared) != KErrNone || declared <= 0 ||
                declared > KResponseLimit - boundary - 4 ||
                (length != KErrNotFound && length != declared)) {
                return KErrCorrupt;
            }
            value.SkipSpace();
            if (!value.Eos()) return KErrCorrupt;
            length = declared;
        }
        offset += end + 2;
    }

    body.Set(response.Mid(boundary + 4));
    if (length == KErrNotFound) return closed ? KErrNone : KRequestPending;
    if (body.Length() < length) return closed ? KErrCorrupt : KRequestPending;
    if (body.Length() != length) return KErrCorrupt;
    return KErrNone;
}

} // namespace

CWeatherFetch::CWeatherFetch(MWeatherObserver& observer)
    : CActive(EPriorityStandard), iObserver(observer), iDeadline(0),
      iResponse(0), iStage(EIdle) {
    CActiveScheduler::Add(this);
}

CWeatherFetch* CWeatherFetch::NewL(MWeatherObserver& observer) {
    CWeatherFetch* self = new (ELeave) CWeatherFetch(observer);
    CleanupStack::PushL(self);
    self->iDeadline = CPeriodic::NewL(EPriorityHigh);
    self->iResponse = HBufC8::NewL(KResponseLimit);
    CleanupStack::Pop(self);
    return self;
}

CWeatherFetch::~CWeatherFetch() {
    Cancel();
    delete iDeadline;
    delete iResponse;
    CloseRequest();
}

void CWeatherFetch::Start(const TWeatherConfig& config) {
    if (iStage != EIdle) return;
    if (!config.iAppId.Length()) {
        Finish(EWeatherBadKey);
        return;
    }
    config.MakeRequest(iRequest);
    iResponse->Des().Zero();
    TBuf<64> host;
    host.Copy(config.iServer);
    iNumeric = iAddress.Input(host) == KErrNone;
    iAddress.SetPort(config.iPort);
    // Symbian 6.1 has no RConnection: the first socket operation makes the
    // socket server start the phone's default internet access point.
    TInt error = iServer.Connect();
    if (error == KErrNone && !iNumeric) {
        error = iResolver.Open(iServer, KAfInet, KProtocolInetUdp);
    }
    if (error != KErrNone) {
        Finish(EWeatherOffline);
        return;
    }
    iStage = EResolving;
    if (iNumeric) {
        iStatus = KRequestPending;
        SetActive();
        TRequestStatus* status = &iStatus;
        User::RequestComplete(status, KErrNone);
    } else {
        iResolver.GetByName(host, iHost, iStatus);
        SetActive();
    }
    iDeadline->Start(KTimeoutMicros, KTimeoutMicros, TCallBack(Timeout, this));
}

void CWeatherFetch::RunL() {
    const TInt error = iStatus.Int();
    if (error != KErrNone && !(iStage == EReceiving && error == KErrEof)) {
        Finish(EWeatherOffline);
        return;
    }
    switch (iStage) {
    case EResolving: {
        if (!iNumeric) {
            const TUint port = iAddress.Port();
            iAddress = TInetAddr::Cast(iHost().iAddr);
            iAddress.SetPort(port);
            iResolver.Close();
        }
        if (iSocket.Open(iServer, KAfInet, KSockStream, KProtocolInetTcp) != KErrNone) {
            Finish(EWeatherOffline);
            return;
        }
        iStage = EConnecting;
        iSocket.Connect(iAddress, iStatus);
        SetActive();
        break;
    }
    case EConnecting:
        iStage = ESending;
        iSocket.Send(iRequest, 0, iStatus);
        SetActive();
        break;
    case ESending:
        Receive();
        break;
    case EReceiving: {
        TPtr8 response(iResponse->Des());
        if (iChunk.Length() > response.MaxLength() - response.Length()) {
            Finish(EWeatherBadResponse);
            return;
        }
        response.Append(iChunk);
        TPtrC8 body;
        const TInt http = HttpBody(response, error == KErrEof || !iChunk.Length(), body);
        if (http == KRequestPending) Receive();
        else if (http == KErrNone) Finish(ParseBody(body));
        else Finish(http == KErrAccessDenied ? EWeatherBadKey : EWeatherBadResponse);
        break;
    }
    case EIdle:
        break;
    }
}

void CWeatherFetch::Receive() {
    iStage = EReceiving;
    iChunk.Zero();
    iSocket.RecvOneOrMore(iChunk, 0, iStatus, iReceived);
    SetActive();
}

void CWeatherFetch::DoCancel() {
    if (iStage == EResolving) {
        if (!iNumeric) iResolver.Cancel();
    }
    else if (iStage != EIdle) iSocket.CancelAll();
}

void CWeatherFetch::CloseRequest() {
    iSocket.Close();
    iResolver.Close();
    iServer.Close();
    iStage = EIdle;
}

void CWeatherFetch::Finish(TWeatherResult result) {
    iDeadline->Cancel();
    CloseRequest();
    iObserver.WeatherFinished(result, iWeather);
}

TWeatherResult CWeatherFetch::ParseBody(const TDesC8& body) {
    switch (iWeather.Parse(body)) {
    case KErrNone: return EWeatherSuccess;
    case KErrAccessDenied: return EWeatherBadKey;
    default: return EWeatherBadResponse;
    }
}

TInt CWeatherFetch::Timeout(TAny* self) {
    CWeatherFetch* fetch = static_cast<CWeatherFetch*>(self);
    fetch->Cancel();
    fetch->Finish(EWeatherOffline);
    return 0;
}

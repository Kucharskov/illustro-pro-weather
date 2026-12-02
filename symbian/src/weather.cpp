#include "weather.h"

#include <f32file.h>
#include <utf.h>

namespace {

TBool IsDigit(TUint ch) {
    return ch >= '0' && ch <= '9';
}

TBool IsLetter(TUint ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

TBool IsCoordinate(const TDesC8& value, TInt limit) {
    TInt pos = 0;
    if (value.Length() && (value[0] == '-' || value[0] == '+')) ++pos;
    TInt start = pos;
    TInt whole = 0;
    while (pos < value.Length() && IsDigit(value[pos])) {
        whole = whole * 10 + value[pos++] - '0';
        if (whole > limit) return EFalse;
    }
    if (pos == start) return EFalse;
    if (pos == value.Length()) return ETrue;
    if (value[pos++] != '.' || pos == value.Length()) return EFalse;
    for (; pos < value.Length(); ++pos) {
        if (!IsDigit(value[pos]) || (whole == limit && value[pos] != '0')) return EFalse;
    }
    return ETrue;
}

TBool IsQueryToken(const TDesC8& value, TBool language) {
    for (TInt i = 0; i < value.Length(); ++i) {
        const TUint ch = value[i];
        if (!IsLetter(ch) && ch != '-' && ch != '_' && (language || !IsDigit(ch))) {
            return EFalse;
        }
    }
    return value.Length() != 0;
}

TBool IsHostName(const TDesC8& value) {
    for (TInt i = 0; i < value.Length(); ++i) {
        const TUint ch = value[i];
        if (!IsLetter(ch) && !IsDigit(ch) && ch != '-' && ch != '.') return EFalse;
    }
    return value.Length() != 0;
}

TInt HexDigit(TUint ch) {
    if (IsDigit(ch)) return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return KErrCorrupt;
}

class TJsonCursor {
public:
    TJsonCursor(const TDesC8& bytes) : iBytes(bytes), iPos(0) {}

    TUint Peek() const { return iPos < iBytes.Length() ? iBytes[iPos] : 0; }
    TBool AtEnd() const { return iPos == iBytes.Length(); }

    void Whitespace() {
        while (Peek() == ' ' || Peek() == '\t' || Peek() == '\n' || Peek() == '\r') ++iPos;
    }

    TBool Take(TUint ch) {
        if (Peek() != ch || AtEnd()) return EFalse;
        ++iPos;
        return ETrue;
    }

    TBool String(TPtrC8& text) {
        if (!Take('"')) return EFalse;
        const TInt start = iPos;
        while (!AtEnd() && Peek() != '"') {
            TUint ch = iBytes[iPos++];
            if (ch < 32) return EFalse;
            if (ch != '\\') continue;
            if (AtEnd()) return EFalse;
            ch = iBytes[iPos++];
            if (ch == 'u') {
                for (TInt i = 0; i < 4; ++i) {
                    if (HexDigit(Peek()) < 0) return EFalse;
                    ++iPos;
                }
            } else if (_L8("\"\\/bfnrt").Locate(ch) == KErrNotFound) {
                return EFalse;
            }
        }
        text.Set(iBytes.Mid(start, iPos - start));
        return Take('"');
    }

    TBool Value(TPtrC8& value, TInt depth = 0) {
        if (depth > 16) return EFalse;
        Whitespace();
        const TInt start = iPos;
        const TUint first = Peek();
        if (first == '{' || first == '[') {
            ++iPos;
            const TUint end = first == '{' ? '}' : ']';
            Whitespace();
            if (!Take(end)) {
                for (;;) {
                    TPtrC8 part;
                    if (first == '{') {
                        if (!String(part)) return EFalse;
                        Whitespace();
                        if (!Take(':')) return EFalse;
                    }
                    if (!Value(part, depth + 1)) return EFalse;
                    Whitespace();
                    if (Take(end)) break;
                    if (!Take(',')) return EFalse;
                    Whitespace();
                }
            }
        } else if (first == '"') {
            TPtrC8 text;
            if (!String(text)) return EFalse;
        } else if (first == 't' || first == 'f' || first == 'n') {
            if (!(Literal(_L8("true")) || Literal(_L8("false")) || Literal(_L8("null")))) {
                return EFalse;
            }
        } else if (!Number()) {
            return EFalse;
        }
        value.Set(iBytes.Mid(start, iPos - start));
        return ETrue;
    }

private:
    TBool Literal(const TDesC8& literal) {
        if (iBytes.Mid(iPos).Find(literal) != 0) return EFalse;
        iPos += literal.Length();
        return ETrue;
    }

    TBool Digits() {
        const TInt start = iPos;
        while (IsDigit(Peek())) ++iPos;
        return start < iPos;
    }

    TBool Number() {
        Take('-');
        if (!Take('0') && !Digits()) return EFalse;
        if (Take('.') && !Digits()) return EFalse;
        if (Take('e') || Take('E')) {
            if (!Take('+')) Take('-');
            if (!Digits()) return EFalse;
        }
        return ETrue;
    }

    const TDesC8& iBytes;
    TInt iPos;
};

TBool Member(const TDesC8& object, const TDesC8& wanted, TPtrC8& result) {
    TJsonCursor cursor(object);
    if (!cursor.Take('{')) return EFalse;
    do {
        cursor.Whitespace();
        TPtrC8 key;
        if (!cursor.String(key)) return EFalse;
        cursor.Whitespace();
        if (!cursor.Take(':') || !cursor.Value(result)) return EFalse;
        if (key == wanted) return ETrue;
        cursor.Whitespace();
    } while (cursor.Take(','));
    return EFalse;
}

TBool IntValue(const TDesC8& value, TInt& out) {
    TLex8 lex(value);
    return lex.Val(out) == KErrNone && lex.Eos();
}

// JSON syntax has already been checked. Convert directly to the display's
// units so no floating-point data crosses the legacy SDK ABI.
TBool Reading(const TDesC8& object, const TDesC8& key, TInt decimals,
              TInt min, TInt max, TInt& out) {
    TPtrC8 value;
    if (!Member(object, key, value)) return EFalse;
    const TBool negative = value[0] == '-';
    const TInt start = negative ? 1 : 0;
    TInt end = start;
    TInt point = KErrNotFound;
    if (end == value.Length() || !IsDigit(value[end])) return EFalse;
    while (end < value.Length()) {
        const TUint ch = value[end];
        if (ch == 'e' || ch == 'E') break;
        if (ch == '.') point = end - start;
        else if (!IsDigit(ch)) return EFalse;
        ++end;
    }

    if (point == KErrNotFound) point = end - start;
    if (end < value.Length()) {
        TInt pos = end + 1;
        const TBool minus = value[pos] == '-';
        if (minus || value[pos] == '+') ++pos;
        TInt exponent = 0;
        for (; pos < value.Length(); ++pos) {
            // The complete response is bounded at 8 KiB.
            exponent = Min(8193, exponent * 10 + value[pos] - '0');
        }
        point += minus ? -exponent : exponent;
    }
    point += decimals;
    const TInt limit = negative ? -min : max;
    TInt magnitude = 0;
    TInt digits = 0;
    if (point >= 0) {
        for (TInt pos = start; pos < end; ++pos) {
            if (value[pos] == '.') continue;
            const TInt digit = value[pos] - '0';
            if (digits == point) {
                if (digit >= 5) ++magnitude;
                break;
            }
            if (magnitude > (limit - digit) / 10) return EFalse;
            magnitude = magnitude * 10 + digit;
            ++digits;
        }
        while (magnitude && digits < point) {
            if (magnitude > limit / 10) return EFalse;
            magnitude *= 10;
            ++digits;
        }
    }
    out = negative ? -magnitude : magnitude;
    return out >= min && out <= max;
}

// The Symbian 6.1 ROM only folds ASCII in TDes::UpperCase, so Polish
// letters (and the rest of Latin-1 and Latin Extended-A) are mapped here.
TUint Upper(TUint ch) {
    if (ch >= 'a' && ch <= 'z') return ch - 32;
    if (ch >= 0xe0 && ch <= 0xfe && ch != 0xf7) return ch - 32;
    if (ch == 0xff) return 0x178;
    if ((ch >= 0x100 && ch <= 0x137) || (ch >= 0x14a && ch <= 0x177)) return ch & ~1u;
    if ((ch >= 0x139 && ch <= 0x148) || (ch >= 0x179 && ch <= 0x17e)) {
        return (ch & 1) ? ch : ch - 1;
    }
    return ch;
}

TBool DecodeDescription(const TDesC8& value, TDes& description) {
    TJsonCursor cursor(value);
    TPtrC8 text;
    if (!cursor.String(text) || !cursor.AtEnd()) return EFalse;
    description.Zero();
    for (TInt pos = 0; pos < text.Length();) {
        if (text[pos] != '\\') {
            const TInt start = pos++;
            while (pos < text.Length() && text[pos] != '\\') ++pos;
            TPtr tail(const_cast<TUint16*>(description.Ptr()) + description.Length(),
                      0, description.MaxLength() - description.Length());
            // A positive result means the buffer is full; keep what fits.
            if (CnvUtfConverter::ConvertToUnicodeFromUtf8(tail, text.Mid(start, pos - start)) < 0) {
                return EFalse;
            }
            description.SetLength(description.Length() + tail.Length());
            continue;
        }
        if (description.Length() == description.MaxLength()) break;
        TUint ch = text[pos + 1];
        pos += 2;
        if (ch == 'u') {
            ch = 0;
            for (TInt i = 0; i < 4; ++i) ch = (ch << 4) + HexDigit(text[pos++]);
        } else if (_L8("bfnrt").Locate(ch) != KErrNotFound) {
            ch = ' ';
        }
        description.Append(ch < 32 ? ' ' : ch);
    }
    for (TInt i = 0; i < description.Length(); ++i) description[i] = Upper(description[i]);
    return description.Length() != 0;
}

} // namespace

void TWeatherConfig::SetDefaults() {
    iLatitude.Copy(_L8("50.286263"));
    iLongitude.Copy(_L8("19.104078"));
    iLanguage.Copy(_L8("pl"));
    iAppId.Zero();
    iServer.Copy(_L8("api.openweathermap.org"));
    iPort = 80;
    iDemo = EFalse;
    iBacklight = ETrue;
    iNightStart = 23;
    iNightEnd = 6;
}

TInt TWeatherConfig::Load(RFs& fs, const TDesC& path) {
    SetDefaults();
    RFile file;
    TInt error = file.Open(fs, path, EFileRead | EFileShareReadersOnly);
    if (error != KErrNone) return error;
    TBuf8<768> settings;
    TInt size = 0;
    error = file.Size(size);
    if (error == KErrNone) {
        error = size <= settings.MaxLength() ? file.Read(settings) : KErrOverflow;
    }
    file.Close();
    if (error != KErrNone) return error;

    TPtrC8 pending(settings);
    if (pending.Length() >= 3 && pending.Left(3) == _L8("\xef\xbb\xbf")) pending.Set(pending.Mid(3));
    while (pending.Length()) {
        TInt newline = pending.Locate('\n');
        if (newline == KErrNotFound) newline = pending.Length();
        TPtrC8 line(pending.Left(newline));
        pending.Set(pending.Mid(Min(newline + 1, pending.Length())));
        const TInt separator = line.Locate('=');
        if (separator <= 0) continue;
        TBuf8<20> key;
        if (separator > key.MaxLength()) continue;
        key.Copy(line.Left(separator));
        key.Trim();
        const TPtrC8 raw(line.Mid(separator + 1));
        TBuf8<72> value;
        if (raw.Length() > value.MaxLength()) return KErrCorrupt;
        value.Copy(raw);
        value.Trim();

        if (key == _L8("demo") || key == _L8("backlight")) {
            if (value != _L8("0") && value != _L8("1")) return KErrCorrupt;
            (key == _L8("demo") ? iDemo : iBacklight) = value == _L8("1");
        } else if (key == _L8("nightstart") || key == _L8("nightend")) {
            TInt hour = 0;
            if (!IntValue(value, hour) || hour < 0 || hour > 23) return KErrCorrupt;
            (key == _L8("nightstart") ? iNightStart : iNightEnd) = hour;
        } else if (key == _L8("latitude") || key == _L8("longitude")) {
            const TBool latitude = key == _L8("latitude");
            if (value.Length() > iLatitude.MaxLength() || !IsCoordinate(value, latitude ? 90 : 180)) {
                return KErrCorrupt;
            }
            TDes8& coordinate = latitude ? iLatitude : iLongitude;
            coordinate.Copy(value[0] == '+' ? value.Mid(1) : TPtrC8(value));
        } else if (key == _L8("language")) {
            if (value.Length() > iLanguage.MaxLength() || !IsQueryToken(value, ETrue)) return KErrCorrupt;
            iLanguage.Copy(value);
        } else if (key == _L8("appid")) {
            if (value.Length() > iAppId.MaxLength() ||
                (value.Length() && !IsQueryToken(value, EFalse))) return KErrCorrupt;
            iAppId.Copy(value);
        } else if (key == _L8("server")) {
            if (value.Length() > iServer.MaxLength() || !IsHostName(value)) return KErrCorrupt;
            iServer.Copy(value);
        } else if (key == _L8("port")) {
            TLex8 lex(value);
            if (lex.Val(iPort) != KErrNone || !lex.Eos() || iPort < 1 || iPort > 65535) {
                return KErrCorrupt;
            }
        }
    }
    return KErrNone;
}

TBool TWeatherConfig::IsNight(TInt hour) const {
    if (iNightStart == iNightEnd) return EFalse;
    if (iNightStart < iNightEnd) return hour >= iNightStart && hour < iNightEnd;
    return hour >= iNightStart || hour < iNightEnd;
}

void TWeatherConfig::MakeRequest(TDes8& request) const {
    request.Copy(_L8("GET /data/2.5/weather?lat="));
    request.Append(iLatitude);
    request.Append(_L8("&lon="));
    request.Append(iLongitude);
    request.Append(_L8("&lang="));
    request.Append(iLanguage);
    request.Append(_L8("&units=metric&appid="));
    request.Append(iAppId);
    request.Append(_L8(" HTTP/1.0\r\nHost: "));
    request.Append(iServer);
    request.Append(_L8("\r\nAccept: application/json\r\nConnection: close\r\n\r\n"));
}

TInt TWeather::Parse(const TDesC8& json) {
    TJsonCursor cursor(json);
    TPtrC8 root, cod, weather, first, description, main, wind;
    if (!cursor.Value(root)) return KErrCorrupt;
    cursor.Whitespace();
    TInt code = 0;
    if (!cursor.AtEnd() || !Member(root, _L8("cod"), cod)) return KErrCorrupt;
    if (cod.Length() >= 2 && cod[0] == '"') cod.Set(cod.Mid(1, cod.Length() - 2));
    if (!IntValue(cod, code)) return KErrCorrupt;
    if (code == 401) return KErrAccessDenied;
    if (code != 200) return KErrCorrupt;
    if (!Member(root, _L8("weather"), weather) ||
        !Member(root, _L8("main"), main) || !Member(root, _L8("wind"), wind)) {
        return KErrCorrupt;
    }
    TJsonCursor items(weather);
    if (!items.Take('[') || !items.Value(first) || !Member(first, _L8("description"), description) ||
        !DecodeDescription(description, iDescription) ||
        !Reading(main, _L8("temp"), 0, -150, 150, iTemperature) ||
        !Reading(main, _L8("feels_like"), 0, -150, 150, iFeelsLike) ||
        !Reading(main, _L8("pressure"), 0, 0, 1500, iPressure) ||
        !Reading(main, _L8("humidity"), 0, 0, 100, iHumidity) ||
        !Reading(wind, _L8("speed"), 1, 0, 2000, iWindTenths)) {
        return KErrCorrupt;
    }

    // Optional extras: a missing icon or sun time only hides that item.
    TPtrC8 icon, sys;
    iIcon.Zero();
    if (Member(first, _L8("icon"), icon) && icon.Length() == 5 && icon[0] == '"') {
        iIcon.Copy(icon.Mid(1, 3));
    }
    iSunrise = iSunset = -1;
    TInt offset = 0, sunrise = 0, sunset = 0;
    if (Member(root, _L8("sys"), sys) &&
        Reading(root, _L8("timezone"), 0, -86400, 86400, offset) &&
        Reading(sys, _L8("sunrise"), 0, 0, 2000000000, sunrise) &&
        Reading(sys, _L8("sunset"), 0, 0, 2000000000, sunset)) {
        // Unix time is UTC; the offset moves it to the location's local time.
        iSunrise = (sunrise % 86400 + offset + 86400) % 86400 / 60;
        iSunset = (sunset % 86400 + offset + 86400) % 86400 / 60;
    }
    return KErrNone;
}

void TWeather::SetDemo() {
    iDescription.Copy(_L("MA\x0141" L"E ZACHMURZENIE"));
    iTemperature = 12;
    iFeelsLike = 10;
    iPressure = 1015;
    iHumidity = 64;
    iWindTenths = 32;
    iIcon.Copy(_L("02d"));
    iSunrise = 7 * 60 + 21;
    iSunset = 15 * 60 + 39;
}

// What the SM-T285's libsec-ril.so (Android 5.1, RIL version 11) does differently from what the
// Android 9 framework expects. Up to Android 7 this lived in the Java classes SamsungSPRDRIL and
// SamsungGtexslteRIL; Android 9 has no per-device radio class, so it lives here.
// Included by ril.cpp, inside namespace android.

struct SamsungCallDetails {
    int type;        // 0 = voice
    int domain;      // 1 = circuit switched
    int extraCount;
    int unused;
    char **extras;
};
static_assert(sizeof(SamsungCallDetails) == 0x14, "SamsungCallDetails");

struct SamsungDial {
    RIL_Dial dial;   // address, clir, uusInfo
    SamsungCallDetails *details;
};
static_assert(sizeof(SamsungDial) == 0x10, "SamsungDial");

static RIL_RequestFunc s_vendorOnRequest;

static void quirkOnRequest(int request, void *data, size_t datalen, RIL_Token t) {
    // Android 9 replaced SCREEN_STATE with these two. The filter drops its signal strength bit when
    // the screen goes off on battery, which is when Android 5.1 reported the screen as off. The
    // modem then stops sending signal and network updates that would wake the tablet.
    if (request == RIL_REQUEST_SET_UNSOLICITED_RESPONSE_FILTER && data != NULL && datalen >= sizeof(int)) {
        int on = *(int *) data & 1;
        s_vendorOnRequest(RIL_REQUEST_SCREEN_STATE, &on, sizeof(on), t);
        return;
    }
    if (request == RIL_REQUEST_SEND_DEVICE_STATE) {
        RIL_onRequestComplete(t, RIL_E_SUCCESS, NULL, 0);
        return;
    }
    // The original libril.so knows requests up to this one.
    if (request > RIL_REQUEST_SET_RADIO_CAPABILITY) {
        RLOGD("%s is newer than this modem's driver", requestToString(request));
        RIL_onRequestComplete(t, RIL_E_REQUEST_NOT_SUPPORTED, NULL, 0);
        return;
    }
    switch (request) {
        case RIL_REQUEST_GET_HARDWARE_CONFIG:   // crashes libsec-ril
        case RIL_REQUEST_GET_RADIO_CAPABILITY:  // the framework then uses its static answer
        case RIL_REQUEST_SET_RADIO_CAPABILITY:
            RIL_onRequestComplete(t, RIL_E_REQUEST_NOT_SUPPORTED, NULL, 0);
            return;
        case RIL_REQUEST_ALLOW_DATA:            // only means something with two SIMs
            RIL_onRequestComplete(t, RIL_E_SUCCESS, NULL, 0);
            return;
        case RIL_REQUEST_ANSWER: {
            int args[2] = {1, 0};
            s_vendorOnRequest(request, args, sizeof(args), t);
            return;
        }
        case RIL_REQUEST_DIAL:
            if (data != NULL && datalen == sizeof(RIL_Dial)) {
                SamsungCallDetails details = {0, 1, 0, 0, NULL};
                SamsungDial dial = {*(RIL_Dial *) data, &details};
                s_vendorOnRequest(request, &dial, sizeof(dial), t);
                return;
            }
            break;
    }
    s_vendorOnRequest(request, data, datalen, t);
}

// The framework only knows OFF, UNAVAILABLE and ON. Older drivers also report the SIM here.
static RIL_RadioStateRequest s_vendorOnStateRequest;

static RIL_RadioState quirkOnStateRequest() {
    int state = s_vendorOnStateRequest();
    if (state == RADIO_STATE_OFF || state == RADIO_STATE_UNAVAILABLE) return (RIL_RadioState) state;
    if (state >= 2 && state <= RADIO_STATE_ON) return RADIO_STATE_ON;
    RLOGE("unknown radio state %d", state);
    return RADIO_STATE_UNAVAILABLE;
}

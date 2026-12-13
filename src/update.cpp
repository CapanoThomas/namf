//
// Created by viciu on 9/20/26.
//
#include "nam_update.h"
//
// Created by viciu on 25.01.2020.
//


#include "defines.h"
#include "variables.h"
#include "helpers.h"
#include "sending.h"
#include "sensors/sds011/sds011.h"
#ifdef ARDUINO_ARCH_ESP32
#include <WiFi.h> /// FOR ESP32
#include <HTTPClient.h> /// FOR ESP32 HTTP FOTA UPDATE ///
#include <HTTPUpdate.h> /// FOR ESP32 HTTP FOTA UPDATE ///
#include <WiFiClient.h> /// FOR ESP32 HTTP FOTA UPDATE ///
#define updateObj   httpUpdate

#else
#include <ESP8266WiFi.h>
#include <ESP8266httpUpdate.h>
#include "helpers.h"
#define updateObj   ESPhttpUpdate
#endif

void updateStarted() {
    Debug.println("CALLBACK:  HTTP update process started");
}

void updateFinished() {
    Debug.println("CALLBACK:  HTTP update process finished");
}

void updateProgress(int cur, int total) {
    Debug.printf("CALLBACK:  HTTP update process at %d of %d bytes...\n", cur, total);
    updateOnLCD(cur, total);

}

void updateError(int err) {
    Debug.printf("CALLBACK:  HTTP update fatal error code %d\n", err);
}

void setupUpdate() {
    updateObj.onStart(updateStarted);
    updateObj.onEnd(updateFinished);
    updateObj.onProgress(updateProgress);
    updateObj.onError(updateError);

}

#ifdef ARDUINO_ARCH_ESP32



WiFiClient *client;
t_httpUpdate_return tryUpdate(const String& host, const String& path, const String& ver, const bool SSL_only) {
    unsigned int port = SECURE_UPDATE_PORT;
#ifdef ETHERNET
    client = new NetworkClientSecure;
#else
    client = new WiFiClientSecure;
#endif
    configureCACertTrustAnchor(static_cast<WiFiClientSecure *>(client));
    t_httpUpdate_return ret = httpUpdate.update(*client, host, port, path, ver);
//    t_httpUpdate_return ret = httpUpdate.update(*client, "192.168.1.228", 9080, path, ver);
    if (ret == HTTP_UPDATE_FAILED && httpUpdate.getLastError() == -1 && !SSL_only) { //connection refused, maybe problem with SSL, try port 80
        debug_out(F("Failed update via SSL. Trying unsecure connection"),DEBUG_ERROR);
        delete client;
#ifdef ETHERNET
        client = new NetworkClient;
#else
        client = new WiFiClient;
#endif
        port = UPDATE_PORT;
        ret = httpUpdate.update(*client, host, port, path, ver);
    }
    delete client;
    return ret;
}
#else


t_httpUpdate_return tryUpdate(const String& host, const String& path, const String& ver, const bool SSL_only) {
    WiFiClient *client;

    unsigned int port = SECURE_UPDATE_PORT;
    client = new WiFiClientSecure;
    BearSSL::Session clientSession;
    static_cast<WiFiClientSecure *>(client)->setBufferSizes(1024, TCP_MSS > 1024 ? 2048 : 1024);
    static_cast<WiFiClientSecure*>(client)->setCiphersLessSecure();
    static_cast<WiFiClientSecure*>(client)->setSession(&clientSession);
    configureCACertTrustAnchor(static_cast<WiFiClientSecure *>(client));

    t_httpUpdate_return ret = ESPhttpUpdate.update(*client, host, port, path, ver);

    if (ret == HTTP_UPDATE_FAILED && ESPhttpUpdate.getLastError() == -1 && !SSL_only) { //connection refused, maybe problem with SSL, try port 80
        debug_out(F("Failed update via SSL. Trying unsecure connection"),DEBUG_ERROR);
        delete client;
        client = new WiFiClient;
        port = UPDATE_PORT;
        ret = ESPhttpUpdate.update(*client, host, port, path, ver);
    }
    delete client;
    return ret;
}
#endif

#ifdef NAM_GITHUB_REPO
/*****************************************************************
 * Updates from GitHub Releases of this fork (NAM_GITHUB_REPO).  *
 * The release must contain version.txt and signed               *
 * esp8266_<lang>.bin assets (see .github/workflows/release.yml).*
 *****************************************************************/
static String githubReleaseUrl(const String &asset) {
    String url = F("https://github.com/");
    url += F(NAM_GITHUB_REPO);
    url += F("/releases/latest/download/");
    url += asset;
    return url;
}

#if defined(ARDUINO_ARCH_ESP8266)
#include "fw_signing_key.h"

// GitHub does not support TLS max fragment length, so BearSSL needs a full 16 kB receive buffer
static void logHeap(const __FlashStringHelper *where) {
    debugOut(F("[update] "), DEBUG_MIN_INFO);
    debugOut(where, DEBUG_MIN_INFO);
    debugOut(F(" free heap: "), DEBUG_MIN_INFO);
    debugOut(String(ESP.getFreeHeap()), DEBUG_MIN_INFO);
    debugOut(F(", max block: "), DEBUG_MIN_INFO);
    debugOutLn(String(ESP.getMaxFreeBlockSize()), DEBUG_MIN_INFO);
}

static void logSSLError(BearSSL::WiFiClientSecure &client) {
    char buf[80];
    int err = client.getLastSSLError(buf, sizeof(buf));
    debugOut(F("[update] TLS error "), DEBUG_ERROR);
    debugOut(String(err), DEBUG_ERROR);
    debugOut(F(": "), DEBUG_ERROR);
    debugOutLn(String(buf), DEBUG_ERROR);
}

static String githubLatestVersion() {
    String ver;
    logHeap(F("before version check"));
    BearSSL::WiFiClientSecure client;
    // TLS is not verified here: authenticity of the firmware itself is guaranteed by the RSA signature check
    client.setInsecure();
    HTTPClient http;
    http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
    http.setTimeout(15000);
    http.setUserAgent(String(F(SOFTWARE_VERSION)) + F("/") + esp_chipid());
    if (http.begin(client, githubReleaseUrl(F("version.txt")))) {
        int code = http.GET();
        if (code == HTTP_CODE_OK && http.getSize() < 64) {
            ver = http.getString();
            ver.trim();
        } else {
            debugOut(F("[update] version.txt HTTP code: "), DEBUG_ERROR);
            debugOutLn(String(code), DEBUG_ERROR);
            logSSLError(client);
            logHeap(F("after failed version check"));
        }
        http.end();
    }
    return ver;
}

static t_httpUpdate_return tryGithubUpdate() {
    String latest = githubLatestVersion();
    debugOut(F("[update] Latest GitHub release: "), DEBUG_MIN_INFO);
    debugOutLn(latest, DEBUG_MIN_INFO);
    if (latest.length() == 0) return HTTP_UPDATE_FAILED;
    if (latest.equals(F(SOFTWARE_VERSION))) return HTTP_UPDATE_NO_UPDATES;

    String lang = FPSTR(INTL_LANG);
    lang.toLowerCase();
    String asset = String(F("esp8266_")) + lang + F(".bin");

    BearSSL::WiFiClientSecure client;
    client.setInsecure();
    BearSSL::PublicKey signPubKey(NAM_FW_SIGNING_PUBKEY);
    BearSSL::HashSHA256 hash;
    BearSSL::SigningVerifier verifier(&signPubKey);
    // only firmware signed with our private key will be accepted
    Update.installSignature(&hash, &verifier);
    logHeap(F("before download"));
    ESPhttpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
    t_httpUpdate_return ret = ESPhttpUpdate.update(client, githubReleaseUrl(asset), F(SOFTWARE_VERSION));
    // update failed (on success device reboots) - manual uploads stay possible without signature
    Update.installSignature(nullptr, nullptr);
    if (ret == HTTP_UPDATE_FAILED) {
        debugOut(F("[update] GitHub update failed: "), DEBUG_ERROR);
        debugOutLn(ESPhttpUpdate.getLastErrorString(), DEBUG_ERROR);
        logSSLError(client);
    }
    return ret;
}
#else
static t_httpUpdate_return tryGithubUpdate() {
    // no signature verification implemented for ESP32 yet - update manually
    debugOutLn(F("[update] Automatic updates are not supported on ESP32 in this fork"), DEBUG_MIN_INFO);
    return HTTP_UPDATE_NO_UPDATES;
}
#endif
#endif

t_httpUpdate_return tryUpdate(String const& ver, boolean SSL_only) {
#ifdef NAM_GITHUB_REPO
    return tryGithubUpdate();
#elif defined(NAM_GITHUB_REPO_DISABLED)
    // this fork never updates from the official Nettigo server
    debugOutLn(F("[update] No update source configured (github_repo)"), DEBUG_MIN_INFO);
    return HTTP_UPDATE_NO_UPDATES;
#endif
    String host;
    String url;
    switch(cfg::update_channel) {
        case UPDATE_CHANNEL_ALFA:
            host = String(UPDATE_HOST_ALFA);
            url = String(UPDATE_URL_ALFA);
            break;
        case UPDATE_CHANNEL_BETA:
            host = String(UPDATE_HOST_BETA);
            url = String(UPDATE_URL_BETA);
            break;
        default:
            host = String(UPDATE_HOST);
            url = String(UPDATE_URL);
            break;
    }
    debug_out(F("Update checked:"), DEBUG_MIN_INFO,true);
    debug_out(host, DEBUG_MIN_INFO,true);
    debug_out(url, DEBUG_MIN_INFO,true);
    return tryUpdate(host, url, ver, SSL_only);
};

void verifyUpdate (t_httpUpdate_return result) {
    last_update_attempt = millis();
    switch (result) {
        case HTTP_UPDATE_FAILED:
            display_debug(F("[update] Update failed."),"");
            debugOutLn(F("[update] Update failed."), DEBUG_ERROR);
            break;
        case HTTP_UPDATE_NO_UPDATES:
            display_debug(F("[update] no Update."), String(SOFTWARE_VERSION));
            debugOutLn(F("[update] no Update."),DEBUG_MIN_INFO);
            debugOut(F("Still running version: "), DEBUG_MIN_INFO);
            debugOutLn(SOFTWARE_VERSION, DEBUG_MIN_INFO);
            break;
        case HTTP_UPDATE_OK:
            Debug.println(F("[update] Update ok.")); // may not called we reboot the ESP
            break;
    }


}


String sds_report() {
    String ret = F("");
    if (SDS011::enabled || cfg::sds_read) {
        ret += String(SDS011::failedReadings) + String(F("-")) + String(SDS011::readings);
//        SDS011::failedReadings = SDS011::readings = 0;
    } else {
        ret += F("na-na");
    }
    return ret;
}



void updateFW() {
    Debug.print(F("Check for update with default URL"));
    Debug.println(SOFTWARE_VERSION);
    display_debug(F("Update - check"), F(""));

    String sensorPM = F("");
    if (SDS011::enabled) { sensorPM = F("SDS");}
    else if (cfg::pms_read) {sensorPM = F("PMSx");}
    else if (SPS30::started) {sensorPM = F("SPS");}

    String ver = String(SOFTWARE_VERSION);
    ver.concat(String(F(" ")));
    ver.concat(esp_chipid());
    ver.concat(String(F(" ")));
    ver.concat(sensorPM);
    ver.concat(String(F(" ")));
    ver.concat(String(cfg::current_lang));
    ver.concat(String(F(" ")));
    ver.concat(String(FPSTR(INTL_LANG)));
    ver.concat(String(F(" ")));
    ver.concat(sds_report());

    t_httpUpdate_return ret = tryUpdate(ver);
    verifyUpdate(ret);
};


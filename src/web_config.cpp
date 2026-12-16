#include "web_config.h"
#include "web_page.h"
#include "macros.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_random.h>
#include <time.h>
#include "ui_config.h"
#include "daynight.h"
#include "ui_theme.h"
#include <esp_netif.h>
#include <dhcpserver/dhcpserver.h>

static const char *HOSTNAME = "airmouse";
static const char *AP_NAME = "Shire-AirMouse-Setup";
static const uint32_t JOIN_TIMEOUT_MS = 20000;
static const uint32_t IDLE_OFF_MS = 15UL * 60 * 1000;  // turn Wi-Fi off after 15 min unused

static WebServer server(80);
static DNSServer dns;  // setup network: answers every name with the remote, so phones show a sign-in page
static bool s_dns_running = false;
static Preferences prefs;
static bool s_enabled = false;
static WebMode s_mode = WEB_OFF;
static String s_pin, s_ap_pass, s_note;
static String s_ssid, s_pass;  // saved home network
static uint32_t s_join_started = 0, s_last_use = 0, s_switch_to_home_at = 0;
static uint32_t s_version = 1;
static bool s_server_running = false;
static bool s_forget_pending = false;
static int s_bad_pins = 0;
static const int MAX_BAD_PINS = 5;  // then a new PIN is picked

static void changed() { s_version++; }

static void stop_dns() {
  if (s_dns_running) {
    dns.stop();
    s_dns_running = false;
  }
}

static String random_digits(int n) {
  String s;
  for (int i = 0; i < n; i++) s += char('0' + esp_random() % 10);
  return s;
}

// ---------------- HTTP handlers ----------------
static void send_error(int code, const String &msg) {
  JsonDocument d;
  d["error"] = msg;
  String out;
  serializeJson(d, out);
  server.send(code, "application/json", out);
}

static void send_ok() { server.send(200, "application/json", "{\"ok\":true}"); }

static bool pin_ok() {
  s_last_use = millis();
  if (server.header("X-Pin") == s_pin) {
    s_bad_pins = 0;
    return true;
  }
  if (++s_bad_pins >= MAX_BAD_PINS) {
    s_pin = random_digits(6);  // stop anyone guessing: new PIN on the remote's screen
    s_bad_pins = 0;
    Serial.println("[web] too many wrong PINs, new PIN picked");
    changed();
  }
  send_error(401, "wrong PIN");
  return false;
}

static void log_request() {
  Serial.printf("[web] %s http://%s%s from %s\n", server.method() == HTTP_POST ? "POST" : "GET",
                server.hostHeader().c_str(), server.uri().c_str(),
                server.client().remoteIP().toString().c_str());
}

static void handle_page() {
  log_request();
  s_last_use = millis();
  server.send_P(200, "text/html", WEB_PAGE);
}

static void handle_status() {
  s_last_use = millis();
  JsonDocument d;
  d["mode"] = s_mode == WEB_SETUP_AP ? "setup" : "online";
  String out;
  serializeJson(d, out);
  server.send(200, "application/json", out);
}

static void handle_get_macros() {
  if (!pin_ok()) return;
  server.send(200, "application/json", macros_to_json());
}

static void handle_put_macros() {
  if (!pin_ok()) return;
  String err;
  if (!macros_from_json(server.arg("plain"), &err)) return send_error(400, err);
  Serial.printf("[web] macros saved (%d)\n", macros_count());
  send_ok();
}

static void handle_reset() {
  if (!pin_ok()) return;
  macros_reset_defaults();
  send_ok();
}

static void handle_run() {
  if (!pin_ok()) return;
  int i = server.arg("i").toInt();
  if (i < 0 || i >= macros_count()) return send_error(400, "no such macro");
  macro_run(i);
  send_ok();
}

// ---- Day and night: location, sunrise/sunset, and the time from the phone ----
static void send_location() {
  DayNightPlace p = daynight_place();
  JsonDocument d;
  d["lat"] = p.lat;
  d["lon"] = p.lon;
  d["tz"] = p.tz;
  d["name"] = p.name;
  d["time_known"] = clock_valid();
  time_t rise, set;
  if (daynight_sun_today(&rise, &set)) {
    d["now"] = (long long)time(nullptr);  // seconds since 1970, UTC: the phone shows them in local time
    d["sunrise"] = (long long)rise;
    d["sunset"] = (long long)set;
    d["night"] = daynight_is_night();
  }
  d["palette"] = ui_pal->name;
  String out;
  serializeJson(d, out);
  server.send(200, "application/json", out);
}

static void handle_get_location() {
  if (!pin_ok()) return;
  send_location();
}

static void handle_put_location() {
  if (!pin_ok()) return;
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) return send_error(400, "bad request");
  if (!d["lat"].is<double>() || !d["lon"].is<double>()) return send_error(400, "latitude and longitude needed");
  DayNightPlace p;
  p.lat = d["lat"].as<double>();
  p.lon = d["lon"].as<double>();
  p.tz = d["tz"] | "";
  p.name = d["name"] | "";
  p.name.trim();
  if (!daynight_set_place(p)) return send_error(400, "latitude -90 to 90, longitude -180 to 180, and a time zone");
  send_location();
}

static void handle_time() {
  if (!pin_ok()) return;
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain")) || !d["now"].is<long long>()) return send_error(400, "bad request");
  clock_set((time_t)d["now"].as<long long>());
  send_location();
}

static void handle_scan() {
  if (!pin_ok()) return;
  int n = WiFi.scanNetworks();
  JsonDocument d;
  JsonArray arr = d["networks"].to<JsonArray>();
  for (int i = 0; i < n; i++) {
    String name = WiFi.SSID(i);
    if (name.length() == 0) continue;
    bool dup = false;
    for (JsonVariant v : arr) dup |= (v.as<String>() == name);
    if (!dup) arr.add(name);
  }
  WiFi.scanDelete();
  String out;
  serializeJson(d, out);
  server.send(200, "application/json", out);
}

static void handle_wifi() {
  if (!pin_ok()) return;
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) return send_error(400, "bad request");
  String ssid = d["ssid"] | "";
  String pass = d["pass"] | "";
  ssid.trim();
  if (ssid.length() == 0 || ssid.length() > 32) return send_error(400, "enter the network name");
  if (pass.length() > 63) return send_error(400, "password too long");
  s_ssid = ssid;
  s_pass = pass;
  prefs.putString("ssid", s_ssid);
  prefs.putString("pass", s_pass);
  Serial.printf("[web] home Wi-Fi saved: %s\n", s_ssid.c_str());
  send_ok();
  s_switch_to_home_at = millis() + 1500;  // let the reply reach the phone first
  changed();
}

static void handle_forget() {
  if (!pin_ok()) return;
  send_ok();
  s_forget_pending = true;  // handled in web_loop, after this reply is sent
}

// ---------------- Wi-Fi control ----------------
static void start_server() {
  if (!s_server_running) {
    server.begin();
    s_server_running = true;
  }
}

static void stop_server() {
  if (s_server_running) {
    server.stop();
    s_server_running = false;
  }
}

// Tell phones on the setup network to use the remote for DNS. Without this,
// Android never sees the sign-in page (Arduino core 2.0.x leaves it off).
static void offer_dns_to_phones() {
  esp_netif_t *ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if (!ap) return;
  esp_netif_dhcps_stop(ap);
  dhcps_offer_t offer = OFFER_DNS;
  esp_netif_dhcps_option(ap, ESP_NETIF_OP_SET, ESP_NETIF_DOMAIN_NAME_SERVER, &offer, sizeof(offer));
  esp_netif_dns_info_t dns_info = {};
  dns_info.ip.type = ESP_IPADDR_TYPE_V4;
  dns_info.ip.u_addr.ip4.addr = (uint32_t)WiFi.softAPIP();
  esp_netif_set_dns_info(ap, ESP_NETIF_DNS_MAIN, &dns_info);
  esp_err_t err = esp_netif_dhcps_start(ap);
  Serial.printf("[web] DNS offer to phones: %s\n", err == ESP_OK ? "on" : esp_err_to_name(err));
}

static void start_setup_ap() {
  stop_server();
  stop_dns();
  MDNS.end();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP_STA);  // STA side lets the page scan for networks
  s_ap_pass = random_digits(8);
  WiFi.softAP(AP_NAME, s_ap_pass.c_str());
  offer_dns_to_phones();
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  s_dns_running = true;
  start_server();
  s_mode = WEB_SETUP_AP;
  Serial.printf("[web] setup network \"%s\" at %s\n", AP_NAME, WiFi.softAPIP().toString().c_str());
  changed();
}

static void start_join_home() {
  stop_server();
  stop_dns();
  MDNS.end();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(s_ssid.c_str(), s_pass.c_str());
  s_join_started = millis();
  s_mode = WEB_CONNECTING;
  Serial.printf("[web] joining %s\n", s_ssid.c_str());
  changed();
}

static void wifi_off() {
  stop_server();
  stop_dns();
  MDNS.end();
  WiFi.disconnect(true);
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  s_mode = WEB_OFF;
  changed();
}

void web_begin() {
  prefs.begin("wifi", false);
  s_ssid = prefs.isKey("ssid") ? prefs.getString("ssid", "") : "";
  s_pass = prefs.isKey("pass") ? prefs.getString("pass", "") : "";

  static const char *headers[] = {"X-Pin"};
  server.collectHeaders(headers, 1);
  server.on("/", HTTP_GET, handle_page);
  server.on("/api/status", HTTP_GET, handle_status);
  server.on("/api/macros", HTTP_GET, handle_get_macros);
  server.on("/api/macros", HTTP_POST, handle_put_macros);
  server.on("/api/reset", HTTP_POST, handle_reset);
  server.on("/api/run", HTTP_POST, handle_run);
  server.on("/api/scan", HTTP_GET, handle_scan);
  server.on("/api/location", HTTP_GET, handle_get_location);
  server.on("/api/location", HTTP_POST, handle_put_location);
  server.on("/api/time", HTTP_POST, handle_time);
  server.on("/api/wifi", HTTP_POST, handle_wifi);
  server.on("/api/forget", HTTP_POST, handle_forget);
  server.onNotFound([]() {
    log_request();
    if (s_mode == WEB_SETUP_AP) {
      // Phone checking for internet (e.g. Android's /generate_204): send it to the
      // setup page, which makes the phone show "Sign in to network".
      server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true);
      server.send(302, "text/plain", "");
    } else {
      server.send(404, "text/plain", "not found");
    }
  });
  WiFi.mode(WIFI_OFF);

  // Setup-network diagnostics: shows whether a phone joins and gets an address
  WiFi.onEvent([](WiFiEvent_t e, WiFiEventInfo_t info) {
    switch (e) {
      case ARDUINO_EVENT_WIFI_AP_STACONNECTED: Serial.println("[web] a device joined the setup network"); break;
      case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
        Serial.printf("[web] gave address %s\n", IPAddress(info.wifi_ap_staipassigned.ip.addr).toString().c_str());
        break;
      case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED: Serial.println("[web] a device left the setup network"); break;
      default: break;
    }
  });
}

void web_set_enabled(bool on) {
  if (on == s_enabled) return;
  s_enabled = on;
  s_note = "";
  if (on) {
    s_pin = random_digits(6);
    s_bad_pins = 0;
    s_last_use = millis();
    if (s_ssid.length()) start_join_home();
    else start_setup_ap();
  } else {
    wifi_off();
    Serial.println("[web] off");
  }
  changed();
}

// ---------------- Internet time ----------------
static bool s_time_sync = false, s_sntp_started = false;
static uint32_t s_time_sync_started;
static const uint32_t TIME_SYNC_TIMEOUT_MS = 25000;

static void start_sntp() {
  if (s_sntp_started) return;
  s_sntp_started = true;
  configTzTime(daynight_place().tz.c_str(), "pool.ntp.org", "time.nist.gov");
}

void web_time_sync() {
  if (!s_ssid.length()) {
    Serial.println("[clock] no home Wi-Fi saved, so no internet time (the day theme stays on)");
    return;
  }
  if (s_enabled) return;  // Wi-Fi already on: the time comes in once it's online
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(s_ssid.c_str(), s_pass.c_str());
  s_time_sync = true;
  s_time_sync_started = millis();
  Serial.printf("[clock] joining %s for the time\n", s_ssid.c_str());
}

static void time_sync_loop() {
  if (s_enabled) {  // the Workshop page took over the Wi-Fi
    s_time_sync = false;
    return;
  }
  if (WiFi.status() == WL_CONNECTED) start_sntp();
  bool got = time(nullptr) > 1735689600;
  bool late = millis() - s_time_sync_started > TIME_SYNC_TIMEOUT_MS;
  if (!got && !late) return;
  Serial.printf("[clock] %s; Wi-Fi off\n", got ? "got the time" : "couldn't get the time");
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  s_time_sync = false;
}

void web_loop() {
  if (s_time_sync) time_sync_loop();
  if (!s_enabled) return;
  if (s_dns_running) dns.processNextRequest();
  if (s_server_running) server.handleClient();
  uint32_t now = millis();

  if (s_forget_pending) {
    s_forget_pending = false;
    web_forget_wifi();
  }

  if (s_switch_to_home_at && (int32_t)(now - s_switch_to_home_at) >= 0) {
    s_switch_to_home_at = 0;
    start_join_home();
  }

  if (s_mode == WEB_CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      MDNS.begin(HOSTNAME);
      MDNS.addService("http", "tcp", 80);
      start_server();
      s_mode = WEB_ONLINE;
      s_note = "";
      start_sntp();  // keeps the clock right while online
      Serial.printf("[web] online: http://%s.local  http://%s\n", HOSTNAME,
                    WiFi.localIP().toString().c_str());
      changed();
    } else if ((int32_t)(millis() - s_join_started) > (int32_t)JOIN_TIMEOUT_MS) {
      s_note = "Couldn't join " + s_ssid;
      Serial.printf("[web] %s, starting setup network\n", s_note.c_str());
      start_setup_ap();
    }
  } else if (s_mode == WEB_ONLINE && WiFi.status() != WL_CONNECTED) {
    s_mode = WEB_CONNECTING;  // the Wi-Fi driver keeps retrying on its own
    s_join_started = now;
    changed();
  }

  if ((int32_t)(millis() - s_last_use) > (int32_t)IDLE_OFF_MS) {
    Serial.println("[web] idle for 15 min, turning Wi-Fi off");
    web_set_enabled(false);
  }
}

void web_forget_wifi() {
  s_ssid = "";
  s_pass = "";
  prefs.remove("ssid");
  prefs.remove("pass");
  Serial.println("[web] home Wi-Fi forgotten");
  if (s_enabled) start_setup_ap();
  changed();
}

bool web_enabled() { return s_enabled; }
WebMode web_mode() { return s_mode; }
String web_pin() { return s_pin; }
String web_address() {
  return s_mode == WEB_SETUP_AP ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
}
String web_ap_name() { return AP_NAME; }
String web_ap_pass() { return s_ap_pass; }
String web_home_ssid() { return s_ssid; }
String web_note() { return s_note; }
uint32_t web_version() { return s_version; }

#ifndef WEBSITE_H
#define WEBSITE_H

#include <Arduino.h>
#include <WebServer.h>

// Values shown on the dashboard. Produced by the main loop on Core 1,
// the same core that serves HTTP requests, so no locking is needed.
struct Telemetry {
  float percent;       // water level, % of max depth
  bool alarm;          // alarm LED / output state
  const char *status;  // "NORMAL", "HIGH", "LOW" or "FAULT"
};

typedef Telemetry (*TelemetryProvider)();

// Registers "/" (dashboard page) and "/readings" (CSV: percent,ON|OFF,status)
// and starts the server. Call server.handleClient() from the main loop.
void web_begin(WebServer &server, TelemetryProvider provider);

#endif

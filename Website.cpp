#include "Website.h"

static WebServer *srv = nullptr;
static TelemetryProvider getTelemetry = nullptr;

static const char *statusColor(const char *status) {
  return strcmp(status, "NORMAL") == 0 ? "green" : "orange";
}

static String buildPage(const Telemetry &t) {
  const char *ledState = t.alarm ? "ON" : "OFF";
  const char *ledColor = t.alarm ? "#cf5953" : "green";

  String p;
  p.reserve(4096);
  p += "<!DOCTYPE html><html><head>";
  p += "<title>Water Monitoring System</title>";
  p += "<meta name='viewport' content='width=device-width,initial-scale=1.0'>";
  p += "<link href='https://fonts.googleapis.com/css?family=Open+Sans:300,400,600' rel='stylesheet'>";
  p += "<link rel='stylesheet' href='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.5.1/css/all.min.css'>";

  p += "<style>";
  p += "html{font-family:'Open Sans',sans-serif;display:block;margin:0 auto;text-align:center;color:#444;}";
  p += "body{margin:10px;}";
  p += "h1{margin:20px auto 10px;color:#007bff;}";
  p += "h3{margin:10px auto 20px;}";
  p += ".side-by-side{display:table-cell;vertical-align:middle;position:relative;}";
  p += ".text{font-weight:600;font-size:19px;width:200px;}";
  p += ".reading{font-weight:300;font-size:50px;padding-right:25px;}";
  p += ".water-level .reading{color:#3B97D3;}";
  p += ".superscript{font-size:17px;font-weight:600;position:absolute;top:10px;}";
  p += ".data{padding:15px;border-bottom:1px solid #eee;}";
  p += ".container{display:table;margin:20px auto;border:3px solid #007bff;border-radius:10px;background-color:#f9f9f9;}";
  p += ".icon{width:65px;text-align:center;}";
  p += "</style></head><body>";

  p += "<h1>Water Monitoring System</h1>";
  p += "<h3>Current Status - Web server IP</h3>";
  p += "<div class='sub-header'>";
  p += "<img width='400px' height='300px' src='https://accautomation.ca/wp-content/uploads/2019/10/Click-PLC-PID-using-Factory-IO-010-min.jpg'>";
  p += "</div>";

  p += "<div class='container'>";

  // Card 1: water level (%)
  p += "<div class='data water-level'>";
  p += "<div class='side-by-side icon'><i class='fas fa-water fa-3x' style='color:#3B97D3;'></i></div>";
  p += "<div class='side-by-side text'>Water Level</div>";
  p += "<div class='side-by-side reading'>" + String(t.percent, 1) + "<span class='superscript'>%</span></div>";
  p += "</div>";

  // Card 2: alarm LED state
  p += "<div class='data led-state'>";
  p += "<div class='side-by-side icon'><i id='led-icon' class='fas fa-lightbulb fa-3x' style='color:";
  p += ledColor;
  p += ";'></i></div>";
  p += "<div class='side-by-side text'>LED Status</div>";
  p += "<div id='led-reading' class='side-by-side reading' style='color:";
  p += ledColor;
  p += ";'>";
  p += ledState;
  p += "</div></div>";

  // Card 3: water status
  p += "<div class='data water-status'>";
  p += "<div class='side-by-side icon'><i id='status-icon' class='fas fa-jar fa-3x' style='color:";
  p += statusColor(t.status);
  p += ";'></i></div>";
  p += "<div class='side-by-side text'>Water Status</div>";
  p += "<div id='status-reading' class='side-by-side reading' style='color:";
  p += statusColor(t.status);
  p += ";'>";
  p += t.status;
  p += "</div></div>";

  p += "</div>";  // container

  // Live update: poll /readings every 500 ms (AJAX), no page reload.
  p += "<script>";
  p += "function upd(){var x=new XMLHttpRequest();";
  p += "x.onreadystatechange=function(){if(this.readyState==4&&this.status==200){";
  p += "var r=this.responseText.split(',');";
  p += "document.querySelector('.water-level .reading').innerHTML=r[0]+\"<span class='superscript'>%</span>\";";
  p += "var lc=(r[1]=='ON')?'#cf5953':'green';";
  p += "var lr=document.getElementById('led-reading');lr.innerHTML=r[1];lr.style.color=lc;";
  p += "document.getElementById('led-icon').style.color=lc;";
  p += "var sc=(r[2]=='NORMAL')?'green':'orange';";
  p += "var sr=document.getElementById('status-reading');sr.innerHTML=r[2];sr.style.color=sc;";
  p += "document.getElementById('status-icon').style.color=sc;";
  p += "}};x.open('GET','/readings',true);x.send();}";
  p += "setInterval(upd,500);";
  p += "</script></body></html>";
  return p;
}

static void handleRoot() {
  srv->send(200, "text/html", buildPage(getTelemetry()));
}

static void handleReadings() {
  const Telemetry t = getTelemetry();
  String data = String(t.percent, 1);
  data += ',';
  data += t.alarm ? "ON" : "OFF";
  data += ',';
  data += t.status;
  srv->send(200, "text/plain", data);
}

static void handleNotFound() {
  srv->send(404, "text/plain", "Not found");
}

void web_begin(WebServer &server, TelemetryProvider provider) {
  srv = &server;
  getTelemetry = provider;
  server.on("/", handleRoot);
  server.on("/readings", handleReadings);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started");
}

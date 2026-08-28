#include "WebConfig.h"
#include "Settings.h"
#include "LCD_Image.h"
#include "RGB_lamp.h"
#include "Display_ST7789.h"
#include "SD_Card.h"
#include "LCD_Text.h"

#include <WiFi.h>
#include <WebServer.h>

static WebServer server(80);
static bool configActive = false;
static bool uploadInProgress = false;
static File uploadFile;
static String uploadPath;
static unsigned long bootPressStart = 0;
static bool bootWasHeld = false;

// ---------------------------------------------------------------------------
// Mobile-friendly config page (resize + upload in browser)
// ---------------------------------------------------------------------------
static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mini Photo Frame</title>
<style>
  :root { --bg:#0f1419; --card:#1a2332; --accent:#6c9eff; --text:#e8eef7; --muted:#8b9bb4; }
  * { box-sizing:border-box; }
  body { font-family:system-ui,-apple-system,sans-serif; background:var(--bg); color:var(--text); margin:0; padding:16px; line-height:1.5; }
  h1 { font-size:1.35rem; margin:0 0 4px; }
  .sub { color:var(--muted); font-size:0.85rem; margin-bottom:20px; }
  section { background:var(--card); border-radius:12px; padding:16px; margin-bottom:16px; }
  h2 { font-size:1rem; margin:0 0 12px; color:var(--accent); }
  label { display:block; margin:10px 0 4px; font-size:0.9rem; }
  input[type=number], input[type=range], select { width:100%; padding:10px; border-radius:8px; border:1px solid #334; background:#0d1117; color:var(--text); }
  input[type=color] { width:100%; height:44px; border:none; border-radius:8px; cursor:pointer; }
  .row { display:flex; gap:12px; align-items:center; }
  .row label { flex:1; margin:0; }
  button { width:100%; padding:14px; margin-top:12px; border:none; border-radius:10px; font-size:1rem; font-weight:600; cursor:pointer; }
  .primary { background:var(--accent); color:#0f1419; }
  .secondary { background:#334155; color:var(--text); }
  .ok { background:#166534; color:#fff; }
  #preview { display:block; max-width:172px; margin:12px auto; border-radius:8px; border:2px solid #334; image-rendering:pixelated; }
  #status { min-height:1.2em; font-size:0.9rem; color:#86efac; text-align:center; margin-top:8px; }
  footer { text-align:center; font-size:0.8rem; color:var(--muted); margin-top:24px; padding-top:16px; border-top:1px solid #334; }
  footer a { color:var(--accent); text-decoration:none; }
  .hidden { display:none; }
  .gallery { display:grid; grid-template-columns:repeat(auto-fill,minmax(110px,1fr)); gap:12px; margin-top:8px; }
  .gallery-item { background:#0d1117; border-radius:8px; padding:8px; text-align:center; border:1px solid #334; }
  .gallery-item img { width:100%; max-width:172px; border-radius:4px; image-rendering:pixelated; background:#000; }
  .gallery-item .name { font-size:0.65rem; color:var(--muted); word-break:break-all; margin:6px 0 4px; }
  .gallery-item .del { background:#991b1b; color:#fff; padding:8px; margin-top:4px; font-size:0.8rem; width:100%; border:none; border-radius:6px; cursor:pointer; }
  .gallery-empty { color:var(--muted); font-size:0.9rem; text-align:center; padding:12px 0; }
</style>
</head>
<body>
<h1>Mini Photo Frame</h1>
<p class="sub">Hold BOOT 3s &middot; WiFi: esp32 mini frame (open) &middot; http://192.168.4.1</p>

<section>
<h2>Slideshow</h2>
<label>Duration between photos (seconds)</label>
<input type="number" id="slideSeconds" min="1" max="120" value="5">
<label>Photo order</label>
<select id="randomOrder">
  <option value="1">Random</option>
  <option value="0">Sequential</option>
</select>
</section>

<section>
<h2>RGB LED</h2>
<label>LED intensity (%)</label>
<input type="range" id="ledIntensity" min="0" max="100" value="80">
<span id="intVal">80</span>%
<label>LED color mode</label>
<select id="ledRandomColor">
  <option value="1">Random color per photo</option>
  <option value="0">Fixed color</option>
</select>
<div id="fixedColorWrap">
  <label>Fixed color</label>
  <input type="color" id="ledColor" value="#c878ff">
</div>
</section>

<section>
<h2>Upload photo</h2>
<p class="sub" style="margin-top:0">Auto-resized to 172&times;320 for the display</p>
<input type="file" id="photoInput" accept="image/*">
<canvas id="canvas" width="172" height="320" class="hidden"></canvas>
<img id="preview" alt="Preview" class="hidden">
<button type="button" class="primary" id="uploadBtn" disabled>Upload photo</button>
</section>

<section>
<h2>Photos on device</h2>
<p class="sub" style="margin-top:0">Tap delete to remove a photo from the SD card</p>
<div id="gallery" class="gallery"><p class="gallery-empty">Loading…</p></div>
<button type="button" class="secondary" id="refreshGallery">Refresh list</button>
</section>

<button type="button" class="secondary" id="saveBtn">Save settings</button>
<button type="button" class="ok" id="exitBtn">Resume slideshow</button>
<div id="status"></div>

<footer>
  Developed by <a href="https://metaverseprofessional.tech/" target="_blank" rel="noopener">Metaverse Professional</a><br>
  Author: <a href="https://enriquegamboa.info/" target="_blank" rel="noopener">Enrique Gamboa</a>
</footer>

<script>
const W=172,H=320;
const $=id=>document.getElementById(id);
const status=msg=>{$('status').textContent=msg;};

function hexToRgb(hex){
  const m=/^#?([a-f\d]{2})([a-f\d]{2})([a-f\d]{2})$/i.exec(hex);
  return m?{r:parseInt(m[1],16),g:parseInt(m[2],16),b:parseInt(m[3],16)}:{r:200,g:120,b:255};
}
function rgbToHex(r,g,b){
  return '#'+[r,g,b].map(v=>v.toString(16).padStart(2,'0')).join('');
}

async function loadSettings(){
  const r=await fetch('/api/settings');
  const s=await r.json();
  $('slideSeconds').value=s.slideSeconds;
  $('randomOrder').value=s.randomOrder?1:0;
  $('ledIntensity').value=s.ledIntensity;
  $('intVal').textContent=s.ledIntensity;
  $('ledRandomColor').value=s.ledRandomColor?1:0;
  $('ledColor').value=rgbToHex(s.ledR,s.ledG,s.ledB);
  toggleFixed();
}

function toggleFixed(){
  $('fixedColorWrap').classList.toggle('hidden',$('ledRandomColor').value==='1');
}

function settingsPayload(){
  const c=hexToRgb($('ledColor').value);
  const fd=new FormData();
  fd.append('slideSeconds',$('slideSeconds').value);
  fd.append('randomOrder',$('randomOrder').value);
  fd.append('ledIntensity',$('ledIntensity').value);
  fd.append('ledRandomColor',$('ledRandomColor').value);
  fd.append('ledR',c.r); fd.append('ledG',c.g); fd.append('ledB',c.b);
  return fd;
}

$('ledIntensity').oninput=()=>{$('intVal').textContent=$('ledIntensity').value;};
$('ledRandomColor').onchange=toggleFixed;

$('saveBtn').onclick=async()=>{
  const r=await fetch('/api/settings',{method:'POST',body:settingsPayload()});
  status(r.ok?'Settings saved.':'Save failed.');
};

let pngBlob=null;
$('photoInput').onchange=async e=>{
  const file=e.target.files[0];
  if(!file)return;
  const img=new Image();
  img.onload=()=>{
    const cv=$('canvas'),ctx=cv.getContext('2d');
    const scale=Math.max(W/img.width,H/img.height);
    const sw=img.width*scale, sh=img.height*scale;
    ctx.fillStyle='#000'; ctx.fillRect(0,0,W,H);
    ctx.drawImage(img,(W-sw)/2,(H-sh)/2,sw,sh);
    $('preview').src=cv.toDataURL('image/png');
    $('preview').classList.remove('hidden');
    cv.toBlob(b=>{pngBlob=b; $('uploadBtn').disabled=!b;},'image/png');
  };
  img.src=URL.createObjectURL(file);
};

$('uploadBtn').onclick=async()=>{
  if(!pngBlob){return;}
  status('Uploading…');
  const fd=new FormData();
  fd.append('photo',pngBlob,'photo.png');
  for (const [k,v] of settingsPayload()) fd.append(k,v);
  const r=await fetch('/upload',{method:'POST',body:fd});
  status(r.ok?'Photo uploaded!':'Upload failed.');
  if(r.ok){pngBlob=null; $('uploadBtn').disabled=true; $('photoInput').value=''; loadGallery();}
};

async function loadGallery(){
  const gal=$('gallery');
  try{
    const r=await fetch('/api/photos');
    const photos=await r.json();
    gal.innerHTML='';
    if(!photos.length){
      gal.innerHTML='<p class="gallery-empty">No photos on SD card.</p>';
      return;
    }
    photos.forEach(p=>{
      const div=document.createElement('div');
      div.className='gallery-item';
      const img=document.createElement('img');
      img.src='/photos/'+encodeURIComponent(p.name);
      img.alt=p.name;
      const nm=document.createElement('div');
      nm.className='name';
      nm.textContent=p.name;
      const btn=document.createElement('button');
      btn.className='del';
      btn.textContent='Delete';
      btn.onclick=async()=>{
        if(!confirm('Delete '+p.name+'?'))return;
        const fd=new FormData();
        fd.append('name',p.name);
        const dr=await fetch('/api/photos/delete',{method:'POST',body:fd});
        if(dr.ok){status('Deleted '+p.name); loadGallery();}
        else status('Delete failed.');
      };
      div.appendChild(img);
      div.appendChild(nm);
      div.appendChild(btn);
      gal.appendChild(div);
    });
  }catch(e){
    gal.innerHTML='<p class="gallery-empty">Could not load photos.</p>';
  }
}

$('refreshGallery').onclick=loadGallery;

$('exitBtn').onclick=async()=>{
  await fetch('/api/exit',{method:'POST'});
  status('Slideshow resumed. You can close this page.');
};

loadSettings();
loadGallery();
</script>
</body>
</html>
)rawliteral";

static String settingsToJson(void) {
  FrameSettings &s = Settings_Get();
  String j = "{";
  j += "\"slideSeconds\":" + String(s.slideSeconds) + ",";
  j += "\"randomOrder\":" + String(s.randomOrder ? "true" : "false") + ",";
  j += "\"ledIntensity\":" + String(s.ledIntensity) + ",";
  j += "\"ledRandomColor\":" + String(s.ledRandomColor ? "true" : "false") + ",";
  j += "\"ledR\":" + String(s.ledR) + ",";
  j += "\"ledG\":" + String(s.ledG) + ",";
  j += "\"ledB\":" + String(s.ledB);
  j += "}";
  return j;
}

static void applyPostedSettings(void) {
  FrameSettings &s = Settings_Get();
  if (server.hasArg("slideSeconds")) {
    s.slideSeconds = (uint16_t)server.arg("slideSeconds").toInt();
  }
  if (server.hasArg("randomOrder")) {
    s.randomOrder = server.arg("randomOrder").toInt() != 0;
  }
  if (server.hasArg("ledIntensity")) {
    s.ledIntensity = (uint8_t)server.arg("ledIntensity").toInt();
  }
  if (server.hasArg("ledRandomColor")) {
    s.ledRandomColor = server.arg("ledRandomColor").toInt() != 0;
  }
  if (server.hasArg("ledR")) {
    s.ledR = (uint8_t)server.arg("ledR").toInt();
  }
  if (server.hasArg("ledG")) {
    s.ledG = (uint8_t)server.arg("ledG").toInt();
  }
  if (server.hasArg("ledB")) {
    s.ledB = (uint8_t)server.arg("ledB").toInt();
  }
  Settings_Save();
  Apply_Photo_Led_Color();
  Image_Slideshow_ResetTimer();
}

static void handleRoot(void) {
  server.send_P(200, "text/html", INDEX_HTML);
}

static void handleGetSettings(void) {
  server.send(200, "application/json", settingsToJson());
}

static void handlePostSettings(void) {
  applyPostedSettings();
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handleExit(void) {
  server.send(200, "application/json", "{\"ok\":true}");
  delay(100);
  WebConfig_Exit();
}

static void handleUploadDone(void) {
  applyPostedSettings();
  server.send(200, "application/json", "{\"ok\":true}");
  Search_Image("/", ".png");
  if (Image_CNT > 0) {
    Now_Image = Image_CNT - 1;
    Display_Image("/", ".png", Now_Image);
  }
  Image_Slideshow_ResetTimer();
}

static String jsonEscape(const String &s) {
  String o;
  o.reserve(s.length() + 8);
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"') {
      o += "\\\"";
    } else if (c == '\\') {
      o += "\\\\";
    } else {
      o += c;
    }
  }
  return o;
}

static String baseName(const String &path) {
  int idx = path.lastIndexOf('/');
  if (idx >= 0) {
    return path.substring(idx + 1);
  }
  return path;
}

static bool isSafePngName(const String &name) {
  if (name.length() == 0 || name.length() > 80) {
    return false;
  }
  if (name.indexOf('/') >= 0 || name.indexOf('\\') >= 0 || name.indexOf("..") >= 0) {
    return false;
  }
  if (name.length() < 4) {
    return false;
  }
  String ext = name.substring(name.length() - 4);
  ext.toLowerCase();
  return ext == ".png";
}

static void handleListPhotos(void) {
  File root = SD_MMC.open("/");
  if (!root || !root.isDirectory()) {
    server.send(500, "application/json", "[]");
    return;
  }

  String json = "[";
  bool first = true;
  File entry = root.openNextFile();
  while (entry) {
    if (!entry.isDirectory()) {
      String name = baseName(String(entry.name()));
      if (isSafePngName(name)) {
        if (!first) {
          json += ",";
        }
        first = false;
        json += "{\"name\":\"" + jsonEscape(name) + "\",\"size\":" + String(entry.size()) + "}";
      }
    }
    entry.close();
    entry = root.openNextFile();
  }
  root.close();
  json += "]";
  server.send(200, "application/json", json);
}

static void handleDeletePhoto(void) {
  if (!server.hasArg("name")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing name\"}");
    return;
  }
  String name = server.arg("name");
  if (!isSafePngName(name)) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid name\"}");
    return;
  }
  String path = "/" + name;
  if (!SD_MMC.exists(path)) {
    server.send(404, "application/json", "{\"ok\":false,\"error\":\"not found\"}");
    return;
  }
  if (!SD_MMC.remove(path)) {
    server.send(500, "application/json", "{\"ok\":false,\"error\":\"remove failed\"}");
    return;
  }
  Serial.printf("Deleted: %s\n", path.c_str());
  Search_Image("/", ".png");
  if (Image_CNT == 0) {
    Now_Image = 0;
  } else if (Now_Image >= Image_CNT) {
    Now_Image = 0;
    Display_Image("/", ".png", Now_Image);
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handleServePhoto(void) {
  if (server.method() != HTTP_GET) {
    server.send(405, "text/plain", "Method not allowed");
    return;
  }
  String uri = server.uri();
  if (!uri.startsWith("/photos/")) {
    server.send(404, "text/plain", "Not found");
    return;
  }
  String name = uri.substring(8);
  name.replace("%20", " ");
  if (!isSafePngName(name)) {
    server.send(400, "text/plain", "Bad filename");
    return;
  }
  String path = "/" + name;
  if (!SD_MMC.exists(path)) {
    server.send(404, "text/plain", "Not found");
    return;
  }
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) {
    server.send(500, "text/plain", "Open failed");
    return;
  }
  server.streamFile(f, "image/png");
  f.close();
}

static void handleNotFound(void) {
  if (server.uri().startsWith("/photos/")) {
    handleServePhoto();
    return;
  }
  server.send(404, "text/plain", "Not found");
}

static void handleUploadData(void) {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    uploadInProgress = true;
    uploadPath = "/up_" + String(millis()) + ".png";
    uploadFile = SD_MMC.open(uploadPath, FILE_WRITE);
    Serial.printf("Upload start: %s\n", uploadPath.c_str());
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (uploadFile) {
      uploadFile.write(up.buf, up.currentSize);
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (uploadFile) {
      uploadFile.close();
    }
    Serial.printf("Upload done: %s (%u bytes)\n", uploadPath.c_str(), up.totalSize);
    uploadInProgress = false;
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (uploadFile) {
      uploadFile.close();
      SD_MMC.remove(uploadPath);
    }
    uploadInProgress = false;
  }
}

bool WebConfig_IsActive(void) {
  return configActive;
}

void WebConfig_Enter(void) {
  if (configActive) {
    return;
  }
  configActive = true;
  Serial.println("Entering WiFi config mode…");

  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_AP_SSID);  // open network, no password
  delay(200);
  IPAddress ip = WiFi.softAPIP();
  Serial.printf("AP: %s (open)  http://%s\n", WIFI_AP_SSID, ip.toString().c_str());

  Set_Backlight(90);
  Set_Color(80, 80, 200);
  LCD_ShowConfigScreen(WIFI_AP_SSID, ip.toString().c_str());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/settings", HTTP_GET, handleGetSettings);
  server.on("/api/settings", HTTP_POST, handlePostSettings);
  server.on("/api/exit", HTTP_POST, handleExit);
  server.on("/api/photos", HTTP_GET, handleListPhotos);
  server.on("/api/photos/delete", HTTP_POST, handleDeletePhoto);
  server.on("/upload", HTTP_POST, handleUploadDone, handleUploadData);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Web server started");
}

void WebConfig_Exit(void) {
  if (!configActive) {
    return;
  }
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  configActive = false;
  Serial.println("Config mode exited — slideshow resumed");
  Search_Image("/", ".png");
  if (Image_CNT > 0) {
    if (Now_Image >= Image_CNT) {
      Now_Image = 0;
    }
    Display_Image("/", ".png", Now_Image);
  }
  Image_Slideshow_ResetTimer();
}

void WebConfig_Loop(void) {
  if (configActive) {
    server.handleClient();
  }
}

void BootButton_Init(void) {
  pinMode(BOOT_KEY_PIN, INPUT_PULLUP);
}

void BootButton_Update(void) {
  bool pressed = (digitalRead(BOOT_KEY_PIN) == LOW);

  if (configActive) {
    // Short press BOOT to exit config mode
    if (pressed && !bootWasHeld) {
      bootPressStart = millis();
      bootWasHeld = true;
    }
    if (!pressed && bootWasHeld) {
      bootWasHeld = false;
      if (millis() - bootPressStart < BOOT_HOLD_MS) {
        WebConfig_Exit();
      }
    }
    return;
  }

  if (pressed) {
    if (bootPressStart == 0) {
      bootPressStart = millis();
    } else if (millis() - bootPressStart >= BOOT_HOLD_MS) {
      bootPressStart = 0;
      WebConfig_Enter();
    }
  } else {
    bootPressStart = 0;
  }
}

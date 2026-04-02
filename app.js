/* ==========================================
   ESP32 Robot Controller — Application Logic
   BLE Communication + UI Controls
   ========================================== */

// =====================
// BLE UART SERVICE UUIDs
// (Nordic UART — must match ESP32 code)
// =====================
const BLE_SERVICE_UUID        = '6e400001-b5a3-f393-e0a9-e50e24dcca9e';
const BLE_CHAR_RX_UUID        = '6e400002-b5a3-f393-e0a9-e50e24dcca9e'; // Write to ESP32
const BLE_CHAR_TX_UUID        = '6e400003-b5a3-f393-e0a9-e50e24dcca9e'; // Notify from ESP32

// =====================
// STATE
// =====================
let bleDevice      = null;
let bleServer      = null;
let rxCharacteristic = null; // We write TO this (ESP32 receives)
let isConnected    = false;

// =====================
// DOM ELEMENTS
// =====================
const connectBtn   = document.getElementById('connectBtn');
const statusDot    = document.getElementById('status-dot');
const statusText   = document.getElementById('status-text');
const logArea      = document.getElementById('log');
const homeBtn      = document.getElementById('homeBtn');

const sliders = {
  1: document.getElementById('servo1'),
  2: document.getElementById('servo2'),
  3: document.getElementById('servo3'),
  4: document.getElementById('servo4'),
};

const angleDisplays = {
  1: document.getElementById('angle1'),
  2: document.getElementById('angle2'),
  3: document.getElementById('angle3'),
  4: document.getElementById('angle4'),
};

const dpadBtns = {
  F: document.getElementById('btnForward'),
  B: document.getElementById('btnBackward'),
  L: document.getElementById('btnLeft'),
  R: document.getElementById('btnRight'),
  S: document.getElementById('btnStop'),
};

// =====================
// LOGGING
// =====================
function log(msg) {
  const time = new Date().toLocaleTimeString();
  logArea.textContent = `[${time}] ${msg}`;
  console.log(`[${time}] ${msg}`);
}

// =====================
// BLE CONNECTION
// =====================
async function connectBLE() {
  // If already connected, disconnect
  if (isConnected && bleDevice && bleDevice.gatt.connected) {
    bleDevice.gatt.disconnect();
    return;
  }

  // Check browser support
  if (!navigator.bluetooth) {
    log('❌ Bluetooth not supported. Use Chrome on Android.');
    alert('Web Bluetooth is not supported in this browser.\n\nPlease open this page in Google Chrome on an Android device.');
    return;
  }

  try {
    log('🔍 Scanning for ESP32_ROBOT…');

    // Request the BLE device
    bleDevice = await navigator.bluetooth.requestDevice({
      filters: [{ name: 'ESP32_ROBOT' }],
      optionalServices: [BLE_SERVICE_UUID],
    });

    // Listen for disconnect
    bleDevice.addEventListener('gattserverdisconnected', onDisconnected);

    log('📡 Connecting…');

    // Connect to GATT server
    bleServer = await bleDevice.gatt.connect();

    // Get the UART service
    const service = await bleServer.getPrimaryService(BLE_SERVICE_UUID);

    // Get the RX characteristic (we write commands to this)
    rxCharacteristic = await service.getCharacteristic(BLE_CHAR_RX_UUID);

    // Optionally subscribe to TX notifications (feedback from ESP32)
    try {
      const txChar = await service.getCharacteristic(BLE_CHAR_TX_UUID);
      await txChar.startNotifications();
      txChar.addEventListener('characteristicvaluechanged', onBLENotification);
    } catch (e) {
      console.warn('TX notifications not available:', e);
    }

    setConnected(true);
    log('✅ Connected to ESP32_ROBOT!');

  } catch (err) {
    if (err.name === 'NotFoundError') {
      log('⚠️ No device selected.');
    } else {
      log('❌ Connection failed: ' + err.message);
      console.error(err);
    }
  }
}

function onDisconnected() {
  setConnected(false);
  log('🔌 Disconnected from ESP32.');
}

function onBLENotification(event) {
  const decoder = new TextDecoder();
  const value = decoder.decode(event.target.value);
  log('📨 ESP32: ' + value.trim());
}

function setConnected(connected) {
  isConnected = connected;
  statusDot.className = 'status-dot ' + (connected ? 'connected' : 'disconnected');
  statusText.textContent = connected ? 'Connected' : 'Disconnected';
  connectBtn.textContent = connected ? '🔗 Disconnect' : '🔗 Connect';
  connectBtn.classList.toggle('connected', connected);
}

// =====================
// SEND COMMAND VIA BLE
// =====================
async function sendCommand(command) {
  if (!isConnected || !rxCharacteristic) {
    log('⚠️ Not connected — tap "Connect" first');
    return;
  }

  try {
    const encoder = new TextEncoder();
    await rxCharacteristic.writeValue(encoder.encode(command));
    log('📤 Sent: ' + command);
  } catch (err) {
    log('❌ Send failed: ' + err.message);
    console.error(err);
  }
}

// =====================
// SERVO SLIDER HANDLERS
// =====================
for (const [num, slider] of Object.entries(sliders)) {
  // Update angle display on input (real-time while dragging)
  slider.addEventListener('input', () => {
    angleDisplays[num].textContent = slider.value + '°';
  });

  // Send command on change (when user releases the slider)
  slider.addEventListener('change', () => {
    const angle = slider.value;
    angleDisplays[num].textContent = angle + '°';
    sendCommand(num + ' ' + angle);
  });
}

// =====================
// D-PAD BUTTON HANDLERS
// Hold to move, release to stop
// =====================
for (const [cmd, btn] of Object.entries(dpadBtns)) {
  // The stop button behaves differently — just sends 'S' on tap
  if (cmd === 'S') {
    btn.addEventListener('mousedown',  () => { btn.classList.add('active'); sendCommand('S'); });
    btn.addEventListener('mouseup',    () => { btn.classList.remove('active'); });
    btn.addEventListener('mouseleave', () => { btn.classList.remove('active'); });
    btn.addEventListener('touchstart', (e) => { e.preventDefault(); btn.classList.add('active'); sendCommand('S'); });
    btn.addEventListener('touchend',   (e) => { e.preventDefault(); btn.classList.remove('active'); });
    continue;
  }

  // Direction buttons: send command on press, send 'S' on release
  btn.addEventListener('mousedown', () => {
    btn.classList.add('active');
    sendCommand(cmd);
  });
  btn.addEventListener('mouseup', () => {
    btn.classList.remove('active');
    sendCommand('S');
  });
  btn.addEventListener('mouseleave', () => {
    btn.classList.remove('active');
    sendCommand('S');
  });

  // Touch events for mobile
  btn.addEventListener('touchstart', (e) => {
    e.preventDefault();
    btn.classList.add('active');
    sendCommand(cmd);
  });
  btn.addEventListener('touchend', (e) => {
    e.preventDefault();
    btn.classList.remove('active');
    sendCommand('S');
  });
  btn.addEventListener('touchcancel', (e) => {
    e.preventDefault();
    btn.classList.remove('active');
    sendCommand('S');
  });
}

// =====================
// HOME BUTTON
// =====================
homeBtn.addEventListener('click', () => {
  sendCommand('H');

  // Reset sliders to home positions
  sliders[1].value = 90;  angleDisplays[1].textContent = '90°';
  sliders[2].value = 0;   angleDisplays[2].textContent = '0°';
  sliders[3].value = 0;   angleDisplays[3].textContent = '0°';
  sliders[4].value = 0;   angleDisplays[4].textContent = '0°';

  log('🏠 Home position');
});

// =====================
// CONNECT BUTTON
// =====================
connectBtn.addEventListener('click', connectBLE);

// =====================
// INIT LOG
// =====================
log('Ready — tap "Connect" to pair with your robot');

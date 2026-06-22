/**
 * server.js — Custom Fullstack Backend cho ESP32
 * =========================================
 * - Lắng nghe kết nối POST từ ESP32 tại `/api/esp32/sync`
 * - Giao tiếp thời gian thực với Web UI thông qua Socket.IO
 */

const express = require('express');
const http = require('http');
const path = require('path');
const { Server } = require('socket.io');
const cors = require('cors');

const app = express();
const server = http.createServer(app);

// Bật CORS
app.use(cors());
app.use(express.json());

// Trục xuất thư mục tĩnh (chứa index.html)
app.use(express.static(path.join(__dirname, 'public')));

// Thiết lập Socket.IO
const io = new Server(server, {
  cors: { origin: '*', methods: ['GET', 'POST'] }
});

/* ========================================================
   QUẢN LÝ TRẠNG THÁI (STATE MANAGEMENT)
======================================================== */
// actualState: Trạng thái thật sự đọc từ ESP32 gửi lên
const actualState = { 0: 0, 1: 0, 2: 0, 3: 0, 4: 0, 5: 0 };

// targetState: Lệnh điều khiển từ Web xuống ESP32
const targetState = { 0: 0, 1: 0, 2: 0, 3: 0, 4: 0 };

const commandTimestamps = {}; // Dùng để đo lường thời gian phản hồi
let lastResponseTime = 0; // Lưu thời gian phản hồi gần nhất

let espLastSeen = 0;
let isEspConnected = false;

// Broadcast cho tất cả user đang mở Web
function broadcast(event, data) {
  io.emit(event, data);
}

// Kiểm tra kết nối ESP32 (ping timeout)
setInterval(() => {
  const wasConnected = isEspConnected;
  // Nếu ESP32 không gọi api/sync trong 3 giây -> Mất kết nối
  isEspConnected = (Date.now() - espLastSeen) < 3000;
  
  if (wasConnected !== isEspConnected) {
    broadcast('IOT_status', { 
      status: isEspConnected ? 'connected' : 'disconnected'
    });
    console.log(`[Hệ thống] Trạng thái ESP32: ${isEspConnected ? 'ONLINE' : 'OFFLINE'}`);
  }
}, 1000);

/* ========================================================
   API DÀNH CHO ESP32 (THAY THẾ BLYNK)
======================================================== */
app.post('/api/esp32/sync', (req, res) => {
  const espState = req.body;
  espLastSeen = Date.now();
  
  if (!isEspConnected) {
    isEspConnected = true;
    broadcast('IOT_status', { status: 'connected' });
  }

  // Cập nhật trạng thái thực tế từ ESP32
  for (let pin = 0; pin <= 5; pin++) {
    const key = `V${pin}`;
    if (espState[key] !== undefined) {
      const val = parseInt(espState[key], 10);
      if (actualState[pin] !== val) {
        actualState[pin] = val;
        
        // Đo thời gian phản hồi (nếu khớp với lệnh web yêu cầu)
        if (commandTimestamps[pin] !== undefined && actualState[pin] === targetState[pin]) {
          lastResponseTime = Date.now() - commandTimestamps[pin];
          broadcast('ping_update', { time: lastResponseTime });
          delete commandTimestamps[pin];
        }

        // Bắn tín hiệu sang Web báo thay đổi trạng thái
        broadcast('pin_update', { pin, val });
      }
    }
  }

  // Xóa lệnh Đăng ký / Xóa vân tay nếu ESP32 đã bắt đầu thực thi
  if (espState['V2'] == 1) targetState[2] = 0;
  if (espState['V3'] == 1) targetState[3] = 0;

  // Trả về Target State để ESP32 điều khiển Relay / Cửa / Vân tay
  res.json({
    V0: targetState[0],
    V1: targetState[1],
    V2: targetState[2],
    V3: targetState[3],
    V4: targetState[4]
  });
});

/* ========================================================
   API DÀNH CHO WEB FRONTEND
======================================================== */
app.get('/api/pins', (req, res) => {
  res.json({ ok: true, pins: actualState, connected: isEspConnected });
});

app.post('/api/pins/:pin', (req, res) => {
  const pin = parseInt(req.params.pin, 10);
  const val = parseInt(req.body?.val ?? 0, 10);

  if (isNaN(pin) || pin < 0 || pin > 4) {
    return res.status(400).json({ ok: false, error: 'Chỉ hỗ trợ V0-V4' });
  }

  // Ghi nhận lệnh điều khiển và bắt đầu tính giờ
  targetState[pin] = val;
  commandTimestamps[pin] = Date.now();

  // Cập nhật ảo (optimistic) trên giao diện Web trước
  broadcast('pin_update', { pin, val });

  res.json({ ok: true, pin, val });
});

/* ========================================================
   SOCKET.IO DÀNH CHO WEB FRONTEND
======================================================== */
io.on('connection', (socket) => {
  console.log('[Web UI] Client mới truy cập:', socket.id);
  // Gửi snapshot trạng thái hiện tại cho web
  socket.emit('initial_state', {
    pins: actualState,
    connected: isEspConnected,
    ping: lastResponseTime
  });
});

const PORT = process.env.PORT || 3000;
server.listen(PORT, () => {
  console.log(`🚀 [Server] Đang chạy tại http://localhost:${PORT}`);
  console.log(`🔧 [API ESP32] http://quachtailoi.id.vn/api/esp32/sync`);
});

#ifndef WEB_BUILD_H
#define WEB_BUILD_H

const char* index_html PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Smart Door ESP32 Dashboard</title>
  <style>
    @import url('https://fonts.googleapis.com/css2?family=Inter:wght@400;600;800&display=swap');
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: 'Inter', sans-serif;
      background: linear-gradient(135deg, #0f172a, #1e293b);
      color: #f8fafc;
      min-height: 100vh;
      display: flex;
      flex-direction: column;
      align-items: center;
      padding: 20px;
    }
    .container {
      max-width: 600px;
      width: 100%;
      background: rgba(30, 41, 59, 0.7);
      padding: 30px;
      border-radius: 20px;
      box-shadow: 0 10px 30px rgba(0,0,0,0.5);
      backdrop-filter: blur(10px);
      border: 1px solid rgba(255,255,255,0.1);
    }
    h1 {
      text-align: center;
      margin-bottom: 30px;
      font-size: 24px;
      color: #38bdf8;
      text-transform: uppercase;
      letter-spacing: 2px;
    }
    .grid {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 20px;
    }
    .card {
      background: rgba(15, 23, 42, 0.6);
      padding: 20px;
      border-radius: 15px;
      text-align: center;
      border: 1px solid rgba(255,255,255,0.05);
      transition: transform 0.2s;
    }
    .card:hover { transform: translateY(-5px); }
    .card h2 { font-size: 16px; margin-bottom: 15px; color: #94a3b8; }
    
    /* Toggle Switch */
    .switch {
      position: relative;
      display: inline-block;
      width: 60px;
      height: 34px;
    }
    .switch input { opacity: 0; width: 0; height: 0; }
    .slider {
      position: absolute; cursor: pointer;
      top: 0; left: 0; right: 0; bottom: 0;
      background-color: #334155;
      transition: .4s; border-radius: 34px;
    }
    .slider:before {
      position: absolute; content: "";
      height: 26px; width: 26px; left: 4px; bottom: 4px;
      background-color: white;
      transition: .4s; border-radius: 50%;
    }
    input:checked + .slider { background-color: #10b981; box-shadow: 0 0 15px #10b981; }
    input:checked + .slider:before { transform: translateX(26px); }

    /* Action Buttons */
    .btn {
      width: 100%;
      padding: 12px;
      border: none;
      border-radius: 10px;
      font-size: 14px;
      font-weight: 600;
      color: white;
      cursor: pointer;
      transition: 0.3s;
      margin-top: 10px;
    }
    .btn-add { background: #3b82f6; box-shadow: 0 4px 15px rgba(59, 130, 246, 0.4); }
    .btn-add:hover { background: #2563eb; }
    .btn-remove { background: #ef4444; box-shadow: 0 4px 15px rgba(239, 68, 68, 0.4); }
    .btn-remove:hover { background: #dc2626; }
    
    .status-bar {
      margin-top: 30px;
      text-align: center;
      font-size: 14px;
      color: #94a3b8;
    }
    .status-bar span { color: #10b981; font-weight: bold; }
  </style>
</head>
<body>

<div class="container">
  <h1>ESP32 Dashboard</h1>
  
  <div class="grid">
    <div class="card">
      <h2>LED Phòng 1</h2>
      <label class="switch">
        <input type="checkbox" id="led1" onchange="toggleDevice('led1', this.checked)">
        <span class="slider"></span>
      </label>
    </div>
    <div class="card">
      <h2>LED Phòng 2</h2>
      <label class="switch">
        <input type="checkbox" id="led2" onchange="toggleDevice('led2', this.checked)">
        <span class="slider"></span>
      </label>
    </div>
    <div class="card">
      <h2>Khóa Cửa</h2>
      <label class="switch">
        <input type="checkbox" id="door" onchange="toggleDevice('door', this.checked)">
        <span class="slider"></span>
      </label>
    </div>
    <div class="card">
      <h2>Vân Tay</h2>
      <button class="btn btn-add" onclick="triggerAction('enroll')">Đăng Ký Mới</button>
      <button class="btn btn-remove" onclick="triggerAction('delete')">Xóa Vân Tay</button>
    </div>
  </div>

  <div class="status-bar">
    Trạng thái kết nối: <span id="conn-status">Đang tải...</span>
  </div>
</div>

<script>
  function fetchStatus() {
    fetch('/api/status')
      .then(res => res.json())
      .then(data => {
        document.getElementById('led1').checked = data.led1;
        document.getElementById('led2').checked = data.led2;
        document.getElementById('door').checked = data.door;
        document.getElementById('conn-status').innerText = 'Trực tuyến';
      })
      .catch(err => {
        document.getElementById('conn-status').innerText = 'Mất kết nối';
        document.getElementById('conn-status').style.color = '#ef4444';
      });
  }

  function toggleDevice(device, state) {
    fetch(`/api/control?device=${device}&state=${state ? 1 : 0}`)
      .then(res => res.json())
      .then(data => console.log('Success:', data))
      .catch(err => console.error('Error:', err));
  }

  function triggerAction(action) {
    fetch(`/api/action?type=${action}`)
      .then(res => res.json())
      .then(data => alert(`Đã gửi lệnh ${action} thành công! Hãy xem màn hình OLED trên mạch.`))
      .catch(err => alert('Lỗi kết nối tới ESP32!'));
  }

  // Poll status every 2 seconds
  setInterval(fetchStatus, 2000);
  fetchStatus(); // Initial fetch
</script>

</body>
</html>
)rawliteral";

#endif

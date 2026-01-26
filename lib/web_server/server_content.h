#ifndef WEB_CONTENT_H
#define WEB_CONTENT_H

// NOTE: VSCode may show errors in this file due to raw string literal syntax.
// This is a VSCode linting issue - the code compiles correctly.
// You can safely ignore red squiggles below.

static const char index_html[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name='viewport' content='width=device-width, initial-scale=1'>
    <title>LED Controller</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            text-align: center;
            margin: 50px;
            background: #1a1a1a;
            color: white;
        }
        h1 { color: #4CAF50; }
        .color-preview {
            width: 200px;
            height: 200px;
            margin: 20px auto;
            border: 3px solid white;
            border-radius: 10px;
        }
        h2 { color: #FFFFFF; }
        .color-preview {
            width: 100px;
            height: 100px;
            margin: 20px auto;
            border: 3px solid white;
            border-radius: 10px;
        }
        input[type='range'] {
            width: 100%;
            max-width: 300px;
            margin: 0 10px;
            flex: 1;
        }
        .slider-container {
            margin: 20px auto;
            max-width: 400px;
            display: flex;
            align-items: center;
            justify-content: center;
        }
        .slider-container span {
            width: 40px;
            text-align: left;
            margin-left: 10px;
            flex-shrink: 0;
        }
        label {
            width: 80px;
            text-align: right;
            margin-right: 10px;
            flex-shrink: 0;
        }
        #status {
            margin: 20px;
            padding: 10px;
            background: #333;
            border-radius: 5px;
        }
        .toggle-btn {
            padding: 15px 40px;
            font-size: 20px;
            margin: 20px;
            border: none;
            border-radius: 10px;
            cursor: pointer;
            font-weight: bold;
        }
        .toggle-btn.on {
            background: #4CAF50;
            color: white;
        }
        .toggle-btn.off {
            background: #f44336;
            color: white;
        }
        .rectangle-btn {
            padding: 10px 20px;
            margin: 5px;
            border: 2px solid #666;
            border-radius: 5px;
            cursor: pointer;
            font-weight: bold;
            color: white;
        }
        .arrow-left {
            width: 0;
            height: 0;
            border-top: 25px solid transparent;
            border-bottom: 25px solid transparent;
            border-right: 40px solid #f44336;
            cursor: pointer;
            display: inline-block;
            margin: 5px;
        }
        .arrow-left:hover {
            border-right-color: #ff6659;
            transform: scale(1.1);
        }
        .arrow-right {
            width: 0;
            height: 0;
            border-top: 25px solid transparent;
            border-bottom: 25px solid transparent;
            border-left: 40px solid #4CAF50;
            cursor: pointer;
            display: inline-block;
            margin: 5px;
        }
        .arrow-right:hover {
            border-left-color: #66BB6A;
            transform: scale(1.1);
        }
        .arrow-left, .arrow-right {
            -webkit-user-select: none;
            -moz-user-select: none;
            -ms-user-select: none;
            user-select: none;
        }
        .rectangle-btn:hover {
            border-color: white;
            transform: scale(1.05);
        }
        .rectangle-btn.active {
            border: 3px solid yellow;
            box-shadow: 0 0 10px yellow;
        }
    </style>
</head>
<body>
    <h1>ESP32 LED Controller</h1>
    <div id='status'>Connecting...</div>
    <button id='toggle' class='toggle-btn off' onclick='togglePower()'>OFF</button>
    <div style='margin: 20px;'>
        <button class='rectangle-btn' style='background: #ff0000;' onclick='setPreset(255,0,0)'>Red</button>
        <button class='rectangle-btn' style='background: #00ff00; color: black;' onclick='setPreset(0,255,0)'>Green</button>
        <button class='rectangle-btn' style='background: #0000ff;' onclick='setPreset(0,0,255)'>Blue</button>
        <button class='rectangle-btn' style='background: #ffff00; color: black;' onclick='setPreset(255,255,0)'>Yellow</button>
        <button class='rectangle-btn' style='background: #ff00ff;' onclick='setPreset(255,0,255)'>Magenta</button>
        <button class='rectangle-btn' style='background: #00ffff; color: black;' onclick='setPreset(0,255,255)'>Cyan</button>
        <button class='rectangle-btn' style='background: #ffffff; color: black;' onclick='setPreset(255,255,255)'>White</button>
        <br>
        <button class='rectangle-btn' style='background: #eb9d00; color: black;' onclick='setPreset(255,60,0)'>Warm Yellow</button>
        <button id='flash-btn' class='rectangle-btn' style='background: #ff6600;' onclick='toggleFlash()'>Party Mode</button>
        <br><br>
        <h2>Brightness</h2>
        <div class='arrow-left' onclick='turnDown()'></div>
        <div class='arrow-right' onclick='turnUp()'></div>
    <div class='color-preview' id='preview'></div>
    <div class='slider-container'>
        <label>Red:</label>
        <input type='range' id='red' min='0' max='255' value='0'>
        <span id='red-val'>0</span>
    </div>
    <div class='slider-container'>
        <label>Green:</label>
        <input type='range' id='green' min='0' max='255' value='0'>
        <span id='green-val'>0</span>
    </div>
    <div class='slider-container'>
        <label>Blue:</label>
        <input type='range' id='blue' min='0' max='255' value='0'>
        <span id='blue-val'>0</span>
    </div>
<script>
    console.log('Script starting...');
    console.log('Location:', window.location.href);
    console.log('Host:', window.location.host);
    
    const wsUrl = 'ws://' + window.location.host + '/ws';
    console.log('WebSocket URL:', wsUrl);
    
    const ws = new WebSocket(wsUrl);
    console.log('WebSocket object created');
    
    let isOn = false;
    let savedColor = {red: 0, green: 0, blue: 0};
    let flashMode = false;
    let flashInterval = null;
    let flashState = false;
    
    ws.onopen = () => {
        console.log('>>> WebSocket OPENED <<<');
        document.getElementById('status').textContent = 'Connected';
        document.getElementById('status').style.background = '#2d5016';
    };
    
    ws.onclose = (event) => {
        console.log('>>> WebSocket CLOSED <<<');
        console.log('Close code:', event.code);
        console.log('Close reason:', event.reason);
        console.log('Was clean:', event.wasClean);
        document.getElementById('status').textContent = 'Disconnected';
        document.getElementById('status').style.background = '#501616';
    };
    
    ws.onerror = (error) => {
        console.error('>>> WebSocket ERROR <<<');
        console.error('Error object:', error);
    };
    
    ws.onmessage = (event) => {
        console.log('>>> MESSAGE RECEIVED <<<');
        console.log('Raw data:', event.data);
        console.log('Data type:', typeof event.data);
        console.log('Data length:', event.data.length);
        
        try {
            const data = JSON.parse(event.data);
            console.log('JSON parsed successfully:', data);
            console.log('  red:', data.red);
            console.log('  green:', data.green);
            console.log('  blue:', data.blue);
            updateSliders(data.red, data.green, data.blue);
        } catch (error) {
            console.error('JSON parse error:', error);
        }
    };
    
    function updateSliders(r, g, b) {
        console.log('updateSliders called: R=' + r + ' G=' + g + ' B=' + b);
        
        document.getElementById('red').value = r;
        document.getElementById('green').value = g;
        document.getElementById('blue').value = b;
        document.getElementById('red-val').textContent = r;
        document.getElementById('green-val').textContent = g;
        document.getElementById('blue-val').textContent = b;
        document.getElementById('preview').style.background = 'rgb('+r+','+g+','+b+')';
        
        console.log('Sliders updated');
        
        if (r > 0 || g > 0 || b > 0) {
            isOn = true;
            if (!flashMode) {
                savedColor = {red: r, green: g, blue: b};
            }
            document.getElementById('toggle').textContent = 'ON';
            document.getElementById('toggle').className = 'toggle-btn on';
        } else {
            isOn = false;
            document.getElementById('toggle').textContent = 'OFF';
            document.getElementById('toggle').className = 'toggle-btn off';
        }
    }
    
    function sendColor() {
        const r = parseInt(document.getElementById('red').value);
        const g = parseInt(document.getElementById('green').value);
        const b = parseInt(document.getElementById('blue').value);
        console.log('Sending color: R=' + r + ' G=' + g + ' B=' + b);
        ws.send(JSON.stringify({red: r, green: g, blue: b}));
        updateSliders(r, g, b);
    }
    
    function togglePower() {
        if (flashMode) {
            toggleFlash();
        }
        if (isOn) {
            ws.send(JSON.stringify({red: 0, green: 0, blue: 0}));
            updateSliders(0, 0, 0);
        } else {
            if (savedColor.red === 0 && savedColor.green === 0 && savedColor.blue === 0) {
                savedColor = {red: 255, green: 255, blue: 255};
            }
            ws.send(JSON.stringify(savedColor));
            updateSliders(savedColor.red, savedColor.green, savedColor.blue);
        }
    }
    
    function setPreset(r, g, b) {
        if (flashMode) {
            toggleFlash();
        }
        ws.send(JSON.stringify({red: r, green: g, blue: b}));
        updateSliders(r, g, b);
    }
    
    function toggleFlash() {
        flashMode = !flashMode;
        const btn = document.getElementById('flash-btn');
        
        if (flashMode) {
            const colors = [
                {red: 255, green: 0, blue: 0},
                {red: 0, green: 255, blue: 0},
                {red: 0, green: 0, blue: 255},
                {red: 255, green: 255, blue: 0},
                {red: 255, green: 0, blue: 255},
                {red: 0, green: 255, blue: 255},
                {red: 255, green: 255, blue: 255}
            ];
            let colorIndex = 0;
            btn.classList.add('active');
            btn.textContent = 'Stop';
            flashInterval = setInterval(() => {
                flashState = !flashState;
                if (flashState) {
                    ws.send(JSON.stringify(colors[colorIndex]));
                    colorIndex = (colorIndex + 1) % colors.length;
                }
            }, 1000);
        } else {
            btn.classList.remove('active');
            btn.textContent = 'Party Mode';
            clearInterval(flashInterval);
            ws.send(JSON.stringify(savedColor));
        }
    }
    
    function turnDown(){
        let r = parseInt(document.getElementById('red').value);
        let g = parseInt(document.getElementById('green').value);
        let b = parseInt(document.getElementById('blue').value);
    
        if(r-25>0){
            r -= 25; 
        }
        else{
            r = 0;
        }
        if(g-25>0){
            g -= 25; 
        }
        else{
            g = 0;
        }
        if(b-25>0){
            b -= 25; 
        }
        else{
            b = 0;
        }
        ws.send(JSON.stringify({red: r, green: g, blue: b}));
        updateSliders(r, g, b);
    }
    
    function turnUp(){
        let r = parseInt(document.getElementById('red').value);
        let g = parseInt(document.getElementById('green').value);
        let b = parseInt(document.getElementById('blue').value);
    
        if(r+25<255){
            r += 25; 
        }
        else{
            r = 255;
        }
        if(g+25<255){
            g += 25; 
        }
        else{
            g = 255;
        }
        if(b+25<255){
            b += 25; 
        }
        else{
            b = 255;
        }
        ws.send(JSON.stringify({red: r, green: g, blue: b}));
        updateSliders(r, g, b);
    }
    
    document.getElementById('red').oninput = sendColor;
    document.getElementById('green').oninput = sendColor;
    document.getElementById('blue').oninput = sendColor;
    
    console.log('Script loaded successfully');
</script>
</body>
</html>
)rawliteral";

#endif
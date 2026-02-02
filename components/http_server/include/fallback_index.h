#ifndef INDEX_HTML_H
#define INDEX_HTML_H
static const char* INDEX_HTML = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no, viewport-fit=cover">
    <title>Control de Secado - ESP32</title>
    <style>
        .container,body{overflow:hidden;display:flex}.container,.header,body{display:flex}.btn,.container,input{width:100%}.btn,.nav-item{text-transform:uppercase;cursor:pointer}:root{--primary:#6200ee;--primary-dark:#3700b3;--alert:#ff2121;--secondary:#03dac6;--bg:#f5f5f5;--surface:#ffffff;--on-surface:#333333;--field-border:#ccc;--nav-bg:#ffffff}body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;background-color:var(--bg);margin:0;padding:0;justify-content:center;color:var(--on-surface)}.container{max-width:450px;background:var(--surface);height:100dvh;flex-direction:column;position:relative}.header{background:var(--primary);color:#fff;padding:15px 20px;align-items:center;justify-content:space-between;box-shadow:0 2px 4px rgba(0,0,0,.2);z-index:10}.main-content{flex:1;overflow-y:auto;-webkit-overflow-scrolling:touch;padding-bottom:75px}.view{display:none;padding:20px;animation:.3s fadeIn}.view.active{display:block}@keyframes fadeIn{from{opacity:0;transform:translateY(10px)}to{opacity:1;transform:translateY(0)}}.bottom-nav{position:fixed;bottom:0;left:0;right:0;max-width:450px;margin:0 auto;height:65px;background:var(--nav-bg);display:flex;justify-content:space-around;border-top:1px solid #ddd;box-shadow:0 -2px 10px rgba(0,0,0,.1);z-index:100}.nav-item{flex:1;display:flex;flex-direction:column;align-items:center;justify-content:center;color:#777;transition:.2s;font-size:10px;font-weight:600}.alert-box,.status-box{padding:12px 20px;align-items:center;font-weight:600}.nav-item.active{color:var(--primary)}.nav-item svg{width:24px;height:24px;margin-bottom:4px;fill:currentColor}.alert-box{background:#fff0f0;display:none;font-size:13px;border-bottom:1px solid #ffcdd2;color:var(--alert)}.status-box{background:#f0f0f0;display:flex;font-size:14px;border-bottom:1px solid #ddd}.field label,.section-title{font-size:11px;display:block}.section-title{color:var(--primary);font-weight:700;text-transform:uppercase;margin:10px 0 20px;letter-spacing:1px}.field{position:relative;margin-bottom:25px}.field label{color:#666;font-weight:600;margin-bottom:4px}input{padding:10px 0;border:none;border-bottom:2px solid var(--field-border);font-size:16px;outline:0;background:0 0;transition:.2s}input:focus{border-bottom-color:var(--primary)}.grid{display:grid;grid-template-columns:1fr 1fr 1fr;gap:15px}.btn{display:flex;align-items:center;justify-content:center;padding:15px;border:none;border-radius:4px;font-weight:600;margin-bottom:12px;font-size:13px}.btn-contained{background:var(--primary);color:#fff}.btn-outlined{background:0 0;color:var(--primary);border:2px solid var(--primary)}#toast{position:fixed;bottom:80px;left:50%;transform:translateX(-50%);background:#323232;color:#fff;padding:12px 24px;border-radius:4px;font-size:14px;display:none;z-index:1000}
    </style>
</head>
<body>

<div class=container>
<div class=header>
<span style=font-size:18px;font-weight:500>Secador</span>
</div>
<div class=alert-box id=sd_card_box>
<span>⚠️ SD NO DETECTADA</span>
</div>
<div class=status-box>
<span>ESTADO: <span id=txt-status>CARGANDO...</span></span>
</div>
<div class=main-content>
<div id=view-config class="view active">
<span class=section-title>Ajustes del Sistema</span>
<div class=field style="background:#f9f9f9;padding:15px;border-radius:8px;border:1px solid var(--field-border);margin-bottom:30px">
<label>Sincronización de Tiempo</label>
<span id=time-status style="display:inline-block;font-size:10px;padding:4px 8px;border-radius:4px;margin-bottom:10px">Verificando...</span>
<button class="btn btn-outlined" onclick=syncTime() style=padding:10px;font-size:11px>Actualizar Hora</button>
</div>
<span class=section-title>Parámetros PID</span>
<div class=grid>
<div class=field><label>Kp</label><input type=number id=kp step=0.1></div>
<div class=field><label>Ki</label><input type=number id=ki step=0.1></div>
<div class=field><label>Kd</label><input type=number id=kd step=0.1></div>
</div>
<span class=section-title>Muestreo</span>
<div class=field><label>Intervalo (Seg)</label><input type=number id=sampling></div>
<div class=field><label>Muestras Totales</label><input type=number id=sampling_qty></div>
<button class="btn btn-contained" onclick=sendConfig()>Guardar Configuración</button>
</div>
<div id=view-files class=view>
<span class=section-title>Memoria SD</span>
<button class="btn btn-outlined" onclick=fetchFileList()>Actualizar Lista</button>
<ul id=file-list style=list-style:none;padding:0;margin-top:20px>
</ul>
</div>
<div id=view-commands class=view>
<span class=section-title>Control de Ejecución</span>
<button class="btn btn-outlined" onclick='sendCommand("/calibration")'>Iniciar Calibración</button>
<button class="btn btn-outlined" onclick='sendCommand("/operation")'>Iniciar Operación (PID)</button>
<hr style="margin:20px 0;border:0;border-top:1px solid #eee">
<button class="btn btn-contained" style=background:var(--alert) onclick='sendCommand("/standby")'>Detener / Standby</button>
</div>
</div>
<nav class=bottom-nav>
<div class="nav-item active" onclick='switchView("view-config",this)'>
<svg viewBox="0 0 24 24"><path d="M12,15.5A3.5,3.5 0 0,1 8.5,12A3.5,3.5 0 0,1 12,8.5A3.5,3.5 0 0,1 15.5,12A3.5,3.5 0 0,1 12,15.5M19.43,12.97C19.47,12.65 19.5,12.33 19.5,12C19.5,11.67 19.47,11.34 19.43,11L21.54,9.37C21.73,9.22 21.78,8.95 21.66,8.73L19.66,5.27C19.54,5.05 19.27,4.96 19.05,5.05L16.56,6.05C16.04,5.66 15.5,5.32 14.87,5.07L14.5,2.42C14.46,2.18 14.25,2 14,2H10C9.75,2 9.54,2.18 9.5,2.42L9.13,5.07C8.5,5.32 7.96,5.66 7.44,6.05L4.95,5.05C4.73,4.96 4.46,5.05 4.34,5.27L2.34,8.73C2.21,8.95 2.27,9.22 2.46,9.37L4.57,11C4.53,11.34 4.5,11.67 4.5,12C4.5,12.33 4.53,12.65 4.57,12.97L2.46,14.63C2.27,14.78 2.21,15.05 2.34,15.27L4.34,18.73C4.46,18.95 4.73,19.03 4.95,18.95L7.44,17.94C7.96,18.34 8.5,18.68 9.13,18.93L9.5,21.58C9.54,21.82 9.75,22 10,22H14C14.25,22 14.46,21.82 14.5,21.58L14.87,18.93C15.5,18.67 16.04,18.34 16.56,17.94L19.05,18.95C19.27,19.03 19.54,18.95 19.66,18.73L21.66,15.27C21.78,15.05 21.73,14.78 21.54,14.63L19.43,12.97Z"/></svg>
<span>Config</span>
</div>
<div class=nav-item onclick='switchView("view-files",this)'>
<svg viewBox="0 0 24 24"><path d="M14,2H6A2,2 0 0,0 4,4V20A2,2 0 0,0 6,22H18A2,2 0 0,0 20,20V8L14,2M18,20H6V4H13V9H18V20Z"/></svg>
<span>Datos</span>
</div>
<div class=nav-item onclick='switchView("view-commands",this)'>
<svg viewBox="0 0 24 24"><path d=M12,2L4.5,20.29L5.21,21L12,18L18.79,21L19.5,20.29L12,2Z /></svg>
<span>Mando</span>
</div>
</nav>
</div>
<div id=toast></div>

<script>
    function switchView(t,e){document.querySelectorAll(".view").forEach(t=>t.classList.remove("active")),document.querySelectorAll(".nav-item").forEach(t=>t.classList.remove("active")),document.getElementById(t).classList.add("active"),e.classList.add("active")}const toast=document.getElementById("toast"),sdBox=document.getElementById("sd_card_box");function showToast(t){toast.innerText=t,toast.style.display="block",setTimeout(()=>toast.style.display="none",3e3)}async function init(){try{let t=await fetch("/status"),e=await t.json();document.getElementById("txt-status").innerText=e.status.toUpperCase(),sdBox.style.display=e.sd_present?"none":"flex";let a=await fetch("/config"),n=await a.json();document.getElementById("kp").value=n.pid_kp||0,document.getElementById("ki").value=n.pid_ki||0,document.getElementById("kd").value=n.pid_kd||0,document.getElementById("sampling").value=n.sampling_ms/1e3||5,document.getElementById("sampling_qty").value=n.total_samples||0,checkTimeSync()}catch(o){showToast("Error al conectar")}}async function checkTimeSync(){try{let t=await fetch("/status"),e=await t.json();Date.now();let a=e.epoch||0,n=document.getElementById("time-status");a<1735689600?(n.innerText="NO SINCRONIZADO",n.style.background="var(--alert)",n.style.color="white"):(n.innerText="SINCRONIZADO",n.style.background="var(--secondary)",n.style.color="black")}catch(o){}}async function sendConfig(){let t={pid_kp:parseFloat(document.getElementById("kp").value),pid_ki:parseFloat(document.getElementById("ki").value),pid_kd:parseFloat(document.getElementById("kd").value),sampling_ms:1e3*parseInt(document.getElementById("sampling").value),total_samples:parseInt(document.getElementById("sampling_qty").value)};try{let e=await fetch("/config",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(t)});e.ok&&showToast("Guardado con \xe9xito")}catch(a){showToast("Error al guardar")}}async function fetchFileList(){let t=document.getElementById("file-list");t.innerHTML="<li>Cargando...</li>";try{let e=await fetch("/list"),a=await e.json();t.innerHTML="",(a.archivos||[]).forEach(e=>{let a=document.createElement("li");a.style="display:flex; justify-content:space-between; align-items:center; padding:12px 0; border-bottom:1px solid #eee;",a.innerHTML=`<span>${e.nombre} <br><small>${(e.tamano_bytes/1024).toFixed(1)} KB</small></span>
                                <button onclick="location.href='/download?name=${e.nombre}'" style="background:var(--primary); color:white; border:none; padding:8px 12px; border-radius:4px;">Descargar</button>`,t.appendChild(a)})}catch(n){t.innerHTML="Error al leer SD"}}async function sendCommand(t){try{let e=await fetch(t);e.ok&&(showToast("Comando enviado"),setTimeout(init,500))}catch(a){showToast("Error")}}async function syncTime(){let t=Math.floor(Date.now()/1e3);try{let e=await fetch(`/set-time?epoch=${t}`);e.ok&&(showToast("Reloj ajustado"),checkTimeSync())}catch(a){}}init(),setInterval(init,2e4);
</script>

</body>
</html>
)rawliteral";
#endif
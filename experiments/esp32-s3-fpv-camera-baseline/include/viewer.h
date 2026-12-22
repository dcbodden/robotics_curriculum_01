#pragma once

constexpr char viewerHtml[] = R"HTML(<!doctype html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<link rel="icon" href="data:,">
<title>Rover FPV</title>
<style>
*{box-sizing:border-box}
body{margin:0;background:#10171b;color:#edf6f6;font:16px system-ui,sans-serif}
main{height:100vh;display:flex;flex-direction:column}
header{display:flex;align-items:center;gap:1rem;padding:.6rem 1rem;flex-wrap:wrap}
h1{font-size:1.1rem;margin:0 auto 0 0}
button{background:#ace9cd;color:#102622;font:inherit;padding:.4rem .9rem;border:0;border-radius:5px;cursor:pointer}
section{flex:1;min-height:0;background:black;display:grid;place-items:center}
img{display:block;width:100%;height:100%;object-fit:contain;min-height:0;min-width:0}
[hidden]{display:none}
p{padding:1rem;text-align:center}
</style>
<main>
<header><h1>Rover FPV</h1><span>VGA · 640 × 480</span>
<button id="start">Start video</button><button id="full">Fullscreen</button></header>
<section id="screen"><p id="message" role="status">Camera check passed. Video stopped.</p>
<img id="video" hidden alt="Rover camera"></section>
</main>
<script>
const start = document.getElementById('start');
const video = document.getElementById('video');
const screenArea = document.getElementById('screen');
const message = document.getElementById('message');
start.onclick = () => {
  start.disabled = true;
  message.hidden = true;
  video.hidden = false;
  video.src = '/stream?view=' + Date.now();
};
video.onerror = () => {
  video.hidden = true;
  message.textContent = 'Video unavailable. Check for another active viewer and try again.';
  message.hidden = false;
  start.disabled = false;
};
document.getElementById('full').onclick = () => {
  if (screenArea.requestFullscreen) screenArea.requestFullscreen().catch(() => alert('Use F11 for fullscreen.'));
  else alert('Use F11 for fullscreen.');
};
</script>
</html>)HTML";

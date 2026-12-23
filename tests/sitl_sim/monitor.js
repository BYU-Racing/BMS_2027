"use strict";

const $ = id => document.getElementById(id);
const paths = {
  folder:"M3 6V4h7l2 3h9v3H7l-4 9V6m0 13h16l3-9",
  radio:"M8 7a7 7 0 0 0 0 10M16 7a7 7 0 0 1 0 10M5 4a11 11 0 0 0 0 16M19 4a11 11 0 0 1 0 16M10 12a2 2 0 1 0 4 0 2 2 0 1 0-4 0",
  syringe:"m18 2 4 4m-2-2-5 5m-5-4 9 9m-2-2-8 8H4v-5l8-8M4 20l-2 2M8 11l3 3",
  bolt:"M14 2 4 14h7l-1 8 10-13h-7z",
  range:"M3 5v14M21 5v14M6 12h12m-9-3-3 3 3 3m6-6 3 3-3 3",
  temp:"M9 14V5a3 3 0 1 1 6 0v9a5 5 0 1 1-6 0M12 9v9m6-12h2m-2 4h2",
  pulse:"M2 12h5l3-9 4 18 3-9h5",
  circuit:"M1 15h4m4 0a2 2 0 1 1-4 0 2 2 0 1 1 4 0m-1-2 10-8m1 10a2 2 0 1 1-4 0 2 2 0 1 1 4 0m0 0h4",
  left:"m15 6-6 6 6 6", right:"m9 6 6 6-6 6",
  back:"M5 5v14m14-14L9 12l10 7z",forward:"M19 5v14M5 5l10 7-10 7z",
  play:"M6 4v16l13-8z",pause:"M7 5h3v14H7zM14 5h3v14h-3z",
  download:"M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5",
  alert:"M12 3 1.8 21h20.4zM12 9v5m0 3v.4",
  check:"m4 12 5 5L20 6"
};
function icon(name) {
  const fill = ["play","pause","back","forward"].includes(name) ? "currentColor" : "none";
  return `<svg viewBox="0 0 24 24" aria-hidden="true" fill="${fill}" stroke="currentColor"
    stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="${paths[name]}"/></svg>`;
}
document.querySelectorAll("[data-icon]").forEach(el => el.outerHTML = icon(el.dataset.icon));

let frames = [], events = [], index = 0, selected = 4;
let playback = 0, source = null;
const fmt = (v, digits = 0) => v == null ? "—" : v.toFixed(digits);
function clock(ms) {
  return pad(Math.floor(ms / 60000)) + ":" + pad(Math.floor(ms / 1000) % 60) +
    "." + String(ms % 1000).padStart(3,"0");
}
function message(text = "") {
  $("message").hidden = !text;
  $("message").textContent = text;
}
function selectModule(i) {
  selected = (i + 9) % 9;
  render();
}
const modules = range(9, i => {
  const button = document.createElement("button");
  button.style.order = [1,2,3,6,5,4,7,8,9][i];
  button.innerHTML = `
    <span class="wire"></span><span class="terminal negative"></span><span class="terminal positive"></span>
    <span class="top">${moduleName(i)}<span class="status"></span></span>
    <span class="bars" aria-hidden="true">${"<i></i>".repeat(12)}</span>
    <span class="numbers">
      <span>${icon("bolt")}<span class="volts"></span><small>V</small></span>
      <span class="thermal">${icon("temp")}<span class="degrees"></span><small>°C</small></span>
    </span>`;
  if (i === 0 || i === 8) {
    button.insertAdjacentHTML("beforeend", '<span class="endpoint">' + (i ? "+" : "−") + "</span>");
  }
  button.onclick = () => selectModule(i);
  $("modules").append(button);
  $("target").add(new Option("Module " + pad(i+1),i));
  return button;
});

function drawModule(m,i) {
  const button = modules[i];
  button.className = "module " + m.status;
  button.setAttribute("aria-pressed",i === selected);
  button.title = m.reason || "Inspect module " + pad(i+1);
  const status = button.querySelector(".status");
  const balancing = m.mask && m.status === "ok";
  status.textContent = balancing ? "Balancing" : statuses[m.status];
  status.className = balancing ? "status balancing" : "status";
  button.querySelector(".volts").textContent = fmt(m.volts,2);
  button.querySelector(".degrees").textContent = fmt(m.peak,1);
  button.querySelector(".thermal").classList.toggle("hot",m.channel?.startsWith("T") || false);
  button.querySelectorAll(".bars i").forEach((bar,j) => {
    bar.className = m.mv[j] == null ? "offline" : m.mask & (1 << j) ? "balancing" : "";
  });
}

function readings(id, values, m) {
  const cells = id === "cells";
  $(id).innerHTML = values.map((value,j) => {
    const channel = (cells ? "C" : "T") + pad(j + 1);
    const active = cells && (m.mask & (1 << j));
    let tone = active ? "balancing" : "";
    if (channel === m.channel) tone = m.status;
    if (value == null) tone = "offline";
    const reading = cells && value != null ? fmt(value/1000,3) : fmt(value,1);
    return `<div class="${tone}"><small>${channel}${active ? " •" : ""}</small>${reading}</div>`;
  }).join("");
}
function inspect(m) {
  $("selected").textContent = "Module " + pad(selected + 1);
  $("health").className = "badge status " + m.status;
  $("health").textContent = statuses[m.status];
  const detail = $("detail");
  detail.className = m.status;
  detail.innerHTML = icon(m.status === "ok" ? "check" : "alert");
  const info = m.reason || (m.mask ? "Balancing marked cells" : "All sensors reporting");
  detail.append([m.channel,info].filter(Boolean).join(" · "));
  $("delta").textContent = "Δ " + fmt(m.delta) + " mV";
  readings("cells",m.mv,m);
  readings("temps",m.temp,m);
}
function link(id,connected) {
  const el = $(id);
  el.className = "status " + (connected ? "ok" : "fault");
  el.title = el.textContent + (connected ? " connected" : " disconnected");
  el.setAttribute("aria-label",el.title);
}
function renderPack(f) {
  const rows = f.modules.map(report);
  const mv = rows.flatMap(m => m.mv);
  const peaks = rows.map(m => m.peak);
  const {volts,delta,peak} = statistics(mv,peaks);
  $("voltage").innerHTML = fmt(volts,2) + "<small>V</small>";
  $("spread").innerHTML = fmt(delta) + "<small>mV</small>";
  $("peak").innerHTML = fmt(peak,1) + "<small>°C</small>";
  $("peak").classList.toggle("faultText",rows.some(m => m.status === "fault" && m.channel?.startsWith("T")));
  $("state").textContent = f.state[0] + f.state.slice(1).toLowerCase();
  if (f.state === "FAULT") $("state").insertAdjacentHTML("afterbegin",icon("alert"));
  $("state").classList.toggle("faultText",f.state === "FAULT");
  $("shutdown").textContent = f.shutdownCircuitClosed ? "Closed" : "Open";
  $("shutdown").classList.toggle("faultText",!f.shutdownCircuitClosed && f.state === "FAULT");
  $("balance").textContent = "Balancing " + (f.canBalance ? "permitted" : "disabled");
  link("can",f.canConnected);
  link("spi",f.isoSpiConnected);
  rows.forEach(drawModule);
  inspect(rows[selected]);
}

function render(at = index) {
  index = at;
  const f = frames[index];
  if (f.modules) renderPack(f);
  renderDevices(f);
  const end = frames.at(-1).t_ms;
  $("time").textContent = clock(f.t_ms);
  $("duration").textContent = clock(end);
  $("seek").min = frames[0].t_ms;
  $("seek").max = end;
  $("seek").value = f.t_ms;
  $("seek").style.setProperty("--progress",position(f.t_ms) + "%");
  $("back").disabled = index === 0;
  $("forward").disabled = index === frames.length - 1;
  $("play").disabled = frames.length < 2;
  $("seek").disabled = frames.length < 2;
  const current = events.findLast(e => e.index <= index);
  $("events").querySelector(".current")?.classList.remove("current");
  current?.button.classList.add("current");
}
function position(t) {
  const start = frames[0].t_ms;
  return 100 * (t-start) / (frames.at(-1).t_ms-start || 1);
}
function appendFrames(data, at = frames.length + data.length - 1) {
  for (const frame of data) {
    const frameIndex = frames.length;
    eventsFor(frame,frames.at(-1),(status,text,moduleIndex) => {
      const button = document.createElement("button");
      button.innerHTML = `<time>${clock(frame.t_ms)}</time><span class="status ${status}"></span>`;
      button.lastChild.textContent = text;
      button.onclick = () => jump(frameIndex,moduleIndex);
      $("events").prepend(button);
      events.push({index:frameIndex,button,status});
    });
    frames.push(frame);
  }
  $("count").textContent = events.length;
  $("markers").innerHTML = events.filter(e => e.status !== "ok").map(e =>
    `<i class="${e.status}" style="left:${position(frames[e.index].t_ms)}%"></i>`
  ).join("");
  render(at);
}
function pause() {
  cancelAnimationFrame(playback);
  playback = 0;
  $("play").innerHTML = icon("play");
  $("play").setAttribute("aria-label","Play");
}
function disconnect() {
  source = null;
  message();
  $("live").querySelector("span").textContent = "Connect live";
}
function jump(at,moduleIndex = selected) {
  disconnect();
  pause();
  selected = moduleIndex;
  render(Math.max(0,Math.min(at,frames.length-1)));
}
function startRun(data, label, at = 0) {
  pause();
  frames = [];
  events = [];
  $("events").replaceChildren();
  configureViews(data[0]);
  if (label) {
    $("scenario").querySelector('[value="trace"]').textContent = label;
    $("scenario").value = "trace";
  }
  appendFrames(data,at);
}
function findFrame(t) {
  let lo = 0, hi = frames.length;
  while (lo < hi) {
    const mid = Math.floor((lo + hi)/2);
    if (frames[mid].t_ms <= t) lo = mid + 1;
    else hi = mid;
  }
  return Math.max(0,lo-1);
}
$("play").onclick = () => {
  if (playback) return pause();
  disconnect();
  if (index === frames.length-1) render(0);
  let time = frames[index].t_ms;
  let last = performance.now();
  $("play").innerHTML = icon("pause");
  $("play").setAttribute("aria-label","Pause");
  function advance(now) {
    time += (now-last) * parseFloat($("speed").value);
    last = now;
    const at = findFrame(time);
    if (at !== index) render(at);
    if (index === frames.length-1) pause();
    else playback = requestAnimationFrame(advance);
  }
  playback = requestAnimationFrame(advance);
};
$("seek").oninput = () => jump(findFrame(+$("seek").value));
$("back").onclick = () => jump(index-1);
$("forward").onclick = () => jump(index+1);
$("prev").onclick = () => selectModule(selected-1);
$("next").onclick = () => selectModule(selected+1);
$("inject").onclick = () => {
  $("target").value = selected;
  $("dialog").showModal();
};
$("kind").onchange = () => $("target").disabled = $("kind").value === "can";
$("dialog").onclose = () => {
  if ($("dialog").returnValue !== "inject") return;
  $("dialog").returnValue = "";
  $("scenario").value = "custom";
  showDemo($("kind").value,+$("target").value);
};
function showDemo(kind,target) {
  disconnect();
  selected = target;
  startRun(demo(kind,target),null,100);
}
const runs = window.sitlRuns || {};
for (const key of Object.keys(runs)) {
  $("native").hidden = false;
  $("native").append(new Option("SITL · " + key, "run-" + key));
}
$("scenario").onchange = () => {
  const key = $("scenario").value;
  if (!key.startsWith("run-")) return showDemo(key,4);
  disconnect();
  startRun(runs[key.slice(4)]);
};
$("open").onclick = () => $("file").click();
$("file").onchange = async () => {
  const file = $("file").files[0];
  if (!file) return;
  $("file").value = "";
  disconnect();
  source = file;
  try {
    const data = parseLines(await file.text());
    if (!data.length) throw Error("Empty trace");
    if (source === file) startRun(data,file.name);
  } catch (error) {
    if (source === file) message("Trace could not be opened · " + error.message);
  } finally {
    if (source === file) source = null;
  }
};
$("save").onclick = () => {
  const blob = new Blob(frames.map(f => JSON.stringify(f) + "\n"),{type:"application/x-ndjson"});
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "bms-trace.jsonl";
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href),1000);
};

$("live").onclick = async () => {
  if (source?.getFile) return disconnect();
  if (!window.showOpenFilePicker) return message("Open this page in desktop Chrome or Edge for live file access.");
  try {
    const [handle] = await window.showOpenFilePicker();
    pause();
    source = handle;
    $("live").querySelector("span").textContent = "Disconnect";
    message("Waiting for the first live frame · Previous run displayed");
    await follow(handle);
  } catch (error) {
    if (error.name === "AbortError") return;
    disconnect();
    message("Live feed stopped · " + error.message);
  }
};

async function follow(handle) {
  const maxBytes = 1024 * 1024;
  let offset = 0, updated = performance.now();
  while (source === handle) {
    try {
      const file = await handle.getFile();
      if (file.size < offset) offset = 0;
      // Commit only complete lines. Count UTF-8 bytes, including CRLF.
      const chunk = new Uint8Array(await file.slice(offset,offset + maxBytes).arrayBuffer());
      if (source !== handle) return;
      const end = chunk.lastIndexOf(10) + 1;
      if (!end && chunk.length === maxBytes) throw Error("Live frame exceeds 1 MiB");
      if (end) {
        const text = new TextDecoder().decode(chunk.subarray(0,end));
        const data = parseLines(text,offset ? frames.at(-1).t_ms : -1);
        if (data.length) {
          if (offset) appendFrames(data);
          else startRun(data,file.name,data.length-1);
          updated = performance.now();
          message();
        }
        if (offset || data.length) offset += end;
      }
    } catch (error) {
      if (source !== handle) return;
      // A concurrent write can invalidate this snapshot. Retry with a fresh file.
      if (error.name !== "NotReadableError" || performance.now()-updated > 5000) throw error;
    }
    if (performance.now()-updated > 2000) message("No new frames for 2 seconds · Showing the last snapshot");
    await new Promise(resolve => setTimeout(resolve,200));
  }
}
if (runs.combined) {
  $("scenario").value = "run-combined";
  startRun(runs.combined);
} else showDemo("thermal",4);

"use strict";

const labels = {all:"Overview", modules:"Pack", flash:"Flash", can:"CAN", shutdown:"Shutdown"};
const historyByFrame = new WeakMap();
const hex = (value, width) => "0x" + value.toString(16).toUpperCase().padStart(width,"0");
let view;

function configureViews(frame) {
  const keys = Object.keys(labels).filter(key => frame[key]);
  view = keys.length > 1 ? "all" : keys[0];
  $("views").hidden = keys.length < 2;
  $("views").replaceChildren(...["all", ...keys].map(key => {
    const button = document.createElement("button");
    button.textContent = labels[key];
    button.value = key;
    button.onclick = () => {
      view = key;
      render();
    };
    return button;
  }));
}

function deviceEvents(f, prev, add) {
  const {flash,can,shutdown} = f;
  if (flash && (flash.ok !== prev?.flash?.ok || ["Restart","Erase"].includes(flash.operation))) {
    add(flash.ok ? "ok" : "fault", "Flash · " + flash.operation + (flash.ok ? " succeeded" : " failed"));
  }
  if (shutdown && (shutdown.pa1 !== prev?.shutdown?.pa1 || shutdown.trips !== prev?.shutdown?.trips)) {
    add(shutdown.pa1 ? "ok" : "fault", shutdown.pa1 ? "PA1 set high" : "PA1 low · " + shutdown.reason);
  }
  if (shutdown && shutdown.loggingActive !== prev?.shutdown?.loggingActive && shutdown.loggingActive != null)
    add(shutdown.loggingActive ? "warning" : "ok", shutdown.loggingActive ? "Error logging active" : "Error logging inactive");
  if (!can) return;
  const last = prev?.can;
  if (!last || can.online !== last.online) add(can.online ? "ok" : "fault",can.online ? "CAN online" : "CAN disconnected");
  can.buses.forEach((bus,i) => {
    const old = last?.buses[i];
    const name = i ? "MotorCAN" : "DataCAN";
    if (bus.overflow > (old?.overflow || 0)) add("fault",name + " · RX overflow");
    if (bus.full && !old?.full) add("warning",name + " · TX queue full");
    if (!!bus.blocked !== !!old?.blocked)
      add(bus.blocked ? "warning" : "ok",name + (bus.blocked ? " · TX stalled" : " · TX resumed"));
    if (!!bus.queued !== !!old?.queued)
      add(bus.queued ? "warning" : "ok",name + (bus.queued ? " · TX queued" : " · TX drained"));
  });
  const recent = historyByFrame.get(prev) || [];
  const newRows = can.frames.map(msg => ({...msg, time:f.t_ms})).reverse();
  historyByFrame.set(f, newRows.length ? newRows.concat(recent).slice(0,12) : recent);
}

// Trace strings are data, including names and signals received from external tests.
function card(id, title, tone, status, fields) {
  const el = $(id);
  el.innerHTML = '<div class="panelTitle"><h2></h2><span class="badge status"></span></div><dl></dl>';
  el.querySelector("h2").textContent = title;
  const badge = el.querySelector(".badge");
  badge.classList.add(tone);
  badge.textContent = status;
  const list = el.querySelector("dl");
  for (const [name,value] of Object.entries(fields)) {
    const term = document.createElement("dt");
    const data = document.createElement("dd");
    term.textContent = name;
    data.textContent = value;
    list.append(term,data);
  }
  return el;
}

function renderFlash(f) {
  const r = f.record;
  const position = Math.floor((f.address % f.sector) / f.page);
  const status = f.ok ? f.operation || "Ready" : (f.operation || "Operation") + " failed";
  const el = card("flash","Flash storage",f.ok ? "ok" : "fault",status,{
    "Data address":hex(f.address,6), "Session start":hex(f.first,6),
    "Programs / erases":f.programs + " / " + f.erases, "Write protection":f.protected ? "On" : "Off",
    "Readback":r ? clock(r.ms) : "Empty",
    "Cell range":r ? r.min_mV + "–" + r.max_mV + " mV" : "—",
    "Temperature":r ? r.min_C + "–" + r.max_C + " °C" : "—",
    "Current / other (raw)":r ? r.current + " / " + r.other : "—"
  });
  const pages = document.createElement("div");
  pages.className = "pages";
  pages.textContent = (f.capacity / 1048576) + " MiB · Sector " + Math.floor(f.address/f.sector) +
    " · Page " + (position+1) + " of " + (f.sector/f.page);
  const meter = document.createElement("meter");
  meter.max = f.sector/f.page;
  meter.value = position+1;
  meter.setAttribute("aria-label","Current page in sector");
  pages.append(meter);
  el.append(pages);
}

function renderCAN(f) {
  const fields = {};
  f.can.buses.forEach((bus,i) => {
    const name = i ? "MotorCAN" : "DataCAN";
    fields[name + " RX / TX"] = bus.rx + " / " + bus.tx;
    if (bus.blocked || bus.full) fields[name + " TX"] = bus.full ? "Queue full" : "Stalled";
    fields[name + " pending / queued / lost"] = [bus.pending,bus.queued,bus.overflow].join(" / ");
  });
  const online = f.can.online;
  const el = card("canData","CAN traffic",online ? "ok" : "fault",online ? "Online" : "Offline",fields);
  const list = document.createElement("div");
  list.className = "traffic";
  const recent = historyByFrame.get(f) || [];
  if (!recent.length) list.textContent = "Waiting for frames";
  for (const msg of recent) {
    const row = document.createElement("div");
    const bytes = msg.bytes.map(b => hex(b,2).slice(2)).join(" ");
    const signals = Object.entries(msg.signals || {}).map(([key,v]) => key + " = " + v);
    row.textContent = [clock(msg.time), msg.bus, msg.dir, hex(msg.id,msg.extended ? 8 : 3),
      msg.remote ? "RTR" : bytes, ...signals].join("  ");
    list.append(row);
  }
  el.append(list);
}

function renderDevices(f) {
  const shown = key => !!f[key] && (view === "all" || view === key);
  for (const button of $("views").children) button.setAttribute("aria-pressed",button.value === view);
  $("title").textContent = view === "all" ? "System overview" : labels[view] + " overview";
  for (const id of ["config","links","metrics","pack","balance"]) $(id).hidden = !shown("modules");
  $("inject").hidden = !shown("modules");
  $("flash").hidden = !shown("flash");
  $("canData").hidden = !shown("can");
  $("shutdownData").hidden = !shown("shutdown");
  $("devices").hidden = !["flash","can","shutdown"].some(shown);
  if (shown("flash")) renderFlash(f.flash);
  if (shown("can")) renderCAN(f);
  if (shown("shutdown")) {
    const s = f.shutdown;
    card("shutdownData","Shutdown circuit",s.pa1 ? "ok" : "fault",s.pa1 ? "PA1 high" : "PA1 low",{
      "Controller request":f.modules ? (f.shutdownCircuitClosed ? "Closed" : "Open") : "Standalone",
      "GPIO output":s.pa1 ? "SET" : "RESET", "Shutdown calls":s.trips,
      "Last shutdown reasons":s.reason || "—",
      "Error logging":s.loggingActive == null ? "—" : s.loggingActive ? "Active" : "Inactive",
      ...(s.wakes == null ? {} : {"Logger notifications":s.wakes}),
      "Reason mask":s.reasonMask == null ? "—" : hex(s.reasonMask,2)
    });
  }
}

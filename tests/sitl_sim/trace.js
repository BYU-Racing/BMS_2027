"use strict";

const statuses = {ok:"Healthy", warning:"Warning", fault:"Fault", offline:"Offline"};
const pad = n => String(n).padStart(2, "0");
const moduleName = i => "M" + pad(i + 1);
const range = (count, generate) => Array.from({length:count}, (_, i) => generate(i));
const missing = n => Array(n).fill(null);

function validate(frame, previousTime = -1) {
  function check(condition, field) {
    if (!condition) throw Error("Invalid " + field);
  }
  check(Number.isSafeInteger(frame?.t_ms) && frame.t_ms >= previousTime && frame.t_ms >= 0, "timestamp or time order");
  const {flash,can,shutdown} = frame;
  if (flash) check(typeof flash.ok === "boolean" && Number.isInteger(flash.address) && Number.isInteger(flash.first) &&
    flash.sector > 0 && flash.page > 0 && typeof flash.operation === "string","flash snapshot");
  if (shutdown) check(typeof shutdown.pa1 === "boolean" && typeof shutdown.reason === "string","shutdown snapshot");
  if (can) {
    check(Array.isArray(can.buses) && can.buses.length === 2 && can.buses.every(b => b && Number.isInteger(b.rx)), "CAN buses");
    check(Array.isArray(can.frames) && can.frames.every(f => Number.isInteger(f?.id) &&
      Array.isArray(f.bytes) && f.bytes.length <= 8 && f.bytes.every(b => Number.isInteger(b) && b >= 0 && b <= 255)), "CAN frames");
  }
  if (!frame.modules && (flash || can || shutdown)) return frame;
  check(["IDLE","READY","RUNNING","CHARGING","FAULT"].includes(frame.state), "BMS state");
  for (const key of ["shutdownCircuitClosed","canBalance","canConnected","isoSpiConnected"]) {
    check(typeof frame[key] === "boolean", key);
  }
  check(Array.isArray(frame.modules) && frame.modules.length === 9, "module count");
  frame.modules.forEach((m, i) => {
    const name = moduleName(i);
    check(typeof m?.status === "string" && Object.hasOwn(statuses, m.status), name + " status");
    check(m.reason == null || typeof m.reason === "string", name + " reason");
    check(m.balanceMask == null || (Number.isInteger(m.balanceMask) && m.balanceMask >= 0 && m.balanceMask < 4096), name + " mask");
    check(m.channel == null || (typeof m.channel === "string" &&
      /^(C(0[1-9]|1[0-2])|T(0[1-9]|10))$/.test(m.channel)), name + " channel");
    if (m.status === "offline") return;
    check(Array.isArray(m.mv) && m.mv.length === 12 &&
      m.mv.every(v => v === null || (Number.isInteger(v) && v >= 0 && v <= 65535)), name + " voltages");
    check(Array.isArray(m.temp_C) && m.temp_C.length === 10 &&
      m.temp_C.every(t => t === null || Number.isFinite(t)), name + " temperatures");
  });
  return frame;
}

function parseLines(text, lastTime = -1) {
  const frames = [];
  for (const [i,line] of text.split(/\r?\n/).entries()) {
    if (!line.trim()) continue;
    try {
      const frame = validate(JSON.parse(line), lastTime);
      frames.push(frame);
      lastTime = frame.t_ms;
    } catch (error) {
      throw Error("Line " + (i + 1) + " · " + error.message);
    }
  }
  return frames;
}

function statistics(mv,temp) {
  const valid = !mv.includes(null);
  return {
    volts:valid ? mv.reduce((sum,v) => sum + v,0) / 1000 : null,
    delta:valid ? Math.max(...mv) - Math.min(...mv) : null,
    peak:temp.includes(null) ? null : Math.max(...temp)
  };
}

function health(m) {
  if (m.status === "offline") return {status:"offline", reason:m.reason || "Module offline"};
  const incomplete = m.mv.includes(null) || m.temp_C.includes(null);
  return {
    status:incomplete && m.status === "ok" ? "warning" : m.status,
    reason:m.reason || (incomplete ? "Missing sensor data" : "")
  };
}

function report(m) {
  const offline = m.status === "offline";
  const mv = offline ? missing(12) : m.mv;
  const temp = offline ? missing(10) : m.temp_C;
  return {mv, temp, channel:m.channel, mask:offline ? 0 : m.balanceMask || 0,
          ...health(m), ...statistics(mv,temp)};
}

function eventsFor(frame, prev, add) {
  deviceEvents(frame,prev,add);
  if (!frame.modules) return;
  const changed = frame.state !== prev?.state;
  if (changed || prev.shutdownCircuitClosed !== frame.shutdownCircuitClosed) {
    const prefix = changed ? "BMS " + frame.state + " · " : "";
    add(frame.state === "FAULT" ? "fault" : "ok",
        prefix + "Shutdown requested " + (frame.shutdownCircuitClosed ? "closed" : "open"));
  }
  for (const [key,label] of [["canConnected","CAN"],["isoSpiConnected","isoSPI"]]) {
    if (key === "canConnected" && frame.can) continue;
    if (frame[key] !== (prev?.[key] ?? true)) {
      add(frame[key] ? "ok" : "fault", label + (frame[key] ? " connected" : " disconnected"));
    }
  }
  frame.modules.forEach((m,i) => {
    const {status,reason} = health(m);
    const old = prev?.modules[i];
    const before = old ? health(old) : {status:"ok", reason:""};
    if (status === before.status && reason === before.reason && m.channel === old?.channel) return;
    add(status, [moduleName(i),m.channel,reason || statuses[status]].filter(Boolean).join(" · "), i);
  });
}

// Illustrative test fixtures. Recorded runs always supply their own health decisions.
function demo(kind, target) {
  return range(201, tick => {
    const active = tick >= 80 && tick < 140;
    const faultRun = !["drive","charge"].includes(kind);
    const charging = kind === "charge";
    const modules = range(9, i => {
      const mv = range(12, j => 3691 + (i * 13 + j * 5) % 27 + Math.round(2 * Math.sin(tick / 20 + j)));
      const temp_C = range(10, j => +(26 + (i * 3 + j * 7) % 6 + Math.sin(tick / 21 + i + j)).toFixed(1));
      return {mv, temp_C, status:"ok", balanceMask:charging && tick && i % 3 === 1 ? 0x104 : 0};
    });
    const m = modules[target];
    if (kind === "thermal" && tick >= 40 && tick < 140) {
      m.temp_C[2] = active ? 63 : +(31 + (tick - 40) * .68).toFixed(1);
      if (tick >= 70) {
        m.status = active ? "fault" : "warning";
        m.channel = "T03";
        m.reason = active ? "Overtemperature" : "Temperature rising";
      }
    }
    if (active && (kind === "high" || kind === "low")) {
      m.mv[6] = kind === "high" ? 4310 : 2150;
      m.status = "fault";
      m.reason = kind === "high" ? "Overvoltage" : "Undervoltage";
      m.channel = "C07";
    }
    if (active && kind === "loss") modules[target] = {status:"offline"};
    let state = charging ? "CHARGING" : "RUNNING";
    if (faultRun && tick >= 80 && tick < 160) state = "FAULT";
    if (faultRun && tick === 160) state = "IDLE";
    if (tick === 0 || (faultRun && tick === 161)) state = "READY";
    return {
      t_ms:tick * 100, state, modules,
      shutdownCircuitClosed:state !== "FAULT" && state !== "IDLE",
      canBalance:state === "CHARGING", canConnected:kind !== "can" || !active,
      isoSpiConnected:true
    };
  });
}

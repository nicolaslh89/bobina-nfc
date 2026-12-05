#!/usr/bin/env node
// Fake Bobina NFC device for working on the web UI without hardware.
//   node tools/mock_server.js         → http://localhost:8080
// Keys in the terminal (or GET /mock/tag/<n>): 1 = spool tag, 2 = blank tag, 3 = foreign tag,
//                       4 = unsupported tag, 0 = remove tag.
const http = require("http");
const fs = require("fs");
const path = require("path");

const PORT = process.env.PORT || 8080;
const html = () => fs.readFileSync(path.join(__dirname, "../firmware/web/index.html"));

const tags = {
  "04:A1:B2:C3:D4:E5:80": { kind: "spool", spool: { brand: "Bambu Lab", type: "PETG", color_hex: "FF6A00", min_temp: 230, max_temp: 260, total_g: 1000, remaining_g: 734 } },
  "04:11:22:33:44:55:66": { kind: "blank" },
  "04:99:88:77:66:55:44": { kind: "foreign" },
  "AA:BB:CC:DD": { kind: "unsupported" },
};
const inventory = {
  "04:A1:B2:C3:D4:E5:80": { ...tags["04:A1:B2:C3:D4:E5:80"].spool, last_seen: "2026-12-05 10:12:00" },
  "04:00:00:00:00:00:01": { brand: "eSun", type: "PLA+", color_hex: "1E1E1E", min_temp: 205, max_temp: 225, total_g: 1000, remaining_g: 92, last_seen: "2026-12-01 18:40:00" },
  "04:00:00:00:00:00:02": { brand: "Sunlu", type: "TPU", color_hex: "2E86FF", min_temp: 210, max_temp: 230, total_g: 500, remaining_g: 410, last_seen: "2026-11-28 09:03:00" },
};
const history = ["time,uid,action,brand,type,color,delta_g,remaining_g"];
let current = process.env.TAG ?? "04:A1:B2:C3:D4:E5:80";
let seq = 1;

function state() {
  const tag = { present: !!current };
  if (current) Object.assign(tag, { uid: current, capacity: 496, kind: tags[current].kind }, tags[current].spool ? { spool: tags[current].spool } : {});
  return { version: "0.1.0-mock", reader: true, seq, tag, wifi: "sta", ssid: "MiCasa" };
}
const send = (res, code, obj) => { res.writeHead(code, { "Content-Type": "application/json" }); res.end(JSON.stringify(obj)); };

http.createServer((req, res) => {
  let body = "";
  req.on("data", c => (body += c));
  req.on("end", () => {
    const json = () => { try { return JSON.parse(body || "{}"); } catch { return null; } };
    const url = req.url.split("?")[0];
    if (url === "/") { res.writeHead(200, { "Content-Type": "text/html" }); return res.end(html()); }
    if (url === "/api/state") return send(res, 200, state());
    const m = url.match(/^\/mock\/tag\/(\d)$/);
    if (m) { current = [null, ...Object.keys(tags)][+m[1]] ?? null; seq++; return send(res, 200, state()); }
    if (url === "/api/spools") return send(res, 200, { spools: inventory });
    if (url === "/api/history.csv") { res.writeHead(200, { "Content-Type": "text/csv" }); return res.end(history.join("\n") + "\n"); }
    if (req.method !== "POST") return send(res, 404, { error: "not_found" });
    const b = json();
    if (!b) return send(res, 400, { error: "bad_json" });
    if (url === "/api/consume") {
      if (!current) return send(res, 409, { error: "no_tag" });
      const t = tags[current];
      if (t.kind !== "spool") return send(res, 409, { error: "not_a_spool" });
      if (!(b.grams > 0)) return send(res, 400, { error: "grams" });
      t.spool.remaining_g = Math.max(0, t.spool.remaining_g - b.grams);
      inventory[current] = { ...t.spool, last_seen: "2026-12-05 16:00:00" };
      history.push(`2026-12-05 16:00:00,${current},consume,"${t.spool.brand}",${t.spool.type},#${t.spool.color_hex},-${b.grams},${t.spool.remaining_g}`);
      seq++;
      return setTimeout(() => send(res, 200, state()), 300);
    }
    if (url === "/api/write") {
      if (!current) return send(res, 409, { error: "no_tag" });
      const t = tags[current];
      if (t.kind === "unsupported") return send(res, 409, { error: "unsupported_tag" });
      if (b.remaining_g > b.total_g) return send(res, 400, { error: "remaining_g" });
      const { brand, type, color_hex, min_temp, max_temp, total_g, remaining_g } = b;
      tags[current] = { kind: "spool", spool: { brand, type, color_hex: color_hex.toUpperCase(), min_temp, max_temp, total_g, remaining_g } };
      inventory[current] = { ...tags[current].spool, last_seen: "2026-12-05 16:00:00" };
      seq++;
      return setTimeout(() => send(res, 200, state()), 400);
    }
    if (url === "/api/spools/delete") { delete inventory[b.uid]; return send(res, 200, { spools: inventory }); }
    if (url === "/api/wifi") return send(res, 200, { ok: true });
    send(res, 404, { error: "not_found" });
  });
}).listen(PORT, () => console.log(`Mock Bobina NFC on http://localhost:${PORT}  (keys: 0-4 change tag)`));

// Scripts can switch tags too: GET /mock/tag/<0-4>
if (process.stdin.isTTY) {
  process.stdin.setRawMode(true);
  process.stdin.on("data", k => {
    const key = k.toString();
    if (key === "\u0003") process.exit();
    const uids = [null, ...Object.keys(tags)];
    if (key in uids) { current = uids[key]; seq++; console.log("tag →", current ?? "none"); }
  });
}

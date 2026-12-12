"use strict";
const http = require("node:http");
const net = require("node:net");
const { spawn } = require("node:child_process");
const fs = require("node:fs");
const path = require("node:path");
const readline = require("node:readline");

const web = path.resolve(__dirname, "../../../LyntraNet-Web-Prototype");
const exe = path.resolve(process.argv[2] || path.join(__dirname, "../../out/build/linux-debug/tests/CoreTest.exe"));
const address = "127.0.0.1:8787";
const assets = new Map([
  ["/", "text/html"], ["/styles.css", "text/css"],
  ...["app", "demo", "chart", "chat"].map(name => ["/" + name + ".js", "text/javascript"])
]);
const streams = new Set();
const history = [];
let child, socket;
let status = "서버 시작 중";

function publish(data) {
  const frame = "data: " + JSON.stringify(data) + "\n\n";
  for (const stream of streams) {
    if (!stream.write(frame)) stream.destroy();
  }
  return frame;
}
function state(message) {
  status = message;
  publish({ status });
}

function start() {
  child = spawn(exe, [], { windowsHide: true, stdio: ["ignore", "pipe", "inherit"] });
  child.on("error", console.error);
  child.on("close", code => {
    socket?.destroy();
    state("CoreTest 종료 (" + code + ")");
  });
  setTimeout(() => connect(0), 500);
  // IOCP prints a prefix per read. A read can contain several lines.
  let continuation = false;
  const lines = readline.createInterface({ input: child.stdout, crlfDelay: Infinity });
  lines.on("line", line => {
    console.log(line);

    if (line.startsWith("[INFO]") || line.startsWith("[ERROR]")) {
      continuation = false;
      return;
    }
    if (/^\[Message\]\s+From /.test(line)) continuation = true;
    else if (line.startsWith("[Message]")) continuation = false;
    if (continuation) {
      history.push(publish({ line, time: Date.now() }));
      if (history.length > 200) history.shift();
    }
  });

}

function connect(attempt) {
  if (child.exitCode !== null || child.signalCode) return;
  socket = net.createConnection(8000, "::1");
  let ready = false;
  socket.on("connect", () => {
    ready = true;
    state("TCP 연결됨");
  });
  socket.on("error", error => console.error(error.message));
  socket.on("close", () => {
    if (child.exitCode !== null || child.signalCode) return;
    if (!ready && attempt >= 10) return state("TCP 연결 실패");
    state("TCP 재연결 중");
    setTimeout(() => connect(ready ? 0 : attempt + 1), 500);
  });
}

const server = http.createServer(async (req, res) => {
  function finish(code) { res.writeHead(code).end(); }
  if (req.headers.host !== address) return finish(403);
  if (req.method === "GET" && assets.has(req.url)) {
    const file = path.join(web, req.url === "/" ? "index.html" : req.url.slice(1));
    return fs.readFile(file, (error, body) => {
      if (error) return finish(404);
      res.writeHead(200, { "Content-Type": assets.get(req.url) + "; charset=utf-8" }).end(body);
    });
  }
  if (req.method === "GET" && req.url === "/events") {
    res.writeHead(200, { "Content-Type": "text/event-stream", "Cache-Control": "no-store" });
    res.write("data: " + JSON.stringify({ status, reset: true }) + "\n\n" + history.join(""));
    streams.add(res);
    res.on("close", () => streams.delete(res));
    return;
  }
  if (req.method !== "POST" || req.url !== "/send") return finish(404);
  if (req.headers.origin !== "http://" + address ||
      req.headers["content-type"] !== "application/json") return finish(403);
  let body = "";
  try {
    req.setEncoding("utf8");
    for await (const chunk of req) {
      body += chunk;
      if (body.length > 4096) return finish(413);
    }
    const { message } = JSON.parse(body);
    if (typeof message !== "string" || !message.trim() || /[\x00-\x1f\x7f]/.test(message)
        || Buffer.byteLength(message) > 1024) return finish(400);
    if (socket?.readyState !== "open" || socket.writableNeedDrain) return finish(503);
    socket.write(message + "\n", err => finish(err ? 502 : 204));
  } catch { finish(400); }
});
process.on("exit", () => child?.kill());
process.on("SIGINT", () => process.exit());
process.on("SIGTERM", () => process.exit());
if (!fs.existsSync(exe) || !fs.existsSync(path.join(web, "chat.js"))) {
  throw new Error("Check CoreTest and dashboard paths: " + exe + ", " + web);
}
server.listen(5500, "127.0.0.1", () => {
  console.log("http://" + address + "/#chat");
  start();
});

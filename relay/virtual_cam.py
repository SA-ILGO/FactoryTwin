# -*- coding: utf-8 -*-
"""
가상 카메라 — 도면·AGV 없이 relay_cam.py 를 시험한다.

브라우저에서 키보드로 가상 AGV를 움직이면, 위에서 매트를 찍은 듯한 "카메라 영상"을 만들어
휴대폰 영상 앱과 똑같은 방식(MJPEG 주소)으로 내보낸다. relay_cam.py 는 이 영상을 진짜 카메라처럼
받아 매트를 펴고 AGV를 찾는다. 키보드 값은 화면을 그리는 데만 쓰고 relay_cam 에는 가지 않는다.
→ 바뀌는 것은 영상이 어디서 오는지뿐, 나머지 흐름(relay_cam → UDP → 언리얼)은 실물과 같다.

실행 (opencv-python, numpy)
  python virtual_cam.py                    # http://127.0.0.1:8090 을 브라우저로 열고 키보드로 운전
  python virtual_cam.py --tilt 0.25        # 비스듬히 단 카메라처럼 (0 = 바로 위)

relay_config.json 의 camera_index 를 "http://127.0.0.1:8090/video" 로 두고 relay_cam.py 를 켠다.

키 (브라우저 창을 클릭해 두고)
  ↑ ↓ (W S)  앞으로 / 뒤로        ← → (A D)  제자리 회전
  Shift      빠르게                 H          AGV 가리기 (손으로 가린 것처럼 → ok:0)
  R          LOAD 자리로 되돌리기
"""

import argparse
import json
import math
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

import cv2
import numpy as np

MAT = 1000  # 매트 한 변 (mm). 위에서 본 그림은 1px = 1mm

# 실물 매트(12/2 주행 영상)를 보고 옮긴 색칸 위치 (mm, 그림 기준: 왼쪽 위가 0, 아래로 +)
SQUARES = [  # (x0, y0, BGR)
    (428, 76, (70, 195, 210)),    # 노랑
    (775, 250, (60, 60, 190)),    # 빨강
    (76, 427, (55, 120, 215)),    # 주황
    (775, 600, (185, 105, 45)),   # 파랑
    (253, 777, (130, 170, 95)),   # 초록
    (601, 777, (130, 50, 70)),    # 보라
]
SQUARE = 150
LINE_W = 19
INK = (30, 27, 29)
PAPER = (200, 196, 192)
FLOOR = (95, 112, 128)

START = (500.0, 850.0, 0.0)  # x, y(mm, 위가 +), 방향(도). 위쪽 직선 위에서 오른쪽(+x)을 봄


def spline(points, n=24):
    """점 몇 개를 부드러운 곡선으로 (Catmull-Rom)"""
    p = [points[0]] + list(points) + [points[-1]]
    out = []
    for i in range(1, len(p) - 2):
        p0, p1, p2, p3 = (np.array(v, float) for v in p[i - 1:i + 3])
        for t in np.linspace(0, 1, n, endpoint=False):
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                              + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    out.append(np.array(points[-1], float))
    return np.array(out, np.int32)


def render_mat():
    """위에서 본 매트 (1000 × 1000 px)"""
    img = np.full((MAT, MAT, 3), PAPER, np.uint8)
    for x0, y0, color in SQUARES:
        cv2.rectangle(img, (x0, y0), (x0 + SQUARE, y0 + SQUARE), color, -1)
    loop = []
    for cx, cy, a0 in ((250, 250, 180), (750, 250, 270), (750, 750, 0), (250, 750, 90)):
        for a in np.linspace(a0, a0 + 90, 16):
            loop.append((cx + 100 * math.cos(math.radians(a)), cy + 100 * math.sin(math.radians(a))))
    cv2.polylines(img, [np.array(loop, np.int32)], True, INK, LINE_W, cv2.LINE_AA)
    # 노랑 칸을 지나는 S자 (왼쪽 위 모서리에서 갈라져 오른쪽 위에서 다시 만남)
    s_curve = [(185, 180), (260, 235), (350, 258), (430, 235), (480, 195), (530, 130),
               (580, 92), (640, 80), (700, 90), (750, 115), (790, 152)]
    cv2.polylines(img, [spline(s_curve)], False, INK, LINE_W, cv2.LINE_AA)
    # 초록·보라 사이 혹
    bump = [(395, 850), (440, 812), (500, 792), (560, 812), (605, 850)]
    cv2.polylines(img, [spline(bump)], False, INK, LINE_W, cv2.LINE_AA)
    cv2.putText(img, "SSAFY", (430, 520), cv2.FONT_HERSHEY_SIMPLEX, 1.6, (150, 130, 120), 4, cv2.LINE_AA)
    return img


def draw_agv(img, x, y, yaw):
    """위에서 본 JETANK 비슷한 검은 차 (폭 195 · 길이 230mm). x, y 는 맵 mm(위가 +)"""
    cx, cy = x, MAT - y
    a = math.radians(-yaw)  # 그림 좌표는 y가 아래로 +

    def poly(pts):
        out = []
        for px, py in pts:  # px = 앞(+), py = 오른쪽(+)
            out.append((cx + px * math.cos(a) - py * math.sin(a), cy + px * math.sin(a) + py * math.cos(a)))
        return np.array(out, np.int32)

    cv2.fillPoly(img, [poly([(-115, -97), (115, -97), (115, 97), (-115, 97)])], (40, 38, 38), cv2.LINE_AA)
    for side in (-1, 1):  # 궤도
        cv2.fillPoly(img, [poly([(-118, side * 62), (118, side * 62), (118, side * 100), (-118, side * 100)])],
                     (58, 56, 56), cv2.LINE_AA)
    cv2.fillPoly(img, [poly([(-60, -40), (40, -40), (40, 40), (-60, 40)])], (25, 24, 24), cv2.LINE_AA)
    cv2.fillPoly(img, [poly([(95, -18), (112, -18), (112, 18), (95, 18)])], (230, 230, 225), cv2.LINE_AA)  # 앞 카메라
    cv2.fillPoly(img, [poly([(-110, -20), (-100, -20), (-100, 20), (-110, 20)])], (255, 200, 120), cv2.LINE_AA)  # 뒤 LED


class Sim:
    def __init__(self, args):
        self.args = args
        self.mat = render_mat()
        self.keys = set()
        self.x, self.y, self.yaw = START
        self.hidden = False
        self.lock = threading.Lock()
        self.jpeg = None
        self.frame_id = 0
        w, h = args.size
        # 매트가 화면 높이의 82%를 차지. tilt 만큼 먼 쪽(위) 변이 좁아짐 (비스듬히 단 카메라)
        s = 0.82 * h
        cx, top = w / 2.0, (h - s) / 2.0
        t = max(0.0, min(0.6, args.tilt))
        far = s * (1 - t)
        self.quad = np.float32([[cx - far / 2, top + s * t * 0.25], [cx + far / 2, top + s * t * 0.25],
                                [cx + s / 2, top + s], [cx - s / 2, top + s]])
        self.h = cv2.getPerspectiveTransform(np.float32([[0, 0], [MAT, 0], [MAT, MAT], [0, MAT]]), self.quad)
        # 바닥 무늬 (나무 바닥 느낌의 세로 줄)
        floor = np.full((h, w, 3), FLOOR, np.uint8)
        for xx in range(0, w, 90):
            cv2.line(floor, (xx, 0), (xx, h), (85, 100, 116), 2)
        self.floor = floor

    def step(self, dt):
        fast = 2.0 if "shift" in self.keys else 1.0
        v = 150.0 * fast * ((("arrowup" in self.keys) or ("w" in self.keys)) - (("arrowdown" in self.keys) or ("s" in self.keys)))
        turn = 90.0 * fast * ((("arrowleft" in self.keys) or ("a" in self.keys)) - (("arrowright" in self.keys) or ("d" in self.keys)))
        self.yaw = (self.yaw + turn * dt + 180.0) % 360.0 - 180.0
        # 차체가 매트 밖으로 나가지 않게 (가장자리에 걸리면 카메라가 반쪽만 봄)
        self.x = min(MAT - 125, max(125, self.x + v * dt * math.cos(math.radians(self.yaw))))
        self.y = min(MAT - 125, max(125, self.y + v * dt * math.sin(math.radians(self.yaw))))

    def render(self):
        top = self.mat.copy()
        if not self.hidden:
            draw_agv(top, self.x, self.y, self.yaw)
        else:  # 손으로 가린 것처럼 살색 덩어리
            cv2.ellipse(top, (int(self.x), int(MAT - self.y)), (150, 110), 30, 0, 360, (140, 170, 215), -1)
        w, h = self.args.size
        frame = self.floor.copy()
        warped = cv2.warpPerspective(top, self.h, (w, h))
        mask = cv2.warpPerspective(np.full((MAT, MAT), 255, np.uint8), self.h, (w, h))
        frame[mask > 0] = warped[mask > 0]
        if self.args.noise > 0:  # 카메라 잡음
            noise = np.random.normal(0, self.args.noise, frame.shape).astype(np.int16)
            frame = np.clip(frame.astype(np.int16) + noise, 0, 255).astype(np.uint8)
        frame = cv2.GaussianBlur(frame, (3, 3), 0)
        return frame

    def loop(self):
        period = 1.0 / self.args.fps
        last = time.monotonic()
        while True:
            now = time.monotonic()
            with self.lock:
                self.step(now - last)
                frame = self.render()
            last = now
            ok, buf = cv2.imencode(".jpg", frame, [cv2.IMWRITE_JPEG_QUALITY, 80])
            if ok:
                with self.lock:
                    self.jpeg, self.frame_id = buf.tobytes(), self.frame_id + 1
            time.sleep(max(0.0, period - (time.monotonic() - now)))

    def state(self):
        with self.lock:
            return {"x": round(self.x, 1), "y": round(self.y, 1), "yaw": round(self.yaw, 1), "hidden": self.hidden}


PAGE = """<!doctype html><html lang="ko"><meta charset="utf-8"><title>가상 카메라</title>
<style>body{font-family:sans-serif;margin:16px;background:#f4f4f2}img{max-width:100%;border:1px solid #bbb}
#s{font:15px monospace;margin:8px 0}</style>
<h3>가상 카메라 — 이 창을 클릭한 뒤 키보드로 운전</h3>
<div>↑↓ / W S 앞뒤 · ←→ / A D 회전 · Shift 빠르게 · H 가리기 · R LOAD로</div>
<div id="s">-</div><img src="/video">
<script>
const send=(k,d)=>fetch(`/key?k=${encodeURIComponent(k)}&d=${d}`,{method:'POST'});
const held=new Set();
addEventListener('keydown',e=>{const k=e.key.toLowerCase();if(k.startsWith('arrow'))e.preventDefault();
 if(!held.has(k)){held.add(k);send(k,1);}});
addEventListener('keyup',e=>{const k=e.key.toLowerCase();held.delete(k);send(k,0);});
addEventListener('blur',()=>{held.forEach(k=>send(k,0));held.clear();});
setInterval(async()=>{const s=await (await fetch('/state')).json();
 document.getElementById('s').textContent=`실제 위치 x ${s.x.toFixed(0)} · y ${s.y.toFixed(0)} mm · 방향 ${s.yaw.toFixed(0)}°`+(s.hidden?' · 가림':'');},200);
</script></html>"""


def make_handler(sim):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *a):
            pass

        def do_GET(self):
            path = urlparse(self.path).path
            if path == "/":
                body = PAGE.encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            elif path == "/state":
                body = json.dumps(sim.state()).encode()
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.end_headers()
                self.wfile.write(body)
            elif path == "/video":  # 휴대폰 영상 앱과 같은 MJPEG
                self.send_response(200)
                self.send_header("Content-Type", "multipart/x-mixed-replace; boundary=frame")
                self.end_headers()
                seen = -1
                try:
                    while True:
                        with sim.lock:
                            jpeg, fid = sim.jpeg, sim.frame_id
                        if jpeg is None or fid == seen:
                            time.sleep(0.01)
                            continue
                        seen = fid
                        self.wfile.write(b"--frame\r\nContent-Type: image/jpeg\r\nContent-Length: "
                                         + str(len(jpeg)).encode() + b"\r\n\r\n" + jpeg + b"\r\n")
                except (BrokenPipeError, ConnectionResetError):
                    pass
            else:
                self.send_error(404)

        def do_POST(self):
            u = urlparse(self.path)
            if u.path != "/key":
                self.send_error(404)
                return
            q = parse_qs(u.query)
            k, down = q.get("k", [""])[0], q.get("d", ["0"])[0] == "1"
            with sim.lock:
                if down and k == "h":
                    sim.hidden = not sim.hidden
                elif down and k == "r":
                    sim.x, sim.y, sim.yaw = START
                elif down:
                    sim.keys.add(k)
                else:
                    sim.keys.discard(k)
            self.send_response(204)
            self.end_headers()

    return Handler


def main():
    ap = argparse.ArgumentParser(description="가상 카메라 (키보드로 움직이는 AGV를 찍은 영상)")
    ap.add_argument("--port", type=int, default=8090)
    ap.add_argument("--size", default="1280x720", help="영상 크기, 예: 640x480")
    ap.add_argument("--fps", type=float, default=15)
    ap.add_argument("--tilt", type=float, default=0.0, help="0 = 바로 위, 0.2~0.4 = 비스듬히 단 카메라")
    ap.add_argument("--noise", type=float, default=3.0, help="카메라 잡음 세기 (0 = 없음)")
    args = ap.parse_args()
    args.size = tuple(int(v) for v in args.size.lower().split("x"))

    sim = Sim(args)
    threading.Thread(target=sim.loop, daemon=True).start()
    server = ThreadingHTTPServer(("127.0.0.1", args.port), make_handler(sim))
    print(f"[virtual] 브라우저: http://127.0.0.1:{args.port}  ·  relay_cam camera_index: \"http://127.0.0.1:{args.port}/video\"")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()

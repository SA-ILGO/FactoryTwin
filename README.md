## 픽셀 스트리밍 (LAN 시연용)
- 플러그인: Pixel Streaming 2 (UE 5.6)
- 서버: 에디터 툴바 Pixel Streaming ▸ Launch Signalling Server (내장, 포트 8888/80)
- 실행 인자(Editor Preferences ▸ Play ▸ Additional Launch Parameters):
  -PixelStreamingURL=ws://127.0.0.1:8888 -ResX=1280 -ResY=720 -Windowed
- 순서: 공장 맵 열기 → Launch Signalling Server → Play ▸ Standalone Game → 브라우저 http://<트윈PC IPv4>
- Stream Level Editor는 끄고 할 것 ("multiple streamers" 선택 창이 뜸)
- 다른 기기: 같은 와이파이, 방화벽 개인 네트워크 허용
- 터치가 안 먹으면 플레이어 설정 Fake Mouse With Touches
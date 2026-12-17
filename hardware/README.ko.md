# SmartClock 펌웨어 — 1.0.0

SD Pro 스마트 클락(ESP-12F / ESP8266, 플래시 4MB, ST7789 240×240 LCD)용 시계 전용 펌웨어입니다. 화면에 현지 시각과 날짜를 표시하고 NTP로 시각을 동기화합니다. Wi-Fi 설정, 비밀번호로 보호되는 설정 페이지, 브라우저 펌웨어 업로드, ArduinoOTA를 지원합니다. Claude 모니터링이나 relay 연동은 없습니다.

## 빌드

```sh
python3 -m pip install platformio
pio run -e smartclock
```

펌웨어 파일은 `.pio/build/smartclock/firmware.bin`에 생성됩니다. 첫 빌드에서 ESP8266 툴체인과 ArduinoJson을 내려받습니다. LCD 핀과 패널 기본값은 `platformio.ini`의 `[lcd] build_flags`에서 설정합니다.

PC에서 설정 및 웹 페이지 시험을 실행하려면 먼저 한 번 빌드해 PlatformIO 의존성을 설치한 뒤 다음을 실행합니다.

```sh
test/pc/run.sh
test/pc/web/run.sh /tmp/smartclock-web
```

OTA 업데이트 방법은 두 가지입니다.

- ArduinoOTA: 설정 중 화면에 표시된 관리자 비밀번호로 보호됩니다. PlatformIO 환경을 사용하려면 `SMARTCLOCK_OTA_PASS`를 설정하고 `platformio.ini`의 `upload_port`를 `smartclock-XXXX.local` 주소로 바꿉니다.
- 브라우저 업로드: `http://<시계 IP>/update`에서 인증 후 펌웨어 파일을 업로드합니다. 업데이트해도 설정은 보존됩니다.

## 최초 시리얼 플래시

ESP8266은 3.3V 로직을 사용합니다. **RX에 5V 시리얼 신호를 연결하지 마세요.** 3.3V USB-시리얼 어댑터를 사용해 어댑터 TX를 보드 RX에, 어댑터 RX를 보드 TX에, GND를 서로 연결합니다. 부팅할 때 GPIO0을 GND에 연결하면 부트로더 모드로 들어갑니다. 플래시 작업 중에도 연결을 유지하세요.

이 프로젝트는 제조사 순정 펌웨어를 백업하지 않았습니다. 칩 전체를 지우면 순정 펌웨어와 저장된 Wi-Fi 정보, 제조사 활성화 상태가 영구 삭제됩니다. 순정 펌웨어를 복구하지 못할 수 있으므로 이를 감수할 수 있을 때만 지우세요.

시리얼 플래시에는 esptool을 설치한 다음 ESP8266 플래시 주소 `0x0`에 펌웨어를 기록하고 확인합니다. 안내 스크립트 `tools/clean_flash.sh <포트> .pio/build/smartclock/firmware.bin`은 전체 플래시를 지우므로 실행 전 위 경고를 확인하세요.

저장된 Wi-Fi 정보가 없는 상태로 처음 부팅하면 화면에 표시된 비밀번호로 `SmartClock-XXXX` 액세스 포인트에 연결합니다. `http://192.168.4.1`을 열고 2.4GHz Wi-Fi를 선택해 저장합니다. 연결 후 시계 IP 주소에서 시간대, 언어, 밝기, 관리자 비밀번호를 설정할 수 있습니다.

## PlatformIO 설정

- 플랫폼: `espressif8266@4.2.1`, Arduino 프레임워크, `esp12e` 보드
- 플래시: 4MB, DOUT 모드, OTA 및 LittleFS 영역을 포함하는 `eagle.flash.4m1m.ld` 레이아웃
- CPU: 160MHz
- 의존성: ArduinoJson 7.4.2

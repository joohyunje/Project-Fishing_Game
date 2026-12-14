# Project-Fishing_Game — 1차 통합

세 실습(EX15-01, EX90-01, EX90-02)의 기존 하드웨어 기능을 한 Platform Driver, 한 Device Tree Overlay, 한 문자 디바이스, 한 테스트 프로그램으로 통합한 단계입니다. 게임 로직과 LED 3색 확장은 아직 구현하지 않았습니다.

## 파일 구성

- `fishing_driver.c`: LED, KEY, HC-SR04, PWM 부저, 공통 probe/remove/ioctl
- `my_ioctl.h`: 기존 ioctl 명령 번호 유지 (GET_DIST만 원본대로 'm', 나머지는 'k')
- `apptest.c`: 세 테스트 프로그램의 명령을 한 프로그램에서 사용
- `my-fishing-overlay.dts`: IO/RIO/PADS, KEY/ECHO IRQ, PWM 자원 통합
- `Makefile`: 커널 모듈, 응용 프로그램, DTBO 빌드

## 핀 배치 (기존 실습 그대로)

| 장치 | BCM GPIO | 물리 핀 |
|---|---:|---:|
| LED | 17 | 11 |
| KEY | 16 | 36 |
| HC-SR04 TRIG | 27 | 13 |
| HC-SR04 ECHO | 20 | 38 |
| PWM 부저 | 18 | 12 |

HC-SR04의 5V ECHO 출력은 반드시 적절한 전압 분배 회로나 레벨 시프터를 통해 3.3V GPIO에 연결합니다. LED 구동 회로와 KEY 회로는 기존 실습의 배선을 유지합니다. 이 코드는 기존 실습과 같은 직접 MMIO 방식이므로 같은 핀을 다른 드라이버/프로그램에서 제어하지 마세요.

## 빌드 (Raspberry Pi 5에서)

```sh
make
```

`make modules`, `make app`, `make overlay`로 개별 빌드도 가능합니다. 커널 헤더 및 device-tree-compiler(dtc)가 필요합니다. 필요하면 `make APP_CC=aarch64-linux-gnu-gcc`로 응용 프로그램 컴파일러를 지정합니다.

## 실행

먼저 기존 실습의 모듈이 올라가 있는지 `lsmod`로 확인하고, 사용 중인 프로그램을 종료한 후 해당 모듈만 제거합니다 (`devtest`, `hcsr04test`, `buzzertest`). `sudo dtoverlay -l`로 확인 후 기존 `my-pdev`, `my-hcsr04`, `my-buzzer` overlay가 있다면 해당 인덱스를 `sudo dtoverlay -r <index>`로 제거합니다. 다른 overlay는 제거하지 마세요. 인덱스는 제거할 때마다 다시 확인합니다. 부팅 설정에 등록한 overlay가 있다면 별도로 충돌 여부를 확인합니다.

```sh
sudo dtoverlay -d . my-fishing
sudo insmod fishing_driver.ko
sudo dmesg | tail
sudo mknod /dev/myfishing c 120 0
```

`/dev/myfishing`이 이미 존재하면 `ls -l /dev/myfishing`으로 문자 디바이스 120,0인지 확인하고 맞으면 mknod를 생략합니다. Major 120, Minor 0은 기존 devtest와 겹치므로 동시에 등록하면 안 됩니다. 모듈 삽입이 성공해도 probe가 실패할 수 있으므로 로그에서 `ready: major=120 minor=0`을 확인하세요.

## 기능 확인

```sh
sudo ./apptest L ON
sudo ./apptest L OFF
sudo ./apptest Q EN
sudo dmesg -w                  # 다른 터미널에서 KEY 눌러 로그 확인
sudo ./apptest Q DIS
sudo ./apptest Q EN
sudo ./apptest D 1
sudo ./apptest B 262
sudo ./apptest B OFF
sudo ./apptest B SCALE
```

기존 R/W 및 I 1/2/3 실습 명령도 유지됩니다. I 3은 원본처럼 지원하지 않는 ioctl 테스트입니다. KEY는 기존과 같이 ISR에서 횟수만 출력하며 게임용 이벤트 전달은 다음 단계입니다. 초음파 센서는 커널에서 왕복 시간(us)을 반환하고 사용자 프로그램에서 58.0으로 나눕니다. 100ms 측정 타임아웃 및 측정 사이 60ms 간격을 추가했습니다. 인터럽트 홀수/짝수(첫 두 번) 가정은 유지하므로 전기적 잡음이나 비정상 edge에는 추가 검증이 필요합니다.

## 종료

테스트 프로그램을 모두 종료한 뒤:

```sh
sudo ./apptest B OFF
sudo ./apptest L OFF
sudo rmmod fishing_driver
sudo dtoverlay -l
# 목록에서 my-fishing의 실제 인덱스를 확인하고 해당 overlay만 제거
# sudo dtoverlay -r <index>
sudo rm /dev/myfishing
```

## 변경 및 검증 범위

- 원본 LED/KEY, 초음파 TRIG, PWM 제어 함수 유지. 공통 리소스와 cdev 등록 중복 제거.
- `resource_size()` 사용, KEY/ECHO IRQ 분리, 측정 시작 시간 유지, 측정 완료 시에만 wake up, 오류 처리 추가.
- 단일 보드/단일 Platform Device 실습용. 실행 중 overlay를 제거하거나 여러 인스턴스를 등록하는 사용법은 지원하지 않습니다.
- Linux 6.12.107 amd64 헤더에서 커널 모듈 빌드 성공, 호스트 GCC에서 응용 프로그램 경고 없이 빌드 성공. 실제 Raspberry Pi 5 커널 빌드, DTBO 컴파일(dtc 미설치), 배선 및 하드웨어 실행은 미검증입니다. 배포 ZIP에는 호스트에서 빌드한 바이너리를 넣지 않습니다.

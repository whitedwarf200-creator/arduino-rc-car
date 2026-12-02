# rc카의 작동과 조도센서 작동 확인 하는 코드


## 코드 설명

| 파일명 | 주요 기능 및 설명 |
| :--- | :--- |
| **`onlyultrasonicwave.ino`** | 초음파 센서의 정상 작동 여부를 단독으로 테스트하는 코드입니다. |
| **`smartphone_rccar.ino`** | 스마트폰 앱 조종을 통해 RC카의 전진, 후진, 좌회전, 우회전 주행 동작을 확인하는 코드입니다. |
| **`ultrasonicwave_lightsensor.ino`** | 기존 초음파 센서 코드에 조도 센서를 추가하여, 감지된 조도 값을 스마트폰 앱 터미널에서 실시간으로 확인하는 코드입니다. |
| **`ultrasonicwave_linetracing.ino`** | 기존 초음파 센서 코드에 라인 트레이싱(선 따라가기) 기능을 결합하여 정상 작동 여부를 확인하는 코드입니다. |
| **`ultrasonicwave_lightsensor_linetracing.ino`** | 초음파 센서, 조도 센서, 라인 트레이싱의 3가지 핵심 기능이 모두 정상적으로 통합 작동하는지 검증하는 코드입니다. |
